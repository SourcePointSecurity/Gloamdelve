#include "GloamLayoutShapes5.h"
#include "Rules/GloamAtlas.h"

#include "GloamLayoutShapes4.h"
#include "GloamLevels.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamShapes5"

namespace GloamShapes5Local
{
	TAutoConsoleVariable<int32> SwitchFive(TEXT("Gloam.Trial.Shapes5"), 1,
		TEXT("0: floors as in round four. 1: all thirteen shapes, and two in one floor on 3 of 10 floors from floor 6. 2 to 14: every plain floor has one shape, in this order: ")
		TEXT("Rings Galleries SiltCaves Causeways Hive LongCut Quarter Streets River Spiral TwinHalls Islands GreatRoom"));
	TAutoConsoleVariable<int32> SwitchSecond(TEXT("Gloam.Trial.Shapes5Second"), 0,
		TEXT("Only while Gloam.Trial.Shapes5 names a shape. 2 to 14: the shape of the other half, in the same order. 0: none"));
	TAutoConsoleVariable<int32> SwitchOutlines(TEXT("Gloam.Trial.Outlines"), 1,
		TEXT("0: rooms of old shapes stay as they were carved. 1: they get bays and cut corners where they share a floor. 2: always"));

	constexpr int32 Side5 = GloamLayouts::MaxSide;
	constexpr int32 Middle5 = Side5 / 2;
	constexpr int32 Area5 = Side5 * Side5;
	const FIntPoint Ways5[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	bool bForced5 = false;                  // set by FForce only
	FGloamFaces Forced5;

	bool Holds(const FIntPoint& C) { return C.X >= 1 && C.Y >= 1 && C.X < Side5 - 1 && C.Y < Side5 - 1; }
	int32 At5(const FIntPoint& C) { return C.Y * Side5 + C.X; }
	FIntPoint Cell5(int32 Index) { return FIntPoint(Index % Side5, Index / Side5); }

	// A sheet to carve on. Recipes write in turned coordinates; the repairs below read it as it lies.
	struct FSheet5
	{
		TArray<EGloamCell> Cells;
		TArray<FGloamRoom> Rooms;
		FGloamShapeNotes Notes;
		bool bAcross = false;               // swaps X and Y, so one recipe gives two directions

		FSheet5() { Cells.Init(EGloamCell::Void, Area5); }

		FIntPoint Turned(const FIntPoint& C) const { return bAcross ? FIntPoint(C.Y, C.X) : C; }
		EGloamCell Get(const FIntPoint& Local) const
		{
			const FIntPoint C = Turned(Local);
			return Holds(C) ? Cells[At5(C)] : EGloamCell::Void;
		}
		void Put(const FIntPoint& Local, EGloamCell Value)
		{
			const FIntPoint C = Turned(Local);
			if (Holds(C)) { Cells[At5(C)] = Value; }
		}
		bool IsVoid(const FIntPoint& Local) const { return Get(Local) == EGloamCell::Void; }
		bool IsOpen(const FIntPoint& Local) const
		{
			const EGloamCell Kind = Get(Local);
			return Kind == EGloamCell::Room || Kind == EGloamCell::Passage;
		}
		// Only where nothing is carved yet.
		void Pave(const FIntPoint& Local) { if (IsVoid(Local)) { Put(Local, EGloamCell::Passage); } }

		// The box and one cell around it are untouched rock, inside the sheet.
		bool IsRock(const FIntPoint& Low, const FIntPoint& High) const
		{
			if (!Holds(Turned(Low)) || !Holds(Turned(High))) { return false; }
			for (int32 Y = Low.Y - 1; Y <= High.Y + 1; ++Y)
			{
				for (int32 X = Low.X - 1; X <= High.X + 1; ++X) { if (!IsVoid(FIntPoint(X, Y))) { return false; } }
			}
			return true;
		}

		// Cells that belong to a room already are left to it.
		void AddRoom(const TArray<FIntPoint>& Wanted, const FIntPoint& Centre)
		{
			FGloamRoom Made;
			Made.Centre = Turned(Centre);
			for (const FIntPoint& Local : Wanted)
			{
				const FIntPoint C = Turned(Local);
				if (!Holds(C) || Cells[At5(C)] == EGloamCell::Room) { continue; }
				Cells[At5(C)] = EGloamCell::Room;
				Made.Cells.Add(C);
			}
			if (Made.Cells.Num() > 0) { Rooms.Add(MoveTemp(Made)); }
		}
	};

	TArray<FIntPoint> Block5(const FIntPoint& Low, const FIntPoint& High)
	{
		TArray<FIntPoint> Out;
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			for (int32 X = Low.X; X <= High.X; ++X) { Out.Add(FIntPoint(X, Y)); }
		}
		return Out;
	}

	template <typename TItem>
	void Mix5(TArray<TItem>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandRange(0, Index)); }
	}

	// Seven outlines in one box. The nine cells around the middle always stay, and every outline hangs together.
	TArray<FIntPoint> Outline(FRandomStream& Rng, const FIntPoint& Low, const FIntPoint& High, const FIntPoint& Middle)
	{
		const int32 Kind = Rng.RandRange(0, 7);
		const int32 Turn = Rng.RandRange(0, 3);
		const FIntPoint Size = High - Low + FIntPoint(1, 1);
		TArray<FIntPoint> Out;
		for (const FIntPoint& C : Block5(Low, High))
		{
			const int32 FromX = FMath::Min(C.X - Low.X, High.X - C.X);
			const int32 FromY = FMath::Min(C.Y - Low.Y, High.Y - C.Y);
			// From -1 to 1 across the box, measured at the middle of the cell.
			const double NX = (2.0 * (C.X - Low.X) + 1.0) / Size.X - 1.0;
			const double NY = (2.0 * (C.Y - Low.Y) + 1.0) / Size.Y - 1.0;
			bool bIn = true;
			switch (Kind)
			{
			case 0:  break;                                                                     // plain
			case 1:  bIn = FromX + FromY >= 1; break;                                           // the four corner cells gone
			case 2:  bIn = FromX + FromY >= 1 + FMath::Min(Size.X, Size.Y) / 5; break;          // cut deeper
			case 3:  bIn = NX * NX + NY * NY <= 1.12; break;                                    // round
			case 4:                                                                             // one round end
			{
				const double Along = Turn == 0 ? NX : (Turn == 1 ? NY : (Turn == 2 ? -NX : -NY));
				const double Aside = Turn % 2 == 0 ? NY : NX;
				bIn = Along <= 0.0 || Along * Along + Aside * Aside <= 1.12;
				break;
			}
			case 5:                                                                             // bays in the middle of two sides
				bIn = Turn % 2 == 0 ? (FromX > 0 || Size.X < 5 || FMath::Abs(NY) < 0.45) : (FromY > 0 || Size.Y < 5 || FMath::Abs(NX) < 0.45);
				break;
			case 6:                                                                             // one corner missing
				bIn = !((Turn % 2 == 0 ? C.X > Middle.X + 1 : C.X < Middle.X - 1) && (Turn < 2 ? C.Y > Middle.Y + 1 : C.Y < Middle.Y - 1));
				break;
			default:                                                                            // a waist
				bIn = Turn % 2 == 0 ? (FromX > 0 || Size.X < 6 || FMath::Abs(NY) > 0.4) : (FromY > 0 || Size.Y < 6 || FMath::Abs(NX) > 0.4);
				break;
			}
			if (bIn || (FMath::Abs(C.X - Middle.X) <= 1 && FMath::Abs(C.Y - Middle.Y) <= 1)) { Out.Add(C); }
		}
		return Out;
	}

	// ------------------------------------------------------------ Repairs. All of these read the sheet as it lies.

	bool IsOpenAt(const TArray<EGloamCell>& Cells, const FIntPoint& C)
	{
		return Holds(C) && (Cells[At5(C)] == EGloamCell::Room || Cells[At5(C)] == EGloamCell::Passage);
	}

	bool IsRoomy(const TArray<EGloamCell>& Cells, const FIntPoint& C)
	{
		for (int32 Index = 0; Index < 9; ++Index) { if (!IsOpenAt(Cells, C + FIntPoint(Index % 3 - 1, Index / 3 - 1))) { return false; } }
		return true;
	}

	// Which part of the floor each open cell belongs to. Returns the number of parts.
	int32 Label(const TArray<EGloamCell>& Cells, TArray<int32>& Part, TArray<int32>& Sizes)
	{
		Part.Init(INDEX_NONE, Area5);
		Sizes.Reset();
		TArray<int32> Queue;
		Queue.Reserve(2048);
		for (int32 From = 0; From < Area5; ++From)
		{
			if (Part[From] != INDEX_NONE || !IsOpenAt(Cells, Cell5(From))) { continue; }
			const int32 Id = Sizes.Num();
			Queue.Reset();
			Queue.Add(From);
			Part[From] = Id;
			for (int32 Next = 0; Next < Queue.Num(); ++Next)
			{
				for (const FIntPoint& Way : Ways5)
				{
					const FIntPoint There = Cell5(Queue[Next]) + Way;
					if (IsOpenAt(Cells, There) && Part[At5(There)] == INDEX_NONE) { Part[At5(There)] = Id; Queue.Add(At5(There)); }
				}
			}
			Sizes.Add(Queue.Num());
		}
		return Sizes.Num();
	}

	bool IsWhole5(const TArray<EGloamCell>& Cells)
	{
		TArray<int32> Part;
		TArray<int32> Sizes;
		return Label(Cells, Part, Sizes) == 1;
	}

	enum class EDig : uint8 { No, Free, From, To };

	// The shortest way over Free cells that joins a From cell to a To cell, without those two. It turns as seldom as it can.
	// False when there is none of at most Most cells.
	bool FindDig(const TArray<EDig>& Ground, int32 Most, TArray<FIntPoint>& OutDig)
	{
		OutDig.Reset();
		TArray<int32> Steps;
		Steps.Init(INDEX_NONE, Area5);
		TArray<int32> Queue;
		Queue.Reserve(2048);
		for (int32 Index = 0; Index < Area5; ++Index) { if (Ground[Index] == EDig::From) { Steps[Index] = 0; Queue.Add(Index); } }
		int32 Goal = INDEX_NONE;
		for (int32 Next = 0; Next < Queue.Num() && Goal == INDEX_NONE; ++Next)
		{
			const int32 Here = Queue[Next];
			if (Steps[Here] > Most) { return false; }
			for (const FIntPoint& Way : Ways5)
			{
				const FIntPoint There = Cell5(Here) + Way;
				if (!Holds(There) || Steps[At5(There)] != INDEX_NONE) { continue; }
				if (Ground[At5(There)] == EDig::To && Steps[Here] > 0) { Steps[At5(There)] = Steps[Here] + 1; Goal = At5(There); break; }
				if (Ground[At5(There)] == EDig::Free) { Steps[At5(There)] = Steps[Here] + 1; Queue.Add(At5(There)); }
			}
		}
		if (Goal == INDEX_NONE) { return false; }
		int32 Last = INDEX_NONE;
		for (int32 Here = Goal; Steps[Here] > 1;)
		{
			int32 Pick = INDEX_NONE;
			for (int32 Turn = 0; Turn < 4 && Pick == INDEX_NONE; ++Turn)
			{
				const int32 Way = Last == INDEX_NONE ? Turn : (Last + Turn) % 4;        // straight on first
				const FIntPoint Back = Cell5(Here) - Ways5[Way];
				if (!Holds(Back) || Steps[At5(Back)] != Steps[Here] - 1 || Ground[At5(Back)] != EDig::Free) { continue; }
				Pick = At5(Back);
				Last = Way;
			}
			if (Pick == INDEX_NONE) { return false; }
			OutDig.Add(Cell5(Pick));
			Here = Pick;
		}
		return OutDig.Num() > 0;
	}

	// Rooms lose the cells that are gone, get a new middle when they need one, and are given up when too little is left.
	void Settle(TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms)
	{
		for (int32 Index = Rooms.Num() - 1; Index >= 0; --Index)
		{
			FGloamRoom& Room = Rooms[Index];
			const int32 Before = Room.Cells.Num();
			Room.Cells.RemoveAll([&Cells](const FIntPoint& C) { return !Holds(C) || Cells[At5(C)] != EGloamCell::Room; });
			if (Room.Cells.Num() == Before && IsOpenAt(Cells, Room.Centre)) { continue; }
			const bool bKeep = Room.Cells.Num() >= 4 && Room.Cells.Num() * 10 >= FMath::Min(Before, 40) * 4;
			if (!bKeep)
			{
				for (const FIntPoint& C : Room.Cells) { Cells[At5(C)] = EGloamCell::Passage; }
				Rooms.RemoveAt(Index);
				continue;
			}
			FIntPoint Sum(0, 0);
			for (const FIntPoint& C : Room.Cells) { Sum += C; }
			const FIntPoint Heart(Sum.X / Room.Cells.Num(), Sum.Y / Room.Cells.Num());
			int32 Best = MAX_int32;
			for (const FIntPoint& C : Room.Cells)
			{
				const int32 Far = (C - Heart).SizeSquared() + (IsRoomy(Cells, C) ? 0 : 10000);
				if (Far < Best) { Best = Far; Room.Centre = C; }
			}
		}
	}

	// Takes blind ends of passages away, one or two cells wide.
	void Prune(TArray<EGloamCell>& Cells)
	{
		auto IsLane = [&Cells](const FIntPoint& C) { return Holds(C) && Cells[At5(C)] == EGloamCell::Passage; };
		TArray<FIntPoint> Look;
		for (int32 Index = 0; Index < Area5; ++Index) { if (Cells[Index] == EGloamCell::Passage) { Look.Add(Cell5(Index)); } }
		for (int32 Next = 0; Next < Look.Num() && Next < Area5 * 4; ++Next)
		{
			const FIntPoint C = Look[Next];
			if (!IsLane(C)) { continue; }
			FIntPoint Open[4];
			int32 Count = 0;
			for (const FIntPoint& Way : Ways5) { if (IsOpenAt(Cells, C + Way)) { Open[Count++] = C + Way; } }
			if (Count <= 1)
			{
				Cells[At5(C)] = EGloamCell::Void;
				if (Count == 1) { Look.Add(Open[0]); }
				continue;
			}
			if (Count != 2) { continue; }
			// The end of a lane two cells wide: a pair that is open on one long side only.
			for (int32 Which = 0; Which < 2; ++Which)
			{
				const FIntPoint Twin = Open[Which];
				const FIntPoint On = Open[1 - Which] - C;
				if (!IsLane(Twin) || On == C - Twin || !IsLane(C + On) || !IsLane(Twin + On)) { continue; }
				int32 Around = 0;
				for (const FIntPoint& Way : Ways5) { Around += IsOpenAt(Cells, Twin + Way) ? 1 : 0; }
				if (Around != 2) { continue; }
				Cells[At5(C)] = EGloamCell::Void;
				Cells[At5(Twin)] = EGloamCell::Void;
				Look.Add(C + On);
				Look.Add(Twin + On);
				break;
			}
		}
	}

	// Joins every part to the largest one: over rock if there is a way of at most 24 cells, else over a chasm, else the part is given up.
	// May says which cells may be dug; it is null when all may.
	void MakeWhole(TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms, const TArray<bool>* May)
	{
		TArray<int32> Part;
		TArray<int32> Sizes;
		TArray<EDig> Ground;
		TArray<FIntPoint> Dig;
		for (int32 Go = 0; Go < 60 && Label(Cells, Part, Sizes) > 1; ++Go)
		{
			int32 Main = 0;
			for (int32 Id = 1; Id < Sizes.Num(); ++Id) { if (Sizes[Id] > Sizes[Main]) { Main = Id; } }
			const int32 Loose = Main == 0 ? 1 : 0;
			bool bWorth = false;
			for (int32 Index = 0; Index < Area5 && !bWorth; ++Index) { bWorth = Part[Index] == Loose && Cells[Index] == EGloamCell::Room; }
			bWorth &= Sizes[Loose] >= 5;
			bool bDone = false;
			for (int32 Hard = 0; Hard < 2 && bWorth && !bDone; ++Hard)
			{
				Ground.Init(EDig::No, Area5);
				for (int32 Index = 0; Index < Area5; ++Index)
				{
					if (Part[Index] == Loose) { Ground[Index] = EDig::From; }
					else if (Part[Index] != INDEX_NONE) { Ground[Index] = EDig::To; }
					else if ((!May || (*May)[Index]) && (Cells[Index] == EGloamCell::Void || Hard == 1)) { Ground[Index] = EDig::Free; }
				}
				if (FindDig(Ground, 24, Dig)) { bDone = true; }
			}
			if (bDone) { for (const FIntPoint& C : Dig) { Cells[At5(C)] = EGloamCell::Passage; } }
			else { for (int32 Index = 0; Index < Area5; ++Index) { if (Part[Index] == Loose) { Cells[Index] = EGloamCell::Void; } } }
		}
		Settle(Cells, Rooms);
	}

	int32 WalkBetween(const TArray<EGloamCell>& Cells, const FIntPoint& From, const FIntPoint& To)
	{
		TArray<int32> Steps;
		Steps.Init(INDEX_NONE, Area5);
		TArray<int32> Queue;
		Queue.Reserve(2048);
		Queue.Add(At5(From));
		Steps[At5(From)] = 0;
		for (int32 Next = 0; Next < Queue.Num(); ++Next)
		{
			if (Queue[Next] == At5(To)) { return Steps[Queue[Next]]; }
			for (const FIntPoint& Way : Ways5)
			{
				const FIntPoint There = Cell5(Queue[Next]) + Way;
				if (IsOpenAt(Cells, There) && Steps[At5(There)] == INDEX_NONE) { Steps[At5(There)] = Steps[Queue[Next]] + 1; Queue.Add(At5(There)); }
			}
		}
		return MAX_int32;
	}

	int32 Loops5(const TArray<EGloamCell>& Cells)
	{
		// Holes of one connected area of squares, as in GloamLayouts::CountLoops.
		int32 Sum = 0;
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			const FIntPoint C = Cell5(Index);
			if (!IsOpenAt(Cells, C)) { continue; }
			const bool bEast = IsOpenAt(Cells, C + FIntPoint(1, 0));
			const bool bSouth = IsOpenAt(Cells, C + FIntPoint(0, 1));
			Sum += 1 - (bEast ? 1 : 0) - (bSouth ? 1 : 0) + (bEast && bSouth && IsOpenAt(Cells, C + FIntPoint(1, 1)) ? 1 : 0);
		}
		return 1 - Sum;
	}

	// Short holes through walls between places that are far apart on foot.
	void Knot(TArray<EGloamCell>& Cells, FRandomStream& Rng, int32 Wanted, int32 LeastWalk)
	{
		struct FHole { FIntPoint From; FIntPoint Way; int32 Long; };
		TArray<FHole> Holes;
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			const FIntPoint C = Cell5(Index);
			if (!IsOpenAt(Cells, C)) { continue; }
			for (int32 Which = 0; Which < 2; ++Which)
			{
				const FIntPoint Way = Ways5[Which];
				const FIntPoint Across(Way.Y, Way.X);
				int32 Long = 0;
				auto IsShut = [&Cells](const FIntPoint& Place) { return Holds(Place) && Cells[At5(Place)] == EGloamCell::Void; };
				while (Long < 5 && IsShut(C + Way * (Long + 1)) && IsShut(C + Way * (Long + 1) + Across) && IsShut(C + Way * (Long + 1) - Across)) { ++Long; }
				if (Long > 0 && Long < 5 && IsOpenAt(Cells, C + Way * (Long + 1))) { Holes.Add({ C, Way, Long }); }
			}
		}
		Mix5(Holes, Rng);
		int32 Done = 0;
		for (int32 Index = 0; Index < Holes.Num() && Index < 40 && Done < Wanted; ++Index)
		{
			const FHole& Hole = Holes[Index];
			if (Cells[At5(Hole.From + Hole.Way)] != EGloamCell::Void || WalkBetween(Cells, Hole.From, Hole.From + Hole.Way * (Hole.Long + 1)) < LeastWalk) { continue; }
			for (int32 Step = 1; Step <= Hole.Long; ++Step) { Cells[At5(Hole.From + Hole.Way * Step)] = EGloamCell::Passage; }
			++Done;
		}
	}

	// ------------------------------------------------------------ Rooms behind doors

	// Adds rooms to what is carved until there are enough. Each hangs on one passage of 1 to 4 cells, straight or with a bend.
	void Grow(FSheet5& Out, FRandomStream& Rng, int32 Target, TFunctionRef<bool(const FIntPoint&)> May)
	{
		TArray<FIntPoint> Doors;            // turned coordinates
		auto Gather = [&Out, &Doors, &May]()
		{
			Doors.Reset();
			for (int32 Index = 0; Index < Area5; ++Index)
			{
				const FIntPoint C = Cell5(Index);
				if (!Out.IsOpen(C) || !May(C)) { continue; }
				if (Out.IsVoid(C + Ways5[0]) || Out.IsVoid(C + Ways5[1]) || Out.IsVoid(C + Ways5[2]) || Out.IsVoid(C + Ways5[3])) { Doors.Add(C); }
			}
		};
		Gather();
		for (int32 Go = 0; Go < 1500 && Out.Rooms.Num() < Target && Doors.Num() > 0; ++Go)
		{
			const FIntPoint Door = Doors[Rng.RandRange(0, Doors.Num() - 1)];
			const FIntPoint Way = Ways5[Rng.RandRange(0, 3)];
			const FIntPoint Across(Way.Y, Way.X);
			const float Size = Rng.FRand();
			int32 Broad = Size < 0.60f ? Rng.RandRange(3, 5) : Rng.RandRange(5, 8);
			int32 Deep = Size < 0.60f ? Rng.RandRange(3, 5) : Rng.RandRange(4, 7);
			if (Size < 0.09f) { Broad = Deep = 2; }
			else if (Go > 700) { Broad = Deep = 3; }                // it has become tight
			const int32 First = Rng.RandRange(1, 2);
			const int32 Aside = Rng.FRand() < 0.35f ? Rng.RandRange(1, 2) * (Rng.FRand() < 0.5f ? -1 : 1) : 0;

			TArray<FIntPoint, TInlineAllocator<8>> Tunnel;
			FIntPoint Head = Door;
			for (int32 Step = 0; Step < First; ++Step) { Head += Way; Tunnel.Add(Head); }
			for (int32 Step = 0; Step < FMath::Abs(Aside); ++Step) { Head += Across * (Aside > 0 ? 1 : -1); Tunnel.Add(Head); }
			if (Aside != 0) { Head += Way; Tunnel.Add(Head); }
			bool bFree = true;
			for (int32 Step = 0; Step < Tunnel.Num() && bFree; ++Step)
			{
				bFree = Out.IsVoid(Tunnel[Step]) && Holds(Out.Turned(Tunnel[Step]));
				// It touches nothing but the cell it starts from.
				for (const FIntPoint& Near : Ways5) { bFree &= Out.IsVoid(Tunnel[Step] + Near) || (Step == 0 && Tunnel[Step] + Near == Door); }
			}
			if (!bFree) { continue; }

			const int32 Shift = Rng.RandRange(0, Broad - 1);
			const FIntPoint A = Head + Way - Across * Shift;
			const FIntPoint B = A + Way * (Deep - 1) + Across * (Broad - 1);
			const FIntPoint Low(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y));
			const FIntPoint High(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
			if (!Out.IsRock(Low, High)) { continue; }
			const bool bCloset = Broad == 2;
			const FIntPoint Middle = bCloset ? Low : FIntPoint((Low.X + High.X) / 2, (Low.Y + High.Y) / 2);
			Out.AddRoom(bCloset ? Block5(Low, High) : Outline(Rng, Low, High, Middle), Middle);
			for (const FIntPoint& C : Tunnel) { Out.Pave(C); }
			// A cut outline may have lost the cells at the door.
			for (int32 Step = 1; Step <= Deep && Out.IsVoid(Head + Way * Step); ++Step) { Out.Pave(Head + Way * Step); }
			Gather();
		}
	}

	// ------------------------------------------------------------ Streets

	void DrawStreets(FSheet5& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const int32 Long = FMath::Clamp(23 + Target * 7 / 5, 35, Side5 - 6);
		const int32 First = (Side5 - Long) / 2;
		const int32 Crossings = FMath::Clamp(1 + Target / 8, 2, 4);
		const int32 Broad = Target < 14 ? 3 : 4;                    // the street itself

		// Blocks between the cross streets, none shorter than seven cells.
		TArray<int32> Wide;
		Wide.Init(7, Crossings + 1);
		for (int32 Spare = Long - 2 * Crossings - 7 * (Crossings + 1); Spare > 0; --Spare) { ++Wide[Rng.RandRange(0, Crossings)]; }
		TArray<int32> Cross;                // first of the two columns of each cross street
		for (int32 Index = 0, X = First; Index < Crossings; ++Index) { X += Wide[Index]; Cross.Add(X); X += 2; }

		// The street steps aside at the market square, so nobody looks down all of it.
		const int32 Market = Crossings == 2 ? Rng.RandRange(0, 1) : Rng.RandRange(1, Crossings - 2);
		const int32 Step = Rng.RandRange(2, 5) * (Rng.FRand() < 0.5f ? -1 : 1);
		const int32 RowA = Middle5 - Broad / 2 - Step / 2;
		const int32 RowB = RowA + Step;
		{
			const FIntPoint Low(Cross[Market] - Rng.RandRange(2, 3), FMath::Min(RowA, RowB) - 1);
			const FIntPoint High(Cross[Market] + 1 + Rng.RandRange(2, 3), FMath::Max(RowA, RowB) + Broad);
			TArray<FIntPoint> Square = Block5(Low, High);
			const FIntPoint Size = High - Low + FIntPoint(1, 1);
			FIntPoint Heart((Low.X + High.X) / 2, (Low.Y + High.Y) / 2);
			if (Size.X >= 7 && Size.Y >= 8 && Rng.FRand() < 0.6f)
			{
				// A basin in the middle, to be walked round.
				const FIntPoint Basin = Heart;
				for (int32 Index = 0; Index < 4; ++Index) { Out.Put(Basin + FIntPoint(Index % 2, Index / 2), EGloamCell::Blocked); }
				Square.RemoveAll([&Basin](const FIntPoint& C) { return C.X >= Basin.X && C.X <= Basin.X + 1 && C.Y >= Basin.Y && C.Y <= Basin.Y + 1; });
				Heart = Basin - FIntPoint(0, 2);
			}
			Out.AddRoom(Square, Heart);
		}

		struct FSlot { int32 From; int32 To; int32 Row; int32 Way; bool bBack; };       // a stretch of one side of a street or lane
		TArray<FSlot> Fronts;
		TArray<FSlot> Backs;
		int32 Reach[2] = {};                // how far the cross streets go, up and down
		for (int32 Block = 0; Block <= Crossings; ++Block)
		{
			const int32 From = Block == 0 ? First : Cross[Block - 1] + 2;
			const int32 To = From + Wide[Block] - 1;
			const int32 Row = Block <= Market ? RowA : RowB;
			Out.AddRoom(Block5(FIntPoint(From, Row), FIntPoint(To, Row + Broad - 1)), FIntPoint((From + To) / 2, Row + 1));
			for (int32 Which = 0; Which < 2; ++Which)
			{
				const int32 Way = Which == 0 ? -1 : 1;
				const int32 Edge = Which == 0 ? Row - 1 : Row + Broad;          // the row of the front walls
				const int32 Deep = Rng.RandRange(4, 6);
				Fronts.Add({ From + 1, To - 1, Edge, Way, false });
				// The lane behind the houses, on to the next cross street.
				const int32 Lane = Edge + Way * (Deep + 2);
				const int32 Alley = Rng.RandRange(1, 2);
				for (int32 X = Block == 0 ? From + 1 : From; X <= (Block == Crossings ? To - 1 : To); ++X)
				{
					for (int32 Row2 = 0; Row2 < Alley; ++Row2) { Out.Pave(FIntPoint(X, Lane + Way * Row2)); }
				}
				Backs.Add({ From + 1, To - 1, Lane + Way * Alley, Way, true });
				Reach[Which] = FMath::Max(Reach[Which], (Lane + Way * (Alley - 1) - Middle5) * Way);
			}
		}
		for (const int32 X : Cross)
		{
			for (int32 Y = Middle5 - Reach[0]; Y <= Middle5 + Reach[1]; ++Y) { Out.Pave(FIntPoint(X, Y)); Out.Pave(FIntPoint(X + 1, Y)); }
		}

		// Houses wall to wall: along the street first, then along the lanes.
		struct FHouse { FIntPoint Low; FIntPoint High; FIntPoint Door; FIntPoint Way; };
		auto Pack = [&Rng, &Out](const TArray<FSlot>& Slots, TArray<FHouse>& Houses)
		{
			for (const FSlot& Slot : Slots)
			{
				for (int32 X = Slot.From; X + 2 <= Slot.To;)
				{
					int32 Broader = Rng.RandRange(3, 6);
					if (X + Broader - 1 > Slot.To || Slot.To - (X + Broader) < 3) { Broader = FMath::Min(Slot.To - X + 1, 7); }
					int32 Deep = Slot.bBack ? Rng.RandRange(3, 5) : 6;
					const int32 Near = Slot.Row + Slot.Way;
					// It stops at the lane behind it.
					while (Deep >= 3 && !Out.IsRock(FIntPoint(X, FMath::Min(Near, Near + Slot.Way * (Deep - 1))), FIntPoint(X + Broader - 1, FMath::Max(Near, Near + Slot.Way * (Deep - 1))))) { --Deep; }
					if (Deep >= 3)
					{
						const int32 Far = Near + Slot.Way * (Deep - 1);
						const int32 Gate = X + Broader / 2 - (Broader % 2 == 0 ? Rng.RandRange(0, 1) : 0);
						Houses.Add({ FIntPoint(X, FMath::Min(Near, Far)), FIntPoint(X + Broader - 1, FMath::Max(Near, Far)), FIntPoint(Gate, Slot.Row), FIntPoint(0, Slot.Way) });
					}
					X += Broader + 1;
				}
			}
		};
		TArray<FHouse> Rows[2];
		Pack(Fronts, Rows[0]);
		Pack(Backs, Rows[1]);
		Mix5(Rows[0], Rng);
		Mix5(Rows[1], Rng);
		// A third of what is left after the street front goes to the lanes even on a small floor.
		const int32 Spare = Target - Out.Rooms.Num();
		const int32 Front = FMath::Min(Rows[0].Num(), FMath::Max(Spare - FMath::Max(Spare / 3, 1), 1));
		TArray<FHouse> Houses(Rows[0].GetData(), Front);
		Houses.Append(Rows[1]);
		Houses.Append(Rows[0].GetData() + Front, Rows[0].Num() - Front);
		for (const FHouse& House : Houses)
		{
			if (Out.Rooms.Num() >= Target) { break; }
			const FIntPoint Middle((House.Low.X + House.High.X) / 2, (House.Low.Y + House.High.Y) / 2);
			const FIntPoint Size = House.High - House.Low + FIntPoint(1, 1);
			const float Roll = Rng.FRand();
			if (Roll < 0.10f && Size.X >= 4 && Size.Y >= 5)
			{
				// Two rooms, one behind the other.
				const int32 Split = House.Way.Y > 0 ? House.Low.Y + Size.Y / 2 : House.High.Y - Size.Y / 2;
				Out.AddRoom(House.Way.Y > 0 ? Block5(House.Low, FIntPoint(House.High.X, Split - 1)) : Block5(FIntPoint(House.Low.X, Split + 1), House.High), FIntPoint(House.Door.X, House.Door.Y + House.Way.Y));
				if (Out.Rooms.Num() < Target) { Out.AddRoom(House.Way.Y > 0 ? Block5(FIntPoint(House.Low.X, Split + 1), House.High) : Block5(House.Low, FIntPoint(House.High.X, Split - 1)), FIntPoint(House.Door.X, House.Way.Y > 0 ? House.High.Y : House.Low.Y)); }
				Out.Pave(FIntPoint(House.Door.X, Split));
			}
			else { Out.AddRoom(Outline(Rng, House.Low, House.High, Middle), Middle); }
			for (int32 Off = 0; Off < Size.Y && (Off == 0 || Out.IsVoid(House.Door + House.Way * Off)); ++Off) { Out.Pave(House.Door + House.Way * Off); }
			// A back door, when something lies straight behind.
			if (Rng.FRand() < 0.40f)
			{
				const FIntPoint Rear(House.Door.X, House.Way.Y > 0 ? House.High.Y + 1 : House.Low.Y - 1);
				if (Out.IsVoid(Rear) && Out.Get(Rear + House.Way) == EGloamCell::Passage)
				{
					Out.Pave(Rear);
					for (int32 Off = 1; Off < Size.Y && Out.IsVoid(Rear - House.Way * Off); ++Off) { Out.Pave(Rear - House.Way * Off); }
				}
			}
		}
	}

	// ------------------------------------------------------------ River

	void DrawRiver(FSheet5& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const int32 Long = FMath::Min(30 + Target * 5 / 4, Side5 - 8);
		const int32 First = (Side5 - Long) / 2;
		const int32 Last = First + Long - 1;
		const int32 Bends = FMath::Clamp(FMath::Min(3 + Target / 9 + Rng.RandRange(0, 1), Long / 10), 4, 6);
		const float Swing = 4.f + Target / 4.f;
		const int32 Hand = Rng.FRand() < 0.5f ? 1 : -1;
		struct FBend { int32 X; int32 Row; bool bFord; bool bIsland; };
		TArray<FBend> Spots;
		const int32 Isle = Target >= 12 && Rng.FRand() < 0.6f ? Rng.RandRange(0, Bends - 1) : INDEX_NONE;
		for (int32 Index = 0; Index < Bends; ++Index)
		{
			const int32 X = First + (2 * Index + 1) * Long / (2 * Bends) + Rng.RandRange(-1, 1);
			const int32 Row = Middle5 + (Index % 2 == 0 ? Hand : -Hand) * FMath::RoundToInt32(Swing * Rng.FRandRange(0.35f, 1.f));
			Spots.Add({ X, Row, Index != Isle && Rng.FRand() < 0.4f, Index == Isle });
		}
		// One of each at least.
		{
			const int32 Any = Rng.RandRange(0, Bends - 1);
			int32 Fords = 0;
			for (const FBend& One : Spots) { Fords += One.bFord ? 1 : 0; }
			if (Fords == 0 && !Spots[Any].bIsland) { Spots[Any].bFord = true; }
			if (Fords == Bends) { Spots[Any].bFord = false; }
		}

		// The bed. It lies level where it is crossed and swings from side to side between.
		auto RowAt = [&Spots](double X)
		{
			if (X <= Spots[0].X) { return static_cast<double>(Spots[0].Row); }
			for (int32 Index = 1; Index < Spots.Num(); ++Index)
			{
				const FBend& A = Spots[Index - 1];
				const FBend& B = Spots[Index];
				if (X <= B.X) { return FMath::Lerp(static_cast<double>(A.Row), static_cast<double>(B.Row), FMath::SmoothStep(A.X + 2.5, B.X - 2.5, X)); }
			}
			return static_cast<double>(Spots.Last().Row);
		};
		auto Stamp = [&Out](int32 X, int32 Y, int32 Wide)
		{
			for (int32 DY = 0; DY < Wide; ++DY) { for (int32 DX = 0; DX < Wide; ++DX) { Out.Put(FIntPoint(X + DX, Y + DY), EGloamCell::Blocked); } }
		};
		const int32 Wide = Rng.RandRange(2, 3);
		int32 Before = FMath::RoundToInt32(RowAt(First));
		for (int32 X = First; X <= Last; ++X)
		{
			const int32 Row = FMath::RoundToInt32(RowAt(X));
			for (int32 Y = FMath::Min(Row, Before); Y <= FMath::Max(Row, Before); ++Y) { Stamp(X, Y, Wide); }
			Before = Row;
		}
		for (const FBend& One : Spots)
		{
			if (!One.bIsland) { continue; }
			for (const FIntPoint& C : Block5(FIntPoint(One.X - 5, One.Row - 3), FIntPoint(One.X + 5, One.Row + Wide + 2)))
			{
				if (FMath::Abs(C.X - One.X) + FMath::Max(One.Row - C.Y, C.Y - One.Row - Wide + 1) * 2 <= 9) { Out.Put(C, EGloamCell::Blocked); }
			}
		}

		// Tow paths, two cells wide, all along both banks.
		TArray<FIntPoint> Path;
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			const FIntPoint C = Cell5(Index);
			if (!Out.IsVoid(C)) { continue; }
			bool bBank = false;
			for (int32 Near = 0; Near < 25 && !bBank; ++Near) { bBank = Out.Get(C + FIntPoint(Near % 5 - 2, Near / 5 - 2)) == EGloamCell::Blocked; }
			if (bBank) { Path.Add(C); }
		}
		// Past the ends the banks may meet, at the first, the last, both or neither.
		const int32 Ends = Rng.RandRange(0, 3);
		for (const FIntPoint& C : Path)
		{
			if ((C.X < First && (Ends & 1) == 0) || (C.X > Last && (Ends & 2) == 0)) { continue; }
			Out.Pave(C);
		}
		// Here and there a bank falls straight into the water, and one has to cross.
		for (int32 Index = 0; Index + 1 < Spots.Num(); ++Index)
		{
			if (Rng.FRand() >= 0.35f || Spots[Index + 1].X - Spots[Index].X < 9) { continue; }
			const int32 Cliff = (Spots[Index].X + Spots[Index + 1].X) / 2;
			const bool bAbove = Rng.FRand() < 0.5f;
			for (int32 X = Cliff - 1; X <= Cliff + 1; ++X)
			{
				for (int32 Y = 1; Y < Side5 - 1; ++Y)
				{
					if (Out.Get(FIntPoint(X, Y)) == EGloamCell::Passage && (Y < RowAt(X)) == bAbove) { Out.Put(FIntPoint(X, Y), EGloamCell::Void); }
				}
			}
		}

		// Landings on both banks of every crossing, and the crossing between them.
		for (const FBend& One : Spots)
		{
			int32 Top = One.Row;
			int32 Bottom = One.Row + Wide - 1;
			while (Out.Get(FIntPoint(One.X, Top - 1)) == EGloamCell::Blocked) { --Top; }
			while (Out.Get(FIntPoint(One.X, Bottom + 1)) == EGloamCell::Blocked) { ++Bottom; }
			if (One.bIsland)
			{
				const FIntPoint Low(One.X - 2, One.Row - 1);
				const FIntPoint High(One.X + 2, One.Row + Wide);
				TArray<FIntPoint> Ground = Block5(Low, High);
				Ground.RemoveAll([&Low, &High](const FIntPoint& C) { return (C.X == Low.X || C.X == High.X) && (C.Y == Low.Y || C.Y == High.Y); });
				for (const FIntPoint& C : Ground) { Out.Put(C, EGloamCell::Void); }
				Out.AddRoom(Ground, FIntPoint(One.X, One.Row + Wide / 2));
			}
			for (const int32 Way : { -1, 1 })
			{
				if (Out.Rooms.Num() >= Target) { break; }
				const int32 Half = Rng.RandRange(2, 3);
				const int32 Deep = Rng.RandRange(4, 6);
				const int32 Near = Way < 0 ? Top - 1 : Bottom + 1;
				const int32 Far = Near + Way * (Deep - 1);
				const FIntPoint Low(One.X - Half, FMath::Min(Near, Far));
				const FIntPoint High(One.X + Half, FMath::Max(Near, Far));
				const FIntPoint Middle(One.X, Near + Way * 2);
				TArray<FIntPoint> Ground = Outline(Rng, Low, High, Middle);
				Ground.RemoveAll([&Out](const FIntPoint& C) { return Out.Get(C) == EGloamCell::Blocked; });
				Out.AddRoom(Ground, Middle);
			}
			const int32 Left = One.bFord ? One.X - 1 : One.X;
			for (int32 X = Left; X <= One.X + 1; ++X)
			{
				for (int32 Y = Top; Y <= Bottom; ++Y)
				{
					if (Out.Get(FIntPoint(X, Y)) != EGloamCell::Blocked) { continue; }
					Out.Put(FIntPoint(X, Y), EGloamCell::Passage);
					if (One.bFord) { Out.Notes.Fords.Add(Out.Turned(FIntPoint(X, Y))); }
				}
				// The bed may lie a row lower in the next column.
				for (const int32 Way : { -1, 1 })
				{
					const int32 Edge = Way < 0 ? Top : Bottom;
					for (int32 Off = 1; Off <= 3 && Out.Get(FIntPoint(X, Edge + Way * Off)) == EGloamCell::Blocked; ++Off)
					{
						Out.Put(FIntPoint(X, Edge + Way * Off), EGloamCell::Passage);
						if (One.bFord) { Out.Notes.Fords.Add(Out.Turned(FIntPoint(X, Edge + Way * Off))); }
					}
				}
			}
		}
		const TSet<FIntPoint> Wading(Out.Notes.Fords);
		Grow(Out, Rng, Target, [&Out, &Wading](const FIntPoint& C) { return !Wading.Contains(Out.Turned(C)); });
	}

	// ------------------------------------------------------------ Spiral

	void DrawSpiral(FSheet5& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const FIntPoint Heart(Middle5 - 1, Middle5 - 1);
		const double Turns = FMath::Clamp(1.12 + (Target - 9) * 0.062, 1.12, 2.45);
		constexpr double Pitch = 9.6;
		const double Great = FMath::Clamp(3.6 + Target * 0.075, 4.2, 5.6);
		const double Begin = Rng.FRandRange(0.f, 1.f) * UE_DOUBLE_TWO_PI;
		const int32 Form = Rng.RandRange(0, 2);                     // round, eight sides, square
		auto Place = [&Heart, Form](double Radius, double Angle)
		{
			const double X = FMath::Cos(Angle);
			const double Y = FMath::Sin(Angle);
			const double Most = FMath::Max(FMath::Abs(X), FMath::Abs(Y));
			const double Stretch = Form == 0 ? 1.0 : (Form == 1 ? 1.0 / FMath::Max(Most, (FMath::Abs(X) + FMath::Abs(Y)) * 0.70711) : FMath::Min(1.0 / Most, 1.25));
			return FIntPoint(Heart.X + FMath::RoundToInt32(Radius * Stretch * X), Heart.Y + FMath::RoundToInt32(Radius * Stretch * Y));
		};
		// From the edge of the great room outward. The first eighth of a turn leaves the room, then the way keeps its distance.
		auto RadiusAt = [Great, Pitch](double Angle) { return Great - 1.0 + FMath::Min(Angle / 0.8, 1.0) * 3.6 + Pitch * Angle / UE_DOUBLE_TWO_PI; };
		const double End = Turns * UE_DOUBLE_TWO_PI;

		{
			TArray<FIntPoint> Room;
			const int32 Reach = FMath::CeilToInt32(Great * 1.3);
			for (const FIntPoint& C : Block5(Heart - FIntPoint(Reach, Reach), Heart + FIntPoint(Reach, Reach)))
			{
				const double X = FMath::Abs(C.X - Heart.X);
				const double Y = FMath::Abs(C.Y - Heart.Y);
				const double Far = Form == 0 ? FMath::Sqrt(X * X + Y * Y) : (Form == 1 ? FMath::Max(FMath::Max(X, Y), (X + Y) * 0.70711) : FMath::Max(FMath::Max(X, Y), (X + Y) * 0.6));
				if (Far <= Great + 0.3) { Room.Add(C); }
			}
			Out.AddRoom(Room, Heart);
		}

		// The way, three cells wide, and wider places on it.
		TArray<FIntPoint> Line;             // its middle, one entry for each step
		TArray<double> Angles;
		for (double Angle = 0.0; Angle <= End; Angle += 0.35 / RadiusAt(Angle))
		{
			const FIntPoint C = Place(RadiusAt(Angle), Begin + Angle);
			if (Line.Num() > 0 && Line.Last() == C) { continue; }
			Line.Add(C);
			Angles.Add(Angle);
		}
		const int32 Beads = FMath::Clamp(Target * 2 / 5, 4, 11);
		for (int32 Index = 1; Index <= Beads; ++Index)
		{
			const int32 Spot = FMath::Min(Line.Num() - 1, Line.Num() * Index / Beads - (Index < Beads ? Rng.RandRange(0, 3) : 1));
			const FIntPoint Middle = Line[Spot];
			const int32 HalfX = Rng.RandRange(2, 3);
			const int32 HalfY = HalfX == 3 ? 2 : Rng.RandRange(2, 3);
			Out.AddRoom(Outline(Rng, Middle - FIntPoint(HalfX, HalfY), Middle + FIntPoint(HalfX, HalfY), Middle), Middle);
		}
		for (const FIntPoint& C : Line) { for (const FIntPoint& Near : Block5(C - FIntPoint(1, 1), C + FIntPoint(1, 1))) { Out.Pave(Near); } }

		// Three short cuts straight through the rock between two turns, well apart, and long ones to go round without them.
		TArray<double> Taken;
		for (int32 Go = 0; Go < 400 && Taken.Num() < 3; ++Go)
		{
			const int32 Spot = Rng.RandRange(0, Line.Num() - 1);
			const double Angle = Angles[Spot];
			if (Angle < (Go < 250 ? 3.4 : 2.4)) { continue; }
			bool bApart = true;
			for (const double Other : Taken) { bApart &= FMath::Abs(Other - Angle) > (Go < 250 ? 1.3 : 0.8); }
			if (!bApart) { continue; }
			// Straight towards the middle along one axis, out of the way and into whatever comes next.
			const FIntPoint Off = Line[Spot] - Heart;
			const FIntPoint Way = FMath::Abs(Off.X) >= FMath::Abs(Off.Y) ? FIntPoint(Off.X > 0 ? -1 : 1, 0) : FIntPoint(0, Off.Y > 0 ? -1 : 1);
			const FIntPoint Across(Way.Y, Way.X);
			FIntPoint C = Line[Spot];
			for (int32 Step = 0; Step < 5 && Out.IsOpen(C); ++Step) { C += Way; }
			TArray<FIntPoint> Dig;
			while (Dig.Num() < 11 && Out.IsVoid(C) && Out.IsVoid(C + Across) && Out.IsVoid(C - Across)) { Dig.Add(C); C += Way; }
			// Nor into another short cut: the two would be one with three mouths.
			if (Dig.Num() < 2 || Dig.Num() > 10 || !Out.IsOpen(C) || Out.Notes.ShortCuts.Contains(Out.Turned(C)) || Out.IsOpen(Dig.Last() + Across) || Out.IsOpen(Dig.Last() - Across)) { continue; }
			for (const FIntPoint& One : Dig) { Out.Pave(One); Out.Notes.ShortCuts.Add(Out.Turned(One)); }
			Taken.Add(Angle);
		}
		if (Taken.Num() < 3) { Out.Notes.bRefused = true; }

		// Chambers between the turns. None opens on a short cut, so three stays three.
		const TSet<FIntPoint> Through(Out.Notes.ShortCuts);
		Grow(Out, Rng, Target, [&Out, &Through](const FIntPoint& C) { return !Through.Contains(Out.Turned(C)); });
	}

	// ------------------------------------------------------------ Twin Halls

	void DrawTwinHalls(FSheet5& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const int32 Half = (Target - 1) / 2;                        // rooms on each side of the foyer
		const int32 Bays = Half >= 12 ? 3 : (Half >= 7 ? 2 : 1);    // the hall itself is so many rooms long
		const int32 Broad = Half >= 9 ? Rng.RandRange(5, 6) : 5;
		const int32 Inner = Half >= 7 ? Rng.RandRange(3, 5) : 0;    // depth of the chambers between the hall and the axis
		const int32 Outer = Rng.RandRange(4, 6);
		const int32 HallFrom = Inner > 0 ? Inner + 4 : 4;           // cells from the axis
		const int32 HallTo = HallFrom + Broad - 1;

		// One half, in cells from the axis (X, from 1) and along it (Y). The other is its mirror.
		struct FPart { TArray<FIntPoint> Cells; FIntPoint Middle; };
		TArray<FPart> Parts;
		TArray<FIntPoint> Doors;
		const int32 Chambers = Half - Bays;
		const int32 OnOuter = Inner > 0 ? FMath::DivideAndRoundUp(Chambers * 3, 5) : Chambers;
		const int32 OnInner = Chambers - OnOuter;
		int32 Long = FMath::Max(10, 8 * Bays);
		struct FPlot { int32 From; int32 To; int32 Low; int32 High; };
		TArray<FPlot> Plots;
		{
			int32 Y = 0;
			for (int32 Index = 0; Index < OnOuter; ++Index)
			{
				const int32 Size = Rng.RandRange(3, OnOuter >= 8 ? 5 : 6);
				Plots.Add({ Y, Y + Size - 1, HallTo + 2, HallTo + 1 + (Rng.FRand() < 0.3f ? FMath::Max(3, Outer - 1) : Outer) });
				Y += Size + 1;
			}
			Long = FMath::Max(Long, Y - 1);
		}
		if (OnInner > 0)
		{
			// The foyer needs seven rows in the middle, so the inner chambers stand above and below it.
			const int32 Above = OnInner / 2;
			TArray<int32> Sizes;
			int32 Sum[2] = {};
			for (int32 Index = 0; Index < OnInner; ++Index) { Sizes.Add(Rng.RandRange(3, 5)); Sum[Index < Above ? 0 : 1] += Sizes.Last() + 1; }
			Long = FMath::Min(FMath::Max(Long, 2 * FMath::Max(Sum[0], Sum[1]) + 7 + 4), Side5 - 8);
			int32 Up = Long / 2 - 4;
			int32 Down = Long / 2 + 4;
			for (int32 Index = 0; Index < OnInner; ++Index)
			{
				const int32 Size = Sizes[Index];
				if (Index < Above) { Plots.Add({ Up - Size + 1, Up, HallFrom - 1 - Inner, HallFrom - 2 }); Up -= Size + 1; }
				else { Plots.Add({ Down, Down + Size - 1, HallFrom - 1 - Inner, HallFrom - 2 }); Down += Size + 1; }
			}
		}
		Long = FMath::Min(Long, Side5 - 8);

		// The hall, with screens across it.
		{
			const int32 Ending = Rng.RandRange(0, 2);               // square, cut or round ends
			int32 From = 0;
			for (int32 Bay = 0; Bay < Bays; ++Bay)
			{
				const int32 To = Bay == Bays - 1 ? Long - 1 : (Bay + 1) * Long / Bays - 1;
				FPart& Hall = Parts.AddDefaulted_GetRef();
				for (const FIntPoint& C : Block5(FIntPoint(HallFrom, From), FIntPoint(HallTo, To)))
				{
					const int32 FromEnd = FMath::Min(C.Y, Long - 1 - C.Y);
					const int32 FromWall = FMath::Min(C.X - HallFrom, HallTo - C.X);
					if (Ending > 0 && FromEnd + FromWall < Ending) { continue; }
					Hall.Cells.Add(C);
				}
				Hall.Middle = FIntPoint((HallFrom + HallTo) / 2, (From + To) / 2);
				if (Bay < Bays - 1) { for (int32 X = HallFrom + 1; X < HallTo; ++X) { Doors.Add(FIntPoint(X, To + 1)); } }
				From = To + 2;
			}
		}
		for (int32 Index = 0; Index < Plots.Num(); ++Index)
		{
			const FPlot& Plot = Plots[Index];
			if (Plot.From < 0 || Plot.To >= Long) { continue; }
			const FIntPoint Low(Plot.Low, Plot.From);
			const FIntPoint High(Plot.High, Plot.To);
			const FIntPoint Middle((Low.X + High.X) / 2, (Low.Y + High.Y) / 2);
			FPart& Room = Parts.AddDefaulted_GetRef();
			Room.Cells = Outline(Rng, Low, High, Middle);
			Room.Middle = Middle;
			const bool bBeyond = Plot.Low > HallTo;
			// The door: on through a cut outline, and never into a screen of the hall.
			int32 Row = Middle.Y;
			for (int32 Bay = 1; Bay < Bays; ++Bay) { if (Row == Bay * Long / Bays) { Row += Row < Plot.To ? 1 : -1; } }
			for (int32 X = bBeyond ? HallTo + 1 : HallFrom - 1; X >= Low.X - 1 && X <= High.X + 1; X += bBeyond ? 1 : -1)
			{
				if (Room.Cells.Contains(FIntPoint(X, Row))) { break; }
				Doors.Add(FIntPoint(X, Row));
			}
			// Some neighbours are joined as well.
			if (Index > 0 && Plots[Index - 1].Low > HallTo == bBeyond && Rng.FRand() < 0.45f)
			{
				const int32 Wall = Plots[Index - 1].To + 1 == Plot.From - 1 ? Plot.From - 1 : INDEX_NONE;
				if (Wall != INDEX_NONE)
				{
					Doors.Add(FIntPoint(Middle.X, Wall));
					for (int32 Y = Plot.From; Y < Middle.Y && !Room.Cells.Contains(FIntPoint(Middle.X, Y)); ++Y) { Doors.Add(FIntPoint(Middle.X, Y)); }
					for (int32 Y = Wall - 1; Y >= Plots[Index - 1].From && !Parts[Parts.Num() - 2].Cells.Contains(FIntPoint(Middle.X, Y)); --Y) { Doors.Add(FIntPoint(Middle.X, Y)); }
				}
			}
		}

		// Both halves on the sheet. In a third of them the second one is also turned end for end.
		const int32 Top = (Side5 - Long) / 2;
		const bool bEnded = Rng.FRand() < 0.33f;
		TArray<FIntPoint> Links[2];
		for (int32 Which = 0; Which < 2; ++Which)
		{
			auto Lay = [Which, Top, Long, bEnded](const FIntPoint& C)
			{
				return FIntPoint(Middle5 + (Which == 0 ? -C.X : C.X), Top + (Which == 1 && bEnded ? Long - 1 - C.Y : C.Y));
			};
			for (const FPart& Part : Parts)
			{
				TArray<FIntPoint> Laid;
				for (const FIntPoint& C : Part.Cells) { Laid.Add(Lay(C)); }
				Out.AddRoom(Laid, Lay(Part.Middle));
			}
			for (const FIntPoint& C : Doors) { Out.Pave(Lay(C)); Links[Which].Add(Lay(C)); }
		}
		// The foyer across the axis, and one or two plain ways more near the ends.
		const int32 Centre = Top + Long / 2;
		{
			const int32 Reach = FMath::Min(HallFrom - 2, 3);
			const FIntPoint Low(Middle5 - Reach, Centre - 2);
			const FIntPoint High(Middle5 + Reach, Centre + 2);
			Out.AddRoom(Outline(Rng, Low, High, FIntPoint(Middle5, Centre)), FIntPoint(Middle5, Centre));
			for (const int32 Way : { -1, 1 })
			{
				for (int32 X = 0; X < HallFrom && (X <= 1 || !Out.IsOpen(FIntPoint(Middle5 + Way * X, Centre)) || X <= Reach); ++X)
				{
					Out.Pave(FIntPoint(Middle5 + Way * X, Centre));
					if (X > Reach) { Out.Pave(FIntPoint(Middle5 + Way * X, Centre - 1)); }
				}
			}
		}
		for (const int32 Way : { -1, 1 })
		{
			if (Way > 0 && Rng.FRand() < 0.4f) { continue; }
			for (int32 Off = Long / 2 - 2; Off > 4; --Off)
			{
				const int32 Row = Centre + Way * Off;
				bool bFree = true;
				for (int32 X = -HallFrom + 1; X < HallFrom && bFree; ++X)
				{
					for (int32 DY = -1; DY <= 1; ++DY) { bFree &= Out.IsVoid(FIntPoint(Middle5 + X, Row + DY)); }
				}
				if (!bFree || !Out.IsOpen(FIntPoint(Middle5 - HallFrom, Row)) || !Out.IsOpen(FIntPoint(Middle5 + HallFrom, Row))) { continue; }
				for (int32 X = -HallFrom + 1; X < HallFrom; ++X) { Out.Pave(FIntPoint(Middle5 + X, Row)); }
				break;
			}
		}

		// The wreck. Everything here is taken back when it would part the floor.
		const int32 Ruined = Rng.RandRange(0, 1);
		auto IsRuined = [Ruined](const FIntPoint& C) { return Ruined == 0 ? C.X < Middle5 - 3 : C.X > Middle5 + 3; };
		TArray<FIntPoint> Ground;
		TArray<FIntPoint> Walls;
		TSet<FIntPoint> Hearts;             // the middles of rooms stay clear
		for (const FGloamRoom& Room : Out.Rooms) { for (int32 Near = 0; Near < 9; ++Near) { Hearts.Add(Out.Turned(Room.Centre) + FIntPoint(Near % 3 - 1, Near / 3 - 1)); } }
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			const FIntPoint C = Cell5(Index);
			if (!IsRuined(C)) { continue; }
			if (Out.Get(C) == EGloamCell::Room && !Hearts.Contains(C)) { Ground.Add(C); }
			// One cell of wall between two rooms.
			if (Out.IsVoid(C) && ((Out.Get(C + Ways5[0]) == EGloamCell::Room && Out.Get(C + Ways5[2]) == EGloamCell::Room)
				|| (Out.Get(C + Ways5[1]) == EGloamCell::Room && Out.Get(C + Ways5[3]) == EGloamCell::Room))) { Walls.Add(C); }
		}
		Mix5(Ground, Rng);
		Mix5(Walls, Rng);
		int32 Breaches = 1 + Target / 8;
		for (const FIntPoint& C : Walls)
		{
			if (Breaches <= 0) { break; }
			if (!Out.IsVoid(C)) { continue; }
			const bool bAlongX = Out.Get(C + Ways5[0]) == EGloamCell::Room && Out.Get(C + Ways5[2]) == EGloamCell::Room;
			const FIntPoint Along = bAlongX ? FIntPoint(0, 1) : FIntPoint(1, 0);
			Out.Pave(C);
			if (Rng.FRand() < 0.7f && Walls.Contains(C + Along)) { Out.Pave(C + Along); }
			--Breaches;
		}
		int32 Holes = 2 + Target / 6;
		for (const FIntPoint& C : Ground)
		{
			if (Holes <= 0) { break; }
			// A pit where the floor fell in, or a heap of rock in a corner.
			int32 Closed = 0;
			for (const FIntPoint& Way : Ways5) { Closed += Out.IsVoid(C + Way) ? 1 : 0; }
			const EGloamCell Fill = Closed >= 1 ? EGloamCell::Void : EGloamCell::Blocked;
			TArray<FIntPoint> Lost = { C };
			for (int32 More = Rng.RandRange(1, 3); More > 0; --More)
			{
				const FIntPoint Next = Lost[Rng.RandRange(0, Lost.Num() - 1)] + Ways5[Rng.RandRange(0, 3)];
				if (Out.Get(Next) == EGloamCell::Room && !Hearts.Contains(Next) && !Lost.Contains(Next)) { Lost.Add(Next); }
			}
			bool bDoor = false;
			for (const FIntPoint& One : Lost) { for (const FIntPoint& Way : Ways5) { bDoor |= Out.Get(One + Way) == EGloamCell::Passage; } }
			if (bDoor) { continue; }
			for (const FIntPoint& One : Lost) { Out.Put(One, Fill); }
			if (!IsWhole5(Out.Cells)) { for (const FIntPoint& One : Lost) { Out.Put(One, EGloamCell::Room); } continue; }
			--Holes;
		}
		// One passage has come down.
		for (int32 Go = 0; Go < 12 && Links[Ruined].Num() > 0; ++Go)
		{
			const FIntPoint C = Links[Ruined][Rng.RandRange(0, Links[Ruined].Num() - 1)];
			if (Out.Get(C) != EGloamCell::Passage) { continue; }
			Out.Put(C, EGloamCell::Void);
			if (IsWhole5(Out.Cells)) { break; }
			Out.Put(C, EGloamCell::Passage);
		}
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			if (IsRuined(Cell5(Index)) && Out.IsOpen(Cell5(Index))) { Out.Notes.Wrecked.Add(Out.Turned(Cell5(Index))); }
		}
	}

	// ------------------------------------------------------------ Islands

	void DrawIslands(FSheet5& Out, FRandomStream& Rng, int32 Target)
	{
		const int32 Count = FMath::Clamp(5 + Target / 6 + Rng.RandRange(0, 1), 6, 10);
		struct FIsle { FIntPoint Middle; int32 Rooms = 1; double Reach = 2.5; TArray<FIntPoint> Cells; };
		TArray<FIsle> Isles;
		Isles.SetNum(Count);
		for (int32 Left = Target - Count; Left > 0; --Left)
		{
			// Rather an island that has few.
			const int32 A = Rng.RandRange(0, Count - 1);
			const int32 B = Rng.RandRange(0, Count - 1);
			++Isles[Isles[A].Rooms <= Isles[B].Rooms ? A : B].Rooms;
		}
		Isles.Sort([](const FIsle& A, const FIsle& B) { return A.Rooms > B.Rooms; });
		for (FIsle& Isle : Isles) { Isle.Reach = FMath::Sqrt(Isle.Rooms * 19.0 / UE_DOUBLE_PI) + 0.35; }

		// The largest near the middle, each next one as near as it may lie.
		const double Stretch = Rng.FRandRange(0.8f, 1.25f);
		for (int32 Index = 0; Index < Isles.Num(); ++Index)
		{
			FIsle& Isle = Isles[Index];
			const int32 Edge = FMath::CeilToInt32(Isle.Reach * 1.2) + 2;
			double Best = UE_DOUBLE_BIG_NUMBER;
			for (int32 Go = 0; Go < 160; ++Go)
			{
				const FIntPoint C = Index == 0 ? FIntPoint(Middle5 + Rng.RandRange(-6, 6), Middle5 + Rng.RandRange(-6, 6)) : FIntPoint(Rng.RandRange(Edge, Side5 - 1 - Edge), Rng.RandRange(Edge, Side5 - 1 - Edge));
				bool bFree = true;
				double Near = UE_DOUBLE_BIG_NUMBER;
				for (int32 Other = 0; Other < Index && bFree; ++Other)
				{
					const FIntPoint Off = C - Isles[Other].Middle;
					const double Gap = FMath::Sqrt(static_cast<double>(Off.SizeSquared())) - Isle.Reach - Isles[Other].Reach;
					bFree = Gap >= 4.6;
					Near = FMath::Min(Near, Gap);
				}
				if (!bFree) { continue; }
				const FIntPoint FromMiddle = C - FIntPoint(Middle5, Middle5);
				const double Worth = (Index == 0 ? 0.0 : Near) + 0.10 * FMath::Sqrt(FMath::Square(FromMiddle.X * Stretch) + FMath::Square(FromMiddle.Y / Stretch)) + Rng.FRandRange(0.f, 3.f);
				if (Worth < Best) { Best = Worth; Isle.Middle = C; }
			}
			if (Best >= UE_DOUBLE_BIG_NUMBER) { Out.Notes.bRefused = true; return; }
		}

		// Uneven ground, shared out among its rooms.
		for (FIsle& Isle : Isles)
		{
			const double Turn = Rng.FRandRange(0.f, 6.28f);
			const int32 Lobes = Rng.RandRange(2, 4);
			const double Deep = Rng.FRandRange(0.06f, 0.20f);
			const int32 Reach = FMath::CeilToInt32(Isle.Reach * 1.2);
			const bool bPond = Isle.Reach >= 4.4 && Rng.FRand() < 0.4f;
			for (const FIntPoint& C : Block5(Isle.Middle - FIntPoint(Reach, Reach), Isle.Middle + FIntPoint(Reach, Reach)))
			{
				const FIntPoint Off = C - Isle.Middle;
				const double Far = FMath::Sqrt(static_cast<double>(Off.SizeSquared()));
				const double Rim = Isle.Reach * (1.0 + Deep * FMath::Cos(Lobes * FMath::Atan2(static_cast<double>(Off.Y), static_cast<double>(Off.X)) + Turn));
				const bool bHeart = FMath::Abs(Off.X) <= 1 && FMath::Abs(Off.Y) <= 1;
				if (bPond && Off.X >= 0 && Off.X <= 1 && Off.Y >= 0 && Off.Y <= 1) { continue; }
				if (Far <= Rim || (bHeart && !bPond)) { Isle.Cells.Add(C); }
			}
			const TSet<FIntPoint> Land(Isle.Cells);
			TArray<FIntPoint> Wide;
			for (const FIntPoint& C : Isle.Cells)
			{
				bool bAll = true;
				for (int32 Near = 0; Near < 9 && bAll; ++Near) { bAll = Land.Contains(C + FIntPoint(Near % 3 - 1, Near / 3 - 1)); }
				if (bAll) { Wide.Add(C); }
			}
			if (Wide.Num() == 0) { Out.Notes.bRefused = true; return; }
			// Middles as far from each other as the ground allows.
			TArray<FIntPoint> Hearts = { Wide[Rng.RandRange(0, Wide.Num() - 1)] };
			if (Isle.Rooms == 1) { Hearts[0] = Wide[Wide.Num() / 2]; }
			while (Hearts.Num() < Isle.Rooms)
			{
				int32 Most = 0;
				FIntPoint Pick = Hearts[0];
				for (const FIntPoint& C : Wide)
				{
					int32 Near = MAX_int32;
					for (const FIntPoint& Other : Hearts) { Near = FMath::Min(Near, (C - Other).SizeSquared()); }
					if (Near > Most) { Most = Near; Pick = C; }
				}
				if (Most < 8) { break; }
				Hearts.Add(Pick);
			}
			TArray<TArray<FIntPoint>> Shares;
			Shares.SetNum(Hearts.Num());
			for (const FIntPoint& C : Isle.Cells)
			{
				int32 Mine = 0;
				for (int32 Other = 1; Other < Hearts.Num(); ++Other) { if ((C - Hearts[Other]).SizeSquared() < (C - Hearts[Mine]).SizeSquared()) { Mine = Other; } }
				Shares[Mine].Add(C);
			}
			for (int32 Index = 0; Index < Hearts.Num(); ++Index) { Out.AddRoom(Shares[Index], Hearts[Index]); }
		}

		// Every straight line over the deep from one island to another.
		TArray<int32> Owner;
		Owner.Init(INDEX_NONE, Area5);
		for (int32 Index = 0; Index < Isles.Num(); ++Index) { for (const FIntPoint& C : Isles[Index].Cells) { Owner[At5(C)] = Index; } }
		struct FSpan { FIntPoint From; FIntPoint Way; int32 Long; int32 A; int32 B; };
		TArray<FSpan> Spans;
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			if (Owner[Index] == INDEX_NONE) { continue; }
			for (int32 Which = 0; Which < 2; ++Which)
			{
				int32 Long = 0;
				FIntPoint C = Cell5(Index) + Ways5[Which];
				while (Long < 22 && Holds(C) && Owner[At5(C)] == INDEX_NONE) { ++Long; C += Ways5[Which]; }
				if (Long == 0 || !Holds(C) || Owner[At5(C)] == INDEX_NONE || Owner[At5(C)] == Owner[Index]) { continue; }
				Spans.Add({ Cell5(Index), Ways5[Which], Long, Owner[Index], Owner[At5(C)] });
			}
		}
		Mix5(Spans, Rng);                   // so that of equal ones any may win
		Spans.StableSort([](const FSpan& X, const FSpan& Y) { return X.Long < Y.Long; });

		TArray<int32> Group;                // islands that hang together so far
		for (int32 Index = 0; Index < Isles.Num(); ++Index) { Group.Add(Index); }
		TArray<FIntPoint> Pairs;            // already bridged
		auto Bridge = [&Out, &Owner](const FSpan& Span)
		{
			const FIntPoint Across(Span.Way.Y, Span.Way.X);
			for (int32 Step = 1; Step <= Span.Long; ++Step) { Out.Pave(Span.From + Span.Way * Step); }
			// A second row beside it, if both ends are ground.
			for (const int32 Hand : { 1, -1 })
			{
				const FIntPoint Beside = Span.From + Across * Hand;
				bool bFree = Holds(Beside) && Owner[At5(Beside)] == Span.A && Owner[At5(Beside + Span.Way * (Span.Long + 1))] == Span.B;
				for (int32 Step = 1; Step <= Span.Long && bFree; ++Step) { bFree = Out.IsVoid(Beside + Span.Way * Step); }
				if (!bFree) { continue; }
				for (int32 Step = 1; Step <= Span.Long; ++Step) { Out.Pave(Beside + Span.Way * Step); }
				break;
			}
		};
		auto IsFreeSpan = [&Out](const FSpan& Span)
		{
			const FIntPoint Across(Span.Way.Y, Span.Way.X);
			for (int32 Step = 1; Step <= Span.Long; ++Step)
			{
				const FIntPoint C = Span.From + Span.Way * Step;
				if (!Out.IsVoid(C) || Out.Get(C + Across) == EGloamCell::Passage || Out.Get(C - Across) == EGloamCell::Passage) { return false; }
			}
			return true;
		};
		int32 Extra = 1 + Count / 4 + Rng.RandRange(0, 1);
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (const FSpan& Span : Spans)
			{
				const FIntPoint Pair(FMath::Min(Span.A, Span.B), FMath::Max(Span.A, Span.B));
				if (Pairs.Contains(Pair) || !IsFreeSpan(Span)) { continue; }
				const bool bNeeded = Group[Span.A] != Group[Span.B];
				if (Pass == 0 ? !bNeeded : (Extra <= 0 || Span.Long > 14)) { continue; }
				Bridge(Span);
				Pairs.Add(Pair);
				if (Pass == 1) { --Extra; continue; }
				const int32 Gone = Group[Span.B];
				const int32 Stays = Group[Span.A];
				for (int32& Id : Group) { if (Id == Gone) { Id = Stays; } }
			}
		}
		// Islands that no straight line reaches get a bridge with a bend.
		MakeWhole(Out.Cells, Out.Rooms, nullptr);

		// Places for ropes and rafts: free lines that are left, three at most.
		int32 Free = 3;
		for (const FSpan& Span : Spans)
		{
			if (Free <= 0) { break; }
			if (Span.Long < 3 || Span.Long > 9 || !IsFreeSpan(Span)) { continue; }
			const FIntPoint To = Span.From + Span.Way * (Span.Long + 1);
			bool bApart = true;
			for (const FGloamLine5& Other : Out.Notes.Lines) { bApart &= (Other.From - Span.From).SizeSquared() > 30 && (Other.To - To).SizeSquared() > 30; }
			for (const FIntPoint& Way : Ways5) { bApart &= Out.Get(Span.From + Way) != EGloamCell::Passage && Out.Get(To + Way) != EGloamCell::Passage; }
			if (!bApart) { continue; }
			Out.Notes.Lines.Add({ Span.From, To, Span.Long <= 6 && Rng.FRand() < 0.5f ? EGloamLine5::Raft : EGloamLine5::Rope });
			--Free;
		}
	}

	// ------------------------------------------------------------ Great Room

	void DrawGreatRoom(FSheet5& Out, FRandomStream& Rng, int32 Target)
	{
		Out.bAcross = Rng.FRand() < 0.5f;
		const int32 Most = FMath::Clamp(11 + Target / 3, 14, 20);
		const FIntPoint Size(Most, FMath::Max(13, Most - Rng.RandRange(0, 4)));
		const FIntPoint Low(Middle5 - Size.X / 2 + Rng.RandRange(-4, 4), Middle5 - Size.Y / 2 + Rng.RandRange(-4, 4));
		const FIntPoint High = Low + Size - FIntPoint(1, 1);
		const int32 Bite = Rng.RandRange(0, 4);
		TSet<FIntPoint> Hall;
		for (const FIntPoint& C : Block5(Low, High))
		{
			if (FMath::Min(C.X - Low.X, High.X - C.X) + FMath::Min(C.Y - Low.Y, High.Y - C.Y) >= Bite) { Hall.Add(C); }
		}

		// Small rooms with walls of their own stand in it. Two cells stay free around each.
		struct FCabin { FIntPoint Low; FIntPoint High; };           // the walls
		TArray<FCabin> Cabins;
		TSet<FIntPoint> Shut;               // what is no floor of the hall
		TSet<FIntPoint> Kept;               // what must stay free
		auto Stands = [&Hall, &Shut, &Kept](const TArray<FIntPoint>& Wanted, int32 Air)
		{
			for (const FIntPoint& C : Wanted)
			{
				for (const FIntPoint& Near : Block5(C - FIntPoint(Air, Air), C + FIntPoint(Air, Air))) { if (!Hall.Contains(Near) || Shut.Contains(Near)) { return false; } }
				if (Kept.Contains(C)) { return false; }
			}
			return true;
		};
		const int32 WantedCabins = FMath::Clamp(Size.X * Size.Y / 75, 2, 5);
		for (int32 Go = 0; Go < 260 && Cabins.Num() < WantedCabins; ++Go)
		{
			const FIntPoint Inside(Rng.RandRange(3, Go < 120 && Size.X > 16 ? 5 : 3), Rng.RandRange(3, Go < 120 && Size.X > 16 ? 4 : 3));
			const FIntPoint A(Rng.RandRange(Low.X, High.X), Rng.RandRange(Low.Y, High.Y));
			const FIntPoint B = A + Inside + FIntPoint(1, 1);
			const TArray<FIntPoint> Walls = Block5(A, B);
			if (!Stands(Walls, 2)) { continue; }
			Cabins.Add({ A, B });
			for (const FIntPoint& C : Walls) { Shut.Add(C); }
		}
		// Ruins: stumps of walls, straight or with a corner, and pits.
		TArray<FIntPoint> Pits;
		int32 Stumps = 1 + Size.X * Size.Y / 70;
		for (int32 Go = 0; Go < 200 && Stumps > 0; ++Go)
		{
			const FIntPoint A(Rng.RandRange(Low.X, High.X), Rng.RandRange(Low.Y, High.Y));
			const FIntPoint Way = Ways5[Rng.RandRange(0, 3)];
			const FIntPoint Across(Way.Y, Way.X);
			TArray<FIntPoint> Stump = { A, A + Way };
			const int32 Form = Rng.RandRange(0, 3);
			if (Form == 1) { Stump.Add(A + Way * 2); }
			else if (Form == 2) { Stump.Add(A + Across); }
			else if (Form == 3) { Stump.Add(A + Across); Stump.Add(A + Across + Way); }
			if (!Stands(Stump, 2)) { continue; }
			for (const FIntPoint& C : Stump) { Shut.Add(C); if (Form == 3) { Pits.Add(C); } }
			--Stumps;
		}
		for (const FIntPoint& C : Pits) { Out.Put(C, EGloamCell::Blocked); }

		// The floor of the hall is shared out, so that foes, lamps and furniture see it as several rooms.
		TArray<FIntPoint> Ground;
		TArray<FIntPoint> Wide;
		auto IsHall = [&Hall, &Shut](const FIntPoint& C) { return Hall.Contains(C) && !Shut.Contains(C); };
		for (const FIntPoint& C : Block5(Low, High))
		{
			if (!IsHall(C)) { continue; }
			Ground.Add(C);
			bool bAll = true;
			for (int32 Near = 0; Near < 9 && bAll; ++Near) { bAll = IsHall(C + FIntPoint(Near % 3 - 1, Near / 3 - 1)); }
			if (bAll) { Wide.Add(C); }
		}
		if (Wide.Num() == 0) { Out.Notes.bRefused = true; return; }
		TArray<FIntPoint> Hearts = { Wide[Rng.RandRange(0, Wide.Num() - 1)] };
		const int32 Quarters = FMath::Clamp(Ground.Num() / 42, 2, 5);
		while (Hearts.Num() < Quarters)
		{
			int32 Far = 0;
			FIntPoint Pick = Hearts[0];
			for (const FIntPoint& C : Wide)
			{
				int32 Near = MAX_int32;
				for (const FIntPoint& Other : Hearts) { Near = FMath::Min(Near, (C - Other).SizeSquared()); }
				if (Near > Far) { Far = Near; Pick = C; }
			}
			if (Far < 9) { break; }
			Hearts.Add(Pick);
		}
		TArray<TArray<FIntPoint>> Shares;
		Shares.SetNum(Hearts.Num());
		{
			// By walking, so that no share lies on both sides of a wall.
			TArray<int32> Owner;
			Owner.Init(INDEX_NONE, Area5);
			TArray<FIntPoint> Queue = Hearts;
			for (int32 Index = 0; Index < Hearts.Num(); ++Index) { Owner[At5(Hearts[Index])] = Index; }
			for (int32 Next = 0; Next < Queue.Num(); ++Next)
			{
				const FIntPoint C = Queue[Next];
				const int32 Mine = Owner[At5(C)];
				Shares[Mine].Add(C);
				for (const FIntPoint& Way : Ways5)
				{
					if (!IsHall(C + Way) || Owner[At5(C + Way)] != INDEX_NONE) { continue; }
					Owner[At5(C + Way)] = Mine;
					Queue.Add(C + Way);
				}
			}
		}
		for (int32 Index = 0; Index < Hearts.Num(); ++Index) { Out.AddRoom(Shares[Index], Hearts[Index]); }
		for (const FCabin& Cabin : Cabins)
		{
			const FIntPoint In = Cabin.Low + FIntPoint(1, 1);
			const FIntPoint To = Cabin.High - FIntPoint(1, 1);
			const FIntPoint Middle((In.X + To.X) / 2, (In.Y + To.Y) / 2);
			Out.AddRoom(Block5(In, To), Middle);
			const int32 Turn = Rng.RandRange(0, 3);
			const int32 Openings = Rng.FRand() < 0.35f ? 2 : 1;
			for (int32 Index = 0; Index < Openings; ++Index)
			{
				const FIntPoint Way = Ways5[(Turn + 2 * Index) % 4];
				FIntPoint C = Middle;
				while (Out.Get(C) == EGloamCell::Room) { C += Way; }
				Out.Pave(C);
			}
		}

		// Everything else hangs around it, with ways from one to the next that leave the hall aside.
		Grow(Out, Rng, Target, [](const FIntPoint&) { return true; });
		Knot(Out.Cells, Rng, 1 + Target / 7, 14);
	}

	// ------------------------------------------------------------ One shape on a sheet of its own

	void DrawOne(EGloamShape5 Shape, FSheet5& Out, FRandomStream& Rng, int32 Target, GloamShapes5::FCarveOld Old)
	{
		switch (Shape)
		{
		case EGloamShape5::LongCut:
		case EGloamShape5::Quarter:
		{
			const GloamShapes4::FForce Wish(Shape == EGloamShape5::LongCut ? EGloamShape4::LongCut : EGloamShape4::Quarter);
			EGloamFloorStyle Style = EGloamFloorStyle::Galleries;
			GloamShapes4::Draw(1, Rng, Target, Style, Out.Cells, Out.Rooms);
			break;
		}
		case EGloamShape5::Streets:   DrawStreets(Out, Rng, Target); break;
		case EGloamShape5::River:     DrawRiver(Out, Rng, Target); break;
		case EGloamShape5::Spiral:    DrawSpiral(Out, Rng, Target); break;
		case EGloamShape5::TwinHalls: DrawTwinHalls(Out, Rng, Target); break;
		case EGloamShape5::Islands:   DrawIslands(Out, Rng, Target); break;
		case EGloamShape5::GreatRoom: DrawGreatRoom(Out, Rng, Target); break;
		default:                      Old(GloamShapes5::StyleOf(Shape), Rng, Target, Out.Cells, Out.Rooms); break;
		}
		Out.bAcross = false;                // cells, rooms and notes are kept as they lie
	}

	// Blind ends away, everything joined, and a way round if there is none.
	void Tidy(FSheet5& Out, FRandomStream& Rng, int32 LeastLoops)
	{
		Prune(Out.Cells);
		MakeWhole(Out.Cells, Out.Rooms, nullptr);
		for (int32 Go = 0; Go < 4 && Loops5(Out.Cells) < LeastLoops; ++Go) { Knot(Out.Cells, Rng, 1, 12 - 2 * Go); }
	}

	// ------------------------------------------------------------ Two shapes in one floor

	struct FBounds5 { FIntPoint Low = FIntPoint(Side5, Side5); FIntPoint High = FIntPoint(-1, -1); };

	FBounds5 BoundsOf(const TArray<EGloamCell>& Cells)
	{
		FBounds5 Out;
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			if (Cells[Index] == EGloamCell::Void) { continue; }
			const FIntPoint C = Cell5(Index);
			Out.Low = FIntPoint(FMath::Min(Out.Low.X, C.X), FMath::Min(Out.Low.Y, C.Y));
			Out.High = FIntPoint(FMath::Max(Out.High.X, C.X), FMath::Max(Out.High.Y, C.Y));
		}
		return Out;
	}

	// The same sheet, moved, or with X and Y changed about. What leaves it is lost.
	template <typename TWhere>
	void Remap(FSheet5& Sheet, TWhere&& Where)
	{
		TArray<EGloamCell> Cells;
		Cells.Init(EGloamCell::Void, Area5);
		for (int32 Index = 0; Index < Area5; ++Index)
		{
			if (Sheet.Cells[Index] == EGloamCell::Void) { continue; }
			const FIntPoint There = Where(Cell5(Index));
			if (Holds(There)) { Cells[At5(There)] = Sheet.Cells[Index]; }
		}
		Sheet.Cells = MoveTemp(Cells);
		for (FGloamRoom& Room : Sheet.Rooms)
		{
			Room.Centre = Where(Room.Centre);
			for (FIntPoint& C : Room.Cells) { C = Where(C); }
		}
		FGloamShapeNotes& Notes = Sheet.Notes;
		for (TArray<FIntPoint>* List : { &Notes.Fords, &Notes.ShortCuts, &Notes.Joins, &Notes.Wrecked }) { for (FIntPoint& C : *List) { C = Where(C); } }
		for (FGloamLine5& Line : Notes.Lines) { Line.From = Where(Line.From); Line.To = Where(Line.To); }
	}

	// Drops notes about places that are no longer what they were.
	void CheckNotes(FGloamShapeNotes& Notes, TFunctionRef<bool(const FIntPoint&)> IsGround)
	{
		auto IsGone = [&IsGround](const FIntPoint& C) { return !IsGround(C); };
		Notes.Fords.RemoveAll(IsGone);
		Notes.ShortCuts.RemoveAll(IsGone);
		Notes.Wrecked.RemoveAll(IsGone);
		Notes.Lines.RemoveAll([&IsGround](const FGloamLine5& Line)
		{
			if (!IsGround(Line.From) || !IsGround(Line.To)) { return true; }
			const FIntPoint Off = Line.To - Line.From;
			const FIntPoint Way(FMath::Sign(Off.X), FMath::Sign(Off.Y));
			for (FIntPoint C = Line.From + Way; C != Line.To; C += Way) { if (IsGround(C)) { return true; } }
			return false;
		});
	}

	bool IsNear5(const FIntPoint& C, const TArray<FIntPoint>& List, int32 Reach)
	{
		for (const FIntPoint& Other : List) { if (FMath::Max(FMath::Abs(C.X - Other.X), FMath::Abs(C.Y - Other.Y)) <= Reach) { return true; } }
		return false;
	}

	// Lays two sheets side by side, cuts what overlaps along a crooked line so that the first keeps about three fifths of the ground,
	// and digs 2 to 4 ways from one to the other. False when these dice give no sound floor.
	bool DrawPair(const FGloamFaces& Faces, FSheet5& Out, FRandomStream& Rng, int32 Target, GloamShapes5::FCarveOld Old)
	{
		const EGloamShape5 Shapes[2] = { Faces.First, Faces.Second };
		// A little more than their share, because the seam costs rooms.
		const int32 Targets[2] = { FMath::Max(7, Target * 68 / 100 + 1), FMath::Max(6, Target * 48 / 100 + 1) };
		FSheet5 Halves[2];
		FBounds5 Bounds[2];
		const bool bUpright = Rng.FRand() < 0.5f;                   // the seam runs along Y while we work, and along X when this is set
		const int32 Left = Rng.RandRange(0, 1);                     // which of the two lies at the small end
		for (int32 Which = 0; Which < 2; ++Which)
		{
			FSheet5& Half = Halves[Which];
			DrawOne(Shapes[Which], Half, Rng, Targets[Which], Old);
			if (Half.Notes.bRefused || Half.Rooms.Num() < 3) { return false; }
			if (!GloamShapes5::IsNew(Shapes[Which]) && SwitchOutlines.GetValueOnAnyThread() > 0) { GloamShapes5::Soften(Half.Cells, Half.Rooms, Rng); }
			if (bUpright) { Remap(Half, [](const FIntPoint& C) { return FIntPoint(C.Y, C.X); }); }
			Bounds[Which] = BoundsOf(Half.Cells);
		}
		const int32 Room = Side5 - 2;
		const int32 WideA = Bounds[Left].High.X - Bounds[Left].Low.X + 1;
		const int32 WideB = Bounds[1 - Left].High.X - Bounds[1 - Left].Low.X + 1;
		const int32 Whole = FMath::Min(Room, WideA + WideB + 1);
		const int32 From = 1 + (Room - Whole) / 2;
		for (int32 Which = 0; Which < 2; ++Which)
		{
			const FBounds5& Mine = Bounds[Which];
			const int32 High = Mine.High.Y - Mine.Low.Y + 1;
			const int32 Loose = Which == 0 ? 3 : 9;
			const int32 Top = FMath::Clamp(Middle5 - High / 2 + Rng.RandRange(-Loose, Loose), 1, FMath::Max(1, Side5 - 1 - High));
			const FIntPoint By((Which == Left ? From : From + Whole - (Mine.High.X - Mine.Low.X + 1)) - Mine.Low.X, Top - Mine.Low.Y);
			Remap(Halves[Which], [&By](const FIntPoint& C) { return C + By; });
		}

		// Where the seam runs.
		int32 Count[2][Side5] = {};
		int32 Total[2] = {};
		for (int32 Which = 0; Which < 2; ++Which)
		{
			for (int32 Index = 0; Index < Area5; ++Index)
			{
				if (IsOpenAt(Halves[Which].Cells, Cell5(Index))) { ++Count[Which][Index % Side5]; ++Total[Which]; }
			}
		}
		int32 Seam = INDEX_NONE;
		double Best = 1.0;
		int32 Low = 0;                      // open cells of the left one before this column
		int32 High = Total[1 - Left];       // of the right one behind it
		for (int32 X = 0; X < Side5; ++X)
		{
			High -= Count[1 - Left][X];
			if (X > From + 2 && X < From + Whole - 3 && Low + High > 0)
			{
				const double Share = static_cast<double>(Left == 0 ? Low : High) / (Low + High);
				const double Lost = 1.0 - static_cast<double>(Low + High) / (Total[0] + Total[1]);
				const double Worth = FMath::Abs(Share - 0.6) + 0.12 * Lost;
				if (Worth < Best && Share > 0.5 && Share < 0.7) { Best = Worth; Seam = X; }
			}
			Low += Count[Left][X];
		}
		if (Seam == INDEX_NONE) { return false; }
		const bool bOverlap = Whole == Room;
		int32 Line[Side5] = {};
		for (int32 Y = 0, Off = 0, Next = 0; Y < Side5; ++Y)
		{
			if (Y >= Next) { Next = Y + Rng.RandRange(2, 5); if (bOverlap) { Off = FMath::Clamp(Off + Rng.RandRange(-2, 2), -3, 3); } }
			Line[Y] = Seam + Off;
		}
		TArray<bool> May[2];
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			// The first half first: the second keeps one cell of wall away from it.
			FSheet5& Half = Halves[Pass];
			May[Pass].Init(false, Area5);
			for (int32 Index = 0; Index < Area5; ++Index)
			{
				const FIntPoint C = Cell5(Index);
				bool bMine = Holds(C) && (Pass == Left ? C.X < Line[C.Y] : C.X > Line[C.Y]);
				if (Pass == 1) { for (int32 Near = 0; Near < 9 && bMine; ++Near) { const FIntPoint There = C + FIntPoint(Near % 3 - 1, Near / 3 - 1); bMine = !Holds(There) || Halves[0].Cells[At5(There)] == EGloamCell::Void; } }
				May[Pass][Index] = bMine;
				if (!bMine) { Half.Cells[Index] = EGloamCell::Void; }
			}
			Settle(Half.Cells, Half.Rooms);
			Prune(Half.Cells);
			MakeWhole(Half.Cells, Half.Rooms, &May[Pass]);
			if (Half.Rooms.Num() < 3 || !IsWhole5(Half.Cells)) { return false; }
			// Before the other half can lie where these once were.
			CheckNotes(Half.Notes, [&Half](const FIntPoint& C) { return IsOpenAt(Half.Cells, C); });
		}

		// Closer together, so that the ways between them are doors and not marches: the second half slides along the seam to where most of the
		// two edges face each other, and then up to the first until two cells of rock are left.
		{
			const FSheet5& Near = Halves[Left];
			const FSheet5& Far = Halves[1 - Left];
			int32 Ends[Side5];
			int32 Starts[Side5];
			for (int32 Y = 0; Y < Side5; ++Y)
			{
				Ends[Y] = -Area5;
				Starts[Y] = Area5;
				for (int32 X = 0; X < Side5; ++X)
				{
					if (Near.Cells[At5(FIntPoint(X, Y))] != EGloamCell::Void) { Ends[Y] = X; }
					if (Starts[Y] == Area5 && Far.Cells[At5(FIntPoint(X, Y))] != EGloamCell::Void) { Starts[Y] = X; }
				}
			}
			const FBounds5 Mine = BoundsOf(Far.Cells);
			int32 BestRows = -1;
			FIntPoint Move(0, 0);
			const int32 Begin = Rng.RandRange(0, 16);
			for (int32 Go = 0; Go < 17; ++Go)
			{
				const int32 Up = (Begin + Go) % 17 - 8;
				if (Mine.Low.Y + Up < 1 || Mine.High.Y + Up > Side5 - 2) { continue; }
				int32 Gap = Area5;
				for (int32 Y = FMath::Max(0, Up); Y < FMath::Min(Side5, Side5 + Up); ++Y)
				{
					for (int32 Row = FMath::Max(0, Y - 2); Row <= FMath::Min(Side5 - 1, Y + 2); ++Row) { Gap = FMath::Min(Gap, Starts[Y - Up] - Ends[Row]); }
				}
				if (Gap >= Side5) { continue; }
				// Where one was cut away for the other they are two cells apart, one of rock. Better to push them back, but only as far as the sheet goes.
				const int32 Slide = FMath::Max(Gap - 3, Mine.High.X - (Side5 - 2));
				if (Gap - Slide < 2) { continue; }
				int32 Rows = 0;
				for (int32 Y = FMath::Max(0, Up); Y < FMath::Min(Side5, Side5 + Up); ++Y) { Rows += Starts[Y - Up] - Ends[Y] - Slide <= 7 ? 1 : 0; }
				if (Rows > BestRows) { BestRows = Rows; Move = FIntPoint(-Slide, Up); }
			}
			if (BestRows < 0) { return false; }
			Remap(Halves[1 - Left], [&Move](const FIntPoint& C) { return C + Move; });
		}

		// One sheet.
		TArray<int32> Owner;
		Owner.Init(INDEX_NONE, Area5);
		for (int32 Which = 0; Which < 2; ++Which)
		{
			for (int32 Index = 0; Index < Area5; ++Index)
			{
				if (Halves[Which].Cells[Index] == EGloamCell::Void) { continue; }
				Out.Cells[Index] = Halves[Which].Cells[Index];
				if (IsOpenAt(Out.Cells, Cell5(Index))) { Owner[Index] = Which; }
			}
			Out.Rooms.Append(Halves[Which].Rooms);
			const FGloamShapeNotes& Mine = Halves[Which].Notes;
			Out.Notes.Fords.Append(Mine.Fords);
			Out.Notes.ShortCuts.Append(Mine.ShortCuts);
			Out.Notes.Lines.Append(Mine.Lines);
			Out.Notes.Wrecked.Append(Mine.Wrecked);
		}

		// The ways between them, spread along the seam.
		const int32 Wanted = Rng.RandRange(2, 4);
		const TSet<FIntPoint> Wading(Out.Notes.Fords);
		TArray<int32> Slices;
		for (int32 Index = 0; Index < Wanted; ++Index) { Slices.Add(Index); }
		Mix5(Slices, Rng);
		FIntPoint Rows(1, Side5 - 2);
		for (const FSheet5& Half : Halves)
		{
			const FBounds5 Mine = BoundsOf(Half.Cells);
			Rows = FIntPoint(FMath::Max(Rows.X, Mine.Low.Y), FMath::Min(Rows.Y, Mine.High.Y));
		}
		TArray<FIntPoint>& Joins = Out.Notes.Joins;
		TArray<EDig> Ground;
		TArray<FIntPoint> Dig;
		int32 Made = 0;
		for (int32 Go = 0; Go < Wanted + 6 && Made < Wanted; ++Go)
		{
			const bool bSliced = Go < Wanted;
			if (!bSliced && Made >= 2) { break; }
			const int32 First = bSliced ? Rows.X + (Rows.Y - Rows.X + 1) * Slices[Go] / Wanted : 1;
			const int32 Last = bSliced ? Rows.X + (Rows.Y - Rows.X + 1) * (Slices[Go] + 1) / Wanted - 1 : Side5 - 2;
			const bool bOverChasm = Go >= Wanted + 2;
			Ground.Init(EDig::No, Area5);
			for (int32 Index = 0; Index < Area5; ++Index)
			{
				const FIntPoint C = Cell5(Index);
				if (!Holds(C) || C.Y < First || C.Y > Last || IsNear5(C, Joins, 3)) { continue; }
				if (Owner[Index] == 0) { Ground[Index] = Wading.Contains(C) ? EDig::No : EDig::From; }
				else if (Owner[Index] == 1) { Ground[Index] = Wading.Contains(C) ? EDig::No : EDig::To; }
				else if (Out.Cells[Index] == EGloamCell::Void || bOverChasm) { Ground[Index] = EDig::Free; }
			}
			if (!FindDig(Ground, bSliced ? 12 : 26, Dig)) { continue; }
			const bool bBroad = Rng.FRand() < 0.45f;
			TArray<FIntPoint> Dug = Dig;
			if (bBroad)
			{
				// Two cells wide, where that touches nothing new.
				const FIntPoint Beside = Dig.Num() > 1 && Dig[0].Y != Dig.Last().Y && Dig[0].X == Dig.Last().X ? FIntPoint(1, 0) : FIntPoint(0, 1);
				for (const FIntPoint& C : Dig) { if (Ground[At5(C + Beside)] == EDig::Free) { Dug.AddUnique(C + Beside); } }
			}
			for (const FIntPoint& C : Dug) { Out.Cells[At5(C)] = EGloamCell::Passage; }
			Joins.Append(Dug);
			++Made;
		}
		if (Made < 2) { return false; }

		// What the seam has cost in rooms hangs on the halves again, on side doors. Never on the joins, nor on ground over the deep beside walls.
		{
			const bool bAllPads = GloamShapes5::HasPads(Shapes[0]) && GloamShapes5::HasPads(Shapes[1]);
			const TArray<int32> Whose = Owner;
			// The half that has fallen behind its share gets them.
			int32 Ground5[2] = {};
			for (const int32 Half : Whose) { if (Half != INDEX_NONE) { ++Ground5[Half]; } }
			const double Share = static_cast<double>(Ground5[0]) / FMath::Max(1, Ground5[0] + Ground5[1]);
			const int32 Only = Share > 0.62 ? 1 : (Share < 0.57 ? 0 : INDEX_NONE);
			const bool bOnly = Only != INDEX_NONE && (bAllPads || !GloamShapes5::HasPads(Shapes[Only]));
			Grow(Out, Rng, Target, [&](const FIntPoint& C)
			{
				const int32 Half = Whose[At5(C)];
				return Half != INDEX_NONE && (!bOnly || Half == Only) && (bAllPads || !GloamShapes5::HasPads(Shapes[Half])) && !Wading.Contains(C);
			});
			const TSet<FIntPoint> Between(Joins);
			// Every new room belongs to the half its door is in.
			for (bool bMore = true; bMore;)
			{
				bMore = false;
				for (int32 Index = 0; Index < Area5; ++Index)
				{
					const FIntPoint C = Cell5(Index);
					if (Owner[Index] != INDEX_NONE || !IsOpenAt(Out.Cells, C) || Between.Contains(C)) { continue; }
					for (const FIntPoint& Way : Ways5) { if (Owner[Index] == INDEX_NONE && !Between.Contains(C + Way)) { Owner[Index] = Owner[At5(C + Way)]; } }
					bMore |= Owner[Index] != INDEX_NONE;
				}
			}
			// One shape with a corner of another is not two shapes.
			int32 Ends[2] = {};
			for (const int32 Half : Owner) { if (Half != INDEX_NONE) { ++Ends[Half]; } }
			if (FMath::Max(Ends[0], Ends[1]) * 100 > (Ends[0] + Ends[1]) * 72) { return false; }
		}

		// Ground that stands over the deep keeps its edges beside a half that has walls: the rock around it is gone.
		for (int32 Which = 0; Which < 2; ++Which)
		{
			if (!GloamShapes5::HasPads(Shapes[Which]) || GloamShapes5::HasPads(Shapes[1 - Which])) { continue; }
			TArray<int32> Deep;
			for (int32 Index = 0; Index < Area5; ++Index)
			{
				const FIntPoint C = Cell5(Index);
				if (Out.Cells[Index] != EGloamCell::Void || !Holds(C)) { continue; }
				bool bNear = false;
				bool bOther = false;
				for (int32 Near = 0; Near < 25; ++Near)
				{
					const FIntPoint Off(Near % 5 - 2, Near / 5 - 2);
					if (!Holds(C + Off)) { continue; }
					const int32 Whose = Owner[At5(C + Off)];
					bNear |= Whose == Which;
					bOther |= Whose == 1 - Which && FMath::Abs(Off.X) <= 1 && FMath::Abs(Off.Y) <= 1;
				}
				if (bNear && !bOther) { Deep.Add(Index); }
			}
			for (const int32 Index : Deep) { Out.Cells[Index] = EGloamCell::Blocked; }
		}
		if (bUpright) { Remap(Out, [](const FIntPoint& C) { return FIntPoint(C.Y, C.X); }); }
		return true;
	}

	// ------------------------------------------------------------ Which shape

	// How often each of the eight shapes after the first five comes, in each band of five floors. The bands repeat.
	struct FShare5 { EGloamShape5 Shape; float Shares[5]; };
	const FShare5 Shares5[] =
	{
		{ EGloamShape5::LongCut,   { 0.9f, 1.0f, 0.8f, 1.1f, 0.9f } },
		{ EGloamShape5::Quarter,   { 0.9f, 0.8f, 1.1f, 0.9f, 1.0f } },
		{ EGloamShape5::Streets,   { 1.3f, 0.8f, 1.0f, 0.8f, 1.2f } },
		{ EGloamShape5::River,     { 1.2f, 1.3f, 0.7f, 1.0f, 0.8f } },
		{ EGloamShape5::Spiral,    { 0.7f, 1.0f, 1.3f, 0.9f, 1.1f } },
		{ EGloamShape5::TwinHalls, { 1.1f, 0.8f, 1.2f, 1.3f, 0.7f } },
		{ EGloamShape5::Islands,   { 0.7f, 1.3f, 0.8f, 1.0f, 1.3f } },
		{ EGloamShape5::GreatRoom, { 1.0f, 0.9f, 1.1f, 1.2f, 1.0f } },
	};
	constexpr float OldShare = 0.38f;       // of all plain floors keep one of the first five

	float ShareOf(const FShare5& Row, int32 Floor)
	{
		// Without the trial of round four its two shapes stay away here too.
		if (Row.Shape == EGloamShape5::LongCut || Row.Shape == EGloamShape5::Quarter)
		{
			static const TConsoleVariableData<int32>* const Four = IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("Gloam.Trial.Shapes"));
			if (Four && Four->GetValueOnAnyThread() == 0) { return 0.f; }
		}
		// The first floor is one of those that are easy to read.
		if (Floor <= 1 && Row.Shape != EGloamShape5::Streets && Row.Shape != EGloamShape5::River && Row.Shape != EGloamShape5::TwinHalls) { return 0.f; }
		return Row.Shares[((FMath::Max(Floor, 1) - 1) / GloamConst::BossEvery) % 5];
	}

	EGloamShape5 PickShape(FRandomStream& Dice, int32 Floor, EGloamShape5 Not, float EachOld)
	{
		float Sum = 0.f;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			float Left = Pass == 0 ? 0.f : Dice.FRand() * Sum;
			for (int32 Index = 1; Index < static_cast<int32>(EGloamShape5::Count); ++Index)
			{
				const EGloamShape5 Shape = static_cast<EGloamShape5>(Index);
				if (Shape == Not) { continue; }
				float Share = EachOld;
				for (const FShare5& Row : Shares5) { if (Row.Shape == Shape) { Share = ShareOf(Row, Floor); } }
				if (Share <= 0.f) { continue; }
				if (Pass == 0) { Sum += Share; continue; }
				Left -= Share;
				if (Left <= 0.f) { return Shape; }
			}
		}
		return EGloamShape5::GreatRoom;
	}
}

// ---------------------------------------------------------------- What everybody may ask

bool GloamShapes5::IsNew(EGloamShape5 Shape) { return Shape >= EGloamShape5::Streets && Shape < EGloamShape5::Count; }

bool GloamShapes5::HasPads(EGloamShape5 Shape) { return Shape == EGloamShape5::Causeways || Shape == EGloamShape5::Islands; }

EGloamShape5 GloamShapes5::ShapeOf(EGloamFloorStyle Style)
{
	switch (Style)
	{
	case EGloamFloorStyle::Rings:     return EGloamShape5::Rings;
	case EGloamFloorStyle::Galleries: return EGloamShape5::Galleries;
	case EGloamFloorStyle::SiltCaves: return EGloamShape5::SiltCaves;
	case EGloamFloorStyle::Causeways: return EGloamShape5::Causeways;
	case EGloamFloorStyle::Hive:      return EGloamShape5::Hive;
	default:                          return EGloamShape5::None;
	}
}

EGloamFloorStyle GloamShapes5::StyleOf(EGloamShape5 Shape)
{
	switch (Shape)
	{
	case EGloamShape5::Rings:
	case EGloamShape5::Spiral:    return EGloamFloorStyle::Rings;
	case EGloamShape5::SiltCaves: return EGloamFloorStyle::SiltCaves;
	case EGloamShape5::Causeways:
	case EGloamShape5::Islands:   return EGloamFloorStyle::Causeways;
	case EGloamShape5::Hive:
	case EGloamShape5::Quarter:
	case EGloamShape5::Streets:   return EGloamFloorStyle::Hive;
	default:                      return EGloamFloorStyle::Galleries;
	}
}

FGloamFaces GloamShapes5::FacesFor(int32 Seed, EGloamFloorStyle Style, int32 Floor, EGloamBiome Biome)
{
	using namespace GloamShapes5Local;
	const EGloamShape5 Old = ShapeOf(Style);
	// Boss floors and the harbour have shapes of their own.
	if (Old == EGloamShape5::None) { return {}; }
	if (bForced5) { return Forced5; }
	const int32 Switch = SwitchFive.GetValueOnAnyThread();
	if (Switch <= 0) { return {}; }
	if (Switch > 1)
	{
		const int32 Most = static_cast<int32>(EGloamShape5::Count) - 1;
		FGloamFaces Asked{ static_cast<EGloamShape5>(FMath::Clamp(Switch - 1, 1, Most)), static_cast<EGloamShape5>(FMath::Clamp(SwitchSecond.GetValueOnAnyThread() - 1, 0, Most)) };
		if (Asked.Second == Asked.First) { Asked.Second = EGloamShape5::None; }
		return Asked;
	}
	// Somebody asks for one shape of round four on every floor. By itself it never touches Rings in a region of the first seven.
	if (GloamShapes4::ShapeFor(Seed, EGloamFloorStyle::Rings, EGloamBiome::DrownedHalls) != EGloamShape4::None) { return {}; }

	FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x5D45u)));
	const float Region = Dice.FRand();
	const float Kind = Dice.FRand();
	const float Half = Dice.FRand();
	FGloamFaces Out;
	Out.First = Kind < OldShare ? Old : PickShape(Dice, Floor, EGloamShape5::None, 0.f);
	// Bellglass Town is a city, so there are streets on every floor of it. The Sleeper likes long ways down its throat.
	if (Biome == EGloamBiome::Town) { Out.First = Kind < 0.85f ? EGloamShape5::Streets : EGloamShape5::Quarter; }
	if (Region < 0.4f && Biome == EGloamBiome::Maw) { Out.First = Kind < 0.4f ? EGloamShape5::River : (Kind < 0.7f ? EGloamShape5::Spiral : EGloamShape5::LongCut); }
	// The Rootwell winds round its shaft and along its roots.
	if (Region < 0.4f && Biome == EGloamBiome::Rootwell) { Out.First = Kind < 0.6f ? EGloamShape5::Spiral : EGloamShape5::River; }
	// An atlas coast favours two silhouettes. The rest is still open to all shapes and to mixed floors.
	if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome); Land && Region < 0.52f)
	{
		Out.First = Kind < 0.63f ? Land->First : Land->Second;
	}
	if (Floor >= PairFromFloor && Half < PairShare)
	{
		Out.Second = PickShape(Dice, Floor, Out.First, 0.95f);
		// Walls and lights follow the larger half. Ground over the deep brings its own edges along, so it is the smaller one beside walls.
		if (HasPads(Out.First) && !HasPads(Out.Second)) { Swap(Out.First, Out.Second); }
	}
	if (Biome == EGloamBiome::Town && Out.First == EGloamShape5::Quarter) { Out.Second = EGloamShape5::Streets; }
	// A region that always has levels cannot fall back to a flat floor. Rock and ground over the deep do not stand beside each other there,
	// so the plate names one of them only.
	if (GloamLevels::MustHave(Biome) && Out.Second != EGloamShape5::None && HasPads(Out.First) != HasPads(Out.Second)) { Out.Second = EGloamShape5::None; }
	return Out;
}

bool GloamShapes5::Draw(int32 Seed, FRandomStream& Rng, int32 Target, int32 Floor, EGloamFloorStyle& Style, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms,
	FGloamShapeNotes& Notes, FCarveOld Old, EGloamBiome Biome)
{
	using namespace GloamShapes5Local;
	const FGloamFaces Faces = FacesFor(Seed, Style, Floor, Biome);
	if (Faces.First == EGloamShape5::None || Cells.Num() != Area5) { return false; }
	FSheet5 Sheet;
	if (Faces.Second != EGloamShape5::None)
	{
		if (!DrawPair(Faces, Sheet, Rng, Target, Old)) { Sheet.Notes.bRefused = true; }
	}
	else
	{
		DrawOne(Faces.First, Sheet, Rng, Target, Old);
		if (IsNew(Faces.First) && !Sheet.Notes.bRefused) { Tidy(Sheet, Rng, Faces.First == EGloamShape5::Spiral ? 2 : 1); }
		else if (!IsNew(Faces.First) && SoftensOldFloors()) { Soften(Sheet.Cells, Sheet.Rooms, Rng); }
	}
	CheckNotes(Sheet.Notes, [&Sheet](const FIntPoint& C) { return IsOpenAt(Sheet.Cells, C); });
	Style = StyleOf(Faces.First);
	Cells = MoveTemp(Sheet.Cells);
	Rooms = MoveTemp(Sheet.Rooms);
	Notes = MoveTemp(Sheet.Notes);
	Notes.First = Faces.First;
	Notes.Second = Faces.Second;
	return true;
}

bool GloamShapes5::DrawLevel(const FGloamFaces& Faces, EGloamShape5& Shape, FRandomStream& Rng, int32 Target, EGloamFloorStyle& Style, TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms)
{
	using namespace GloamShapes5Local;
	if (Faces.First == EGloamShape5::None || Cells.Num() != Area5) { return false; }
	// Ground over the deep and rock beside each other would need two kinds of edges, and a floor of several levels is dressed in one.
	const bool bPads = Style == EGloamFloorStyle::Causeways;
	const bool bPromised = Shape != EGloamShape5::None;
	const float Roll = Rng.FRand();
	if (bPromised) { if (!IsNew(Shape) && Shape != EGloamShape5::LongCut && Shape != EGloamShape5::Quarter) { return false; } }
	else if (bPads) { if (Roll < (Faces.First == EGloamShape5::Islands ? 0.7f : 0.35f)) { Shape = EGloamShape5::Islands; } }
	else if (Roll < 0.6f)
	{
		// The styles of the levels differ from each other, and so do these.
		switch (Style)
		{
		case EGloamFloorStyle::Rings:     Shape = EGloamShape5::Spiral; break;
		case EGloamFloorStyle::Hive:      Shape = EGloamShape5::Streets; break;
		case EGloamFloorStyle::SiltCaves: Shape = EGloamShape5::River; break;
		default:                          Shape = Roll < 0.3f ? EGloamShape5::TwinHalls : EGloamShape5::GreatRoom; break;
		}
		if (Shape == Faces.First || Shape == Faces.Second) { Shape = EGloamShape5::None; }
	}
	if (Shape == EGloamShape5::None) { return false; }
	FSheet5 Sheet;
	// These two always make a few rooms more than asked for, and a level may not.
	const int32 Ask = Shape == EGloamShape5::Spiral ? FMath::Max(3, Target - 2) : (Shape == EGloamShape5::Islands ? Target - 1 : Target);
	DrawOne(Shape, Sheet, Rng, Ask, [](EGloamFloorStyle, FRandomStream&, int32, TArray<EGloamCell>&, TArray<FGloamRoom>&) {});
	if (Sheet.Notes.bRefused)
	{
		if (bPromised) { Rooms.Reset(); return true; }
		Shape = EGloamShape5::None;
		return false;
	}
	if (IsNew(Shape)) { Tidy(Sheet, Rng, 1); }
	Style = StyleOf(Shape);
	Cells = MoveTemp(Sheet.Cells);
	Rooms = MoveTemp(Sheet.Rooms);
	return true;
}

void GloamShapes5::Recheck(FGloamLayout& Layout)
{
	GloamShapes5Local::CheckNotes(Layout.Notes, [&Layout](const FIntPoint& C) { return Layout.IsOpen(C); });
}

bool GloamShapes5::SoftensOldFloors() { return GloamShapes5Local::SwitchOutlines.GetValueOnAnyThread() >= 2; }

void GloamShapes5::Soften(TArray<EGloamCell>& Cells, TArray<FGloamRoom>& Rooms, FRandomStream& Rng)
{
	using namespace GloamShapes5Local;
	if (Cells.Num() != Area5) { return; }
	auto Is = [&Cells](const FIntPoint& C, EGloamCell Kind) { return Holds(C) && Cells[At5(C)] == Kind; };
	auto HasDoor = [&Is](const FIntPoint& C)
	{
		for (int32 Near = 0; Near < 9; ++Near) { if (Is(C + FIntPoint(Near % 3 - 1, Near / 3 - 1), EGloamCell::Passage)) { return true; } }
		return false;
	};
	for (FGloamRoom& Room : Rooms)
	{
		const float Roll = Rng.FRand();
		if (Room.bHub || Room.Cells.Num() < 12 || Roll < 0.3f) { continue; }
		if (Roll < 0.68f)
		{
			// Corners. A cell goes only where the room is four cells deep both ways, so nothing gets narrow and nothing is parted.
			TArray<FIntPoint> Corners;
			for (const FIntPoint& C : Room.Cells)
			{
				for (int32 Turn = 0; Turn < 4; ++Turn)
				{
					const FIntPoint A = Ways5[Turn];
					const FIntPoint B = Ways5[(Turn + 1) % 4];
					if (!Is(C + A, EGloamCell::Void) || !Is(C + B, EGloamCell::Void)) { continue; }
					bool bDeep = Is(C - A - B, EGloamCell::Room);
					for (int32 Step = 1; Step <= 3 && bDeep; ++Step) { bDeep = Is(C - A * Step, EGloamCell::Room) && Is(C - B * Step, EGloamCell::Room); }
					if (bDeep && !HasDoor(C)) { Corners.Add(C); }
				}
			}
			Mix5(Corners, Rng);
			const int32 Most = Rng.RandRange(1, 4);
			for (int32 Index = 0; Index < Corners.Num() && Index < Most; ++Index)
			{
				const FIntPoint C = Corners[Index];
				if (FMath::Abs(C.X - Room.Centre.X) <= 1 && FMath::Abs(C.Y - Room.Centre.Y) <= 1) { continue; }
				Cells[At5(C)] = EGloamCell::Void;
				Room.Cells.RemoveSingle(C);
			}
			continue;
		}
		// Bays: three cells, one deep, in the middle of a wall with rock behind it.
		int32 Bays = Rng.RandRange(1, 2);
		for (int32 Go = 0; Go < 24 && Bays > 0; ++Go)
		{
			const FIntPoint C = Room.Cells[Rng.RandRange(0, Room.Cells.Num() - 1)];
			const FIntPoint Way = Ways5[Rng.RandRange(0, 3)];
			const FIntPoint Across(Way.Y, Way.X);
			bool bGood = true;
			for (int32 Off = -2; Off <= 2 && bGood; ++Off)
			{
				bGood = Is(C + Across * Off, EGloamCell::Room) && Room.Cells.Contains(C + Across * Off)
					&& Is(C + Across * Off + Way, EGloamCell::Void) && Is(C + Across * Off + Way * 2, EGloamCell::Void);
			}
			if (!bGood || !Holds(C + Way * 2)) { continue; }
			for (int32 Off = -1; Off <= 1; ++Off)
			{
				Cells[At5(C + Across * Off + Way)] = EGloamCell::Room;
				Room.Cells.Add(C + Across * Off + Way);
			}
			--Bays;
		}
	}
}

bool GloamShapes5::IsStale(const FGloamFaces& Now, TConstArrayView<FGloamFaces> Last)
{
	for (const FGloamFaces& Before : Last)
	{
		for (const EGloamShape5 Shape : { Now.First, Now.Second })
		{
			if (Shape != EGloamShape5::None && (Shape == Before.First || Shape == Before.Second)) { return true; }
		}
	}
	return false;
}

int32 GloamShapes5::FreshSeed(int32 Seed, int32 Floor, EGloamBiome Biome, TConstArrayView<FGloamFaces> Last, TFunctionRef<EGloamFloorStyle(int32 Number)> Rolls)
{
	int32 Now = Seed;
	for (int32 Go = 1; Go < 64 && IsStale(FacesFor(Now, Rolls(Now), Floor, Biome), Last); ++Go)
	{
		Now = static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x51A70000u + static_cast<uint32>(Go)));
		// Zero means "no number" to the game.
		if (Now == 0) { Now = Go; }
	}
	return Now;
}

const TCHAR* GloamShapes5::ShapeName(EGloamShape5 Shape)
{
	static const TCHAR* Names[] = { TEXT("None"), TEXT("Rings"), TEXT("Galleries"), TEXT("SiltCaves"), TEXT("Causeways"), TEXT("Hive"), TEXT("LongCut"), TEXT("Quarter"),
		TEXT("Streets"), TEXT("River"), TEXT("Spiral"), TEXT("TwinHalls"), TEXT("Islands"), TEXT("GreatRoom") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamShape5::Count), "One name for each shape");
	return Shape < EGloamShape5::Count ? Names[static_cast<int32>(Shape)] : TEXT("?");
}

FText GloamShapes5::ShapeLine(EGloamShape5 Shape)
{
	switch (Shape)
	{
	case EGloamShape5::Rings:     return LOCTEXT("LineRings", "The Ring Walks");
	case EGloamShape5::Galleries: return LOCTEXT("LineGalleries", "The Long Galleries");
	case EGloamShape5::SiltCaves: return LOCTEXT("LineCaves", "The Silt Caves");
	case EGloamShape5::Causeways: return LOCTEXT("LineCauseways", "The Causeways");
	case EGloamShape5::Hive:      return LOCTEXT("LineHive", "The Hive");
	case EGloamShape5::LongCut:   return LOCTEXT("LineLongCut", "The Long Cut");
	case EGloamShape5::Quarter:   return LOCTEXT("LineQuarter", "The Quarter");
	case EGloamShape5::Streets:   return LOCTEXT("LineStreets", "The Drowned Streets");
	case EGloamShape5::River:     return LOCTEXT("LineRiver", "The River Under All");
	case EGloamShape5::Spiral:    return LOCTEXT("LineSpiral", "The Slow Spiral");
	case EGloamShape5::TwinHalls: return LOCTEXT("LineTwinHalls", "The Twin Halls, one of them wrecked");
	case EGloamShape5::Islands:   return LOCTEXT("LineIslands", "The Scattered Isles");
	case EGloamShape5::GreatRoom: return LOCTEXT("LineGreatRoom", "The Great Room");
	default:                      return FText::GetEmpty();
	}
}

FText GloamShapes5::LineOf(const FGloamShapeNotes& Notes)
{
	if (!Notes.IsPair()) { return ShapeLine(Notes.First); }
	auto After = [](EGloamShape5 Shape)
	{
		switch (Shape)
		{
		case EGloamShape5::Rings:     return LOCTEXT("ThenRings", "ring walks");
		case EGloamShape5::Galleries: return LOCTEXT("ThenGalleries", "long galleries");
		case EGloamShape5::SiltCaves: return LOCTEXT("ThenCaves", "silt caves");
		case EGloamShape5::Causeways: return LOCTEXT("ThenCauseways", "causeways");
		case EGloamShape5::Hive:      return LOCTEXT("ThenHive", "a hive");
		case EGloamShape5::LongCut:   return LOCTEXT("ThenLongCut", "a long cut");
		case EGloamShape5::Quarter:   return LOCTEXT("ThenQuarter", "crooked lanes");
		case EGloamShape5::Streets:   return LOCTEXT("ThenStreets", "drowned streets");
		case EGloamShape5::River:     return LOCTEXT("ThenRiver", "a river");
		case EGloamShape5::Spiral:    return LOCTEXT("ThenSpiral", "a spiral");
		case EGloamShape5::TwinHalls: return LOCTEXT("ThenTwinHalls", "twin halls");
		case EGloamShape5::Islands:   return LOCTEXT("ThenIslands", "scattered isles");
		default:                      return LOCTEXT("ThenGreatRoom", "one great room");
		}
	};
	const FText First = Notes.First == EGloamShape5::TwinHalls ? LOCTEXT("LineTwinShort", "The Twin Halls") : ShapeLine(Notes.First);
	return FText::Format(LOCTEXT("TwoShapes", "{0}, then {1}"), First, After(Notes.Second));
}

GloamShapes5::FForce::FForce(EGloamShape5 First, EGloamShape5 Second) : Before(GloamShapes5Local::Forced5), bBefore(GloamShapes5Local::bForced5)
{
	GloamShapes5Local::Forced5 = { First, First == Second ? EGloamShape5::None : Second };
	GloamShapes5Local::bForced5 = true;
}

GloamShapes5::FForce::~FForce()
{
	GloamShapes5Local::Forced5 = Before;
	GloamShapes5Local::bForced5 = bBefore;
}

#undef LOCTEXT_NAMESPACE
