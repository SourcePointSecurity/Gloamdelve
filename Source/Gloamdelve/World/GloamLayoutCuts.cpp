#include "GloamLayoutCuts.h"

#include "HAL/IConsoleManager.h"
#include "Math/RandomStream.h"

namespace GloamCutsLocal
{
	TAutoConsoleVariable<int32> SwitchSlants(TEXT("Gloam.Trial.Slants"), 0,
		TEXT("1: some corners of rooms and bends of passages get a slanted wall, from the next floor on. 0: all walls stand square"));

	const FIntPoint Slants[4] = { FIntPoint(1, 1), FIntPoint(-1, 1), FIntPoint(-1, -1), FIntPoint(1, -1) };
	constexpr double Cell = GloamConst::CellSize;

	struct FLine { FVector2D A; FVector2D B; };

	double ToLine(const FVector2D& P, const FLine& Line)
	{
		const FVector2D Along = Line.B - Line.A;
		const double Share = FMath::Clamp(((P.X - Line.A.X) * Along.X + (P.Y - Line.A.Y) * Along.Y) / (Along.X * Along.X + Along.Y * Along.Y), 0.0, 1.0);
		const double X = Line.A.X + Along.X * Share - P.X;
		const double Y = Line.A.Y + Along.Y * Share - P.Y;
		return FMath::Sqrt(X * X + Y * Y);
	}

	// Two walls never cross, so the shortest way between them begins at an end of one of them.
	double Between(const FLine& P, const FLine& Q)
	{
		return FMath::Min(FMath::Min(ToLine(P.A, Q), ToLine(P.B, Q)), FMath::Min(ToLine(Q.A, P), ToLine(Q.B, P)));
	}

	bool Touch(const FLine& P, const FLine& Q)
	{
		auto Same = [](const FVector2D& A, const FVector2D& B) { return FMath::Abs(A.X - B.X) < 1.0 && FMath::Abs(A.Y - B.Y) < 1.0; };
		return Same(P.A, Q.A) || Same(P.A, Q.B) || Same(P.B, Q.A) || Same(P.B, Q.B);
	}

	FLine LineOf(const FGloamCut& Cut)
	{
		const FVector2D Middle((Cut.Cell.X + 0.5) * Cell, (Cut.Cell.Y + 0.5) * Cell);
		const FVector2D Half(Cut.Way.X * Cell * 0.5, -Cut.Way.Y * Cell * 0.5);
		return { FVector2D(Middle.X + Half.X, Middle.Y + Half.Y), FVector2D(Middle.X - Half.X, Middle.Y - Half.Y) };
	}

	// Rock on both sides towards one corner, ground on the other two. The way to that corner, or 0, 0.
	FIntPoint CornerWay(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (!Layout.IsOpen(C)) { return FIntPoint(0, 0); }
		for (const FIntPoint& Way : Slants)
		{
			if (Layout.At(C + FIntPoint(Way.X, 0)) == EGloamCell::Void && Layout.At(C + FIntPoint(0, Way.Y)) == EGloamCell::Void
				&& Layout.IsOpen(C - FIntPoint(Way.X, 0)) && Layout.IsOpen(C - FIntPoint(0, Way.Y))) { return Way; }
		}
		return FIntPoint(0, 0);
	}

	bool MayCut(const FGloamLayout& Layout, const FIntPoint& C, const FIntPoint& Way)
	{
		if (Way.X == 0) { return false; }
		// Everything that stands or is reached for keeps its whole cell.
		for (const FIntPoint& Kept : { Layout.Start, Layout.Exit, Layout.EventCell, Layout.ShrineCell, Layout.BossCell, Layout.GateInside, Layout.GateOutside }) { if (C == Kept) { return false; } }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C) || Layout.HazardCells.Contains(C)) { return false; }
		for (const FGloamRoom& Room : Layout.Rooms) { if (Room.Centre == C) { return false; } }
		// Nor may it cover the wall before a shut room, or eat into one.
		auto IsNook = [&](const FGloamNook& Nook)
		{
			return Nook.IsValid() && (Nook.Door == C || Nook.Holds(C + FIntPoint(Way.X, 0)) || Nook.Holds(C + FIntPoint(0, Way.Y)) || Nook.Holds(C + Way));
		};
		for (const FGloamNook& Nook : Layout.Secrets) { if (IsNook(Nook)) { return false; } }
		return !IsNook(Layout.Vault);
	}
}

bool GloamCuts::IsOn() { return GloamCutsLocal::SwitchSlants.GetValueOnAnyThread() != 0; }

TArray<FGloamCut> GloamCuts::Plan(const FGloamLayout& Layout)
{
	using namespace GloamCutsLocal;
	TArray<FGloamCut> Out;
	// An arena is measured for its boss, a causeway has rails in place of walls, and the harbour stays what it is.
	if (Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Causeways || Layout.Style == EGloamFloorStyle::Mooring || Layout.Cells.Num() == 0) { return Out; }
	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Layout.Seed), 0xC0B1u)));
	auto Try = [&Layout, &Out](const FIntPoint& C, const FIntPoint& Way)
	{
		FGloamCut Cut;
		Cut.Cell = C;
		Cut.Way = Way;
		Out.Add(Cut);
		// It may also have made the way at an older one narrow.
		for (int32 Index = Out.Num() - 1; Index >= 0; --Index)
		{
			const FIntPoint Off = Out[Index].Cell - C;
			if (FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y)) <= 2 && Narrowest(Layout, Out, Index) < LeastWay) { Out.Pop(); return false; }
		}
		return true;
	};
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		const int32 Most = FMath::FloorToInt32(CornersOf(Layout, Room) * MostShare);
		if (Most < 1 || Layout.Rooms[Room].bHub || Dice.FRand() < 0.25f) { continue; }
		TArray<FGloamCut> Corners;
		for (const FIntPoint& C : Layout.Rooms[Room].Cells)
		{
			const FIntPoint Way = CornerWay(Layout, C);
			if (!MayCut(Layout, C, Way)) { continue; }
			FGloamCut& One = Corners.AddDefaulted_GetRef();
			One.Cell = C;
			One.Way = Way;
		}
		for (int32 Index = Corners.Num() - 1; Index > 0; --Index) { Corners.Swap(Index, Dice.RandRange(0, Index)); }
		int32 Left = Dice.RandRange(1, Most);
		for (const FGloamCut& One : Corners) { if (Left <= 0) { break; } if (Try(One.Cell, One.Way)) { --Left; } }
	}
	// Bends of passages lose their outer corner.
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		if (Layout.Cells[Index] != EGloamCell::Passage) { continue; }
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		const FIntPoint Way = CornerWay(Layout, C);
		if (MayCut(Layout, C, Way) && Dice.FRand() < 0.6f) { Try(C, Way); }
	}
	for (FGloamCut& One : Out)
	{
		for (const FGloamCut& Other : Out) { One.bRound |= &One != &Other && Touch(LineOf(One), LineOf(Other)); }
	}
	return Out;
}

int32 GloamCuts::CornersOf(const FGloamLayout& Layout, int32 Room)
{
	int32 Count = 0;
	if (Layout.Rooms.IsValidIndex(Room)) { for (const FIntPoint& C : Layout.Rooms[Room].Cells) { Count += GloamCutsLocal::CornerWay(Layout, C).X != 0 ? 1 : 0; } }
	return Count;
}

double GloamCuts::Narrowest(const FGloamLayout& Layout, const TArray<FGloamCut>& Cuts, int32 Index)
{
	using namespace GloamCutsLocal;
	const FGloamCut& Cut = Cuts[Index];
	const FLine Mine = LineOf(Cut);
	double Least = 4.0 * Cell;
	auto Against = [&](const FLine& Wall) { if (!Touch(Mine, Wall)) { Least = FMath::Min(Least, Between(Mine, Wall)); } };
	auto SlantAt = [&Cuts](const FIntPoint& C) -> const FGloamCut*
	{
		for (const FGloamCut& One : Cuts) { if (One.Cell == C) { return &One; } }
		return nullptr;
	};
	for (int32 Y = Cut.Cell.Y - 2; Y <= Cut.Cell.Y + 2; ++Y)
	{
		for (int32 X = Cut.Cell.X - 2; X <= Cut.Cell.X + 2; ++X)
		{
			const FIntPoint C(X, Y);
			if (!Layout.IsOpen(C) || C == Cut.Cell) { continue; }
			const FGloamCut* Other = SlantAt(C);
			if (Other) { Against(LineOf(*Other)); }
			const FVector2D Low(X * Cell, Y * Cell);
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const FIntPoint Way(Side == 0 ? 1 : (Side == 2 ? -1 : 0), Side == 1 ? 1 : (Side == 3 ? -1 : 0));
				if (Layout.IsOpen(C + Way) || (Other && (Way.X == Other->Way.X || Way.Y == Other->Way.Y))) { continue; }
				const double AtX = Low.X + (Way.X > 0 ? Cell : 0.0);
				const double AtY = Low.Y + (Way.Y > 0 ? Cell : 0.0);
				Against({ FVector2D(AtX, AtY), FVector2D(AtX + (Way.X == 0 ? Cell : 0.0), AtY + (Way.Y == 0 ? Cell : 0.0)) });
			}
		}
	}
	return Least;
}

FString GloamCuts::Check(const FGloamLayout& Layout, const TArray<FGloamCut>& Cuts)
{
	using namespace GloamCutsLocal;
	TSet<FIntPoint> Seen;
	for (int32 Index = 0; Index < Cuts.Num(); ++Index)
	{
		const FGloamCut& Cut = Cuts[Index];
		if (Seen.Contains(Cut.Cell)) { return TEXT("a cell is cut twice"); }
		Seen.Add(Cut.Cell);
		if (CornerWay(Layout, Cut.Cell) != Cut.Way) { return TEXT("a slanted wall does not stand in a corner"); }
		if (!MayCut(Layout, Cut.Cell, Cut.Way)) { return TEXT("a slanted wall stands where something else belongs"); }
		if (Narrowest(Layout, Cuts, Index) < LeastWay) { return TEXT("a slanted wall makes a way too narrow"); }
	}
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		int32 Cut = 0;
		for (const FIntPoint& C : Layout.Rooms[Room].Cells) { Cut += Seen.Contains(C) ? 1 : 0; }
		if (Cut > CornersOf(Layout, Room) * MostShare) { return TEXT("a room has too many slanted walls"); }
	}
	return FString();
}

TArray<uint8> GloamCuts::ByCell(const FGloamLayout& Layout, const TArray<FGloamCut>& Cuts)
{
	TArray<uint8> Out;
	Out.Init(0, Layout.Width * Layout.Height);
	for (const FGloamCut& Cut : Cuts) { if (Layout.InGrid(Cut.Cell)) { Out[Cut.Cell.Y * Layout.Width + Cut.Cell.X] = SlantOf(Cut.Way); } }
	return Out;
}

uint8 GloamCuts::SlantOf(const FIntPoint& Way)
{
	for (int32 Index = 0; Index < 4; ++Index) { if (GloamCutsLocal::Slants[Index] == Way) { return static_cast<uint8>(Index + 1); } }
	return 0;
}

FIntPoint GloamCuts::WayOf(uint8 Slant) { return Slant >= 1 && Slant <= 4 ? GloamCutsLocal::Slants[Slant - 1] : FIntPoint(0, 0); }

bool GloamCuts::Replaces(uint8 Slant, const FIntPoint& Side)
{
	const FIntPoint Way = WayOf(Slant);
	return Slant != 0 && (Side.X != 0 ? Side.X == Way.X : Side.Y == Way.Y);
}

double GloamCuts::Before(uint8 Slant, const FVector2D& Off)
{
	// The wall runs through the middle of the cell, from corner to corner.
	const FIntPoint Way = WayOf(Slant);
	return Slant == 0 ? GloamConst::CellSize : -(Off.X * Way.X + Off.Y * Way.Y) * UE_DOUBLE_INV_SQRT_2;
}

FVector2D GloamCuts::Inset(uint8 Slant, const FVector2D& Off, double Margin)
{
	const double Short = Margin - Before(Slant, Off);
	if (Slant == 0 || Short <= 0.0) { return Off; }
	const FIntPoint Way = WayOf(Slant);
	return FVector2D(Off.X - Way.X * Short * UE_DOUBLE_INV_SQRT_2, Off.Y - Way.Y * Short * UE_DOUBLE_INV_SQRT_2);
}

GloamCuts::FSeat GloamCuts::SeatOf(uint8 Slant, double WallOut)
{
	const FIntPoint Way = WayOf(Slant);
	FSeat Out;
	Out.Off = FVector2D(Way.X * WallOut * UE_DOUBLE_INV_SQRT_2, Way.Y * WallOut * UE_DOUBLE_INV_SQRT_2);
	Out.Yaw = static_cast<float>(FMath::RadiansToDegrees(FMath::Atan2(static_cast<double>(-Way.Y), static_cast<double>(-Way.X))));
	Out.Longer = UE_SQRT_2;
	Out.bTall = Way == FIntPoint(1, 1);
	return Out;
}
