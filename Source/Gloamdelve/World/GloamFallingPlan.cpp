#include "World/GloamFallingPlan.h"

#include "Rules/GloamDice.h"

namespace GloamFallingPlanLocal
{
	using namespace GloamFallingPlan;

	constexpr int32 Nodes = 5;                              // platforms stand on a grid of five by five places
	constexpr int32 Rim = 7;                                // cells from the first place to the edge of the sheet: a pad reaches five
	constexpr int32 Sheet = (Nodes - 1) * Span + Rim * 2 + 1;
	static_assert(Sheet <= GloamConst::MaxGrid, "the course has to fit into a floor");

	// Dice of the journey: numbers below 100 belong to GloamBelow.
	constexpr int32 DiceOfCourse = 100;
	constexpr int32 DiceOfEdge = 101;

	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	// A fixed way through the places, in case the dice find none.
	const FIntPoint PlainCourse[Ways + 1] = { FIntPoint(0, 0), FIntPoint(1, 0), FIntPoint(2, 0), FIntPoint(2, 1), FIntPoint(2, 2), FIntPoint(1, 2), FIntPoint(0, 2) };

	struct FCourseCanvas
	{
		TArray<EGloamCell> Cells;
		FCourseCanvas() { Cells.Init(EGloamCell::Void, Sheet * Sheet); }
		void Put(const FIntPoint& C, EGloamCell As)
		{
			if (C.X < 1 || C.Y < 1 || C.X >= Sheet - 1 || C.Y >= Sheet - 1) { return; }
			EGloamCell& Here = Cells[C.Y * Sheet + C.X];
			if (As == EGloamCell::Void || Here != EGloamCell::Room) { Here = As; }      // a platform stays one
		}
	};

	// One way between two platforms, in its own directions: Along from the first to the second, Aside to one hand.
	struct FCourseFrame
	{
		FIntPoint From;
		FIntPoint Along;
		FIntPoint Aside;
		FIntPoint At(int32 Far, int32 Off) const { return From + Along * Far + Aside * Off; }
	};

	void Fill(FCourseCanvas& Canvas, const FCourseFrame& Frame, int32 FarA, int32 FarB, int32 OffA, int32 OffB, EGloamCell As)
	{
		for (int32 Far = FarA; Far <= FarB; ++Far)
		{
			for (int32 Off = OffA; Off <= OffB; ++Off) { Canvas.Put(Frame.At(Far, Off), As); }
		}
	}

	bool Roll(FRandomStream& Dice, TArray<FIntPoint>& Out)
	{
		Out.Reset();
		Out.Add(FIntPoint(Dice.RandRange(0, Nodes - 1), Dice.RandRange(0, Nodes - 1)));
		while (Out.Num() < Ways + 1)
		{
			TArray<FIntPoint, TInlineAllocator<4>> Free;
			for (const FIntPoint& Side : Sides)
			{
				const FIntPoint Next = Out.Last() + Side;
				if (Next.X >= 0 && Next.Y >= 0 && Next.X < Nodes && Next.Y < Nodes && !Out.Contains(Next)) { Free.Add(Next); }
			}
			if (Free.Num() == 0) { return false; }
			Out.Add(Free[Dice.RandRange(0, Free.Num() - 1)]);
		}
		// A course with no bend at all would be a corridor.
		return Out.Last() != Out[0] + (Out[1] - Out[0]) * Ways;
	}

	TArray<int32> StepsTo(const FGloamLayout& Layout, const FIntPoint& To)
	{
		TArray<int32> Steps;
		Steps.Init(INDEX_NONE, Layout.Cells.Num());
		TArray<FIntPoint> Queue;
		Queue.Reserve(Layout.Cells.Num());
		Queue.Add(To);
		Steps[To.Y * Layout.Width + To.X] = 0;
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const FIntPoint Here = Queue[Head];
			for (const FIntPoint& Side : Sides)
			{
				const FIntPoint Next = Here + Side;
				if (!Layout.IsOpen(Next) || Steps[Next.Y * Layout.Width + Next.X] != INDEX_NONE) { continue; }
				Steps[Next.Y * Layout.Width + Next.X] = Steps[Here.Y * Layout.Width + Here.X] + 1;
				Queue.Add(Next);
			}
		}
		return Steps;
	}
}

GloamFallingPlan::FPlan GloamFallingPlan::Make(int32 Seed, int32 Floor)
{
	using namespace GloamFallingPlanLocal;
	FRandomStream Dice = GloamDice::Stream(Seed, GloamDice::EWho::Journey, DiceOfCourse);
	FPlan Plan;
	TArray<FIntPoint> Course;
	bool bFound = false;
	for (int32 Try = 0; Try < 60 && !bFound; ++Try) { bFound = Roll(Dice, Course); }
	if (!bFound)
	{
		Course = TArray<FIntPoint>(PlainCourse, UE_ARRAY_COUNT(PlainCourse));
		Plan.bPlain = true;
	}

	// Four forks and two others, which are never the same.
	Plan.Kinds.Init(EWay::Fork, Ways);
	const int32 One = Dice.RandRange(0, Ways - 1);
	const int32 Two = (One + Dice.RandRange(1, Ways - 1)) % Ways;
	const int32 First = Dice.RandRange(0, 3);
	Plan.Kinds[One] = static_cast<EWay>(1 + First);
	Plan.Kinds[Two] = static_cast<EWay>(1 + (First + Dice.RandRange(1, 3)) % 4);

	// Two chests at least on every course, and one of the four is guarded.
	TArray<EPrize> Prizes = { EPrize::Chest, EPrize::Guarded, EPrize::Heap, Dice.FRand() < 0.5f ? EPrize::Heap : EPrize::Chest };
	for (int32 Index = Prizes.Num() - 1; Index > 0; --Index) { Prizes.Swap(Index, Dice.RandRange(0, Index)); }

	FCourseCanvas Canvas;
	TArray<FIntPoint> Hearts;
	for (const FIntPoint& Node : Course) { Hearts.Add(FIntPoint(Rim + Node.X * Span, Rim + Node.Y * Span)); }
	TArray<int32> Wide;
	for (int32 Knot = 0; Knot < Hearts.Num(); ++Knot)
	{
		const bool bEnd = Knot == 0 || Knot == Hearts.Num() - 1;
		Wide.Add(bEnd || Dice.FRand() < 0.7f ? 2 : 1);
		const bool bRound = !bEnd && Wide[Knot] == 2 && Dice.FRand() < 0.4f;
		for (int32 Y = -Wide[Knot]; Y <= Wide[Knot]; ++Y)
		{
			for (int32 X = -Wide[Knot]; X <= Wide[Knot]; ++X)
			{
				if (!bRound || FMath::Abs(X) + FMath::Abs(Y) < 4) { Canvas.Put(Hearts[Knot] + FIntPoint(X, Y), EGloamCell::Room); }
			}
		}
	}

	FIntPoint LastLoop = FIntPoint::ZeroValue;              // the side on which the fork before this one goes round
	for (int32 Way = 0; Way < Ways; ++Way)
	{
		FCourseFrame Frame;
		Frame.From = Hearts[Way];
		Frame.Along = Course[Way + 1] - Course[Way];
		Frame.Aside = FIntPoint(-Frame.Along.Y, Frame.Along.X) * (Dice.FRand() < 0.5f ? 1 : -1);
		const FIntPoint Came = Way > 0 ? Course[Way] - Course[Way - 1] : FIntPoint::ZeroValue;
		// Two loops on the inner side of one bend would run into each other.
		if (Way > 0 && LastLoop == Frame.Along && Frame.Aside == Came * -1) { Frame.Aside = Frame.Aside * -1; }
		LastLoop = FIntPoint::ZeroValue;

		switch (Plan.Kinds[Way])
		{
		case EWay::Bridge:
			Fill(Canvas, Frame, 0, Span, 0, 1, EGloamCell::Passage);
			break;
		case EWay::Hall:
			Fill(Canvas, Frame, 0, Span, -1, 1, EGloamCell::Passage);
			Fill(Canvas, Frame, 3, Span - 3, -2, 2, EGloamCell::Passage);
			break;
		case EWay::Slalom:
			Fill(Canvas, Frame, 0, Span, -1, 1, EGloamCell::Passage);
			Fill(Canvas, Frame, 3, Span - 3, -2, 2, EGloamCell::Passage);
			Fill(Canvas, Frame, 5, 5, -2, 0, EGloamCell::Void);
			Fill(Canvas, Frame, 9, 9, 0, 2, EGloamCell::Void);
			break;
		case EWay::Holes:
		{
			Fill(Canvas, Frame, 0, Span, -1, 1, EGloamCell::Passage);
			Fill(Canvas, Frame, 3, Span - 3, -2, 2, EGloamCell::Passage);
			// One to a row and a row between two, so that there is always a way past.
			int32 Before = 9;
			for (int32 Far = 4; Far <= Span - 4; Far += 2)
			{
				int32 Off = Dice.RandRange(-1, 1);
				if (Off == Before) { Off = Off == 1 ? -1 : Off + 1; }
				Before = Off;
				Canvas.Put(Frame.At(Far, Off), EGloamCell::Void);
			}
			break;
		}
		default:
		{
			// The quick way is straight. The other one leaves it, runs beside it over the deep and comes back. To its prize and on
			// takes about eight steps more: whoever never stops may go round twice or three times, not four times.
			Fill(Canvas, Frame, 0, Span, Dice.FRand() < 0.5f ? -1 : -2, 0, EGloamCell::Passage);
			Fill(Canvas, Frame, 4, 5, 1, 4, EGloamCell::Passage);
			Fill(Canvas, Frame, 9, 10, 1, 4, EGloamCell::Passage);
			Fill(Canvas, Frame, 4, 10, 3, 4, EGloamCell::Passage);
			Fill(Canvas, Frame, 6, 8, 3, 5, EGloamCell::Room);
			FPad& Pad = Plan.Pads.AddDefaulted_GetRef();
			Pad.Cell = Frame.At(7, 5);
			Pad.Heart = Frame.At(7, 4);
			Pad.Prize = Prizes[(Plan.Pads.Num() - 1) % Prizes.Num()];
			LastLoop = Frame.Aside;
			break;
		}
		}
	}

	// Cropped to what there is, with one closed cell all round.
	FIntPoint Low(Sheet, Sheet);
	FIntPoint High(0, 0);
	for (int32 Index = 0; Index < Canvas.Cells.Num(); ++Index)
	{
		if (Canvas.Cells[Index] == EGloamCell::Void) { continue; }
		Low = FIntPoint(FMath::Min(Low.X, Index % Sheet), FMath::Min(Low.Y, Index / Sheet));
		High = FIntPoint(FMath::Max(High.X, Index % Sheet), FMath::Max(High.Y, Index / Sheet));
	}
	const FIntPoint Move = FIntPoint(1, 1) - Low;
	FGloamLayout& Layout = Plan.Layout;
	Layout.Seed = Seed;
	Layout.Floor = Floor;
	Layout.Style = EGloamFloorStyle::Causeways;            // low rims, and the deep under everything
	Layout.Width = High.X - Low.X + 3;
	Layout.Height = High.Y - Low.Y + 3;
	Layout.Tries = 1;
	Layout.bPlain = Plan.bPlain;
	Layout.Cells.Init(EGloamCell::Void, Layout.Width * Layout.Height);
	for (int32 Y = Low.Y; Y <= High.Y; ++Y)
	{
		for (int32 X = Low.X; X <= High.X; ++X) { Layout.Cells[(Y + Move.Y) * Layout.Width + X + Move.X] = Canvas.Cells[Y * Sheet + X]; }
	}
	for (FIntPoint& Heart : Hearts) { Heart = Heart + Move; }
	for (FPad& Pad : Plan.Pads) { Pad.Cell = Pad.Cell + Move; Pad.Heart = Pad.Heart + Move; }
	Plan.Knots = Hearts;

	Layout.Start = Hearts[0];
	Layout.Exit = Hearts.Last();
	Layout.StartRoom = 0;
	Layout.ExitRoom = Hearts.Num() - 1;
	Layout.EventCell = Hearts[2];                           // a journey has no event, but others ask where one would be
	Layout.LampCells = { Hearts[2], Hearts[3], Hearts[4] };

	// Nothing may be built round the course, so its rooms are only their middle and the corner where a lantern stands: too small for
	// a pack to live in, and marked as a walk, so that no recipe fills them. What lives here is put down by the part itself.
	TSet<FIntPoint> Lanterns;
	auto AddRoom = [&](const FIntPoint& Heart, int32 Reach)
	{
		FGloamRoom& Room = Layout.Rooms.AddDefaulted_GetRef();
		Room.Centre = Heart;
		Room.bHub = true;
		Room.Cells.Add(Heart);
		for (const FIntPoint& Corner : { FIntPoint(Reach, Reach), FIntPoint(-Reach, Reach), FIntPoint(Reach, -Reach), FIntPoint(-Reach, -Reach) })
		{
			const FIntPoint Cell = Heart + Corner;
			bool bCalm = Reach > 1 && Layout.At(Cell) == EGloamCell::Room;
			bool bWall = false;
			for (const FIntPoint& Side : Sides)
			{
				bCalm = bCalm && Layout.At(Cell + Side) != EGloamCell::Passage;
				bWall = bWall || Layout.At(Cell + Side) == EGloamCell::Void;
			}
			if (!bCalm || !bWall) { continue; }
			Room.Cells.Add(Cell);
			Lanterns.Add(Cell);
			break;
		}
	};
	for (int32 Knot = 0; Knot < Hearts.Num(); ++Knot) { AddRoom(Hearts[Knot], Wide[Knot]); }
	for (const FPad& Pad : Plan.Pads) { AddRoom(Pad.Heart, 0); }
	for (const FPad& Pad : Plan.Pads) { if (Pad.Prize == EPrize::Chest) { Layout.ChestCells.Add(Pad.Cell); } }
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
		if (Layout.IsOpen(Cell) && !Lanterns.Contains(Cell)) { Layout.Ways.Kept.Add(Cell); }        // no furniture anywhere
	}

	// The numbers of the fall. The dice only roughen the edge, by less than one step.
	const TArray<int32> Steps = StepsTo(Layout, Layout.Exit);
	const int32 Longest = [&]() { int32 Most = 0; for (const int32 Step : Steps) { Most = FMath::Max(Most, Step); } return Most; }();
	FRandomStream Rough = GloamDice::Stream(Seed, GloamDice::EWho::Journey, DiceOfEdge);
	Plan.Falls.Init(-1.f, Layout.Cells.Num());
	for (int32 Index = 0; Index < Steps.Num(); ++Index)
	{
		if (Steps[Index] == INDEX_NONE) { continue; }
		const FIntPoint Off = FIntPoint(Index % Layout.Width, Index / Layout.Width) - Layout.Exit;
		if (FMath::Abs(Off.X) <= 2 && FMath::Abs(Off.Y) <= 2) { Plan.Falls[Index] = Never; continue; }
		Plan.Falls[Index] = Longest - Steps[Index] + Rough.FRandRange(0.f, 0.4f);
		Plan.Last = FMath::Max(Plan.Last, Plan.Falls[Index]);
	}
	return Plan;
}

FString GloamFallingPlan::Check(const FPlan& Plan)
{
	using namespace GloamFallingPlanLocal;
	const FGloamLayout& Layout = Plan.Layout;
	if (!Plan.IsValid() || Plan.Falls.Num() != Layout.Width * Layout.Height) { return TEXT("there is no plan"); }
	if (Layout.Width > GloamConst::MaxGrid || Layout.Height > GloamConst::MaxGrid) { return TEXT("the grid is too large"); }
	if (Plan.Pads.Num() != Forks || Plan.Knots.Num() != Ways + 1) { return TEXT("the forks do not count up"); }
	if (!Layout.IsOpen(Layout.Start) || !Layout.IsOpen(Layout.Exit)) { return TEXT("start or hatch is shut"); }
	for (const FPad& Pad : Plan.Pads) { if (!Layout.IsOpen(Pad.Cell) || !Layout.IsOpen(Pad.Heart)) { return TEXT("a prize lies over the deep"); } }
	for (const FGloamRoom& Room : Layout.Rooms) { if (!Layout.IsOpen(Room.Centre) || Room.Cells.Num() > 2) { return TEXT("a room is not what it should be"); } }
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
		if (!Layout.IsOpen(Cell)) { if (Plan.Falls[Index] >= 0.f) { return TEXT("a hole falls"); } continue; }
		if (Cell.X < 1 || Cell.Y < 1 || Cell.X >= Layout.Width - 1 || Cell.Y >= Layout.Height - 1) { return TEXT("the rim is open"); }
		const float Fall = Plan.Falls[Index];
		if (Fall < 0.f) { return TEXT("a place cannot be reached"); }
		if (Fall >= Never) { continue; }
		bool bOn = false;
		for (const FIntPoint& Side : Sides)
		{
			const float Next = Plan.FallOf(Cell + Side);
			bOn = bOn || Next >= Never || FMath::FloorToInt32(Next) == FMath::FloorToInt32(Fall) + 1;
		}
		if (!bOn) { return TEXT("there is a place with no way on"); }
	}
	return FString();
}

float GloamFallingPlan::Rate(float HeroPace) { return FMath::Clamp(FMath::IsFinite(HeroPace) ? HeroPace : UsualPace, LeastPace, MostPace) * PaceShare / GloamConst::CellSize; }
float GloamFallingPlan::EdgeAt(float Seconds, float HeroPace) { return (Seconds - Grace) * Rate(HeroPace); }
float GloamFallingPlan::SecondsFor(const FPlan& Plan, float HeroPace) { return Grace + Plan.Last / Rate(HeroPace); }

FIntPoint GloamFallingPlan::PutAhead(const FPlan& Plan, float Edge, const FIntPoint& From)
{
	const FGloamLayout& Layout = Plan.Layout;
	FIntPoint Best = Layout.Exit;
	float Least = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Plan.Falls.Num(); ++Index)
	{
		const float Fall = Plan.Falls[Index];
		if (Fall < Edge + Ahead - 1.f || Fall > Edge + Ahead + 3.f) { continue; }
		const FIntPoint Cell(Index % Layout.Width, Index / Layout.Width);
		if (Plan.Pads.ContainsByPredicate([&Cell](const FPad& Pad) { return Pad.Cell == Cell; })) { continue; }
		// The nearest of them, on whichever arm of a fork he is, and rather in the middle of the way than at its rim.
		const FIntPoint Off = Cell - From;
		int32 Open = 0;
		for (const FIntPoint& Side : GloamFallingPlanLocal::Sides) { Open += Plan.FallOf(Cell + Side) >= 0.f ? 1 : 0; }
		const float Score = FMath::Sqrt(static_cast<float>(Off.X * Off.X + Off.Y * Off.Y)) - Open * 0.6f;
		if (Score < Least) { Least = Score; Best = Cell; }
	}
	return Best;
}
