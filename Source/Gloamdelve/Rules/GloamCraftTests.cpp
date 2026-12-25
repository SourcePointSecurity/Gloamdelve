// Automation tests of patterns and improving. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Craft; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamForge.h"
#include "Rules/GloamParts.h"
#include "UObject/Package.h"

namespace GloamCraftTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	using ERarity = EGloamRarity;
	const ERarity Better[] = { ERarity::Gilded, ERarity::Storied, ERarity::Matched, ERarity::Moonlit, ERarity::Abyssal };

	FGloamHeroSave Rich(int32 Level = 20, EGloamHeroClass Who = EGloamHeroClass::Wizard)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid(1, 2, 3, 4);
		Data.HeroName = TEXT("Test");
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.DeepestFloor = 30;
		Data.HeroSeed = 5;
		Data.Filings = 10000000;
		for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index) { GloamParts::Add(Data, static_cast<EGloamPart>(Index), GloamParts::Most); }
		Data.Pack.SetNum(GloamConst::PackSize);
		return Data;
	}

	UGloamHero* Loaded(const FGloamHeroSave& Data)
	{
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Data);
		return Hero;
	}

	FGloamItem Found(int32 Seed, ERarity Rarity, int32 Level = 20, EGloamSlot Slot = EGloamSlot::None, EGloamHeroClass Who = EGloamHeroClass::Wizard)
	{
		FRandomStream Rng(Seed);
		return GloamRules::RollItem(Rng, Level, Rarity, Slot, Who);
	}

	// Up to that step, without paying.
	FGloamItem Grown(const FGloamHeroSave& Hero, FGloamItem Item, int32 Step, int32 Choice = 0)
	{
		while (Item.Step < Step) { Item = GloamCraft::Improved(Hero, Item, Choice); }
		return Item;
	}

	bool Same(const FGloamItem& A, const FGloamItem& B)
	{
		bool bSame = A.Id == B.Id && A.Base == B.Base && A.Name == B.Name && A.Rarity == B.Rarity && A.Step == B.Step && A.LentPower == B.LentPower && A.Affixes.Num() == B.Affixes.Num();
		for (int32 Index = 0; bSame && Index < A.Affixes.Num(); ++Index)
		{
			bSame = A.Affixes[Index].Stat == B.Affixes[Index].Stat && A.Affixes[Index].Value == B.Affixes[Index].Value;
		}
		return bSame;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftCostTest, "Gloamdelve.Craft.Costs", GloamCraftTestsLocal::Flags)
bool FGloamCraftCostTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	const FGloamItem Item = Found(1, ERarity::Gilded, 10, EGloamSlot::Chest);
	const int32 Region[] = { 0, 4, 6, 8, 12, 16 };
	const int32 Foe[] = { 0, 0, 3, 5, 8, 12 };
	const int32 Filings[] = { 0, 120, 240, 440, 760, 1200 };               // level 10 doubles the table
	for (int32 Step = 1; Step <= GloamCraft::TopStep; ++Step)
	{
		const GloamCraft::FBill Bill = GloamCraft::Price(Item, Step);
		TestEqual(FString::Printf(TEXT("Filings of step %d"), Step), Bill.Filings, Filings[Step]);
		TestEqual(FString::Printf(TEXT("Region of step %d"), Step), Bill.Parts.FindRef(EGloamPart::HallBrass), Region[Step]);
		TestEqual(FString::Printf(TEXT("Foe of step %d"), Step), Bill.Parts.FindRef(EGloamPart::ShellPlate), Foe[Step]);
	}
	TestTrue(TEXT("The last step asks for a token"), GloamCraft::Price(Item, 5).Parts.Num() == 3);
	TestTrue(TEXT("There is no sixth step"), GloamCraft::Price(Item, 6).Parts.Num() == 0);
	TestTrue(TEXT("Etched things cannot"), !GloamCraft::MayImprove(Found(2, ERarity::Etched)));
	TestTrue(TEXT("Abyssal ones cost more"), GloamCraft::Price(Found(3, ERarity::Abyssal, 10, EGloamSlot::Chest), 5).Filings > 1200);

	// Missing parts: others of the same group, two for one. And nothing is taken when it is not enough.
	FGloamHeroSave Hero = Rich();
	Hero.Pack[0] = Item;
	Hero.Parts.Reset();
	GloamParts::Add(Hero, EGloamPart::HallBrass, 1);
	GloamParts::Add(Hero, EGloamPart::KelpCord, 5);
	TestTrue(TEXT("Not enough"), !GloamCraft::Improve(Hero, 0, INDEX_NONE) && Hero.Filings == 10000000 && GloamParts::Have(Hero, EGloamPart::KelpCord) == 5);
	GloamParts::Add(Hero, EGloamPart::KelpCord, 1);
	const GloamCraft::FBill Mixed = GloamCraft::BillFor(Hero, Hero.Pack[0]);
	TestTrue(TEXT("Stand-ins are told"), Mixed.bStandIns && Mixed.Parts.FindRef(EGloamPart::KelpCord) == 6 && Mixed.Parts.FindRef(EGloamPart::HallBrass) == 1);
	TestTrue(TEXT("They pay"), GloamCraft::Improve(Hero, 0, INDEX_NONE) && Hero.Parts.Num() == 0 && Hero.Filings == 10000000 - 120);

	// A poor purse.
	Hero = Rich();
	Hero.Pack[0] = Item;
	Hero.Filings = 119;
	TestTrue(TEXT("One filing short"), !GloamCraft::Improve(Hero, 0, INDEX_NONE) && Hero.Pack[0].Step == 0 && GloamParts::Have(Hero, EGloamPart::HallBrass) == GloamParts::Most);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftStepsTest, "Gloamdelve.Craft.Steps", GloamCraftTestsLocal::Flags)
bool FGloamCraftStepsTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	for (const ERarity Rarity : Better)
	{
		for (int32 Seed = 0; Seed < 40; ++Seed)
		{
			FGloamHeroSave Hero = Rich();
			const FGloamItem First = Found(Seed, Rarity);
			const FString At = FString::Printf(TEXT("%s: "), *First.Name);
			Hero.Pack[3] = First;
			float Before = GloamCraft::Worth(First);
			for (int32 Step = 1; Step <= GloamCraft::TopStep; ++Step)
			{
				const int32 Offers = GloamCraft::ChoicesFor(Hero, Hero.Pack[3]);
				if (Offers > 0) { TestTrue(At + TEXT("nothing happens without a choice"), !GloamCraft::Improve(Hero, 3, INDEX_NONE) && !GloamCraft::Improve(Hero, 3, Offers)); }
				const FGloamItem Told = GloamCraft::Improved(Hero, Hero.Pack[3], Offers - 1);
				TestTrue(At + TEXT("improves"), GloamCraft::Improve(Hero, 3, Offers - 1));
				TestTrue(At + TEXT("as it was shown"), Same(Told, Hero.Pack[3]));
				const float Now = GloamCraft::Worth(Hero.Pack[3]);
				TestTrue(At + TEXT("worth more"), Now > Before);
				Before = Now;
			}
			const FGloamItem& Last = Hero.Pack[3];
			TestTrue(At + TEXT("no further"), !GloamCraft::Improve(Hero, 3, 0));
			TestTrue(At + TEXT("the same thing"), Last.Id == First.Id && Last.Base == First.Base && Last.Power == First.Power && Last.Set == First.Set && Last.ItemLevel == First.ItemLevel);
			TestEqual(At + TEXT("one line more"), Last.Affixes.Num(), First.Affixes.Num() + 1);
			TestTrue(At + TEXT("the mark"), Last.Name == First.Name + TEXT(" +5"));
			const float Share = GloamCraft::PowerShare(Last, Last.Power);
			const bool bPower = Rarity == ERarity::Storied || Rarity == ERarity::Abyssal;
			TestTrue(At + TEXT("the power"), Last.Power == EGloamPower::None ? Share == 0.f : bPower && FMath::IsNearlyEqual(Share, 1.15f));
			TestTrue(At + TEXT("lent powers for Gilded only"), Last.LentPower == EGloamPower::None || (Rarity == ERarity::Gilded && FMath::IsNearlyEqual(GloamCraft::PowerShare(Last, Last.LentPower), 0.6f)));
			TestEqual(At + TEXT("pieces it stands for"), GloamCraft::SetCount(Last), Rarity == ERarity::Matched ? 2 : 1);

			// Loading leaves it alone.
			TestTrue(At + TEXT("survives a load"), Same(Last, Loaded(Hero)->Data().Pack[3]));
		}
	}
	const FGloamHeroSave Hero = Rich();
	const FGloamItem Weapon = Grown(Hero, Found(9, ERarity::Gilded, 20, EGloamSlot::Weapon), 5);
	TestTrue(TEXT("A Gilded weapon borrows a power"), Weapon.LentPower != EGloamPower::None && GloamCraft::PowerBits(Weapon) == 1ull << static_cast<uint32>(Weapon.LentPower));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftScaleTest, "Gloamdelve.Craft.Scale", GloamCraftTestsLocal::Flags)
bool FGloamCraftScaleTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	FGloamItem Item = Found(4, ERarity::Storied, 20, EGloamSlot::Weapon);
	for (const FGloamAffix& Line : Item.Affixes) { TestEqual(TEXT("Step 0 changes nothing"), GloamCraft::Shown(Item, Line).Value, Line.Value); }
	const TArray<FGloamAffix> Plain = GloamRules::BaseStats(Item);
	const float Shares[] = { 1.f, 1.03f, 1.06f, 1.10f, 1.14f, 1.20f };
	for (int32 Step = 0; Step <= GloamCraft::TopStep; ++Step)
	{
		Item.Step = Step;
		TestTrue(TEXT("The scale of the design"), FMath::IsNearlyEqual(GloamCraft::LineScale(Item), Shares[Step]));
	}
	TestTrue(TEXT("Its own stats grow a little"), GloamRules::BaseStats(Item)[0].Value >= Plain[0].Value && GloamCraft::BaseScale(Item) < 1.05f);

	FGloamAffix Power;
	Power.Stat = EGloamStat::SpellPower;
	Power.Value = 0.1f;
	TestTrue(TEXT("Percent"), FMath::IsNearlyEqual(GloamCraft::Shown(Item, Power).Value, 0.12f));
	FGloamAffix Ranks;
	Ranks.Stat = EGloamStat::SpellRanks;
	Ranks.Value = 1.f;
	TestEqual(TEXT("Whole ranks stay whole"), GloamCraft::Shown(Item, Ranks).Value, 1.f);

	// The sheet counts what is shown, and so does the comparison in the satchel.
	FGloamHeroSave Data = Rich();
	FGloamItem Amulet = Found(5, ERarity::Gilded, 20, EGloamSlot::Amulet);
	Amulet.Affixes.Reset();
	Amulet.Affixes.Add(Power);
	const auto OwnPower = [](const FGloamItem& Of)               // what the base gives of it, which grows by another share
	{
		float Sum = 0.f;
		for (const FGloamAffix& Line : GloamRules::BaseStats(Of)) { Sum += Line.Stat == EGloamStat::SpellPower ? Line.Value : 0.f; }
		return Sum;
	};
	const float OwnBefore = OwnPower(Amulet);
	Data.Worn.Add(EGloamSlot::Amulet, Amulet);
	const float Before = GloamRules::BuildSheet(Data, TArray<FGloamAffix>()).Totals[GloamIndex(EGloamStat::SpellPower)];
	Amulet.Step = 5;
	Data.Worn.Add(EGloamSlot::Amulet, Amulet);
	const float After = GloamRules::BuildSheet(Data, TArray<FGloamAffix>()).Totals[GloamIndex(EGloamStat::SpellPower)];
	TestTrue(TEXT("In the sheet"), FMath::IsNearlyEqual(After - Before - (OwnPower(Amulet) - OwnBefore), 0.02f, 0.0005f));
	FGloamHeroSave Bare = Rich();
	const UGloamHero* Hero = Loaded(Bare);
	const float Tried = Hero->Preview(Amulet, EGloamSlot::Amulet).Totals[GloamIndex(EGloamStat::SpellPower)] - Hero->Sheet().Totals[GloamIndex(EGloamStat::SpellPower)];
	TestTrue(TEXT("In the comparison"), FMath::IsNearlyEqual(Tried - OwnPower(Amulet), 0.12f, 0.0005f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftChoicesTest, "Gloamdelve.Craft.Choices", GloamCraftTestsLocal::Flags)
bool FGloamCraftChoicesTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	for (int32 Seed = 0; Seed < 60; ++Seed)
	{
		FGloamHeroSave Hero = Rich();
		const FGloamItem Item = Grown(Hero, Found(Seed, Better[Seed % 5]), 2);
		const TArray<FGloamAffix> Three = GloamCraft::LineChoices(Hero, Item);
		TestEqual(TEXT("Three lines"), Three.Num(), 3);
		Hero.Filings -= 777;                                    // spending, killing and loading change nothing
		Hero.Kills += 13;
		const TArray<FGloamAffix> Again = GloamCraft::LineChoices(Loaded(Hero)->Data(), Item);
		for (int32 Index = 0; Index < Three.Num() && Index < Again.Num(); ++Index)
		{
			TestTrue(TEXT("The same three"), Three[Index].Stat == Again[Index].Stat && Three[Index].Value == Again[Index].Value);
			TestTrue(TEXT("Not one it has"), !Item.Affixes.ContainsByPredicate([&](const FGloamAffix& Line) { return Line.Stat == Three[Index].Stat; }));
			for (int32 Other = 0; Other < Index; ++Other) { TestTrue(TEXT("All different"), Three[Other].Stat != Three[Index].Stat); }
		}
	}
	for (int32 Class = 0; Class < GloamCount<EGloamHeroClass>(); ++Class)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Class);
		const FGloamHeroSave Hero = Rich(20, Who);
		const FGloamItem Weapon = Grown(Hero, Found(Class, ERarity::Gilded, 20, EGloamSlot::Weapon, Who), 4);
		const TArray<EGloamPower> Powers = GloamCraft::PowerChoices(Hero, Weapon);
		TestTrue(TEXT("Every class has powers for a weapon"), Powers.Num() > 0 && Powers.Num() <= 3);
		for (const EGloamPower Power : Powers) { TestTrue(TEXT("And can use them"), (GloamRulesInner::Power(Power).ClassMask & GloamRulesInner::ClassBit(Who)) != 0); }
		TestTrue(TEXT("The same ones again"), Powers == GloamCraft::PowerChoices(Hero, Weapon));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftNamesTest, "Gloamdelve.Craft.NamesAndBench", GloamCraftTestsLocal::Flags)
bool FGloamCraftNamesTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	for (const ERarity Rarity : Better)
	{
		FGloamHeroSave Data = Rich();
		const FGloamItem Item = Grown(Data, Found(21, Rarity), 4);
		FGloamItem Twice = Item;
		GloamCraft::MarkName(Twice);
		TestEqual(TEXT("Marked once"), Twice.Name, Item.Name);
		Data.Pack[0] = Item;
		UGloamHero* Hero = Loaded(Data);
		TestTrue(TEXT("Reforged"), Hero->Reforge(0));
		TestTrue(TEXT("It keeps step, mark and the added line"), Hero->Data().Pack[0].Step == 4 && Hero->Data().Pack[0].Name.EndsWith(TEXT(" +4"))
			&& Hero->Data().Pack[0].Affixes.Num() >= (Rarity == ERarity::Gilded ? 4 : Item.Affixes.Num()));
		TestTrue(TEXT("One line anew"), Hero->RerollLine(0, 0));
		TestTrue(TEXT("Still marked"), Hero->Data().Pack[0].Name.EndsWith(TEXT(" +4")) && !Hero->Data().Pack[0].Name.Contains(TEXT("+4 +4")));
		TestTrue(TEXT("Raised"), Hero->Raise(0));
		TestTrue(TEXT("Marked at its new level"), Hero->Data().Pack[0].ItemLevel == 30 && Hero->Data().Pack[0].Step == 4 && Hero->Data().Pack[0].Name.EndsWith(TEXT(" +4")));
	}
	FGloamItem Odd;
	Odd.Base = TEXT("HawserRing");
	Odd.Name = TEXT("Plus + minus");
	GloamCraft::MarkName(Odd);
	TestEqual(TEXT("Only a mark is a mark"), Odd.Name, FString(TEXT("Plus + minus")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftRepairTest, "Gloamdelve.Craft.Repair", GloamCraftTestsLocal::Flags)
bool FGloamCraftRepairTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	FGloamHeroSave Data = Rich();
	const FGloamItem Old = Found(31, ERarity::Gilded, 20, EGloamSlot::Weapon);
	Data.Pack[0] = Old;                                         // as a hero of an earlier version has it
	Data.Pack[1] = Old;
	Data.Pack[1].Id = FGuid(9, 9, 9, 1);
	Data.Pack[1].Step = 4000000;
	Data.Pack[1].LentPower = static_cast<EGloamPower>(250);
	Data.Pack[2] = Old;
	Data.Pack[2].Id = FGuid(9, 9, 9, 2);
	Data.Pack[2].Step = -7;
	Data.Pack[2].LentPower = EGloamPower::SplitWick;
	Data.Pack[3] = Found(32, ERarity::Etched);
	Data.Pack[3].Step = 3;
	const UGloamHero* Hero = Loaded(Data);
	const TArray<FGloamItem>& Pack = Hero->Data().Pack;
	TestTrue(TEXT("An old thing is untouched"), Same(Pack[0], Old));
	TestTrue(TEXT("Too many steps become five, and the power is a real one"), Pack[1].Step == 5 && Pack[1].LentPower > EGloamPower::None && Pack[1].LentPower < EGloamPower::Count);
	TestTrue(TEXT("Less than none becomes none"), Pack[2].Step == 0 && Pack[2].LentPower == EGloamPower::None);
	TestEqual(TEXT("What cannot be improved has no steps"), Pack[3].Step, 0);
	const TArray<FGloamItem> Once = Pack;
	const UGloamHero* Second = Loaded(Hero->Data());
	for (int32 Index = 0; Index < 4; ++Index) { TestTrue(TEXT("A second load changes nothing"), Same(Once[Index], Second->Data().Pack[Index])); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftSalvageTest, "Gloamdelve.Craft.Salvage", GloamCraftTestsLocal::Flags)
bool FGloamCraftSalvageTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	FGloamHeroSave Data = Rich();
	const FGloamItem Item = Grown(Data, Found(41, ERarity::Gilded, 20, EGloamSlot::Chest), 5);
	Data.Parts.Reset();
	Data.Pack[0] = Item;
	Data.Pack[1] = Found(42, ERarity::Gilded, 20, EGloamSlot::Chest);
	UGloamHero* Hero = Loaded(Data);
	TestTrue(TEXT("Salvaged"), Hero->Salvage(0));
	TestEqual(TEXT("Half of 46"), GloamParts::Have(Hero->Data(), EGloamPart::HallBrass), 23);
	TestEqual(TEXT("Half of 28"), GloamParts::Have(Hero->Data(), EGloamPart::ShellPlate), 14);
	TestTrue(TEXT("What was never improved gives none"), Hero->Salvage(1) && GloamParts::Have(Hero->Data(), EGloamPart::HallBrass) == 23);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftSetsTest, "Gloamdelve.Craft.Sets", GloamCraftTestsLocal::Flags)
bool FGloamCraftSetsTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	const FGloamSetInfo* Set = GloamRules::FindSet(TEXT("KelpKing"));
	if (!TestNotNull(TEXT("The set"), Set)) { return false; }
	FGloamHeroSave Data = Rich();
	TestTrue(TEXT("Not known yet"), !GloamCraft::KnowsSet(Data, Set->Id));
	const auto Piece = [Set](int32 Index, int32 Step)
	{
		FGloamItem Item;
		Item.Id = FGuid(7, 7, 7, Index + 1);
		Item.Base = Set->Pieces[Index];
		Item.Rarity = ERarity::Matched;
		Item.Set = Set->Id;
		Item.ItemLevel = 20;
		Item.Step = Step;
		return Item;
	};
	const auto SlotOf = [Set](int32 Index) { return GloamRules::FindBase(Set->Pieces[Index])->Slot; };
	Data.Worn.Add(SlotOf(0), Piece(0, 4));
	TestEqual(TEXT("One is one"), GloamRules::PiecesWorn(Data, Set->Id), 1);
	Data.Worn.Add(SlotOf(0), Piece(0, 5));
	TestEqual(TEXT("At the last step it is two"), GloamRules::PiecesWorn(Data, Set->Id), 2);
	const FGloamSheet Alone = GloamRules::BuildSheet(Data, TArray<FGloamAffix>());
	Data.Worn.Add(SlotOf(1), Piece(1, 5));
	TestEqual(TEXT("Only once for a set"), GloamRules::PiecesWorn(Data, Set->Id), 3);
	Data.Worn.Add(SlotOf(2), Piece(2, 5));
	Data.Worn.Add(SlotOf(3), Piece(3, 5));
	TestEqual(TEXT("Never more than there are"), GloamRules::PiecesWorn(Data, Set->Id), Set->Pieces.Num());

	// What two pieces give is there with the one that counts twice, at its own level.
	if (Set->Two.Num() > 0)
	{
		FGloamHeroSave Less = Rich();
		Less.Worn.Add(SlotOf(0), Piece(0, 4));
		const int32 Stat = GloamIndex(Set->Two[0].Stat);
		TestTrue(TEXT("Two pieces' worth"), Alone.Totals[Stat] > GloamRules::BuildSheet(Less, TArray<FGloamAffix>()).Totals[Stat]);
	}

	// Whoever held a piece knows the set, also after it is gone and after a load.
	UGloamHero* Hero = Loaded(Rich());
	TestTrue(TEXT("Picked up"), Hero->AddItem(Piece(0, 0)));
	TestTrue(TEXT("And salvaged"), Hero->Salvage(0));
	TestTrue(TEXT("Still known"), GloamCraft::KnowsSet(Loaded(Hero->Data())->Data(), Set->Id));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftMakeTest, "Gloamdelve.Craft.Make", GloamCraftTestsLocal::Flags)
bool FGloamCraftMakeTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	const EGloamPart Foes[] = { EGloamPart::ShellPlate, EGloamPart::EelNerve, EGloamPart::MothWax, EGloamPart::Quill, EGloamPart::BoarTusk, EGloamPart::ToothedWheel };
	for (int32 Class = 0; Class < GloamCount<EGloamHeroClass>(); ++Class)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Class);
		for (int32 Slot = 1; Slot < GloamIndex(EGloamSlot::RingRight); ++Slot)
		{
			const TArray<FName> Bases = GloamCraft::BasesFor(Who, static_cast<EGloamSlot>(Slot));
			TestTrue(TEXT("Something for every place"), Bases.Num() > 0);
			for (int32 Part = 1; Bases.Num() > 0 && Part < GloamCount<EGloamPart>(); ++Part)
			{
				if (GloamParts::GroupOf(static_cast<EGloamPart>(Part)) != GloamParts::EGroup::Region) { continue; }
				GloamCraft::FPattern Pattern;
				Pattern.Base = Bases[Part % Bases.Num()];
				Pattern.Rarity = Part % 2 == 0 ? ERarity::Gilded : ERarity::Etched;
				Pattern.Region = static_cast<EGloamPart>(Part);
				Pattern.Foe = Foes[(Part + Slot) % 6];
				FGloamHeroSave Hero = Rich(20, Who);
				FGloamHeroSave Copy = Hero;
				const FGloamItem Made = GloamCraft::Make(Hero, Pattern);
				const EGloamStat Sure = GloamCraft::SureStat(Pattern.Base, Pattern.Region, Who);
				TestTrue(TEXT("Every region gives a line on everything"), Sure != EGloamStat::Count);
				TestTrue(TEXT("The sure line"), Made.Affixes.ContainsByPredicate([Sure](const FGloamAffix& Line) { return Line.Stat == Sure; }));
				TestTrue(TEXT("As ordered"), Made.Base == Pattern.Base && Made.Rarity == Pattern.Rarity && Made.ItemLevel == 22 && Made.Power == EGloamPower::None && !Made.Name.IsEmpty());
				TestTrue(TEXT("As many lines as a found one"), Made.Affixes.Num() >= (Pattern.Rarity == ERarity::Etched ? 1 : 3) && Made.Affixes.Num() <= (Pattern.Rarity == ERarity::Etched ? 2 : 4));
				TestTrue(TEXT("The same again after a load"), Same(Made, GloamCraft::Make(Copy, Pattern)));
				TestTrue(TEXT("It lies in the satchel, and a load leaves it"), Same(Made, Loaded(Hero)->Data().Pack[0]));
				TestTrue(TEXT("Paid"), Hero.Filings < 10000000 && GloamParts::Have(Hero, Pattern.Region) < GloamParts::Most && GloamParts::Have(Hero, Pattern.Foe) < GloamParts::Most);
			}
		}
	}

	// Leaning: a boar's tusk makes Spell Power likelier than it is on a found thing.
	int32 MadeWith = 0;
	int32 FoundWith = 0;
	const auto HasPower = [](const FGloamItem& Item) { return Item.Affixes.ContainsByPredicate([](const FGloamAffix& Line) { return Line.Stat == EGloamStat::SpellPower; }) ? 1 : 0; };
	GloamCraft::FPattern Pattern;
	Pattern.Base = GloamCraft::BasesFor(EGloamHeroClass::Wizard, EGloamSlot::Weapon)[0];
	Pattern.Rarity = ERarity::Gilded;
	Pattern.Region = EGloamPart::ReefSplinter;
	Pattern.Foe = EGloamPart::BoarTusk;
	for (int32 Index = 0; Index < 400; ++Index)
	{
		FGloamHeroSave Hero = Rich();
		Hero.Kills = Index;
		MadeWith += HasPower(GloamCraft::Make(Hero, Pattern));
		FoundWith += HasPower(Found(Index, ERarity::Gilded, 22, EGloamSlot::Weapon));
	}
	TestTrue(TEXT("Leaning"), MadeWith > FoundWith * 5 / 4);

	// What cannot be made.
	FText Why;
	FGloamHeroSave Hero = Rich();
	const auto Refused = [&Why, &Hero](GloamCraft::FPattern Wrong)
	{
		Why = FText();
		return !GloamCraft::MayMake(Hero, Wrong, &Why) && !Why.IsEmpty() && !GloamCraft::Make(Hero, Wrong).IsValid() && Hero.Filings == 10000000;
	};
	GloamCraft::FPattern Wrong = Pattern;
	Wrong.Rarity = ERarity::Storied;
	TestTrue(TEXT("Storied"), Refused(Wrong));
	Wrong.Rarity = ERarity::Matched;
	Wrong.Set = TEXT("KelpKing");
	Wrong.Base = TEXT("HawserRing");
	TestTrue(TEXT("A set nobody has seen"), Refused(Wrong));
	Hero.Goals.Add(FName(TEXT("Craft.Set.KelpKing")), 1);
	const FGloamItem Ring = GloamCraft::Make(Hero, Wrong);
	TestTrue(TEXT("A known one"), Ring.Set == Wrong.Set && Ring.Affixes.Num() == 4);
	Hero = Rich();
	Wrong = Pattern;
	Wrong.Region = EGloamPart::BoarTusk;
	TestTrue(TEXT("Two foes"), Refused(Wrong));
	for (FGloamItem& Cell : Hero.Pack) { Cell = Found(1, ERarity::Etched); }
	TestTrue(TEXT("A full satchel"), Refused(Pattern));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftBalanceTest, "Gloamdelve.Craft.Balance", GloamCraftTestsLocal::Flags)
bool FGloamCraftBalanceTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	constexpr int32 Count = 400;
	const FGloamHeroSave Hero = Rich();
	for (const int32 Level : { 8, 20, 60 })
	{
		float Fresh[GloamCount<EGloamRarity>()] = {};
		float Full[GloamCount<EGloamRarity>()] = {};
		float BestGilded = 0.f;
		float WorstAbyssal = TNumericLimits<float>::Max();
		for (const ERarity Rarity : Better)
		{
			if (Rarity == ERarity::Matched && Level < GloamConst::MatchedFromFloor) { continue; }      // there are none yet
			for (int32 Seed = 0; Seed < Count; ++Seed)
			{
				const FGloamItem Item = Found(Seed * 7 + Level, Rarity, Level);
				const float Before = GloamCraft::Worth(Item);
				const float Then = GloamCraft::Worth(Grown(Hero, Item, 5, Seed % 3));
				Fresh[GloamIndex(Item.Rarity)] += Before / Count;
				Full[GloamIndex(Item.Rarity)] += Then / Count;
				// A cursed one is by design as strong as one rarity more, with a line more. Its price is the curse, which Worth does not weigh.
				if (Rarity == ERarity::Gilded && !GloamForge::IsCursed(Item)) { BestGilded = FMath::Max(BestGilded, Then); }
				if (Rarity == ERarity::Abyssal) { WorstAbyssal = FMath::Min(WorstAbyssal, Before); }
			}
		}
		for (const ERarity Rarity : Better)
		{
			if (Rarity == ERarity::Matched && Level < GloamConst::MatchedFromFloor) { continue; }
			const float Gain = Full[GloamIndex(Rarity)] / Fresh[GloamIndex(Rarity)];
			TestTrue(FString::Printf(TEXT("%s at level %d gains %.3f"), *GloamRules::RarityName(Rarity).ToString(), Level, Gain), Gain > 1.08f && Gain <= 1.25f);
		}
		const float Gilded = Full[GloamIndex(ERarity::Gilded)];
		const float Storied = Fresh[GloamIndex(ERarity::Storied)];
		TestTrue(FString::Printf(TEXT("Level %d: a full Gilded one, %.2f, is about a fresh Storied one, %.2f"), Level, Gilded, Storied), FMath::Abs(Gilded / Storied - 1.f) < 0.1f);
		TestTrue(FString::Printf(TEXT("Level %d: and stays under the weakest Abyssal one, %.2f"), Level, WorstAbyssal), Gilded < WorstAbyssal);
		AddInfo(FString::Printf(TEXT("level %d: best sound Gilded one at its last step %.2f, common Abyssal one %.2f"), Level, BestGilded, Fresh[GloamIndex(ERarity::Abyssal)]));
		TestTrue(FString::Printf(TEXT("Level %d: the best of them, %.2f, stays under a common Abyssal one, %.2f"), Level, BestGilded, Fresh[GloamIndex(ERarity::Abyssal)]), BestGilded < Fresh[GloamIndex(ERarity::Abyssal)]);
	}

	// Made against found, both fresh, of one rarity and level. The rolls come from the same ranges; only what they fall on differs.
	for (const ERarity Rarity : { ERarity::Etched, ERarity::Gilded })
	{
		float MadeWorth = 0.f;
		float FoundWorth = 0.f;
		for (int32 Seed = 0; Seed < Count; ++Seed)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(1 + Seed % 8);
			const TArray<FName> Bases = GloamCraft::BasesFor(EGloamHeroClass::Wizard, Slot);
			GloamCraft::FPattern Pattern;
			Pattern.Base = Bases[Seed % Bases.Num()];
			Pattern.Rarity = Rarity;
			FGloamHeroSave Purse = Rich();
			Purse.Kills = Seed;
			MadeWorth += GloamCraft::Worth(GloamCraft::Make(Purse, Pattern));
			FoundWorth += GloamCraft::Worth(Found(Seed, Rarity, 22, Slot));
		}
		const float Share = MadeWorth / FoundWorth;
		TestTrue(FString::Printf(TEXT("Made is worth %.3f of found"), Share), Share >= 0.90f && Share <= 1.05f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCraftPowersTest, "Gloamdelve.Craft.Powers", GloamCraftTestsLocal::Flags)
bool FGloamCraftPowersTest::RunTest(const FString&)
{
	using namespace GloamCraftTestsLocal;
	TestEqual(TEXT("A whole power changes nothing"), GloamCraft::SkillShare(1.f), 1.f);
	TestTrue(TEXT("More and less"), GloamCraft::SkillShare(1.15f) > 1.f && GloamCraft::SkillShare(0.6f) < 1.f && GloamCraft::SkillShare(0.f) == 1.f);
	for (int32 Full = 1; Full < 9; ++Full) { TestEqual(TEXT("As many as before"), GloamCraft::HowMany(Full, 1.f), Full); }
	TestTrue(TEXT("Never none"), GloamCraft::HowMany(1, 0.6f) == 1 && GloamCraft::HowMany(3, 0.6f) == 2 && GloamCraft::HowMany(3, 0.f) == 0);

	// Worn twice, the stronger one counts.
	FGloamHeroSave Hero = Rich();
	FGloamItem Item;
	Item.Base = TEXT("HawserRing");
	Item.Rarity = ERarity::Gilded;
	Item.Step = 5;
	Item.LentPower = EGloamPower::EchoStep;
	Hero.Worn.Add(EGloamSlot::RingLeft, Item);
	TestTrue(TEXT("Lent"), FMath::IsNearlyEqual(GloamCraft::PowerShare(Hero, EGloamPower::EchoStep), 0.6f));
	Item.Rarity = ERarity::Storied;
	Item.Step = 0;
	Item.LentPower = EGloamPower::None;
	Item.Power = EGloamPower::EchoStep;
	Hero.Worn.Add(EGloamSlot::RingRight, Item);
	TestEqual(TEXT("Its own"), GloamCraft::PowerShare(Hero, EGloamPower::EchoStep), 1.f);
	TestTrue(TEXT("In the mask"), GloamRules::BuildSheet(Hero, TArray<FGloamAffix>()).Has(EGloamPower::EchoStep));
	TestEqual(TEXT("Nobody has that"), GloamCraft::PowerShare(Hero, EGloamPower::SplitWick), 0.f);
	return true;
}

#endif
