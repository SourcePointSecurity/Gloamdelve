// Two floor shapes of round four: the Long Cut and the Quarter. Pure, like GloamLayout: no world, no actors.
// A TRIAL behind Gloam.Trial.Shapes. With that at 0 no floor changes by a single cell. Private to the world package.
#pragma once

#include "GloamLayout.h"

enum class EGloamShape4 : uint8
{
	None,
	LongCut,        // a wide channel through the whole floor, a quay on both banks, a few bridges, chambers behind the quays
	Quarter,        // crooked lanes two cells wide that cross, squares where they meet, houses in the blocks between them
	Count
};

namespace GloamShapes4
{
	// Which shape this floor gets. None while the trial is off. The same seed and style always give the same answer.
	// Bellglass Town likes the Quarter and The Sleeper the Long Cut, whatever the style.
	EGloamShape4 ShapeFor(int32 Seed, EGloamFloorStyle Style, EGloamBiome Biome = EGloamBiome::Count);

	// The one place where GloamLayouts::Make asks. False, with nothing touched and no dice rolled, when the floor keeps its old shape.
	// Cells is the sheet of MaxSide x MaxSide. Style becomes the one whose walls and lights suit the shape: Galleries or Hive.
	bool Draw(int32 Seed, FRandomStream& Rng, int32 Target, EGloamFloorStyle& Style, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms,
		EGloamBiome Biome = EGloamBiome::Count);

	const TCHAR* ShapeName(EGloamShape4 Shape);

	// For the tests: every floor made in its life has this shape, whatever the console says. None: no floor has one.
	struct FForce
	{
		explicit FForce(EGloamShape4 Shape);
		~FForce();
		FForce(const FForce&) = delete;
		FForce& operator=(const FForce&) = delete;

	private:
		int32 Before;
	};
}
