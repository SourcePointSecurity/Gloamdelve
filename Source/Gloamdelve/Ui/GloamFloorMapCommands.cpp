// Console commands of the map, so that everything on it can be seen without a hand on the pad.
#include "Ui/GloamFloorMapPage.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Ui/GloamFloorMapSheet.h"
#include "Ui/GloamHud.h"
#include "World/GloamFloorExtras.h"

#if !UE_BUILD_SHIPPING

namespace GloamFloorMapCommandsLocal
{
	AGloamGameMode* Somewhere(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (Mode && GloamFloorMap::IsSomewhere(Mode->GetFloorInfo())) { return Mode; }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Map needs a floor"));
		return nullptr;
	}

	// The open page; opens it when it is not.
	UGloamFloorMapPage* Page(UWorld* World)
	{
		if (!Somewhere(World)) { return nullptr; }
		UGloamUi* Ui = UGloamUi::Get(World);
		if (Ui && !UGloamFloorMapPage::Current()) { Ui->OpenScreen(EGloamScreen::FloorMap); }
		return UGloamFloorMapPage::Current();
	}

	void Again()
	{
		if (UGloamFloorMapPage* Open = UGloamFloorMapPage::Current()) { Open->LookAgain(); }
	}

	void RunOpen(const TArray<FString>& Args, UWorld* World)
	{
		UGloamFloorMapPage* Open = Page(World);
		if (Open && Args.Num() > 0) { Open->TurnTo(FCString::Atoi(*Args[0]) - 1); }
	}

	void RunNext(const TArray<FString>& Args, UWorld* World)
	{
		UGloamFloorMapPage* Open = Page(World);
		if (!Open) { return; }
		for (int32 Count = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 99) : 1; Count > 0; --Count) { Open->NextSignOn(); }
		UE_LOG(LogGloam, Display, TEXT("Map: %s"), *Open->Report());
	}

	void RunMark(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Somewhere(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Wizard) { return; }
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		if (!GloamFloorMap::MayMark(Info, FGloamExtrasHand::IsInside(Mode))) { UE_LOG(LogGloam, Display, TEXT("Map: no marks here")); return; }
		const FIntPoint Cell = Args.Num() > 1 ? FIntPoint(FCString::Atoi(*Args[0]), FCString::Atoi(*Args[1])) : Info.WorldToCell(Wizard->GetActorLocation());
		if (!Info.InGrid(Cell)) { return; }
		Hero->Change([&Cell](FGloamHeroSave& Data) { return GloamFloorMap::SetMark(Data, Cell); });
		UE_LOG(LogGloam, Display, TEXT("Map: the mark is %s"), GloamFloorMap::IsMarked(Hero->Data(), Info, false) ? *Cell.ToString() : TEXT("gone"));
		Again();
	}

	void RunWhole(const TArray<FString>& Args, UWorld* World)
	{
		bool& bWhole = GloamFloorMap::Trial().bWhole;
		bWhole = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !bWhole;
		Again();
	}

	void RunSample(const TArray<FString>& Args, UWorld* World)
	{
		bool& bSample = GloamFloorMap::Trial().bSample;
		bSample = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !bSample;
		Again();
	}

	void RunOver(const TArray<FString>& Args, UWorld* World)
	{
		UGloamUi* Ui = UGloamUi::Get(World);
		UGloamHud* Hud = Ui ? Ui->GetHud() : nullptr;
		if (!Hud) { return; }
		if (Ui->GetScreen() == EGloamScreen::FloorMap) { Ui->CloseScreen(); }
		Hud->bMapOpen = Args.Num() > 0 ? FCString::Atoi(*Args[0]) != 0 : !Hud->bMapOpen;
	}

	// What is on the map of the hero's level, and what it costs to look.
	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Somewhere(World);
		if (!Mode) { return; }
		constexpr int32 Tries = 50;
		FGloamMapSheet Sheet;
		FGloamMapSigns Signs;
		double From = FPlatformTime::Seconds();
		for (int32 Try = 0; Try < Tries; ++Try) { Sheet.Forget(); GloamFloorMap::Renew(*Mode, Sheet); }
		const double Fresh = (FPlatformTime::Seconds() - From) * 1000.0 / Tries;
		From = FPlatformTime::Seconds();
		for (int32 Try = 0; Try < Tries; ++Try) { GloamFloorMap::Renew(*Mode, Sheet); }
		const double Same = (FPlatformTime::Seconds() - From) * 1000.0 / Tries;
		From = FPlatformTime::Seconds();
		for (int32 Try = 0; Try < Tries; ++Try) { Signs.Gather(*Mode, Sheet); }
		const double Gather = (FPlatformTime::Seconds() - From) * 1000.0 / Tries;
		UE_LOG(LogGloam, Display, TEXT("MAP level %d, %d x %d cells, %d seen, water %d. A new sheet %.3f ms, the same again %.3f ms (10 times a second), signs %.3f ms (twice a second)"),
			Sheet.Level + 1, Sheet.Width, Sheet.Height, Sheet.SeenCells, Sheet.bAnyWater ? 1 : 0, Fresh, Same, Gather);
		for (int32 Index = 0; Index < GloamCount<EGloamMapSign>(); ++Index)
		{
			const EGloamMapSign Sign = static_cast<EGloamMapSign>(Index);
			if (const int32 Count = Signs.CountOf(Sign); Count > 0) { UE_LOG(LogGloam, Display, TEXT("MAP   %d of: %s"), Count, GloamFloorMap::Row(Sign).One); }
		}
		int32 Kinds[3] = {};
		for (const FGloamMapBar& Bar : Signs.Bars) { ++Kinds[GloamIndex(Bar.Kind)]; }
		UE_LOG(LogGloam, Display, TEXT("MAP   shut between cells: %d of doors, %d of gates, %d of silt"), Kinds[0], Kinds[1], Kinds[2]);
	}

	FAutoConsoleCommandWithWorldAndArgs OpenEntry(TEXT("Gloam.Map.Open"), TEXT("Opens the page of the map, with a number that level, 1 the highest."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOpen));
	FAutoConsoleCommandWithWorldAndArgs NextEntry(TEXT("Gloam.Map.Next"), TEXT("On the page: goes to the next sign, or so many further, and says what it is."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunNext));
	FAutoConsoleCommandWithWorldAndArgs MarkEntry(TEXT("Gloam.Map.Mark"), TEXT("Sets the hero's own mark where he stands, or on the cell x y. On the marked cell it takes it away."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunMark));
	FAutoConsoleCommandWithWorldAndArgs WholeEntry(TEXT("Gloam.Map.Whole"), TEXT("Draws every cell as if it had been seen. 1, 0 or the other way round."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWhole));
	FAutoConsoleCommandWithWorldAndArgs SampleEntry(TEXT("Gloam.Map.Sample"), TEXT("Puts one of every sign and water of every depth on the seen cells of the map. 1, 0 or the other way round."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSample));
	FAutoConsoleCommandWithWorldAndArgs OverEntry(TEXT("Gloam.Map.Over"), TEXT("Lays the map over the view. 1, 0 or the other way round."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOver));
	FAutoConsoleCommandWithWorldAndArgs ReportEntry(TEXT("Gloam.Map.Report"), TEXT("What is on the map now, and what it costs."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
}

#endif
