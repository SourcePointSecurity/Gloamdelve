// Floors with two or three levels (round five, 5-D1). Pure layout code: no world, no actors.
// The levels do NOT lie above each other. They lie beside each other in the one grid, with solid rock between them that is wider
// than the camera can see across, so the grid, the builder, the navmesh, every spell and every foe go on working in the plane.
// "Up" and "down" exist only in the links between the levels, in what they are called, and on the map.
// On since round five. With Gloam.Trial.Levels at 0 every floor is flat, does not change by a single cell, and no dice are rolled.
#pragma once

#include "GloamTypes.h"
#include "GloamLayoutNotes5.h"
#include "Math/RandomStream.h"
#include "Templates/Function.h"

struct FGloamRoom;
struct FGloamLayout;

// The ways between two levels. Not saved.
enum class EGloamLink : uint8
{
	Stair,          // both ways, for everybody
	Ladder,         // both ways, but nothing large
	Hole,           // down only, nothing large; what falls in lands below
	Lift,           // both ways, but it is at one end only and changes ends by itself
	Count
};

// What is different on one level of a floor. Plain on most.
enum class EGloamLevelAir : uint8 { Plain, Dim, Crowded, Still, Count };

struct FGloamLevelLink
{
	EGloamLink Kind = EGloamLink::Stair;
	int32 Upper = 0;                        // levels; the smaller number lies higher
	int32 Lower = 1;
	FIntPoint Top = FIntPoint(-1, -1);      // the open cells where one stands to use it and where one arrives
	FIntPoint Foot = FIntPoint(-1, -1);
	FIntPoint TopWay = FIntPoint(0, 0);     // from the mouth to the closed side it leans on; for a hole from Top to the shaft
	FIntPoint FootWay = FIntPoint(0, 0);    // none below a hole: there one lands in the open
	int32 TopRoom = INDEX_NONE;
	int32 FootRoom = INDEX_NONE;

	bool GoesUp() const { return Kind != EGloamLink::Hole; }
	FIntPoint Shaft() const { return Kind == EGloamLink::Hole ? Top + TopWay : FIntPoint(-1, -1); }     // the closed cell of a hole
	int32 LevelAt(bool bTop) const { return bTop ? Upper : Lower; }
	const FIntPoint& Mouth(bool bTop) const { return bTop ? Top : Foot; }
	const FIntPoint& Way(bool bTop) const { return bTop ? TopWay : FootWay; }
};

struct FGloamLevel
{
	FIntPoint Low = FIntPoint(0, 0);        // the box around its open cells. Shut side rooms may stick out of it by a few cells
	FIntPoint High = FIntPoint(-1, -1);
	EGloamFloorStyle Style = EGloamFloorStyle::Rings;      // the recipe it was carved with; the walls follow the floor's own style
	EGloamShape5 Shape = EGloamShape5::None;               // what stands there; None: one of the two of round four, or an unknown one
	EGloamLevelAir Air = EGloamLevelAir::Plain;
	int32 Rooms = 0;
};

// Empty for a flat floor, which is every floor while the switch is at 0.
struct FGloamLevelPlan
{
	TArray<FGloamLevel> Levels;             // from the highest to the lowest
	TArray<FGloamLevelLink> Links;

	bool IsFlat() const { return Levels.Num() < 2; }
	int32 Num() const { return FMath::Max(1, Levels.Num()); }
	int32 LevelOf(const FIntPoint& Cell) const;                         // the nearest box; 0 on a flat floor
	bool IsSame(const FIntPoint& A, const FIntPoint& B) const { return LevelOf(A) == LevelOf(B); }
	bool IsMouth(const FIntPoint& Cell, int32 Reach = 0) const;         // of any link; the shaft of a hole counts too
	bool HasShaftIn(int32 Room) const;                                  // a hole in this room: nothing large may be built there
	EGloamLevelAir AirAt(const FIntPoint& Cell) const;
};

// What one level is like, for whoever spreads foes, lamps and chests over the floor.
struct FGloamAirRow
{
	const TCHAR* Name;
	float PackShare;                        // weight of its cells when foes are spread out
	float LightShare;                       // of the strength of its lamps
	float ChestShare;                       // weight of its rooms when chests are given out
};

namespace GloamLevels
{
	inline constexpr int32 MostLevels = 3;
	inline constexpr int32 LeastFloor = 4;          // two levels from here on
	inline constexpr int32 DeepFloor = 16;          // three from here on
	inline constexpr float FloorShare = 0.4f;       // of the floors that may have levels at all
	inline constexpr int32 LeastRooms = 5;          // on one level
	inline constexpr int32 MostRooms = 10;
	inline constexpr int32 Gap = 10;                // closed cells between two levels: 40 m, the camera sees 13 to its corners

	// 1 for a flat floor, else 2 or 3. Rolled from the floor's seed alone, so loading again changes nothing.
	// The Rootwell always has three: climbing down is what it is about.
	int32 CountFor(int32 Seed, int32 Floor, EGloamFloorStyle Style, EGloamBiome Biome = EGloamBiome::Count);

	// True where a floor has levels whatever its shapes are: in the Rootwell, and while a test or the console asks for them.
	bool MustHave(EGloamBiome Biome);

	// Carves one level on an empty sheet of MaxSide x MaxSide. May change the style when another shape takes over. Shape comes in as the one
	// that this level has to have, None for any, and goes out as the one it got. No rooms: these dice gave nothing.
	using FCarveLevel = TFunctionRef<void(FRandomStream& Rng, EGloamFloorStyle& Style, EGloamShape5& Shape, int32 Target, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms)>;

	// The one place where GloamLayouts::Make asks for the ground. Carves Count levels and lays them beside each other on Cells. Between them
	// stands a fence of Blocked cells, so that shut side rooms cannot grow across; Settle takes it away again. False: try again.
	// Promised: the shapes on the plate of the hatch, each for a level of its own.
	bool Draw(int32 Count, FRandomStream& Rng, int32 Target, EGloamFloorStyle Style, TConstArrayView<EGloamShape5> Promised, FCarveLevel Carve,
		TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms, FGloamLevelPlan& Plan);
	void Settle(TArray<EGloamCell>& Cells, const FGloamLevelPlan& Plan);
	void Follow(FGloamLevelPlan& Plan, const FIntPoint& Shift);         // the sheet has been cropped

	// After the crop: the links first, then start, hatch, event, lamps and shrine. False when no fair choice exists.
	bool PickLinks(FGloamLayout& Layout, FRandomStream& Rng);
	bool PickRooms(FGloamLayout& Layout, FRandomStream& Rng);

	// Steps from one cell to every other, links included (each counts as LinkSteps). INDEX_NONE where there is no way.
	inline constexpr int32 LinkSteps = 2;
	TArray<int32> Distances(const FGloamLayout& Layout, const FIntPoint& From);

	// The next cell to walk to on the shortest way over the links, for whatever shows the hero the way. With no link on the way Link is
	// INDEX_NONE and the result is To itself; else the result is the mouth on this level and bTop tells which end that is.
	FIntPoint FirstGoal(const FGloamLayout& Layout, const FIntPoint& From, const FIntPoint& To, int32& Link, bool& bTop);

	// One open cell on every level but the one of Start. FGloamFlowGrid::IsWhole begins from all of them.
	TArray<FIntPoint> Roots(const FGloamLayout& Layout);

	// Closed areas you can walk all the way round without leaving the level, added up. The rim of a hole does not count.
	int32 CountLoops(const FGloamLayout& Layout, int32 Level);

	// Empty when the levels keep every promise, otherwise the first broken one. Empty for a flat floor.
	FString Check(const FGloamLayout& Layout);

	const TCHAR* LinkName(EGloamLink Kind);
	const FGloamAirRow& Air(EGloamLevelAir Which);
	// How often something goes on a list whose entries are drawn from: 1.6 is once or twice, 0.5 now and then. Rolls no dice for a share
	// of 1, so nothing changes on a flat floor.
	int32 TimesOf(float Share, FRandomStream& Rng);

	// For the tests and for floors that insist: every floor made in its life has this many levels, whatever the console says.
	struct FForce
	{
		explicit FForce(int32 Count);
		~FForce();
		FForce(const FForce&) = delete;
		FForce& operator=(const FForce&) = delete;

	private:
		int32 Before;
	};

	// ---------------------------------------------------------------- Who comes after the hero

	inline constexpr float FollowReach = 900.f;     // from the hero, at the moment of leaving
	inline constexpr int32 MostFollowers = 6;
	inline constexpr float FollowSoon = 0.8f;       // the first one is never earlier
	inline constexpr float FollowLate = 2.f;        // the last one is never later
	inline constexpr float FollowApart = 0.2f;      // between two, so that they do not arrive as one lump
	inline constexpr float LargeRadius = 57.f;      // a wider body takes the stair or stays: Lantern Crab, Rust Boar, Shutterback, Dreamcalf
	inline constexpr float ArriveStun = 0.45f;      // a foe that has just arrived cannot strike for this long
	inline constexpr float LiftEvery = 12.f;        // the lift changes ends

	struct FFollower
	{
		int32 Id = 0;                       // of the caller
		float Far = 0.f;                    // from the mouth, cm
		float Speed = 300.f;
		float Radius = 34.f;
		bool bWilling = true;               // awake, on its feet, no boss, not rooted, not under ground
	};
	struct FOrder
	{
		int32 Id = 0;
		float Delay = 0.f;                  // seconds after the hero has left
	};
	bool MayUse(EGloamLink Kind, bool bDown, float Radius);
	TArray<FOrder> PlanFollow(const TArray<FFollower>& Near, EGloamLink Kind, bool bDown);

	// Where the lift is. It starts at the top and stays at each end for LiftEvery seconds. Left: until it moves.
	bool IsLiftAtTop(float Clock, float* Left = nullptr);
	float TravelSeconds(EGloamLink Kind);   // from the button until the hero may act again; never above 1
}
