// The sixteen skill paths of the Harrier: their numbers and the arithmetic that holds them in the band of Docs/DESIGN_V4.md, 7.1.
// What happens in the world is in Hero/GloamPathsHarrier.*, and it reads every number from Of. So a number is changed here only.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamPaths.h"

// D is the damage of the old skill at the same rank, lenses and gear included; W is weapon damage. What a field means for a path
// that uses it in its own way stands beside its row in GloamPathsHarrier.cpp.
struct FGloamHarrierWay
{
	float Main = 1.f;       // the blow of the path, in D
	float Side = 0.f;       // its second kind of blow, in D
	float Third = 0.f;      // and a third one, in D
	float Weapon = 0.f;     // in W
	float Burn = 0.f;       // in W, each half second
	int32 Count = 1;        // bolts, birds, blows, sparks
	float Seconds = 0.f;    // how long it lasts
	float Every = 0.f;      // seconds between two blows
	float Hold = 0.f;       // seconds a foe is held, pinned or staggered
	float Rest = 0.f;       // seconds until a part of it works again
	float Reach = 0.f;      // cm
	float Radius = 0.f;     // cm
	float Speed = 0.f;      // cm per second
	float Growth = 0.f;     // share added for each hit before
	float Most = 0.f;       // and the most of it
};

// Who stands there, for the arithmetic. As in part 7.2 of the design, without the group of foes that thinks.
enum class EGloamHarrierCase : uint8
{
	One,                    // a single large foe that stands
	Ring,                   // eight small ones that come from all sides, within 300
	Line,                   // six in a passage, 200 apart
	Count
};

namespace GloamHarrierWays
{
	// Learned: points in the skill without gear; every rank above 6 makes a path a little better. Rank: with gear, for the gain of rank 10.
	FGloamHarrierWay Of(FName Id, int32 Learned, int32 Rank);

	void AddRows(TArray<FGloamPathInfo>& Rows);                // for the table in GloamPaths.cpp

	float DrawShare(const FGloamHarrierWay& Way, float Drawn);     // Long Draw: damage of a shot, in D. Drawn: 0 a tap, 1 full
	float BehindShare(const FGloamHarrierWay& Way, int32 Place);   // Long Draw: what the foe at this place in the line takes of it, the first is 0
	float RowShare(const FGloamHarrierWay& Way, int32 Before);     // Running Shots, Threaded Volley: 1 and more, after so many hits

	// One use of the path against one use of the old skill in the same time, both at this rank. 1: worth the same.
	// Not for Smoke Lamp, whose old form does no harm before rank 10: see SmokeWorth.
	float Worth(EGloamSpell Spell, int32 Path, int32 Rank, EGloamHarrierCase Case);
	float SmokeWorth(int32 Path, int32 Rank, EGloamHarrierCase Case);     // in W, for one lamp; 0 is the old skill
}
