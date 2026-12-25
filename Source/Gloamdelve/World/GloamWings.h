// What a finished floor gets on top: doors in its passages, a wing behind a lock, a short cut that opens from the far side,
// a quiet room with a fire, and the place of the door to a side delve. Pure: no world, no actors, and not one cell of the
// layout changes, so everything that was promised about the floor still holds. Round five, 5-C4, 5-C5 and 5-E3.
#pragma once

#include "GloamLayout.h"

// A mouth of a passage: one to three edges side by side, in the caves up to five, all between a cell of Inside and one of Outside.
struct FGloamDoorway
{
	TArray<FIntPoint> Inside;               // cells of the room
	TArray<FIntPoint> Outside;              // the cells next to them
	int32 Room = INDEX_NONE;                // the room Inside belongs to
	int32 Beyond = INDEX_NONE;              // region on the other side: below Rooms.Num() a room, else a passage
	int32 Width() const { return Inside.Num(); }
	FIntPoint Way() const { return Outside[0] - Inside[0]; }
};

enum class EGloamDoorUse : uint8
{
	Plain,          // opens by walking into it
	Lock,           // of the wing: needs what FGloamWing::Key says
	OneWay          // opens from one side only: a short cut
};

struct FGloamDoorPlan
{
	FGloamDoorway At;
	EGloamDoorUse Use = EGloamDoorUse::Plain;
	bool bOpensFromInside = true;           // OneWay only: which side holds the bolt
	int32 Saves = 0;                        // OneWay only: cells of way that are gone once it is open
};

enum class EGloamWingKey : uint8 { Carried, CarriedByElite, Lever, Bell, Count };

struct FGloamWing
{
	TArray<int32> Rooms;                    // two to five; empty: no wing
	EGloamWingKey Key = EGloamWingKey::Lever;
	FIntPoint KeyCell = FIntPoint(-1, -1);  // outside the wing, always to be reached
	int32 KeyRoom = INDEX_NONE;
	FIntPoint Prize = FIntPoint(-1, -1);    // the cell of its chest, as deep in it as there is one
	bool IsValid() const { return Rooms.Num() > 0; }
};

struct FGloamExtras
{
	int32 Seed = 0;
	TArray<FGloamDoorPlan> Doors;           // the number of a door is its place in this list: that is what a save keeps
	FGloamWing Wing;
	int32 RestRoom = INDEX_NONE;
	FIntPoint RestCell = FIntPoint(-1, -1);
	int32 SideRoom = INDEX_NONE;
	FIntPoint SideCell = FIntPoint(-1, -1);     // the door, well or boat stands here
	FIntPoint SideWall = FIntPoint(0, 0);       // towards the wall behind it
	TArray<FIntPoint> Keep;                 // no furniture on these
	TArray<FIntPoint> Needed;               // cells nobody may be kept from: start, hatch, shrine, event
	TArray<FIntPoint> Standing;             // cells of the clues of the past: taken, but one of them may well lie behind a lock, since every lock opens

	const FGloamDoorPlan* Lock() const { return Doors.FindByPredicate([](const FGloamDoorPlan& Door) { return Door.Use == EGloamDoorUse::Lock; }); }
	const FGloamDoorPlan* ShortCut() const { return Doors.FindByPredicate([](const FGloamDoorPlan& Door) { return Door.Use == EGloamDoorUse::OneWay; }); }
};

// Which extras a floor asks for. The floor menu (5-A2) may fill this in; by itself Roll does.
struct FGloamExtraWish
{
	bool bDoors = true;
	bool bWing = false;
	bool bShortCut = false;                 // a wing with two mouths always has one
	bool bRest = false;
	bool bSide = false;
	bool bEvent = true;                     // something of an event stands on Layout.EventCell
	bool bLamps = true;                     // and on the three LampCells (Lamp Vigil, Cartographer)
	TArray<int32> Loud;                     // rooms in which nobody would sit down: a machine at work, water, oil, ice, a barricade. Only when nothing else is there
	int32 NoRest = INDEX_NONE;              // the room of the great sight: never there
};

namespace GloamWings
{
	inline constexpr int32 LeastRooms = 2;          // of a wing
	inline constexpr int32 GoodRooms = 3;           // smaller ones only where no other finds its place
	inline constexpr int32 MostRooms = 5;
	inline constexpr int32 MostMouths = 4;          // one gets the lock, the others are bolted from within
	inline constexpr int32 LeastSaved = 10;         // cells
	inline constexpr int32 MostSaved = 45;          // more than this and half the floor hangs on one bolt; only when nothing else is there
	inline constexpr int32 LongestDetour = 14;      // cells the way to the hatch may grow while a short cut is still shut
	inline constexpr int32 KeyNear = 6;             // steps from the lock to its key at least, so that it is a small errand
	inline constexpr float WingShare = 0.40f;       // of all floors, bosses counted
	inline constexpr float MostAsked = 0.90f;       // chance of the wish at most, whatever the shape
	inline constexpr float RestShare = 0.25f;
	inline constexpr float SideShare = 0.35f;
	inline constexpr int32 WingFrom = 3;
	inline constexpr int32 RestFrom = 2;
	inline constexpr int32 SideFrom = 4;
	inline constexpr float DoorShare = 0.25f;       // of the passages of a floor
	inline constexpr int32 DoorHazard = 2;          // cells between a door and any hazard, at least

	float WingFits(EGloamFloorStyle Style);         // share of the floors of a shape where a wing finds its place
	// Always the same for one seed, floor and style. RestShareNow: from round six on every plain floor has a rest room, then 1.
	FGloamExtraWish Roll(int32 Seed, int32 Floor, EGloamFloorStyle Style, float RestShareNow = RestShare);

	// Never fails; whatever finds no fitting place is left out.
	FGloamExtras Make(const FGloamLayout& Layout, const FGloamExtraWish& Wish, int32 Seed);

	TArray<int32> Regions(const FGloamLayout& Layout, int32& OutCount);     // one number per cell: its room, or a passage counted after the rooms
	TArray<FGloamDoorway> Doorways(const FGloamLayout& Layout);
	// Steps with some doors shut. INDEX_NONE where there is no way.
	TArray<int32> Steps(const FGloamLayout& Layout, const FIntPoint& From, const TArray<const FGloamDoorway*>& Shut);

	// Empty when every promise is kept, otherwise the first broken one.
	FString Check(const FGloamLayout& Layout, const FGloamExtras& Extras);
	const TCHAR* KeyName(EGloamWingKey Key);
}
