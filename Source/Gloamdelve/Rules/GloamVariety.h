// The variety meter: how often things come again on one walk, and how different two walks are.
// Grown from the test NoTwoWaysDownAreAlike of round three; asked for by 5-A2, 8-A6 and 9-E4.
//
// A walk is a row of floors, a floor is a set of facts (GloamSeen::FFact: a list and a row of it). The meter knows no list by name,
// so whoever adds a list in a later round only has to put its rows into the walks. Pure: no world, no actors.
#pragma once

#include "CoreMinimal.h"
#include "Rules/GloamSeen.h"

namespace GloamVariety
{
	struct FFloor
	{
		int32 Floor = 0;
		uint32 Plan = 0;                                // a print of the floor plan; 0: not made
		TArray<GloamSeen::FFact> Facts;

		bool Has(FName List, FName Row) const;
		bool HasList(FName List) const;
	};
	struct FWalk { TArray<FFloor> Floors; };

	// ---- One walk, floor after floor. Several rows of one list count one by one. What a rule puts there (FFact::bFixed: the bench on
	// the first floor of a stretch) is no repeat, but what comes after it may be one.
	struct FAgain
	{
		FName List;
		int32 Rows = 0;                                 // met in all, from the second floor that has the list on
		int32 Last = 0;                                 // of them met on the last floor that had this list
		int32 LastTwo = 0;                              // or on the one before
		int32 LastFour = 0;
		int32 LastEight = 0;

		float ShareLast() const { return Rows > 0 ? static_cast<float>(Last) / Rows : 0.f; }
		float ShareTwo() const { return Rows > 0 ? static_cast<float>(LastTwo) / Rows : 0.f; }
		float ShareFour() const { return Rows > 0 ? static_cast<float>(LastFour) / Rows : 0.f; }
		float ShareEight() const { return Rows > 0 ? static_cast<float>(LastEight) / Rows : 0.f; }
	};
	TArray<FAgain> Again(TConstArrayView<FWalk> Walks);

	// How many floors of a walk have a face the same hero has seen before. The face: all rows of these lists together.
	int32 SameFace(TConstArrayView<FWalk> Walks, TConstArrayView<FName> Face, int32* OutFloors = nullptr);
	// How many walks begin like an earlier one: the same faces on the first floors, or the same floor plans.
	int32 SameStart(TConstArrayView<FWalk> Walks, TConstArrayView<FName> Face, int32 Floors);
	int32 SamePlans(TConstArrayView<FWalk> Walks);

	// ---- Two walks.
	// 9-E4: how much two walks share, held side by side floor by floor. A list counts on every floor where one of the two has it: with
	// the rows both have there, against the rows of the one that has fewer. 0: nothing alike, 1: the same walk.
	float Shared(const FWalk& A, const FWalk& B, TConstArrayView<FName> Lists);
	struct FPairs { int32 Count = 0; float Average = 0.f; float Most = 0.f; float Least = 1.f; };
	FPairs SharedByPairs(TConstArrayView<FWalk> Walks, TConstArrayView<FName> Lists);       // each walk against the next one
	// 8: two roads side by side, floor by floor. In how many of these lists do they differ on at least half of the floors?
	int32 Differ(const FWalk& A, const FWalk& B, TConstArrayView<FName> Lists);

	// ---- The tables: does everything come, and as often as it should?
	struct FShare
	{
		FName List;
		FName Row;
		int32 Met = 0;
		float Is = 0.f;                                 // of all rows of the list that were met
		float Should = 0.f;                             // the same in walks whose floors were not chosen

		float Times() const { return Should > 0.f ? Is / Should : 0.f; }
		bool IsTooOften() const { return Is > Should * 2.f; }
		bool IsTooSeldom() const { return Is < Should * 0.5f; }
	};
	// Plain: walks over the same floors that took the first number that came. Rows that come nowhere are only known if Plain met them.
	// Rows with fewer than Least meetings in Plain are left out of the judgement: chance alone would name them.
	TArray<FShare> Shares(TConstArrayView<FWalk> Walks, TConstArrayView<FWalk> Plain, int32 Least = 40);

	// ---- For people.
	FString Table(TConstArrayView<FWalk> Walks, TConstArrayView<FWalk> Plain);     // what comes too often or too seldom, worst first
	FString ToCsv(TConstArrayView<FWalk> Walks);        // walk,floor,plan,list,row; read by Ahead/Paper/dice
}
