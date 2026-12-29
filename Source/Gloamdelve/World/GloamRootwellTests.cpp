// Tests of the Rootwell's rules, 5-B4. They need no world and no content.
#include "GloamRootwellRules.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRules.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamParts.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamRootwellTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };

	FGloamFloorInfo InfoOf(const FGloamLayout& Layout, int32 Seed)
	{
		FGloamFloorInfo Info;
		Info.Floor = Layout.Floor;
		Info.Seed = Seed;
		Info.Style = Layout.Style;
		Info.Biome = EGloamBiome::Rootwell;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		Info.Cells = Layout.Cells;
		Info.Start = Layout.Start;
		Info.Exit = Layout.Exit;
		return Info;
	}

	// A floor as the game makes it, without furniture: plan, passages, the other doors, and its root doors.
	struct FFloor
	{
		FGloamLayout Layout;
		FGloamFloorInfo Info;
		FGloamExtras Extras;
		FGloamFlowGrid Grid;
		TArray<FGloamDoorway> Doors;
		TArray<uint32> Order;
		int32 Dug = 0;

		FFloor(int32 Seed, EGloamFloorStyle Style, float Share = GloamRootwell::ShutShare)
		{
			Layout = GloamLayouts::Make(Seed, Style, 17, EGloamBiome::Rootwell);
			Dug = GloamRootwell::Dig(Layout, Seed);
			Info = InfoOf(Layout, Seed);
			FGloamExtraWish Wish;
			Wish.bWing = Seed % 2 == 0;
			Wish.bShortCut = Wish.bWing;
			Wish.bRest = Seed % 3 == 0;
			Extras = GloamWings::Make(Layout, Wish, Seed);
			Grid.Load(Info);
			for (const FGloamDoorPlan& Door : Extras.Doors) { if (Door.Use != EGloamDoorUse::Plain) { GloamRootwell::Gate(Grid, Door.At, true); } }
			Doors = GloamRootwell::Choose(Layout, &Extras, Grid, Seed);
			Order = GloamRootwell::Order(Doors, Grid, Seed, Share);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRootwellFairTest, "Gloamdelve.Rootwell.EveryWarningCanBeLeft", GloamRootwellTestsLocal::Flags)
bool FGloamRootwellFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamRootwell;
	TestTrue(TEXT("The loop"), LoopWarn >= GloamFair::Needs(GloamFair::OutOfCircle(LoopReach)));
	TestTrue(TEXT("It feels no further than it reaches"), LoopFeels < LoopReach);
	TestEqual(TEXT("It holds for as long as the plan says"), LoopHolds, 0.8f);
	TestTrue(TEXT("The tap root"), TapWarn >= GloamFair::Needs(GloamFair::OutOfCircle(TapReach)));
	TestTrue(TEXT("Fire"), GloamConditions::FireWarn >= GloamFair::Needs(GloamFair::OutOfCircle(GloamConditions::FireReach)));
	TestTrue(TEXT("Nobody is held where a tap root strikes"), Apart > LoopReach + TapReach + 2.f * GloamFair::HeroRadius);
	TestTrue(TEXT("A tap root waits longer than it stood there"), TapFirst > TapStands + TapLeaves && TapLast > TapFirst);
	// While it lies shut one can go over it, from one side of its mark to the other.
	TestTrue(TEXT("A tired loop can be walked over"), LoopRests * GloamFair::WalkSpeed > 2.f * GloamFair::OutOfCircle(LoopReach));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRootwellDoorsTest, "Gloamdelve.Rootwell.NoTurnCutsTheFloor", GloamRootwellTestsLocal::Flags)
bool FGloamRootwellDoorsTest::RunTest(const FString& Parameters)
{
	using namespace GloamRootwellTestsLocal;
	int32 Floors = 0;
	int32 WithDoors = 0;
	int32 Three = 0;
	int32 Turning = 0;
	int32 DoorSum = 0;
	for (int32 Number = 1; Number <= 60; ++Number)
	{
		const EGloamFloorStyle Style = Styles[Number % UE_ARRAY_COUNT(Styles)];
		const FFloor Floor(Number * 7919, Style, Number % 4 == 0 ? GloamRootwell::WarShare : GloamRootwell::ShutShare);
		const FString Name = FString::Printf(TEXT("Number %d: "), Number * 7919);
		++Floors;
		Three += Floor.Layout.Levels.Num() == GloamLevels::MostLevels ? 1 : 0;
		TestEqual(Name + TEXT("the plan is as good as before the digging"), GloamLayouts::Check(Floor.Layout), FString());
		TestEqual(Name + TEXT("the other doors keep their promises"), GloamWings::Check(Floor.Layout, Floor.Extras), FString());
		TestTrue(Name + TEXT("not too many doors"), Floor.Doors.Num() <= GloamRootwell::MostDoors);
		TestEqual(Name + TEXT("as many turns as planned"), Floor.Order.Num(), GloamRootwell::Turns);
		TestEqual(Name + TEXT("no turn cuts anything"), GloamRootwell::Check(Floor.Layout, &Floor.Extras, Floor.Doors, Floor.Order), FString());
		WithDoors += Floor.Doors.Num() > 0 ? 1 : 0;
		DoorSum += Floor.Doors.Num();
		if (Floor.Doors.Num() == 0) { continue; }
		bool bAlways = true;
		for (int32 Turn = 1; Turn < Floor.Order.Num(); ++Turn) { bAlways = bAlways && Floor.Order[Turn] != Floor.Order[Turn - 1]; }
		Turning += bAlways ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("%d floors: %d with three levels, %d with root doors, %.1f doors on a floor"), Floors, Three, WithDoors, static_cast<float>(DoorSum) / Floors));
	TestTrue(TEXT("Nearly every floor has three levels"), Three * 100 >= Floors * 90);
	TestTrue(TEXT("Nearly every floor has root doors"), WithDoors * 100 >= Floors * 90);
	TestEqual(TEXT("Each turn changes something"), Turning, WithDoors);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRootwellSameTest, "Gloamdelve.Rootwell.OneNumberIsOneFloor", GloamRootwellTestsLocal::Flags)
bool FGloamRootwellSameTest::RunTest(const FString& Parameters)
{
	using namespace GloamRootwellTestsLocal;
	TSet<uint32> Seen;
	for (int32 Number = 1; Number <= 8; ++Number)
	{
		const FFloor One(Number * 104729, Styles[Number % UE_ARRAY_COUNT(Styles)]);
		const FFloor Two(Number * 104729, Styles[Number % UE_ARRAY_COUNT(Styles)]);
		TestTrue(TEXT("The same passages"), One.Layout.Cells == Two.Layout.Cells && One.Dug == Two.Dug);
		TestTrue(TEXT("The same turns"), One.Order == Two.Order);
		TestTrue(TEXT("The same doors"), One.Doors.Num() == Two.Doors.Num());
		for (int32 Index = 0; Index < FMath::Min(One.Doors.Num(), Two.Doors.Num()); ++Index) { TestTrue(TEXT("in the same places"), One.Doors[Index].Inside == Two.Doors[Index].Inside && One.Doors[Index].Outside == Two.Doors[Index].Outside); }
		uint32 Hash = GetTypeHash(One.Doors.Num());
		for (const uint32 Bits : One.Order) { Hash = HashCombine(Hash, Bits); }
		Seen.Add(Hash);
	}
	TestTrue(TEXT("Other numbers have other turns"), Seen.Num() >= 6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRootwellCheckTest, "Gloamdelve.Rootwell.TheCheckSeesACut", GloamRootwellTestsLocal::Flags)
bool FGloamRootwellCheckTest::RunTest(const FString& Parameters)
{
	using namespace GloamRootwellTestsLocal;
	// Two rooms with one passage between them: its doors may never shut, neither by the planner nor unseen by the check.
	FGloamLayout Layout;
	Layout.Width = 11;
	Layout.Height = 5;
	Layout.Cells.Init(EGloamCell::Void, Layout.Width * Layout.Height);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		FGloamRoom& Room = Layout.Rooms.AddDefaulted_GetRef();
		for (int32 Y = 1; Y <= 3; ++Y) { for (int32 X = 1; X <= 3; ++X) { Room.Cells.Add(FIntPoint(X + Index * 6, Y)); } }
		Room.Centre = FIntPoint(2 + Index * 6, 2);
		for (const FIntPoint& C : Room.Cells) { Layout.Cells[C.Y * Layout.Width + C.X] = EGloamCell::Room; }
	}
	for (int32 X = 4; X <= 6; ++X) { Layout.Cells[2 * Layout.Width + X] = EGloamCell::Passage; }
	Layout.Start = FIntPoint(1, 1);
	Layout.Exit = FIntPoint(9, 3);
	Layout.StartRoom = 0;
	Layout.ExitRoom = 1;
	const TArray<FGloamDoorway> Mouths = GloamWings::Doorways(Layout);
	TestEqual(TEXT("Two mouths"), Mouths.Num(), 2);
	if (Mouths.Num() == 0) { return true; }
	FGloamFlowGrid Grid;
	Grid.Load(InfoOf(Layout, 1));
	TestFalse(TEXT("The only way may not shut"), GloamRootwell::MayShut(Grid, Mouths[0]));
	TestEqual(TEXT("So there is no door"), GloamRootwell::Choose(Layout, nullptr, Grid, 1).Num(), 0);
	TestFalse(TEXT("And the check would have seen it"), GloamRootwell::Check(Layout, nullptr, { Mouths[0] }, { 1u }).IsEmpty());
	TestTrue(TEXT("An open one harms nobody"), GloamRootwell::Check(Layout, nullptr, { Mouths[0] }, { 0u }).IsEmpty());
	// The look at it must leave nothing shut behind.
	Grid.FlowFrom(Layout.Start);
	TestTrue(TEXT("The grid is as it was"), Grid.StepsAt(Layout.Exit) != MAX_int32);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRootwellThingsTest, "Gloamdelve.Rootwell.BudsHazardsAndDraws", GloamRootwellTestsLocal::Flags)
bool FGloamRootwellThingsTest::RunTest(const FString& Parameters)
{
	using namespace GloamRootwell;
	using namespace GloamRootwellTestsLocal;
	int32 Least = MAX_int32;
	for (int32 Number = 1; Number <= 20; ++Number)
	{
		const int32 Seed = Number * 6007;
		int32 Taps = 0;
		for (int32 Index = 0; Index < 12; ++Index) { Taps += HazardAt(Seed, Index) == EHazard::Tap ? 1 : 0; }
		TestEqual(TEXT("One tap root for two loops"), Taps, 4);

		TSet<EDraw> Drawn;
		for (int32 Draw = 0; Draw < Draws; ++Draw) { Drawn.Add(DrawAt(Seed, Draw)); }
		TestEqual(TEXT("A well gives something else each time"), Drawn.Num(), Draws);
		TestTrue(TEXT("and no guests at the first try"), DrawAt(Seed, 0) != EDraw::Guests);
		TestTrue(TEXT("a bad number is no harm"), DrawAt(Seed, -3) == DrawAt(Seed, 0) && DrawAt(Seed, 99) < EDraw::Count);

		const FFloor Floor(Seed, Styles[Number % UE_ARRAY_COUNT(Styles)]);
		const TArray<FVector> Found = Buds(Floor.Layout, Floor.Info, Floor.Grid, Seed);
		Least = FMath::Min(Least, Found.Num());
		TestTrue(TEXT("Not too many buds"), Found.Num() <= MostBuds);
		for (int32 A = 0; A < Found.Num(); ++A)
		{
			TestTrue(TEXT("A bud stands on open ground"), Floor.Grid.IsFree(Found[A], 40.f));
			for (int32 B = A + 1; B < Found.Num(); ++B) { TestTrue(TEXT("and has no neighbor"), FVector::Dist2D(Found[A], Found[B]) > 600.0); }
		}
	}
	TestTrue(TEXT("Every floor in bud has some"), Least >= 5);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRootwellRegionTest, "Gloamdelve.Rootwell.ItIsAWholeRegion", GloamRootwellTestsLocal::Flags)
bool FGloamRootwellRegionTest::RunTest(const FString& Parameters)
{
	// Three states with their rules, and the numbers of the plan.
	const TArray<const GloamConditions::FRow*, TInlineAllocator<3>> States = GloamConditions::In(EGloamBiome::Rootwell);
	TestEqual(TEXT("Three states"), States.Num(), 3);
	for (const GloamConditions::ERule Rule : { GloamConditions::ERule::InBud, GloamConditions::ERule::Drought, GloamConditions::ERule::RootWar })
	{
		TestTrue(TEXT("Each rule has its row"), States.ContainsByPredicate([Rule](const GloamConditions::FRow* Row) { return Row->Rule == Rule; }));
	}
	TestEqual(TEXT("A bud gives three in a hundred"), GloamConditions::BudHeals, 0.03f);
	TestEqual(TEXT("The doors change every 90 seconds"), GloamConditions::DoorsEvery, 90.f);
	TestEqual(TEXT("In Root War every 45"), GloamConditions::DoorsAtWar, 45.f);
	TestEqual(TEXT("Five seconds of creaking"), GloamConditions::DoorsCreak, 5.f);

	int32 Kinds = 0;
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
		const FGloamFoeInfo& Foe = GloamRules::Foe(Kind);
		Kinds += !Foe.bBoss && (Foe.BiomeMask & (1ull << GloamIndex(EGloamBiome::Rootwell))) != 0 ? 1 : 0;
	}
	TestTrue(TEXT("Seven kinds of foes at least"), Kinds >= 7);

	TestTrue(TEXT("Its crafting part"), GloamParts::OfRegion(EGloamBiome::Rootwell) == EGloamPart::Heartroot && GloamParts::BiomeOf(EGloamPart::Heartroot) == EGloamBiome::Rootwell);
	TestTrue(TEXT("The region has its page"), GloamFieldBook::Find(GloamFieldBook::IdOf(EGloamBiome::Rootwell)) != nullptr);
	TestTrue(TEXT("and so has the tap root"), GloamFieldBook::Find(GloamFieldBook::Place::TapRoot) != nullptr);
	TestTrue(TEXT("Its rooms are known"), GloamLayouts::LivesIn(EGloamRoomSet::RootStair, EGloamBiome::Rootwell) && GloamLayouts::LivesIn(EGloamRoomSet::WellMouth, EGloamBiome::Rootwell)
		&& GloamLayouts::LivesIn(EGloamRoomSet::SapPress, EGloamBiome::Rootwell));

	// No doors where nobody could wait for them.
	FGloamFloorInfo Info;
	Info.Floor = 17;
	Info.Biome = EGloamBiome::Rootwell;
	TestTrue(TEXT("Doors on a floor of the Rootwell"), GloamRootwell::HasDoors(Info));
	Info.bBossFloor = true;
	TestFalse(TEXT("none in the hall of a boss"), GloamRootwell::HasDoors(Info));
	Info.bBossFloor = false;
	Info.Biome = EGloamBiome::Salt;
	TestFalse(TEXT("none elsewhere"), GloamRootwell::HasDoors(Info));
	return true;
}

#endif
