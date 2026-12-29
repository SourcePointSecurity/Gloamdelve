// Automation tests of the second calling and of the paths a hero keeps. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Calling; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "UObject/Package.h"

namespace GloamCallingTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	using ESpell = EGloamSpell;
	using EClass = EGloamHeroClass;

	FGloamHeroSave NewSave(int32 Level, EClass Who = EClass::Wizard)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.HeroSeed = 5;
		return Data;
	}

	UGloamHero* Live(const FGloamHeroSave& Data)
	{
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Data);
		return Hero;
	}

	const TArray<ESpell> Bells = { ESpell::AnchorToss, ESpell::BellSlam, ESpell::DeepToll };
	const TArray<ESpell> OtherBells = { ESpell::BellSlam, ESpell::BrassGuard, ESpell::AnchorToss };

	bool Take(UGloamHero& Hero, EClass Which, const TArray<ESpell>& Three)
	{
		return Hero.Change([Which, &Three](FGloamHeroSave& Data) { return GloamCalling::Choose(Data, Which, Three); });
	}

	void Pay(UGloamHero& Hero, int32 Filings)
	{
		Hero.Change([Filings](FGloamHeroSave& Data) { Data.Filings = Filings; return true; });
	}

	int32 RanksOf(const FGloamHeroSave& Data)
	{
		int32 Sum = 0;
		for (const TPair<ESpell, int32>& Each : Data.SpellRanks) { Sum += Each.Value; }
		return Sum;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingPlannerTest, "Gloamdelve.Calling.Planner", GloamCallingTestsLocal::Flags)
bool FGloamCallingPlannerTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	// The offline planner supports all seven loanable skills in any of the three places.
	// Try the same orders with the actual save transaction at exactly the minimum hero level.
	int32 Allowed = 0, Excess = 0, Duplicates = 0;
	TArray<ESpell> Picks;
	Picks.SetNum(3);
	for (const auto& Pair : GloamCalling::Pairs())
	{
		FGloamHeroSave Data = NewSave(GloamCalling::FirstLevel, Pair.First);
		const auto Skills = GloamCalling::Lends(Pair.Second);
		if (Skills.Num() != 7) { AddError(TEXT("A calling did not offer seven skills")); return false; }
		for (int32 X = 0; X < 7; ++X)
		for (int32 Y = 0; Y < 7; ++Y)
		for (int32 RB = 0; RB < 7; ++RB)
		{
			Picks[0] = Skills[X];
			Picks[1] = Skills[Y];
			Picks[2] = Skills[RB];
			const bool bDuplicate = X == Y || X == RB || Y == RB;
			const bool bTooMany = (X >= 5) + (Y >= 5) + (RB >= 5) > 1;
			const bool bExpected = !bDuplicate && !bTooMany;
			const bool bAccepted = GloamCalling::Choose(Data, Pair.Second, Picks);
			if (bExpected != bAccepted || Data.Filings || Data.SpellPoints)
			{
				AddError(FString::Printf(TEXT("Unexpected initial choice or price at %s X%d Y%d RB%d"),
					*Pair.Name.ToString(), X, Y, RB));
				return false;
			}
			if (!bAccepted)
			{
				if (Data.Calling != EClass::Count || Data.SecondButtons.Num() || Data.SpellRanks.Num())
				{ AddError(TEXT("Rejected call modified the hero")); return false; }
				if (bDuplicate) { ++Duplicates; } else { ++Excess; }
				continue;
			}
			if (Data.Calling != Pair.Second || Data.SecondButtons != Picks || Data.SpellRanks.Num() != 3 ||
				Data.SpellRanks.FindRef(Picks[0]) != 1 || Data.SpellRanks.FindRef(Picks[1]) != 1 || Data.SpellRanks.FindRef(Picks[2]) != 1 ||
				!GloamCalling::SetSecond(Data, 0, Picks[2]) || Data.SecondButtons[0] != Picks[2] ||
				Data.SecondButtons[1] != Picks[1] || Data.SecondButtons[2] != Picks[0])
			{ AddError(TEXT("A controller assignment or exchange disagreed with the chosen skills")); return false; }
			++Allowed;
			Data.Calling = EClass::Count;
			Data.SecondButtons.Reset();
			Data.SpellRanks.Reset();
		}
	}
	const int32 TotalPairs = GloamCount<EClass>() * (GloamCount<EClass>() - 1);
	TestEqual(TEXT("Orders supported by the guide"), Allowed, TotalPairs * 180);
	TestEqual(TEXT("Two great skills refused"), Excess, TotalPairs * 30);
	TestEqual(TEXT("Repeated buttons refused"), Duplicates, TotalPairs * 133);
	AddInfo(FString::Printf(TEXT("Calling transactions %d accepted and exchanged, %d with two great skills and %d repetitions rejected"),
		Allowed, Excess, Duplicates));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingTableTest, "Gloamdelve.Calling.Table", GloamCallingTestsLocal::Flags)
bool FGloamCallingTableTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	TestEqual(TEXT("every ordered pair"), GloamCalling::Pairs().Num(), GloamCount<EClass>() * (GloamCount<EClass>() - 1));
	TSet<FString> Names;
	TSet<FName> Icons;
	for (int32 First = 0; First < GloamCount<EClass>(); ++First)
	{
		const EClass One = static_cast<EClass>(First);
		TestEqual(TEXT("a class lends seven skills"), GloamCalling::Lends(One).Num(), 7);
		TestFalse(TEXT("never its basic attack"), GloamCalling::Lends(One).Contains(GloamRules::Class(One).Spells[0]));
		int32 Great = 0;
		for (const ESpell Each : GloamCalling::Lends(One))
		{
			TestTrue(TEXT("its own skills"), GloamRules::Spell(Each).HeroClass == One);
			Great += GloamCalling::IsGreat(Each) ? 1 : 0;
		}
		TestEqual(TEXT("two of them are great"), Great, 2);
		for (int32 Second = 0; Second < GloamCount<EClass>(); ++Second)
		{
			const EClass Two = static_cast<EClass>(Second);
			const GloamCalling::FPair& Row = GloamCalling::Pair(One, Two);
			if (First == Second)
			{
				TestTrue(TEXT("nobody is a pair with itself"), Row.Name.IsEmpty() && Row.Gauge == 1.f && Row.Damage == 1.f);
				continue;
			}
			const FString Name = Row.Name.ToString();
			TestFalse(TEXT("has a name"), Name.IsEmpty());
			TestFalse(Name + TEXT(": has a knot"), Row.Knot.IsEmpty());
			TestTrue(Name + TEXT(": gauge between 0.7 and 1.4"), Row.Gauge >= 0.7f - UE_KINDA_SMALL_NUMBER && Row.Gauge <= 1.4f + UE_KINDA_SMALL_NUMBER);
			TestTrue(Name + TEXT(": damage between 0.8 and 1.1"), Row.Damage >= 0.8f - UE_KINDA_SMALL_NUMBER && Row.Damage <= 1.1f + UE_KINDA_SMALL_NUMBER);
			bool bTwice = false;
			Names.Add(Name, &bTwice);
			TestFalse(Name + TEXT(": no other pair is called that"), bTwice);
			Icons.Add(GloamCalling::Icon(One, Two), &bTwice);
			TestFalse(Name + TEXT(": has its own icon"), bTwice);
		}
	}
	TestTrue(TEXT("the name of an icon"), GloamCalling::Icon(EClass::Wizard, EClass::Bellwarden) == FName(TEXT("T_Icon_Calling_WizardBellwarden")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingChooseTest, "Gloamdelve.Calling.Choose", GloamCallingTestsLocal::Flags)
bool FGloamCallingChooseTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	UGloamHero* Young = Live(NewSave(29));
	TestFalse(TEXT("not at level 29"), GloamCalling::MayChoose(Young->Data()));
	TestFalse(TEXT("and it does not work either"), Take(*Young, EClass::Bellwarden, Bells));

	UGloamHero* Hero = Live(NewSave(30));
	TestTrue(TEXT("at level 30"), GloamCalling::MayChoose(Hero->Data()));
	TestEqual(TEXT("the first time is free"), GloamCalling::Cost(Hero->Data()), 0);
	TestFalse(TEXT("not the own class"), Take(*Hero, EClass::Wizard, { ESpell::GlassLance, ESpell::TidalRing, ESpell::StillPool }));
	TestFalse(TEXT("not two skills"), Take(*Hero, EClass::Bellwarden, { ESpell::AnchorToss, ESpell::BellSlam }));
	TestFalse(TEXT("not one twice"), Take(*Hero, EClass::Bellwarden, { ESpell::AnchorToss, ESpell::AnchorToss, ESpell::BellSlam }));
	TestFalse(TEXT("not the basic attack"), Take(*Hero, EClass::Bellwarden, { ESpell::MaulSwing, ESpell::AnchorToss, ESpell::BellSlam }));
	TestFalse(TEXT("not of a third class"), Take(*Hero, EClass::Bellwarden, { ESpell::FanVolley, ESpell::AnchorToss, ESpell::BellSlam }));
	TestFalse(TEXT("not two great ones"), Take(*Hero, EClass::Bellwarden, { ESpell::DeepToll, ESpell::FaultLine, ESpell::BellSlam }));
	TestTrue(TEXT("nothing has changed so far"), Hero->Data().Calling == EClass::Count);

	const int32 Points = Hero->Data().SpellPoints;
	TestTrue(TEXT("three sound ones"), Take(*Hero, EClass::Bellwarden, Bells));
	TestTrue(TEXT("on their buttons"), Hero->SecondOn(0) == ESpell::AnchorToss && Hero->SecondOn(1) == ESpell::BellSlam && Hero->SecondOn(2) == ESpell::DeepToll);
	TestEqual(TEXT("the first rank is a gift"), Hero->Data().SpellRanks.FindRef(ESpell::DeepToll), 1);
	TestEqual(TEXT("and no point is gone"), Hero->Data().SpellPoints, Points);
	TestTrue(TEXT("the pair"), GloamCalling::HasKnot(Hero->Data(), EClass::Wizard, EClass::Bellwarden));
	TestFalse(TEXT("not the other way round"), GloamCalling::HasKnot(Hero->Data(), EClass::Bellwarden, EClass::Wizard));
	TestFalse(TEXT("the same again"), Take(*Hero, EClass::Bellwarden, Bells));

	// Whose skill is whose.
	const FGloamHeroSave& Data = Hero->Data();
	TestTrue(TEXT("borrowed"), GloamCalling::IsBorrowed(Data, ESpell::BellSlam) && !GloamCalling::IsOwn(Data, ESpell::BellSlam));
	TestTrue(TEXT("own"), GloamCalling::IsOwn(Data, ESpell::LampDart) && !GloamCalling::IsBorrowed(Data, ESpell::LampDart));
	TestFalse(TEXT("a stranger"), GloamCalling::Knows(Data, ESpell::BrassGuard));
	TestFalse(TEXT("nothing is no skill"), GloamCalling::Knows(Data, ESpell::None));
	TestEqual(TEXT("own skills to 20"), GloamCalling::TopRank(Data, ESpell::GlassLance), GloamConst::MaxRank);
	TestEqual(TEXT("borrowed ones to 15"), GloamCalling::TopRank(Data, ESpell::BellSlam), 15);
	TestEqual(TEXT("strangers nowhere"), GloamCalling::TopRank(Data, ESpell::BrassGuard), 0);

	// Buttons.
	TestFalse(TEXT("no borrowed skill among the own five"), Hero->SetButton(0, ESpell::BellSlam));
	TestTrue(TEXT("two trade places"), Hero->Change([](FGloamHeroSave& Save) { return GloamCalling::SetSecond(Save, 0, ESpell::DeepToll); }));
	TestTrue(TEXT("both are still there"), Hero->SecondOn(0) == ESpell::DeepToll && Hero->SecondOn(2) == ESpell::AnchorToss);
	TestFalse(TEXT("no stranger comes in this way"), Hero->Change([](FGloamHeroSave& Save) { return GloamCalling::SetSecond(Save, 0, ESpell::BrassGuard); }));

	// Only the order: no price.
	TestEqual(TEXT("another order is free"), GloamCalling::PriceOf(Hero->Data(), EClass::Bellwarden, Bells), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingChangeTest, "Gloamdelve.Calling.Change", GloamCallingTestsLocal::Flags)
bool FGloamCallingChangeTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	UGloamHero* Hero = Live(NewSave(40));
	TestTrue(TEXT("chosen"), Take(*Hero, EClass::Bellwarden, Bells));
	const int32 Before = Hero->Data().SpellPoints;
	for (int32 Index = 0; Index < 7; ++Index) { TestTrue(TEXT("a point into Deep Toll"), Hero->SpendSpellPoint(ESpell::DeepToll)); }
	for (int32 Index = 0; Index < 3; ++Index) { TestTrue(TEXT("a point into Bell Slam"), Hero->SpendSpellPoint(ESpell::BellSlam)); }
	TestTrue(TEXT("a path at rank 8"), Hero->ChoosePath(ESpell::DeepToll, 2));
	TestEqual(TEXT("it works"), Hero->PathOf(ESpell::DeepToll), 2);

	FGloamLens Glass;
	Glass.Kind = EGloamLens::Swift;
	Glass.Quality = 4;
	TestTrue(TEXT("a lens"), Hero->AddLens(Glass));
	TestTrue(TEXT("goes into a borrowed skill"), Hero->SetLens(ESpell::DeepToll, 0, 0));
	Hero->Change([](FGloamHeroSave& Data)
	{
		Data.Contracts[0] = FGloamContractState();
		Data.Contracts[0].Kind = EGloamContract::ElitesWithSkill;
		Data.Contracts[0].Skill = ESpell::DeepToll;
		Data.Contracts[0].Need = 9;
		Data.Contracts[0].Have = 4;
		return true;
	});

	const int32 Price = 100 + 10 * 40;
	TestEqual(TEXT("the price of a change"), GloamCalling::Cost(Hero->Data()), Price);
	Pay(*Hero, Price - 1);
	TestFalse(TEXT("one filing short"), Take(*Hero, EClass::Bellwarden, OtherBells));
	TestFalse(TEXT("and it says why"), GloamCalling::WhyNot(Hero->Data(), EClass::Bellwarden, OtherBells).IsEmpty());
	Pay(*Hero, Price + 7);
	TestEqual(TEXT("the points that come back"), GloamCalling::PointsBack(Hero->Data(), EClass::Bellwarden, OtherBells), 7);
	TestTrue(TEXT("changed"), Take(*Hero, EClass::Bellwarden, OtherBells));
	TestEqual(TEXT("paid"), Hero->Data().Filings, 7);
	TestEqual(TEXT("the skill that stays keeps its ranks"), Hero->Data().SpellRanks.FindRef(ESpell::BellSlam), 4);
	TestFalse(TEXT("the one that left has none"), Hero->Data().SpellRanks.Contains(ESpell::DeepToll));
	TestEqual(TEXT("and its points are back"), Hero->Data().SpellPoints, Before - 3);
	TestTrue(TEXT("its lens lies in the tray"), Hero->Data().Lenses.Num() == 1 && Hero->Data().Lenses[0].Quality == 4 && !Hero->Data().SetLenses.Contains(ESpell::DeepToll));
	TestEqual(TEXT("its path is remembered"), GloamPaths::Chosen(Hero->Data(), ESpell::DeepToll), 2);
	TestEqual(TEXT("but does nothing"), Hero->PathOf(ESpell::DeepToll), 0);
	TestTrue(TEXT("the contract asks for a skill the hero has"), GloamCalling::Knows(Hero->Data(), Hero->Data().Contracts[0].Skill));
	TestEqual(TEXT("and has not forgotten what was done"), Hero->Data().Contracts[0].Have, 4);

	// Another class altogether, and loading it all again.
	Pay(*Hero, Price);
	TestTrue(TEXT("another class"), Take(*Hero, EClass::Harrier, { ESpell::HoundCall, ESpell::SmokeLamp, ESpell::BarbRain }));
	TestEqual(TEXT("all points are free again"), Hero->Data().SpellPoints, Before);
	UGloamHero* Again = Live(Hero->Data());
	TestEqual(TEXT("loading keeps the points"), Again->Data().SpellPoints, Before);
	TestTrue(TEXT("and the calling"), Again->Data().Calling == EClass::Harrier && Again->Data().SecondButtons == Hero->Data().SecondButtons);
	TestEqual(TEXT("and all ranks"), RanksOf(Again->Data()), RanksOf(Hero->Data()));

	// A tray without room.
	Hero->Change([](FGloamHeroSave& Data)
	{
		FGloamLens Each;
		Each.Kind = EGloamLens::Swift;
		Data.Filings = 100000;
		Data.Lenses.Init(Each, GloamConst::LensTray);
		Data.SetLenses.Add(ESpell::HoundCall).First = Each;
		return true;
	});
	TestFalse(TEXT("no lens is ever lost"), Take(*Hero, EClass::Bellwarden, Bells));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingPointsTest, "Gloamdelve.Calling.Points", GloamCallingTestsLocal::Flags)
bool FGloamCallingPointsTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	TestEqual(TEXT("level 29"), Live(NewSave(29))->Data().SpellPoints, 28);
	TestEqual(TEXT("level 30 gives two"), Live(NewSave(30))->Data().SpellPoints, 30);

	// A hero of an older version at level 50: 49 points until now, 21 more are owed, and only once.
	UGloamHero* Old = Live(NewSave(50));
	TestEqual(TEXT("back pay"), Old->Data().SpellPoints, 49 + 21);
	TestEqual(TEXT("not a second time"), Live(Old->Data())->Data().SpellPoints, 49 + 21);
	FGloamHeroSave Absurd = NewSave(50);
	Absurd.PointsGivenTo = -7;
	TestEqual(TEXT("nor with a bad number"), Live(Absurd)->Data().SpellPoints, 70);
	Absurd.PointsGivenTo = MAX_int32;
	TestEqual(TEXT("in either direction"), Live(Absurd)->Data().SpellPoints, 70);

	// Rising by itself gives the same as loading.
	UGloamHero* Hero = Live(NewSave(28));
	for (int32 Level = 28; Level < 33; ++Level) { Hero->AddXp(GloamRules::XpToNext(Hero->Data().Level) * 1.0001f); }
	TestEqual(TEXT("five levels"), Hero->Data().Level, 33);
	TestEqual(TEXT("with two points from 30 on"), Hero->Data().SpellPoints, 32 + 4);
	TestEqual(TEXT("loading agrees"), Live(Hero->Data())->Data().SpellPoints, 36);

	// Ranks of a borrowed skill end at 15.
	UGloamHero* Rich = Live(NewSave(60));
	TestTrue(TEXT("chosen"), Take(*Rich, EClass::Bellwarden, Bells));
	const int32 All = Rich->Data().SpellPoints;
	int32 Spent = 0;
	while (Rich->SpendSpellPoint(ESpell::BellSlam) && Spent < 100) { ++Spent; }
	TestEqual(TEXT("fourteen points from rank 1"), Spent, 14);
	TestEqual(TEXT("to rank 15"), Rich->Data().SpellRanks.FindRef(ESpell::BellSlam), 15);
	TestFalse(TEXT("a stranger takes no points"), Rich->SpendSpellPoint(ESpell::BrassGuard));
	TestTrue(TEXT("an own one goes on"), Rich->SpendSpellPoint(ESpell::GlassLance));

	Pay(*Rich, 100000);
	TestTrue(TEXT("all taken back"), Rich->RefundAll());
	TestEqual(TEXT("every point"), Rich->Data().SpellPoints, All);
	TestEqual(TEXT("the gift stays"), Rich->Data().SpellRanks.FindRef(ESpell::BellSlam), 1);
	TestTrue(TEXT("and so does the calling"), Rich->Data().Calling == EClass::Bellwarden);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingNumbersTest, "Gloamdelve.Calling.Numbers", GloamCallingTestsLocal::Flags)
bool FGloamCallingNumbersTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	for (const GloamCalling::FPair& Row : GloamCalling::Pairs())
	{
		FGloamHeroSave Data = NewSave(40, Row.First);
		Data.Calling = Row.Second;
		for (const ESpell Spell : GloamCalling::Lends(Row.Second))
		{
			Data.SecondButtons = { Spell, ESpell::None, ESpell::None };
			const FString Label = Row.Name.ToString() + TEXT(", ") + StaticEnum<ESpell>()->GetNameStringByValue(static_cast<int64>(Spell));
			const FGloamSpellNumbers Plain = GloamRules::SpellNumbers(Spell, 9);
			FGloamLensEffect Effect;
			const FGloamSpellNumbers Lent = GloamRules::Tuned(Data, Spell, 9, &Effect);
			TestEqual(Label + TEXT(": cost"), Lent.Mana, Plain.Mana * (Plain.Mana > 0.f ? Row.Gauge : GloamCalling::GiveShare), 0.001f);
			const float Share = Spell == ESpell::LensWard ? 1.f : Row.Damage;
			TestEqual(Label + TEXT(": damage"), Lent.Damage, Plain.Damage * Share, 0.001f);
			TestEqual(Label + TEXT(": all else as it was"), Lent.Cooldown, Plain.Cooldown, 0.001f);
		}
		const ESpell Own = GloamCalling::Lends(Row.First)[0];
		TestEqual(TEXT("own skills are not touched"), GloamRules::Tuned(Data, Own, 9).Damage, GloamRules::SpellNumbers(Own, 9).Damage, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingRepairTest, "Gloamdelve.Calling.Repair", GloamCallingTestsLocal::Flags)
bool FGloamCallingRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	{
		const UGloamHero* Old = Live(NewSave(12));
		TestTrue(TEXT("an old hero has no second calling"), Old->Data().Calling == EClass::Count && Old->Data().SecondButtons.Num() == GloamCalling::Places);
	}
	{
		FGloamHeroSave Data = NewSave(12);
		Data.Calling = EClass::Harrier;
		Data.SecondButtons = { ESpell::HoundCall, ESpell::FanVolley, ESpell::ReelSnare };
		TestTrue(TEXT("nobody has one below level 30"), Live(Data)->Data().Calling == EClass::Count);
	}
	{
		FGloamHeroSave Data = NewSave(45);
		Data.Calling = EClass::Wizard;
		TestTrue(TEXT("the own class is no second one"), Live(Data)->Data().Calling == EClass::Count);
		Data.Calling = static_cast<EClass>(200);
		TestTrue(TEXT("nor is an unknown one"), Live(Data)->Data().Calling == EClass::Count);
	}
	{
		// Two great ones, a stranger, one twice and one too many; a rank far too high and one in a skill nobody lent.
		FGloamHeroSave Data = NewSave(45);
		Data.Calling = EClass::Bellwarden;
		Data.SecondButtons = { ESpell::DeepToll, ESpell::FaultLine, ESpell::HoundCall, ESpell::DeepToll };
		Data.SpellRanks.Add(ESpell::DeepToll, 400);
		Data.SpellRanks.Add(ESpell::HoundCall, 9);
		const UGloamHero* Hero = Live(Data);
		const TArray<ESpell>& Three = Hero->Data().SecondButtons;
		TestEqual(TEXT("three buttons"), Three.Num(), 3);
		TestTrue(TEXT("the sound one stays where it was"), Three[0] == ESpell::DeepToll);
		int32 Great = 0;
		for (int32 Index = 0; Index < Three.Num(); ++Index)
		{
			TestTrue(TEXT("each is lent"), GloamCalling::Lends(EClass::Bellwarden).Contains(Three[Index]));
			TestEqual(TEXT("each once"), Three.Find(Three[Index]), Index);
			Great += GloamCalling::IsGreat(Three[Index]) ? 1 : 0;
			TestTrue(TEXT("each at rank 1 or more"), Hero->Data().SpellRanks.FindRef(Three[Index]) >= 1);
		}
		TestEqual(TEXT("one great one"), Great, 1);
		TestEqual(TEXT("no rank above 15"), Hero->Data().SpellRanks.FindRef(ESpell::DeepToll), 15);
		TestFalse(TEXT("no rank in a stranger"), Hero->Data().SpellRanks.Contains(ESpell::HoundCall));
		TestEqual(TEXT("the points add up"), Hero->Data().SpellPoints + 14, GloamCalling::SpellPointsFor(Hero->Data()));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCallingPathsTest, "Gloamdelve.Calling.Paths", GloamCallingTestsLocal::Flags)
bool FGloamCallingPathsTest::RunTest(const FString& Parameters)
{
	using namespace GloamCallingTestsLocal;
	UGloamHero* Hero = Live(NewSave(20));
	const ESpell Lance = ESpell::GlassLance;
	while (Hero->Data().SpellRanks.FindRef(Lance) < 5 && Hero->SpendSpellPoint(Lance)) {}
	TestEqual(TEXT("rank five"), Hero->Data().SpellRanks.FindRef(Lance), 5);
	TestFalse(TEXT("not open yet"), GloamPaths::IsOpen(Hero->Data(), Lance));
	TestFalse(TEXT("which is said"), GloamPaths::WhyNot(Hero->Data(), Lance, 1, true).IsEmpty());
	TestTrue(TEXT("rank six"), Hero->SpendSpellPoint(Lance));
	TestTrue(TEXT("opens it, and it waits"), GloamPaths::IsOpen(Hero->Data(), Lance) && GloamPaths::IsWaiting(Hero->Data(), Lance));
	TestTrue(TEXT("the first choice is free anywhere"), GloamPaths::WhyNot(Hero->Data(), Lance, 1, false).IsEmpty());
	TestTrue(TEXT("taken"), Hero->ChoosePath(Lance, 1));
	TestEqual(TEXT("it works"), Hero->PathOf(Lance), 1);
	TestFalse(TEXT("no longer waiting"), GloamPaths::IsWaiting(Hero->Data(), Lance));
	TestFalse(TEXT("a change is not possible below"), GloamPaths::WhyNot(Hero->Data(), Lance, 2, false).IsEmpty());
	TestTrue(TEXT("but at the Mooring"), GloamPaths::WhyNot(Hero->Data(), Lance, 2, true).IsEmpty());

	TestEqual(TEXT("it is saved"), Live(Hero->Data())->PathOf(Lance), 1);
	Pay(*Hero, 100000);
	TestTrue(TEXT("all points taken back"), Hero->RefundAll());
	TestEqual(TEXT("the path sleeps"), Hero->PathOf(Lance), 0);
	TestEqual(TEXT("and is not forgotten"), GloamPaths::Chosen(Hero->Data(), Lance), 1);
	while (Hero->Data().SpellRanks.FindRef(Lance) < 6 && Hero->SpendSpellPoint(Lance)) {}
	TestEqual(TEXT("it wakes at rank six"), Hero->PathOf(Lance), 1);

	FGloamHeroSave Data = Hero->Data();
	Data.Paths.Add(ESpell::TidalRing, 9);
	Data.Paths.Add(ESpell::StillPool, -1);
	Data.Paths.Add(ESpell::None, 1);
	Data.Paths.Add(ESpell::DeepToll, 2);
	const UGloamHero* Mended = Live(Data);
	TestFalse(TEXT("no path nine"), Mended->Data().Paths.Contains(ESpell::TidalRing));
	TestFalse(TEXT("none below zero"), Mended->Data().Paths.Contains(ESpell::StillPool));
	TestFalse(TEXT("none for nothing"), Mended->Data().Paths.Contains(ESpell::None));
	TestEqual(TEXT("the path of a skill that was lent once stays"), GloamPaths::Chosen(Mended->Data(), ESpell::DeepToll), 2);
	return true;
}

#endif
