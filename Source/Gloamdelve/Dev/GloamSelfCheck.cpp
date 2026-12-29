#include "Dev/GloamSelfCheck.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "Rules/GloamQuality.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "UnrealClient.h"

namespace GloamSelfCheckLocal
{
	const TCHAR* const HeroName = TEXT("Proof");
	constexpr float Volume = 0.35f;                 // the option that must still be there at the second start
	constexpr int32 Coins = 777;                    // the find that must still be there
	constexpr double StepLimit = 240.0;             // seconds for one step; a first floor on a slow disk takes its time
	constexpr double Settle = 4.0;                  // seconds on a floor before its frames count
	constexpr double Watch = 10.0;                  // seconds of frames

	// First start: title, hero, harbor, floor, back. Second start: the same hero, the same floor, then a broken file.
	enum class EStep : uint8 { Title, Harbor, HarborWait, Floor, FloorWait, Frames, Leave, Listed, Broken, Quit, Controls };

	struct FRun
	{
		EStep Step = EStep::Title;
		bool bSecond = false;
		bool bEnded = false;
		double At = 0.;
		int32 Index = 0;
		int32 Phase = 0;
		int32 Bad = 0;
		double Since = 0.0;                         // when this step began
		double Stood = 0.0;                         // in this step, when the floor was there first; the cover lifts after that
		double Began = 0.0;
		double Worst = 0.0;
		double Sum = 0.0;
		int32 Frames = 0;
		FGuid Hero;
		FTSTicker::FDelegateHandle Ticker;
	};
	FRun* Run = nullptr;

	FString Folder() { return FPaths::ConvertRelativePathToFull(FPaths::ProjectUserDir()); }
	FString Page() { return Folder() / (Run->bSecond ? TEXT("check_2.txt") : TEXT("check_1.txt")); }
	FString Notes() { return Folder() / TEXT("check_hero.txt"); }      // what the first start leaves for the second

	void Say(const FString& Line)
	{
		FFileHelper::SaveStringToFile(Line + LINE_TERMINATOR, *Page(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	}

	bool Judge(bool bGood, const FString& What)
	{
		if (!bGood) { ++Run->Bad; }
		Say((bGood ? TEXT("ok   ") : TEXT("BAD  ")) + What);
		return bGood;
	}

	void Picture(const TCHAR* Name)
	{
		FScreenshotRequest::RequestScreenshot(Folder() / FString::Printf(TEXT("%d_%s.png"), Run->bSecond ? 2 : 1, Name), true, false);
	}

	void Go(EStep Next) { Run->Step = Next; Run->Since = FPlatformTime::Seconds(); Run->Stood = 0.0; }

	void End()
	{
		if (Run->bEnded) { return; }
		Run->bEnded = true;
		const FPlatformMemoryStats Memory = FPlatformMemory::GetStats();
		Say(FString::Printf(TEXT("     took %.0f s, most memory %.1f GB"), FPlatformTime::Seconds() - Run->Began, Memory.PeakUsedPhysical / 1073741824.0));
		Say(FString::Printf(TEXT("DONE %d bad"), Run->Bad));
		FPlatformMisc::RequestExit(false, TEXT("GloamSelfCheck"));       // the way the title page quits too
	}

	FGloamHeroSummary Listed(const UGloamGameInstance& Game)
	{
		for (const FGloamHeroSummary& One : Game.ListHeroes()) { if (One.Id == Run->Hero) { return One; } }
		return FGloamHeroSummary();
	}

	void First(UGloamGameInstance& Game)
	{
		FString Text;
		Run->bSecond = FFileHelper::LoadFileToString(Text, *Notes());
		IFileManager::Get().Delete(*Page(), false, true, true);
		Say(FString::Printf(TEXT("     Gloamdelve, %s, start %d"), LexToString(FApp::GetBuildConfiguration()), Run->bSecond ? 2 : 1));
		Say(FString::Printf(TEXT("     %s, window %d x %d"), *GRHIAdapterName, GSystemResolution.ResX, GSystemResolution.ResY));
		if (!Run->bSecond) { return; }
		TArray<FString> Words;
		Text.ParseIntoArrayWS(Words);
		Judge(Words.Num() > 0 && FGuid::Parse(Words[0], Run->Hero), TEXT("the first start left its note"));
	}

	// Optional release-only test in the marked disposable user folder. Send real
	// engine-level button events and check the screen after each transition.
	// No direct calls to menu handlers and no dependency on a physical controller.
	void PadStep(UGloamUi& Ui, double In)
	{
		using Screen = EGloamScreen;
		struct FPress { FName Key; Screen Expected; const TCHAR* Shot; };
		static const FPress Route[] = {
			{ TEXT("Gamepad_Special_Right"), Screen::Pause, TEXT("bindings") },
			{ TEXT("Gamepad_RightShoulder"), Screen::Pause, TEXT("reactions") },
			{ TEXT("Gamepad_FaceButton_Right"), Screen::Pause, nullptr },
			{ TEXT("Gamepad_LeftShoulder"), Screen::FieldBook, TEXT("field") },
			{ TEXT("Gamepad_LeftTrigger"), Screen::FieldBook, TEXT("filtered") },
			{ TEXT("Gamepad_FaceButton_Right"), Screen::Pause, nullptr },
			{ TEXT("Gamepad_FaceButton_Right"), Screen::None, nullptr },
			{ TEXT("Gamepad_Special_Left"), Screen::Satchel, TEXT("satchel") },
			{ TEXT("Gamepad_RightShoulder"), Screen::Spells, TEXT("skills") },
			{ TEXT("Gamepad_FaceButton_Right"), Screen::None, nullptr },
			{ TEXT("Gamepad_DPad_Right"), Screen::Attributes, TEXT("attributes") },
			{ TEXT("Gamepad_FaceButton_Right"), Screen::None, nullptr },
		};
		if (!FSlateApplication::IsInitialized())
		{
			Judge(false, TEXT("Slate is required for the input test"));
			End();
			return;
		}
		if (In < Run->At + .15) { return; }
		const FPress& Press = Route[Run->Index];
		const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
		FSlateApplication& Slate = FSlateApplication::Get();
		if (Run->Phase == 0)
		{
			Slate.SetHandleDeviceInputWhenApplicationNotActive(true);
			Slate.OnControllerButtonPressed(Press.Key, Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
			Run->At = In;
			++Run->Phase;
		}
		else if (Run->Phase == 1)
		{
			Slate.OnControllerButtonReleased(Press.Key, Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
			++Run->Phase;
		}
		else if (In >= Run->At + .52)
		{
			const bool bMatch = Ui.GetScreen() == Press.Expected;
			if (!Judge(bMatch, FString::Printf(TEXT("Pad %02d %s expected %d, got %d"), Run->Index + 1,
				*Press.Key.ToString(), int32(Press.Expected), int32(Ui.GetScreen()))))
			{
				Picture(TEXT("unexpected"));
				End();
				return;
			}
			if (Press.Shot) { Picture(Press.Shot); }
			Run->At = In + (Press.Shot ? .28 : 0.);
			Run->Phase = 0;
			if (++Run->Index == UE_ARRAY_COUNT(Route)) { Go(EStep::Leave); }
		}
	}

	bool Step(float Delta)
	{
		if (Run->bEnded) { return false; }
		UWorld* World = GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamUi* Ui = UGloamUi::Get(World);
		const double In = FPlatformTime::Seconds() - Run->Since;
		if (In > StepLimit)
		{
			Judge(false, FString::Printf(TEXT("step %d did not come to an end in %.0f s"), static_cast<int32>(Run->Step), StepLimit));
			End();
			return false;
		}
		if (!Game || !Mode || !Ui) { return true; }
		// A page that greets a new hero is no fault, but nobody is there to close it.
		if ((Run->Step == EStep::HarborWait || Run->Step == EStep::FloorWait) && In > 3.0 * Settle && Mode->IsFloorReady() && Ui->GetScreen() != EGloamScreen::None) { Ui->CloseScreen(); }

		switch (Run->Step)
		{
		case EStep::Title:
			if (In < 6.0) { break; }                // the title page has faded in
			First(*Game);
			Judge(Ui->GetScreen() == EGloamScreen::Title, TEXT("the title page is open"));
			Picture(TEXT("title"));
			if (!Run->bSecond)
			{
				FGloamOptions Wanted = Game->GetOptions();
				Wanted.MasterVolume = Volume;
				Game->SetOptions(Wanted);
				if (!Judge(Game->CreateHero(HeroName), TEXT("a new hero was made and saved"))) { End(); return false; }
				Run->Hero = Game->GetHero()->Data().Id;
				Go(EStep::Harbor);
				break;
			}
			Judge(FMath::IsNearlyEqual(Game->GetOptions().MasterVolume, Volume, 0.01f), TEXT("the options of the first start are there"));
			if (!Judge(Game->SelectHero(Run->Hero) && Game->GetHero(), TEXT("the hero of the first start is there"))) { End(); return false; }
			Judge(Game->GetHero()->Data().Filings >= Coins, FString::Printf(TEXT("with what was found (%d filings)"), Game->GetHero()->Data().Filings));
			Go(EStep::Floor);
			break;

		case EStep::Harbor:
			if (In < 1.0) { break; }                // the picture is taken first
			Ui->CloseScreen();
			Mode->GoToMooring();
			Go(EStep::HarborWait);
			break;

		case EStep::HarborWait:
			if (!Mode->IsFloorReady() || !Mode->IsAtMooring() || Ui->IsPlayBlocked()) { break; }
			if (Run->Stood <= 0.0) { Run->Stood = In; }
			if (In < Run->Stood + Settle) { break; }
			Judge(true, FString::Printf(TEXT("the harbor stands after %.1f s"), Run->Stood));
			Picture(TEXT("harbor"));
			Go(EStep::Floor);
			break;

		case EStep::Floor:
			if (In < 1.0) { break; }
			Ui->CloseScreen();
			Mode->BeginDelve(1);
			Go(EStep::FloorWait);
			break;

		case EStep::FloorWait:
			if (!Mode->IsFloorReady() || Mode->IsAtMooring() || Ui->IsPlayBlocked()) { break; }
			if (Run->Stood <= 0.0) { Run->Stood = In; }
			if (In < Run->Stood + Settle) { break; }
			Judge(Mode->GetFloorInfo().Floor == 1, FString::Printf(TEXT("floor 1 stands after %.1f s, %d foes"), Run->Stood, Mode->GetFoes().Num()));
			Picture(TEXT("floor"));
			Go(EStep::Frames);
			break;

		case EStep::Frames:
			if (In < 2.0) { break; }                // the picture itself costs a slow frame
			++Run->Frames;
			Run->Sum += FApp::GetDeltaTime();
			Run->Worst = FMath::Max(Run->Worst, FApp::GetDeltaTime());
			if (In < 2.0 + Watch) { break; }
			Judge(Run->Sum / Run->Frames < 0.1, FString::Printf(TEXT("%.0f pictures a second, the longest took %.0f ms"), Run->Frames / Run->Sum, Run->Worst * 1000.0));
			Say(TEXT("     picture: ") + GloamQuality::StateLine());
			if (Judge(Game->GetHero() != nullptr, TEXT("the hero is still there")) && !Run->bSecond) { Game->GetHero()->AddFilings(Coins); }
			Go(FParse::Param(FCommandLine::Get(), TEXT("GloamCheckPad")) ? EStep::Controls : EStep::Leave);
			break;

		case EStep::Controls:
			PadStep(*Ui, In);
			break;

		case EStep::Leave:
			Mode->ReturnToTitle();                  // saves
			Go(EStep::Listed);
			break;

		case EStep::Listed:
		{
			if (In < 3.0) { break; }                // the writer has finished
			const FGloamHeroSummary One = Listed(*Game);
			Judge(One.Id.IsValid() && !One.bDamaged && One.HeroName == HeroName, TEXT("the hero stands in the list"));
			if (!Run->bSecond)
			{
				FFileHelper::SaveStringToFile(Run->Hero.ToString(EGuidFormats::Digits), *Notes());
				Go(EStep::Quit);
				break;
			}
			// A power cut on a bad disk: the file is there, and nonsense.
			const FString File = FPaths::ProjectSavedDir() / TEXT("SaveGames") / (TEXT("Hero_") + Run->Hero.ToString(EGuidFormats::Digits) + TEXT(".sav"));
			Judge(IFileManager::Get().FileExists(*File), TEXT("his file lies where it should"));
			FFileHelper::SaveStringToFile(TEXT("broken on purpose"), *File);
			Go(EStep::Broken);
			break;
		}

		case EStep::Broken:
			Judge(Game->SelectHero(Run->Hero) && Game->GetHero() && Game->GetHero()->Data().Filings >= Coins, TEXT("with a broken file the backup takes over"));
			Game->ReleaseHero();                    // writes a whole file again
			Go(EStep::Quit);
			break;

		case EStep::Quit:
			if (In >= 2.0) { End(); return false; }
			break;
		}
		return true;
	}
}

bool GloamSelfCheck::MayRun(const TCHAR* CommandLine, const FString& UserFolder)
{
	FString Own;
	return FParse::Param(CommandLine, TEXT("GloamCheck")) && FParse::Value(CommandLine, TEXT("-userdir="), Own) && !Own.IsEmpty()
		&& IFileManager::Get().FileExists(*(UserFolder / MarkFile));
}

void GloamSelfCheck::Begin()
{
	using namespace GloamSelfCheckLocal;
	if (Run || !MayRun(FCommandLine::Get(), FPaths::ProjectUserDir())) { return; }
	// A bounded unattended check can exercise the release on shared machines
	// without changing the player's own frame limit or saving a preference.
	int32 Cap = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("-GloamCheckCap="), Cap) && Cap >= 30 && Cap <= 144)
	{
		if (IConsoleVariable* Limit = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
		{
			Limit->Set(static_cast<float>(Cap), ECVF_SetByCode);
		}
	}
	Run = new FRun;                                 // lives as long as the program
	Run->Began = Run->Since = FPlatformTime::Seconds();
	// Nobody sits in front of it, so it must not wait for its window to come to the front.
	if (IConsoleVariable* Guard = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Trial.PadGuard"))) { Guard->Set(0, ECVF_SetByCode); }
	Run->Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Step));
}
