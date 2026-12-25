// The skill paths of the Harrier, without a world: Gloamdelve.Paths.Harrier.*
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamPathsHarrier.h"
#include "Rules/GloamPathRowsHarrier.h"

namespace GloamHarrierPathTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamSpell Skills[] = { EGloamSpell::BarbShot, EGloamSpell::FanVolley, EGloamSpell::ReelSnare, EGloamSpell::HoundCall,
		EGloamSpell::SmokeLamp, EGloamSpell::PinningHarpoon, EGloamSpell::GullFlock, EGloamSpell::BarbRain };
	constexpr int32 Cases = static_cast<int32>(EGloamHarrierCase::Count);
	const TCHAR* const CaseNames[Cases] = { TEXT("one"), TEXT("ring"), TEXT("line") };

	// Where each path is meant to be good. The band wants 5% there.
	EGloamHarrierCase GoodCase(EGloamSpell Spell, int32 Path)
	{
		using ECase = EGloamHarrierCase;
		switch (Spell)
		{
		case EGloamSpell::BarbShot:       return Path == 1 ? ECase::Line : ECase::One;
		case EGloamSpell::FanVolley:      return Path == 1 ? ECase::Ring : ECase::Line;
		case EGloamSpell::ReelSnare:      return Path == 1 ? ECase::Line : ECase::Ring;
		case EGloamSpell::HoundCall:      return Path == 1 ? ECase::One : ECase::Ring;
		case EGloamSpell::PinningHarpoon: return Path == 1 ? ECase::Ring : ECase::One;
		case EGloamSpell::GullFlock:      return Path == 1 ? ECase::One : ECase::Ring;
		default:                          return ECase::One;       // both rains, and the carried smoke
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarrierPathRowsTest, "Gloamdelve.Paths.Harrier.Rows", GloamHarrierPathTests::Flags)
bool FGloamHarrierPathRowsTest::RunTest(const FString& Parameters)
{
	TArray<FGloamPathInfo> Rows;
	GloamHarrierWays::AddRows(Rows);
	TestEqual(TEXT("sixteen paths"), Rows.Num(), 16);
	TSet<FName> Ids;
	for (const EGloamSpell Spell : GloamHarrierPathTests::Skills)
	{
		for (int32 Path = 1; Path <= 2; ++Path)
		{
			const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
			TestEqual(TEXT("it is in the shared table"), Row.Path, Path);
			TestFalse(Row.Id.ToString() + TEXT(" has a name"), Row.Name.IsEmpty());
			TestFalse(Row.Id.ToString() + TEXT(" says what it does"), Row.Blurb.IsEmpty());
			UClass* Kind = UGloamHarrierPath::ClassFor(Row.Id);
			if (TestNotNull(Row.Id.ToString() + TEXT(" has a class"), Kind))
			{
				TestFalse(Row.Id.ToString() + TEXT(" can be made"), Kind->HasAnyClassFlags(CLASS_Abstract));
				TestEqual(Row.Id.ToString() + TEXT(": held in the table and in play"),
					Kind->GetDefaultObject<UGloamPathSkill>()->IsHeld(), Row.Way == EGloamPathWay::Held);
			}
			TestFalse(Row.Id.ToString() + TEXT(" is there once"), Ids.Contains(Row.Id));
			Ids.Add(Row.Id);
		}
	}
	TestNull(TEXT("no class for a stranger"), UGloamHarrierPath::ClassFor(FName(TEXT("HeldLight"))));
	return true;
}

// Docs/DESIGN_V4.md, 7.1: 5% to 30% better in its good case, at most 30% weaker in a bad one, and the two paths of a skill
// within 15% of each other over the cases.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarrierPathBandTest, "Gloamdelve.Paths.Harrier.Band", GloamHarrierPathTests::Flags)
bool FGloamHarrierPathBandTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarrierPathTests;
	constexpr float Hair = 0.004f;
	for (const EGloamSpell Spell : Skills)
	{
		if (Spell == EGloamSpell::SmokeLamp)
		{
			continue;                                          // has a test of its own
		}
		for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank; ++Rank)
		{
			float Middle[2] = {};
			for (int32 Path = 1; Path <= 2; ++Path)
			{
				const FString Name = FString::Printf(TEXT("%s at rank %d, "), *GloamPaths::Row(Spell, Path).Id.ToString(), Rank);
				for (int32 Index = 0; Index < Cases; ++Index)
				{
					const EGloamHarrierCase Case = static_cast<EGloamHarrierCase>(Index);
					const float Worth = GloamHarrierWays::Worth(Spell, Path, Rank, Case);
					Middle[Path - 1] += Worth / Cases;
					const FString What = FString::Printf(TEXT("%s%s: %.3f"), *Name, CaseNames[Index], Worth);
					TestTrue(What + TEXT(" is no less than 0.70"), Worth >= 0.70f - Hair);
					TestTrue(What + TEXT(" is no more than 1.30"), Worth <= 1.30f + Hair);
					if (Case == GoodCase(Spell, Path))
					{
						TestTrue(What + TEXT(" is its good case"), Worth >= 1.05f - Hair);
					}
					if (Rank == GloamPaths::FirstRank || Rank == 10 || Rank == GloamConst::MaxRank)
					{
						AddInfo(What);
					}
				}
			}
			const float Apart = FMath::Max(Middle[0], Middle[1]) / FMath::Max(FMath::Min(Middle[0], Middle[1]), 0.01f);
			TestTrue(FString::Printf(TEXT("the paths of %s at rank %d lie close together: %.3f"), *GloamPaths::Row(Spell, 1).Id.ToString(), Rank, Apart), Apart <= 1.15f + Hair);
		}
	}
	return true;
}

// The old lamp only hides before rank 10, so it is measured in weapon damage, with the shot that its smoke makes stronger.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarrierPathSmokeTest, "Gloamdelve.Paths.Harrier.Smoke", GloamHarrierPathTests::Flags)
bool FGloamHarrierPathSmokeTest::RunTest(const FString& Parameters)
{
	using namespace GloamHarrierPathTests;
	for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank; ++Rank)
	{
		for (int32 Index = 0; Index < Cases; ++Index)
		{
			const EGloamHarrierCase Case = static_cast<EGloamHarrierCase>(Index);
			const float Old = GloamHarrierWays::SmokeWorth(0, Rank, Case);
			const float Carried = GloamHarrierWays::SmokeWorth(1, Rank, Case) / Old;
			const float Bitter = GloamHarrierWays::SmokeWorth(2, Rank, Case) / Old;
			TestTrue(FString::Printf(TEXT("Carried Smoke at rank %d, %s: %.3f"), Rank, CaseNames[Index], Carried), Carried >= 0.70f && Carried <= 1.30f);
			if (Case == EGloamHarrierCase::One)
			{
				TestTrue(FString::Printf(TEXT("Bitter Smoke does little to a foe alone at rank %d: %.3f"), Rank, Bitter), Bitter < 0.30f);
			}
			else if (Rank >= 10)
			{
				TestTrue(FString::Printf(TEXT("Bitter Smoke at rank %d, %s: %.3f"), Rank, CaseNames[Index], Bitter), Bitter >= 0.70f && Bitter <= 1.30f);
			}
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHarrierPathSharesTest, "Gloamdelve.Paths.Harrier.Shares", GloamHarrierPathTests::Flags)
bool FGloamHarrierPathSharesTest::RunTest(const FString& Parameters)
{
	const FGloamHarrierWay Draw = GloamHarrierWays::Of(TEXT("LongDraw"), 6, 6);
	TestEqual(TEXT("a tap"), GloamHarrierWays::DrawShare(Draw, 0.f), Draw.Side, 0.001f);
	TestEqual(TEXT("a full draw"), GloamHarrierWays::DrawShare(Draw, 1.f), Draw.Main, 0.001f);
	TestEqual(TEXT("no more than that"), GloamHarrierWays::DrawShare(Draw, 3.f), Draw.Main, 0.001f);
	// Letting go early must not pay: damage a second, with the time to draw anew.
	const auto Rate = [&Draw](float Drawn) { return GloamHarrierWays::DrawShare(Draw, Drawn) / (0.06f + 0.34f * 0.4f + Draw.Every * Drawn); };
	for (int32 Step = 4; Step < 10; ++Step)
	{
		TestTrue(FString::Printf(TEXT("a full draw is worth more than %d tenths"), Step), Rate(1.f) > Rate(Step * 0.1f));
	}
	TestEqual(TEXT("the first foe takes all"), GloamHarrierWays::BehindShare(Draw, 0), 1.f, 0.001f);
	TestEqual(TEXT("the third a little less"), GloamHarrierWays::BehindShare(Draw, 2), 0.84f, 0.001f);
	TestEqual(TEXT("but no less than this"), GloamHarrierWays::BehindShare(Draw, 30), Draw.Most, 0.001f);

	const FGloamHarrierWay Run = GloamHarrierWays::Of(TEXT("RunningShots"), 6, 6);
	TestEqual(TEXT("no row"), GloamHarrierWays::RowShare(Run, 0), 1.f, 0.001f);
	TestEqual(TEXT("four hits"), GloamHarrierWays::RowShare(Run, 4), 1.2f, 0.001f);
	TestEqual(TEXT("a full row"), GloamHarrierWays::RowShare(Run, 100), 1.f + Run.Most, 0.001f);

	// More points never make a path worse.
	for (const EGloamSpell Spell : GloamHarrierPathTests::Skills)
	{
		for (int32 Path = 1; Path <= 2; ++Path)
		{
			const FName Id = GloamPaths::Row(Spell, Path).Id;
			for (int32 Learned = GloamPaths::FirstRank; Learned < GloamConst::MaxRank; ++Learned)
			{
				const FGloamHarrierWay A = GloamHarrierWays::Of(Id, Learned, Learned);
				const FGloamHarrierWay B = GloamHarrierWays::Of(Id, Learned + 1, Learned + 1);
				TestTrue(FString::Printf(TEXT("%s grows from %d on"), *Id.ToString(), Learned), B.Main >= A.Main && B.Side >= A.Side && B.Weapon >= A.Weapon
					&& B.Burn >= A.Burn && B.Seconds >= A.Seconds && B.Hold >= A.Hold && B.Count >= A.Count && B.Most >= A.Most);
			}
		}
	}
	return true;
}

#endif
