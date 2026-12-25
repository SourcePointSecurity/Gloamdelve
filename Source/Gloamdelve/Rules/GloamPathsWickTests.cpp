// Automation tests of the Wickblade's paths. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Paths.Wick; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamPathSkills.h"
#include "Hero/GloamWickPaths.h"
#include "Rules/GloamPathsWick.h"

namespace GloamPathsWickTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	const EGloamSpell Skills[] = { EGloamSpell::WickCut, EGloamSpell::FlickerStep, EGloamSpell::LampToss, EGloamSpell::HeelTurn,
		EGloamSpell::GutterOut, EGloamSpell::HookAndPull, EGloamSpell::ThousandWicks, EGloamSpell::LastLight };

	const TCHAR* const Cases[] = { TEXT("one large foe"), TEXT("eight around"), TEXT("six in a passage") };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWickTableTest, "Gloamdelve.Paths.Wick.Table", GloamPathsWickTestsLocal::Flags)
bool FGloamPathsWickTableTest::RunTest(const FString& Parameters)
{
	TSet<UClass*> Kinds;
	for (const EGloamSpell Spell : GloamPathsWickTestsLocal::Skills)
	{
		TestTrue(TEXT("it is a skill of the Wickblade"), GloamRules::Spell(Spell).HeroClass == EGloamHeroClass::Wickblade);
		for (int32 Path = 1; Path <= 2; ++Path)
		{
			const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
			const FString Name = Row.Id.ToString();
			TestEqual(Name + TEXT(": is in the shared table"), Row.Path, Path);
			TestTrue(Name + TEXT(": has numbers"), GloamWickWays::Of(Row.Id, 6).Main > 0.f);
			UClass* Kind = UGloamPathBook::ClassFor(Row.Id);
			if (!TestNotNull(Name + TEXT(": has a class"), Kind))
			{
				continue;
			}
			TestTrue(Name + TEXT(": the kit knows the class"), Kind->IsChildOf(UGloamWickPath::StaticClass()));
			bool bTwice = false;
			Kinds.Add(Kind, &bTwice);
			TestFalse(Name + TEXT(": the class is its own"), bTwice);
		}
	}
	return true;
}

// Part 7.1 of the design: 5% to 30% better than the old skill in the good case, never under half of it, and the two paths of a
// skill within 15% of each other on average. A rule of thumb on both sides, so a few points of rounding are allowed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWickBandTest, "Gloamdelve.Paths.Wick.Band", GloamPathsWickTestsLocal::Flags)
bool FGloamPathsWickBandTest::RunTest(const FString& Parameters)
{
	constexpr int32 Cases = static_cast<int32>(EGloamWickCase::Count);
	for (const EGloamSpell Spell : GloamPathsWickTestsLocal::Skills)
	{
		float Least[2] = { 100.f, 100.f };
		float Most[2] = { 0.f, 0.f };
		float Worst[2] = { 100.f, 100.f };
		int32 Good[2] = {};
		int32 Bad[2] = {};
		float Apart = 0.f;
		for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank; ++Rank)
		{
			float Average[2] = {};
			for (int32 Index = 0; Index < 2; ++Index)
			{
				float Top = 0.f;
				for (int32 Case = 0; Case < Cases; ++Case)
				{
					const float Now = GloamWickWays::Worth(Spell, Index + 1, Rank, static_cast<EGloamWickCase>(Case));
					Average[Index] += Now / Cases;
					if (Now > Top)
					{
						Top = Now;
						Good[Index] = Case;
					}
					if (Now < Worst[Index])
					{
						Worst[Index] = Now;
						Bad[Index] = Case;
					}
				}
				Least[Index] = FMath::Min(Least[Index], Top);
				Most[Index] = FMath::Max(Most[Index], Top);
			}
			Apart = FMath::Max(Apart, FMath::Abs(Average[0] - Average[1]));
		}
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const FString Name = GloamPaths::Row(Spell, Index + 1).Id.ToString();
			AddInfo(FString::Printf(TEXT("%s: %.2f to %.2f of the old skill (%s), at worst %.2f (%s)"), *Name, Least[Index], Most[Index],
				GloamPathsWickTestsLocal::Cases[Good[Index]], Worst[Index], GloamPathsWickTestsLocal::Cases[Bad[Index]]));
			TestTrue(Name + TEXT(": the good case is worth a choice"), Least[Index] >= 1.04f);
			TestTrue(Name + TEXT(": the good case is not too good"), Most[Index] <= 1.31f);
			TestTrue(Name + TEXT(": the bad case is no waste"), Worst[Index] >= 0.5f);
		}
		TestTrue(FString::Printf(TEXT("%s: the two paths are worth about the same"), *GloamRules::Spell(Spell).Name.ToString()), Apart <= 0.15f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWickLineTest, "Gloamdelve.Paths.Wick.Line", GloamPathsWickTestsLocal::Flags)
bool FGloamPathsWickLineTest::RunTest(const FString& Parameters)
{
	const FVector Spot(500.0, 0.0, 0.0);
	TArray<FVector> There;
	for (int32 Step = 0; Step <= 40; ++Step)
	{
		There.Add(FVector(25.0 * Step, 0.0, 0.0));
	}
	TArray<FVector> Back = There;
	for (int32 Step = 40; Step >= 0; --Step)
	{
		Back.Add(FVector(25.0 * Step, 40.0, 0.0));
	}
	TestEqual(TEXT("once past is once"), GloamWickWays::Passes(There, Spot, 125.f), 1);
	TestEqual(TEXT("there and back is twice"), GloamWickWays::Passes(Back, Spot, 125.f), 2);
	TestEqual(TEXT("far away is not at all"), GloamWickWays::Passes(There, Spot + FVector(0.0, 300.0, 0.0), 125.f), 0);
	TArray<FVector> Small;
	for (int32 Step = 0; Step <= 60; ++Step)
	{
		Small.Add(Spot + FRotator(0.0, 30.0 * Step, 0.0).Vector() * 100.0);
	}
	TestEqual(TEXT("running round him close by counts once"), GloamWickWays::Passes(Small, Spot, 125.f), 1);

	const FGloamWickWay Way = GloamWickWays::Of(FName(TEXT("OneLongLine")), GloamConst::MaxRank);
	for (int32 Foes = 1; Foes < 10; ++Foes)
	{
		TestTrue(TEXT("one more foe: less for each"), GloamWickWays::LineShare(Way, Foes + 1) < GloamWickWays::LineShare(Way, Foes));
		TestTrue(TEXT("and more for all together"), GloamWickWays::LineShare(Way, Foes + 1) * (Foes + 1) > GloamWickWays::LineShare(Way, Foes) * Foes);
	}
	return true;
}

#endif
