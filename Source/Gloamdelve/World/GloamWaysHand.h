// A friend of AGloamGameMode for everything of round five that belongs to the ways down: the state of the region, the past and
// the hatches. The game mode names this one struct; who uses it stands below.
#pragma once

#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamPickup.h"
#include "World/GloamUsable.h"

struct FGloamWaysHand
{
private:
	friend class AGloamFloorState;
	friend class AGloamPastsBelow;
	friend class AGloamHatchesBelow;
	friend struct FGloamWaysCommands;

	static FGloamLayout& Layout(AGloamGameMode& Mode) { return Mode.Layout; }
	static FGloamFlowGrid& Flow(AGloamGameMode& Mode) { return Mode.Flow; }
	static FGloamFloorInfo& Info(AGloamGameMode& Mode) { return Mode.Info; }
	static AGloamFloorBuilder* Builder(AGloamGameMode& Mode) { return Mode.Builder; }
	static AGloamUsable* Hatch(AGloamGameMode& Mode) { return Mode.Hatch.Get(); }
	static void Force(AGloamGameMode& Mode, int32 Seed, int32 Biome) { Mode.ForcedSeed = Seed; Mode.ForcedBiome = Biome; }   // 0 and INDEX_NONE: as always
	static void Load(AGloamGameMode& Mode, int32 Floor) { Mode.StartLoad(Floor); }

	static AGloamUsable* Place(AGloamGameMode& Mode, EGloamUsable What, const FVector& At) { return Mode.PlaceUsable(What, At); }
	static void Chest(AGloamGameMode& Mode, const FVector& At, int32 Count, EGloamRarity AtLeast) { Mode.PlaceChest(At, Count, AtLeast); }
	static void Loose(AGloamGameMode& Mode, EGloamPickup What, int32 Amount, const FVector& At) { Mode.DropLoose(What, Amount, At); }
	static void Lens(AGloamGameMode& Mode, const FVector& At, float Luck) { Mode.DropLens(At, Luck); }
	// Of the moment the floor began, like all luck on it (Rules/GloamFinds.h). While it is still being dressed that moment is now.
	static float Luck(const AGloamGameMode& Mode) { return Mode.Holds.Seed != 0 ? Mode.Holds.Luck : Mode.LuckNow(0.f); }
	// Stronger than its kind, with a trait at least. SpawnFoe hands it to the game mode, so its loot and its fall are as ever.
	static AGloamFoe* Elite(AGloamGameMode& Mode, FRandomStream& Rng, EGloamFoeKind Kind, const FVector& At)
	{
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Kind;
		Spawn.Floor = Mode.Info.Floor;
		Spawn.Traits = Mode.RollTraits(Rng, FMath::Max(1, GloamRules::EliteTraitCount(Mode.Info.Floor)), false);
		Spawn.HealthScale = 1.25f;
		Spawn.Location = At;
		return Mode.SpawnFoe(Spawn);
	}
	static bool AnyKind(const AGloamGameMode& Mode, FRandomStream& Rng, EGloamFoeKind& Out) { return Mode.PickKind(Rng, Mode.Info.Floor, 100.f, false, AGloamGameMode::EKin::Any, Out); }
	static void Descend(AGloamGameMode& Mode) { Mode.Descend(); }
	static void FlowAgain(AGloamGameMode& Mode) { Mode.Flow.FlowFrom(Mode.HeroCell); }
};
