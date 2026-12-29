#include "Ui/GloamGearFinder.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamStarSigns.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamGearFinderTest, "Gloamdelve.Ui.GearFinder",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamGearFinderTest::RunTest(const FString& Parameters)
{
	using F = FGloamGearFinder;
	using S = EGloamSlot;
	using R = EGloamRarity;
	UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
	FGloamHeroSave Save;
	Save.Id = FGuid(41731, 19, 62, 811);
	Save.HeroSeed = 84141;
	Save.HeroClass = EGloamHeroClass::Wizard;
	Save.Level = 65;
	Save.HeroName = TEXT("Gear test");
	Hero->LoadFrom(Save);
	F Finder;
	Finder.Open(*Hero, INDEX_NONE);
	Finder.Next(1);
	TestEqual(TEXT("Empty selection is safe"), Finder.Selected().Index, INDEX_NONE);
	Finder.Group(-1);
	TestTrue(TEXT("Wraps upwards"), Finder.Filter() == F::Locked);
	Finder.Close();
	TestFalse(TEXT("Close"), Finder.Active());

	FRandomStream Roll(7793);
	auto Item = [&](S Slot, R Rarity = R::Gilded)
	{
		FGloamItem It = GloamRules::RollItem(Roll, 65, Rarity, Slot, Save.HeroClass);
		It.bSeen = false;
		return It;
	};
	FGloamItem Left = Item(S::RingLeft);
	GloamStarSigns::Scatter(Left, 554, 65, true, true, false);
	Save.Worn.Add(S::RingLeft, Left);
	Save.Worn.Add(S::RingRight, Item(S::RingLeft, R::Plain));
	Save.Pack.SetNum(GloamConst::PackSize);
	Save.Pack[1] = Item(S::RingLeft);
	Save.Pack[1].Notes = Left.Notes;
	Save.Pack[4] = Item(S::Chest, R::Moonlit);
	Save.Pack[6] = Item(S::Weapon);
	Save.Pack[7] = Item(S::Weapon);
	Save.Pack[7].bLocked = true;
	Save.Pack[10] = Item(S::Amulet);
	Save.Pack[17] = Item(S::Boots);
	Save.LootFocus = S::RingRight;
	Hero->LoadFrom(Save);
	const auto Before = Hero->Data();
	Finder.Open(*Hero, 6);
	TestEqual(TEXT("Selected the existing cell"), Finder.Selected().Index, 6);
	TestEqual(TEXT("Empty cells excluded"), Finder.Total(F::All), 6);
	TestEqual(TEXT("Both hand slots share loot focus"), Finder.Total(F::Favoured), 1);
	TestEqual(TEXT("Two weapons"), Finder.Total(F::Weapons), 2);
	TestEqual(TEXT("Armour"), Finder.Total(F::Armour), 2);
	TestEqual(TEXT("Rings and amulets"), Finder.Total(F::Jewellery), 2);
	TestEqual(TEXT("Locked"), Finder.Total(F::Locked), 1);
	TestEqual(TEXT("Moonlit or better"), Finder.Total(F::Rare), 1);
	Finder.Group(F::Stars);
	TestTrue(TEXT("Can keep a pair by swapping out the right ring"), Finder.Pick(1) && Finder.Selected().Slot == S::RingRight);
	Finder.Group(F::Weapons);
	Finder.Next(-1);
	TestEqual(TEXT("Wrap to last weapon"), Finder.Selected().Index, 7);
	Finder.Next(1);
	TestEqual(TEXT("Wrap to first weapon"), Finder.Selected().Index, 6);
	TestFalse(TEXT("Cannot choose outside current group"), Finder.Pick(1));
	TestEqual(TEXT("Absent item keeps current choice"), Finder.Selected().Index, 6);
	for (int32 I = 0; I < F::Count; ++I)
	{
		const auto Which = static_cast<F::EFilter>(I);
		TestTrue(TEXT("Every group has a name and tip"), *F::Name(Which) && *F::Tip(Which));
		Finder.Group(I);
		float Last = MAX_flt;
		for (int32 J = 0; J < Finder.Total(Which); ++J)
		{
			const auto M = Finder.Selected();
			TestTrue(TEXT("Group membership"), Finder.Includes(M.Index));
			TestTrue(TEXT("Sorted by actual improvement"), M.Score <= Last);
			if (Which == F::Damage || Which == F::Toughness) { TestTrue(TEXT("Gain"), M.Score > 0.f); }
			Last = M.Score;
			Finder.Next(1);
		}
	}
	Finder.Close();
	for (int32 I = 0; I < Before.Pack.Num(); ++I)
	{
		const auto& Now = Hero->Data().Pack[I];
		const auto& Old = Before.Pack[I];
		TestTrue(TEXT("No sorting, locks, dropping or seen changes"), Now.Id == Old.Id && Now.bSeen == Old.bSeen && Now.bLocked == Old.bLocked);
	}
	return true;
}
#endif
