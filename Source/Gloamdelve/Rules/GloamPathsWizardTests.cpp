// The arithmetic of the Wizard's paths: Gloamdelve.Paths.Wizard. It needs no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Paths.Wizard; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamPathsWizard.h"
#include "Rules/GloamPathRowsWizard.h"

namespace GloamPathsWizardTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	// Good and bad case of each path, as part 7.1 of the design asks.
	struct FCases
	{
		const TCHAR* Id;
		EGloamSpell Spell;
		int32 Path;
		EGloamWizardCase Good;
		EGloamWizardCase Bad;
	};

	const FCases Table[] =
	{
		{ TEXT("WaxSeals"),       EGloamSpell::LampDart,     1, EGloamWizardCase::One,  EGloamWizardCase::Ring },
		{ TEXT("MothKeeping"),    EGloamSpell::LampDart,     2, EGloamWizardCase::One,  EGloamWizardCase::Line },
		{ TEXT("StandingWave"),   EGloamSpell::TidalRing,    1, EGloamWizardCase::Ring, EGloamWizardCase::Line },
		{ TEXT("Breaker"),        EGloamSpell::TidalRing,    2, EGloamWizardCase::One,  EGloamWizardCase::Ring },
		{ TEXT("TiedLine"),       EGloamSpell::VoltTether,   1, EGloamWizardCase::Line, EGloamWizardCase::Ring },
		{ TEXT("Homeward"),       EGloamSpell::VoltTether,   2, EGloamWizardCase::Ring, EGloamWizardCase::One },
		{ TEXT("DeepWater"),      EGloamSpell::StillPool,    1, EGloamWizardCase::One,  EGloamWizardCase::Ring },
		{ TEXT("Shallows"),       EGloamSpell::StillPool,    2, EGloamWizardCase::Ring, EGloamWizardCase::One },
		{ TEXT("HungStar"),       EGloamSpell::Lodestar,     1, EGloamWizardCase::Line, EGloamWizardCase::One },
		{ TEXT("StarRain"),       EGloamSpell::Lodestar,     2, EGloamWizardCase::One,  EGloamWizardCase::Ring },
		{ TEXT("BreathingOrbit"), EGloamSpell::LittleOrrery, 1, EGloamWizardCase::One,  EGloamWizardCase::Ring },
		{ TEXT("AppointedMoons"), EGloamSpell::LittleOrrery, 2, EGloamWizardCase::Line, EGloamWizardCase::Ring },
	};

	float Average(EGloamSpell Spell, int32 Path, int32 Rank)
	{
		float Sum = 0.f;
		for (int32 Case = 0; Case < static_cast<int32>(EGloamWizardCase::Count); ++Case)
		{
			Sum += GloamWizardWays::Worth(Spell, Path, Rank, static_cast<EGloamWizardCase>(Case));
		}
		return Sum / static_cast<float>(EGloamWizardCase::Count);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsWizardTest, "Gloamdelve.Paths.Wizard", GloamPathsWizardTestsLocal::Flags)
bool FGloamPathsWizardTest::RunTest(const FString& Parameters)
{
	using namespace GloamPathsWizardTestsLocal;

	// All of them are in the shared table, with a class that exists.
	const TCHAR* const Wards[] = { TEXT("StandingPane"), TEXT("BrittleWard") };
	for (int32 Path = 1; Path <= 2; ++Path)
	{
		TestTrue(TEXT("Lens Ward has both paths"), GloamPaths::Row(EGloamSpell::LensWard, Path).Id == FName(Wards[Path - 1]));
		TestNotNull(TEXT("and their classes"), GloamWizardPaths::ClassFor(FName(Wards[Path - 1])));
	}
	for (const FCases& Each : Table)
	{
		const FName Id(Each.Id);
		TestTrue(FString::Printf(TEXT("%s is in the table"), Each.Id), GloamPaths::Row(Each.Spell, Each.Path).Id == Id);
		const UClass* Kind = GloamWizardPaths::ClassFor(Id);
		TestTrue(FString::Printf(TEXT("%s has a class"), Each.Id), Kind && !Kind->HasAnyClassFlags(CLASS_Abstract));
	}
	TestNull(TEXT("the path of another skill is not ours"), GloamWizardPaths::ClassFor(FName(TEXT("HeldLight"))));

	// Part 7.1: 5% to 30% better in its good case, never less than half in its bad one, both paths of a skill within 15%.
	for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank + 5; ++Rank)
	{
		for (const FCases& Each : Table)
		{
			const float Good = GloamWizardWays::Worth(Each.Spell, Each.Path, Rank, Each.Good);
			const float Bad = GloamWizardWays::Worth(Each.Spell, Each.Path, Rank, Each.Bad);
			const FString Name = FString::Printf(TEXT("%s at rank %d (good %.3f, bad %.3f)"), Each.Id, Rank, Good, Bad);
			TestTrue(Name + TEXT(": good enough"), Good >= 1.05f);
			TestTrue(Name + TEXT(": not too good"), Good <= 1.301f);
			TestTrue(Name + TEXT(": never less than half"), Bad >= 0.5f);
			for (int32 Case = 0; Case < static_cast<int32>(EGloamWizardCase::Count); ++Case)
			{
				const float Any = GloamWizardWays::Worth(Each.Spell, Each.Path, Rank, static_cast<EGloamWizardCase>(Case));
				TestTrue(Name + TEXT(": within the band in every case"), Any >= 0.5f && Any <= 1.301f);
			}
			if (Rank == 6 || Rank == 10 || Rank == 20)
			{
				AddInfo(Name);
			}
		}
		for (const EGloamSpell Spell : { EGloamSpell::LampDart, EGloamSpell::TidalRing, EGloamSpell::VoltTether, EGloamSpell::StillPool,
			EGloamSpell::Lodestar, EGloamSpell::LittleOrrery })
		{
			const float One = Average(Spell, 1, Rank);
			const float Two = Average(Spell, 2, Rank);
			TestTrue(FString::Printf(TEXT("%s at rank %d: both paths are worth about the same (%.3f, %.3f)"), *GloamRules::Spell(Spell).Name.ToString(), Rank, One, Two),
				FMath::Abs(One - Two) <= 0.15f);
		}
	}

	// The wards, which do no harm by themselves. In old wards: what each takes when all of it is used, and when little is.
	const FGloamWizardWay Pane = GloamWizardWays::Of(TEXT("StandingPane"), 6);
	TestTrue(TEXT("pane and own ward together are worth a little more than the old ward"), Pane.Main + Pane.Side >= 1.05f && Pane.Main + Pane.Side <= 1.35f);
	const FGloamWizardWay Brittle = GloamWizardWays::Of(TEXT("BrittleWard"), 6);
	TestTrue(TEXT("a brittle ward is at least half of the old one"), Brittle.Side >= 0.5f && Brittle.Side < 1.f);
	TestTrue(TEXT("its burst grows with what it took"), GloamWizardWays::BurstShare(Brittle, 0.f) < GloamWizardWays::BurstShare(Brittle, 0.5f)
		&& GloamWizardWays::BurstShare(Brittle, 0.5f) < GloamWizardWays::BurstShare(Brittle, 1.f));
	TestEqual(TEXT("and no further"), GloamWizardWays::BurstShare(Brittle, 3.f), Brittle.High, 0.001f);
	const FGloamWizardWay Old = GloamWizardWays::Of(TEXT("BrittleWard"), 20);
	TestTrue(TEXT("and stays under one star of the same rank"), Old.High < GloamRules::SpellNumbers(EGloamSpell::Lodestar, 20).Damage);

	// Hung Star: dropping it at once is a loss, and waiting beyond its growth gains nothing.
	const FGloamWizardWay Star = GloamWizardWays::Of(TEXT("HungStar"), 10);
	TestEqual(TEXT("at once"), GloamWizardWays::StarShare(Star, 0.f), Star.Side, 0.001f);
	TestTrue(TEXT("it grows"), GloamWizardWays::StarShare(Star, 1.f) < GloamWizardWays::StarShare(Star, 2.f));
	TestEqual(TEXT("and is full"), GloamWizardWays::StarShare(Star, Star.Rest), Star.Main, 0.001f);
	TestEqual(TEXT("and no more"), GloamWizardWays::StarShare(Star, 60.f), Star.Main, 0.001f);
	TestTrue(TEXT("its place grows too"), GloamWizardWays::StarReach(Star, Star.Rest) > GloamWizardWays::StarReach(Star, 0.f));

	// The row of Wax Seals makes the old dart weaker, and mana still comes back.
	const FGloamSpellNumbers Dart = GloamRules::SpellNumbers(EGloamSpell::LampDart, 10);
	const FGloamSpellNumbers Wax = GloamPaths::Shape(GloamPaths::Row(EGloamSpell::LampDart, 1), Dart);
	TestEqual(TEXT("the dart itself"), Wax.Damage, Dart.Damage * GloamWizardWays::Of(TEXT("WaxSeals"), 10).Main, 0.001f);
	TestEqual(TEXT("mana as today"), Wax.Mana, Dart.Mana, 0.001f);
	TestTrue(TEXT("no fourth dart that bursts"), Wax.Radius <= 0.f);

	// Lenses with nothing to work on.
	TestFalse(TEXT("nothing to widen on the way home"), GloamWizardWays::LensWorks(TEXT("Homeward"), EGloamLens::Broad));
	TestFalse(TEXT("a wave cannot be split"), GloamWizardWays::LensWorks(TEXT("Breaker"), EGloamLens::Split));
	TestTrue(TEXT("one more moon"), GloamWizardWays::LensWorks(TEXT("AppointedMoons"), EGloamLens::Split));
	TestTrue(TEXT("Swift works on all"), GloamWizardWays::LensWorks(TEXT("StandingPane"), EGloamLens::Swift));
	return true;
}

#endif
