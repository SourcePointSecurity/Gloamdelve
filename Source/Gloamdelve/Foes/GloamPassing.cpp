#include "Foes/GloamPassing.h"

#include "Foes/GloamFoeTools.h"
#include "Rules/GloamDice.h"

namespace GloamPassingLocal
{
	// Dice of both: numbers below 100 belong to GloamBelow.
	constexpr int32 DiceOfTime = 100;
	constexpr int32 DiceOfWay = 101;

	// Whoever stands in the very middle can look up and walk out of the shadow.
	static_assert(GloamWalkerRules::Warning >= GloamFair::Needs(GloamFair::OutOfCircle(GloamWalkerRules::Radius)), "the foot of the walker comes too soon");
	static_assert(GloamWalkerRules::StepEvery > GloamWalkerRules::Warning, "two shadows at once");

	const FIntPoint Sides[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	bool IsWide(const FGloamFloorInfo& Info, const FIntPoint& Cell)
	{
		for (int32 DY = -1; DY <= 1; ++DY)
		{
			for (int32 DX = -1; DX <= 1; ++DX) { if (!Info.IsOpen(Cell + FIntPoint(DX, DY))) { return false; } }
		}
		return Info.Cells[Info.ToIndex(Cell)] == EGloamCell::Room;
	}

	double ToDoors(const FGloamFloorInfo& Info, const FVector& At)
	{
		double Least = FMath::Min(FVector::Dist2D(At, Info.CellToWorld(Info.Start)), FVector::Dist2D(At, Info.CellToWorld(Info.Exit)));
		for (const FIntPoint& Cell : Info.MoreExits) { Least = FMath::Min(Least, FVector::Dist2D(At, Info.CellToWorld(Cell))); }
		return Least;
	}

	// A foot that would come down on the way in or out is set down beside it.
	FVector KeepOff(const FGloamFloorInfo& Info, FVector At)
	{
		auto Push = [&At, &Info](const FIntPoint& Cell)
		{
			const FVector Middle = Info.CellToWorld(Cell);
			const FVector Off = At - Middle;
			if (Off.SizeSquared2D() >= FMath::Square(GloamWalkerRules::KeepsOff)) { return; }
			At = Middle + (Off.SizeSquared2D() > 1.0 ? Off.GetSafeNormal2D() : FVector::ForwardVector) * (GloamWalkerRules::KeepsOff + 5.0);
		};
		Push(Info.Exit);
		for (const FIntPoint& Cell : Info.MoreExits) { Push(Cell); }
		Push(Info.Start);
		return At;
	}
}

TArray<GloamWalkerRules::FCrossing> GloamWalkerRules::Make(const FGloamFloorInfo& Info, const TArray<FIntPoint>& Rooms, TFunctionRef<bool(const FVector&)> IsFree)
{
	using namespace GloamPassingLocal;
	TArray<FCrossing> All;
	if (Info.Width <= 0 || Info.Height <= 0 || Info.Cells.Num() != Info.Width * Info.Height) { return All; }
	FRandomStream Time = GloamDice::Stream(Info.Seed, GloamDice::EWho::Walker, DiceOfTime);
	float Next = Time.FRandRange(35.f, 80.f);
	const FVector2D Half(Info.Width * GloamConst::CellSize * 0.5, Info.Height * GloamConst::CellSize * 0.5);
	for (int32 Number = 0; Number < Crossings; ++Number)
	{
		FRandomStream Dice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Walker, DiceOfWay, Number);
		// Through two rooms that lie apart, and on in both directions until it is off the floor.
		FVector Through = FVector::ZeroVector;
		FVector Heading = FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector();
		if (Rooms.Num() > 1)
		{
			const FVector One = Info.CellToWorld(Rooms[Dice.RandRange(0, Rooms.Num() - 1)]);
			for (int32 Try = 0; Try < 12; ++Try)
			{
				const FVector Two = Info.CellToWorld(Rooms[Dice.RandRange(0, Rooms.Num() - 1)]);
				if (FVector::Dist2D(One, Two) < 8.0 * GloamConst::CellSize) { continue; }
				Through = One;
				Heading = (Two - One).GetSafeNormal2D();
				break;
			}
		}
		const FVector Aside(-Heading.Y, Heading.X, 0.0);
		// The stretch of the line that lies over the floor.
		double Low = -1.0e9;
		double High2 = 1.0e9;
		for (int32 Axis = 0; Axis < 2; ++Axis)
		{
			const double Way = Heading[Axis];
			const double From = Through[Axis];
			if (FMath::Abs(Way) < 1.0e-4) { continue; }
			const double A = (-Half[Axis] - From) / Way;
			const double B = (Half[Axis] - From) / Way;
			Low = FMath::Max(Low, FMath::Min(A, B));
			High2 = FMath::Min(High2, FMath::Max(A, B));
		}
		FCrossing& Now = All.AddDefaulted_GetRef();
		Now.Begin = Next;
		Now.Heading = Heading;
		const int32 Steps = FMath::Clamp(FMath::CeilToInt32((High2 - Low) / Stride), 4, 48);
		const float Sway = Dice.FRandRange(0.f, 6.f);
		TArray<TPair<int32, FIntPoint>> Cellars;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			const double Turn = FMath::DegreesToRadians(120.0 * (Step % Legs));
			const FVector Body = Through + Heading * (Low + (Step + 0.5) * Stride) + Aside * (260.0 * FMath::Sin(Step * 0.7 + Sway));
			FVector Foot = Body + (Heading * FMath::Cos(Turn) + Aside * FMath::Sin(Turn)) * Spread;
			// It would rather have floor under its foot than the top of a wall, if there is some right beside it.
			FIntPoint Cell = Info.WorldToCell(Foot);
			if (!Info.IsOpen(Cell))
			{
				double Least = FMath::Square(GloamConst::CellSize * 1.3);
				FVector Better = Foot;
				for (int32 DY = -1; DY <= 1; ++DY)
				{
					for (int32 DX = -1; DX <= 1; ++DX)
					{
						const FIntPoint Side = Cell + FIntPoint(DX, DY);
						const double Far = FVector::DistSquared2D(Foot, Info.CellToWorld(Side));
						if (Info.IsOpen(Side) && Far < Least) { Least = Far; Better = Info.CellToWorld(Side); }
					}
				}
				Foot = Better;
			}
			Foot = KeepOff(Info, FVector(Foot.X, Foot.Y, 0.0));
			Cell = Info.WorldToCell(Foot);
			// A cellar needs room: the cell itself, or one beside it. That step then comes down there.
			FIntPoint Under(INDEX_NONE, INDEX_NONE);
			double Closest = TNumericLimits<double>::Max();
			for (int32 DY = -1; DY <= 1; ++DY)
			{
				for (int32 DX = -1; DX <= 1; ++DX)
				{
					const FIntPoint Side = Cell + FIntPoint(DX, DY);
					const FVector Middle = Info.CellToWorld(Side);
					const double Far = FVector::DistSquared2D(Foot, Middle);
					if (Far < Closest && Info.IsOpen(Side) && IsWide(Info, Side) && ToDoors(Info, Middle) > 1200.0 && IsFree(Middle)) { Closest = Far; Under = Side; }
				}
			}
			if (Under.X >= 0) { Cellars.Add({ Step, Under }); }
			Now.Feet.Add(Foot);
		}
		if (Cellars.Num() > 0)
		{
			const TPair<int32, FIntPoint> Pick = Cellars[Dice.RandRange(0, Cellars.Num() - 1)];
			Now.Cellar = Pick.Key;
			Now.CellarAt = Pick.Value;
			Now.Feet[Now.Cellar] = Info.CellToWorld(Pick.Value);
		}
		Next = Now.End() + Time.FRandRange(60.f, 110.f);
	}
	return All;
}

FString GloamWalkerRules::Check(const FGloamFloorInfo& Info, const TArray<FCrossing>& All)
{
	float Before = 0.f;
	for (const FCrossing& One : All)
	{
		if (One.Begin < Before + Calls) { return TEXT("it comes before it is heard"); }
		Before = One.End();
		if (One.Feet.Num() < 4) { return TEXT("it does not cross"); }
		for (const FVector& Foot : One.Feet)
		{
			if (!FMath::IsFinite(Foot.X) || !FMath::IsFinite(Foot.Y)) { return TEXT("a step is nowhere"); }
			if (FVector::Dist2D(Foot, Info.CellToWorld(Info.Start)) < KeepsOff) { return TEXT("it treads on the way in"); }
		}
		if (One.Cellar != INDEX_NONE && (!One.Feet.IsValidIndex(One.Cellar) || !Info.IsOpen(Info.WorldToCell(One.Feet[One.Cellar])))) { return TEXT("a cellar lies in the rock"); }
	}
	return FString();
}

// ---------------------------------------------------------------- The shoal

GloamShoalRules::FRun GloamShoalRules::Make(const FGloamFloorInfo& Info)
{
	using namespace GloamPassingLocal;
	FRun Run;
	if (Info.Width <= 0 || Info.Height <= 0 || Info.Cells.Num() != Info.Width * Info.Height) { return Run; }
	FRandomStream Dice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Shoal, DiceOfTime);
	Run.Begin = Dice.FRandRange(35.f, 130.f);

	// The hole is at the foot of a wall, in a room, away from where the hero comes and goes.
	TArray<FIntPoint> Holes;
	for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
		if (Info.Cells[Index] != EGloamCell::Room || ToDoors(Info, Info.CellToWorld(Cell)) < 1500.0) { continue; }
		int32 Shut = 0;
		for (const FIntPoint& Side : Sides) { Shut += Info.IsOpen(Cell + Side) ? 0 : 1; }
		if (Shut == 1 || Shut == 2) { Holes.Add(Cell); }
	}
	if (Holes.Num() == 0) { return Run; }

	TArray<int32> Steps;
	TArray<FIntPoint> Queue;
	for (int32 Try = 0; Try < 6; ++Try)
	{
		const FIntPoint Hole = Holes[Dice.RandRange(0, Holes.Num() - 1)];
		Steps.Init(INDEX_NONE, Info.Cells.Num());
		Queue.Reset();
		Queue.Add(Hole);
		Steps[Info.ToIndex(Hole)] = 0;
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const FIntPoint Here = Queue[Head];
			for (const FIntPoint& Side : Sides)
			{
				const FIntPoint There = Here + Side;
				if (!Info.IsOpen(There) || Steps[Info.ToIndex(There)] != INDEX_NONE) { continue; }
				Steps[Info.ToIndex(There)] = Steps[Info.ToIndex(Here)] + 1;
				Queue.Add(There);
			}
		}
		// Queue is in order of its steps, so the last one is the furthest.
		const int32 Reach = FMath::Min(WantedCells, Steps[Info.ToIndex(Queue.Last())]);
		if (Reach < 14 && Try < 5) { continue; }
		TArray<FIntPoint> From;
		for (const FIntPoint& Cell : Queue) { if (Steps[Info.ToIndex(Cell)] == Reach) { From.Add(Cell); } }
		FIntPoint Here = From[Dice.RandRange(0, From.Num() - 1)];
		Run.Way.Add(Info.CellToWorld(Here));
		int32 Kept = Dice.RandRange(0, 3);
		while (Steps[Info.ToIndex(Here)] > 0)
		{
			// Straight on as long as that is a way; else whichever side the dice like.
			int32 Best = INDEX_NONE;
			for (int32 Probe = 0; Probe < 4 && Best == INDEX_NONE; ++Probe)
			{
				const int32 Side = (Kept + Probe) % 4;
				const FIntPoint There = Here + Sides[Side];
				if (Info.IsOpen(There) && Steps[Info.ToIndex(There)] == Steps[Info.ToIndex(Here)] - 1) { Best = Side; }
			}
			if (Best == INDEX_NONE) { break; }
			Kept = Best;
			Here = Here + Sides[Best];
			Run.Way.Add(Info.CellToWorld(Here));
		}
		break;
	}
	Run.Length = FMath::Max(0, Run.Way.Num() - 1) * GloamConst::CellSize;
	Run.Speed = Run.Length / (Runs - Tail);
	return Run;
}

FVector GloamShoalRules::At(const FRun& Run, float Along, FVector& OutWay)
{
	OutWay = FVector::ForwardVector;
	if (Run.Way.Num() < 2) { return Run.Way.Num() > 0 ? Run.Way[0] : FVector::ZeroVector; }
	const float Place = FMath::Clamp(Along, 0.f, Run.Length) / GloamConst::CellSize;
	const int32 Index = FMath::Clamp(FMath::FloorToInt32(Place), 0, Run.Way.Num() - 2);
	const float Part = FMath::Clamp(Place - Index, 0.f, 1.f);
	// Corners are cut: a curve through the middles of the stretches, not of the cells.
	const FVector A = Part < 0.5f ? (Index > 0 ? (Run.Way[Index - 1] + Run.Way[Index]) * 0.5 : Run.Way[0]) : (Run.Way[Index] + Run.Way[Index + 1]) * 0.5;
	const FVector Bend = Part < 0.5f ? Run.Way[Index] : Run.Way[Index + 1];
	const FVector B = Part < 0.5f ? (Run.Way[Index] + Run.Way[Index + 1]) * 0.5 : (Index + 2 < Run.Way.Num() ? (Run.Way[Index + 1] + Run.Way[Index + 2]) * 0.5 : Run.Way.Last());
	const double T = Part < 0.5f ? 0.5 + Part : Part - 0.5;
	const FVector Spot = A * (1.0 - T) * (1.0 - T) + Bend * 2.0 * T * (1.0 - T) + B * T * T;
	OutWay = ((Bend - A) * (1.0 - T) + (B - Bend) * T).GetSafeNormal2D();
	if (OutWay.IsNearlyZero()) { OutWay = (Run.Way[Index + 1] - Run.Way[Index]).GetSafeNormal2D(); }
	return Spot;
}

FString GloamShoalRules::Check(const FGloamFloorInfo& Info, const FRun& Run)
{
	if (!Run.IsValid()) { return TEXT("they have no way"); }
	for (int32 Index = 0; Index < Run.Way.Num(); ++Index)
	{
		if (!Info.IsOpen(Info.WorldToCell(Run.Way[Index]))) { return TEXT("they run through the rock"); }
		if (Index > 0 && !FMath::IsNearlyEqual(FVector::Dist2D(Run.Way[Index - 1], Run.Way[Index]), static_cast<double>(GloamConst::CellSize), 1.0)) { return TEXT("their way has a gap"); }
	}
	if (!FMath::IsNearlyEqual(Run.LastIn() - Run.FirstAt(), Runs, 0.1f)) { return TEXT("they take too long or too short"); }
	if (Run.Speed > 500.f) { return TEXT("nobody can follow them"); }
	if (GloamPassingLocal::ToDoors(Info, Run.Way.Last()) < 1500.0) { return TEXT("the hole is at the hatch"); }
	return FString();
}
