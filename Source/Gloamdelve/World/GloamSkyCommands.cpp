// Console commands for floors under open sky and for weather: each hour and weather, the turning, the lightning, the gaps in the rail
// and a small foe that goes over the edge, without a hand on the pad. Tools/tours/v5_sky.txt walks through all of it.
#include "World/GloamSky.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "World/GloamAir.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamSkyRules.h"
#include "World/GloamSkyThings.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING

namespace GloamSkyCommandsLocal
{
	template <typename TEnum>
	bool FromWord(const TArray<FString>& Args, int32 Index, TEnum& Out)
	{
		const int64 Value = Args.IsValidIndex(Index) ? StaticEnum<TEnum>()->GetValueByNameString(Args[Index]) : INDEX_NONE;
		if (Value < 0 || Value >= static_cast<int64>(TEnum::Count)) { return false; }
		Out = static_cast<TEnum>(Value);
		return true;
	}

	template <typename TEnum>
	FString Word(TEnum Value) { return StaticEnum<TEnum>()->GetNameStringByValue(static_cast<int64>(Value)); }

	AGloamGameMode* Standing(UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (Mode && Mode->IsFloorReady() && GloamSky::IsOutside()) { return Mode; }
		UE_LOG(LogGloam, Display, TEXT("This floor has a roof. Gloam.Sky.Go <Morning|Noon|Dusk|Moon> <None|Rain|Fog|Storm|Wind|HotSun|Snow> [floor] brings one without"));
		return nullptr;
	}

	bool MoveHero(AGloamGameMode& Mode, const FVector& At, const FVector& LookAt)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(&Mode);
		FVector Spot;
		if (!Wizard || !FGloamExtrasHand::Flow(Mode).FindFreeNear(At, 45.f, Spot)) { return false; }
		Spot.Z = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		const FVector Look = (LookAt - Spot).GetSafeNormal2D();
		return Wizard->TeleportTo(Spot, Look.IsZero() ? Wizard->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	// The gap nearest to the hero: the middle of its cell and the way out.
	bool NearestGap(const AGloamGameMode& Mode, FVector& OutAt, FVector& OutWay)
	{
		const AGloamWizard* Wizard = AGloamWizard::Find(&Mode);
		double Best = UE_DOUBLE_BIG_NUMBER;
		for (const TPair<FIntPoint, uint8>& Gap : GloamSky::GapsNow())
		{
			const FVector At = Mode.GetFloorInfo().CellToWorld(Gap.Key);
			const double Far = Wizard ? FVector::DistSquared2D(At, Wizard->GetActorLocation()) : 0.0;
			if (Far >= Best) { continue; }
			for (int32 Side = 0; Side < 4; ++Side)
			{
				if ((Gap.Value & GloamSkyRules::SideBit[Side]) == 0) { continue; }
				Best = Far;
				OutAt = At;
				OutWay = FVector(GloamSkyRules::Ways[Side].X, GloamSkyRules::Ways[Side].Y, 0.0);
			}
		}
		if (Best == UE_DOUBLE_BIG_NUMBER) { UE_LOG(LogGloam, Display, TEXT("The rail of this floor is whole")); }
		return Best < UE_DOUBLE_BIG_NUMBER;
	}

	void RunGo(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		if (!Mode || !Game || !GEngine) { return; }
		if (!Game->GetHero() && !Game->CreateHero(TEXT("Lamplighter"), true)) { return; }
		EGloamSkyLight Hour = EGloamSkyLight::Noon;
		EGloamWeather Sky = EGloamWeather::None;
		FromWord(Args, 0, Hour);
		FromWord(Args, 1, Sky);
		GEngine->Exec(World, *(TEXT("Gloam.Below.Light ") + Word(Hour)));
		GEngine->Exec(World, *(TEXT("Gloam.Below.Weather ") + Word(Sky)));
		int32 Floor = Args.IsValidIndex(2) ? FCString::Atoi(*Args[2]) : FMath::Max(2, Mode->GetFloorInfo().Floor);
		Floor = FMath::Clamp(Floor, 1, 1000);
		if (Floor % GloamConst::BossEvery == 0) { ++Floor; }              // a boss has a floor of its own
		FGloamExtrasHand::Load(*Mode, Floor);
	}

	void RunOff(const TArray<FString>& Args, UWorld* World)
	{
		if (!GEngine) { return; }
		GEngine->Exec(World, TEXT("Gloam.Below.Light"));
		GEngine->Exec(World, TEXT("Gloam.Below.Weather"));
	}

	void RunTurn(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Standing(World);
		EGloamWeather Next = EGloamWeather::None;
		if (!Mode) { return; }
		if (!FromWord(Args, 0, Next)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Sky.Turn <None|Rain|Fog|Storm|Wind|HotSun|Snow> [now]: announced 20 seconds before, or at once")); return; }
		FGloamBelowFacts& Below = FGloamExtrasHand::Info(*Mode).Below;
		if (Args.IsValidIndex(1) && Args[1].Equals(TEXT("now"), ESearchCase::IgnoreCase))
		{
			Below.Weather = Next;                               // the part sees it on its next tick
			return;
		}
		Below.NextWeather = Next;
		Below.TurnsIn = GloamSkyRules::TurnTold + 0.5f;
	}

	void RunStrike(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Standing(World);
		AGloamSky* Sky = Mode ? AGloamSky::Find(World) : nullptr;
		if (!Sky) { return; }
		if (GloamSky::Now() != EGloamWeather::Storm) { UE_LOG(LogGloam, Display, TEXT("Lightning needs a storm: Gloam.Sky.Turn Storm now")); return; }
		Sky->StrikeSoon();
	}

	void RunMast(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Standing(World);
		const AGloamSky* Sky = Mode ? AGloamSky::Find(World) : nullptr;
		if (!Sky) { return; }
		if (Sky->MastSpots().Num() == 0) { UE_LOG(LogGloam, Display, TEXT("No mast on this floor")); return; }
		const FVector At = Sky->MastSpots()[0];
		MoveHero(*Mode, At + FVector(-230.0, -230.0, 0.0), At);
	}

	void RunGap(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Standing(World);
		FVector At;
		FVector Way;
		if (Mode && NearestGap(*Mode, At, Way)) { MoveHero(*Mode, At - Way * 60.0, At + Way * 400.0); }
	}

	// A small foe stands in the gap and gets a push from behind.
	void RunPush(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = Standing(World);
		FVector At;
		FVector Way;
		if (!Mode || !NearestGap(*Mode, At, Way)) { return; }
		MoveHero(*Mode, At - Way * 170.0, At + Way * 400.0);
		FGloamFoeSpawn Spawn;
		Spawn.Kind = EGloamFoeKind::Siltling;
		Spawn.Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
		Spawn.Location = At + Way * 70.0;
		Spawn.HealthScale = 20.f;                                // the fall has to do it, not the push
		AGloamFoe* Foe = Mode->SpawnFoe(Spawn);
		if (!Foe) { UE_LOG(LogGloam, Display, TEXT("Nobody could stand there")); return; }
		FGloamHit Hit;
		Hit.Amount = 1.f;
		Hit.bStatus = false;
		Hit.PushSpeed = 900.f;
		Hit.Origin = Foe->GetActorLocation() - Way * 100.0;
		Foe->TakeHit(Hit, AGloamWizard::Find(Mode));
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const FGloamBelowFacts& Below = Mode->GetFloorInfo().Below;
		int32 Edges = 0;
		for (int32 Index = 0; Index < Mode->GetFloorInfo().Cells.Num(); ++Index) { Edges += GloamSky::IsEdge(FIntPoint(Index % Mode->GetFloorInfo().Width, Index / Mode->GetFloorInfo().Width)) ? 1 : 0; }
		UE_LOG(LogGloam, Display, TEXT("Sky: %s, %s, felt now %s, next %s in %.0f s, edges %d, gaps %d, open %.2f, wind %.0f cm/s, sight %.0f cm%s"), *Word(Below.Light), *Word(Below.Weather), *Word(GloamSky::Now()),
			*Word(Below.NextWeather), Below.TurnsIn, Edges, GloamSky::GapsNow().Num(), GloamSky::OpenNow(), GloamAir::Wind().Size(), GloamAir::Sight(), GloamSky::IsWet() ? TEXT(", wet") : TEXT(""));
		if (const AGloamSky* Sky = AGloamSky::Find(World)) { UE_LOG(LogGloam, Display, TEXT("Sky: %s"), *Sky->Report()); }
	}

	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Sky.Go"), TEXT("<Morning|Noon|Dusk|Moon> <None|Rain|Fog|Storm|Wind|HotSun|Snow> [floor]: a floor under open sky. Holds until Gloam.Sky.Off"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs OffCommand(TEXT("Gloam.Sky.Off"), TEXT("The dice decide on hour and weather again"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOff));
	FAutoConsoleCommandWithWorldAndArgs TurnCommand(TEXT("Gloam.Sky.Turn"), TEXT("<weather> [now]: the weather of this floor turns, announced as always or at once"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTurn));
	FAutoConsoleCommandWithWorldAndArgs StrikeCommand(TEXT("Gloam.Sky.Strike"), TEXT("In a storm: the next lightning comes now, with its mark before it"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunStrike));
	FAutoConsoleCommandWithWorldAndArgs MastCommand(TEXT("Gloam.Sky.Mast"), TEXT("Beside the first mast of this floor"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunMast));
	FAutoConsoleCommandWithWorldAndArgs GapCommand(TEXT("Gloam.Sky.Gap"), TEXT("To the nearest gap in the rail"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGap));
	FAutoConsoleCommandWithWorldAndArgs PushCommand(TEXT("Gloam.Sky.Push"), TEXT("Puts a small foe into the nearest gap and pushes it over"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPush));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Sky.Report"), TEXT("Hour, weather, edges, gaps, wind, sight and what the sky of this floor is made of"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
}

#endif
