// Bellglass City: the region Town, grown up. Between the houses run streets and squares under the great glass bell. One house in
// three can be entered, and each of the twelve kinds has something in it that works once. Street lamps burn for a minute after a
// press of A, and now and then a pane falls out of the bell.
//
// This half is pure: what stands where is planned from the layout, and the builder asks for floors, walls and furniture. The same
// floor always gets the same city. AGloamCityStreets (GloamCityStreets.h) runs the working parts.
#pragma once

#include "GloamTypes.h"
#include "GloamLayout.h"

namespace GloamSetPieces { struct FScene; }
struct FGloamSetPlan;

// Saved by name (FHouse::Id). New ones go before Count.
enum class EGloamHouse : uint8 { Tailor, ClockShop, Bath, School, Bakery, Apothecary, HornMaker, Lamplighter, PostOffice, Glazier, CountingHouse, ToyMaker, Count };

// What waits in a house besides the thing it is known for.
enum class EGloamBehind : uint8 { Nobody, Drawers, Chest, Sleeper, Count };

namespace GloamCity
{
	inline constexpr int32 KindCount = static_cast<int32>(EGloamHouse::Count);
	inline constexpr int32 LeastHouses = 4;             // that can be entered, on a floor with room for them
	inline constexpr int32 MostHouses = 7;
	inline constexpr int32 FrontsPerHouse = 2;          // that stay shut: one house in three can be entered
	inline constexpr int32 MostKnocks = 5;              // shut doors behind which somebody might be
	inline constexpr int32 NarrowEnough = 10;           // so many rooms with narrow doors, and the wide ones are no houses
	inline constexpr int32 LeastCells = 9;              // of a house
	inline constexpr int32 MostCells = 45;
	inline constexpr int32 MostLamps = 16;
	inline constexpr int32 LampsApart = 4;              // cells
	inline constexpr float LampRest = 5.f;              // seconds until a lamp that has burnt out takes the flame again

	inline constexpr float PaneReach = 180.f;           // the ring of a falling pane
	inline constexpr float PaneWarn = 1.2f;
	inline constexpr float PaneHero = 1.9f;             // shares of what an ordinary blow does
	inline constexpr float PaneFoe = 2.4f;
	inline constexpr float GlassSeconds = 8.f;          // it lies there
	inline constexpr float GlassBeat = 0.7f;            // seconds between two cuts
	inline constexpr float GlassShare = 0.2f;
	inline constexpr float PanesApart = 460.f;          // two rings never leave the hero between them
	inline constexpr float PaneLeast = 10.f;            // seconds from one to the next
	inline constexpr float PaneMost = 19.f;
	inline constexpr float CrackedPace = 0.5f;          // of those seconds, under a cracked bell
	inline constexpr float GlazierPeace = 180.f;
	inline constexpr float QuietCoat = 0.8f;            // of the distance at which foes notice
	inline constexpr float BathShare = 0.4f;            // of the health
	bool AllFair();                                     // every warning can be left at a walk

	struct FPiece
	{
		const TCHAR* Mesh;
		float X, Y, Z;                                  // its size, before Scale
		float Scale = 1.f;
		int32 Count = 1;
		enum EStand : uint8 { Leans, Middle, Loose, Hangs } Stand = Leans;     // Loose: small things to walk over; Hangs: from the ceiling
	};

	struct FHouse
	{
		EGloamHouse Kind;
		const TCHAR* Id;                                // saved: never rename
		FText Name;
		FText Line;                                     // under the name, when one comes in
		FText Verb;
		FName Wall;
		FName Floor;
		EGloamSurface Surface;
		FLinearColor Light;
		FPiece Main;                                    // the thing that works
		TArray<FPiece> Rest;
	};
	const TArray<FHouse>& Houses();                     // twelve, in the order of the enum
	const FHouse& House(EGloamHouse Kind);
	bool FindHouse(const FString& Id, EGloamHouse& Out);        // by Id, for a save and the console. False: there is none

	struct FHome
	{
		int32 Room = INDEX_NONE;
		EGloamHouse Kind = EGloamHouse::Tailor;
		EGloamBehind Behind = EGloamBehind::Nobody;
		FIntPoint Sill = FIntPoint(-1, -1);             // the cell of the room behind its door
		FIntPoint Door = FIntPoint(-1, -1);             // the cell before it, outside
		// Filled in when it is furnished; until then the middle of the room.
		FVector MainAt = FVector::ZeroVector;
		FVector HandleAt = FVector::ZeroVector;
		FVector ExtraAt = FVector::ZeroVector;          // where the drawers, the chest or the sleeper are
		bool bFurnished = false;
		bool bMain = false;                             // the thing itself found a wall
	};

	struct FFront
	{
		FIntPoint Cell = FIntPoint(-1, -1);             // of the street before it
		int32 Side = 0;                                 // 0: +X, 1: +Y, the walls the camera sees
		bool bKnock = false;
	};

	struct FLampSpot { FIntPoint Cell = FIntPoint(-1, -1); int32 Side = 0; };

	struct FPlan
	{
		int32 Seed = 0;                                 // 0: no city
		int32 Width = 0;
		int32 Height = 0;
		TArray<FHome> Homes;
		TArray<FFront> Fronts;
		TArray<FLampSpot> Lamps;
		TArray<FIntPoint> Squares;                      // free cells with free cells all round, for something in the middle of a square
		TArray<int8> HomeOf;                            // by cell: the number in Homes, or -1
		TArray<bool> Sky;                               // by cell: nothing over it but the bell

		bool IsThere() const { return Seed != 0; }
		int32 HomeAt(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height && HomeOf.IsValidIndex(C.Y * Width + C.X) ? HomeOf[C.Y * Width + C.X] : INDEX_NONE; }
		bool IsUnderSky(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height && Sky.IsValidIndex(C.Y * Width + C.X) && Sky[C.Y * Width + C.X]; }
	};

	// What the plan must leave alone, over what the layout itself says.
	struct FBarred
	{
		TSet<int32> Rooms;
		TSet<FIntPoint> Cells;
		TSet<FIntPoint> Street;                         // outside only: no lamp and no shut door here
		bool bLamps = true;                             // false: the state of the region has lamps of its own
		bool bEvent = true;                             // something of an event stands on EventCell and LampCells
	};

	// A room that can pass for a house: a few cells, and no way in is wider than Width cells.
	bool IsHouse(const FGloamLayout& Layout, int32 Room, int32 Width, FIntPoint& OutSill, FIntPoint& OutDoor);
	int32 DoorWidth(const FGloamLayout& Layout);        // 1, or 2 on a floor of another shape with too few narrow doors
	// Leaks and the like stay out of the houses: the streets have panes instead. In Shape, before anybody reads the hazards.
	int32 ClearHouses(FGloamLayout& Layout);
	FPlan Make(const FGloamLayout& Layout, const FBarred& Barred, EGloamHouse First = EGloamHouse::Count);
	FString Check(const FGloamLayout& Layout, const FBarred& Barred, const FPlan& Plan);       // empty when every promise is kept

	// The city of the floor that is being made or played. Set in Keep, forgotten in Leave.
	FPlan& Now();
	void Forget();

	// ---- One line each in GloamFloorBuilder. They do nothing on any other floor.
	bool TileAt(const FGloamFloorInfo& Facts, const FIntPoint& Cell, FName& InOutTile, EGloamSurface& InOutKind);      // true: the inside of a house, which is dry
	void WallAt(const FGloamFloorInfo& Facts, const FIntPoint& Cell, int32 Side, FName& InOutMesh);
	bool Furnish(GloamSetPieces::FScene& Scene, int32 RoomIndex, FGloamSetPlan& Out);           // true: a house, and nothing else goes in it
}
