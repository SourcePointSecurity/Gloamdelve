// Console commands of the falling floor, the Long Walker and the shoals: everything can be seen without a hand on the pad.
//   Gloam.Fall.Go [floor]        the falling floor        Gloam.Fall.Put <0-3> [round]    before a fork, or beside its prize
//   Gloam.Fall.Walker [floor]    the Long Walker          Gloam.Fall.Foot [under|cellar]  two seconds before the next step, beside it or in it, or beside the next cellar
//   Gloam.Fall.Shoal [floor]     a shoal                  Gloam.Fall.Beside [hole]        before the first of them, or at their hole
//   Gloam.Fall.Call              walker and shoal come now, the grace of the falling floor is over      Gloam.Fall.Skip <seconds>
//   Gloam.Fall.Near [seconds]    the edge is this far behind the hero now
//   Gloam.Fall.Report, Gloam.Fall.Off
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "Foes/GloamLongWalker.h"
#include "Foes/GloamShoals.h"
#include "HAL/IConsoleManager.h"
#include "World/GloamFallingFloor.h"
#include "World/GloamFallTools.h"
#include "World/GloamFloorExtras.h"

#if !UE_BUILD_SHIPPING

namespace GloamFallCommandsLocal
{
	AGloamGameMode* ModeWithHero(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game) { return nullptr; }
		return Game->GetHero() || Game->CreateHero(TEXT("Lamplighter"), true) ? Mode : nullptr;
	}

	// A number as the first word loads that floor. Nought only turns the switch, so that another command can choose the region.
	void Load(const TArray<FString>& Args, UWorld* World, int32 Least, const GloamFallTools::FForce& Force, const TCHAR* What)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		if (!Mode) { return; }
		GloamFallTools::Forced() = Force;
		int32 Floor = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : FMath::Max(Mode->GetFloorInfo().Floor, Least);
		UE_LOG(LogGloam, Display, TEXT("Gloam.Fall: the next floors have %s, until Gloam.Fall.Off"), What);
		if (Floor < 1) { return; }
		if (Floor % GloamConst::BossEvery == 0) { ++Floor; }                      // a boss has a floor of its own
		FGloamExtrasHand::Load(*Mode, Floor);
	}

	void RunGo(const TArray<FString>& Args, UWorld* World) { GloamFallTools::FForce Force; Force.bFalling = true; Load(Args, World, 9, Force, TEXT("no hold")); }
	void RunWalker(const TArray<FString>& Args, UWorld* World) { GloamFallTools::FForce Force; Force.bWalker = true; Load(Args, World, 7, Force, TEXT("the Long Walker, when they are flat")); }
	void RunShoal(const TArray<FString>& Args, UWorld* World) { GloamFallTools::FForce Force; Force.bShoal = true; Load(Args, World, 3, Force, TEXT("a shoal")); }
	void RunOff(const TArray<FString>& Args, UWorld* World) { GloamFallTools::Forced() = GloamFallTools::FForce(); }

	bool Stand(UWorld* World, const FVector& At)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Mode->IsFloorReady()) { return false; }
		GloamFallTools::PutHero(*Mode, *Hero, At);
		return true;
	}

	void RunPut(const TArray<FString>& Args, UWorld* World)
	{
		AGloamFallingFloor* Floor = AGloamFallingFloor::Find(World);
		const bool bDone = Floor && Floor->PutAt(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0, Args.Num() > 1);
		UE_LOG(LogGloam, Display, TEXT("Gloam.Fall.Put: %s"), bDone ? TEXT("done") : TEXT("there is no falling floor, or no such fork"));
	}

	void RunSkip(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamFallingFloor* Floor = AGloamFallingFloor::Find(World)) { Floor->SkipTo(Args.Num() > 0 ? FCString::Atof(*Args[0]) : GloamFallingPlan::Grace); }
	}

	void RunNear(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamFallingFloor* Floor = AGloamFallingFloor::Find(World)) { Floor->BringNear(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 2.f); }
	}

	void RunCall(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamFallingFloor* Floor = AGloamFallingFloor::Find(World)) { Floor->SkipTo(GloamFallingPlan::Grace - GloamFallingPlan::Shake); }
		if (AGloamLongWalker* Walker = AGloamLongWalker::Find(World)) { Walker->Call(); }
		if (AGloamShoal* Shoal = AGloamShoal::Find(World)) { Shoal->Call(); }
	}

	void RunFoot(const TArray<FString>& Args, UWorld* World)
	{
		AGloamLongWalker* Walker = AGloamLongWalker::Find(World);
		const bool bCellar = Args.Num() > 0 && Args[0] == TEXT("cellar");
		const bool bUnder = Args.Num() > 0 && Args[0] == TEXT("under");
		FVector At;
		if (!Walker || !Walker->SkipTo(bCellar, At)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Fall.Foot: no walker, or nothing of the kind")); return; }
		Stand(World, At + (bUnder ? FVector::ZeroVector : FVector(-330.0, -330.0, 0.0)));
	}

	void RunBeside(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamShoal* Shoal = AGloamShoal::Find(World);
		if (!Shoal) { UE_LOG(LogGloam, Display, TEXT("Gloam.Fall.Beside: there is no shoal")); return; }
		Stand(World, (Args.Num() > 0 ? Shoal->WhereHole() : Shoal->WhereHead()) + FVector(-120.0, -120.0, 0.0));
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		if (const AGloamFallingFloor* Floor = AGloamFallingFloor::Find(World)) { UE_LOG(LogGloam, Display, TEXT("FALL floor: %s"), *Floor->Report()); }
		if (const AGloamLongWalker* Walker = AGloamLongWalker::Find(World)) { UE_LOG(LogGloam, Display, TEXT("FALL walker: %s"), *Walker->Report()); }
		if (const AGloamShoal* Shoal = AGloamShoal::Find(World)) { UE_LOG(LogGloam, Display, TEXT("FALL shoal: %s"), *Shoal->Report()); }
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		UE_LOG(LogGloam, Display, TEXT("FALL hero: health %.2f"), Hero ? Hero->HealthFraction() : 0.f);
	}

	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs Go(TEXT("Gloam.Fall.Go"), TEXT("[floor] The falling floor"), FRun::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs Walker(TEXT("Gloam.Fall.Walker"), TEXT("[floor] A floor with the Long Walker; 0 turns only the switch"), FRun::CreateStatic(&RunWalker));
	FAutoConsoleCommandWithWorldAndArgs Shoal(TEXT("Gloam.Fall.Shoal"), TEXT("[floor] A floor with a shoal; 0 turns only the switch"), FRun::CreateStatic(&RunShoal));
	FAutoConsoleCommandWithWorldAndArgs Off(TEXT("Gloam.Fall.Off"), TEXT("The next floors are what the dice make of them again"), FRun::CreateStatic(&RunOff));
	FAutoConsoleCommandWithWorldAndArgs Put(TEXT("Gloam.Fall.Put"), TEXT("<0-3> [round] The hero stands before a fork of the falling floor, or beside its prize"), FRun::CreateStatic(&RunPut));
	FAutoConsoleCommandWithWorldAndArgs Skip(TEXT("Gloam.Fall.Skip"), TEXT("<seconds> The clock of the falling floor goes on to here, never back"), FRun::CreateStatic(&RunSkip));
	FAutoConsoleCommandWithWorldAndArgs Near(TEXT("Gloam.Fall.Near"), TEXT("[seconds] The edge of the falling floor is this far behind the hero now"), FRun::CreateStatic(&RunNear));
	FAutoConsoleCommandWithWorldAndArgs Call(TEXT("Gloam.Fall.Call"), TEXT("Whatever passes through this floor comes now"), FRun::CreateStatic(&RunCall));
	FAutoConsoleCommandWithWorldAndArgs Foot(TEXT("Gloam.Fall.Foot"), TEXT("[under|cellar] Two seconds before the next step of the walker: the hero stands beside it, in it, or beside the next cellar"), FRun::CreateStatic(&RunFoot));
	FAutoConsoleCommandWithWorldAndArgs Beside(TEXT("Gloam.Fall.Beside"), TEXT("[hole] The hero stands where the shoal is, or at its hole"), FRun::CreateStatic(&RunBeside));
	FAutoConsoleCommandWithWorldAndArgs Report(TEXT("Gloam.Fall.Report"), TEXT("What falls, walks and runs here, as lines in the log"), FRun::CreateStatic(&RunReport));
}

#endif
