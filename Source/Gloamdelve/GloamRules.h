// Pure rules: tables, formulas and rolls. No world, no actors, no state. Tables are in Docs/DESIGN.md.
// OWNER: package 1. The declarations below are frozen.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

struct FGloamFindPlace;                              // Rules/GloamArmoury.h

namespace GloamRules
{
	// Scaling by floor or item level. All clamp their input to 1..900; beyond that boss health overflows a float.
	float FoeHealthScale(int32 Floor);
	float FoeDamageScale(int32 Floor);
	float FoeXpScale(int32 Floor);
	float ItemOffence(int32 ItemLevel);              // weapon damage
	float ItemDefence(int32 ItemLevel);              // health and armour lines
	float XpToNext(int32 Level);
	float ArmourCut(float Armour, int32 Floor);      // share of damage removed, 0..0.75
	int32 FoeBudget(int32 Floor);
	int32 EliteTraitCount(int32 Floor);              // 0 on floor 1, which means no elites there

	// RT plus the five configurable buttons are training ranks. Only ranks above them cost points.
	inline int32 TrainingRank(const FGloamClassInfo& Who, EGloamSpell Spell)
	{
		if (Spell == EGloamSpell::None) { return 0; }
		for (int32 Slot = 0; Slot <= GloamConst::SpellButtons; ++Slot)
		{
			if (Who.Spells[Slot] == Spell) { return 1; }
		}
		return 0;
	}

	// Keep a player's assignments and fill only holes, including on pre-expansion saves.
	inline void FillBar(const FGloamClassInfo& Who, TArray<EGloamSpell>& Buttons)
	{
		for (int32 Slot = 1; Slot <= GloamConst::SpellButtons; ++Slot)
		{
			const int32 Free = Buttons.Find(EGloamSpell::None);
			if (Free == INDEX_NONE) { break; }
			if (!Buttons.Contains(Who.Spells[Slot])) { Buttons[Free] = Who.Spells[Slot]; }
		}
	}

	// Tables. Unknown ids return a static empty row, never crash.
	const FGloamFoeInfo& Foe(EGloamFoeKind Kind);
	const FGloamSpellInfo& Spell(EGloamSpell Which);
	FGloamSpellNumbers SpellNumbers(EGloamSpell Which, int32 Rank);   // rank below 1 is treated as 1
	const TArray<FGloamItemBase>& ItemBases();
	const FGloamClassInfo& Class(EGloamHeroClass Which);
	const TArray<FGloamMasteryNode>& Masteries(EGloamHeroClass Which);      // sorted by branch, then tier
	const FGloamMasteryNode* FindMastery(FName Id);
	EGloamBiome BiomeFor(int32 Floor, int32 HeroSeed);                      // changes every five floors; the order belongs to the hero, seed 0 is the plain one
	int32 RoomCount(int32 Floor);                                           // grows with depth
	const FGloamItemBase* FindBase(FName Id);

	// Lenses (Rules/GloamLenses.cpp).
	const FGloamLensInfo& Lens(EGloamLens Kind);
	EGloamLens LensForElement(EGloamElement Element);
	float LensAmount(const FGloamLens& Lens);                          // First + Step for each quality above 1
	FText LensBlurb(const FGloamLens& Lens);
	bool LensFits(EGloamLens Kind, EGloamSpell Which);                 // false when it could do nothing for that skill at rank 1
	int32 LensPlaces(int32 Rank);                                      // 0 when not learned, 1, or 2 from SecondLensRank
	FGloamLens RollLens(FRandomStream& Rng, int32 Floor, float Luck);
	int32 GrindPrice(int32 Quality);                                   // filings for a new lens of a chosen kind
	int32 LensWorth(int32 Quality);                                    // filings that come back when one is salvaged
	// Numbers of a skill with the hero's lenses in it. Every cast and every tooltip goes through this.
	FGloamSpellNumbers Tuned(const FGloamHeroSave& Hero, EGloamSpell Which, int32 Rank, FGloamLensEffect* OutEffect = nullptr);
	// SpellDamage with the lenses in it: their damage, and the element they give the skill.
	float TunedDamage(const FGloamSheet& Sheet, const FGloamHeroSave& Hero, EGloamSpell Which, int32 Rank);

	// Sets (Rules/GloamSets.cpp).
	const TArray<FGloamSetInfo>& Sets();
	const FGloamSetInfo* FindSet(FName Id);
	int32 PiecesWorn(const FGloamHeroSave& Hero, FName Set);           // different pieces; 0 when the set is not for this class
	FText SetPowerName(EGloamSetPower Power);

	// Tides, omens and contracts. The first three are factors, 1 at tide 0, and grow by their share again with each tide.
	float TideHealth(int32 Tide);
	float TideDamage(int32 Tide);
	float TideXp(int32 Tide);
	float TideLuck(int32 Tide);                                        // to be added to the hero's Luck: 0 at tide 0, then 0.08 each
	TArray<EGloamOmen> OmensFor(int32 Floor, int32 Tide, int32 Seed);  // empty below tide 2 and on boss floors
	FText OmenName(EGloamOmen Omen);
	FText OmenBlurb(EGloamOmen Omen);
	FGloamContractState RollContract(FRandomStream& Rng, const FGloamHeroSave& Hero);      // never one the hero already has
	FText ContractLine(const FGloamContractState& Contract);           // "Fell 5 elites with Bell Slam: 2"
	int32 DropContractPrice(const FGloamHeroSave& Hero);               // filings for another contract instead of one
	FText FolkName(EGloamFolk Who);
	FText FolkTrade(EGloamFolk Who);                                   // "lens grinder"

	// Items.
	bool Fits(const FGloamItem& Item, EGloamSlot Slot);               // a ring fits either ring slot
	TArray<FGloamAffix> BaseStats(const FGloamItem& Item);            // scaled to its item level
	EGloamRarity RollRarity(FRandomStream& Rng, int32 Floor, float Luck);
	FGloamItem RollItem(FRandomStream& Rng, int32 ItemLevel, EGloamRarity Rarity, EGloamSlot Slot = EGloamSlot::None,
		EGloamHeroClass ForClass = EGloamHeroClass::Count,                 // a class: nothing it cannot wear; Count: anything
		const FGloamFindPlace* Place = nullptr);                    // region, boss and finder, see Rules/GloamArmoury.h
	int32 BuyPrice(const FGloamItem& Item);
	int32 SalvageValue(const FGloamItem& Item);
	int32 ReforgeCost(const FGloamItem& Item);       // new affixes, same rarity
	int32 RaiseCost(const FGloamItem& Item, int32 ToLevel);
	int32 RerollCost(const FGloamItem& Item);        // one line of the player's choice; dearer each time
	FGloamSheet BuildSheet(const FGloamHeroSave& Hero, const TArray<FGloamAffix>& Boons);

	// Damage of one hit before crit. Used by casting code and tooltips, so both agree.
	float SpellDamage(const FGloamSheet& Sheet, EGloamSpell Which, int32 Rank);

	// Text.
	FText StatLine(const FGloamAffix& Affix);        // "+12% Spell Power"
	FText StatLineFor(const FGloamAffix& Affix, EGloamHeroClass Reader);  // the same, but Mana is called Pressure or Focus
	FText AttributeName(EGloamAttribute Attribute);
	FText AttributeBlurb(EGloamAttribute Attribute);
	FText SlotName(EGloamSlot Slot);
	FText RarityName(EGloamRarity Rarity);
	float RarityStrength(EGloamRarity Rarity);                              // of the weapon damage, armour and health a thing has by itself
	FText PowerName(EGloamPower Power);
	FText PowerBlurb(EGloamPower Power);
	FText TraitName(EGloamTrait Trait);
	FText EventName(EGloamEvent Event);
	FText BiomeName(EGloamBiome Biome);
	FText BountyLine(const FGloamBountyState& Bounty);  // "Smash 12 things: 4"
	FText KeystoneName(EGloamKeystone Stone);
	FText KeystoneBlurb(EGloamKeystone Stone);
	FText BranchName(EGloamHeroClass Which, int32 Branch);   // heading of one mastery branch
	FText ShortNumber(double Value);                 // 950, 12.4K, 3.1M
}

// Shared by the hero code and the tests of package 1. Other packages should use GloamRules above.
namespace GloamRulesInner
{
	enum class ECurve : uint8 { Steps, Defence };     // Steps adds Grow per item level up to 60; Defence follows ItemDefence

	struct FAffixRow
	{
		EGloamStat Stat = EGloamStat::Health;
		float Low = 0.f;                              // range at item level 1
		float High = 0.f;
		float Grow = 0.f;
		ECurve Curve = ECurve::Steps;
		uint32 Slots = 0;                             // one bit per EGloamSlot; rings use the RingLeft bit
		bool bPercent = false;
		const TCHAR* Word = TEXT("");                 // first word of an Etched or Gilded name
		FText Label;                                  // "Spell Power"
	};

	struct FPowerRow
	{
		EGloamPower Power = EGloamPower::None;
		uint32 Slots = 0;
		uint64 ClassMask = ~0ull;                       // who can use it, one bit per EGloamHeroClass
		FText Name;
		FText Blurb;
	};

	// What one rank of a mastery gives besides its stat line. The blurb of the node says it in words.
	struct FMasteryExtra
	{
		float Health = 0.f;                           // share of maximum health
		float Armour = 0.f;                           // share of armour
		float DamageCut = 0.f;
		float Companion = 0.f;
	};

	static_assert(GloamCount<EGloamHeroClass>() <= 64, "Widen hero masks before adding more heroes");
	constexpr uint64 ClassBit(EGloamHeroClass Who) { return 1ull << static_cast<uint32>(Who); }

	constexpr uint32 SlotBit(EGloamSlot Slot)
	{
		return 1u << static_cast<uint32>(Slot == EGloamSlot::RingRight ? EGloamSlot::RingLeft : Slot);
	}

	const FAffixRow& Affix(EGloamStat Stat);          // an empty row for a bad value
	const FPowerRow& Power(EGloamPower Which);

	void AffixRange(EGloamStat Stat, int32 ItemLevel, float& OutLow, float& OutHigh);
	float AffixAt(EGloamStat Stat, int32 ItemLevel, float Part);             // Part 0..1 of the range, rounded for display
	float AffixPart(EGloamStat Stat, int32 ItemLevel, float Value);          // the inverse of AffixAt
	const FMasteryExtra& MasteryExtra(FName Node);    // an empty row for most nodes
	bool MasteryOpen(const TMap<FName, int32>& Ranks, const FGloamMasteryNode& Node);        // enough points in the node above
	bool RepairItem(FGloamItem& Item);                                       // false when it cannot be kept at all
	void SortItems(TArray<FGloamItem>& Items);                               // best first, empty cells last
	const FText& PieceName(FName Set, FName Base);                           // empty when that base is no piece of the set
	void RollMatched(FRandomStream& Rng, FGloamItem& Item, uint64 ClassMask, EGloamSlot Slot);   // sets Set and Base; an empty base when no set has a piece there
	bool RerollOne(FRandomStream& Rng, FGloamItem& Item, int32 Line, EGloamHeroClass ForClass);  // one line gets a new stat and value; the others stay
	float BasicBlow(EGloamSpell Basic);                                      // average blow of a combo as a multiple of its listed damage
	// Replaces the lines and the name. With a class, lines that do nothing for it are left out.
	void RollAffixes(FRandomStream& Rng, FGloamItem& Item, EGloamHeroClass ForClass = EGloamHeroClass::Count);
	void NameItem(FGloamItem& Item);
	TArray<EGloamStat> OpenLines(const FGloamItem& Item, EGloamHeroClass ForClass);          // stats that may still stand on a line of it, without skill ranks
	FGloamItem PlainItem(FName Base, int32 ItemLevel);                       // no rolls, new id; invalid for an unknown base
}
