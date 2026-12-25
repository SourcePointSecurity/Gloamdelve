#include "GloamCity.h"

#include "GloamFlowGrid.h"
#include "GloamRegions.h"
#include "GloamSetPieces.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamHdStone.h"

#define LOCTEXT_NAMESPACE "GloamCity"

namespace GloamCityLocal
{
	using GloamCity::FPiece;
	using GloamSetPieces::FScene;

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };        // of a thing that leans on the wall of that side
	constexpr float ToCamera = 225.f;
	constexpr double WallMiddle = GloamConst::CellSize * 0.5 + 20.0;      // from the middle of a cell to that of its wall, as in GloamFloorBuilder
	constexpr float LowEnough = 135.f;                              // a thing on the near side of a room must not hide the hero
	constexpr float HangsAt = 270.f;

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }
	int32 IndexOf(const FGloamLayout& Layout, const FIntPoint& C) { return C.Y * Layout.Width + C.X; }

	template <typename T>
	void Mix(TArray<T>& List, FRandomStream& Dice) { for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Dice.RandRange(0, Index)); } }

	// What the layout has given to somebody else. Wide: with the eight cells around it, where the way round has to stay.
	struct FOwned
	{
		TSet<FIntPoint> Cells;
		TSet<FIntPoint> Rails;

		explicit FOwned(const FGloamLayout& Layout)
		{
			for (const FIntPoint& C : { Layout.Start, Layout.Exit, Layout.EventCell, Layout.ShrineCell, Layout.BossCell }) { Cells.Add(C); }
			for (const TArray<FIntPoint>* List : { &Layout.ChestCells, &Layout.LampCells, &Layout.Ways.Kept, &Layout.Ways.Hatches }) { for (const FIntPoint& C : *List) { Cells.Add(C); } }
			for (const FIntPoint& C : Layout.HazardCells) { for (int32 Index = 0; Index < 9; ++Index) { Cells.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); } }
			for (const FGloamNook& Nook : Layout.Secrets) { Cells.Add(Nook.Door); }
			if (Layout.Vault.IsValid()) { Cells.Add(Layout.Vault.Door); }
			for (const FGloamCut& Cut : Layout.Cuts) { Cells.Add(Cut.Cell); }
			for (const FGloamRail& Rail : GloamRegions::Rails(Layout))
			{
				for (int32 Index = 0; Index < Rail.Num(); ++Index) { Rails.Add(Rail.First + Rail.Step() * Index); }
			}
		}
		bool Holds(const FIntPoint& C) const { return Cells.Contains(C) || Rails.Contains(C); }
	};

	// A house pushes out what the room was built around. Not the great things of the region, nor what an errand may have asked for.
	bool GivesWay(EGloamRoomSet Set)
	{
		return Set < EGloamRoomSet::Carousel && Set != EGloamRoomSet::Bridge && Set != EGloamRoomSet::Pool && Set != EGloamRoomSet::Shrine && Set != EGloamRoomSet::OilStore && Set != EGloamRoomSet::BarrelRun;
	}

	// Nobody has a say in this room but the city. A chest or a hidden door may be in it: that is what one hopes for in a house.
	// A clue of the past only tells something: it keeps its cell, and the house has the rest. OutClues counts them.
	bool IsFree(const FGloamLayout& Layout, const GloamCity::FBarred& Barred, const FOwned& Owned, int32 Room, int32* OutClues = nullptr)
	{
		const auto IsClue = [&Layout](const FIntPoint& C) { return Layout.Ways.Past.Scenes.ContainsByPredicate([&C](const GloamPasts::FScene& Scene) { return Scene.Cell == C; }) && !Layout.Ways.Past.Finds.Contains(C); };
		const FGloamRoom& One = Layout.Rooms[Room];
		if (Room == Layout.StartRoom || Room == Layout.ExitRoom || Barred.Rooms.Contains(Room) || !GivesWay(One.Set) || Layout.Levels.HasShaftIn(Room)) { return false; }
		for (const FIntPoint& C : One.Cells)
		{
			if (Barred.Cells.Contains(C) || Owned.Rails.Contains(C) || Layout.Levels.IsMouth(C, 0) || Layout.Ways.Hatches.Contains(C)) { return false; }
			if (Layout.Ways.Kept.Contains(C))
			{
				if (!IsClue(C)) { return false; }
				if (OutClues) { ++*OutClues; }
			}
			if (C == Layout.ShrineCell || (Barred.bEvent && (C == Layout.EventCell || Layout.LampCells.Contains(C)))) { return false; }
			if (Layout.HazardCells.Contains(C)) { return false; }
		}
		return true;
	}

	struct FLean { FIntPoint Cell; int32 Side; };

	struct FFurnisher
	{
		FScene& S;
		FGloamSetPlan& Out;
		const FGloamRoom& Room;

		bool IsDoorway(const FIntPoint& Cell) const
		{
			for (const FIntPoint& Way : Ways) { if (S.Plan.At(Cell + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}
		bool IsLeft(const FIntPoint& Cell) const { return S.Plan.IsOpen(Cell) && !S.Taken.Contains(Cell) && !S.KeepOpen.Contains(Cell) && !IsDoorway(Cell); }

		void Lay(const FPiece& Piece, const FVector& At, float Yaw)
		{
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Piece.Mesh;
			Made.At = At;
			Made.Yaw = Yaw;
			Made.Scale = FVector(Piece.Scale);
			Made.Size = FVector(Piece.X, Piece.Y, Piece.Z) * Piece.Scale;
			Made.bHangs = Piece.Stand == FPiece::Hangs;
			Made.bSolid = Piece.Stand == FPiece::Leans || (Piece.Stand == FPiece::Middle && Made.Size.Z > 45.0);      // a pool one can wade into
		}

		// The cell before it stays free. OutFront: where one stands to use it.
		bool Lean(const FPiece& Piece, FVector& OutAt, FVector& OutFront, bool bFarOnly = false)
		{
			const FVector Size = FVector(Piece.X, Piece.Y, Piece.Z) * Piece.Scale;
			TArray<FLean> Spots;
			const int32 Sides = !bFarOnly && Size.Z <= LowEnough ? 4 : 2;
			for (const FIntPoint& Cell : Room.Cells)
			{
				if (!IsLeft(Cell)) { continue; }
				for (int32 Side = 0; Side < Sides; ++Side) { if (S.Plan.At(Cell + Ways[Side]) == EGloamCell::Void) { Spots.Add({ Cell, Side }); } }
			}
			Mix(Spots, S.Dice);
			for (const FLean& Spot : Spots)
			{
				const FVector Way(Ways[Spot.Side].X, Ways[Spot.Side].Y, 0.0);
				const FVector At = S.Facts.CellToWorld(Spot.Cell) + Way * (GloamConst::CellSize * 0.5 - 12.0 - Size.X * 0.5);
				if (!GloamSetPieces::Claim(S, Size, At, FacingYaw[Spot.Side])) { continue; }
				Lay(Piece, At, FacingYaw[Spot.Side]);
				S.Taken.Add(Spot.Cell);
				OutAt = At;
				OutFront = At - Way * (Size.X * 0.5 + 70.0);
				return true;
			}
			return false;
		}

		bool Middle(const FPiece& Piece, FVector& OutAt, FVector& OutFront)
		{
			const FVector Size = FVector(Piece.X, Piece.Y, Piece.Z) * Piece.Scale;
			TArray<FIntPoint> Spots;
			for (const FIntPoint& Cell : Room.Cells)
			{
				if (!IsLeft(Cell)) { continue; }
				int32 Round = 0;
				for (const FIntPoint& Way : Ways) { Round += S.Plan.IsOpen(Cell + Way) ? 1 : 0; }
				if (Round >= 3) { Spots.Add(Cell); }
			}
			Mix(Spots, S.Dice);
			const float Yaw = Size.X == Size.Y ? ToCamera : FacingYaw[S.Dice.RandRange(0, 3)];
			for (const FIntPoint& Cell : Spots)
			{
				const FVector At = S.Facts.CellToWorld(Cell);
				if (!GloamSetPieces::Claim(S, Size, At, Yaw)) { continue; }
				Lay(Piece, At, Yaw);
				S.Taken.Add(Cell);
				OutAt = At;
				OutFront = At + FRotator(0.f, ToCamera, 0.f).Vector() * (FMath::Max(Size.X, Size.Y) * 0.5 + 60.0);
				return true;
			}
			return false;
		}

		bool Any(const FPiece& Piece, FVector& OutAt, FVector& OutFront)
		{
			return Piece.Stand == FPiece::Middle ? Middle(Piece, OutAt, OutFront) || Lean(Piece, OutAt, OutFront) : Lean(Piece, OutAt, OutFront, true);
		}

		// Nothing stands here, and it stays that way.
		bool Spare(FVector& OutAt)
		{
			TArray<FIntPoint> Spots;
			for (const FIntPoint& Cell : Room.Cells) { if (IsLeft(Cell)) { Spots.Add(Cell); } }
			if (Spots.Num() == 0) { return false; }
			const FIntPoint Cell = Spots[S.Dice.RandRange(0, Spots.Num() - 1)];
			S.Taken.Add(Cell);
			S.KeepOpen.Add(Cell);
			OutAt = S.Facts.CellToWorld(Cell);
			return true;
		}

		void Litter(const FPiece& Piece)
		{
			const FIntPoint Cell = Room.Cells[S.Dice.RandRange(0, Room.Cells.Num() - 1)];
			const FVector Off(S.Dice.FRandRange(-150.f, 150.f), S.Dice.FRandRange(-150.f, 150.f), 0.0);
			const float Yaw = S.Dice.FRandRange(0.f, 360.f);
			if (S.Plan.IsOpen(Cell) && S.Grid.IsFree(S.Facts.CellToWorld(Cell) + Off, 50.f)) { Lay(Piece, S.Facts.CellToWorld(Cell) + Off, Yaw); }
		}

		void Hang(const FPiece& Piece)
		{
			const FIntPoint Cell = Room.Cells[S.Dice.RandRange(0, Room.Cells.Num() - 1)];
			if (S.Plan.IsOpen(Cell)) { Lay(Piece, S.Facts.CellToWorld(Cell) + FVector(90.0, 90.0, HangsAt), 45.f); }
		}
	};
}

bool GloamCity::AllFair()
{
	return PaneWarn >= GloamFair::Needs(GloamFair::OutOfCircle(PaneReach)) && PanesApart >= 2.f * GloamFair::OutOfCircle(PaneReach);
}

// ---------------------------------------------------------------- The houses

const TArray<GloamCity::FHouse>& GloamCity::Houses()
{
	using K = EGloamHouse;
	using P = FPiece;
	static const TArray<FHouse> Table =
	{
		{ K::Tailor, TEXT("Tailor"), LOCTEXT("Tailor", "The Tailor"), LOCTEXT("TailorLine", "Coats for people who would rather not be heard."), LOCTEXT("TailorVerb", "Try on the quiet coat"),
			TEXT("SM_Ink_Wall"), TEXT("SM_Ink_Floor"), EGloamSurface::Wood, FLinearColor(1.f, 0.62f, 0.5f),
			{ TEXT("SM_TallMirror"), 30.f, 180.f, 280.f },
			{ { TEXT("SM_Halls_Table"), 200.f, 110.f, 90.f, 1.f, 1, P::Middle }, { TEXT("SM_DivingSuit"), 90.f, 90.f, 200.f, 1.f, 2 }, { TEXT("SM_StageCurtain"), 40.f, 400.f, 340.f, 0.9f, 1 },
				{ TEXT("SM_PaperLantern"), 60.f, 60.f, 80.f, 1.f, 2, P::Hangs } } },
		{ K::ClockShop, TEXT("ClockShop"), LOCTEXT("ClockShop", "The Clock Shop"), LOCTEXT("ClockShopLine", "No two of them agree, and one is right."), LOCTEXT("ClockShopVerb", "Hold the pendulum"),
			TEXT("SM_Star_Wall"), TEXT("SM_Star_FloorAlt"), EGloamSurface::Metal, FLinearColor(1.f, 0.78f, 0.38f),
			{ TEXT("SM_UnwoundClock"), 100.f, 160.f, 300.f },
			{ { TEXT("SM_BrokenDial"), 160.f, 160.f, 60.f, 1.f, 1, P::Middle }, { TEXT("SM_Gears"), 60.f, 340.f, 320.f, 0.9f, 1 }, { TEXT("SM_TinkersBench"), 110.f, 220.f, 120.f, 1.f, 1 },
				{ TEXT("SM_UnwoundClock"), 100.f, 160.f, 300.f, 0.7f, 1 } } },
		{ K::Bath, TEXT("Bath"), LOCTEXT("Bath", "The Bath House"), LOCTEXT("BathLine", "The water is still warm. Nobody says why."), LOCTEXT("BathVerb", "Wash the wounds"),
			TEXT("SM_WallPipes"), TEXT("SM_Halls_FloorMosaic"), EGloamSurface::Stone, FLinearColor(0.45f, 0.9f, 1.f),
			{ TEXT("SM_DreamPool"), 380.f, 380.f, 36.f, 0.95f, 1, P::Middle },
			{ { TEXT("SM_Moor_Seat"), 60.f, 60.f, 46.f, 1.f, 3 }, { TEXT("SM_StageCurtain"), 40.f, 400.f, 340.f, 0.8f, 1 }, { TEXT("SM_PaperLantern"), 60.f, 60.f, 80.f, 1.f, 1, P::Hangs } } },
		{ K::School, TEXT("School"), LOCTEXT("School", "The School"), LOCTEXT("SchoolLine", "Lesson one: where everything is. There was no lesson two."), LOCTEXT("SchoolVerb", "Read the blackboard"),
			TEXT("SM_Ink_WallAlt"), TEXT("SM_Ink_FloorAlt"), EGloamSurface::Wood, FLinearColor(0.95f, 0.95f, 0.7f),
			{ TEXT("SM_Harbour_Noticeboard"), 60.f, 200.f, 210.f },
			{ { TEXT("SM_SeatRow"), 90.f, 360.f, 90.f, 0.8f, 3, P::Middle }, { TEXT("SM_GlobeStand"), 200.f, 200.f, 240.f, 0.8f, 1 }, { TEXT("SM_BookPile"), 80.f, 70.f, 50.f, 1.f, 2, P::Loose } } },
		{ K::Bakery, TEXT("Bakery"), LOCTEXT("Bakery", "The Bakery"), LOCTEXT("BakeryLine", "The oven has not gone out since the bell came down."), LOCTEXT("BakeryVerb", "Take a warm loaf"),
			TEXT("SM_WallSlate"), TEXT("SM_FloorSlate"), EGloamSurface::Stone, FLinearColor(1.f, 0.5f, 0.18f),
			{ TEXT("SM_Moor_Forge"), 200.f, 260.f, 240.f },
			{ { TEXT("SM_Halls_Table"), 200.f, 110.f, 90.f, 1.f, 2, P::Middle }, { TEXT("SM_Moor_Barrels"), 160.f, 160.f, 120.f, 1.f, 1 }, { TEXT("SM_SpecimenCrate"), 90.f, 90.f, 90.f, 0.9f, 2 } } },
		{ K::Apothecary, TEXT("Apothecary"), LOCTEXT("Apothecary", "The Apothecary"), LOCTEXT("ApothecaryLine", "Shake well. Do not ask what for."), LOCTEXT("ApothecaryVerb", "Fill the tonic flasks"),
			TEXT("SM_Ink_WallAlt"), TEXT("SM_FloorSlate"), EGloamSurface::Stone, FLinearColor(0.5f, 1.f, 0.6f),
			{ TEXT("SM_SealedCabinet"), 90.f, 140.f, 230.f },
			{ { TEXT("SM_InkVat"), 220.f, 220.f, 130.f, 0.7f, 1 }, { TEXT("SM_Halls_Bookcase"), 60.f, 220.f, 260.f, 1.f, 2 }, { TEXT("SM_Moor_LensBench"), 120.f, 220.f, 150.f, 1.f, 1 },
				{ TEXT("SM_BookPile"), 80.f, 70.f, 50.f, 0.8f, 1, P::Loose } } },
		{ K::HornMaker, TEXT("HornMaker"), LOCTEXT("HornMaker", "The Horn Maker"), LOCTEXT("HornMakerLine", "His best piece was heard in every street. Once."), LOCTEXT("HornMakerVerb", "Blow the great horn (they will come)"),
			TEXT("SM_Star_WallAlt"), TEXT("SM_Ink_Floor"), EGloamSurface::Wood, FLinearColor(1.f, 0.7f, 0.25f),
			{ TEXT("SM_OrganPipes"), 90.f, 360.f, 340.f, 0.9f },
			{ { TEXT("SM_ChoirBell"), 130.f, 130.f, 260.f, 0.8f, 1 }, { TEXT("SM_TinkersBench"), 110.f, 220.f, 120.f, 1.f, 1 }, { TEXT("SM_Moor_Gramophone"), 70.f, 90.f, 130.f, 1.f, 2 } } },
		{ K::Lamplighter, TEXT("Lamplighter"), LOCTEXT("Lamplighter", "The Lamplighter"), LOCTEXT("LamplighterLine", "One flame here, and a pipe to every street."), LOCTEXT("LamplighterVerb", "Light every street lamp"),
			TEXT("SM_WallPipes"), TEXT("SM_FloorGrate"), EGloamSurface::Metal, FLinearColor(1.f, 0.86f, 0.5f),
			{ TEXT("SM_VigilLamp"), 90.f, 90.f, 200.f },
			{ { TEXT("SM_LanternStand"), 50.f, 50.f, 220.f, 1.f, 3 }, { TEXT("SM_Moor_Barrels"), 160.f, 160.f, 120.f, 1.f, 1 }, { TEXT("SM_PaperLantern"), 60.f, 60.f, 80.f, 1.1f, 3, P::Hangs } } },
		{ K::PostOffice, TEXT("PostOffice"), LOCTEXT("PostOffice", "The Post Office"), LOCTEXT("PostOfficeLine", "Three parcels nobody has called for. You may sign for one."), LOCTEXT("PostOfficeVerb", "Ask for the parcels"),
			TEXT("SM_Town_WallAlt"), TEXT("SM_Ink_FloorAlt"), EGloamSurface::Wood, FLinearColor(1.f, 0.84f, 0.62f),
			{ TEXT("SM_Moor_Stall"), 220.f, 320.f, 270.f, 0.9f },
			{ { TEXT("SM_SpecimenCrate"), 90.f, 90.f, 90.f, 0.9f, 3 }, { TEXT("SM_Halls_Bookcase"), 60.f, 220.f, 260.f, 1.f, 1 }, { TEXT("SM_BookPile"), 80.f, 70.f, 50.f, 1.f, 3, P::Loose } } },
		{ K::Glazier, TEXT("Glazier"), LOCTEXT("Glazier", "The Glazier"), LOCTEXT("GlazierLine", "He kept the bell whole for forty years."), LOCTEXT("GlazierVerb", "Send up the putty"),
			TEXT("SM_Reef_Wall"), TEXT("SM_FloorSlate"), EGloamSurface::Stone, FLinearColor(0.62f, 0.95f, 0.92f),
			{ TEXT("SM_Moor_LensBench"), 120.f, 220.f, 150.f },
			{ { TEXT("SM_TallMirror"), 30.f, 180.f, 280.f, 0.9f, 3 }, { TEXT("SM_SpecimenCrate"), 90.f, 90.f, 90.f, 0.9f, 1 }, { TEXT("SM_BitGlass"), 20.f, 12.f, 3.f, 2.4f, 6, P::Loose } } },
		{ K::CountingHouse, TEXT("CountingHouse"), LOCTEXT("CountingHouse", "The Counting House"), LOCTEXT("CountingHouseLine", "Every box has a price, and no box has a name."), LOCTEXT("CountingHouseVerb", "Buy a sealed box"),
			TEXT("SM_Star_Wall"), TEXT("SM_Ink_Floor"), EGloamSurface::Wood, FLinearColor(1.f, 0.82f, 0.32f),
			{ TEXT("SM_VaultDoor"), 50.f, 400.f, 320.f, 0.55f },
			{ { TEXT("SM_Moor_ChartTable"), 160.f, 240.f, 110.f, 1.f, 1, P::Middle }, { TEXT("SM_SealedCabinet"), 90.f, 140.f, 230.f, 1.f, 2 }, { TEXT("SM_BookPile"), 80.f, 70.f, 50.f, 1.f, 2, P::Loose } } },
		{ K::ToyMaker, TEXT("ToyMaker"), LOCTEXT("ToyMaker", "The Toy Maker"), LOCTEXT("ToyMakerLine", "Wind it up, and everybody has to look."), LOCTEXT("ToyMakerVerb", "Wind up the tin drummer"),
			TEXT("SM_Town_Wall"), TEXT("SM_Town_FloorAlt"), EGloamSurface::Stone, FLinearColor(1.f, 0.55f, 0.72f),
			{ TEXT("SM_TinkersBench"), 110.f, 220.f, 120.f },
			{ { TEXT("SM_GlobeStand"), 200.f, 200.f, 240.f, 0.7f, 1 }, { TEXT("SM_Moor_Gramophone"), 70.f, 90.f, 130.f, 0.9f, 1 }, { TEXT("SM_BrokenDial"), 160.f, 160.f, 60.f, 0.8f, 1, P::Middle },
				{ TEXT("SM_PaperLantern"), 60.f, 60.f, 80.f, 1.f, 2, P::Hangs } } },
	};
	return Table;
}

const GloamCity::FHouse& GloamCity::House(EGloamHouse Kind)
{
	const int32 Index = static_cast<int32>(Kind);
	return Houses()[Houses().IsValidIndex(Index) ? Index : 0];
}

bool GloamCity::FindHouse(const FString& Id, EGloamHouse& Out)
{
	for (const FHouse& One : Houses()) { if (Id.Equals(One.Id, ESearchCase::IgnoreCase)) { Out = One.Kind; return true; } }
	return false;
}

// ---------------------------------------------------------------- The plan

int32 GloamCity::DoorWidth(const FGloamLayout& Layout)
{
	FIntPoint Sill;
	FIntPoint Door;
	int32 Count = 0;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { Count += IsHouse(Layout, Room, 1, Sill, Door) ? 1 : 0; }
	return Count >= NarrowEnough ? 1 : 2;
}

bool GloamCity::IsHouse(const FGloamLayout& Layout, int32 Room, int32 Width, FIntPoint& OutSill, FIntPoint& OutDoor)
{
	using namespace GloamCityLocal;
	if (!Layout.Rooms.IsValidIndex(Room)) { return false; }
	const FGloamRoom& Here = Layout.Rooms[Room];
	const int32 Size = Here.Cells.Num();
	if (Here.bHub || Size < (Width > 1 ? LeastCells - 2 : LeastCells) || Size > (Width > 1 ? MostCells * 3 / 2 : MostCells)) { return false; }
	const TSet<FIntPoint> Inside(Here.Cells);
	TArray<FLean, TInlineAllocator<8>> Doors;               // one for each cell of an opening
	int32 Openings = 0;
	for (const FIntPoint& C : Here.Cells)
	{
		if (!Layout.IsOpen(C)) { return false; }
		for (int32 Side = 0; Side < 4; ++Side)
		{
			if (!Layout.IsOpen(C + Ways[Side]) || Inside.Contains(C + Ways[Side])) { continue; }
			Doors.Add({ C, Side });
			if (Doors.Num() > 3 * Width) { return false; }
		}
	}
	if (Doors.Num() == 0) { return false; }
	// Wider than this it is no door any more, but a room that lies open to the street.
	for (const FLean& One : Doors)
	{
		const FIntPoint Along(Ways[One.Side].Y != 0 ? 1 : 0, Ways[One.Side].X != 0 ? 1 : 0);
		auto Has = [&Doors, &One](const FIntPoint& C) { return Doors.ContainsByPredicate([&](const FLean& Other) { return Other.Side == One.Side && Other.Cell == C; }); };
		if (Has(One.Cell - Along)) { continue; }
		int32 Wide = 1;
		while (Has(One.Cell + Along * Wide)) { ++Wide; }
		if (Wide > Width) { return false; }
		++Openings;
	}
	if (Openings > 3) { return false; }
	// The front door: the one nearest to the start, as the crow flies.
	const FLean* Front = &Doors[0];
	for (const FLean& Each : Doors) { if ((Each.Cell - Layout.Start).SizeSquared() < (Front->Cell - Layout.Start).SizeSquared()) { Front = &Each; } }
	OutSill = Front->Cell;
	OutDoor = Front->Cell + Ways[Front->Side];
	return true;
}

int32 GloamCity::ClearHouses(FGloamLayout& Layout)
{
	int32 Count = 0;
	const int32 Width = DoorWidth(Layout);
	FIntPoint Sill;
	FIntPoint Door;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		if (!IsHouse(Layout, Room, Width, Sill, Door)) { continue; }
		const TArray<FIntPoint>& Cells = Layout.Rooms[Room].Cells;
		Count += Layout.HazardCells.RemoveAll([&Cells](const FIntPoint& C) { return Cells.Contains(C); });
	}
	return Count;
}

GloamCity::FPlan GloamCity::Make(const FGloamLayout& Layout, const FBarred& Barred, EGloamHouse First)
{
	using namespace GloamCityLocal;
	FPlan Plan;
	Plan.Seed = Layout.Seed != 0 ? Layout.Seed : 1;
	Plan.Width = Layout.Width;
	Plan.Height = Layout.Height;
	Plan.HomeOf.Init(-1, Layout.Cells.Num());
	Plan.Sky.Init(false, Layout.Cells.Num());
	const FOwned Owned(Layout);
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index) { Plan.Sky[Index] = Layout.IsOpen(FIntPoint(Index % Layout.Width, Index / Layout.Width)); }

	// Every system has dice of its own, so that a new lamp moves no house.
	FRandomStream Dice = GloamDice::Stream(Layout.Seed, GloamDice::EWho::Street, 0);
	struct FMaybe { int32 Room; FIntPoint Sill; FIntPoint Door; int32 Clues = 0; };
	TArray<FMaybe> Maybe;
	const int32 Width = DoorWidth(Layout);
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		FMaybe One{ Room };
		if (!IsHouse(Layout, Room, Width, One.Sill, One.Door)) { continue; }
		for (const FIntPoint& C : Layout.Rooms[Room].Cells) { Plan.Sky[IndexOf(Layout, C)] = false; }       // a roof, whether one can use it or not
		if (IsFree(Layout, Barred, Owned, Room, &One.Clues) && !Layout.Ways.Kept.Contains(One.Sill)) { Maybe.Add(One); }
	}
	TArray<EGloamHouse> Kinds;
	for (int32 Index = 0; Index < KindCount; ++Index) { Kinds.Add(static_cast<EGloamHouse>(Index)); }
	Mix(Kinds, Dice);
	if (First < EGloamHouse::Count) { Kinds.Remove(First); Kinds.Insert(First, 0); }
	if (!Barred.bLamps) { Kinds.Remove(EGloamHouse::Lamplighter); }        // he would have nothing to light
	Mix(Maybe, Dice);
	// Plain rooms first, so that most set pieces stay on the floor.
	Maybe.StableSort([&Layout](const FMaybe& A, const FMaybe& B) { return Layout.Rooms[A.Room].Set < EGloamRoomSet::Whale && Layout.Rooms[B.Room].Set >= EGloamRoomSet::Whale; });
	Maybe.StableSort([](const FMaybe& A, const FMaybe& B) { return A.Clues < B.Clues; });       // rooms with a clue only when there are no others
	const int32 Wanted = Dice.RandRange(LeastHouses, MostHouses);
	for (int32 Index = 0; Index < Maybe.Num() && Plan.Homes.Num() < Wanted; ++Index)
	{
		FHome& Home = Plan.Homes.AddDefaulted_GetRef();
		Home.Room = Maybe[Index].Room;
		Home.Sill = Maybe[Index].Sill;
		Home.Door = Maybe[Index].Door;
		Home.Kind = Kinds[Plan.Homes.Num() - 1];
		const float Roll = Dice.FRand();
		Home.Behind = Roll < 0.3f ? EGloamBehind::Nobody : Roll < 0.6f ? EGloamBehind::Drawers : Roll < 0.8f ? EGloamBehind::Chest : EGloamBehind::Sleeper;
		for (const FIntPoint& C : Layout.Rooms[Home.Room].Cells) { Plan.HomeOf[IndexOf(Layout, C)] = static_cast<int8>(Plan.Homes.Num() - 1); }
	}

	TSet<FIntPoint> Used;                                           // cells before a door or a window
	for (const FHome& Home : Plan.Homes) { Used.Add(Home.Door); for (const FIntPoint& Way : Ways) { Used.Add(Home.Door + Way); } }
	auto IsStreet = [&](const FIntPoint& C) { return Plan.IsUnderSky(C) && !Owned.Holds(C) && !Barred.Cells.Contains(C) && !Barred.Street.Contains(C) && !Used.Contains(C) && !Layout.Levels.IsMouth(C, 0); };

	// Doors that stay shut: two for each that opens.
	Dice = GloamDice::Stream(Layout.Seed, GloamDice::EWho::Street, 1);
	TArray<FFront> Fronts;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		if (!IsStreet(C)) { continue; }
		for (int32 Side = 0; Side < 2; ++Side) { if (Layout.At(C + Ways[Side]) == EGloamCell::Void) { FFront One; One.Cell = C; One.Side = Side; Fronts.Add(One); } }
	}
	Mix(Fronts, Dice);
	for (const int32 Gap : { 3, 2 })
	{
		for (const FFront& One : Fronts)
		{
			if (Plan.Fronts.Num() >= Plan.Homes.Num() * FrontsPerHouse) { break; }
			if (Plan.Fronts.ContainsByPredicate([&](const FFront& Other) { return Apart(Other.Cell, One.Cell) < Gap; })) { continue; }
			Plan.Fronts.Add(One);
			Plan.Fronts.Last().bKnock = Plan.Fronts.Num() <= MostKnocks;
		}
	}
	for (const FFront& One : Plan.Fronts) { Used.Add(One.Cell); }

	// Lamps. Those the camera sees from the front come first.
	if (Barred.bLamps)
	{
		Dice = GloamDice::Stream(Layout.Seed, GloamDice::EWho::Street, 2);
		for (int32 Half = 0; Half < 2; ++Half)
		{
			TArray<FLampSpot> Spots;
			for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
			{
				const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
				if (!IsStreet(C)) { continue; }
				for (int32 Side = Half * 2; Side < Half * 2 + 2; ++Side) { if (Layout.At(C + Ways[Side]) == EGloamCell::Void) { FLampSpot One; One.Cell = C; One.Side = Side; Spots.Add(One); break; } }
			}
			Mix(Spots, Dice);
			for (const FLampSpot& One : Spots)
			{
				if (Plan.Lamps.Num() >= MostLamps) { break; }
				if (!Plan.Lamps.ContainsByPredicate([&](const FLampSpot& Other) { return Apart(Other.Cell, One.Cell) < LampsApart; })) { Plan.Lamps.Add(One); }
			}
		}
		for (const FLampSpot& One : Plan.Lamps) { Used.Add(One.Cell); }
	}

	// Free ground with free ground all round it.
	Dice = GloamDice::Stream(Layout.Seed, GloamDice::EWho::Street, 3);
	TArray<FIntPoint> Middles;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		bool bFree = Apart(C, Layout.Start) > 2;
		for (int32 Near = 0; Near < 9 && bFree; ++Near) { const FIntPoint Next = C + FIntPoint(Near % 3 - 1, Near / 3 - 1); bFree = IsStreet(Next) && Layout.At(Next) == EGloamCell::Room; }
		if (bFree) { Middles.Add(C); }
	}
	Mix(Middles, Dice);
	for (const FIntPoint& C : Middles)
	{
		if (Plan.Squares.Num() >= 4) { break; }
		if (!Plan.Squares.ContainsByPredicate([&](const FIntPoint& Other) { return Apart(Other, C) < 5; })) { Plan.Squares.Add(C); }
	}
	return Plan;
}

FString GloamCity::Check(const FGloamLayout& Layout, const FBarred& Barred, const FPlan& Plan)
{
	using namespace GloamCityLocal;
	const FOwned Owned(Layout);
	if (Plan.Homes.Num() > MostHouses) { return TEXT("too many houses"); }
	if (Plan.Fronts.Num() > Plan.Homes.Num() * FrontsPerHouse) { return TEXT("too many shut doors"); }
	TSet<int32> Seen;
	for (const FHome& Home : Plan.Homes)
	{
		if (Home.Kind >= EGloamHouse::Count || Seen.Contains(static_cast<int32>(Home.Kind))) { return TEXT("a kind stands there twice"); }
		Seen.Add(static_cast<int32>(Home.Kind));
		if (!Layout.Rooms.IsValidIndex(Home.Room) || !IsFree(Layout, Barred, Owned, Home.Room)) { return TEXT("a house in a room of somebody else"); }
		if (!Layout.Rooms[Home.Room].Cells.Contains(Home.Sill) || !Layout.IsOpen(Home.Door) || Apart(Home.Sill, Home.Door) != 1) { return TEXT("a house without a door"); }
	}
	TSet<FIntPoint> Used;
	for (const FFront& One : Plan.Fronts)
	{
		if (!Plan.IsUnderSky(One.Cell) || Owned.Holds(One.Cell) || Barred.Cells.Contains(One.Cell)) { return TEXT("a shut door in a bad place"); }
		if (One.Side > 1 || Layout.At(One.Cell + Ways[One.Side]) != EGloamCell::Void) { return TEXT("a shut door without a wall"); }
		Used.Add(One.Cell);
	}
	if (Plan.Lamps.Num() > MostLamps || (!Barred.bLamps && Plan.Lamps.Num() > 0)) { return TEXT("too many lamps"); }
	for (int32 Index = 0; Index < Plan.Lamps.Num(); ++Index)
	{
		const FLampSpot& One = Plan.Lamps[Index];
		if (!Plan.IsUnderSky(One.Cell) || Owned.Holds(One.Cell) || Barred.Cells.Contains(One.Cell) || Used.Contains(One.Cell)) { return TEXT("a lamp in a bad place"); }
		if (Layout.At(One.Cell + Ways[One.Side]) != EGloamCell::Void) { return TEXT("a lamp without a wall"); }
		for (int32 Other = 0; Other < Index; ++Other) { if (Apart(Plan.Lamps[Other].Cell, One.Cell) < LampsApart) { return TEXT("lamps too close"); } }
	}
	for (const FIntPoint& C : Plan.Squares) { if (Owned.Holds(C) || Barred.Cells.Contains(C)) { return TEXT("a square that is not free"); } }
	return FString();
}

GloamCity::FPlan& GloamCity::Now()
{
	static FPlan Plan;
	return Plan;
}

void GloamCity::Forget() { Now() = FPlan(); }

// ---------------------------------------------------------------- What the builder asks

namespace GloamCityLocal
{
	// A side delve below a city is built while nothing of the city is there, and must not get its walls.
	bool IsHere(const FGloamFloorInfo& Facts)
	{
		const GloamCity::FPlan& Plan = GloamCity::Now();
		return Plan.IsThere() && Facts.Biome == EGloamBiome::Town && Plan.Seed == Facts.Seed && Plan.Width == Facts.Width && Plan.Height == Facts.Height;
	}
}

bool GloamCity::TileAt(const FGloamFloorInfo& Facts, const FIntPoint& Cell, FName& InOutTile, EGloamSurface& InOutKind)
{
	if (!GloamCityLocal::IsHere(Facts)) { return false; }
	const int32 Home = Now().HomeAt(Cell);
	if (!Now().Homes.IsValidIndex(Home)) { return false; }
	const FHouse& Row = House(Now().Homes[Home].Kind);
	InOutTile = Row.Floor;
	InOutKind = Row.Surface;
	return true;
}

void GloamCity::WallAt(const FGloamFloorInfo& Facts, const FIntPoint& Cell, int32 Side, FName& InOutMesh)
{
	using namespace GloamCityLocal;
	if (!IsHere(Facts) || Side < 0 || Side > 1) { return; }
	const FPlan& Plan = Now();
	if (const int32 Home = Plan.HomeAt(Cell); Plan.Homes.IsValidIndex(Home)) { InOutMesh = House(Plan.Homes[Home].Kind).Wall; return; }
	if (!Plan.Fronts.ContainsByPredicate([&](const FFront& One) { return One.Cell == Cell && One.Side == Side; })) { return; }
	// There is no simple piece of a shop front: without the detailed one it is a wall with a window.
	const FName Shop(TEXT("SM_Town_ShopFront"));
	const FVector At = Facts.CellToWorld(Cell) + FVector(Ways[Side].X, Ways[Side].Y, 0.0) * WallMiddle;
	InOutMesh = GloamHdStone::KindAt(Shop, At) > 0 ? Shop : FName(TEXT("SM_Town_WallAlt"));
}

bool GloamCity::Furnish(GloamSetPieces::FScene& Scene, int32 RoomIndex, FGloamSetPlan& Out)
{
	using namespace GloamCityLocal;
	if (!IsHere(Scene.Facts) || !Scene.Plan.Rooms.IsValidIndex(RoomIndex)) { return false; }
	FHome* Home = Now().Homes.FindByPredicate([RoomIndex](const FHome& One) { return One.Room == RoomIndex; });
	if (!Home) { return false; }
	const FHouse& Row = House(Home->Kind);
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	FFurnisher F{ Scene, Out, Room };
	const FVector Heart = Scene.Facts.CellToWorld(Room.Centre);
	Home->bFurnished = true;
	Home->MainAt = Home->HandleAt = Heart;

	// What works goes first, then what one may find, then what makes it look lived in.
	Home->bMain = F.Any(Row.Main, Home->MainAt, Home->HandleAt);
	if (!Home->bMain)
	{
		FPiece Small = Row.Main;
		Small.Scale *= 0.7f;
		Home->bMain = F.Any(Small, Home->MainAt, Home->HandleAt);
	}
	if (Home->bMain) { Scene.KeepOpen.Add(Scene.Facts.WorldToCell(Home->HandleAt)); }

	FVector Front;
	if (Home->Behind == EGloamBehind::Drawers)
	{
		const FPiece Shelves{ TEXT("SM_Halls_Bookcase"), 60.f, 220.f, 260.f };
		if (F.Lean(Shelves, Home->ExtraAt, Front, true)) { Home->ExtraAt = Front; }
		else { Home->Behind = EGloamBehind::Nobody; }
	}
	else if (Home->Behind != EGloamBehind::Nobody && !F.Spare(Home->ExtraAt)) { Home->Behind = EGloamBehind::Nobody; }

	FVector Somewhere;
	for (const FPiece& Piece : Row.Rest)
	{
		for (int32 Index = 0; Index < Piece.Count; ++Index)
		{
			if (Piece.Stand == FPiece::Loose) { F.Litter(Piece); }
			else if (Piece.Stand == FPiece::Hangs) { F.Hang(Piece); }
			else if (Piece.Stand == FPiece::Middle) { F.Middle(Piece, Somewhere, Front); }
			else { F.Lean(Piece, Somewhere, Front); }
		}
	}
	return true;
}

#undef LOCTEXT_NAMESPACE
