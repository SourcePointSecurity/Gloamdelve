// Where a find lies and who finds it: what GloamRules::RollItem may lean towards. The rules of the lean stand in GloamArmoury::PickBase.
#pragma once

#include "GloamTypes.h"

// What weapon finds know of the one who finds them. Read once when a floor begins and kept with it (GloamFinds::FLoad).
struct FGloamFinder
{
	TArray<FName> Lately;                           // weapon families in hand on the last ten floors
	TArray<FName> Kinds;                            // every kind that was ever in hand
};

struct FGloamFindPlace
{
	EGloamBiome Region = EGloamBiome::Count;
	EGloamFoeKind Boss = EGloamFoeKind::Count;      // the boss that dropped it
	const FGloamHeroSave* Hero = nullptr;
	const FGloamFinder* Finder = nullptr;           // in place of the hero, where he may have changed since
};
