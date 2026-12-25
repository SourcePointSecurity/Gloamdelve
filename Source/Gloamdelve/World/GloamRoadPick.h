// Dice that remember (8-A6), and the number of the next floor.
//
// A road has a number, and all its floors follow from it, its kind and how deep it lies. There are 262,144 numbers: 64 words in three
// places name them all (8-A8). Before a road is laid on the chart some road numbers are drawn, the
// forecast tells what each would hold, and the one with the fewest repeats of the last ten floors and the most new things is taken.
// The book is only read: the same road number gives the same five floors to every hero, so road words (8-A8) can hold it.
//
// Kept in the hero (RoadPlans), so what was offered is what comes.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamDiceSave.h"
#include "World/GloamForecast.h"

namespace GloamRoadPick
{
	inline constexpr int32 Numbers = 64 * 64 * 64;
	inline constexpr int32 FirstTries = 16;             // for a hero who has met nothing yet: all of them like the same roads, and the best of 64 would come from the same 7,700 for everybody (Ahead/Paper/dice/pool.py)
	inline constexpr int32 LoneTries = 512;             // for a floor of no road. With 64 of them 13.5 of 100 room middles stood on the floor before as well, with these 9.2; 5 ms
	inline constexpr int32 LeastTries = 64;             // road numbers that are looked at for each road
	inline constexpr int32 MostTries = 2000;            // and as many more as it takes until one has no repeat that should not be: with the tables of
	                                                    // round four nearly always one of the first 64, with the pasts of round five some hundreds
	inline constexpr int32 LastFloors = 10;             // repeats of these count

	int32 FloorOf(int32 RoadNumber, int32 Stretch, EGloamRoad Road, int32 Step);        // Step 1 to 5
	void ReadRoad(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road, int32 RoadNumber, TArray<GloamSeen::FFacts>& Out);

	// How good a road number is for this hero, seen from the book. Smaller is better.
	struct FWorth
	{
		float Worst = 0.f;                              // as in GloamSeen::FScore, over all its floors
		float Sum = 0.f;
		float Rest = 0.f;                               // repeats of the last ten floors, less what is new
		bool operator<(const FWorth& Other) const;
	};
	void Weigh(const FGloamSeen& Book, const TArray<GloamSeen::FFacts>& Floors, int32 Here, FWorth& InOut);       // adds the floor at Here, seen after those before it

	// Every road that lies on the chart gets a number, if it has none yet. Dice come from the hero, the stretch, the road and the
	// visits, so loading again rolls the same. Call it wherever GloamChart lays roads out. True: something was planned.
	// At a crossing the roads that were not taken are looked at again, because the hero has met other things since.
	bool Prepare(FGloamHeroSave& Hero, bool bCrossing = false, int32 Most = MostTries);
	// The best number of so many for one road, from this step on.
	int32 NumberFor(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road, int32 FromStep = 1, int32 Most = MostTries, int32* OutLooked = nullptr);
	const FGloamRoadPlan* PlanOf(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad Road);

	// The number of the floor that is made now. The one of the road when this floor is entered for the first time, otherwise the one of
	// 64 that repeats least (5-A2). Call it after FloorVisits was counted.
	int32 TakeFloor(FGloamHeroSave& Hero, const GloamForecast::FAsk& Ask);
	// The number the road has for a floor that lies ahead; 0 when there is none. For the plate of the exit (5-C1).
	int32 PlannedFloor(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road);
	// The hero stands on that floor now, however he got there: the number of the road is used up. True: there was one.
	bool Strike(FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road);
	// A floor of no road: the best of LoneTries numbers against the book.
	int32 LoneFloor(const FGloamHeroSave& Hero, const GloamForecast::FAsk& Ask);

	void Repair(FGloamHeroSave& Hero);
}
