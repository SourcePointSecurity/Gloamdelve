// Automation tests of the skill paths (trial of round four). They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Trial.Paths; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamPathSkills.h"
#include "Rules/GloamPaths.h"

namespace GloamPathsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsTableTest, "Gloamdelve.Trial.Paths.Table", GloamPathsTestsLocal::Flags)
bool FGloamPathsTableTest::RunTest(const FString& Parameters)
{
	TSet<FName> Ids;
	TestTrue(TEXT("there are paths"), GloamPaths::All().Num() > 0);
	for (const FGloamPathInfo& Each : GloamPaths::All())
	{
		const FString Name = Each.Id.ToString();
		bool bTwice = false;
		Ids.Add(Each.Id, &bTwice);
		TestFalse(Name + TEXT(": the id is its own"), bTwice);
		TestTrue(Name + TEXT(": belongs to a skill"), Each.Spell != EGloamSpell::None);
		TestTrue(Name + TEXT(": is path 1 or 2"), Each.Path == 1 || Each.Path == 2);
		TestFalse(Name + TEXT(": has a name"), Each.Name.IsEmpty());
		TestFalse(Name + TEXT(": has a blurb"), Each.Blurb.IsEmpty());
		TestNotNull(Name + TEXT(": has a class"), UGloamPathBook::ClassFor(Each.Id));
		TestTrue(Name + TEXT(": is found"), GloamPaths::Row(Each.Spell, Each.Path).Id == Each.Id);
	}
	for (const EGloamSpell Spell : GloamPaths::Skills())
	{
		TestTrue(TEXT("both paths are there"), GloamPaths::Row(Spell, 1).Path == 1 && GloamPaths::Row(Spell, 2).Path == 2);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsChoiceTest, "Gloamdelve.Trial.Paths.Choice", GloamPathsTestsLocal::Flags)
bool FGloamPathsChoiceTest::RunTest(const FString& Parameters)
{
	FGloamHeroSave Who;
	TestEqual(TEXT("the old skill at first"), GloamPaths::Chosen(Who, EGloamSpell::GlassLance), 0);
	TestTrue(TEXT("path two"), GloamPaths::Choose(Who, EGloamSpell::GlassLance, 2));
	TestEqual(TEXT("is kept"), GloamPaths::Chosen(Who, EGloamSpell::GlassLance), 2);
	TestFalse(TEXT("there is no path three"), GloamPaths::Choose(Who, EGloamSpell::GlassLance, 3));
	TestFalse(TEXT("nor one below zero"), GloamPaths::Choose(Who, EGloamSpell::GlassLance, -1));
	TestEqual(TEXT("a wrong choice changes nothing"), GloamPaths::Chosen(Who, EGloamSpell::GlassLance), 2);
	TestFalse(TEXT("a skill without paths refuses"), GloamPaths::Choose(Who, EGloamSpell::None, 1));
	TestTrue(TEXT("back to the old one"), GloamPaths::Choose(Who, EGloamSpell::GlassLance, 0));
	TestEqual(TEXT("the old skill again"), GloamPaths::Chosen(Who, EGloamSpell::GlassLance), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsShapeTest, "Gloamdelve.Trial.Paths.Shape", GloamPathsTestsLocal::Flags)
bool FGloamPathsShapeTest::RunTest(const FString& Parameters)
{
	const FGloamSpellNumbers Old = GloamRules::SpellNumbers(EGloamSpell::GlassLance, 6);
	const FGloamSpellNumbers Same = GloamPaths::Shape(GloamPaths::Row(EGloamSpell::GlassLance, 0), Old);
	TestTrue(TEXT("no path, no change"), Same.Damage == Old.Damage && Same.Mana == Old.Mana && Same.Cooldown == Old.Cooldown
		&& Same.Range == Old.Range && Same.Radius == Old.Radius && Same.Seconds == Old.Seconds && Same.Count == Old.Count);

	// Whatever a lens does to the old skill it does to the path.
	FGloamSpellNumbers Lensed = Old;
	Lensed.Damage *= 1.3f;
	Lensed.Mana *= 0.7f;
	Lensed.Radius *= 1.4f;
	for (int32 Path = 1; Path <= 2; ++Path)
	{
		const FGloamPathInfo& Row = GloamPaths::Row(EGloamSpell::GlassLance, Path);
		const FGloamSpellNumbers Plain = GloamPaths::Shape(Row, Old);
		const FGloamSpellNumbers With = GloamPaths::Shape(Row, Lensed);
		TestEqual(TEXT("damage lens"), With.Damage, Plain.Damage * 1.3f, 0.001f);
		TestEqual(TEXT("mana lens"), With.Mana, Plain.Mana * 0.7f, 0.001f);
		TestEqual(TEXT("area lens"), With.Radius, Plain.Radius * 1.4f, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsBurstTest, "Gloamdelve.Trial.Paths.Burst", GloamPathsTestsLocal::Flags)
bool FGloamPathsBurstTest::RunTest(const FString& Parameters)
{
	const FGloamPathNumbers& Numbers = GloamPaths::Row(EGloamSpell::GlassLance, 2).Numbers;
	TestEqual(TEXT("just set"), GloamPaths::BurstShare(Numbers, 0.f), Numbers.Low, 0.0001f);
	TestTrue(TEXT("grows"), GloamPaths::BurstShare(Numbers, 0.6f) > GloamPaths::BurstShare(Numbers, 0.3f));
	TestEqual(TEXT("at its limit"), GloamPaths::BurstShare(Numbers, 1.f), Numbers.High, 0.0001f);
	TestEqual(TEXT("and no further"), GloamPaths::BurstShare(Numbers, 5.f), Numbers.High, 0.0001f);
	TestTrue(TEXT("a quick second press is worth less than one old lance"), Numbers.First + Numbers.Low < 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsBendTest, "Gloamdelve.Trial.Paths.Bend", GloamPathsTestsLocal::Flags)
bool FGloamPathsBendTest::RunTest(const FString& Parameters)
{
	const FGloamPathNumbers& Numbers = GloamPaths::Row(EGloamSpell::GlassLance, 1).Numbers;
	float Yaws[4] = { 170.f, 170.f, 170.f, 170.f };
	constexpr float Frame = 1.f / 60.f;
	const float Goal = -130.f;                                 // sixty degrees on, over the seam at 180
	UGloamHeldLight::Bend(Yaws, Goal, Numbers.Near, Numbers.Far, Frame);
	TestTrue(TEXT("it bends slowly"), FMath::Abs(FMath::FindDeltaAngleDegrees(170.f, Yaws[0])) <= Numbers.Near * Frame + 0.01f);
	TestTrue(TEXT("the short way round"), FMath::FindDeltaAngleDegrees(170.f, Yaws[0]) > 0.f);
	for (int32 Step = 0; Step < 14; ++Step)
	{
		UGloamHeldLight::Bend(Yaws, Goal, Numbers.Near, Numbers.Far, Frame);
	}
	TestTrue(TEXT("the far end trails"), FMath::Abs(FMath::FindDeltaAngleDegrees(Yaws[3], Goal)) > FMath::Abs(FMath::FindDeltaAngleDegrees(Yaws[0], Goal)) + 5.f);
	for (int32 Step = 0; Step < 180; ++Step)
	{
		UGloamHeldLight::Bend(Yaws, Goal, Numbers.Near, Numbers.Far, Frame);
	}
	for (const float Yaw : Yaws)
	{
		TestEqual(TEXT("three seconds later it is straight again"), FMath::FindDeltaAngleDegrees(Yaw, Goal), 0.f, 0.1f);
	}
	return true;
}

// Both paths within 15% of the old skill over ten seconds against one foe, at every rank, with quicker casts, shorter
// cooldowns and a Swift lens. At rank 6 without gear, in old lances: old 10 x 1. Path one 40 beats x 1.02 / 4 = 10.2.
// Path two 6 x 0.40 when it sticks + 5 bursts x 1.45 = 9.65.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPathsBalanceTest, "Gloamdelve.Trial.Paths.Balance", GloamPathsTestsLocal::Flags)
bool FGloamPathsBalanceTest::RunTest(const FString& Parameters)
{
	for (const EGloamSpell Spell : GloamPaths::Skills())
	{
		AddInfo(GloamPaths::Sums(Spell, GloamPaths::FirstRank));
	}
	const EGloamSpell Spell = EGloamSpell::GlassLance;
	const float Scales[] = { 1.f, 0.9f, 0.8f, 0.7f, 0.6f };
	const float Rates[] = { 1.f, 1.25f, 1.5f };
	const float Swifts[] = { 1.f, 0.9f, 0.78f };
	for (int32 Path = 1; Path <= 2; ++Path)
	{
		float Least = 100.f;
		float Most = 0.f;
		for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank + 5; ++Rank)
		{
			for (const float Scale : Scales)
			{
				for (const float Rate : Rates)
				{
					for (const float Swift : Swifts)
					{
						FGloamSpellNumbers Old = GloamRules::SpellNumbers(Spell, Rank);
						Old.Cooldown *= Swift;
						FGloamPathPace Pace;
						Pace.CooldownScale = Scale;
						Pace.CastRate = Rate;
						const float Before = GloamPaths::Against(Old, GloamPaths::Row(Spell, 0), 10.f, Pace).Damage;
						const float Share = GloamPaths::Against(Old, GloamPaths::Row(Spell, Path), 10.f, Pace).Damage / FMath::Max(Before, 0.01f);
						Least = FMath::Min(Least, Share);
						Most = FMath::Max(Most, Share);
					}
				}
			}
		}
		AddInfo(FString::Printf(TEXT("path %d: from %.3f to %.3f of the old damage"), Path, Least, Most));
		TestTrue(TEXT("no more than 15% weaker"), Least >= 0.85f);
		TestTrue(TEXT("no more than 15% stronger"), Most <= 1.15f);
	}
	return true;
}

#endif
