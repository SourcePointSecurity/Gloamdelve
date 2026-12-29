// Automation tests for package 1. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Rules; Quit" -nullrhi
#include "Misc/AutomationTest.h"
#include "Rules/GloamReach.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamSoundBank.h"
#include "GloamStash.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamForge.h"
#include "Kismet/GameplayStatics.h"
#include "PlatformFeatures.h"
#include "SaveGameSystem.h"
#include "UObject/Package.h"

namespace GloamRulesTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	bool Near(float Actual, float Expected, float Share = 0.02f)
	{
		return FMath::Abs(Actual - Expected) <= FMath::Abs(Expected) * Share;
	}

	UGloamHero* NewHero(int32 Level = 1, EGloamHeroClass Who = EGloamHeroClass::Wizard)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroName = TEXT("Test");
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.HeroSeed = 5;
		UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
		Hero->LoadFrom(Data);
		return Hero;
	}

	// Empty when the item follows every rule of DESIGN.md sections 5.1 to 5.4 and DESIGN_V3.md section 4.
	FString Fault(const FGloamItem& Item)
	{
		const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
		if (!Base) { return TEXT("unknown base"); }
		if (!Item.Id.IsValid()) { return TEXT("no id"); }
		if (Item.Name.IsEmpty()) { return TEXT("no name"); }

		const int32 Lines = Item.Affixes.Num() - (GloamForge::IsCursed(Item) ? 1 : 0);         // a curse brings exactly one line more
		const bool bCount = Item.Rarity == EGloamRarity::Plain ? Lines == 0 : Item.Rarity == EGloamRarity::Etched ? Lines >= 1 && Lines <= 2
			: Item.Rarity == EGloamRarity::Gilded ? Lines >= 3 && Lines <= 4
			: Item.Rarity == EGloamRarity::Moonlit || Item.Rarity == EGloamRarity::Abyssal ? Lines == 5 : Lines == 4;
		if (!bCount) { return FString::Printf(TEXT("%d lines"), Lines); }

		const uint32 Bit = GloamRulesInner::SlotBit(Base->Slot);
		TSet<EGloamStat> Seen;
		for (const FGloamAffix& Line : Base->Stats) { Seen.Add(Line.Stat); }
		for (const FGloamAffix& Line : Item.Affixes)
		{
			const FString Label = StaticEnum<EGloamStat>()->GetNameStringByValue(static_cast<int64>(Line.Stat));
			if (Seen.Contains(Line.Stat)) { return Label + TEXT(" twice"); }
			Seen.Add(Line.Stat);
			if ((GloamRulesInner::Affix(Line.Stat).Slots & Bit) == 0) { return Label + TEXT(" on a wrong slot"); }
			if (Line.Value < GloamRulesInner::AffixAt(Line.Stat, Item.ItemLevel, 0.f) - UE_KINDA_SMALL_NUMBER
				|| Line.Value > GloamRulesInner::AffixAt(Line.Stat, Item.ItemLevel, 1.f) + UE_KINDA_SMALL_NUMBER)
			{
				return FString::Printf(TEXT("%s out of range: %f"), *Label, Line.Value);
			}
			if (Line.Stat == EGloamStat::SpellRanks && Item.Rarity < EGloamRarity::Gilded) { return TEXT("spell ranks on a low rarity"); }
		}
		const FGloamSetInfo* Set = GloamRules::FindSet(Item.Set);
		if ((Item.Rarity == EGloamRarity::Matched) != (Set != nullptr)) { return TEXT("set does not match the rarity"); }
		if (Set && !Set->Pieces.Contains(Item.Base)) { return TEXT("no piece of its set"); }
		const bool bPower = Item.Power != EGloamPower::None;
		if (bPower != ((Item.Rarity == EGloamRarity::Storied || Item.Rarity == EGloamRarity::Abyssal) && !GloamArmoury::NameOf(Item))) { return TEXT("power does not match the rarity"); }
		if (bPower && (GloamRulesInner::Power(Item.Power).Slots & Bit) == 0) { return TEXT("power on a wrong slot"); }
		if (bPower && (GloamRulesInner::Power(Item.Power).ClassMask & Base->ClassMask) == 0) { return TEXT("power that no wearer can use"); }
		return FString();
	}

	void Collect(const UGloamHero& Hero, TArray<FGuid>& Ids)
	{
		for (const FGloamItem& Item : Hero.Data().Pack)
		{
			if (Item.IsValid()) { Ids.Add(Item.Id); }
		}
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Data().Worn)
		{
			if (Pair.Value.IsValid()) { Ids.Add(Pair.Value.Id); }
		}
		Ids.Sort();
	}

	FString SlotOf(const FGuid& Id)
	{
		return TEXT("Hero_") + Id.ToString(EGuidFormats::Digits);
	}
}

// ---------------------------------------------------------------- Formulas

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamScalingTest, "Gloamdelve.Rules.Scaling", GloamRulesTestsLocal::Flags)
bool FGloamScalingTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	// The worked table of DESIGN.md section 6, with one more digit than is printed there; from floor 4 to 59 with the rise of the middle floors.
	struct FRow { int32 Floor; float Health; float Damage; float Xp; int32 Budget; int32 Traits; float UsherHealth; float UsherHit; float Weapon; };
	const FRow Rows[] =
	{
		{ 1, 1.f, 1.f, 1.f, 27, 0, 70.f, 14.f, 10.f },
		{ 5, 1.89f, 1.601f, 1.31f, 31, 1, 132.3f, 22.42f, 12.3f },
		{ 10, 4.332f, 3.083f, 1.84f, 37, 1, 303.3f, 43.16f, 17.2f },
		{ 25, 23.34f, 9.918f, 5.1f, 53, 3, 1634.f, 138.9f, 47.f },
		{ 50, 252.1f, 35.73f, 27.5f, 81, 4, 17650.f, 500.2f, 257.f },
	};
	const FGloamFoeInfo& Usher = GloamRules::Foe(EGloamFoeKind::BrassUsher);
	for (const FRow& Row : Rows)
	{
		const FString At = FString::Printf(TEXT("floor %d: "), Row.Floor);
		TestTrue(At + TEXT("health"), Near(GloamRules::FoeHealthScale(Row.Floor), Row.Health));
		TestTrue(At + TEXT("damage"), Near(GloamRules::FoeDamageScale(Row.Floor), Row.Damage));
		TestTrue(At + TEXT("xp"), Near(GloamRules::FoeXpScale(Row.Floor), Row.Xp));
		TestEqual(At + TEXT("budget"), GloamRules::FoeBudget(Row.Floor), Row.Budget);
		TestEqual(At + TEXT("traits"), GloamRules::EliteTraitCount(Row.Floor), Row.Traits);
		TestTrue(At + TEXT("usher health"), Near(Usher.Health * GloamRules::FoeHealthScale(Row.Floor), Row.UsherHealth));
		TestTrue(At + TEXT("usher hit"), Near(Usher.Damage * GloamRules::FoeDamageScale(Row.Floor), Row.UsherHit));
		TestTrue(At + TEXT("weapon"), Near(10.f * GloamRules::ItemOffence(Row.Floor - 1), Row.Weapon));
	}
	const FGloamFoeInfo& Meridian = GloamRules::Foe(EGloamFoeKind::OldMeridian);
	TestTrue(TEXT("boss health, floor 5"), Near(Meridian.Health * GloamRules::FoeHealthScale(5), 2970.f, 0.025f));
	TestTrue(TEXT("boss health, floor 50"), Near(Meridian.Health * GloamRules::FoeHealthScale(50), 396000.f));

	// The rise of the middle floors leaves the first three and everything from floor 60 on as they were, and is never a step up or down.
	for (const int32 Floor : { 2, 3, 60, 100 })
	{
		const double N = Floor - 1;
		TestTrue(FString::Printf(TEXT("floor %d has no rise, health"), Floor), Near(GloamRules::FoeHealthScale(Floor), static_cast<float>(FMath::Pow(1.085, N) * (1.0 + 0.06 * N)), 0.001f));
		TestTrue(FString::Printf(TEXT("floor %d has no rise, damage"), Floor), Near(GloamRules::FoeDamageScale(Floor), static_cast<float>(FMath::Pow(1.055, N) * (1.0 + 0.04 * FMath::Min(N, 29.0))), 0.001f));
	}
	for (int32 Floor = 1; Floor < 150; ++Floor)
	{
		const float Health = GloamRules::FoeHealthScale(Floor + 1) / GloamRules::FoeHealthScale(Floor), Damage = GloamRules::FoeDamageScale(Floor + 1) / GloamRules::FoeDamageScale(Floor);
		if (Health <= 1.f || Health > 1.25f || Damage <= 1.f || Damage > 1.2f) { AddError(FString::Printf(TEXT("floor %d to %d: health x%.3f, damage x%.3f"), Floor, Floor + 1, Health, Damage)); }
	}

	TestTrue(TEXT("xp for level 1"), Near(GloamRules::XpToNext(1), 90.f, 0.001f));
	TestTrue(TEXT("item defense"), Near(GloamRules::ItemDefence(11), 1.7081f, 0.001f));
	TestTrue(TEXT("armor equal to the wall halves damage"), Near(GloamRules::ArmourCut(60.f, 1), 0.5f, 0.001f));
	TestEqual(TEXT("armor cap"), GloamRules::ArmourCut(1.e9f, 1), 0.75f);
	TestEqual(TEXT("no armor"), GloamRules::ArmourCut(-5.f, 1), 0.f);
	TestEqual(TEXT("budget cap"), GloamRules::FoeBudget(5000), 95);
	TestTrue(TEXT("deepest boss still fits a float"),
		FMath::IsFinite(GloamRules::FoeHealthScale(MAX_int32) * GloamRules::Foe(EGloamFoeKind::Underbloom).Health));
	TestEqual(TEXT("floor 0 counts as 1"), GloamRules::FoeHealthScale(0), 1.f);

	TestEqual(TEXT("short 950"), GloamRules::ShortNumber(950.0).ToString(), FString(TEXT("950")));
	TestEqual(TEXT("short 12.4K"), GloamRules::ShortNumber(12400.0).ToString(), FString(TEXT("12.4K")));
	TestEqual(TEXT("short 3.1M"), GloamRules::ShortNumber(3100000.0).ToString(), FString(TEXT("3.1M")));
	TestEqual(TEXT("short 999999"), GloamRules::ShortNumber(999999.0).ToString(), FString(TEXT("1M")));
	TestEqual(TEXT("short 1,284"), GloamRules::ShortNumber(1284.0).ToString(), FString(TEXT("1,284")));
	TestEqual(TEXT("short 1,000"), GloamRules::ShortNumber(999.6).ToString(), FString(TEXT("1,000")));
	TestEqual(TEXT("short -9,999"), GloamRules::ShortNumber(-9999.4).ToString(), FString(TEXT("-9,999")));
	TestEqual(TEXT("short 10K"), GloamRules::ShortNumber(9999.6).ToString(), FString(TEXT("10K")));
	TestEqual(TEXT("short 50K"), GloamRules::ShortNumber(50000.0).ToString(), FString(TEXT("50K")));
	TestEqual(TEXT("short 200K"), GloamRules::ShortNumber(200000.0).ToString(), FString(TEXT("200K")));
	FGloamAffix Line;
	Line.Stat = EGloamStat::SpellPower;
	Line.Value = 0.12f;
	TestEqual(TEXT("stat line"), GloamRules::StatLine(Line).ToString(), FString(TEXT("+12% Spell Power")));
	Line.Value = -0.10f;
	TestEqual(TEXT("drawback line"), GloamRules::StatLine(Line).ToString(), FString(TEXT("-10% Spell Power")));
	Line.Stat = EGloamStat::StillGuard;
	Line.Value = 0.09f;
	TestEqual(TEXT("a line that takes harm away"), GloamRules::StatLine(Line).ToString(), FString(TEXT("9% less harm taken while standing still")));
	Line.Value = -0.05f;
	TestEqual(TEXT("and one that adds it"), GloamRules::StatLine(Line).ToString(), FString(TEXT("5% more harm taken while standing still")));
	return true;
}

// ---------------------------------------------------------------- Tables

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTablesTest, "Gloamdelve.Rules.Tables", GloamRulesTestsLocal::Flags)
bool FGloamTablesTest::RunTest(const FString& Parameters)
{
	const auto HasText = [this](const TCHAR* Table, int32 Index, const FText& Text)
	{
		TestFalse(FString::Printf(TEXT("%s %d has text"), Table, Index), Text.IsEmpty());
	};

	for (int32 Index = 1; Index < GloamCount<EGloamSpell>(); ++Index)
	{
		const EGloamSpell Which = static_cast<EGloamSpell>(Index);
		const FGloamSpellInfo& Info = GloamRules::Spell(Which);
		TestTrue(FString::Printf(TEXT("spell %d has its own row"), Index), Info.Spell == Which);
		HasText(TEXT("spell"), Index, Info.Name);
		HasText(TEXT("spell blurb"), Index, Info.Blurb);
		HasText(TEXT("rank 5"), Index, Info.RankFive);
		HasText(TEXT("rank 10"), Index, Info.RankTen);
		int32 BadRanks = 0;
		float Before = -1.f;
		for (int32 Rank = 1; Rank <= 25; ++Rank)
		{
			const FGloamSpellNumbers At = GloamRules::SpellNumbers(Which, Rank);
			const bool bSound = FMath::IsFinite(At.Damage) && At.Damage >= Before && (At.Damage > 0.f || At.Seconds > 0.f) && At.Cooldown > 0.f
				&& FMath::Abs(At.Mana) <= 60.f && At.Range >= 0.f && At.Radius >= 0.f && At.Seconds >= 0.f && At.Count >= 0;
			BadRanks += bSound ? 0 : 1;
			Before = At.Damage;
		}
		TestEqual(FString::Printf(TEXT("spell %d has sound numbers at ranks 1 to 25"), Index), BadRanks, 0);
		const FGloamSpellNumbers One = GloamRules::SpellNumbers(Which, 1);
		const FGloamSpellNumbers Many = GloamRules::SpellNumbers(Which, 25);
		TestTrue(FString::Printf(TEXT("spell %d grows"), Index), Many.Damage > One.Damage);
		TestTrue(FString::Printf(TEXT("spell %d cooldown stops at 20%%"), Index), GloamRulesTestsLocal::Near(Many.Cooldown, One.Cooldown * 0.8f, 0.001f));
	}
	TestTrue(TEXT("lance at rank 5"), GloamRulesTestsLocal::Near(GloamRules::SpellNumbers(EGloamSpell::GlassLance, 5).Damage, 2.6f * 1.48f, 0.001f));
	TestEqual(TEXT("lance width at rank 5"), GloamRules::SpellNumbers(EGloamSpell::GlassLance, 5).Radius, 70.f);
	TestEqual(TEXT("tether jumps at rank 4"), GloamRules::SpellNumbers(EGloamSpell::VoltTether, 4).Count, 5);
	TestEqual(TEXT("tether jumps at rank 5"), GloamRules::SpellNumbers(EGloamSpell::VoltTether, 5).Count, 7);

	for (int32 Index = 0; Index < GloamCount<EGloamFoeKind>(); ++Index)
	{
		const FGloamFoeInfo& Info = GloamRules::Foe(static_cast<EGloamFoeKind>(Index));
		TestTrue(FString::Printf(TEXT("foe %d has its own row"), Index), GloamIndex(Info.Kind) == Index && Info.Health > 0.f && Info.PackCost > 0.f);
		TestTrue(FString::Printf(TEXT("foe %d: bosses are never picked at random"), Index), Info.bBoss == (Info.SpawnWeight <= 0.f));
		HasText(TEXT("foe"), Index, Info.Name);
	}
	for (int32 Index = 0; Index < GloamCount<EGloamStat>(); ++Index)
	{
		const GloamRulesInner::FAffixRow& Row = GloamRulesInner::Affix(static_cast<EGloamStat>(Index));
		TestTrue(FString::Printf(TEXT("stat %d has its own row"), Index), GloamIndex(Row.Stat) == Index && FCString::Strlen(Row.Word) > 0);
		TestTrue(FString::Printf(TEXT("stat %d can roll"), Index), Row.Slots != 0 || Row.Stat == EGloamStat::WeaponDamage);
		HasText(TEXT("stat"), Index, Row.Label);
	}
	uint32 PowerSlots = 0;
	for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
	{
		const EGloamPower Which = static_cast<EGloamPower>(Index);
		HasText(TEXT("power"), Index, GloamRules::PowerName(Which));
		HasText(TEXT("power blurb"), Index, GloamRules::PowerBlurb(Which));
		PowerSlots |= GloamRulesInner::Power(Which).Slots;
	}
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
		HasText(TEXT("slot"), Index, GloamRules::SlotName(Slot));
		TestTrue(FString::Printf(TEXT("slot %d has a power"), Index), (PowerSlots & GloamRulesInner::SlotBit(Slot)) != 0);
		TestTrue(FString::Printf(TEXT("slot %d has a base"), Index), GloamRules::ItemBases().ContainsByPredicate(
			[Slot](const FGloamItemBase& Base) { return GloamRulesInner::SlotBit(Base.Slot) == GloamRulesInner::SlotBit(Slot); }));
	}
	for (int32 Index = 0; Index < GloamCount<EGloamAttribute>(); ++Index)
	{
		HasText(TEXT("attribute"), Index, GloamRules::AttributeName(static_cast<EGloamAttribute>(Index)));
		HasText(TEXT("attribute blurb"), Index, GloamRules::AttributeBlurb(static_cast<EGloamAttribute>(Index)));
	}
	for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index) { HasText(TEXT("rarity"), Index, GloamRules::RarityName(static_cast<EGloamRarity>(Index))); }
	for (int32 Index = 0; Index < GloamCount<EGloamTrait>(); ++Index) { HasText(TEXT("trait"), Index, GloamRules::TraitName(static_cast<EGloamTrait>(Index))); }
	for (int32 Index = 1; Index < GloamCount<EGloamEvent>(); ++Index) { HasText(TEXT("event"), Index, GloamRules::EventName(static_cast<EGloamEvent>(Index))); }
	for (int32 Index = 1; Index < GloamCount<EGloamKeystone>(); ++Index)
	{
		HasText(TEXT("keystone"), Index, GloamRules::KeystoneName(static_cast<EGloamKeystone>(Index)));
		HasText(TEXT("keystone blurb"), Index, GloamRules::KeystoneBlurb(static_cast<EGloamKeystone>(Index)));
	}

	TSet<FName> Ids;
	for (const FGloamItemBase& Base : GloamRules::ItemBases())
	{
		Ids.Add(Base.Id);
		const bool bHeld = Base.Slot == EGloamSlot::Weapon || Base.Slot == EGloamSlot::Offhand;
		TestTrue(Base.Id.ToString() + TEXT(" held mesh"), bHeld != Base.HeldMesh.IsNone());
		TestTrue(Base.Id.ToString() + TEXT(" stats"), Base.Stats.Num() > 0 && !Base.Name.IsEmpty());
	}
	TestEqual(TEXT("All gear bases are unique"), Ids.Num(), GloamRules::ItemBases().Num());
	// Check the catalogue size separately so a duplicate can never hide an extra item.
	const TCHAR* Instruments[] = {TEXT("FogChime"), TEXT("EmberCage"), TEXT("MoonTarge"), TEXT("BeaconVane"), TEXT("Hailglass"), TEXT("ReefHarp")};
	for (const TCHAR* Id : Instruments)
	{
		const auto* Base = GloamRules::FindBase(FName(Id));
		TestTrue(FString(Id) + TEXT(" has its own offhand"), Base && Base->Slot == EGloamSlot::Offhand && !Base->HeldMesh.IsNone());
	}
	TestEqual(TEXT("Original equipment, class kits and six new instruments"), Ids.Num(), 214 + GloamReach::Total * 30 + static_cast<int32>(UE_ARRAY_COUNT(Instruments)));
	for (int32 Index = 0; Index < GloamCount<EGloamFolk>(); ++Index)
	{
		HasText(TEXT("folk"), Index, GloamRules::FolkName(static_cast<EGloamFolk>(Index)));
		HasText(TEXT("trade"), Index, GloamRules::FolkTrade(static_cast<EGloamFolk>(Index)));
	}

	// Bad ids give empty rows and never crash.
	TestTrue(TEXT("no base"), GloamRules::FindBase(TEXT("NoSuchThing")) == nullptr);
	TestTrue(TEXT("no spell"), GloamRules::Spell(EGloamSpell::Count).Spell == EGloamSpell::None);
	TestEqual(TEXT("no spell damage"), GloamRules::SpellNumbers(EGloamSpell::None, 3).Damage, 0.f);
	TestTrue(TEXT("no foe"), GloamRules::Foe(EGloamFoeKind::Count).Name.IsEmpty());
	return true;
}

// ---------------------------------------------------------------- Rolls

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRollsTest, "Gloamdelve.Rules.Rolls", GloamRulesTestsLocal::Flags)
bool FGloamRollsTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	FRandomStream Rng(20261);
	int32 Faults = 0;
	int32 LowLines = 0;
	int32 WithRanks = 0;
	TSet<EGloamStat> Stats;
	TSet<EGloamPower> Powers;
	TSet<FName> Bases;
	constexpr int32 Batches = 10;
	for (int32 Index = 0; Index < 10000 * Batches; ++Index)
	{
		const int32 Level = 1 + Index % 80;
		const EGloamRarity Rarity = static_cast<EGloamRarity>(Index % GloamCount<EGloamRarity>());
		const FGloamItem Item = GloamRules::RollItem(Rng, Level, Rarity);
		const EGloamRarity Due = Rarity == EGloamRarity::Matched && Level < GloamConst::MatchedFromFloor ? EGloamRarity::Gilded : Rarity;
		const FString Wrong = Item.Rarity != Due || Item.ItemLevel != Level ? FString(TEXT("wrong rarity or level")) : Fault(Item);
		if (!Wrong.IsEmpty() && ++Faults <= 5)
		{
			AddError(FString::Printf(TEXT("Roll %d (%s): %s"), Index, *Item.Name, *Wrong));
		}
		for (const FGloamAffix& Line : Item.Affixes)
		{
			Stats.Add(Line.Stat);
			WithRanks += Line.Stat == EGloamStat::SpellRanks ? 1 : 0;
			LowLines += GloamRulesInner::AffixPart(Line.Stat, Item.ItemLevel, Line.Value) < 0.5f ? 1 : 0;
		}
		Powers.Add(Item.Power);
		Bases.Add(Item.Base);
	}
	TestEqual(TEXT("faulty rolls"), Faults, 0);
	TestEqual(TEXT("every stat but weapon damage appears"), Stats.Num(), GloamCount<EGloamStat>() - 1);
	TestEqual(TEXT("every power appears, and none"), Powers.Num(), GloamCount<EGloamPower>());
	TestEqual(TEXT("every base appears"), Bases.Num(), GloamRules::ItemBases().Num());
	TestTrue(TEXT("values spread over their range"), LowLines > 6000 * Batches && LowLines < 19000 * Batches);
	TestTrue(TEXT("spell ranks are rare"), WithRanks > 100 * Batches && WithRanks < 2200 * Batches);

	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index)
	{
		const EGloamSlot Slot = static_cast<EGloamSlot>(Index);
		TestTrue(FString::Printf(TEXT("a roll for slot %d fits it"), Index), GloamRules::Fits(GloamRules::RollItem(Rng, 5, EGloamRarity::Gilded, Slot), Slot));
	}

	const auto Share = [&Rng](int32 Floor, float Luck, EGloamRarity Wanted)
	{
		constexpr int32 Tries = 40000;
		int32 Hits = 0;
		for (int32 Index = 0; Index < Tries; ++Index) { Hits += GloamRules::RollRarity(Rng, Floor, Luck) == Wanted ? 1 : 0; }
		return static_cast<float>(Hits) / Tries;
	};
	// Floor 1: 72 + 24 + 4 = 100. Floor 50: 14 + 26 + 34 + 13 + 6 + 4 + 1.52 = 98.52. With Luck 1: 40 + 2 x 58.52 = 157.04.
	TestEqual(TEXT("Plain share up here"), Share(1, 0.f, EGloamRarity::Plain), 0.72f, 0.012f);
	TestEqual(TEXT("Gilded share up here"), Share(1, 0.f, EGloamRarity::Gilded), 0.04f, 0.006f);
	TestEqual(TEXT("Plain share deep down"), Share(50, 0.f, EGloamRarity::Plain), 14.f / 98.52f, 0.010f);
	TestEqual(TEXT("Gilded share deep down"), Share(50, 0.f, EGloamRarity::Gilded), 34.f / 98.52f, 0.012f);
	TestEqual(TEXT("Moonlit share deep down"), Share(50, 0.f, EGloamRarity::Moonlit), 13.f / 98.52f, 0.010f);
	TestEqual(TEXT("Storied share deep down"), Share(50, 0.f, EGloamRarity::Storied), 6.f / 98.52f, 0.007f);
	TestEqual(TEXT("Matched share deep down"), Share(50, 0.f, EGloamRarity::Matched), 4.f / 98.52f, 0.006f);
	TestEqual(TEXT("Abyssal share deep down"), Share(50, 0.f, EGloamRarity::Abyssal), 1.52f / 98.52f, 0.004f);
	TestEqual(TEXT("Moonlit share with Luck"), Share(50, 1.f, EGloamRarity::Moonlit), 26.f / 157.04f, 0.012f);
	TestEqual(TEXT("no Moonlit before floor 8"), Share(7, 5.f, EGloamRarity::Moonlit), 0.f);
	TestEqual(TEXT("no Abyssal before floor 25"), Share(24, 5.f, EGloamRarity::Abyssal), 0.f);
	// The deeper, the better: the mean rank of a find grows with every step.
	double Last = -1.0;
	for (const int32 Floor : { 1, 5, 10, 20, 30, 40, 50, 70 })
	{
		double Mean = 0.0;
		for (int32 Index = 0; Index < 40000; ++Index) { Mean += GloamRarityRank(GloamRules::RollRarity(Rng, Floor, 0.f)) / 40000.0; }
		AddInfo(FString::Printf(TEXT("Floor %d: a find has rank %.2f on average, 0 is plain and 6 abyssal"), Floor, Mean));
		TestTrue(FString::Printf(TEXT("floor %d gives better things than the floors above"), Floor), Mean > Last);
		Last = Mean;
	}
	TestEqual(TEXT("no Matched before floor 10"), Share(9, 5.f, EGloamRarity::Matched), 0.f);
	TestEqual(TEXT("no Storied before floor 3"), Share(2, 5.f, EGloamRarity::Storied), 0.f);

	FRandomStream First(77);
	FRandomStream Second(77);
	const FGloamItem A = GloamRules::RollItem(First, 20, EGloamRarity::Storied);
	const FGloamItem B = GloamRules::RollItem(Second, 20, EGloamRarity::Storied);
	TestTrue(TEXT("the same seed gives the same item"), FGloamItem::StaticStruct()->CompareScriptStruct(&A, &B, PPF_None));
	return true;
}

// ---------------------------------------------------------------- Sheet

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSheetTest, "Gloamdelve.Rules.Sheet", GloamRulesTestsLocal::Flags)
bool FGloamSheetTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	FGloamHeroSave Data;
	Data.Level = 10;
	Data.Attributes = { { EGloamAttribute::Insight, 20 }, { EGloamAttribute::Vigor, 10 }, { EGloamAttribute::Clarity, 15 }, { EGloamAttribute::Reflex, 5 } };
	const FGloamSheet Bare = GloamRules::BuildSheet(Data, {});
	TestEqual(TEXT("bare weapon damage"), Bare.WeaponDamage, 6.f * GloamRules::ItemOffence(10), 0.01f);
	TestEqual(TEXT("health"), Bare.MaxHealth, 80.f + 80.f + 40.f, 0.01f);
	TestEqual(TEXT("mana"), Bare.MaxMana, 120.f, 0.01f);
	TestEqual(TEXT("mana per second"), Bare.ManaPerSecond, 4.9f, 0.001f);
	TestEqual(TEXT("crit chance"), Bare.CritChance, 0.055f, 0.0001f);
	TestEqual(TEXT("dodge"), Bare.DodgeCooldown, 2.4f / 1.02f, 0.001f);
	TestEqual(TEXT("element scale"), Bare.ElementScale[GloamIndex(EGloamElement::Volt)], 1.2f, 0.0001f);

	FGloamItem Staff = GloamRulesInner::PlainItem(TEXT("Lampstaff"), 1);
	Staff.Rarity = EGloamRarity::Storied;
	Staff.Power = EGloamPower::SplitWick;
	const auto Add = [](TArray<FGloamAffix>& Lines, EGloamStat Stat, float Value)
	{
		FGloamAffix& Line = Lines.AddDefaulted_GetRef();
		Line.Stat = Stat;
		Line.Value = Value;
	};
	Add(Staff.Affixes, EGloamStat::EmberPower, 0.10f);
	Add(Staff.Affixes, EGloamStat::SpellRanks, 1.f);
	Add(Staff.Affixes, EGloamStat::Insight, 5.f);
	Data.Worn.Add(EGloamSlot::Weapon, Staff);
	TArray<FGloamAffix> Boons;
	Add(Boons, EGloamStat::SpellPower, 0.30f);
	Add(Boons, EGloamStat::CooldownCut, 0.90f);
	Add(Boons, EGloamStat::MoveSpeed, 0.90f);
	Add(Boons, EGloamStat::CastSpeed, 9.f);
	Add(Boons, EGloamStat::CritChance, 9.f);
	const FGloamSheet Full = GloamRules::BuildSheet(Data, Boons);
	const float Strong = GloamRules::RarityStrength(EGloamRarity::Storied);
	TestEqual(TEXT("staff damage"), Full.WeaponDamage, 12.f * Strong, 0.001f);
	TestEqual(TEXT("ember scale"), Full.ElementScale[GloamIndex(EGloamElement::Ember)], 1.65f, 0.0001f);
	TestEqual(TEXT("brine scale"), Full.ElementScale[GloamIndex(EGloamElement::Brine)], 1.55f, 0.0001f);
	TestEqual(TEXT("bonus ranks"), Full.BonusRanks, 1);
	TestTrue(TEXT("power"), Full.Has(EGloamPower::SplitWick) && !Full.Has(EGloamPower::EchoStep));
	TestEqual(TEXT("cooldown cap"), Full.CooldownScale, 0.60f, 0.0001f);
	TArray<FGloamAffix> Slower;
	Add(Slower, EGloamStat::CooldownCut, -0.20f);
	TestEqual(TEXT("the omen Quiet Bells"), GloamRules::BuildSheet(Data, Slower).CooldownScale, 1.20f, 0.0001f);
	Add(Slower, EGloamStat::CooldownCut, -0.90f);
	TestEqual(TEXT("cooldown floor"), GloamRules::BuildSheet(Data, Slower).CooldownScale, 1.25f, 0.0001f);
	TestEqual(TEXT("move cap"), Full.MoveScale, 1.40f, 0.0001f);
	TestEqual(TEXT("cast cap"), Full.CastRate, 1.75f, 0.0001f);
	TestEqual(TEXT("crit cap"), Full.CritChance, 0.60f, 0.0001f);
	TestEqual(TEXT("dart damage"), GloamRules::SpellDamage(Full, EGloamSpell::LampDart, 2), 12.f * Strong * 1.1f * 1.65f, 0.01f);
	// Lamp Dart at rank 1 with one rank from the staff: 1.1 x 12 x 1.65 every 0.4158 s at 1.75 the pace, 60% crits for +50%.
	TestEqual(TEXT("damage a second"), Full.DamagePerSecond, 12.f * Strong * 1.1f * 1.65f / (0.42f * 0.99f) * 1.75f * 1.3f, 0.1f);
	TestEqual(TEXT("bare toughness is health"), Bare.Toughness, Bare.MaxHealth, 0.01f);
	FGloamHeroSave Clad = Data;
	Clad.Worn.Add(EGloamSlot::Chest, GloamRulesInner::PlainItem(TEXT("UshersCoat"), 1));
	const FGloamSheet Coat = GloamRules::BuildSheet(Clad, {});
	TestEqual(TEXT("a coat makes tougher"), Coat.Toughness, (Bare.MaxHealth + 5.f) * 71.f / 60.f, 0.1f);
	Clad.CurrentFloor = 40;
	TestTrue(TEXT("but less so far down"), GloamRules::BuildSheet(Clad, {}).Toughness < Coat.Toughness);
	TestEqual(TEXT("ward absorbs health"), GloamRules::SpellDamage(Full, EGloamSpell::LensWard, 1), Full.MaxHealth * 0.30f, 0.01f);
	return true;
}

// ---------------------------------------------------------------- Backpack

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPackTest, "Gloamdelve.Rules.Pack", GloamRulesTestsLocal::Flags)
bool FGloamPackTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	UGloamHero* Hero = NewHero(5);
	FRandomStream Rng(4242);
	const FGloamItem StaffA = GloamRules::RollItem(Rng, 3, EGloamRarity::Etched, EGloamSlot::Weapon, EGloamHeroClass::Wizard);
	const FGloamItem StaffB = GloamRules::RollItem(Rng, 3, EGloamRarity::Gilded, EGloamSlot::Weapon, EGloamHeroClass::Wizard);
	TestTrue(TEXT("add"), Hero->AddItem(StaffA) && Hero->AddItem(StaffB));
	TestFalse(TEXT("an empty item is refused"), Hero->AddItem(FGloamItem()));
	TestFalse(TEXT("a staff is no hat"), Hero->EquipFromPack(0, EGloamSlot::Helmet));
	TestTrue(TEXT("equip"), Hero->EquipFromPack(0));
	TestTrue(TEXT("worn"), Hero->Worn(EGloamSlot::Weapon).Id == StaffA.Id);
	TestTrue(TEXT("swap"), Hero->EquipFromPack(1));
	TestTrue(TEXT("the old one is back in the same cell"), Hero->Data().Pack[1].Id == StaffA.Id && Hero->Worn(EGloamSlot::Weapon).Id == StaffB.Id);

	// Rings fill the left side, then the right side, then replace the left one.
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Hero->AddItem(GloamRules::RollItem(Rng, 1, EGloamRarity::Plain, EGloamSlot::RingRight, EGloamHeroClass::Wizard));
		const int32 Cell = Hero->Data().Pack.IndexOfByPredicate([](const FGloamItem& Item) { return GloamRules::Fits(Item, EGloamSlot::RingLeft); });
		Hero->EquipFromPack(Cell);
		TestTrue(TEXT("ring side"), Hero->Worn(Index == 1 ? EGloamSlot::RingRight : EGloamSlot::RingLeft).IsValid());
	}

	while (Hero->FreeCells() > 0) { Hero->AddItem(GloamRules::RollItem(Rng, 2, EGloamRarity::Etched, EGloamSlot::Boots)); }
	TestFalse(TEXT("a full pack takes nothing"), Hero->AddItem(StaffA));
	TestFalse(TEXT("no unequip into a full pack"), Hero->Unequip(EGloamSlot::Weapon));
	TestTrue(TEXT("still worn"), Hero->Worn(EGloamSlot::Weapon).Id == StaffB.Id);
	TestTrue(TEXT("a swap works with a full pack"), Hero->EquipFromPack(1) && Hero->Worn(EGloamSlot::Weapon).Id == StaffA.Id);

	const int32 Boots = Hero->Data().Pack.IndexOfByPredicate([](const FGloamItem& Item) { return GloamRules::Fits(Item, EGloamSlot::Boots); });
	const int32 Before = Hero->Data().Filings;
	const int32 Worth = GloamRules::SalvageValue(Hero->Data().Pack[Boots]);
	Hero->ToggleLock(Boots);
	TestFalse(TEXT("a locked item is not salvaged"), Hero->Salvage(Boots));
	TestFalse(TEXT("a locked item is not taken"), Hero->TakeFromPack(Boots).IsValid());
	Hero->ToggleLock(Boots);
	TestTrue(TEXT("salvage"), Hero->Salvage(Boots) && Worth > 0 && Hero->Data().Filings == Before + Worth);

	// The bench keeps an item legal.
	Hero->AddFilings(100000);
	Hero->SetFloor(30);
	const int32 Gilded = Hero->Data().Pack.IndexOfByPredicate([&StaffB](const FGloamItem& Item) { return Item.Id == StaffB.Id; });
	if (TestTrue(TEXT("the Gilded weapon is in the pack"), Gilded != INDEX_NONE))
	{
		const int32 Purse = Hero->Data().Filings;
		const int32 Cost = GloamRules::ReforgeCost(StaffB);
		TestTrue(TEXT("reforge"), Hero->Reforge(Gilded) && Hero->Data().Filings == Purse - Cost);
		TestEqual(TEXT("legal after reforge"), Fault(Hero->Data().Pack[Gilded]), FString());
		const float Part = GloamRulesInner::AffixPart(Hero->Data().Pack[Gilded].Affixes[0].Stat, 3, Hero->Data().Pack[Gilded].Affixes[0].Value);
		TestTrue(TEXT("raise"), Hero->Raise(Gilded) && Hero->Data().Pack[Gilded].ItemLevel == 30);
		TestEqual(TEXT("legal after raise"), Fault(Hero->Data().Pack[Gilded]), FString());
		const FGloamAffix& Line = Hero->Data().Pack[Gilded].Affixes[0];
		TestEqual(TEXT("same place in the range"), GloamRulesInner::AffixPart(Line.Stat, 30, Line.Value), Part, 0.17f);
		TestFalse(TEXT("nothing left to raise"), Hero->Raise(Gilded));
	}

	// One line of the player's choice.
	if (Gilded != INDEX_NONE)
	{
		int32 Before2 = 0;
		for (int32 Round = 0; Round < 12; ++Round)
		{
			const FGloamItem Was = Hero->Data().Pack[Gilded];
			const int32 Line = Round % Was.Affixes.Num();
			const int32 Cost = GloamRules::RerollCost(Was);
			TestTrue(TEXT("dearer each time"), Cost > Before2);
			Before2 = Cost;
			Hero->AddFilings(Cost);
			const int32 Purse = Hero->Data().Filings;
			TestTrue(TEXT("reroll"), Hero->RerollLine(Gilded, Line) && Hero->Data().Filings == Purse - Cost);
			const FGloamItem& Is = Hero->Data().Pack[Gilded];
			TestEqual(TEXT("legal after a reroll"), Fault(Is), FString());
			TestTrue(TEXT("counted"), Is.Rerolls == Round + 1 && Is.Affixes.Num() == Was.Affixes.Num() && Is.Id == Was.Id);
			for (int32 Other = 0; Other < Was.Affixes.Num(); ++Other)
			{
				TestTrue(TEXT("the other lines stay"), Other == Line || (Is.Affixes[Other].Stat == Was.Affixes[Other].Stat && Is.Affixes[Other].Value == Was.Affixes[Other].Value));
			}
		}
		TestFalse(TEXT("no such line"), Hero->RerollLine(Gilded, 9));
		TestFalse(TEXT("no such item"), Hero->RerollLine(-1, 0));
	}

	// Random play: after every step the hero holds exactly the items a separate list says.
	TArray<FGuid> Expected;
	Collect(*Hero, Expected);
	int32 Wrong = 0;
	for (int32 Step = 0; Step < 4000 && Wrong == 0; ++Step)
	{
		const int32 Cell = Rng.RandRange(-1, GloamConst::PackSize);
		const FGloamItem Held = Hero->Data().Pack.IsValidIndex(Cell) ? Hero->Data().Pack[Cell] : FGloamItem();
		const EGloamSlot Slot = static_cast<EGloamSlot>(Rng.RandHelper(GloamCount<EGloamSlot>()));
		const int32 Action = Rng.RandHelper(9);
		switch (Action)
		{
		case 0: case 1:
		{
			const FGloamItem Item = GloamRules::RollItem(Rng, 12, static_cast<EGloamRarity>(Rng.RandHelper(GloamCount<EGloamRarity>())));
			if (Hero->AddItem(Item)) { Expected.Add(Item.Id); }
			break;
		}
		case 2: Hero->EquipFromPack(Cell); break;
		case 3: Hero->EquipFromPack(Cell, Slot); break;
		case 4: Hero->Unequip(Slot); break;
		case 5: Hero->MovePack(Cell, Rng.RandRange(-1, GloamConst::PackSize)); break;
		case 6: if (Hero->Salvage(Cell)) { Expected.RemoveSingle(Held.Id); } break;
		case 7: if (const FGloamItem Taken = Hero->TakeFromPack(Cell); Taken.IsValid()) { Expected.RemoveSingle(Taken.Id); } break;
		default: if (Step % 5 == 0) { Hero->SortPack(); } else { Hero->ToggleLock(Cell); } break;
		}
		TArray<FGuid> Actual;
		Collect(*Hero, Actual);
		Expected.Sort();
		if (Actual != Expected || Hero->Data().Pack.Num() != GloamConst::PackSize)
		{
			++Wrong;
			AddError(FString::Printf(TEXT("Step %d, action %d: %d items held, %d expected"), Step, Action, Actual.Num(), Expected.Num()));
		}
	}

	int32 Unlocked = 0;
	for (const FGloamItem& Item : Hero->Data().Pack) { Unlocked += Item.IsValid() && !Item.bLocked && Item.Rarity < EGloamRarity::Gilded ? 1 : 0; }
	const int32 Free = Hero->FreeCells();
	TestEqual(TEXT("bulk salvage count"), Hero->SalvageBelow(EGloamRarity::Gilded), Unlocked);
	TestEqual(TEXT("bulk salvage frees the cells"), Hero->FreeCells(), Free + Unlocked);
	return true;
}

// ---------------------------------------------------------------- Points and repair

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamProgressTest, "Gloamdelve.Rules.Progress", GloamRulesTestsLocal::Flags)
bool FGloamProgressTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	UGloamHero* Hero = NewHero();
	TestEqual(TEXT("starting attribute"), Hero->Data().Attributes.FindRef(EGloamAttribute::Reflex), 5);
	TestEqual(TEXT("starting dart"), Hero->RankOf(EGloamSpell::LampDart), 1);
	TestTrue(TEXT("starting button"), Hero->SpellOn(0) == EGloamSpell::GlassLance && Hero->SpellOn(1) == EGloamSpell::TidalRing);
	TestEqual(TEXT("starting health"), Hero->Sheet().MaxHealth, 108.f);

	int32 Told = 0;
	Hero->OnLevelUp.AddLambda([&Told](int32 NewLevel) { Told = NewLevel; });
	Hero->AddXp(GloamRules::XpToNext(1) + GloamRules::XpToNext(2) + 10.f);
	TestEqual(TEXT("two levels at once"), Told, 3);
	TestEqual(TEXT("left over xp"), Hero->Data().Xp, 10.f, 0.01f);
	TestEqual(TEXT("attribute points"), Hero->Data().AttributePoints, 6);
	TestEqual(TEXT("spell points"), Hero->Data().SpellPoints, 2);
	TestEqual(TEXT("mastery points"), Hero->Data().MasteryPoints, 2);

	TestTrue(TEXT("spend"), Hero->SpendAttribute(EGloamAttribute::Vigor));
	TestFalse(TEXT("locked spell"), Hero->SpendSpellPoint(EGloamSpell::Lodestar));
	TestTrue(TEXT("learn"), Hero->SpendSpellPoint(EGloamSpell::TidalRing));
	TestTrue(TEXT("raising a spell preserves its button"), Hero->SpellOn(1) == EGloamSpell::TidalRing);
	TestTrue(TEXT("buttons swap"), Hero->SetButton(0, EGloamSpell::TidalRing) && Hero->SpellOn(1) == EGloamSpell::GlassLance);
	TestFalse(TEXT("the basic spell has no button"), Hero->SetButton(0, EGloamSpell::LampDart));
	TestFalse(TEXT("unlearned spells have no button"), Hero->SetButton(0, EGloamSpell::Lodestar));

	TestFalse(TEXT("a refund costs filings"), Hero->RefundAll());
	Hero->AddFilings(60);
	TestTrue(TEXT("refund"), Hero->RefundAll());
	TestEqual(TEXT("attribute points back"), Hero->Data().AttributePoints, 6);
	TestEqual(TEXT("spell points back"), Hero->Data().SpellPoints, 2);
	TestEqual(TEXT("filings spent"), Hero->Data().Filings, 0);
	Hero->AddFilings(10);
	TestTrue(TEXT("filings pay only what is there"), !Hero->SpendFilings(11) && !Hero->SpendFilings(-1) && Hero->SpendFilings(10) && Hero->Data().Filings == 0);
	TestFalse(TEXT("nothing to refund"), Hero->RefundAll());

	Hero->CountDeath();
	TestEqual(TEXT("death never takes a level"), Hero->Data().Level, 3);
	TestEqual(TEXT("xp stops at zero"), Hero->Data().Xp, 0.f);
	FGloamAffix Boon;
	Boon.Stat = EGloamStat::SpellPower;
	Boon.Value = 0.3f;
	Hero->AddBoon(Boon);
	TestEqual(TEXT("boon counts"), Hero->Sheet().ElementScale[0], 1.35f, 0.0001f);
	Hero->SetFloor(4);
	TestEqual(TEXT("a boon ends with the floor"), Hero->Boons().Num(), 0);
	TestTrue(TEXT("floor facts"), Hero->Data().DeepestFloor == 4 && Hero->Data().FloorVisits == 1);

	// Broken data becomes usable data.
	FGloamHeroSave Bad;
	Bad.Level = -7;
	Bad.Xp = std::numeric_limits<float>::quiet_NaN();
	Bad.Filings = -3;
	Bad.Attributes.Add(EGloamAttribute::Insight, 9000);
	Bad.SpellRanks.Add(EGloamSpell::Lodestar, 500);
	Bad.Buttons = { EGloamSpell::Lodestar, EGloamSpell::Lodestar, EGloamSpell::LampDart };
	Bad.Pack.SetNum(3);
	Bad.Pack[1].Base = TEXT("NoSuchThing");
	Bad.Pack[2] = GloamRulesInner::PlainItem(TEXT("FeltSlippers"), 4);
	Bad.Worn.Add(EGloamSlot::Helmet, GloamRulesInner::PlainItem(TEXT("CogRing"), 2));
	AddExpectedMessage(TEXT("Dropped an unknown item"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	Hero->LoadFrom(Bad);
	const FGloamHeroSave& Good = Hero->Data();
	TestTrue(TEXT("level, xp and filings"), Good.Level == 1 && Good.Xp == 0.f && Good.Filings == 0);
	TestTrue(TEXT("points"), Good.AttributePoints == 0 && Good.SpellPoints == 0 && Good.Attributes.Num() == GloamCount<EGloamAttribute>());
	TestTrue(TEXT("buttons"), Good.Buttons.Num() == GloamConst::SpellButtons && Good.Buttons[0] == EGloamSpell::GlassLance);
	TestTrue(TEXT("pack"), Good.Pack.Num() == GloamConst::PackSize && Hero->FreeCells() == GloamConst::PackSize - 2);
	TestFalse(TEXT("a ring is no hat"), Hero->Worn(EGloamSlot::Helmet).IsValid());
	return true;
}

// ---------------------------------------------------------------- Saves

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSavesTest, "Gloamdelve.Rules.Saves", GloamRulesTestsLocal::Flags)
bool FGloamSavesTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	// No Init and no world: this only touches the files of the heroes it makes itself, and removes them again.
	UGloamGameInstance* Game = NewObject<UGloamGameInstance>(GEngine);
	AddExpectedMessage(TEXT("could not be"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	AddExpectedMessage(TEXT("loaded from its backup"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);

	if (!TestTrue(TEXT("create"), Game->CreateHero(TEXT("  Round Trip  "))))
	{
		return false;
	}
	const FGuid Id = Game->GetHero()->Data().Id;
	TestEqual(TEXT("name is trimmed"), Game->GetHero()->Data().HeroName, FString(TEXT("Round Trip")));
	TestTrue(TEXT("starts with a staff"), Game->GetHero()->Worn(EGloamSlot::Weapon).Base == FName(TEXT("Lampstaff")));

	FRandomStream Rng(9);
	Game->GetHero()->AddXp(5000.f);
	Game->GetHero()->SpendAttribute(EGloamAttribute::Clarity);
	Game->GetHero()->SpendSpellPoint(EGloamSpell::VoltTether);
	Game->GetHero()->SetFloor(7);
	Game->GetHero()->AddFilings(321);
	for (int32 Index = 0; Index < 12; ++Index)
	{
		Game->GetHero()->AddItem(GloamRules::RollItem(Rng, 7, static_cast<EGloamRarity>(Index % 4), EGloamSlot::None, EGloamHeroClass::Wizard));
	}
	Game->GetHero()->EquipFromPack(3);
	Game->GetHero()->ToggleLock(2);
	const FGloamHeroSave Written = Game->GetHero()->Data();

	const auto SameAs = [](const FGloamHeroSave& Left, FGloamHeroSave Right)
	{
		Right.LastPlayed = Left.LastPlayed;      // stamped at the moment of writing
		return FGloamHeroSave::StaticStruct()->CompareScriptStruct(&Left, &Right, PPF_None);
	};
	Game->ReleaseHero();                         // an asynchronous save, which SelectHero has to wait for
	TestTrue(TEXT("nobody is selected"), Game->GetHero() == nullptr);
	TestTrue(TEXT("select"), Game->SelectHero(Id));
	TestTrue(TEXT("round trip"), Game->GetHero() && SameAs(Written, Game->GetHero()->Data()));

	// Two saves, so the backup holds the state before the last one. Then the main file is ruined in three ways.
	if (Game->GetHero())
	{
		Game->SaveHero(true);
		Game->GetHero()->AddFilings(1000);
		Game->ReleaseHero();
	}
	TArray<uint8> Bytes;
	Game->ListHeroes();                          // waits for the writes
	UGameplayStatics::LoadDataFromSlot(Bytes, SlotOf(Id), 0);
	TestTrue(TEXT("the file has content"), Bytes.Num() > 200);
	for (int32 Way = 0; Way < 3 && Bytes.Num() > 200; ++Way)
	{
		TArray<uint8> Broken = Bytes;
		if (Way == 0) { Broken.SetNum(Broken.Num() / 2); }
		else if (Way == 1) { Broken[Broken.Num() / 2] ^= 0x5A; }
		else { Broken.Init(0xEE, 64); }
		UGameplayStatics::SaveDataToSlot(Broken, SlotOf(Id), 0);
		TestTrue(TEXT("falls back to the backup"), Game->SelectHero(Id));
		TestTrue(TEXT("the backup is the save before"), Game->GetHero() && SameAs(Written, Game->GetHero()->Data()));
		const FGloamHeroSummary* Row = nullptr;
		const TArray<FGloamHeroSummary> List = Game->ListHeroes();
		Row = List.FindByPredicate([&Id](const FGloamHeroSummary& Each) { return Each.Id == Id; });
		TestTrue(TEXT("listed as usable"), Row && !Row->bDamaged && Row->Level == Written.Level);
		Game->ReleaseHero();                     // writes a good main file again
		TestTrue(TEXT("whole again"), Game->SelectHero(Id));
		Game->ReleaseHero();
		Game->ListHeroes();
	}

	// Both files ruined: listed as damaged, not loaded, not deleted.
	TArray<uint8> Junk;
	Junk.Init(0x11, 300);
	UGameplayStatics::SaveDataToSlot(Junk, SlotOf(Id), 0);
	UGameplayStatics::SaveDataToSlot(Junk, SlotOf(Id) + TEXT("_bak"), 0);
	TestFalse(TEXT("nothing to load"), Game->SelectHero(Id));
	TestTrue(TEXT("no hero"), Game->GetHero() == nullptr);
	const TArray<FGloamHeroSummary> Damaged = Game->ListHeroes();
	TestTrue(TEXT("listed as damaged"), Damaged.ContainsByPredicate([&Id](const FGloamHeroSummary& Each) { return Each.Id == Id && Each.bDamaged; }));
	TestTrue(TEXT("the file is still there"), UGameplayStatics::DoesSaveGameExist(SlotOf(Id), 0));
	TestTrue(TEXT("delete"), Game->DeleteHero(Id));
	TestFalse(TEXT("main file gone"), UGameplayStatics::DoesSaveGameExist(SlotOf(Id), 0));
	TestFalse(TEXT("backup gone"), UGameplayStatics::DoesSaveGameExist(SlotOf(Id) + TEXT("_bak"), 0));

	// A temporary hero never reaches the disk.
	TestTrue(TEXT("temporary hero"), Game->CreateHero(TEXT("Passing"), true));
	const FGuid Passing = Game->GetHero()->Data().Id;
	Game->SaveHero(true);
	Game->ReleaseHero();
	Game->ListHeroes();
	TestFalse(TEXT("no file for it"), UGameplayStatics::DoesSaveGameExist(SlotOf(Passing), 0));

	// The class of a hero is kept in the file and shown in the list.
	if (TestTrue(TEXT("create a Harrier"), Game->CreateHero(TEXT("Hound Friend"), false, EGloamHeroClass::Harrier)))
	{
		const FGuid Hunter = Game->GetHero()->Data().Id;
		TestTrue(TEXT("starts with a bow"), Game->GetHero()->Worn(EGloamSlot::Weapon).Base == FName(TEXT("ReelBow")));
		Game->ReleaseHero();
		const TArray<FGloamHeroSummary> List = Game->ListHeroes();
		TestTrue(TEXT("listed with its class"), List.ContainsByPredicate([&Hunter](const FGloamHeroSummary& Each)
		{
			return Each.Id == Hunter && Each.HeroClass == EGloamHeroClass::Harrier;
		}));
		TestTrue(TEXT("loads as a Harrier"), Game->SelectHero(Hunter) && Game->GetHero()->HeroClass() == EGloamHeroClass::Harrier);
		TestTrue(TEXT("removed again"), Game->DeleteHero(Hunter));
	}
	return true;
}

// ---------------------------------------------------------------- Classes

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesTest, "Gloamdelve.Rules.Classes", GloamRulesTestsLocal::Flags)
bool FGloamClassesTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	const int32 Unlocks[GloamConst::ClassSpellCount] = { 1, 1, 1, 1, 1, 1, 11, 14 };
	TSet<EGloamSpell> Taken;
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		const FGloamClassInfo& Info = GloamRules::Class(Who);
		const FString At = Info.Name.ToString() + TEXT(": ");
		TestTrue(At + TEXT("row and text"), Info.HeroClass == Who && !Info.Name.IsEmpty() && !Info.Blurb.IsEmpty() && !Info.GaugeName.IsEmpty());
		for (int32 Slot = 0; Slot < GloamConst::ClassSpellCount; ++Slot)
		{
			const FGloamSpellInfo& Row = GloamRules::Spell(Info.Spells[Slot]);
			TestTrue(At + FString::Printf(TEXT("skill %d is its own"), Slot), Row.Spell != EGloamSpell::None && Row.HeroClass == Who && !Taken.Contains(Row.Spell));
			TestEqual(At + FString::Printf(TEXT("skill %d unlocks in order"), Slot), Row.UnlockLevel, Unlocks[Slot]);
			Taken.Add(Row.Spell);
		}

		const FGloamItemBase* Start = GloamRules::FindBase(Info.StartWeapon);
		TestTrue(At + TEXT("starting weapon"), Start && Start->Slot == EGloamSlot::Weapon && Start->ForClass(Who));
		int32 OwnWeapons = 0;
		int32 OwnOffhands = 0;
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			const bool bOnly = Base.ClassMask == GloamRulesInner::ClassBit(Who);
			OwnWeapons += bOnly && Base.Slot == EGloamSlot::Weapon ? 1 : 0;
			OwnOffhands += bOnly && Base.Slot == EGloamSlot::Offhand ? 1 : 0;
		}
		TestTrue(At + TEXT("three weapons and two off hands"), OwnWeapons >= 3 && OwnOffhands >= 2);
		for (int32 Slot = 1; Slot < GloamCount<EGloamSlot>(); ++Slot)
		{
			const uint32 Bit = GloamRulesInner::SlotBit(static_cast<EGloamSlot>(Slot));
			bool bPower = false;
			for (int32 Power = 1; Power < GloamCount<EGloamPower>(); ++Power)
			{
				const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(static_cast<EGloamPower>(Power));
				bPower |= (Row.Slots & Bit) != 0 && (Row.ClassMask & GloamRulesInner::ClassBit(Who)) != 0;
			}
			TestTrue(At + FString::Printf(TEXT("slot %d has a power"), Slot), bPower);
		}

		// A new hero of the class.
		UGloamHero* Hero = NewHero(1, Who);
		TestEqual(At + TEXT("all combat inputs have a training rank"), Hero->Data().SpellRanks.Num(), GloamConst::SpellButtons + 1);
		for (int32 Slot = 0; Slot < GloamConst::SpellButtons; ++Slot)
		{
			TestTrue(At + TEXT("starting assignment"), Hero->SpellOn(Slot) == Info.Spells[Slot + 1] && Hero->RankOf(Hero->SpellOn(Slot)) == 1);
		}
		FGloamHeroSave Legacy = Hero->Data();
		Legacy.Buttons = { Info.Spells[5], Info.Spells[5], Info.Spells[0] };
		Legacy.SpellRanks.Remove(Info.Spells[3]);
		Hero->LoadFrom(Legacy);
		TestTrue(At + TEXT("repair keeps custom bindings"), Hero->SpellOn(0) == Info.Spells[5]);
		for (int32 Slot = 1; Slot <= GloamConst::SpellButtons; ++Slot)
		{
			TestTrue(At + TEXT("a repaired bar includes each starter"), Hero->Data().Buttons.Contains(Info.Spells[Slot]));
		}
		TestFalse(At + TEXT("the basic attack has no button"), Hero->SetButton(1, Info.Spells[0]));
		TestEqual(At + TEXT("health"), Hero->Sheet().MaxHealth, Info.BaseHealth + Info.HealthPerLevel + 20.f, 0.01f);
		TestEqual(At + TEXT("gauge"), Hero->Sheet().MaxMana, 100.f, 0.01f);
		TestTrue(At + TEXT("gauge refill"), Info.bGaugeStartsEmpty == (Hero->Sheet().ManaPerSecond <= 0.f));

		UGloamHero* Old = NewHero(40, Who);
		for (int32 Which = 1; Which < GloamCount<EGloamSpell>(); ++Which)
		{
			const EGloamSpell Spell = static_cast<EGloamSpell>(Which);
			TestEqual(At + FString::Printf(TEXT("may learn skill %d only if it is its own"), Which),
				Old->SpendSpellPoint(Spell), GloamRules::Spell(Spell).HeroClass == Who);
		}
	}
	TestEqual(TEXT("every skill belongs to somebody"), Taken.Num(), GloamCount<EGloamSpell>() - 1);
	TestEqual(TEXT("Tension comes back at 7 a second"), NewHero(1, EGloamHeroClass::Clockwright)->Sheet().ManaPerSecond, 7.f, 0.01f);
	TestEqual(TEXT("Focus comes back at 14 a second"), NewHero(1, EGloamHeroClass::Harrier)->Sheet().ManaPerSecond, 14.f, 0.01f);
	TestTrue(TEXT("a bad class gives an empty row"), GloamRules::Class(EGloamHeroClass::Count).Name.IsEmpty());

	FGloamAffix Line;
	Line.Stat = EGloamStat::Mana;
	Line.Value = 12.f;
	TestEqual(TEXT("gauge line"), GloamRules::StatLineFor(Line, EGloamHeroClass::Bellwarden).ToString(), FString(TEXT("+12 Pressure")));
	TestEqual(TEXT("mana line"), GloamRules::StatLine(Line).ToString(), FString(TEXT("+12 Mana")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassGearTest, "Gloamdelve.Rules.ClassGear", GloamRulesTestsLocal::Flags)
bool FGloamClassGearTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	FRandomStream Rng(31337);
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		const FString At = GloamRules::Class(Who).Name.ToString() + TEXT(": ");
		UGloamHero* Hero = NewHero(5, Who);
		int32 Faults = 0;
		TSet<FName> Bases;
		for (int32 Roll = 0; Roll < 42000; ++Roll)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(Roll % GloamCount<EGloamSlot>());
			const FGloamItem Item = GloamRules::RollItem(Rng, 1 + Roll % 70, static_cast<EGloamRarity>(Rng.RandHelper(GloamCount<EGloamRarity>())), Slot, Who);
			const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
			FString Wrong = Fault(Item);
			if (Wrong.IsEmpty() && !(Base && Base->ForClass(Who))) { Wrong = TEXT("cannot be worn"); }
			if (Wrong.IsEmpty() && (GloamRulesInner::Power(Item.Power).ClassMask & GloamRulesInner::ClassBit(Who)) == 0) { Wrong = TEXT("power of another class"); }
			if (Wrong.IsEmpty() && GloamRules::Class(Who).bGaugeStartsEmpty
				&& Item.Affixes.ContainsByPredicate([](const FGloamAffix& Line) { return Line.Stat == EGloamStat::ManaRegen; }))
			{
				Wrong = TEXT("regeneration on a gauge that has none");
			}
			if (!Wrong.IsEmpty() && ++Faults <= 5)
			{
				AddError(FString::Printf(TEXT("%s%s: %s"), *At, *Item.Name, *Wrong));
			}
			Bases.Add(Item.Base);
		}
		TestEqual(At + TEXT("faulty rolls"), Faults, 0);
		int32 Wearable = 0;
		for (const FGloamItemBase& Base : GloamRules::ItemBases()) { Wearable += Base.ForClass(Who) ? 1 : 0; }
		TestEqual(At + TEXT("everything it can wear turns up"), Bases.Num(), Wearable);

		// A weapon of each class: only the hero's own can be worn, and a preview of the others changes nothing.
		for (int32 Other = 0; Other < GloamCount<EGloamHeroClass>(); ++Other)
		{
			const EGloamHeroClass Owner = static_cast<EGloamHeroClass>(Other);
			const FGloamItem Weapon = GloamRulesInner::PlainItem(GloamRules::Class(Owner).StartWeapon, 30);
			TestTrue(At + TEXT("weapon goes in the pack"), Hero->AddItem(Weapon));
			const int32 Cell = Hero->Data().Pack.IndexOfByPredicate([&Weapon](const FGloamItem& Each) { return Each.Id == Weapon.Id; });
			const bool bBetter = Hero->Preview(Weapon, EGloamSlot::Weapon).WeaponDamage > Hero->Sheet().WeaponDamage;
			const bool bFits = GloamRules::FindBase(Weapon.Base)->ForClass(Who);
			TestTrue(At + TEXT("preview"), bFits || !bBetter);
			TestEqual(At + TEXT("equip"), Hero->EquipFromPack(Cell), bFits);
			// A full roster outgrew one 40-slot backpack. After a swap its old
			// weapon is in the sampled cell, so free that cell between owners.
			if (Hero->Data().Pack.IsValidIndex(Cell) && Hero->Data().Pack[Cell].IsValid())
			{
				TestTrue(At + TEXT("release previous weapon"),Hero->TakeFromPack(Cell).IsValid());
			}
		}

		// Gear of another class on the body, as in a file that was tampered with: it moves to the pack.
		FGloamHeroSave Mixed = NewHero(3, Who)->Data();
		EGloamHeroClass Next = static_cast<EGloamHeroClass>((Index + 1) % GloamCount<EGloamHeroClass>());
		while (GloamRules::FindBase(GloamRules::Class(Next).StartWeapon)->ForClass(Who)) { Next = static_cast<EGloamHeroClass>((GloamIndex(Next) + 1) % GloamCount<EGloamHeroClass>()); }
		Mixed.Worn.Add(EGloamSlot::Weapon, GloamRulesInner::PlainItem(GloamRules::Class(Next).StartWeapon, 2));
		Hero->LoadFrom(Mixed);
		TestTrue(At + TEXT("foreign weapon is put away"), !Hero->Worn(EGloamSlot::Weapon).IsValid() && Hero->FreeCells() == GloamConst::PackSize - 1);
	}

	// Names: no word twice ("Riveted Riveted Hauberk"), no two bases alike, and short enough for a card.
	TSet<FString> Names;
	for (const FGloamItemBase& Base : GloamRules::ItemBases())
	{
		const FString Plain = Base.Name.ToString();
		Names.Add(Plain);
		TArray<FString> Words;
		Plain.ParseIntoArray(Words, TEXT(" "));
		for (int32 Index = 0; Index < GloamCount<EGloamStat>(); ++Index)
		{
			const GloamRulesInner::FAffixRow& Row = GloamRulesInner::Affix(static_cast<EGloamStat>(Index));
			TestFalse(Plain + TEXT(" repeats the word ") + Row.Word, Words.Contains(FString(Row.Word)));
			TestTrue(Plain + TEXT(" is short enough"), Plain.Len() + FCString::Strlen(Row.Word) < 36);
		}
		FGloamItem Item = GloamRulesInner::PlainItem(Base.Id, 9);
		TestEqual(TEXT("a Plain item has the name of its base"), Item.Name, Plain);
		int32 Before = 0;
		for (const EGloamRarity Rarity : { EGloamRarity::Plain, EGloamRarity::Etched, EGloamRarity::Gilded, EGloamRarity::Moonlit, EGloamRarity::Storied, EGloamRarity::Matched, EGloamRarity::Abyssal })
		{
			Item.Rarity = Rarity;
			const int32 Price = GloamRules::BuyPrice(Item);
			TestTrue(Plain + TEXT(": buying costs more than salvage returns"), Price > Before && Price > 2 * GloamRules::SalvageValue(Item));
			Before = Price;
		}
	}
	TestEqual(TEXT("different names"), Names.Num(), GloamRules::ItemBases().Num());
	TestEqual(TEXT("nothing costs nothing"), GloamRules::BuyPrice(FGloamItem()), 0);
	return true;
}

// ---------------------------------------------------------------- Masteries

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMasteriesTest, "Gloamdelve.Rules.Masteries", GloamRulesTestsLocal::Flags)
bool FGloamMasteriesTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	constexpr int32 PerBranch = GloamConst::MasteryTiers + 1;
	TSet<FName> Ids;
	TSet<EGloamKeystone> Stones;
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		const TArray<FGloamMasteryNode>& Nodes = GloamRules::Masteries(Who);
		const FString At = GloamRules::Class(Who).Name.ToString() + TEXT(": ");
		if (!TestEqual(At + TEXT("nodes"), Nodes.Num(), GloamConst::MasteryBranches * PerBranch))
		{
			return false;
		}
		for (int32 Place = 0; Place < Nodes.Num(); ++Place)
		{
			const FGloamMasteryNode& Node = Nodes[Place];
			const FString Label = At + Node.Id.ToString();
			TestTrue(Label + TEXT(" is in its place"), Node.HeroClass == Who && Node.Branch == Place / PerBranch && Node.Tier == Place % PerBranch);
			TestTrue(Label + TEXT(" has text"), !Node.Name.IsEmpty() && !Node.Blurb.IsEmpty() && Node.Name.ToString().Len() <= 20);
			TestTrue(Label + TEXT(" is found by its id"), GloamRules::FindMastery(Node.Id) == &Node);
			const bool bKey = Node.Tier == GloamConst::MasteryTiers - 1;
			const bool bEnd = Node.Tier == GloamConst::MasteryTiers;
			TestTrue(Label + TEXT(" ranks"), Node.MaxRank == (bKey ? 1 : bEnd ? 0 : 5) && bKey == (Node.Keystone != EGloamKeystone::None));
			TestTrue(Label + TEXT(" gives something"), bKey || (Node.PerRank.Value > 0.f && Node.PerRank.Stat < EGloamStat::Count));
			Ids.Add(Node.Id);
			if (bKey)
			{
				Stones.Add(Node.Keystone);
			}
		}

		// Every node can be reached, and none before its time.
		UGloamHero* Hero = NewHero(200, Who);
		TestEqual(At + TEXT("points at level 200"), Hero->Data().MasteryPoints, 199);
		for (const FGloamMasteryNode& Node : Nodes)
		{
			TestEqual(At + Node.Id.ToString() + TEXT(" opens in order"), Hero->CanSpendMastery(Node.Id), Node.Tier == 0);
		}
		int32 Spent = 0;
		for (int32 Place = 0; Place < Nodes.Num(); ++Place)
		{
			const FGloamMasteryNode& Node = Nodes[Place];
			const int32 Wanted = Node.MaxRank > 0 ? Node.MaxRank : 2;
			for (int32 Rank = 0; Rank < Wanted; ++Rank)
			{
				TestTrue(At + Node.Id.ToString() + TEXT(" can be bought"), Hero->SpendMastery(Node.Id));
				++Spent;
				if (Node.Tier < GloamConst::MasteryTiers)
				{
					const int32 Need = Node.Tier == GloamConst::MasteryTiers - 1 ? 1 : Node.Tier == GloamConst::MasteryTiers - 2 ? 5 : 3;
					TestEqual(At + Nodes[Place + 1].Id.ToString() + TEXT(" waits for the node above"), Hero->CanSpendMastery(Nodes[Place + 1].Id), Rank + 1 >= Need);
				}
			}
			TestEqual(At + Node.Id.ToString() + TEXT(" stops at its limit"), Hero->CanSpendMastery(Node.Id), Node.MaxRank == 0);
		}
		TestTrue(At + TEXT("points and ranks add up"), Hero->Data().MasteryPoints == 199 - Spent && Hero->MasteryRank(Nodes[0].Id) == 5);
		for (const FGloamMasteryNode& Node : Nodes)
		{
			TestTrue(At + TEXT("keystones reach the sheet"), Node.Keystone == EGloamKeystone::None || Hero->Sheet().Has(Node.Keystone));
		}
		const FGloamHeroSave Full = Hero->Data();
		Hero->LoadFrom(Full);
		TestTrue(At + TEXT("a full board survives loading"), Hero->Data().Masteries.Num() == Nodes.Num() && Hero->Data().MasteryPoints == 199 - Spent);
		Hero->AddFilings(20 * 200);
		TestTrue(At + TEXT("refund"), Hero->RefundAll() && Hero->Data().MasteryPoints == 199 && Hero->Data().Masteries.Num() == 0 && Hero->Sheet().KeystoneMask.IsEmpty());

		// Nodes that hang loose, of another class, or paid with points the hero never had.
		FGloamHeroSave Bad = Hero->Data();
		Bad.Masteries.Add(Nodes[3].Id, 5);
		Bad.Masteries.Add(FName(TEXT("NoSuchNode")), 5);
		Bad.Masteries.Add(GloamRules::Masteries(static_cast<EGloamHeroClass>((Index + 1) % GloamCount<EGloamHeroClass>()))[0].Id, 5);
		Bad.MasteryPoints = 99999;
		Hero->LoadFrom(Bad);
		TestTrue(At + TEXT("loose nodes are dropped"), Hero->Data().Masteries.Num() == 0 && Hero->Data().MasteryPoints == 199);
		Bad = Hero->Data();
		Bad.Level = 3;
		Bad.Masteries.Add(Nodes[0].Id, 5);
		Hero->LoadFrom(Bad);
		TestTrue(At + TEXT("no unpaid ranks"), Hero->Data().Masteries.Num() == 0 && Hero->Data().MasteryPoints == 2);
		for (int32 Branch = 0; Branch < GloamConst::MasteryBranches; ++Branch)
		{
			TestFalse(At + TEXT("branch name"), GloamRules::BranchName(Who, Branch).IsEmpty());
		}
	}
	TestEqual(TEXT("node ids are unique"), Ids.Num(), GloamCount<EGloamHeroClass>() * GloamConst::MasteryBranches * PerBranch);
	TestTrue(TEXT("every keystone has its node"), Stones.Num() == GloamCount<EGloamKeystone>() - 1 && !Stones.Contains(EGloamKeystone::None));
	TestTrue(TEXT("unknown node"), GloamRules::FindMastery(TEXT("NoSuchNode")) == nullptr && GloamRules::FindMastery(NAME_None) == nullptr);

	// Shares: the Bellwarden's hull and the Harrier's pack.
	FGloamHeroSave Hull;
	Hull.HeroClass = EGloamHeroClass::Bellwarden;
	Hull.Level = 60;
	const FGloamSheet Bare = GloamRules::BuildSheet(Hull, {});
	for (const FGloamMasteryNode& Node : GloamRules::Masteries(EGloamHeroClass::Bellwarden))
	{
		if (Node.Branch == 0) { Hull.Masteries.Add(Node.Id, FMath::Max(Node.MaxRank, 1)); }
	}
	const FGloamSheet Thick = GloamRules::BuildSheet(Hull, {});
	TestEqual(TEXT("damage cut"), Thick.DamageCut, 0.125f, 0.0001f);
	TestTrue(TEXT("more health"), Thick.MaxHealth > Bare.MaxHealth * 1.15f && Thick.MaxHealth < Bare.MaxHealth * 1.4f);
	FGloamHeroSave Pack;
	Pack.HeroClass = EGloamHeroClass::Harrier;
	for (const FGloamMasteryNode& Node : GloamRules::Masteries(EGloamHeroClass::Harrier))
	{
		if (Node.Branch == 0 && Node.MaxRank != 0) { Pack.Masteries.Add(Node.Id, Node.MaxRank); }
	}
	TestEqual(TEXT("animals"), GloamRules::BuildSheet(Pack, {}).CompanionScale, 1.8f, 0.0001f);
	return true;
}

// ---------------------------------------------------------------- Version one heroes

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVersionOneTest, "Gloamdelve.Rules.VersionOne", GloamRulesTestsLocal::Flags)
bool FGloamVersionOneTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	// What version one wrote: a Wizard, and none of the fields that came later. The engine leaves fields with their
	// default value out of a save, so bytes made from this struct look like the old file.
	UGloamSave* Old = NewObject<UGloamSave>(GetTransientPackage());
	Old->Version = 1;
	FGloamHeroSave& Data = Old->Hero;
	Data.Id = FGuid::NewGuid();
	Data.HeroName = TEXT("Old Friend");
	Data.HeroSeed = 77;
	Data.Level = 12;
	Data.Xp = 40.f;
	Data.Attributes = { { EGloamAttribute::Insight, 25 }, { EGloamAttribute::Vigor, 15 }, { EGloamAttribute::Clarity, 8 }, { EGloamAttribute::Reflex, 5 } };
	Data.SpellRanks = { { EGloamSpell::LampDart, 4 }, { EGloamSpell::GlassLance, 5 }, { EGloamSpell::TidalRing, 3 }, { EGloamSpell::Lodestar, 1 } };
	Data.Buttons = { EGloamSpell::Lodestar, EGloamSpell::GlassLance, EGloamSpell::None, EGloamSpell::TidalRing, EGloamSpell::None };
	Data.Worn.Add(EGloamSlot::Weapon, GloamRulesInner::PlainItem(TEXT("TuningFork"), 9));
	Data.Worn.Add(EGloamSlot::Offhand, GloamRulesInner::PlainItem(TEXT("TideGlobe"), 9));
	Data.Worn.Add(EGloamSlot::RingLeft, GloamRulesInner::PlainItem(TEXT("KelpBand"), 9));
	Data.CurrentFloor = 9;
	Data.DeepestFloor = 11;

	TArray<uint8> Bytes;
	TestTrue(TEXT("written"), UGameplayStatics::SaveGameToMemory(Old, Bytes));
	const UGloamSave* Read = Cast<UGloamSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
	if (!TestTrue(TEXT("read"), Read != nullptr))
	{
		return false;
	}
	TestTrue(TEXT("no class in the file means a Wizard"), Read->Hero.HeroClass == EGloamHeroClass::Wizard);
	TestTrue(TEXT("no masteries in the file"), Read->Hero.Masteries.Num() == 0 && Read->Hero.MasteryPoints == 0);

	UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
	Hero->LoadFrom(Read->Hero);
	const FGloamHeroSave& Now = Hero->Data();
	for (const auto& Learned : Data.SpellRanks)
	{
		TestEqual(TEXT("Every paid rank is preserved"),Now.SpellRanks.FindRef(Learned.Key),Learned.Value);
	}
	TestEqual(TEXT("The old bar keeps its length"), Now.Buttons.Num(), Data.Buttons.Num());
	for (int32 i = 0; i < Data.Buttons.Num() && i < Now.Buttons.Num(); ++i)
	{
		if (Data.Buttons[i] != EGloamSpell::None) { TestEqual(TEXT("Assigned buttons stay assigned"), Now.Buttons[i], Data.Buttons[i]); }
		else { TestTrue(TEXT("Unused buttons get a learned skill"), Now.Buttons[i] != EGloamSpell::None && Now.SpellRanks.FindRef(Now.Buttons[i]) > 0); }
	}
	TestEqual(TEXT("Only the three missing class starters are added"),Now.SpellRanks.Num(),Data.SpellRanks.Num()+3);
	TestEqual(TEXT("Old skill points spent on the starter abilities are returned"),Now.SpellPoints,1);
	for (int32 I=0; I<GloamCount<EGloamAttribute>(); ++I)
	{
		const auto Key=static_cast<EGloamAttribute>(I);
		TestEqual(TEXT("Every legacy attribute survives and new attributes start at base"),Now.Attributes.FindRef(Key),
			Data.Attributes.Contains(Key)?Data.Attributes.FindRef(Key):GloamAttributeBase(Key));
	}
	TestTrue(TEXT("gear kept"), Now.Worn.Num() == 3 && Hero->FreeCells() == GloamConst::PackSize);
	TestTrue(TEXT("place kept"), Now.CurrentFloor == 9 && Now.DeepestFloor == 11 && Now.Level == 12);
	TestEqual(TEXT("health as before"), Hero->Sheet().MaxHealth, 80.f + 96.f + 60.f, 0.01f);
	TestEqual(TEXT("mastery points are given"), Now.MasteryPoints, 11);

	// What version three adds.
	TestTrue(TEXT("no lenses, and no broken ones"), Now.Lenses.Num() == 0 && Now.SetLenses.Num() == 0);
	TestTrue(TEXT("the first tide is open, none is chosen"), Now.OpenTide == 1 && Now.Tide == 0);
	TestTrue(TEXT("no boss, no visits"), Now.LastBoss == EGloamFoeKind::Siltling && Now.LastFellBy.IsEmpty() && Now.MooringVisits == 0 && Now.ContractsDone == 0);
	TestEqual(TEXT("three contracts"), Now.Contracts.Num(), GloamConst::ContractCount);
	const TArray<FGloamContractState> Offered = Now.Contracts;
	for (const FGloamContractState& Each : Offered)
	{
		TestFalse(TEXT("a contract has a line"), GloamRules::ContractLine(Each).IsEmpty());
	}
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Now.Worn) { TestTrue(TEXT("no sets"), Pair.Value.Set.IsNone() && Pair.Value.Rerolls == 0); }

	// Never twice.
	const TArray<FGloamMasteryNode>& Nodes = GloamRules::Masteries(EGloamHeroClass::Wizard);
	for (int32 Round = 0; Round < 3; ++Round)
	{
		const FGloamHeroSave Again = Hero->Data();
		Hero->LoadFrom(Again);
		TestEqual(TEXT("not twice"), Hero->Data().MasteryPoints, 11 - Round);
		TestTrue(TEXT("spend one"), Hero->SpendMastery(Nodes[0].Id));
	}
	Hero->AddXp(GloamRules::XpToNext(12) - Hero->Data().Xp + 1.f);
	for (int32 Index = 0; Index < Offered.Num() && Index < Hero->Data().Contracts.Num(); ++Index)
	{
		TestTrue(TEXT("loading keeps the contracts"), Hero->Data().Contracts[Index].Kind == Offered[Index].Kind && Hero->Data().Contracts[Index].Need == Offered[Index].Need);
	}
	TestTrue(TEXT("one more for the next level"), Hero->Data().Level == 13 && Hero->Data().MasteryPoints == 9);
	const FGloamHeroSave Later = Hero->Data();
	Hero->LoadFrom(Later);
	TestTrue(TEXT("the same after loading"), Hero->Data().MasteryPoints == 9 && Hero->MasteryRank(Nodes[0].Id) == 3);
	return true;
}

// ---------------------------------------------------------------- Deep floors

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDeepTest, "Gloamdelve.Rules.Deep", GloamRulesTestsLocal::Flags)
bool FGloamDeepTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	// A hero of level 1000 in the best gear of floor 900, once without masteries and once with all points in one branch.
	FRandomStream Rng(900);
	for (int32 Index = 0; Index < GloamCount<EGloamHeroClass>(); ++Index)
	{
		const EGloamHeroClass Who = static_cast<EGloamHeroClass>(Index);
		FGloamHeroSave Data = NewHero(1000, Who)->Data();
		Data.Attributes.Add(EGloamAttribute::Insight, 1503);
		Data.Attributes.Add(EGloamAttribute::Reflex, 1504);
		for (int32 Slot = 1; Slot < GloamCount<EGloamSlot>(); ++Slot)
		{
			const EGloamSlot Which = static_cast<EGloamSlot>(Slot);
			Data.Worn.Add(Which, GloamRules::RollItem(Rng, 900, EGloamRarity::Storied, Which, Who));
		}
		const FGloamSheet Without = GloamRules::BuildSheet(Data, {});
		for (int32 Branch = 0; Branch < GloamConst::MasteryBranches; ++Branch)
		{
			FGloamHeroSave Trained = Data;
			for (const FGloamMasteryNode& Node : GloamRules::Masteries(Who))
			{
				if (Node.Branch == Branch) { Trained.Masteries.Add(Node.Id, Node.MaxRank > 0 ? Node.MaxRank : 973); }
			}
			const FGloamSheet Sheet = GloamRules::BuildSheet(Trained, {});
			const FString At = FString::Printf(TEXT("%s, branch %d: "), *GloamRules::Class(Who).Name.ToString(), Branch);
			TestTrue(At + TEXT("shares stay under their caps"), Sheet.CritChance <= 0.6001f && Sheet.CastRate <= 1.7501f && Sheet.CooldownScale >= 0.5999f
				&& Sheet.MoveScale <= 1.4001f && Sheet.DodgeCooldown >= 1.f && Sheet.DamageCut <= 0.5f && Sheet.BonusRanks <= 5);
			TestTrue(At + TEXT("health"), FMath::IsFinite(Sheet.MaxHealth) && Sheet.MaxHealth < 8.f * Without.MaxHealth);
			TestTrue(At + TEXT("gauge"), Sheet.MaxMana < 2000.f && Sheet.ManaPerSecond < 200.f);
			TestTrue(At + TEXT("animals"), Sheet.CompanionScale >= 1.f && Sheet.CompanionScale < 13.f);
			for (const EGloamSpell Spell : GloamRules::Class(Who).Spells)
			{
				// Masteries are a slow climb next to foe health, which doubles every eight or nine floors.
				const auto Average = [Spell](const FGloamSheet& From)
				{
					return GloamRules::SpellDamage(From, Spell, 25) * (1.f + From.CritChance * From.CritDamage);
				};
				TestTrue(At + TEXT("damage"), FMath::IsFinite(Average(Sheet)) && Average(Sheet) > 0.f && Average(Sheet) < 12.f * Average(Without));
			}
		}
	}
	return true;
}

// ---------------------------------------------------------------- Floors

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFloorRulesTest, "Gloamdelve.Rules.Floors", GloamRulesTestsLocal::Flags)
bool FGloamFloorRulesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("rooms on floor 1"), GloamRules::RoomCount(1), 9);
	TestEqual(TEXT("rooms on floor 10"), GloamRules::RoomCount(10), 14);
	TestEqual(TEXT("rooms on floor 25"), GloamRules::RoomCount(25), 22);
	TestEqual(TEXT("rooms far down"), GloamRules::RoomCount(4000), 30);
	int32 Wrong = 0;
	for (int32 Floor = 2; Floor <= 1000; ++Floor)
	{
		Wrong += GloamRules::RoomCount(Floor) < GloamRules::RoomCount(Floor - 1) || GloamRules::FoeBudget(Floor) < GloamRules::FoeBudget(Floor - 1) ? 1 : 0;
	}
	TestEqual(TEXT("floors never shrink"), Wrong, 0);

	Wrong = 0;
	constexpr int32 Biomes = 9;                                 // the Salt Stair and the Rootwell join in GloamChart, see GloamBelowTests
	TestTrue(TEXT("floors 26 to 30"), GloamRules::BiomeFor(26, 0) == EGloamBiome::InkArchive && GloamRules::BiomeFor(30, 0) == EGloamBiome::InkArchive);
	TestTrue(TEXT("floors 31 to 35"), GloamRules::BiomeFor(31, 0) == EGloamBiome::FrostedPumps && GloamRules::BiomeFor(35, 0) == EGloamBiome::FrostedPumps);
	TSet<int32> Orders;
	TSet<int32> Ways;
	for (int32 Seed = -100; Seed <= 100; ++Seed)
	{
		FGloamBiomeMask Round = 0;
		int32 Way = 0;
		for (int32 Block = 0; Block < 60; ++Block)
		{
			const int32 First = Block * GloamConst::BossEvery + 1;
			const EGloamBiome Biome = GloamRules::BiomeFor(First, Seed);
			for (int32 Step = 1; Step < GloamConst::BossEvery; ++Step) { Wrong += GloamRules::BiomeFor(First + Step, Seed) != Biome ? 1 : 0; }
			Wrong += Seed == 0 && Block < Biomes && GloamIndex(Biome) != Block ? 1 : 0;
			Wrong += Block == 0 && Biome != EGloamBiome::DrownedHalls ? 1 : 0;
			Wrong += Block < 3 && (Biome == EGloamBiome::StarVault || Biome == EGloamBiome::InkArchive) ? 1 : 0;
			if (Block < Biomes) { Way = Way * 10 + GloamIndex(Biome); }
			Wrong += Block > 0 && Biome == GloamRules::BiomeFor(First - 1, Seed) ? 1 : 0;
			Round |= FGloamBiomeMask::Bit(Biome);
			if (Block % Biomes == Biomes - 1)
			{
				Wrong += Round != FGloamBiomeMask::FirstN(Biomes) ? 1 : 0;       // all of them in every round
				Round = 0;
			}
			if (Block >= Biomes && Block < 2 * Biomes) { Orders.Add(Block * 10 + GloamIndex(Biome)); }
		}
		Ways.Add(Way);
	}
	TestEqual(TEXT("biome rules"), Wrong, 0);
	AddInfo(FString::Printf(TEXT("%d different ways down among 201 heroes"), Ways.Num()));
	TestTrue(TEXT("heroes go different ways from the start"), Ways.Num() >= 120);      // 576 are possible
	TestTrue(TEXT("the order differs between heroes"), Orders.Num() >= 40);
	TestTrue(TEXT("floor 0 counts as 1"), GloamRules::BiomeFor(0, 3) == EGloamBiome::DrownedHalls);

	// Something new can be met in every biome, and nothing is homeless.
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		int32 Kinds = 0;
		int32 Animals = 0;
		for (int32 Kind = 0; Kind < GloamCount<EGloamFoeKind>(); ++Kind)
		{
			const FGloamFoeInfo& Info = GloamRules::Foe(static_cast<EGloamFoeKind>(Kind));
			if (Info.SpawnWeight > 0.f && (Info.BiomeMask & FGloamBiomeMask::Bit(Index)) != 0)
			{
				++Kinds;
				Animals += Info.bAnimal ? 1 : 0;
			}
		}
		TestTrue(FString::Printf(TEXT("biome %d has foes and at least two animals"), Index), Kinds >= 10 && Animals >= 2);
		TestFalse(FString::Printf(TEXT("biome %d has a name"), Index), GloamRules::BiomeName(static_cast<EGloamBiome>(Index)).IsEmpty());
	}

	FGloamBountyState Bounty;
	TestTrue(TEXT("no bounty, no line"), GloamRules::BountyLine(Bounty).IsEmpty());
	Bounty.Kind = EGloamBounty::SmashThings;
	Bounty.Need = 12;
	Bounty.Have = 4;
	TestEqual(TEXT("count"), GloamRules::BountyLine(Bounty).ToString(), FString(TEXT("Smash 12 things: 4")));
	Bounty.bDone = true;
	TestEqual(TEXT("done"), GloamRules::BountyLine(Bounty).ToString(), FString(TEXT("Smash 12 things: done")));
	Bounty = FGloamBountyState();
	Bounty.Kind = EGloamBounty::SwiftDescent;
	Bounty.SecondsLeft = 124.2f;
	TestEqual(TEXT("clock"), GloamRules::BountyLine(Bounty).ToString(), FString(TEXT("Reach the hatch in time: 2:05")));
	for (int32 Index = 1; Index < GloamCount<EGloamBounty>(); ++Index)
	{
		Bounty.Kind = static_cast<EGloamBounty>(Index);
		TestFalse(FString::Printf(TEXT("bounty %d has text"), Index), GloamRules::BountyLine(Bounty).IsEmpty());
	}
	return true;
}

// ---------------------------------------------------------------- Lenses

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLensesTest, "Gloamdelve.Rules.Lenses", GloamRulesTestsLocal::Flags)
bool FGloamLensesTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	const auto Make = [](EGloamLens Kind, int32 Quality = 1)
	{
		FGloamLens Lens;
		Lens.Kind = Kind;
		Lens.Quality = Quality;
		return Lens;
	};

	// Every lens has a row, gets better with its quality, and does something for every skill it fits.
	int32 PerSkill[GloamCount<EGloamSpell>()] = {};
	for (int32 Index = 1; Index < GloamCount<EGloamLens>(); ++Index)
	{
		const EGloamLens Kind = static_cast<EGloamLens>(Index);
		const FGloamLensInfo& Row = GloamRules::Lens(Kind);
		const FString At = StaticEnum<EGloamLens>()->GetNameStringByValue(Index) + TEXT(": ");
		TestTrue(At + TEXT("row"), Row.Kind == Kind && !Row.Name.IsEmpty() && Row.First != 0.f && Row.Step != 0.f);
		for (int32 Quality = 1; Quality <= GloamConst::LensQualities; ++Quality)
		{
			TestFalse(At + TEXT("blurb"), GloamRules::LensBlurb(Make(Kind, Quality)).IsEmpty());
		}
		TestEqual(At + TEXT("quality 5"), GloamRules::LensAmount(Make(Kind, 5)), Row.First + 4.f * Row.Step, 0.0001f);
		TestEqual(At + TEXT("no quality 9"), GloamRules::LensAmount(Make(Kind, 9)), GloamRules::LensAmount(Make(Kind, 5)));

		int32 Fits = 0;
		for (int32 Skill = 1; Skill < GloamCount<EGloamSpell>(); ++Skill)
		{
			const EGloamSpell Spell = static_cast<EGloamSpell>(Skill);
			const bool bFits = GloamRules::LensFits(Kind, Spell);
			FGloamHeroSave Hero;
			Hero.SetLenses.Add(Spell).First = Make(Kind, 3);
			FGloamLensEffect Effect;
			const FGloamSpellNumbers Was = GloamRules::SpellNumbers(Spell, 1);
			const FGloamSpellNumbers Is = GloamRules::Tuned(Hero, Spell, 1, &Effect);
			const bool bNumbers = Was.Damage != Is.Damage || Was.Mana != Is.Mana || Was.Cooldown != Is.Cooldown || Was.Range != Is.Range
				|| Was.Radius != Is.Radius || Was.Seconds != Is.Seconds || Was.Count != Is.Count;
			const bool bEffect = Effect.Element != EGloamElement::Count || Effect.DamageScale != 1.f || Effect.AreaScale != 1.f || Effect.LengthScale != 1.f
				|| Effect.Extra != 0 || Effect.Leech != 0.f || Effect.EchoChance != 0.f || Effect.Gather != 0.f || Effect.Shatter != 0.f || Effect.Ward != 0.f;
			TestEqual(At + GloamRules::Spell(Spell).Name.ToString(), bNumbers || bEffect, bFits);
			TestTrue(At + TEXT("numbers stay sound"), Is.Damage >= 0.f && Is.Cooldown > 0.05f && Is.Count >= 0 && Is.Range >= 0.f && Is.Seconds >= 0.f);
			Fits += bFits ? 1 : 0;
			PerSkill[Skill] += bFits ? 1 : 0;
		}
		TestTrue(At + TEXT("fits at least a dozen skills"), Fits >= 12);
		TestFalse(At + TEXT("fits no empty skill"), GloamRules::LensFits(Kind, EGloamSpell::None) || GloamRules::LensFits(Kind, EGloamSpell::Count));
	}
	for (int32 Skill = 1; Skill < GloamCount<EGloamSpell>(); ++Skill)
	{
		TestTrue(GloamRules::Spell(static_cast<EGloamSpell>(Skill)).Name.ToString() + TEXT(" has a choice"), PerSkill[Skill] >= 3);
	}
	TestFalse(TEXT("no lens fits nothing"), GloamRules::LensFits(EGloamLens::None, EGloamSpell::LampDart));
	TestTrue(TEXT("no splitting of a ring"), !GloamRules::LensFits(EGloamLens::Split, EGloamSpell::TidalRing) && GloamRules::LensFits(EGloamLens::Split, EGloamSpell::LampDart));
	TestFalse(TEXT("what builds the gauge costs nothing to save on"), GloamRules::LensFits(EGloamLens::Thrifty, EGloamSpell::WickCut));

	// The arithmetic, and two lenses together.
	FGloamHeroSave Hero;
	FGloamLensRack& Rack = Hero.SetLenses.Add(EGloamSpell::GlassLance);
	Rack.First = Make(EGloamLens::Heavy, 2);
	Rack.Second = Make(EGloamLens::Ember, 5);
	FGloamLensEffect Effect;
	const FGloamSpellNumbers Plain = GloamRules::SpellNumbers(EGloamSpell::GlassLance, 8);
	FGloamSpellNumbers Set = GloamRules::Tuned(Hero, EGloamSpell::GlassLance, 7, &Effect);
	TestTrue(TEXT("the second place is shut below rank 8"), Effect.Element == EGloamElement::Count && Near(Effect.DamageScale, 1.23f, 0.0001f));
	Set = GloamRules::Tuned(Hero, EGloamSpell::GlassLance, 8, &Effect);
	TestTrue(TEXT("both at rank 8"), Effect.Element == EGloamElement::Ember && Near(Effect.DamageScale, 1.23f * 1.22f, 0.0001f));
	TestTrue(TEXT("damage and cost"), Near(Set.Damage, Plain.Damage * 1.23f * 1.22f, 0.0001f) && Near(Set.Mana, Plain.Mana * 1.25f, 0.0001f));
	FGloamSheet Sheet;
	Sheet.WeaponDamage = 10.f;
	Sheet.ElementScale[GloamIndex(EGloamElement::Force)] = 1.f;
	Sheet.ElementScale[GloamIndex(EGloamElement::Ember)] = 2.f;
	TestTrue(TEXT("damage by the new element"), Near(GloamRules::TunedDamage(Sheet, Hero, EGloamSpell::GlassLance, 8), Set.Damage * 20.f, 0.0001f));
	Rack.Second = Make(EGloamLens::Heavy, 5);
	GloamRules::Tuned(Hero, EGloamSpell::GlassLance, 8, &Effect);
	TestTrue(TEXT("two of a kind count once"), Near(Effect.DamageScale, 1.23f, 0.0001f));
	Rack.Second = Make(EGloamLens::Split);
	GloamRules::Tuned(Hero, EGloamSpell::GlassLance, 8, &Effect);
	TestEqual(TEXT("one that does not fit does nothing"), Effect.Extra, 0);
	for (int32 Skill = 1; Skill < GloamCount<EGloamSpell>(); ++Skill)
	{
		const EGloamSpell Spell = static_cast<EGloamSpell>(Skill);
		TestEqual(TEXT("no lens, no change"), GloamRules::Tuned(FGloamHeroSave(), Spell, 6).Damage, GloamRules::SpellNumbers(Spell, 6).Damage);
	}
	TestTrue(TEXT("places"), GloamRules::LensPlaces(0) == 0 && GloamRules::LensPlaces(1) == 1 && GloamRules::LensPlaces(7) == 1 && GloamRules::LensPlaces(8) == 2);

	// Finding, joining, grinding.
	FRandomStream Rng(88);
	int32 Wrong = 0;
	TSet<EGloamLens> Kinds;
	double Early = 0.0;
	double Late = 0.0;
	for (int32 Index = 0; Index < 4000; ++Index)
	{
		const FGloamLens Low = GloamRules::RollLens(Rng, 2, 0.f);
		const FGloamLens High = GloamRules::RollLens(Rng, 50, 0.f);
		Wrong += Low.Quality != 1 || !High.IsValid() || High.Kind >= EGloamLens::Count || High.Quality < 1 || High.Quality > GloamConst::LensQualities ? 1 : 0;
		Kinds.Add(High.Kind);
		Early += Low.Quality;
		Late += High.Quality;
	}
	TestEqual(TEXT("sound rolls"), Wrong, 0);
	TestEqual(TEXT("every kind turns up"), Kinds.Num(), GloamCount<EGloamLens>() - 1);
	TestTrue(TEXT("better glass further down"), Late > 1.2 * Early && Late < 2.0 * Early);
	for (int32 Quality = 1; Quality <= GloamConst::LensQualities; ++Quality)
	{
		TestTrue(TEXT("grinding costs more than salvage returns"), GloamRules::GrindPrice(Quality) > 2 * GloamRules::LensWorth(Quality));
		TestTrue(TEXT("joining is no way to make filings"), Quality == 1 || GloamRules::LensWorth(Quality) <= 2 * GloamRules::LensWorth(Quality - 1));
	}

	UGloamHero* Wizard = NewHero(30);
	const int32 Price = GloamRules::GrindPrice(1);
	TestFalse(TEXT("nothing to pay with"), Wizard->GrindLens(EGloamLens::Broad));
	Wizard->AddFilings(Price);
	TestTrue(TEXT("ground"), Wizard->GrindLens(EGloamLens::Broad) && Wizard->Data().Filings == 0 && Wizard->Data().Lenses.Num() == 1);
	TestFalse(TEXT("an unlearned skill has no place"), Wizard->SetLens(EGloamSpell::Lodestar, 0, 0));
	TestFalse(TEXT("nor has a skill of another class"), Wizard->SetLens(EGloamSpell::BellSlam, 0, 0));
	TestFalse(TEXT("the second place is shut"), Wizard->SetLens(EGloamSpell::GlassLance, 1, 0));
	TestFalse(TEXT("a dart has no size"), Wizard->SetLens(EGloamSpell::LampDart, 0, 0));
	TestTrue(TEXT("set"), Wizard->SetLens(EGloamSpell::GlassLance, 0, 0) && Wizard->Data().Lenses.Num() == 0 && Wizard->LensOn(EGloamSpell::GlassLance, 0) == Make(EGloamLens::Broad));
	Wizard->AddLens(Make(EGloamLens::Long, 2));
	TestTrue(TEXT("the old one comes back"), Wizard->SetLens(EGloamSpell::GlassLance, 0, 0) && Wizard->Data().Lenses.Num() == 1 && Wizard->Data().Lenses[0] == Make(EGloamLens::Broad));
	for (int32 Point = 0; Point < 7; ++Point) { Wizard->SpendSpellPoint(EGloamSpell::GlassLance); }
	Wizard->AddLens(Make(EGloamLens::Long, 3));
	TestFalse(TEXT("not two of a kind"), Wizard->SetLens(EGloamSpell::GlassLance, 1, 1));
	TestTrue(TEXT("the second place at rank 8"), Wizard->SetLens(EGloamSpell::GlassLance, 1, 0));
	TestTrue(TEXT("taken out"), Wizard->TakeLens(EGloamSpell::GlassLance, 0) && !Wizard->TakeLens(EGloamSpell::GlassLance, 0) && Wizard->Data().Lenses.Num() == 2);
	Wizard->AddLens(Make(EGloamLens::Long, 3));
	TestFalse(TEXT("only the same quality joins"), Wizard->JoinLenses(1));
	TestTrue(TEXT("joined"), Wizard->JoinLenses(2) && Wizard->Data().Lenses.Num() == 2 && Wizard->Data().Lenses[0] == Make(EGloamLens::Long, 4));
	Wizard->AddLens(Make(EGloamLens::Echo, 5));
	Wizard->AddLens(Make(EGloamLens::Echo, 5));
	TestFalse(TEXT("nothing above quality 5"), Wizard->JoinLenses(2));
	TestTrue(TEXT("salvage"), Wizard->SalvageLens(3) && Wizard->Data().Filings == GloamRules::LensWorth(5) && !Wizard->SalvageLens(3));

	// A refund closes the second place: its lens comes home.
	Wizard->AddFilings(100000);
	const int32 Loose = Wizard->Data().Lenses.Num();
	TestTrue(TEXT("refund"), Wizard->RefundAll());
	TestTrue(TEXT("no lens is lost"), !Wizard->LensOn(EGloamSpell::GlassLance, 1).IsValid() && Wizard->Data().Lenses.Num() == Loose + 1);
	while (Wizard->AddLens(Make(EGloamLens::Guard))) {}
	TestEqual(TEXT("a full tray"), Wizard->Data().Lenses.Num(), GloamConst::LensTray);

	// A tampered file.
	FGloamHeroSave Bad = NewHero(30)->Data();
	Bad.Lenses = { Make(EGloamLens::Broad, 99), Make(EGloamLens::None), Make(EGloamLens::Count) };
	Bad.SetLenses.Add(EGloamSpell::LampDart).First = Make(EGloamLens::Gather, 2);
	Bad.SetLenses.Add(EGloamSpell::BellSlam).First = Make(EGloamLens::Broad, 2);
	Bad.SetLenses.Add(EGloamSpell::GlassLance).First = Make(EGloamLens::Heavy, -4);
	Wizard->LoadFrom(Bad);
	TestTrue(TEXT("repaired"), Wizard->Data().Lenses.Num() == 3 && Wizard->Data().Lenses[0].Quality == 5 && Wizard->Data().SetLenses.Num() == 1
		&& Wizard->LensOn(EGloamSpell::GlassLance, 0) == Make(EGloamLens::Heavy));
	return true;
}

// ---------------------------------------------------------------- Sets

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSetsTest, "Gloamdelve.Rules.Sets", GloamRulesTestsLocal::Flags)
bool FGloamSetsTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	const auto Piece = [](const FGloamSetInfo& Set, int32 Index, int32 Level)
	{
		FGloamItem Item = GloamRulesInner::PlainItem(Set.Pieces[Index], Level);
		Item.Rarity = EGloamRarity::Matched;
		Item.Set = Set.Id;
		return Item;
	};
	TestEqual(TEXT("one set for each power"), GloamRules::Sets().Num() - GloamArmoury::SetRows().Num(), GloamCount<EGloamSetPower>() - 1);
	TSet<EGloamSetPower> Powers;
	TSet<FString> Names;
	uint32 SlotsOf[GloamCount<EGloamHeroClass>()] = {};
	for (const FGloamSetInfo& Set : GloamRules::Sets())
	{
		if (Set.Power == EGloamSetPower::None) { continue; }
		const FString At = Set.Id.ToString() + TEXT(": ");
		TestTrue(At + TEXT("a unique power"), !Powers.Contains(Set.Power));
		Powers.Add(Set.Power);
		TestTrue(At + TEXT("text"), !Set.Name.IsEmpty() && !Set.Blurb.IsEmpty() && GloamRules::SetPowerName(Set.Power).EqualTo(Set.Name));
		TestTrue(At + TEXT("found"), GloamRules::FindSet(Set.Id) == &Set && Set.Two.Num() >= 1 && Set.ClassMask != 0);
		if (!TestEqual(At + TEXT("four pieces"), Set.Pieces.Num(), 4)) { return false; }

		uint32 Slots = 0;
		bool bKnown = true;
		for (int32 Index = 0; Index < 4; ++Index)
		{
			const FGloamItemBase* Base = GloamRules::FindBase(Set.Pieces[Index]);
			const FText& Name = GloamRulesInner::PieceName(Set.Id, Set.Pieces[Index]);
			TestTrue(At + TEXT("piece has a name of its own"), !Name.IsEmpty() && !Names.Contains(Name.ToString()));
			Names.Add(Name.ToString());
			bKnown &= Base != nullptr;
			if (!Base) { continue; }
			Slots |= GloamRulesInner::SlotBit(Base->Slot);
			for (int32 Who = 0; Who < GloamCount<EGloamHeroClass>(); ++Who)
			{
				const uint64 Bit = 1ull << Who;
				TestTrue(At + TEXT("whoever the set is for can wear it"), (Set.ClassMask & Bit) == 0 || (Base->ClassMask & Bit) != 0);
				SlotsOf[Who] |= (Set.ClassMask & Base->ClassMask & Bit) != 0 ? GloamRulesInner::SlotBit(Base->Slot) : 0u;
			}
		}
		if (!TestTrue(At + TEXT("pieces are bases, one to a slot"), bKnown && FMath::CountBits(Slots) == 4)) { continue; }

		// One piece after the other.
		FGloamHeroSave Hero;
		for (int32 Who = 0; Who < GloamCount<EGloamHeroClass>(); ++Who)
		{
			if ((Set.ClassMask & (1ull << Who)) != 0) { Hero.HeroClass = static_cast<EGloamHeroClass>(Who); }
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			FGloamItem Single = Piece(Set, Index, 20);
			Hero.Worn.Add(GloamRules::FindBase(Single.Base)->Slot, Single);
			FGloamHeroSave Without = Hero;
			for (TPair<EGloamSlot, FGloamItem>& Pair : Without.Worn) { Pair.Value.Set = NAME_None; }
			const FGloamSheet Sheet = GloamRules::BuildSheet(Hero, {});
			const FGloamSheet Bare = GloamRules::BuildSheet(Without, {});
			TestEqual(At + TEXT("pieces worn"), GloamRules::PiecesWorn(Hero, Set.Id), Index + 1);
			TestEqual(At + TEXT("the power needs all four"), Sheet.Has(Set.Power), Index == 3);
			for (const FGloamAffix& Line : Set.Two)
			{
				const bool bGrows = Line.Stat == EGloamStat::Health || Line.Stat == EGloamStat::Armour;
				const float Due = Index == 0 ? 0.f : Line.Value * (bGrows ? GloamRules::ItemDefence(20) : 1.f);
				TestEqual(At + TEXT("what two pieces give"), Sheet.Totals[GloamIndex(Line.Stat)] - Bare.Totals[GloamIndex(Line.Stat)], Due, 0.001f);
			}
		}
		if (Set.ClassMask != ~0ull)
		{
			Hero.HeroClass = static_cast<EGloamHeroClass>((GloamIndex(Hero.HeroClass) + 1) % GloamCount<EGloamHeroClass>());
			TestTrue(At + TEXT("nothing for another class"), GloamRules::PiecesWorn(Hero, Set.Id) == 0 && GloamRules::BuildSheet(Hero, {}).SetPowers.IsEmpty());
		}
	}
	TestTrue(TEXT("every set power has its set"), Powers.Num() == GloamCount<EGloamSetPower>() - 1);
	uint32 AllSlots = 0;
	for (int32 Index = 1; Index < GloamCount<EGloamSlot>(); ++Index) { AllSlots |= GloamRulesInner::SlotBit(static_cast<EGloamSlot>(Index)); }
	for (const uint32 Slots : SlotsOf) { TestTrue(TEXT("every class has a piece for every slot"), Slots == AllSlots); }
	TestTrue(TEXT("no such set"), GloamRules::FindSet(NAME_None) == nullptr && GloamRules::FindSet(TEXT("NoSuchSet")) == nullptr);

	// The same ring twice is one piece, and an old piece does not pull the others down.
	const FGloamSetInfo& Luck = *GloamRules::FindSet(TEXT("SalvorsLuck"));
	const int32 Ring = Luck.Pieces.Find(TEXT("CogRing"));
	if (TestTrue(TEXT("the luck set has a ring"), Ring != INDEX_NONE))
	{
		FGloamHeroSave Hero;
		Hero.Worn.Add(EGloamSlot::RingLeft, Piece(Luck, Ring, 30));
		Hero.Worn.Add(EGloamSlot::RingRight, Piece(Luck, Ring, 30));
		TestEqual(TEXT("two rings, one piece"), GloamRules::PiecesWorn(Hero, Luck.Id), 1);
	}

	// Rolled pieces: only from floor 10 on, always for the class, and every set turns up.
	FRandomStream Rng(17);
	TestTrue(TEXT("too early"), GloamRules::RollItem(Rng, 9, EGloamRarity::Matched).Rarity == EGloamRarity::Gilded);
	TSet<FName> Found;
	for (int32 Index = 0; Index < GloamRules::Sets().Num()*24; ++Index)
	{
		const FGloamItem Item = GloamRules::RollItem(Rng, 10, EGloamRarity::Matched);
		Found.Add(Item.Set);
		TestTrue(TEXT("named after its set"), Item.Name == GloamRulesInner::PieceName(Item.Set, Item.Base).ToString());
	}
	TestEqual(TEXT("all sets drop"), Found.Num(), GloamRules::Sets().Num());

	// Repair: a piece of an unknown set becomes a Gilded item, and stays the hero's.
	FGloamItem Odd = Piece(Luck, 0, 12);
	Odd.Set = TEXT("NoSuchSet");
	TestTrue(TEXT("kept"), GloamRulesInner::RepairItem(Odd) && Odd.Rarity == EGloamRarity::Gilded && Odd.Set.IsNone());
	UGloamHero* Hero = NewHero(5);
	Hero->AddItem(Piece(Luck, 0, 12));
	TestEqual(TEXT("never swept up"), Hero->SalvageBelow(EGloamRarity::Count), 0);
	return true;
}

// ---------------------------------------------------------------- Tides, omens, contracts

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTidesTest, "Gloamdelve.Rules.Tides", GloamRulesTestsLocal::Flags)
bool FGloamTidesTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	TestTrue(TEXT("tide 0 changes nothing"), GloamRules::TideHealth(0) == 1.f && GloamRules::TideDamage(0) == 1.f && GloamRules::TideXp(0) == 1.f && GloamRules::TideLuck(0) == 0.f);
	for (int32 Tide = 1; Tide <= GloamConst::MaxTide; ++Tide)
	{
		TestTrue(TEXT("each tide adds its share"), Near(GloamRules::TideHealth(Tide) / GloamRules::TideHealth(Tide - 1), 1.22f, 0.001f)
			&& Near(GloamRules::TideDamage(Tide) / GloamRules::TideDamage(Tide - 1), 1.12f, 0.001f)
			&& Near(GloamRules::TideXp(Tide) / GloamRules::TideXp(Tide - 1), 1.15f, 0.001f)
			&& FMath::IsNearlyEqual(GloamRules::TideLuck(Tide) - GloamRules::TideLuck(Tide - 1), 0.08f, 0.0001f));
	}
	TestEqual(TEXT("nothing above tide 10"), GloamRules::TideHealth(99), GloamRules::TideHealth(10));
	// Two tides up are about what four or five floors down are, so a hero who has outgrown a floor finds a fight on it.
	TestTrue(TEXT("tide 10 is a match for floors further down"), GloamRules::TideHealth(10) > 7.f && GloamRules::TideHealth(10) < 7.6f
		&& GloamRules::TideDamage(10) < GloamRules::TideHealth(10) && GloamRules::TideXp(10) > 4.f);

	int32 Wrong = 0;
	TSet<EGloamOmen> Seen;
	for (int32 Floor = 1; Floor <= 60; ++Floor)
	{
		for (int32 Tide = 0; Tide <= GloamConst::MaxTide; ++Tide)
		{
			const TArray<EGloamOmen> Omens = GloamRules::OmensFor(Floor, Tide, 1234 + Floor);
			const int32 Due = Floor % GloamConst::BossEvery == 0 || Tide < 2 ? 0 : Tide < 6 ? 1 : 2;
			Wrong += Omens.Num() != Due || Omens != GloamRules::OmensFor(Floor, Tide, 1234 + Floor) ? 1 : 0;
			Wrong += Omens.Num() == 2 && Omens[0] == Omens[1] ? 1 : 0;
			Wrong += Omens.Contains(EGloamOmen::None) || Omens.Contains(EGloamOmen::Count) ? 1 : 0;
			for (const EGloamOmen Omen : Omens) { Seen.Add(Omen); }
		}
	}
	TestEqual(TEXT("omen rules"), Wrong, 0);
	TestEqual(TEXT("every omen turns up"), Seen.Num(), GloamCount<EGloamOmen>() - 1);
	for (int32 Index = 1; Index < GloamCount<EGloamOmen>(); ++Index)
	{
		const EGloamOmen Omen = static_cast<EGloamOmen>(Index);
		TestFalse(TEXT("omen text"), GloamRules::OmenName(Omen).IsEmpty() || GloamRules::OmenBlurb(Omen).IsEmpty());
	}

	UGloamHero* Hero = NewHero(12);
	TestFalse(TEXT("no tide is open at first"), Hero->SetTide(1) || Hero->SetTide(-1));
	Hero->BossBeatenAt(0, EGloamFoeKind::MotherNacre);
	TestTrue(TEXT("a boss opens the first"), Hero->Data().OpenTide == 1 && Hero->Data().LastBoss == EGloamFoeKind::MotherNacre && Hero->SetTide(1) && !Hero->SetTide(2));
	Hero->BossBeatenAt(0, EGloamFoeKind::OldMeridian);
	TestEqual(TEXT("a lower tide opens nothing"), Hero->Data().OpenTide, 1);
	for (int32 Index = 0; Index < 15; ++Index) { Hero->BossBeatenAt(Hero->Data().OpenTide, EGloamFoeKind::OldMeridian); }
	TestTrue(TEXT("ten is the last"), Hero->Data().OpenTide == GloamConst::MaxTide && Hero->SetTide(10) && Hero->Tide() == 10);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamContractsTest, "Gloamdelve.Rules.Contracts", GloamRulesTestsLocal::Flags)
bool FGloamContractsTest::RunTest(const FString& Parameters)
{
	using namespace GloamRulesTestsLocal;

	// Any roll can be read and done, and is of a kind the hero does not have.
	FRandomStream Rng(404);
	int32 Wrong = 0;
	TSet<EGloamContract> Kinds;
	for (int32 Index = 0; Index < 1000; ++Index)
	{
		FGloamHeroSave Who = NewHero(1 + Index % 40, static_cast<EGloamHeroClass>(Index % GloamCount<EGloamHeroClass>()))->Data();
		Who.OpenTide = Index % 4;
		Who.DeepestFloor = 1 + Index % 60;
		if (Index % 2 == 0) { Who.Contracts.Reset(); }      // new heroes of the tests all hold the same three
		const FGloamContractState Made = GloamRules::RollContract(Rng, Who);
		const bool bHeld = Who.Contracts.ContainsByPredicate([&Made](const FGloamContractState& Each) { return Each.Kind == Made.Kind; });
		const bool bOmen = Made.Kind == EGloamContract::BeatOmen && (Who.OpenTide < 2 || GloamRules::OmenName(Made.Omen).IsEmpty());
		const bool bSkill = Made.Kind == EGloamContract::ElitesWithSkill && !Who.SpellRanks.Contains(Made.Skill);
		const bool bFloor = Made.Kind == EGloamContract::ReachFloorInTide && Made.Need <= Who.DeepestFloor;
		Wrong += Made.Kind == EGloamContract::None || bHeld || bOmen || bSkill || bFloor || Made.IsDone() || Made.Need < 1 || Made.Filings <= 0
			|| !Made.Lens.IsValid() || GloamRules::ContractLine(Made).IsEmpty() ? 1 : 0;
		Kinds.Add(Made.Kind);
	}
	TestEqual(TEXT("sound contracts"), Wrong, 0);
	TestEqual(TEXT("every kind turns up"), Kinds.Num(), GloamCount<EGloamContract>() - 1);

	FGloamHeroSave Data = NewHero(20, EGloamHeroClass::Bellwarden)->Data();
	Data.OpenTide = 3;
	Data.Tide = 2;
	Data.DeepestFloor = 12;
	Data.Contracts.SetNum(3);
	Data.Contracts[0] = FGloamContractState();
	Data.Contracts[0].Kind = EGloamContract::ElitesWithSkill;
	Data.Contracts[0].Skill = EGloamSpell::MaulSwing;
	Data.Contracts[0].Need = 5;
	Data.Contracts[0].Filings = 100;
	Data.Contracts[0].Lens.Kind = EGloamLens::Echo;
	Data.Contracts[0].bItem = true;
	Data.Contracts[1] = FGloamContractState();
	Data.Contracts[1].Kind = EGloamContract::ReachFloorInTide;
	Data.Contracts[1].Tide = 3;
	Data.Contracts[1].Need = 15;
	Data.Contracts[2] = FGloamContractState();
	Data.Contracts[2].Kind = EGloamContract::StreakOf;
	Data.Contracts[2].Need = 20;
	UGloamHero* Hero = NewHero();
	Hero->LoadFrom(Data);
	int32 Told = 0;
	Hero->OnContractDone.AddLambda([&Told](const FGloamContractState&) { ++Told; });

	TestEqual(TEXT("line"), GloamRules::ContractLine(Hero->Data().Contracts[0]).ToString(), FString(TEXT("Fell 5 elites with Maul Swing: 0")));
	TestEqual(TEXT("floor line"), GloamRules::ContractLine(Hero->Data().Contracts[1]).ToString(), FString(TEXT("Reach floor 15 in tide 3 or higher")));
	Hero->CountContract(EGloamContract::ElitesWithSkill, 9, EGloamSpell::BellSlam);
	Hero->CountContract(EGloamContract::ElitesWithSkill, 2, EGloamSpell::MaulSwing);
	TestEqual(TEXT("only its own skill counts"), Hero->Data().Contracts[0].Have, 2);
	TestFalse(TEXT("no pay before it is done"), Hero->TakeContractReward(0));
	Hero->CountContract(EGloamContract::ReachFloorInTide, 16);
	TestFalse(TEXT("the tide is too low"), Hero->Data().Contracts[1].IsDone());
	Hero->SetTide(3);
	Hero->CountContract(EGloamContract::ReachFloorInTide, 14);
	TestFalse(TEXT("not there yet"), Hero->Data().Contracts[1].IsDone());
	Hero->CountContract(EGloamContract::ReachFloorInTide, 15);
	TestTrue(TEXT("there"), Hero->Data().Contracts[1].IsDone() && Told == 1);
	Hero->CountContract(EGloamContract::StreakOf, 12);
	Hero->CountContract(EGloamContract::StreakOf, 11);
	TestEqual(TEXT("the best streak counts, not the sum"), Hero->Data().Contracts[2].Have, 12);
	Hero->CountContract(EGloamContract::ElitesWithSkill, 50, EGloamSpell::MaulSwing);
	TestTrue(TEXT("done once"), Hero->Data().Contracts[0].IsDone() && Told == 2);
	Hero->CountContract(EGloamContract::ElitesWithSkill, 1, EGloamSpell::MaulSwing);
	TestEqual(TEXT("and told once"), Told, 2);

	// The reward: all of it or nothing.
	FRandomStream Junk(3);
	while (Hero->FreeCells() > 0) { Hero->AddItem(GloamRules::RollItem(Junk, 3, EGloamRarity::Plain)); }
	const int32 Purse = Hero->Data().Filings;
	TestFalse(TEXT("no room for the item"), Hero->TakeContractReward(0));
	TestTrue(TEXT("nothing was paid"), Hero->Data().Filings == Purse && Hero->Data().Lenses.Num() == 0);
	Hero->TakeFromPack(4);
	TestTrue(TEXT("paid"), Hero->TakeContractReward(0) && Hero->Data().Filings == Purse + 100 && Hero->Data().Lenses.Num() == 1 && Hero->FreeCells() == 0);
	TestTrue(TEXT("an item worth having"), Hero->Data().Pack[4].Rarity >= EGloamRarity::Gilded && Fault(Hero->Data().Pack[4]).IsEmpty());
	TestTrue(TEXT("another one in its place"), Hero->Data().ContractsDone == 1 && !Hero->Data().Contracts[0].IsDone() && Hero->Data().Contracts[0].Kind != EGloamContract::ElitesWithSkill);

	const EGloamContract Was = Hero->Data().Contracts[2].Kind;
	FGloamHeroSave Poor = Hero->Data();
	Poor.Filings = 0;
	Hero->LoadFrom(Poor);
	TestFalse(TEXT("dropping one costs"), Hero->DropContract(2));
	Hero->AddFilings(GloamRules::DropContractPrice(Hero->Data()));
	TestTrue(TEXT("dropped"), Hero->DropContract(2) && Hero->Data().Filings == 0 && Hero->Data().Contracts[2].Kind != Was && Hero->Data().Contracts[2].Have == 0);
	TestFalse(TEXT("one that is done is not dropped"), Hero->DropContract(1));

	// Broken ones are replaced, sound ones stay.
	FGloamHeroSave Bad = Hero->Data();
	Bad.Contracts[0].Kind = EGloamContract::Count;
	Bad.Contracts[2] = Bad.Contracts[1];
	Hero->LoadFrom(Bad);
	TSet<EGloamContract> Now;
	for (const FGloamContractState& Each : Hero->Data().Contracts) { Now.Add(Each.Kind); }
	TestTrue(TEXT("three different kinds again"), Now.Num() == 3 && !Now.Contains(EGloamContract::None) && !Now.Contains(EGloamContract::Count)
		&& Hero->Data().Contracts[1].Kind == EGloamContract::ReachFloorInTide);
	return true;
}

// ---------------------------------------------------------------- Stash

namespace GloamStashTestLocal
{
	const TCHAR* const TestSlot = TEXT("GloamTestStash");        // never the player's own file

	void Clean()
	{
		TArray<FString> Slots;
		ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem();
		if (System) { System->GetSaveGameNames(Slots, 0); }
		for (const FString& Slot : Slots)
		{
			if (Slot.StartsWith(TestSlot)) { UGameplayStatics::DeleteGameInSlot(Slot, 0); }
		}
	}

	UGloamStash* Open(UGloamGameInstance* Game)
	{
		UGloamStash* Stash = NewObject<UGloamStash>(Game);
		Stash->UseSlot(TestSlot);
		Stash->Load();
		return Stash;
	}

	int32 CountOf(const TArray<FGloamItem>& Items, const FGuid& Id)
	{
		int32 Found = 0;
		for (const FGloamItem& Item : Items) { Found += Item.IsValid() && Item.Id == Id ? 1 : 0; }
		return Found;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamStashTest, "Gloamdelve.Rules.Stash", GloamRulesTestsLocal::Flags)
bool FGloamStashTest::RunTest(const FString& Parameters)
{
	using namespace GloamStashTestLocal;

	AddExpectedMessage(TEXT("could not be read"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);
	Clean();
	FRandomStream Rng(606);

	// The power goes out after the first write, after the second, and not at all; on the way in and on the way out.
	for (int32 Case = 0; Case < 6; ++Case)
	{
		const bool bOut = Case >= 3;
		const int32 Stop = Case % 3;
		const FString At = FString::Printf(TEXT("%s, stop after write %d: "), bOut ? TEXT("out") : TEXT("in"), Stop);
		UGloamGameInstance* Game = NewObject<UGloamGameInstance>(GEngine);
		if (!TestTrue(At + TEXT("hero"), Game->CreateHero(TEXT("Stash Test")))) { return false; }
		const FGuid Who = Game->GetHero()->Data().Id;
		UGloamStash* Stash = Open(Game);
		const FGloamItem Item = GloamRules::RollItem(Rng, 20, EGloamRarity::Storied);
		Game->GetHero()->AddItem(Item);
		Game->SaveHero(true);
		if (bOut) { TestTrue(At + TEXT("first in"), Stash->PutIn(Game->GetHero(), 0)); }
		Stash->StopAfterWrite = Stop;
		const int32 Cell = Stash->Items().IndexOfByPredicate([&Item](const FGloamItem& Each) { return Each.Id == Item.Id; });
		const bool bMoved = bOut ? Stash->TakeOut(Game->GetHero(), Cell) : Stash->PutIn(Game->GetHero(), 0);
		TestEqual(At + TEXT("moved"), bMoved, Stop == 0);
		Game->ListHeroes();                      // waits for what was already on its way

		// The next start of the game, twice: settling a move must not depend on how often it is done.
		const bool bInStash = bOut ? Stop == 1 : Stop != 1;
		TArray<UGloamGameInstance*> Later;
		for (int32 Start = 0; Start < 2; ++Start)
		{
			UGloamGameInstance* Next = NewObject<UGloamGameInstance>(GEngine);
			Later.Add(Next);
			UGloamStash* Read = Open(Next);
			if (!TestTrue(At + TEXT("hero loads"), Next->SelectHero(Who))) { break; }
			const int32 There = CountOf(Read->Items(), Item.Id);
			const int32 Here = CountOf(Next->GetHero()->Data().Pack, Item.Id);
			TestTrue(At + FString::Printf(TEXT("%d in the stash, %d with the hero"), There, Here), There == (bInStash ? 1 : 0) && Here == (bInStash ? 0 : 1));
			Next->ListHeroes();
		}
		Game->DeleteHero(Who);
		for (UGloamGameInstance* Each : Later) { Each->DeleteHero(Who); }
		Clean();
	}

	// Everyday use.
	UGloamGameInstance* Game = NewObject<UGloamGameInstance>(GEngine);
	if (!TestTrue(TEXT("hero"), Game->CreateHero(TEXT("Stash Test")))) { return false; }
	const FGuid Who = Game->GetHero()->Data().Id;
	UGloamStash* Stash = Open(Game);
	TestTrue(TEXT("empty at first"), Stash->Items().Num() == GloamConst::StashSize && Stash->FreeCells() == GloamConst::StashSize && Stash->IsUsable() && !Stash->WasUnreadable());
	for (int32 Index = 0; Index < 6; ++Index)
	{
		Game->GetHero()->AddItem(GloamRules::RollItem(Rng, 15, static_cast<EGloamRarity>(Index % GloamCount<EGloamRarity>())));
	}
	Game->GetHero()->ToggleLock(5);
	TestFalse(TEXT("a locked item stays"), Stash->PutIn(Game->GetHero(), 5));
	TestFalse(TEXT("an empty cell"), Stash->PutIn(Game->GetHero(), 20) || Stash->PutIn(Game->GetHero(), -1) || Stash->TakeOut(Game->GetHero(), 7));
	TestFalse(TEXT("nobody"), Stash->PutIn(nullptr, 0) || Stash->PutIn(GloamRulesTestsLocal::NewHero(), 0));
	for (int32 Index = 0; Index < 5; ++Index) { TestTrue(TEXT("put in"), Stash->PutIn(Game->GetHero(), Index)); }
	TestTrue(TEXT("move"), Stash->Move(0, 119) && !Stash->Move(0, 5) && Stash->Items()[119].IsValid());
	Stash->Sort();
	TestTrue(TEXT("sorted"), Stash->Items()[0].Rarity == EGloamRarity::Matched && Stash->Items()[4].IsValid() && !Stash->Items()[5].IsValid());
	const TArray<FGloamItem> Before = Stash->Items();
	Game->ListHeroes();
	const auto SameAs = [&Before](const UGloamStash& Other)
	{
		bool bSame = Other.Items().Num() == Before.Num();
		for (int32 Index = 0; Index < Before.Num() && bSame; ++Index)
		{
			bSame = FGloamItem::StaticStruct()->CompareScriptStruct(&Before[Index], &Other.Items()[Index], PPF_None);
		}
		return bSame;
	};
	Stash->Load();
	TestTrue(TEXT("round trip"), SameAs(*Stash));

	// A damaged main file: the backup steps in, and the damaged one is kept under another name.
	TestTrue(TEXT("a second save, so the backup has everything"), Stash->Save(true));
	TArray<uint8> Junk;
	Junk.Init(0x33, 500);
	UGameplayStatics::SaveDataToSlot(Junk, TestSlot, 0);
	Stash->Load();
	TestTrue(TEXT("from the backup"), SameAs(*Stash) && Stash->WasUnreadable() && Stash->IsUsable());

	// Both damaged: an empty stash that works, and the old bytes are still there.
	UGameplayStatics::SaveDataToSlot(Junk, TestSlot, 0);
	UGameplayStatics::SaveDataToSlot(Junk, FString(TestSlot) + TEXT("_bak"), 0);
	Stash->Load();
	TestTrue(TEXT("empty but usable"), Stash->FreeCells() == GloamConst::StashSize && Stash->WasUnreadable() && Stash->IsUsable());
	TArray<uint8> Still;
	TestTrue(TEXT("loading writes nothing"), UGameplayStatics::LoadDataFromSlot(Still, TestSlot, 0) && Still == Junk);
	Game->GetHero()->ToggleLock(5);
	TestTrue(TEXT("put in"), Stash->PutIn(Game->GetHero(), 5));
	Game->ListHeroes();
	TArray<FString> Slots;
	if (ISaveGameSystem* System = IPlatformFeaturesModule::Get().GetSaveGameSystem()) { System->GetSaveGameNames(Slots, 0); }
	int32 Kept = 0;
	for (const FString& Slot : Slots)
	{
		TArray<uint8> Bytes;
		if (Slot.StartsWith(TestSlot) && Slot.Contains(TEXT("_kept_")) && UGameplayStatics::LoadDataFromSlot(Bytes, Slot, 0)) { Kept += Bytes == Junk ? 1 : 0; }
	}
	TestTrue(TEXT("the damaged files were kept"), Kept >= 2);
	Stash->Load();
	TestTrue(TEXT("and the new file is good"), Stash->FreeCells() == GloamConst::StashSize - 1 && !Stash->WasUnreadable());

	// A hero that is never saved may play with the stash, but nothing of it reaches the disk.
	const FGuid Left = Stash->Items()[0].Id;
	TestTrue(TEXT("temporary hero"), Game->CreateHero(TEXT("Passing"), true));
	TestTrue(TEXT("may take"), Stash->TakeOut(Game->GetHero(), 0) && Stash->FreeCells() == GloamConst::StashSize);
	Game->ReleaseHero();
	Stash->EndPlayAlong();
	TestTrue(TEXT("and it is still there"), Stash->Holds(Left));

	Game->DeleteHero(Who);
	Clean();
	return true;
}

// ---------------------------------------------------------------- Balance of the classes

namespace GloamBalanceLocal
{
	constexpr float Crowd = 5.f;               // foes in a typical fight, spread over a circle of 300. A boss is a crowd of 1
	constexpr float Fight = 40.f;              // seconds that are looked at

	// How many of the crowd a circle or a line reaches. 35 is the radius of a foe.
	float InDisc(float Foes, float Radius, float Crowding = 1.f)
	{
		return FMath::Clamp(Foes * FMath::Square((Radius + 35.f) / 300.f) * Crowding, 1.f, Foes);
	}

	float InLine(float Foes, float Length, float HalfWidth)
	{
		return FMath::Clamp(Foes * FMath::Min(Length, 650.f) * 2.f * (HalfWidth + 35.f) / (UE_PI * 300.f * 300.f), 1.f, Foes);
	}

	struct FUse
	{
		float Hits = 0.f;                      // one use lands this many times its listed damage, over all foes
		float Busy = 0.2f;                     // seconds in which the basic attack rests
	};

	FUse UseOf(EGloamSpell Spell, int32 Rank, float Foes)
	{
		const FGloamSpellNumbers N = GloamRules::SpellNumbers(Spell, Rank);
		const bool bFive = Rank >= 5;
		const bool bTen = Rank >= 10;
		const bool bCrowd = Foes > 1.5f;
		if (GloamReach::Is(Spell))
		{
			// Expected contacts in the same 300 cm arena as the manual sheets.
			// Ground skills assume targets leave the hazard partway through.
			using F=GloamReach::EForm;
			const F Form=GloamReach::Technique(Spell).Form;
			const float Disc=InDisc(Foes,N.Radius,.71f);
			const float Pass=InLine(Foes,N.Range,N.Radius);
			const float Contact=FMath::Clamp(1.f+(Foes-1.f)*.42f,1.f,Foes);
			const float Hits=static_cast<float>(N.Count);
			switch (Form)
			{
			case F::Ray: return { Pass,0.f };
			case F::Needle: return { bCrowd?1.52f:1.f,0.f };
			case F::Spark: case F::Arrow: return { 1.f,0.f };
			case F::Sweep: return { (InDisc(Foes,N.Range,.46f)*3.f+InDisc(Foes,240.f,.6f)*.45f)/3.f,0.f };
			case F::Twin: return { InDisc(Foes,N.Range,.44f)*1.33f,0.f };
			case F::Shell: case F::Mantle: case F::Veil: case F::Parry: return {};
			case F::Fan: return { Hits*(bCrowd?.68f:.28f),.22f };
			case F::Bolts: case F::Volley: case F::Hunt: case F::Nest: return { Hits*.87f,.23f };
			case F::Ricochet: return { bCrowd?Hits*.88f:1.f,.22f };
			case F::Chain: return { FMath::Min(Hits,Foes)*1.08f,.24f };
			case F::SweepRay: return { Hits*(bCrowd?.69f:.33f),.31f };
			case F::Scissor: case F::Cross: case F::Jaw: return { Contact*1.56f,.23f };
			case F::Line: case F::Piercer: case F::Hook: case F::Lunge: case F::Dash: return { Pass,.21f };
			case F::Fork: return { bCrowd?2.75f:1.3f,.21f };
			case F::Cone: return { Contact,.24f };
			case F::Flood: case F::Wake: case F::Avalanche: return { Contact*Hits*.455f,.28f };
			case F::Field: case F::Vortex: case F::Cyclone: case F::Maelstrom: return { Disc*N.Seconds*.81f,.28f };
			case F::Turret: return { N.Seconds*1.25f,.32f };
			case F::Star: case F::Barrage: case F::Quake: case F::Rain: case F::Meridian: return { Contact*Hits*.55f,.33f };
			case F::Execution: return { Hits+2.f,.29f };
			case F::Tether: case F::Stake: case F::Lattice: return { Contact*Hits*.8f,.28f };
			case F::Blossom: case F::Garden: case F::Haven: return { Disc*Hits*.63f,.28f };
			case F::Cascade: return { Disc*Hits*.79f,.25f };
			case F::Orbit: case F::Orrery: case F::Hurricane: return { Contact*Hits*.7f,.28f };
			default: return { Disc,.22f };
			}
		}
		switch (Spell)
		{
		case EGloamSpell::LampDart:       return { 1.f + (bCrowd && bFive ? 0.4f : 0.f) + (bCrowd && bTen ? 0.4f : 0.f), 0.f };
		case EGloamSpell::GlassLance:     return { InLine(Foes, N.Range, N.Radius), 0.18f };
		case EGloamSpell::TidalRing:      return { InDisc(Foes, N.Radius) * (bTen ? 1.5f : 1.f), 0.18f };
		case EGloamSpell::VoltTether:     return { bCrowd ? 4.26f : 1.f, 0.17f };        // five jumps, 8% less each
		case EGloamSpell::StillPool:      return { InDisc(Foes, N.Radius) * N.Seconds * 2.f * 0.45f, 0.18f };          // they walk out of it
		case EGloamSpell::Lodestar:       return { InDisc(Foes, N.Radius) * 0.85f * (bFive ? 1.25f : 1.f), 0.2f };
		case EGloamSpell::LittleOrrery:   return { bCrowd ? 14.4f : 12.f, 0.18f };       // 20 turns, one or two foes, 60% of the time

		case EGloamSpell::MaulSwing:      return { (2.f * InDisc(Foes, N.Range, 0.5f) + 1.6f * InDisc(Foes, N.Radius, 1.5f)) / 3.f * (bTen ? 1.35f : 1.f), 0.f };
		case EGloamSpell::AnchorToss:     return { InLine(Foes, N.Range, N.Radius), 0.45f };
		case EGloamSpell::BellSlam:       return { InDisc(Foes, N.Radius) * (bTen ? 1.5f : 1.f), 0.5f };
		case EGloamSpell::BreakerCharge:  return { InLine(Foes, N.Range, N.Radius), 0.45f };
		case EGloamSpell::BrassGuard:     return { bCrowd ? 3.f : 1.f, 0.2f };
		case EGloamSpell::Riptide:        return { 12.f * InDisc(Foes, N.Radius, 1.2f) * 0.8f, 3.f };                 // three seconds at a time
		case EGloamSpell::DeepToll:       return { Foes, 0.5f };
		case EGloamSpell::FaultLine:      return { InLine(Foes, N.Range, N.Radius), 0.5f };

		case EGloamSpell::BarbShot:       return { 1.f + (bCrowd && bFive ? 0.4f : 0.f), 0.f };
		case EGloamSpell::FanVolley:      return { bCrowd ? 0.6f * N.Count : 1.5f, 0.2f };
		case EGloamSpell::ReelSnare:      return { InDisc(Foes, N.Radius), 0.2f };
		case EGloamSpell::HoundCall:      return { 3.6f, 0.2f };                         // the leap, and what the haste adds
		case EGloamSpell::PinningHarpoon: return { bFive ? InLine(Foes, N.Range, N.Radius) : 1.f, 0.2f };
		case EGloamSpell::GullFlock:      return { 7.1f * N.Count, 0.2f };               // a peck every 0.9 s, 64% of them land
		case EGloamSpell::BarbRain:       return { 13.3f * InDisc(Foes, N.Radius) * 0.6f, 0.2f };

		case EGloamSpell::WickCut:        return { GloamRulesInner::BasicBlow(Spell) * InDisc(Foes, N.Range, 0.5f) * (bTen ? 1.1f : 1.f), 0.f };
		case EGloamSpell::FlickerStep:    return { bTen ? 2.f : 1.f, 0.25f };
		case EGloamSpell::LampToss:       return { 5.f * InDisc(Foes, N.Radius) * 0.7f * (bFive ? 1.2f : 1.f) * (bTen ? 1.6f : 1.f), 0.2f };
		case EGloamSpell::HeelTurn:       return { (bCrowd ? 3.f : 1.5f) * (bFive ? 1.45f : 1.f), 0.45f };                // how many of five knives hit
		case EGloamSpell::HookAndPull:    return { (bCrowd ? 2.5f : 1.f) + (bTen ? (bCrowd ? 1.6f : 0.8f) : 0.f), 0.5f };
		case EGloamSpell::ThousandWicks:  return { N.Count + (bTen ? 3.6f * InDisc(Foes, N.Radius) : 0.f), 1.2f };
		case EGloamSpell::LastLight:      return { bCrowd ? 1.3f * N.Count : 2.f, 0.3f };                                 // with its share of the damage taken

		case EGloamSpell::RivetShot:      return { bFive ? 1.33f : 1.f, 0.f };
		case EGloamSpell::SpitterTurret:  return { N.Seconds * 2.f * 0.65f * (!bFive ? 1.f : bCrowd ? 1.7f : 1.5f), 0.35f };      // 65% of its shots land
		case EGloamSpell::ClockworkMice:  return { N.Count * 0.7f * (bCrowd ? InDisc(Foes, N.Radius) : 1.f), 0.3f };
		case EGloamSpell::CoilPost:       return { N.Seconds / 0.8f * 0.24f * InLine(Foes, 600.f, N.Radius), 0.35f };     // needs a second post to work
		case EGloamSpell::WalkingEngine:  return { N.Seconds / 1.4f * 0.6f * (!bFive ? 1.f : bCrowd ? 1.5f : 1.2f), 0.4f };
		case EGloamSpell::MagnetCrank:    return { 4.f * InDisc(Foes, N.Radius) + (bTen ? 1.75f * Foes : 0.f), 0.35f };
		case EGloamSpell::GreatOrrery:    return { N.Seconds * (bCrowd ? 1.6f : 1.f) * (bFive ? 1.35f : 1.f), 0.3f };

		// The Vigil. As with Still Pool, moving foes leave persistent fields. A bell,
		// anvil, wake fire or clap finds some foes already carrying its matching ailment.
		case EGloamSpell::SaltNeedle:
		case EGloamSpell::BriarArrow:     return { 1.f + (bFive && bCrowd ? 0.4f : 0.f), 0.f };
		case EGloamSpell::BoreWave:       return { InLine(Foes, N.Range, N.Radius) * (bTen ? 1.62f : 1.f), 0.23f };
		case EGloamSpell::SoundingBell:   return { InDisc(Foes, N.Radius) * 1.45f * (bTen ? 1.5f : 1.f), 0.28f };
		case EGloamSpell::Undertow:       return { InDisc(Foes, N.Radius) * 3.f * 0.68f, 0.27f };
		case EGloamSpell::FoamMantle:     return { InDisc(Foes, N.Radius) * 0.63f, 0.2f };
		case EGloamSpell::RimeLattice:    return { InDisc(Foes, N.Radius) * (bTen ? 1.4f : 1.f), 0.27f };
		case EGloamSpell::Moonwell:       return { InDisc(Foes, N.Radius) * N.Seconds / 0.6f * 0.45f, 0.26f };
		case EGloamSpell::DrowningSky:    return { (N.Count + (bTen ? 1.f : 0.f)) * InDisc(Foes, N.Radius * 0.51f) * 0.83f, 0.3f };

		case EGloamSpell::ForgeBlow:      return { InDisc(Foes, N.Range, 0.44f), 0.f };
		case EGloamSpell::Crucible:       return { InDisc(Foes, N.Radius) * N.Seconds * 2.f * 0.48f, 0.27f };
		case EGloamSpell::CinderFan:      return { (bCrowd ? 0.6f * N.Count : 1.45f) * (bTen ? 1.22f : 1.f), 0.22f };
		case EGloamSpell::AnvilDrop:      return { InDisc(Foes, N.Radius) * (bFive ? 0.95f : 0.82f) * 1.25f * (bTen ? 1.18f : 1.f), 0.32f };
		case EGloamSpell::IronApron:      return { InDisc(Foes, N.Radius) * (bTen ? 1.45f : 0.86f), 0.2f };
		case EGloamSpell::Quench:         return { InDisc(Foes, N.Radius) * 1.42f, 0.24f };
		case EGloamSpell::FurnaceMarch:   return { InDisc(Foes, N.Radius) * N.Seconds * 2.f * 0.53f, 0.27f };
		case EGloamSpell::WhiteHeat:      return { InDisc(Foes, N.Radius) * 0.8f * (bTen ? 1.36f : 1.f), 0.35f };

		case EGloamSpell::BramblePatch:   return { InDisc(Foes, N.Radius) * N.Seconds * 2.f * 0.44f, 0.24f };
		case EGloamSpell::SeedBurst:      return { InDisc(Foes, N.Radius) * (bCrowd ? 1.48f : 1.f), 0.23f };
		case EGloamSpell::SporeFlight:    return { static_cast<float>(N.Count), 0.21f };
		case EGloamSpell::Barkskin:       return { InDisc(Foes, N.Radius) * 1.45f, 0.2f };
		case EGloamSpell::RootKnot:       return { InLine(Foes, N.Range, N.Radius) * (bTen ? 1.25f : 1.f), 0.28f };
		case EGloamSpell::WildOrchard:    return { N.Seconds * 2.f * 0.8f, 0.28f };
		case EGloamSpell::CanopyFall:     return { InDisc(Foes, N.Radius) * 1.25f * (bTen ? 1.5f : 1.f) * 0.85f, 0.35f };

		case EGloamSpell::ArcKnife:       return { InDisc(Foes, N.Range, 0.47f) + (bTen && bCrowd ? 0.33f : 0.f), 0.f };
		case EGloamSpell::ForkedSky:      return { FMath::Min(Foes, static_cast<float>(N.Count)), 0.21f };
		case EGloamSpell::Cloudburst:     return { InDisc(Foes, N.Radius) * (bTen ? 2.4f : 1.9f), 0.2f };
		case EGloamSpell::FlashLine:      return { InLine(Foes, N.Range, N.Radius) * (bTen ? 1.85f : 1.f), 0.31f };
		case EGloamSpell::StaticVeil:     return { InDisc(Foes, N.Radius) * 0.75f, 0.17f };
		case EGloamSpell::Thunderclap:    return { InDisc(Foes, N.Radius) * 1.3f, 0.23f };
		case EGloamSpell::BallLightning:  return { InDisc(Foes, N.Radius) * (N.Seconds * 2.f + (bTen ? 3.f : 0.f)) * 0.38f, 0.27f };
		case EGloamSpell::SkyBreak:       return { N.Count + (bTen ? 2.f : 0.f), 0.28f };

		case EGloamSpell::SoulThread:     return { 1.f + (bFive && bCrowd ? 0.47f : 0.f), 0.f };
		case EGloamSpell::WakeFlame:      return { InDisc(Foes, N.Radius) * 1.3f, 0.24f };
		case EGloamSpell::BoneChime:      return { InDisc(Foes, N.Radius) * 0.9f, 0.3f };
		case EGloamSpell::PaleRiders:     return { N.Count * (bCrowd ? 1.2f : 0.6f), 0.27f };
		case EGloamSpell::Shroud:         return { InDisc(Foes, N.Radius) * 0.7f, 0.18f };
		case EGloamSpell::MourningPool:   return { InDisc(Foes, N.Radius) * N.Seconds * 2.f * 0.47f, 0.24f };
		case EGloamSpell::LastRites:      return { 1.3f * 1.37f, 0.29f };       // half already hurt, three to four souls
		case EGloamSpell::FuneralPyre:    return { InDisc(Foes, N.Radius) * 0.87f * 1.33f * (bFive ? 1.5f : 1.f), 0.33f };
		default:                          return {};       // Lens Ward and Smoke Lamp do no harm; Gutter Out and Overwind help the others
		}
	}

	// Damage per second against a crowd or a single foe, in gear from the floor before. Not a play test: it only compares the classes.
	float DamageRate(EGloamHeroClass Who, int32 Floor, int32 Level, float Foes)
	{
		const FGloamClassInfo& Info = GloamRules::Class(Who);
		const bool bWarden = GloamReach::Parent(Who) == EGloamHeroClass::Bellwarden;
		const bool bWick = GloamReach::Parent(Who) == EGloamHeroClass::Wickblade;
		const bool bSmith = Who == EGloamHeroClass::Ashsmith;
		const bool bRunner = Who == EGloamHeroClass::Stormrunner;

		// Keep the design comparison's two-skill opening rotation and expand it with level.
		// This also covers a player who spends the first few fights trying out just one button.
		int32 Ranks[GloamConst::ClassSpellCount] = { 1, 1 };
		for (int32 Point = 1; Point < Level; ++Point)
		{
			int32 Lowest = INDEX_NONE;
			for (int32 Index = 0; Index < GloamConst::ClassSpellCount; ++Index)
			{
				const bool bUse = GloamRules::Spell(Info.Spells[Index]).UnlockLevel <= Level && UseOf(Info.Spells[Index], 1, Foes).Hits > 0.f;
				if (bUse && (Lowest == INDEX_NONE || Ranks[Index] < Ranks[Lowest])) { Lowest = Index; }
			}
			if (Lowest == INDEX_NONE) { return 0.f; }          // missing class data must fail the test without writing out of bounds
			++Ranks[Lowest];
		}
		const FGloamItem Weapon = GloamRulesInner::PlainItem(Info.StartWeapon, FMath::Max(1, Floor - 1));
		FGloamHeroSave Data;
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.Attributes.Add(EGloamAttribute::Insight, 5 + FMath::RoundToInt32(1.5f * (Level - 1)));
		Data.Attributes.Add(EGloamAttribute::Clarity, 5 + FMath::RoundToInt32(0.6f * (Level - 1)));
		Data.Worn.Add(EGloamSlot::Weapon, Weapon);
		const FGloamSheet Sheet = GloamRules::BuildSheet(Data, {});

		struct FPlan
		{
			float Damage = 0.f;
			float Cost = 0.f;
			float Every = 1.f;
			float Busy = 0.f;
			float Worth() const { return Damage / FMath::Max(Cost, 1.f); }
		};
		TArray<FPlan> Plans;
		for (int32 Index = 1; Index < GloamConst::ClassSpellCount; ++Index)
		{
			const EGloamSpell Spell = Info.Spells[Index];
			const FUse Use = UseOf(Spell, FMath::Max(Ranks[Index], 1), Foes);
			if (Ranks[Index] > 0 && Use.Hits > 0.f)
			{
				const FGloamSpellNumbers N = GloamRules::SpellNumbers(Spell, Ranks[Index]);
				FPlan& Plan = Plans.AddDefaulted_GetRef();
				Plan.Damage = GloamRules::SpellDamage(Sheet, Spell, Ranks[Index]) * Use.Hits;
				// Every third Tide spell calls a free ring. Two thirds of the crowd are in its reach.
				if (Who == EGloamHeroClass::Tidecaller)
				{
					Plan.Damage += Sheet.WeaponDamage * Sheet.ElementScale[GloamIndex(EGloamElement::Brine)] * 0.96f / 3.f * Foes * 0.66f;
				}
				Plan.Cost = N.Mana * (Spell == EGloamSpell::Riptide ? Use.Busy : 1.f);
				Plan.Every = N.Cooldown + Use.Busy;
				Plan.Busy = Use.Busy;
			}
		}
		Plans.Sort([](const FPlan& A, const FPlan& B) { return A.Worth() > B.Worth(); });
		if (Plans.Num() > GloamConst::SpellButtons) { Plans.SetNum(GloamConst::SpellButtons); }

		// Skills are used 80% as often as their cooldown allows, or less when the gauge does not pay for it.
		const FGloamSpellNumbers Basic = GloamRules::SpellNumbers(Info.Spells[0], Ranks[0]);
		const float FoesPerBlow = bWarden ? FMath::Min(3.f, (2.f * InDisc(Foes, Basic.Range, 0.5f) + InDisc(Foes, Basic.Radius, 1.5f)) / 3.f)
			: bSmith || bRunner ? UseOf(Info.Spells[0], Ranks[0], Foes).Hits
			: bWick ? FMath::Min(3.f, InDisc(Foes, Basic.Range, 0.5f)) : 1.f;
		float Share = 1.f;
		float Total = 0.f;
		for (int32 Try = 0; Try < 80; ++Try)
		{
			float Busy = 0.f;
			float Spent = 0.f;
			float Changes = 0.f;               // skills used, each one another than the last: that is what builds Flow
			Total = 0.f;
			for (const FPlan& Plan : Plans)
			{
				const float Uses = Fight / Plan.Every * 0.8f * Share;
				Busy += Uses * Plan.Busy;
				Spent += Uses * Plan.Cost;
				Changes += Uses;
				Total += Uses * Plan.Damage;
			}
			const float Blows = FMath::Max(Fight - Busy, 0.f) / Basic.Cooldown;
			Total += Blows * GloamRules::SpellDamage(Sheet, Info.Spells[0], Ranks[0]) * UseOf(Info.Spells[0], Ranks[0], Foes).Hits;
			const float Income = Blows * -Basic.Mana * FoesPerBlow + (bRunner ? 8.f * Fight * 0.5f : 0.f)  // on the move half the time
				+ (bWick ? 8.f * Changes : 0.5f * Sheet.MaxMana + Fight * (bWarden ? 2.f : Sheet.ManaPerSecond));
			if (Spent <= Income && Busy <= 0.75f * Fight)
			{
				break;
			}
			Share *= 0.95f;
		}
		// A melee hero spends a quarter of a fight walking from foe to foe, less with one big one; the hound bites 0.5 every 0.9 s.
		// The Wickblade is quicker on foot, and holds about 50 Flow: +20% damage.
		const bool bCrowd = Foes > 1.5f;
		float PerSecond = Total / Fight * (bWarden || bSmith ? (bCrowd ? 0.74f : 0.85f) :
			bWick || bRunner ? (bWick ? 1.2f : 1.f) * (bCrowd ? 0.80f : 0.88f) : 0.92f);
		if (Who == EGloamHeroClass::Harrier)
		{
			PerSecond += Sheet.WeaponDamage * Sheet.ElementScale[GloamIndex(EGloamElement::Force)] * 0.5f / 0.9f * 0.8f;
		}
		return PerSecond;
	}

	// Seconds of fighting on one floor. A point of budget buys about 46 health; every fifth floor is a boss and half a crowd.
	float SecondsFor(EGloamHeroClass Who, int32 Floor, int32 Level)
	{
		const bool bBoss = Floor % GloamConst::BossEvery == 0;
		const float Scale = GloamRules::FoeHealthScale(Floor);
		float Seconds = GloamRules::FoeBudget(Floor) * 46.f * Scale * (bBoss ? 0.5f : 1.f) / DamageRate(Who, Floor, Level, Crowd);
		if (bBoss)
		{
			Seconds += GloamRules::Foe(EGloamFoeKind::Lampwright).Health * Scale / DamageRate(Who, Floor, Level, 1.f);
		}
		return Seconds;
	}

	// Seconds of fighting from one boss to the next, at the strength of this floor: four floors of crowds and one with a boss.
	float SecondsForFive(EGloamHeroClass Who, int32 Floor, int32 Level)
	{
		const float Scale = GloamRules::FoeHealthScale(Floor);
		return GloamRules::FoeBudget(Floor) * 46.f * Scale * 4.5f / DamageRate(Who, Floor, Level, Crowd)
			+ GloamRules::Foe(EGloamFoeKind::Lampwright).Health * Scale / DamageRate(Who, Floor, Level, 1.f);
	}

	// How long the hero lasts, as a number for comparing: toughness in the same coat and hood, over how often it is hit.
	float Lasting(EGloamHeroClass Who, int32 Floor, int32 Level)
	{
		FGloamHeroSave Data;
		Data.HeroClass = Who;
		Data.Level = Level;
		Data.CurrentFloor = Floor;
		Data.Attributes.Add(EGloamAttribute::Vigor, 5 + FMath::RoundToInt32(0.9f * (Level - 1)));
		Data.Worn.Add(EGloamSlot::Chest, GloamRulesInner::PlainItem(TEXT("UshersCoat"), FMath::Max(1, Floor - 1)));
		Data.Worn.Add(EGloamSlot::Helmet, GloamRulesInner::PlainItem(TEXT("DiversCowl"), FMath::Max(1, Floor - 1)));
		// The ones with short arms stand in the middle of it; the Harrier and the Clockwright stop now and then to shoot or build.
		const float Exposed = GloamReach::Parent(Who) == EGloamHeroClass::Bellwarden || Who == EGloamHeroClass::Ashsmith ? 1.35f :
			GloamReach::Parent(Who) == EGloamHeroClass::Wickblade || Who == EGloamHeroClass::Stormrunner ? 1.15f :
			GloamReach::Parent(Who) == EGloamHeroClass::Wizard || Who == EGloamHeroClass::Tidecaller || Who == EGloamHeroClass::Gravebinder ? 1.f : 1.1f;
		return GloamRules::BuildSheet(Data, {}).Toughness / Exposed;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBalanceTest, "Gloamdelve.Rules.Balance", GloamRulesTestsLocal::Flags)
bool FGloamBalanceTest::RunTest(const FString& Parameters)
{
	const int32 Levels[] = { 1, 3, 5, 7, 9, 11, 12, 13, 15, 16 };          // the worked table of DESIGN.md
	constexpr int32 Floors = UE_ARRAY_COUNT(Levels);
	constexpr int32 Classes = static_cast<int32>(EGloamHeroClass::Count);
	const auto NameOf = [](int32 Index) { return GloamRules::Class(static_cast<EGloamHeroClass>(Index)).Name.ToString(); };
	float Sum[Classes] = {};
	for (int32 Index = 0; Index < Floors; ++Index)
	{
		const int32 Floor = Index + 1;
		float Seconds[Classes] = {};
		for (int32 Who = 0; Who < Classes; ++Who)
		{
			Seconds[Who] = GloamBalanceLocal::SecondsFor(static_cast<EGloamHeroClass>(Who), Floor, Levels[Index]);
			Sum[Who] += Seconds[Who];
			const FString Line = FString::Printf(TEXT("Floor %d: %s fights for %.0f s, the Wizard for %.0f s"), Floor, *NameOf(Who), Seconds[Who], Seconds[0]);
			TestTrue(Line, Seconds[Who] > 0.67f * Seconds[0] && Seconds[Who] < 1.5f * Seconds[0]);
		}
	}
	for (int32 Who = 0; Who < Classes; ++Who)
	{
		const FString Line = FString::Printf(TEXT("Floors 1 to 10 together: %s %.0f s, the Wizard %.0f s"), *NameOf(Who), Sum[Who], Sum[0]);
		AddInfo(Line);
		TestTrue(Line, FMath::Abs(Sum[Who] / Sum[0] - 1.f) < 0.15f);
	}

	// Time to kill and time to fall, on the floors where heroes of these levels are.
	struct FPoint { int32 Level; int32 Floor; };
	const FPoint Points[] = { { 1, 1 }, { 10, 6 }, { 25, 18 }, { 50, 42 } };
	for (const FPoint& Point : Points)
	{
		const float Kill = GloamBalanceLocal::SecondsForFive(EGloamHeroClass::Wizard, Point.Floor, Point.Level);
		const float Last = GloamBalanceLocal::Lasting(EGloamHeroClass::Wizard, Point.Floor, Point.Level);
		for (int32 Who = 1; Who < Classes; ++Who)
		{
			const float KillShare = GloamBalanceLocal::SecondsForFive(static_cast<EGloamHeroClass>(Who), Point.Floor, Point.Level) / Kill;
			const float LastShare = GloamBalanceLocal::Lasting(static_cast<EGloamHeroClass>(Who), Point.Floor, Point.Level) / Last;
			const FString Line = FString::Printf(TEXT("Level %d: %s kills in %.2f and falls in %.2f of the Wizard's time"), Point.Level, *NameOf(Who), KillShare, LastShare);
			AddInfo(Line);
			TestTrue(Line, FMath::Abs(KillShare - 1.f) < 0.25f && FMath::Abs(LastShare - 1.f) < 0.25f);
		}
	}
	return true;
}

// ---------------------------------------------------------------- Sound

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundTest, "Gloamdelve.Rules.Sound", GloamRulesTestsLocal::Flags)
bool FGloamSoundTest::RunTest(const FString& Parameters)
{
	const auto Loudest = [](const TArray<int16>& Samples)
	{
		int32 Peak = 0;
		for (const int16 Value : Samples) { Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Value))); }
		return Peak;
	};
	for (int32 Index = 0; Index < GloamCount<EGloamCue>(); ++Index)
	{
		const EGloamCue Which = static_cast<EGloamCue>(Index);
		const FString Label = StaticEnum<EGloamCue>()->GetNameStringByValue(Index);
		TestTrue(Label + TEXT(" variants"), GloamSynth::Variants(Which) >= 1 && GloamSynth::Variants(Which) <= GloamSynth::MostVariants);
		const TArray<int16> Samples = GloamSynth::BakeCue(Which, 0);
		TestTrue(Label + TEXT(" is audible"), Samples.Num() > 2000 && Loudest(Samples) > 20000);
		TestTrue(Label + TEXT(" starts and ends quietly"), Samples.Num() > 0 && FMath::Abs(static_cast<int32>(Samples[0])) < 1500
			&& FMath::Abs(static_cast<int32>(Samples.Last())) < 200);
	}
	const TArray<int16> Loop = GloamSynth::BakeLoop(EGloamLoop::Title);
	TestEqual(TEXT("loop length"), Loop.Num(), 24 * GloamSynth::LoopRate);
	int32 Biggest = 0;
	for (int32 Index = 1; Index < Loop.Num(); ++Index) { Biggest = FMath::Max(Biggest, FMath::Abs(Loop[Index] - Loop[Index - 1])); }
	TestTrue(TEXT("no jump where the loop closes"), FMath::Abs(Loop[0] - Loop.Last()) <= Biggest);
	return true;
}

#endif
