// Console commands for the sunk level and the barge: each new thing can be seen without a hand on the pad.
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "World/GloamBarge.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamForecast.h"
#include "World/GloamLevels.h"
#include "World/GloamSunkLevel.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GloamWaterwaysCommandsLocal
{
	AGloamGameMode* ModeWithHero(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game || (!Game->GetHero() && !Game->CreateHero(TEXT("Lamplighter"), true))) { return nullptr; }
		return Mode;
	}

	int32 FloorOf(const TArray<FString>& Args, int32 Usual)
	{
		int32 Floor = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 900) : Usual;
		while ((Floor - 1) % GloamConst::BossEvery == 0 || Floor % GloamConst::BossEvery == 0) { ++Floor; }        // neither a boss nor the first behind one
		return Floor;
	}

	// A floor number is looked for that has it by itself, so that what one sees is a floor of the game.
	void Look(UWorld* World, int32 Floor, bool bBarge)
	{
		AGloamGameMode* Mode = ModeWithHero(World);
		const UGloamHero* Hero = Mode ? UGloamGameInstance::HeroOf(Mode) : nullptr;
		if (!Hero) { return; }
		const EGloamBiome Biome = GloamRules::BiomeFor(Floor, 0);        // as AGloamGameMode picks it for a number that is given
		for (int32 Try = 1; Try < 20000; ++Try)
		{
			const int32 Seed = Try * 7919;
			GloamBelow::FAsk Ask = GloamBelow::AskOf(Hero->Data(), Floor, Seed, Biome);
			Ask.Levels = GloamLevels::CountFor(Seed, Floor, GloamForecast::StyleOf(Seed, Floor), Biome);
			if (!bBarge && Ask.Levels < 2) { continue; }
			const FGloamBelowFacts Facts = GloamBelow::Of(Ask);
			if (bBarge ? Facts.Journey != EGloamJourney::Barge : Facts.SunkLevel == INDEX_NONE) { continue; }
			UE_LOG(LogGloam, Display, TEXT("Floor %d, number %d. Gloam.Seed 0 goes back to the dice"), Floor, Seed);
			FGloamExtrasHand::ForceSeed(*Mode, Seed);
			FGloamExtrasHand::Load(*Mode, Floor);
			return;
		}
		UE_LOG(LogGloam, Display, TEXT("No floor %d like that: its region has none. Try another floor"), Floor);
	}

	void GoSunk(const TArray<FString>& Args, UWorld* World) { Look(World, FloorOf(Args, 13), false); }
	void GoBarge(const TArray<FString>& Args, UWorld* World) { Look(World, FloorOf(Args, 13), true); }

	void SunkBell(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		const AGloamSunkWater* Water = Mode ? GloamFindOne<AGloamSunkWater>(Mode) : nullptr;
		if (!Wizard || !Water || Water->GetBells().Num() == 0) { UE_LOG(LogGloam, Display, TEXT("%s"), *GloamSunkConsole::Report()); return; }
		const int32 Which = FMath::Max(0, Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0) % Water->GetBells().Num();
		const float Away = Args.Num() > 1 ? FMath::Clamp(FCString::Atof(*Args[1]), 0.f, 1200.f) : 0.f;
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Water->GetBells()[Which] - FVector(Away * 0.7f, Away * 0.7f, 0.0), 45.f, Spot)) { return; }
		Wizard->TeleportTo(FVector(Spot.X, Spot.Y, Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0), Wizard->GetActorRotation(), false, true);
	}

	void SunkBreath(const TArray<FString>& Args) { GloamSunkConsole::SetBreath(Args.Num() > 0 ? FCString::Atof(*Args[0]) : 5.f); }
	void SunkReport() { UE_LOG(LogGloam, Display, TEXT("%s"), *GloamSunkConsole::Report()); }

	AGloamBarge* Barge(UWorld* World)
	{
		AGloamBarge* Found = AGloamBarge::Find(World);
		if (!Found) { UE_LOG(LogGloam, Display, TEXT("This floor is no barge. Gloam.Barge.Go finds one")); }
		return Found;
	}
	void BargeFork(const TArray<FString>& Args, UWorld* World)
	{
		const int32 Fork = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, GloamBargeRules::Forks) : 1;
		if (AGloamBarge* Found = Barge(World)) { Found->JumpTo(GloamBargeRules::ForkAt(Fork - 1) - GloamBargeRules::SignLead - 0.5f); }
	}
	void BargeStretch(const TArray<FString>& Args, UWorld* World)
	{
		const GloamBargeRules::EStretch Kind = Args.Num() > 0 ? GloamBargeRules::FindStretch(Args[0]) : GloamBargeRules::EStretch::Count;
		if (Kind == GloamBargeRules::EStretch::Count)
		{
			FString Names;
			for (int32 Index = 0; Index < static_cast<int32>(GloamBargeRules::EStretch::Count); ++Index) { Names += FString(TEXT(" ")) + GloamBargeRules::RowOf(static_cast<GloamBargeRules::EStretch>(Index)).Id; }
			UE_LOG(LogGloam, Display, TEXT("Gloam.Barge.Stretch and one of:%s"), *Names);
			return;
		}
		if (AGloamBarge* Found = Barge(World)) { Found->Play(Kind); }
	}
	void BargeRudder(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamBarge* Found = Barge(World)) { Found->SetRudder(Args.Num() > 0 && Args[0].Equals(TEXT("right"), ESearchCase::IgnoreCase)); }
	}
	void BargeLand(const TArray<FString>& Args, UWorld* World) { if (AGloamBarge* Found = Barge(World)) { Found->JumpTo(GloamBargeRules::RideSeconds - GloamBargeRules::Landing + 1.f); } }
	void BargeReport(const TArray<FString>& Args, UWorld* World) { if (const AGloamBarge* Found = Barge(World)) { UE_LOG(LogGloam, Display, TEXT("The barge: %s"), *Found->Report()); } }

	FAutoConsoleCommandWithWorldAndArgs GoSunkCommand(TEXT("Gloam.Sunk.Go"), TEXT("Load a floor with a level under water: Gloam.Sunk.Go [floor from 8]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GoSunk));
	FAutoConsoleCommandWithWorldAndArgs SunkBellCommand(TEXT("Gloam.Sunk.Bell"), TEXT("Move the hero to an air bell: Gloam.Sunk.Bell [number] [cm beside it]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SunkBell));
	FAutoConsoleCommand SunkBreathCommand(TEXT("Gloam.Sunk.Breath"), TEXT("Seconds of breath that are left: Gloam.Sunk.Breath [5]"), FConsoleCommandWithArgsDelegate::CreateStatic(&SunkBreath));
	FAutoConsoleCommand SunkReportCommand(TEXT("Gloam.Sunk.Report"), TEXT("Bells and breath of this floor"), FConsoleCommandDelegate::CreateStatic(&SunkReport));
	FAutoConsoleCommandWithWorldAndArgs GoBargeCommand(TEXT("Gloam.Barge.Go"), TEXT("Load a barge: Gloam.Barge.Go [floor from 12]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GoBarge));
	FAutoConsoleCommandWithWorldAndArgs BargeForkCommand(TEXT("Gloam.Barge.Fork"), TEXT("Go to just before the sign of a fork: Gloam.Barge.Fork 1, 2 or 3"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BargeFork));
	FAutoConsoleCommandWithWorldAndArgs BargeStretchCommand(TEXT("Gloam.Barge.Stretch"), TEXT("Play one of the fourteen stretches now; without a name it lists them"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BargeStretch));
	FAutoConsoleCommandWithWorldAndArgs BargeRudderCommand(TEXT("Gloam.Barge.Rudder"), TEXT("Gloam.Barge.Rudder left or right"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BargeRudder));
	FAutoConsoleCommandWithWorldAndArgs BargeLandCommand(TEXT("Gloam.Barge.Land"), TEXT("Go to the landing at the end of the ride"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BargeLand));
	FAutoConsoleCommandWithWorldAndArgs BargeReportCommand(TEXT("Gloam.Barge.Report"), TEXT("Where the ride is, and its three forks"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BargeReport));
}

#endif
