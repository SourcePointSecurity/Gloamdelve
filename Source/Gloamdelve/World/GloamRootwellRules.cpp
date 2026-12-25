#include "GloamRootwellRules.h"

#include "GloamFloorPlan.h"
#include "GloamLayoutNotes5.h"
#include "GloamLevels.h"
#include "Rules/GloamDice.h"

namespace GloamRootwellRulesLocal
{
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	// What each roll is for. Kept apart by Which; turns and draws use Part for their number.
	enum : int32 { RollDig = 1, RollDoors = 2, RollTurn = 3, RollBuds = 4, RollDraws = 5, RollHazard = 6 };

	int32 Around(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	template <typename T>
	void Mix(TArray<T>& List, FRandomStream& Dice)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Dice.RandRange(0, Index)); }
	}

	// Something stands there, or somebody arrives there.
	bool IsKept(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (C == Layout.Start || C == Layout.Exit || C == Layout.EventCell || C == Layout.ShrineCell || C == Layout.BossCell) { return true; }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C) || Layout.Ways.Hatches.Contains(C) || Layout.Ways.Kept.Contains(C)) { return true; }
		if (Layout.Levels.IsMouth(C, 1)) { return true; }
		if (Layout.Cuts.ContainsByPredicate([&C](const FGloamCut& Cut) { return Cut.Cell == C; })) { return true; }       // a slanted wall runs through it
		for (const FGloamNook& Nook : Layout.Secrets) { if (C == Nook.Door) { return true; } }
		return Layout.Vault.IsValid() && C == Layout.Vault.Door;
	}

	// The same as FGloamFloorInfo::CellToWorld, from the plan alone.
	FVector World(const FGloamLayout& Layout, const FIntPoint& C)
	{
		return FVector((C.X + 0.5 - Layout.Width * 0.5) * GloamConst::CellSize, (C.Y + 0.5 - Layout.Height * 0.5) * GloamConst::CellSize, 0.0);
	}

	// Nothing stands where the frames go or where one steps through them.
	bool IsClear(const FGloamLayout& Layout, const FGloamFlowGrid& Grid, const FGloamDoorway& Door)
	{
		const FVector Way(Door.Way().X, Door.Way().Y, 0.0);
		const FVector Across(-Way.Y, Way.X, 0.0);
		for (int32 Step = 0; Step < Door.Width(); ++Step)
		{
			const FVector Line = World(Layout, Door.Inside[Step]) + Way * (GloamConst::CellSize * 0.5 + GloamRootwell::WallOut);
			if (!Grid.IsFree(World(Layout, Door.Inside[Step]), 45.f) || !Grid.IsFree(World(Layout, Door.Outside[Step]), 45.f)) { return false; }
			if (!Grid.IsFree(Line, 45.f) || !Grid.IsFree(Line + Across * 150.0, 40.f) || !Grid.IsFree(Line - Across * 150.0, 40.f)) { return false; }
		}
		return true;
	}

	// The hatches of a floor lie apart from each other, so that a choice between them is one.
	bool AreHatchesApart(const FGloamLayout& Layout)
	{
		TArray<FIntPoint> All = Layout.Ways.Hatches;
		All.AddUnique(Layout.Exit);
		for (int32 A = 0; A + 1 < All.Num(); ++A)
		{
			const TArray<int32> Steps = GloamLevels::Distances(Layout, All[A]);
			for (int32 B = A + 1; B < All.Num(); ++B)
			{
				const int32 Far = Steps[All[B].Y * Layout.Width + All[B].X];
				if (Far != INDEX_NONE && Far < GloamFloorPlans::HatchesApart) { return false; }
			}
		}
		return true;
	}

	bool IsNearHazard(const FGloamLayout& Layout, const FIntPoint& C, int32 Reach)
	{
		return Layout.HazardCells.ContainsByPredicate([&C, Reach](const FIntPoint& Hazard) { return Around(C, Hazard) < Reach; });
	}

	// The shut rooms and one cell around them: nobody digs there, or a secret would lie open.
	bool IsNearNook(const FGloamLayout& Layout, const FIntPoint& C)
	{
		auto Beside = [&C](const FGloamNook& Nook)
		{
			return Around(C, Nook.Throat) <= 1 || Around(C, Nook.Door) <= 1 || Nook.Cells.ContainsByPredicate([&C](const FIntPoint& Cell) { return Around(C, Cell) <= 1; });
		};
		for (const FGloamNook& Nook : Layout.Secrets) { if (Beside(Nook)) { return true; } }
		return Layout.Vault.IsValid() && Beside(Layout.Vault);
	}

	FGloamFlowGrid GridOf(const FGloamLayout& Layout)
	{
		FGloamFloorInfo Facts;
		Facts.Width = Layout.Width;
		Facts.Height = Layout.Height;
		Facts.Cells = Layout.Cells;
		Facts.Start = Layout.Start;
		FGloamFlowGrid Grid;
		Grid.Load(Facts);
		return Grid;
	}

	// All that may carry a door by its place. Whether it can be shut is another question.
	TArray<FGloamDoorway> Places(const FGloamLayout& Layout, const FGloamExtras* Extras)
	{
		TArray<FGloamDoorway> Found = GloamWings::Doorways(Layout);
		Found.RemoveAll([&Layout, Extras](const FGloamDoorway& Door)
		{
			if (Door.Width() < 1 || Door.Width() > GloamRootwell::WidestDoor) { return true; }
			if (Extras && Extras->RestRoom != INDEX_NONE && (Door.Room == Extras->RestRoom || Door.Beyond == Extras->RestRoom)) { return true; }
			for (int32 Step = 0; Step < Door.Width(); ++Step)
			{
				for (const FIntPoint& C : { Door.Inside[Step], Door.Outside[Step] })
				{
					if (IsKept(Layout, C) || IsNearHazard(Layout, C, GloamRootwell::NearHazard) || (Extras && Extras->Keep.Contains(C))) { return true; }
				}
			}
			return false;
		});
		return Found;
	}

	struct FDig
	{
		TArray<FIntPoint> Cells;
		FIntPoint From = FIntPoint(-1, -1);
		FIntPoint To = FIntPoint(-1, -1);
	};

	// Straight through solid ground, from one room to another of the same level.
	void FindDigs(const FGloamLayout& Layout, int32 Level, TArray<FDig>& Out)
	{
		int32 Count = 0;
		const TArray<int32> Region = GloamWings::Regions(Layout, Count);
		auto Of = [&Layout, &Region](const FIntPoint& C) { return Layout.IsOpen(C) ? Region[C.Y * Layout.Width + C.X] : INDEX_NONE; };
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			if (Layout.Rooms[Room].bHub || Layout.Levels.LevelOf(Layout.Rooms[Room].Centre) != Level) { continue; }
			for (const FIntPoint& From : Layout.Rooms[Room].Cells)
			{
				if (!Layout.IsOpen(From) || IsKept(Layout, From) || IsNearHazard(Layout, From, GloamRootwell::NearHazard)) { continue; }
				// Two of the four ways: the other two would find every passage again from its far end.
				for (int32 Side = 0; Side < 2; ++Side)
				{
					const FIntPoint Way = Ways[Side];
					const FIntPoint Aside(Way.Y, Way.X);
					FDig Dig;
					Dig.From = From;
					FIntPoint C = From + Way;
					for (int32 Step = 0; Step < GloamRootwell::LongestDig && Layout.At(C) == EGloamCell::Void; ++Step, C = C + Way)
					{
						if (C.X < 1 || C.Y < 1 || C.X >= Layout.Width - 1 || C.Y >= Layout.Height - 1) { break; }
						// Walls on both sides all the way, or it would open a third room as well.
						if (Layout.At(C + Aside) != EGloamCell::Void || Layout.At(C - Aside) != EGloamCell::Void) { break; }
						if (IsNearNook(Layout, C) || Layout.Levels.IsMouth(C, 1)) { break; }
						Dig.Cells.Add(C);
					}
					const int32 There = Of(C);
					if (Dig.Cells.Num() == 0 || There == INDEX_NONE || There >= Layout.Rooms.Num() || There == Room || C != Dig.Cells.Last() + Way) { continue; }
					if (Layout.Rooms[There].bHub || Layout.Levels.LevelOf(C) != Level || IsKept(Layout, C) || IsNearHazard(Layout, C, GloamRootwell::NearHazard)) { continue; }
					Dig.To = C;
					Out.Add(MoveTemp(Dig));
				}
			}
		}
	}

	// As many as possible, one after the other. Leaves the grid as it was.
	int32 ShutGreedily(FGloamFlowGrid& Grid, const TArray<FGloamDoorway>& Doors, const TArray<int32>& Turn, int32 Most, uint32& OutBits)
	{
		OutBits = 0;
		int32 Count = 0;
		for (const int32 Index : Turn)
		{
			if (Count >= Most) { break; }
			if (!GloamRootwell::MayShut(Grid, Doors[Index])) { continue; }
			GloamRootwell::Gate(Grid, Doors[Index], true);
			OutBits |= 1u << Index;
			++Count;
		}
		for (const int32 Index : Turn) { if (OutBits & (1u << Index)) { GloamRootwell::Gate(Grid, Doors[Index], false); } }
		return Count;
	}
}

// ---------------------------------------------------------------- Hazards, buds, the well

GloamRootwell::EHazard GloamRootwell::HazardAt(int32 Seed, int32 Index)
{
	const int32 First = GloamDice::Stream(Seed, GloamDice::EWho::Root, GloamRootwellRulesLocal::RollHazard).RandRange(0, 2);          // which of the three it begins with
	return (FMath::Max(Index, 0) + First) % 3 == 2 ? EHazard::Tap : EHazard::Loop;
}

TArray<FVector> GloamRootwell::Buds(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FGloamFlowGrid& Grid, int32 Seed)
{
	using namespace GloamRootwellRulesLocal;
	FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Root, RollBuds);
	TArray<int32> Rooms;
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { if (Room != Layout.StartRoom) { Rooms.Add(Room); } }
	Mix(Rooms, Dice);
	TArray<FVector> Out;
	// Round and round, so that they lie far apart from each other: one in each room before any gets its second.
	for (int32 Round = 0; Round < 2 && Out.Num() < MostBuds; ++Round)
	{
		for (const int32 Room : Rooms)
		{
			if (Out.Num() >= MostBuds) { break; }
			TArray<FIntPoint> Cells = Layout.Rooms[Room].Cells;
			Mix(Cells, Dice);
			for (const FIntPoint& C : Cells)
			{
				if (!Layout.IsOpen(C) || IsKept(Layout, C) || IsNearHazard(Layout, C, 2)) { continue; }
				int32 Wall = INDEX_NONE;
				bool bMouth = false;
				for (int32 Side = 0; Side < 4; ++Side)
				{
					const EGloamCell Next = Layout.At(C + Ways[Side]);
					bMouth = bMouth || Next == EGloamCell::Passage;
					if (Next == EGloamCell::Void && Wall == INDEX_NONE) { Wall = Side; }
				}
				if (Wall == INDEX_NONE || bMouth) { continue; }
				const FVector At = Info.CellToWorld(C) + FVector(Ways[Wall].X, Ways[Wall].Y, 0.0) * BudSide;
				if (!Grid.IsFree(At, 55.f)) { continue; }
				if (Out.ContainsByPredicate([&At](const FVector& Other) { return FVector::DistSquared2D(Other, At) < FMath::Square(700.0); })) { continue; }
				Out.Add(At);
				break;
			}
		}
	}
	return Out;
}

GloamRootwell::EDraw GloamRootwell::DrawAt(int32 Seed, int32 Number)
{
	using namespace GloamRootwellRulesLocal;
	FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Root, RollDraws);
	TArray<EDraw> Lots = { EDraw::Filings, EDraw::Heartroot, EDraw::Tonic, EDraw::Find, EDraw::Guests };
	Mix(Lots, Dice);
	// Nobody who tries a well for the first time in his life should be punished for it.
	if (Lots[0] == EDraw::Guests) { Lots.Swap(0, 1); }
	return Lots[FMath::Clamp(Number, 0, Lots.Num() - 1)];
}

// ---------------------------------------------------------------- Doors

bool GloamRootwell::HasDoors(const FGloamFloorInfo& Info)
{
	return Info.Biome == EGloamBiome::Rootwell && !Info.bBossFloor && !Info.IsMooring() && !Info.Below.HasOwnPlan();
}

void GloamRootwell::Gate(FGloamFlowGrid& Grid, const FGloamDoorway& Door, bool bShut)
{
	for (int32 Step = 0; Step < Door.Width(); ++Step) { Grid.SetGate(Door.Inside[Step], Door.Outside[Step], bShut); }
}

bool GloamRootwell::MayShut(FGloamFlowGrid& Grid, const FGloamDoorway& Door)
{
	if (Door.Width() < 1) { return false; }
	Gate(Grid, Door, true);
	Grid.FlowFrom(Door.Inside[0]);
	bool bWhole = true;
	for (int32 Step = 0; bWhole && Step < Door.Width(); ++Step)
	{
		bWhole = Grid.StepsAt(Door.Inside[Step]) != MAX_int32 && Grid.StepsAt(Door.Outside[Step]) != MAX_int32;
	}
	Gate(Grid, Door, false);
	return bWhole;
}

TArray<FGloamDoorway> GloamRootwell::Choose(const FGloamLayout& Layout, const FGloamExtras* Extras, FGloamFlowGrid Grid, int32 Seed)
{
	using namespace GloamRootwellRulesLocal;
	if (Extras)
	{
		for (const FGloamDoorPlan& Door : Extras->Doors) { if (Door.Use != EGloamDoorUse::Plain) { Gate(Grid, Door.At, true); } }
	}
	TArray<FGloamDoorway> Found = Places(Layout, Extras);
	Found.RemoveAll([&Layout, &Grid](const FGloamDoorway& Door) { return !IsClear(Layout, Grid, Door); });
	FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Root, RollDoors);
	Mix(Found, Dice);
	TArray<FGloamDoorway> Out;
	TArray<int32> OnLevel;
	OnLevel.Init(0, Layout.Levels.Num());
	TArray<int32> Behind;                       // passages that have a door at one end
	// A second door on the same passage changes nothing, so it comes only when a level would have too few.
	for (int32 Round = 0; Round < 2; ++Round)
	{
		for (const FGloamDoorway& Door : Found)
		{
			int32& Here = OnLevel[FMath::Clamp(Layout.Levels.LevelOf(Door.Inside[0]), 0, OnLevel.Num() - 1)];
			if (Out.Num() >= MostDoors || Here >= (Round == 0 ? MostOnLevel : 2)) { continue; }
			if (Round == 0 && Behind.Contains(Door.Beyond)) { continue; }
			if (Out.ContainsByPredicate([&Door](const FGloamDoorway& Other) { return Around(Other.Inside[0], Door.Inside[0]) < 2 || Around(Other.Outside[0], Door.Outside[0]) < 2; })) { continue; }
			if (!MayShut(Grid, Door)) { continue; }
			Out.Add(Door);
			++Here;
			if (Door.Beyond >= Layout.Rooms.Num()) { Behind.Add(Door.Beyond); }
		}
	}
	return Out;
}

TArray<uint32> GloamRootwell::Order(const TArray<FGloamDoorway>& Doors, FGloamFlowGrid Grid, int32 Seed, float Share)
{
	using namespace GloamRootwellRulesLocal;
	check(Doors.Num() <= 32);
	TArray<uint32> Out;
	const int32 Most = FMath::Max(1, FMath::CeilToInt32(Doors.Num() * FMath::Clamp(Share, 0.f, 1.f)));
	uint32 Last = 0;
	for (int32 Turn = 0; Turn < Turns; ++Turn)
	{
		FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Root, RollTurn, Turn);
		TArray<int32> Now;
		for (int32 Index = 0; Index < Doors.Num(); ++Index) { Now.Add(Index); }
		Mix(Now, Dice);
		// Those that were shut wait until all others had their chance: so one closes and another opens.
		Now.StableSort([Last](int32 A, int32 B) { return ((Last >> A) & 1u) < ((Last >> B) & 1u); });
		uint32 Bits = 0;
		ShutGreedily(Grid, Doors, Now, Most, Bits);
		// Where no other door can take their place, all stand open for one turn: something always changes.
		if (Bits == Last) { Bits = 0; }
		Out.Add(Bits);
		Last = Bits;
	}
	return Out;
}

int32 GloamRootwell::ShutAtOnce(const FGloamLayout& Layout, int32 Level)
{
	using namespace GloamRootwellRulesLocal;
	TArray<FGloamDoorway> Doors = Places(Layout, nullptr);
	Doors.RemoveAll([&Layout, Level](const FGloamDoorway& Door) { return Layout.Levels.LevelOf(Door.Inside[0]) != Level; });
	if (Doors.Num() > 32) { Doors.SetNum(32); }
	TArray<int32> Turn;
	for (int32 Index = 0; Index < Doors.Num(); ++Index) { Turn.Add(Index); }
	FGloamFlowGrid Grid = GridOf(Layout);
	uint32 Bits = 0;
	return ShutGreedily(Grid, Doors, Turn, 2, Bits);
}

// ---------------------------------------------------------------- Digging

int32 GloamRootwell::Dig(FGloamLayout& Layout, int32 Seed)
{
	using namespace GloamRootwellRulesLocal;
	if (Layout.Rooms.Num() == 0 || !GloamLayouts::Check(Layout).IsEmpty()) { return 0; }
	FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Root, RollDig);
	const bool bApart = AreHatchesApart(Layout);
	int32 Dug = 0;
	for (int32 Level = 0; Level < Layout.Levels.Num(); ++Level)
	{
		for (int32 Again = 0; Again < MostDigs && ShutAtOnce(Layout, Level) < 2; ++Again)
		{
			TArray<FDig> Digs;
			FindDigs(Layout, Level, Digs);
			Mix(Digs, Dice);
			FGloamFlowGrid Grid = GridOf(Layout);
			bool bDone = false;
			int32 Tries = 0;
			for (const FDig& One : Digs)
			{
				Grid.FlowFrom(One.From);
				const int32 Round = Grid.StepsAt(One.To);
				if (Round == MAX_int32 || Round < LeastRound) { continue; }
				for (const FIntPoint& C : One.Cells) { Layout.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Passage; }
				if (GloamLayouts::Check(Layout).IsEmpty() && (!bApart || AreHatchesApart(Layout))) { bDone = true; break; }
				for (const FIntPoint& C : One.Cells) { Layout.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Void; }
				if (++Tries >= 12) { break; }
			}
			if (!bDone) { break; }
			++Dug;
		}
	}
	return Dug;
}

// ---------------------------------------------------------------- The promise

FString GloamRootwell::Check(const FGloamLayout& Layout, const FGloamExtras* Extras, const TArray<FGloamDoorway>& Doors, const TArray<uint32>& Shut)
{
	using namespace GloamRootwellRulesLocal;
	// One number for every stretch that hangs together, level by level: no stair or hole is counted as a way.
	TSet<uint64> Edges;
	auto Key = [&Layout](const FIntPoint& A, const FIntPoint& B)
	{
		const uint64 One = static_cast<uint64>(A.Y * Layout.Width + A.X);
		const uint64 Two = static_cast<uint64>(B.Y * Layout.Width + B.X);
		return One < Two ? (One << 32) | Two : (Two << 32) | One;
	};
	auto Stretches = [&Layout, &Edges, &Key]()
	{
		TArray<int32> Of;
		Of.Init(INDEX_NONE, Layout.Cells.Num());
		TArray<FIntPoint> Open;
		int32 Count = 0;
		for (int32 Index = 0; Index < Of.Num(); ++Index)
		{
			const FIntPoint First(Index % Layout.Width, Index / Layout.Width);
			if (Of[Index] != INDEX_NONE || !Layout.IsOpen(First)) { continue; }
			Of[Index] = Count;
			Open.Add(First);
			while (Open.Num() > 0)
			{
				const FIntPoint C = Open.Pop();
				for (const FIntPoint& Way : Ways)
				{
					const FIntPoint Next = C + Way;
					if (!Layout.IsOpen(Next) || Of[Next.Y * Layout.Width + Next.X] != INDEX_NONE || Edges.Contains(Key(C, Next))) { continue; }
					Of[Next.Y * Layout.Width + Next.X] = Count;
					Open.Add(Next);
				}
			}
			++Count;
		}
		return Of;
	};
	auto Put = [&Edges, &Key](const FGloamDoorway& Door) { for (int32 Step = 0; Step < Door.Width(); ++Step) { Edges.Add(Key(Door.Inside[Step], Door.Outside[Step])); } };

	// With the locks shut, and with all of them open.
	for (const bool bLocked : { true, false })
	{
		Edges.Reset();
		if (bLocked && Extras) { for (const FGloamDoorPlan& Door : Extras->Doors) { if (Door.Use != EGloamDoorUse::Plain) { Put(Door.At); } } }
		const TSet<uint64> Locks = Edges;
		const TArray<int32> Before = Stretches();
		for (int32 Turn = 0; Turn < Shut.Num(); ++Turn)
		{
			Edges = Locks;
			for (int32 Index = 0; Index < Doors.Num(); ++Index) { if (Shut[Turn] & (1u << Index)) { Put(Doors[Index]); } }
			// Cells are numbered in the same order both times, so nothing has changed when the numbers are the same.
			if (Stretches() != Before) { return FString::Printf(TEXT("turn %d cuts the floor%s"), Turn, bLocked ? TEXT(" while its locks are shut") : TEXT("")); }
		}
	}
	for (const FGloamDoorway& Door : Doors)
	{
		for (int32 Step = 0; Step < Door.Width(); ++Step)
		{
			if (IsKept(Layout, Door.Inside[Step]) || IsKept(Layout, Door.Outside[Step])) { return TEXT("a door stands where somebody arrives or something lies"); }
			if (IsNearHazard(Layout, Door.Inside[Step], NearHazard) || IsNearHazard(Layout, Door.Outside[Step], NearHazard)) { return TEXT("a door stands beside a hazard"); }
		}
	}
	return FString();
}
