// Checks of the foes, elite traits and groups of round four that need no world and no content: Gloamdelve.NewFoes.*
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamFoeTools.h"
#include "Foes/GloamMawFolk.h"
#include "Foes/GloamPack.h"
#include "Foes/GloamTownFolk.h"
#include "Foes/GloamTraits4.h"
#include "GloamRules.h"
#include "Rules/GloamAtlas.h"

namespace GloamNewFoesTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	struct FAttack
	{
		const TCHAR* Name;
		float Way;                              // to walk until nothing touches the hero
		float Least;                            // the shortest warning it ever has
	};
	const EGloamFoeKind Six[] = { EGloamFoeKind::TinWarden, EGloamFoeKind::Shutterback, EGloamFoeKind::WaxDancer, EGloamFoeKind::ClingLamprey, EGloamFoeKind::PearlDigger, EGloamFoeKind::Dreamcalf };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesFairTest, "Gloamdelve.NewFoes.Fair", GloamNewFoesTests::Flags)

bool FGloamNewFoesFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamFair;
	const float Calf = GloamRules::Foe(EGloamFoeKind::Dreamcalf).CapsuleRadius * EliteGrowth;
	const float House = GloamRules::Foe(EGloamFoeKind::Shutterback).CapsuleRadius * EliteGrowth;
	const GloamNewFoesTests::FAttack Attacks[] = {
		{ TEXT("Tin Warden: baton"), OutOfCircle(GloamTownFolk::BatonRadius), GloamTownFolk::BatonLeast },
		{ TEXT("Tin Warden: dash"), OutOfLine(GloamTownFolk::DashHalf), GloamTownFolk::DashLeast },
		{ TEXT("Shutterback: slates"), OutOfCircle(GloamTownFolk::SlateRadius), GloamTownFolk::SlateWarning },
		{ TEXT("Shutterback: bite"), OutOfRush(House, GloamTownFolk::BiteGap), GloamTownFolk::BiteLeast },
		{ TEXT("Wax Dancers: thread"), OutOfLine(GloamTownFolk::ThreadHalf), GloamTownFolk::ThreadLeast },
		{ TEXT("Wax Dancers: pirouette"), OutOfCircle(GloamTownFolk::SpinRadius), GloamTownFolk::SpinLeast },
		{ TEXT("Cling Lamprey: leap"), OutOfCircle(GloamMawFolk::LeapRadius), GloamMawFolk::LeapLeast },
		{ TEXT("Pearl Digger: stone"), OutOfCircle(GloamMawFolk::LobRadius), GloamMawFolk::LobLeast },
		{ TEXT("Pearl Digger: rises"), OutOfCircle(GloamMawFolk::RiseRadius), GloamMawFolk::RiseWarning },
		{ TEXT("Dreamcalf: rush"), OutOfRush(Calf, GloamMawFolk::RushGap), GloamMawFolk::RushLeast },
		{ TEXT("Dreamcalf: sigh"), OutOfCircle(GloamMawFolk::SighRadius), GloamMawFolk::SighLeast },
		{ TEXT("Snaring: ring"), OutOfCircle(GloamTraits4::SnareRadius), GloamTraits4::SnareWarning },
		{ TEXT("Changeling: ring"), OutOfCircle(GloamTraits4::SwapRadius), GloamTraits4::SwapWarning },
		{ TEXT("a group: burning barrel"), OutOfCircle(GloamPackRules::FireRadius), GloamPackRules::FireWarning + 0.5f },
	};
	for (const GloamNewFoesTests::FAttack& Each : Attacks)
	{
		TestTrue(FString(Each.Name) + TEXT(": time to see it and to walk out"), Each.Least >= Needs(Each.Way) - 0.001f);
	}
	for (float Reach = 60.f; Reach <= 420.f; Reach += 30.f)
	{
		TestTrue(TEXT("Resounding: out of an echo round one spot"), GloamTraits4::EchoSeconds(Reach, false) >= Needs(OutOfCircle(Reach)));
		TestTrue(TEXT("Resounding: out of an echo along a line"), GloamTraits4::EchoSeconds(Reach, true) >= Needs(OutOfLine(Reach)));
	}
	TestTrue(TEXT("the hump under the floor is slower than anybody"), GloamMawFolk::HumpSpeed < WalkSpeed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesRowsTest, "Gloamdelve.NewFoes.Rows", GloamNewFoesTests::Flags)

bool FGloamNewFoesRowsTest::RunTest(const FString& Parameters)
{
	const uint32 Town = 1u << static_cast<uint32>(EGloamBiome::Town);
	const uint32 Maw = 1u << static_cast<uint32>(EGloamBiome::Maw);
	for (int32 i = 0; i < static_cast<int32>(UE_ARRAY_COUNT(GloamNewFoesTests::Six)); ++i)
	{
		const FGloamFoeInfo& Row = GloamRules::Foe(GloamNewFoesTests::Six[i]);
		const FString Name = Row.Name.ToString();
		TestTrue(Name + TEXT(" has a name"), !Name.IsEmpty());
		TestTrue(Name + TEXT(" lives where it belongs"), Row.BiomeMask == GloamAtlas::Extend(i < 3 ? Town : Maw));
		TestTrue(Name + TEXT(" waits in the deep"), Row.MinFloor >= (i < 3 ? 36 : 41) && Row.MinFloor < (i < 3 ? 41 : 46));
		TestTrue(Name + TEXT(" is no boss and costs something"), !Row.bBoss && Row.PackCost > 0.f && Row.SpawnWeight > 0.f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesTownTest, "Gloamdelve.NewFoes.Town", GloamNewFoesTests::Flags)

bool FGloamNewFoesTownTest::RunTest(const FString& Parameters)
{
	const FVector Eye(100.0, 100.0, 90.0);
	const FVector East = FVector::ForwardVector;
	TestTrue(TEXT("in the light of his lamp"), GloamTownFolk::InLamp(Eye, East, Eye + FVector(500.0, 100.0, 0.0)));
	TestFalse(TEXT("beside the light"), GloamTownFolk::InLamp(Eye, East, Eye + FVector(500.0, 400.0, 0.0)));
	TestFalse(TEXT("behind his back"), GloamTownFolk::InLamp(Eye, East, Eye - FVector(200.0, 0.0, 0.0)));
	TestFalse(TEXT("too far away"), GloamTownFolk::InLamp(Eye, East, Eye + FVector(GloamTownFolk::SeeReach + 20.0, 0.0, 0.0)));
	TestTrue(TEXT("whoever bumps into him is seen"), GloamTownFolk::InLamp(Eye, East, Eye - FVector(40.0, 0.0, 0.0)));

	TestTrue(TEXT("a blow against the shutters"), GloamTownFolk::FromFront(Eye, East, Eye + FVector(200.0, 150.0, 0.0)));
	TestFalse(TEXT("a blow through the back door"), GloamTownFolk::FromFront(Eye, East, Eye + FVector(-200.0, 150.0, 0.0)));

	const FVector Hero(0.0, 0.0, 0.0);
	const FVector Mate(-400.0, 0.0, 0.0);
	const FVector Other = GloamTownFolk::Opposite(Mate, Hero, 350.f);
	TestTrue(TEXT("the hero is between the two dancers"), Other.X > 340.0 && FMath::Abs(Other.Y) < 1.0);
	TestFalse(TEXT("also when he stands in one of them"), GloamTownFolk::Opposite(Hero, Hero, 350.f).ContainsNaN());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesMawTest, "Gloamdelve.NewFoes.Maw", GloamNewFoesTests::Flags)

bool FGloamNewFoesMawTest::RunTest(const FString& Parameters)
{
	// Things that cling.
	TestEqual(TEXT("nothing clings"), GloamHeroBonds::ShareOf(0.f, 0), 1.f, 0.001f);
	TestTrue(TEXT("each one more is slower"), GloamHeroBonds::ShareOf(0.f, 2) < GloamHeroBonds::ShareOf(0.f, 1) && GloamHeroBonds::ShareOf(0.f, 1) < 1.f);
	TestEqual(TEXT("more than three change nothing"), GloamHeroBonds::ShareOf(0.f, 40), GloamHeroBonds::ShareOf(0.f, GloamHeroBonds::MostClinging), 0.001f);
	TestTrue(TEXT("the hero can always walk"), GloamHeroBonds::ShareOf(1.f, 40) >= GloamHeroBonds::LeastSpeed);

	// The shell of nacre.
	float Shell = 100.f;
	TestEqual(TEXT("the shell holds the blow"), GloamMawFolk::ShellTakes(Shell, 60.f, false), 0.f, 0.001f);
	TestEqual(TEXT("and gets thinner"), Shell, 40.f, 0.001f);
	TestEqual(TEXT("the rest goes through"), GloamMawFolk::ShellTakes(Shell, 60.f, false), 20.f, 0.001f);
	TestEqual(TEXT("then it is gone"), GloamMawFolk::ShellTakes(Shell, 60.f, false), 60.f, 0.001f);
	Shell = 100.f;
	TestEqual(TEXT("volt bursts it at once"), GloamMawFolk::ShellTakes(Shell, 5.f, true), 5.f, 0.001f);
	TestEqual(TEXT("nothing left"), Shell, 0.f, 0.001f);

	// The pearl of a calf that was left in peace.
	for (int32 i = 0; i < GloamCount<EGloamRarity>(); ++i)
	{
		const EGloamRarity From = static_cast<EGloamRarity>(i);
		const EGloamRarity To = GloamMawFolk::OneBetter(From);
		TestTrue(TEXT("never worse"), GloamRarityRank(To) >= GloamRarityRank(From) || From == EGloamRarity::Matched);
		TestTrue(TEXT("never a piece of a set"), To != EGloamRarity::Matched);
	}
	TestTrue(TEXT("one better"), GloamRarityRank(GloamMawFolk::OneBetter(EGloamRarity::Plain)) > GloamRarityRank(EGloamRarity::Plain));
	const FGloamItem One = GloamMawFolk::Pearl(4711, 43);
	const FGloamItem Two = GloamMawFolk::Pearl(4711, 43);
	TestTrue(TEXT("loading again does not roll it again"), One.Rarity == Two.Rarity && One.Base == Two.Base && One.Name == Two.Name && One.Affixes.Num() == Two.Affixes.Num());
	const FGloamItemBase* Base = GloamRules::FindBase(One.Base);
	TestTrue(TEXT("a pearl is worn"), Base && (Base->Slot == EGloamSlot::Amulet || Base->Slot == EGloamSlot::RingLeft));
	TestTrue(TEXT("an absurd floor is no harm"), GloamMawFolk::Pearl(0, -5).Rarity != EGloamRarity::Count);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesTraitsTest, "Gloamdelve.NewFoes.Traits", GloamNewFoesTests::Flags)

bool FGloamNewFoesTraitsTest::RunTest(const FString& Parameters)
{
	using namespace GloamTraits4;
	for (int32 i = 0; i < GloamCount<EGloamTrait>(); ++i)
	{
		TestFalse(TEXT("each trait has a name"), GloamRules::TraitName(static_cast<EGloamTrait>(i)).IsEmpty());
	}
	TestTrue(TEXT("Homebound: lure it out"), HomeShare(false) > 1.f && HomeShare(true) < 0.5f);
	const FVector Body(0.0, 0.0, 0.0);
	TestTrue(TEXT("Hollowbacked: hard in front"), BackShare(Body, FVector::ForwardVector, FVector(300.0, 50.0, 0.0)) < 1.f);
	TestTrue(TEXT("Hollowbacked: open behind"), BackShare(Body, FVector::ForwardVector, FVector(-300.0, 50.0, 0.0)) > 1.f);
	TestTrue(TEXT("Moonlit: wait for the light"), MoonShare(true) > 1.f && MoonShare(false) < 0.5f);
	TestEqual(TEXT("Mourning: nobody has fallen yet"), MournBlow(0), 1.f, 0.001f);
	TestTrue(TEXT("Mourning: harder with each flame"), MournBlow(3) > MournBlow(1));
	TestEqual(TEXT("Mourning: not for ever"), MournBlow(500), MournBlow(MournMost), 0.001f);

	int32 Hits = 0;
	for (int32 Turn = 0; Turn < 360; Turn += 5)
	{
		TestFalse(TEXT("Ringed: beside the body there is peace"), StoneTouches(Body, StoneRing, static_cast<float>(Turn), FVector(80.0, 0.0, 0.0), 32.f));
		Hits += StoneTouches(Body, StoneRing, static_cast<float>(Turn), FVector(StoneRing, 0.0, 0.0), 32.f) ? 1 : 0;
	}
	TestTrue(TEXT("Ringed: on the ring the stones come by, with gaps between them"), Hits > 6 && Hits < 48);
	TestTrue(TEXT("a boss may be Snaring or Ringed"), MaySuitBoss(EGloamTrait::Snaring) && MaySuitBoss(EGloamTrait::Ringed));
	TestFalse(TEXT("a boss does not change places"), MaySuitBoss(EGloamTrait::Changeling));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesGroupsTest, "Gloamdelve.NewFoes.Groups", GloamNewFoesTests::Flags)

bool FGloamNewFoesGroupsTest::RunTest(const FString& Parameters)
{
	using namespace GloamPackRules;
	for (int32 i = 0; i < static_cast<int32>(EGloamGroup::Count); ++i)
	{
		const EGloamGroup Which = static_cast<EGloamGroup>(i);
		const FGloamGroupRow& Of = Row(Which);
		const FString Name = GroupName(Which).ToString();
		TestTrue(Name + TEXT(" has its own row and names"), Of.Group == Which && !Name.IsEmpty() && !Of.LeaderName.IsEmpty());
		TestTrue(Name + TEXT(" is said by its number"), UGloamPacks::GroupOf(UGloamPacks::NextId(Which)) == Which);
		for (int32 Seed = 0; Seed < 12; ++Seed)
		{
			FRandomStream Rng(Seed);
			FRandomStream Again(Seed);
			const TArray<FGloamFoeSpawn> Group = Muster(Which, FMath::Max(Of.FromFloor, 20), FVector(1000.0, 500.0, 0.0), FVector(-1.0, 0.0, 0.0), 9, Rng);
			const TArray<FGloamFoeSpawn> Same = Muster(Which, FMath::Max(Of.FromFloor, 20), FVector(1000.0, 500.0, 0.0), FVector(-1.0, 0.0, 0.0), 9, Again);
			TestEqual(Name + TEXT(": the same dice, the same group"), Group.Num(), Same.Num());
			TestTrue(Name + TEXT(": enough and not too many"), Group.Num() >= 4 && Group.Num() <= 9);
			int32 Leaders = 0;
			for (const FGloamFoeSpawn& Each : Group)
			{
				Leaders += Each.bLeader ? 1 : 0;
				TestEqual(Name + TEXT(": one number for all"), Each.Pack, 9);
				TestTrue(Name + TEXT(": they stand together"), FVector::Dist2D(Each.Location, FVector(1000.0, 500.0, 0.0)) < 520.0);
				TestFalse(Name + TEXT(": no boss among them"), GloamRules::Foe(Each.Kind).bBoss);
			}
			TestTrue(Name + TEXT(": one leader, the first"), Leaders == 1 && Group.Num() > 0 && Group[0].bLeader && Group[0].Kind == Of.Leader);
			TestTrue(Name + TEXT(": the floor pays for it"), Price(Group) > 3.f && Price(Group) < 16.f);
		}
	}
	auto Has = [](EGloamGroup Which, EGloamFoeKind Kind, int32 Many)
	{
		FRandomStream Rng(3);
		return Muster(Which, 45, FVector::ZeroVector, FVector::ForwardVector, 1, Rng).FilterByPredicate([Kind](const FGloamFoeSpawn& Each) { return Each.Kind == Kind; }).Num() == Many;
	};
	TestTrue(TEXT("a warden with four ushers"), Has(EGloamGroup::TinBeat, EGloamFoeKind::TinWarden, 1) && Has(EGloamGroup::TinBeat, EGloamFoeKind::BrassUsher, 4));
	TestTrue(TEXT("a digger with lampreys and a crab"), Has(EGloamGroup::PearlDiggers, EGloamFoeKind::PearlDigger, 1)
		&& Has(EGloamGroup::PearlDiggers, EGloamFoeKind::ClingLamprey, 3) && Has(EGloamGroup::PearlDiggers, EGloamFoeKind::LanternCrab, 1));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNewFoesWhereTest, "Gloamdelve.NewFoes.GroupsOnFloors", GloamNewFoesTests::Flags)

bool FGloamNewFoesWhereTest::RunTest(const FString& Parameters)
{
	using namespace GloamPackRules;
	TestEqual(TEXT("the first floors are quiet"), HowMany(2, 9), 0);
	TestEqual(TEXT("one from floor 3"), HowMany(3, 9), 1);
	TestEqual(TEXT("two from floor 14"), HowMany(14, 9), 2);
	TestEqual(TEXT("three from floor 25"), HowMany(25, 9), 3);
	TestEqual(TEXT("small floors have room for one"), HowMany(40, 4), 1);
	TestEqual(TEXT("the other foes keep a room"), HowMany(40, 1), 0);

	FRandomStream Rng(77);
	for (int32 Floor = FirstFloor; Floor < 60; ++Floor)
	{
		for (int32 Biome = 0; Biome < static_cast<int32>(EGloamBiome::Count); ++Biome)
		{
			const EGloamGroup Which = Pick(Floor, static_cast<EGloamBiome>(Biome), 0u, Rng);
			if (Which == EGloamGroup::Count) { TestTrue(TEXT("from floor 5 on somebody lives everywhere"), Floor < FromFloor); continue; }
			const FGloamGroupRow& Of = Row(Which);
			const bool bHome = (Of.Homes & GloamAtlas::Mask(static_cast<EGloamBiome>(Biome))) != 0;
			TestTrue(TEXT("not too early"), Floor >= Of.FromFloor);
			TestTrue(TEXT("at home, or deep enough to be a guest"), bHome || (Floor >= EveryoneFrom && !Of.bOnlyHome));
		}
	}
	uint32 Met = 0;
	for (int32 i = 0; i < 40; ++i) { Met |= 1u << static_cast<uint32>(Pick(46, EGloamBiome::Maw, 0u, Rng)); }
	TestTrue(TEXT("many different groups in the deep"), FMath::CountBits(Met) >= 5);
	const uint32 AllButWatch = ~(1u << static_cast<uint32>(EGloamGroup::SerjeantsWatch));
	TestTrue(TEXT("a group that is here already is left out"), Pick(20, EGloamBiome::GlassReef, AllButWatch, Rng) == EGloamGroup::SerjeantsWatch);

	TestTrue(TEXT("Now is learned first"), Knows(EGloamPackWord::Now, 3, EGloamGroup::KelpHunt, false));
	TestFalse(TEXT("Help comes later"), Knows(EGloamPackWord::Help, 14, EGloamGroup::KelpHunt, false));
	TestTrue(TEXT("the Hunting Ground is one lesson further"), Knows(EGloamPackWord::Help, 14, EGloamGroup::KelpHunt, true));
	TestTrue(TEXT("the salvage crew knows barrels"), Knows(EGloamPackWord::There, 10, EGloamGroup::SalvageCrew, false));
	TestFalse(TEXT("others learn it at floor 25"), Knows(EGloamPackWord::There, 24, EGloamGroup::BoarDrive, false));

	TestFalse(TEXT("a friend in the way: no shot"), LaneClear(FVector::ZeroVector, FVector(700.0, 0.0, 0.0), FVector(300.0, 30.0, 0.0)));
	TestTrue(TEXT("a friend beside it"), LaneClear(FVector::ZeroVector, FVector(700.0, 0.0, 0.0), FVector(300.0, 150.0, 0.0)));

	FGloamRunnerMind Mind;
	Mind.Send(0.35f);
	Mind.Step(false, false, 0.2f);
	TestFalse(TEXT("the word is out before anybody runs"), Mind.MayRush());
	Mind.Step(false, false, 0.2f);
	TestTrue(TEXT("then they run"), Mind.MayRush());
	Mind.CallBack();
	Mind.Step(false, false, 0.2f);
	TestFalse(TEXT("and can be called back"), Mind.MayRush());
	return true;
}

#endif
