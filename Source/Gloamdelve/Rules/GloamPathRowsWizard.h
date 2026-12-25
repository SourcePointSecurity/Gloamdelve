// The skill paths of the Wizard without Glass Lance, which has its rows in GloamPaths.cpp: seven skills, two ways each.
// Here are the numbers and the arithmetic that holds them in the band of Docs/DESIGN_V4.md, 7.1. What happens in the world is in
// Hero/GloamPathsWizard.*, and it reads every number from Of. So a number is changed here only.
//
// A path opens at rank 6, so what the design gives at rank 5 is always there.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamPaths.h"

// D is one blow of the old skill at the same rank, lenses and gear included; W is weapon damage. What a field means for a path
// that uses it in its own way stands beside its row in GloamPathsWizard.cpp.
struct FGloamWizardWay
{
	float Main = 1.f;       // the blow of the path, in D
	float Side = 0.f;       // its second kind of blow, in D
	float Third = 0.f;      // and a third one, in D
	float Low = 0.f;        // in W: the weakest burst of a ward
	float High = 0.f;       // and the strongest
	float Burn = 0.f;       // in W, each half second
	int32 Count = 1;        // seals, moths, ties, foes, stars, moons
	int32 Most = 0;         // blows that one foe can take from it, or seconds that falls may add
	float Seconds = 0.f;    // how long it lasts
	float Every = 0.f;      // seconds between two blows
	float Rest = 0.f;       // seconds until a part of it works again, or how long it waits
	float Radius = 0.f;     // cm
	float Wide = 0.f;       // cm: a second size
	float Reach = 0.f;      // cm
	float Speed = 0.f;      // cm per second
	float Turn = 0.f;       // degrees per second
	float Push = 0.f;       // cm per second
	float Hold = 0.f;       // seconds a foe is rooted
	float Bonus = 0.f;      // share added to something
	float Walk = 1.f;       // share of the hero's full speed
};

// Who stands there, for the arithmetic. As in part 7.2 of the design, without the group of foes that thinks.
enum class EGloamWizardCase : uint8
{
	One,                    // a single large foe that stands
	Ring,                   // eight small ones that come from all sides
	Line,                   // six in a passage, 200 apart
	Count
};

namespace GloamWizardWays
{
	FGloamWizardWay Of(FName Id, int32 Rank);
	void AddRows(TArray<FGloamPathInfo>& Rows);                // for the table in GloamPaths.cpp

	float StarShare(const FGloamWizardWay& Way, float Hung);   // Hung Star, in D, after so many seconds
	float StarReach(const FGloamWizardWay& Way, float Hung);   // and its radius
	float BurstShare(const FGloamWizardWay& Way, float Used);  // Brittle Ward, in W. Used: share of the ward that blows have taken

	// Whether a lens has anything to work on. The dashes of the table in part 1.3 of the design.
	bool LensWorks(FName Id, EGloamLens Lens);

	// One use of the path against one use of the old skill in the same time, both at this rank. 1: worth the same.
	// Rules of thumb, the same ones for both; the bouts of part 7.3 are the real measure. Not for Lens Ward: it does no harm.
	float Worth(EGloamSpell Spell, int32 Path, int32 Rank, EGloamWizardCase Case);
}
