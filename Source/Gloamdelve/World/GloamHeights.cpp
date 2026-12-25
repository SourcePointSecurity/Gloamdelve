#include "GloamHeights.h"

#include "GloamLayout.h"
#include "HAL/IConsoleManager.h"

namespace GloamHeightsLocal
{
	TAutoConsoleVariable<int32> HeightSwitch(TEXT("Gloam.Trial.Heights"), 0, TEXT("1: some large rooms get a gallery 1.6 m high with two ramps. 0: every floor is flat"));

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	constexpr int32 Deep = 2;               // cells from the wall to the edge
	constexpr int32 LeastLong = 3;          // raised cells along the wall
	constexpr int32 MostLong = 7;
	const FGloamHeightPlan* Loaded = nullptr;

	// Height of a cell at the middle of one of its sides.
	float AtSide(const FGloamHeightPlan& Plan, const FIntPoint& C, const FIntPoint& Side)
	{
		const float Low = Plan.StepsOf(C) * GloamHeights::StepHigh;
		const int32 Ramp = Plan.RampOf(C);
		if (Ramp < 0) { return Low; }
		const int32 Along = Side.X * Ways[Ramp].X + Side.Y * Ways[Ramp].Y;      // 1 at the upper end, -1 at the lower, 0 beside it
		return Low + GloamHeights::StepHigh * 0.5f * (Along + 1);
	}

	bool IsTaken(const FGloamLayout& Layout, const FIntPoint& C)
	{
		if (C == Layout.Start || C == Layout.Exit || C == Layout.EventCell || C == Layout.ShrineCell || C == Layout.BossCell) { return true; }
		if (Layout.LampCells.Contains(C) || Layout.ChestCells.Contains(C) || Layout.HazardCells.Contains(C)) { return true; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Door == C) { return true; } }
		return (Layout.Vault.IsValid() && Layout.Vault.Door == C) || Layout.Levels.IsMouth(C, 1);
	}
}

float FGloamHeightPlan::At(const FVector& Point) const
{
	if (IsFlat()) { return 0.f; }
	const double X = Point.X / GloamConst::CellSize + Width * 0.5;
	const double Y = Point.Y / GloamConst::CellSize + Height * 0.5;
	const FIntPoint Cell(FMath::FloorToInt32(X), FMath::FloorToInt32(Y));
	const float Low = StepsOf(Cell) * GloamHeights::StepHigh;
	const int32 Ramp = RampOf(Cell);
	if (Ramp < 0) { return Low; }
	const FIntPoint& Way = GloamHeightsLocal::Ways[Ramp];
	const double Share = Way.X != 0 ? (Way.X > 0 ? X - Cell.X : 1.0 - (X - Cell.X)) : (Way.Y > 0 ? Y - Cell.Y : 1.0 - (Y - Cell.Y));
	return Low + GloamHeights::StepHigh * static_cast<float>(Share);
}

GloamHeights::EEdge GloamHeights::Between(const FGloamHeightPlan& Plan, const FIntPoint& A, const FIntPoint& B)
{
	if (Plan.IsFlat()) { return EEdge::Walk; }
	const FIntPoint Way = B - A;
	const float Rise = GloamHeightsLocal::AtSide(Plan, B, FIntPoint(-Way.X, -Way.Y)) - GloamHeightsLocal::AtSide(Plan, A, Way);
	return Rise > WalkOver ? EEdge::Wall : (Rise < -WalkOver ? EEdge::Drop : EEdge::Walk);
}

float GloamHeights::ReachShare(float FromHigh, float ToHigh) { return FromHigh - ToHigh > StepHigh * 0.6f ? HighReach : 1.f; }

FGloamHeightPlan GloamHeights::Make(const FGloamLayout& Layout)
{
	using namespace GloamHeightsLocal;
	FGloamHeightPlan Plan;
	if (Layout.Floor < LeastFloor || Layout.Style == EGloamFloorStyle::Arena || Layout.Style == EGloamFloorStyle::Mooring || Layout.Style == EGloamFloorStyle::Causeways || Layout.bPlain) { return Plan; }
	Plan.Width = Layout.Width;
	Plan.Height = Layout.Height;
	Plan.Steps.Init(0, Layout.Cells.Num());
	Plan.Ramps.Init(0, Layout.Cells.Num());
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Layout.Seed), 0x4E16u)));
	const int32 Most = 1 + Layout.Rooms.Num() / 10;
	for (int32 Room = 0; Room < Layout.Rooms.Num() && Plan.Galleries.Num() < Most; ++Room)
	{
		const FGloamRoom& Here = Layout.Rooms[Room];
		// Not where something large is built, nor over water, nor around a hole.
		const bool bPlainSet = Here.Set == EGloamRoomSet::None || Here.Set == EGloamRoomSet::Statues || Here.Set == EGloamRoomSet::Nest;
		if (Here.bHub || !bPlainSet || Here.Cells.Num() < 24 || Room == Layout.StartRoom || Layout.Levels.HasShaftIn(Room) || Rng.FRand() < 0.35f) { continue; }

		// All strips of two cells along a far wall whose ends have ground to step on, the longest being the best.
		TArray<FGloamGallery> Found;
		for (const FIntPoint& Corner : Here.Cells)
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FIntPoint Wall = Ways[Side];
				const FIntPoint Along = Ways[1 - Side];
				int32 Long = 0;                 // including both ramps
				for (; Long < MostLong + 2; ++Long)
				{
					bool bGood = Layout.At(Corner + Along * Long + Wall) == EGloamCell::Void;
					// Two raised cells, and one before them that stays free to walk past.
					for (int32 Out = 0; Out <= Deep && bGood; ++Out)
					{
						const FIntPoint C = Corner + Along * Long + Wall * -Out;
						bGood = Layout.At(C) == EGloamCell::Room && (Out == Deep || (!IsTaken(Layout, C) && Here.Cells.Contains(C)));
					}
					if (!bGood) { break; }
				}
				if (Long < LeastLong + 2) { continue; }
				for (int32 Try = Long; Try >= LeastLong + 2; --Try)
				{
					bool bEnds = true;
					for (int32 Out = 0; Out < Deep && bEnds; ++Out)
					{
						bEnds = Layout.IsOpen(Corner + Along * -1 + Wall * -Out) && Layout.IsOpen(Corner + Along * Try + Wall * -Out);
					}
					if (!bEnds) { continue; }
					FGloamGallery One;
					One.Room = Room;
					One.Wall = Wall;
					One.High = Corner + Along * (Try - 1);
					One.Low = Corner + Wall * -(Deep - 1);
					Found.Add(One);
					break;
				}
			}
		}
		if (Found.Num() == 0) { continue; }
		const FGloamGallery Pick = Found[Rng.RandRange(0, Found.Num() - 1)];
		const bool bAlongX = Pick.Wall.X == 0;
		for (int32 Y = Pick.Low.Y; Y <= Pick.High.Y; ++Y)
		{
			for (int32 X = Pick.Low.X; X <= Pick.High.X; ++X)
			{
				const int32 Index = Y * Plan.Width + X;
				const bool bFirst = bAlongX ? X == Pick.Low.X : Y == Pick.Low.Y;
				const bool bLast = bAlongX ? X == Pick.High.X : Y == Pick.High.Y;
				if (bFirst) { Plan.Ramps[Index] = static_cast<uint8>(1 + (bAlongX ? 0 : 1)); }
				else if (bLast) { Plan.Ramps[Index] = static_cast<uint8>(1 + (bAlongX ? 2 : 3)); }
				else { Plan.Steps[Index] = 1; }
			}
		}
		Plan.Galleries.Add(Pick);
	}
	return Plan;
}

TArray<int32> GloamHeights::FlowTo(const FGloamLayout& Layout, const FGloamHeightPlan& Plan, const FIntPoint& To)
{
	TArray<int32> Steps;
	Steps.Init(INDEX_NONE, Layout.Cells.Num());
	if (!Layout.IsOpen(To)) { return Steps; }
	TArray<FIntPoint> Queue;
	Queue.Add(To);
	Steps[To.Y * Layout.Width + To.X] = 0;
	for (int32 Next = 0; Next < Queue.Num(); ++Next)
	{
		const FIntPoint Here = Queue[Next];
		for (const FIntPoint& Way : GloamHeightsLocal::Ways)
		{
			const FIntPoint There = Here + Way;
			// Searched from the goal outwards, so the question is whether one gets from There to Here.
			if (!Layout.IsOpen(There) || Steps[There.Y * Layout.Width + There.X] != INDEX_NONE || !CanGo(Plan, There, Here)) { continue; }
			Steps[There.Y * Layout.Width + There.X] = Steps[Here.Y * Layout.Width + Here.X] + 1;
			Queue.Add(There);
		}
	}
	return Steps;
}

FString GloamHeights::Check(const FGloamLayout& Layout, const FGloamHeightPlan& Plan)
{
	using namespace GloamHeightsLocal;
	if (Plan.IsFlat()) { return FString(); }
	if (Plan.Width != Layout.Width || Plan.Steps.Num() != Layout.Cells.Num() || Plan.Ramps.Num() != Layout.Cells.Num()) { return TEXT("the plan belongs to another floor"); }
	for (const FGloamGallery& One : Plan.Galleries)
	{
		int32 Ramps = 0;
		for (int32 Y = One.Low.Y; Y <= One.High.Y; ++Y)
		{
			for (int32 X = One.Low.X; X <= One.High.X; ++X)
			{
				const FIntPoint C(X, Y);
				if (Layout.At(C) != EGloamCell::Room) { return TEXT("a gallery over rock"); }
				if (IsTaken(Layout, C)) { return TEXT("a gallery over something that stands there"); }
				Ramps += Plan.RampOf(C) >= 0 ? 1 : 0;
				if (Plan.StepsOf(C) > 0 && Plan.RampOf(C) < 0)
				{
					for (const FIntPoint& Way : Ways) { if (Layout.At(C + Way) == EGloamCell::Passage) { return TEXT("a gallery before a door"); } }
				}
			}
		}
		if (Ramps != Deep * 2) { return TEXT("a gallery without two ramps"); }
	}
	// One can always drop or walk down, so what is left to ask is whether the top can be reached from everywhere on this level.
	for (const FGloamGallery& One : Plan.Galleries)
	{
		const FIntPoint Top = One.High + (One.Wall.X == 0 ? FIntPoint(-1, 0) : FIntPoint(0, -1));
		const TArray<int32> OnFoot = GloamLayouts::Distances(Layout, Top);
		const TArray<int32> ToTop = FlowTo(Layout, Plan, Top);
		for (int32 Index = 0; Index < OnFoot.Num(); ++Index) { if ((OnFoot[Index] == INDEX_NONE) != (ToTop[Index] == INDEX_NONE)) { return TEXT("a place from which a gallery cannot be reached"); } }
	}
	return FString();
}

bool GloamHeights::IsOn() { return GloamHeightsLocal::HeightSwitch.GetValueOnAnyThread() > 0; }
void GloamHeights::Use(const FGloamHeightPlan* Plan) { GloamHeightsLocal::Loaded = Plan && !Plan->IsFlat() ? Plan : nullptr; }
const FGloamHeightPlan* GloamHeights::Used() { return GloamHeightsLocal::Loaded; }
float GloamHeights::FloorAt(const FVector& Point) { return GloamHeightsLocal::Loaded ? GloamHeightsLocal::Loaded->At(Point) : 0.f; }
