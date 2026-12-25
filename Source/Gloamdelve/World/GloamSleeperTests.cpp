// Tests of the rules and the plan of The Sleeper. They need no world and no content.
#include "World/GloamSleeper.h"

#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamRegions.h"
#include "Foes/GloamFoeTools.h"
#include "Misc/AutomationTest.h"

#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamSleeperTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };

	FGloamFloorInfo InfoOf(const FGloamLayout& Layout, EGloamBiome Biome = EGloamBiome::Maw)
	{
		FGloamFloorInfo Info;
		Info.Floor = Layout.Floor;
		Info.Seed = Layout.Seed;
		Info.Style = Layout.Style;
		Info.Biome = Biome;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		Info.Cells = Layout.Cells;
		Info.Start = Layout.Start;
		Info.Exit = Layout.Exit;
		return Info;
	}

	FGloamLayout LayoutOf(int32 Number) { return GloamLayouts::Make(Number * 7919 + 13, Styles[Number % UE_ARRAY_COUNT(Styles)], 36 + (Number % 4), EGloamBiome::Maw); }

	bool IsSame(const GloamSleeper::FPlan& A, const GloamSleeper::FPlan& B)
	{
		if (A.Cells != B.Cells || A.Rooms != B.Rooms || A.Springs != B.Springs || A.Pieces.Num() != B.Pieces.Num() || A.Slits.Num() != B.Slits.Num() || A.bAlongX != B.bAlongX || A.FirstWay != B.FirstWay) { return false; }
		for (int32 Index = 0; Index < A.Pieces.Num(); ++Index) { if (A.Pieces[Index].Kind != B.Pieces[Index].Kind || A.Pieces[Index].Cell != B.Pieces[Index].Cell || A.Pieces[Index].Yaw != B.Pieces[Index].Yaw) { return false; } }
		for (int32 Index = 0; Index < A.Slits.Num(); ++Index) { if (A.Slits[Index].Cells[0] != B.Slits[Index].Cells[0]) { return false; } }
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSleeperFairTest, "Gloamdelve.Sleeper.EveryDangerCanBeLeft", GloamSleeperTestsLocal::Flags)
bool FGloamSleeperFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamSleeper;
	TestTrue(TEXT("Every warning leaves half a second to look up"), AllFair());
	TestTrue(TEXT("One can walk against the slide"), TurnSpeed < GloamFair::WalkSpeed);
	TestEqual(TEXT("Nothing slides while it warns"), SlideAt(0.f), 0.f);
	TestEqual(TEXT("nor afterwards"), SlideAt(TurnSlide), 0.f);
	TestTrue(TEXT("In between it runs at full speed"), FMath::IsNearlyEqual(SlideAt(TurnSlide * 0.5f), 1.f));
	float Way = 0.f;
	for (int32 Step = 0; Step < 2500; ++Step) { Way += SlideAt(Step * TurnSlide / 2500.f) * TurnSpeed * TurnSlide / 2500.f; }
	TestTrue(TEXT("The way of a loose thing is the way of everybody else"), FMath::IsNearlyEqual(Way, SlideWay(), 5.f));
	TestTrue(TEXT("The hero falls over no slit from which he cannot step"), SlitHalf * 2.f < SlitLong);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSleeperNoiseTest, "Gloamdelve.Sleeper.ItHears", GloamSleeperTestsLocal::Flags)
bool FGloamSleeperNoiseTest::RunTest(const FString& Parameters)
{
	using namespace GloamSleeper;
	FNoise Ears;
	TestFalse(TEXT("A barrel does not wake it"), Ears.Hear(ENoise::Barrel, 1.f));
	TestEqual(TEXT("but counts fifteen"), Ears.Level, 15.f);
	Ears.Hear(ENoise::Elite, 1.f);
	TestEqual(TEXT("The fall of an elite counts ten"), Ears.Level, 25.f);
	Ears.Hear(ENoise::Burst, 1.f);
	Ears.Hear(ENoise::Burst, 1.f);
	TestEqual(TEXT("Many blows at once are one burst of five"), Ears.Level, 30.f);
	Ears.Tick(5.f);
	TestEqual(TEXT("It forgets two a second"), Ears.Level, 20.f);
	Ears.Tick(100.f);
	TestEqual(TEXT("down to nothing"), Ears.Level, 0.f);

	int32 Barrels = 1;
	while (!Ears.Hear(ENoise::Barrel, 1.f) && Barrels < 100) { ++Barrels; }
	TestEqual(TEXT("Seven barrels at once wake it"), Barrels, 7);
	Ears.Turned();
	TestFalse(TEXT("After a turn it hears nothing for a while"), Ears.Hear(ENoise::EyeStruck, 1.f));
	TestEqual(TEXT("and the bar is empty"), Ears.Level, 0.f);
	Ears.Tick(QuietAfter + 0.1f);
	TestFalse(TEXT("One blow on the eye is not enough"), Ears.Hear(ENoise::EyeStruck, 1.f));
	TestTrue(TEXT("two are"), Ears.Hear(ENoise::EyeStruck, 1.f));

	Ears = FNoise();
	Ears.Level = 60.f;
	Ears.Soothe(EyeSoothes);
	TestEqual(TEXT("Stroking takes noise away"), Ears.Level, 60.f - EyeSoothes);
	Ears.Hear(ENoise::Elite, 1.f);
	TestEqual(TEXT("and halves what comes next"), Ears.Level, 60.f - EyeSoothes + 5.f);
	Ears.Soothe(1000.f);
	TestEqual(TEXT("never below nothing"), Ears.Level, 0.f);

	for (const float Odd : { -5.f, 1.0e30f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity() })
	{
		FNoise Read;
		Read.Level = Read.Deaf = Read.Calm = Odd;
		Read.Repair();
		TestTrue(TEXT("Whatever was saved, it is a noise now"), Read.Level >= 0.f && Read.Level < NoiseFull && Read.Deaf >= 0.f && Read.Deaf <= QuietAfter && Read.Calm >= 0.f && Read.Calm <= SootheCalm);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSleeperPlanTest, "Gloamdelve.Sleeper.PlanKeepsItsPromises", GloamSleeperTestsLocal::Flags)
bool FGloamSleeperPlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamSleeper;
	constexpr int32 Floors = 120;
	int32 WithSlit = 0;
	int32 WithEye = 0;
	int32 WithCart = 0;
	int32 WithKnot = 0;
	int32 Arches = 0;
	int32 Springs = 0;
	int32 AllParts = 0;
	int32 Left = 0;
	int32 BusyEye = 0;
	int32 BusyCart = 0;
	TSet<int32> Orders;
	for (int32 Number = 1; Number <= Floors; ++Number)
	{
		const FGloamLayout Layout = GloamSleeperTestsLocal::LayoutOf(Number);
		const FGloamFloorInfo Info = GloamSleeperTestsLocal::InfoOf(Layout);
		const FPlan Plan = Make(Layout, Info);
		if (!Plan.IsOn()) { AddError(FString::Printf(TEXT("Floor %d has no plan"), Number)); continue; }
		const FString Broken = Check(Layout, Plan);
		if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("Floor %d: %s"), Number, *Broken)); }
		if (!GloamSleeperTestsLocal::IsSame(Plan, Make(Layout, Info))) { AddError(FString::Printf(TEXT("Floor %d is another one the second time"), Number)); }
		for (const FPiece& One : Plan.Pieces) { if (IsGreat(One.Kind) && !Layout.IsOpen(FrontOf(One))) { AddError(FString::Printf(TEXT("Floor %d: nobody can stand before a great thing"), Number)); } }

		// Every great thing at once: as in the game, one that cuts the floor in two is left out, and that has to stay rare.
		FGloamFlowGrid Grid;
		Grid.Load(Info);
		Grid.SetRoots(GloamLevels::Roots(Layout));
		for (const FPiece& One : Plan.Pieces)
		{
			if (!IsGreat(One.Kind)) { continue; }
			const FGloamFlowGrid::FMark Before = Grid.Save();
			Grid.BlockCell(One.Cell);
			if (!Grid.IsWhole(Info.Start)) { Grid.Restore(Before); ++Left; }
		}

		// As the game has it: something stands in the middle of every room.
		FOthers Others;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { Others.Rooms.Add(Room); }
		Others.Middles = Others.Rooms;
		const FPlan Busy = Make(Layout, Info, Others);
		const FString BusyBroken = Check(Layout, Busy);
		if (!BusyBroken.IsEmpty()) { AddError(FString::Printf(TEXT("Floor %d, all rooms busy: %s"), Number, *BusyBroken)); }
		BusyEye += Busy.Count(EPiece::Eye) > 0 ? 1 : 0;
		BusyCart += Busy.Count(EPiece::Cart) > 0 ? 1 : 0;

		int32 Order = 0;
		for (const EPart Part : Plan.Order) { Order = Order * 8 + static_cast<int32>(Part) + 1; }
		Orders.Add(Order);
		AllParts += Plan.Order.Num() == static_cast<int32>(EPart::Count) ? 1 : 0;
		WithSlit += Plan.Slits.Num() > 0 ? 1 : 0;
		WithEye += Plan.Count(EPiece::Eye) > 0 ? 1 : 0;
		WithCart += Plan.Count(EPiece::Cart) > 0 ? 1 : 0;
		WithKnot += Plan.Count(EPiece::Knot) > 0 ? 1 : 0;
		Arches += Plan.Count(EPiece::Arch);
		Springs += Plan.Springs.Num();
	}
	AddInfo(FString::Printf(TEXT("%d floors: %d orders of the parts, %d with all four, %d with a slit, %d with an eye, %d with a cart, %d with a knot, %.1f arches and %.1f springs on each"),
		Floors, Orders.Num(), AllParts, WithSlit, WithEye, WithCart, WithKnot, float(Arches) / Floors, float(Springs) / Floors));
	AddInfo(FString::Printf(TEXT("With something in the middle of every room: %d eyes, %d carts"), BusyEye, BusyCart));
	TestTrue(TEXT("Most have an eye, whatever stands in their rooms"), BusyEye * 10 >= Floors * 7);
	TestTrue(TEXT("Floors begin and end in different parts"), Orders.Num() >= 15);
	TestTrue(TEXT("Most have all four"), AllParts * 10 >= Floors * 8);
	TestTrue(TEXT("Most have a slit"), WithSlit * 10 >= Floors * 8);
	TestTrue(TEXT("Most have an eye"), WithEye * 10 >= Floors * 8);
	TestTrue(TEXT("Hardly ever something has to be left out because it would cut the floor in two"), Left * 4 <= Floors);
	TestTrue(TEXT("There are springs"), Springs >= Floors * 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSleeperElsewhereTest, "Gloamdelve.Sleeper.OnlyInTheSleeper", GloamSleeperTestsLocal::Flags)
bool FGloamSleeperElsewhereTest::RunTest(const FString& Parameters)
{
	using namespace GloamSleeper;
	const FGloamLayout Layout = GloamSleeperTestsLocal::LayoutOf(3);
	TestFalse(TEXT("Another region has none of it"), Make(Layout, GloamSleeperTestsLocal::InfoOf(Layout, EGloamBiome::Town)).IsOn());
	FGloamFloorInfo Hall = GloamSleeperTestsLocal::InfoOf(Layout);
	Hall.bBossFloor = true;
	TestFalse(TEXT("nor has the hall of a boss"), Make(Layout, Hall).IsOn());
	FGloamFloorInfo Way = GloamSleeperTestsLocal::InfoOf(Layout);
	Way.Below.Journey = EGloamJourney::Barge;
	TestFalse(TEXT("nor a journey"), Make(Layout, Way).IsOn());

	// Whoever has settled before is left alone.
	const FGloamFloorInfo Info = GloamSleeperTestsLocal::InfoOf(Layout);
	FOthers Others;
	Others.Cells.Add(Layout.Rooms[Layout.ExitRoom].Centre);
	for (int32 Room = 0; Room < Layout.Rooms.Num(); Room += 2) { Others.Rooms.Add(Room); }
	const FPlan Plan = Make(Layout, Info, Others);
	TArray<FIntPoint> Cells;
	for (const FPiece& One : Plan.Pieces) { Cells.Add(One.Cell); }
	for (const FSlit& One : Plan.Slits) { Cells.Add(One.Cells[0]); Cells.Add(One.Cells[1]); }
	Cells.Append(Plan.Springs);
	for (const int32 Room : Others.Rooms) { for (const FIntPoint& C : Layout.Rooms[Room].Cells) { if (Cells.Contains(C)) { AddError(TEXT("Something stands in a room that is taken")); } } }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSleeperWaysTest, "Gloamdelve.Sleeper.BackAndForth", GloamSleeperTestsLocal::Flags)
bool FGloamSleeperWaysTest::RunTest(const FString& Parameters)
{
	using namespace GloamSleeper;
	TSet<int32> Met;
	for (int32 Number = 1; Number <= 40; ++Number)
	{
		const FGloamLayout Layout = GloamSleeperTestsLocal::LayoutOf(Number);
		const FPlan Plan = Make(Layout, GloamSleeperTestsLocal::InfoOf(Layout));
		TestTrue(TEXT("What rolls one way rolls back the next time"), (Plan.WayOf(0) + Plan.WayOf(1)).IsNearlyZero() && Plan.WayOf(0).Equals(Plan.WayOf(2)));
		Met.Add((Plan.bAlongX ? 0 : 2) + (Plan.FirstWay > 0 ? 0 : 1));
		for (const FSlit& One : Plan.Slits)
		{
			const FIntPoint Off = One.Cells[1] - One.Cells[0];
			TestTrue(TEXT("A slit lies across the way things slide"), One.bAlongY == Plan.bAlongX && (Plan.bAlongX ? Off == FIntPoint(0, 1) : Off == FIntPoint(1, 0)));
		}
	}
	TestEqual(TEXT("All four ways come up"), Met.Num(), 4);
	for (int32 Index = 0; Index < static_cast<int32>(EPart::Count); ++Index)
	{
		const EPart Part = static_cast<EPart>(Index);
		TestTrue(TEXT("The wind of no part is too strong for shots and walkers"), BreathPush * WindShare(Part) <= 400.f && WindShare(Part) > 0.f);
		TestFalse(TEXT("Every part has a name"), PartTitle(Part).IsEmpty() || PartHint(Part).IsEmpty());
		for (const TCHAR* Piece : { TEXT("SM_Maw_Wall"), TEXT("SM_Maw_WallAlt"), TEXT("SM_Maw_WallLow"), TEXT("SM_Maw_Pillar"), TEXT("SM_Maw_Floor"), TEXT("SM_WallSlate") }) { TestTrue(TEXT("There are three versions of a wall at most"), WallKind(Part, Piece) >= 0 && WallKind(Part, Piece) <= 3); }
	}
	TestEqual(TEXT("Without a plan the builder does as always"), KindAt(TEXT("SM_WallSlate"), FVector::ZeroVector, 2), 2);
	return true;
}

#endif
