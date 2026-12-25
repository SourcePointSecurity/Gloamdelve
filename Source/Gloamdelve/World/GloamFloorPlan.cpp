#include "World/GloamFloorPlan.h"

#include "GloamLayout.h"
#include "GloamLevels.h"
#include "World/GloamHatches.h"

namespace GloamFloorPlanLocal
{
	using GloamConditions::ERule;

	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	FRandomStream DiceFor(const FGloamFloorInfo& Info, uint32 Salt) { return FRandomStream(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), Salt))); }

	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }
	int32 FarSquared(const FIntPoint& A, const FIntPoint& B) { return FMath::Square(A.X - B.X) + FMath::Square(A.Y - B.Y); }

	template <typename T, typename TAlloc>
	void Shuffle(TArray<T, TAlloc>& List, FRandomStream& Rng)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Rng.RandHelper(Index + 1)); }
	}

	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Sides) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
		return false;
	}

	bool HasWall(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Sides) { if (!Layout.IsOpen(C + Way)) { return true; } }
		return false;
	}

	// Something of the floor stands here already, or is about to.
	bool IsUsed(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (C == Layout.Start || C == Layout.Exit || C == Layout.EventCell || C == Layout.ShrineCell || C == Layout.BossCell) { return true; }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C) || Layout.Ways.Kept.Contains(C)) { return true; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Door == C) { return true; } }
		if (Layout.Vault.IsValid() && Layout.Vault.Door == C) { return true; }
		if (Layout.Levels.IsMouth(C, 1)) { return true; }       // who comes off a stair needs the ground before it
		// The eight cells around a hazard are the way round it.
		for (const FIntPoint& Hazard : Layout.HazardCells) { if (Apart(Hazard, C) <= 1) { return true; } }
		return false;
	}

	// ------------------------------------------------------------ Hatches

	// They lie far from the start, far from each other, and in rooms of their own.
	void PlaceHatches(FGloamLayout& Layout, const FGloamFloorInfo& Info, int32 HowMany)
	{
		FRandomStream Rng = DiceFor(Info, 0x4A7C4E5u);
		const TArray<int32> FromStart = GloamLevels::Distances(Layout, Layout.Start);
		TArray<TArray<int32>> Ways;                     // steps from every hatch there is
		Ways.Add(GloamLevels::Distances(Layout, Layout.Exit));
		const int32 ExitSteps = FromStart[Layout.Exit.Y * Layout.Width + Layout.Exit.X];
		while (Layout.Ways.Hatches.Num() + 1 < HowMany)
		{
			struct FSeat { FIntPoint Cell; float Good; };
			TArray<FSeat> Seats;
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
			{
				const FGloamRoom& One = Layout.Rooms[Room];
				if (Room == Layout.StartRoom || Room == Layout.ExitRoom || One.bHub) { continue; }
				FIntPoint Best(-1, -1);
				float BestGood = -1.f;
				for (const FIntPoint& C : One.Cells)
				{
					if (Layout.At(C) != EGloamCell::Room || IsUsed(Layout, C) || TouchesPassage(Layout, C)) { continue; }
					if (C == One.Centre && GloamLayouts::TakesMiddle(One.Set)) { continue; }
					const int32 At = C.Y * Layout.Width + C.X;
					// Not beside the start: whoever goes down has seen something of the floor.
					if (FromStart[At] == INDEX_NONE || FromStart[At] * 10 < ExitSteps * 4) { continue; }
					int32 Nearest = MAX_int32;
					int32 Crow = FarSquared(C, Layout.Exit);
					for (const TArray<int32>& Steps : Ways) { Nearest = FMath::Min(Nearest, Steps[At]); }
					for (const FIntPoint& Other : Layout.Ways.Hatches) { Crow = FMath::Min(Crow, FarSquared(C, Other)); }
					if (Nearest < GloamFloorPlans::HatchesApart || Crow < FMath::Square(GloamFloorPlans::HatchesNear)) { continue; }
					const float Good = FMath::Min(FMath::Sqrt(static_cast<float>(Crow)) / GloamFloorPlans::HatchesApart, 1.f) * 4.f + FMath::Min(Nearest, 40) * 0.03f
						+ (C == One.Centre ? 0.3f : 0.f) + (One.Set == EGloamRoomSet::None ? 0.4f : 0.f);
					if (Good > BestGood) { BestGood = Good; Best = C; }
				}
				if (BestGood >= 0.f) { Seats.Add({ Best, BestGood + Rng.FRand() * 0.9f }); }
			}
			if (Seats.Num() == 0) { return; }           // the floor is too small for another one; the caller counts what there is
			Seats.Sort([](const FSeat& A, const FSeat& B) { return A.Good > B.Good; });
			// A hole between two levels leads down only, so the way back may be shorter than the way there: both have to be long enough.
			bool bPlaced = false;
			for (int32 Try = 0; Try < Seats.Num() && !bPlaced; ++Try)
			{
				const FIntPoint C = Seats[Try].Cell;
				TArray<int32> Back = GloamLevels::Distances(Layout, C);
				int32 Nearest = Back[Layout.Exit.Y * Layout.Width + Layout.Exit.X];
				for (const FIntPoint& Other : Layout.Ways.Hatches) { Nearest = FMath::Min(Nearest, Back[Other.Y * Layout.Width + Other.X]); }
				if (Nearest < GloamFloorPlans::HatchesApart) { continue; }
				Layout.Ways.Hatches.Add(C);
				Layout.Ways.Kept.Add(C);
				Ways.Add(MoveTemp(Back));
				bPlaced = true;
			}
			if (!bPlaced) { return; }
		}
	}

	// ------------------------------------------------------------ Rooms

	bool IsRock(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (C.X < 1 || C.Y < 1 || C.X >= Layout.Width - 1 || C.Y >= Layout.Height - 1 || Layout.At(C) != EGloamCell::Void) { return false; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Holds(C)) { return false; } }
		return !Layout.Vault.Holds(C);
	}

	// The cell is rock, and so is everything around it but From.
	bool IsDeep(const FGloamLayout& Layout, const FIntPoint& C, const FIntPoint& From)
	{
		if (!IsRock(Layout, C)) { return false; }
		for (int32 DY = -1; DY <= 1; ++DY)
		{
			for (int32 DX = -1; DX <= 1; ++DX)
			{
				const FIntPoint Next = C + FIntPoint(DX, DY);
				if (Next == From || Next == C) { continue; }
				if (Layout.InGrid(Next) && Layout.At(Next) != EGloamCell::Void) { return false; }
				for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Holds(Next)) { return false; } }
				if (Layout.Vault.Holds(Next)) { return false; }
			}
		}
		return true;
	}

	void AddChest(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<int32> Order;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			if (Room != Layout.StartRoom && Room != Layout.ExitRoom && !Layout.Rooms[Room].bHub) { Order.Add(Room); }
		}
		Shuffle(Order, Rng);
		for (int32 Care = 0; Care < 3; ++Care)
		{
			for (const int32 Room : Order)
			{
				TArray<FIntPoint> Good;
				bool bHasOne = false;
				for (const FIntPoint& C : Layout.Rooms[Room].Cells)
				{
					bHasOne |= Layout.ChestCells.Contains(C);
					if (!Layout.IsOpen(C) || IsUsed(Layout, C) || Layout.Ways.Patches.Contains(C)) { continue; }
					const bool bWall = Layout.At(C + FIntPoint(1, 0)) == EGloamCell::Void || Layout.At(C + FIntPoint(0, 1)) == EGloamCell::Void;
					if ((Care == 0 && !bWall) || (Care < 2 && TouchesPassage(Layout, C))) { continue; }
					Good.Add(C);
				}
				if ((!bHasOne || Care == 2) && Good.Num() > 0) { Layout.ChestCells.Add(Good[Rng.RandHelper(Good.Num())]); return; }
			}
		}
	}

	// The box of a level once these cells belong to it.
	FGloamLevel Grown(const FGloamLevel& Level, const TArray<FIntPoint>& Cells)
	{
		FGloamLevel Out = Level;
		for (const FIntPoint& C : Cells)
		{
			Out.Low = FIntPoint(FMath::Min(Out.Low.X, C.X), FMath::Min(Out.Low.Y, C.Y));
			Out.High = FIntPoint(FMath::Max(Out.High.X, C.X), FMath::Max(Out.High.Y, C.Y));
		}
		return Out;
	}

	// Whether an open room here leaves the rock between two levels as wide as it has to be: the camera must not see across.
	bool KeepsGap(const FGloamLayout& Layout, const FIntPoint& Door, const TArray<FIntPoint>& Cells)
	{
		if (Layout.Levels.IsFlat()) { return true; }
		const int32 Mine = Layout.Levels.LevelOf(Door);
		const FGloamLevel One = Grown(Layout.Levels.Levels[Mine], Cells);
		for (int32 Index = 0; Index < Layout.Levels.Levels.Num(); ++Index)
		{
			const FGloamLevel& Two = Layout.Levels.Levels[Index];
			if (Index != Mine && FMath::Max(FMath::Max(One.Low.X - Two.High.X, Two.Low.X - One.High.X), FMath::Max(One.Low.Y - Two.High.Y, Two.Low.Y - One.High.Y)) - 1 < GloamLevels::Gap) { return false; }
		}
		return true;
	}

	void DigSecrets(FGloamLayout& Layout, FRandomStream& Rng, int32 Hidden, int32 Bare)
	{
		// The hatch stays among the furthest places of the floor: no open room is dug beyond the ones there are.
		int32 Furthest = 0;
		const TArray<int32> FromStart = GloamLevels::Distances(Layout, Layout.Start);
		for (const int32 Steps : FromStart) { Furthest = FMath::Max(Furthest, Steps); }
		for (int32 Index = 0; Index < Hidden + Bare; ++Index)
		{
			FGloamNook Nook;
			if (!GloamFloorPlans::DigNook(Layout, Rng, Nook, Index < Hidden ? MAX_int32 : Furthest - 5))
			{
				// No rock left for a new one: one that is hidden already lies open instead. Never the one the plate promised.
				if (Index < Hidden) { continue; }
				int32 Known = INDEX_NONE;
				for (int32 Care = 0; Care < 2 && Known == INDEX_NONE && Layout.Secrets.Num() > Hidden; ++Care)
				{
					Known = Layout.Secrets.IndexOfByPredicate([&](const FGloamNook& Shut) { return FromStart[Shut.Door.Y * Layout.Width + Shut.Door.X] <= Furthest - 5 && (Care > 0 || KeepsGap(Layout, Shut.Door, Shut.Cells)); });
				}
				if (Known == INDEX_NONE) { return; }
				Nook = Layout.Secrets[Known];
				Layout.Secrets.RemoveAt(Known);
			}
			if (Index < Hidden) { Layout.Secrets.Add(MoveTemp(Nook)); continue; }
			// It lies open: the same room, with its door gone, and what it kept in plain sight.
			GloamLayouts::OpenNook(Layout, Nook);
			if (!Layout.Levels.IsFlat() && KeepsGap(Layout, Nook.Door, Nook.Cells))
			{
				FGloamLevel& Level = Layout.Levels.Levels[Layout.Levels.LevelOf(Nook.Door)];
				Level = Grown(Level, Nook.Cells);
			}
			FGloamRoom& Room = Layout.Rooms.AddDefaulted_GetRef();
			Room.Centre = Nook.Centre;
			Room.Cells = Nook.Cells;
			Layout.Ways.Bare.Add(Layout.Rooms.Num() - 1);
			Layout.ChestCells.Add(Nook.Centre);
		}
	}

	void FindLastChest(FGloamLayout& Layout)
	{
		const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
		int32 Most = -1;
		for (const FIntPoint& C : Layout.ChestCells)
		{
			const int32 Far = Steps[C.Y * Layout.Width + C.X];
			if (Far > Most) { Most = Far; Layout.Ways.LastChest = C; }
		}
	}

	// ------------------------------------------------------------ What lies on the ground

	void SoakRooms(FGloamLayout& Layout, FRandomStream& Rng, const GloamConditions::FRow& Row)
	{
		TArray<int32> Order;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { if (Room != Layout.StartRoom && !Layout.Rooms[Room].bHub) { Order.Add(Room); } }
		Shuffle(Order, Rng);
		const int32 Wanted = FMath::RoundToInt32(Layout.Rooms.Num() * Row.SoakShare);
		for (int32 Index = 0; Index < FMath::Min(Wanted, Order.Num()); ++Index)
		{
			for (const FIntPoint& C : Layout.Rooms[Order[Index]].Cells) { if (Layout.At(C) == EGloamCell::Room) { Layout.Ways.Soak[C.Y * Layout.Width + C.X] = Row.Soak; } }
		}
	}

	// Heaps and pools of three to five cells, so that fire has somewhere to go and there is always dry ground beside it.
	void SoakPatches(FGloamLayout& Layout, FRandomStream& Rng, const GloamConditions::FRow& Row)
	{
		TArray<FIntPoint> Ground;
		int32 Open = 0;
		for (const FGloamRoom& Room : Layout.Rooms)
		{
			for (const FIntPoint& C : Room.Cells)
			{
				if (!Layout.IsOpen(C)) { continue; }
				++Open;
				if (Layout.At(C) == EGloamCell::Room && !IsUsed(Layout, C) && Apart(C, Layout.Start) > 3) { Ground.AddUnique(C); }
			}
		}
		Shuffle(Ground, Rng);
		const int32 Wanted = FMath::Min(FMath::RoundToInt32(Open * Row.SoakShare), GloamFloorPlans::MostPatches);
		TArray<FIntPoint>& Out = Layout.Ways.Patches;
		auto Put = [&](const FIntPoint& C) { Out.Add(C); Layout.Ways.Soak[C.Y * Layout.Width + C.X] = Row.Soak; };
		for (const FIntPoint& Heart : Ground)
		{
			if (Out.Num() >= Wanted) { break; }
			// Not beside another pool: the gaps between them are the safe way.
			if (Out.ContainsByPredicate([&Heart](const FIntPoint& Other) { return Apart(Other, Heart) <= 2; })) { continue; }
			const int32 First = Out.Num();
			const int32 Size = FMath::Min(Rng.RandRange(3, 5), Wanted - First);
			Put(Heart);
			for (int32 Try = 0; Try < 12 && Out.Num() - First < Size; ++Try)
			{
				const FIntPoint Next = Out[Rng.RandRange(First, Out.Num() - 1)] + Sides[Rng.RandHelper(4)];
				if (Ground.Contains(Next) && !Out.Contains(Next)) { Put(Next); }
			}
		}
	}

	// Which cells the water reaches while one plays: outward from the first pools, never the ground around the start.
	void PlanSpread(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<FIntPoint> Edge = Layout.Ways.Patches;
		TSet<FIntPoint> Met;
		for (const FIntPoint& C : Edge) { Met.Add(C); }
		for (int32 At = 0; At < Edge.Num() && Layout.Ways.Spread.Num() < 220; ++At)
		{
			const int32 Turn = Rng.RandHelper(4);
			for (int32 Side = 0; Side < 4; ++Side)
			{
				const FIntPoint Next = Edge[At] + Sides[(Side + Turn) % 4];
				if (!Layout.IsOpen(Next) || Met.Contains(Next) || Apart(Next, Layout.Start) <= 2) { continue; }
				Met.Add(Next);
				Edge.Add(Next);
				Layout.Ways.Spread.Add(Next);
			}
		}
	}

	// ------------------------------------------------------------ Across the ways

	// Every place where a passage of one to three cells can be shut by one bar. Kind: Passage, the bar lies inside a passage;
	// Room, it hangs in the doorway between a passage and a room.
	TArray<FGloamBar> ListBars(const FGloamLayout& Layout, EGloamCell Behind)
	{
		TArray<FGloamBar> Out;
		for (int32 Y = 1; Y < Layout.Height - 1; ++Y)
		{
			for (int32 X = 1; X < Layout.Width - 1; ++X)
			{
				const FIntPoint C(X, Y);
				if (Layout.At(C) != EGloamCell::Passage) { continue; }
				for (const FIntPoint& Way : Sides)
				{
					if (Behind == EGloamCell::Passage && (Way.X < 0 || Way.Y < 0)) { continue; }      // the same side twice
					const FIntPoint Aside(Way.Y, Way.X);
					const FIntPoint Low(FMath::Abs(Aside.X), FMath::Abs(Aside.Y));
					// Begin at the lower end of the line only.
					if (Layout.IsOpen(C - Low) && Layout.At(C - Low) == EGloamCell::Passage && Layout.At(C - Low + Way) == Behind) { continue; }
					FGloamBar Bar;
					Bar.Way = Way;
					FIntPoint At = C;
					while (Bar.Cells.Num() < 4 && Layout.At(At) == EGloamCell::Passage && Layout.At(At + Way) == Behind) { Bar.Cells.Add(At); At += Low; }
					if (Bar.Cells.Num() == 0 || Bar.Cells.Num() > 3) { continue; }
					// It must reach from wall to wall on the side of the passage, or it shuts nothing.
					if (Layout.IsOpen(C - Low) || Layout.IsOpen(At)) { continue; }
					Out.Add(Bar);
				}
			}
		}
		return Out;
	}

	// Caves have no passages. There a bar hangs in every neck of one to three cells between two walls.
	TArray<FGloamBar> ListNecks(const FGloamLayout& Layout)
	{
		TArray<FGloamBar> Out;
		for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) })
		{
			const FIntPoint Low(Way.Y, Way.X);
			for (int32 Y = 1; Y < Layout.Height - 1; ++Y)
			{
				for (int32 X = 1; X < Layout.Width - 1; ++X)
				{
					const FIntPoint C(X, Y);
					if (!Layout.IsOpen(C) || Layout.IsOpen(C - Low)) { continue; }
					FGloamBar Bar;
					Bar.Way = Way;
					bool bThrough = true;
					FIntPoint At = C;
					for (; Bar.Cells.Num() < 4 && Layout.IsOpen(At); At += Low) { Bar.Cells.Add(At); bThrough &= Layout.IsOpen(At + Way); }
					if (bThrough && Bar.Cells.Num() <= 3) { Out.Add(Bar); }
				}
			}
		}
		return Out;
	}

	bool AllReached(const FGloamLayout& Layout, const TArray<FIntPoint>& Goals)
	{
		const TArray<int32> Steps = GloamFloorPlans::StepsPastSilt(Layout, Layout.Start);
		for (const FIntPoint& C : Goals) { if (Steps[C.Y * Layout.Width + C.X] == INDEX_NONE) { return false; } }
		return true;
	}

	TArray<FIntPoint> GoalsOf(const FGloamLayout& Layout)
	{
		TArray<FIntPoint> Goals = Layout.Ways.Hatches;
		Goals.Add(Layout.Exit);
		Goals.Append(Layout.LampCells);
		Goals.Append(Layout.Ways.Past.Finds);
		for (const FIntPoint& C : { Layout.EventCell, Layout.ShrineCell, Layout.GateOutside, Layout.BossCell }) { if (Layout.IsOpen(C)) { Goals.Add(C); } }
		return Goals;
	}

	void LaySilt(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<FGloamBar> Bars = ListBars(Layout, EGloamCell::Passage);
		if (Bars.Num() < 6) { Bars.Append(ListNecks(Layout)); }
		Shuffle(Bars, Rng);
		// Passages are counted by their pieces: every group of passage cells that touch each other.
		TArray<int32> Group;
		Group.Init(INDEX_NONE, Layout.Cells.Num());
		int32 Groups = 0;
		for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
		{
			if (Layout.Cells[Index] != EGloamCell::Passage || Group[Index] != INDEX_NONE) { continue; }
			TArray<int32> Work = { Index };
			Group[Index] = Groups;
			for (int32 At = 0; At < Work.Num(); ++At)
			{
				const FIntPoint C(Work[At] % Layout.Width, Work[At] / Layout.Width);
				for (const FIntPoint& Way : Sides)
				{
					const FIntPoint Next = C + Way;
					const int32 To = Next.Y * Layout.Width + Next.X;
					if (Layout.At(Next) == EGloamCell::Passage && Group[To] == INDEX_NONE) { Group[To] = Groups; Work.Add(To); }
				}
			}
			++Groups;
		}
		// Long lanes that all join count for more than one.
		const int32 Ways = FMath::Max(Groups, Bars.Num() / 6);
		const int32 Wanted = FMath::Clamp(FMath::RoundToInt32(Ways * GloamFloorPlans::SiltShare), 1, GloamFloorPlans::MostSilt);
		const TArray<FIntPoint> Goals = GoalsOf(Layout);
		// The plate has promised silt: where none of the passages can be shut, a neck has to do.
		const int32 First = Bars.Num();
		TArray<FGloamBar> Necks = ListNecks(Layout);
		Bars.Append(Necks);
		for (int32 Index = 0; Index < Bars.Num(); ++Index)
		{
			const FGloamBar& Bar = Bars[Index];
			if (Layout.Ways.Silt.Num() >= Wanted || (Index >= First && Layout.Ways.Silt.Num() > 0)) { break; }
			bool bNear = false;
			for (const FIntPoint& C : Bar.Cells) { bNear |= Apart(C, Layout.Start) < 4 || IsUsed(Layout, C) || IsUsed(Layout, C + Bar.Way); }
			for (const FGloamBar& Other : Layout.Ways.Silt) { bNear |= Apart(Other.Cells[0], Bar.Cells[0]) < 5; }
			if (bNear) { continue; }
			Layout.Ways.Silt.Add(Bar);
			if (!AllReached(Layout, Goals)) { Layout.Ways.Silt.Pop(); }
		}
	}

	void HangCurtains(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<FGloamBar> Bars = ListBars(Layout, EGloamCell::Room);
		if (Bars.Num() < 6) { Bars.Append(ListNecks(Layout)); }
		Shuffle(Bars, Rng);
		const int32 Wanted = FMath::Clamp(FMath::RoundToInt32(Bars.Num() * GloamFloorPlans::CurtainShare), FMath::Min(4, Bars.Num()), GloamFloorPlans::MostCurtains);
		for (const FGloamBar& Bar : Bars)
		{
			if (Layout.Ways.Curtains.Num() >= Wanted) { break; }
			if (Apart(Bar.Cells[0], Layout.Start) < 3) { continue; }
			// In a cave several necks lie side by side: one curtain is enough for them.
			if (Layout.Ways.Curtains.ContainsByPredicate([&Bar](const FGloamBar& Other) { return Other.Way == Bar.Way && Apart(Other.Cells[0], Bar.Cells[0]) < 3; })) { continue; }
			Layout.Ways.Curtains.Add(Bar);
		}
	}

	// Straight runs of passage cells. Half of them flow, and never past something that falls or grips.
	void LayCurrents(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<FGloamCurrent> Runs;
		bool bCave = !Layout.Cells.Contains(EGloamCell::Passage);            // no passages: the water takes its way through the middle of the caves
		auto Flows = [&Layout, &bCave](const FIntPoint& C)
		{
			if (!Layout.IsOpen(C) || (!bCave && Layout.At(C) != EGloamCell::Passage) || Layout.Ways.Kept.Contains(C) || C == Layout.Exit || Apart(C, Layout.Start) < 3 || Layout.Levels.IsMouth(C, 1)) { return false; }
			for (const FIntPoint& Hazard : Layout.HazardCells) { if (Apart(Hazard, C) <= 1) { return false; } }
			return true;
		};
		auto List = [&]()
		{
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) })
			{
				for (int32 Y = 1; Y < Layout.Height - 1; ++Y)
				{
					for (int32 X = 1; X < Layout.Width - 1; ++X)
					{
						const FIntPoint C(X, Y);
						if (!Flows(C) || Flows(C - Way)) { continue; }
						FGloamCurrent Run;
						Run.Way = Way;
						for (FIntPoint At = C; Flows(At) && Run.Cells.Num() < 16; At += Way) { Run.Cells.Add(At); }
						if (Run.Cells.Num() >= 3) { Runs.Add(Run); }
					}
				}
			}
		};
		List();
		if (Runs.Num() == 0 && !bCave) { bCave = true; List(); }           // short passages only: through the rooms then
		Shuffle(Runs, Rng);
		TSet<FIntPoint> Wet;
		int32 Cells = 0;
		const int32 Wanted = bCave ? 7 : FMath::DivideAndRoundUp(Runs.Num(), 2);
		for (FGloamCurrent& Run : Runs)
		{
			if (Layout.Ways.Currents.Num() >= Wanted || Cells > 160) { break; }
			// Two currents never pull at one place. What is left over beyond a crossing stays a run of its own only when it is whole.
			const int32 Crossing = Run.Cells.IndexOfByPredicate([&Wet](const FIntPoint& C) { return Wet.Contains(C); });
			if (Crossing != INDEX_NONE) { Run.Cells.SetNum(Crossing); }
			if (Run.Cells.Num() < 3) { continue; }
			if (Rng.FRand() < 0.5f) { Run.Way = FIntPoint(-Run.Way.X, -Run.Way.Y); }
			for (const FIntPoint& C : Run.Cells) { Wet.Add(C); }
			Cells += Run.Cells.Num();
			Layout.Ways.Currents.Add(Run);
		}
	}

	// ------------------------------------------------------------ Things that stand

	void PutSpots(FGloamLayout& Layout, FRandomStream& Rng, int32 Most, int32 Gap, TArray<FIntPoint>& Out)
	{
		TArray<FIntPoint> Good;
		for (const FGloamRoom& Room : Layout.Rooms)
		{
			for (const FIntPoint& C : Room.Cells)
			{
				if (Layout.At(C) == EGloamCell::Room && HasWall(Layout, C) && !TouchesPassage(Layout, C) && !IsUsed(Layout, C) && Apart(C, Layout.Start) > 1) { Good.Add(C); }
			}
		}
		Shuffle(Good, Rng);
		for (const FIntPoint& C : Good)
		{
			if (Out.Num() >= Most) { return; }
			if (Out.ContainsByPredicate([&C, Gap](const FIntPoint& Other) { return Apart(Other, C) < Gap; })) { continue; }
			Out.Add(C);
			Layout.Ways.Kept.Add(C);
		}
	}

	void PutBeams(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<int32> Order;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { if (Room != Layout.StartRoom && !Layout.Rooms[Room].bHub) { Order.Add(Room); } }
		Shuffle(Order, Rng);
		// First the middles of wide rooms with nothing in them, then any place in a room where one can walk all the way round.
		for (int32 Care = 0; Care < 2; ++Care)
		{
			for (const int32 Room : Order)
			{
				if (Layout.Ways.Beams.Num() >= (Care == 0 ? 4 : 2)) { return; }
				const FGloamRoom& One = Layout.Rooms[Room];
				if (One.Set == EGloamRoomSet::Bridge || (Care == 0 && (One.Cells.Num() < 12 || GloamLayouts::TakesMiddle(One.Set)))) { continue; }
				TArray<FIntPoint> Good;
				for (const FIntPoint& C : One.Cells)
				{
					if ((Care == 0 && C != One.Centre) || (C == One.Centre && GloamLayouts::TakesMiddle(One.Set)) || IsUsed(Layout, C) || Apart(C, Layout.Start) < 4) { continue; }
					bool bFree = true;
					for (int32 Index = 0; Index < 9; ++Index) { bFree &= Layout.IsOpen(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
					if (bFree && !Layout.Ways.Beams.ContainsByPredicate([&C](const FIntPoint& Other) { return Apart(Other, C) < 5; })) { Good.Add(C); }
				}
				if (Good.Num() == 0) { continue; }
				Layout.Ways.Beams.Add(Good[Rng.RandHelper(Good.Num())]);
				Layout.Ways.Kept.Add(Layout.Ways.Beams.Last());
			}
		}
	}

	// A room of its own for the star: large, off the way, nothing else in it. The best chest of the floor lies in the middle.
	void DropStar(FGloamLayout& Layout, FRandomStream& Rng)
	{
		auto Around = [](const FIntPoint& Middle, int32 Index) { return Middle + FIntPoint(Index % 3 - 1, Index / 3 - 1); };
		struct FFit { int32 Room = 0; FIntPoint Middle; };
		TArray<FFit> Order;
		// Where no room is large and off the way, any three by three free cells of a room have to do, and at last any cell that one can
		// walk up to from all four sides: the plate has promised a star.
		for (int32 Care = 0; Care < 3 && Order.Num() == 0; ++Care)
		{
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
			{
				const FGloamRoom& One = Layout.Rooms[Room];
				if (Room == Layout.StartRoom || (Care == 0 && Room == Layout.ExitRoom) || One.Set == EGloamRoomSet::Bridge || (Care == 0 && (One.bHub || One.Cells.Num() < 9))) { continue; }
				auto IsBusy = [&Layout](const FIntPoint& C)
				{
					return C == Layout.EventCell || C == Layout.ShrineCell || C == Layout.Exit || Layout.LampCells.Contains(C) || Layout.Ways.Hatches.Contains(C) || Layout.Levels.IsMouth(C, 1);
				};
				bool bBusy = false;
				if (Care == 0) { for (const FIntPoint& C : One.Cells) { bBusy |= IsBusy(C); } }
				for (int32 Try = Care == 0 ? INDEX_NONE : 0; !bBusy && Try < (Care == 0 ? 0 : One.Cells.Num()); ++Try)
				{
					const FIntPoint Middle = Try == INDEX_NONE ? One.Centre : One.Cells[Try];
					bool bFree = true;
					for (int32 Index = 0; Index < 9; ++Index)
					{
						if (Care == 2 && Index % 2 == 0 && Index != 4) { continue; }      // corners
						bFree &= Layout.IsOpen(Around(Middle, Index)) && ((Care == 2 && Index != 4) || !IsBusy(Around(Middle, Index)));
					}
					if (bFree) { Order.Add({ Room, Middle }); break; }
				}
			}
		}
		if (Order.Num() == 0) { return; }
		Shuffle(Order, Rng);
		FFit Best = Order[0];
		for (const FFit& One : Order) { if (Layout.Rooms[One.Room].Cells.Num() > Layout.Rooms[Best.Room].Cells.Num() && Layout.Rooms[Best.Room].Cells.Num() < 20) { Best = One; } }
		FGloamRoom& Room = Layout.Rooms[Best.Room];
		Room.Set = EGloamRoomSet::None;
		Layout.HazardCells.RemoveAll([&Room](const FIntPoint& C) { return Room.Cells.Contains(C); });
		Layout.ChestCells.RemoveAll([&Room](const FIntPoint& C) { return Room.Cells.Contains(C); });
		Layout.Ways.Crater = Best.Room;
		Layout.Ways.Star = Best.Middle;
		Layout.ChestCells.Add(Best.Middle);
		for (int32 Index = 0; Index < 9; ++Index) { if (Layout.IsOpen(Around(Best.Middle, Index))) { Layout.Ways.Kept.AddUnique(Around(Best.Middle, Index)); } }
	}
}

// ---------------------------------------------------------------- The plan

TArray<int32> GloamFloorPlans::StepsPastSilt(const FGloamLayout& Layout, const FIntPoint& From)
{
	TArray<int32> Steps;
	Steps.Init(INDEX_NONE, Layout.Cells.Num());
	if (!Layout.IsOpen(From)) { return Steps; }
	TArray<FIntPoint> Work;
	Work.Reserve(Layout.Cells.Num());
	Work.Add(From);
	Steps[From.Y * Layout.Width + From.X] = 0;
	for (int32 At = 0; At < Work.Num(); ++At)
	{
		const FIntPoint C = Work[At];
		const int32 Here = Steps[C.Y * Layout.Width + C.X];
		for (const FIntPoint& Way : GloamFloorPlanLocal::Sides)
		{
			const FIntPoint Next = C + Way;
			if (!Layout.IsOpen(Next) || Steps[Next.Y * Layout.Width + Next.X] != INDEX_NONE || Layout.Ways.Parts(C, Next)) { continue; }
			Steps[Next.Y * Layout.Width + Next.X] = Here + 1;
			Work.Add(Next);
		}
		// Silt lies in passages, never on a stair or a ladder. None on a flat floor.
		for (const FGloamLevelLink& Link : Layout.Levels.Links)
		{
			const bool bTop = Link.Top == C;
			if (!bTop && (Link.Foot != C || !Link.GoesUp())) { continue; }
			const FIntPoint& Next = Link.Mouth(!bTop);
			if (!Layout.IsOpen(Next) || Steps[Next.Y * Layout.Width + Next.X] != INDEX_NONE) { continue; }
			Steps[Next.Y * Layout.Width + Next.X] = Here + 1;
			Work.Add(Next);
		}
	}
	return Steps;
}

bool GloamFloorPlans::DigNook(const FGloamLayout& Layout, FRandomStream& Rng, FGloamNook& Out, int32 MostSteps)
{
	using namespace GloamFloorPlanLocal;
	const bool bLiesOpen = MostSteps != MAX_int32;          // a hidden room has no such limit
	struct FDoor { FIntPoint Cell; FIntPoint Way; };
	TArray<FDoor> Doors;
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		if (Room == Layout.StartRoom) { continue; }
		for (const FIntPoint& C : Layout.Rooms[Room].Cells)
		{
			if (Layout.At(C) != EGloamCell::Room || IsUsed(Layout, C) || Steps[C.Y * Layout.Width + C.X] > MostSteps) { continue; }
			// Only behind the two tall walls: the camera looks over the other two.
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) }) { if (Layout.At(C + Way) == EGloamCell::Void) { Doors.Add({ C, Way }); } }
		}
	}
	Shuffle(Doors, Rng);
	// First a room of three by three; where the rock is thin a closet of two by three.
	for (int32 Deep = 3; Deep >= 2; --Deep)
	{
		for (const FDoor& Door : Doors)
		{
			const FIntPoint Throat = Door.Cell + Door.Way;
			const FIntPoint Across(Door.Way.Y, Door.Way.X);
			if (!IsRock(Layout, Throat) || Layout.IsOpen(Throat + Across) || Layout.IsOpen(Throat - Across)) { continue; }
			TArray<FIntPoint> Cells;
			bool bGood = true;
			for (int32 Along = 1; Along <= Deep && bGood; ++Along)
			{
				for (int32 Aside = -1; Aside <= 1 && bGood; ++Aside)
				{
					const FIntPoint C = Throat + Door.Way * Along + Across * Aside;
					// Sides only for the first row: the throat's own corners touch the room it opens from.
					bGood = IsRock(Layout, C) && (Along == 1 ? !Layout.IsOpen(C + Across) && !Layout.IsOpen(C - Across) && !Layout.IsOpen(C - Door.Way) && !Layout.IsOpen(C + Door.Way) : IsDeep(Layout, C, FIntPoint(-1, -1)));
					if (bGood && Along == 1)
					{
						for (const FGloamNook& Nook : Layout.Secrets) { bGood &= !Nook.Holds(C + Across) && !Nook.Holds(C - Across) && !Nook.Holds(C - Door.Way); }
						bGood &= !Layout.Vault.Holds(C + Across) && !Layout.Vault.Holds(C - Across) && !Layout.Vault.Holds(C - Door.Way);
					}
					// The rock between two levels belongs to both: a row of rooms must not grow from one to the other.
					bGood &= Layout.Levels.IsSame(C, Door.Cell);
					Cells.Add(C);
				}
			}
			if (!bGood || (bLiesOpen && !KeepsGap(Layout, Door.Cell, Cells))) { continue; }
			Out = FGloamNook();
			Out.Door = Door.Cell;
			Out.Throat = Throat;
			Out.Centre = Throat + Door.Way * 2;
			Out.Cells = MoveTemp(Cells);
			return true;
		}
	}
	return false;
}

void GloamFloorPlans::Shape(FGloamLayout& Layout, const FGloamFloorInfo& Info, int32 HowManyHatches)
{
	using namespace GloamFloorPlanLocal;
	Layout.Ways = FGloamFloorPlan();
	if (Info.IsMooring()) { return; }
	Layout.Ways.Condition = Info.Way.Condition;
	const GloamConditions::FRow* Row = GloamConditions::Find(Info.Way.Condition);
	if (Row && Row->Biome != Info.Biome) { Row = nullptr; }       // of another region: a console or a changed table
	if (Row && Row->Soak != EGloamSoak::None) { Layout.Ways.Soak.Init(EGloamSoak::None, Layout.Cells.Num()); }
	// The hall of a boss keeps its shape. Light, foes and numbers of the condition hold there too, but nothing slows a hero in it.
	if (Info.bBossFloor || Layout.Style == EGloamFloorStyle::Arena) { FindLastChest(Layout); return; }

	// Every system has dice of its own, so that a change to one does not change the others.
	FRandomStream Rooms = DiceFor(Info, 0x524F4F4Du);
	const bool bMoreRoom = Info.Way.Gain == GloamHatches::GainRoom;
	DigSecrets(Layout, Rooms, (Row ? Row->MoreSecrets : 0) + (bMoreRoom ? 1 : 0), Row ? Row->BareRooms : 0);
	PlaceHatches(Layout, Info, HowManyHatches);

	FRandomStream Rng = DiceFor(Info, 0x434F4E44u);
	if (Row && Row->Rule == ERule::FallenStar) { DropStar(Layout, Rng); }

	Layout.Ways.Past = GloamPasts::PlanFor(Layout, Info, Info.Way.Past, Layout.Ways.Kept);
	for (const GloamPasts::FScene& Scene : Layout.Ways.Past.Scenes) { Layout.Ways.Kept.AddUnique(Scene.Cell); }
	for (const FIntPoint& C : Layout.Ways.Past.Finds) { Layout.Ways.Kept.AddUnique(C); }

	if (Row)
	{
		if (Row->Soak != EGloamSoak::None) { if (Row->bSoakRooms) { SoakRooms(Layout, Rng, *Row); } else { SoakPatches(Layout, Rng, *Row); } }
		switch (Row->Rule)
		{
		case ERule::Silted:       LaySilt(Layout, Rng); break;
		case ERule::Overgrown:    HangCurtains(Layout, Rng); break;
		case ERule::PumpsRunning: LayCurrents(Layout, Rng); break;
		case ERule::CrackedBell:  PlanSpread(Layout, Rng); break;
		case ERule::Turning:      PutBeams(Layout, Rng); break;
		case ERule::Overpressure: PutSpots(Layout, Rng, 3, 9, Layout.Ways.Valves); break;
		case ERule::Singing:
		case ERule::Milky:        PutSpots(Layout, Rng, MostSpots, 2, Layout.Ways.Spots); break;
		case ERule::LampsLit:
		case ERule::LampsOut:     PutSpots(Layout, Rng, MostLamps, 4, Layout.Ways.Spots); break;
		default: break;
		}
	}
	FRandomStream Chests = DiceFor(Info, 0x43484553u);
	if (Info.Way.Gain == GloamHatches::GainChest) { AddChest(Layout, Chests); }
	FindLastChest(Layout);
}

FString GloamFloorPlans::Check(const FGloamLayout& Layout, const FGloamFloorInfo& Info, int32 HowManyHatches)
{
	using namespace GloamFloorPlanLocal;
	const FGloamFloorPlan& Plan = Layout.Ways;
	if (Info.bBossFloor) { return Plan.Hatches.Num() + Plan.Silt.Num() + Plan.Patches.Num() + Plan.Currents.Num() > 0 ? FString(TEXT("the hall of a boss was changed")) : FString(); }
	if (Plan.Hatches.Num() + 1 != HowManyHatches) { return TEXT("a hatch is missing"); }
	TArray<FIntPoint> All = Plan.Hatches;
	All.Add(Layout.Exit);
	for (int32 A = 0; A < All.Num(); ++A)
	{
		if (!Layout.IsOpen(All[A])) { return TEXT("a hatch in rock"); }
		const TArray<int32> Steps = GloamLevels::Distances(Layout, All[A]);
		for (int32 B = 0; B < All.Num(); ++B)
		{
			if (B != A && Steps[All[B].Y * Layout.Width + All[B].X] < HatchesApart) { return TEXT("two hatches lie too near each other"); }
		}
	}
	if (!AllReached(Layout, GoalsOf(Layout))) { return TEXT("silt shuts off something that is needed"); }
	for (const FGloamBar& Bar : Plan.Silt)
	{
		for (const FIntPoint& C : Bar.Cells) { if (!Layout.IsOpen(C) || !Layout.IsOpen(C + Bar.Way)) { return TEXT("silt in rock"); } }
	}
	TSet<FIntPoint> Pulled;
	for (const FGloamCurrent& Run : Plan.Currents)
	{
		for (const FIntPoint& C : Run.Cells)
		{
			if (!Layout.IsOpen(C)) { return TEXT("a current in rock"); }
			if (Pulled.Contains(C)) { return TEXT("two currents pull at one place"); }
			Pulled.Add(C);
			for (const FIntPoint& Hazard : Layout.HazardCells) { if (Apart(Hazard, C) <= 1) { return TEXT("a current runs under a hazard"); } }
		}
	}
	for (const FIntPoint& C : Plan.Patches)
	{
		if (!Layout.IsOpen(C) || Apart(C, Layout.Start) <= 3) { return TEXT("something that burns lies at the start"); }
		if (All.Contains(C) || Layout.ChestCells.Contains(C)) { return TEXT("something that burns lies on a hatch or under a chest"); }
	}
	for (const TArray<FIntPoint>* List : { &Plan.Spots, &Plan.Valves, &Plan.Beams, &Plan.Past.Finds })
	{
		for (const FIntPoint& C : *List) { if (!Layout.IsOpen(C) || All.Contains(C) || C == Layout.Start) { return TEXT("something stands where it cannot"); } }
	}
	if (Layout.ChestCells.Num() > 0 && !Layout.ChestCells.Contains(Plan.LastChest)) { return TEXT("the last chest is not there"); }
	return FString();
}
