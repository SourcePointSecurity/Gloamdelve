// Tests of the great armoury: tables, the sums behind each blow, weight, finds, and what grows with a hero.
#include "Rules/GloamArmoury.h"
#include "Rules/GloamWeaponMatch.h"
#include "Rules/GloamArsenal.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamArmouryTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave HeroOf(EGloamHeroClass Who, int32 Level = 20)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass = Who;
		Hero.Level = Level;
		Hero.Armoury.bStarted = true;
		Hero.Armoury.bWeightSeen = true;
		return Hero;
	}

	FGloamItem Thing(const TCHAR* Base, EGloamRarity Rarity = EGloamRarity::Gilded, uint32 Number = 7)
	{
		FGloamItem Item = GloamRulesInner::PlainItem(FName(Base), 30);
		Item.Id = FGuid(Number * 2654435761u, Number, Number ^ 0x55u, 3u);
		Item.Rarity = Rarity;
		return Item;
	}

	void Wear(FGloamHeroSave& Hero, const FGloamItem& Item, EGloamSlot Slot = EGloamSlot::None)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
		Hero.Worn.Add(Slot != EGloamSlot::None || !Base ? Slot : Base->Slot, Item);
	}

	EGloamHeroClass OneClass(uint64 Mask)
	{
		for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
		{
			const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
			if ((Mask & GloamRulesInner::ClassBit(Who)) != 0) { return Who; }
		}
		return EGloamHeroClass::Count;
	}

	FGloamItem NamedThing(const FGloamNamedRow& Row, uint32 Number = 7)
	{
		FGloamItem Item = Thing(*Row.Base.ToString(), Row.Rarity, Number);
		GloamArmoury::Finish(Item, Row.Id);
		return Item;
	}
}

// ---------------------------------------------------------------- Tables

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryMatchTest, "Gloamdelve.Armoury.Match", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryMatchTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamWeaponMatch;
	const auto Empty = FGloamHit();
	TestEqual(TEXT("a fresh hit has no weapon"), Empty.BasicHurt, EGloamHurt::Count);
	TestEqual(TEXT("an empty slot has no weapon"), Profile(NAME_None), EGloamHurt::Count);
	TestTrue(TEXT("no invented bonus for an empty slot"), Guide(EGloamHurt::Count).IsEmpty());
	TestEqual(TEXT("unknown foe is neutral"), HideOf(EGloamFoeKind::Count), EGloamHide::None);
	int32 Count = 0;
	int32 Weapons = 0;
	int32 Good = 0, Bad = 0, Even = 0;
	for (const FGloamItemBase& Base : GloamRules::ItemBases())
	{
		FGloamHit Hit;
		Hit.BasicHurt = Profile(Base.Id);
		if (Base.Slot != EGloamSlot::Weapon)
		{
			if (Hit.BasicHurt != EGloamHurt::Count) { AddError(TEXT("non-weapon got a profile")); return false; }
			continue;
		}
		++Weapons;
		const FString Tip = Guide(Hit.BasicHurt);
		if (Tip.IsEmpty() || !Tip.Contains(TEXT("+15%")) || !Tip.Contains(TEXT("-10%")))
		{
			AddError(FString(TEXT("incomplete guide for ")) + Base.Id.ToString()); return false;
		}
		for (const FGloamFoeHide& Foe : Hides())
		{
			++Count;
			const float Factor = Scale(Hit, true, true, 0, HideOf(Foe.Foe));
			const bool bFavour = (Hit.BasicHurt == EGloamHurt::Point && Foe.Hide == EGloamHide::Wrapped)
				|| (Hit.BasicHurt == EGloamHurt::Weight && Foe.Hide == EGloamHide::Hard)
				|| (Hit.BasicHurt == EGloamHurt::Edge && Foe.Hide == EGloamHide::Soft);
			const bool bPoor = (Hit.BasicHurt == EGloamHurt::Point && Foe.Hide == EGloamHide::Soft)
				|| (Hit.BasicHurt == EGloamHurt::Weight && Foe.Hide == EGloamHide::Wrapped)
				|| (Hit.BasicHurt == EGloamHurt::Edge && Foe.Hide == EGloamHide::Hard);
			if (bFavour) { ++Good; }
			else if (bPoor) { ++Bad; }
			else { ++Even; }
			FGloamHit Tick = Hit;
			Tick.bStatus = false;
			if (HideOf(Foe.Foe) != Foe.Hide || Foe.Hide == EGloamHide::None || Factor != (bFavour ? 1.15f : bPoor ? .9f : 1.f)
				|| Scale(Hit, false, true, 0, Foe.Hide) != 1.f || Scale(Tick, true, true, 0, Foe.Hide) != 1.f
				|| Scale(Hit, true, false, 0, Foe.Hide) != 1.f || Scale(Hit, true, true, 1, Foe.Hide) != 1.f
				|| Scale(Empty, true, true, 0, Foe.Hide) != 1.f)
			{
				AddError(FString(TEXT("bad match or secondary effect for ")) + Base.Id.ToString()); return false;
			}
		}
	}
	TestEqual(TEXT("weapon coverage"), Weapons, 535);
	TestEqual(TEXT("all foes"), Hides().Num(), GloamCount<EGloamFoeKind>());
	TestEqual(TEXT("all combinations"), Count, 535 * 193);
	TestTrue(TEXT("all three outcomes exercised"), Good > 0 && Bad > 0 && Even > 0);
	AddInfo(FString::Printf(TEXT("%d matches: %d favorable, %d adverse, %d neutral. Each has five control cases."), Count, Good, Bad, Even));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryTablesTest, "Gloamdelve.Armoury.Tables", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryTablesTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;

	TestEqual(TEXT("kinds"), Kinds().Num(), 535);
	TestEqual(TEXT("distinct off-hands"), Offhands().Num(), 250);
	TestEqual(TEXT("named things"), Named().Num(), 836);
	TestEqual(TEXT("sets"), SetRows().Num(), 225);
	TestEqual(TEXT("pearls"), Pearls().Num(), 12);
	TestEqual(TEXT("engravings"), Engravings().Num(), 12);
	TestEqual(TEXT("choices of mastery"), MasteryRows().Num(), Families().Num() * 7);

	TArray<FName> Seen;
	for (const FGloamItemBase& Base : GloamRules::ItemBases())
	{
		TestFalse(Base.Id.ToString() + TEXT(" stands in the bases once"), Seen.Contains(Base.Id));
		Seen.Add(Base.Id);
		TestFalse(Base.Id.ToString() + TEXT(" has a name"), Base.Name.IsEmpty());
		TestTrue(Base.Id.ToString() + TEXT(" has lines"), Base.Stats.Num() > 0 && Base.ClassMask != 0);
		if (Base.Slot == EGloamSlot::Weapon) { TestTrue(Base.Id.ToString() + TEXT(" has a row"), Kind(Base.Id) != nullptr); }
		if (Base.Slot == EGloamSlot::Offhand) { TestTrue(Base.Id.ToString() + TEXT(" is an off-hand of the table"), Offhand(Base.Id) != nullptr); }
	}
	for (const FGloamFamilyRow& Row : Families())
	{
		TestTrue(Row.Id.ToString() + TEXT(" has three spare blows"), Row.Spare.Num() == 3 && Row.ClassMask != 0);
	}
	for (const FGloamKindRow& Row : Kinds())
	{
		const FString At = Row.Base.ToString() + TEXT(" ");
		const FGloamItemBase* Base = GloamRules::FindBase(Row.Base);
		if (!TestTrue(At + TEXT("has a base and a family"), Base && Family(Row.Family))) { continue; }
		TestTrue(At + TEXT("is a weapon for the classes of its family"), Base->Slot == EGloamSlot::Weapon && (Row.From == 4 || Row.From == 10 || Base->ClassMask == ClassesOf(Row)));
		TestTrue(At + TEXT("has two blows or more"), Row.Row.Num() >= 2 && Row.HeldEnd.Num() >= 1);
		TestTrue(At + TEXT("gathers no longer than a second"), Row.Gather >= 0.4f && Row.Gather <= 1.f);
		TestTrue(At + TEXT("has words"), (Row.Habit.Num() == 0 || !Row.HabitText.IsEmpty()) && !Row.HeldText.IsEmpty() && !Row.StepText.IsEmpty());
		const GloamArsenal::FWeapon& Round4 = GloamArsenal::WeaponOf(Row.Base);
		TestTrue(At + TEXT("is of round four"), (Row.From == 4) == !Round4.Base.IsNone() || Row.From == 10);
		for (const FGloamMove& Move : Row.Row) { TestTrue(At + TEXT("strikes in good time"), Move.Seconds >= 0.1f && Move.Seconds <= 1.6f); }
	}
	for (const FGloamNamedRow& Row : Named())
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Row.Base);
		TestTrue(Row.Id.ToString() + TEXT(" has a base, work and words"), Base && Row.Work.Num() > 0 && !Row.Name.IsEmpty() && !Row.Blurb.IsEmpty());
		TestTrue(Row.Id.ToString() + TEXT(" has a color that brings names"), Grade(Row.Rarity).Named > 0.f);
	}
	for (const FGloamPairRow& Row : Pairs()) { TestTrue(Row.Id.ToString() + TEXT(" joins two that are there"), FindNamed(Row.First) && FindNamed(Row.Second)); }
	for (const FGloamSetRow& Row : SetRows())
	{
		const FGloamSetInfo* Info = GloamRules::FindSet(Row.Id);
		TestTrue(Row.Id.ToString() + TEXT(" is a set of the game"), Info && Info->Power == EGloamSetPower::None && Info->Pieces.Num() == Row.Pieces.Num());
		for (const FName Piece : Row.Pieces)
		{
			const FGloamItemBase* Base = GloamRules::FindBase(Piece);
			TestTrue(Row.Id.ToString() + TEXT(": every class of the set can wear ") + Piece.ToString(), Base && (Row.ClassMask & ~Base->ClassMask) == 0);
			TestFalse(TEXT("a piece has a name"), GloamRulesInner::PieceName(Row.Id, Piece).IsEmpty());
		}
	}
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		// Round two asked for this, and the first look at a class still rests on it.
		int32 Own[2] = {};
		int32 Weapons = 0;
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			const bool bOnly = Base.ClassMask == GloamRulesInner::ClassBit(Who);
			Own[0] += bOnly && Base.Slot == EGloamSlot::Weapon ? 1 : 0;
			Own[1] += bOnly && Base.Slot == EGloamSlot::Offhand ? 1 : 0;
			Weapons += Base.Slot == EGloamSlot::Weapon && Base.ForClass(Who) ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("class %d: %d weapons and %d off-hands of its own, %d weapons in all"), Index, Own[0], Own[1], Weapons), Own[0] >= 3 && Own[1] >= 2 && Weapons >= (Index < 5 ? 18 : 10));
	}
	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const EGloamFoeKind Foe = static_cast<EGloamFoeKind>(Index);
		TestTrue(FString::Printf(TEXT("foe %d has a hide"), Index), Hides().ContainsByPredicate([Foe](const FGloamFoeHide& Each) { return Each.Foe == Foe; }));
	}
	TestTrue(TEXT("names nobody knows"), !Kind(TEXT("NoSuchThing")) && !Family(FName()) && !FindNamed(TEXT("NoSuchThing")));
	TestTrue(TEXT("sets without a power stay off the old list"), GloamRules::SetPowerName(EGloamSetPower::None).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamInstrumentTest, "Gloamdelve.Armoury.Instruments", GloamArmouryTestsLocal::Flags)
bool FGloamInstrumentTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;
	const TCHAR* Ids[] = {TEXT("FogChime"), TEXT("EmberCage"), TEXT("MoonTarge"), TEXT("BeaconVane"), TEXT("Hailglass"), TEXT("ReefHarp")};
	int32 Owners[UE_ARRAY_COUNT(Ids)]{};
	FRandomStream Stream(476003);
	for (int32 H = 0; H < GloamCount<EGloamHeroClass>(); ++H)
	{
		const auto Who = static_cast<EGloamHeroClass>(H);
		TSet<FName> Eligible;
		for (int32 I = 0; I < UE_ARRAY_COUNT(Ids); ++I)
		{
			const FName Name(Ids[I]);
			const auto* Base = GloamRules::FindBase(Name);
			const auto* Row = Offhand(Name);
			if (!TestNotNull(*Name.ToString(), Base) || !TestNotNull(*Name.ToString(), Row) || !Base->ForClass(Who)) { continue; }
			++Owners[I];
			Eligible.Add(Name);
			TestEqual(TEXT("armoury and item agree"), Row->ClassMask, Base->ClassMask);
			TestTrue(TEXT("independent shape"), Base->HeldMesh.ToString() == TEXT("SM_Held") + Name.ToString());
			TestTrue(TEXT("two bonuses and description"), Row->Act.Num() == 2 && !Row->Blurb.IsEmpty());
			auto Hero = HeroOf(Who);
			Wear(Hero, Thing(Ids[I]));
			const auto Works = WorksOf(Hero);
			const auto Sheet = GloamRules::BuildSheet(Hero, {});
			for (const auto& Part : Row->Act)
			{
				const auto Stat = static_cast<EGloamStat>(FMath::RoundToInt(Part.B));
				TestTrue(TEXT("the sheet applies the bonus"), Sheet.Totals[GloamIndex(Stat)] >= Part.A - .0001f);
				TestTrue(TEXT("equipped conditional bonuses are live"), Works.Lines.ContainsByPredicate([&](const FGloamAffix& Line)
				{
					return Line.Stat == Stat && FMath::IsNearlyEqual(Line.Value, Part.A);
				}));
			}
		}
		TestEqual(TEXT("two instruments for each calling"), Eligible.Num(), 2);
		for (int32 N = 0; N < 512 && Eligible.Num(); ++N)
		{
			const auto Drop = PickBase(Stream, EGloamRarity::Plain, EGloamSlot::Offhand, Who, FGloamFindPlace());
			Eligible.Remove(Drop.Base);
			const auto* Base = GloamRules::FindBase(Drop.Base);
			TestTrue(TEXT("no unwanted off-hand"), Base && Base->ForClass(Who));
		}
		TestEqual(TEXT("both reachable by an actual drop"), Eligible.Num(), 0);
	}
	for (int32 I = 0; I < UE_ARRAY_COUNT(Ids); ++I) { TestEqual(Ids[I], Owners[I], I == 0 ? 60 : 12); }
	return true;
}

// ---------------------------------------------------------------- Blows

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryBlowsTest, "Gloamdelve.Armoury.Blows", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryBlowsTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	// The first weapon of each class gives every blow what it has today.
	struct FToday { const TCHAR* Base; EGloamHeroClass Who; TArray<float> Hits; };
	const TArray<FToday> Today = { { TEXT("Lampstaff"), EGloamHeroClass::Wizard, { 1.f, 1.f, 1.f, 1.f } }, { TEXT("ReelBow"), EGloamHeroClass::Harrier, { 1.f, 1.f, 1.f, 1.f } },
		{ TEXT("WindingKey"), EGloamHeroClass::Clockwright, { 1.f, 1.f, 1.f, 1.f } } };
	for (const FToday& Each : Today)
	{
		const FGloamRowNow Now = RowWith(*Kind(Each.Base), INDEX_NONE);
		float All = 0.f;
		for (int32 Blow = 0; Blow < Now.Row.Num(); ++Blow) { All += Worth(Now, Blow, Each.Who); }
		TestEqual(FString(Each.Base) + TEXT(" does what it does today"), All / static_cast<float>(Now.Row.Num()), 1.f, 0.002f);
	}
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		// The same for every class, the two of round ten with them: the row of its first weapon is worth what the sheet of the game counts with.
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		const FGloamClassInfo& Info = GloamRules::Class(Who);
		const FGloamKindRow* First = Kind(Info.StartWeapon);
		if (!TestTrue(FString::Printf(TEXT("class %d begins with a weapon that has a row"), Index), First != nullptr)) { continue; }
		const FGloamRowNow Now = RowWith(*First, INDEX_NONE);
		float All = 0.f;
		for (int32 Blow = 0; Blow < Now.Row.Num(); ++Blow) { All += Worth(Now, Blow, Who); }
		TestEqual(FString::Printf(TEXT("the first weapon of class %d does what the class does"), Index), All / static_cast<float>(Now.Row.Num()), GloamRulesInner::BasicBlow(Info.Spells[0]), 0.004f);
	}
	const FGloamRowNow Maul = RowWith(*Kind(TEXT("ClapperMaul")), INDEX_NONE);
	TestEqual(TEXT("the maul too, with its strong third"), (Worth(Maul, 0, EGloamHeroClass::Bellwarden) + Worth(Maul, 1, EGloamHeroClass::Bellwarden) + Worth(Maul, 2, EGloamHeroClass::Bellwarden)) / 3.f, 1.2f, 0.002f);

	for (const FGloamKindRow& Row : Kinds())
	{
		const FString At = Row.Base.ToString() + TEXT(" ");
		const EGloamHeroClass Who = OneClass(ClassesOf(Row));
		const FGloamRowNow Now = RowWith(Row, INDEX_NONE);
		TestTrue(At + TEXT("is worth something, held as well"), RowRate(Now, Who) > 0.f && HeldWorth(Now, Who) > 0.f && HeldSeconds(Now) > 0.f);
		float Gauge = 0.f;
		for (int32 Blow = 0; Blow < Now.Row.Num(); ++Blow)
		{
			TestEqual(At + TEXT("loads without striking"), Now.Row[Blow].Shape == EGloamMove::Load, Worth(Now, Blow, Who) <= 0.f);
			Gauge += GaugeShare(Now, Blow, Who);
		}
		TestTrue(At + TEXT("moves the gauge"), Gauge > 0.f);
		for (int32 Spare = 0; Spare < 3; ++Spare)
		{
			const FGloamRowNow Odd = RowWith(Row, Spare);
			TestTrue(At + TEXT("has room for a stranger"), Odd.Row.Num() == Row.Row.Num() && Odd.Row.IsValidIndex(Odd.Stranger) && Worth(Odd, Odd.Stranger, Who) > 0.f);
			const float Share = RowRate(Odd, Who) / FMath::Max(RowRate(Now, Who), 0.01f);
			TestTrue(At + TEXT("stays near its strength with a stranger"), Share > 0.6f && Share < 1.6f);
		}
		TestTrue(At + TEXT("knows no fourth spare"), RowWith(Row, 3).Stranger == INDEX_NONE && RowWith(Row, -5).Stranger == INDEX_NONE);
	}
	TestTrue(TEXT("nothing in hand"), RowOf(FGloamItem()).Kind == nullptr && Worth(FGloamRowNow(), 0, EGloamHeroClass::Wizard) == 0.f && HeldWorth(FGloamRowNow(), EGloamHeroClass::Wizard) == 0.f);

	TestEqual(TEXT("an edge likes soft"), HurtFactor(EGloamHurt::Edge, EGloamHide::Soft), 1.15f);
	TestEqual(TEXT("and not hard"), HurtFactor(EGloamHurt::Edge, EGloamHide::Hard), 0.9f);
	TestEqual(TEXT("weight likes hard"), HurtFactor(EGloamHurt::Weight, EGloamHide::Hard), 1.15f);
	TestEqual(TEXT("a point likes wrapped"), HurtFactor(EGloamHurt::Point, EGloamHide::Wrapped), 1.15f);
	TestEqual(TEXT("nothing special"), HurtFactor(EGloamHurt::Point, EGloamHide::None), 1.f);
	return true;
}

// ---------------------------------------------------------------- Weight

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryWeightTest, "Gloamdelve.Armoury.Weight", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryWeightTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	for (int32 Weight = 0; Weight <= 10; ++Weight)
	{
		int32 Rows = 0;
		for (const FGloamHeftRow& Row : Hefts()) { Rows += Weight >= Row.From && Weight <= Row.To ? 1 : 0; }
		TestEqual(FString::Printf(TEXT("weight %d has one row"), Weight), Rows, 1);
	}
	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Bellwarden);
	TestEqual(TEXT("bare is light"), WeightOf(Hero), 0);
	for (const FGloamClothFamily& Each : ClothFamilies())
	{
		int32 Expected = 0;
		int32 Places = 0;
		Hero.Worn.Empty();
		for (const FGloamClothRow& Row : Clothes())
		{
			if (Row.Family != Each.Id || Hero.Worn.Contains(Row.Slot)) { continue; }
			Wear(Hero, Thing(*Row.Base.ToString()));
			Expected += Row.Weight * (Row.Slot == EGloamSlot::Chest ? 2 : 1);
			++Places;
		}
		TestEqual(Each.Id.ToString() + TEXT(" weighs"), WeightOf(Hero), Expected);
		TestEqual(Each.Id.ToString() + TEXT(" places"), PlacesOf(Hero, Each.Id), Places);
		if (Places == 4)
		{
			TestTrue(Each.Id.ToString() + TEXT(" is as heavy as it says"), HeftWorn(Hero).Id == Each.Heft);
			const FGloamWorks Works = WorksOf(Hero);
			for (const FGloamArmWork& Work : Each.Four) { TestTrue(Each.Id.ToString() + TEXT(" gives what four give"), Works.Has(Work.Word)); }
		}
	}
	Hero.Armoury.bWeightSeen = false;
	TestTrue(TEXT("an old hero stays in the middle until the page was seen"), HeftWorn(Hero).Id == EGloamHeft::Middle);
	return true;
}

// ---------------------------------------------------------------- Finds

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryFindsTest, "Gloamdelve.Armoury.Finds", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryFindsTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	constexpr int32 Rolls = 4000;
	int32 Slots[static_cast<int32>(EGloamSlot::Count)] = {};
	FRandomStream Rng(411);
	for (int32 Index = 0; Index < Rolls; ++Index) { ++Slots[GloamIndex(RollSlot(Rng))]; }
	TestTrue(TEXT("weapons are 15 of 100"), FMath::Abs(Slots[GloamIndex(EGloamSlot::Weapon)] - Rolls * 15 / 100) < Rolls * 3 / 100);
	TestTrue(TEXT("rings are 15 of 100"), FMath::Abs(Slots[GloamIndex(EGloamSlot::RingLeft)] - Rolls * 15 / 100) < Rolls * 3 / 100);

	for (const EGloamRarity Rarity : { EGloamRarity::Plain, EGloamRarity::Gilded, EGloamRarity::Moonlit, EGloamRarity::Storied, EGloamRarity::Abyssal })
	{
		int32 Named = 0;
		int32 Strangers = 0;
		int32 Weapons = 0;
		constexpr int32 Finds = 1500;
		for (int32 Index = 0; Index < Finds; ++Index)
		{
			const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index % GloamCount<EGloamHeroClass>());
			FRandomStream Once(Index * 77 + 5);
			FRandomStream Again(Index * 77 + 5);
			FGloamItem Item = GloamRules::RollItem(Once, 40, Rarity, EGloamSlot::None, Who);
			const FGloamItem Same = GloamRules::RollItem(Again, 40, Rarity, EGloamSlot::None, Who);
			const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
			if (!TestTrue(TEXT("a find is something its finder can wear"), Base && Base->ForClass(Who))) { continue; }
			TestTrue(TEXT("the same seed gives the same find"), Item.Base == Same.Base && Item.Name == Same.Name && Item.Notes.Num() == Same.Notes.Num() && Item.Affixes.Num() == Same.Affixes.Num());
			if (const FGloamNamedRow* Row = NameOf(Item))
			{
				++Named;
				TestTrue(TEXT("a named thing is called so and has no power of the old kind"), Item.Name == Row->Name.ToString() && Item.Power == EGloamPower::None);
			}
			Weapons += Base->Slot == EGloamSlot::Weapon ? 1 : 0;
			Strangers += Note(Item, Notes::Stranger) ? 1 : 0;
			const int32 Notes = Item.Notes.Num();
			const FString Name = Item.Name;
			TestTrue(TEXT("loading changes nothing"), GloamRulesInner::RepairItem(Item) && Item.Notes.Num() == Notes && Item.Name == Name && Item.Rarity == Rarity);
		}
		const float Share = static_cast<float>(Named) / static_cast<float>(Finds);
		TestTrue(FString::Printf(TEXT("names of color %d: %.3f"), GloamIndex(Rarity), Share), FMath::Abs(Share - Grade(Rarity).Named) < 0.06f);
		const float Odd = static_cast<float>(Strangers) / static_cast<float>(FMath::Max(Weapons, 1));
		TestTrue(FString::Printf(TEXT("strangers of color %d: %.3f"), GloamIndex(Rarity), Odd), FMath::Abs(Odd - Grade(Rarity).Stranger) < 0.12f);
	}

	// A hero who fights with staves finds staves, but not only staves.
	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Wizard);
	Hero.FloorVisits = 50;
	Held(Hero, TEXT("Lampstaff"));
	const FName Mine = Kind(TEXT("Lampstaff"))->Family;
	FGloamFindPlace Place;
	Place.Hero = &Hero;
	int32 Known = 0;
	for (int32 Index = 0; Index < Rolls; ++Index)
	{
		const FGloamFindPick Pick = PickBase(Rng, EGloamRarity::Plain, EGloamSlot::Weapon, EGloamHeroClass::Wizard, Place);
		Known += Kind(Pick.Base) && Kind(Pick.Base)->Family == Mine ? 1 : 0;
	}
	TestTrue(FString::Printf(TEXT("own family: %d of %d"), Known, Rolls), Known > Rolls * 58 / 100 && Known < Rolls * 72 / 100);

	// The right region brings its names three times as often as any other.
	const FGloamNamedRow* There = Named().FindByPredicate([](const FGloamNamedRow& Row) { return Row.Region < EGloamBiome::Count && Row.Rarity == EGloamRarity::Storied; });
	if (TestTrue(TEXT("some name has a region"), There != nullptr))
	{
		const FGloamItemBase* Base = GloamRules::FindBase(There->Base);
		const EGloamHeroClass Who = OneClass(Base->ClassMask);
		int32 Here = 0;
		int32 Elsewhere = 0;
		FGloamFindPlace Right;
		Right.Region = There->Region;
		for (int32 Index = 0; Index < Rolls * 2; ++Index)
		{
			Here += PickBase(Rng, EGloamRarity::Storied, Base->Slot, Who, Right).Named == There->Id ? 1 : 0;
			Elsewhere += PickBase(Rng, EGloamRarity::Storied, Base->Slot, Who, FGloamFindPlace()).Named == There->Id ? 1 : 0;
		}
		TestTrue(FString::Printf(TEXT("%d here, %d elsewhere"), Here, Elsewhere), Here > Elsewhere * 13 / 10 && Elsewhere > 0);
	}
	TestTrue(TEXT("no place for this"), PickBase(Rng, EGloamRarity::Plain, EGloamSlot::Count, EGloamHeroClass::Wizard, FGloamFindPlace()).Base.IsNone());
	return true;
}

// ---------------------------------------------------------------- Named things

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryNamesTest, "Gloamdelve.Armoury.Names", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryNamesTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	// Every name works when it is worn and awake, by a class that can wear it.
	for (const FGloamNamedRow& Row : Named())
	{
		const FGloamItem Item = NamedThing(Row);
		if (!TestTrue(Row.Id.ToString() + TEXT(" takes its name"), NameOf(Item) == &Row)) { continue; }
		FGloamHeroSave Hero = HeroOf(OneClass(GloamRules::FindBase(Row.Base)->ClassMask));
		Wear(Hero, Item);
		TestFalse(TEXT("asleep it does nothing"), WorksOf(Hero).All.ContainsByPredicate([&Row](const FGloamWorks::FOne& One) { return One.Source == Row.Id; }));
		TestTrue(TEXT("it wakes"), WakeIfRoom(Hero, Row.Id) && !WakeIfRoom(Hero, Row.Id));
		TestTrue(TEXT("awake it works"), WorksOf(Hero).All.ContainsByPredicate([&Row](const FGloamWorks::FOne& One) { return One.Source == Row.Id; }));
	}

	// Four at most, and what comes off makes room.
	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Bellwarden);
	const uint64 Mine = GloamRulesInner::ClassBit(Hero.HeroClass);
	TArray<FName> On;
	for (const FGloamNamedRow& Row : Named())
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Row.Base);
		if ((Base->ClassMask & Mine) == 0 || Hero.Worn.Contains(Base->Slot)) { continue; }
		Wear(Hero, NamedThing(Row));
		On.Add(Row.Id);
	}
	if (TestTrue(TEXT("five names at once"), On.Num() >= 5))
	{
		for (int32 Index = 0; Index < 4; ++Index) { TestTrue(TEXT("one of four"), SetAwake(Hero, On[Index], true)); }
		TestFalse(TEXT("no fifth"), SetAwake(Hero, On[4], true));
		TestTrue(TEXT("one goes to sleep"), SetAwake(Hero, On[0], false) && !IsAwake(Hero, On[0]));
		TestTrue(TEXT("now there is room"), SetAwake(Hero, On[4], true) && IsAwake(Hero, On[4]));
		Hero.Worn.Remove(GloamRules::FindBase(FindNamed(On[4])->Base)->Slot);
		TestTrue(TEXT("what is off sleeps"), !IsAwake(Hero, On[4]) && Hero.Armoury.AwakeNames.Contains(On[4]) && SetAwake(Hero, On[0], true));
	}
	FGloamItem Wrong = Thing(TEXT("Lampstaff"), EGloamRarity::Plain);
	Finish(Wrong, Named()[0].Id);
	TestTrue(TEXT("a name only fits its own thing"), NameOf(Wrong) == nullptr);
	return true;
}

// ---------------------------------------------------------------- Mastery, notches

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryHandTest, "Gloamdelve.Armoury.Hand", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryHandTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	TestTrue(TEXT("points"), PointsFor(0) == 0 && PointsFor(1) == 30 && PointsFor(2) == 70 && PointsFor(20) == 2500 && PointsFor(99) == 2500);
	for (int32 Each = 0; Each <= TopGrade; ++Each) { TestTrue(TEXT("grade and points agree"), GradeOf(PointsFor(Each)) == Each && (Each == 0 || GradeOf(PointsFor(Each) - 1) == Each - 1)); }

	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Wizard);
	const FName Staff = Kind(TEXT("Lampstaff"))->Family;
	Wear(Hero, Thing(TEXT("Lampstaff")));
	int32 Grades = 0;
	for (int32 Index = 0; Index < 300; ++Index) { Grades += AddUse(Hero, Staff, Index % 5 == 0, Index % 10 == 0) ? 1 : 0; }
	TestTrue(TEXT("grades come one after the other"), Grades > 0 && Grades == GradeIn(Hero, Staff));
	Hero.Armoury.FamilyUse.Add(Staff, PointsFor(9));
	TestTrue(TEXT("a choice at five, none yet at ten"), SetFork(Hero, Staff, 5, 2) && !SetFork(Hero, Staff, 10, 1) && !SetFork(Hero, Staff, 7, 1) && Fork(Hero, Staff, 5) == 2);
	Hero.Armoury.FamilyUse.Add(Staff, PointsFor(20));
	TestTrue(TEXT("each keeps its own"), SetFork(Hero, Staff, 10, 1) && SetFork(Hero, Staff, 15, 2) && Fork(Hero, Staff, 5) == 2 && Fork(Hero, Staff, 10) == 1 && Fork(Hero, Staff, 15) == 2);
	TestTrue(TEXT("and changes at will"), SetFork(Hero, Staff, 5, 1) && Fork(Hero, Staff, 5) == 1 && Fork(Hero, Staff, 15) == 2);
	const FGloamWorks Works = WorksOf(Hero);
	TestEqual(TEXT("a master's hand"), Works.FamilyDamage, 0.08f);
	int32 FromHand = 0;
	int32 Wanted = 0;
	for (const FGloamWorks::FOne& One : Works.All) { FromHand += One.Source == Staff ? 1 : 0; }
	for (const FGloamMasteryRow& Row : MasteryRows())
	{
		Wanted += Row.Family == Staff && (Row.Grade == 20 || Fork(Hero, Staff, Row.Grade) == Row.Choice) ? Row.Work.Num() : 0;
	}
	TestEqual(TEXT("three choices and the last grade"), FromHand, Wanted);
	TestFalse(TEXT("no such family"), AddUse(Hero, TEXT("Spoons"), false, true));

	FGloamItem Item = Thing(TEXT("Lampstaff"));
	TestTrue(TEXT("too early"), QuirksOpen(Item) == 0 && !TakeQuirk(Item, QuirkOffers(Item, 1)[0]));
	int32 Notches = 0;
	for (int32 Index = 0; Index < NameNotch; ++Index)
	{
		const int32 Reached = AddFall(Item);
		Notches = Reached > 0 ? Notches * 10 + Reached : Notches;
	}
	TestEqual(TEXT("three notches in order"), Notches, 123);
	TestEqual(TEXT("two quirks open"), QuirksOpen(Item), 2);
	const TArray<FName> First = QuirkOffers(Item, 1);
	const TArray<FName> Second = QuirkOffers(Item, 2);
	TestTrue(TEXT("three offers each, always the same, none twice"), First.Num() == 3 && Second.Num() == 3 && First == QuirkOffers(Item, 1)
		&& !Second.Contains(First[0]) && !Second.Contains(First[1]) && !Second.Contains(First[2]));
	TestTrue(TEXT("one of each"), TakeQuirk(Item, First[1]) && !TakeQuirk(Item, First[2]) && TakeQuirk(Item, Second[0]) && QuirksOpen(Item) == 0);
	Wear(Hero, Item);
	TestTrue(TEXT("both work"), WorksOf(Hero).All.ContainsByPredicate([&](const FGloamWorks::FOne& One) { return One.Source == First[1]; })
		&& WorksOf(Hero).All.ContainsByPredicate([&](const FGloamWorks::FOne& One) { return One.Source == Second[0]; }));
	const TArray<FString> Names = NameOffers(Item);
	TestTrue(TEXT("two names"), Names.Num() == 2 && Names[0] != Names[1] && !TakeName(Item, 2) && TakeName(Item, 1) && !TakeName(Item, 0));
	GloamRulesInner::NameItem(Item);
	TestTrue(TEXT("its name stays"), Item.Name == Names[1] && GloamRulesInner::RepairItem(Item) && Item.Name == Names[1]);

	KeepStone(Hero, Item);
	FGloamItem Next = Thing(TEXT("Lampstaff"), EGloamRarity::Gilded, 8);
	TestTrue(TEXT("a whetstone carries half over"), UseStone(Hero, Next) && Falls(Next) == 500 && QuirksOpen(Next) == 2 && !UseStone(Hero, Next));
	KeepStone(Hero, Next);
	TestTrue(TEXT("nothing is gained by turning it round"), !UseStone(Hero, Next) && Falls(Next) == 500);
	FGloamItem Coat = Thing(TEXT("BulkheadPlate"));
	TestTrue(TEXT("a coat fells nobody"), AddFall(Coat) == 0 && Coat.Notes.Num() == 0);
	return true;
}

// ---------------------------------------------------------------- Pearls, engravings

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmouryPearlsTest, "Gloamdelve.Armoury.Pearls", GloamArmouryTestsLocal::Flags)
bool FGloamArmouryPearlsTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	const auto Loose = [](const FGloamHeroSave& Hero, FName Which, int32 Size) { return Hero.Armoury.Pearls.FindRef(PearlKey(Which, Size)); };
	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Wizard);
	const FName One = Pearls()[0].Id;
	Hero.Armoury.Pearls.Add(PearlKey(One, 1), 9);
	TestTrue(TEXT("three make one"), JoinPearls(Hero, One, 1) && JoinPearls(Hero, One, 1) && JoinPearls(Hero, One, 1) && !JoinPearls(Hero, One, 1));
	TestTrue(TEXT("and again, up to three"), JoinPearls(Hero, One, 2) && Loose(Hero, One, 3) == 1 && Loose(Hero, One, 2) == 0 && !JoinPearls(Hero, One, 3));

	uint32 Number = 1;
	FGloamItem Staff = Thing(TEXT("Lampstaff"), EGloamRarity::Abyssal, Number);
	for (; Number < 60 && Seats(Staff) < 1; ++Number) { Staff = Thing(TEXT("Lampstaff"), EGloamRarity::Abyssal, Number); }
	if (!TestTrue(TEXT("a seat"), Seats(Staff) >= 1)) { return true; }
	TestEqual(TEXT("none on a helmet"), Seats(Thing(TEXT("KettleHelm"), EGloamRarity::Abyssal)), 0);
	TestTrue(TEXT("in it goes"), SeatPearl(Hero, Staff, One, 3) && Loose(Hero, One, 3) == 0 && !SeatPearl(Hero, Staff, One, 3));
	Wear(Hero, Staff);
	TestTrue(TEXT("it works"), WorksOf(Hero).All.Num() + WorksOf(Hero).Lines.Num() > 0);
	TestTrue(TEXT("out it comes"), TakePearl(Hero, Staff, 0) && Loose(Hero, One, 3) == 1 && !TakePearl(Hero, Staff, 0));

	// However many, they never do more than the limit; and none is ever lost.
	for (const FGloamPearlRow& Row : Pearls())
	{
		for (int32 Place = 0; Place < 3; ++Place)
		{
			const FGloamPearlPart& Part = Row.Parts[Place];
			TestTrue(Row.Id.ToString() + TEXT(" does something everywhere"), Part.Stats.Num() + Part.Work.Num() > 0 && !Part.Blurb.IsEmpty());
			FGloamHeroSave Full = HeroOf(EGloamHeroClass::Wizard);
			FGloamItem Item = Thing(Place == 0 ? TEXT("Lampstaff") : Place == 1 ? TEXT("BulkheadPlate") : TEXT("FoghornAmulet"), EGloamRarity::Abyssal, 3);
			if (!GloamRules::FindBase(Item.Base))
			{
				const FGloamItemBase* Neck = GloamRules::ItemBases().FindByPredicate([](const FGloamItemBase& Each) { return Each.Slot == EGloamSlot::Amulet; });
				Item = Thing(*Neck->Id.ToString(), EGloamRarity::Abyssal, 3);
			}
			for (int32 Index = 0; Index < 9; ++Index)
			{
				FGloamItemNote& Mark = Item.Notes.AddDefaulted_GetRef();
				Mark.Kind = Notes::Pearl;
				Mark.Row = Row.Id;
				Mark.Count = 3;
			}
			Wear(Full, Item);
			int32 Working = 0;
			float Sum = 0.f;
			for (const FGloamWorks::FOne& Each : WorksOf(Full).All) { Working += Each.Source == Row.Id ? 1 : 0; Sum += Each.Source == Row.Id && Part.Work.Num() > 0 ? Each.Work.A / FMath::Max(Part.Work[0].A, 0.0001f) : 0.f; }
			TestTrue(Row.Id.ToString() + TEXT(" only works in seats"), Working <= FMath::Min(Seats(Item), PearlsWorking) * FMath::Max(Part.Work.Num(), 1));
			if (Part.bCounts && Part.Work.Num() == 1) { TestTrue(Row.Id.ToString() + TEXT(" keeps to the limit"), Sum * Part.Worth <= PearlCap + 0.01f); }
			RepairHero(Full);
			int32 Seated = 0;
			for (const FGloamItemNote& Mark : Full.Worn.Find(GloamRules::FindBase(Item.Base)->Slot)->Notes) { Seated += Mark.Kind == Notes::Pearl ? 1 : 0; }
			TestTrue(Row.Id.ToString() + TEXT(": too many go back to the tray"), Seated == Seats(Item) && Seated + Loose(Full, Row.Id, 3) == 9);
		}
	}
	for (const FGloamChordRow& Row : Chords()) { TestTrue(Row.Id.ToString() + TEXT(" is made of two pearls"), Pearl(Row.First) && Pearl(Row.Second) && Row.First != Row.Second); }

	// Engravings.
	const FGloamEngravingRow* Cloth = Engravings().FindByPredicate([](const FGloamEngravingRow& Row) { return !Row.bOffhand; });
	const FGloamEngravingRow* Off = Engravings().FindByPredicate([](const FGloamEngravingRow& Row) { return Row.bOffhand; });
	FGloamItem Helm = Thing(TEXT("KettleHelm"), EGloamRarity::Etched);
	TestFalse(TEXT("first the rubbing"), Engrave(Hero, Helm, Cloth->Id));
	Hero.Armoury.Rubbings = { Cloth->Id, Off->Id };
	TestTrue(TEXT("then the engraving, once"), Engrave(Hero, Helm, Cloth->Id) && !Engrave(Hero, Helm, Cloth->Id) && !Engrave(Hero, Helm, Off->Id));
	FGloamItem Dull = Thing(TEXT("KettleHelm"), EGloamRarity::Plain);
	TestFalse(TEXT("not on a plain thing"), CanEngrave(Hero, Dull, Cloth->Id));
	Wear(Hero, Helm);
	TestTrue(TEXT("it works"), WorksOf(Hero).All.ContainsByPredicate([Cloth](const FGloamWorks::FOne& Each) { return Each.Source == Cloth->Id; }));
	TestTrue(TEXT("prices"), EngravePrice(1.f, true) == 60 && EngravePrice(1.f, false) == 72);
	return true;
}

// ---------------------------------------------------------------- Sets, the second weapon, old heroes

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArmourySetsTest, "Gloamdelve.Armoury.Sets", GloamArmouryTestsLocal::Flags)
bool FGloamArmourySetsTest::RunTest(const FString& Parameters)
{
	using namespace GloamArmoury;
	using namespace GloamArmouryTestsLocal;

	for (const FGloamSetRow& Row : SetRows())
	{
		FGloamHeroSave Hero = HeroOf(OneClass(Row.ClassMask));
		int32 On = 0;
		bool bRing = false;
		for (const FName Piece : Row.Pieces)
		{
			FGloamItem Item = Thing(*Piece.ToString(), EGloamRarity::Matched, static_cast<uint32>(On + 1));
			Item.Set = Row.Id;
			TestTrue(Row.Id.ToString() + TEXT(" outlives loading"), GloamRulesInner::RepairItem(Item) && Item.Set == Row.Id && Item.Rarity == EGloamRarity::Matched);
			const bool bIsRing = GloamRulesInner::SlotBit(GloamRules::FindBase(Piece)->Slot) == GloamRulesInner::SlotBit(EGloamSlot::RingLeft);
			Wear(Hero, Item, bIsRing ? (bRing ? EGloamSlot::RingRight : EGloamSlot::RingLeft) : EGloamSlot::None);
			bRing = bRing || bIsRing;
			++On;
			TestEqual(Row.Id.ToString() + TEXT(" pieces"), SetPieces(Hero, Row.Id), On);
			const FGloamWorks Works = WorksOf(Hero);
			int32 Mine = 0;
			for (const FGloamWorks::FOne& One : Works.All) { Mine += One.Source == Row.Id ? 1 : 0; }
			const int32 Wanted = (On >= 2 ? Row.TwoWork.Num() : 0) + (On >= 4 ? Row.Four.Num() : 0) + (On >= 6 ? Row.Six.Num() : 0);
			TestEqual(Row.Id.ToString() + TEXT(" works step by step"), Mine, Wanted);
			TestTrue(TEXT("the old mask stays empty"), GloamRules::BuildSheet(Hero, {}).SetPowers.IsEmpty());
		}
	}

	FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Wizard, SecondWeaponLevel - 1);
	Wear(Hero, Thing(TEXT("Lampstaff"), EGloamRarity::Gilded, 1));
	Hero.SecondWeapon = Thing(TEXT("NeedleWand"), EGloamRarity::Gilded, 2);
	TestFalse(TEXT("too young for two"), SwapWeapons(Hero));
	Hero.Level = SecondWeaponLevel;
	TestTrue(TEXT("they change places"), SwapWeapons(Hero) && Hero.Worn.FindRef(EGloamSlot::Weapon).Base == FName(TEXT("NeedleWand")) && Hero.SecondWeapon.Base == FName(TEXT("Lampstaff")) && Hero.Armoury.bSecondOut);
	TestTrue(TEXT("and back"), SwapWeapons(Hero) && Hero.Worn.FindRef(EGloamSlot::Weapon).Base == FName(TEXT("Lampstaff")) && !Hero.Armoury.bSecondOut);

	Hero.Pack.SetNum(3);
	Hero.Pack[0] = Thing(TEXT("BrassRod"), EGloamRarity::Gilded, 3);
	Hero.Pack[1] = Thing(TEXT("KettleHelm"), EGloamRarity::Gilded, 4);
	TestTrue(TEXT("one from the pack goes on the back"), ToBack(Hero, 0) && Hero.SecondWeapon.Base == FName(TEXT("BrassRod")) && Hero.Pack[0].Base == FName(TEXT("NeedleWand")));
	TestTrue(TEXT("a helmet does not"), !ToBack(Hero, 1) && !ToBack(Hero, 7));
	TestTrue(TEXT("and off again"), ToBack(Hero, 2) && !Hero.SecondWeapon.IsValid() && Hero.Pack[2].Base == FName(TEXT("BrassRod")) && !SwapWeapons(Hero));

	// Heroes from before.
	FGloamHeroSave Old;
	Old.HeroClass = EGloamHeroClass::Wizard;
	Old.Level = 40;
	Old.FloorVisits = 80;
	Wear(Old, Thing(TEXT("Lampstaff")));
	Old.Armoury.AwakeNames = { FName(TEXT("FromTheFuture")), FName(TEXT("FromTheFuture")) };
	RepairHero(Old);
	const FName Staff = Kind(TEXT("Lampstaff"))->Family;
	TestTrue(TEXT("an old hand knows its staff"), GradeIn(Old, Staff) == 5 && !Old.Armoury.bWeightSeen && HeftWorn(Old).Id == EGloamHeft::Middle);
	TestTrue(TEXT("unknown names stay, once"), Old.Armoury.AwakeNames.Num() == 1);
	Old.Armoury.FamilyUse.Empty();
	RepairHero(Old);
	TestEqual(TEXT("only once"), GradeIn(Old, Staff), 0);
	FGloamHeroSave Young;
	RepairHero(Young);
	TestTrue(TEXT("a new hero feels weight at once"), Young.Armoury.bWeightSeen && Young.Armoury.FamilyUse.Num() == 0);

	FGloamItem Odd = Thing(TEXT("Lampstaff"));
	FGloamItemNote Later;
	Later.Kind = TEXT("SomethingLater");
	Later.Row = TEXT("Whatever");
	Later.Count = -3;
	FGloamItemNote Bad;
	Bad.Kind = Notes::Stranger;
	Bad.Count = 9;
	Odd.Notes = { Later, Bad, FGloamItemNote() };
	RepairItem(Odd);
	TestTrue(TEXT("a later version's remark is kept, nonsense is not"), Odd.Notes.Num() == 1 && Odd.Notes[0].Kind == Later.Kind && Odd.Notes[0].Count == -3);
	return true;
}

#endif
