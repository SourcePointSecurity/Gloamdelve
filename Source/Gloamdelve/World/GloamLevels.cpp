#include "GloamLevels.h"
#include "Rules/GloamAtlas.h"

#include "GloamLayout.h"
#include "GloamLayoutShapes5.h"
#include "HAL/IConsoleManager.h"

namespace GloamLevelsLocal
{
	TAutoConsoleVariable<int32> LevelSwitch(TEXT("Gloam.Trial.Levels"), 1,
		TEXT("0: every floor is flat, as in round four. 1: from floor 4 on two floors in five have two levels, from floor 16 on three as well. 2 or 3: every plain floor has that many"));

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	constexpr int32 SheetSide = GloamConst::MaxGrid;
	int32 ForcedCount = 0;                  // set by FForce only

	// Largest step along one axis.
	int32 Far(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	// Cells from a box, 0 inside it.
	int32 FromBox(const FIntPoint& C, const FIntPoint& Low, const FIntPoint& High)
	{
		const int32 X = FMath::Max(FMath::Max(Low.X - C.X, C.X - High.X), 0);
		const int32 Y = FMath::Max(FMath::Max(Low.Y - C.Y, C.Y - High.Y), 0);
		return FMath::Max(X, Y);
	}

	template <typename T>
	void Mix(TArray<T>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); }
	}

	// One level as it came off its own sheet.
	struct FPiece
	{
		TArray<EGloamCell> Cells;           // Size.X * Size.Y
		TArray<FGloamRoom> Rooms;           // from the corner of the piece
		FIntPoint Size = FIntPoint(0, 0);
		FIntPoint At = FIntPoint(1, 1);     // where its corner goes on the common sheet
		EGloamFloorStyle Style = EGloamFloorStyle::Rings;
		EGloamShape5 Shape = EGloamShape5::None;
	};

	bool CarvePiece(FPiece& Piece, FRandomStream& Rng, int32 Target, GloamLevels::FCarveLevel Carve)
	{
		TArray<EGloamCell> Sheet;
		Sheet.Init(EGloamCell::Void, SheetSide * SheetSide);
		Piece.Rooms.Reset();
		Carve(Rng, Piece.Style, Piece.Shape, Target, Sheet, Piece.Rooms);
		// Never more than asked for: all levels together are no longer than a flat floor.
		if (Piece.Rooms.Num() < FMath::Max(GloamLevels::LeastRooms, Target - 2) || Piece.Rooms.Num() > Target) { return false; }
		FIntPoint Low(SheetSide, SheetSide);
		FIntPoint High(-1, -1);
		for (int32 Index = 0; Index < Sheet.Num(); ++Index)
		{
			if (Sheet[Index] == EGloamCell::Void) { continue; }
			const FIntPoint C(Index % SheetSide, Index / SheetSide);
			Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
			High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
		}
		if (High.X < 0) { return false; }
		Piece.Size = High - Low + FIntPoint(1, 1);
		Piece.Cells.Init(EGloamCell::Void, Piece.Size.X * Piece.Size.Y);
		for (int32 Y = 0; Y < Piece.Size.Y; ++Y)
		{
			for (int32 X = 0; X < Piece.Size.X; ++X) { Piece.Cells[Y * Piece.Size.X + X] = Sheet[(Y + Low.Y) * SheetSide + X + Low.X]; }
		}
		for (FGloamRoom& Room : Piece.Rooms)
		{
			Room.Centre -= Low;
			for (FIntPoint& C : Room.Cells) { C -= Low; }
		}
		return true;
	}

	bool IsApart(const FPiece& A, const FPiece& B)
	{
		const FIntPoint EndA = A.At + A.Size;
		const FIntPoint EndB = B.At + B.Size;
		return B.At.X - EndA.X >= GloamLevels::Gap || A.At.X - EndB.X >= GloamLevels::Gap || B.At.Y - EndA.Y >= GloamLevels::Gap || A.At.Y - EndB.Y >= GloamLevels::Gap;
	}

	bool FitsHere(const TArray<FPiece>& Pieces, int32 Which)
	{
		const FPiece& One = Pieces[Which];
		if (One.At.X < 1 || One.At.Y < 1 || One.At.X + One.Size.X > SheetSide - 1 || One.At.Y + One.Size.Y > SheetSide - 1) { return false; }
		for (int32 Other = 0; Other < Pieces.Num(); ++Other) { if (Other != Which && !IsApart(One, Pieces[Other])) { return false; } }
		return true;
	}

	// Every piece into a corner of the sheet of its own, in an order that differs, then all of them together until the gaps are as
	// narrow as they may be: a small grid costs the navmesh less.
	bool Pack(TArray<FPiece>& Pieces, FRandomStream& Rng)
	{
		TArray<FIntPoint> Corners = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(1, 1) };
		for (int32 Try = 0; Try < 24; ++Try)
		{
			Mix(Corners, Rng);
			for (int32 Which = 0; Which < Pieces.Num(); ++Which)
			{
				FPiece& One = Pieces[Which];
				One.At = FIntPoint(Corners[Which].X ? SheetSide - 1 - One.Size.X : 1, Corners[Which].Y ? SheetSide - 1 - One.Size.Y : 1);
			}
			bool bGood = true;
			for (int32 Which = 0; Which < Pieces.Num() && bGood; ++Which) { bGood = FitsHere(Pieces, Which); }
			if (!bGood) { continue; }
			const bool bFirstX = Rng.FRand() < 0.5f;
			for (int32 Go = 0; Go < 2; ++Go)
			{
				const FIntPoint Step = (Go == 0) == bFirstX ? FIntPoint(1, 0) : FIntPoint(0, 1);
				for (bool bMoved = true; bMoved;)
				{
					bMoved = false;
					for (int32 Which = 0; Which < Pieces.Num(); ++Which)
					{
						Pieces[Which].At -= Step;
						if (FitsHere(Pieces, Which)) { bMoved = true; }
						else { Pieces[Which].At += Step; }
					}
				}
			}
			return true;
		}
		return false;
	}

	// ---------------------------------------------------------------- Mouths

	struct FMouth
	{
		FIntPoint At;
		FIntPoint Way;
		int32 Room;
	};

	bool IsRoomAround(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (int32 DY = -1; DY <= 1; ++DY)
		{
			for (int32 DX = -1; DX <= 1; ++DX) { if (Layout.At(C + FIntPoint(DX, DY)) != EGloamCell::Room) { return false; } }
		}
		return true;
	}

	bool NearDoor(const FGloamLayout& Layout, const FIntPoint& C, int32 Reach)
	{
		for (const FGloamNook& Nook : Layout.Secrets) { if (Far(C, Nook.Door) <= Reach || Nook.Holds(C)) { return true; } }
		return Layout.Vault.IsValid() && (Far(C, Layout.Vault.Door) <= Reach || Layout.Vault.Holds(C));
	}

	// A cell that can be closed without cutting anything: open ground all round, or one straight wall behind it.
	bool MayBeShaft(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (Layout.At(C) != EGloamCell::Room) { return false; }
		if (IsRoomAround(Layout, C)) { return true; }
		for (const FIntPoint& Way : Ways)
		{
			const FIntPoint Aside(Way.Y, Way.X);
			bool bGood = true;
			for (int32 Along = -1; Along <= 1 && bGood; ++Along)
			{
				for (int32 Step = -1; Step <= 1 && bGood; ++Step)
				{
					const EGloamCell Cell = Layout.At(C + Way * Along + Aside * Step);
					bGood = Cell == (Along == 1 ? EGloamCell::Void : EGloamCell::Room) && !(Along == 1 && NearDoor(Layout, C + Way * Along + Aside * Step, 0));
				}
			}
			if (bGood) { return true; }
		}
		return false;
	}

	// Places on one level where a stair, a ladder or a lift can lean on a wall.
	TArray<FMouth> WallMouths(const FGloamLayout& Layout, int32 Level)
	{
		TArray<FMouth> Out;
		const bool bPads = Layout.Style == EGloamFloorStyle::Causeways;     // low rims all round, so any side will do
		for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
		{
			const FGloamRoom& Room = Layout.Rooms[Index];
			if (Room.bHub || Layout.Levels.LevelOf(Room.Centre) != Level) { continue; }
			for (const FIntPoint& C : Room.Cells)
			{
				// The middle stays free for the hatch, the start or an event.
				if (Layout.At(C) != EGloamCell::Room || Far(C, Room.Centre) < 2 || NearDoor(Layout, C, 1)) { continue; }
				bool bByPassage = false;
				for (const FIntPoint& Way : Ways) { bByPassage |= Layout.At(C + Way) == EGloamCell::Passage; }
				if (bByPassage) { continue; }
				// Only the far walls are tall and in full view of the camera.
				for (int32 Side = 0; Side < (bPads ? 4 : 2); ++Side)
				{
					const FIntPoint Way = Ways[Side];
					if (Layout.At(C + Way) == EGloamCell::Void && !NearDoor(Layout, C + Way, 0) && Layout.At(C - Way) == EGloamCell::Room) { Out.Add({ C, Way, Index }); }
				}
			}
		}
		return Out;
	}

	// Places in the open: for the shaft of a hole, or for whoever falls out of one.
	TArray<FMouth> OpenMouths(const FGloamLayout& Layout, int32 Level, bool bShaft)
	{
		TArray<FMouth> Out;
		for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
		{
			const FGloamRoom& Room = Layout.Rooms[Index];
			if (Room.bHub || Layout.Levels.LevelOf(Room.Centre) != Level) { continue; }
			for (const FIntPoint& C : Room.Cells)
			{
				if (Far(C, Room.Centre) < 2 || NearDoor(Layout, C, 1) || !(bShaft ? MayBeShaft(Layout, C) : IsRoomAround(Layout, C))) { continue; }
				if (!bShaft) { Out.Add({ C, FIntPoint(0, 0), Index }); continue; }
				// One steps in from the side of the middle of the room.
				const FIntPoint Off = Room.Centre - C;
				const FIntPoint From = FMath::Abs(Off.X) >= FMath::Abs(Off.Y) ? FIntPoint(Off.X > 0 ? 1 : -1, 0) : FIntPoint(0, Off.Y > 0 ? 1 : -1);
				if (Far(C + From, Room.Centre) >= 1) { Out.Add({ C + From, FIntPoint(-From.X, -From.Y), Index }); }
			}
		}
		return Out;
	}

	// One of the places, in a room without another mouth if there is such a room, and rather far from the others: the way from one
	// link to the next should lead through the level.
	bool PickMouth(const FGloamLayout& Layout, const TArray<FMouth>& From, FRandomStream& Rng, FMouth& Out)
	{
		if (From.Num() == 0) { return false; }
		int32 Best = -1;
		for (int32 Try = 0; Try < 24; ++Try)
		{
			const FMouth& One = From[Rng.RandRange(0, From.Num() - 1)];
			int32 Near = 18;                // further than this is no better, so that they are not always in the corners
			bool bShared = false;
			for (const FGloamLevelLink& Link : Layout.Levels.Links)
			{
				for (const bool bTop : { true, false })
				{
					const FIntPoint& Other = Link.Mouth(bTop);
					if (Other.X < 0 || Link.LevelAt(bTop) != Layout.Levels.LevelOf(One.At)) { continue; }
					Near = FMath::Min(Near, Far(One.At, Other));
					bShared |= (bTop ? Link.TopRoom : Link.FootRoom) == One.Room;
				}
			}
			if (Near < 4) { continue; }     // two prompts at once, and pieces that touch
			const int32 Worth = Near + (bShared ? 0 : 100);
			if (Worth > Best) { Best = Worth; Out = One; }
		}
		return Best >= 0;
	}

	bool AddLink(FGloamLayout& Layout, FRandomStream& Rng, EGloamLink Kind, int32 Upper, int32 Lower)
	{
		const bool bHole = Kind == EGloamLink::Hole;
		FMouth Top;
		FMouth Foot;
		if (!PickMouth(Layout, bHole ? OpenMouths(Layout, Upper, true) : WallMouths(Layout, Upper), Rng, Top)) { return false; }
		if (!PickMouth(Layout, bHole ? OpenMouths(Layout, Lower, false) : WallMouths(Layout, Lower), Rng, Foot)) { return false; }
		FGloamLevelLink& Link = Layout.Levels.Links.AddDefaulted_GetRef();
		Link.Kind = Kind;
		Link.Upper = Upper;
		Link.Lower = Lower;
		Link.Top = Top.At;
		Link.TopWay = Top.Way;
		Link.TopRoom = Top.Room;
		Link.Foot = Foot.At;
		Link.FootWay = Foot.Way;
		Link.FootRoom = Foot.Room;
		if (bHole)
		{
			const FIntPoint Shaft = Link.Shaft();
			Layout.Cells[Shaft.Y * Layout.Width + Shaft.X] = EGloamCell::Blocked;
			Layout.Rooms[Top.Room].Cells.RemoveAll([&Shaft](const FIntPoint& C) { return C == Shaft; });
		}
		return true;
	}

	// ---------------------------------------------------------------- Ways over the links

	struct FWalk
	{
		TArray<int32> Steps;
		TArray<int32> Before;               // the cell one comes from
		TArray<int32> By;                   // the link one came by: 2 * index, plus 1 when used from the top. INDEX_NONE: on foot
	};

	FWalk WalkFrom(const FGloamLayout& Layout, const FIntPoint& From)
	{
		FWalk Out;
		const int32 Count = Layout.Width * Layout.Height;
		Out.Steps.Init(INDEX_NONE, Count);
		Out.Before.Init(INDEX_NONE, Count);
		Out.By.Init(INDEX_NONE, Count);
		if (!Layout.IsOpen(From)) { return Out; }
		struct FTry { int32 To; int32 Before; int32 By; };
		// Rings[n] holds what is reached with n more steps; links are longer than one step, so more than one ring is open.
		TArray<FTry> Rings[GloamLevels::LinkSteps + 1];
		Rings[0].Add({ From.Y * Layout.Width + From.X, INDEX_NONE, INDEX_NONE });
		int32 Idle = 0;
		for (int32 Done = 0; Idle <= GloamLevels::LinkSteps; ++Done)
		{
			TArray<FTry> Here = MoveTemp(Rings[Done % (GloamLevels::LinkSteps + 1)]);
			Rings[Done % (GloamLevels::LinkSteps + 1)].Reset();
			Idle = Here.Num() > 0 ? 0 : Idle + 1;
			for (const FTry& One : Here)
			{
				if (Out.Steps[One.To] != INDEX_NONE) { continue; }
				Out.Steps[One.To] = Done;
				Out.Before[One.To] = One.Before;
				Out.By[One.To] = One.By;
				const FIntPoint C(One.To % Layout.Width, One.To / Layout.Width);
				for (const FIntPoint& Way : Ways)
				{
					const FIntPoint Next = C + Way;
					if (Layout.IsOpen(Next)) { Rings[(Done + 1) % (GloamLevels::LinkSteps + 1)].Add({ Next.Y * Layout.Width + Next.X, One.To, INDEX_NONE }); }
				}
				for (int32 Index = 0; Index < Layout.Levels.Links.Num(); ++Index)
				{
					const FGloamLevelLink& Link = Layout.Levels.Links[Index];
					const bool bTop = Link.Top == C;
					if (!bTop && (Link.Foot != C || !Link.GoesUp())) { continue; }
					const FIntPoint& There = Link.Mouth(!bTop);
					if (Layout.IsOpen(There)) { Rings[(Done + GloamLevels::LinkSteps) % (GloamLevels::LinkSteps + 1)].Add({ There.Y * Layout.Width + There.X, One.To, Index * 2 + (bTop ? 1 : 0) }); }
				}
			}
		}
		return Out;
	}

	// True when the open cells of every level hang together without any link. Shut: cells that count as closed.
	bool AreLevelsWhole(const FGloamLayout& Layout, const TArray<FIntPoint>& Shut)
	{
		TArray<bool> Seen;
		Seen.Init(false, Layout.Cells.Num());
		int32 Wanted = 0;
		for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index) { Wanted += Layout.IsOpen(FIntPoint(Index % Layout.Width, Index / Layout.Width)) ? 1 : 0; }
		for (const FIntPoint& C : Shut)
		{
			if (Layout.IsOpen(C) && !Seen[C.Y * Layout.Width + C.X]) { Seen[C.Y * Layout.Width + C.X] = true; --Wanted; }
		}
		TArray<FIntPoint> Queue;
		auto Reach = [&Layout, &Seen, &Queue](const FIntPoint& C)
		{
			if (!Layout.IsOpen(C) || Seen[C.Y * Layout.Width + C.X]) { return; }
			Seen[C.Y * Layout.Width + C.X] = true;
			Queue.Add(C);
		};
		Reach(Layout.Start);
		for (const FIntPoint& C : GloamLevels::Roots(Layout)) { Reach(C); }
		for (int32 Next = 0; Next < Queue.Num(); ++Next)
		{
			const FIntPoint Here = Queue[Next];
			for (const FIntPoint& Way : Ways) { Reach(Here + Way); }
		}
		return Queue.Num() == Wanted;
	}
}

// ---------------------------------------------------------------- The plan

int32 FGloamLevelPlan::LevelOf(const FIntPoint& Cell) const
{
	int32 Best = 0;
	int32 Least = MAX_int32;
	for (int32 Index = 0; Index < Levels.Num(); ++Index)
	{
		const int32 Away = GloamLevelsLocal::FromBox(Cell, Levels[Index].Low, Levels[Index].High);
		if (Away < Least) { Least = Away; Best = Index; }
	}
	return Best;
}

bool FGloamLevelPlan::IsMouth(const FIntPoint& Cell, int32 Reach) const
{
	for (const FGloamLevelLink& Link : Links)
	{
		if (GloamLevelsLocal::Far(Cell, Link.Top) <= Reach || GloamLevelsLocal::Far(Cell, Link.Foot) <= Reach) { return true; }
		if (Link.Kind == EGloamLink::Hole && GloamLevelsLocal::Far(Cell, Link.Shaft()) <= Reach) { return true; }
	}
	return false;
}

bool FGloamLevelPlan::HasShaftIn(int32 Room) const
{
	for (const FGloamLevelLink& Link : Links) { if (Link.Kind == EGloamLink::Hole && Link.TopRoom == Room) { return true; } }
	return false;
}

EGloamLevelAir FGloamLevelPlan::AirAt(const FIntPoint& Cell) const
{
	return IsFlat() ? EGloamLevelAir::Plain : Levels[LevelOf(Cell)].Air;
}

int32 GloamLevels::CountFor(int32 Seed, int32 Floor, EGloamFloorStyle Style, EGloamBiome Biome)
{
	if (Style == EGloamFloorStyle::Arena || Style == EGloamFloorStyle::Mooring || Style >= EGloamFloorStyle::Count) { return 1; }
	if (GloamLevelsLocal::ForcedCount > 0) { return FMath::Min(GloamLevelsLocal::ForcedCount, MostLevels); }
	const int32 Mode = GloamLevelsLocal::LevelSwitch.GetValueOnAnyThread();
	if (Mode <= 0) { return 1; }
	if (Mode >= 2) { return FMath::Min(Mode, MostLevels); }
	if (Biome == EGloamBiome::Rootwell) { return MostLevels; }
	if (Floor < LeastFloor) { return 1; }
	FRandomStream Coin(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x1E7E15u)));
	// Deep chambers and tall keeps are more often linked vertically. Exposed coasts
	// favour broad single maps, with room for islands and paired layouts.
	const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome);
	if (Coin.FRand() >= (Land ? Land->Levels : FloorShare)) { return 1; }
	return Floor >= DeepFloor && Coin.FRand() < (Land ? Land->ThirdLevel : 0.5f) ? 3 : 2;
}

bool GloamLevels::MustHave(EGloamBiome Biome)
{
	return GloamLevelsLocal::ForcedCount > 0 || GloamLevelsLocal::LevelSwitch.GetValueOnAnyThread() >= 2 || Biome == EGloamBiome::Rootwell;
}

bool GloamLevels::Draw(int32 Count, FRandomStream& Rng, int32 Target, EGloamFloorStyle Style, TConstArrayView<EGloamShape5> Promised, FCarveLevel Carve,
	TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms, FGloamLevelPlan& Plan)
{
	using namespace GloamLevelsLocal;
	if (Count < 2 || Count > MostLevels || Cells.Num() != SheetSide * SheetSide) { return false; }

	// The rooms of a flat floor, shared out unevenly.
	const int32 Total = FMath::Clamp(Target, Count * LeastRooms, Count * MostRooms);
	TArray<int32> Share;
	Share.Init(LeastRooms, Count);
	for (int32 Left = Total - Count * LeastRooms; Left > 0;)
	{
		const int32 Which = Rng.RandRange(0, Count - 1);
		if (Share[Which] >= MostRooms) { continue; }
		++Share[Which];
		--Left;
	}

	// One level keeps the floor's style, the others take recipes of their own. Causeways stand in open water and have no walls: they
	// go only with their like, because the builder dresses the whole floor in one style.
	TArray<EGloamFloorStyle> Others = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Hive };
	const EGloamFloorStyle NextStyle = Promised.Num() > 1 ? GloamShapes5::StyleOf(Promised[1]) : Style;
	Others.RemoveAll([Style, NextStyle](EGloamFloorStyle One) { return One == Style || One == NextStyle; });
	Mix(Others, Rng);
	const int32 Own = Rng.RandRange(0, Count - 1);
	TArray<FPiece> Pieces;
	Pieces.SetNum(Count);
	TArray<EGloamFloorStyle> Wish;
	for (int32 Level = 0, Next = 0; Level < Count; ++Level) { Wish.Add(Style == EGloamFloorStyle::Causeways || Level == Own ? Style : (Level == (Own + 1) % Count && Promised.Num() > 1 ? NextStyle : Others[Next++])); }
	TArray<EGloamShape5> Shapes;
	Shapes.Init(EGloamShape5::None, Count);
	for (int32 Index = 0; Index < FMath::Min(Promised.Num(), Count); ++Index) { Shapes[(Own + Index) % Count] = Promised[Index]; }

	auto CarveOne = [&Pieces, &Wish, &Shapes, &Share, &Rng, Carve](int32 Level)
	{
		for (int32 Try = 0; Try < 14; ++Try)
		{
			Pieces[Level].Style = Wish[Level];
			Pieces[Level].Shape = Shapes[Level];
			if (CarvePiece(Pieces[Level], Rng, Share[Level], Carve)) { return true; }
		}
		return false;
	};
	for (int32 Level = 0; Level < Count; ++Level) { if (!CarveOne(Level)) { return false; } }
	for (int32 Again = 0; !Pack(Pieces, Rng); ++Again)
	{
		// Too large together: the largest is carved once more, smaller from the third time on.
		if (Again >= 8) { return false; }
		int32 Widest = 0;
		for (int32 Level = 1; Level < Count; ++Level) { if (Pieces[Level].Size.GetMax() > Pieces[Widest].Size.GetMax()) { Widest = Level; } }
		if (Again >= 2 && Share[Widest] > LeastRooms) { --Share[Widest]; }
		if (!CarveOne(Widest)) { return false; }
	}

	Cells.Init(EGloamCell::Void, SheetSide * SheetSide);
	Rooms.Reset();
	Plan = FGloamLevelPlan();
	for (FPiece& Piece : Pieces)
	{
		FGloamLevel& Level = Plan.Levels.AddDefaulted_GetRef();
		Level.Low = Piece.At;
		Level.High = Piece.At + Piece.Size - FIntPoint(1, 1);
		Level.Style = Piece.Style;
		Level.Shape = Piece.Shape;
		Level.Rooms = Piece.Rooms.Num();
		for (int32 Index = 0; Index < Piece.Cells.Num(); ++Index)
		{
			const FIntPoint C = Piece.At + FIntPoint(Index % Piece.Size.X, Index / Piece.Size.X);
			Cells[C.Y * SheetSide + C.X] = Piece.Cells[Index];
		}
		for (FGloamRoom& Room : Piece.Rooms)
		{
			Room.Centre += Piece.At;
			for (FIntPoint& C : Room.Cells) { C += Piece.At; }
			Rooms.Add(MoveTemp(Room));
		}
	}

	// The fence: all cells that are as far from one level as from the next.
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % SheetSide, Index / SheetSide);
		if (C.X < 1 || C.Y < 1 || C.X >= SheetSide - 1 || C.Y >= SheetSide - 1 || Cells[Index] != EGloamCell::Void) { continue; }
		int32 First = MAX_int32;
		int32 Second = MAX_int32;
		for (const FGloamLevel& Level : Plan.Levels)
		{
			const int32 Away = FromBox(C, Level.Low, Level.High);
			if (Away < First) { Second = First; First = Away; }
			else { Second = FMath::Min(Second, Away); }
		}
		if (First > 0 && Second - First <= 1) { Cells[Index] = EGloamCell::Blocked; }
	}
	return true;
}

void GloamLevels::Settle(TArray<EGloamCell>& Cells, const FGloamLevelPlan& Plan)
{
	using namespace GloamLevelsLocal;
	if (Plan.IsFlat() || Cells.Num() != SheetSide * SheetSide) { return; }
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		if (Cells[Index] != EGloamCell::Blocked) { continue; }
		// Wells and chasms lie inside a box, the fence never does.
		const FIntPoint C(Index % SheetSide, Index / SheetSide);
		bool bInside = false;
		for (const FGloamLevel& Level : Plan.Levels) { bInside |= FromBox(C, Level.Low, Level.High) == 0; }
		if (!bInside) { Cells[Index] = EGloamCell::Void; }
	}
}

void GloamLevels::Follow(FGloamLevelPlan& Plan, const FIntPoint& Shift)
{
	for (FGloamLevel& Level : Plan.Levels) { Level.Low += Shift; Level.High += Shift; }
}

// ---------------------------------------------------------------- Links and rooms

bool GloamLevels::PickLinks(FGloamLayout& Layout, FRandomStream& Rng)
{
	using namespace GloamLevelsLocal;
	Layout.Levels.Links.Reset();
	const int32 Count = Layout.Levels.Levels.Num();
	TArray<EGloamLink> Kinds = { EGloamLink::Ladder, EGloamLink::Hole, EGloamLink::Lift };
	Mix(Kinds, Rng);
	for (int32 Upper = 0; Upper + 1 < Count; ++Upper)
	{
		// The stair is for everybody, so no level can become a trap. The second way is another kind for each pair.
		if (!AddLink(Layout, Rng, EGloamLink::Stair, Upper, Upper + 1)) { return false; }
		bool bSecond = false;
		for (int32 Try = 0; Try < Kinds.Num() && !bSecond; ++Try) { bSecond = AddLink(Layout, Rng, Kinds[(Upper + Try) % Kinds.Num()], Upper, Upper + 1); }
		if (!bSecond) { return false; }
	}
	// More than that where there is room. What does not fit is left out.
	if (Layout.Rooms.Num() >= 14 && Rng.FRand() < 0.5f)
	{
		const int32 Upper = Rng.RandRange(0, Count - 2);
		AddLink(Layout, Rng, Kinds[Rng.RandRange(0, Kinds.Num() - 1)], Upper, Upper + 1);
	}
	if (Count == 3 && Rng.FRand() < 0.35f) { AddLink(Layout, Rng, Rng.FRand() < 0.5f ? EGloamLink::Hole : EGloamLink::Lift, 0, 2); }
	return true;
}

bool GloamLevels::PickRooms(FGloamLayout& Layout, FRandomStream& Rng)
{
	using namespace GloamLevelsLocal;
	const int32 Count = Layout.Levels.Levels.Num();
	auto LevelOfRoom = [&Layout](int32 Room) { return Layout.Levels.LevelOf(Layout.Rooms[Room].Centre); };
	TArray<int32> Usable;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		if (!Layout.Rooms[Room].bHub && IsRoomAround(Layout, Layout.Rooms[Room].Centre) && !Layout.Levels.IsMouth(Layout.Rooms[Room].Centre, 1)) { Usable.Add(Room); }
	}

	// Mostly from the top to the bottom. Some floors are climbed, and some begin in the middle.
	const float Roll = Rng.FRand();
	const int32 First = Roll < 0.62f ? 0 : (Roll < 0.85f || Count < 3 ? Count - 1 : 1);
	TArray<int32> Choice;
	for (const int32 Room : Usable) { if (LevelOfRoom(Room) == First) { Choice.Add(Room); } }
	if (Choice.Num() == 0) { return false; }
	Layout.StartRoom = Choice[Rng.RandRange(0, Choice.Num() - 1)];
	Layout.Start = Layout.Rooms[Layout.StartRoom].Centre;

	const TArray<int32> Steps = Distances(Layout, Layout.Start);
	int32 Longest = 0;
	for (const int32 Step : Steps) { Longest = FMath::Max(Longest, Step); }
	Choice.Reset();
	TArray<int32> Across;                   // on the level that is the furthest from the first
	for (const int32 Room : Usable)
	{
		const FIntPoint C = Layout.Rooms[Room].Centre;
		const int32 Level = LevelOfRoom(Room);
		if (Level == First || Steps[C.Y * Layout.Width + C.X] * 10 < Longest * 6) { continue; }
		Choice.Add(Room);
		if (Count == 2 || FMath::Abs(Level - First) == (First == 1 ? 1 : 2)) { Across.Add(Room); }
	}
	if (Across.Num() > 0 && Rng.FRand() < 0.8f) { Choice = Across; }
	if (Choice.Num() == 0) { return false; }
	Layout.ExitRoom = Choice[Rng.RandRange(0, Choice.Num() - 1)];
	Layout.Exit = Layout.Rooms[Layout.ExitRoom].Centre;

	// Event and vigil lamps together on one level: 75 seconds do not reach for a search over two.
	TArray<int32> Spare;
	for (const int32 Room : Usable) { if (Room != Layout.StartRoom && Room != Layout.ExitRoom && Layout.Rooms[Room].Cells.Num() >= 9) { Spare.Add(Room); } }
	TArray<int32> Stages;
	for (int32 Level = 0; Level < Count; ++Level)
	{
		int32 Have = 0;
		for (const int32 Room : Spare) { Have += LevelOfRoom(Room) == Level ? 1 : 0; }
		if (Have >= 3) { Stages.Add(Level); }
	}
	if (Stages.Num() == 0) { return false; }
	const int32 Stage = Stages[Rng.RandRange(0, Stages.Num() - 1)];
	Choice.Reset();
	for (const int32 Room : Spare) { if (LevelOfRoom(Room) == Stage) { Choice.Add(Room); } }
	Layout.EventCell = Layout.Rooms[Choice[Rng.RandRange(0, Choice.Num() - 1)]].Centre;
	Layout.LampCells.Reset();
	Layout.LampCells.Add(Layout.EventCell);
	TArray<int32> Nearest;
	Nearest.Init(MAX_int32, Layout.Width * Layout.Height);
	while (Layout.LampCells.Num() < 3)
	{
		const TArray<int32> FromLast = GloamLayouts::Distances(Layout, Layout.LampCells.Last());      // on foot
		for (int32 Index = 0; Index < Nearest.Num(); ++Index) { if (FromLast[Index] != INDEX_NONE) { Nearest[Index] = FMath::Min(Nearest[Index], FromLast[Index]); } }
		FIntPoint Pick(-1, -1);
		int32 Best = MAX_int32;
		for (const int32 Room : Choice)
		{
			const FIntPoint C = Layout.Rooms[Room].Centre;
			const int32 Away = Nearest[C.Y * Layout.Width + C.X];
			if (!Layout.LampCells.Contains(C) && Away < Best) { Best = Away; Pick = C; }
		}
		if (Pick.X < 0) { return false; }
		Layout.LampCells.Add(Pick);
	}

	Mix(Spare, Rng);
	if (Rng.FRand() < 0.68f)
	{
		for (const int32 Room : Spare)
		{
			if (!Layout.LampCells.Contains(Layout.Rooms[Room].Centre)) { Layout.ShrineCell = Layout.Rooms[Room].Centre; break; }
		}
	}

	// On half of these floors one level is unlike the others; never the one where the hero wakes up.
	if (Rng.FRand() < 0.5f)
	{
		const int32 Which = (First + Rng.RandRange(1, Count - 1)) % Count;
		Layout.Levels.Levels[Which].Air = static_cast<EGloamLevelAir>(Rng.RandRange(1, GloamCount<EGloamLevelAir>() - 1));
	}
	return true;
}

TArray<int32> GloamLevels::Distances(const FGloamLayout& Layout, const FIntPoint& From) { return GloamLevelsLocal::WalkFrom(Layout, From).Steps; }

FIntPoint GloamLevels::FirstGoal(const FGloamLayout& Layout, const FIntPoint& From, const FIntPoint& To, int32& Link, bool& bTop)
{
	Link = INDEX_NONE;
	bTop = false;
	if (Layout.Levels.IsFlat() || !Layout.InGrid(To)) { return To; }
	const GloamLevelsLocal::FWalk Walk = GloamLevelsLocal::WalkFrom(Layout, From);
	FIntPoint Goal = To;
	// Back from the goal; the last link found is the first one to use.
	for (int32 At = To.Y * Layout.Width + To.X; At != INDEX_NONE && Walk.Steps[At] != INDEX_NONE; At = Walk.Before[At])
	{
		if (Walk.By[At] == INDEX_NONE) { continue; }
		Link = Walk.By[At] / 2;
		bTop = (Walk.By[At] & 1) != 0;
		Goal = Layout.Levels.Links[Link].Mouth(bTop);
	}
	return Goal;
}

TArray<FIntPoint> GloamLevels::Roots(const FGloamLayout& Layout)
{
	TArray<FIntPoint> Out;
	const int32 Home = Layout.Levels.LevelOf(Layout.Start);
	for (int32 Level = 0; Level < Layout.Levels.Levels.Num(); ++Level)
	{
		if (Level == Home) { continue; }
		// The foot of a stair: nothing solid is ever put there.
		for (const FGloamLevelLink& Link : Layout.Levels.Links)
		{
			if (Link.Kind != EGloamLink::Stair || (Link.Upper != Level && Link.Lower != Level)) { continue; }
			Out.Add(Link.Mouth(Link.Upper == Level));
			break;
		}
	}
	return Out;
}

int32 GloamLevels::CountLoops(const FGloamLayout& Layout, int32 Level)
{
	// For one connected area of squares: holes = 1 - (cells - shared sides + full 2 x 2 blocks).
	int32 CellCount = 0;
	int32 Shared = 0;
	int32 Blocks = 0;
	if (!Layout.Levels.Levels.IsValidIndex(Level)) { return 0; }
	const FGloamLevel& Box = Layout.Levels.Levels[Level];
	for (int32 Y = Box.Low.Y; Y <= Box.High.Y; ++Y)
	{
		for (int32 X = Box.Low.X; X <= Box.High.X; ++X)
		{
			if (!Layout.IsOpen(FIntPoint(X, Y))) { continue; }
			const bool bEast = Layout.IsOpen(FIntPoint(X + 1, Y));
			const bool bSouth = Layout.IsOpen(FIntPoint(X, Y + 1));
			++CellCount;
			Shared += (bEast ? 1 : 0) + (bSouth ? 1 : 0);
			if (bEast && bSouth && Layout.IsOpen(FIntPoint(X + 1, Y + 1))) { ++Blocks; }
		}
	}
	int32 Shafts = 0;                       // those with open ground all round
	for (const FGloamLevelLink& Link : Layout.Levels.Links)
	{
		if (Link.Kind != EGloamLink::Hole || Link.Upper != Level) { continue; }
		int32 Around = 0;
		for (int32 Index = 0; Index < 9; ++Index) { Around += Layout.IsOpen(Link.Shaft() + FIntPoint(Index % 3 - 1, Index / 3 - 1)) ? 1 : 0; }
		Shafts += Around == 8 ? 1 : 0;
	}
	return CellCount == 0 ? 0 : 1 - (CellCount - Shared + Blocks) - Shafts;
}

FString GloamLevels::Check(const FGloamLayout& Layout)
{
	using namespace GloamLevelsLocal;
	const FGloamLevelPlan& Plan = Layout.Levels;
	if (Plan.IsFlat()) { return Plan.Links.Num() > 0 ? FString(TEXT("a flat floor has links")) : FString(); }
	if (Plan.Levels.Num() > MostLevels) { return TEXT("too many levels"); }
	for (int32 A = 0; A < Plan.Levels.Num(); ++A)
	{
		for (int32 B = A + 1; B < Plan.Levels.Num(); ++B)
		{
			const FGloamLevel& One = Plan.Levels[A];
			const FGloamLevel& Two = Plan.Levels[B];
			const int32 Between = FMath::Max(FMath::Max(One.Low.X - Two.High.X, Two.Low.X - One.High.X), FMath::Max(One.Low.Y - Two.High.Y, Two.Low.Y - One.High.Y)) - 1;
			if (Between < Gap) { return TEXT("two levels are too near to each other"); }
		}
	}
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		if (Layout.Cells[Index] == EGloamCell::Void) { continue; }
		const FGloamLevel& Level = Plan.Levels[Plan.LevelOf(C)];
		if (FromBox(C, Level.Low, Level.High) > 0) { return TEXT("something lies between the levels"); }
	}

	for (int32 Upper = 0; Upper + 1 < Plan.Levels.Num(); ++Upper)
	{
		int32 Links = 0;
		bool bStair = false;
		for (const FGloamLevelLink& Link : Plan.Links)
		{
			if (Link.Upper != Upper || Link.Lower != Upper + 1) { continue; }
			++Links;
			bStair |= Link.Kind == EGloamLink::Stair;
		}
		if (Links < 2) { return TEXT("two levels are joined by one way only"); }
		if (!bStair) { return TEXT("two levels are joined without a stair"); }
	}
	for (int32 Index = 0; Index < Plan.Links.Num(); ++Index)
	{
		const FGloamLevelLink& Link = Plan.Links[Index];
		if (Link.Upper >= Link.Lower || !Plan.Levels.IsValidIndex(Link.Lower)) { return TEXT("a link joins no two levels"); }
		for (const bool bTop : { true, false })
		{
			const FIntPoint Mouth = Link.Mouth(bTop);
			if (Layout.At(Mouth) != EGloamCell::Room) { return TEXT("a link ends in rock"); }
			if (Plan.LevelOf(Mouth) != Link.LevelAt(bTop)) { return TEXT("a link ends on the wrong level"); }
			for (const FIntPoint& Mark : { Layout.Start, Layout.Exit, Layout.EventCell, Layout.ShrineCell }) { if (Mark.X >= 0 && Far(Mark, Mouth) < 2 && !(Link.Kind == EGloamLink::Hole && bTop && Far(Mark, Mouth) == 1)) { return TEXT("a link beside something important"); } }
			for (const FIntPoint& Mark : Layout.LampCells) { if (Mark == Mouth) { return TEXT("a link under a lamp"); } }
			for (const FIntPoint& Mark : Layout.ChestCells) { if (Far(Mark, Mouth) < 2) { return TEXT("a chest before a link"); } }
			for (const FIntPoint& Mark : Layout.HazardCells) { if (Far(Mark, Mouth) < 2) { return TEXT("a hazard before a link"); } }
			for (int32 Other = Index + 1; Other < Plan.Links.Num(); ++Other)
			{
				if (Far(Mouth, Plan.Links[Other].Top) < 3 || Far(Mouth, Plan.Links[Other].Foot) < 3) { return TEXT("two links in one place"); }
			}
			if (Link.Kind != EGloamLink::Hole)
			{
				if (FMath::Abs(Link.Way(bTop).X) + FMath::Abs(Link.Way(bTop).Y) != 1 || Layout.At(Mouth + Link.Way(bTop)) != EGloamCell::Void) { return TEXT("a link leans on nothing"); }
			}
		}
		if (Link.Kind == EGloamLink::Hole && Layout.At(Link.Shaft()) != EGloamCell::Blocked) { return TEXT("a hole is not open"); }
	}

	if (Plan.IsSame(Layout.Start, Layout.Exit)) { return TEXT("the hatch is on the first level"); }
	for (const FIntPoint& C : Layout.LampCells) { if (!Plan.IsSame(C, Layout.EventCell)) { return TEXT("the vigil lamps are on two levels"); } }
	// Foes, furniture and the flow to the hero know nothing of links, so every level must be whole by itself.
	if (!AreLevelsWhole(Layout, {})) { return TEXT("a level is in two parts"); }
	if (Layout.HazardCells.Num() > 0 && !AreLevelsWhole(Layout, Layout.HazardCells)) { return TEXT("a hazard cuts a level"); }
	return FString();
}

// ---------------------------------------------------------------- Names, numbers and followers

const TCHAR* GloamLevels::LinkName(EGloamLink Kind)
{
	static const TCHAR* Names[] = { TEXT("Stair"), TEXT("Ladder"), TEXT("Hole"), TEXT("Lift") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamLink::Count), "One name for each link");
	return Kind < EGloamLink::Count ? Names[GloamIndex(Kind)] : TEXT("Unknown");
}

const FGloamAirRow& GloamLevels::Air(EGloamLevelAir Which)
{
	static const FGloamAirRow Rows[] =
	{
		{ TEXT("Plain"),   1.f,   1.f,   1.f },
		{ TEXT("Dim"),     1.f,   0.45f, 1.6f },    // few lamps, and what nobody has found yet
		{ TEXT("Crowded"), 1.6f,  1.f,   1.4f },
		{ TEXT("Still"),   0.5f,  0.8f,  0.7f }     // a rest, for whoever takes it
	};
	static_assert(UE_ARRAY_COUNT(Rows) == static_cast<int32>(EGloamLevelAir::Count), "One row for each");
	return Rows[Which < EGloamLevelAir::Count ? GloamIndex(Which) : 0];
}

int32 GloamLevels::TimesOf(float Share, FRandomStream& Rng)
{
	if (Share == 1.f) { return 1; }
	const int32 Sure = FMath::FloorToInt32(Share);
	return Sure + (Rng.FRand() < Share - Sure ? 1 : 0);
}

GloamLevels::FForce::FForce(int32 Count) : Before(GloamLevelsLocal::ForcedCount) { GloamLevelsLocal::ForcedCount = Count; }
GloamLevels::FForce::~FForce() { GloamLevelsLocal::ForcedCount = Before; }

bool GloamLevels::MayUse(EGloamLink Kind, bool bDown, float Radius)
{
	if (Kind == EGloamLink::Hole && !bDown) { return false; }
	return Radius <= LargeRadius || Kind == EGloamLink::Stair;
}

TArray<GloamLevels::FOrder> GloamLevels::PlanFollow(const TArray<FFollower>& Near, EGloamLink Kind, bool bDown)
{
	TArray<FOrder> Out;
	for (const FFollower& One : Near)
	{
		if (!One.bWilling || One.Far > FollowReach || !MayUse(Kind, bDown, One.Radius)) { continue; }
		Out.Add({ One.Id, FMath::Clamp(One.Far / FMath::Max(One.Speed, 60.f), FollowSoon, FollowLate) });
	}
	Out.Sort([](const FOrder& A, const FOrder& B) { return A.Delay != B.Delay ? A.Delay < B.Delay : A.Id < B.Id; });
	if (Out.Num() > MostFollowers) { Out.SetNum(MostFollowers); }
	// One after the other, and the last one still in time.
	for (int32 Index = 1; Index < Out.Num(); ++Index) { Out[Index].Delay = FMath::Max(Out[Index].Delay, Out[Index - 1].Delay + FollowApart); }
	for (int32 Index = Out.Num() - 1, Behind = 0; Index >= 0; --Index, ++Behind) { Out[Index].Delay = FMath::Min(Out[Index].Delay, FollowLate - FollowApart * Behind); }
	return Out;
}

bool GloamLevels::IsLiftAtTop(float Clock, float* Left)
{
	const float Turn = FMath::Fmod(FMath::Max(Clock, 0.f), LiftEvery * 2.f);
	if (Left) { *Left = Turn < LiftEvery ? LiftEvery - Turn : LiftEvery * 2.f - Turn; }
	return Turn < LiftEvery;
}

float GloamLevels::TravelSeconds(EGloamLink Kind)
{
	switch (Kind)
	{
	case EGloamLink::Ladder: return 0.6f;
	case EGloamLink::Hole:   return 0.45f;
	case EGloamLink::Lift:   return 1.f;
	default:                 return 0.48f;       // with the frame it ends in never above half a second or so
	}
}
