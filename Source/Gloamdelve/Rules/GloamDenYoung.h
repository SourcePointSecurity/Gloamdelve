// The third way at the end of a trail, 6-B3: whoever has calmed the beast may take a young one of its kind home, once for each beast.
// Two of the ten beasts have no kind that can be raised (GloamYoung has eight): from those there is nothing to take.
#pragma once

#include "GloamTypes.h"

namespace GloamDenYoung
{
	FName KindOf(EGloamFoeKind Body);                                      // None: nothing of this shape can be raised
	bool Waits(const FGloamHeroSave& Hero, FName Beast, EGloamFoeKind Body, int32 KennelStage);     // is there one for this hero?
	FGloamYoungOne Roll(int32 FloorSeed, EGloamFoeKind Body, EGloamBiome Biome);    // the same floor always has the same
	void Taken(FGloamHeroSave& Hero, FName Beast);
}
