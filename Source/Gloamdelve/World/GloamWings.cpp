#include "GloamWings.h"

namespace GloamWingsLocal
{
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	// The openings of the caves are wide: only locks and bolts stand in those, never an ordinary door.
	int32 WidestDoor(const FGloamLayout& Layout) { return Layout.Style == EGloamFloorStyle::SiltCaves ? 5 : 3; }

	FRandomStream Dice(int32 Seed, uint32 Salt) { return FRandomStream(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), Salt))); }
	int32 ToIndex(const FGloamLayout& Layout, const FIntPoint& C) { return C.Y * Layout.Width + C.X; }
	int32 Apart(const FIntPoint& A, const FIntPoint& B) { return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y); }
	int32 Around(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	// The ways between the levels of r5-levels (FGloamLayout::Levels), once they are joined: they lead past every door, so whoever counts
	// steps has to know them, and nothing of ours stands on their mouths. Without that part there are none.
	struct FJump { int32 From = 0; int32 To = 0; };
	template <typename TLayout>
	TArray<FJump> JumpsOf(const TLayout& Layout)
	{
		TArray<FJump> Out;
		if constexpr (requires { Layout.Levels.Links; })
		{
			for (const auto& Link : Layout.Levels.Links)
			{
				const int32 Top = Link.Top.Y * Layout.Width + Link.Top.X;
				const int32 Foot = Link.Foot.Y * Layout.Width + Link.Foot.X;
				Out.Add({ Top, Foot });
				if (Link.GoesUp()) { Out.Add({ Foot, Top }); }
			}
		}
		return Out;
	}
	template <typename TLayout>
	bool IsMouth(const TLayout& Layout, const FIntPoint& C, int32 Reach)
	{
		if constexpr (requires { Layout.Levels.IsMouth(C, Reach); }) { return Layout.Levels.IsMouth(C, Reach); }
		else { return false; }
	}

	// Steps over the floor with some edges shut. Planning asks for a hundred of these, so it works on bytes and allocates once.
	struct FWalker
	{
		int32 Wide = 0;
		TArray<uint8> Bits;                 // 1 open; 2 4 8 16: the edge towards Ways[0..3] is shut
		TArray<FJump> Jumps;                // stairs and holes; none on a flat floor
		mutable TArray<int32> Queue;

		explicit FWalker(const FGloamLayout& Layout) : Wide(Layout.Width), Jumps(JumpsOf(Layout))
		{
			Bits.Init(0, Layout.Cells.Num());
			for (int32 Index = 0; Index < Bits.Num(); ++Index)
			{
				Bits[Index] = Layout.Cells[Index] == EGloamCell::Room || Layout.Cells[Index] == EGloamCell::Passage ? 1 : 0;
			}
			Queue.Reserve(Bits.Num());
		}

		void Put(const FGloamDoorway& Door, bool bShut)
		{
			const FIntPoint Way = Door.Way();
			const int32 Side = Way.X != 0 ? (Way.X > 0 ? 0 : 2) : (Way.Y > 0 ? 1 : 3);
			for (int32 Index = 0; Index < Door.Inside.Num(); ++Index)
			{
				Turn(Door.Inside[Index], static_cast<uint8>(2 << Side), bShut);
				Turn(Door.Outside[Index], static_cast<uint8>(2 << ((Side + 2) % 4)), bShut);
			}
		}
		void Turn(const FIntPoint& C, uint8 Bit, bool bOn)
		{
			uint8& Cell = Bits[C.Y * Wide + C.X];
			Cell = static_cast<uint8>(bOn ? Cell | Bit : Cell & ~Bit);
		}
		void Block(const FIntPoint& C, bool bOn) { Turn(C, 1, !bOn); }

		// Most: no further than this.
		TArray<int32> Steps(const FIntPoint& From, int32 Most = MAX_int32) const
		{
			TArray<int32> Step;
			Step.Init(INDEX_NONE, Bits.Num());
			const int32 First = From.Y * Wide + From.X;
			if (From.X < 0 || From.Y < 0 || From.X >= Wide || !Bits.IsValidIndex(First) || !(Bits[First] & 1)) { return Step; }
			const int32 Off[4] = { 1, Wide, -1, -Wide };
			Queue.Reset();
			Queue.Add(First);
			Step[First] = 0;
			for (int32 Head = 0; Head < Queue.Num(); ++Head)
			{
				const int32 Here = Queue[Head];
				if (Step[Here] >= Most) { break; }
				for (int32 Side = 0; Side < 4; ++Side)
				{
					const int32 Next = Here + Off[Side];            // the rim of a floor is closed, so this never leaves the sheet
					if ((Bits[Here] & (2 << Side)) || !Bits.IsValidIndex(Next) || !(Bits[Next] & 1) || Step[Next] != INDEX_NONE) { continue; }
					Step[Next] = Step[Here] + 1;
					Queue.Add(Next);
				}
				for (const FJump& Jump : Jumps)
				{
					if (Jump.From != Here || !(Bits[Jump.To] & 1) || Step[Jump.To] != INDEX_NONE) { continue; }
					Step[Jump.To] = Step[Here] + 1;
					Queue.Add(Jump.To);
				}
			}
			return Step;
		}
	};

	// Everything of the floor that must stay where everybody gets to without a key.
	// The several hatches and clues of r5-hatches (FGloamLayout::Ways), once they are joined: nobody may be kept from those either.
	template <typename TLayout>
	void AddWays(const TLayout& Layout, TArray<FIntPoint>& Cells)
	{
		if constexpr (requires { Layout.Ways.Kept; }) { Cells.Append(Layout.Ways.Kept); }
	}

	// The clues of the past stand on kept cells as well. They only tell something, so they fill their cell without being needed.
	TArray<FIntPoint> StandingCells(const FGloamLayout& Layout, TArray<FIntPoint>& Needed)
	{
		TArray<FIntPoint> Cells;
		const auto& Kept = Layout.Ways;
		for (const GloamPasts::FScene& Scene : Kept.Past.Scenes)
		{
			const FIntPoint& C = Scene.Cell;
			if (C == Layout.Start || C == Layout.Exit || C == Layout.ShrineCell || C == Layout.EventCell || Kept.Hatches.Contains(C) || Kept.Past.Finds.Contains(C)) { continue; }
			if (Needed.Remove(C) > 0) { Cells.Add(C); }
		}
		return Cells;
	}

	TArray<FIntPoint> NeededCells(const FGloamLayout& Layout, const FGloamExtraWish& Wish)
	{
		TArray<FIntPoint> Cells = { Layout.Start, Layout.Exit };
		if (Layout.ShrineCell.X >= 0) { Cells.Add(Layout.ShrineCell); }
		if (Wish.bEvent && Layout.EventCell.X >= 0) { Cells.Add(Layout.EventCell); }
		if (Wish.bLamps) { Cells.Append(Layout.LampCells); }
		AddWays(Layout, Cells);
		return Cells;
	}

	// Whatever already stands on a cell, or has to stay clear around a hazard.
	bool IsTaken(const FGloamLayout& Layout, const TArray<FIntPoint>& Needed, const FIntPoint& C)
	{
		if (Needed.Contains(C) || C == Layout.BossCell || Layout.ChestCells.Contains(C) || IsMouth(Layout, C, 1)) { return true; }
		for (const FIntPoint& Hazard : Layout.HazardCells) { if (Around(C, Hazard) <= 1) { return true; } }
		for (const FGloamNook& Nook : Layout.Secrets) { if (C == Nook.Door) { return true; } }
		return Layout.Vault.IsValid() && C == Layout.Vault.Door;
	}

	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : Ways) { if (Layout.At(C + Way) == EGloamCell::Passage) { return true; } }
		return false;
	}

	// A fire, a key or a side door fills its cell. It stands only where one can walk round it close by, whatever else stands there: then
	// nothing of the floor is cut off, on any level.
	bool HasWayRound(const FGloamLayout& Layout, const TArray<FIntPoint>& Filled, const FIntPoint& C)
	{
		static const FIntPoint Ring[8] = { FIntPoint(1, 0), FIntPoint(1, 1), FIntPoint(0, 1), FIntPoint(-1, 1), FIntPoint(-1, 0), FIntPoint(-1, -1), FIntPoint(0, -1), FIntPoint(1, -1) };
		bool bFree[8];
		int32 Runs = 0;
		for (int32 Step = 0; Step < 8; ++Step) { bFree[Step] = Layout.IsOpen(C + Ring[Step]) && !Filled.Contains(C + Ring[Step]); }
		// Stretches of the ring that touch the cell. A stretch of one corner alone is reached from elsewhere anyway.
		for (int32 Step = 0; Step < 8; ++Step)
		{
			if (!bFree[Step] || bFree[(Step + 7) % 8]) { continue; }
			bool bTouches = false;
			for (int32 More = Step; bFree[More % 8]; ++More) { bTouches = bTouches || More % 2 == 0; }
			Runs += bTouches ? 1 : 0;
		}
		// Whatever stands right beside the cell already must keep another side to walk up to, or a clue in a niche would be shut in.
		for (const FIntPoint& Way : Ways)
		{
			const FIntPoint Beside = C + Way;
			if (!Layout.IsOpen(Beside) || !Filled.Contains(Beside)) { continue; }
			bool bSide = false;
			for (const FIntPoint& Next : Ways) { bSide = bSide || (Beside + Next != C && Layout.IsOpen(Beside + Next) && !Filled.Contains(Beside + Next)); }
			if (!bSide) { return false; }
		}
		return Runs <= 1;
	}

	// A door here would close the short way round a hazard: with the hazard left out, two free cells beside it that were a few steps
	// apart no longer are.
	bool GuardsHazard(const FGloamLayout& Layout, FWalker& Walk, const FGloamDoorway& Door)
	{
		constexpr int32 Round = 12;
		// Nor does one stand where a stair or a ladder ends: whoever arrives there would arrive in the door.
		for (const FIntPoint& C : Door.Inside) { if (IsMouth(Layout, C, 0)) { return true; } }
		for (const FIntPoint& C : Door.Outside) { if (IsMouth(Layout, C, 0)) { return true; } }
		for (const FIntPoint& Hazard : Layout.HazardCells)
		{
			for (const FIntPoint& C : Door.Inside) { if (Around(C, Hazard) < GloamWings::DoorHazard) { return true; } }
			for (const FIntPoint& C : Door.Outside) { if (Around(C, Hazard) < GloamWings::DoorHazard) { return true; } }
			if (Around(Door.Inside[0], Hazard) > 9) { continue; }
			TArray<FIntPoint, TInlineAllocator<4>> Beside;
			for (const FIntPoint& Way : Ways) { if (Layout.IsOpen(Hazard + Way * 2)) { Beside.Add(Hazard + Way * 2); } }
			if (Beside.Num() < 2) { continue; }
			Walk.Block(Hazard, true);
			const TArray<int32> Free = Walk.Steps(Beside[0], Round + 5);
			Walk.Put(Door, true);
			const TArray<int32> Shut = Walk.Steps(Beside[0], Round + 5);
			Walk.Put(Door, false);
			Walk.Block(Hazard, false);
			for (const FIntPoint& C : Beside)
			{
				const int32 Before = Free[ToIndex(Layout, C)];
				const int32 After = Shut[ToIndex(Layout, C)];
				if (Before != INDEX_NONE && Before <= Round && (After == INDEX_NONE || After > Before + 4)) { return true; }
			}
		}
		return false;
	}

	struct FRoomWeb
	{
		TArray<int32> Region;
		int32 Count = 0;
		TArray<FGloamDoorway> Doors;
		TArray<uint64> RoomsOfRegion;       // for a passage: the rooms it leads to
		TArray<uint64> Near;                // for a room: the rooms next to it
		struct FEdge { int32 There; int32 Count; };
		TArray<TArray<FEdge>> Edges;        // for a room: how many steps lead from it into each region beside it
		TArray<TArray<int32>> DoorsOf;      // for a room
		bool bClean = true;                 // every step from one region to another goes through a doorway

		explicit FRoomWeb(const FGloamLayout& Layout)
		{
			Region = GloamWings::Regions(Layout, Count);
			Doors = GloamWings::Doorways(Layout);
			const int32 Rooms = Layout.Rooms.Num();
			RoomsOfRegion.Init(0, Count);
			Near.Init(0, Rooms);
			Edges.SetNum(Rooms);
			DoorsOf.SetNum(Rooms);
			for (int32 Index = 0; Index < Doors.Num(); ++Index) { DoorsOf[Doors[Index].Room].Add(Index); }
			if (Rooms > 63) { bClean = false; return; }
			for (int32 Y = 0; Y < Layout.Height; ++Y)
			{
				for (int32 X = 0; X < Layout.Width; ++X)
				{
					const FIntPoint C(X, Y);
					const int32 Here = Region[ToIndex(Layout, C)];
					if (Here == INDEX_NONE) { continue; }
					for (int32 Side = 0; Side < 2; ++Side)
					{
						const int32 There = Layout.IsOpen(C + Ways[Side]) ? Region[ToIndex(Layout, C + Ways[Side])] : INDEX_NONE;
						if (There == INDEX_NONE || There == Here) { continue; }
						if (Here < Rooms) { RoomsOfRegion[There] |= uint64(1) << Here; }
						if (There < Rooms) { RoomsOfRegion[Here] |= uint64(1) << There; }
						if (Here < Rooms) { CountEdge(Here, There); }
						if (There < Rooms) { CountEdge(There, Here); }
					}
				}
			}
			for (int32 Room = 0; Room < Rooms; ++Room)
			{
				Near[Room] |= RoomsOfRegion[Room];
				for (int32 Pass = Rooms; Pass < Count; ++Pass)
				{
					if (RoomsOfRegion[Pass] & (uint64(1) << Room)) { Near[Room] |= RoomsOfRegion[Pass]; }
				}
				Near[Room] &= ~(uint64(1) << Room);
			}
		}

		void CountEdge(int32 Room, int32 There)
		{
			for (FEdge& Edge : Edges[Room]) { if (Edge.There == There) { ++Edge.Count; return; } }
			Edges[Room].Add({ There, 1 });
		}

		// The doorways that cut these rooms off. False when some mouth of theirs is too wide to take a door, or there are too many.
		bool Mouths(int32 RoomCount, uint64 Rooms, int32 Most, TArray<int32>& Out) const
		{
			Out.Reset();
			int32 Wanted = 0;
			int32 Held = 0;
			for (int32 Room = 0; Room < RoomCount; ++Room)
			{
				if (!(Rooms & (uint64(1) << Room))) { continue; }
				for (const FEdge& Edge : Edges[Room]) { Wanted += LeadsOut(Edge.There, Rooms, RoomCount) ? Edge.Count : 0; }
				for (const int32 Index : DoorsOf[Room])
				{
					if (!LeadsOut(Doors[Index].Beyond, Rooms, RoomCount)) { continue; }
					if (Out.Num() >= Most) { return false; }
					Out.Add(Index);
					Held += Doors[Index].Width();
				}
			}
			// Two rooms side by side share a door that is listed at one of them only.
			for (int32 Index = 0; Index < Doors.Num(); ++Index)
			{
				const FGloamDoorway& Door = Doors[Index];
				if (Door.Beyond >= RoomCount || !(Rooms & (uint64(1) << Door.Beyond)) || (Rooms & (uint64(1) << Door.Room))) { continue; }
				if (Out.Num() >= Most) { return false; }
				Out.Add(Index);
				Held += Door.Width();
			}
			return Held == Wanted;
		}

		// Whether one can walk between all of these rooms without leaving them. Near is not enough for that: two rooms at one passage
		// are near, but a passage that leads out as well lies on the other side of their doors.
		bool HangsTogether(int32 RoomCount, uint64 Rooms) const
		{
			uint64 Reached = Rooms & (~Rooms + 1);              // the first of them
			for (uint64 Before = 0; Before != Reached;)
			{
				Before = Reached;
				for (int32 There = 0; There < Count; ++There)
				{
					const uint64 Beside = RoomsOfRegion[There];
					const bool bOwn = There < RoomCount ? (Reached & (uint64(1) << There)) != 0 : (Beside & ~Rooms) == 0 && (Beside & Reached) != 0;
					if (bOwn) { Reached |= Beside & Rooms; }
				}
			}
			return Reached == Rooms;
		}

		bool LeadsOut(int32 There, uint64 Rooms, int32 RoomCount) const
		{
			return There < RoomCount ? !(Rooms & (uint64(1) << There)) : (RoomsOfRegion[There] & ~Rooms) != 0;
		}
	};

	int32 CountBits(uint64 Bits) { int32 Count = 0; for (; Bits; Bits &= Bits - 1) { ++Count; } return Count; }

	// One floor while it is being planned.
	struct FPlanner
	{
		const FGloamLayout& Layout;
		FGloamExtras& Out;
		FRoomWeb Web;
		FWalker Walk;
		TArray<int32> Plain;                // steps from the start with every door open
		TArray<FIntPoint> Filled;           // cells one cannot stand on: shrine, event, lamps, and what has been planned so far
		int32 Rooms = 0;

		FPlanner(const FGloamLayout& InLayout, FGloamExtras& InOut) : Layout(InLayout), Out(InOut), Web(InLayout), Walk(InLayout)
		{
			Plain = Walk.Steps(Layout.Start);
			for (const FIntPoint& C : Out.Needed) { if (C != Layout.Start && C != Layout.Exit) { Filled.Add(C); } }
			Filled.Append(Out.Standing);
			Rooms = Layout.Rooms.Num();
		}

		int32 At(const TArray<int32>& Steps, const FIntPoint& C) const { return Steps[ToIndex(Layout, C)]; }
		bool Taken(const FIntPoint& C) const { return Out.Standing.Contains(C) || IsTaken(Layout, Out.Needed, C); }
		void KeepCell(const FIntPoint& C) { if (!Out.Keep.Contains(C)) { Out.Keep.Add(C); } }
		void KeepDoor(const FGloamDoorway& Door)
		{
			for (const FIntPoint& C : Door.Inside) { KeepCell(C); }
			for (const FIntPoint& C : Door.Outside) { KeepCell(C); }
		}

		FIntPoint Free(int32 Room, FRandomStream& Rng, bool bAtWall) const
		{
			TArray<FIntPoint> Good;
			for (const FIntPoint& C : Layout.Rooms[Room].Cells)
			{
				if (!Layout.IsOpen(C) || Taken(C) || Out.Keep.Contains(C) || TouchesPassage(Layout, C) || !HasWayRound(Layout, Filled, C)) { continue; }
				// The two walls the camera looks at.
				const bool bWall = Layout.At(C + Ways[0]) == EGloamCell::Void || Layout.At(C + Ways[1]) == EGloamCell::Void;
				if (bWall == bAtWall) { Good.Add(C); }
			}
			return Good.Num() > 0 ? Good[Rng.RandRange(0, Good.Num() - 1)] : FIntPoint(-1, -1);
		}

		struct FWingChoice
		{
			uint64 Group = 0;
			TArray<int32> Mouths;
		};

		// All groups of two to five rooms that hang together, have one to four mouths and hold nothing the hero needs.
		TArray<FWingChoice> FindWings() const
		{
			TArray<FWingChoice> Found;
			if (!Web.bClean || Rooms < 7) { return Found; }
			uint64 Barred = 0;
			for (int32 Room = 0; Room < Rooms; ++Room)
			{
				bool bNeeded = Room == Layout.StartRoom || Room == Layout.ExitRoom || Layout.Rooms[Room].bHub;
				for (const FIntPoint& C : Out.Needed) { bNeeded = bNeeded || Web.Region[ToIndex(Layout, C)] == Room; }
				if (bNeeded) { Barred |= uint64(1) << Room; }
			}
			// Groups grow by one room at a time; a group found from two ends is kept once.
			TArray<uint64> Now;
			for (int32 Room = 0; Room < Rooms; ++Room) { if (!(Barred & (uint64(1) << Room))) { Now.Add(uint64(1) << Room); } }
			for (int32 Size = 1; Size <= GloamWings::MostRooms; ++Size)
			{
				TArray<uint64> Next;
				TSet<uint64> Known;
				for (const uint64 Group : Now)
				{
					if (Size >= GloamWings::LeastRooms)
					{
						FWingChoice Choice;
						Choice.Group = Group;
						if (Web.Mouths(Rooms, Group, GloamWings::MostMouths, Choice.Mouths) && Choice.Mouths.Num() >= 1 && Web.HangsTogether(Rooms, Group)) { Found.Add(Choice); }
					}
					if (Size == GloamWings::MostRooms) { continue; }
					uint64 Beside = 0;
					for (int32 Room = 0; Room < Rooms; ++Room) { if (Group & (uint64(1) << Room)) { Beside |= Web.Near[Room]; } }
					Beside &= ~Group & ~Barred;
					for (int32 Room = 0; Room < Rooms; ++Room)
					{
						const uint64 Grown = Group | (uint64(1) << Room);
						if (!(Beside & (uint64(1) << Room)) || Known.Contains(Grown)) { continue; }
						Known.Add(Grown);
						Next.Add(Grown);
					}
				}
				// A floor has far fewer than this; the cap only keeps a strange one from costing a frame.
				if (Next.Num() > 1500) { Next.SetNum(1500); }
				Now = MoveTemp(Next);
			}
			return Found;
		}

		// The same door seen from the wing.
		FGloamDoorway Facing(int32 Mouth, uint64 Group) const
		{
			FGloamDoorway Door = Web.Doors[Mouth];
			if (Group & (uint64(1) << Door.Room)) { return Door; }
			Swap(Door.Inside, Door.Outside);
			Swap(Door.Room, Door.Beyond);
			return Door;
		}

		bool PlanWing(FRandomStream& Rng)
		{
			TArray<FWingChoice> Choices = FindWings();
			TArray<FWingChoice> Small;
			for (int32 Index = Choices.Num() - 1; Index >= 0; --Index)
			{
				if (CountBits(Choices[Index].Group) < GloamWings::GoodRooms) { Small.Add(Choices[Index]); Choices.RemoveAt(Index); }
			}
			for (int32 Try = 0; Try < 90; ++Try)
			{
				if (Choices.Num() == 0) { Choices = MoveTemp(Small); Small.Reset(); }
				if (Choices.Num() == 0) { break; }
				const int32 Pick = Rng.RandRange(0, Choices.Num() - 1);
				const FWingChoice Choice = Choices[Pick];
				Choices.RemoveAtSwap(Pick);
				TArray<FGloamDoorway> Mouths;
				for (const int32 Mouth : Choice.Mouths) { Mouths.Add(Facing(Mouth, Choice.Group)); }
				if (TryWing(Choice.Group, Mouths, Rng)) { return true; }
			}
			return false;
		}

		bool TryWing(uint64 Group, const TArray<FGloamDoorway>& Mouths, FRandomStream& Rng)
		{
			for (const FGloamDoorway& Door : Mouths) { if (GuardsHazard(Layout, Walk, Door)) { return false; } }
			for (const FGloamDoorway& Door : Mouths) { Walk.Put(Door, true); }
			const bool bMade = TryWingShut(Group, Mouths, Rng);
			for (const FGloamDoorway& Door : Mouths) { Walk.Put(Door, false); }
			return bMade;
		}

		bool TryWingShut(uint64 Group, const TArray<FGloamDoorway>& Mouths, FRandomStream& Rng)
		{
			// Everything outside is still there without a key.
			const TArray<int32> Outside = Walk.Steps(Layout.Start);
			for (int32 Index = 0; Index < Outside.Num(); ++Index)
			{
				const int32 Region = Web.Region[Index];
				if (Region == INDEX_NONE) { continue; }
				const bool bOfWing = Region < Rooms ? (Group & (uint64(1) << Region)) != 0 : (Web.RoomsOfRegion[Region] & ~Group) == 0;
				if (bOfWing != (Outside[Index] == INDEX_NONE)) { return false; }
			}
			// Behind the lock all of it is one: the other mouths are bolted from within, so whoever has the key has to get to them.
			const TArray<int32> Behind = Walk.Steps(Mouths[0].Inside[0]);
			for (int32 Room = 0; Room < Rooms; ++Room)
			{
				if (!(Group & (uint64(1) << Room))) { continue; }
				for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (Layout.IsOpen(C) && At(Behind, C) == INDEX_NONE) { return false; } }
			}
			// The way to the hatch must not grow long because of it.
			if (At(Outside, Layout.Exit) > At(Plain, Layout.Exit) + GloamWings::LongestDetour) { return false; }

			// The lock is on the mouth one comes to first; the others are bolted from within.
			int32 LockAt = 0;
			for (int32 Index = 1; Index < Mouths.Num(); ++Index)
			{
				if (At(Outside, Mouths[Index].Outside[0]) < At(Outside, Mouths[LockAt].Outside[0])) { LockAt = Index; }
			}
			const FGloamDoorway& Lock = Mouths[LockAt];

			// A room for the key: not beside the lock, never the first room. Those furthest off the way to the hatch come first.
			const TArray<int32> FromLock = Walk.Steps(Lock.Outside[0]);
			const TArray<int32> FromExit = Walk.Steps(Layout.Exit);
			struct FKeyRoom { int32 Room; int32 Off; };
			TArray<FKeyRoom> Homes;
			for (int32 Room = 0; Room < Rooms; ++Room)
			{
				const FIntPoint Middle = Layout.Rooms[Room].Centre;
				if ((Group & (uint64(1) << Room)) || Room == Layout.StartRoom || Layout.Rooms[Room].bHub || At(FromLock, Middle) < GloamWings::KeyNear) { continue; }
				Homes.Add({ Room, At(Outside, Middle) + At(FromExit, Middle) - At(Outside, Layout.Exit) });
			}
			if (Homes.Num() == 0) { return false; }
			Homes.StableSort([](const FKeyRoom& A, const FKeyRoom& B) { return A.Off > B.Off; });

			FGloamWing Wing;
			Wing.Key = static_cast<EGloamWingKey>(Rng.RandRange(0, static_cast<int32>(EGloamWingKey::Count) - 1));
			// The one that is carried lies in the third of the rooms that is furthest off the way.
			const int32 Upto = Wing.Key == EGloamWingKey::Carried ? (Homes.Num() + 2) / 3 : Homes.Num();
			for (int32 Try = 0; Try < 8 && Wing.KeyCell.X < 0; ++Try)
			{
				Wing.KeyRoom = Homes[Rng.RandRange(0, Upto - 1)].Room;
				Wing.KeyCell = Free(Wing.KeyRoom, Rng, Try % 2 == 0);
			}
			if (Wing.KeyCell.X < 0) { return false; }

			// Its chest stands as far from the lock as there is a free cell.
			const TArray<int32> Within = Walk.Steps(Lock.Inside[0]);
			int32 Deepest = INDEX_NONE;
			for (int32 Room = 0; Room < Rooms; ++Room)
			{
				if (!(Group & (uint64(1) << Room))) { continue; }
				Wing.Rooms.Add(Room);
				for (const FIntPoint& C : Layout.Rooms[Room].Cells)
				{
					if (At(Within, C) > Deepest && !Taken(C) && !TouchesPassage(Layout, C) && HasWayRound(Layout, Filled, C)) { Deepest = At(Within, C); Wing.Prize = C; }
				}
			}
			if (Deepest < 3) { return false; }

			for (int32 Index = 0; Index < Mouths.Num(); ++Index)
			{
				FGloamDoorPlan Door;
				Door.At = Mouths[Index];
				Door.Use = Index == LockAt ? EGloamDoorUse::Lock : EGloamDoorUse::OneWay;
				// What a bolt is worth: the way from its one side to the other through the lock.
				if (Index != LockAt) { Door.Saves = FMath::Max(0, At(Within, Door.At.Inside[0]) + 1 + At(FromLock, Door.At.Outside[0]) - 1); }
				Out.Doors.Add(Door);
				KeepDoor(Door.At);
			}
			KeepCell(Wing.KeyCell);
			KeepCell(Wing.Prize);
			Filled.Add(Wing.KeyCell);
			Filled.Add(Wing.Prize);
			Out.Wing = MoveTemp(Wing);
			return true;
		}

		bool HasDoorAt(const FGloamDoorway& Door) const
		{
			return Out.Doors.ContainsByPredicate([&Door](const FGloamDoorPlan& Other)
			{
				return (Other.At.Inside == Door.Inside && Other.At.Outside == Door.Outside) || (Other.At.Inside == Door.Outside && Other.At.Outside == Door.Inside);
			});
		}

		bool PlanShortCut(FRandomStream& Rng)
		{
			// Judged with the wing still shut: the round way must not lead through it, or bolt and lock would keep each other shut.
			for (const FGloamDoorPlan& Door : Out.Doors) { Walk.Put(Door.At, true); }
			const bool bMade = PlanShortCutNow(Rng);
			for (int32 Index = 0; Index < Out.Doors.Num() - (bMade ? 1 : 0); ++Index) { Walk.Put(Out.Doors[Index].At, false); }
			return bMade;
		}

		bool PlanShortCutNow(FRandomStream& Rng)
		{
			// Doors in a line of their own first; a dozen tries are enough to find one of the right size.
			TArray<int32> Order;
			for (int32 Index = 0; Index < Web.Doors.Num(); ++Index)
			{
				const FGloamDoorway& Door = Web.Doors[Index];
				if (!Out.Wing.Rooms.Contains(Door.Room) && !Out.Wing.Rooms.Contains(Door.Beyond) && !HasDoorAt(Door)) { Order.Add(Index); }
			}
			for (int32 Index = Order.Num() - 1; Index > 0; --Index) { Order.Swap(Index, Rng.RandRange(0, Index)); }
			FGloamDoorPlan Best;
			for (int32 Try = 0; Try < FMath::Min(Order.Num(), 24); ++Try)
			{
				const FGloamDoorway& Door = Web.Doors[Order[Try]];
				if (GuardsHazard(Layout, Walk, Door)) { continue; }
				Walk.Put(Door, true);
				const TArray<int32> Round = Walk.Steps(Layout.Start);
				const TArray<int32> Across = Walk.Steps(Door.Inside[0]);
				Walk.Put(Door, false);
				const int32 Inside = At(Round, Door.Inside[0]);
				const int32 Outside = At(Round, Door.Outside[0]);
				const int32 Exit = At(Round, Layout.Exit);
				if (Inside == INDEX_NONE || Outside == INDEX_NONE || Exit == INDEX_NONE || Exit > At(Plain, Layout.Exit) + GloamWings::LongestDetour) { continue; }
				FGloamDoorPlan Plan;
				Plan.At = Door;
				Plan.Use = EGloamDoorUse::OneWay;
				Plan.bOpensFromInside = Inside > Outside;       // the side one gets to later holds the bolt
				Plan.Saves = At(Across, Door.Outside[0]) - 1;
				if (Plan.Saves < GloamWings::LeastSaved || (Best.Saves > 0 && Plan.Saves >= Best.Saves)) { continue; }
				Best = Plan;
				if (Best.Saves <= GloamWings::MostSaved) { break; }
			}
			if (Best.Saves <= 0) { return false; }
			Out.Doors.Add(Best);
			KeepDoor(Best.At);
			return true;
		}

		// Small, quiet and off the start: few mouths, nothing in it that works or bites.
		bool PlanRest(FRandomStream& Rng, const TArray<int32>& Loud, int32 NoRest)
		{
			struct FSpot { int32 Room; FIntPoint Cell; };
			TArray<FSpot> Good;
			// Three passes look for a small room with nothing in it. The last two take a clean corner of a larger one, with a chest in it
			// if need be: round six wants a camp on every plain floor. A hazard or an event in the room is never allowed.
			// All of it once more with the loud rooms: whoever plans the floor makes the one that is chosen quiet.
			for (int32 Go = 0; Go < 10 && Good.Num() == 0; ++Go)
			{
				const int32 Pass = Go % 5;
				const bool bCorner = Pass >= 3;
				for (int32 Room = 0; Room < Rooms; ++Room)
				{
					const FGloamRoom& Here = Layout.Rooms[Room];
					if (Room == Layout.StartRoom || Room == Layout.ExitRoom || Here.bHub || Here.Cells.Num() < 6 || Here.Cells.Num() > (bCorner ? 90 : 20 + 12 * Pass)) { continue; }
					if (Out.Wing.Rooms.Contains(Room) || Room == Out.Wing.KeyRoom || Room == Out.SideRoom || Room == NoRest || (Go < 5 && Loud.Contains(Room))) { continue; }
					if (Layout.StartRoom >= 0 && Web.bClean && (Web.Near[Room] & (uint64(1) << Layout.StartRoom)) && (Pass < 4 || At(Plain, Here.Centre) < 10)) { continue; }
					const bool bPlain = Here.Set == EGloamRoomSet::None || Here.Set == EGloamRoomSet::Shelves || Here.Set == EGloamRoomSet::Store
						|| Here.Set == EGloamRoomSet::Colonnade || Here.Set == EGloamRoomSet::Statues || (bCorner && (Here.Set == EGloamRoomSet::Nest || Here.Set == EGloamRoomSet::Row));
					int32 Mouths = 0;
					for (const FGloamDoorway& Door : Web.Doors) { Mouths += Door.Room == Room || Door.Beyond == Room ? 1 : 0; }
					bool bQuiet = bPlain && Mouths <= 2 + (bCorner ? 2 * Pass : Pass);
					for (int32 Index = 0; bQuiet && Index < Here.Cells.Num(); ++Index)
					{
						const FIntPoint& C = Here.Cells[Index];
						bQuiet = bCorner ? !Out.Needed.Contains(C) && !Out.Standing.Contains(C) && !Layout.HazardCells.Contains(C) && !IsMouth(Layout, C, 0) : !Taken(C);
					}
					const FIntPoint Cell = bQuiet ? Free(Room, Rng, true) : FIntPoint(-1, -1);
					if (Cell.X >= 0) { Good.Add({ Room, Cell }); }
				}
			}
			if (Good.Num() == 0) { return false; }
			const FSpot Chosen = Good[Rng.RandRange(0, Good.Num() - 1)];
			Out.RestRoom = Chosen.Room;
			Out.RestCell = Chosen.Cell;
			Filled.Add(Chosen.Cell);
			// The fire and the place to sit take the cell and the ones beside it.
			for (int32 Index = 0; Index < 9; ++Index)
			{
				const FIntPoint C = Chosen.Cell + FIntPoint(Index % 3 - 1, Index / 3 - 1);
				if (Layout.IsOpen(C)) { KeepCell(C); }
			}
			return true;
		}

		bool PlanSide(FRandomStream& Rng)
		{
			struct FSpot { int32 Room; FIntPoint Cell; FIntPoint Wall; };
			TArray<FSpot> Good;
			for (int32 Pass = 0; Pass < 2 && Good.Num() == 0; ++Pass)
			{
				for (int32 Room = 0; Room < Rooms; ++Room)
				{
					if (Room == Layout.StartRoom || Room == Layout.ExitRoom || Out.Wing.Rooms.Contains(Room) || Room == Out.RestRoom) { continue; }
					for (const FIntPoint& C : Layout.Rooms[Room].Cells)
					{
						if (!Layout.IsOpen(C) || Taken(C) || Out.Keep.Contains(C) || TouchesPassage(Layout, C) || At(Plain, C) < 8 || !HasWayRound(Layout, Filled, C)) { continue; }
						// Against one of the walls the camera looks at, and with floor before it. On the second try any cell will do.
						for (int32 Side = 0; Side < 2; ++Side)
						{
							if (Pass == 0 && (Layout.At(C + Ways[Side]) != EGloamCell::Void || !Layout.IsOpen(C - Ways[Side]))) { continue; }
							Good.Add({ Room, C, Ways[Side] });
							break;
						}
					}
				}
			}
			if (Good.Num() == 0) { return false; }
			const FSpot Chosen = Good[Rng.RandRange(0, Good.Num() - 1)];
			Out.SideRoom = Chosen.Room;
			Out.SideCell = Chosen.Cell;
			Out.SideWall = Chosen.Wall;
			KeepCell(Chosen.Cell);
			if (Layout.IsOpen(Chosen.Cell - Chosen.Wall)) { KeepCell(Chosen.Cell - Chosen.Wall); }
			return true;
		}

		void PlanDoors(FRandomStream& Rng)
		{
			// One door at most in a passage, and a passage counts when it leads from one room to another.
			TArray<int32> Passages;
			for (int32 Pass = Rooms; Pass < Web.Count; ++Pass)
			{
				if (CountBits(Web.RoomsOfRegion[Pass]) >= 2) { Passages.Add(Pass); }
			}
			int32 Wanted = FMath::RoundToInt32(Passages.Num() * GloamWings::DoorShare);
			for (int32 Index = Passages.Num() - 1; Index > 0; --Index) { Passages.Swap(Index, Rng.RandRange(0, Index)); }
			for (const int32 Pass : Passages)
			{
				if (Wanted <= 0) { break; }
				TArray<int32> Mouths;
				for (int32 Index = 0; Index < Web.Doors.Num(); ++Index)
				{
					if (Web.Doors[Index].Beyond == Pass && Web.Doors[Index].Width() <= 2) { Mouths.Add(Index); }
				}
				const bool bHasOne = Out.Doors.ContainsByPredicate([Pass](const FGloamDoorPlan& Door) { return Door.At.Beyond == Pass; });
				if (bHasOne || Mouths.Num() == 0) { continue; }
				const FGloamDoorway& Door = Web.Doors[Mouths[Rng.RandRange(0, Mouths.Num() - 1)]];
				bool bFree = Door.Room != Layout.StartRoom || Apart(Door.Inside[0], Layout.Start) > 2;
				for (const FIntPoint& C : Door.Inside) { bFree = bFree && !Out.Needed.Contains(C) && !Out.Standing.Contains(C) && !Layout.ChestCells.Contains(C); }
				for (const FIntPoint& C : Door.Outside) { bFree = bFree && !Out.Needed.Contains(C) && !Out.Standing.Contains(C); }
				if (!bFree || GuardsHazard(Layout, Walk, Door)) { continue; }
				Out.Doors.AddDefaulted_GetRef().At = Door;
				KeepDoor(Door);
				--Wanted;
			}
		}
	};
}

float GloamWings::WingFits(EGloamFloorStyle Style)
{
	switch (Style)                          // measured by the test Gloamdelve.World.Wings, on floors with their hatches and clues
	{
	case EGloamFloorStyle::Rings:      return 0.42f;
	case EGloamFloorStyle::Galleries:  return 0.52f;
	case EGloamFloorStyle::SiltCaves:  return 0.26f;
	case EGloamFloorStyle::Causeways:  return 0.55f;
	case EGloamFloorStyle::Hive:       return 0.47f;
	default:                           return 0.47f;
	}
}

FGloamExtraWish GloamWings::Roll(int32 Seed, int32 Floor, EGloamFloorStyle Style, float RestShareNow)
{
	using namespace GloamWingsLocal;
	FGloamExtraWish Wish;
	Wish.bDoors = false;
	if (Floor % GloamConst::BossEvery == 0 || Style == EGloamFloorStyle::Arena || Style == EGloamFloorStyle::Mooring) { return Wish; }
	// The shares of the design are of all floors. Every fifth has a boss and none of these, so the others carry its part.
	constexpr float Plain = static_cast<float>(GloamConst::BossEvery) / (GloamConst::BossEvery - 1);
	FRandomStream Rng = Dice(Seed, 0x57494E47u);
	const float Wing = Rng.FRand();
	const float Cut = Rng.FRand();
	const float Rest = Rng.FRand();
	const float Side = Rng.FRand();
	Wish.bDoors = true;
	// Not every floor that is asked has room for a wing, so the shapes are asked more often than the design wants to see one. Never
	// more than nine times in ten, or a gallery would be known by its lock. The caves seldom can, and get their short cut instead.
	Wish.bWing = Floor >= WingFrom && Wing < FMath::Min(WingShare * Plain / FMath::Max(0.1f, WingFits(Style)), MostAsked);
	Wish.bShortCut = Floor >= WingFrom && !Wish.bWing && Cut < 0.35f;
	Wish.bRest = Floor >= RestFrom && Rest < (RestShareNow >= 1.f ? 1.f : RestShareNow * Plain);
	Wish.bSide = Floor >= SideFrom && Side < SideShare * Plain;
	return Wish;
}

TArray<int32> GloamWings::Regions(const FGloamLayout& Layout, int32& OutCount)
{
	using namespace GloamWingsLocal;
	TArray<int32> Region;
	Region.Init(INDEX_NONE, Layout.Cells.Num());
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
	{
		for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (Layout.IsOpen(C)) { Region[ToIndex(Layout, C)] = Room; } }
	}
	OutCount = Layout.Rooms.Num();
	TArray<FIntPoint> Open;
	for (int32 Index = 0; Index < Region.Num(); ++Index)
	{
		const FIntPoint First(Index % Layout.Width, Index / Layout.Width);
		if (Region[Index] != INDEX_NONE || !Layout.IsOpen(First)) { continue; }
		const int32 Number = OutCount++;
		Region[Index] = Number;
		Open.Add(First);
		while (Open.Num() > 0)
		{
			const FIntPoint C = Open.Last();
			Open.RemoveAt(Open.Num() - 1);
			for (const FIntPoint& Way : Ways)
			{
				const FIntPoint Next = C + Way;
				if (!Layout.IsOpen(Next) || Region[ToIndex(Layout, Next)] != INDEX_NONE) { continue; }
				Region[ToIndex(Layout, Next)] = Number;
				Open.Add(Next);
			}
		}
	}
	return Region;
}

TArray<FGloamDoorway> GloamWings::Doorways(const FGloamLayout& Layout)
{
	using namespace GloamWingsLocal;
	int32 Count = 0;
	const TArray<int32> Region = Regions(Layout, Count);
	const int32 Rooms = Layout.Rooms.Num();
	auto Of = [&](const FIntPoint& C) { return Layout.IsOpen(C) ? Region[ToIndex(Layout, C)] : INDEX_NONE; };
	TArray<FGloamDoorway> Found;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FIntPoint Way = Ways[Side];
		const FIntPoint Along(FMath::Abs(Way.Y), FMath::Abs(Way.X));
		for (int32 Y = 0; Y < Layout.Height; ++Y)
		{
			for (int32 X = 0; X < Layout.Width; ++X)
			{
				const FIntPoint C(X, Y);
				const int32 Here = Of(C);
				const int32 There = Of(C + Way);
				if (Here == INDEX_NONE || Here >= Rooms || There == INDEX_NONE || There == Here) { continue; }
				if (There < Rooms && There < Here) { continue; }                                // two rooms side by side: once is enough
				if (Of(C - Along) == Here && Of(C - Along + Way) == There) { continue; }        // not the first of its row
				FGloamDoorway Door;
				Door.Room = Here;
				Door.Beyond = There;
				FIntPoint Walk = C;
				for (; Of(Walk) == Here && Of(Walk + Way) == There; Walk = Walk + Along)
				{
					Door.Inside.Add(Walk);
					Door.Outside.Add(Walk + Way);
				}
				// Closed off at both ends, or one could walk past the door.
				const bool bPast = (Layout.IsOpen(Walk) && Layout.IsOpen(Walk + Way)) || (Layout.IsOpen(C - Along) && Layout.IsOpen(C - Along + Way));
				if (!bPast && Door.Width() <= WidestDoor(Layout)) { Found.Add(MoveTemp(Door)); }
			}
		}
	}
	return Found;
}

TArray<int32> GloamWings::Steps(const FGloamLayout& Layout, const FIntPoint& From, const TArray<const FGloamDoorway*>& Shut)
{
	GloamWingsLocal::FWalker Walk(Layout);
	for (const FGloamDoorway* Door : Shut) { Walk.Put(*Door, true); }
	return Walk.Steps(From);
}

FGloamExtras GloamWings::Make(const FGloamLayout& Layout, const FGloamExtraWish& Wish, int32 Seed)
{
	using namespace GloamWingsLocal;
	FGloamExtras Out;
	Out.Seed = Seed;
	if (Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Mooring || Layout.Rooms.Num() == 0) { return Out; }
	Out.Needed = NeededCells(Layout, Wish);
	Out.Standing = StandingCells(Layout, Out.Needed);
	FPlanner Plan(Layout, Out);
	// Every part throws its own dice, so that a wish more or less does not move the others about without need.
	FRandomStream WingDice = Dice(Seed, 0xC4A1u);
	FRandomStream CutDice = Dice(Seed, 0xC4A2u);
	FRandomStream SideDice = Dice(Seed, 0xC3A1u);
	FRandomStream RestDice = Dice(Seed, 0xC5A1u);
	FRandomStream DoorDice = Dice(Seed, 0xE3A1u);
	const bool bWing = Wish.bWing && Plan.PlanWing(WingDice);
	if (Wish.bShortCut || (Wish.bWing && !bWing)) { Plan.PlanShortCut(CutDice); }
	if (Wish.bRest) { Plan.PlanRest(RestDice, Wish.Loud, Wish.NoRest); }
	if (Wish.bSide) { Plan.PlanSide(SideDice); }
	if (Wish.bDoors) { Plan.PlanDoors(DoorDice); }
	return Out;
}

FString GloamWings::Check(const FGloamLayout& Layout, const FGloamExtras& Extras)
{
	using namespace GloamWingsLocal;
	FWalker Walk(Layout);
	TArray<const FGloamDoorway*> Shut;
	TArray<FIntPoint> Mouths;
	int32 Locks = 0;
	for (const FGloamDoorPlan& Door : Extras.Doors)
	{
		if (Door.At.Width() < 1 || Door.At.Width() > WidestDoor(Layout)) { return TEXT("a door of a strange width"); }
		for (int32 Index = 0; Index < Door.At.Width(); ++Index)
		{
			if (!Layout.IsOpen(Door.At.Inside[Index]) || !Layout.IsOpen(Door.At.Outside[Index])) { return TEXT("a door in rock"); }
			if (Apart(Door.At.Inside[Index], Door.At.Outside[Index]) != 1) { return TEXT("a door that is not between two cells"); }
			if (Mouths.Contains(Door.At.Inside[Index]) && Mouths.Contains(Door.At.Outside[Index])) { return TEXT("two doors in one place"); }
			Mouths.Add(Door.At.Inside[Index]);
			Mouths.Add(Door.At.Outside[Index]);
		}
		if (GuardsHazard(Layout, Walk, Door.At)) { return TEXT("a door on the way round a hazard"); }
		if (Door.Use != EGloamDoorUse::Plain) { Shut.Add(&Door.At); }
		if (Door.Use == EGloamDoorUse::Lock) { ++Locks; }
		if (Door.Use == EGloamDoorUse::OneWay && !Extras.Wing.IsValid() && Door.Saves < LeastSaved) { return TEXT("a short cut that saves too little"); }
	}
	if (Locks != (Extras.Wing.IsValid() ? 1 : 0)) { return TEXT("a wing needs one lock"); }

	// With every lock and bolt still shut, all but the wing can be walked to.
	const TArray<int32> Now = Steps(Layout, Layout.Start, Shut);
	int32 Count = 0;
	const TArray<int32> Region = Regions(Layout, Count);
	for (int32 Index = 0; Index < Region.Num(); ++Index)
	{
		if (Region[Index] == INDEX_NONE || Region[Index] >= Layout.Rooms.Num()) { continue; }
		const bool bWing = Extras.Wing.Rooms.Contains(Region[Index]);
		if (bWing && Now[Index] != INDEX_NONE) { return TEXT("the wing has a hole"); }
		if (!bWing && Now[Index] == INDEX_NONE) { return TEXT("a room is lost behind a lock"); }
	}
	if (Now[ToIndex(Layout, Layout.Exit)] == INDEX_NONE) { return TEXT("the hatch is behind a lock"); }
	const int32 Before = Steps(Layout, Layout.Start, {})[ToIndex(Layout, Layout.Exit)];
	if (Now[ToIndex(Layout, Layout.Exit)] > Before + LongestDetour * 2) { return TEXT("the way to the hatch grew too long"); }

	// Played through: with the key the lock opens, and then every bolt one can get behind. In the end nothing may be left shut.
	TArray<const FGloamDoorPlan*> Closed;
	for (const FGloamDoorPlan& Door : Extras.Doors) { if (Door.Use == EGloamDoorUse::OneWay) { Closed.Add(&Door); } }
	for (bool bAgain = true; bAgain;)
	{
		bAgain = false;
		TArray<const FGloamDoorway*> Still;
		for (const FGloamDoorPlan* Door : Closed) { Still.Add(&Door->At); }
		const TArray<int32> Reached = Steps(Layout, Layout.Start, Still);
		for (int32 Index = Closed.Num() - 1; Index >= 0; --Index)
		{
			const FIntPoint Bolt = Closed[Index]->bOpensFromInside ? Closed[Index]->At.Inside[0] : Closed[Index]->At.Outside[0];
			if (Reached[ToIndex(Layout, Bolt)] != INDEX_NONE) { Closed.RemoveAt(Index); bAgain = true; }
		}
		if (bAgain) { continue; }
		if (Closed.Num() > 0) { return TEXT("nobody can get behind a bolt"); }
		for (int32 Index = 0; Index < Region.Num(); ++Index)
		{
			if (Region[Index] != INDEX_NONE && Region[Index] < Layout.Rooms.Num() && Reached[Index] == INDEX_NONE) { return TEXT("a room stays shut for ever"); }
		}
	}

	if (Extras.Wing.IsValid())
	{
		if (Extras.Wing.Rooms.Num() < LeastRooms || Extras.Wing.Rooms.Num() > MostRooms) { return TEXT("a wing of a wrong size"); }
		for (const int32 Room : Extras.Wing.Rooms)
		{
			if (Room == Layout.StartRoom || Room == Layout.ExitRoom) { return TEXT("the start or the hatch is in the wing"); }
			for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (Extras.Needed.Contains(C)) { return TEXT("something needed is in the wing"); } }
		}
		if (!Layout.IsOpen(Extras.Wing.KeyCell) || Now[ToIndex(Layout, Extras.Wing.KeyCell)] == INDEX_NONE) { return TEXT("the key cannot be reached"); }
		if (!Extras.Wing.Rooms.Contains(Region[ToIndex(Layout, Extras.Wing.Prize)])) { return TEXT("the prize of the wing is not in it"); }
	}
	{
		// Fire, key, prize and side door all stand there: everything that could be walked to still can.
		FWalker Around(Layout);
		int32 Before2 = 0, After = 0;
		for (const int32 One : Around.Steps(Layout.Start)) { Before2 += One != INDEX_NONE ? 1 : 0; }
		for (const FIntPoint& C : { Extras.Wing.KeyCell, Extras.Wing.Prize, Extras.RestCell, Extras.SideCell }) { if (C.X >= 0) { Around.Block(C, true); --Before2; } }
		for (const int32 One : Around.Steps(Layout.Start)) { After += One != INDEX_NONE ? 1 : 0; }
		if (After != Before2) { return TEXT("something of ours stands in the only way"); }
	}
	if (Extras.RestRoom != INDEX_NONE)
	{
		if (Extras.RestRoom == Layout.StartRoom) { return TEXT("a rest room at the start"); }
		if (Extras.Wing.Rooms.Contains(Extras.RestRoom)) { return TEXT("a rest room in the wing"); }
		if (!Layout.IsOpen(Extras.RestCell) || Extras.Standing.Contains(Extras.RestCell) || IsTaken(Layout, Extras.Needed, Extras.RestCell)) { return TEXT("the fire stands badly"); }
	}
	if (Extras.SideRoom != INDEX_NONE)
	{
		if (!Layout.IsOpen(Extras.SideCell) || Extras.Standing.Contains(Extras.SideCell) || IsTaken(Layout, Extras.Needed, Extras.SideCell)) { return TEXT("the side door stands badly"); }
		if (Now[ToIndex(Layout, Extras.SideCell)] == INDEX_NONE) { return TEXT("the side door cannot be reached"); }
	}
	return FString();
}

const TCHAR* GloamWings::KeyName(EGloamWingKey Key)
{
	switch (Key)
	{
	case EGloamWingKey::Carried:        return TEXT("Carried");
	case EGloamWingKey::CarriedByElite: return TEXT("CarriedByElite");
	case EGloamWingKey::Lever:          return TEXT("Lever");
	case EGloamWingKey::Bell:           return TEXT("Bell");
	default:                            return TEXT("None");
	}
}
