// Automation tests of the Clockwright's paths. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Paths.Wright; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamPathSkills.h"
#include "Rules/GloamPathsWright.h"

namespace GloamPathsWrightTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWrightTableTest, "Gloamdelve.Paths.Wright.Table", GloamPathsWrightTestsLocal::Flags)
bool FGloamPathsWrightTableTest::RunTest(const FString& Parameters)
{
	TSet<UClass*> Kinds;
	for (const EGloamSpell Spell : GloamPathsWright::Skills())
	{
		TestTrue(TEXT("it is a skill of the Clockwright"), GloamRules::Spell(Spell).HeroClass == EGloamHeroClass::Clockwright);
		for (int32 Path = 1; Path <= 2; ++Path)
		{
			const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
			const FString Name = Row.Id.ToString();
			TestEqual(Name + TEXT(": is in the shared table"), Row.Path, Path);
			UClass* Kind = UGloamPathBook::ClassFor(Row.Id);
			TestNotNull(Name + TEXT(": has a class"), Kind);
			bool bTwice = false;
			Kinds.Add(Kind, &bTwice);
			TestFalse(Name + TEXT(": the class is its own"), bTwice);
			const FGloamSpellNumbers Old = GloamRules::SpellNumbers(Spell, 8);
			const FGloamSpellNumbers Same = GloamPaths::Shape(Row, Old);
			TestTrue(Name + TEXT(": lenses and cost stay those of the skill"), Same.Damage == Old.Damage && Same.Mana == Old.Mana && Same.Cooldown == Old.Cooldown);
		}
	}
	return true;
}

// Part 7.1 of the design: 5% to 30% better than the old skill in the good case, not under half of it in the bad one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWrightBalanceTest, "Gloamdelve.Paths.Wright.Balance", GloamPathsWrightTestsLocal::Flags)
bool FGloamPathsWrightBalanceTest::RunTest(const FString& Parameters)
{
	for (const EGloamSpell Spell : GloamPathsWright::Skills())
	{
		for (int32 Path = 1; Path <= 2; ++Path)
		{
			const FString Name = GloamPaths::Row(Spell, Path).Id.ToString();
			float Least = 100.f;
			float Most = -100.f;
			float Worst = 100.f;
			for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank; ++Rank)
			{
				const float Good = GloamPathsWright::Bout(Spell, Path, Rank, true).Share();
				Least = FMath::Min(Least, Good);
				Most = FMath::Max(Most, Good);
				Worst = FMath::Min(Worst, GloamPathsWright::Bout(Spell, Path, Rank, false).Share());
			}
			AddInfo(FString::Printf(TEXT("%s: %+.0f%% to %+.0f%% (%s), at worst %+.0f%% (%s)"), *Name, Least * 100.f, Most * 100.f,
				GloamPathsWright::CaseOf(Spell, Path, true), Worst * 100.f, GloamPathsWright::CaseOf(Spell, Path, false)));
			TestTrue(Name + TEXT(": the good case is worth a choice"), Least >= 0.05f);
			TestTrue(Name + TEXT(": the good case is not too good"), Most <= 0.30f);
			TestTrue(Name + TEXT(": the bad case is no waste"), Worst >= -0.50f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWrightNumbersTest, "Gloamdelve.Paths.Wright.Numbers", GloamPathsWrightTestsLocal::Flags)
bool FGloamPathsWrightNumbersTest::RunTest(const FString& Parameters)
{
	using namespace GloamPathsWright;
	TestTrue(TEXT("a jar is worth more the longer it stood"), JarShare(JarFull, 0) > JarShare(3.f, 0) && JarShare(3.f, 0) > JarShare(0.f, 0));
	TestEqual(TEXT("the third line comes at rank 12"), BeltLines(6), 3);
	TestEqual(TEXT("and not before"), BeltLines(5), 2);
	TestTrue(TEXT("no machine works at more than three times its rate"), TurnRate <= 3.f);
	TestTrue(TEXT("one blow is never more than sixty weapon damage"),
		JarShare(JarFull + 4.f, MostGrowth) * GloamRules::SpellNumbers(EGloamSpell::CoilPost, GloamConst::MaxRank).Damage < 60.f);
	return true;
}

#endif
