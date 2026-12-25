// The floor shapes of round five (5-D4), two shapes in one floor (5-D5) and livelier outlines (5-D6, the part the grid can do).
// Pure, like GloamLayout: no world, no actors, and the same number always gives the same floor.
// Behind Gloam.Trial.Shapes5. With that at 0 no floor changes by a single cell. Private to the world package.
#pragma once

#include "GloamLayout.h"
#include "GloamLayoutNotes5.h"
#include "Templates/Function.h"

struct FGloamFaces
{
	EGloamShape5 First = EGloamShape5::None;
	EGloamShape5 Second = EGloamShape5::None;
	bool operator==(const FGloamFaces& Other) const { return First == Other.First && Second == Other.Second; }
};

namespace GloamShapes5
{
	inline constexpr int32 PairFromFloor = 6;
	inline constexpr float PairShare = 0.355f;      // of the numbers; those with one shape are fresh more often, so heroes meet two on 3 of 10 floors

	// Carves one of the five oldest shapes on an empty sheet. GloamLayout.cpp hands this in, because its recipes are its own.
	using FCarveOld = TFunctionRef<void(EGloamFloorStyle Style, FRandomStream& Rng, int32 Target, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms)>;

	// Which shapes this floor gets. Nothing but these four decides, so a hatch or a memory can ask before the floor exists.
	// Style is what GloamLayouts::PickStyle gave; it stays wherever an old shape is wanted. First is None when round five stays out:
	// boss floors, the harbour, the switch at 0, or while Gloam.Trial.Shapes or a test asks for one shape of round four.
	FGloamFaces FacesFor(int32 Seed, EGloamFloorStyle Style, int32 Floor, EGloamBiome Biome = EGloamBiome::Count);

	// The one place where GloamLayouts::Make asks. False, with nothing touched and no dice rolled, when round five stays out.
	// Cells is the sheet of MaxSide x MaxSide. Style becomes the one whose walls and lights suit the shape.
	// Notes.bRefused: the caller should go on with its next try.
	bool Draw(int32 Seed, FRandomStream& Rng, int32 Target, int32 Floor, EGloamFloorStyle& Style, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms,
		FGloamShapeNotes& Notes, FCarveOld Old, EGloamBiome Biome = EGloamBiome::Count);

	// One level of a floor with several (r5-levels), smaller than a floor. Shape: what FacesFor promised for this level, so the plate of a
	// hatch is right about it; None: draw from the rest. It goes out as what was made. No rooms: a promised shape found no place this time.
	// False, with nothing touched: one of the five oldest is wanted. Then the caller carves it.
	bool DrawLevel(const FGloamFaces& Faces, EGloamShape5& Shape, FRandomStream& Rng, int32 Target, EGloamFloorStyle& Style, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms);

	// After the furniture: takes out notes whose cells a chasm has swallowed since. Rolls no dice.
	void Recheck(FGloamLayout& Layout);

	// Bays, cut corners and rounder ends for rooms that are already carved. Never parts a floor, never touches a doorway.
	// Draw does it by itself for old shapes in a pair; for whole floors of an old shape only with Gloam.Trial.Outlines at 2.
	void Soften(TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms, FRandomStream& Rng);
	bool SoftensOldFloors();

	// True when one of the shapes was met on one of the last floors. Last[0] is the floor before.
	bool IsStale(const FGloamFaces& Now, TConstArrayView<FGloamFaces> Last);
	// The number itself, or the first of up to 64 made from it whose shapes were not met lately. When all were, the last one.
	// Rolls must give the style the floor of a number begins with, exactly as the game rolls it.
	int32 FreshSeed(int32 Seed, int32 Floor, EGloamBiome Biome, TConstArrayView<FGloamFaces> Last, TFunctionRef<EGloamFloorStyle(int32 Number)> Rolls);

	bool IsNew(EGloamShape5 Shape);             // one of the six of round five
	bool HasPads(EGloamShape5 Shape);           // stands over the deep, with rails in place of walls
	EGloamShape5 ShapeOf(EGloamFloorStyle Style);
	EGloamFloorStyle StyleOf(EGloamShape5 Shape);
	const TCHAR* ShapeName(EGloamShape5 Shape);
	FText ShapeLine(EGloamShape5 Shape);        // under the name of the floor
	FText LineOf(const FGloamShapeNotes& Notes);   // the same for one shape or two; empty when round five stayed out

	// For the tests: every plain floor made in its life has these shapes, whatever the console says. None: round five stays out.
	struct FForce
	{
		explicit FForce(EGloamShape5 First, EGloamShape5 Second = EGloamShape5::None);
		~FForce();
		FForce(const FForce&) = delete;
		FForce& operator=(const FForce&) = delete;

	private:
		FGloamFaces Before;
		bool bBefore;
	};
}
