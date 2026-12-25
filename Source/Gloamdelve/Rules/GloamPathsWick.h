// The sixteen skill paths of the Wickblade: names, numbers, and the arithmetic that holds them in the band of Docs/DESIGN_V4.md, 7.1.
// What happens in the world is in Hero/GloamWickPaths.*, and it reads every number from Of. So a number is changed here only.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamPaths.h"

// D is the damage of the old skill at the same rank, lenses and gear included; W is weapon damage. What a field means for a path
// stands beside its numbers in GloamPathsWick.cpp.
struct FGloamWickWay
{
	float Main = 0.f;       // in D
	float Side = 0.f;       // in D
	float Third = 0.f;
	float Growth = 0.f;
	float Most = 0.f;
	int32 Count = 0;
	float Seconds = 0.f;
	float Every = 0.f;
	float Rest = 0.f;
	float Reach = 0.f;      // cm
	float Radius = 0.f;     // cm, or half a width
	float Degrees = 0.f;
	float Speed = 0.f;      // cm per second
};

// Who stands there, for the arithmetic. The first three of part 7.2 of the design; the fourth is played.
enum class EGloamWickCase : uint8
{
	One,                    // a single large foe that stands
	Ring,                   // eight small ones that come from all sides, within 300
	Line,                   // six in a passage, 200 apart
	Count
};

namespace GloamWickWays
{
	FGloamWickWay Of(FName Id, int32 Rank);                    // ranks from 6 to 20 make a path a little better, beyond that only D grows
	void AddRows(TArray<FGloamPathInfo>& Rows);                // for the table in GloamPaths.cpp

	// How often a line passes a place, for One Long Line. It has to go well away and come back to count once more.
	int32 Passes(const TArray<FVector>& Way, const FVector& Spot, float HalfWidth);
	float LineShare(const FGloamWickWay& Way, int32 Foes);     // One Long Line: what each of so many foes takes, in D

	// One use of the path against one use of the old skill in the same time, both at this rank. 1: worth the same.
	// A rule of thumb, the same one for old and new; the bouts of part 7.3 are the real measure.
	float Worth(EGloamSpell Spell, int32 Path, int32 Rank, EGloamWickCase Case);
}
