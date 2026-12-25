// Automation tests of the parts that are brought home. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Parts; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamParts.h"
#include "World/GloamPartsBelow.h"

namespace GloamPartsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPartsTableTest, "Gloamdelve.Parts.EveryoneCarriesTheRightOne", GloamPartsTestsLocal::Flags)
bool FGloamPartsTableTest::RunTest(const FString& Parameters)
{
	TSet<FString> Names;
	TSet<EGloamPart> Carried;
	for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
	{
		const EGloamPart Part = static_cast<EGloamPart>(Index);
		const FString At = StaticEnum<EGloamPart>()->GetNameStringByValue(Index);
		TestFalse(At + TEXT(" has a name"), GloamParts::Name(Part).IsEmpty());
		TestFalse(At + TEXT(" says where it is found"), GloamParts::Where(Part).IsEmpty());
		TestFalse(At + TEXT(" has something that stands in"), GloamParts::StandIn(Part).IsNone());
		TestTrue(At + TEXT(" belongs to a group"), GloamParts::GroupOf(Part) != GloamParts::EGroup::None);
		Names.Add(GloamParts::Name(Part).ToString());
	}
	TestEqual(TEXT("No two share a name"), Names.Num(), GloamCount<EGloamPart>() - 1);
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		const EGloamPart Part = GloamParts::OfRegion(static_cast<EGloamBiome>(Index));
		TestTrue(TEXT("Every region has its part"), Part != EGloamPart::None && GloamParts::GroupOf(Part) == GloamParts::EGroup::Region);
		TestTrue(TEXT("And the part knows its region"), GloamParts::BiomeOf(Part) == static_cast<EGloamBiome>(Index));
		Carried.Add(Part);
	}
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamFoeKind Kind = static_cast<EGloamFoeKind>(Index);
		TestFalse(TEXT("Nobody carries both"), GloamParts::OfFoe(Kind) != EGloamPart::None && GloamParts::OfBoss(Kind) != EGloamPart::None);
		Carried.Add(GloamParts::OfFoe(Kind));
		Carried.Add(GloamParts::OfBoss(Kind));
	}
	for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
	{
		TestTrue(StaticEnum<EGloamPart>()->GetNameStringByValue(Index) + TEXT(" can be found"), Carried.Contains(static_cast<EGloamPart>(Index)));
	}
	// Values that no version knows.
	TestTrue(TEXT("A bad value is nothing"), GloamParts::Name(EGloamPart::None).IsEmpty() && GloamParts::OfFoe(EGloamFoeKind::Count) == EGloamPart::None
		&& GloamParts::OfBoss(EGloamFoeKind::Count) == EGloamPart::None && GloamParts::GroupOf(EGloamPart::Count) == GloamParts::EGroup::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPartsBagTest, "Gloamdelve.Parts.TheBag", GloamPartsTestsLocal::Flags)
bool FGloamPartsBagTest::RunTest(const FString& Parameters)
{
	FGloamHeroSave Hero;
	GloamParts::Add(Hero, EGloamPart::KelpCord, 5);
	GloamParts::Add(Hero, EGloamPart::Quill, 2);
	GloamParts::Add(Hero, EGloamPart::None, 7);
	TestEqual(TEXT("counted"), GloamParts::Have(Hero, EGloamPart::KelpCord), 5);
	TestEqual(TEXT("nothing is not a part"), GloamParts::Have(Hero, EGloamPart::None), 0);
	TMap<EGloamPart, int32> Price;
	Price.Add(EGloamPart::KelpCord, 4);
	Price.Add(EGloamPart::Quill, 3);
	TestFalse(TEXT("too dear"), GloamParts::CanPay(Hero, Price) || GloamParts::Pay(Hero, Price));
	TestTrue(TEXT("nothing was taken"), GloamParts::Have(Hero, EGloamPart::KelpCord) == 5 && GloamParts::Have(Hero, EGloamPart::Quill) == 2);
	Price.Add(EGloamPart::Quill, 2);
	TestTrue(TEXT("paid"), GloamParts::Pay(Hero, Price) && GloamParts::Have(Hero, EGloamPart::KelpCord) == 1 && GloamParts::Have(Hero, EGloamPart::Quill) == 0);
	GloamParts::Add(Hero, EGloamPart::KelpCord, 100000);
	TestEqual(TEXT("the bag has an end"), GloamParts::Have(Hero, EGloamPart::KelpCord), GloamParts::Most);
	GloamParts::Add(Hero, EGloamPart::KelpCord, -100000);
	TestEqual(TEXT("and never owes"), GloamParts::Have(Hero, EGloamPart::KelpCord), 0);

	Hero.Parts.Add(EGloamPart::HallBrass, -40);
	Hero.Parts.Add(EGloamPart::Count, 3);
	Hero.Parts.Add(static_cast<EGloamPart>(200), 3);
	Hero.Parts.Add(EGloamPart::EelNerve, MAX_int32);
	GloamParts::Repair(Hero);
	TestTrue(TEXT("absurd values are put right"), GloamParts::Have(Hero, EGloamPart::HallBrass) == 0 && GloamParts::Have(Hero, EGloamPart::EelNerve) == GloamParts::Most
		&& !Hero.Parts.Contains(EGloamPart::Count) && !Hero.Parts.Contains(static_cast<EGloamPart>(200)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPartsShareTest, "Gloamdelve.Parts.AFloorGivesItsShare", GloamPartsTestsLocal::Flags)
bool FGloamPartsShareTest::RunTest(const FString& Parameters)
{
	for (int32 Floor = 1; Floor <= 60; ++Floor)
	{
		const bool bBoss = Floor % GloamConst::BossEvery == 0;
		for (int32 Seed = 0; Seed < 40; ++Seed)
		{
			const int32 Whole = GloamParts::RegionShare(Seed * 7919, Floor, bBoss);
			if (Whole < 2 || Whole > 8 || Whole != GloamParts::RegionShare(Seed * 7919, Floor, bBoss)) { AddError(FString::Printf(TEXT("Floor %d gives %d"), Floor, Whole)); }
			// Whatever the hero opens and in whatever order, no more than the share comes out.
			FGloamPartsShare Share;
			Share.Left = Whole;
			FRandomStream Rng(Seed);
			int32 Got = 0;
			for (int32 Act = 0; Act < 40; ++Act)
			{
				const int32 Some = Act % 9 == 0 ? Share.FromChest() : Act % 13 == 0 ? Share.FromSecret() : Share.FromBroken(Rng);
				if (Some < 0) { AddError(TEXT("A chest took something")); }
				Got += Some;
			}
			Got += Share.FromBoss();
			if (Got != Whole || Share.Left != 0) { AddError(FString::Printf(TEXT("Floor %d had %d and gave %d"), Floor, Whole, Got)); }
		}
	}
	// Foes: near the stated chances, twice as often on the Hunting Ground, and a leader always.
	FRandomStream Rng(77);
	constexpr int32 Tries = 20000;
	int32 Plain = 0, Elite = 0, Hunted = 0, Led = 0;
	for (int32 Try = 0; Try < Tries; ++Try)
	{
		Plain += GloamParts::FromFoe(Rng, false, false, 1.f);
		Elite += GloamParts::FromFoe(Rng, true, false, 1.f);
		Hunted += GloamParts::FromFoe(Rng, false, false, 2.f);
		Led += GloamParts::FromFoe(Rng, true, true, 1.f);
	}
	TestTrue(TEXT("plain"), FMath::Abs(static_cast<float>(Plain) / Tries - GloamParts::FromPlain) < 0.01f);
	TestTrue(TEXT("elite"), FMath::Abs(static_cast<float>(Elite) / Tries - GloamParts::FromElite) < 0.02f);
	TestTrue(TEXT("hunted"), FMath::Abs(static_cast<float>(Hunted) / Tries - 2.f * GloamParts::FromPlain) < 0.015f);
	TestTrue(TEXT("leader"), Led >= Tries);
	return true;
}

#endif
