// Cross-check actual sheets and route previews with every eligible species.
// These are controlled comparisons of main attacks, not estimates of play time.
// No world, game instance, save file or real hero is involved.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamFoeTools.h"
#include "Foes/GloamGatekeepers.h"
#include "Foes/GloamOuterFoes.h"
#include "Foes/GloamRoomPlan.h"
#include "World/GloamHatches.h"
#include "World/GloamLayout.h"
#include "GloamRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamReach.h"
#include "World/GloamForecast.h"
#include "World/GloamOmens.h"

namespace GloamCircuitFoes
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Places = GloamCount<EGloamBiome>();
	constexpr int32 Length = Places * GloamConst::BossEvery;
	constexpr int32 Kinds = GloamCount<EGloamFoeKind>();
	constexpr int32 Classes = GloamCount<EGloamHeroClass>();
	static_assert(Length == 360 && Kinds == 193 && Classes == 60, "Update the campaign fixtures for the expanded roster");

	struct FFloor
	{
		int32 Number = 0;
		EGloamBiome Region = EGloamBiome::Count;
		EGloamFoeKind Boss = EGloamFoeKind::Count;
		TArray<EGloamFoeKind> Possible;
	};

	// A chart is rolled once and followed for two circuits. Keep every
	// ordinary candidate before group size, support limits or story overrides.
	bool Route(FAutomationTestBase& Test, TArray<FFloor>& Out, int32 Seed)
	{
		FGloamHeroSave Traveller;
		Traveller.HeroSeed = Seed;
		Traveller.Below.LandsFrom = 1;
		Traveller.Below.AtlasFrom = GloamChart::RegionsFrom;
		Out.Reserve(2 * Length);
		TSet<EGloamFoeKind> Roster;
		TSet<EGloamFoeKind> Leaders;
		TSet<EGloamFoeKind> Bosses;
		TSet<EGloamBiome> Regions;
		for (int32 Leg = 1; Leg <= Places * 2; ++Leg)
		{
			const int32 End = GloamChart::LastFloorOf(Leg);
			GloamChart::Roll(Traveller, Leg, 3);
			const auto& Offers = Traveller.Chart.Offers;
			if (Offers.IsEmpty()) { Test.AddError(TEXT("Empty route")); return false; }
			const EGloamRoad Road = Offers[(Leg + Seed) % Offers.Num()];
			const EGloamFoeKind Promised = GloamOmens::BossOf(Traveller, End, Road);
			const EGloamBiome Expected = GloamForecast::Of(Traveller, End, Road).Biome;
			if (!GloamChart::Take(Traveller, Road)) { Test.AddError(TEXT("Unselectable road")); return false; }
			for (int32 Floor = End - GloamConst::BossEvery + 1; Floor <= End; ++Floor)
			{
				Traveller.CurrentFloor = Traveller.DeepestFloor = Floor;
				GloamChart::Settle(Traveller, Floor);
				FFloor& Here = Out.AddDefaulted_GetRef();
				Here.Number = Floor;
				Here.Region = GloamChart::BiomeAt(Traveller, Floor);
				const auto Marker = FGloamBiomeMask::Bit(Here.Region);
				if (Here.Region >= EGloamBiome::Count || Here.Region != Expected)
				{
					Test.AddError(FString::Printf(TEXT("Road preview changed region on floor %d"), Floor));
					return false;
				}
				Regions.Add(Here.Region);
				const auto Chief = GloamForecast::LeaderOf(Seed + 191 * Floor, Floor, Here.Region);
				if (Floor != End)
				{
					// QueueFoes starts an arena with only the chosen boss.
					// Retinues are summoned later via their own logic.
					for (int32 I = 0; I < Kinds; ++I)
					{
						const auto Kind = static_cast<EGloamFoeKind>(I);
						const auto& Row = GloamRules::Foe(Kind);
						if (Row.bBoss || Row.SpawnWeight <= 0.f || Row.MinFloor > Floor || (Row.BiomeMask & Marker) == 0) { continue; }
						Here.Possible.Add(Kind);
						Roster.Add(Kind);
					}
					if (!Here.Possible.Contains(Chief) || Here.Possible.Num() < 2)
					{
						Test.AddError(FString::Printf(TEXT("Forecast names an unavailable foe or no alternative on floor %d"), Floor));
						return false;
					}
					Leaders.Add(Chief);
					continue;
				}
				Here.Boss = GloamOmens::BossOf(Traveller, Floor);
				if (Chief != EGloamFoeKind::Count || Here.Boss >= EGloamFoeKind::Count || Here.Boss != Promised
					|| !GloamRules::Foe(Here.Boss).bBoss || GloamParts::OfBoss(Here.Boss) == EGloamPart::None
					|| GloamGatekeepers::SignatureElement(Here.Boss) >= EGloamElement::Count)
				{
					Test.AddError(FString::Printf(TEXT("Misleading boss or reward sign on floor %d"), Floor));
					return false;
				}
				Here.Possible.Add(Here.Boss);
				Bosses.Add(Here.Boss);
			}
			GloamChart::BossFelled(Traveller, End, Promised, 3);
			if (Leg % Places == 0)
			{
				Test.AddInfo(FString::Printf(TEXT("Seed %d through floor %d, %d regions, %d eligible ordinary foes, %d forecast leaders and %d distinct bosses"),
					Seed, End, Regions.Num(), Roster.Num(), Leaders.Num(), Bosses.Num()));
				if (Regions.Num() != Places) { Test.AddError(TEXT("A region was skipped in a circuit")); return false; }
				Regions.Reset();
			}
		}
		if (Out.Num() != 2 * Length || Roster.Num() + Bosses.Num() != Kinds)
		{
			Test.AddError(TEXT("An ordinary foe or gatekeeper is unreachable across both circuits"));
			return false;
		}
		return true;
	}

	// Give each class its actual first weapon and the same neutral items.
	// Item level and hero level follow the floor. No rarity, set, lens, pet,
	// mastery, harbour or road bonuses. The player is not expected to own
	// these exact pieces. They keep the equipment comparison reproducible.
	void Equip(FGloamHeroSave& Hero, EGloamHeroClass Who)
	{
		Hero.HeroClass = Who;
		using S = EGloamSlot;
		auto Add = [&](S Slot, FName Id)
		{
			auto Item = GloamRulesInner::PlainItem(Id, 1);
			Item.Id = FGuid(717, 37, GloamIndex(Who) + 1, GloamIndex(Slot) + 1);
			Hero.Worn.Add(Slot, MoveTemp(Item));
		};
		Add(S::Weapon, GloamRules::Class(Who).StartWeapon);
		Add(S::Helmet, TEXT("DiversCowl"));
		Add(S::Chest, TEXT("UshersCoat"));
		Add(S::Gloves, TEXT("WaxedGloves"));
		Add(S::Boots, TEXT("SiltWaders"));
		Add(S::Amulet, TEXT("CordedVial"));
	}

	FGloamSheet Train(FGloamHeroSave& Hero, int32 Floor, float VigorRate = .9f, int32 GearLag = 0)
	{
		Hero.Level = Hero.CurrentFloor = Hero.DeepestFloor = Floor;
		Hero.Attributes.Add(EGloamAttribute::Insight, 5 + FMath::RoundToInt32(1.5f * (Floor - 1)));
		Hero.Attributes.Add(EGloamAttribute::Vigor, 5 + FMath::RoundToInt32(VigorRate * (Floor - 1)));
		Hero.Attributes.Add(EGloamAttribute::Clarity, 5);
		Hero.SpellRanks.Add(GloamRules::Class(Hero.HeroClass).Spells[0], FMath::Min(1 + Floor / 4, GloamConst::MaxRank));
		for (auto& Pair : Hero.Worn) { Pair.Value.ItemLevel = FMath::Max(1, Floor - GearLag); }
		return GloamRules::BuildSheet(Hero, {});
	}

	struct FRecord
	{
		int32 Pairings = 0;
		int32 Arenas = 0;
		double Fewest = 1.e30;
		double Longest = 0.;
		double Slowest = 0.;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCircuitOddsTest, "Gloamdelve.Gatekeepers.Matchups", GloamCircuitFoes::Flags)
bool FGloamCircuitOddsTest::RunTest(const FString& Parameters)
{
	using namespace GloamCircuitFoes;
	TArray<FFloor> Floors;
	if (!Route(*this, Floors, 7717)) { return false; }
	FRecord Totals[2];
	for (int32 I = 0; I < Classes; ++I)
	{
		const auto Who = static_cast<EGloamHeroClass>(I);
		const auto& Info = GloamRules::Class(Who);
		FGloamHeroSave Hero;
		Equip(Hero, Who);
		double Baseline = 0.;
		for (const FFloor& Here : Floors)
		{
			const int32 Floor = Here.Number;
			const auto Stats = Train(Hero, Floor);
			if (!(Stats.DamagePerSecond > 0.f && Stats.Toughness > 0.f && Stats.MoveScale * Info.MoveSpeed >= GloamFair::WalkSpeed)
				|| !FMath::IsFinite(Stats.DamagePerSecond) || !FMath::IsFinite(Stats.Toughness))
			{
				AddError(FString::Printf(TEXT("%s has an invalid sheet or cannot walk out of warnings on floor %d"), *Info.Name.ToString(), Floor));
				return false;
			}
			FRecord& Record = Totals[(Floor - 1) / Length];
			const double Pace = static_cast<double>(GloamRules::FoeHealthScale(Floor)) / Stats.DamagePerSecond;
			const double Staying = static_cast<double>(Stats.Toughness) / GloamRules::FoeDamageScale(Floor);
			if (Floor == 100) { Baseline = Pace; }
			if (Floor >= 100)
			{
				const double Share = Pace / Baseline;
				Record.Slowest = FMath::Max(Record.Slowest, Share);
				if (!(Share >= 0.96 && Share <= 1.50))
				{
					AddError(FString::Printf(TEXT("%s on floor %d, same opponent takes %.3fx floor 100"), *Info.Name.ToString(), Floor, Share));
					return false;
				}
			}
			for (const auto Kind : Here.Possible)
			{
				const auto& Row = GloamRules::Foe(Kind);
				const double Seconds = Row.Health * Pace;
				const double Blows = Staying / Row.Damage;
				if (!(Seconds > 0. && Blows > 1.) || !FMath::IsFinite(Seconds) || !FMath::IsFinite(Blows))
				{
					AddError(FString::Printf(TEXT("%s vs %s on floor %d, %.3f s of basic attacks, %.3f unmodified hits to fall"),
						*Info.Name.ToString(), *Row.Name.ToString(), Floor, Seconds, Blows));
					return false;
				}
				++Record.Pairings;
				if (Row.bBoss) { ++Record.Arenas; }
				Record.Longest = FMath::Max(Record.Longest, Seconds);
				Record.Fewest = FMath::Min(Record.Fewest, Blows);
			}
		}
	}
	for (int32 I = 0; I < 2; ++I)
	{
		const auto& R = Totals[I];
		AddInfo(FString::Printf(TEXT("Circuit %d, %d sheets, %d matchups, %d boss matchups. Longest basic-only %.1fs, fewest main blows %.2f, peak same-foe ratio %.3f"),
			I + 1, Classes * Length, R.Pairings, R.Arenas, R.Longest, R.Fewest, R.Slowest));
		TestEqual(TEXT("Every hero faces each scheduled arena"), R.Arenas, Classes * Places);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCircuitAnswersTest, "Gloamdelve.Gatekeepers.Answers", GloamCircuitFoes::Flags)
bool FGloamCircuitAnswersTest::RunTest(const FString& Parameters)
{
	using namespace GloamCircuitFoes;
	TSet<FName> Guides;
	for (int32 Index = 0; Index < Kinds; ++Index)
	{
		const auto Kind = static_cast<EGloamFoeKind>(Index);
		const auto* Page = GloamFieldBook::Find(GloamFieldBook::IdOf(Kind));
		if (!Page || Page->Id.IsNone() || Page->Kind != GloamFieldBook::EPage::Foe || Page->Foe != Kind
			|| Page->bBoss != GloamRules::Foe(Kind).bBoss || Page->First.IsEmpty() || Page->Next.IsEmpty() || Page->Voice.IsEmpty())
		{
			AddError(FString::Printf(TEXT("Missing or misdirected tactics page for foe %d"), Index));
			return false;
		}
		Guides.Add(Page->Id);
	}
	TSet<FString> Kits;
	TSet<EGloamSpell> Abilities;
	TSet<EGloamElement> Elements;
	TSet<uint8> Forms;
	for (int32 I = 0; I < Classes; ++I)
	{
		const auto Who = static_cast<EGloamHeroClass>(I);
		const auto& ClassRow = GloamRules::Class(Who);
		FGloamHeroSave Hero;
		Equip(Hero, Who);
		const auto Stats = Train(Hero, Length * 2);
		const auto* Weapon = GloamRules::FindBase(ClassRow.StartWeapon);
		if (!Weapon || !Weapon->ForClass(Who) || Weapon->Slot != EGloamSlot::Weapon)
		{
			AddError(FString::Printf(TEXT("No usable start weapon for class %d"), I));
			return false;
		}
		FString Role;
		int32 Affordable = 0;
		for (int32 Slot = 0; Slot < GloamConst::ClassSpellCount; ++Slot)
		{
			const auto Skill = ClassRow.Spells[Slot];
			const auto& Action = GloamRules::Spell(Skill);
			if (Skill == EGloamSpell::None || Action.HeroClass != Who || Action.Element >= EGloamElement::Count
				|| Action.Name.IsEmpty() || Action.Blurb.IsEmpty() || Action.UnlockLevel > Length)
			{
				AddError(FString::Printf(TEXT("Missing skill guidance for class %d, slot %d"), I, Slot));
				return false;
			}
			const auto N = GloamRules::SpellNumbers(Skill, 1);
			const auto Trained = GloamRules::SpellNumbers(Skill, GloamConst::MaxRank);
			const float Hit = GloamRules::TunedDamage(Stats, Hero, Skill, GloamConst::MaxRank);
			if (!FMath::IsFinite(Hit) || !FMath::IsFinite(Trained.Cooldown) || !FMath::IsFinite(Trained.Mana)
				|| (Slot == 0 && (!(Hit > 0.f) || Action.UnlockLevel > 1 || N.Mana > 0.f)))
			{
				AddError(FString::Printf(TEXT("Unusable or overflowing action for class %d, slot %d"), I, Slot));
				return false;
			}
			if (Trained.Mana <= Stats.MaxMana) { ++Affordable; }
			Abilities.Add(Skill);
			Elements.Add(Action.Element);
			int32 Shape = INDEX_NONE;
			if (GloamReach::Is(Skill))
			{
				Shape = static_cast<int32>(GloamReach::Technique(Skill).Form);
				Forms.Add(static_cast<uint8>(Shape));
			}
			// Names, IDs, text, art and tint do not contribute. Two kits with
			// identical mechanics should still compare equal after renaming.
			Role += FString::Printf(TEXT("%d/%d/%.2f/%.2f/%.2f/%.0f/%.0f/%.2f/%d|"), Shape, GloamIndex(Action.Element),
				N.Damage, N.Mana, N.Cooldown, N.Range, N.Radius, N.Seconds, N.Count);
		}
		if (Affordable != GloamConst::ClassSpellCount)
		{
			AddError(FString::Printf(TEXT("%s has an unreachable cost at full gauge"), *ClassRow.Name.ToString()));
			return false;
		}
		Kits.Add(Role);
	}
	TestEqual(TEXT("A unique tactics page per enemy"), Guides.Num(), Kinds);
	TestEqual(TEXT("Distinct action profiles without labels or artwork"), Kits.Num(), Classes);
	TestEqual(TEXT("Each action belongs to exactly one class and seat"), Abilities.Num(), Classes * GloamConst::ClassSpellCount);
	TestEqual(TEXT("All elements can be played"), Elements.Num(), GloamCount<EGloamElement>());
	AddInfo(FString::Printf(TEXT("%d distinct kits, %d active skills, %d elements, %d data-driven action forms, %d tactics pages"),
		Kits.Num(), Abilities.Num(), Elements.Num(), Forms.Num(), Guides.Num()));
	return true;
}

// Keeping the first hundred floors stable is important for existing heroes.
// The later training must differentiate classes without replacing their gear.
// A "hit" below is a standard, unmodified main blow at the strongest listed
// base damage. Named attacks, critical hits, tide boosts and hazards can hit
// harder. Drowned deliberately gives the foe a two-floor advantage.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCircuitHealthTest, "Gloamdelve.Gatekeepers.DepthHealth", GloamCircuitFoes::Flags)
bool FGloamCircuitHealthTest::RunTest(const FString& Parameters)
{
	using namespace GloamCircuitFoes;
	float Highest = 0.f;
	for (int32 I = 0; I < Kinds; ++I)
	{
		Highest = FMath::Max(Highest, GloamRules::Foe(static_cast<EGloamFoeKind>(I)).Damage);
	}
	const auto& Drowned = GloamChart::Of(EGloamRoad::Drowned);
	if (!TestTrue(TEXT("The reference strike is a deep-road threat"), Highest >= 26.f && Drowned.Deeper >= 2)) { return false; }
	double LargestStep = 0.;
	double SmallestStep = 10.;
	for (int32 I = 0; I < Classes; ++I)
	{
		const auto Who = static_cast<EGloamHeroClass>(I);
		const auto& Info = GloamRules::Class(Who);
		FGloamHeroSave Bare;
		Bare.HeroClass = Who;
		double Previous = 0.;
		for (int32 Floor = 1; Floor <= 180; ++Floor)
		{
			const auto Stats = Train(Bare, Floor, 0.f);
			const float Defence = GloamRules::ItemDefence(Floor);
			if (Floor <= 100)
			{
				const float Legacy = Info.BaseHealth + Info.HealthPerLevel * Floor + 4.f * GloamAttributeBase(EGloamAttribute::Vigor)
					+ 45.f * Defence * FMath::Clamp((Floor - 40) / 44.f, 0.f, 1.f);
				if (!(FMath::Abs(Stats.MaxHealth / Legacy - 1.f) < .0001f))
				{
					AddError(FString::Printf(TEXT("Unexpected early health change, %s floor %d, %.2f instead of %.2f"),
						*Info.Name.ToString(), Floor, Stats.MaxHealth, Legacy));
					return false;
				}
			}
			const double Normal = static_cast<double>(Stats.MaxHealth) / Defence;
			if (Floor >= 100)
			{
				// Compare in units of on-level defence so that the ordinary
				// 5.5% per-floor growth isn't mistaken for a sudden increase.
				const double Ratio = Normal / Previous;
				SmallestStep = FMath::Min(SmallestStep, Ratio);
				LargestStep = FMath::Max(LargestStep, Ratio);
				if (!(Ratio >= .990 && Ratio <= 1.011))
				{
					AddError(FString::Printf(TEXT("Training discontinuity, %s entering floor %d, relative step %.5f"),
						*Info.Name.ToString(), Floor, Ratio));
					return false;
				}
			}
			Previous = Normal;
		}
	}
	AddInfo(FString::Printf(TEXT("All %d classes preserve floors 1-100. Normalized steps entering 100-180 %.5f to %.5f"),
		Classes, SmallestStep, LargestStep));

	for (const int32 Floor : { 175, 180, 360, 361, 540, 720, 900 })
	{
		const double Dangerous = static_cast<double>(Highest) * GloamRules::FoeDamageScale(Floor + Drowned.Deeper) * Drowned.FoeDamage;
		double BareLow = 1.e30, BareHigh = 0., PlainLow = 1.e30, PlainHigh = 0.;
		double RefreshLow = 1.e30, LineLow = 1.e30;
		TSet<int32> Distinct;
		for (int32 I = 0; I < Classes; ++I)
		{
			const auto Who = static_cast<EGloamHeroClass>(I);
			FGloamHeroSave Bare;
			Bare.HeroClass = Who;
			FGloamHeroSave Equipped;
			Equip(Equipped, Who);
			const auto Untrained = Train(Bare, Floor, 0.f);
			const auto Basic = Train(Equipped, Floor, 0.f);
			const double Unarmoured = Untrained.Toughness / Dangerous;
			const double Armoured = Basic.Toughness / Dangerous;
			BareLow = FMath::Min(BareLow, Unarmoured);
			BareHigh = FMath::Max(BareHigh, Unarmoured);
			PlainLow = FMath::Min(PlainLow, Armoured);
			PlainHigh = FMath::Max(PlainHigh, Armoured);
			Distinct.Add(FMath::RoundToInt32(10.f * Untrained.MaxHealth / GloamRules::ItemDefence(Floor)));

			const auto Invested = Train(Bare, Floor);
			const auto Worn = Train(Equipped, Floor);
			// The weakest actual health roll is still worth picking up.
			FGloamAffix Health;
			Health.Stat = EGloamStat::Health;
			Health.Value = GloamRulesInner::AffixAt(EGloamStat::Health, Floor, 0.f);
			const double Line = GloamRules::BuildSheet(Equipped, { Health }).Toughness / static_cast<double>(Worn.Toughness);
			const auto Older = Train(Equipped, Floor, .9f, 5);
			const double Upgrade = Worn.Toughness / static_cast<double>(Older.Toughness);
			LineLow = FMath::Min(LineLow, Line);
			RefreshLow = FMath::Min(RefreshLow, Upgrade);
			Bare.Attributes.FindOrAdd(EGloamAttribute::Vigor) += 1;
			const float OnePoint = GloamRules::BuildSheet(Bare, {}).MaxHealth;
			if (!(Unarmoured > 1. && Armoured > 2. && Invested.MaxHealth > Untrained.MaxHealth * 1.04f
				&& OnePoint > Invested.MaxHealth && Worn.Toughness > 1.80f * Invested.Toughness
				&& Upgrade > 1.12 && Line > 1.065))
			{
				AddError(FString::Printf(TEXT("%s on %d, Drowned hits %.3f bare / %.3f plain, Vigor x%.4f, gear x%.3f, refresh x%.3f, health line x%.3f"),
					*GloamRules::Class(Who).Name.ToString(), Floor, Unarmoured, Armoured, Invested.MaxHealth / Untrained.MaxHealth,
					Worn.Toughness / Invested.Toughness, Upgrade, Line));
				return false;
			}
		}
		// Prevent a shared bonus from flattening all tanks and casters to
		// the same defensive profile at high levels.
		TestTrue(TEXT("Class health survives deep scaling both bare and equipped"),
			Distinct.Num() >= 20 && BareHigh / BareLow >= 1.20 && PlainHigh / PlainLow >= 1.13);
		AddInfo(FString::Printf(TEXT("Floor %d, %d health profiles, Drowned hits %.3f..%.3f bare / %.3f..%.3f plain. Minimum refresh x%.3f, health roll x%.3f"),
			Floor, Distinct.Num(), BareLow, BareHigh, PlainLow, PlainHigh, RefreshLow, LineLow));
	}
	return true;
}

// Draw actual packs and their positions. Keep one rolled chart to isolate
// placement randomness from routing, then generate four different layouts
// for every floor. No live actors or quest-specific rooms are required.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCircuitRoomsTest, "Gloamdelve.Gatekeepers.Rooms", GloamCircuitFoes::Flags)
bool FGloamCircuitRoomsTest::RunTest(const FString& Parameters)
{
	using namespace GloamCircuitFoes;
	using K = EGloamFoeKind;
	constexpr int32 Runs = 4;
	TArray<FFloor> Floors;
	if (!Route(*this, Floors, 7717)) { return false; }
	TSet<K> All;
	TSet<K> AllSea;
	TSet<EGloamBiome> AllRegions;
	TSet<uint32> Maps;
	int32 Packs = 0, Total = 0, Support = 0, Sea = 0, Heavy = 0, Arenas = 0;
	int32 Followed = 0, Piled = 0, Fallback = 0;
	int32 EarlyFoes = 0;
	double MinEarly = 1.e30;
	// Use the least durable plain build at each early depth.
	double Tough[21] = {};
	for (int32 Index = 0; Index < Classes; ++Index)
	{
		FGloamHeroSave Hero;
		Equip(Hero, static_cast<EGloamHeroClass>(Index));
		for (int32 Floor = 1; Floor <= 20; ++Floor)
		{
			const double Value = Train(Hero, Floor, 0.f).Toughness;
			Tough[Floor] = Index ? FMath::Min(Tough[Floor], Value) : Value;
		}
	}
	const auto Draw = [](const FGloamFloorInfo& Info, const FGloamLayout& Layout, TArray<FGloamFoeSpawn>& Out, TArray<int32>& First)
	{
		GloamRoomPlan::Queue(Info, Layout, Out, [](int32) { return false; },
			[](float, float&, GloamRoomPlan::FHomes&) {}, &First);
	};
	for (int32 Run = 0; Run < Runs; ++Run)
	{
		TSet<K> Found;
		TSet<K> FoundSea;
		TSet<K> SeenOnSign;
		int32 Varied = 0;
		for (int32 Floor = 1; Floor <= Length; ++Floor)
		{
			const FFloor& Here = Floors[Floor - 1];
			FGloamFloorInfo Info;
			Info.Seed = static_cast<int32>(HashCombine(0xC001300u + static_cast<uint32>(Run), static_cast<uint32>(Floor)));
			Info.Biome = Here.Region;
			Info.Floor = Floor;
			Info.bBossFloor = Floor % GloamConst::BossEvery == 0;
			Info.BossKind = Here.Boss;
			Info.Omens = GloamRules::OmensFor(Floor, Info.Tide, Info.Seed);
			Info.Way = GloamHatches::Read(Floor, Info.Seed, Info.Biome);
			const FGloamLayout Layout = GloamLayouts::Make(Info.Seed, GloamForecast::StyleOf(Info.Seed, Floor), Floor,
				Info.Biome, Info.BossKind, GloamForecast::AsideOf(Info.Seed, Info.Biome));
			Info.Style = Layout.Style;
			Info.Width = Layout.Width;
			Info.Height = Layout.Height;
			Info.Cells = Layout.Cells;
			Info.Start = Layout.Start;
			Info.Exit = Layout.Exit;
			TArray<FGloamFoeSpawn> Waiting;
			TArray<int32> First;
			Draw(Info, Layout, Waiting, First);
			if (Info.bBossFloor)
			{
				if (Waiting.Num() != 1 || Waiting[0].Kind != Here.Boss || !Info.IsOpen(Info.WorldToCell(Waiting[0].Location))
					|| !First.IsEmpty() || Waiting[0].Traits.Num() > (Floor < 15 ? 0 : Floor < 35 ? 1 : 2))
				{
					AddError(FString::Printf(TEXT("Unexpected opening in arena %d, run %d"), Floor, Run));
					return false;
				}
				++Arenas;
				continue;
			}
			AllRegions.Add(Here.Region);
			Fallback += Layout.bPlain ? 1 : 0;
			Maps.Add(HashCombine(FCrc::MemCrc32(Layout.Cells.GetData(), Layout.Cells.Num() * sizeof(EGloamCell)), GetTypeHash(Info.Width)));
			if (Waiting.IsEmpty() || Waiting.Num() > GloamRoomPlan::MostFoes || First.IsEmpty())
			{
				AddError(FString::Printf(TEXT("No ordinary packs or too many enemies on floor %d run %d, got %d"), Floor, Run, Waiting.Num()));
				return false;
			}
			if (Floor % 13 == 1)
			{
				TArray<FGloamFoeSpawn> Again;
				TArray<int32> Repeat;
				Draw(Info, Layout, Again, Repeat);
				if (First != Repeat || Again.Num() != Waiting.Num()) { AddError(TEXT("Pack dice drifted")); return false; }
				for (int32 I = 0; I < Waiting.Num(); ++I)
				{
					if (Again[I].Kind != Waiting[I].Kind || !Again[I].Location.Equals(Waiting[I].Location) || Again[I].Traits != Waiting[I].Traits)
					{
						AddError(FString::Printf(TEXT("A second roll changed floor %d, enemy %d"), Floor, I));
						return false;
					}
				}
			}
			const K Lead = GloamForecast::LeaderOf(Info.Seed, Floor, Info.Biome);
			SeenOnSign.Add(Lead);
			TSet<K> Different;
			for (int32 Group = 0; Group < First.Num(); ++Group)
			{
				const int32 At = First[Group];
				const int32 End = Group + 1 < First.Num() ? First[Group + 1] : Waiting.Num();
				int32 Helpers = 0, Charges = 0;
				for (int32 Member = At; Member < End; ++Member)
				{
					Helpers += GloamRoomPlan::IsSupport(Waiting[Member].Kind);
					Charges += GloamRoomPlan::IsHeavy(Waiting[Member].Kind);
				}
				if (At >= End || Helpers > 1 || Charges > 2 || GloamRoomPlan::IsSupport(Waiting[At].Kind))
				{
					AddError(FString::Printf(TEXT("Pack %d floor %d has %d helpers and %d heavy charges"), Group, Floor, Helpers, Charges));
					return false;
				}
				++Packs;
				Support += Helpers;
				Heavy += Charges;
			}
			float Cost = 0.f;
			for (int32 I = 0; I < Waiting.Num(); ++I)
			{
				const FGloamFoeSpawn& One = Waiting[I];
				const FIntPoint Cell = Info.WorldToCell(One.Location);
				const auto& Row = GloamRules::Foe(One.Kind);
				if (One.Floor != Floor || Row.bBoss || !Here.Possible.Contains(One.Kind) || !Info.IsOpen(Cell)
					|| FVector::Dist2D(Info.CellToWorld(Info.Start), One.Location) < GloamRoomPlan::SafeStart || Layout.Levels.IsMouth(Cell, 2))
				{
					AddError(FString::Printf(TEXT("Invalid %s spawn on floor %d, run %d, cell %d,%d"), *Row.Name.ToString(), Floor, Run, Cell.X, Cell.Y));
					return false;
				}
				const auto Radius = [](const FGloamFoeSpawn& Who)
				{
					return GloamRules::Foe(Who.Kind).CapsuleRadius * (Who.Traits.IsEmpty() ? 1.f : 1.2f);
				};
				for (int32 Other = 0; Other < I; ++Other)
				{
					if (FVector::DistSquared2D(One.Location, Waiting[Other].Location) < FMath::Square(Radius(One) + Radius(Waiting[Other])))
					{
						++Piled;
						break;
					}
				}
				++Total;
				Cost += Row.PackCost;
				Different.Add(One.Kind);
				All.Add(One.Kind);
				Found.Add(One.Kind);
				if (GloamOuterFoes::IsSeaFoe(One.Kind))
				{
					if (Floor < 12) { AddError(TEXT("Ocean species reached the opening lessons")); return false; }
					AllSea.Add(One.Kind);
					FoundSea.Add(One.Kind);
					++Sea;
				}
				if (Floor <= 20)
				{
					const double Blow = Row.Damage * static_cast<double>(GloamRules::FoeDamageScale(Floor)) * GloamOmens::FoeDamage(Info);
					MinEarly = FMath::Min(MinEarly, Tough[Floor] / Blow);
					++EarlyFoes;
				}
			}
			// Groups buy a minimum number of members even on their last roll.
			const float Budget = GloamRules::FoeBudget(Floor) * GloamOmens::FoeBudget(Info);
			if (Floor < 12 && Cost > Budget + 8.f)
			{
				AddError(FString::Printf(TEXT("Overloaded opening floor %d, %.1f cost on %.1f budget"), Floor, Cost, Budget));
				return false;
			}
			if (Different.Contains(Lead)) { ++Followed; }
			if (Floor >= 25) { Varied += Different.Num() >= 5; }
		}
		AddInfo(FString::Printf(TEXT("Run %d, %d ordinary species, %d ocean, %d forecast leaders, %d varied floors from 25 on"),
			Run, Found.Num(), FoundSea.Num(), SeenOnSign.Num(), Varied));
		TestTrue(TEXT("Each circuit contains varied encounters"), Found.Num() >= 84 && FoundSea.Num() >= 36 && Varied >= 225);
	}
	const int32 Ordinary = Runs * (Length - Places);
	AddInfo(FString::Printf(TEXT("%d generated layouts, %d unique ordinary maps, %d fallback, %d arenas. %d packs, %d ordinary spawns, %d ocean, %d supports, %d heavy, %d overlaps."),
		Length * Runs, Maps.Num(), Fallback, Arenas, Packs, Total, Sea, Support, Heavy, Piled));
	AddInfo(FString::Printf(TEXT("%d ordinary species (%d ocean), %d/%d forecasts met, %d opening creatures, least sturdy plain class takes %.2f early main blows."),
		All.Num(), AllSea.Num(), Followed, Ordinary, EarlyFoes, MinEarly));
	TestEqual(TEXT("Every region has actual placements"), AllRegions.Num(), Places);
	TestEqual(TEXT("Every arena starts with the intended keeper"), Arenas, Runs * Places);
	TestTrue(TEXT("Every ordinary species appears over the four runs"), All.Num() == 97 && AllSea.Num() == 48);
	TestTrue(TEXT("Generated layouts differ"), Maps.Num() > Ordinary * .94f && Fallback < Ordinary * .02f);
	TestTrue(TEXT("Packs can be read separately"), Total > 0 && Piled * 200 < Total && Support > 0 && Support * 8 < Total);
	TestTrue(TEXT("New regional enemies are visible without monopolizing the floor"), Sea > .05f * Total && Sea < .35f * Total);
	TestTrue(TEXT("The weakest early plain build survives a regular main strike"), MinEarly > 1.20 && EarlyFoes > 0);
	return true;
}

#endif
