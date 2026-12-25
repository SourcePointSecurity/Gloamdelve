// The choices on a hero's save, without a world: the pace of the crossings, what an answer costs and plants, echoes, debts, rumours,
// kneeling and repair. The texts and the plain rules have tests of their own in Ahead/Core/Crossings.
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamStories.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamChoicesTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using namespace GloamStoryCore;

	FGloamHeroSave NewSave(int32 Seed)
	{
		FGloamHeroSave Out;
		Out.HeroSeed = Seed;
		Out.Level = 20;
		Out.Filings = 100000;
		return Out;
	}

	const FOffer* FirstOpen(const std::vector<FOffer>& All)
	{
		for (const FOffer& One : All) { if (One.State == EOpen::Open) { return &One; } }
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChoicesPaceTest, "Gloamdelve.Choices.Pace", GloamChoicesTestsLocal::Flags)
bool FGloamChoicesPaceTest::RunTest(const FString& Parameters)
{
	using namespace GloamChoicesTestsLocal;
	TestEqual(TEXT("the texts have no mistake"), GloamStories::Complaints().Num(), 0);
	for (int32 Seed = 1; Seed <= 40; ++Seed)
	{
		FGloamHeroSave Hero = NewSave(Seed * 7919);
		TArray<FName> Pile;
		TSet<FName> Met;
		int32 Crossings = 0;
		int32 Echoes = 0;
		for (int32 Floor = 1; Floor <= 60; ++Floor)
		{
			TestTrue(TEXT("a new floor is a step"), GloamChoices::Enter(Hero, Floor));
			const FGloamChoicesSave Before = Hero.Choices;
			TestFalse(TEXT("the same floor again is not"), GloamChoices::Enter(Hero, Floor));
			TestEqual(TEXT("and changes nothing"), Hero.Choices.Step, Before.Step);
			if (!Hero.Choices.Here.Echo.IsNone()) { ++Echoes; TestFalse(TEXT("no echo at a boss"), IsBossDepth(Floor)); GloamChoices::EchoIsOver(Hero); }
			const FName Id = GloamChoices::CrossingHere(Hero, Pile, EGloamBiome::DrownedHalls, Floor, GloamChoices::WantsCrossing(Hero, Floor));
			if (Id.IsNone()) { continue; }
			TestEqual(TEXT("asked again it is the same"), GloamChoices::CrossingHere(Hero, Pile, EGloamBiome::DrownedHalls, Floor, true), Id);
			++Crossings;
			TestFalse(TEXT("none comes again before the pile is through"), Met.Contains(Id));
			Met.Add(Id);
			const FStory* Story = GloamStories::Book().Find(EKind::Crossing, GloamStories::Std(Id));
			const std::vector<FOffer> All = Offers(*Story, GloamStories::WhoIs(Hero, Floor, 1.f, 3));
			const FOffer* Open = FirstOpen(All);
			if (!TestNotNull(TEXT("one answer is open"), Open)) { return false; }
			const int32 Had = Hero.Filings;
			TestTrue(TEXT("and can be given"), GloamChoices::Answer(Hero, *Story, *Open, Floor));
			TestEqual(TEXT("for its price"), Hero.Filings, Had - Open->Filings);
			TestTrue(TEXT("answered: there is none any more"), GloamChoices::CrossingHere(Hero, Pile, EGloamBiome::DrownedHalls, Floor, true).IsNone());
			Pile.Remove(Id);
			Pile.Add(Id);
			TestTrue(TEXT("five wait at most"), Hero.Choices.Waiting.Num() <= MostWaiting);
		}
		TestTrue(FString::Printf(TEXT("two crossings in a descent, %d in eleven"), Crossings), Crossings >= 18 && Crossings <= 22);
		TestTrue(FString::Printf(TEXT("echoes come, %d"), Echoes), Echoes >= 5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChoicesDebtTest, "Gloamdelve.Choices.Debts", GloamChoicesTestsLocal::Flags)
bool FGloamChoicesDebtTest::RunTest(const FString& Parameters)
{
	using namespace GloamChoicesTestsLocal;
	FGloamHeroSave Hero = NewSave(5);
	Hero.Filings = 0;
	GloamChoices::Enter(Hero, 8);
	TestTrue(TEXT("borrowed"), GloamChoices::Borrow(Hero, 400, true));
	TestEqual(TEXT("the filings are there"), Hero.Filings, 400);
	TestEqual(TEXT("a fifth on top"), GloamChoices::Owing(Hero), 480);
	TestFalse(TEXT("one debt at a time"), GloamChoices::Borrow(Hero, 200, true));
	TestFalse(TEXT("too little to pay"), GloamChoices::Repay(Hero, 0));
	int32 Late = 0;
	for (int32 Floor = 9; Floor <= 16; ++Floor)
	{
		GloamChoices::Enter(Hero, Floor);
		if (GloamChoices::LateOne(Hero) != INDEX_NONE && Late == 0) { Late = Floor; }
	}
	TestEqual(TEXT("six floors, and the boss's own floor is no place for it"), Late, 16);
	TestFalse(TEXT("nobody lends to who is late"), GloamChoices::MayBorrow(Hero));
	TestTrue(TEXT("he works it off"), GloamChoices::TakeWork(Hero, 0));
	TestEqual(TEXT("she waits"), GloamChoices::LateOne(Hero), static_cast<int32>(INDEX_NONE));
	const EWork Work = static_cast<EWork>(Hero.Choices.Debts[0].Work);
	const int32 Need = Hero.Choices.Debts[0].Need;
	for (int32 Index = 1; Index < Need; ++Index) { TestFalse(TEXT("not yet"), GloamChoices::Worked(Hero, Work, 1)); }
	TestTrue(TEXT("free"), GloamChoices::Worked(Hero, Work, 1));
	TestEqual(TEXT("he owes nothing"), GloamChoices::Owing(Hero), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChoicesPostponeTest, "Gloamdelve.Choices.Postpone", GloamChoicesTestsLocal::Flags)
bool FGloamChoicesPostponeTest::RunTest(const FString& Parameters)
{
	using namespace GloamChoicesTestsLocal;
	FGloamHeroSave Hero = NewSave(9);
	GloamChoices::Enter(Hero, 6);
	Hero.Choices.Here.Echo = TEXT("KnockerHome");
	Hero.Choices.Here.EchoFrom = TEXT("DoorKnocks");
	const int32 Waited = Hero.Choices.Waiting.Num();
	GloamChoices::Postpone(Hero, true);
	TestTrue(TEXT("the echo is on its way again"), Hero.Choices.Here.Echo.IsNone() && Hero.Choices.Waiting.Num() == Waited + 1 && Hero.Choices.bOwed);
	GloamChoices::Postpone(Hero, true);
	TestEqual(TEXT("once, however often he falls there"), Hero.Choices.Waiting.Num(), Waited + 1);
	GloamChoices::Enter(Hero, 7);
	TestEqual(TEXT("the next floor has it"), Hero.Choices.Here.Echo, FName(TEXT("KnockerHome")));
	TestEqual(TEXT("and knows who planted it"), Hero.Choices.Here.EchoFrom, FName(TEXT("DoorKnocks")));
	TestFalse(TEXT("and the crossing is asked for"), Hero.Choices.bOwed);

	// A debtor has the weapon he owes for, as soon as there is room, and only one.
	const auto MakeDebtor = [](auto& Data) { if constexpr (requires { Data.Life.Origin; }) { Data.Life.Origin = TEXT("Debtor"); return true; } else { return false; } };
	FGloamHeroSave Debtor = NewSave(11);
	if (MakeDebtor(Debtor))
	{
		const auto Gilded = [](const FGloamHeroSave& Data)
		{
			int32 Out = 0;
			for (const FGloamItem& One : Data.Pack) { const FGloamItemBase* Base = One.IsValid() && One.Rarity == EGloamRarity::Gilded ? GloamRules::FindBase(One.Base) : nullptr; Out += Base && Base->Slot == EGloamSlot::Weapon ? 1 : 0; }
			return Out;
		};
		Debtor.Pack.Reset();
		GloamChoices::Enter(Debtor, 1);
		TestTrue(TEXT("a full pack: he waits for it"), GloamChoices::Owing(Debtor) == GloamChoices::OriginDebt && !Debtor.Choices.bOriginGift);
		Debtor.Pack.SetNum(3);
		GloamChoices::Enter(Debtor, 2);
		TestEqual(TEXT("there it is"), Gilded(Debtor), 1);
		GloamChoices::Enter(Debtor, 3);
		TestEqual(TEXT("and it stays the only one"), Gilded(Debtor), 1);
		TestEqual(TEXT("the debt is one as well"), GloamChoices::Owing(Debtor), GloamChoices::OriginDebt);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChoicesRumourTest, "Gloamdelve.Choices.Rumours", GloamChoicesTestsLocal::Flags)
bool FGloamChoicesRumourTest::RunTest(const FString& Parameters)
{
	using namespace GloamChoicesTestsLocal;
	FGloamHeroSave Hero = NewSave(77);
	TSet<FName> Heard;
	for (int32 Stretch = 2; Stretch <= 5; ++Stretch)
	{
		Hero.Chart = FGloamChart();
		Hero.Chart.Stretch = Stretch;
		Hero.Chart.Offers = { static_cast<EGloamRoad>(1), static_cast<EGloamRoad>(2), static_cast<EGloamRoad>(3) };
		TestTrue(TEXT("they talk"), GloamChoices::Listen(Hero));
		TestFalse(TEXT("once"), GloamChoices::Listen(Hero));
		TestEqual(TEXT("three of them"), Hero.Choices.Rumours.Num(), 3);
		int32 False = 0;
		for (const FGloamRumour& One : Hero.Choices.Rumours)
		{
			False += !One.bTrue;
			TestFalse(TEXT("none was told a moment ago"), Heard.Contains(One.Id));
			Heard.Add(One.Id);
			TestFalse(TEXT("and each can be read"), GloamChoices::RumourLine(One).IsEmpty());
			TestTrue(TEXT("it is about this descent"), One.Floor > (Stretch - 1) * GloamChart::Floors && One.Floor < Stretch * GloamChart::Floors);
			TestTrue(TEXT("and found again there"), GloamChoices::RumourOf(Hero, One.Floor, static_cast<EGloamRoad>(One.Road)) != nullptr);
		}
		TestEqual(TEXT("one of them is false"), False, 1);
	}
	Hero.Chart.Offers[1] = static_cast<EGloamRoad>(4);
	TestTrue(TEXT("another road takes over what was said"), GloamChoices::Listen(Hero));
	for (const FGloamRumour& One : Hero.Choices.Rumours) { TestTrue(TEXT("all are about roads that lie there"), Hero.Chart.Offers.Contains(static_cast<EGloamRoad>(One.Road))); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamChoicesRepairTest, "Gloamdelve.Choices.Repair", GloamChoicesTestsLocal::Flags)
bool FGloamChoicesRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamChoicesTestsLocal;
	FGloamHeroSave Old = NewSave(3);
	GloamChoices::Repair(Old);
	TestEqual(TEXT("a hero from before has no past"), Old.Choices.Step, 0);
	TestTrue(TEXT("and can go on"), GloamChoices::Enter(Old, 34));

	FGloamHeroSave Bad = NewSave(4);
	FGloamChoicesSave& Mine = Bad.Choices;
	Mine.Step = -5;
	Mine.Walk = 900;
	for (int32 Index = 0; Index < 9; ++Index) { Mine.Waiting.AddDefaulted_GetRef().Echo = Index % 2 ? FName(TEXT("SparedLetter")) : FName(TEXT("NobodyKnowsThis")); }
	Mine.Debts.AddDefaulted(3);
	Mine.Debts[1].Owing = 2000000000;
	Mine.Debts[1].Work = 99;
	Mine.Debts[1].Due = 5000;
	Mine.Rumours.AddDefaulted(6);
	GloamChoices::Repair(Bad);
	TestEqual(TEXT("steps"), Mine.Step, 0);
	TestEqual(TEXT("walk"), Mine.Walk, 0);
	TestEqual(TEXT("unknown echoes are gone"), Mine.Waiting.Num(), 4);
	TestEqual(TEXT("empty debts are gone"), Mine.Debts.Num(), 1);
	TestEqual(TEXT("a debt that can be paid"), Mine.Debts[0].Owing, Owed(MostLoan));
	TestEqual(TEXT("and will be asked for"), Mine.Debts[0].Due, DebtSteps);
	TestEqual(TEXT("rumors of no road"), Mine.Rumours.Num(), 0);

	TArray<FName> Pile = { TEXT("A"), TEXT("B"), NAME_None, TEXT("A") };
	GloamChoices::RepairPile(Pile);
	TestTrue(TEXT("the pile"), Pile.Num() == 2 && Pile[0] == FName(TEXT("B")) && Pile[1] == FName(TEXT("A")));
	return true;
}

#endif
