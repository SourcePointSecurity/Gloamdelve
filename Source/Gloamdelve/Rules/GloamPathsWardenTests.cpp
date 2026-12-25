// The skill paths of the Bellwarden, without a world: Gloamdelve.Paths.Warden.*
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamPathsWarden.h"
#include "Rules/GloamWardenPathRules.h"

namespace GloamWardenPathTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	const EGloamSpell Skills[] = { EGloamSpell::MaulSwing, EGloamSpell::AnchorToss, EGloamSpell::BellSlam, EGloamSpell::BreakerCharge,
		EGloamSpell::BrassGuard, EGloamSpell::Riptide, EGloamSpell::DeepToll, EGloamSpell::FaultLine };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWardenPathRowsTest, "Gloamdelve.Paths.Warden.Rows", GloamWardenPathTests::Flags)
bool FGloamWardenPathRowsTest::RunTest(const FString& Parameters)
{
	TArray<FGloamPathInfo> Rows;
	GloamWardenWays::AddRows(Rows);
	TestEqual(TEXT("sixteen paths"), Rows.Num(), 16);
	for (const EGloamSpell Spell : GloamWardenPathTests::Skills)
	{
		for (int32 Path = 1; Path <= 2; ++Path)
		{
			const FGloamPathInfo& Row = GloamPaths::Row(Spell, Path);
			TestEqual(TEXT("it is in the shared table"), Row.Path, Path);
			TestNotNull(Row.Id.ToString() + TEXT(" has a class"), GloamWardenPathClass(Row.Id));
			TestEqual(Row.Id.ToString() + TEXT(": the damage of a hit stays the old one"), Row.Numbers.Damage, 1.f);
		}
	}
	TestNull(TEXT("no class for a stranger"), GloamWardenPathClass(FName(TEXT("HeldLight"))));

	// The rows hold shares. These are the amounts that the design names.
	const auto Tuned = [](EGloamSpell Spell, int32 Path) { return GloamPaths::Shape(GloamPaths::Row(Spell, Path), GloamRules::SpellNumbers(Spell, 6)); };
	TestEqual(TEXT("Long Haul drinks 14 a second"), Tuned(EGloamSpell::BreakerCharge, 1).Mana, GloamWardenWays::LongHaul::Pressure, 0.1f);
	TestEqual(TEXT("Ringing Answer costs 10"), Tuned(EGloamSpell::BrassGuard, 1).Mana, GloamWardenWays::RingingAnswer::Cost, 0.1f);
	TestEqual(TEXT("and rests nine seconds"), Tuned(EGloamSpell::BrassGuard, 1).Cooldown, GloamWardenWays::RingingAnswer::Miss, 0.1f);
	TestEqual(TEXT("Skimming drinks 10 a second"), Tuned(EGloamSpell::Riptide, 2).Mana, GloamWardenWays::Skimming::Pressure, 0.1f);
	return true;
}

// Docs/DESIGN_V4.md, 7.1: at least 5% better in its good case, at most 30%, never under half in its bad one, and the two paths of
// one skill within 15% of each other over the four cases.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWardenPathBandTest, "Gloamdelve.Paths.Warden.Band", GloamWardenPathTests::Flags)
bool FGloamWardenPathBandTest::RunTest(const FString& Parameters)
{
	using ECase = GloamWardenWays::ECase;
	constexpr int32 Cases = static_cast<int32>(ECase::Count);
	constexpr float Hair = 0.006f;                              // of rounding
	for (const EGloamSpell Spell : GloamWardenPathTests::Skills)
	{
		for (int32 Rank = GloamPaths::FirstRank; Rank <= GloamConst::MaxRank; ++Rank)
		{
			float Middle[2] = {};
			for (int32 Path = 1; Path <= 2; ++Path)
			{
				float Good = 0.f;
				float Bad = 100.f;
				FString Line;
				for (int32 Index = 0; Index < Cases; ++Index)
				{
					const float Worth = GloamWardenWays::Worth(Spell, Path, Rank, static_cast<ECase>(Index));
					Good = FMath::Max(Good, Worth);
					Bad = FMath::Min(Bad, Worth);
					Middle[Path - 1] += Worth / Cases;
					Line += FString::Printf(TEXT(" %.2f"), Worth);
				}
				const FString What = FString::Printf(TEXT("%s at rank %d, one / ring / line / pack:%s"), *GloamPaths::Row(Spell, Path).Id.ToString(), Rank, *Line);
				if (Rank == 6 || Rank == 10 || Rank == GloamConst::MaxRank) { AddInfo(What); }
				TestTrue(What + TEXT(" - better in its good case"), Good >= 1.05f - Hair);
				TestTrue(What + TEXT(" - but not by more than 30%"), Good <= 1.30f + Hair);
				TestTrue(What + TEXT(" - and not under half in its bad one"), Bad >= 0.5f - Hair);
			}
			const float Apart = FMath::Max(Middle[0], Middle[1]) / FMath::Max(FMath::Min(Middle[0], Middle[1]), 0.01f);
			TestTrue(FString::Printf(TEXT("%s at rank %d: the two paths are %.2f and %.2f"), *GloamPaths::Row(Spell, 1).Id.ToString(), Rank, Middle[0], Middle[1]),
				Apart <= 1.15f + Hair);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWardenPathSharesTest, "Gloamdelve.Paths.Warden.Shares", GloamWardenPathTests::Flags)
bool FGloamWardenPathSharesTest::RunTest(const FString& Parameters)
{
	using namespace GloamWardenWays;
	TestEqual(TEXT("a tap"), IronShare(6, 0.f), SlowIron::Tap, 0.001f);
	TestEqual(TEXT("the maul fully raised"), IronShare(6, 1.f), SlowIron::Full.First, 0.001f);
	TestEqual(TEXT("and no further"), IronShare(6, 4.f), SlowIron::Full.First, 0.001f);
	TestTrue(TEXT("a rank is worth something"), IronShare(12, 1.f) > IronShare(6, 1.f));
	TestTrue(TEXT("quick taps are worth less than one raised blow"),
		IronShare(6, 0.f) / (SlowIron::Lead + 0.25f + 0.55f) < IronShare(6, 1.f) / (SlowIron::Lead + SlowIron::Gather + 0.55f));

	for (int32 Blow = 1; Blow < Marching::Blows; ++Blow)
	{
		TestTrue(TEXT("each blow is quicker"), BlowSeconds(Blow) < BlowSeconds(Blow - 1));
	}

	TestTrue(TEXT("three on the chains take more together than one"), 3.f * HaulEach(6, 3) > HaulEach(6, 1));
	TestEqual(TEXT("six no more than three"), 6.f * HaulEach(6, 6), 3.f * HaulEach(6, 3), 0.001f);
	TestTrue(TEXT("the anchor loses its swing"), SwingShare(6, 1, 1) < SwingShare(6, 1, 0));
	TestTrue(TEXT("two anchors are a little better than one"), 2.f * SwingShare(6, 2, 0) > SwingShare(6, 1, 0) && 2.f * SwingShare(6, 2, 0) < 1.2f * SwingShare(6, 1, 0));

	TestEqual(TEXT("the ring runs out"), RingAt(0.5f, 650.f), 0.5f * ReturningToll::Speed, 0.1f);
	TestTrue(TEXT("and comes back"), RingAt(1.2f, 650.f) < 650.f && RingAt(1.2f, 650.f) > 0.f);
	TestTrue(TEXT("a wall turns it sooner"), RingAt(0.6f, 300.f) < RingAt(0.6f, 650.f));
	TestTrue(TEXT("in the end it is home"), RingAt(2.f, 650.f) < 0.f);
	return true;
}

#endif
