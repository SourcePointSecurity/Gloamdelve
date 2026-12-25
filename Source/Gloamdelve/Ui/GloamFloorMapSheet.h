// Round five, 5-H1: the map of a floor. This file holds what can be worked out without a world: which cells are drawn and how, how deep
// the water stands on them, where the walls are, how the map is turned, the table of the signs and the rules of the hero's own mark.
//
// The map shows only what the hero has seen, one level at a time. FGloamMapSheet is that picture for one level. It is made anew only when
// something has changed, so the small map may ask many times a second.
//
// GloamFloorMapSigns gathers what stands on the floor, GloamFloorMapPaint draws both, GloamFloorMapHud is the small map and the one laid
// over the view, GloamFloorMapPage the full page.
#pragma once

#include "GloamTypes.h"

struct FGloamFloorPlan;
struct FGloamLevelPlan;

// Every sign has a shape of its own, so that nobody has to tell colours apart. Not saved.
enum class EGloamMapSign : uint8
{
	Start,              // where the hero came in
	Hatch,              // its plate has not been read, or it has none
	HatchRead,
	WayDown,
	WayUp,
	Shut,               // a gate that nobody has a key to: the hall of a boss, a root door
	Lock,
	Bolt,               // opens from the other side
	Silt,               // has to be dug away
	Key,                // whatever opens the lock
	Chest,
	Shrine,
	Event,
	Landmark,
	SideDoor,
	Rest,
	Machine,
	Pool,               // to fish in
	Bell,
	Folk,
	Beast,
	Place,              // something asks the hero to come here
	Own,                // the hero's own mark
	Count
};

struct FGloamMapSignRow
{
	EGloamMapSign Sign;
	const TCHAR* One;                   // "Chest"
	const TCHAR* Many;                  // "chests", after a number
	FLinearColor Colour;
	int32 Rank;                         // the higher one is drawn on top, and the cursor takes it first
};

// What the map is to show, besides the floor itself.
struct FGloamMapAsk
{
	int32 Level = 0;
	bool bWhole = false;                // as if every cell had been seen: the console
	bool bSample = false;               // stripes of water of every depth: the console
	int32 Spreads = 0;                  // cells that leaks have reached by now, see FGloamFloorPlan::Spread
};

class FGloamMapSheet
{
public:
	enum ELook : uint8 { Unseen, Passage, Room };
	enum EWall : uint8 { WallLowX = 1, WallHighX = 2, WallLowY = 4, WallHighY = 8 };

	// True when the picture is another one than before. Costs next to nothing when it is not.
	bool Renew(const FGloamFloorInfo& Info, const FGloamLevelPlan& Levels, const FGloamFloorPlan& Ways, const FGloamMapAsk& Ask);
	void Forget();

	bool Has(int32 X, int32 Y) const { return X >= 0 && Y >= 0 && X < Width && Y < Height; }
	uint8 LookAt(int32 X, int32 Y) const { return Has(X, Y) ? Look[Y * Width + X] : static_cast<uint8>(Unseen); }
	uint8 WallsAt(int32 X, int32 Y) const { return Has(X, Y) ? Walls[Y * Width + X] : static_cast<uint8>(0); }
	EGloamWater WaterAt(int32 X, int32 Y) const { return Has(X, Y) ? Water[Y * Width + X] : EGloamWater::Dry; }
	bool IsSeen(const FIntPoint& Cell) const { return LookAt(Cell.X, Cell.Y) != Unseen; }
	bool IsEmpty() const { return SeenCells == 0; }

	int32 Width = 0;
	int32 Height = 0;
	int32 Level = 0;
	int32 SeenCells = 0;
	bool bAnyWater = false;
	bool bAnyDeep = false;
	FIntPoint CellLow = FIntPoint(0, 0);            // the box around the seen cells
	FIntPoint CellHigh = FIntPoint(-1, -1);
	FVector2f Low = FVector2f::ZeroVector;          // the same as it lies on the map, turned, with a margin of one cell
	FVector2f High = FVector2f::ZeroVector;

private:
	TArray<uint8> Look;
	TArray<uint8> Walls;
	TArray<EGloamWater> Water;
	uint32 Stamp = 0;
	bool bMade = false;
};

namespace GloamFloorMap
{
	// Up on the map is up on the screen: the camera looks along +X +Y. In cells, both ways.
	FVector2f Turn(float X, float Y);
	FVector2f TurnBack(const FVector2f& P);
	FVector2f CellsOf(const FGloamFloorInfo& Info, const FVector& At);          // a place in the world, in cells
	inline FVector2f MidOf(const FIntPoint& Cell) { return FVector2f(Cell.X + 0.5f, Cell.Y + 0.5f); }
	inline FIntPoint CellOf(const FVector2f& Cells) { return FIntPoint(FMath::FloorToInt32(Cells.X), FMath::FloorToInt32(Cells.Y)); }

	// The harbour may have no floor number, but it is a place all the same.
	inline bool IsSomewhere(const FGloamFloorInfo& Info) { return Info.Floor > 0 || Info.IsMooring(); }

	// How deep it is now: the water of the floor, and what the state of the region has laid on it.
	EGloamWater WaterOf(const FGloamFloorInfo& Info, const FGloamFloorPlan& Ways, int32 Index);
	const TCHAR* WaterWords(EGloamWater Depth);

	const FGloamMapSignRow& Row(EGloamMapSign Sign);
	FString Words(EGloamMapSign Sign, int32 Count, EGloamEvent Event);          // for the key: "Chest", "3 chests"

	// ---- The hero's own mark: one, and only on the visit it was set on. None at the harbour. bInside: of a side delve, which has
	// cells of its own while the visit is the one of the floor above.
	bool MayMark(const FGloamFloorInfo& Info, bool bInside);
	bool IsMarked(const FGloamHeroSave& Hero, const FGloamFloorInfo& Info, bool bInside);
	// For UGloamHero::Change. On the marked cell it takes the mark away.
	bool SetMark(FGloamHeroSave& Hero, const FIntPoint& Cell);

	// ---- The cursor of the page. Everything here is in turned cells.
	inline constexpr float SnapReach = 1.1f;                                    // cells: a sign so near is meant
	float StrideFor(int32 Run);                                                 // Run: steps in one go, without letting go
	FVector2f Along(const FVector2f& From, const FIntPoint& Way, float Stride, const FVector2f& Low, const FVector2f& High);    // Way: right and down are 1

	// Cells so large that all of Span fits into Room.
	float CellSizeFor(const FVector2f& Span, const FVector2f& Space, float Least, float Most);
	FString Clock(float Seconds);                                               // "3 min", "under a minute"

	// What the console has switched on, for the small map and the page.
	struct FTrial { bool bWhole = false; bool bSample = false; };
	FTrial& Trial();
}
