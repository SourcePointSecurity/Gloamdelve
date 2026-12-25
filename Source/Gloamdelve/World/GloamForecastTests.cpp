#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDice.h"
#include "World/GloamForecast.h"
#include "World/GloamLayout.h"
#include "World/GloamRoadPick.h"
#include "World/GloamWalks.h"

namespace GloamForecastTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave MakeHero(int32 Seed, int32 Stretch)
	{
		FGloamHeroSave Hero;
		Hero.HeroSeed = Seed;
		Hero.CurrentFloor = GloamChart::LastFloorOf(Stretch) - GloamChart::Floors + 1;
		GloamChart::Roll(Hero, Stretch, 3);
		return Hero;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamForecastTruthTest, "Gloamdelve.Forecast.WhatIsSaidIsWhatStands", GloamForecastTestsLocal::Flags)
bool FGloamForecastTruthTest::RunTest(const FString& Parameters)
{
	int32 Wrong = 0;
	int32 Made = 0;
	int32 Special = 0;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		GloamForecast::FAsk Ask;
		Ask.Floor = 1 + Seed % 60;
		Ask.Biome = static_cast<EGloamBiome>(Seed % GloamCount<EGloamBiome>());
		Ask.Road = static_cast<EGloamRoad>(Seed % GloamCount<EGloamRoad>());
		const int32 Number = GloamSeen::Candidate(Seed, 0);
		const EGloamFloorStyle Style = GloamForecast::StyleOf(Number, Ask.Floor);
		const FGloamLayout Layout = GloamLayouts::Make(Number, Style, Ask.Floor, Ask.Biome, EGloamFoeKind::OldMeridian, GloamForecast::AsideOf(Number, Ask.Biome));
		FGloamFloorInfo Info;
		Info.Seed = Number;
		Info.Floor = Ask.Floor;
		Info.Biome = Ask.Biome;
		Info.Event = GloamForecast::EventOf(Number, Ask, &Layout);
		GloamSeen::FFacts Said;
		GloamSeen::FFacts Stands;
		GloamForecast::Read(Number, Ask, Said);
		GloamForecast::ReadMade(Info, Layout, Ask, GloamForecast::BountyOf(Number, Ask), Stands);
		bool bRight = true;
		for (const GloamSeen::FFact& Fact : Stands) { bRight &= Fact.List == GloamForecast::Room || Said.Contains(Fact); Special += Fact.List == GloamForecast::Room ? 1 : 0; }
		Wrong += bRight ? 0 : 1;
		++Made;
	}
	AddInfo(FString::Printf(TEXT("%d floors built, %d hold something that was not said. %.2f special rooms on a floor"), Made, Wrong, static_cast<float>(Special) / Made));
	TestTrue(TEXT("Forecasts hold, but for an event now and then that finds no place"), Wrong * 100 <= Made);
	TestTrue(TEXT("Floors still have special rooms"), Special > Made * 2);

	// Hands of one deck.
	for (int32 Biome = 0; Biome < GloamCount<EGloamBiome>(); ++Biome)
	{
		uint64 Ever = 0;
		uint64 All = 0;
		bool bApart = true;
		for (int32 Set = GloamIndex(EGloamRoomSet::Whale); Set < GloamCount<EGloamRoomSet>(); ++Set) { All |= GloamLayouts::LivesIn(static_cast<EGloamRoomSet>(Set), static_cast<EGloamBiome>(Biome)) ? 1ull << Set : 0ull; }
		for (uint32 Deck = 1; Deck < 200; ++Deck)
		{
			uint64 Before = 0;
			for (int32 Hand = 1; Hand <= 5; ++Hand)
			{
				const uint64 Mine = All & ~GloamForecast::AsideOf(GloamDice::FloorNumber(Deck, Hand), static_cast<EGloamBiome>(Biome));
				bApart &= Mine != 0 && (Mine & Before) == 0;
				Before = Mine;
				Ever |= Mine;
			}
		}
		TestTrue(FString::Printf(TEXT("Region %d: no piece on two floors running of one road"), Biome), bApart);
		TestTrue(FString::Printf(TEXT("Region %d: every piece comes"), Biome), Ever == All);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRoadPickTest, "Gloamdelve.Forecast.RoadsThatRemember", GloamForecastTestsLocal::Flags)
bool FGloamRoadPickTest::RunTest(const FString& Parameters)
{
	using namespace GloamForecastTestsLocal;
	FGloamHeroSave Hero = MakeHero(4242, 3);
	TestTrue(TEXT("Roads that lie open are planned"), GloamRoadPick::Prepare(Hero));
	TestEqual(TEXT("One plan for each"), Hero.RoadPlans.Num(), Hero.Chart.Offers.Num());
	const TArray<FGloamRoadPlan> First = Hero.RoadPlans;
	TestFalse(TEXT("Once is enough"), GloamRoadPick::Prepare(Hero));
	FGloamHeroSave Again = MakeHero(4242, 3);
	GloamRoadPick::Prepare(Again);
	bool bSame = true;
	bool bFollows = true;
	for (int32 Index = 0; Index < First.Num(); ++Index)
	{
		bSame &= Again.RoadPlans[Index].Number == First[Index].Number && Again.RoadPlans[Index].Floors == First[Index].Floors;
		for (int32 Step = 1; Step <= GloamChart::Floors; ++Step)
		{
			bFollows &= First[Index].Floors[Step - 1] == GloamRoadPick::FloorOf(First[Index].Number, 3, static_cast<EGloamRoad>(First[Index].Road), Step);
		}
		bFollows &= First[Index].Number >= 1 && First[Index].Number <= GloamRoadPick::Numbers;
	}
	TestTrue(TEXT("Loading again lays out the same roads"), bSame);
	TestTrue(TEXT("All floors follow from the number of the road"), bFollows);

	// Down the road, once and a second time.
	const EGloamRoad Road = Hero.Chart.Offers[1];
	GloamChart::Take(Hero, Road);
	const int32 Floor = Hero.CurrentFloor;
	const GloamForecast::FAsk Ask = GloamForecast::Of(Hero, Floor, Road);
	const FGloamRoadPlan* Plan = GloamRoadPick::PlanOf(Hero, 3, Road);
	const int32 Said = Plan ? Plan->Floors[0] : 0;
	++Hero.FloorVisits;
	TestEqual(TEXT("The first floor is the one that was planned"), GloamRoadPick::TakeFloor(Hero, Ask), Said);
	++Hero.FloorVisits;
	TestTrue(TEXT("Whoever comes back finds another one"), GloamRoadPick::TakeFloor(Hero, Ask) != Said);

	// At a crossing the other roads are looked at again, the one under the feet stays.
	Hero.CurrentFloor = Floor + 1;
	const int32 Mine = GloamRoadPick::PlanOf(Hero, 3, Road)->Number;
	const int32 Other = GloamRoadPick::PlanOf(Hero, 3, Hero.Chart.Offers[0])->Number;
	TestTrue(TEXT("Something is planned at a crossing"), GloamRoadPick::Prepare(Hero, true));
	TestEqual(TEXT("The road under the feet stays"), GloamRoadPick::PlanOf(Hero, 3, Road)->Number, Mine);
	TestTrue(TEXT("The others are new"), GloamRoadPick::PlanOf(Hero, 3, Hero.Chart.Offers[0])->Number != Other);

	// An old hero in the middle of a stretch, and a broken save.
	FGloamHeroSave Old = MakeHero(7, 2);
	GloamChart::Take(Old, Old.Chart.Offers[0]);
	TestFalse(TEXT("Nothing is planned behind the back of an old hero"), GloamRoadPick::Prepare(Old));
	TestTrue(TEXT("The hero goes down all the same"), GloamRoadPick::TakeFloor(Old, GloamForecast::Of(Old, 7, Old.Chart.Road)) != 0);
	Hero.RoadPlans[0].Floors.Reset();
	GloamRoadPick::Repair(Hero);
	TestEqual(TEXT("A plan without floors is thrown away"), Hero.RoadPlans.Num(), First.Num() - 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVarietyWalksTest, "Gloamdelve.Variety.WalksDiffer", GloamForecastTestsLocal::Flags)
bool FGloamVarietyWalksTest::RunTest(const FString& Parameters)
{
	// The goals of ROUND_5, "Counting variety", and of 8-A6 and 9-E4, for the lists that exist today.
	const auto Of = [](const TArray<GloamVariety::FAgain>& All, FName List)
	{
		const GloamVariety::FAgain* Found = All.FindByPredicate([List](const GloamVariety::FAgain& One) { return One.List == List; });
		return Found ? *Found : GloamVariety::FAgain();
	};
	GloamWalks::FSetup Setup;
	Setup.Heroes = 60;
	const TArray<GloamVariety::FWalk> Bare = GloamWalks::Walk(GloamWalks::EHow::Plain, Setup);
	for (const GloamWalks::EHow How : { GloamWalks::EHow::Book, GloamWalks::EHow::Roads })
	{
		const TArray<GloamVariety::FWalk> Walks = GloamWalks::Walk(How, Setup);
		const TArray<GloamVariety::FAgain> Again = GloamVariety::Again(Walks);
		const FString Who = How == GloamWalks::EHow::Book ? TEXT("Book: ") : TEXT("Roads: ");
		TestEqual(Who + TEXT("no face twice for one hero"), GloamVariety::SameFace(Walks, GloamWalks::Face()), 0);
		TestEqual(Who + TEXT("no two heroes begin alike"), GloamVariety::SameStart(Walks, GloamWalks::Face(), 5), 0);
		TestEqual(Who + TEXT("no plan twice"), GloamVariety::SamePlans(Walks), 0);
		TestEqual(Who + TEXT("never the shape of the floor before"), Of(Again, GloamForecast::Shape).Last, 0);
		TestTrue(Who + TEXT("seldom one of the last two"), Of(Again, GloamForecast::Shape).ShareTwo() < 0.02f);
		TestTrue(Who + TEXT("events not among the last four"), Of(Again, GloamForecast::Event).ShareFour() < 0.02f);
		TestTrue(Who + TEXT("the commonest foe changes"), Of(Again, GloamForecast::Leader).ShareLast() < 0.4f);
		TestTrue(Who + TEXT("room middles of the floor before are rare"), Of(Again, GloamForecast::Room).ShareLast() < 0.1f);
		const GloamVariety::FPairs Pairs = GloamVariety::SharedByPairs(Walks, GloamWalks::Lists());
		TestTrue(Who + TEXT("two walks share at most two fifths"), Pairs.Average <= 0.4f);
		int32 Bad = 0;
		for (const GloamVariety::FShare& One : GloamVariety::Shares(Walks, Bare, 60)) { Bad += One.IsTooOften() || One.IsTooSeldom() ? 1 : 0; }
		TestEqual(Who + TEXT("nothing comes twice as often or half as often as its share"), Bad, 0);
		const GloamWalks::FTruth Truth = GloamWalks::LastTruth();
		AddInfo(FString::Printf(TEXT("%s%.1f%% shared by two walks, %.1f%% of the middles from the floor before, choosing takes %.2f ms, %d of %d forecasts wrong, %d plain floors borrowed a middle"),
			*Who, Pairs.Average * 100.f, Of(Again, GloamForecast::Room).ShareLast() * 100.f, Truth.PickSeconds * 1000.0 / FMath::Max(1, Truth.Picks), Truth.WrongEvents + Truth.WrongRooms, Truth.Floors, Truth.Borrowed));
		TestTrue(Who + TEXT("forecasts hold"), (Truth.WrongEvents + Truth.WrongRooms) * 100 <= Truth.Floors);
		TestTrue(Who + TEXT("few plain floors borrow from another hand"), Truth.Borrowed * 100 <= Truth.Floors * 3);
	}
	return true;
}

#endif
