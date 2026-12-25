// Pure floor layouts: no world, no actors. The same seed, style and floor always give the same result.
// Private to package 5.
#pragma once

#include "GloamLevels.h"
#include "GloamTypes.h"
#include "GloamLayoutNotes5.h"
#include "Math/RandomStream.h"
#include "World/GloamFloorPlan.h"

// What a room is built around. The builder dresses each in the pieces of the biome.
enum class EGloamRoomSet : uint8
{
	None,
	Statues,        // tall figures in pairs along the walls
	Shelves,        // rows with lanes between them
	Row,            // large machines side by side on the far wall
	Maze,           // short walls in a pattern, with many ways through
	Ring,           // tall pieces in a circle around the middle
	Machine,        // one great thing in the middle
	Bridge,         // a chasm with one or two crossings; the only one that changes the cells
	Shrine,
	Nest,           // heaps, clutter and things to break
	Pool,           // shallow water
	Colonnade,      // pillars
	Store,          // a closet packed with crates
	// Version three. GloamSetPieces plans them; most have something in them that works.
	Whale,          // a skull and a row of ribs to walk through
	TiltRaft,       // a raft that rocks in a pool
	Lift,           // a deck that goes up with a lever and comes back with company and a chest
	TurnLight,      // a slow beam that dazzles what it finds
	Theatre,        // stage, seats and a chandelier on a rope
	FrozenFountain,
	Fountain,       // one drink
	OrganLoft,      // one chord
	GearHall,       // gears on the wall, a valve, steam
	BookTowers,     // they fall over when struck
	PressRoom,
	PumpHall,
	InkVats,        // spill when struck
	GlobeRoom,      // shows the way to the hatch
	DiveStore,
	AnchorYard,
	ChandelierHall,
	BarrelRun,      // barrels that roll away from a blow
	OilStore,       // barrels that burn
	VoltBath,       // water, and a coil that puts volt into it
	ValveRoom,
	IceHouse,       // something may be inside the ice
	LanternWalk,
	MirrorHall,
	// Round four, planned by GloamRegionRooms. Bellglass Town first, then The Sleeper. One of each on a floor at most.
	Carousel,       // turns once and throws out whoever stands beside it
	ClockTower,     // its chain stops the clockwork
	PostTubes,      // from here to another room in less than a second
	TinOrchestra,   // a stage, a key, and everybody comes
	SleepingHeart,  // a blow, and it beats
	NerveHarp,      // one stroke tells what is hidden
	SwallowedFerry, // its horn still works
	DreamPool,      // somebody looks back
	// Round five. The Salt Stair, then the Rootwell: GloamSaltRooms and GloamRootRooms plan them.
	StrandedShip,   // a hull to walk through
	SaltMill,
	SaltPans,
	DigSite,
	RootStair,
	WellMouth,
	SapPress,
	Count
};

enum class EGloamShape4 : uint8;            // GloamLayoutShapes4.h

struct FGloamRoom
{
	FIntPoint Centre = FIntPoint(-1, -1);   // always an open cell with open neighbours, except in the arena approach
	TArray<FIntPoint> Cells;
	bool bHub = false;                      // the walk around the central well: no start, exit or event here
	EGloamRoomSet Set = EGloamRoomSet::None;
};

// A side room that is shut when the floor starts. Its cells are Void in the layout until OpenNook is called, so nothing
// that walks, looks or spawns by the grid can find it early.
struct FGloamNook
{
	FIntPoint Door = FIntPoint(-1, -1);     // the open cell in front of it
	FIntPoint Throat = FIntPoint(-1, -1);   // the one cell between that and the nook; the wall to break is on their shared side
	FIntPoint Centre = FIntPoint(-1, -1);
	TArray<FIntPoint> Cells;                // without the throat

	bool IsValid() const { return Cells.Num() > 0; }
	bool Holds(const FIntPoint& C) const { return IsValid() && (C == Throat || Cells.Contains(C)); }
};

struct FGloamLayout
{
	int32 Seed = 0;
	int32 Floor = 1;
	EGloamFloorStyle Style = EGloamFloorStyle::Rings;
	EGloamShape4 Shape = static_cast<EGloamShape4>(0);     // one of the shapes of round four, 0 for none: only the name on the banner asks
	FGloamShapeNotes Notes;                 // round five: which shapes these are, and what lies where
	TArray<FGloamCut> Cuts;                 // corners with a slanted wall; empty while Gloam.Trial.Slants is off
	int32 Width = 0;                        // cropped to the carved area plus one closed cell on every side
	int32 Height = 0;
	TArray<EGloamCell> Cells;
	TArray<FGloamRoom> Rooms;
	FIntPoint Start = FIntPoint(-1, -1);
	FIntPoint Exit = FIntPoint(-1, -1);
	int32 StartRoom = INDEX_NONE;
	int32 ExitRoom = INDEX_NONE;
	FIntPoint EventCell = FIntPoint(-1, -1);   // the middle of the best room for an event; none in the arena
	TArray<FIntPoint> LampCells;               // three rooms for the Lamp Vigil; the first is EventCell
	FIntPoint GateInside = FIntPoint(-1, -1);  // arena only: the gate stands between these two cells
	FIntPoint GateOutside = FIntPoint(-1, -1);
	FIntPoint BossCell = FIntPoint(-1, -1);
	TArray<FIntPoint> ChestCells;           // one at least, on every floor
	FIntPoint ShrineCell = FIntPoint(-1, -1);  // none on some floors
	TArray<FIntPoint> HazardCells;          // each has eight open cells around it that stay clear, so all can be walked round
	TArray<FGloamNook> Secrets;
	FGloamNook Vault;                       // a place for the Sunken Vault; only built when that event runs
	int32 Tries = 0;
	FGloamLevelPlan Levels;                 // round five: empty on a flat floor
	bool bPlain = false;                    // the fixed layout that is used when every try failed
	FGloamFloorPlan Ways;                   // round five: hatches, state of the region, clues; filled by GloamFloorPlans::Shape

	bool InGrid(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height; }
	EGloamCell At(const FIntPoint& C) const { return InGrid(C) ? Cells[C.Y * Width + C.X] : EGloamCell::Void; }
	bool IsOpen(const FIntPoint& C) const
	{
		const EGloamCell Cell = At(C);
		return Cell == EGloamCell::Room || Cell == EGloamCell::Passage;
	}
};

namespace GloamLayouts
{
	inline constexpr int32 MaxSide = GloamConst::MaxGrid;
	inline constexpr int32 MaxTries = 12;
	inline constexpr int32 MinRooms = 9;
	inline constexpr int32 MaxRooms = 34;
	inline constexpr double HazardSafe = 3.0;   // cells from the start to the nearest hazard; its reach still leaves 800 cm

	// Arena on every fifth floor, otherwise a pick that shifts with the biome's band of five floors.
	EGloamFloorStyle PickStyle(FRandomStream& Rng, int32 Floor);

	// Never fails: after MaxTries it returns the plain layout. The biome decides which set pieces may turn up (Count: any that
	// belong nowhere special), the boss the shape of an arena. The Mooring is always the same one.
	FGloamLayout Make(int32 Seed, EGloamFloorStyle Style, int32 Floor, EGloamBiome Biome = EGloamBiome::Count, EGloamFoeKind Boss = EGloamFoeKind::Count,
		uint64 SeenSets = 0,       // one bit per EGloamRoomSet: those turn up a quarter as often, or not at all with bit 0 set as well. From GloamForecast::AsideOf
		int32 Hall = 0);           // which of the three halls of the boss, see World/GloamArenas; the rest of the floor is the same in all of them
	uint64 SetsOf(const FGloamLayout& Layout);
	FGloamLayout MakePlain(int32 Seed, int32 Floor, EGloamBiome Biome = EGloamBiome::Count);
	FGloamLayout MakeMooring();

	// Set pieces.
	const TCHAR* SetName(EGloamRoomSet Set);
	bool TakesMiddle(EGloamRoomSet Set);        // something stands or lies in the middle of the room
	bool LivesIn(EGloamRoomSet Set, EGloamBiome Biome);
	bool MayHold(const FGloamLayout& Layout, int32 Room, EGloamRoomSet Set);   // the room is large enough, and nothing important is in the way
	// Gives the first fitting room this set and takes the hazards out of it. INDEX_NONE when no room fits.
	int32 ForceSet(FGloamLayout& Layout, EGloamRoomSet Set);

	// Steps from one cell to every other over sides, not corners. INDEX_NONE where there is no way ON FOOT: another level counts
	// as no way. GloamLevels::Distances goes over the links as well.
	TArray<int32> Distances(const FGloamLayout& Layout, const FIntPoint& From);

	// Number of closed areas you can walk all the way round, so at least 1 means the floor has a loop.
	int32 CountLoops(const FGloamLayout& Layout);

	// Carves a shut side room for good.
	void OpenNook(FGloamLayout& Layout, const FGloamNook& Nook);
	// A copy with all secrets open, and the vault too if asked.
	FGloamLayout OpenAll(const FGloamLayout& Layout, bool bVault);

	// Empty when the layout keeps every promise in the design, otherwise the first broken one.
	FString Check(const FGloamLayout& Layout);
}
