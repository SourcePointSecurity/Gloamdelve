// Automation tests for floors with levels and for galleries. They need no world and pass with -nullrhi.
// The long form of them is Ahead\Core\Levels (thousands of floors, and the links as actors in a small world of their own).
#include "GloamFlowGrid.h"
#include "GloamHeights.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamLevelsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };
	constexpr int32 SeedCount = 60;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLevelsLayoutTest, "Gloamdelve.World.Levels.Layout", GloamLevelsTestsLocal::Flags)
bool FGloamLevelsLayoutTest::RunTest(const FString& Parameters)
{
	using namespace GloamLevelsTestsLocal;
	for (const int32 Wanted : { 2, 3 })
	{
		const GloamLevels::FForce Force(Wanted);
		for (const EGloamFloorStyle Style : Styles)
		{
			for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
			{
				const FGloamLayout Layout = GloamLayouts::Make(Seed * 101, Style, 4 + Seed);
				const FString Name = FString::Printf(TEXT("%d levels, style %d, seed %d: "), Wanted, GloamIndex(Style), Seed * 101);
				if (Layout.Levels.Num() != Wanted) { AddError(Name + TEXT("another number of levels")); continue; }
				const FString Wrong = GloamLevels::Check(Layout);
				if (!Wrong.IsEmpty()) { AddError(Name + Wrong); }

				// The grid of the game knows the levels as separate pieces and calls the floor whole all the same.
				FGloamFloorInfo Info;
				Info.Floor = Layout.Floor;
				Info.Width = Layout.Width;
				Info.Height = Layout.Height;
				Info.Cells = Layout.Cells;
				Info.Start = Layout.Start;
				Info.Exit = Layout.Exit;
				FGloamFlowGrid Grid;
				Grid.Load(Info);
				Grid.SetRoots(GloamLevels::Roots(Layout));
				if (!Grid.IsWhole(Layout.Start)) { AddError(Name + TEXT("the grid is not whole")); }
				Grid.FlowFrom(Layout.Start);
				if (Grid.StepsAt(Layout.Exit) != MAX_int32) { AddError(Name + TEXT("the hatch can be reached without a link")); }
				if (GloamLevels::Distances(Layout, Layout.Start)[Info.ToIndex(Layout.Exit)] == INDEX_NONE) { AddError(Name + TEXT("the hatch cannot be reached at all")); }
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLevelsRulesTest, "Gloamdelve.World.Levels.Rules", GloamLevelsTestsLocal::Flags)
bool FGloamLevelsRulesTest::RunTest(const FString& Parameters)
{
	using namespace GloamLevelsTestsLocal;
	{
		const GloamLevels::FForce Force(1);
		TestTrue(TEXT("a flat floor has no levels"), GloamLayouts::Make(77, EGloamFloorStyle::Rings, 30).Levels.IsFlat());
	}
	TestTrue(TEXT("a large foe takes the stair"), GloamLevels::MayUse(EGloamLink::Stair, true, 60.f));
	TestFalse(TEXT("but no ladder"), GloamLevels::MayUse(EGloamLink::Ladder, true, 60.f));
	TestTrue(TEXT("a small one jumps down a hole"), GloamLevels::MayUse(EGloamLink::Hole, true, 40.f));
	TestFalse(TEXT("nobody jumps up one"), GloamLevels::MayUse(EGloamLink::Hole, false, 40.f));

	// Ten willing foes beside the hero: six come, one after the other, between 0.8 and 2 seconds later.
	TArray<GloamLevels::FFollower> Near;
	for (int32 Id = 0; Id < 10; ++Id)
	{
		GloamLevels::FFollower& One = Near.AddDefaulted_GetRef();
		One.Id = Id;
		One.Far = 100.f + 60.f * Id;
		One.Speed = 300.f;
		One.Radius = 40.f;
		One.bWilling = true;
	}
	const TArray<GloamLevels::FOrder> Orders = GloamLevels::PlanFollow(Near, EGloamLink::Stair, true);
	TestEqual(TEXT("no more than six follow"), Orders.Num(), GloamLevels::MostFollowers);
	for (const GloamLevels::FOrder& Order : Orders)
	{
		TestTrue(TEXT("soon"), Order.Delay >= GloamLevels::FollowSoon - 0.001f && Order.Delay <= GloamLevels::FollowLate + 0.001f);
	}

	float Left = 0.f;
	TestTrue(TEXT("the lift begins at the top"), GloamLevels::IsLiftAtTop(0.f, &Left));
	TestEqual(TEXT("and stays"), Left, GloamLevels::LiftEvery, 0.01f);
	TestFalse(TEXT("then it is below"), GloamLevels::IsLiftAtTop(GloamLevels::LiftEvery + 1.f));

	// A share of one rolls no dice, or every flat floor would be another one than before.
	FRandomStream One(5);
	FRandomStream Two(5);
	TestEqual(TEXT("once"), GloamLevels::TimesOf(1.f, One), 1);
	TestEqual(TEXT("without dice"), One.GetCurrentSeed(), Two.GetCurrentSeed());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHeightsTest, "Gloamdelve.World.Heights", GloamLevelsTestsLocal::Flags)
bool FGloamHeightsTest::RunTest(const FString& Parameters)
{
	using namespace GloamLevelsTestsLocal;
	const FGloamHeightPlan* Before = GloamHeights::Used();
	GloamHeights::Use(nullptr);
	TestEqual(TEXT("a flat floor is zero everywhere"), GloamHeights::FloorAt(FVector(1234.0, -800.0, 50.0)), 0.f);
	int32 Found = 0;
	const GloamLevels::FForce Force(1);
	for (int32 Seed = 1; Seed <= SeedCount; ++Seed)
	{
		const FGloamLayout Layout = GloamLayouts::Make(Seed * 101, EGloamFloorStyle::Galleries, 4 + Seed);
		const FGloamHeightPlan Plan = GloamHeights::Make(Layout);
		const FString Wrong = GloamHeights::Check(Layout, Plan);
		if (!Wrong.IsEmpty()) { AddError(FString::Printf(TEXT("seed %d: %s"), Seed * 101, *Wrong)); }
		Found += Plan.Galleries.Num();
	}
	TestTrue(TEXT("there are galleries"), Found > 0);
	GloamHeights::Use(Before);
	return true;
}

#endif
