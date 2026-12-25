// Round five: what a number adds to the plan of a floor besides its rooms. The hatches, the state of the region (water, silt, oil,
// curtains of kelp, currents, crystals, lamps), the clues of the past, and what the plate promised. Pure: no world, no actors.
// FGloamLayout holds one of these as Ways, so the builder and the world read it where they read the rooms.
//
// Never does any of it part a floor: silt is laid only where every hatch, the event and the shrine can still be walked to.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "Rules/GloamConditions.h"
#include "World/GloamPasts.h"

struct FGloamLayout;
struct FGloamNook;

// Something that hangs or lies across a passage or a doorway: on the sides between each cell and the one that lies Way of it.
struct FGloamBar
{
	TArray<FIntPoint, TInlineAllocator<3>> Cells;       // side by side
	FIntPoint Way = FIntPoint(1, 0);

	bool Parts(const FIntPoint& A, const FIntPoint& B) const { return (Cells.Contains(A) && B == A + Way) || (Cells.Contains(B) && A == B + Way); }
};

struct FGloamCurrent
{
	TArray<FIntPoint> Cells;                            // a straight run
	FIntPoint Way = FIntPoint(1, 0);
};

struct FGloamFloorPlan
{
	FName Condition;
	TArray<FIntPoint> Hatches;                          // the second and the third; the first is Exit
	TArray<EGloamSoak> Soak;                            // by cell; empty when nothing lies anywhere
	TArray<FIntPoint> Patches;                          // of oil or dry weed: the cells that can burn
	TArray<FGloamBar> Silt;
	TArray<FGloamBar> Curtains;
	TArray<FGloamCurrent> Currents;
	TArray<FIntPoint> Spots;                            // crystals or street lamps
	TArray<FIntPoint> Valves;
	TArray<FIntPoint> Beams;
	TArray<FIntPoint> Spread;                           // cells the leaks reach, in this order
	int32 Crater = INDEX_NONE;                          // the room in which the star lies
	FIntPoint Star = FIntPoint(-1, -1);
	TArray<int32> Bare;                                 // rooms that lie open and would be hidden
	FIntPoint LastChest = FIntPoint(-1, -1);            // the furthest from the start: the promises of the plate lie in it
	GloamPasts::FPlan Past;
	TArray<FIntPoint> Kept;                             // no furniture on these cells

	EGloamSoak SoakAt(int32 Index) const { return Soak.IsValidIndex(Index) ? Soak[Index] : EGloamSoak::None; }
	bool IsWet(int32 Index) const { return SoakAt(Index) == EGloamSoak::Water || SoakAt(Index) == EGloamSoak::Ink; }
	bool Parts(const FIntPoint& A, const FIntPoint& B) const { return Silt.ContainsByPredicate([&](const FGloamBar& Bar) { return Bar.Parts(A, B); }); }
};

namespace GloamFloorPlans
{
	inline constexpr int32 HatchesApart = 12;           // cells, over the way one walks and as the crow flies where the floor is wide enough
	inline constexpr int32 HatchesNear = 8;             // as the crow flies, on a narrow floor
	inline constexpr float SiltShare = 0.2f;            // of the passages
	inline constexpr int32 MostSilt = 8;
	inline constexpr float CurtainShare = 0.5f;         // of the doorways
	inline constexpr int32 MostCurtains = 24;
	inline constexpr int32 MostPatches = 96;
	inline constexpr int32 MostSpots = 26;
	inline constexpr int32 MostLamps = 16;

	// After GloamLayouts::Make and before the floor's facts are written down. Info has to know Floor, Seed, Biome, bBossFloor and Way.
	// HowManyHatches counts the exit. The same floor always gives the same plan.
	void Shape(FGloamLayout& Layout, const FGloamFloorInfo& Info, int32 HowManyHatches);

	// A shut side room dug into the rock behind a wall away from the camera. False when there is no rock left for one.
	// MostSteps: how far from the start its door may lie.
	bool DigNook(const FGloamLayout& Layout, FRandomStream& Rng, FGloamNook& Out, int32 MostSteps = MAX_int32);

	// Steps from a cell with everything shut that silt fills. INDEX_NONE where one has to dig first.
	TArray<int32> StepsPastSilt(const FGloamLayout& Layout, const FIntPoint& From);

	// Empty when the plan keeps its promises, else the first broken one. For the tests.
	FString Check(const FGloamLayout& Layout, const FGloamFloorInfo& Info, int32 HowManyHatches);
}
