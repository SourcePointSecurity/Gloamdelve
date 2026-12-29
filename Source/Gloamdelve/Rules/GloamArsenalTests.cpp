// Automation tests for the arsenal of round four. They need no world, no map and no content:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Arsenal; Quit" -nullrhi
#include "Misc/AutomationTest.h"
#include "Rules/GloamReach.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamArsenal.h"
#include "UObject/UnrealType.h"

namespace GloamArsenalTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	TArray<FGloamItemBase> NewBases()
	{
		TArray<FGloamItemBase> Rows;
		GloamArsenal::AddBases(Rows);
		return Rows;
	}

	// Always the same hero, so that two sheets can be laid side by side.
	FGloamHeroSave HeroOf(EGloamHeroClass Who)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass = Who;
		Hero.Level = 20;
		return Hero;
	}

	void Wear(FGloamHeroSave& Hero, FName Base)
	{
		const FGloamItemBase* Row = GloamRules::FindBase(Base);
		if (Row)
		{
			Hero.Worn.Add(Row->Slot, GloamRulesInner::PlainItem(Base, 20));
		}
	}

	bool Alike(const GloamArsenal::FWeapon& A, const GloamArsenal::FWeapon& B)
	{
		return A.Damage == B.Damage && A.Every == B.Every && A.Reach == B.Reach && A.Arc == B.Arc && A.Round == B.Round && A.Push == B.Push
			&& A.Speed == B.Speed && A.Size == B.Size && A.Shots == B.Shots && A.Pierce == B.Pierce && A.Combo == B.Combo && A.Knack == B.Knack;
	}
}

// ---------------------------------------------------------------- Tables

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalBasesTest, "Gloamdelve.Arsenal.Bases", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalBasesTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;
	using namespace GloamArsenal;

	const TArray<FGloamItemBase> New = NewBases();
	TestTrue(TEXT("at least 45 new bases"), New.Num() >= 45);
	uint32 Slots = 0;
	TMap<EGloamHeroClass, TArray<const FWeapon*>> Kinds;
	for (const FGloamItemBase& Base : New)
	{
		const FString At = Base.Id.ToString() + TEXT(": ");
		const FGloamItemBase* Row = GloamRules::FindBase(Base.Id);
		TestTrue(At + TEXT("stands in the item table"), Row && Row->Slot == Base.Slot);
		TestTrue(At + TEXT("borrows the picture of an older base"), IconBase(Base.Id) != Base.Id && GloamRules::FindBase(IconBase(Base.Id)) != nullptr);
		TestTrue(At + TEXT("does something of its own"), KnackOf(Base.Id) != EKnack::None || WeightOf(Base.Id) != EWeight::None);
		TestFalse(At + TEXT("says what it does"), TraitText(Base.Id).IsEmpty());
		Slots |= GloamRulesInner::SlotBit(Base.Slot);
		if (Base.Slot == EGloamSlot::Weapon)
		{
			const FWeapon& Weapon = WeaponOf(Base.Id);
			TestTrue(At + TEXT("has a way to strike"), Weapon.Base == Base.Id && Weapon.Who < EGloamHeroClass::Count);
			TestTrue(At + TEXT("only its class can hold it"), Base.ClassMask == GloamRulesInner::ClassBit(Weapon.Who));
			TestTrue(At + TEXT("sane numbers"), Weapon.Damage > 0.1f && Weapon.Every >= 0.4f && Weapon.Every <= 2.5f && Weapon.Reach > 0.2f
				&& Weapon.Speed > 0.2f && Weapon.Size > 0.2f && Weapon.Shots >= 0 && Weapon.Shots <= 6);
			for (const FWeapon* Other : Kinds.FindOrAdd(Weapon.Who))
			{
				TestFalse(At + TEXT("differs from ") + Other->Base.ToString(), Alike(Weapon, *Other));
			}
			TestFalse(At + TEXT("differs from the older ones"), Alike(Weapon, FWeapon()));
			Kinds.FindOrAdd(Weapon.Who).Add(&Weapon);
		}
	}
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const TArray<const FWeapon*>* Mine = Kinds.Find(static_cast<EGloamHeroClass>(Index));
		TestTrue(FString::Printf(TEXT("class %d has four new kinds of weapon"), Index), Mine && Mine->Num() >= 4);
	}
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		TestTrue(FString::Printf(TEXT("something new for slot %d"), Index), (Slots & GloamRulesInner::SlotBit(static_cast<EGloamSlot>(Index))) != 0);
	}
	for (int32 Index = 1; Index < static_cast<int32>(EKnack::Count); ++Index)
	{
		TestFalse(FString::Printf(TEXT("knack %d has words"), Index), KnackBlurb(static_cast<EKnack>(Index)).IsEmpty());
	}
	TestTrue(TEXT("a name nobody knows"), WeaponOf(TEXT("NoSuchThing")).Base.IsNone() && KnackOf(FName()) == EKnack::None && TraitText(TEXT("NoSuchThing")).IsEmpty());
	return true;
}

// ---------------------------------------------------------------- More than 32 powers

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalMaskTest, "Gloamdelve.Arsenal.PowerMask", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalMaskTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;

	TestTrue(TEXT("powers cross the old 64-bit boundary and fit"), GloamCount<EGloamPower>() > 64 && GloamCount<EGloamPower>() <= 64 * FGloamPowerMask::WordCount);
	for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
	{
		const EGloamPower Which = static_cast<EGloamPower>(Index);
		const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(Which);
		const FString At = FString::Printf(TEXT("power %d "), Index);
		const FGloamItemBase* Base = GloamRules::ItemBases().FindByPredicate([&Row](const FGloamItemBase& Each)
			{ return (Row.Slots & GloamRulesInner::SlotBit(Each.Slot)) != 0 && (Row.ClassMask & Each.ClassMask) != 0; });
		if (!TestTrue(At + TEXT("has a base that can carry it"), Base != nullptr)) { continue; }

		FGloamItem Item = GloamRulesInner::PlainItem(Base->Id, 30);
		Item.Rarity = EGloamRarity::Storied;
		Item.Power = Which;
		TestTrue(At + TEXT("outlives loading"), GloamRulesInner::RepairItem(Item) && Item.Power == Which);
		FGloamHeroSave Hero;
		for (int32 Who = 0; Who < GloamCount<EGloamHeroClass>(); ++Who)
		{
			const EGloamHeroClass Each = static_cast<EGloamHeroClass>(Who);
			if ((Row.ClassMask & Base->ClassMask & GloamRulesInner::ClassBit(Each)) != 0) { Hero.HeroClass = Each; }
		}
		Hero.Worn.Add(Base->Slot, Item);
		const FGloamSheet Sheet = GloamRules::BuildSheet(Hero, {});
		int32 Others = 0;
		for (int32 Other = 1; Other < GloamCount<EGloamPower>(); ++Other)
		{
			Others += Other != Index && Sheet.Has(static_cast<EGloamPower>(Other)) ? 1 : 0;
		}
		TestTrue(At + TEXT("is on the sheet"), Sheet.Has(Which));
		TestEqual(At + TEXT("brings no other with it"), Others, 0);
	}
	return true;
}

// ---------------------------------------------------------------- What a weapon does to the basic attack

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalShapeTest, "Gloamdelve.Arsenal.Shape", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalShapeTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;
	using namespace GloamArsenal;

	for (const FGloamItemBase& Base : GloamRules::ItemBases())
	{
		if (Base.Slot != EGloamSlot::Weapon) { continue; }
		for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
		{
			const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
			if (!Base.ForClass(Who)) { continue; }
			const EGloamSpell Basic = GloamRules::Class(Who).Spells[0];
			const EGloamSpell Skill = GloamRules::Class(Who).Spells[1];
			const FString At = Base.Id.ToString() + TEXT(": ");
			const FGloamHeroSave Bare = HeroOf(Who);
			FGloamHeroSave Armed = Bare;
			Wear(Armed, Base.Id);
			const FGloamSpellNumbers Plain = GloamRules::Tuned(Bare, Basic, 5);
			const FGloamSpellNumbers Own = GloamRules::Tuned(Armed, Basic, 5);
			const FWeapon& Row = WeaponOf(Base.Id);
			TestEqual(At + TEXT("damage"), Own.Damage, Plain.Damage * Row.Damage, 0.001f);
			TestEqual(At + TEXT("time"), Own.Cooldown, Plain.Cooldown * Row.Every, 0.001f);
			TestEqual(At + TEXT("reach"), Own.Range, Plain.Range * Row.Reach, 0.1f);
			TestEqual(At + TEXT("shots"), Own.Count, Plain.Count + Row.Shots);
			const FGloamSpellNumbers Before = GloamRules::Tuned(Bare, Skill, 5);
			const FGloamSpellNumbers After = GloamRules::Tuned(Armed, Skill, 5);
			TestTrue(At + TEXT("leaves the skills alone"), Before.Damage == After.Damage && Before.Cooldown == After.Cooldown && Before.Mana == After.Mana);
			TestTrue(At + TEXT("counts on the sheet"), GloamRules::BuildSheet(Armed, {}).DamagePerSecond > 0.f);
			if (Row.Base.IsNone())
			{
				TestEqual(At + TEXT("an older weapon is worth what it was"), BlowShare(Armed, Basic), 1.f);
			}
		}
	}

	// A weapon of another class on an odd save changes nothing.
	FGloamHeroSave Odd = HeroOf(EGloamHeroClass::Harrier);
	Wear(Odd, TEXT("CapstanSledge"));
	TestTrue(TEXT("not for this class"), WeaponWorn(Odd).Base.IsNone());
	return true;
}

// ---------------------------------------------------------------- Weights and knacks

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalWeightsTest, "Gloamdelve.Arsenal.Weights", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalWeightsTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;
	using namespace GloamArsenal;

	const auto Clad = [](std::initializer_list<const TCHAR*> Pieces)
	{
		FGloamHeroSave Hero = HeroOf(EGloamHeroClass::Wizard);
		for (const TCHAR* Piece : Pieces) { Wear(Hero, FName(Piece)); }
		return Hero;
	};
	const FGloamHeroSave Two = Clad({ TEXT("KettleHelm"), TEXT("BulkheadPlate") });
	const FGloamHeroSave Heavy = Clad({ TEXT("KettleHelm"), TEXT("BulkheadPlate"), TEXT("BallastBoots") });
	const FGloamHeroSave Middle = Clad({ TEXT("ChartCap"), TEXT("SignalCoat"), TEXT("DocksideBoots") });
	const FGloamHeroSave Light = Clad({ TEXT("GullMask"), TEXT("SailclothJerkin"), TEXT("ReedSlippers") });
	const FGloamHeroSave Bare = HeroOf(EGloamHeroClass::Wizard);

	TestEqual(TEXT("two heavy pieces are not enough"), GloamRules::BuildSheet(Two, {}).DamageCut, GloamRules::BuildSheet(Bare, {}).DamageCut, 0.0001f);
	TestEqual(TEXT("three are"), GloamRules::BuildSheet(Heavy, {}).DamageCut, GloamRules::BuildSheet(Bare, {}).DamageCut + HeavyCut, 0.0001f);
	const EGloamSpell Lance = EGloamSpell::GlassLance;
	TestEqual(TEXT("middle armor makes skills cheaper"), GloamRules::Tuned(Middle, Lance, 1).Mana, GloamRules::Tuned(Bare, Lance, 1).Mana * MiddleCost, 0.01f);
	TestEqual(TEXT("light armor does not"), GloamRules::Tuned(Light, Lance, 1).Mana, GloamRules::Tuned(Bare, Lance, 1).Mana, 0.0001f);
	TestEqual(TEXT("three light pieces"), CountWeight(Light, EWeight::Light), 3);

	// Give and take: the heavy ones protect most and walk slowest.
	const FGloamSheet H = GloamRules::BuildSheet(Heavy, {});
	const FGloamSheet M = GloamRules::BuildSheet(Middle, {});
	const FGloamSheet L = GloamRules::BuildSheet(Light, {});
	TestTrue(TEXT("armor: heavy, middle, light"), H.Armour > M.Armour && M.Armour > L.Armour);
	TestTrue(TEXT("speed: light, middle, heavy"), L.MoveScale > M.MoveScale && M.MoveScale > H.MoveScale);

	TestTrue(TEXT("knacks of worn pieces"), KnacksWorn(Heavy) == ((1u << static_cast<uint32>(EKnack::Brace)) | (1u << static_cast<uint32>(EKnack::Thorns))));
	TestTrue(TEXT("none without them"), KnacksWorn(Bare) == 0 && KnacksWorn(Light) == 0);
	return true;
}

// ---------------------------------------------------------------- Lines and sets

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalLinesTest, "Gloamdelve.Arsenal.Lines", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalLinesTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;

	const EGloamStat New[] = { EGloamStat::VersusOpen, EGloamStat::AfterDodge, EGloamStat::PerFoeNear, EGloamStat::LowGauge, EGloamStat::FullGauge,
		EGloamStat::VersusLone, EGloamStat::VersusFar, EGloamStat::VersusClose, EGloamStat::VersusAiling, EGloamStat::LowHealth, EGloamStat::StillGuard, EGloamStat::Weave };
	TestEqual(TEXT("twelve new lines"), static_cast<int32>(UE_ARRAY_COUNT(New)), 12);
	for (const EGloamStat Stat : New)
	{
		const GloamRulesInner::FAffixRow& Row = GloamRulesInner::Affix(Stat);
		const FString At = Row.Label.ToString() + TEXT(": ");
		TestTrue(At + TEXT("a row that can roll"), Row.Stat == Stat && Row.Slots != 0 && Row.bPercent && Row.Low > 0.f && Row.High > Row.Low);
		TestTrue(At + TEXT("grows with the depth"), GloamRulesInner::AffixAt(Stat, 50, 1.f) > GloamRulesInner::AffixAt(Stat, 1, 1.f));
		const FGloamItemBase* Base = GloamRules::ItemBases().FindByPredicate([&Row](const FGloamItemBase& Each)
			{ return (Row.Slots & GloamRulesInner::SlotBit(Each.Slot)) != 0; });
		if (!TestTrue(At + TEXT("has a base"), Base != nullptr)) { continue; }
		FGloamItem Item = GloamRulesInner::PlainItem(Base->Id, 40);
		Item.Rarity = EGloamRarity::Etched;
		FGloamAffix& Line = Item.Affixes.AddDefaulted_GetRef();
		Line.Stat = Stat;
		Line.Value = GloamRulesInner::AffixAt(Stat, 40, 1.f);
		const float Value = Line.Value;
		TestTrue(At + TEXT("outlives loading"), GloamRulesInner::RepairItem(Item) && Item.Affixes.Num() == 1 && FMath::IsNearlyEqual(Item.Affixes[0].Value, Value, 0.0001f));
		Item.Affixes[0].Value = 1.0e9f;
		TestTrue(At + TEXT("an absurd value is cut"), GloamRulesInner::RepairItem(Item) && Item.Affixes.Num() == 1 && Item.Affixes[0].Value <= Value + 0.0001f);
	}

	// Something from before round four comes back as it was.
	FRandomStream Rng(404);
	int32 Old = 0;
	for (int32 Index = 0; Index < 2000; ++Index)
	{
		FGloamItem Item = GloamRules::RollItem(Rng, 1 + Index % 60, static_cast<EGloamRarity>(Index % GloamCount<EGloamRarity>()));
		const FGloamItem Before = Item;
		Old += GloamRulesInner::RepairItem(Item) && FGloamItem::StaticStruct()->CompareScriptStruct(&Item, &Before, PPF_None) ? 0 : 1;
	}
	TestEqual(TEXT("items that loading would change"), Old, 0);

	TArray<EGloamSetPower> Fresh = { EGloamSetPower::LongReckoning, EGloamSetPower::IronTide, EGloamSetPower::MarshWalker, EGloamSetPower::MothsGarb, EGloamSetPower::NightShift,
		EGloamSetPower::MoonSound, EGloamSetPower::ColdAnvil, EGloamSetPower::SeedBank, EGloamSetPower::SwiftCircuit, EGloamSetPower::PaleTithe };
	for (const auto& C:GloamReach::Crews()) { Fresh.Add(GloamReach::Oath(C.Hero)); }
	uint64 Served = 0;
	for (const EGloamSetPower Power : Fresh)
	{
		const FGloamSetInfo* Set = GloamRules::Sets().FindByPredicate([Power](const FGloamSetInfo& Each) { return Each.Power == Power; });
		if (!TestTrue(TEXT("a set for the power"), Set != nullptr)) { continue; }
		TestTrue(Set->Id.ToString() + TEXT(": four pieces for one class"), Set->Pieces.Num() == 4 && FMath::CountBits64(Set->ClassMask) == 1);
		Served |= Set->ClassMask;
	}
	TestTrue(TEXT("one new set for each class"), Served == (1ull << GloamCount<EGloamHeroClass>()) - 1u);
	return true;
}

// ---------------------------------------------------------------- Drops

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalDropsTest, "Gloamdelve.Arsenal.Drops", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalDropsTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;

	const int32 Tries = 100 * GloamRules::ItemBases().Num();
	TSet<FName> Fresh;
	for (const FGloamItemBase& Base : NewBases()) { Fresh.Add(Base.Id); }
	FRandomStream Rng(20262);
	double LastRank = -1.0;
	double LastWorth = 0.0;
	for (const int32 Floor : { 1, 10, 25, 50, 80 })
	{
		int32 Of[GloamCount<EGloamRarity>()] = {};
		TMap<FName, int32> Bases;
		int32 New = 0;
		int32 NewLines = 0;
		int32 Lines = 0;
		double Rank = 0.0;
		double Worth = 0.0;
		for (int32 Index = 0; Index < Tries; ++Index)
		{
			const FGloamItem Item = GloamRules::RollItem(Rng, Floor, GloamRules::RollRarity(Rng, Floor, 0.f));
			++Of[GloamIndex(Item.Rarity)];
			++Bases.FindOrAdd(Item.Base);
			New += Fresh.Contains(Item.Base) ? 1 : 0;
			Rank += GloamRarityRank(Item.Rarity);
			Worth += GloamRules::RarityStrength(Item.Rarity) * GloamRules::ItemOffence(Item.ItemLevel);
			for (const FGloamAffix& Line : Item.Affixes)
			{
				++Lines;
				NewLines += Line.Stat >= EGloamStat::VersusOpen && Line.Stat <= EGloamStat::Weave ? 1 : 0;
			}
		}
		Rank /= Tries;
		Worth /= Tries;

		FString Shares;
		for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index)
		{
			Shares += FString::Printf(TEXT("%s %.2f%%, "), *GloamRules::RarityName(static_cast<EGloamRarity>(Index)).ToString(), 100.0 * Of[Index] / Tries);
		}
		int32 Rarest = Tries;
		int32 Commonest = 0;
		for (const TPair<FName, int32>& Pair : Bases)
		{
			Rarest = FMath::Min(Rarest, Pair.Value);
			Commonest = FMath::Max(Commonest, Pair.Value);
		}
		AddInfo(FString::Printf(TEXT("Floor %d, %d finds: %smean rank %.2f, strength %.2f, new bases %.0f%%, new lines %.0f%%, one base %d to %d times"),
			Floor, Tries, *Shares, Rank, Worth, 100.0 * New / Tries, 100.0 * NewLines / FMath::Max(Lines, 1), Rarest, Commonest));

		TestTrue(FString::Printf(TEXT("floor %d: rarer than above"), Floor), Rank > LastRank);
		TestTrue(FString::Printf(TEXT("floor %d: stronger than above"), Floor), Worth > LastWorth);
		TestEqual(FString::Printf(TEXT("floor %d: every base drops"), Floor), Bases.Num(), GloamRules::ItemBases().Num());
		TestTrue(FString::Printf(TEXT("floor %d: no base is a rarity by itself"), Floor), Rarest * 20 > Commonest);
		// The 49 legacy arsenal pieces now occupy a much smaller share of the catalogue.
		// Check their incidence against the actual proportions of their slots.
		double Expected=0.0;
		for (int32 S=1;S<GloamCount<EGloamSlot>();++S)
		{
			const EGloamSlot Slot=static_cast<EGloamSlot>(S);
			if (Slot==EGloamSlot::RingRight) { continue; }
			const double Share=Slot==EGloamSlot::RingLeft || Slot==EGloamSlot::Weapon?.15:Slot==EGloamSlot::Amulet || Slot==EGloamSlot::Offhand?.09:.13;
			int32 Stocks=0, Matches=0;
			for (const auto& Base:GloamRules::ItemBases())
			{
				if (GloamRulesInner::SlotBit(Base.Slot)!=GloamRulesInner::SlotBit(Slot)) { continue; }
				++Stocks; Matches+=Fresh.Contains(Base.Id)?1:0;
			}
			Expected+=Share*Matches/FMath::Max(1,Stocks);
		}
		TestTrue(FString::Printf(TEXT("floor %d: new and old are mixed by slot"), Floor), New>Tries*Expected*.75 && New<Tries*Expected*1.25);
		LastRank = Rank;
		LastWorth = Worth;
	}
	return true;
}

// ---------------------------------------------------------------- Balance

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamArsenalBalanceTest, "Gloamdelve.Arsenal.Balance", GloamArsenalTestsLocal::Flags)
bool FGloamArsenalBalanceTest::RunTest(const FString& Parameters)
{
	using namespace GloamArsenalTestsLocal;
	using namespace GloamArsenal;

	constexpr int32 Places = static_cast<int32>(EPlace::Count);
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		TArray<const FGloamItemBase*> Mine;
		float Best[Places] = {};
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			if (Base.Slot != EGloamSlot::Weapon || !Base.ForClass(Who)) { continue; }
			Mine.Add(&Base);
			for (int32 Place = 0; Place < Places; ++Place) { Best[Place] = FMath::Max(Best[Place], Merit(Base, Who, static_cast<EPlace>(Place))); }
		}
		TestTrue(FString::Printf(TEXT("class %d has seven weapons or more"), Index), Mine.Num() >= 7);
		for (const FGloamItemBase* Base : Mine)
		{
			float Share[Places] = {};
			int32 Firsts = 0;
			float Top = 0.f;
			for (int32 Place = 0; Place < Places; ++Place)
			{
				Share[Place] = Merit(*Base, Who, static_cast<EPlace>(Place)) / FMath::Max(Best[Place], 0.001f);
				Firsts += Share[Place] > 0.999f ? 1 : 0;
				Top = FMath::Max(Top, Share[Place]);
			}
			AddInfo(FString::Printf(TEXT("class %d, %s: one foe %.0f%%, a crowd %.0f%%, at a distance %.0f%% of the best"), Index, *Base->Id.ToString(),
				100.f * Share[0], 100.f * Share[1], 100.f * Share[2]));
			TestTrue(Base->Id.ToString() + TEXT(" is of use somewhere"), Top >= 0.68f);
			TestTrue(Base->Id.ToString() + TEXT(" is not the best everywhere"), Firsts < Places);
		}
	}

	// Of the other bases none is beaten in everything by one of the same slot that has the same trait and weight.
	const TArray<FGloamItemBase>& All = GloamRules::ItemBases();
	for (const FGloamItemBase& Less : All)
	{
		for (const FGloamItemBase& More : All)
		{
			if (&Less == &More || Less.Slot == EGloamSlot::Weapon || Less.Slot != More.Slot || (Less.ClassMask & ~More.ClassMask) != 0
				|| KnackOf(Less.Id) != KnackOf(More.Id) || WeightOf(Less.Id) != WeightOf(More.Id)
				|| Less.Slot == EGloamSlot::Offhand)
			{
				continue;
			}
			bool bBeaten = true;
			for (int32 Stat = 0; Stat < GloamCount<EGloamStat>(); ++Stat)
			{
				float Gap = 0.f;
				for (const FGloamAffix& Line : More.Stats) { Gap += GloamIndex(Line.Stat) == Stat ? Line.Value : 0.f; }
				for (const FGloamAffix& Line : Less.Stats) { Gap -= GloamIndex(Line.Stat) == Stat ? Line.Value : 0.f; }
				bBeaten &= Gap >= -0.0001f;
			}
			TestFalse(Less.Id.ToString() + TEXT(" is worse in everything than ") + More.Id.ToString(), bBeaten);
		}
	}
	return true;
}

#endif
