// The Rootwell, round five, 5-B4: which mouths of passages get a root door, which of them are shut in which turn, the short passages
// that are dug so that there is always another way, and the numbers of its hazards. Pure: no world, no actors.
//
// The one promise: no turn of the doors ever cuts anybody off. A door may only shut while its two sides still hang together on
// their own level, with every lock and bolt of the floor shut as well. Whoever opens a lock later only adds ways, so nothing that
// was promised here can be broken by it, and any part of a turn (a door that waits for somebody to step out of it) is as good as
// the whole.
#pragma once

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamTypes.h"
#include "GloamWings.h"

namespace GloamRootwell
{
	// ---- Doors
	inline constexpr int32 MostDoors = 10;          // on one floor
	inline constexpr int32 MostOnLevel = 4;
	inline constexpr int32 WidestDoor = 3;          // cells; one frame stands in each
	inline constexpr int32 Turns = 20;              // half an hour; after that the same ones come again
	inline constexpr float ShutShare = 0.5f;        // of the doors, at most
	inline constexpr float WarShare = 0.7f;
	inline constexpr int32 NearHazard = 2;          // cells between a door and any hazard, at least
	inline constexpr float CloseSeconds = 0.9f;
	inline constexpr float OpenSeconds = 1.1f;
	inline constexpr float FrameWide = 400.f;       // of SM_RootDoor
	inline constexpr float FrameHigh = 318.f;
	inline constexpr float FrameThick = 90.f;
	inline constexpr float Opening = 220.f;
	inline constexpr float HalfOut = 105.f;         // how far each half slides aside
	inline constexpr float WallOut = 20.f;          // from the edge of the cell to the middle of the wall, as in GloamFloorBuilder

	// ---- Passages through the earth
	inline constexpr int32 LongestDig = 6;          // cells
	inline constexpr int32 LeastRound = 8;          // steps the two ends were apart before, or it would be no way of its own
	inline constexpr int32 MostDigs = 2;            // on one level

	// ---- The root loop: it feels a foot, draws together and holds it
	inline constexpr float LoopFeels = 62.f;
	inline constexpr float LoopReach = 80.f;
	inline constexpr float LoopWarn = 0.75f;
	inline constexpr float LoopHolds = 0.8f;
	inline constexpr float LoopRests = 6.f;         // from the moment it lets go
	inline constexpr float LoopShare = 0.45f;       // of a hazard's blow

	// ---- The tap root: it comes down by itself, now and then
	inline constexpr float TapReach = 125.f;
	inline constexpr float TapWarn = 1.0f;
	inline constexpr float TapFirst = 7.f;
	inline constexpr float TapLast = 12.f;
	inline constexpr float TapStands = 0.9f;
	inline constexpr float TapLeaves = 0.6f;
	inline constexpr float TapShare = 1.5f;
	inline constexpr float TapPush = 380.f;
	inline constexpr float TapHigh = 640.f;
	inline constexpr float Apart = 360.f;           // a loop holds nobody where a tap root is about to strike, and the other way round

	enum class EHazard : uint8 { Loop, Tap };
	EHazard HazardAt(int32 Seed, int32 Index);      // two loops for each tap root, one of each at least among the first three

	// ---- Buds, only while the region is in bud
	inline constexpr int32 MostBuds = 14;
	inline constexpr float BudReach = 95.f;
	inline constexpr double BudSide = 118.0;        // from the middle of its cell towards the wall
	TArray<FVector> Buds(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FGloamFlowGrid& Grid, int32 Seed);

	// ---- The well
	enum class EDraw : uint8 { Filings, Heartroot, Tonic, Find, Guests, Count };
	inline constexpr int32 Draws = 3;               // a drought leaves one
	EDraw DrawAt(int32 Seed, int32 Number);         // never the same one twice on a floor, and never guests first

	// ---- Planning
	// Whether this floor has root doors at all.
	bool HasDoors(const FGloamFloorInfo& Info);

	// Digs short passages until two doors can be shut at once on every level, if the ground allows it. Every promise of the layout
	// still holds afterwards, or the digging is taken back. Returns how many there are.
	int32 Dig(FGloamLayout& Layout, int32 Seed);

	// Whether the two sides of the door still hang together while it is shut. The grid ends as it began, but its steps do not.
	bool MayShut(FGloamFlowGrid& Grid, const FGloamDoorway& Door);
	void Gate(FGloamFlowGrid& Grid, const FGloamDoorway& Door, bool bShut);

	// The mouths that get a door. Grid: the floor, with or without furniture. Extras: its other doors, locks and quiet room, or null.
	// The locks and bolts are shut in the grid while this looks, and left as they were.
	TArray<FGloamDoorway> Choose(const FGloamLayout& Layout, const FGloamExtras* Extras, FGloamFlowGrid Grid, int32 Seed);

	// One bit for each door and turn: shut. Doors must all pass MayShut by themselves. Grid: the floor as it is played, locks shut.
	TArray<uint32> Order(const TArray<FGloamDoorway>& Doors, FGloamFlowGrid Grid, int32 Seed, float Share);

	// How many doors of one level can be shut at the same time, at least. For Dig and the tests.
	int32 ShutAtOnce(const FGloamLayout& Layout, int32 Level);

	// Empty when no turn cuts anything, else what is wrong. Counts by itself and trusts nothing of the above.
	FString Check(const FGloamLayout& Layout, const FGloamExtras* Extras, const TArray<FGloamDoorway>& Doors, const TArray<uint32>& Shut);
}
