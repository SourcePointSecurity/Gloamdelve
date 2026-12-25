// Automation tests of the daily floor. The first one is the one that everything else hangs on: a lent hero never reaches the disk.
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Daily; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamDaily.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "UObject/Package.h"

#include <limits>

namespace GloamDailyTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 SomeDay = 739000;

	FGloamHeroSave Person(EGloamHeroClass Who, int32 Level = 40)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Daily Test");
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.HeroSeed = 5;
		Data.DeepestFloor = 44;
		return Data;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDailyLentTest, "Gloamdelve.Daily.LentHeroIsNeverWritten", GloamDailyTestsLocal::Flags)
bool FGloamDailyLentTest::RunTest(const FString& Parameters)
{
	using namespace GloamDailyTestsLocal;
	AddExpectedMessage(TEXT("could not be"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	UGloamGameInstance* First = NewObject<UGloamGameInstance>(GEngine);
	TestFalse(TEXT("nobody to lend for"), First->LendHero(Person(EGloamHeroClass::Wizard)));
	if (!TestTrue(TEXT("hero"), First->CreateHero(TEXT("Daily Own")))) { return false; }
	const FGuid Own = First->GetHero()->Data().Id;
	First->GetHero()->Change([](FGloamHeroSave& Data) { Data.Filings = 4321; Data.DeepestFloor = 12; return true; });
	const int32 Before = First->ListHeroes().Num();

	const FGloamHeroSave Lent = GloamDaily::Lend(First->GetHero()->Data(), GloamDaily::PlanOf(SomeDay));
	TestTrue(TEXT("lent"), First->LendHero(Lent) && First->IsLent());
	TestFalse(TEXT("only one at a time"), First->LendHero(Lent));
	TestTrue(TEXT("somebody else plays"), First->GetHero()->Data().Id == Lent.Id && Lent.Id != Own && First->GetHero()->Data().Level == GloamDaily::LentLevel);
	TestTrue(TEXT("the own one waits"), First->OwnData() && First->OwnData()->Id == Own && First->OwnData()->Filings == 4321);

	// Whatever happens to the lent one, and however often somebody saves.
	First->GetHero()->Change([](FGloamHeroSave& Data) { Data.Filings = 999999; Data.Level = 60; Data.DeepestFloor = 25; return true; });
	First->SaveHero(true);
	First->SaveHero(false);
	First->SaveHero(true);
	TestEqual(TEXT("no new hero on the disk"), First->ListHeroes().Num(), Before);
	TestFalse(TEXT("the lent one is not on the list"), First->ListHeroes().ContainsByPredicate([&Lent](const FGloamHeroSummary& Each) { return Each.Id == Lent.Id; }));

	// The computer goes dark in the middle of it: another start of the game finds the own hero whole.
	UGloamGameInstance* Second = NewObject<UGloamGameInstance>(GEngine);
	if (TestTrue(TEXT("own hero loads"), Second->SelectHero(Own)))
	{
		TestTrue(TEXT("with everything"), Second->GetHero()->Data().Filings == 4321 && Second->GetHero()->Data().DeepestFloor == 12);
	}
	TestFalse(TEXT("the lent one does not load"), NewObject<UGloamGameInstance>(GEngine)->SelectHero(Lent.Id));

	TestTrue(TEXT("back"), First->ReturnHero() && !First->IsLent());
	TestFalse(TEXT("back only once"), First->ReturnHero());
	TestTrue(TEXT("nothing came along"), First->GetHero() && First->GetHero()->Data().Id == Own && First->GetHero()->Data().Filings == 4321 && First->GetHero()->Data().DeepestFloor == 12);

	// And the own one is saved again as before.
	First->GetHero()->Change([](FGloamHeroSave& Data) { Data.Filings = 77; return true; });
	First->SaveHero(true);
	UGloamGameInstance* Third = NewObject<UGloamGameInstance>(GEngine);
	TestTrue(TEXT("saved once more"), Third->SelectHero(Own) && Third->GetHero()->Data().Filings == 77);
	TestTrue(TEXT("tidy"), First->DeleteHero(Own));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDailyPlanTest, "Gloamdelve.Daily.ADayIsTheSameAllDay", GloamDailyTestsLocal::Flags)
bool FGloamDailyPlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamDailyTestsLocal;
	TMap<EGloamTwist, int32> Twists;
	TSet<EGloamBiome> Regions;
	TSet<EGloamOmen> Omens;
	int32 Bosses = 0;
	int32 TwistTwice = 0;
	EGloamTwist Yesterday = EGloamTwist::Count;
	for (int32 Date = SomeDay; Date < SomeDay + 210; ++Date)
	{
		const GloamDaily::FPlan A = GloamDaily::PlanOf(Date);
		const GloamDaily::FPlan B = GloamDaily::PlanOf(Date);
		TestTrue(TEXT("the same twice"), A.Seed == B.Seed && A.Twist == B.Twist && A.Region == B.Region && A.Omen == B.Omen && A.bBoss == B.bBoss && A.Par == B.Par);
		TestTrue(TEXT("sound"), A.Date == Date && A.Twist < EGloamTwist::Count && A.Region < EGloamBiome::Count && A.FirstFloor <= A.LastFloor && A.Par > 60.f && A.Limit >= 0.f);
		TestEqual(TEXT("a boss stands on a boss floor"), A.LastFloor % GloamConst::BossEvery == 0, A.bBoss);
		TestEqual(TEXT("only one twist has a limit"), A.Limit > 0.f, A.Twist == EGloamTwist::HalfTime);
		Twists.FindOrAdd(A.Twist)++;
		Regions.Add(A.Region);
		Omens.Add(A.Omen);
		Bosses += A.bBoss ? 1 : 0;
		TwistTwice += A.Twist == Yesterday ? 1 : 0;
		Yesterday = A.Twist;
	}
	TestEqual(TEXT("all ten twists come"), Twists.Num(), static_cast<int32>(EGloamTwist::Count));
	for (const TPair<EGloamTwist, int32>& Each : Twists) { TestEqual(TEXT("each as often as the others"), Each.Value, 21); }
	TestTrue(TEXT("regions change"), Regions.Num() >= 7);
	TestTrue(TEXT("omens change"), Omens.Num() >= 5);
	TestTrue(FString::Printf(TEXT("some days have a boss (%d of 210)"), Bosses), Bosses > 60 && Bosses < 150);
	TestTrue(FString::Printf(TEXT("hardly ever the same twist two days running (%d)"), TwistTwice), TwistTwice <= 21);
	for (int32 Index = 0; Index < static_cast<int32>(EGloamTwist::Count); ++Index)
	{
		const EGloamTwist Twist = static_cast<EGloamTwist>(Index);
		TestFalse(TEXT("a name"), GloamDaily::TwistName(Twist).IsEmpty() || GloamDaily::TwistBlurb(Twist).IsEmpty());
		TestTrue(TEXT("short enough for its box"), GloamDaily::TwistBlurb(Twist).ToString().Len() < 190);
		TestTrue(TEXT("a drawing"), GloamFieldBook::ReadSign(GloamDaily::TwistSign(Twist)).Num() > 0);
	}
	GloamDaily::PlanOf(0);
	GloamDaily::PlanOf(-5);
	GloamDaily::PlanOf(MAX_int32);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDailyLendTest, "Gloamdelve.Daily.EveryClassIsLentWell", GloamDailyTestsLocal::Flags)
bool FGloamDailyLendTest::RunTest(const FString& Parameters)
{
	using namespace GloamDailyTestsLocal;
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		const FString Name = StaticEnum<EGloamHeroClass>()->GetNameStringByValue(Index) + TEXT(": ");
		FGloamHeroSave Own = Person(Who, 12);
		const FGloamClassInfo& Row = GloamRules::Class(Who);
		Own.SpellRanks.Add(Row.Spells[1], 2);
		for (int32 Date = SomeDay; Date < SomeDay + 10; ++Date)
		{
			const GloamDaily::FPlan Plan = GloamDaily::PlanOf(Date);
			UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
			Hero->LoadFrom(GloamDaily::Lend(Own, Plan));
			Hero->Change([&Own, &Plan](FGloamHeroSave& Data) { GloamDaily::Furnish(Data, Own, Plan); return true; });
			const FGloamHeroSave& Lent = Hero->Data();
			TestEqual(Name + TEXT("level"), Lent.Level, GloamDaily::LentLevel);
			TestTrue(Name + TEXT("the class stays"), Lent.HeroClass == Who);
			TestTrue(Name + TEXT("another id"), Lent.Id != Own.Id && Lent.Id.IsValid());
			TestEqual(Name + TEXT("a skill it knows"), Lent.SpellRanks.FindRef(Row.Spells[1]), GloamDaily::LentRank);
			TestFalse(Name + TEXT("a skill it does not know"), Lent.SpellRanks.Contains(Row.Spells[5]) && !Lent.SecondButtons.Contains(Row.Spells[5]));
			TestTrue(Name + TEXT("a weapon"), Lent.Worn.Contains(EGloamSlot::Weapon) && Lent.Worn.Contains(EGloamSlot::Chest));
			if (Plan.Twist == EGloamTwist::BothCallings)
			{
				TestTrue(Name + TEXT("a second calling"), Lent.Calling != EGloamHeroClass::Count && Lent.Calling != Who);
			}
			else { TestTrue(Name + TEXT("no calling of its own"), Lent.Calling == EGloamHeroClass::Count); }

			const FGloamHeroSave Again = GloamDaily::Lend(Own, Plan);
			const FGloamItem* A = Lent.Worn.Find(EGloamSlot::Weapon);
			const FGloamItem* B = Again.Worn.Find(EGloamSlot::Weapon);
			TestTrue(Name + TEXT("the same weapon all day"), A && B && A->Base == B->Base && A->Affixes.Num() == B->Affixes.Num());
		}
	}
	TestFalse(TEXT("not before level ten"), GloamDaily::MayDive(Person(EGloamHeroClass::Wizard, 9)));
	TestTrue(TEXT("from level ten"), GloamDaily::MayDive(Person(EGloamHeroClass::Wizard, 10)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDailyPointsTest, "Gloamdelve.Daily.Points", GloamDailyTestsLocal::Flags)
bool FGloamDailyPointsTest::RunTest(const FString& Parameters)
{
	GloamDaily::FPlan Plan;
	Plan.Par = 400.f;
	GloamDaily::FRun Run;
	Run.bReached = true;
	Run.Seconds = 200.f;
	for (const TCHAR* Each : { TEXT("A"), TEXT("B"), TEXT("C") }) { Run.Reactions.Add(FName(Each)); }
	Run.Blows = 4;
	TestEqual(TEXT("a very good dive"), GloamDaily::PointsFor(Run, Plan).Sum, 1000 + 600 + 120 + 100 - 20);
	Run.Seconds = 400.f;
	TestEqual(TEXT("at par"), GloamDaily::PointsFor(Run, Plan).Time, 300);
	Run.Seconds = 10000.f;
	TestEqual(TEXT("a slow one"), GloamDaily::PointsFor(Run, Plan).Time, 0);
	Run.Seconds = std::numeric_limits<float>::quiet_NaN();
	TestEqual(TEXT("a broken clock"), GloamDaily::PointsFor(Run, Plan).Time, 0);
	Run.bFell = true;
	TestEqual(TEXT("a fall"), GloamDaily::PointsFor(Run, Plan).Sum, 120 - 20);
	Run.Blows = 500;
	TestEqual(TEXT("never below nothing"), GloamDaily::PointsFor(Run, Plan).Sum, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDailyBoxTest, "Gloamdelve.Daily.OneBoxADay", GloamDailyTestsLocal::Flags)
bool FGloamDailyBoxTest::RunTest(const FString& Parameters)
{
	using namespace GloamDailyTestsLocal;
	FGloamHarbourSave Harbour;
	FGloamHeroSave Own = Person(EGloamHeroClass::Harrier);
	const TArray<EGloamPart> Choices = GloamDaily::BoxChoices(Own);
	if (!TestTrue(TEXT("something to choose"), Choices.Num() > 1)) { return false; }
	TestEqual(TEXT("no dive, no box"), GloamDaily::BoxOf(Harbour, SomeDay), 0);
	TestFalse(TEXT("nothing opens"), GloamDaily::OpenBox(Own, Harbour, SomeDay, Choices[0]));

	TestTrue(TEXT("first result"), GloamDaily::Note(Harbour, SomeDay, EGloamHeroClass::Harrier, 500, 300.f));
	TestFalse(TEXT("a worse one is not kept"), GloamDaily::Note(Harbour, SomeDay, EGloamHeroClass::Harrier, 400, 100.f));
	TestTrue(TEXT("a better one is"), GloamDaily::Note(Harbour, SomeDay, EGloamHeroClass::Harrier, 900, 310.f));
	TestEqual(TEXT("the box waits"), GloamDaily::BoxOf(Harbour, SomeDay), SomeDay);
	TestFalse(TEXT("only what was offered"), GloamDaily::OpenBox(Own, Harbour, SomeDay, EGloamPart::None));
	const int32 Had = GloamParts::Have(Own, Choices[1]);
	TestTrue(TEXT("it opens"), GloamDaily::OpenBox(Own, Harbour, SomeDay, Choices[1]));
	TestEqual(TEXT("five parts"), GloamParts::Have(Own, Choices[1]), Had + GloamDaily::BoxParts);
	TestTrue(TEXT("and a lens"), Own.Lenses.Num() == 1 && Own.Lenses[0].IsValid());
	TestFalse(TEXT("not twice"), GloamDaily::OpenBox(Own, Harbour, SomeDay, Choices[1]));

	// Neither another class nor a clock that is set back brings a second one.
	GloamDaily::Note(Harbour, SomeDay, EGloamHeroClass::Wizard, 1000, 200.f);
	TestEqual(TEXT("no second box with another class"), GloamDaily::BoxOf(Harbour, SomeDay), 0);
	GloamDaily::Note(Harbour, SomeDay + 1, EGloamHeroClass::Wizard, 10, 200.f);
	TestEqual(TEXT("tomorrow's box"), GloamDaily::BoxOf(Harbour, SomeDay + 1), SomeDay + 1);
	TestEqual(TEXT("the clock went back"), GloamDaily::BoxOf(Harbour, SomeDay), 0);
	TestEqual(TEXT("two days in a row"), GloamDaily::DaysInRow(Harbour, SomeDay + 1), 2);
	TestEqual(TEXT("today is not over yet"), GloamDaily::DaysInRow(Harbour, SomeDay + 2), 2);
	TestEqual(TEXT("the row is broken"), GloamDaily::DaysInRow(Harbour, SomeDay + 3), 0);
	TestEqual(TEXT("a box does not wait for ever"), GloamDaily::BoxOf(Harbour, SomeDay + 1 + GloamDaily::BoxWaits), 0);

	for (int32 Day = 0; Day < GloamDaily::MostDays + 60; ++Day) { GloamDaily::Note(Harbour, SomeDay + 10 + Day, EGloamHeroClass::Wizard, Day, 1.f); }
	TestTrue(TEXT("the list stays short"), Harbour.Days.Num() <= GloamDaily::MostDays);
	TestFalse(TEXT("old days do not come back"), GloamDaily::Note(Harbour, SomeDay, EGloamHeroClass::Harrier, 5000, 1.f));

	// A file that somebody or something has broken.
	FGloamDay Bad;
	Bad.Date = -7;
	Harbour.Days.Add(Bad);
	Bad.Date = SomeDay + 200;
	Bad.Seconds = std::numeric_limits<float>::infinity();
	Bad.Best = -40;
	Bad.bBox = true;
	Harbour.Days.Add(Bad);
	GloamFieldBook::Repair(Harbour);
	TestTrue(TEXT("mended"), Harbour.Days.Num() <= GloamDaily::MostDays && !Harbour.Days.ContainsByPredicate([](const FGloamDay& Each) { return Each.Date <= 0 || Each.Best < 0 || !FMath::IsFinite(Each.Seconds); }));
	return true;
}

#endif
