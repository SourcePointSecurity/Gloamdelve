#include "Rules/GloamWindow.h"

#include "Gloamdelve.h"
#include "Rules/GloamLastRun.h"

#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CoreMisc.h"
#include "Misc/DelayedAutoRegister.h"
#include "UnrealEngine.h"

namespace GloamWindowLocal
{
	constexpr float Share = 0.8f;                   // of the screen, for a window
	constexpr int32 Behind = 30;                    // pictures a second while another program is in front
	bool bWasActive = false;
	bool bSlowed = false;
	bool bWasWindow = false;

	UGameUserSettings* Settings() { return GEngine ? GEngine->GetGameUserSettings() : nullptr; }

	bool Look(float)
	{
		UGameUserSettings* Mine = Settings();
		if (!Mine || !FSlateApplication::IsInitialized()) { return true; }

		// Alt+Enter leaves a window as large as the screen, with its frame outside it.
		const bool bWindow = !GloamWindow::IsFull();
		if (bWindow && !bWasWindow)
		{
			const FIntPoint Screen = Mine->GetDesktopResolution();
			if (GSystemResolution.ResX >= Screen.X && GSystemResolution.ResY >= Screen.Y) { GloamWindow::SetFull(false); }
		}
		bWasWindow = bWindow;

		// The game waits while another program is in front, so it need not keep the graphics card busy.
		const bool bActive = FSlateApplication::Get().IsActive();
		bWasActive |= bActive;
		if (const bool bSlow = bWasActive && !bActive; bSlow != bSlowed)
		{
			bSlowed = bSlow;
			if (IConsoleVariable* Limit = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
			{
				Limit->Set(bSlow ? static_cast<float>(Behind) : Mine->GetFrameRateLimit(), ECVF_SetByGameSetting);
			}
		}
		return true;
	}

	void Start()
	{
		// Tours and measurements want to know how fast the game could be, and are never in front.
		if (GIsEditor || IsRunningCommandlet() || !FApp::CanEverRender() || GloamLastRun::IsTrial()) { return; }
		if (UGameUserSettings* Mine = Settings())
		{
			// In step with the screen, whether it shows 60 or 240 pictures a second: no torn pictures, and the title page does not
			// draw a thousand of them.
			Mine->SetVSyncEnabled(true);
			if (IConsoleVariable* Step = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) { Step->Set(1, ECVF_SetByGameSetting); }
		}
		bWasWindow = !GloamWindow::IsFull();
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Look), 0.25f);
	}

	FDelayedAutoRegisterHelper StartHook(EDelayedRegisterRunPhase::EndOfEngineInit, []() { Start(); });
}

bool GloamWindow::IsFull() { return GSystemResolution.WindowMode != EWindowMode::Windowed; }

FIntPoint GloamWindow::SizeFor(const FIntPoint& Screen)
{
	const FIntPoint Known = Screen.X > 0 && Screen.Y > 0 ? Screen : FIntPoint(1920, 1080);
	const int32 Wide = FMath::Min(FMath::RoundToInt32(Known.X * GloamWindowLocal::Share), FMath::RoundToInt32(Known.Y * GloamWindowLocal::Share * 16.f / 9.f));
	return FIntPoint(Wide, FMath::RoundToInt32(Wide * 9.f / 16.f));
}

void GloamWindow::SetFull(bool bFull)
{
	UGameUserSettings* Mine = GloamWindowLocal::Settings();
	if (!Mine) { return; }
	const FIntPoint Screen = Mine->GetDesktopResolution();
	Mine->SetFullscreenMode(bFull ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	Mine->SetScreenResolution(bFull && Screen.X > 0 ? Screen : SizeFor(Screen));
	Mine->ApplyResolutionSettings(false);
	Mine->ConfirmVideoMode();
	Mine->SaveSettings();
}

int32 GloamWindow::FrameCap()
{
	const UGameUserSettings* Mine = GloamWindowLocal::Settings();
	return Mine ? FMath::Max(0, FMath::RoundToInt(Mine->GetFrameRateLimit())) : 0;
}

int32 GloamWindow::NextCap(int32 Previous, int32 Direction)
{
	static constexpr int32 Rates[] = { 0, 30, 45, 60, 90, 120, 144 };
	if (Direction < 0)
	{
		for (int32 I = UE_ARRAY_COUNT(Rates)-1; I >= 0; --I) { if (Rates[I] < Previous) { return Rates[I]; } }
		return Rates[UE_ARRAY_COUNT(Rates)-1];
	}
	for (const int32 Rate : Rates) { if (Rate > Previous) { return Rate; } }
	return 0;
}

void GloamWindow::SetCap(int32 FramesPerSecond)
{
	UGameUserSettings* Mine = GloamWindowLocal::Settings();
	if (!Mine) { return; }
	const float Asked = static_cast<float>(FMath::Clamp(FramesPerSecond, 0, 360));
	Mine->SetFrameRateLimit(Asked);
	if (IConsoleVariable* Limit = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS")))
	{
		// Honour a command line limit in reproducible tests.
		const uint32 Priority = static_cast<uint32>(Limit->GetFlags()) & static_cast<uint32>(ECVF_SetByMask);
		if (Priority <= static_cast<uint32>(ECVF_SetByGameSetting))
		{
			Limit->Set(GloamWindowLocal::bSlowed ? static_cast<float>(GloamWindowLocal::Behind) : Asked, ECVF_SetByGameSetting);
		}
	}
	Mine->SaveSettings();
#if !UE_BUILD_SHIPPING
	UE_LOG(LogGloam, Display, TEXT("FRAMECAP saved %d"), FrameCap());
#endif
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCapChoices, "Gloamdelve.Quality.FrameCap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamCapChoices::RunTest(const FString& Parameters)
{
	int32 Current = 0;
	for (const int32 Rate : { 30, 45, 60, 90, 120, 144, 0 })
	{
		TestEqual(TEXT("Higher limit and wrap"), GloamWindow::NextCap(Current, 1), Rate);
		TestEqual(TEXT("Can go back"), GloamWindow::NextCap(Rate, -1), Current);
		Current = Rate;
	}
	TestEqual(TEXT("Unusual existing rate up"), GloamWindow::NextCap(75, 1), 90);
	TestEqual(TEXT("Unusual existing rate down"), GloamWindow::NextCap(75, -1), 60);
	return true;
}
#endif
