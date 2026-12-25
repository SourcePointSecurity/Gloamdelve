#include "GloamLayoutShapes4.h"

#include "HAL/IConsoleManager.h"

namespace GloamShapes4Local
{
	TAutoConsoleVariable<int32> ShapeSwitch(TEXT("Gloam.Trial.Shapes"), 1,
		TEXT("0: floors as in round three. 1: half of the Galleries are Long Cuts and half of the Hives are Quarters. 2: every plain floor is a Long Cut. 3: every plain floor is a Quarter"));

	constexpr int32 SheetSide = GloamLayouts::MaxSide;
	constexpr int32 SheetMiddle = SheetSide / 2;
	int32 ForcedShape = INDEX_NONE;         // set by FForce only

	struct FSheet4
	{
		TArray<EGloamCell>& Cells;
		TArray<FGloamRoom>& Rooms;
		bool bAcross = false;               // swaps X and Y, so one recipe gives two directions

		FIntPoint Turned(int32 X, int32 Y) const { return bAcross ? FIntPoint(Y, X) : FIntPoint(X, Y); }
		static bool Holds(const FIntPoint& C) { return C.X >= 1 && C.Y >= 1 && C.X < SheetSide - 1 && C.Y < SheetSide - 1; }
		EGloamCell Get(int32 X, int32 Y) const
		{
			const FIntPoint C = Turned(X, Y);
			return Holds(C) ? Cells[C.Y * SheetSide + C.X] : EGloamCell::Void;
		}
		void Put(int32 X, int32 Y, EGloamCell Value)
		{
			const FIntPoint C = Turned(X, Y);
			if (Holds(C)) { Cells[C.Y * SheetSide + C.X] = Value; }
		}
		bool IsVoid(int32 X, int32 Y) const { return Get(X, Y) == EGloamCell::Void; }
		// Only where nothing is carved yet.
		void Pave(int32 X, int32 Y) { if (IsVoid(X, Y)) { Put(X, Y, EGloamCell::Passage); } }

		// The box and one cell around it are untouched rock.
		bool IsRock(const FIntPoint& Low, const FIntPoint& High) const
		{
			if (!Holds(Turned(Low.X, Low.Y)) || !Holds(Turned(High.X, High.Y))) { return false; }
			for (int32 Y = Low.Y - 1; Y <= High.Y + 1; ++Y)
			{
				for (int32 X = Low.X - 1; X <= High.X + 1; ++X) { if (!IsVoid(X, Y)) { return false; } }
			}
			return true;
		}

		void Room(const TArray<FIntPoint>& Wanted, const FIntPoint& Centre)
		{
			FGloamRoom& Made = Rooms.AddDefaulted_GetRef();
			Made.Centre = Turned(Centre.X, Centre.Y);
			for (const FIntPoint& C : Wanted)
			{
				const FIntPoint At = Turned(C.X, C.Y);
				if (!Holds(At)) { continue; }
				Put(C.X, C.Y, EGloamCell::Room);
				Made.Cells.Add(At);
			}
		}
	};

	TArray<FIntPoint> Block4(const FIntPoint& Low, const FIntPoint& High)
	{
		TArray<FIntPoint> Out;
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			for (int32 X = Low.X; X <= High.X; ++X) { Out.Add(FIntPoint(X, Y)); }
		}
		return Out;
	}

	// A box, plain, with its corners cut, or with one corner missing. The nine cells around the middle always stay.
	TArray<FIntPoint> House(FRandomStream& Rng, const FIntPoint& Low, const FIntPoint& High, const FIntPoint& Middle)
	{
		const int32 Kind = Rng.RandRange(0, 3);
		const int32 Bite = Rng.RandRange(1, 2);
		const bool bEast = Rng.RandRange(0, 1) == 1;
		const bool bSouth = Rng.RandRange(0, 1) == 1;
		TArray<FIntPoint> Out;
		for (const FIntPoint& C : Block4(Low, High))
		{
			const bool bKeep = FMath::Abs(C.X - Middle.X) <= 1 && FMath::Abs(C.Y - Middle.Y) <= 1;
			bool bIn = true;
			if (Kind == 1) { bIn = FMath::Min(C.X - Low.X, High.X - C.X) + FMath::Min(C.Y - Low.Y, High.Y - C.Y) >= Bite; }
			else if (Kind == 2) { bIn = !((bEast ? C.X > Middle.X + 1 : C.X < Middle.X - 1) && (bSouth ? C.Y > Middle.Y + 1 : C.Y < Middle.Y - 1)); }
			if (bIn || bKeep) { Out.Add(C); }
		}
		return Out;
	}

	template <typename TItem>
	void Mix4(TArray<TItem>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); }
	}

	// ------------------------------------------------------------ The Long Cut

	// The channel is Blocked, so the builder gives it a rim that shots cross and water, fire or nothing at its bottom.
	// It runs along X here; its banks wander between the bridges and lie straight where a bridge lands.
	void DrawLongCut(FSheet4& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const int32 Long = FMath::Min(28 + Target * 5 / 4, SheetSide - 6);
		const int32 First = (SheetSide - Long) / 2;
		const int32 Last = First + Long - 1;
		int32 Bridges = FMath::Clamp(1 + Target / 6 + Rng.RandRange(0, 1), 2, 5);
		Bridges = FMath::Min(Bridges, Long / 11);
		const int32 Step = Long / Bridges;
		const int32 Basin = Target >= 12 && Rng.FRand() < 0.65f ? Rng.RandRange(0, Bridges - 1) : INDEX_NONE;   // there the channel opens around an island
		const int32 Wide = Rng.RandRange(2, 3);
		int32 Row = SheetMiddle - Rng.RandRange(0, 2);

		int32 Top[SheetSide] = {};          // first and last row of the channel in each column
		int32 Bottom[SheetSide] = {};
		struct FCrossing { int32 X; int32 Row; bool bIsland; };
		TArray<FCrossing> Crossings;
		for (int32 Index = 0; Index < Bridges; ++Index)
		{
			const int32 From = First + Index * Step;
			const int32 To = Index == Bridges - 1 ? Last : From + Step - 1;
			const int32 Middle = From + (To - From + 1) / 2;
			const bool bIsland = Index == Basin;
			const int32 Before = Row;
			if (Index > 0) { Row = FMath::Clamp(Row + Rng.RandRange(-3, 3), SheetMiddle - 6, SheetMiddle + 4); }
			for (int32 X = From; X <= To; ++X)
			{
				// One row in every two columns, so that a quay two cells wide never breaks.
				const int32 Drift = FMath::Min(FMath::Abs(Row - Before), (X - From + 1) / 2);
				const int32 Here = Row > Before ? Before + Drift : Before - Drift;
				const int32 Spread = bIsland && FMath::Abs(X - Middle) <= 5 ? 3 : 0;
				Top[X] = Here - Spread;
				Bottom[X] = Here + Wide - 1 + Spread;
			}
			Crossings.Add({ Middle, Row, bIsland });
		}
		for (int32 X = First; X <= Last; ++X)
		{
			for (int32 Y = Top[X]; Y <= Bottom[X]; ++Y) { Out.Put(X, Y, EGloamCell::Blocked); }
		}

		for (const FCrossing& One : Crossings)
		{
			if (One.bIsland)
			{
				Out.Room(Block4(FIntPoint(One.X - 2, One.Row - 1), FIntPoint(One.X + 2, One.Row + Wide)), FIntPoint(One.X, One.Row + Wide / 2));
			}
			else
			{
				// A landing at both ends of the bridge. It lies on the channel itself, so a fight on one bank can be joined from the other.
				for (const int32 Way : { -1, 1 })
				{
					const int32 Half = Rng.RandRange(2, 3);
					const int32 Deep = Rng.RandRange(4, 5);
					const int32 Near = Way < 0 ? One.Row - 1 : One.Row + Wide;
					const int32 Far = Near + Way * (Deep - 1);
					Out.Room(Block4(FIntPoint(One.X - Half, FMath::Min(Near, Far)), FIntPoint(One.X + Half, FMath::Max(Near, Far))), FIntPoint(One.X, Near + Way * 2));
				}
			}
			for (int32 X = One.X; X <= One.X + 1; ++X)
			{
				for (int32 Y = Top[One.X]; Y <= Bottom[One.X]; ++Y) { if (Out.Get(X, Y) == EGloamCell::Blocked) { Out.Put(X, Y, EGloamCell::Passage); } }
			}
		}

		// The quays, two cells wide, filled up where the banks step aside.
		for (int32 X = First; X <= Last; ++X)
		{
			for (const int32 Y : { Top[X] - 1, Top[X] - 2, Bottom[X] + 1, Bottom[X] + 2 }) { Out.Pave(X, Y); }
			if (X == First) { continue; }
			for (int32 Y = FMath::Min(Top[X - 1], Top[X]) - 2; Y <= FMath::Max(Top[X - 1], Top[X]) - 1; ++Y) { Out.Pave(X - 1, Y); Out.Pave(X, Y); }
			for (int32 Y = FMath::Min(Bottom[X - 1], Bottom[X]) + 1; Y <= FMath::Max(Bottom[X - 1], Bottom[X]) + 2; ++Y) { Out.Pave(X - 1, Y); Out.Pave(X, Y); }
		}
		// The way round the end: at the first, the last, or both.
		const int32 Ends = Rng.RandRange(1, 3);
		if (Ends & 1)
		{
			for (int32 Y = Top[First] - 2; Y <= Bottom[First] + 2; ++Y) { Out.Pave(First - 1, Y); Out.Pave(First - 2, Y); }
		}
		if (Ends & 2)
		{
			for (int32 Y = Top[Last] - 2; Y <= Bottom[Last] + 2; ++Y) { Out.Pave(Last + 1, Y); Out.Pave(Last + 2, Y); }
		}

		// Chambers behind the quays, and behind each other.
		for (int32 Go = 0; Go < 900 && Out.Rooms.Num() < Target; ++Go)
		{
			const int32 Way = Rng.FRand() < 0.5f ? -1 : 1;
			const float Size = Rng.FRand();
			int32 Broad = Size < 0.6f ? Rng.RandRange(3, 5) : Rng.RandRange(5, 8);
			int32 Deep = Size < 0.6f ? Rng.RandRange(3, 4) : Rng.RandRange(4, 6);
			if (Size < 0.08f) { Broad = Deep = 2; }
			const int32 Left = Rng.RandRange(First - 1, Last + 2 - Broad);
			// The outermost carved row over the chamber and one cell beside it, counted away from the middle of the sheet.
			int32 Rim = 0;
			for (int32 X = Left - 1; X <= Left + Broad; ++X)
			{
				const int32 Bank = Way < 0 ? Top[FMath::Clamp(X, First, Last)] : Bottom[FMath::Clamp(X, First, Last)];
				for (int32 Off = 0; Off < 30; ++Off)
				{
					if (!Out.IsVoid(X, Bank + Way * Off)) { Rim = FMath::Max(Rim, (Bank + Way * Off - SheetMiddle) * Way); }
				}
			}
			const int32 Near = SheetMiddle + Way * (Rim + 2);
			const int32 Far = Near + Way * (Deep - 1);
			const FIntPoint Low(Left, FMath::Min(Near, Far));
			const FIntPoint High(Left + Broad - 1, FMath::Max(Near, Far));
			if (!Out.IsRock(Low, High)) { continue; }
			const FIntPoint Middle = Deep > 2 ? FIntPoint(Left + Broad / 2, Near + Way * (Deep / 2)) : FIntPoint(Left, Near);
			// Straight back from its middle to whatever is there, but not through a long tunnel.
			int32 Reach = 0;
			while (Reach < 6 && Out.IsVoid(Middle.X, Near - Way * (1 + Reach))) { ++Reach; }
			const EGloamCell Behind = Out.Get(Middle.X, Near - Way * (1 + Reach));
			if (Reach > 4 || Behind == EGloamCell::Void || Behind == EGloamCell::Blocked) { continue; }
			Out.Room(Deep > 2 ? House(Rng, Low, High, Middle) : Block4(Low, High), Middle);
			for (int32 Off = 1; Off <= Reach; ++Off) { Out.Pave(Middle.X, Near - Way * Off); }
			Out.Pave(Middle.X, Near);       // a cut outline may have lost the cell at the door
		}
	}

	// ------------------------------------------------------------ The Quarter

	void DrawQuarter(FSheet4& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const int32 Blocks = Target * 23 / 20 + 1;
		int32 Columns = 3;
		while (Columns * Columns < Blocks && Columns < 6) { ++Columns; }
		const int32 Rows = FMath::Clamp(FMath::DivideAndRoundUp(Blocks, Columns), 3, 6);
		const int32 Widest = Columns == 6 || Rows == 6 ? 8 : 10;
		int32 Wide[6] = {};
		int32 High[6] = {};
		int32 Left[6] = {};
		int32 Top[6] = {};
		int32 SumX = 2 * (Columns - 1);
		int32 SumY = 2 * (Rows - 1);
		for (int32 I = 0; I < Columns; ++I) { Wide[I] = Rng.RandRange(7, Widest); SumX += Wide[I]; }
		for (int32 J = 0; J < Rows; ++J) { High[J] = Rng.RandRange(7, Widest); SumY += High[J]; }
		Left[0] = (SheetSide - SumX) / 2;
		Top[0] = (SheetSide - SumY) / 2;
		for (int32 I = 1; I < Columns; ++I) { Left[I] = Left[I - 1] + Wide[I - 1] + 2; }
		for (int32 J = 1; J < Rows; ++J) { Top[J] = Top[J - 1] + High[J - 1] + 2; }

		// Lanes along Y are straight. Those along X lie a little higher or lower in each column, so that few crossings are plain,
		// and some are missing. The straight ones hold everything together all the same.
		int32 Jog[6][5] = {};
		bool bShut[6][5] = {};
		for (int32 I = 0; I < Columns; ++I)
		{
			for (int32 J = 0; J < Rows - 1; ++J) { Jog[I][J] = Rng.RandRange(-1, 1); }
		}
		for (int32 I = 0; I < Columns; ++I)
		{
			if (Rows >= 4 && Rng.FRand() < 0.55f) { bShut[I][Rng.RandRange(0, Rows - 2)] = true; }
		}
		auto Lane = [&](int32 I, int32 J) { return Top[J] + High[J] + Jog[I][J]; };      // first of the two rows below block row J

		// Squares where lanes meet.
		TArray<FIntPoint> Meets;
		for (int32 I = 0; I < Columns - 1; ++I)
		{
			for (int32 J = 0; J < Rows - 1; ++J) { Meets.Add(FIntPoint(I, J)); }
		}
		Mix4(Meets, Rng);
		for (int32 Index = 0; Index < FMath::Min(1 + Target / 7, Meets.Num()); ++Index)
		{
			const int32 I = Meets[Index].X;
			const int32 J = Meets[Index].Y;
			const FIntPoint Corner(Left[I] + Wide[I], bShut[I][J] ? Lane(I + 1, J) : Lane(I, J));
			const int32 A = Rng.RandRange(1, 2);
			const int32 B = Rng.RandRange(1, 2);
			Out.Room(Block4(Corner - FIntPoint(B, A), Corner + FIntPoint(1 + A, 1 + B)), Corner);
		}

		for (int32 I = 0; I < Columns - 1; ++I)
		{
			for (int32 Y = Top[0] + 1; Y < Top[Rows - 1] + High[Rows - 1] - 1; ++Y)
			{
				Out.Pave(Left[I] + Wide[I], Y);
				Out.Pave(Left[I] + Wide[I] + 1, Y);
			}
		}
		for (int32 I = 0; I < Columns; ++I)
		{
			const int32 From = Left[I] + (I == 0 ? 1 : 0);
			const int32 To = Left[I] + Wide[I] - 1 - (I == Columns - 1 ? 1 : 0);
			for (int32 J = 0; J < Rows - 1; ++J)
			{
				if (bShut[I][J]) { continue; }
				for (int32 X = From; X <= To; ++X) { Out.Pave(X, Lane(I, J)); Out.Pave(X, Lane(I, J) + 1); }
			}
		}

		// Houses, block by block in random order until there are enough.
		TArray<FIntPoint> Order;
		for (int32 I = 0; I < Columns; ++I)
		{
			for (int32 J = 0; J < Rows; ++J) { Order.Add(FIntPoint(I, J)); }
		}
		Mix4(Order, Rng);
		for (const FIntPoint& Block : Order)
		{
			if (Out.Rooms.Num() >= Target) { break; }
			const int32 I = Block.X;
			const int32 J = Block.Y;
			FIntPoint Low(Left[I] + 1, (J == 0 ? Top[J] : Lane(I, J - 1) + 2) + 1);
			FIntPoint Most(Left[I] + Wide[I] - 2, (J == Rows - 1 ? Top[J] + High[J] - 1 : Lane(I, J) - 1) - 1);
			if (Most.X - Low.X + 1 > 7) { if (Rng.FRand() < 0.5f) { ++Low.X; } else { --Most.X; } }
			// A square may have eaten a corner of the block. Then the house draws in its longer side.
			for (int32 Try = 0; Try < 6 && !Out.IsRock(Low, Most) && Most.X - Low.X >= 3 && Most.Y - Low.Y >= 3; ++Try)
			{
				const bool bFromX = Most.X - Low.X >= Most.Y - Low.Y;
				if (Try % 2 == 1) { (bFromX ? Low.X : Low.Y) += 1; }
				else { (bFromX ? Most.X : Most.Y) -= 1; }
			}
			if (!Out.IsRock(Low, Most)) { continue; }

			struct FPart { FIntPoint Low; FIntPoint High; };
			TArray<FPart, TInlineAllocator<2>> Parts;
			const FIntPoint Size = Most - Low;
			if (Target - Out.Rooms.Num() >= 2 && FMath::Max(Size.X, Size.Y) >= 6 && Rng.FRand() < 0.3f)
			{
				// Two narrow houses wall to wall.
				if (Size.X >= Size.Y)
				{
					Parts.Add({ Low, FIntPoint(Low.X + 2, Most.Y) });
					Parts.Add({ FIntPoint(Low.X + 4, Low.Y), Most });
				}
				else
				{
					Parts.Add({ Low, FIntPoint(Most.X, Low.Y + 2) });
					Parts.Add({ FIntPoint(Low.X, Low.Y + 4), Most });
				}
			}
			else { Parts.Add({ Low, Most }); }

			for (const FPart& Part : Parts)
			{
				const FIntPoint Middle((Part.Low.X + Part.High.X) / 2, (Part.Low.Y + Part.High.Y) / 2);
				// Every lane that a straight step from the middle leads to.
				struct FDoor { FIntPoint Way; FIntPoint Edge; int32 Steps; };
				TArray<FDoor, TInlineAllocator<4>> Doors;
				for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
				{
					const FIntPoint Edge(Way.X == 0 ? Middle.X : (Way.X > 0 ? Part.High.X : Part.Low.X), Way.Y == 0 ? Middle.Y : (Way.Y > 0 ? Part.High.Y : Part.Low.Y));
					int32 Steps = 1;
					while (Steps < 6 && Out.IsVoid(Edge.X + Way.X * Steps, Edge.Y + Way.Y * Steps)) { ++Steps; }
					if (Steps < 6) { Doors.Add({ Way, Edge, Steps }); }
				}
				if (Doors.Num() == 0) { continue; }
				Out.Room(House(Rng, Part.Low, Part.High, Middle), Middle);
				const int32 Pick = Rng.RandRange(0, Doors.Num() - 1);
				const int32 Count = Doors.Num() > 1 && Rng.FRand() < 0.6f ? 2 : 1;
				for (int32 Index = 0; Index < Count; ++Index)
				{
					const FDoor& Door = Doors[(Pick + Index) % Doors.Num()];
					// It begins inside, because a cut outline may have lost the cells at the door.
					for (int32 Off = -2; Off < Door.Steps; ++Off) { Out.Pave(Door.Edge.X + Door.Way.X * Off, Door.Edge.Y + Door.Way.Y * Off); }
				}
			}
		}

		// Blind ends of lanes that lead to nobody's door are filled in again.
		auto IsLane = [&Out](int32 X, int32 Y) { return Out.Get(X, Y) == EGloamCell::Passage; };
		for (int32 I = 0; I < Columns - 1; ++I)
		{
			const int32 X = Left[I] + Wide[I];
			for (const int32 Way : { 1, -1 })
			{
				int32 Y = Way > 0 ? Top[0] + 1 : Top[Rows - 1] + High[Rows - 1] - 2;
				while (IsLane(X, Y) && IsLane(X + 1, Y) && Out.IsVoid(X - 1, Y) && Out.IsVoid(X + 2, Y))
				{
					Out.Put(X, Y, EGloamCell::Void);
					Out.Put(X + 1, Y, EGloamCell::Void);
					Y += Way;
				}
			}
		}
		for (int32 J = 0; J < Rows - 1; ++J)
		{
			for (const int32 Way : { 1, -1 })
			{
				const int32 I = Way > 0 ? 0 : Columns - 1;
				if (bShut[I][J]) { continue; }
				const int32 Y = Lane(I, J);
				int32 X = Way > 0 ? Left[0] + 1 : Left[I] + Wide[I] - 2;
				while (IsLane(X, Y) && IsLane(X, Y + 1) && Out.IsVoid(X, Y - 1) && Out.IsVoid(X, Y + 2))
				{
					Out.Put(X, Y, EGloamCell::Void);
					Out.Put(X, Y + 1, EGloamCell::Void);
					X += Way;
				}
			}
		}
	}
}

EGloamShape4 GloamShapes4::ShapeFor(int32 Seed, EGloamFloorStyle Style, EGloamBiome Biome)
{
	// Boss floors and the harbour have shapes of their own.
	if (Style == EGloamFloorStyle::Arena || Style == EGloamFloorStyle::Mooring || Style >= EGloamFloorStyle::Count) { return EGloamShape4::None; }
	if (GloamShapes4Local::ForcedShape != INDEX_NONE) { return static_cast<EGloamShape4>(GloamShapes4Local::ForcedShape); }
	switch (GloamShapes4Local::ShapeSwitch.GetValueOnAnyThread())
	{
	case 1:
	{
		if (Biome == EGloamBiome::Town || Biome == EGloamBiome::Maw)
		{
			FRandomStream Taste(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x70E3u)));
			if (Taste.FRand() < 0.4f) { return Biome == EGloamBiome::Town ? EGloamShape4::Quarter : EGloamShape4::LongCut; }
		}
		if (Style != EGloamFloorStyle::Galleries && Style != EGloamFloorStyle::Hive) { return EGloamShape4::None; }
		FRandomStream Coin(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x54A9u)));
		if (Coin.FRand() >= 0.5f) { return EGloamShape4::None; }
		return Style == EGloamFloorStyle::Galleries ? EGloamShape4::LongCut : EGloamShape4::Quarter;
	}
	case 2:  return EGloamShape4::LongCut;
	case 3:  return EGloamShape4::Quarter;
	default: return EGloamShape4::None;
	}
}

bool GloamShapes4::Draw(int32 Seed, FRandomStream& Rng, int32 Target, EGloamFloorStyle& Style, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms, EGloamBiome Biome)
{
	const EGloamShape4 Shape = ShapeFor(Seed, Style, Biome);
	if (Shape == EGloamShape4::None || Cells.Num() != GloamLayouts::MaxSide * GloamLayouts::MaxSide) { return false; }
	GloamShapes4Local::FSheet4 Sheet{ Cells, Rooms };
	if (Shape == EGloamShape4::LongCut)
	{
		Style = EGloamFloorStyle::Galleries;
		GloamShapes4Local::DrawLongCut(Sheet, Rng, Target);
	}
	else
	{
		Style = EGloamFloorStyle::Hive;
		GloamShapes4Local::DrawQuarter(Sheet, Rng, Target);
	}
	return true;
}

const TCHAR* GloamShapes4::ShapeName(EGloamShape4 Shape)
{
	switch (Shape)
	{
	case EGloamShape4::LongCut: return TEXT("LongCut");
	case EGloamShape4::Quarter: return TEXT("Quarter");
	default:                    return TEXT("None");
	}
}

GloamShapes4::FForce::FForce(EGloamShape4 Shape) : Before(GloamShapes4Local::ForcedShape)
{
	GloamShapes4Local::ForcedShape = static_cast<int32>(Shape);
}

GloamShapes4::FForce::~FForce()
{
	GloamShapes4Local::ForcedShape = Before;
}
