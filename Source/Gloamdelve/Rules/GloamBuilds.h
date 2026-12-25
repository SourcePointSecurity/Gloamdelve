// Saved builds: what a hero wears, how his points are spent, his paths, lenses, masteries and the sides of his marks, all changed in one
// go at the Mooring (or at a camp with a plan). ROUND_6.md, A7.
//
// A thing may stand in several builds but exists only once. So a build only points at things: when one is gone its place stays empty and
// is marked. Nothing is ever made, lost or doubled by a change: it is worked out on a copy and taken over as a whole, or not at all.
#pragma once

#include "GloamTypes.h"

namespace GloamBuilds
{
	int32 Places(const FGloamHeroSave& Hero);                          // three, four with the mark "A fourth hook"
	const FGloamSavedBuild* At(const FGloamHeroSave& Hero, int32 Place);    // null while it is empty
	bool Keep(FGloamHeroSave& Hero, int32 Place, const FString& Name = FString());      // writes down the hero as he is now
	bool Drop(FGloamHeroSave& Hero, int32 Place);
	FString NameFor(const FGloamHeroSave& Hero, int32 Place);          // from the skill with the most ranks, with a number if another hook has it

	struct FReport
	{
		FText Refused;                                                 // not empty: nothing was changed
		TArray<EGloamSlot> Missing;                                    // things that are gone, or lie in the stash
		int32 LensesMissing = 0;
		int32 PointsOver = 0;                                          // attribute, skill and mastery points that are left to spend
		bool bBorrowed = false;                                        // it was made with another second calling: its borrowed skills stay out
		bool bDone = false;
	};
	FReport Look(const FGloamHeroSave& Hero, int32 Place);             // what a change would bring
	FReport PutOn(FGloamHeroSave& Hero, int32 Place);
	bool IsOn(const FGloamHeroSave& Hero, int32 Place);                // the hero is exactly this build now

	void Repair(FGloamHeroSave& Hero);                                 // after everything else of the hero
}
