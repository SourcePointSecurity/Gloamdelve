// Tests of the rules of Bellglass Town and The Sleeper. They need no world and no content.
#include "GloamFlowGrid.h"
#include "GloamLayout.h"
#include "GloamLayoutShapes4.h"
#include "GloamRegionRooms.h"
#include "GloamRegions.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "Foes/GloamFoeTools.h"
#include "GloamLayoutShapes5.h"
#include "GloamLevels.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamRegionsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };

	FGloamFloorInfo InfoOf(const FGloamLayout& Layout, EGloamBiome Biome)
	{
		FGloamFloorInfo Info;
		Info.Floor = Layout.Floor;
		Info.Biome = Biome;
		Info.Width = Layout.Width;
		Info.Height = Layout.Height;
		Info.Cells = Layout.Cells;
		Info.Start = Layout.Start;
		Info.Exit = Layout.Exit;
		return Info;
	}

	EGloamRegionWork WorkOf(EGloamRoomSet Set)
	{
		return static_cast<EGloamRegionWork>(static_cast<int32>(Set) - static_cast<int32>(EGloamRoomSet::Carousel));
	}

	// Somewhere within reach of the hand a hero can stand, and walk there from the start.
	bool Reaches(const FGloamFlowGrid& Grid, const FGloamFloorInfo& Info, const FGloamRegionWork& Work)
	{
		for (int32 Index = 0; Index < 48; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * (Index % 16) / 16.0;
			const FVector Stand = Work.HandleAt + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * (Work.HandleReach * (0.1 + 0.4 * (Index / 16)));
			if (!Grid.IsFree(Stand, 34.f)) { continue; }
			for (const FVector& Way : { FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0), FVector(-1.0, 0.0, 0.0), FVector(0.0, -1.0, 0.0) })
			{
				for (double Far = 0.0; Far <= 440.0; Far += 40.0)
				{
					if (!Grid.IsFree(Stand + Way * Far, 34.f)) { break; }
					if (Grid.StepsAt(Info.WorldToCell(Stand + Way * Far)) != MAX_int32) { return true; }
				}
			}
		}
		return false;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsFairTest, "Gloamdelve.Regions.EveryWarningCanBeLeft", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamRegions;
	TestTrue(TEXT("All of them"), AllFair());
	TestTrue(TEXT("The tram"), TramWarn >= GloamFair::Needs(GloamFair::OutOfLine(TramHalf)));
	TestTrue(TEXT("The leak"), LeakWarn >= GloamFair::Needs(GloamFair::OutOfCircle(LeakReach)));
	TestTrue(TEXT("The gulp, against its pull"), GulpWarn >= GloamFair::FairReaction + GloamFair::OutOfCircle(GulpReach) / (GloamFair::WalkSpeed - GulpPull));
	TestTrue(TEXT("What a gulp spits"), SpitWarn >= GloamFair::Needs(GloamFair::OutOfCircle(SpitReach)));
	// Two trams on one line never overlap in time, whatever the length.
	TestTrue(TEXT("A tram has gone before the next one is announced"), TramFirst - TramWarn > (RailMost * GloamConst::CellSize) / TramSpeed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsRailTest, "Gloamdelve.Regions.RailsKeepTheirPromises", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsRailTest::RunTest(const FString& Parameters)
{
	using namespace GloamRegionsTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	const GloamShapes5::FForce OldOnly(EGloamShape5::None);     // the shapes of round five have tests of their own
	int32 Floors = 0;
	int32 WithRail = 0;
	for (const EGloamFloorStyle Style : Styles)
	{
		for (int32 Seed = 1; Seed <= 60; ++Seed)
		{
			const FGloamLayout Layout = GloamLayouts::Make(Seed * 313, Style, 36 + Seed % 30, EGloamBiome::Town);
			const TArray<FGloamRail> Rails = GloamRegions::Rails(Layout);
			const TArray<FGloamRail> Again = GloamRegions::Rails(Layout);
			++Floors;
			WithRail += Rails.Num() > 0 ? 1 : 0;
			FString Broken;
			if (Rails.Num() != Again.Num()) { Broken = TEXT("the same floor has other rails the second time"); }
			for (int32 Row = 0; Row < Rails.Num() && Broken.IsEmpty(); ++Row)
			{
				const FGloamRail& Rail = Rails[Row];
				if (Rail.First != Again[Row].First || Rail.Last != Again[Row].Last) { Broken = TEXT("a rail moved"); }
				if (Rail.First.X != Rail.Last.X && Rail.First.Y != Rail.Last.Y) { Broken = TEXT("a rail is not straight"); }
				if (Rail.Num() < GloamRegions::RailLeast || Rail.Num() > GloamRegions::RailMost) { Broken = TEXT("a rail has the wrong length"); }
				for (int32 Index = 0; Index < Rail.Num(); ++Index)
				{
					const FIntPoint C = Rail.First + Rail.Step() * Index;
					if (!Layout.IsOpen(C)) { Broken = TEXT("a rail runs into the rock"); }
					if (!Rail.Holds(C)) { Broken = TEXT("a rail does not know its own cells"); }
					if (C == Layout.Exit || C == Layout.EventCell || Layout.ChestCells.Contains(C) || Layout.HazardCells.Contains(C)) { Broken = TEXT("a rail runs over something"); }
					if (FMath::Max(FMath::Abs(C.X - Layout.Start.X), FMath::Abs(C.Y - Layout.Start.Y)) <= 2) { Broken = TEXT("a rail runs over the arrival plate"); }
				}
			}
			if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("Style %d seed %d: %s"), GloamIndex(Style), Seed * 313, *Broken)); }
		}
	}
	AddInfo(FString::Printf(TEXT("%d of %d floors have a tram"), WithRail, Floors));
	TestTrue(TEXT("Most floors of the town have a tram"), WithRail * 10 >= Floors * 6);
	TestEqual(TEXT("None in an arena"), GloamRegions::Rails(GloamLayouts::Make(77, EGloamFloorStyle::Arena, 40, EGloamBiome::Town, EGloamFoeKind::MayorOfTin)).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsHazardTest, "Gloamdelve.Regions.HazardsAndTheirNumbers", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsHazardTest::RunTest(const FString& Parameters)
{
	using namespace GloamRegions;
	for (int32 Seed = 1; Seed <= 50; ++Seed)
	{
		TestTrue(TEXT("Leaks in the town"), HazardAt(EGloamBiome::Town, Seed, Seed % 5) == EGloamRegionHazard::Leak);
		TestTrue(TEXT("Turn about in the Sleeper"), HazardAt(EGloamBiome::Maw, Seed, 0) != HazardAt(EGloamBiome::Maw, Seed, 1));
		TestTrue(TEXT("The same again"), HazardAt(EGloamBiome::Maw, Seed, 3) == HazardAt(EGloamBiome::Maw, Seed, 3));
	}
	float Largest = 0.f;
	for (float Clock = 0.f; Clock < SourGrows + SourStays + SourShrinks; Clock += 0.05f) { Largest = FMath::Max(Largest, SourSize(Clock)); }
	TestTrue(TEXT("The sour spring grows to its full size and no further"), FMath::IsNearlyEqual(Largest, SourMost, 1.f));
	TestTrue(TEXT("and goes again"), SourSize(SourGrows + SourStays + SourShrinks + 0.1f) <= 0.f);
	for (int32 Floor = 1; Floor <= 200; Floor += 13)
	{
		TestTrue(TEXT("Soft armor never helps"), SourFactor(400.f, Floor) >= 1.f);
		TestTrue(TEXT("and never doubles a blow"), SourFactor(4000.f, Floor) <= 1.f / (1.f - SourSoft) + 0.001f);
		TestTrue(TEXT("Without armor nothing changes"), FMath::IsNearlyEqual(SourFactor(0.f, Floor), 1.f, 0.001f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsBreathTest, "Gloamdelve.Regions.TheSleeperBreathes", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsBreathTest::RunTest(const FString& Parameters)
{
	using namespace GloamRegions;
	float In = 0.f;
	float Back = 0.f;
	float Still = 0.f;
	// Two of them, as they come: one in and one out.
	for (int32 Step = 0; Step < FMath::RoundToInt32(BreathEvery * 200.f); ++Step)
	{
		const bool bOut = Step >= FMath::RoundToInt32(BreathEvery * 100.f);
		const float Now = Breath(Step * 0.01f - (bOut ? BreathEvery : 0.f), bOut);
		if (FMath::Abs(Now) > 1.001f) { AddError(TEXT("A breath is stronger than one")); break; }
		In += Now > 0.f ? 0.01f : 0.f;
		Back += Now < 0.f ? 0.01f : 0.f;
		Still += Now == 0.f ? 0.01f : 0.f;
	}
	TestTrue(TEXT("As long in as out"), FMath::Abs(In - Back) < 0.2f);
	TestTrue(TEXT("A wind lasts three seconds"), FMath::IsNearlyEqual(In, BreathLasts, 0.1f));
	TestTrue(TEXT("Mostly it lies still"), Still > BreathEvery * 2.f * 0.6f);
	const FVector Way(1.0, 0.0, 0.0);
	TestTrue(TEXT("With the breath one is quicker"), FMath::IsNearlyEqual(BreathPace(1.f, Way * 400.0, Way), 1.f + BreathShare, 0.005f));
	TestTrue(TEXT("against it slower"), FMath::IsNearlyEqual(BreathPace(1.f, Way * -400.0, Way), 1.f - BreathShare, 0.005f));
	TestTrue(TEXT("across it nothing changes"), FMath::IsNearlyEqual(BreathPace(1.f, FVector(0.0, 400.0, 0.0), Way), 1.f, 0.005f));
	TestTrue(TEXT("and whoever stands is not moved"), FMath::IsNearlyEqual(BreathPace(1.f, FVector::ZeroVector, Way), 1.f, 0.005f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsOrderTest, "Gloamdelve.Regions.OldHeroesKeepTheirWay", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsOrderTest::RunTest(const FString& Parameters)
{
	for (int32 Seed = 0; Seed <= 200; ++Seed)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed * 91;
		TSet<EGloamBiome> Early;
		bool bTown = false;
		bool bMaw = false;
		for (int32 Floor = 1; Floor <= 80; ++Floor)
		{
			const EGloamBiome Here = GloamRegions::BiomeNow(Hero, Floor);
			if (Here != GloamRules::BiomeFor(Floor, Hero.HeroSeed)) { AddError(FString::Printf(TEXT("Seed %d floor %d: without a road the plain order holds"), Hero.HeroSeed, Floor)); }
			if (Floor < GloamRegions::From)
			{
				Early.Add(Here);
				if (GloamRegions::IsNew(Here)) { AddError(FString::Printf(TEXT("Seed %d: a new region on floor %d"), Hero.HeroSeed, Floor)); }
			}
			bTown |= Here == EGloamBiome::Town;
			bMaw |= Here == EGloamBiome::Maw;
		}
		if (Early.Num() != 7) { AddError(FString::Printf(TEXT("Seed %d meets %d regions on the first 35 floors"), Hero.HeroSeed, Early.Num())); }
		if (!bTown || !bMaw) { AddError(FString::Printf(TEXT("Seed %d does not meet both new regions down to floor 80"), Hero.HeroSeed)); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsShapeTest, "Gloamdelve.Regions.ShapesHaveNames", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsShapeTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("The old shapes keep their line"), GloamRegions::ShapeLine(EGloamShape4::None).IsEmpty());
	TestFalse(TEXT("The Long Cut has one"), GloamRegions::ShapeLine(EGloamShape4::LongCut).IsEmpty());
	TestFalse(TEXT("The Quarter has one"), GloamRegions::ShapeLine(EGloamShape4::Quarter).IsEmpty());
	int32 Town[static_cast<int32>(EGloamShape4::Count)] = {};
	int32 Maw[static_cast<int32>(EGloamShape4::Count)] = {};
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		const EGloamFloorStyle Style = GloamRegionsTestsLocal::Styles[Seed % 5];
		++Town[static_cast<int32>(GloamShapes4::ShapeFor(Seed * 37, Style, EGloamBiome::Town))];
		++Maw[static_cast<int32>(GloamShapes4::ShapeFor(Seed * 37, Style, EGloamBiome::Maw))];
	}
	const int32 Cut = static_cast<int32>(EGloamShape4::LongCut);
	const int32 Quarter = static_cast<int32>(EGloamShape4::Quarter);
	// With the switch at 0 there are none at all, and nothing to compare.
	if (Town[Quarter] + Town[Cut] + Maw[Quarter] + Maw[Cut] == 0) { AddInfo(TEXT("Gloam.Trial.Shapes is off")); return true; }
	TestTrue(TEXT("The town likes the Quarter"), Town[Quarter] > Town[Cut]);
	TestTrue(TEXT("The Sleeper likes the Long Cut"), Maw[Cut] > Maw[Quarter]);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRegionsRoomTest, "Gloamdelve.Regions.EveryRoomHasSomethingToUse", GloamRegionsTestsLocal::Flags)
bool FGloamRegionsRoomTest::RunTest(const FString& Parameters)
{
	using namespace GloamRegionsTestsLocal;
	const GloamLevels::FForce Flat(1);                          // what these ask is asked on foot; floors with levels have tests of their own
	for (int32 Index = static_cast<int32>(EGloamRoomSet::Carousel); Index <= static_cast<int32>(EGloamRoomSet::DreamPool); ++Index)
	{
		const EGloamRoomSet Set = static_cast<EGloamRoomSet>(Index);
		const FString Name = GloamLayouts::SetName(Set);
		const EGloamBiome Home = GloamLayouts::LivesIn(Set, EGloamBiome::Town) ? EGloamBiome::Town : EGloamBiome::Maw;
		TestTrue(FString::Printf(TEXT("%s is ours"), *Name), GloamRegionRooms::Owns(Set));
		TestFalse(FString::Printf(TEXT("%s stays in its region"), *Name), GloamLayouts::LivesIn(Set, EGloamBiome::DrownedHalls));
		int32 Held = 0;
		int32 Whole = 0;
		for (int32 Seed = 1; Seed <= 60 && Held < 12; ++Seed)
		{
			FGloamLayout Layout = GloamLayouts::Make(Seed * 443, Styles[Seed % 5], 36 + Seed % 20, Home);
			for (FGloamRoom& Room : Layout.Rooms) { if (Room.Set >= EGloamRoomSet::Whale) { Room.Set = EGloamRoomSet::None; } }
			const int32 Where = GloamLayouts::ForceSet(Layout, Set);
			if (Where == INDEX_NONE) { continue; }
			++Held;
			const FGloamFloorInfo Info = InfoOf(Layout, Home);
			FGloamFlowGrid Grid;
			Grid.Load(Info);
			TSet<FIntPoint> Taken;
			TSet<FIntPoint> KeepOpen;
			for (const FIntPoint& C : { Layout.Start, Layout.Exit, Layout.EventCell, Layout.ShrineCell }) { Taken.Add(C); }
			Taken.Append(Layout.LampCells);
			Taken.Append(Layout.ChestCells);
			for (const FGloamNook& Nook : Layout.Secrets) { Taken.Add(Nook.Door); }
			for (const FIntPoint& C : Layout.HazardCells)
			{
				Taken.Add(C);
				for (int32 Way = 0; Way < 9; ++Way) { KeepOpen.Add(C + FIntPoint(Way % 3 - 1, Way / 3 - 1)); }
			}
			FRandomStream Dice(Seed);
			FGloamSetPlan Plan;
			GloamSetPieces::FScene Scene{ Layout, Info, Home, Dice, Grid, Taken, KeepOpen };
			for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { if (GloamRegionRooms::Owns(Layout.Rooms[Room].Set)) { GloamSetPieces::Dress(Scene, Room, Plan); } }
			Grid.FlowFrom(Layout.Start);
			FString Broken;
			if (!Grid.IsWhole(Layout.Start)) { Broken = TEXT("the floor is cut in two"); }
			if (Set == EGloamRoomSet::PostTubes && Plan.Region.Num() % 2 != 0) { Broken = TEXT("a tube without a second end"); }
			for (const FGloamRegionWork& Work : Plan.Region)
			{
				if (Work.Kind != WorkOf(Set)) { Broken = TEXT("something else stands there"); }
				if (!Info.IsOpen(Info.WorldToCell(Work.At))) { Broken = TEXT("it stands in rock"); }
				if (Work.HandleReach > 0.f && !Reaches(Grid, Info, Work)) { Broken = TEXT("it is out of reach"); }
			}
			Whole += Plan.Region.Num() > 0 ? 1 : 0;
			if (!Broken.IsEmpty()) { AddError(FString::Printf(TEXT("%s, seed %d: %s"), *Name, Seed * 443, *Broken)); }
		}
		AddInfo(FString::Printf(TEXT("%s: %d rooms, %d with their thing"), *Name, Held, Whole));
		TestTrue(FString::Printf(TEXT("%s finds rooms"), *Name), Held > 0);
		TestTrue(FString::Printf(TEXT("%s has its thing in most of them"), *Name), Whole * 10 >= Held * 7);
	}
	return true;
}

#endif
