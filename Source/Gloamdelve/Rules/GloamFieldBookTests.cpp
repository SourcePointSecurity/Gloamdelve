// Automation tests of the field book and the goals. They need no world and no content:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.FieldBook; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHarbour.h"

namespace GloamFieldBookTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using GloamFieldBook::EPage;
	using GloamFieldBook::FEntry;

	FGloamHeroSave Person(EGloamHeroClass Who)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Reader");
		Data.HeroClass = Who;
		Data.HeroSeed = 5;
		return Data;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBookRowsTest, "Gloamdelve.FieldBook.EveryPageIsWritten", GloamFieldBookTestsLocal::Flags)
bool FGloamBookRowsTest::RunTest(const FString& Parameters)
{
	using namespace GloamFieldBookTestsLocal;
	TSet<FName> Ids;
	for (const FEntry& Entry : GloamFieldBook::All())
	{
		const FString Name = Entry.Id.ToString() + TEXT(": ");
		TestFalse(Name + TEXT("stands twice"), Ids.Contains(Entry.Id));
		Ids.Add(Entry.Id);
		TestFalse(Name + TEXT("has no name"), Entry.Id.IsNone() || Entry.Name.IsEmpty());
		for (const FText* Each : { &Entry.First, &Entry.Next, &Entry.Voice })
		{
			TestFalse(Name + TEXT("has an empty text"), Each->IsEmpty());
			TestTrue(Name + TEXT("has a text that is too long"), Each->ToString().Len() <= 330);
		}
		TestTrue(Name + TEXT("has no drawing"), GloamFieldBook::ReadSign(Entry.Sign).Num() > 0);
		TestTrue(Name + TEXT("has steps in the wrong order"), Entry.Two >= 1 && Entry.Three >= 0 && Entry.ThreeSecond >= 0);
		TestTrue(Name + TEXT("is found again"), GloamFieldBook::Find(Entry.Id) != nullptr);
		TestFalse(Name + TEXT("gives nothing"), GloamFieldBook::Gift(Entry).IsEmpty());

		// By its own counts every page can be filled, step by step.
		FGloamHarbourSave Harbour;
		TestEqual(Name + TEXT("seen"), GloamFieldBook::Note(Harbour, Entry.Id, 0), 1);
		TestFalse(Name + TEXT("says what comes next"), GloamFieldBook::NextStep(Entry, Harbour.Pages.FindChecked(Entry.Id)).IsEmpty());
		TestTrue(Name + TEXT("fills"), GloamFieldBook::Note(Harbour, Entry.Id, FMath::Max(Entry.Two, Entry.Three), Entry.ThreeSecond) == GloamFieldBook::Full && GloamFieldBook::IsFull(Harbour, Entry.Id));
		TestEqual(Name + TEXT("never says it twice"), GloamFieldBook::Note(Harbour, Entry.Id, 50, 50), 0);
	}
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index) { TestTrue(TEXT("every foe has a page"), GloamFieldBook::Find(GloamFieldBook::IdOf(static_cast<EGloamFoeKind>(Index))) != nullptr); }
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index) { TestTrue(TEXT("every region has a page"), GloamFieldBook::Find(GloamFieldBook::IdOf(static_cast<EGloamBiome>(Index))) != nullptr); }
	TestEqual(TEXT("six animals"), GloamFieldBook::Of(EPage::Animal).Num(), GloamFieldBook::AnimalCount);
	TestTrue(TEXT("twenty places at least, and those of the new regions"), GloamFieldBook::Of(EPage::Place).Num() >= 20);
	for (const FName& Id : { GloamFieldBook::Place::FallingPane, GloamFieldBook::Place::WarmSpring }) { TestTrue(Id.ToString() + TEXT(" has a page"), GloamFieldBook::Find(Id) != nullptr); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBookStepsTest, "Gloamdelve.FieldBook.StepsAndBonuses", GloamFieldBookTestsLocal::Flags)
bool FGloamBookStepsTest::RunTest(const FString& Parameters)
{
	using namespace GloamFieldBookTestsLocal;
	const EGloamFoeKind Kind = EGloamFoeKind::BrassUsher;
	const FName Id = GloamFieldBook::IdOf(Kind);
	FGloamHarbourSave Harbour;
	TestEqual(TEXT("nothing yet"), GloamFieldBook::DamageTo(Harbour, Kind), 1.f);
	GloamFieldBook::Note(Harbour, Id, 24);
	TestEqual(TEXT("24 are not enough"), GloamFieldBook::StepOf(Harbour, Id), 1);
	TestEqual(TEXT("25 are"), GloamFieldBook::Note(Harbour, Id, 1), 2);
	TestEqual(TEXT("ten leaders fill it"), GloamFieldBook::Note(Harbour, Id, 10, 10), GloamFieldBook::Full);
	TestEqual(TEXT("harm"), GloamFieldBook::DamageTo(Harbour, Kind), 1.f + GloamFieldBook::FoeDamage);
	TestEqual(TEXT("warning"), GloamFieldBook::WarnsLonger(Harbour, Kind), GloamFieldBook::FoeWarning);
	TestEqual(TEXT("only for its own kind"), GloamFieldBook::DamageTo(Harbour, EGloamFoeKind::TideCantor), 1.f);

	FGloamHarbourSave Slow;
	TestEqual(TEXT("or a hundred and fifty of any sort"), GloamFieldBook::Note(Slow, Id, 150), GloamFieldBook::Full);

	const FName Barrel = GloamFieldBook::Place::OilBarrel;
	GloamFieldBook::Note(Harbour, Barrel, 1, 3);
	TestTrue(TEXT("a place is stronger"), GloamFieldBook::PlaceStrength(Harbour, Barrel) >= 1.f + GloamFieldBook::PlaceShare - 0.001f && GloamFieldBook::PlaceStrength(Harbour, Barrel) <= 1.f + 2.f * GloamFieldBook::PlaceShare + 0.001f);

	// A broken file.
	FGloamHarbourSave Broken;
	const FName Later(TEXT("Foe_FromTheFuture"));
	FGloamFieldPage Absurd;
	Absurd.Step = -4;
	Absurd.Count = MIN_int32;
	Absurd.Second = MAX_int32;
	Broken.Pages.Add(Id, Absurd);
	Absurd.Step = 99;
	Broken.Pages.Add(Later, Absurd);
	GloamFieldBook::Repair(Broken);
	TestTrue(TEXT("mended"), GloamFieldBook::StepOf(Broken, Id) >= 0 && GloamFieldBook::StepOf(Broken, Id) <= GloamFieldBook::Full && Broken.Pages[Id].Count >= 0);
	TestTrue(TEXT("what a later version wrote stays"), Broken.Pages.Contains(Later));
	GloamFieldBook::Note(Broken, Id, MAX_int32, MAX_int32);
	TestTrue(TEXT("no count runs over"), Broken.Pages[Id].Count >= 0 && Broken.Pages[Id].Second >= 0);
	TestEqual(TEXT("an unknown page is no page"), GloamFieldBook::Note(Broken, FName(TEXT("Nothing")), 5), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBookOldTest, "Gloamdelve.FieldBook.OldHeroesBringTheirDeeds", GloamFieldBookTestsLocal::Flags)
bool FGloamBookOldTest::RunTest(const FString& Parameters)
{
	using namespace GloamFieldBookTestsLocal;
	FGloamHeroSave Hero = Person(EGloamHeroClass::Wizard);
	Hero.Kills = 100000;
	Hero.BossesFelled = 400;
	Hero.DeepestFloor = 160;
	FGloamHarbourSave Harbour;
	TestTrue(TEXT("spread"), GloamFieldBook::SpreadOld(Hero, Harbour));
	TestTrue(TEXT("something stands there"), Harbour.Pages.Num() > 10);
	for (const TPair<FName, FGloamFieldPage>& Each : Harbour.Pages) { TestTrue(Each.Key.ToString() + TEXT(" is not past the second step"), Each.Value.Step >= 1 && Each.Value.Step <= 2); }
	TestFalse(TEXT("only once"), GloamFieldBook::SpreadOld(Hero, Harbour));

	FGloamHeroSave Fresh = Person(EGloamHeroClass::Harrier);
	FGloamHarbourSave Empty;
	GloamFieldBook::SpreadOld(Fresh, Empty);
	TestEqual(TEXT("a new hero brings nothing"), Empty.Pages.Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBookGoalsTest, "Gloamdelve.FieldBook.GoalsAndRewards", GloamFieldBookTestsLocal::Flags)
bool FGloamBookGoalsTest::RunTest(const FString& Parameters)
{
	using namespace GloamFieldBookTestsLocal;
	using GloamFieldBook::EReward;
	TestEqual(TEXT("all Field Book goals"), GloamFieldBook::Goals().Num(), GloamFieldBook::GoalCount);
	TSet<int32> Rewards;
	TMap<EGloamHeroClass, int32> ForWhom;
	for (const GloamFieldBook::FGoal& Goal : GloamFieldBook::Goals())
	{
		const FString Name = Goal.Id.ToString() + TEXT(": ");
		const int32 Most = Goal.Reward == EReward::Dye ? GloamFieldBook::DyeCount : Goal.Reward == EReward::Lamp ? GloamFieldBook::LampCount : GloamFieldBook::FrameCount;
		TestTrue(Name + TEXT("a reward that exists"), Goal.Which >= 1 && Goal.Which <= Most && !GloamFieldBook::RewardName(Goal.Reward, Goal.Which).IsEmpty());
		TestFalse(Name + TEXT("a reward of its own"), Rewards.Contains(static_cast<int32>(Goal.Reward) * 1000 + Goal.Which));
		Rewards.Add(static_cast<int32>(Goal.Reward) * 1000 + Goal.Which);
		TestTrue(Name + TEXT("words"), !Goal.Name.IsEmpty() && !Goal.How.IsEmpty() && Goal.How.ToString().Len() <= 200 && Goal.Need >= 1);
		ForWhom.FindOrAdd(Goal.Class)++;

		FGloamHeroSave Hero = Person(Goal.Class == EGloamHeroClass::Count ? EGloamHeroClass::Wizard : Goal.Class);
		TestFalse(Name + TEXT("not worn before it is reached"), GloamFieldBook::Wear(Hero, Goal.Reward, Goal.Which));
		if (Goal.Need > 1) { TestFalse(Name + TEXT("not done by half"), GloamFieldBook::AddTo(Hero, Goal.Id, Goal.Need - 1)); }
		TestTrue(Name + TEXT("done"), GloamFieldBook::AddTo(Hero, Goal.Id, 1) && GloamFieldBook::IsDone(Hero, Goal.Id));
		TestFalse(Name + TEXT("done only once"), GloamFieldBook::AddTo(Hero, Goal.Id, 1));
		TestTrue(Name + TEXT("owned"), GloamFieldBook::Owns(Hero, Goal.Reward, Goal.Which));
		TestEqual(Name + TEXT("worn"), GloamFieldBook::Wear(Hero, Goal.Reward, Goal.Which), Goal.Reward != EReward::Lamp);
		GloamFieldBook::Repair(Hero);
		TestEqual(Name + TEXT("still worn after loading"), GloamFieldBook::Worn(Hero, Goal.Reward), Goal.Reward == EReward::Lamp ? 0 : Goal.Which);
		if (Goal.Class != EGloamHeroClass::Count)
		{
			FGloamHeroSave Other = Person(Goal.Class == EGloamHeroClass::Wizard ? EGloamHeroClass::Harrier : EGloamHeroClass::Wizard);
			TestFalse(Name + TEXT("not for another class"), GloamFieldBook::AddTo(Other, Goal.Id, Goal.Need));
		}
	}
	TestEqual(TEXT("eight for everybody"), ForWhom.FindRef(EGloamHeroClass::Count), 8);
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index) { TestEqual(TEXT("four for each class"), ForWhom.FindRef(static_cast<EGloamHeroClass>(Index)), 4); }

	// Numbers nobody can have, and things worn that were never owned.
	FGloamHeroSave Odd = Person(EGloamHeroClass::Wizard);
	for (const GloamFieldBook::FGoal& Goal : GloamFieldBook::Goals()) { Odd.Goals.Add(Goal.Id, Goal.Need > 1 ? -5 : MAX_int32); }
	GloamFieldBook::Repair(Odd);
	for (const TPair<FName, int32>& Each : Odd.Goals) { TestTrue(TEXT("mended"), Each.Value > 0); }
	return true;
}

#endif
