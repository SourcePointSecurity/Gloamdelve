// Automation tests of the falling floor, the Long Walker and the shoals. They need no world and no content:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Fall; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamFoeTools.h"
#include "Foes/GloamPassing.h"
#include "GloamTypes.h"
#include "World/GloamFallingPlan.h"
#include "World/GloamLayout.h"
#include <limits>

namespace GloamFallTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const FIntPoint Around[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	FGloamFloorInfo InfoOf(const FGloamLayout& Layout)
	{
		FGloamFloorInfo Info;
		Info.Floor = Layout.Floor;
		Info.Seed = Layout.Seed;
		Info.Style = Layout.Style;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		Info.Cells = Layout.Cells;
		Info.Start = Layout.Start;
		Info.Exit = Layout.Exit;
		return Info;
	}

	TArray<int32> StepsTo(const FGloamLayout& Layout, const FIntPoint& To)
	{
		TArray<int32> Steps;
		Steps.Init(INDEX_NONE, Layout.Cells.Num());
		TArray<FIntPoint> Queue = { To };
		Steps[To.Y * Layout.Width + To.X] = 0;
		for (int32 Head = 0; Head < Queue.Num(); ++Head)
		{
			const FIntPoint Here = Queue[Head];
			for (const FIntPoint& Side : Around)
			{
				const FIntPoint Next = Here + Side;
				if (!Layout.IsOpen(Next) || Steps[Next.Y * Layout.Width + Next.X] != INDEX_NONE) { continue; }
				Steps[Next.Y * Layout.Width + Next.X] = Steps[Here.Y * Layout.Width + Here.X] + 1;
				Queue.Add(Next);
			}
		}
		return Steps;
	}

	// The least lead in seconds of a hero who looks round for Waits seconds, then walks from platform to platform and stops at the
	// prizes of the ways in Round.
	float LeastLead(const GloamFallingPlan::FPlan& Plan, float HeroPace, float Waits, uint32 Round, float Stops)
	{
		TArray<TPair<FIntPoint, float>> Goals;
		int32 Fork = 0;
		for (int32 Way = 0; Way < Plan.Kinds.Num(); ++Way)
		{
			if (Plan.Kinds[Way] == GloamFallingPlan::EWay::Fork)
			{
				if ((Round & (1u << Fork)) != 0) { Goals.Emplace(Plan.Pads[Fork].Heart, Stops); }
				++Fork;
			}
			Goals.Emplace(Plan.Knots[Way + 1], 0.f);
		}
		FIntPoint Here = Plan.Layout.Start;
		float Clock = Waits;
		float Least = 1000.f;
		const float Rate = GloamFallingPlan::Rate(HeroPace);
		auto Look = [&]()
		{
			const float Number = Plan.FallOf(Here);
			if (Number < GloamFallingPlan::Never) { Least = FMath::Min(Least, (Number - GloamFallingPlan::EdgeAt(Clock, HeroPace)) / Rate); }
		};
		for (const TPair<FIntPoint, float>& Goal : Goals)
		{
			const TArray<int32> Steps = StepsTo(Plan.Layout, Goal.Key);
			for (int32 Guard = 0; Here != Goal.Key && Guard < 2000; ++Guard)
			{
				const int32 Now = Steps[Here.Y * Plan.Layout.Width + Here.X];
				for (const FIntPoint& Side : Around)
				{
					const FIntPoint Next = Here + Side;
					if (Plan.Layout.IsOpen(Next) && Steps[Next.Y * Plan.Layout.Width + Next.X] == Now - 1) { Here = Next; break; }
				}
				Clock += GloamConst::CellSize / HeroPace;
				Look();
			}
			Clock += Goal.Value;
			Look();
		}
		return Least;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFallCoursesTest, "Gloamdelve.Fall.Courses", GloamFallTestsLocal::Flags)
bool FGloamFallCoursesTest::RunTest(const FString& Parameters)
{
	using namespace GloamFallTestsLocal;
	int32 Broken = 0;
	int32 Plain = 0;
	int32 Differ = 0;
	int32 WrongTime = 0;
	TSet<uint32> Shapes;
	FString First;
	constexpr int32 Number = 300;
	for (int32 Seed = 1; Seed <= Number; ++Seed)
	{
		const GloamFallingPlan::FPlan Plan = GloamFallingPlan::Make(Seed * 7919, 9 + Seed % 60);
		const FString Words = GloamFallingPlan::Check(Plan);
		if (!Words.IsEmpty()) { ++Broken; if (First.IsEmpty()) { First = FString::Printf(TEXT("seed %d: %s"), Seed * 7919, *Words); } continue; }
		Plain += Plan.bPlain ? 1 : 0;
		const float Seconds = GloamFallingPlan::SecondsFor(Plan, GloamFallingPlan::UsualPace);
		WrongTime += Seconds < 75.f || Seconds > 110.f ? 1 : 0;
		const GloamFallingPlan::FPlan Again = GloamFallingPlan::Make(Seed * 7919, 9 + Seed % 60);
		Differ += Again.Layout.Cells != Plan.Layout.Cells || Again.Falls != Plan.Falls ? 1 : 0;
		Shapes.Add(FCrc::MemCrc32(Plan.Layout.Cells.GetData(), static_cast<int32>(Plan.Layout.Cells.Num() * sizeof(EGloamCell))));
	}
	TestEqual(*FString::Printf(TEXT("Courses that break a promise (%s)"), *First), Broken, 0);
	TestTrue(TEXT("The dice nearly always find a course"), Plain < Number / 50);
	TestEqual(TEXT("The same number gives the same course"), Differ, 0);
	TestEqual(TEXT("It takes about ninety seconds"), WrongTime, 0);
	TestTrue(TEXT("Hardly two are the same"), Shapes.Num() > Number * 9 / 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFallFairTest, "Gloamdelve.Fall.Fair", GloamFallTestsLocal::Flags)
bool FGloamFallFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamFallTestsLocal;
	int32 Straight = 0;
	int32 OneWay = 0;
	int32 Behind = 0;
	int32 Greedy = 0;
	constexpr int32 Number = 60;
	for (int32 Seed = 1; Seed <= Number; ++Seed)
	{
		const GloamFallingPlan::FPlan Plan = GloamFallingPlan::Make(Seed * 104729, 12);
		// Nobody who walks on is ever caught, not the slowest either, who looks round until the first stone falls.
		Straight += LeastLead(Plan, GloamFair::WalkSpeed, GloamFallingPlan::Grace, 0u, 0.f) <= 0.f ? 1 : 0;
		// Whoever starts in time has one of the prizes for nothing, with a second for it.
		OneWay += LeastLead(Plan, GloamFallingPlan::UsualPace, 3.f, 1u << (Seed % GloamFallingPlan::Forks), 1.f) <= 0.f ? 1 : 0;
		// All four without a dash cost something.
		Greedy += LeastLead(Plan, GloamFallingPlan::UsualPace, 6.f, 15u, 2.f) <= 0.f ? 1 : 0;
		// Put ahead is ahead.
		for (float Edge = 0.f; Edge < Plan.Last; Edge += 5.f)
		{
			const FIntPoint To = GloamFallingPlan::PutAhead(Plan, Edge, Plan.Layout.Start);
			Behind += Plan.FallOf(To) < Edge + GloamFallingPlan::Ahead - 1.5f ? 1 : 0;
		}
	}
	TestEqual(TEXT("Caught although he only walked"), Straight, 0);
	TestTrue(TEXT("One prize can be had for nothing"), OneWay * 10 <= Number);
	TestTrue(TEXT("All four cannot"), Greedy * 10 >= Number * 9);
	TestEqual(TEXT("Put down behind the edge"), Behind, 0);
	TestTrue(TEXT("A pace that is no number is taken for the usual one"), FMath::IsNearlyEqual(GloamFallingPlan::Rate(std::numeric_limits<float>::quiet_NaN()), GloamFallingPlan::Rate(GloamFallingPlan::UsualPace)));
	TestTrue(TEXT("Nothing falls while he looks round"), GloamFallingPlan::EdgeAt(GloamFallingPlan::Grace - 0.1f, 520.f) < 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFallWalkerTest, "Gloamdelve.Fall.Walker", GloamFallTestsLocal::Flags)
bool FGloamFallWalkerTest::RunTest(const FString& Parameters)
{
	using namespace GloamFallTestsLocal;
	int32 Broken = 0;
	int32 Differ = 0;
	int32 Same = 0;
	int32 Cellars = 0;
	int32 Floor = 0;
	int32 Steps = 0;
	constexpr int32 Number = 120;
	for (int32 Seed = 1; Seed <= Number; ++Seed)
	{
		const FGloamLayout Layout = GloamLayouts::Make(Seed * 6151, static_cast<EGloamFloorStyle>(Seed % 3), 12);
		const FGloamFloorInfo Info = InfoOf(Layout);
		TArray<FIntPoint> Rooms;
		for (const FGloamRoom& Room : Layout.Rooms) { Rooms.Add(Room.Centre); }
		auto Free = [](const FVector&) { return true; };
		const TArray<GloamWalkerRules::FCrossing> All = GloamWalkerRules::Make(Info, Rooms, Free);
		const FString Words = GloamWalkerRules::Check(Info, All);
		if (!Words.IsEmpty() || All.Num() != GloamWalkerRules::Crossings) { ++Broken; AddInfo(FString::Printf(TEXT("seed %d: %s"), Seed * 6151, *Words)); continue; }
		const TArray<GloamWalkerRules::FCrossing> Again = GloamWalkerRules::Make(Info, Rooms, Free);
		Differ += Again[0].Feet != All[0].Feet || Again[1].Feet != All[1].Feet ? 1 : 0;
		Same += All[0].Feet == All[1].Feet ? 1 : 0;
		for (const GloamWalkerRules::FCrossing& One : All)
		{
			Cellars += One.Cellar != INDEX_NONE ? 1 : 0;
			Steps += One.Feet.Num();
			for (const FVector& Foot : One.Feet) { Floor += Info.IsOpen(Info.WorldToCell(Foot)) ? 1 : 0; }
		}
	}
	TestEqual(TEXT("Crossings that break a promise"), Broken, 0);
	TestEqual(TEXT("The same number gives the same steps"), Differ, 0);
	TestEqual(TEXT("It takes another way the second time"), Same, 0);
	TestTrue(TEXT("Most crossings open a cellar"), Cellars > Number);
	TestTrue(TEXT("A good part of the steps hits the floor"), Floor * 4 > Steps);
	TestEqual(TEXT("Without a floor there is no walker"), GloamWalkerRules::Make(FGloamFloorInfo(), TArray<FIntPoint>(), [](const FVector&) { return true; }).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFallShoalTest, "Gloamdelve.Fall.Shoal", GloamFallTestsLocal::Flags)
bool FGloamFallShoalTest::RunTest(const FString& Parameters)
{
	using namespace GloamFallTestsLocal;
	int32 Broken = 0;
	int32 Differ = 0;
	int32 Jumps = 0;
	int32 Nowhere = 0;
	constexpr int32 Number = 120;
	for (int32 Seed = 1; Seed <= Number; ++Seed)
	{
		const FGloamFloorInfo Info = InfoOf(GloamLayouts::Make(Seed * 3571, static_cast<EGloamFloorStyle>(Seed % 3), 8));
		const GloamShoalRules::FRun Run = GloamShoalRules::Make(Info);
		if (!Run.IsValid()) { ++Nowhere; continue; }
		const FString Words = GloamShoalRules::Check(Info, Run);
		if (!Words.IsEmpty()) { ++Broken; AddInfo(FString::Printf(TEXT("seed %d: %s"), Seed * 3571, *Words)); continue; }
		Differ += GloamShoalRules::Make(Info).Way != Run.Way ? 1 : 0;
		FVector Heading;
		FVector Before = GloamShoalRules::At(Run, 0.f, Heading);
		for (float Along = 25.f; Along < Run.Length; Along += 25.f)
		{
			const FVector Now = GloamShoalRules::At(Run, Along, Heading);
			Jumps += FVector::Dist2D(Before, Now) > 60.0 || !Heading.IsNormalized() || !Info.IsOpen(Info.WorldToCell(Now)) ? 1 : 0;
			Before = Now;
		}
	}
	TestEqual(TEXT("Ways that break a promise"), Broken, 0);
	TestEqual(TEXT("The same number gives the same way"), Differ, 0);
	TestEqual(TEXT("They run without a jump and on the floor"), Jumps, 0);
	TestTrue(TEXT("Nearly every floor has a way for them"), Nowhere * 20 <= Number);
	TestFalse(TEXT("Without a floor there is no shoal"), GloamShoalRules::Make(FGloamFloorInfo()).IsValid());
	return true;
}

#endif
