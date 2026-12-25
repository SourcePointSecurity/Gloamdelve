// When a hero meets a part of the game for the first time: one list, so that no floor brings more than two new words, and no visit at
// the harbor either. The numbers in the lists of the parts (GloamFloorMenu, GloamBelow and others) come from here, or are held against
// this one by the test.
// Below counts the floor. At the harbor counts the deepest floor any hero of this player has stood on: a second hero finds everything
// open, and so does whoever has switched the hints for beginners off.
#pragma once

#include "CoreMinimal.h"

class UObject;

enum class EGloamFirst : uint8
{
	// Below.
	Bounty, Happening, Condition, TwoWays, Levels, Person, Boss, Powers, Letters, Trades, Watches, Weather, Crossing, Machine, SideDelve,
	LockedWing, Border, Trail, Fishing, Barge, Sunk, Walker, Shoal, Falling,
	// At the harbor.
	Stall, Forge, Chart, Company, LensBench, Errands, Contracts, Works, Tide, Practice, Vows,
	Count
};

namespace GloamFirsts
{
	inline constexpr int32 Most = 2;                // new words on one floor, or on one visit

	struct FRow
	{
		EGloamFirst Which;
		int32 Floor;
		bool bHarbor;
		const TCHAR* Word;                          // for the log
	};

	// The harbor is seen after floor 2 and then after each boss, so its floors are 1, 5, 10, 15, 20 and 25.
	inline constexpr FRow Rows[] =
	{
		{ EGloamFirst::Bounty, 1, false, TEXT("the task of a floor") },
		{ EGloamFirst::Happening, 2, false, TEXT("a happening") },
		{ EGloamFirst::Condition, 2, false, TEXT("the state of a region") },
		{ EGloamFirst::TwoWays, 3, false, TEXT("several hatches") },
		{ EGloamFirst::Levels, 4, false, TEXT("two levels") },
		{ EGloamFirst::Person, 4, false, TEXT("somebody who needs help") },
		{ EGloamFirst::Boss, 5, false, TEXT("a boss") },
		{ EGloamFirst::Powers, 6, false, TEXT("the three powers") },
		{ EGloamFirst::Letters, 6, false, TEXT("a commission") },
		{ EGloamFirst::Trades, 7, false, TEXT("the places of the trades") },
		{ EGloamFirst::Watches, 7, false, TEXT("the four watches") },
		{ EGloamFirst::Weather, 8, false, TEXT("open sky and weather") },
		{ EGloamFirst::Crossing, 8, false, TEXT("a crossing") },
		{ EGloamFirst::Machine, 9, false, TEXT("a great machine") },
		{ EGloamFirst::SideDelve, 9, false, TEXT("a side delve") },
		{ EGloamFirst::LockedWing, 11, false, TEXT("a locked wing") },
		{ EGloamFirst::Border, 11, false, TEXT("a border of two regions") },
		{ EGloamFirst::Trail, 12, false, TEXT("a trail") },
		{ EGloamFirst::Fishing, 12, false, TEXT("a pool to fish in") },
		{ EGloamFirst::Barge, 13, false, TEXT("the barge") },
		{ EGloamFirst::Sunk, 13, false, TEXT("a sunk level") },
		{ EGloamFirst::Walker, 14, false, TEXT("the long walker") },
		{ EGloamFirst::Shoal, 14, false, TEXT("a shoal") },
		{ EGloamFirst::Falling, 16, false, TEXT("the falling floor") },
		{ EGloamFirst::Stall, 1, true, TEXT("Marrow's stall") },
		{ EGloamFirst::Forge, 1, true, TEXT("Bram's forge") },
		{ EGloamFirst::Chart, 5, true, TEXT("the chart of roads") },
		{ EGloamFirst::Company, 5, true, TEXT("the house and its people") },
		{ EGloamFirst::LensBench, 10, true, TEXT("Pell's lens bench") },
		{ EGloamFirst::Errands, 10, true, TEXT("the errands of the five") },
		{ EGloamFirst::Contracts, 15, true, TEXT("Orla's contracts") },
		{ EGloamFirst::Works, 15, true, TEXT("the board and what the harbor builds") },
		{ EGloamFirst::Tide, 20, true, TEXT("the tides") },
		{ EGloamFirst::Practice, 20, true, TEXT("the practice raft") },
		{ EGloamFirst::Vows, 25, true, TEXT("a vow at the bell") },
	};
	static_assert(UE_ARRAY_COUNT(Rows) == static_cast<int32>(EGloamFirst::Count), "One row for each");

	constexpr int32 Floor(EGloamFirst Which) { return Rows[static_cast<int32>(Which)].Floor; }

	// Harbor: has its time come? True for heroes that are not kept (tours, the daily floor), and when the hints are off.
	bool IsHere(const UObject* WorldContext, EGloamFirst Which);
	// Below, for parts that have no list of their own: the same exceptions.
	bool IsDue(const UObject* WorldContext, EGloamFirst Which, int32 OnFloor);
}
