#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamFinds.h"

namespace GloamFindsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using GloamDice::EWho;
	using GloamFinds::EGiver;
	using GloamFinds::ELean;
	using GloamFinds::FGiver;

	FGloamHeroSave MakeHero(EGloamHeroClass Class)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass = Class;
		const FGloamClassInfo& Info = GloamRules::Class(Class);
		Hero.Buttons = { Info.Spells[1], Info.Spells[2], Info.Spells[3], EGloamSpell::None, EGloamSpell::None };
		return Hero;
	}

	GloamFinds::FLoad MakeLoad(int32 Seed, int32 Floor, EGloamHeroClass Class)
	{
		GloamFinds::FLoad Load;
		Load.Seed = Seed;
		Load.Floor = Floor;
		Load.bBossFloor = Floor % GloamConst::BossEvery == 0;
		Load.Class = Class;
		Load.Eyes = GloamFinds::EyesOf(MakeHero(Class));
		return Load;
	}

	// A floor as the game fills it: about sixty foes, some elites, three chests, two dozen crates.
	TArray<FGiver> MakeFloor(int32 Foes)
	{
		TArray<FGiver> Out;
		for (int32 Index = 1; Index <= Foes; ++Index)
		{
			FGiver& One = Out.AddDefaulted_GetRef();
			One.Which = Index;
			One.Kind = Index % 9 == 0 ? EGiver::Elite : EGiver::Foe;
			One.bLeader = Index % 11 == 0;
		}
		for (int32 Index = 0; Index < 3; ++Index)
		{
			FGiver& One = Out.AddDefaulted_GetRef();
			One.Who = EWho::Chest;
			One.Which = Index;
			One.Kind = EGiver::Chest;
			One.Count = 2;
		}
		return Out;
	}

	FString Print(const FGloamItem& Item)
	{
		FString Out = FString::Printf(TEXT("%s %d %d %s"), *Item.Base.ToString(), GloamIndex(Item.Rarity), GloamIndex(Item.Power), *Item.Set.ToString());
		for (const FGloamAffix& Line : Item.Affixes) { Out += FString::Printf(TEXT(" %d=%.4f"), GloamIndex(Line.Stat), Line.Value); }
		return Out;
	}

	FString Print(const GloamFinds::FFound& Found)
	{
		FString Out = FString::Printf(TEXT("%d %d"), Found.Filings, Found.Motes);
		for (const FGloamItem& Item : Found.Items) { Out += TEXT("|") + Print(Item); }
		for (const FGloamLens& Lens : Found.Lenses) { Out += FString::Printf(TEXT("|%d.%d"), GloamIndex(Lens.Kind), Lens.Quality); }
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFindsOrderTest, "Gloamdelve.Finds.TwoOrdersSameFinds", GloamFindsTestsLocal::Flags)
bool FGloamFindsOrderTest::RunTest(const FString& Parameters)
{
	using namespace GloamFindsTestsLocal;
	int32 Other = 0;
	int32 Storied = 0;
	int32 MostStoried = 0;
	int32 Lids = 0;
	constexpr int32 Floors = 200;
	for (int32 Seed = 1; Seed <= Floors; ++Seed)
	{
		const GloamFinds::FLoad Load = MakeLoad(Seed * 7907, Seed % 5 == 0 ? 41 : 48, EGloamHeroClass::Wizard);
		TArray<FGiver> Givers = MakeFloor(60);
		GloamFinds::FKeeper Keeper;
		Keeper.Fill(Load, Givers);
		TMap<int32, FString> First;
		const auto KeyOf = [](const FGiver& One) { return One.Which + (One.Who == EWho::Chest ? 1000 : 0); };
		int32 Here = 0;
		for (const FGiver& One : Givers)
		{
			const GloamFinds::FFound Found = GloamFinds::Open(Load, One, Keeper);
			First.Add(KeyOf(One), Print(Found));
			for (const FGloamItem& Item : Found.Items) { Here += Item.Rarity == EGloamRarity::Storied ? 1 : 0; }
			if (One.Kind != EGiver::Chest) { continue; }
			// A chest is what it looks like.
			const EGloamRarity Lid = GloamFinds::Best(Load, One, Keeper);
			bool bBetter = Found.Items[0].Rarity != Lid;
			for (const FGloamItem& Item : Found.Items) { bBetter |= GloamRarityRank(Item.Rarity) > GloamRarityRank(Lid); }
			Lids += bBetter ? 1 : 0;
		}
		Storied += Here;
		MostStoried = FMath::Max(MostStoried, Here);

		// The other way round, with a wave of an event in the middle that comes earlier or later.
		FRandomStream Shuffle(Seed);
		for (int32 Index = Givers.Num() - 1; Index > 0; --Index) { Givers.Swap(Index, Shuffle.RandHelper(Index + 1)); }
		GloamFinds::FKeeper Later;
		Later.Fill(Load, Givers);
		for (const FGiver& One : Givers) { Other += Print(GloamFinds::Open(Load, One, Later)) == First[KeyOf(One)] ? 0 : 1; }
	}
	AddInfo(FString::Printf(TEXT("%d floors fought in two orders: %d things gave something else. %.2f Storied finds on a floor, at most %d"), Floors, Other, static_cast<float>(Storied) / Floors, MostStoried));
	TestEqual(TEXT("The same finds in every order"), Other, 0);
	TestEqual(TEXT("One Storied find on a floor is enough"), MostStoried, 1);
	TestEqual(TEXT("Nothing in a chest is better than its lid says"), Lids, 0);

	// Whoever comes late gets it only when nobody has it.
	const GloamFinds::FLoad Load = MakeLoad(5, 48, EGloamHeroClass::Harrier);
	int32 Both = 0;
	int32 Late = 0;
	for (int32 Index = 0; Index < 400; ++Index)
	{
		GloamFinds::FLoad Mine = Load;
		Mine.Seed = Index * 31 + 7;
		const TArray<FGiver> Givers = MakeFloor(30);
		GloamFinds::FKeeper Keeper;
		Keeper.Fill(Mine, Givers);
		const bool bHeld = Keeper.IsHeld();
		int32 Storieds = 0;
		for (int32 Wave = 0; Wave < 12; ++Wave)
		{
			FGiver One;
			One.Which = -1000 - Wave;
			One.Kind = EGiver::Elite;
			Keeper.Offer(Mine, One);
			for (const FGloamItem& Item : GloamFinds::Open(Mine, One, Keeper).Items) { Storieds += Item.Rarity == EGloamRarity::Storied ? 1 : 0; }
		}
		Both += (bHeld && Storieds > 0) || Storieds > 1 ? 1 : 0;
		Late += !bHeld && Storieds == 1 ? 1 : 0;
	}
	TestEqual(TEXT("A wave brings no second one"), Both, 0);
	TestTrue(TEXT("But it may bring the only one"), Late > 0);

	// A past that likes one slot gets it, and moves nothing else: the same things are found, as good as before.
	GloamFinds::FLoad Liking = Load;
	Liking.SlotOf = [](FRandomStream& Rng) { return Rng.FRand() < 0.5f ? EGloamSlot::Boots : EGloamSlot::None; };
	int32 Boots = 0;
	int32 Items = 0;
	int32 Moved = 0;
	for (const FGiver& One : MakeFloor(300))
	{
		const GloamFinds::FFound Plain = GloamFinds::Open(Load, One, {});
		const GloamFinds::FFound Liked = GloamFinds::Open(Liking, One, {});
		Moved += Plain.Items.Num() != Liked.Items.Num() || Plain.Lenses.Num() != Liked.Lenses.Num() || Plain.Filings != Liked.Filings ? 1 : 0;
		for (int32 Index = 0; Index < Liked.Items.Num(); ++Index)
		{
			const FGloamItemBase* Base = GloamRules::FindBase(Liked.Items[Index].Base);
			Boots += Base && Base->Slot == EGloamSlot::Boots ? 1 : 0;
			Moved += Plain.Items.IsValidIndex(Index) && Plain.Items[Index].Rarity != Liked.Items[Index].Rarity ? 1 : 0;
			++Items;
		}
	}
	TestEqual(TEXT("The slot changes neither how many things there are nor how good"), Moved, 0);
	TestTrue(TEXT("Half of the things and more are boots"), Boots * 10 > Items * 4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFindsLeanTest, "Gloamdelve.Finds.DropsSeeTheHero", GloamFindsTestsLocal::Flags)
bool FGloamFindsLeanTest::RunTest(const FString& Parameters)
{
	using namespace GloamFindsTestsLocal;
	// Every power is known to the table of skills, and every skill in it belongs to the class of the power.
	TArray<EGloamSpell, TInlineAllocator<2>> Skills;
	for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
	{
		const EGloamPower Which = static_cast<EGloamPower>(Index);
		const bool bKnown = GloamFinds::SkillsOf(Which, Skills);
		TestTrue(FString::Printf(TEXT("Power %d has its skill, or serves everybody who dodges"), Index), bKnown || Which == EGloamPower::EchoStep || Which == EGloamPower::LingeringSmoke);
		for (const EGloamSpell One : Skills)
		{
			TestTrue(FString::Printf(TEXT("Power %d changes a skill of its class"), Index), (GloamRulesInner::Power(Which).ClassMask & GloamRulesInner::ClassBit(GloamRules::Spell(One).HeroClass)) != 0);
		}
	}

	for (int32 Class = 0; Class < GloamCount<EGloamHeroClass>(); ++Class)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Class);
		const FGloamHeroSave Hero = MakeHero(Who);
		const GloamFinds::FEyes Eyes = GloamFinds::EyesOf(Hero);
		int32 Slots[2][GloamCount<EGloamSlot>()] = {};
		int32 Ways[3] = {};
		int32 With[3] = {};
		int32 Right[3] = {};
		int32 Suiting[2] = {};
		int32 Fit[2] = {};                   // items leaned to the hero that do suit, and what they were before
		int32 Broken = 0;
		int32 Moved = 0;
		constexpr int32 Count = 6000;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const int32 Dice = GloamDice::Number(Index, EWho::Item, Class);
			const EGloamRarity Rarity = Index % 3 == 0 ? EGloamRarity::Storied : Index % 3 == 1 ? EGloamRarity::Moonlit : EGloamRarity::Gilded;
			ELean Way = ELean::Free;
			FGloamItem Item = GloamFinds::Roll(Dice, 40, Rarity, Who, &Eyes, {}, &Way);
			const FGloamItem Bare = GloamFinds::Roll(Dice, 40, Rarity, Who, nullptr);
			Moved += Way == ELean::Free && Print(Item) != Print(Bare) ? 1 : 0;
			const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
			if (!Base || Item.Affixes.Num() != Bare.Affixes.Num() || (Item.Power == EGloamPower::None) != (Bare.Power == EGloamPower::None)) { ++Broken; continue; }
			for (int32 Line = 1; Line < Item.Affixes.Num(); ++Line) { Broken += Item.Affixes[Line].Stat == Item.Affixes[Line - 1].Stat ? 1 : 0; }
			for (const FGloamAffix& Line : Item.Affixes)
			{
				float Low = 0.f;
				float High = 0.f;
				GloamRulesInner::AffixRange(Line.Stat, 40, Low, High);
				Broken += Line.Value < Low * 0.98f - 0.01f || Line.Value > High * 1.02f + 0.01f ? 1 : 0;
			}
			++Slots[0][GloamIndex(Base->Slot)];
			++Slots[1][GloamIndex(GloamRules::FindBase(Bare.Base)->Slot)];
			++Ways[GloamIndex(Way)];
			if (Way == ELean::Suits) { Fit[0] += GloamFinds::Suits(Item, Eyes, Way) ? 1 : 0; Fit[1] += GloamFinds::Suits(Bare, Eyes, Way) ? 1 : 0; }
			FGloamItem Copy = Item;
			Broken += GloamRulesInner::RepairItem(Copy) && Print(Copy) == Print(Item) ? 0 : 1;
			if (Rarity != EGloamRarity::Storied || Item.Power == EGloamPower::None) { continue; }
			++With[GloamIndex(Way)];
			const uint64 Bit = 1ull << GloamIndex(Item.Power);
			Right[GloamIndex(Way)] += ((Way == ELean::Other ? Eyes.OtherPowers : Eyes.Powers) & Bit) != 0 ? 1 : 0;
			Suiting[0] += (Eyes.Powers & Bit) != 0 ? 1 : 0;
			Suiting[1] += (Eyes.Powers & (1ull << GloamIndex(Bare.Power))) != 0 ? 1 : 0;
		}
		const float All = static_cast<float>(Ways[0] + Ways[1] + Ways[2]);
		const float Powers = static_cast<float>(FMath::Max(1, With[0] + With[1] + With[2]));
		AddInfo(FString::Printf(TEXT("Class %d: %.1f%% lean to the hero, %.1f%% away. Powers that suit: %.1f%%, without the lean %.1f%%"), Class,
			Ways[GloamIndex(ELean::Suits)] / All * 100.f, Ways[GloamIndex(ELean::Other)] / All * 100.f, Suiting[0] / Powers * 100.f, Suiting[1] / Powers * 100.f));
		AddInfo(FString::Printf(TEXT("Class %d: of those that lean to the hero %.1f%% suit, as they fell %.1f%%. Of their powers %.1f%%, of those that lean away %.1f%%"), Class,
			Fit[0] * 100.f / Ways[GloamIndex(ELean::Suits)], Fit[1] * 100.f / Ways[GloamIndex(ELean::Suits)], Right[GloamIndex(ELean::Suits)] * 100.f / FMath::Max(1, With[GloamIndex(ELean::Suits)]), Right[GloamIndex(ELean::Other)] * 100.f / FMath::Max(1, With[GloamIndex(ELean::Other)])));
		TestEqual(FString::Printf(TEXT("Class %d: every item is whole and outlives loading"), Class), Broken, 0);
		TestEqual(FString::Printf(TEXT("Class %d: a free item is the one its dice always gave"), Class), Moved, 0);
		TestTrue(FString::Printf(TEXT("Class %d: 35 of 100 lean to the hero"), Class), FMath::Abs(Ways[GloamIndex(ELean::Suits)] / All - 0.35f) < 0.03f);
		TestTrue(FString::Printf(TEXT("Class %d: 15 of 100 lean away"), Class), FMath::Abs(Ways[GloamIndex(ELean::Other)] / All - 0.15f) < 0.02f);
		TestTrue(FString::Printf(TEXT("Class %d: more powers suit than before"), Class), Suiting[0] > Suiting[1]);
		bool bSlots = true;
		for (int32 Slot = 0; Slot < GloamCount<EGloamSlot>(); ++Slot) { bSlots &= Slots[0][Slot] == Slots[1][Slot]; }
		TestTrue(FString::Printf(TEXT("Class %d: the lean moves no share of the places"), Class), bSlots);
	}

	// Of several helps for one power only the strongest counts.
	const auto Times = [](TConstArrayView<GloamFinds::FHelp> Helps)
	{
		int32 Met = 0;
		for (int32 Index = 0; Index < 20000; ++Index) { Met += GloamFinds::Roll(GloamDice::Number(Index, EWho::Item), 40, EGloamRarity::Storied, EGloamHeroClass::Wizard, nullptr, Helps).Power == EGloamPower::SplitWick ? 1 : 0; }
		return Met;
	};
	const int32 Bare = Times({});
	const int32 Three = Times({ { EGloamPower::SplitWick, 3.f } });
	const int32 Both = Times({ { EGloamPower::SplitWick, 3.f }, { EGloamPower::SplitWick, 2.f } });
	AddInfo(FString::Printf(TEXT("One power in 20000 Storied things: %d, sought %d, with a second help %d"), Bare, Three, Both));
	TestTrue(TEXT("A help helps"), Three > Bare * 3 / 2);
	TestEqual(TEXT("A second one adds nothing"), Both, Three);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFindsOwedTest, "Gloamdelve.Finds.BadLuckEnds", GloamFindsTestsLocal::Flags)
bool FGloamFindsOwedTest::RunTest(const FString& Parameters)
{
	using namespace GloamFindsTestsLocal;
	FGloamOwed Owed;
	for (int32 Floor = 0; Floor < GloamFinds::StoriedAfter; ++Floor) { TestFalse(TEXT("Not yet"), GloamFinds::OwesStoried(Owed)); GloamFinds::FloorDone(Owed); }
	TestTrue(TEXT("After 25 floors the next elite pays"), GloamFinds::OwesStoried(Owed));
	const GloamFinds::FLoad Load = MakeLoad(99, 42, EGloamHeroClass::Clockwright);
	const FGloamItem Paid = GloamFinds::Pay(Load, EGloamRarity::Storied);
	TestTrue(TEXT("It is a Storied thing with a power"), Paid.Rarity == EGloamRarity::Storied && Paid.IsValid());
	TestTrue(TEXT("The same whoever pays"), Print(Paid) == Print(GloamFinds::Pay(Load, EGloamRarity::Storied)));
	GloamFinds::Note(Owed, Paid.Rarity);
	TestFalse(TEXT("Then it begins anew"), GloamFinds::OwesStoried(Owed));

	for (int32 Road = 1; Road <= 5; ++Road) { GloamFinds::RoadDone(Owed, Road * 5); }
	TestEqual(TEXT("Roads above floor 25 do not count"), Owed.RoadsWithoutRed, 0);
	for (int32 Road = 6; Road < 6 + GloamFinds::RedAfter; ++Road) { TestFalse(TEXT("No boss pays yet"), GloamFinds::OwesRed(Owed, Road * 5)); GloamFinds::RoadDone(Owed, Road * 5); }
	TestTrue(TEXT("The boss after twelve roads does"), GloamFinds::OwesRed(Owed, 90));
	TestFalse(TEXT("Nobody but a boss"), GloamFinds::OwesRed(Owed, 91));
	GloamFinds::Note(Owed, EGloamRarity::Abyssal);
	GloamFinds::RoadDone(Owed, 90);
	TestEqual(TEXT("A road with a red thing starts the count anew"), Owed.RoadsWithoutRed, 0);
	GloamFinds::RoadDone(Owed, 95);
	TestEqual(TEXT("And the next road without one counts"), Owed.RoadsWithoutRed, 1);

	TestEqual(TEXT("Up here the bench speaks of one thing"), GloamFinds::BenchLines(Owed, 10).Num(), 1);
	TestEqual(TEXT("Down there of both"), GloamFinds::BenchLines(Owed, 60).Num(), 2);
	Owed.FloorsWithoutStoried = -5;
	Owed.RoadsWithoutRed = MAX_int32;
	GloamFinds::Repair(Owed);
	TestTrue(TEXT("A broken save is mended"), Owed.FloorsWithoutStoried == 0 && Owed.RoadsWithoutRed < 100000);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFindsPlaceTest, "Gloamdelve.Finds.PlaceLeans", GloamFindsTestsLocal::Flags)
bool FGloamFindsPlaceTest::RunTest(const FString& Parameters)
{
	using namespace GloamFindsTestsLocal;
	const FGloamNamedRow* There = GloamArmoury::Named().FindByPredicate([](const FGloamNamedRow& Row) { return Row.Region < EGloamBiome::Count && Row.Rarity == EGloamRarity::Storied; });
	const FGloamNamedRow* His = GloamArmoury::Named().FindByPredicate([](const FGloamNamedRow& Row) { return Row.Boss < EGloamFoeKind::Count && Row.Rarity == EGloamRarity::Storied; });
	if (!TestTrue(TEXT("Some names belong to a region, some to a boss"), There && His)) { return false; }
	const auto ClassOf = [](const FGloamNamedRow& Row)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Row.Base);
		for (int32 Class = 0; Base && Class < GloamCount<EGloamHeroClass>(); ++Class) { if ((Base->ClassMask & (1u << Class)) != 0) { return static_cast<EGloamHeroClass>(Class); } }
		return EGloamHeroClass::Wizard;
	};

	// What floors pay out in this region and in none, and what its boss drops and an elite beside him.
	constexpr int32 Floors = 6000;
	const auto Pays = [&ClassOf](const FGloamNamedRow& Row, EGloamBiome Region)
	{
		int32 Of = 0;
		for (int32 Seed = 1; Seed <= Floors; ++Seed)
		{
			GloamFinds::FLoad Load = MakeLoad(Seed * 7907, 41, ClassOf(Row));
			Load.Region = Region;
			const FGloamNamedRow* Name = GloamArmoury::NameOf(GloamFinds::Pay(Load, EGloamRarity::Storied));
			Of += Name && Name->Region == Row.Region ? 1 : 0;
		}
		return Of;
	};
	const int32 Here = Pays(*There, There->Region);
	const int32 Nowhere = Pays(*There, EGloamBiome::Count);
	AddInfo(FString::Printf(TEXT("Names of the region in %d Storied finds: %d there, %d elsewhere"), Floors, Here, Nowhere));
	TestTrue(TEXT("A region brings its own names more often"), Here > Nowhere * 3 / 2 && Nowhere > 0);

	const auto Drops = [His, &ClassOf](EGiver Kind)
	{
		int32 Of = 0;
		GloamFinds::FKeeper Keeper;
		for (int32 Seed = 1; Seed <= Floors; ++Seed)
		{
			GloamFinds::FLoad Load = MakeLoad(Seed * 7907, 40, ClassOf(*His));
			Load.Boss = His->Boss;
			FGiver One;
			One.Which = 1;
			One.Kind = Kind;
			One.AtLeast = EGloamRarity::Storied;
			for (const FGloamItem& Item : GloamFinds::Open(Load, One, Keeper).Items)
			{
				const FGloamNamedRow* Name = GloamArmoury::NameOf(Item);
				Of += Name && Name->Boss == His->Boss ? 1 : 0;
			}
		}
		return Of;
	};
	const int32 OfBoss = Drops(EGiver::Boss);
	const int32 OfElite = Drops(EGiver::Elite);
	AddInfo(FString::Printf(TEXT("Names of the boss in %d floors: %d from the boss, %d from an elite"), Floors, OfBoss, OfElite));
	TestTrue(TEXT("A boss drops what is told of him"), OfBoss > 0);

	// Weapon finds know whom they are for, and a floor that is opened again says the same although he took up another weapon since.
	FGloamHeroSave Hero = MakeHero(EGloamHeroClass::Wizard);
	Hero.FloorVisits = 50;
	GloamArmoury::Held(Hero, TEXT("Lampstaff"));
	GloamFinds::FLoad Load = MakeLoad(77, 20, EGloamHeroClass::Wizard);
	Load.Finder = GloamArmoury::FinderOf(Hero);
	Load.bKnowsFinder = true;
	TestTrue(TEXT("He fights with a staff"), Load.Finder.Lately.Num() == 1 && Load.Finder.Kinds.Contains(FName(TEXT("Lampstaff"))));
	int32 Weapons = 0;
	int32 Known = 0;
	for (int32 Seed = 1; Seed <= 8000; ++Seed)
	{
		Load.Seed = Seed * 31;
		const FGloamItem Item = GloamFinds::Pay(Load, EGloamRarity::Etched);
		const FGloamKindRow* Kind = GloamArmoury::Kind(Item.Base);
		Weapons += Kind ? 1 : 0;
		Known += Kind && Load.Finder.Lately.Contains(Kind->Family) ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("Of %d weapons %d are of the family in hand"), Weapons, Known));
	TestTrue(TEXT("Weapon finds suit the hand, not always"), Known * 100 > Weapons * 50 && Known * 100 < Weapons * 80);
	return true;
}

#endif
