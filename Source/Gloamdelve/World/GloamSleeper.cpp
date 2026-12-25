// The rules and the plan of The Sleeper. No world, no actors.
#include "World/GloamSleeper.h"

#include "GloamLayout.h"
#include "GloamSetPieces.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamHdStone.h"

#define LOCTEXT_NAMESPACE "GloamSleeper"

namespace GloamSleeperLocal
{
	using namespace GloamSleeper;

	constexpr int32 PartsAll = static_cast<int32>(EPart::Count);
	constexpr uint8 Nowhere = static_cast<uint8>(EPart::Count);
	constexpr int32 LeastRooms = 4;
	constexpr int32 RoomsForFour = 8;           // smaller floors show three parts
	constexpr int32 SafeSteps = 3;              // cells from the start to a spring or a slit
	constexpr float KindKeeps = 0.7f;           // of the walls of a part wear its own version, the others mix as everywhere
	const FName Feverish(TEXT("Feverish"));

	// One stream for each thing that is decided. Numbers below 100 are free for the breath itself.
	enum EDraw : int32 { DrawParts = 100, DrawWay, DrawPieces, DrawSlits, DrawSprings };

	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	FPlan& Held()
	{
		static FPlan Plan;
		return Plan;
	}

	// Where things may still go on this floor.
	struct FSheet
	{
		const FGloamLayout& Layout;
		const FPlan& Plan;
		TArray<int32> Steps;                    // from the start
		TArray<int32> RoomOf;                   // by cell, INDEX_NONE in a passage
		TArray<bool> Shut;
		TArray<bool> Lent;                      // shut, but free for what a floor promises: beside the middle of a room with something in it
		TArray<int32> Uses;                     // by room: how much of ours stands there already

		FSheet(const FGloamLayout& InLayout, const FGloamFloorInfo& Info, const FPlan& InPlan, const FOthers& Others) : Layout(InLayout), Plan(InPlan)
		{
			Steps = GloamLevels::Distances(Layout, Layout.Start);
			RoomOf.Init(INDEX_NONE, Layout.Width * Layout.Height);
			Shut.Init(false, Layout.Width * Layout.Height);
			Lent.Init(false, Layout.Width * Layout.Height);
			Uses.Init(0, Layout.Rooms.Num());
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
			{
				const FGloamRoom& Here = Layout.Rooms[Room];
				for (const FIntPoint& C : Here.Cells) { if (Layout.InGrid(C)) { RoomOf[Index(C)] = Room; } }
				if (Here.bHub || IsFull(Here.Set) || Others.Rooms.Contains(Room))
				{
					const bool bLends = !Here.bHub && !IsFull(Here.Set) && Others.Middles.Contains(Room);
					for (const FIntPoint& C : Here.Cells)
					{
						if (!Layout.InGrid(C)) { continue; }
						Shut[Index(C)] = true;
						Lent[Index(C)] = bLends && FMath::Max(FMath::Abs(C.X - Here.Centre.X), FMath::Abs(C.Y - Here.Centre.Y)) >= 2;
					}
				}
				else if (GloamLayouts::TakesMiddle(Here.Set)) { Close(Here.Centre, 2); }
			}
			for (const FIntPoint& C : Others.Cells) { Close(C, 1); }
			Close(Layout.Start, 2);
			for (const FIntPoint& C : { Layout.Exit, Layout.EventCell, Layout.ShrineCell, Layout.Ways.Star, Info.Below.MachineCell }) { Close(C, 1); }
			for (const FIntPoint& C : Layout.Ways.Hatches) { Close(C, 1); }
			for (const FIntPoint& C : Layout.ChestCells) { Close(C, 1); }
			for (const FIntPoint& C : Layout.HazardCells) { Close(C, 1); }
			for (const FIntPoint& C : Layout.LampCells) { Close(C, 1); }
			for (const FIntPoint& C : Layout.Ways.Kept) { Close(C, 0); }
			for (const FIntPoint& C : Layout.Ways.Valves) { Close(C, 0); }
			for (const FGloamCut& Cut : Layout.Cuts) { Close(Cut.Cell, 0); }
			for (const FGloamNook& Nook : Layout.Secrets) { Close(Nook.Door, 1); }
			if (Layout.Vault.IsValid()) { Close(Layout.Vault.Door, 1); }
			for (int32 Cell = 0; Cell < Shut.Num(); ++Cell)
			{
				if (!Layout.Levels.IsFlat() && Layout.Levels.IsMouth(FIntPoint(Cell % Layout.Width, Cell / Layout.Width), 1)) { Shut[Cell] = true; Lent[Cell] = false; }
			}
		}

		// Rooms without ground to spare: a chasm, water, inner walls all over, and the great rooms of the region with their ends and stages.
		static bool IsFull(EGloamRoomSet Set)
		{
			return Set == EGloamRoomSet::Bridge || Set == EGloamRoomSet::Shelves || Set == EGloamRoomSet::Maze || Set == EGloamRoomSet::Ring
				|| Set == EGloamRoomSet::Whale || Set == EGloamRoomSet::Theatre || Set >= EGloamRoomSet::Carousel || GloamSetPieces::IsWet(Set);
		}

		int32 Index(const FIntPoint& C) const { return C.Y * Layout.Width + C.X; }

		void Close(const FIntPoint& Middle, int32 Reach)
		{
			if (Middle.X < 0) { return; }
			for (int32 Y = Middle.Y - Reach; Y <= Middle.Y + Reach; ++Y)
			{
				for (int32 X = Middle.X - Reach; X <= Middle.X + Reach; ++X) { if (Layout.InGrid(FIntPoint(X, Y))) { Shut[Index(FIntPoint(X, Y))] = true; Lent[Index(FIntPoint(X, Y))] = false; } }
			}
		}

		void Use(const FIntPoint& C)
		{
			Close(C, 1);
			if (RoomOf[Index(C)] != INDEX_NONE) { ++Uses[RoomOf[Index(C)]]; }
		}

		bool IsFreeRoom(const FIntPoint& C) const { return Layout.At(C) == EGloamCell::Room && !Shut[Index(C)] && RoomOf[Index(C)] != INDEX_NONE; }

		bool HasElbows(const FIntPoint& C) const
		{
			for (int32 Way = 0; Way < 9; ++Way) { if (!Layout.IsOpen(C + FIntPoint(Way % 3 - 1, Way / 3 - 1))) { return false; } }
			return true;
		}

		// A passage one cell wide, a cell away from every doorway: there a door may swing.
		bool IsStraight(const FIntPoint& C, bool& bOutAlongX) const
		{
			if (Layout.At(C) != EGloamCell::Passage || Shut[Index(C)]) { return false; }
			for (int32 Turn = 0; Turn < 2; ++Turn)
			{
				const FIntPoint Along = Sides[Turn];
				const FIntPoint Aside = Sides[1 - Turn];
				if (Layout.At(C + Along) == EGloamCell::Passage && Layout.At(C - Along) == EGloamCell::Passage && !Layout.IsOpen(C + Aside) && !Layout.IsOpen(C - Aside))
				{
					bOutAlongX = Turn == 0;
					return true;
				}
			}
			return false;
		}

		// How gladly something goes there: rather off the middle, where the rooms of the region want to stand, and rather two of ours in
		// one room than one in each.
		float Worth(const FIntPoint& C, FRandomStream& Rng) const
		{
			float Out = Rng.FRandRange(0.f, 3.f);
			const int32 Room = RoomOf[Index(C)];
			if (Room != INDEX_NONE)
			{
				Out += Uses[Room] == 1 ? 1.2f : (Uses[Room] > 2 ? -2.5f : 0.f);
				if (C == Layout.Rooms[Room].Centre) { Out -= 2.f; }
			}
			return Out;
		}

		// The best cell of a part, or of the whole floor with Count. (-1, -1) when there is none.
		template <typename TFits>
		FIntPoint Best(EPart Part, FRandomStream& Rng, TFits Fits) const
		{
			FIntPoint Out(-1, -1);
			float Most = -1000.f;
			for (int32 Cell = 0; Cell < Shut.Num(); ++Cell)
			{
				if (Shut[Cell] || (Part != EPart::Count && Plan.Cells[Cell] != static_cast<uint8>(Part))) { continue; }
				const FIntPoint C(Cell % Layout.Width, Cell / Layout.Width);
				if (!Layout.IsOpen(C) || Steps[Cell] == INDEX_NONE || !Fits(C)) { continue; }
				const float Likes = Worth(C, Rng);
				if (Likes > Most) { Most = Likes; Out = C; }
			}
			return Out;
		}
	};

	// Which cell belongs to which part: the rooms by how far in they lie, the passages to the room they touch first.
	void Divide(const FGloamLayout& Layout, FPlan& Out)
	{
		FRandomStream Rng = GloamDice::Stream(Out.Seed, GloamDice::EWho::Breath, DrawParts);
		EPart Bag[PartsAll] = { EPart::Throat, EPart::Ribs, EPart::Belly, EPart::Gills };
		for (int32 Left = PartsAll - 1; Left > 0; --Left) { Swap(Bag[Left], Bag[Rng.RandRange(0, Left)]); }
		const int32 Count = Layout.Rooms.Num() >= RoomsForFour ? PartsAll : PartsAll - 1;
		float Shares[PartsAll] = {};
		float Sum = 0.f;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Out.Order.Add(Bag[Index]);
			Shares[Index] = Rng.FRandRange(0.7f, 1.4f);         // one part of the body is large, another is soon behind you
			Sum += Shares[Index];
		}

		const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
		TArray<int32> Sorted;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { Sorted.Add(Room); }
		auto FarOf = [&Layout, &Steps](int32 Room)
		{
			const FIntPoint& C = Layout.Rooms[Room].Centre;
			const int32 Far = Layout.InGrid(C) ? Steps[C.Y * Layout.Width + C.X] : INDEX_NONE;
			return Far == INDEX_NONE ? MAX_int32 : Far;
		};
		Sorted.Sort([&FarOf](int32 A, int32 B) { const int32 FarA = FarOf(A); const int32 FarB = FarOf(B); return FarA != FarB ? FarA < FarB : A < B; });
		Out.Rooms.Init(Out.Order[0], Layout.Rooms.Num());
		int32 Place = 0;
		float Until = 0.f;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Until += Shares[Index] / Sum;
			// At least one room for each, and room enough for those that still come.
			const int32 Last = Index == Count - 1 ? Sorted.Num() : FMath::Clamp(FMath::RoundToInt32(Until * Sorted.Num()), Place + 1, Sorted.Num() - (Count - 1 - Index));
			for (; Place < Last; ++Place) { Out.Rooms[Sorted[Place]] = Out.Order[Index]; }
		}

		Out.Cells.Init(Nowhere, Layout.Width * Layout.Height);
		TArray<FIntPoint> Queue;
		Queue.Reserve(Layout.Width * Layout.Height);
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			for (const FIntPoint& C : Layout.Rooms[Room].Cells)
			{
				if (!Layout.IsOpen(C) || Out.Cells[C.Y * Layout.Width + C.X] != Nowhere) { continue; }
				Out.Cells[C.Y * Layout.Width + C.X] = static_cast<uint8>(Out.Rooms[Room]);
				Queue.Add(C);
			}
		}
		for (int32 Next = 0; Next < Queue.Num(); ++Next)
		{
			const FIntPoint From = Queue[Next];
			for (const FIntPoint& Way : Sides)
			{
				const FIntPoint C = From + Way;
				if (!Layout.IsOpen(C) || Out.Cells[C.Y * Layout.Width + C.X] != Nowhere) { continue; }
				Out.Cells[C.Y * Layout.Width + C.X] = Out.Cells[From.Y * Layout.Width + From.X];
				Queue.Add(C);
			}
		}
	}

	bool PutGreat(FSheet& Sheet, FPlan& Out, FRandomStream& Rng, EPiece Kind, EPart Part)
	{
		const auto Fits = [&Sheet](const FIntPoint& At) { return Sheet.IsFreeRoom(At) && Sheet.HasElbows(At); };
		FIntPoint C = Sheet.Best(Part, Rng, Fits);
		if (C.X < 0)
		{
			// Nearly every room has something in its middle. Beside it there is room for one of these.
			const TArray<bool> Before = Sheet.Shut;
			for (int32 Cell = 0; Cell < Before.Num(); ++Cell) { Sheet.Shut[Cell] = Before[Cell] && !Sheet.Lent[Cell]; }
			C = Sheet.Best(Part, Rng, Fits);
			Sheet.Shut = Before;
		}
		if (C.X < 0) { return false; }
		// The eye looks towards the camera, and so does the open side of a cart. Both of the walls there are low.
		const float Yaw = Rng.FRand() < 0.5f ? 180.f : 270.f;
		Out.Pieces.Add({ Kind, C, Yaw });
		Sheet.Use(C);
		return true;
	}

	bool PutSpan(FSheet& Sheet, FPlan& Out, FRandomStream& Rng, EPiece Kind, EPart Part, bool bRooms)
	{
		bool bAlongX = false;
		FIntPoint C = Sheet.Best(Part, Rng, [&Sheet](const FIntPoint& At) { bool bAny = false; return Sheet.IsStraight(At, bAny); });
		if (C.X >= 0) { Sheet.IsStraight(C, bAlongX); }
		else if (bRooms)
		{
			C = Sheet.Best(Part, Rng, [&Sheet](const FIntPoint& At) { return Sheet.IsFreeRoom(At) && Sheet.HasElbows(At); });
			bAlongX = Rng.FRand() < 0.5f;
		}
		if (C.X < 0) { return false; }
		Out.Pieces.Add({ Kind, C, bAlongX ? 0.f : 90.f });
		Sheet.Use(C);
		return true;
	}

	bool PutSlit(FSheet& Sheet, FPlan& Out, FRandomStream& Rng, EPart Part)
	{
		// Its long side lies across the way things slide, so that whatever comes along comes to it, with ground before and behind it.
		const FIntPoint Long = Out.bAlongX ? FIntPoint(0, 1) : FIntPoint(1, 0);
		const FIntPoint Slide = Out.bAlongX ? FIntPoint(1, 0) : FIntPoint(0, 1);
		auto Holds = [&Sheet, &Slide](const FIntPoint& At)
		{
			return Sheet.IsFreeRoom(At) && Sheet.Steps[Sheet.Index(At)] >= SafeSteps && Sheet.Layout.IsOpen(At + Slide) && Sheet.Layout.IsOpen(At - Slide);
		};
		const FIntPoint C = Sheet.Best(Part, Rng, [&Sheet, &Long, &Holds](const FIntPoint& At) { return Holds(At) && Sheet.Layout.InGrid(At + Long) && Holds(At + Long); });
		if (C.X < 0) { return false; }
		FSlit& Made = Out.Slits.AddDefaulted_GetRef();
		Made.Cells[0] = C;
		Made.Cells[1] = C + Long;
		Made.bAlongY = Out.bAlongX;
		Sheet.Use(C);
		Sheet.Close(C + Long, 1);
		return true;
	}

	bool PutSpring(FSheet& Sheet, FPlan& Out, FRandomStream& Rng, EPart Part)
	{
		const FIntPoint C = Sheet.Best(Part, Rng, [&Sheet](const FIntPoint& At)
		{
			if (!Sheet.IsFreeRoom(At) || Sheet.Steps[Sheet.Index(At)] < SafeSteps) { return false; }
			for (const FIntPoint& Way : Sides) { if (!Sheet.Layout.IsOpen(At + Way)) { return false; } }
			return true;
		});
		if (C.X < 0) { return false; }
		Out.Springs.Add(C);
		Sheet.Use(C);
		return true;
	}
}

// ---------------------------------------------------------------- Words and numbers

const TCHAR* GloamSleeper::PartName(EPart Part)
{
	static const TCHAR* Names[] = { TEXT("throat"), TEXT("ribs"), TEXT("belly"), TEXT("gills") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EPart::Count), "One name for each part");
	return Part < EPart::Count ? Names[static_cast<int32>(Part)] : TEXT("nowhere");
}

FText GloamSleeper::PartTitle(EPart Part)
{
	switch (Part)
	{
	case EPart::Throat: return LOCTEXT("Throat", "The Throat");
	case EPart::Ribs:   return LOCTEXT("Ribs", "The Ribs");
	case EPart::Belly:  return LOCTEXT("Belly", "The Belly");
	case EPart::Gills:  return LOCTEXT("Gills", "The Gills");
	default:            return FText::GetEmpty();
	}
}

FText GloamSleeper::PartHint(EPart Part)
{
	switch (Part)
	{
	case EPart::Throat: return LOCTEXT("ThroatHint", "The Throat: here the breath blows strongest");
	case EPart::Ribs:   return LOCTEXT("RibsHint", "The Ribs: bones carry every noise, but one can hold on to them");
	case EPart::Belly:  return LOCTEXT("BellyHint", "The Belly: warm springs, and whatever was swallowed");
	case EPart::Gills:  return LOCTEXT("GillsHint", "The Gills: their slits open when it turns over");
	default:            return FText::GetEmpty();
	}
}

float GloamSleeper::WindShare(EPart Part)
{
	switch (Part)
	{
	case EPart::Throat: return 1.35f;
	case EPart::Belly:  return 0.7f;
	case EPart::Gills:  return 1.15f;
	default:            return 1.f;
	}
}

float GloamSleeper::NoiseShare(EPart Part)
{
	switch (Part)
	{
	case EPart::Ribs:  return 1.5f;
	case EPart::Belly: return 0.75f;            // soft, and full of water
	default:           return 1.f;
	}
}

int32 GloamSleeper::WallKind(EPart Part, FName Simple)
{
	static const FName Pieces[] = { TEXT("SM_Maw_Wall"), TEXT("SM_Maw_WallAlt"), TEXT("SM_Maw_WallLow"), TEXT("SM_Maw_Pillar"), TEXT("SM_Maw_Floor") };
	static const uint8 Kinds[][UE_ARRAY_COUNT(Pieces)] = { { 2, 1, 2, 1, 2 }, { 1, 2, 3, 2, 1 }, { 0, 1, 2, 3, 3 }, { 3, 3, 1, 1, 2 } };
	static_assert(UE_ARRAY_COUNT(Kinds) == static_cast<int32>(EPart::Count), "One row for each part");
	if (Part >= EPart::Count) { return 0; }
	for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Pieces)); ++Index) { if (Pieces[Index] == Simple) { return Kinds[static_cast<int32>(Part)][Index]; } }
	return 0;
}

float GloamSleeper::NoiseOf(ENoise What)
{
	switch (What)
	{
	case ENoise::Barrel:     return 15.f;
	case ENoise::Crate:      return 8.f;
	case ENoise::Urn:        return 5.f;
	case ENoise::Sac:        return 3.f;
	case ENoise::Burst:      return 5.f;
	case ENoise::Elite:      return 10.f;
	case ENoise::Horn:       return 40.f;
	case ENoise::EyeStruck:  return 60.f;
	case ENoise::KnotStruck: return 40.f;
	default:                 return 0.f;
	}
}

float GloamSleeper::SlideAt(float Clock)
{
	if (Clock <= 0.f || Clock >= TurnSlide) { return 0.f; }
	return FMath::Clamp(FMath::Min(Clock, TurnSlide - Clock) / TurnRamp, 0.f, 1.f);
}

float GloamSleeper::SlideWay() { return TurnSpeed * (TurnSlide - TurnRamp); }

bool GloamSleeper::AllFair()
{
	return GloamFair::Needs(GloamFair::OutOfCircle(SpringReach)) <= SpringWarn
		&& GloamFair::Needs(GloamFair::OutOfLine(SlitHalf)) <= TurnWarn
		// He can walk out of a slit against the whole slide as well, before it is over him.
		&& GloamFair::FairReaction + GloamFair::OutOfLine(SlitHalf) / (GloamFair::WalkSpeed - TurnSpeed) <= TurnWarn
		&& TurnSpeed <= GloamFair::WalkSpeed * 0.6f;
}

// ---------------------------------------------------------------- Noise

bool GloamSleeper::FNoise::Hear(ENoise What, float Share)
{
	if (Deaf > 0.f) { return false; }
	if (What == ENoise::Burst)
	{
		if (BurstLeft > 0.f) { return false; }
		BurstLeft = BurstEvery;
	}
	// Who strikes the eye wants it awake: nothing makes that softer.
	const bool bMeant = What == ENoise::EyeStruck || What == ENoise::KnotStruck;
	Level += NoiseOf(What) * (bMeant ? 1.f : FMath::Max(0.f, Share) * (Calm > 0.f ? 0.5f : 1.f));
	Level = FMath::Min(Level, NoiseFull);
	return Level >= NoiseFull;
}

void GloamSleeper::FNoise::Soothe(float By)
{
	Level = FMath::Max(0.f, Level - By);
	Calm = SootheCalm;
}

void GloamSleeper::FNoise::Tick(float DeltaTime)
{
	Level = FMath::Max(0.f, Level - NoiseFades * DeltaTime);
	Deaf = FMath::Max(0.f, Deaf - DeltaTime);
	Calm = FMath::Max(0.f, Calm - DeltaTime);
	BurstLeft = FMath::Max(0.f, BurstLeft - DeltaTime);
}

void GloamSleeper::FNoise::Turned()
{
	Level = 0.f;
	Calm = 0.f;
	Deaf = QuietAfter;
}

void GloamSleeper::FNoise::Repair()
{
	Level = FMath::IsFinite(Level) ? FMath::Clamp(Level, 0.f, NoiseFull - 1.f) : 0.f;       // never full: a floor does not begin with a turn
	Deaf = FMath::IsFinite(Deaf) ? FMath::Clamp(Deaf, 0.f, QuietAfter) : 0.f;
	Calm = FMath::IsFinite(Calm) ? FMath::Clamp(Calm, 0.f, SootheCalm) : 0.f;
	BurstLeft = 0.f;
}

// ---------------------------------------------------------------- The plan

GloamSleeper::EPart GloamSleeper::FPlan::At(const FIntPoint& Cell) const
{
	auto Of = [this](const FIntPoint& C)
	{
		if (C.X < 0 || C.Y < 0 || C.X >= Width || C.Y >= Height || !Cells.IsValidIndex(C.Y * Width + C.X)) { return EPart::Count; }
		return static_cast<EPart>(Cells[C.Y * Width + C.X]);
	};
	const EPart Here = Of(Cell);
	if (Here != EPart::Count) { return Here; }
	// A wall stands in the rock beside its room, the sides count before the corners.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (int32 Way = 0; Way < 9; ++Way)
		{
			const FIntPoint Off(Way % 3 - 1, Way / 3 - 1);
			if ((FMath::Abs(Off.X) + FMath::Abs(Off.Y) == 1) != (Pass == 0)) { continue; }
			const EPart Beside = Of(Cell + Off);
			if (Beside != EPart::Count) { return Beside; }
		}
	}
	return EPart::Count;
}

FVector GloamSleeper::FPlan::WayOf(int32 Turn) const
{
	const double Sign = (Turn % 2 == 0) == (FirstWay > 0) ? 1.0 : -1.0;
	return bAlongX ? FVector(Sign, 0.0, 0.0) : FVector(0.0, Sign, 0.0);
}

int32 GloamSleeper::FPlan::Count(EPiece Kind) const
{
	int32 Out = 0;
	for (const FPiece& One : Pieces) { Out += One.Kind == Kind ? 1 : 0; }
	return Out;
}

bool GloamSleeper::IsGreat(EPiece Kind) { return Kind != EPiece::Count && !Spans(Kind); }
bool GloamSleeper::Spans(EPiece Kind) { return Kind == EPiece::Gate || Kind == EPiece::Curtain || Kind == EPiece::Arch; }

GloamSleeper::FPlan GloamSleeper::Make(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FOthers& Others)
{
	using namespace GloamSleeperLocal;
	FPlan Out;
	if (Info.Biome != EGloamBiome::Maw || Info.bBossFloor || Info.Below.HasOwnPlan() || Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Mooring
		|| Layout.Rooms.Num() < LeastRooms || !Layout.IsOpen(Layout.Start)) { return Out; }
	Out.Seed = Info.Seed;
	Out.Width = Layout.Width;
	Out.Height = Layout.Height;
	Divide(Layout, Out);

	FRandomStream WayDice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Breath, DrawWay);
	Out.bAlongX = WayDice.FRand() < 0.5f;
	Out.FirstWay = WayDice.FRand() < 0.5f ? 1 : -1;

	FSheet Sheet(Layout, Info, Out, Others);
	auto Has = [&Out](EPart Part) { return Out.Order.Contains(Part); };

	// The slits first: they need the most ground. Gills have them; where a floor has none, some other part keeps one.
	{
		FRandomStream Rng = GloamDice::Stream(Info.Seed, GloamDice::EWho::Breath, DrawSlits);
		const int32 Wanted = Rng.RandRange(2, 4);
		if (Has(EPart::Gills)) { for (int32 Index = 0; Index < Wanted; ++Index) { if (!PutSlit(Sheet, Out, Rng, EPart::Gills)) { break; } } }
		if (Out.Slits.Num() == 0) { PutSlit(Sheet, Out, Rng, EPart::Count); }
		if (Rng.FRand() < 0.35f) { PutSlit(Sheet, Out, Rng, EPart::Count); }
	}

	FRandomStream Rng = GloamDice::Stream(Info.Seed, GloamDice::EWho::Breath, DrawPieces);
	// The eye: somewhere in the middle of the way, so that it is neither the first nor the last thing one meets.
	if (!PutGreat(Sheet, Out, Rng, EPiece::Eye, Out.Order[Rng.RandRange(1, Out.Order.Num() - 1)])) { PutGreat(Sheet, Out, Rng, EPiece::Eye, EPart::Count); }
	if (Has(EPart::Belly))
	{
		PutGreat(Sheet, Out, Rng, EPiece::Cart, EPart::Belly);
		if (Rng.FRand() < 0.6f) { PutGreat(Sheet, Out, Rng, EPiece::Tower, EPart::Belly); }
		if (Rng.FRand() < 0.7f) { PutGreat(Sheet, Out, Rng, EPiece::Pearls, EPart::Belly); }
	}
	else { PutGreat(Sheet, Out, Rng, EPiece::Cart, EPart::Count); }          // something has always been swallowed
	if (Has(EPart::Gills))
	{
		PutGreat(Sheet, Out, Rng, EPiece::Knot, EPart::Gills);
		if (Rng.FRand() < 0.5f) { PutGreat(Sheet, Out, Rng, EPiece::Knot, EPart::Gills); }
		if (Rng.FRand() < 0.7f) { PutGreat(Sheet, Out, Rng, EPiece::Pods, EPart::Gills); }
	}
	if (Has(EPart::Ribs))
	{
		if (Rng.FRand() < 0.7f) { PutGreat(Sheet, Out, Rng, EPiece::Stairs, EPart::Ribs); }
		const int32 Arches = Rng.RandRange(4, 7);
		for (int32 Index = 0; Index < Arches; ++Index) { if (!PutSpan(Sheet, Out, Rng, EPiece::Arch, EPart::Ribs, true)) { break; } }
	}
	if (Has(EPart::Throat))
	{
		const int32 Gates = Rng.RandRange(1, 2);
		for (int32 Index = 0; Index < Gates; ++Index) { PutSpan(Sheet, Out, Rng, EPiece::Gate, EPart::Throat, Index == 0); }
		const int32 Curtains = Rng.RandRange(1, 3);
		for (int32 Index = 0; Index < Curtains; ++Index) { PutSpan(Sheet, Out, Rng, EPiece::Curtain, EPart::Throat, false); }
	}

	{
		FRandomStream Warm = GloamDice::Stream(Info.Seed, GloamDice::EWho::Breath, DrawSprings);
		const int32 Wanted = Warm.RandRange(3, 5) + (Info.Way.Condition == Feverish ? 2 : 0);
		if (Has(EPart::Belly)) { PutSpring(Sheet, Out, Warm, EPart::Belly); PutSpring(Sheet, Out, Warm, EPart::Belly); }
		while (Out.Springs.Num() < Wanted) { if (!PutSpring(Sheet, Out, Warm, EPart::Count)) { break; } }
	}
	return Out;
}

FIntPoint GloamSleeper::FrontOf(const FPiece& Piece)
{
	const FVector Way = FRotator(0.f, Piece.Yaw, 0.f).Vector();
	return Piece.Cell + FIntPoint(FMath::RoundToInt32(Way.X), FMath::RoundToInt32(Way.Y));
}

void GloamSleeper::AddCells(const FPlan& Plan, TArray<FIntPoint>& Out)
{
	for (const FPiece& One : Plan.Pieces)
	{
		Out.AddUnique(One.Cell);
		if (IsGreat(One.Kind)) { Out.AddUnique(FrontOf(One)); }
	}
	for (const FSlit& One : Plan.Slits) { Out.AddUnique(One.Cells[0]); Out.AddUnique(One.Cells[1]); }
	for (const FIntPoint& One : Plan.Springs) { Out.AddUnique(One); }
}

FString GloamSleeper::Check(const FGloamLayout& Layout, const FPlan& Plan)
{
	if (!Plan.IsOn()) { return FString(); }
	if (Plan.Rooms.Num() != Layout.Rooms.Num() || Plan.Cells.Num() != Layout.Cells.Num()) { return TEXT("the plan belongs to another floor"); }
	for (const EPart Part : Plan.Order) { if (!Plan.Rooms.Contains(Part)) { return FString::Printf(TEXT("no room is %s"), PartName(Part)); } }
	for (int32 Index = 0; Index < Plan.Cells.Num(); ++Index)
	{
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		if (Layout.IsOpen(C) != (Plan.Cells[Index] < static_cast<uint8>(EPart::Count))) { return FString::Printf(TEXT("cell %d, %d is in the wrong part"), C.X, C.Y); }
	}
	TArray<FIntPoint> Ours;
	for (const FPiece& One : Plan.Pieces) { Ours.Add(One.Cell); }
	for (const FSlit& One : Plan.Slits) { Ours.Add(One.Cells[0]); Ours.Add(One.Cells[1]); }
	Ours.Append(Plan.Springs);
	TSet<FIntPoint> Met;
	for (const FIntPoint& C : Ours)
	{
		bool bDouble = false;
		Met.Add(C, &bDouble);
		if (bDouble) { return FString::Printf(TEXT("two things in cell %d, %d"), C.X, C.Y); }
		if (!Layout.IsOpen(C)) { return FString::Printf(TEXT("cell %d, %d is rock"), C.X, C.Y); }
		if (C == Layout.Start || C == Layout.Exit || C == Layout.EventCell || C == Layout.ShrineCell || Layout.ChestCells.Contains(C) || Layout.HazardCells.Contains(C)
			|| Layout.LampCells.Contains(C) || Layout.Ways.Hatches.Contains(C)) { return FString::Printf(TEXT("cell %d, %d belongs to somebody else"), C.X, C.Y); }
		if (!Layout.Levels.IsFlat() && Layout.Levels.IsMouth(C, 1)) { return FString::Printf(TEXT("cell %d, %d lies before a stair"), C.X, C.Y); }
	}
	return FString();
}

// ---------------------------------------------------------------- The floor that is loaded

const GloamSleeper::FPlan& GloamSleeper::Now() { return GloamSleeperLocal::Held(); }
void GloamSleeper::SetNow(FPlan&& Plan) { GloamSleeperLocal::Held() = MoveTemp(Plan); }

float GloamSleeper::WindAt(const FVector& At)
{
	const FPlan& Plan = Now();
	if (!Plan.IsOn()) { return 1.f; }
	return WindShare(Plan.At(FIntPoint(FMath::FloorToInt32(At.X / GloamConst::CellSize + Plan.Width * 0.5f), FMath::FloorToInt32(At.Y / GloamConst::CellSize + Plan.Height * 0.5f))));
}

int32 GloamSleeper::KindAt(FName Simple, const FVector& At, int32 Usual)
{
	const FPlan& Plan = Now();
	if (Usual == 0 || !Plan.IsOn()) { return Usual; }
	const FIntPoint Cell(FMath::FloorToInt32(At.X / GloamConst::CellSize + Plan.Width * 0.5f), FMath::FloorToInt32(At.Y / GloamConst::CellSize + Plan.Height * 0.5f));
	const int32 Wanted = WallKind(Plan.At(Cell), Simple);
	if (Wanted == 0 || Wanted == Usual) { return Usual; }
	const uint32 Coin = GloamDice::Stir(HashCombine(GetTypeHash(Cell.X), GetTypeHash(Cell.Y)) ^ static_cast<uint32>(Plan.Seed));
	if ((Coin % 1000u) >= static_cast<uint32>(GloamSleeperLocal::KindKeeps * 1000.f)) { return Usual; }
	return GloamHdStone::Named(Simple, Wanted) == Simple ? Usual : Wanted;       // not imported: as everywhere
}

#undef LOCTEXT_NAMESPACE
