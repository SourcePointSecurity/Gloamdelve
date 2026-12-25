#include "GloamFlowGrid.h"

#include "GloamLayoutCuts.h"

namespace GloamFlowGridLocal
{
	const FIntPoint Around[8] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1),
		FIntPoint(1, 1), FIntPoint(-1, 1), FIntPoint(-1, -1), FIntPoint(1, -1) };
	constexpr float WallMargin = 46.f;      // the wizard's body plus a little air
	constexpr float Stride = 25.f;          // far smaller than a cell, so a line never skips one
}

void FGloamFlowGrid::Reset()
{
	*this = FGloamFlowGrid();
}

void FGloamFlowGrid::Load(const FGloamFloorInfo& Info)
{
	Reset();
	Map = Info;
	Map.Seen.Empty();
	Steps.Init(MAX_int32, Map.Width * Map.Height);
	Shut.Init(0, Map.Width * Map.Height);
}

void FGloamFlowGrid::AddDisc(const FVector& At, float Radius)
{
	const FIntPoint Cell = Map.WorldToCell(At);
	if (Map.InGrid(Cell)) { Discs.FindOrAdd(Map.ToIndex(Cell)).Add({ FVector2D(At), Radius }); }
}

void FGloamFlowGrid::RemoveDisc(const FVector& At)
{
	const FIntPoint Heart = Map.WorldToCell(At);
	TArray<FDisc, TInlineAllocator<4>>* Home = nullptr;
	int32 Best = INDEX_NONE;
	double BestFar = 50.0 * 50.0;
	for (int32 DY = -1; DY <= 1; ++DY)
	{
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			const FIntPoint Cell = Heart + FIntPoint(DX, DY);
			TArray<FDisc, TInlineAllocator<4>>* Here = Map.InGrid(Cell) ? Discs.Find(Map.ToIndex(Cell)) : nullptr;
			if (!Here) { continue; }
			for (int32 Index = 0; Index < Here->Num(); ++Index)
			{
				const double Far = FVector2D::DistSquared((*Here)[Index].At, FVector2D(At));
				if (Far <= BestFar) { BestFar = Far; Best = Index; Home = Here; }
			}
		}
	}
	if (Home) { Home->RemoveAtSwap(Best); }
}

bool FGloamFlowGrid::HasEdge(const FIntPoint& A, const FIntPoint& B, uint8 X, uint8 Y) const
{
	const FIntPoint First(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
	return Has(First, A.X != B.X ? X : Y);
}

void FGloamFlowGrid::PutEdge(const FIntPoint& A, const FIntPoint& B, uint8 X, uint8 Y, bool bOn)
{
	const FIntPoint First(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
	if (!Map.InGrid(First) || FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y) != 1) { return; }
	uint8& Bits = Shut[Map.ToIndex(First)];
	const uint8 Bit = A.X != B.X ? X : Y;
	Bits = static_cast<uint8>(bOn ? Bits | Bit : Bits & ~Bit);
}

void FGloamFlowGrid::BlockCell(const FIntPoint& C)
{
	if (Map.InGrid(C)) { Shut[Map.ToIndex(C)] |= BitCell; }
}

void FGloamFlowGrid::FreeCell(const FIntPoint& C)
{
	if (Map.InGrid(C)) { Shut[Map.ToIndex(C)] &= ~BitCell; }
}

void FGloamFlowGrid::SetDeep(const FIntPoint& C, bool bDeep)
{
	if (!Map.InGrid(C)) { return; }
	const int32 Index = Map.ToIndex(C);
	if (bDeep)
	{
		if (!Map.IsOpen(C)) { return; }
		Under.Add(Index, Map.Cells[Index]);
		Map.Cells[Index] = EGloamCell::Blocked;
		return;
	}
	EGloamCell Was = EGloamCell::Void;
	if (Under.RemoveAndCopyValue(Index, Was)) { Map.Cells[Index] = Was; }
}

void FGloamFlowGrid::BlockCorner(const FIntPoint& C)
{
	if (Map.InGrid(C)) { Shut[Map.ToIndex(C)] |= BitCorner; }
}

void FGloamFlowGrid::BlockEdge(const FIntPoint& A, const FIntPoint& B) { PutEdge(A, B, BitEdgeX, BitEdgeY, true); }

void FGloamFlowGrid::SetGate(const FIntPoint& Inside, const FIntPoint& Outside, bool bShut)
{
	PutEdge(Inside, Outside, BitGateX, BitGateY, bShut);
}

void FGloamFlowGrid::OpenCells(const TArray<FIntPoint>& Cells, EGloamCell As)
{
	for (const FIntPoint& C : Cells)
	{
		if (Map.InGrid(C)) { Map.Cells[Map.ToIndex(C)] = As; }
	}
}

bool FGloamFlowGrid::IsWhole(const FIntPoint& From) const
{
	TArray<bool> Seen;
	Seen.Init(false, Map.Cells.Num());
	int32 Wanted = 0;
	for (int32 Index = 0; Index < Map.Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % Map.Width, Index / Map.Width);
		Wanted += Map.IsOpen(C) && !Has(C, BitCell) ? 1 : 0;
	}
	if (!Map.IsOpen(From) || Has(From, BitCell)) { return false; }
	TArray<FIntPoint> Queue;
	Queue.Reserve(Wanted);
	Queue.Add(From);
	Seen[Map.ToIndex(From)] = true;
	for (const FIntPoint& Root : Roots)
	{
		if (!Map.IsOpen(Root) || Has(Root, BitCell)) { return false; }
		if (!Seen[Map.ToIndex(Root)]) { Seen[Map.ToIndex(Root)] = true; Queue.Add(Root); }
	}
	for (int32 Next = 0; Next < Queue.Num(); ++Next)
	{
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FIntPoint There = Queue[Next] + GloamFlowGridLocal::Around[Side];
			if (!Map.InGrid(There) || Seen[Map.ToIndex(There)] || !CanStep(Queue[Next], There)) { continue; }
			Seen[Map.ToIndex(There)] = true;
			Queue.Add(There);
		}
	}
	return Queue.Num() == Wanted;
}

bool FGloamFlowGrid::IsFree(const FVector& At, float Margin) const
{
	const FIntPoint Heart = Map.WorldToCell(At);
	if (!Map.IsOpen(Heart)) { return false; }
	if (Discs.Num() == 0) { return true; }
	const FVector2D Flat(At);
	for (int32 DY = -1; DY <= 1; ++DY)
	{
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			const FIntPoint Cell = Heart + FIntPoint(DX, DY);
			const TArray<FDisc, TInlineAllocator<4>>* Here = Map.InGrid(Cell) ? Discs.Find(Map.ToIndex(Cell)) : nullptr;
			if (!Here) { continue; }
			for (const FDisc& Disc : *Here)
			{
				if (FVector2D::DistSquared(Disc.At, Flat) < FMath::Square(Disc.Radius + Margin)) { return false; }
			}
		}
	}
	return true;
}

FVector FGloamFlowGrid::Inset(const FVector& At) const
{
	const FIntPoint Cell = Map.WorldToCell(At);
	if (!Map.IsOpen(Cell)) { return At; }
	const FVector Middle = Map.CellToWorld(Cell);
	const double Limit = GloamConst::CellSize * 0.5 - GloamFlowGridLocal::WallMargin;
	FVector Out = At;
	if (!Map.IsOpen(Cell + FIntPoint(1, 0)))  { Out.X = FMath::Min(Out.X, Middle.X + Limit); }
	if (!Map.IsOpen(Cell + FIntPoint(-1, 0))) { Out.X = FMath::Max(Out.X, Middle.X - Limit); }
	if (!Map.IsOpen(Cell + FIntPoint(0, 1)))  { Out.Y = FMath::Min(Out.Y, Middle.Y + Limit); }
	if (!Map.IsOpen(Cell + FIntPoint(0, -1))) { Out.Y = FMath::Max(Out.Y, Middle.Y - Limit); }

	// A wall corner that sticks out between two open sides.
	const FVector Off = Out - Middle;
	const FIntPoint Way(Off.X > 0.0 ? 1 : -1, Off.Y > 0.0 ? 1 : -1);
	if (FMath::Abs(Off.X) > Limit && FMath::Abs(Off.Y) > Limit && !Map.IsOpen(Cell + Way))
	{
		if (FMath::Abs(Off.X) < FMath::Abs(Off.Y)) { Out.X = Middle.X + Way.X * Limit; }
		else { Out.Y = Middle.Y + Way.Y * Limit; }
	}
	// A slanted wall cuts this cell in half.
	const int32 Here = Map.ToIndex(Cell);
	if (Map.Slants.IsValidIndex(Here) && Map.Slants[Here] != 0)
	{
		const FVector2D Moved = GloamCuts::Inset(Map.Slants[Here], FVector2D(Out.X - Middle.X, Out.Y - Middle.Y), GloamFlowGridLocal::WallMargin);
		Out.X = Middle.X + Moved.X;
		Out.Y = Middle.Y + Moved.Y;
	}
	return Out;
}

bool FGloamFlowGrid::CanCross(const FIntPoint& A, const FIntPoint& B) const
{
	if (!Map.IsOpen(A) || !Map.IsOpen(B)) { return false; }
	const FIntPoint Way = B - A;
	if (FMath::Abs(Way.X) > 1 || FMath::Abs(Way.Y) > 1) { return false; }
	if ((Way.X == 0) != (Way.Y == 0) && HasEdge(A, B, BitGateX, BitGateY)) { return false; }
	return Way.X == 0 || Way.Y == 0 || Map.IsOpen(A + FIntPoint(Way.X, 0)) || Map.IsOpen(A + FIntPoint(0, Way.Y));
}

bool FGloamFlowGrid::CanStep(const FIntPoint& A, const FIntPoint& B) const
{
	if (!CanCross(A, B) || Has(B, BitCell)) { return false; }
	const FIntPoint Way = B - A;
	if (Way.X == 0 || Way.Y == 0) { return !HasEdge(A, B, BitEdgeX, BitEdgeY); }
	const FIntPoint SideX = A + FIntPoint(Way.X, 0);
	const FIntPoint SideY = A + FIntPoint(0, Way.Y);
	return Map.IsOpen(SideX) && Map.IsOpen(SideY) && !Has(SideX, BitCell) && !Has(SideY, BitCell)
		&& !HasEdge(A, SideX, BitEdgeX, BitEdgeY) && !HasEdge(A, SideY, BitEdgeX, BitEdgeY)
		&& !HasEdge(SideX, B, BitEdgeX, BitEdgeY) && !HasEdge(SideY, B, BitEdgeX, BitEdgeY)
		&& !Has(FIntPoint(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y)), BitCorner);
}

FVector FGloamFlowGrid::Clamp(const FVector& From, const FVector& To) const
{
	FIntPoint Cell = Map.WorldToCell(From);
	if (!Map.IsOpen(Cell)) { return From; }
	FVector Good = From;
	Good.Z = To.Z;
	const int32 Count = FMath::Max(1, FMath::CeilToInt32(FVector::Dist2D(From, To) / GloamFlowGridLocal::Stride));
	for (int32 Index = 1; Index <= Count; ++Index)
	{
		FVector At = FMath::Lerp(From, To, double(Index) / Count);
		const FIntPoint Next = Map.WorldToCell(At);
		if (Next != Cell)
		{
			if (!CanCross(Cell, Next)) { break; }
			Cell = Next;
		}
		// Small solid things are passed over, but the line never ends inside one.
		At = Inset(At);
		if (IsFree(At, 30.f)) { Good = FVector(At.X, At.Y, To.Z); }
	}
	return Good;
}

bool FGloamFlowGrid::FindFreeNear(const FVector& Wanted, float Margin, FVector& Out) const
{
	auto Try = [this, Margin, &Out](const FVector& At)
	{
		if (!Map.IsOpen(Map.WorldToCell(At))) { return false; }
		const FVector Moved = Inset(At);
		if (!IsFree(Moved, Margin)) { return false; }
		Out = Moved;
		return true;
	};
	if (Try(Wanted)) { return true; }
	for (float Radius = 60.f; Radius <= 1200.f; Radius += 60.f)
	{
		const int32 Count = FMath::Clamp(FMath::RoundToInt32(Radius / 15.f), 8, 32);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / Count;
			if (Try(Wanted + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Radius)) { return true; }
		}
	}
	return false;
}

bool FGloamFlowGrid::IsLineClear(const FVector& From, const FVector& To) const
{
	FIntPoint Cell = Map.WorldToCell(From);
	if (!Map.IsOpen(Cell)) { return false; }
	const int32 Count = FMath::Max(1, FMath::CeilToInt32(FVector::Dist2D(From, To) / GloamFlowGridLocal::Stride));
	for (int32 Index = 1; Index <= Count; ++Index)
	{
		const FVector At = FMath::Lerp(From, To, double(Index) / Count);
		const FIntPoint Next = Map.WorldToCell(At);
		if (Next != Cell)
		{
			if (!CanCross(Cell, Next)) { return false; }
			Cell = Next;
		}
		// Too close to a wall also means that a body on this line would catch on a corner.
		if (!IsFree(At, 25.f) || FVector::DistSquared2D(Inset(At), At) > 25.0 * 25.0) { return false; }
	}
	return true;
}

void FGloamFlowGrid::FlowFrom(const FIntPoint& HeroCell)
{
	Steps.Init(MAX_int32, Map.Width * Map.Height);
	if (!Map.IsOpen(HeroCell)) { return; }
	TArray<FIntPoint> Queue;
	Queue.Reserve(Steps.Num());
	Queue.Add(HeroCell);
	Steps[Map.ToIndex(HeroCell)] = 0;
	for (int32 Next = 0; Next < Queue.Num(); ++Next)
	{
		const FIntPoint Here = Queue[Next];
		const int32 Done = Steps[Map.ToIndex(Here)];
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FIntPoint There = Here + GloamFlowGridLocal::Around[Side];
			if (!CanStep(Here, There)) { continue; }
			int32& Value = Steps[Map.ToIndex(There)];
			if (Value == MAX_int32) { Value = Done + 1; Queue.Add(There); }
		}
	}
}

int32 FGloamFlowGrid::StepsAt(const FIntPoint& Cell) const
{
	return Map.InGrid(Cell) && Steps.IsValidIndex(Map.ToIndex(Cell)) ? Steps[Map.ToIndex(Cell)] : MAX_int32;
}

FVector FGloamFlowGrid::Direction(const FVector& From, const FVector& HeroAt) const
{
	if (!IsLoaded()) { return FVector::ZeroVector; }
	const FIntPoint Here = Map.WorldToCell(From);
	if (!Map.IsOpen(Here))
	{
		// Pushed off the grid: head back to the nearest open cell.
		FVector Back;
		return FindFreeNear(From, 0.f, Back) ? (Back - From).GetSafeNormal2D() : FVector::ZeroVector;
	}

	const int32 Now = StepsAt(Here);
	if (Now == 0 || (Now <= 3 && IsLineClear(From, HeroAt))) { return (HeroAt - From).GetSafeNormal2D(); }

	FIntPoint Best = Here;
	int32 BestSteps = Now;
	for (const FIntPoint& Step : GloamFlowGridLocal::Around)
	{
		const FIntPoint Next = Here + Step;
		const int32 There = StepsAt(Next);
		if (There < BestSteps && CanStep(Here, Next)) { BestSteps = There; Best = Next; }
	}
	if (Best == Here) { return FVector::ZeroVector; }

	FVector Aim = Map.CellToWorld(Best);
	const FIntPoint Way = Best - Here;
	const bool bDoorway = (Way.X == 0 || Way.Y == 0) && Map.Cells[Map.ToIndex(Here)] != Map.Cells[Map.ToIndex(Best)];
	if (bDoorway)
	{
		// Doorways may hold an arch, so line up with the opening before going through.
		const FVector Middle = Map.CellToWorld(Here);
		const double Aside = Way.X != 0 ? From.Y - Middle.Y : From.X - Middle.X;
		const double Along = Way.X != 0 ? (From.X - Middle.X) * Way.X : (From.Y - Middle.Y) * Way.Y;
		if (FMath::Abs(Aside) > 45.0 && Along < GloamConst::CellSize * 0.5 - 20.0)
		{
			Aim = Middle + FVector(Way.X, Way.Y, 0.0) * (GloamConst::CellSize * 0.5 - 90.0);
		}
	}
	return (Aim - From).GetSafeNormal2D();
}
