// Crossroads on the mastery board (round six, A4): three small nodes for each class, each between two branches. One needs 8 points in
// both of them and costs 3, and joins two ideas, so that going wide is a plan of its own.
//
// A lit one stands in FGloamHeroSave::Masteries with rank 1, under the id that the great board of round ten uses for it: a hero who
// lights it now has it there as well. What each one does in a fight is in Hero/GloamCrossHand; no figure of the sheet comes from here.
#pragma once

#include "GloamTypes.h"

namespace GloamCrossroads
{
	inline constexpr int32 PerClass = 3;
	inline constexpr int32 Cost = 3;                        // mastery points
	inline constexpr int32 Needs = 8;                       // points in each of the two branches

	struct FRow
	{
		FName Id;                                           // never rename: saved
		FText Name;
		FText Text;
		FText Waits;                                        // not empty: a part of the game is missing that it speaks of, so it stays shut
	};

	enum class EWhy : uint8 { Open, Lit, Points, FirstBranch, SecondBranch, Waits, None };

	const FRow* Row(EGloamHeroClass Which, int32 Index);    // null for a class without them
	int32 FirstBranch(int32 Index);                         // 0 and 1, 1 and 2, 0 and 2
	int32 SecondBranch(int32 Index);
	int32 PointsIn(const TMap<FName, int32>& Masteries, EGloamHeroClass Which, int32 Branch);
	bool Has(const FGloamHeroSave& Hero, int32 Index);
	uint8 Lit(const FGloamHeroSave& Hero);                  // one bit for each
	EWhy WhyNot(const FGloamHeroSave& Hero, int32 Index);   // Open: Light will do it
	bool Light(FGloamHeroSave& Hero, int32 Index);          // inside UGloamHero::Change

	// From UGloamHero::Repair, between the old board and its points. Kept holds the sound nodes of the branches; the crossroads of
	// Before that still stand on enough points are added, as long as Most points pay for them. Returns what they cost. The daily dive
	// lends them in the same way.
	int32 Keep(const TMap<FName, int32>& Before, EGloamHeroClass Which, TMap<FName, int32>& Kept, int32 Most = MAX_int32);
}
