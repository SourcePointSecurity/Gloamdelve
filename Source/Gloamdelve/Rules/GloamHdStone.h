// Chooses the detailed walls, pillars, arches and floors (Tools/blender/kit_hd_world.py) in place of the simple ones.
// Each old piece has up to three rich versions, SM_X_HD, _HD2, _HD3, and light versions of the same, SM_X_HDL, _HDL2, _HDL3.
// Console: Gloam.Look.DetailedStone 0 brings the simple pieces back, from the next floor on.
#pragma once

#include "GloamTypes.h"

namespace GloamHdStone
{
	// 0 = keep the simple piece, 1 to 3 = a detailed version. Neighbours mostly get different ones where there are three,
	// and the same place always gets the same one. Only answers with versions that have been imported.
	int32 KindAt(FName Simple, const FVector& At);

	// The mesh to look for: Simple itself for kind 0. Asks for the quality level now, so call it when the piece is built.
	FName Named(FName Simple, int32 Kind);

	// One great landmark for each region, SM_<Region>_Landmark. None when it has not been imported, or the switch is off.
	FName Landmark(EGloamBiome Biome);
	// Each region beyond the first eleven has a smaller sculpture to light its public rooms.
	FName Sconce(EGloamBiome Biome);

	// For logs: how many of the detailed pieces are there.
	FString StateLine();
}
