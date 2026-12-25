#include "GloamMeetRules.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"

namespace GloamMeetRulesLocal
{
	using G = EGloamMeetFigure;

	const FGloamMeetRow AllRows[] =
	{
		// Id, figure, wakes at, pace, sign every, health
		{ TEXT("Asleep"),   G::Scattered, 0.55f, 0.f,   2.4f, 1.f },
		{ TEXT("AtWork"),   G::Busy,      0.80f, 0.f,   1.5f, 1.f },
		{ TEXT("Patrol"),   G::File,      1.00f, 0.42f, 2.0f, 1.f },
		{ TEXT("Feeding"),  G::Ring,      0.70f, 0.f,   1.4f, 1.f },
		{ TEXT("Quarrel"),  G::Lines,     0.70f, 0.f,   1.1f, 0.8f },
		{ TEXT("InWait"),   G::Corners,   0.45f, 0.f,   1.3f, 1.f },
		{ TEXT("Guarding"), G::Watch,     1.15f, 0.f,   3.0f, 1.f },
		{ TEXT("Fleeing"),  G::Chase,     0.35f, 0.95f, 0.7f, 0.85f },
	};

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	float YawOf(const FVector& Way) { return Way.IsNearlyZero(0.01) ? 0.f : static_cast<float>(Way.Rotation().Yaw); }

	struct FPlacer
	{
		const FGloamLayout& Layout;
		const FGloamFloorInfo& Info;
		const FGloamFlowGrid& Grid;
		const FGloamRoom& Room;
		const TArray<FGloamMeetFoe>& Foes;
		FRandomStream& Dice;
		FGloamMeeting& Out;

		bool IsMine(const FVector& At) const { return Room.Cells.Contains(Info.WorldToCell(At)); }

		// The free place nearest to a wish that is still of this room, not too near to the start and not in somebody else.
		bool Stand(const FVector& Wanted, const FGloamMeetFoe& Foe, FVector& At) const
		{
			const FVector Start = Info.CellToWorld(Info.Start);
			for (float Out1 = 0.f; Out1 <= 420.f; Out1 += 70.f)
			{
				for (int32 Turn = 0; Turn < (Out1 > 0.f ? 10 : 1); ++Turn)
				{
					const FVector Try = Wanted + FRotator(0.f, 36.f * Turn, 0.f).Vector() * Out1;
					if (!IsMine(Try) || !Grid.IsFree(Try, Foe.Radius + 6.f) || FVector::DistSquared2D(Try, Start) < FMath::Square(GloamMeetRules::SafeFromStart)) { continue; }
					bool bOwn = true;
					for (const FGloamMeetPost& Post : Out.Posts) { bOwn = bOwn && FVector::DistSquared2D(Post.At, Try) > FMath::Square(Foe.Radius + 45.0); }
					if (bOwn) { At = Try; return true; }
				}
			}
			return false;
		}

		void Add(const FGloamMeetFoe& Foe, const FVector& Wanted, float Yaw, int32 Side = 0)
		{
			FGloamMeetPost Post;
			Post.Foe = Foe.Index;
			Post.Yaw = Yaw;
			Post.Side = Side;
			if (!Stand(Wanted, Foe, Post.At)) { Post.At = Foe.At; }                 // where it was: that is always a place
			Out.Posts.Add(Post);
		}
		void Look(FGloamMeetPost& Post, const FVector& To, bool bAway = false) const
		{
			const FVector Way = bAway ? Post.At - To : To - Post.At;
			Post.Yaw = YawOf(FVector(Way.X, Way.Y, 0.0));
		}

		// Middle of the crowd: the centre of the room's cells nearest to where they stand now.
		FVector Heart() const
		{
			FVector Sum = FVector::ZeroVector;
			for (const FGloamMeetFoe& Foe : Foes) { Sum += Foe.At; }
			return Sum / FMath::Max(1, Foes.Num());
		}

		void Around(const FVector& Middle, double Away, bool bOut)
		{
			const float Turn = Dice.FRandRange(0.f, 360.f);
			for (int32 Index = 0; Index < Foes.Num(); ++Index)
			{
				const double Far = Away + Foes[Index].Radius + (Index % 2 == 1 && Foes.Num() > 6 ? 120.0 : 0.0);
				Add(Foes[Index], Middle + FRotator(0.f, Turn + 360.f * Index / Foes.Num(), 0.f).Vector() * Far, 0.f);
				Look(Out.Posts.Last(), Middle, bOut);
			}
		}

		void Busy()
		{
			// Places along the walls, each with the wall it looks at.
			struct FSpot { FVector At; float Yaw; float Far; };
			TArray<FSpot> Spots;
			for (const FIntPoint& Cell : Room.Cells)
			{
				for (const FIntPoint& Way : Ways)
				{
					if (Layout.At(Cell + Way) != EGloamCell::Void) { continue; }
					const FVector Side(Way.X, Way.Y, 0.0);
					const FVector At = Info.CellToWorld(Cell) + Side * 95.0;
					Spots.Add({ At, YawOf(Side), static_cast<float>(FVector::Dist2D(At, Out.Heart) + Dice.FRandRange(0.f, 500.f)) });
				}
			}
			Spots.StableSort([](const FSpot& A, const FSpot& B) { return A.Far < B.Far; });
			int32 Next = 0;
			for (const FGloamMeetFoe& Foe : Foes)
			{
				while (Next < Spots.Num() && Out.Posts.ContainsByPredicate([&](const FGloamMeetPost& Post) { return FVector::DistSquared2D(Post.At, Spots[Next].At) < FMath::Square(260.0); })) { ++Next; }
				if (Next < Spots.Num()) { Add(Foe, Spots[Next].At, Spots[Next].Yaw); ++Next; }
				else { Add(Foe, Foe.At, 0.f); Look(Out.Posts.Last(), Out.Heart); }
			}
		}

		void Corners()
		{
			// Beside each way in, one cell to the side: the hero walks past before he can look there.
			TArray<FVector> Spots;
			TArray<FVector> Doors;
			for (const FIntPoint& Cell : Room.Cells)
			{
				for (const FIntPoint& Way : Ways)
				{
					if (Layout.At(Cell + Way) != EGloamCell::Passage) { continue; }
					const FIntPoint Side(Way.Y, Way.X);
					for (const int32 Hand : { -1, 1 })
					{
						const FIntPoint Next = Cell + FIntPoint(Side.X * Hand, Side.Y * Hand);
						if (Layout.At(Next) != EGloamCell::Room || Layout.At(Next + Way) == EGloamCell::Passage) { continue; }
						Spots.Add(Info.CellToWorld(Next) + FVector(Way.X, Way.Y, 0.0) * 70.0);
						Doors.Add(Info.CellToWorld(Cell));
					}
				}
			}
			for (int32 Index = 0; Index < Foes.Num(); ++Index)
			{
				if (Spots.Num() == 0) { Add(Foes[Index], Foes[Index].At, 0.f); Look(Out.Posts.Last(), Out.Heart); continue; }
				const int32 At = Index % Spots.Num();
				Add(Foes[Index], Spots[At], 0.f);
				Look(Out.Posts.Last(), Doors[At]);
			}
		}

		void Lines()
		{
			// Sides by kind: the commonest against all the others. One kind alone can fall out with itself.
			TMap<EGloamFoeKind, int32> Count;
			for (const FGloamMeetFoe& Foe : Foes) { ++Count.FindOrAdd(Foe.Kind); }
			EGloamFoeKind Most = Foes[0].Kind;
			for (const TPair<EGloamFoeKind, int32>& Pair : Count) { if (Pair.Value > Count.FindRef(Most)) { Most = Pair.Key; } }
			const FVector Axis = FRotator(0.f, Dice.FRandRange(0.f, 180.f), 0.f).Vector();
			const FVector Row(-Axis.Y, Axis.X, 0.0);
			int32 Placed[2] = { 0, 0 };
			for (int32 Index = 0; Index < Foes.Num(); ++Index)
			{
				const int32 Side = Count.Num() > 1 ? (Foes[Index].Kind == Most ? 0 : 1) : Index % 2;
				const int32 Step = Placed[Side]++;
				const double Off = ((Step + 1) / 2) * (Step % 2 == 0 ? 130.0 : -130.0);
				Add(Foes[Index], Out.Heart + Axis * (Side == 0 ? -150.0 : 150.0) + Row * Off, 0.f, Side);
				Look(Out.Posts.Last(), Out.Heart);
			}
		}

		// Cells from one to another, the shortest, never through the start room.
		bool Route(const FIntPoint& From, const FIntPoint& To, TArray<FVector>& Into, float& Long) const
		{
			TArray<int32> Came;
			Came.Init(INDEX_NONE, Info.Width * Info.Height);
			TArray<FIntPoint> Queue = { From };
			Came[Info.ToIndex(From)] = Info.ToIndex(From);
			const FVector Start = Info.CellToWorld(Info.Start);
			const int32 Most = 10 + FMath::Abs(To.X - From.X) + FMath::Abs(To.Y - From.Y);        // cells it may go out of its way
			for (int32 Next = 0; Next < Queue.Num() && Came[Info.ToIndex(To)] == INDEX_NONE; ++Next)
			{
				for (const FIntPoint& Way : Ways)
				{
					const FIntPoint There = Queue[Next] + Way;
					if (!Info.IsOpen(There) || Came[Info.ToIndex(There)] != INDEX_NONE) { continue; }
					if (FMath::Abs(There.X - From.X) + FMath::Abs(There.Y - From.Y) + FMath::Abs(There.X - To.X) + FMath::Abs(There.Y - To.Y) > Most) { continue; }
					const FVector At = Info.CellToWorld(There);
					if (FVector::DistSquared2D(At, Start) < FMath::Square(GloamMeetRules::SafeFromStart) || !Grid.IsFree(At, 40.f)) { continue; }
					if (!Grid.IsLineClear(Info.CellToWorld(Queue[Next]), At)) { continue; }
					Came[Info.ToIndex(There)] = Info.ToIndex(Queue[Next]);
					Queue.Add(There);
				}
			}
			if (Came[Info.ToIndex(To)] == INDEX_NONE) { return false; }
			TArray<FVector> Back;
			for (int32 Here = Info.ToIndex(To); ; Here = Came[Here])
			{
				Back.Add(Info.CellToWorld(FIntPoint(Here % Info.Width, Here / Info.Width)));
				if (Here == Info.ToIndex(From)) { break; }
			}
			// Corners only: they walk straight across a room, not along its cells.
			for (int32 Index = Back.Num() - 1; Index >= 0; )
			{
				if (Into.Num() > 0 && FVector::DistSquared2D(Into.Last(), Back[Index]) > 1.0) { Long += static_cast<float>(FVector::Dist2D(Into.Last(), Back[Index])); Into.Add(Back[Index]); }
				else if (Into.Num() == 0) { Into.Add(Back[Index]); }
				if (Index == 0) { break; }
				int32 Far = Index - 1;
				while (Far > 0 && Index - Far < 8 && Grid.IsLineClear(Back[Index], Back[Far - 1])) { --Far; }
				Index = Far;
			}
			return true;
		}

		FIntPoint FreeCell(const FGloamRoom& Where) const
		{
			FIntPoint Best(-1, -1);
			double Near = 0.0;
			for (const FIntPoint& Cell : Where.Cells)
			{
				const double Far = FVector::DistSquared2D(Info.CellToWorld(Cell), Info.CellToWorld(Where.Centre));
				if ((Best.X < 0 || Far < Near) && Info.IsOpen(Cell) && Grid.IsFree(Info.CellToWorld(Cell), 40.f)) { Best = Cell; Near = Far; }
			}
			return Best;
		}

		// Through this room and the nearest others.
		bool March(int32 Rooms, int32 Self)
		{
			struct FNear { int32 Room; double Far; };
			TArray<FNear> Others;
			for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
			{
				if (Index == Self || Index == Layout.StartRoom) { continue; }
				const FIntPoint Off = Layout.Rooms[Index].Centre - Room.Centre;
				Others.Add({ Index, FMath::Square(double(Off.X)) + FMath::Square(double(Off.Y)) });
			}
			Others.StableSort([](const FNear& A, const FNear& B) { return A.Far < B.Far; });
			FIntPoint Here = FreeCell(Room);
			if (Here.X < 0) { return false; }
			int32 Seen = 1;
			for (int32 Index = 0; Index < Others.Num() && Index < 6 && Seen < Rooms; ++Index)
			{
				const FIntPoint To = FreeCell(Layout.Rooms[Others[Index].Room]);
				TArray<FVector> Way = Out.Way;
				float Long = Out.Length;
				if (To.X < 0 || !Route(Here, To, Way, Long) || Long > GloamMeetRules::LongestWay) { continue; }
				Out.Way = MoveTemp(Way);
				Out.Length = Long;
				Here = To;
				++Seen;
			}
			return Seen >= 2 && Out.Length > 900.f;
		}

		void File(bool bChase)
		{
			// The dearest of a chase is what the others run from. It does not run as one of them.
			int32 Hunter = INDEX_NONE;
			if (bChase) { Hunter = 0; for (int32 Index = 1; Index < Foes.Num(); ++Index) { if (Foes[Index].Cost > Foes[Hunter].Cost) { Hunter = Index; } } }
			float Lag = 0.f;
			for (int32 Index = 0; Index < Foes.Num(); ++Index)
			{
				if (Index == Hunter) { continue; }
				FGloamMeetPost& Post = Out.Posts.AddDefaulted_GetRef();
				Post.Foe = Foes[Index].Index;
				Post.Lag = Lag;
				Lag += GloamMeetRules::FileGap;
			}
			if (Hunter != INDEX_NONE)
			{
				FGloamMeetPost& Post = Out.Posts.AddDefaulted_GetRef();
				Post.Foe = Foes[Hunter].Index;
				Post.Side = 1;
				Post.Lag = Lag + GloamMeetRules::HunterGap;
			}
			// They stand in file from the beginning, the last at the first corner.
			const float Whole = Out.Posts.Last().Lag;
			for (FGloamMeetPost& Post : Out.Posts) { Post.At = GloamMeetRules::Along(Out, FMath::Max(0.f, Whole - Post.Lag), Post.Yaw, false); }
		}
	};
}

const TArray<FGloamMeetRow>& GloamMeetRules::Rows()
{
	static const TArray<FGloamMeetRow> List(GloamMeetRulesLocal::AllRows, UE_ARRAY_COUNT(GloamMeetRulesLocal::AllRows));
	return List;
}

const FGloamMeetRow* GloamMeetRules::Find(FName Id)
{
	for (const FGloamMeetRow& Row : GloamMeetRulesLocal::AllRows) { if (Id == FName(Row.Id)) { return &Row; } }
	return nullptr;
}

FVector GloamMeetRules::Along(const FGloamMeeting& Meeting, float Gone, float& OutYaw, bool bBackAgain)
{
	if (Meeting.Way.Num() < 2) { return Meeting.Heart; }
	const float Length = FMath::Max(1.f, Meeting.Length);
	bool bBack = false;
	if (bBackAgain)
	{
		Gone = FMath::Fmod(FMath::Max(0.f, Gone), Length * 2.f);
		bBack = Gone > Length;
		if (bBack) { Gone = Length * 2.f - Gone; }
	}
	Gone = FMath::Clamp(Gone, 0.f, Length);
	for (int32 Index = 1; Index < Meeting.Way.Num(); ++Index)
	{
		const FVector Step = Meeting.Way[Index] - Meeting.Way[Index - 1];
		const float Long = static_cast<float>(Step.Size2D());
		if (Gone > Long && Index + 1 < Meeting.Way.Num()) { Gone -= Long; continue; }
		OutYaw = GloamMeetRulesLocal::YawOf(bBack ? -Step : Step);
		return Meeting.Way[Index - 1] + Step * FMath::Clamp(Gone / FMath::Max(Long, 1.f), 0.f, 1.f);
	}
	return Meeting.Way.Last();
}

TArray<TPair<int32, int32>> GloamMeetRules::Mix(EGloamMeetFigure Figure, const TArray<FGloamMeetFoe>& Here, const TArray<FGloamMeetFoe>& All)
{
	TArray<TPair<int32, int32>> Swaps;
	if (Here.Num() < 2 || (Figure != EGloamMeetFigure::Lines && Figure != EGloamMeetFigure::Chase)) { return Swaps; }
	const auto IsHere = [&Here](int32 Index) { return Here.ContainsByPredicate([Index](const FGloamMeetFoe& Foe) { return Foe.Index == Index; }); };
	if (Figure == EGloamMeetFigure::Chase)
	{
		float Dearest = 0.f, Next = 0.f;
		const FGloamMeetFoe* Gives = nullptr;
		for (const FGloamMeetFoe& Foe : Here)
		{
			if (Foe.Cost > Dearest) { Next = Dearest; Dearest = Foe.Cost; } else { Next = FMath::Max(Next, Foe.Cost); }
			if (!Foe.bStays && (!Gives || Foe.Cost >= Gives->Cost)) { Gives = &Foe; }
		}
		if (Dearest >= Next * Larger || !Gives) { return Swaps; }
		// The smallest that is large enough, so that the other room does not lose its best.
		float Least = 0.f;
		for (const FGloamMeetFoe& Foe : Here) { if (&Foe != Gives) { Least = FMath::Max(Least, Foe.Cost); } }
		const FGloamMeetFoe* Best = nullptr;
		for (const FGloamMeetFoe& Other : All) { if (!Other.bStays && Other.Cost >= Least * Larger && (!Best || Other.Cost < Best->Cost) && !IsHere(Other.Index)) { Best = &Other; } }
		if (Best) { Swaps.Add(TPair<int32, int32>(Gives->Index, Best->Index)); }
		return Swaps;
	}
	for (const FGloamMeetFoe& Foe : Here) { if (Foe.Kind != Here[0].Kind) { return Swaps; } }       // two kinds are here already
	TArray<int32> Used;
	for (int32 Index = 0; Index < Here.Num() / 2; ++Index)
	{
		const FGloamMeetFoe& Mine = Here[Here.Num() - 1 - Index];
		if (Mine.bStays) { continue; }
		const FGloamMeetFoe* Best = nullptr;
		for (const FGloamMeetFoe& Other : All)
		{
			if (Other.bStays || Other.Kind == Mine.Kind || Used.Contains(Other.Index) || IsHere(Other.Index)) { continue; }
			if (!Best || FMath::Abs(Other.Cost - Mine.Cost) < FMath::Abs(Best->Cost - Mine.Cost)) { Best = &Other; }
		}
		if (!Best || FMath::Abs(Best->Cost - Mine.Cost) > 1.5f) { continue; }
		Used.Add(Best->Index);
		Swaps.Add(TPair<int32, int32>(Mine.Index, Best->Index));
	}
	return Swaps;
}

bool GloamMeetRules::Place(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FGloamFlowGrid& Grid, int32 Room, FName Wish,
	const TArray<FGloamMeetFoe>& Foes, FRandomStream& Dice, FGloamMeeting& Out)
{
	using namespace GloamMeetRulesLocal;
	if (Foes.Num() == 0 || !Layout.Rooms.IsValidIndex(Room)) { return false; }
	const FGloamMeetRow* Row = Find(Wish);
	if (!Row) { Row = &AllRows[0]; }
	Out = FGloamMeeting();
	Out.Room = Room;
	FPlacer Placer{ Layout, Info, Grid, Layout.Rooms[Room], Foes, Dice, Out };
	Out.Heart = Placer.Heart();

	const auto Instead = [&](const TCHAR* Id) { Row = Find(FName(Id)); Out.Way.Reset(); Out.Length = 0.f; };
	if (Row->Figure == EGloamMeetFigure::Lines && Foes.Num() < 2) { Instead(TEXT("AtWork")); }
	if (Row->Figure == EGloamMeetFigure::Chase)
	{
		// Something larger has to be there: see Mix.
		float Dearest = 0.f, Next = 0.f;
		for (const FGloamMeetFoe& Foe : Foes) { if (Foe.Cost > Dearest) { Next = Dearest; Dearest = Foe.Cost; } else { Next = FMath::Max(Next, Foe.Cost); } }
		if (Foes.Num() < 2 || Dearest < Next * Larger || !Placer.March(2, Room)) { Instead(TEXT("Patrol")); }
	}
	if (Row->Figure == EGloamMeetFigure::File && !Placer.March(3, Room)) { Instead(Foes.Num() <= 3 ? TEXT("Guarding") : TEXT("Asleep")); }

	// A point of the room that can be gone round.
	if (Row->Figure == EGloamMeetFigure::Ring || Row->Figure == EGloamMeetFigure::Watch || Row->Figure == EGloamMeetFigure::Lines)
	{
		FIntPoint Best = Layout.Rooms[Room].Centre;
		double Near = TNumericLimits<double>::Max();
		for (const FIntPoint& Cell : Layout.Rooms[Room].Cells)
		{
			const FVector At = Info.CellToWorld(Cell);
			const double Far = FVector::DistSquared2D(At, Out.Heart);
			if (Far < Near && Grid.IsFree(At, 60.f) && FVector::Dist2D(At, Info.CellToWorld(Info.Start)) > SafeFromStart + 200.f) { Near = Far; Best = Cell; }
		}
		Out.Heart = Info.CellToWorld(Best);
	}
	Out.Id = FName(Row->Id);
	switch (Row->Figure)
	{
	case EGloamMeetFigure::Scattered:
		for (const FGloamMeetFoe& Foe : Foes) { Placer.Add(Foe, FMath::Lerp(Foe.At, Out.Heart, 0.25), Dice.FRandRange(0.f, 360.f)); }
		break;
	case EGloamMeetFigure::Busy:    Placer.Busy(); break;
	case EGloamMeetFigure::Ring:    Placer.Around(Out.Heart, 60.0 + 14.0 * Foes.Num(), false); break;
	case EGloamMeetFigure::Watch:   Placer.Around(Out.Heart, 190.0, true); break;
	case EGloamMeetFigure::Lines:   Placer.Lines(); break;
	case EGloamMeetFigure::Corners: Placer.Corners(); break;
	case EGloamMeetFigure::File:    Placer.File(false); break;
	case EGloamMeetFigure::Chase:   Placer.File(true); break;
	default: break;
	}
	return true;
}
