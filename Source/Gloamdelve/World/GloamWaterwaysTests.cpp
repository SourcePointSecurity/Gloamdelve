// Automation tests of the level under water and of the barge. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Waterways; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamFoeTools.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamReactions.h"
#include "World/GloamBargeRules.h"
#include "World/GloamLayout.h"
#include "World/GloamLevels.h"
#include "World/GloamSunkRules.h"

#include <limits>

namespace GloamWaterwaysTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	struct FOpenPart
	{
		explicit FOpenPart(GloamBelow::EPart InPart) : Part(InPart), bWas(GloamBelow::IsOpen(InPart)) { GloamBelow::Open(Part); }
		~FOpenPart() { if (!bWas) { GloamBelow::Shut(Part); } }
		GloamBelow::EPart Part;
		bool bWas;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSunkBreathTest, "Gloamdelve.Waterways.Breath", GloamWaterwaysTestsLocal::Flags)
bool FGloamSunkBreathTest::RunTest(const FString& Parameters)
{
	for (const float Slice : { 1.f / 120.f, 1.f / 30.f, 0.1f })
	{
		GloamSunk::FBreath Breath;
		Breath.Fill(GloamSunk::BreathSeconds);
		float Time = 0.f;
		while (Breath.Left > 0.f && Time < 100.f) { TestEqual(TEXT("nothing is lost while there is air"), Breath.Step(Slice, false), 0.f); Time += Slice; }
		TestTrue(TEXT("a breath lasts a minute"), FMath::IsNearlyEqual(Time, 60.f, 0.3f));
		float Lost = 0.f;
		for (Time = 0.f; Time < 10.f; Time += Slice) { Lost += Breath.Step(Slice, false); }
		TestTrue(TEXT("and then four of a hundred go each second, never faster"), Lost <= 0.421f && Lost >= 0.36f);
		Breath.Give(GloamSunk::BreathPerFoe);
		TestEqual(TEXT("a foe gives three seconds"), Breath.Left, 3.f);
		for (Time = 0.f; Time < GloamSunk::FillSeconds + 0.2f; Time += Slice) { Breath.Step(Slice, true); }
		TestEqual(TEXT("a bell fills him up"), Breath.Left, Breath.Most);
		Breath.Give(500.f);
		TestEqual(TEXT("and not beyond that"), Breath.Left, Breath.Most);
	}
	GloamSunk::FBreath Kept;
	Kept.Restore(std::numeric_limits<float>::quiet_NaN(), -7.f);
	TestTrue(TEXT("absurd numbers of a save do no harm"), FMath::IsFinite(Kept.Most) && Kept.Left == 0.f);
	Kept.Restore(60.f, 1.0e12f);
	TestEqual(TEXT("nor large ones"), Kept.Left, 60.f);
	TestEqual(TEXT("a picture that lasts for ever costs one beat"), GloamSunk::FBreath{ 60.f, 0.f, 0.f }.Step(30.f, false), GloamSunk::DrainShare * GloamSunk::DrainBeat);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSunkBellsTest, "Gloamdelve.Waterways.Bells", GloamWaterwaysTestsLocal::Flags)
bool FGloamSunkBellsTest::RunTest(const FString& Parameters)
{
	int32 Levels = 0;
	int32 Dry = 0;
	int32 Taken = 0;
	int32 Most = 0;
	int32 Sum = 0;
	int32 Changed = 0;
	const EGloamFloorStyle Styles[5] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };
	for (int32 Seed = 1; Seed <= 500; ++Seed)
	{
		const GloamLevels::FForce Force(Seed % 3 == 0 ? 3 : 2);
		const FGloamLayout Layout = GloamLayouts::OpenAll(GloamLayouts::Make(Seed * 7919, Styles[Seed % 5], 8 + Seed % 30), false);
		if (Layout.Levels.IsFlat()) { continue; }
		const auto IsTaken = [&Layout](const FIntPoint& C) { return C == Layout.Start || C == Layout.Exit || Layout.ChestCells.Contains(C); };
		for (int32 Level = 1; Level < Layout.Levels.Num(); ++Level)
		{
			++Levels;
			const TArray<FIntPoint> Bells = GloamSunk::Bells(Layout, Level, IsTaken, {});
			const int32 Far = GloamSunk::Furthest(Layout, Level, Bells, {});
			if (Far > GloamSunk::BellSteps) { ++Dry; }
			for (const FIntPoint& C : Bells) { Taken += IsTaken(C) ? 1 : 0; }
			Most = FMath::Max(Most, Bells.Num());
			Sum += Bells.Num();
			if (Seed % 20 == 0 && GloamSunk::Bells(Layout, Level, IsTaken, {}) != Bells) { ++Changed; }
			// A lock in the way: the far side needs air of its own.
			if (Seed % 10 == 0 && Layout.Rooms.Num() > 0)
			{
				TArray<GloamSunk::FEdge> Locked;
				for (const FIntPoint& C : Bells) { for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1) }) { if (Layout.IsOpen(C + Way)) { Locked.Add({ C, C + Way }); } } }
				if (GloamSunk::Furthest(Layout, Level, GloamSunk::Bells(Layout, Level, IsTaken, Locked), Locked) > GloamSunk::BellSteps) { ++Dry; }
			}
		}
	}
	TestTrue(TEXT("there were enough levels to look at"), Levels > 500);
	TestEqual(TEXT("an air bell within reach of every open cell"), Dry, 0);
	TestEqual(TEXT("the same floor has the same bells"), Changed, 0);
	TestTrue(TEXT("within 2500 cm on foot"), GloamSunk::BellSteps * GloamConst::CellSize <= GloamSunk::BellWithin);
	TestTrue(TEXT("hardly ever on a cell that belongs to somebody"), Taken * 50 <= Sum);
	AddInfo(FString::Printf(TEXT("%d levels, %.1f bells on each, %d at most, %d of them on a cell of somebody else"), Levels, static_cast<float>(Sum) / FMath::Max(1, Levels), Most, Taken));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSunkFactsTest, "Gloamdelve.Waterways.HowOften", GloamWaterwaysTestsLocal::Flags)
bool FGloamSunkFactsTest::RunTest(const FString& Parameters)
{
	const GloamWaterwaysTestsLocal::FOpenPart Sunk(GloamBelow::EPart::Sunk);
	const GloamWaterwaysTestsLocal::FOpenPart Barge(GloamBelow::EPart::Barge);
	int32 Under = 0;
	int32 Rides = 0;
	int32 Wrong = 0;
	for (int32 Seed = 1; Seed <= 8000; ++Seed)
	{
		GloamBelow::FAsk Ask;
		Ask.Floor = 13;
		Ask.Seed = Seed * 7919;
		Ask.Levels = 2 + Seed % 2;
		const FGloamBelowFacts Facts = GloamBelow::Of(Ask);
		Under += Facts.SunkLevel != INDEX_NONE ? 1 : 0;
		Rides += Facts.Journey == EGloamJourney::Barge ? 1 : 0;
		if (Facts.SunkLevel != INDEX_NONE && (Facts.SunkLevel < 1 || Facts.SunkLevel >= Ask.Levels || Facts.HasOwnPlan())) { ++Wrong; }
		Ask.Floor = 7;
		if (GloamBelow::Of(Ask).SunkLevel != INDEX_NONE || GloamBelow::Of(Ask).Journey == EGloamJourney::Barge) { ++Wrong; }
	}
	TestTrue(TEXT("one floor with levels in eight, less those that are a journey"), Under > 8000 * 0.09 && Under < 8000 * 0.14);
	TestTrue(TEXT("six rides on a hundred floors"), Rides > 8000 * 0.05 && Rides < 8000 * 0.07);
	TestEqual(TEXT("never the first level, never beside a journey, never too early"), Wrong, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSunkRulesTest, "Gloamdelve.Waterways.DryFloors", GloamWaterwaysTestsLocal::Flags)
bool FGloamSunkRulesTest::RunTest(const FString& Parameters)
{
	// Between two floors nothing is under water, whatever ran before: every share is exactly one.
	if (GloamSunk::IsOn()) { AddInfo(TEXT("A floor with water is loaded, so this was not looked at")); return true; }
	const FVector At(100.0, 200.0, 0.0);
	TestEqual(TEXT("shots"), GloamSunk::ShotShare(At), 1.f);
	TestEqual(TEXT("pushes"), GloamSunk::PushShare(At), 1.f);
	TestEqual(TEXT("falls"), GloamSunk::FallShare(At), 1.f);
	const GloamReactions::FRow& Row = GloamReactions::RowOf(EGloamReaction::Shock);
	TestEqual(TEXT("shocks"), GloamSunk::Shock(Row, At).BodyGap, Row.BodyGap);
	TestTrue(TEXT("under water a shock leaps further, as often as ever"), GloamSunk::ShockGap > Row.BodyGap && Row.MostJumps == 24);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBargePlanTest, "Gloamdelve.Waterways.BargeRides", GloamWaterwaysTestsLocal::Flags)
bool FGloamBargePlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamBargeRules;
	int32 Met[static_cast<int32>(EStretch::Count)] = {};
	int32 Rights = 0;
	for (int32 Seed = 1; Seed <= 2000; ++Seed)
	{
		const FPlan Plan = MakePlan(Seed * 7919);
		const FString Broken = CheckPlan(Plan);
		if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("ride %d: %s"), Seed, *Broken)); }
		const FPlan Again = MakePlan(Seed * 7919);
		for (int32 Index = 0; Index < Forks * 2; ++Index)
		{
			++Met[static_cast<int32>(Plan.Arms[Index])];
			if (Plan.Arms[Index] != Again.Arms[Index]) { AddError(TEXT("the same number gave another ride")); }
		}
		Rights += Plan.bRudderRight ? 1 : 0;

		// Two ways at each of three forks: eight rides, and no two of them the same.
		TSet<int32> Rides;
		for (uint8 Turns = 0; Turns < 8; ++Turns)
		{
			int32 Ride = 0;
			for (int32 Fork = 0; Fork < Forks; ++Fork) { Ride = Ride * static_cast<int32>(EStretch::Count) + static_cast<int32>(ArmOf(Plan, Fork, (Turns & (1u << Fork)) != 0)); }
			Rides.Add(Ride);
		}
		if (Rides.Num() != 8) { AddError(FString::Printf(TEXT("ride %d has only %d ways"), Seed, Rides.Num())); }
	}
	for (int32 Index = 0; Index < static_cast<int32>(EStretch::Count); ++Index)
	{
		const FRow& Row = RowOf(static_cast<EStretch>(Index));
		TestEqual(TEXT("a row stands in its place"), static_cast<int32>(Row.Kind), Index);
		TestEqual(TEXT("and is found by its name"), static_cast<int32>(FindStretch(Row.Id)), Index);
		TestTrue(TEXT("every stretch comes about as often as the others"), Met[Index] > 700 && Met[Index] < 1020);
		TestTrue(TEXT("a fight has foes, the others few"), IsFight(Row.Kind) ? Row.Share >= 0.10f && Row.Waves > 0 : Row.Share <= 0.10f);
		if (Row.Waves > 0) { TestTrue(TEXT("the last wave comes before the sign"), WaveAt(Row, Row.Waves - 1) <= ArmSeconds - SignLead); }
	}
	TestTrue(TEXT("the rudder stands either way"), Rights > 800 && Rights < 1200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBargeFairTest, "Gloamdelve.Waterways.BargeIsFair", GloamWaterwaysTestsLocal::Flags)
bool FGloamBargeFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamBargeRules;
	for (int32 Index = 1; Index < static_cast<int32>(EBlow::Count); ++Index)
	{
		const EBlow Kind = static_cast<EBlow>(Index);
		const FBlowRow& Row = BlowOf(Kind);
		TestTrue(FString::Printf(TEXT("blow %d can be left at a walk, half a second after it shows"), Index), Row.Warn >= GloamFair::Needs(WayOut(Kind)));
		TestTrue(FString::Printf(TEXT("blow %d takes a fifth of his health at most"), Index), Row.Harm > 0.f && Row.Harm <= 0.2f);
		if (Row.bAcross || Row.bCircle) { continue; }
		// Bands along the deck never lie over the whole of it, and never beyond it.
		for (float Aside = -HalfWide; Aside <= HalfWide; Aside += 50.f)
		{
			for (const float Roll : { 0.f, 0.5f, 1.f })
			{
				const float Lies = LaneOf(Kind, Aside, Roll);
				TestTrue(TEXT("a band stays on the deck"), Lies - Row.Half >= -HalfWide - 0.1f && Lies + Row.Half <= HalfWide + 0.1f);
			}
		}
		TestTrue(TEXT("and leaves room beside it"), HalfWide * 2.f - Row.Half * 2.f > 200.f);
	}
	const FBlowRow& Wall = BlowOf(EBlow::Wall);
	TestTrue(TEXT("two walls at once leave the middle"), HalfWide * 2.f - Wall.Half * 4.f > 400.f);
	for (int32 Index = 0; Index < static_cast<int32>(EStretch::Count); ++Index)
	{
		const FRow& Row = RowOf(static_cast<EStretch>(Index));
		if (Row.Blow != EBlow::None) { TestTrue(TEXT("one blow is over before the next one shows"), Row.BlowEvery > BlowOf(Row.Blow).Warn); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBargeDeckTest, "Gloamdelve.Waterways.BargeDeck", GloamWaterwaysTestsLocal::Flags)
bool FGloamBargeDeckTest::RunTest(const FString& Parameters)
{
	using namespace GloamBargeRules;
	for (const bool bAlongX : { true, false })
	{
		const FGloamLayout Layout = Deck(4711, 13, bAlongX);
		TestEqual(TEXT("a cell for each"), Layout.Cells.Num(), Layout.Width * Layout.Height);
		const TArray<int32> Steps = GloamLayouts::Distances(Layout, Layout.Start);
		int32 Open = 0;
		int32 Apart = 0;
		for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
		{
			const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
			if (!Layout.IsOpen(C)) { continue; }
			++Open;
			Apart += Steps[Index] == INDEX_NONE ? 1 : 0;
		}
		TestEqual(TEXT("four cells by nine"), Open, Long * Wide);
		TestEqual(TEXT("all of one piece"), Apart, 0);
		TestTrue(TEXT("start and hatch stand on it"), Layout.IsOpen(Layout.Start) && Layout.IsOpen(Layout.Exit) && Layout.Start != Layout.Exit);
		TestTrue(TEXT("each in its room"), Layout.Rooms[Layout.StartRoom].Cells.Contains(Layout.Start) && Layout.Rooms[Layout.ExitRoom].Cells.Contains(Layout.Exit));
		for (const FIntPoint& C : LooseCells(99, bAlongX)) { TestTrue(TEXT("crates stand on the deck, not on start or hatch"), Layout.IsOpen(C) && C != Layout.Start && C != Layout.Exit); }

		// The cells and the measures of the ride agree about where the bow is and what is right.
		FGloamFloorInfo Info;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		const FVector Bow = Info.CellToWorld(DeckCell(Long - 1, Wide - 1, bAlongX));
		TestTrue(TEXT("the corner at the bow, to the right"), FVector::Dist2D(Bow, DeckPoint(FVector::ZeroVector, HalfLong - 200.0, HalfWide - 200.0, bAlongX)) < 1.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBargeClockTest, "Gloamdelve.Waterways.BargeClock", GloamWaterwaysTestsLocal::Flags)
bool FGloamBargeClockTest::RunTest(const FString& Parameters)
{
	using namespace GloamBargeRules;
	TestTrue(TEXT("three to four minutes"), RideSeconds >= 180.f && RideSeconds + TollMost <= 240.f);
	const FPlan Plan = MakePlan(7919);
	for (uint8 Turns = 0; Turns < 8; ++Turns)
	{
		FClock Clock;
		int32 Taken = 0;
		float Signed = 0.f;
		for (int32 Frame = 0; Frame < 60 * 400 && !Clock.IsOver(); ++Frame)
		{
			Clock.bRight = Clock.Taken < Forks && (Turns & (1u << Clock.Taken)) != 0;
			Signed += Clock.IsSigned() ? 1.f / 60.f : 0.f;
			if (Clock.Step(1.f / 60.f, false))
			{
				TestTrue(TEXT("the rudder decides"), Clock.Now(Plan) == ArmOf(Plan, Taken, (Turns & (1u << Taken)) != 0));
				++Taken;
			}
		}
		TestEqual(TEXT("three forks"), Taken, Forks);
		TestEqual(TEXT("as they were taken"), static_cast<int32>(Clock.Turns), static_cast<int32>(Turns));
		TestTrue(TEXT("eight seconds of warning before each"), FMath::IsNearlyEqual(Signed, SignLead * Forks, 0.2f));
	}
	FClock Held;
	Held.Ride = ForkAt(0) + 10.f;
	Held.Repair();
	TestEqual(TEXT("the forks follow from the clock"), Held.Taken, 1);
	Held.Step(0.1f, true);
	TestEqual(TEXT("a chain holds the clock"), Held.Ride, ForkAt(0) + 10.f);
	FClock Absurd;
	Absurd.Ride = std::numeric_limits<float>::quiet_NaN();
	Absurd.Hold = 1.0e20f;
	Absurd.Turns = 255;
	Absurd.Repair();
	TestTrue(TEXT("a broken save begins the ride anew"), Absurd.Ride == 0.f && Absurd.Taken == 0 && Absurd.Turns == 0 && Absurd.Hold <= TollMost);
	return true;
}

#endif
