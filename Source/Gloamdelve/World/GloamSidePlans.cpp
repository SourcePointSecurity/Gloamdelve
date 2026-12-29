#include "GloamSidePlans.h"
#include "Rules/GloamAtlas.h"

namespace GloamSidePlansLocal
{
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	constexpr int32 Sheet = 68;
	constexpr int32 MostTries = 60;

	FRandomStream Dice(int32 Seed, uint32 Salt) { return FRandomStream(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), Salt))); }
	constexpr FGloamBiomeMask In(EGloamBiome Biome) { return FGloamBiomeMask::Bit(Biome); }

	// One plan while it is drawn, on a sheet that is cut to size and turned at the end.
	struct FDraft
	{
		struct FBox { FIntPoint Low; FIntPoint High; };

		FRandomStream& Rng;
		TArray<EGloamCell> Cells;
		TArray<FBox> Boxes;
		TArray<FGloamSideMark> Marks;
		TArray<FGloamSideGate> Gates;
		TArray<FIntPoint> Panes;
		TArray<FIntPoint> Deck;
		FIntPoint DeckAlong = FIntPoint(1, 0);
		int32 StartRoom = 0;
		int32 PrizeRoom = INDEX_NONE;
		FIntPoint Start = FIntPoint(-1, -1);
		FIntPoint Prize = FIntPoint(-1, -1);

		explicit FDraft(FRandomStream& InRng) : Rng(InRng) { Cells.Init(EGloamCell::Void, Sheet * Sheet); }

		static bool Inside(const FIntPoint& C) { return C.X >= 1 && C.Y >= 1 && C.X < Sheet - 1 && C.Y < Sheet - 1; }
		EGloamCell At(const FIntPoint& C) const { return Inside(C) ? Cells[C.Y * Sheet + C.X] : EGloamCell::Void; }
		bool IsOpen(const FIntPoint& C) const { const EGloamCell Cell = At(C); return Cell == EGloamCell::Room || Cell == EGloamCell::Passage; }
		void Put(const FIntPoint& C, EGloamCell What) { if (Inside(C)) { Cells[C.Y * Sheet + C.X] = What; } }

		// Rock all over, and one cell around it as well.
		bool IsRock(const FIntPoint& Low, const FIntPoint& High) const
		{
			for (int32 Y = Low.Y - 1; Y <= High.Y + 1; ++Y)
			{
				for (int32 X = Low.X - 1; X <= High.X + 1; ++X)
				{
					if (!Inside(FIntPoint(X, Y)) || At(FIntPoint(X, Y)) != EGloamCell::Void) { return false; }
				}
			}
			return true;
		}

		int32 AddBox(const FIntPoint& Low, const FIntPoint& Size)
		{
			const FIntPoint High = Low + Size - FIntPoint(1, 1);
			if (!IsRock(Low, High)) { return INDEX_NONE; }
			for (int32 Y = Low.Y; Y <= High.Y; ++Y) { for (int32 X = Low.X; X <= High.X; ++X) { Put(FIntPoint(X, Y), EGloamCell::Room); } }
			return Boxes.Add({ Low, High });
		}

		int32 First(const FIntPoint& Size) { return AddBox(FIntPoint(Sheet / 2, Sheet / 2) - Size / 2, Size); }

		static int32 Of(const FIntPoint& C, bool bX) { return bX ? C.X : C.Y; }
		static FIntPoint Pair(bool bX, int32 Along, int32 Cross) { return bX ? FIntPoint(Along, Cross) : FIntPoint(Cross, Along); }

		// A lane from one side of a box: the cells, or nothing when something is in the way.
		bool Lane(const FBox& From, int32 Side, int32 Cross, int32 Long, int32 Wide, TArray<FIntPoint>& Out) const
		{
			const bool bX = Ways[Side].X != 0;
			const int32 Sign = bX ? Ways[Side].X : Ways[Side].Y;
			const int32 Edge = Of(Sign > 0 ? From.High : From.Low, bX);
			Out.Reset();
			for (int32 Step = 1; Step <= Long; ++Step)
			{
				for (int32 Beside = -1; Beside <= Wide; ++Beside)
				{
					const FIntPoint C = Pair(bX, Edge + Sign * Step, Cross + Beside);
					if (!Inside(C) || At(C) != EGloamCell::Void) { return false; }
					if (Beside >= 0 && Beside < Wide) { Out.Add(C); }
				}
			}
			return true;
		}

		// A new room beyond a lane. OutLane: its cells, the nearest to From first.
		int32 Grow(int32 From, int32 Side, FIntPoint Size, int32 Long, int32 Wide, TArray<FIntPoint>* OutLane = nullptr)
		{
			const FBox Old = Boxes[From];
			const bool bX = Ways[Side].X != 0;
			const int32 Sign = bX ? Ways[Side].X : Ways[Side].Y;
			const int32 CrossLow = Of(Old.Low, !bX);
			const int32 CrossHigh = Of(Old.High, !bX);
			const int32 SizeCross = Of(Size, !bX);
			const int32 SizeAlong = Of(Size, bX);
			if (CrossHigh - CrossLow + 1 < Wide || SizeCross < Wide) { return INDEX_NONE; }
			for (int32 Try = 0; Try < 6; ++Try)
			{
				const int32 Cross = Rng.RandRange(CrossLow, CrossHigh - Wide + 1);
				const int32 NewCross = Cross - Rng.RandRange(0, SizeCross - Wide);
				const int32 Edge = Of(Sign > 0 ? Old.High : Old.Low, bX);
				const int32 NewAlong = Sign > 0 ? Edge + Long + 1 : Edge - Long - SizeAlong;
				const FIntPoint Low = Pair(bX, NewAlong, NewCross);
				TArray<FIntPoint> Cut;
				if (!Lane(Old, Side, Cross, Long, Wide, Cut) || !IsRock(Low, Low + Size - FIntPoint(1, 1))) { continue; }
				const int32 Made = AddBox(Low, Size);
				for (const FIntPoint& C : Cut) { Put(C, EGloamCell::Passage); }
				if (OutLane) { *OutLane = Cut; }
				return Made;
			}
			return INDEX_NONE;
		}

		// Any side that has room, starting at a random one. Not back the way one came when Avoid names it.
		int32 GrowAny(int32 From, const FIntPoint& Size, int32 Long, int32 Wide, int32 Avoid = INDEX_NONE, TArray<FIntPoint>* OutLane = nullptr, int32* OutSide = nullptr)
		{
			const int32 Turn = Rng.RandRange(0, 3);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const int32 Side = (Turn + Index) % 4;
				if (Side == Avoid) { continue; }
				const int32 Made = Grow(From, Side, Size, Long, Wide, OutLane);
				if (Made != INDEX_NONE) { if (OutSide) { *OutSide = Side; } return Made; }
			}
			return INDEX_NONE;
		}

		FIntPoint Size(int32 Least, int32 Most) { return FIntPoint(Rng.RandRange(Least, Most), Rng.RandRange(Least, Most)); }

		// Rooms one after the other. False when it ran into itself.
		bool Chain(int32 Count, int32 Least, int32 Most, int32 LongLeast, int32 LongMost, int32 Wide)
		{
			int32 Last = Boxes.Num() - 1;
			int32 Came = INDEX_NONE;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				int32 Side = INDEX_NONE;
				Last = GrowAny(Last, Size(Least, Most), Rng.RandRange(LongLeast, LongMost), Wide, Came == INDEX_NONE ? INDEX_NONE : (Came + 2) % 4, nullptr, &Side);
				if (Last == INDEX_NONE) { return false; }
				Came = Side;
			}
			return true;
		}

		// A straight way between two rooms that face each other across rock.
		bool Link(int32 A, int32 B, int32 Most, int32 Wide, TArray<FIntPoint>* OutLane = nullptr)
		{
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const bool bX = Ways[Side].X != 0;
				const int32 Sign = bX ? Ways[Side].X : Ways[Side].Y;
				const FBox& From = Boxes[A];
				const FBox& To = Boxes[B];
				const int32 Gap = Sign > 0 ? Of(To.Low, bX) - Of(From.High, bX) - 1 : Of(From.Low, bX) - Of(To.High, bX) - 1;
				const int32 Low = FMath::Max(Of(From.Low, !bX), Of(To.Low, !bX));
				const int32 High = FMath::Min(Of(From.High, !bX), Of(To.High, !bX)) - Wide + 1;
				if (Gap < 1 || Gap > Most || Low > High) { continue; }
				TArray<FIntPoint> Cut;
				if (!Lane(From, Side, Rng.RandRange(Low, High), Gap, Wide, Cut)) { continue; }
				for (const FIntPoint& C : Cut) { Put(C, EGloamCell::Passage); }
				if (OutLane) { *OutLane = Cut; }
				return true;
			}
			return false;
		}

		FIntPoint Middle(int32 Room) const { return (Boxes[Room].Low + Boxes[Room].High) / 2; }
		int32 RoomOf(const FIntPoint& C) const
		{
			return Boxes.IndexOfByPredicate([&C](const FBox& Box) { return C.X >= Box.Low.X && C.Y >= Box.Low.Y && C.X <= Box.High.X && C.Y <= Box.High.Y; });
		}
		bool AtDoor(const FIntPoint& C) const
		{
			for (const FIntPoint& Way : Ways) { if (At(C + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}
		bool IsUsed(const FIntPoint& C) const { return C == Start || C == Prize || Marks.ContainsByPredicate([&C](const FGloamSideMark& Mark) { return Mark.Cell == C; }); }

		// A free cell of a room, not before a door. bWall: at the edge of the room, otherwise off it when there is such a one.
		FIntPoint Spot(int32 Room, bool bWall)
		{
			for (int32 Pass = 0; Pass < 2; ++Pass)
			{
				TArray<FIntPoint> Good;
				const FBox& Box = Boxes[Room];
				for (int32 Y = Box.Low.Y; Y <= Box.High.Y; ++Y)
				{
					for (int32 X = Box.Low.X; X <= Box.High.X; ++X)
					{
						const FIntPoint C(X, Y);
						const bool bEdge = X == Box.Low.X || Y == Box.Low.Y || X == Box.High.X || Y == Box.High.Y;
						if (AtDoor(C) || IsUsed(C) || (Pass == 0 && bEdge != bWall)) { continue; }
						Good.Add(C);
					}
				}
				if (Good.Num() > 0) { return Good[Rng.RandRange(0, Good.Num() - 1)]; }
			}
			return FIntPoint(-1, -1);
		}

		bool Mark(EGloamSideMark What, const FIntPoint& C, int32 Group = 0)
		{
			if (C.X < 0) { return false; }
			Marks.Add({ What, C, Group });
			return true;
		}

		TArray<int32> Steps(const FIntPoint& From) const
		{
			TArray<int32> Step;
			Step.Init(INDEX_NONE, Cells.Num());
			TArray<FIntPoint> Open = { From };
			Step[From.Y * Sheet + From.X] = 0;
			for (int32 Head = 0; Head < Open.Num(); ++Head)
			{
				const FIntPoint C = Open[Head];
				for (const FIntPoint& Way : Ways)
				{
					const FIntPoint Next = C + Way;
					if (!IsOpen(Next) || Step[Next.Y * Sheet + Next.X] != INDEX_NONE) { continue; }
					const bool bShut = Gates.ContainsByPredicate([&](const FGloamSideGate& Gate) { return (Gate.A == C && Gate.B == Next) || (Gate.A == Next && Gate.B == C); });
					if (bShut) { continue; }
					Step[Next.Y * Sheet + Next.X] = Step[C.Y * Sheet + C.X] + 1;
					Open.Add(Next);
				}
			}
			return Step;
		}
		int32 Far(const TArray<int32>& Step, const FIntPoint& C) const { return Step[C.Y * Sheet + C.X]; }

		// The cells of the shortest way, From first.
		TArray<FIntPoint> Way(const FIntPoint& From, const FIntPoint& To) const
		{
			const TArray<int32> Step = Steps(To);
			TArray<FIntPoint> Path;
			if (Far(Step, From) == INDEX_NONE) { return Path; }
			FIntPoint C = From;
			Path.Add(C);
			while (C != To)
			{
				for (const FIntPoint& Side : Ways)
				{
					if (IsOpen(C + Side) && Far(Step, C + Side) == Far(Step, C) - 1) { C += Side; break; }
				}
				Path.Add(C);
			}
			return Path;
		}

		// Marks of a kind along the way so that no stretch without one is longer than Apart.
		bool Along(EGloamSideMark What, int32 Apart, bool bWall)
		{
			const TArray<FIntPoint> Path = Way(Start, Prize);
			int32 Since = 0;
			for (int32 Index = 1; Index < Path.Num(); ++Index)
			{
				++Since;
				if (Since * 3 < Apart * 2) { continue; }                    // at two thirds of what is allowed one looks for the next room
				const int32 Room = RoomOf(Path[Index]);
				if (Room == INDEX_NONE || Room == StartRoom || Room == PrizeRoom) { continue; }
				const FIntPoint C = Spot(Room, bWall);
				if (!Mark(What, C)) { continue; }
				Since = 0;
			}
			return true;
		}

		void Groups(int32 Least, int32 Group = 0)
		{
			for (int32 Room = 0; Room < Boxes.Num(); ++Room)
			{
				const FIntPoint Wide = Boxes[Room].High - Boxes[Room].Low + FIntPoint(1, 1);
				if (Room == StartRoom || Wide.X * Wide.Y < Least) { continue; }
				Mark(EGloamSideMark::Foe, Spot(Room, false), Group);
			}
		}

		void Shut(const TArray<FIntPoint>& LaneCells, const FIntPoint& Beside, int32 Wide, int32 Phase)
		{
			// The first Wide cells of a lane touch the room it starts from.
			for (int32 Index = 0; Index < Wide; ++Index) { Gates.Add({ LaneCells[Index] - Beside, LaneCells[Index], Phase }); }
		}
	};

	FIntPoint Turned(const FIntPoint& C, int32 Turn, const FIntPoint& Size)
	{
		FIntPoint Out = C;
		if (Turn & 1) { Out.X = Size.X - 1 - Out.X; }
		if (Turn & 2) { Out.Y = Size.Y - 1 - Out.Y; }
		return Turn & 4 ? FIntPoint(Out.Y, Out.X) : Out;
	}

	void Finish(FDraft& Draft, FGloamSidePlan& Out, EGloamFloorStyle Style, int32 Floor)
	{
		FIntPoint Low(Sheet, Sheet);
		FIntPoint High(0, 0);
		for (int32 Index = 0; Index < Draft.Cells.Num(); ++Index)
		{
			if (Draft.Cells[Index] == EGloamCell::Void) { continue; }
			const FIntPoint C(Index % Sheet, Index / Sheet);
			Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
			High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
		}
		Low = Low - FIntPoint(1, 1);
		const FIntPoint Size = High - Low + FIntPoint(2, 2);
		const int32 Turn = Draft.Rng.RandRange(0, 7);
		auto Move = [&](const FIntPoint& C) { return C.X < 0 ? C : Turned(C - Low, Turn, Size); };

		FGloamLayout& Layout = Out.Layout;
		Layout = FGloamLayout();
		Layout.Seed = Out.Seed;
		Layout.Floor = Floor;
		Layout.Style = Style;
		Layout.Width = Turn & 4 ? Size.Y : Size.X;
		Layout.Height = Turn & 4 ? Size.X : Size.Y;
		Layout.Cells.Init(EGloamCell::Void, Layout.Width * Layout.Height);
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			for (int32 X = 0; X < Size.X; ++X)
			{
				const FIntPoint To = Turned(FIntPoint(X, Y), Turn, Size);
				Layout.Cells[To.Y * Layout.Width + To.X] = Draft.At(FIntPoint(X, Y) + Low);
			}
		}
		for (int32 Room = 0; Room < Draft.Boxes.Num(); ++Room)
		{
			FGloamRoom& Made = Layout.Rooms.AddDefaulted_GetRef();
			Made.Centre = Move(Draft.Middle(Room));
			for (int32 Y = Draft.Boxes[Room].Low.Y; Y <= Draft.Boxes[Room].High.Y; ++Y)
			{
				for (int32 X = Draft.Boxes[Room].Low.X; X <= Draft.Boxes[Room].High.X; ++X) { Made.Cells.Add(Move(FIntPoint(X, Y))); }
			}
		}
		Layout.Start = Move(Draft.Start);
		Layout.Exit = Move(Draft.Prize);
		Layout.StartRoom = Draft.StartRoom;
		Layout.ExitRoom = Draft.PrizeRoom;
		for (const FGloamSideMark& Mark : Draft.Marks) { Out.Marks.Add({ Mark.What, Move(Mark.Cell), Mark.Group }); }
		for (const FGloamSideGate& Gate : Draft.Gates) { Out.Gates.Add({ Move(Gate.A), Move(Gate.B), Gate.Phase }); }
		for (const FIntPoint& C : Draft.Panes) { Out.Panes.Add(Move(C)); }
		for (const FIntPoint& C : Draft.Deck) { Out.Deck.Add(Move(C)); }
		if (Draft.Deck.Num() > 0) { Out.DeckAlong = Move(Draft.Deck[0] + Draft.DeckAlong) - Move(Draft.Deck[0]); }
	}

	bool SetEnds(FDraft& Draft, int32 PrizeRoom)
	{
		Draft.PrizeRoom = PrizeRoom;
		Draft.Start = Draft.Spot(Draft.StartRoom, false);
		Draft.Prize = Draft.Spot(PrizeRoom, false);
		return Draft.Start.X >= 0 && Draft.Prize.X >= 0;
	}

	// ---------------------------------------------------------------- The kinds

	// A winding cellar of seven rooms, two of them off the way. The fires stand where the cold has just begun to bite.
	bool DrawCellar(FDraft& Draft)
	{
		Draft.First(FIntPoint(4, 4));
		if (!Draft.Chain(4, 4, 6, 2, 3, 1)) { return false; }
		const int32 Last = Draft.Boxes.Num() - 1;
		const int32 SideA = Draft.GrowAny(Draft.Rng.RandRange(1, 2), Draft.Size(3, 4), 2, 1);
		const int32 SideB = Draft.GrowAny(3, Draft.Size(3, 4), 2, 1);
		if (SideA == INDEX_NONE || SideB == INDEX_NONE || !SetEnds(Draft, Last)) { return false; }
		Draft.Link(SideA, SideB, 6, 1);
		Draft.Along(EGloamSideMark::Fire, 14, true);
		if (!Draft.Mark(EGloamSideMark::Fire, Draft.Spot(SideB, true)) || !Draft.Mark(EGloamSideMark::Chest, Draft.Spot(SideA, true), -1)) { return false; }
		Draft.Groups(12);
		return true;
	}

	// Cells around a ring, so that whoever loses the lamp can be cut off from it on both sides.
	bool DrawLampCell(FDraft& Draft)
	{
		Draft.First(FIntPoint(4, 4));
		if (!Draft.Chain(6, 4, 6, 1, 3, 1)) { return false; }
		int32 Links = 0;
		for (int32 A = 0; A < Draft.Boxes.Num(); ++A)
		{
			for (int32 B = A + 2; B < Draft.Boxes.Num() && Links < 2; ++B) { Links += Draft.Link(A, B, 6, 1) ? 1 : 0; }
		}
		if (Links == 0 || !SetEnds(Draft, Draft.Boxes.Num() - 1)) { return false; }
		if (!Draft.Mark(EGloamSideMark::Lamp, Draft.Spot(Draft.StartRoom, false))) { return false; }
		TArray<int32> Halls = { 2, 3, 4, 5 };
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const int32 Pick = Draft.Rng.RandRange(0, Halls.Num() - 1);
			if (!Draft.Mark(EGloamSideMark::Hook, Draft.Spot(Halls[Pick], true))) { return false; }
			Halls.RemoveAt(Pick);
		}
		Draft.Groups(12);
		return true;
	}

	// One hall, five booths, one way out. The guard comes into the hall, between the hero and the door.
	bool DrawCountingHouse(FDraft& Draft)
	{
		Draft.First(FIntPoint(8, 7));
		const int32 Way = Draft.Rng.RandRange(0, 3);
		Draft.StartRoom = Draft.Grow(0, Way, FIntPoint(4, 4), 2, 1);
		if (Draft.StartRoom == INDEX_NONE) { return false; }
		TArray<int32> Booths;
		for (int32 Try = 0; Try < 30 && Booths.Num() < 5; ++Try)
		{
			const int32 Made = Draft.Grow(0, Draft.Rng.RandRange(0, 3), Draft.Size(3, 4), 1, 1);
			if (Made != INDEX_NONE) { Booths.Add(Made); }
		}
		if (Booths.Num() < 5) { return false; }
		Draft.Start = Draft.Spot(Draft.StartRoom, false);
		Draft.PrizeRoom = 0;
		Draft.Prize = Draft.Middle(0);
		if (Draft.Start.X < 0) { return false; }
		for (int32 Index = 0; Index < 5; ++Index)
		{
			if (!Draft.Mark(EGloamSideMark::Chest, Draft.Spot(Booths[Index], true), Index)) { return false; }
		}
		const FDraft::FBox Hall = Draft.Boxes[0];
		const FIntPoint Corners[4] = { Hall.Low + FIntPoint(1, 1), Hall.High - FIntPoint(1, 1), FIntPoint(Hall.Low.X + 1, Hall.High.Y - 1), FIntPoint(Hall.High.X - 1, Hall.Low.Y + 1) };
		for (const FIntPoint& C : Corners) { Draft.Mark(EGloamSideMark::Foe, C); }
		return true;
	}

	// Flight after flight, folded like any stair. A room off it costs breath and holds a chest.
	bool DrawStair(FDraft& Draft)
	{
		Draft.First(FIntPoint(4, 4));
		const int32 Side = Draft.Rng.RandRange(0, 3);
		const int32 Turn = Draft.Rng.RandBool() ? 1 : 3;
		const int32 Folds[5] = { 0, Turn, 2, Turn, 0 };
		int32 Last = 0;
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Last = Draft.Grow(Last, (Side + Folds[Index]) % 4, Draft.Size(4, 5), Draft.Rng.RandRange(3, 4), 2);
			if (Last == INDEX_NONE) { return false; }
		}
		const int32 Off = Draft.GrowAny(Draft.Rng.RandRange(2, 4), Draft.Size(3, 4), 2, 1);
		if (Off == INDEX_NONE || !SetEnds(Draft, Last)) { return false; }
		Draft.Along(EGloamSideMark::AirBell, 15, false);
		if (!Draft.Mark(EGloamSideMark::Chest, Draft.Spot(Off, true), -1)) { return false; }
		Draft.Groups(14);
		return true;
	}

	// Eight rooms in a block. Every way between two of them is open in one of the two states.
	bool DrawUpside(FDraft& Draft, TArray<int32>& OutLinks)
	{
		const bool bLong = Draft.Rng.RandBool();
		const int32 Columns = bLong ? 4 : 3;
		const int32 Rows = bLong ? 2 : 3;
		const int32 Skip = bLong ? INDEX_NONE : 8;                      // three by three without one corner
		constexpr int32 Side = 4;
		TArray<int32> Number;
		Number.Init(INDEX_NONE, Columns * Rows);
		for (int32 Index = 0; Index < Columns * Rows; ++Index)
		{
			if (Index == Skip) { continue; }
			// One cell of rock between them: AddBox wants it empty all round, so the ways are cut afterwards.
			Number[Index] = Draft.AddBox(FIntPoint(20 + (Index % Columns) * (Side + 1), 20 + (Index / Columns) * (Side + 1)), FIntPoint(Side, Side));
			if (Number[Index] == INDEX_NONE) { return false; }
		}
		struct FWay { int32 A; int32 B; FIntPoint Cells[2]; FIntPoint Way; };
		TArray<FWay> Between;
		for (int32 Index = 0; Index < Columns * Rows; ++Index)
		{
			for (int32 Dir = 0; Dir < 2; ++Dir)
			{
				const int32 Other = Dir == 0 ? (Index % Columns < Columns - 1 ? Index + 1 : INDEX_NONE) : (Index + Columns < Columns * Rows ? Index + Columns : INDEX_NONE);
				if (Other == INDEX_NONE || Number[Index] == INDEX_NONE || Number[Other] == INDEX_NONE) { continue; }
				const FDraft::FBox& Box = Draft.Boxes[Number[Index]];
				const int32 Lane = Draft.Rng.RandRange(0, Side - 2);
				FWay One;
				One.A = Number[Index];
				One.B = Number[Other];
				One.Way = Ways[Dir];
				for (int32 Cell = 0; Cell < 2; ++Cell)
				{
					One.Cells[Cell] = Dir == 0 ? FIntPoint(Box.High.X + 1, Box.Low.Y + Lane + Cell) : FIntPoint(Box.Low.X + Lane + Cell, Box.High.Y + 1);
				}
				Between.Add(One);
			}
		}
		// Which state opens which way. Thrown again until every room has a way in both, the prize needs some patience, and no more than that.
		const int32 Rooms = Draft.Boxes.Num();
		TArray<int32> Phase;
		for (int32 Try = 0; Try < 80; ++Try)
		{
			Phase.Reset();
			for (int32 Index = 0; Index < Between.Num(); ++Index) { Phase.Add(Draft.Rng.RandRange(0, 1)); }
			TArray<int32> Open[2];
			Open[0].Init(0, Rooms);
			Open[1].Init(0, Rooms);
			for (int32 Index = 0; Index < Between.Num(); ++Index) { ++Open[Phase[Index]][Between[Index].A]; ++Open[Phase[Index]][Between[Index].B]; }
			bool bGood = true;
			for (int32 Room = 0; Room < Rooms; ++Room) { bGood = bGood && Open[0][Room] > 0 && Open[1][Room] > 0; }
			if (!bGood) { continue; }
			// How many changes until each room can be entered, starting in the first room and the first state.
			TArray<int32> Changes;
			Changes.Init(INDEX_NONE, Rooms);
			Changes[0] = 0;
			for (int32 Swaps = 0; Swaps < 8; ++Swaps)
			{
				for (int32 Round = 0; Round < Rooms; ++Round)
				{
					for (int32 Index = 0; Index < Between.Num(); ++Index)
					{
						// Phase is the state in which the way is SHUT.
						if (Phase[Index] == Swaps % 2) { continue; }
						const FWay& One = Between[Index];
						if (Changes[One.A] != INDEX_NONE && Changes[One.B] == INDEX_NONE) { Changes[One.B] = Swaps; }
						if (Changes[One.B] != INDEX_NONE && Changes[One.A] == INDEX_NONE) { Changes[One.A] = Swaps; }
					}
				}
			}
			int32 Best = INDEX_NONE;
			for (int32 Room = 1; Room < Rooms; ++Room)
			{
				if (Changes[Room] == INDEX_NONE) { bGood = false; }
				else if (Changes[Room] >= 2 && Changes[Room] <= 4 && (Best == INDEX_NONE || Changes[Room] > Changes[Best])) { Best = Room; }
			}
			if (!bGood || Best == INDEX_NONE) { continue; }

			for (int32 Index = 0; Index < Between.Num(); ++Index)
			{
				const FWay& One = Between[Index];
				for (const FIntPoint& C : One.Cells)
				{
					Draft.Put(C, EGloamCell::Passage);
					Draft.Gates.Add({ C - One.Way, C, Phase[Index] });
				}
			}
			OutLinks = Phase;
			if (!SetEnds(Draft, Best)) { return false; }
			Draft.Groups(12);
			// One room that is neither has a small chest.
			for (int32 Room = 1; Room < Rooms; ++Room)
			{
				if (Room == Best || Changes[Room] < 1) { continue; }
				return Draft.Mark(EGloamSideMark::Chest, Draft.Spot(Room, true), -1);
			}
			return true;
		}
		return false;
	}

	// A hall with three cages in a row, a gate behind which the prize lies, two stalls beside it.
	bool DrawMarket(FDraft& Draft)
	{
		Draft.First(FIntPoint(11, 8));
		const FDraft::FBox Hall = Draft.Boxes[0];
		Draft.StartRoom = Draft.Grow(0, 1, FIntPoint(4, 4), 2, 2);
		TArray<FIntPoint> Lane;
		const int32 Side = Draft.Rng.RandBool() ? 0 : 2;
		const int32 Prize = Draft.Grow(0, Side, FIntPoint(4, 4), 2, 1, &Lane);
		const int32 StallA = Draft.Grow(0, (Side + 2) % 4, FIntPoint(3, 3), 1, 1);
		if (Draft.StartRoom == INDEX_NONE || Prize == INDEX_NONE || StallA == INDEX_NONE) { return false; }
		const int32 StallB = Draft.GrowAny(Draft.StartRoom, FIntPoint(3, 3), 1, 1);
		if (StallB == INDEX_NONE) { return false; }
		Draft.Shut(Lane, Ways[Side], 1, 0);
		if (!SetEnds(Draft, Prize)) { return false; }
		// The cages stand one step off the wall that no door is in. Nothing else may be in front of them.
		for (int32 Index = 0; Index < 3; ++Index)
		{
			if (!Draft.Mark(EGloamSideMark::Cage, FIntPoint(Hall.Low.X + 1 + Index * 4 + (Index == 1 ? 0 : 0), Hall.Low.Y + 1), Index)) { return false; }
		}
		if (!Draft.Mark(EGloamSideMark::PairLever, FIntPoint(Hall.Low.X + 5, Hall.High.Y - 1))) { return false; }
		return Draft.Mark(EGloamSideMark::Chest, Draft.Spot(StallA, true), -1) && Draft.Mark(EGloamSideMark::Purse, Draft.Spot(StallB, true));
	}

	// Two long wards with beds on both sides, and a passage for the staff that goes round one of them.
	bool DrawWard(FDraft& Draft)
	{
		const int32 Long = Draft.Rng.RandRange(8, 9);
		Draft.First(FIntPoint(4, 3));
		const int32 WardA = Draft.Grow(0, 1, FIntPoint(5, Long), 2, 1);
		if (WardA == INDEX_NONE) { return false; }
		const int32 Closet = Draft.Grow(WardA, 1, FIntPoint(4, 3), 2, 1);
		if (Closet == INDEX_NONE) { return false; }
		const int32 Turn = Draft.Rng.RandBool() ? 0 : 2;
		const int32 WardB = Draft.Grow(Closet, Turn, FIntPoint(Long, 5), 2, 1);
		if (WardB == INDEX_NONE) { return false; }
		const int32 Matron = Draft.Grow(WardB, Draft.Rng.RandBool() ? Turn : 3, FIntPoint(4, 4), 2, 1);
		// The staff's way: a small room beside the first ward with a door at both ends.
		const int32 Staff = Draft.Grow(0, Turn == 0 ? 2 : 0, FIntPoint(3, 3), 1, 1);
		if (Matron == INDEX_NONE || Staff == INDEX_NONE) { return false; }
		const int32 Linen = Draft.Grow(Staff, 1, FIntPoint(3, Long + 1), 1, 1);
		if (Linen == INDEX_NONE || (!Draft.Link(Linen, Closet, 6, 1) && !Draft.Link(Linen, WardA, 3, 1))) { return false; }
		if (!SetEnds(Draft, Matron)) { return false; }
		int32 Beds = 0;
		for (const int32 Ward : { WardA, WardB })
		{
			const FDraft::FBox Box = Draft.Boxes[Ward];
			const bool bX = Box.High.X - Box.Low.X > Box.High.Y - Box.Low.Y;
			for (int32 Along = FDraft::Of(Box.Low, bX) + 1; Along < FDraft::Of(Box.High, bX); Along += 2)
			{
				for (const int32 Cross : { FDraft::Of(Box.Low, !bX), FDraft::Of(Box.High, !bX) })
				{
					const FIntPoint C = FDraft::Pair(bX, Along, Cross);
					if (Draft.AtDoor(C) || Draft.IsUsed(C)) { continue; }
					Draft.Mark(EGloamSideMark::Sleeper, C, Beds++);
				}
			}
		}
		// Purses on some beds' edges: one step off the wall, so one has to go close.
		int32 Purses = 0;
		for (int32 Index = Draft.Rng.RandRange(0, 2); Index < Beds && Purses < 5; Index += 3)
		{
			const FGloamSideMark* Bed = Draft.Marks.FindByPredicate([Index](const FGloamSideMark& Mark) { return Mark.What == EGloamSideMark::Sleeper && Mark.Group == Index; });
			const FIntPoint C = Bed ? Bed->Cell : FIntPoint(-1, -1);
			for (const FIntPoint& Side : Ways)
			{
				if (C.X < 0 || Draft.At(C + Side) != EGloamCell::Room || Draft.IsUsed(C + Side) || Draft.AtDoor(C + Side)) { continue; }
				// Off the wall, not along it to the next bed.
				if (Draft.At(C - Side) != EGloamCell::Void) { continue; }
				Draft.Mark(EGloamSideMark::Purse, C + Side, Index);
				++Purses;
				break;
			}
		}
		return Beds >= 10 && Draft.Mark(EGloamSideMark::Chest, Draft.Spot(Linen, true), -1);
	}

	// In, the long way round; out, with the water behind, through the gate one has unbolted before. Or not.
	bool DrawSluice(FDraft& Draft)
	{
		Draft.First(FIntPoint(4, 4));
		if (!Draft.Chain(6, 4, 5, 2, 3, 2)) { return false; }
		const int32 Last = Draft.Boxes.Num() - 1;
		TArray<FIntPoint> Lane;
		bool bCut = false;
		for (int32 Late = Last - 1; Late >= 4 && !bCut; --Late)
		{
			for (int32 Early = 0; Early <= 1 && !bCut; ++Early)
			{
				if (!Draft.Link(Late, Early, 7, 1, &Lane)) { continue; }
				bCut = true;
				if (!SetEnds(Draft, Last)) { return false; }
				// The first cell of the lane lies beside the late room: the bolt is on that side.
				FIntPoint Beside(0, 0);
				for (const FIntPoint& Way : Ways) { if (Draft.RoomOf(Lane[0] - Way) == Late) { Beside = Way; } }
				Draft.Gates.Add({ Lane[0] - Beside, Lane[0], 0 });
				if (!Draft.Mark(EGloamSideMark::BoltLever, Draft.Spot(Late, true))) { return false; }
			}
		}
		if (!bCut) { return false; }
		Draft.Groups(12, 0);
		// Those that come out of their holes when the water does.
		for (const int32 Room : { 1, 3, Last - 1 }) { Draft.Mark(EGloamSideMark::Foe, Draft.Spot(Room, false), 1); }
		return true;
	}

	// Firm islands in the deep, and glass between them.
	bool DrawNave(FDraft& Draft)
	{
		Draft.First(FIntPoint(4, 4));
		int32 Last = 0;
		int32 Came = INDEX_NONE;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			TArray<FIntPoint> Lane;
			int32 Side = INDEX_NONE;
			const int32 Made = Draft.GrowAny(Last, Draft.Size(3, 5), Draft.Rng.RandRange(4, GloamSidePlans::PaneRun), 3, Came == INDEX_NONE ? INDEX_NONE : (Came + 2) % 4, &Lane, &Side);
			if (Made == INDEX_NONE) { return false; }
			Draft.Panes.Append(Lane);
			Last = Made;
			Came = Side;
		}
		// An island off the way with a chest, and a second way when two islands face each other.
		TArray<FIntPoint> Lane;
		const int32 Off = Draft.GrowAny(Draft.Rng.RandRange(1, 3), FIntPoint(3, 3), 4, 3, INDEX_NONE, &Lane);
		if (Off == INDEX_NONE) { return false; }
		Draft.Panes.Append(Lane);
		for (int32 A = 0; A < 4; ++A)
		{
			if (!Draft.Link(A, Draft.Boxes.Num() - 1, GloamSidePlans::PaneRun, 2, &Lane) || A == 0) { continue; }
			Draft.Panes.Append(Lane);
			break;
		}
		if (!SetEnds(Draft, Last) || !Draft.Mark(EGloamSideMark::Chest, Draft.Middle(Off), -1)) { return false; }
		Draft.Groups(9);
		return true;
	}

	// Large halls under presses. One hangs over nearly everything but the doors, and between two of them there is always room.
	bool DrawStamping(FDraft& Draft)
	{
		Draft.First(FIntPoint(4, 4));
		if (!Draft.Chain(4, 6, 8, 2, 3, 2)) { return false; }
		const int32 Last = Draft.Boxes.Num() - 1;
		const int32 Vault = Draft.GrowAny(Last, FIntPoint(4, 4), 2, 1);
		if (Vault == INDEX_NONE || !SetEnds(Draft, Vault)) { return false; }
		for (int32 Room = 1; Room <= Last; ++Room)
		{
			const FDraft::FBox Box = Draft.Boxes[Room];
			const FIntPoint Shift(Draft.Rng.RandRange(0, 1), Draft.Rng.RandRange(0, 1));
			int32 Here = 0;
			for (int32 Y = Box.Low.Y + 1 + Shift.Y; Y < Box.High.Y; Y += 3)
			{
				for (int32 X = Box.Low.X + 1 + Shift.X; X < Box.High.X; X += 3)
				{
					const FIntPoint C(X, Y);
					bool bClear = !Draft.AtDoor(C);
					for (const FIntPoint& Way : Ways) { bClear = bClear && !Draft.AtDoor(C + Way); }
					if (bClear && Here < 4) { Draft.Mark(EGloamSideMark::Press, C, Room); ++Here; }
				}
			}
			if (Here == 0) { return false; }
			if (!Draft.Mark(EGloamSideMark::PressLever, Draft.Spot(Room, true), Room)) { return false; }
		}
		Draft.Groups(30);
		return true;
	}

	// Quay, a narrow stern walk, the deck, a narrow bow walk, the other quay. The walks belong to the barge, so that both quays are
	// out of sight once it moves.
	bool DrawCut(FDraft& Draft)
	{
		constexpr int32 Walk = 5;
		Draft.First(FIntPoint(5, 4));
		TArray<FIntPoint> Stern;
		TArray<FIntPoint> Bow;
		const int32 DeckRoom = Draft.Grow(0, 0, FIntPoint(9, 4), Walk, 1, &Stern);
		const int32 Far = DeckRoom != INDEX_NONE ? Draft.Grow(DeckRoom, 0, FIntPoint(5, 4), Walk, 1, &Bow) : INDEX_NONE;
		if (Far == INDEX_NONE) { return false; }
		const int32 Store = Draft.GrowAny(0, FIntPoint(3, 3), 1, 1, 0);
		const int32 Prize = Draft.GrowAny(Far, FIntPoint(4, 4), 2, 1, 2);
		if (Store == INDEX_NONE || Prize == INDEX_NONE || !SetEnds(Draft, Prize)) { return false; }
		Draft.Shut(Stern, Ways[0], 1, 1);                               // open at first, shut while the barge is under way
		Draft.Gates.Add({ Bow[Walk - 1], Bow[Walk - 1] + Ways[0], 0 });
		const FDraft::FBox Box = Draft.Boxes[DeckRoom];
		for (int32 X = Box.Low.X; X <= Box.High.X; ++X) { for (int32 Y = Box.Low.Y; Y <= Box.High.Y; ++Y) { Draft.Deck.Add(FIntPoint(X, Y)); } }
		Draft.DeckAlong = Ways[0];
		for (const int32 X : { Box.Low.X + 1, Box.Low.X + 4, Box.Low.X + 7 })
		{
			Draft.Mark(EGloamSideMark::Board, FIntPoint(X, Box.Low.Y), 0);
			Draft.Mark(EGloamSideMark::Board, FIntPoint(X, Box.High.Y), 1);
		}
		// At the bow, off the line that leads to the walk.
		FIntPoint Wheel(Box.High.X - 1, Box.Low.Y + 1);
		if (Draft.At(FIntPoint(Box.High.X + 1, Wheel.Y)) == EGloamCell::Passage) { Wheel.Y = Box.Low.Y + 2; }
		return Draft.Mark(EGloamSideMark::Wheel, Wheel) && Draft.Mark(EGloamSideMark::Chest, Draft.Spot(Store, true), -1);
	}

	// A piece of a floor of long ago: the rooms nearest to the chest that was left, as they were.
	bool DrawOld(FGloamSidePlan& Out, const FGloamFloorRecipe& Recipe, int32 Floor, EGloamBiome Biome, FRandomStream& Rng)
	{
		const EGloamFloorStyle Style = static_cast<EGloamFloorStyle>(FMath::Clamp(Recipe.Style, 0, static_cast<int32>(EGloamFloorStyle::Count) - 1));
		if (Style == EGloamFloorStyle::Arena || Style == EGloamFloorStyle::Mooring) { return false; }
		const EGloamBiome Region = static_cast<EGloamBiome>(FMath::Clamp(Recipe.Biome, 0, static_cast<int32>(EGloamBiome::Count) - 1));
		const FGloamLayout Whole = GloamLayouts::Make(Recipe.Seed, Style, FMath::Max(1, Recipe.Floor), Region, EGloamFoeKind::Count, static_cast<uint64>(Recipe.SeenSets));
		if (Whole.Rooms.Num() < GloamSidePlans::LeastRooms) { return false; }

		// The room of the chest, or any but the one with the hatch.
		auto RoomOf = [&Whole](const FIntPoint& C) { return Whole.Rooms.IndexOfByPredicate([&C](const FGloamRoom& Room) { return Room.Cells.Contains(C); }); };
		int32 Heart = Whole.IsOpen(Recipe.LeftChest) ? RoomOf(Recipe.LeftChest) : INDEX_NONE;
		for (int32 Try = 0; Try < 10 && (Heart == INDEX_NONE || (Whole.Rooms[Heart].bHub && Try > 0)); ++Try) { Heart = Rng.RandRange(0, Whole.Rooms.Num() - 1); }
		const TArray<int32> Steps = GloamLayouts::Distances(Whole, Whole.Rooms[Heart].Centre);

		// Rooms are taken one after the other, always the nearest that touches what is there already, directly or through one passage.
		TArray<int32> Region2;
		Region2.Init(INDEX_NONE, Whole.Cells.Num());
		for (int32 Room = 0; Room < Whole.Rooms.Num(); ++Room) { for (const FIntPoint& C : Whole.Rooms[Room].Cells) { Region2[C.Y * Whole.Width + C.X] = Room; } }
		const int32 Wanted = Rng.RandRange(6, GloamSidePlans::MostRooms);
		TArray<int32> Taken = { Heart };
		TArray<FIntPoint> Between;                      // passage cells that are kept
		while (Taken.Num() < Wanted)
		{
			// Search out from everything taken through passages only, and stop at the first other room.
			TArray<int32> From;
			From.Init(INDEX_NONE, Whole.Cells.Num());
			TArray<FIntPoint> Open;
			for (const int32 Room : Taken) { for (const FIntPoint& C : Whole.Rooms[Room].Cells) { if (Whole.IsOpen(C)) { Open.Add(C); From[C.Y * Whole.Width + C.X] = C.Y * Whole.Width + C.X; } } }
			for (const FIntPoint& C : Between) { Open.Add(C); From[C.Y * Whole.Width + C.X] = C.Y * Whole.Width + C.X; }
			int32 Next = INDEX_NONE;
			for (int32 Head = 0; Head < Open.Num() && Next == INDEX_NONE; ++Head)
			{
				const FIntPoint C = Open[Head];
				for (const FIntPoint& Way : Ways)
				{
					const FIntPoint There = C + Way;
					const int32 Index = There.Y * Whole.Width + There.X;
					if (!Whole.IsOpen(There) || From[Index] != INDEX_NONE) { continue; }
					From[Index] = C.Y * Whole.Width + C.X;
					if (Region2[Index] == INDEX_NONE) { Open.Add(There); continue; }
					Next = Region2[Index];
					for (int32 Back = C.Y * Whole.Width + C.X; Region2[Back] == INDEX_NONE; Back = From[Back])
					{
						const FIntPoint Cell(Back % Whole.Width, Back / Whole.Width);
						if (Between.Contains(Cell)) { break; }
						Between.Add(Cell);
					}
					break;
				}
			}
			if (Next == INDEX_NONE || Taken.Contains(Next)) { break; }
			Taken.Add(Next);
		}
		if (Taken.Num() < GloamSidePlans::LeastRooms) { return false; }

		// Cut it out.
		FIntPoint Low(Whole.Width, Whole.Height);
		FIntPoint High(0, 0);
		TArray<FIntPoint> Kept = Between;
		for (const int32 Room : Taken) { Kept.Append(Whole.Rooms[Room].Cells); }
		for (const FIntPoint& C : Kept)
		{
			Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
			High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
		}
		Low = Low - FIntPoint(1, 1);
		FGloamLayout& Layout = Out.Layout;
		Layout = FGloamLayout();
		Layout.Seed = Out.Seed;
		Layout.Floor = Floor;
		Layout.Style = Whole.Style;
		Layout.Shape = Whole.Shape;
		Layout.Width = High.X - Low.X + 2;
		Layout.Height = High.Y - Low.Y + 2;
		Layout.Cells.Init(EGloamCell::Void, Layout.Width * Layout.Height);
		for (const FIntPoint& C : Kept) { Layout.Cells[(C.Y - Low.Y) * Layout.Width + C.X - Low.X] = Whole.At(C); }
		for (const int32 Room : Taken)
		{
			FGloamRoom Moved = Whole.Rooms[Room];
			Moved.Centre = Moved.Centre - Low;
			for (FIntPoint& C : Moved.Cells) { C = C - Low; }
			Layout.Rooms.Add(Moved);
		}

		// The prize is that chest, and one comes in as far from it as these rooms allow.
		const bool bLeft = Whole.IsOpen(Recipe.LeftChest) && RoomOf(Recipe.LeftChest) == Heart;
		Layout.ExitRoom = 0;
		Layout.Exit = bLeft ? Recipe.LeftChest - Low : Layout.Rooms[0].Centre;
		if (!Layout.IsOpen(Layout.Exit)) { return false; }
		const TArray<int32> Far = GloamLayouts::Distances(Layout, Layout.Exit);
		int32 Most = 0;
		for (int32 Room = 1; Room < Layout.Rooms.Num(); ++Room)
		{
			const FIntPoint C = Layout.Rooms[Room].Centre;
			const int32 Step = Layout.IsOpen(C) ? Far[C.Y * Layout.Width + C.X] : INDEX_NONE;
			if (Step > Most && !Layout.Rooms[Room].bHub) { Most = Step; Layout.StartRoom = Room; Layout.Start = C; }
		}
		if (Layout.StartRoom == INDEX_NONE) { return false; }
		Out.Marks.Add({ EGloamSideMark::Prize, Layout.Exit, 0 });
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			if (Room == Layout.StartRoom || Layout.Rooms[Room].Cells.Num() < 9) { continue; }
			FIntPoint C = Layout.Rooms[Room].Centre;
			if (C == Layout.Exit || !Layout.IsOpen(C)) { C = Layout.Rooms[Room].Cells[Rng.RandRange(0, Layout.Rooms[Room].Cells.Num() - 1)]; }
			if (Layout.IsOpen(C) && C != Layout.Exit) { Out.Marks.Add({ EGloamSideMark::Foe, C, 0 }); }
		}
		return true;
	}

	bool Draw(FGloamSidePlan& Out, FRandomStream& Rng, int32 Floor, EGloamBiome Biome, const FGloamFloorRecipe* Old)
	{
		if (Out.Kind == EGloamSideKind::OldFloor)
		{
			FGloamFloorRecipe Recipe;
			if (Old && Out.Tries < MostTries / 2) { Recipe = *Old; }
			else
			{
				// Nobody was anywhere yet, or that floor cannot be cut: some floor somebody else has left.
				Recipe.Seed = static_cast<int32>(Rng.GetUnsignedInt());
				Recipe.Floor = FMath::Max(1, Floor - 3);
				Recipe.Style = Rng.RandBool() ? static_cast<int32>(EGloamFloorStyle::Galleries) : static_cast<int32>(EGloamFloorStyle::Rings);
				Recipe.Biome = static_cast<int32>(Biome);
			}
			return DrawOld(Out, Recipe, Floor, Biome, Rng);
		}
		FDraft Draft(Rng);
		TArray<int32> Links;
		bool bDrawn = false;
		EGloamFloorStyle Style = EGloamFloorStyle::Galleries;
		switch (Out.Kind)
		{
		case EGloamSideKind::ColdCellar:    bDrawn = DrawCellar(Draft); break;
		case EGloamSideKind::FerrymansCut:  bDrawn = DrawCut(Draft); Style = EGloamFloorStyle::Causeways; break;
		case EGloamSideKind::LampCell:      bDrawn = DrawLampCell(Draft); break;
		case EGloamSideKind::CountingHouse: bDrawn = DrawCountingHouse(Draft); break;
		case EGloamSideKind::DrownedStair:  bDrawn = DrawStair(Draft); break;
		case EGloamSideKind::UpsideHall:    bDrawn = DrawUpside(Draft, Links); break;
		case EGloamSideKind::BeastMarket:   bDrawn = DrawMarket(Draft); break;
		case EGloamSideKind::QuietWard:     bDrawn = DrawWard(Draft); break;
		case EGloamSideKind::Sluice:        bDrawn = DrawSluice(Draft); break;
		case EGloamSideKind::GlassNave:     bDrawn = DrawNave(Draft); Style = EGloamFloorStyle::Causeways; break;
		case EGloamSideKind::StampingHall:  bDrawn = DrawStamping(Draft); break;
		default: break;
		}
		if (!bDrawn) { return false; }
		Draft.Marks.Add({ EGloamSideMark::Prize, Draft.Prize, 0 });
		if (Out.Kind == EGloamSideKind::FerrymansCut)
		{
			// Three forks, and the two arms of one are never the same.
			for (int32 Fork = 0; Fork < 3; ++Fork)
			{
				const int32 Left = Rng.RandRange(0, static_cast<int32>(EGloamCutArm::Count) - 1);
				const int32 Right = (Left + Rng.RandRange(1, static_cast<int32>(EGloamCutArm::Count) - 1)) % static_cast<int32>(EGloamCutArm::Count);
				Out.Arms.Add(static_cast<EGloamCutArm>(Left));
				Out.Arms.Add(static_cast<EGloamCutArm>(Right));
			}
		}
		Finish(Draft, Out, Style, Floor);
		return true;
	}

	int32 At(const FGloamLayout& Layout, const FIntPoint& C) { return C.Y * Layout.Width + C.X; }

	// Steps with these edges shut and these cells blocked. From may be blocked itself.
	TArray<int32> StepsWith(const FGloamLayout& Layout, const TArray<FIntPoint>& From, const TArray<FGloamSideGate>& Shut, const TArray<FIntPoint>& Blocked)
	{
		TArray<int32> Step;
		Step.Init(INDEX_NONE, Layout.Cells.Num());
		TArray<FIntPoint> Open = From;
		for (const FIntPoint& C : From) { Step[At(Layout, C)] = 0; }
		for (int32 Head = 0; Head < Open.Num(); ++Head)
		{
			const FIntPoint C = Open[Head];
			for (const FIntPoint& Way : Ways)
			{
				const FIntPoint Next = C + Way;
				if (!Layout.IsOpen(Next) || Step[At(Layout, Next)] != INDEX_NONE || Blocked.Contains(Next)) { continue; }
				if (Shut.ContainsByPredicate([&](const FGloamSideGate& Gate) { return (Gate.A == C && Gate.B == Next) || (Gate.A == Next && Gate.B == C); })) { continue; }
				Step[At(Layout, Next)] = Step[At(Layout, C)] + 1;
				Open.Add(Next);
			}
		}
		return Step;
	}

	// The longest stretch from one of these to the nearest other, going from the start to the prize.
	int32 LongestStretch(const FGloamSidePlan& Plan, EGloamSideMark What)
	{
		TArray<FIntPoint> Places = { Plan.Layout.Start };
		for (const FGloamSideMark& Mark : Plan.Marks) { if (Mark.What == What) { Places.Add(Mark.Cell); } }
		Places.Add(Plan.Layout.Exit);
		// The smallest longest step on a way from the first to the last: grow the reach until they hang together.
		for (int32 Reach = 1; Reach < 200; ++Reach)
		{
			TArray<int32> Got = { 0 };
			for (int32 Head = 0; Head < Got.Num(); ++Head)
			{
				const TArray<int32> Step = StepsWith(Plan.Layout, { Places[Got[Head]] }, {}, {});
				for (int32 Other = 1; Other < Places.Num(); ++Other)
				{
					const int32 Far = Step[At(Plan.Layout, Places[Other])];
					if (Far != INDEX_NONE && Far <= Reach && !Got.Contains(Other)) { Got.Add(Other); }
				}
			}
			if (Got.Contains(Places.Num() - 1)) { return Reach; }
		}
		return 200;
	}
}

// ---------------------------------------------------------------- The table

const TArray<FGloamSideRow>& GloamSidePlans::Rows()
{
	using namespace GloamSidePlansLocal;
	using EB = EGloamBiome;
	static const TArray<FGloamSideRow> Table =
	{
		{ EGloamSideKind::ColdCellar,    TEXT("ColdCellar"),    TEXT("The Cold Cellar"),    TEXT("The warmth goes out of you. Each fire gives it back once."),
			TEXT("Door"), 4, 1.0f, In(EB::FrostedPumps) | In(EB::GlassReef), 0.34f, 2.0f, 3.5f },
		{ EGloamSideKind::FerrymansCut,  TEXT("FerrymansCut"),  TEXT("The Ferryman's Cut"), TEXT("Stand on the half of the deck whose arm you want."),
			TEXT("Boat"), 6, 1.0f, In(EB::DrownedHalls) | In(EB::KelpGardens) | In(EB::Maw) | In(EB::Salt), 0.40f, 2.3f, 3.2f },
		{ EGloamSideKind::LampCell,      TEXT("LampCell"),      TEXT("The Lamp Cell"),      TEXT("In the light of the lamp they are weak. Outside it they are not."),
			TEXT("Door"), 4, 1.0f, In(EB::StarVault) | In(EB::DrownedHalls) | In(EB::Rootwell), 0.38f, 2.0f, 3.5f },
		{ EGloamSideKind::CountingHouse, TEXT("CountingHouse"), TEXT("The Counting House"), TEXT("Every chest doubles the guard. Walk out and all of it is yours."),
			TEXT("Door"), 4, 1.0f, In(EB::Town) | In(EB::InkArchive), 0.0f, 2.0f, 4.0f },
		{ EGloamSideKind::DrownedStair,  TEXT("DrownedStair"),  TEXT("The Drowned Stair"),  TEXT("One breath lasts a minute. The bells hold air."),
			TEXT("Well"), 6, 1.0f, In(EB::KelpGardens) | In(EB::GlassReef), 0.34f, 2.0f, 3.2f },
		{ EGloamSideKind::UpsideHall,    TEXT("UpsideHall"),    TEXT("The Upside Hall"),    TEXT("After five strokes of the bell, wall is way and way is wall."),
			TEXT("Door"), 8, 0.9f, In(EB::StarVault) | In(EB::Town), 0.36f, 2.0f, 4.0f },
		{ EGloamSideKind::OldFloor,      TEXT("OldFloor"),      TEXT("The Old Floor"),      TEXT("You have been here before. Somebody left a chest."),
			TEXT("Well"), 10, 1.0f, In(EB::KelpGardens) | In(EB::InkArchive) | In(EB::Rootwell), 0.42f, 2.0f, 4.0f },
		{ EGloamSideKind::BeastMarket,   TEXT("BeastMarket"),   TEXT("The Beast Market"),   TEXT("Open one cage and fight, or open two and watch."),
			TEXT("Door"), 5, 0.9f, In(EB::BoilerDeeps) | In(EB::KelpGardens) | In(EB::Maw) | In(EB::Rootwell), 0.0f, 2.0f, 3.0f },
		{ EGloamSideKind::QuietWard,     TEXT("QuietWard"),     TEXT("The Quiet Ward"),     TEXT("They are asleep. Every blow and every spell is heard."),
			TEXT("Door"), 5, 0.9f, In(EB::FrostedPumps) | In(EB::Maw), 0.0f, 2.0f, 3.5f },
		{ EGloamSideKind::Sluice,        TEXT("Sluice"),        TEXT("The Sluice"),         TEXT("Lift the prize and the water comes. Find a short way out first."),
			TEXT("Well"), 6, 1.0f, In(EB::BoilerDeeps) | In(EB::FrostedPumps) | In(EB::DrownedHalls), 0.40f, 2.2f, 3.5f },
		{ EGloamSideKind::GlassNave,     TEXT("GlassNave"),     TEXT("The Glass Nave"),     TEXT("A pane holds for one breath, under you and under them."),
			TEXT("Door"), 7, 0.9f, In(EB::GlassReef) | In(EB::StarVault) | In(EB::Salt), 0.32f, 2.0f, 3.2f },
		{ EGloamSideKind::StampingHall,  TEXT("StampingHall"),  TEXT("The Stamping Hall"),  TEXT("No blow of yours opens their armor. The presses do."),
			TEXT("Door"), 7, 0.9f, In(EB::BoilerDeeps) | In(EB::Town) | In(EB::InkArchive) | In(EB::Salt), 0.30f, 2.2f, 3.8f }
	};
	return Table;
}

const FGloamSideRow& GloamSidePlans::Row(EGloamSideKind Kind)
{
	for (const FGloamSideRow& One : Rows()) { if (One.Kind == Kind) { return One; } }
	return Rows()[0];
}

const FGloamSideRow* GloamSidePlans::FindRow(FName Id)
{
	return Rows().FindByPredicate([&Id](const FGloamSideRow& One) { return FName(One.Id) == Id; });
}

EGloamSideKind GloamSidePlans::Pick(int32 Seed, int32 Floor, EGloamBiome Biome, const TArray<FName>& Last, bool bHasPast)
{
	using namespace GloamSidePlansLocal;
	FRandomStream Rng = Dice(Seed, 0x51DEu);
	const float Throw = Rng.FRand();
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		float Sum = 0.f;
		auto WeightOf = [&](const FGloamSideRow& One)
		{
			// On the second pass only the last one of all is barred: a hero on floor 4 has few to choose from.
			const bool bLast = Pass == 0 ? Last.Contains(FName(One.Id)) : Last.Num() > 0 && Last.Last() == FName(One.Id);
			if (Floor < One.MinFloor || bLast || (One.Kind == EGloamSideKind::OldFloor && !bHasPast)) { return 0.f; }
			return One.Weight * ((One.Home & GloamAtlas::Mask(Biome)) != 0 ? 3.f : 1.f);
		};
		for (const FGloamSideRow& One : Rows()) { Sum += WeightOf(One); }
		if (Sum <= 0.f) { continue; }
		float Left = Throw * Sum;
		for (const FGloamSideRow& One : Rows())
		{
			const float Weight = WeightOf(One);
			if (Weight > 0.f && (Left -= Weight) < 0.f) { return One.Kind; }
		}
	}
	return EGloamSideKind::ColdCellar;
}

FGloamSidePlan GloamSidePlans::Make(EGloamSideKind Kind, int32 Seed, int32 Floor, EGloamBiome Biome, const FGloamFloorRecipe* Old)
{
	using namespace GloamSidePlansLocal;
	for (int32 Try = 0; Try < MostTries + 400; ++Try)
	{
		// The last resort is a list of numbers that is the same for everybody, so somebody has seen every one of those plans.
		FRandomStream Rng = Try < MostTries ? Dice(Seed, 0x5000u + static_cast<uint32>(Try)) : Dice(Try, 0x5EEDu);
		FGloamSidePlan Plan;
		Plan.Kind = Kind;
		Plan.Seed = Seed;
		Plan.Tries = Try + 1;
		if (Draw(Plan, Rng, Floor, Biome, Old) && Check(Plan).IsEmpty()) { return Plan; }
	}
	return FGloamSidePlan();
}

EGloamRarity GloamSidePlans::PrizeRarity(int32 Seed, int32 Floor, float Luck)
{
	using namespace GloamSidePlansLocal;
	FRandomStream Rng = Dice(Seed, 0x9121u);
	const float First = Rng.FRand();
	const float Second = Rng.FRand();
	if (Floor >= AbyssalFrom && First < AbyssalShare) { return EGloamRarity::Abyssal; }
	const float More = 1.f + FMath::Clamp(Luck, 0.f, 2.f) * 0.5f;
	if (Second < 0.10f * More) { return EGloamRarity::Storied; }
	if (Floor >= GloamConst::MoonlitFromFloor && Second < 0.36f * More) { return EGloamRarity::Moonlit; }
	return EGloamRarity::Gilded;
}

float GloamSidePlans::GuardOf(int32 Chest)
{
	// 6, 12, 24, 48 and 96 of a hundred: the fourth is a whole pack hunt, the fifth as much as all of the floor above.
	return 0.06f * static_cast<float>(1 << FMath::Clamp(Chest, 0, 4));
}

EGloamRarity GloamSidePlans::ChestOf(int32 Chest, int32 Floor)
{
	if (Chest >= 4) { return Floor >= GloamConst::MoonlitFromFloor ? EGloamRarity::Moonlit : EGloamRarity::Gilded; }
	return Chest >= 2 ? EGloamRarity::Gilded : EGloamRarity::Etched;
}

TArray<float> GloamSidePlans::WaterAt(const FGloamSidePlan& Plan, bool bBoltOpen)
{
	using namespace GloamSidePlansLocal;
	const TArray<int32> Step = StepsWith(Plan.Layout, { Plan.Layout.Exit }, bBoltOpen ? TArray<FGloamSideGate>() : Plan.Gates, {});
	TArray<float> When;
	When.Init(1.e9f, Step.Num());
	for (int32 Index = 0; Index < Step.Num(); ++Index)
	{
		if (Step[Index] != INDEX_NONE) { When[Index] = WaterDelay + Step[Index] * GloamConst::CellSize / WaterSpeed; }
	}
	return When;
}

int32 GloamSidePlans::LeastSwaps(const FGloamSidePlan& Plan)
{
	using namespace GloamSidePlansLocal;
	TArray<FIntPoint> Reached = { Plan.Layout.Start };
	for (int32 Swaps = 0; Swaps < 10; ++Swaps)
	{
		TArray<FGloamSideGate> Shut;
		for (const FGloamSideGate& Gate : Plan.Gates) { if (Gate.Phase == Swaps % 2) { Shut.Add(Gate); } }
		const TArray<int32> Step = StepsWith(Plan.Layout, Reached, Shut, {});
		if (Step[At(Plan.Layout, Plan.Layout.Exit)] != INDEX_NONE) { return Swaps; }
		Reached.Reset();
		for (int32 Index = 0; Index < Step.Num(); ++Index)
		{
			if (Step[Index] != INDEX_NONE) { Reached.Add(FIntPoint(Index % Plan.Layout.Width, Index / Plan.Layout.Width)); }
		}
	}
	return INDEX_NONE;
}

bool GloamSidePlans::IsSolid(EGloamSideMark What)
{
	switch (What)
	{
	case EGloamSideMark::Foe:
	case EGloamSideMark::Press:
	case EGloamSideMark::Board:
	case EGloamSideMark::AirBell:           // one stands under it
	case EGloamSideMark::Purse:
	case EGloamSideMark::Lamp:
		return false;
	default:
		return true;
	}
}

FString GloamSidePlans::Check(const FGloamSidePlan& Plan)
{
	using namespace GloamSidePlansLocal;
	const FGloamLayout& Layout = Plan.Layout;
	if (!Plan.IsValid()) { return TEXT("no plan"); }
	if (Layout.Width < 3 || Layout.Height < 3 || Layout.Width > GloamConst::MaxGrid || Layout.Height > GloamConst::MaxGrid) { return TEXT("size out of range"); }
	if (Layout.Rooms.Num() < LeastRooms || Layout.Rooms.Num() > MostRooms) { return TEXT("room count out of range"); }
	if (!Layout.IsOpen(Layout.Start) || !Layout.IsOpen(Layout.Exit) || Layout.Start == Layout.Exit) { return TEXT("bad start or prize"); }
	if (Layout.StartRoom < 0 || !Layout.Rooms[Layout.StartRoom].Cells.Contains(Layout.Start)) { return TEXT("the start is in no room"); }

	// Whatever stands in the way leaves a way round, as FGloamFlowGrid sees it: a cell with a thing in it is walked around.
	TArray<FIntPoint> Solid;
	for (const FGloamSideMark& Mark : Plan.Marks)
	{
		if (!Layout.IsOpen(Mark.Cell)) { return TEXT("a thing stands in rock"); }
		if (!IsSolid(Mark.What)) { continue; }
		if (Solid.Contains(Mark.Cell) || Mark.Cell == Layout.Start) { return TEXT("two things in one cell"); }
		Solid.Add(Mark.Cell);
	}
	const TArray<int32> Open = StepsWith(Layout, { Layout.Start }, {}, Solid);
	int32 Longest = 0;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		if (!Layout.IsOpen(C)) { continue; }
		if (C.X == 0 || C.Y == 0 || C.X == Layout.Width - 1 || C.Y == Layout.Height - 1) { return TEXT("open cell on the rim"); }
		if (Open[Index] == INDEX_NONE && !Solid.Contains(C)) { return TEXT("a cell cannot be reached past the things"); }
		Longest = FMath::Max(Longest, Open[Index]);
	}
	const TArray<int32> Free = StepsWith(Layout, { Layout.Start }, {}, {});
	const int32 ToPrize = Free[At(Layout, Layout.Exit)];
	const int32 Least = Plan.Kind == EGloamSideKind::CountingHouse ? 5 : Plan.Kind == EGloamSideKind::BeastMarket ? 8 : 12;
	if (ToPrize < Least) { return TEXT("the prize is too near"); }
	if (ToPrize > 60) { return TEXT("the prize is too far"); }

	switch (Plan.Kind)
	{
	case EGloamSideKind::ColdCellar:
		if (Plan.CountOf(EGloamSideMark::Fire) < 3) { return TEXT("too few fires"); }
		if (LongestStretch(Plan, EGloamSideMark::Fire) > FireApart) { return TEXT("the fires are too far apart"); }
		break;
	case EGloamSideKind::DrownedStair:
		if (LongestStretch(Plan, EGloamSideMark::AirBell) > BellApart) { return TEXT("the bells are too far apart"); }
		if (const FGloamSideMark* Chest = Plan.Find(EGloamSideMark::Chest))
		{
			// There and back from the nearest bell in half a breath.
			const TArray<int32> Step = StepsWith(Layout, { Chest->Cell }, {}, {});
			int32 Near = 999;
			for (const FGloamSideMark& Mark : Plan.Marks) { if (Mark.What == EGloamSideMark::AirBell) { Near = FMath::Min(Near, Step[At(Layout, Mark.Cell)]); } }
			if (Near * 2 * GloamConst::CellSize / 450.f > BreathSeconds * 0.5f) { return TEXT("the chest is too deep for one breath"); }
		}
		break;
	case EGloamSideKind::LampCell:
		if (!Plan.Find(EGloamSideMark::Lamp) || Plan.CountOf(EGloamSideMark::Hook) != 2) { return TEXT("no lamp or no hooks"); }
		break;
	case EGloamSideKind::CountingHouse:
		if (Plan.CountOf(EGloamSideMark::Chest) != 5 || Plan.CountOf(EGloamSideMark::Foe) != 4) { return TEXT("not five chests"); }
		break;
	case EGloamSideKind::UpsideHall:
	{
		const int32 Swaps = LeastSwaps(Plan);
		if (Swaps < 2 || Swaps > 4) { return TEXT("too few or too many changes"); }
		for (const FGloamRoom& Room : Layout.Rooms)
		{
			bool bOpen[2] = { false, false };
			for (const FGloamSideGate& Gate : Plan.Gates)
			{
				// Its own side of a way, or the far side of the one cell between.
				const FIntPoint Beyond = Gate.B + (Gate.B - Gate.A);
				if (Room.Cells.Contains(Gate.A) || Room.Cells.Contains(Beyond)) { bOpen[1 - Gate.Phase] = true; }
			}
			if (!bOpen[0] || !bOpen[1]) { return TEXT("a room is shut on all sides"); }
		}
		break;
	}
	case EGloamSideKind::BeastMarket:
		if (Plan.CountOf(EGloamSideMark::Cage) != 3 || Plan.Gates.Num() == 0) { return TEXT("no three cages, or no gate"); }
		if (StepsWith(Layout, { Layout.Start }, Plan.Gates, {})[At(Layout, Layout.Exit)] != INDEX_NONE) { return TEXT("one can walk past the gate"); }
		break;
	case EGloamSideKind::QuietWard:
		if (Plan.CountOf(EGloamSideMark::Sleeper) < 10 || Plan.CountOf(EGloamSideMark::Sleeper) > 18) { return TEXT("too few or too many beds"); }
		break;
	case EGloamSideKind::Sluice:
	{
		const FGloamSideMark* Bolt = Plan.Find(EGloamSideMark::BoltLever);
		if (!Bolt || Plan.Gates.Num() == 0) { return TEXT("no short way"); }
		const int32 Round = StepsWith(Layout, { Layout.Exit }, Plan.Gates, {})[At(Layout, Layout.Start)];
		if (Round == INDEX_NONE || Round < ToPrize + 8) { return TEXT("the short way saves too little"); }
		if (Round < 26) { return TEXT("the long way is no danger"); }
		// Straight home, both ways, the water never gets the hero: three seconds to turn round, then at 500 with a fifth lost to turns.
		for (const bool bOpen : { false, true })
		{
			const TArray<float> Water = WaterAt(Plan, bOpen);
			const TArray<int32> Steps = StepsWith(Layout, { Layout.Exit }, bOpen ? TArray<FGloamSideGate>() : Plan.Gates, {});
			const int32 Home = Steps[At(Layout, Layout.Start)];
			if (Water[At(Layout, Layout.Start)] < 3.f + Home * GloamConst::CellSize / 400.f) { return TEXT("the water is too fast"); }
		}
		break;
	}
	case EGloamSideKind::GlassNave:
		if (Plan.Panes.Num() < 40) { return TEXT("too little glass"); }
		for (const FIntPoint& C : { Layout.Start, Layout.Exit }) { if (Plan.Panes.Contains(C)) { return TEXT("start or prize on glass"); } }
		break;
	case EGloamSideKind::StampingHall:
		if (Plan.CountOf(EGloamSideMark::Press) < 6 || Plan.CountOf(EGloamSideMark::PressLever) < 4) { return TEXT("too few presses"); }
		for (const FGloamSideMark& A : Plan.Marks)
		{
			for (const FGloamSideMark& B : Plan.Marks)
			{
				if (&A == &B || A.What != EGloamSideMark::Press || B.What != EGloamSideMark::Press) { continue; }
				const FIntPoint Off = A.Cell - B.Cell;
				// Between two of them a body fits: they never close a way together.
				if ((Off.X * Off.X + Off.Y * Off.Y) * FMath::Square(GloamConst::CellSize) < FMath::Square(2.f * PressRadius + 160.f)) { return TEXT("two presses are too close"); }
			}
		}
		break;
	case EGloamSideKind::FerrymansCut:
		if (Plan.Deck.Num() != 36 || Plan.Arms.Num() != 6 || Plan.Gates.Num() != 2 || !Plan.Find(EGloamSideMark::Wheel)) { return TEXT("the barge is not whole"); }
		if (StepsWith(Layout, { Layout.Start }, { Plan.Gates[1] }, {})[At(Layout, Layout.Exit)] != INDEX_NONE) { return TEXT("one can walk past the ride"); }
		break;
	default:
		break;
	}
	return FString();
}

const TCHAR* GloamSidePlans::MarkName(EGloamSideMark What)
{
	static const TCHAR* Names[] = { TEXT("Foe"), TEXT("Prize"), TEXT("Fire"), TEXT("Lamp"), TEXT("Hook"), TEXT("Chest"), TEXT("AirBell"), TEXT("Cage"), TEXT("PairLever"),
		TEXT("Sleeper"), TEXT("Purse"), TEXT("BoltLever"), TEXT("Press"), TEXT("PressLever"), TEXT("Wheel"), TEXT("Board") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamSideMark::Count), "A name for every mark");
	return Names[static_cast<int32>(What)];
}

const TCHAR* GloamSidePlans::ArmName(EGloamCutArm Arm)
{
	static const TCHAR* Names[] = { TEXT("Calm"), TEXT("Boarders"), TEXT("Beams"), TEXT("Cargo"), TEXT("Brute") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamCutArm::Count), "A name for every arm");
	return Names[static_cast<int32>(Arm)];
}

// ---------------------------------------------------------------- What a hero keeps

void FGloamSideSave::Repair()
{
	LastKinds.RemoveAll([](const FName& Id) { return Id.IsNone(); });
	while (LastKinds.Num() > MostKinds) { LastKinds.RemoveAt(0); }
	Past.RemoveAll([](const FGloamFloorRecipe& One) { return !One.IsValid() || One.Style < 0 || One.Biome < 0; });
	if (Past.Num() > MostPast) { Past.RemoveAt(0, Past.Num() - MostPast); }
	Done.RemoveAll([](const FName& Id) { return Id.IsNone(); });
	RestVisit = FMath::Max(0, RestVisit);
	SideVisit = FMath::Max(0, SideVisit);
}

void FGloamSideSave::NoteKind(FName Id)
{
	LastKinds.Remove(Id);
	LastKinds.Add(Id);
	Repair();
}

void FGloamSideSave::NoteFloor(const FGloamFloorRecipe& Recipe)
{
	if (!Recipe.IsValid()) { return; }
	// The same floor made once more after a fall takes the place of the one before.
	Past.RemoveAll([&Recipe](const FGloamFloorRecipe& One) { return One.Floor == Recipe.Floor && One.Seed == Recipe.Seed; });
	Past.Add(Recipe);
	Repair();
}
