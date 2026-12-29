// Patterns, the five steps and what they cost. Docs/DESIGN_V4.md 6.6.
#include "Rules/GloamCraft.h"

#include "GloamRules.h"
#include "Misc/Crc.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"

#define LOCTEXT_NAMESPACE "GloamCraft"

namespace GloamCraftLocal
{
	constexpr int32 TopItemLevel = 900;

	struct FStepRow
	{
		float Lines;
		int32 Filings;
		int32 Region;
		int32 Foe;
		int32 Boss;
	};

	// Step 0 first. The filings are for item level 0 and a Gilded thing.
	constexpr FStepRow Steps[GloamCraft::TopStep + 1] =
	{
		{ 0.00f,   0,  0,  0, 0 },
		{ 0.03f,  60,  4,  0, 0 },
		{ 0.06f, 120,  6,  3, 0 },
		{ 0.10f, 220,  8,  5, 0 },
		{ 0.14f, 380, 12,  8, 0 },
		{ 0.20f, 600, 16, 12, 1 },
	};

	const FStepRow& StepRow(int32 Step) { return Steps[FMath::Clamp(Step, 0, static_cast<int32>(GloamCraft::TopStep))]; }

	// What a thing has by itself is most of its worth, so it grows by less than its lines. With this share a Gilded thing at
	// the last step stands level with a fresh Storied one and stays under every Abyssal one.
	constexpr float BaseGrows = 0.2f;

	// The table of the design is for Gilded, Storied and Matched things. Moonlit ones have a line more to grow, and an Abyssal
	// one is the best there is already: they cost more.
	struct FWeight
	{
		float Filings;
		float Parts;
	};

	FWeight WeightOf(EGloamRarity Rarity)
	{
		switch (Rarity)
		{
		case EGloamRarity::Moonlit: return { 1.25f, 1.25f };
		case EGloamRarity::Abyssal: return { 1.8f, 1.5f };
		default:                    return { 1.f, 1.f };
		}
	}

	float LevelFactor(int32 ItemLevel)
	{
		return 1.f + 0.1f * static_cast<float>(FMath::Clamp(ItemLevel, 1, TopItemLevel));
	}

	// The most lines a thing of this kind can have when it is found.
	int32 MostFound(EGloamRarity Rarity)
	{
		switch (Rarity)
		{
		case EGloamRarity::Plain:   return 0;
		case EGloamRarity::Etched:  return 2;
		case EGloamRarity::Moonlit:
		case EGloamRarity::Abyssal: return 5;
		default:                    return 4;
		}
	}

	EGloamSlot SlotOf(const FGloamItem& Item)
	{
		const FGloamItemBase* Row = GloamRules::FindBase(Item.Base);
		return Row ? Row->Slot : EGloamSlot::None;
	}

	int32 Mix(int32 HeroSeed, const FGuid& Id, uint32 Salt)
	{
		return static_cast<int32>(HashCombine(GetTypeHash(HeroSeed), HashCombine(GetTypeHash(Id), Salt)));
	}

	// ---- Paying

	// Fills Need out of the hero's own kind first, then out of the others of its group, two for one, the largest heap first.
	// Parts from the regions below floor 35 count in full, but are taken last. False: there is not enough of anything.
	bool Gather(const FGloamHeroSave& Hero, EGloamPart Own, int32 Need, TMap<EGloamPart, int32>& Out, bool& bStandIns)
	{
		if (Need <= 0)
		{
			return true;
		}
		const int32 Mine = FMath::Min(GloamParts::Have(Hero, Own), Need);
		if (Mine > 0)
		{
			Out.Add(Own, Mine);
		}
		int32 Missing = Need - Mine;
		const auto IsDeep = [](EGloamPart Part)
		{
			const EGloamBiome Region = GloamParts::BiomeOf(Part);
			return Region >= EGloamBiome::Town && Region < EGloamBiome::Count;
		};
		const GloamParts::EGroup Group = GloamParts::GroupOf(Own);
		for (const bool bDeep : { false, true })
		{
			const int32 For = bDeep ? 1 : 2;
			while (Missing > 0)
			{
				EGloamPart Best = EGloamPart::None;
				int32 Most = 0;
				for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
				{
					const EGloamPart Part = static_cast<EGloamPart>(Index);
					if (Part == Own || GloamParts::GroupOf(Part) != Group || IsDeep(Part) != bDeep || Out.Contains(Part))
					{
						continue;
					}
					if (const int32 Have = GloamParts::Have(Hero, Part); Have >= For && Have > Most)
					{
						Most = Have;
						Best = Part;
					}
				}
				if (Best == EGloamPart::None)
				{
					break;
				}
				const int32 Covers = FMath::Min(Missing, Most / For);
				Out.Add(Best, Covers * For);
				Missing -= Covers;
				bStandIns = true;
			}
		}
		return Missing <= 0;
	}

	EGloamPart SpareToken(const FGloamHeroSave& Hero)
	{
		EGloamPart Best = EGloamPart::None;
		int32 Most = 0;
		for (int32 Index = 1; Index < GloamCount<EGloamPart>(); ++Index)
		{
			const EGloamPart Part = static_cast<EGloamPart>(Index);
			const int32 Have = GloamParts::GroupOf(Part) == GloamParts::EGroup::Boss ? GloamParts::Have(Hero, Part) : 0;
			if (Have > Most)
			{
				Most = Have;
				Best = Part;
			}
		}
		return Best;
	}

	void Take(FGloamHeroSave& Hero, int32 Filings) { Hero.Filings = FMath::Max(Hero.Filings - Filings, 0); }

	// ---- Patterns

	struct FRegionRow
	{
		EGloamPart Part;
		EGloamStat Stats[4];                       // the first one that this kind of thing can carry; the last fits everything
	};

	const FRegionRow* RegionRow(EGloamPart Part)
	{
		using S = EGloamStat;
		static const FRegionRow Rows[] =
		{
			{ EGloamPart::HallBrass,     { S::Armour, S::Vigor, S::Vigor, S::Vigor } },
			{ EGloamPart::KelpCord,      { S::Health, S::HealthOnKill, S::Vigor, S::Vigor } },
			{ EGloamPart::BoilerSlag,    { S::EmberPower, S::CritDamage, S::HealthOnKill, S::Vigor } },
			{ EGloamPart::ReefSplinter,  { S::CritChance, S::CritDamage, S::Reflex, S::Reflex } },
			{ EGloamPart::VaultSilver,   { S::CastSpeed, S::CooldownCut, S::DodgeRecharge, S::Reflex } },
			{ EGloamPart::ArchiveVellum, { S::Insight, S::Insight, S::Insight, S::Insight } },
			{ EGloamPart::PumpFrost,     { S::BrinePower, S::ManaRegen, S::Clarity, S::Clarity } },
			{ EGloamPart::TownSpring,    { S::CastSpeed, S::MoveSpeed, S::DodgeRecharge, S::Reflex } },
			{ EGloamPart::SleeperPearl,  { S::HealthOnKill, S::Luck, S::Health, S::Vigor } },
			{ EGloamPart::StairSalt,     { S::MoveSpeed, S::CritDamage, S::Armour, S::Vigor } },
			{ EGloamPart::Heartroot,     { S::Health, S::ManaRegen, S::CooldownCut, S::Clarity } },
			{ EGloamPart::QuayCinder,     { S::EmberPower, S::CritChance, S::MoveSpeed, S::Reflex } },
			{ EGloamPart::CourtOpal,      { S::CritDamage, S::Mana, S::Health, S::Clarity } },
			{ EGloamPart::ThornSeed,      { S::HealthOnKill, S::MoveSpeed, S::Health, S::Vigor } },
			{ EGloamPart::FerryFare,      { S::BrinePower, S::DodgeRecharge, S::Luck, S::Reflex } },
			{ EGloamPart::AbbeyClapper,   { S::ForcePower, S::Armour, S::Health, S::Vigor } },
			{ EGloamPart::MoonCoin,       { S::Luck, S::CritChance, S::MoveSpeed, S::Insight } },
			{ EGloamPart::GraveCoral,     { S::BrinePower, S::HealthOnKill, S::DodgeRecharge, S::Vigor } },
			{ EGloamPart::StormSilk,      { S::VoltPower, S::CastSpeed, S::CritChance, S::Reflex } },
			{ EGloamPart::WhiteLeaf,      { S::CooldownCut, S::ManaRegen, S::Mana, S::Clarity } },
			{ EGloamPart::RoyalWax,       { S::HealthOnKill, S::Armour, S::ManaRegen, S::Vigor } },
			{ EGloamPart::StarChain,      { S::VoltPower, S::CooldownCut, S::Armour, S::Insight } },
			{ EGloamPart::MillChar,       { S::EmberPower, S::CastSpeed, S::CritDamage, S::Insight } },
			{ EGloamPart::FenReed,        { S::ManaRegen, S::MoveSpeed, S::HealthOnKill, S::Clarity } },
			{ EGloamPart::GiantRib,       { S::ForcePower, S::CritDamage, S::Health, S::Vigor } },
			{ EGloamPart::EchoStone,      { S::CooldownCut, S::CastSpeed, S::Health, S::Insight } },
			{ EGloamPart::NeedleIce,      { S::CritChance, S::BrinePower, S::CooldownCut, S::Reflex } },
			{ EGloamPart::BlackPitch,     { S::EmberPower, S::HealthOnKill, S::Luck, S::Vigor } },
			{ EGloamPart::HourHand,       { S::DodgeRecharge, S::CooldownCut, S::CastSpeed, S::Reflex } },
			{ EGloamPart::DawnGlass,      { S::SpellPower, S::Luck, S::Mana, S::Clarity } },
			{ EGloamPart::DeltaInk,       { S::BrinePower, S::ManaRegen, S::CooldownCut, S::Insight } },
			{ EGloamPart::MineOpal,       { S::Luck, S::CritDamage, S::CastSpeed, S::Insight } },
			{ EGloamPart::CrowQuill,      { S::MoveSpeed, S::VoltPower, S::DodgeRecharge, S::Reflex } },
			{ EGloamPart::MossCog,        { S::HealthOnKill, S::Health, S::Armour, S::Vigor } },
			{ EGloamPart::RimeIncense,    { S::BrinePower, S::Mana, S::Health, S::Clarity } },
			{ EGloamPart::ThroneLace,     { S::ForcePower, S::CooldownCut, S::CritChance, S::Reflex } },
			{ EGloamPart::BaleenComb, { S::BrinePower, S::ForcePower, S::Health, S::Vigor } },
			{ EGloamPart::ReedCopper, { S::VoltPower, S::MoveSpeed, S::HealthOnKill, S::Reflex } },
			{ EGloamPart::GlassKeel, { S::DodgeRecharge, S::CritChance, S::Mana, S::Clarity } },
			{ EGloamPart::FireGlaze, { S::EmberPower, S::Armour, S::CooldownCut, S::Vigor } },
			{ EGloamPart::ScarletPollen, { S::HealthOnKill, S::BrinePower, S::SpellPower, S::Insight } },
			{ EGloamPart::LodestoneNeedle, { S::CritChance, S::VoltPower, S::ForcePower, S::Reflex } },
			{ EGloamPart::SilkBell, { S::DodgeRecharge, S::CastSpeed, S::CooldownCut, S::Clarity } },
			{ EGloamPart::PrayerWick, { S::EmberPower, S::ManaRegen, S::Health, S::Insight } },
			{ EGloamPart::DockHook, { S::Armour, S::ForcePower, S::CritDamage, S::Vigor } },
			{ EGloamPart::EelFilament, { S::VoltPower, S::CastSpeed, S::DodgeRecharge, S::Reflex } },
			{ EGloamPart::LilyPearl, { S::BrinePower, S::ManaRegen, S::HealthOnKill, S::Clarity } },
			{ EGloamPart::ShadowHand, { S::CritDamage, S::EmberPower, S::MoveSpeed, S::Insight } },
			{ EGloamPart::FoamStone, { S::Health, S::ManaRegen, S::Armour, S::Vigor } },
			{ EGloamPart::GullBead, { S::MoveSpeed, S::Luck, S::DodgeRecharge, S::Reflex } },
			{ EGloamPart::SulphurBloom, { S::EmberPower, S::CritChance, S::SpellPower, S::Clarity } },
			{ EGloamPart::SpindleBark, { S::ForcePower, S::Armour, S::HealthOnKill, S::Vigor } },
			{ EGloamPart::RubySplinter, { S::CritDamage, S::CritChance, S::EmberPower, S::Reflex } },
			{ EGloamPart::FoldedSail, { S::DodgeRecharge, S::Luck, S::Mana, S::Insight } },
			{ EGloamPart::CisternChain, { S::BrinePower, S::Health, S::Armour, S::Clarity } },
			{ EGloamPart::CoralGlass, { S::EmberPower, S::BrinePower, S::CritDamage, S::Vigor } },
			{ EGloamPart::TornBarb, { S::ForcePower, S::CritChance, S::HealthOnKill, S::Reflex } },
			{ EGloamPart::FurlingPin, { S::MoveSpeed, S::CastSpeed, S::DodgeRecharge, S::Insight } },
			{ EGloamPart::HollowSpine, { S::CritChance, S::HealthOnKill, S::CooldownCut, S::Vigor } },
			{ EGloamPart::ResinDrop, { S::Luck, S::CooldownCut, S::EmberPower, S::Clarity } },
			{ EGloamPart::ChalkFossil, { S::Armour, S::SpellPower, S::Luck, S::Insight } },
			{ EGloamPart::EclipseRing, { S::ManaRegen, S::DodgeRecharge, S::SpellPower, S::Clarity } },
			{ EGloamPart::FloatStone, { S::HealthOnKill, S::MoveSpeed, S::ForcePower, S::Vigor } },
			{ EGloamPart::IndigoPearl, { S::SpellPower, S::Mana, S::BrinePower, S::Insight } },
			{ EGloamPart::SteelGrass, { S::CritDamage, S::ForcePower, S::DodgeRecharge, S::Reflex } },
			{ EGloamPart::FrostRivet, { S::BrinePower, S::Armour, S::CooldownCut, S::Vigor } },
			{ EGloamPart::ShellTrumpet, { S::CastSpeed, S::ManaRegen, S::BrinePower, S::Clarity } },
			{ EGloamPart::SerratedTooth, { S::CritChance, S::CritDamage, S::HealthOnKill, S::Vigor } },
			{ EGloamPart::OysterLock, { S::Luck, S::Armour, S::Health, S::Insight } },
			{ EGloamPart::StormWire, { S::VoltPower, S::CritDamage, S::CastSpeed, S::Reflex } },
			{ EGloamPart::CometTail, { S::SpellPower, S::EmberPower, S::ManaRegen, S::Insight } },
			{ EGloamPart::AnchorSeal, { S::ForcePower, S::Health, S::DodgeRecharge, S::Clarity } },
		};
		for (const FRegionRow& Row : Rows)
		{
			if (Row.Part == Part) { return &Row; }
		}
		return nullptr;
	}

	const FGloamSetInfo* SetOf(const GloamCraft::FPattern& Pattern)
	{
		const FGloamSetInfo* Row = Pattern.Rarity == EGloamRarity::Matched ? GloamRules::FindSet(Pattern.Set) : nullptr;
		return Row && Row->Pieces.Contains(Pattern.Base) ? Row : nullptr;
	}

	FName SetNote(FName Set) { return FName(*(TEXT("Craft.Set.") + Set.ToString())); }

	bool HoldsPiece(const FGloamHeroSave& Hero, FName Set)
	{
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
		{
			if (Pair.Value.IsValid() && Pair.Value.Set == Set) { return true; }
		}
		return Hero.Pack.ContainsByPredicate([Set](const FGloamItem& Item) { return Item.IsValid() && Item.Set == Set; });
	}
}

// ---------------------------------------------------------------- What the steps do

float GloamCraft::LineScale(const FGloamItem& Item)
{
	return 1.f + GloamCraftLocal::StepRow(Item.Step).Lines;
}

float GloamCraft::BaseScale(const FGloamItem& Item)
{
	return 1.f + GloamCraftLocal::StepRow(Item.Step).Lines * GloamCraftLocal::BaseGrows;
}

FGloamAffix GloamCraft::Shown(const FGloamItem& Item, const FGloamAffix& Line)
{
	FGloamAffix Grown = Line;
	// Whole skill ranks cannot grow by a fifth. Everything else is rounded like a rolled line, so that what is read is what counts.
	if (Item.Step > 0 && Line.Stat < EGloamStat::Count && Line.Stat != EGloamStat::SpellRanks)
	{
		const float Value = Line.Value * LineScale(Item);
		Grown.Value = GloamRulesInner::Affix(Line.Stat).bPercent ? FMath::RoundToFloat(Value * 1000.f) / 1000.f : FMath::RoundToFloat(Value);
	}
	return Grown;
}

TArray<FGloamAffix> GloamCraft::Lines(const FGloamItem& Item)
{
	TArray<FGloamAffix> Grown;
	Grown.Reserve(Item.Affixes.Num());
	for (const FGloamAffix& Line : Item.Affixes)
	{
		Grown.Add(Shown(Item, Line));
	}
	return Grown;
}

FGloamPowerMask GloamCraft::PowerBits(const FGloamItem& Item)
{
	FGloamPowerMask Bits;
	for (const EGloamPower Power : { Item.Power, Item.LentPower })
	{
		if (Power > EGloamPower::None && Power < EGloamPower::Count && PowerShare(Item, Power) > 0.f)
		{
			Bits.Add(Power);
		}
	}
	return Bits;
}

float GloamCraft::PowerShare(const FGloamItem& Item, EGloamPower Power)
{
	if (!Item.IsValid() || Power == EGloamPower::None || Power >= EGloamPower::Count)
	{
		return 0.f;
	}
	if (Item.Power == Power)
	{
		return Item.Step >= TopStep ? StrongShare : 1.f;
	}
	return Item.LentPower == Power && Item.Step >= TopStep ? LentShare : 0.f;
}

float GloamCraft::PowerShare(const FGloamHeroSave& Hero, EGloamPower Power)
{
	float Best = 0.f;
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		Best = FMath::Max(Best, PowerShare(Pair.Value, Power));
	}
	return Best > 0.f ? Best : GloamHarbour::HungPowerShare(Hero, Power);     // what hangs in the museum
}

FText GloamCraft::PowerTitle(const FGloamItem& Item, EGloamPower Power)
{
	const FText Name = GloamRules::PowerName(Power);
	const float Share = PowerShare(Item, Power);
	return Share > 1.f ? FText::Format(LOCTEXT("PowerMore", "{0}, {1}% stronger"), Name, FMath::RoundToInt32((Share - 1.f) * 100.f))
		: Share > 0.f && Share < 1.f ? FText::Format(LOCTEXT("PowerLent", "Borrowed: {0}, at {1}%"), Name, FMath::RoundToInt32(Share * 100.f)) : Name;
}

float GloamCraft::SkillShare(float Share)
{
	// Such a power is worth about a quarter of its skill.
	return Share > 0.f ? 1.f + 0.25f * (Share - 1.f) : 1.f;
}

int32 GloamCraft::HowMany(int32 Full, float Share)
{
	return Share > 0.f && Full > 0 ? FMath::Max(FMath::CeilToInt32(static_cast<float>(Full) * Share - 0.01f), 1) : 0;
}

int32 GloamCraft::SetCount(const FGloamItem& Item)
{
	return Item.Rarity == EGloamRarity::Matched && Item.Step >= TopStep ? 2 : 1;
}

int32 GloamCraft::MorePieces(const FGloamHeroSave& Hero, FName Set)
{
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		if (Pair.Value.IsValid() && Pair.Value.Set == Set && SetCount(Pair.Value) > 1)
		{
			return 1;
		}
	}
	return 0;
}

int32 GloamCraft::LinesFor(const FGloamItem& Item, int32 Had, int32 Count)
{
	const int32 Own = Item.Step >= LineStep ? 1 : 0;
	return Had > GloamCraftLocal::MostFound(Item.Rarity) + Own ? Had : Count + Own;      // a pattern may have given one more than can be found
}

void GloamCraft::MarkName(FGloamItem& Item)
{
	// Off with an old mark first: a space, a plus and nothing but digits behind it.
	int32 Plus = INDEX_NONE;
	if (Item.Name.FindLastChar(TEXT('+'), Plus) && Plus > 0 && Plus + 1 < Item.Name.Len() && Item.Name[Plus - 1] == TEXT(' '))
	{
		bool bDigits = true;
		for (int32 At = Plus + 1; At < Item.Name.Len(); ++At)
		{
			bDigits &= FChar::IsDigit(Item.Name[At]);
		}
		if (bDigits)
		{
			Item.Name.LeftInline(Plus - 1);
		}
	}
	if (Item.Step > 0 && !Item.Name.IsEmpty())
	{
		Item.Name += FString::Printf(TEXT(" +%d"), FMath::Clamp(Item.Step, 1, static_cast<int32>(TopStep)));
	}
}

void GloamCraft::RepairItem(FGloamItem& Item)
{
	Item.Step = MayImprove(Item) ? FMath::Clamp(Item.Step, 0, static_cast<int32>(TopStep)) : 0;
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	const auto Fits = [&Item, Base](EGloamPower Power)
	{
		const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(Power);
		return Power > EGloamPower::None && Power < EGloamPower::Count && Base && (Row.Slots & GloamRulesInner::SlotBit(Base->Slot)) != 0
			&& (Row.ClassMask & Base->ClassMask) != 0;
	};
	if (Item.Rarity != EGloamRarity::Gilded || Item.Step < TopStep)
	{
		Item.LentPower = EGloamPower::None;
	}
	else if (!Fits(Item.LentPower))
	{
		// Paid for and lost, or unknown to this version: the first one of its place that somebody who wears it can use.
		Item.LentPower = EGloamPower::None;
		for (int32 Index = 1; Index < GloamCount<EGloamPower>() && Item.LentPower == EGloamPower::None; ++Index)
		{
			Item.LentPower = Fits(static_cast<EGloamPower>(Index)) ? static_cast<EGloamPower>(Index) : EGloamPower::None;
		}
	}
	MarkName(Item);
}

float GloamCraft::Worth(const FGloamItem& Item)
{
	if (!Item.IsValid())
	{
		return 0.f;
	}
	// The weights: what a thing has by itself is worth about twelve common lines, a power two, a piece toward a set one and a half.
	float Sum = 12.f * GloamRules::RarityStrength(Item.Rarity) * BaseScale(Item);
	for (const FGloamAffix& Line : Item.Affixes)
	{
		float Low = 0.f;
		float High = 0.f;
		GloamRulesInner::AffixRange(Line.Stat, Item.ItemLevel, Low, High);
		const float Middle = (Low + High) * 0.5f;
		Sum += Line.Stat == EGloamStat::SpellRanks ? 1.75f : Middle > 0.f ? Line.Value * LineScale(Item) / Middle : 0.f;
	}
	Sum += 2.f * (PowerShare(Item, Item.Power) + PowerShare(Item, Item.LentPower));
	Sum += Item.Power == EGloamPower::None && GloamArmoury::NameOf(Item) ? 2.f : 0.f;       // a named thing does its one thing in the place of a power
	Sum += Item.Rarity == EGloamRarity::Matched ? 1.5f * static_cast<float>(SetCount(Item)) : 0.f;
	return Sum;
}

// ---------------------------------------------------------------- Improving

const FGloamItem* GloamCraft::ItemAt(const FGloamHeroSave& Hero, int32 Place)
{
	const FGloamItem* Found = nullptr;
	if (Place >= WornFrom)
	{
		const int32 Slot = Place - WornFrom;
		Found = Slot > 0 && Slot < GloamCount<EGloamSlot>() ? Hero.Worn.Find(static_cast<EGloamSlot>(Slot)) : nullptr;
	}
	else if (Hero.Pack.IsValidIndex(Place))
	{
		Found = &Hero.Pack[Place];
	}
	return Found && Found->IsValid() ? Found : nullptr;
}

bool GloamCraft::MayImprove(const FGloamItem& Item)
{
	return Item.IsValid() && Item.Rarity < EGloamRarity::Count && GloamRarityRank(Item.Rarity) >= GloamRarityRank(EGloamRarity::Gilded)
		&& GloamRules::FindBase(Item.Base) != nullptr;
}

EGloamPart GloamCraft::RegionPartOf(const FGloamItem& Item)
{
	switch (GloamCraftLocal::SlotOf(Item))
	{
	case EGloamSlot::Weapon:  return EGloamPart::BoilerSlag;
	case EGloamSlot::Offhand: return EGloamPart::ArchiveVellum;
	case EGloamSlot::Helmet:  return EGloamPart::VaultSilver;
	case EGloamSlot::Gloves:  return EGloamPart::ReefSplinter;
	case EGloamSlot::Boots:   return EGloamPart::KelpCord;
	case EGloamSlot::Amulet:  return EGloamPart::PumpFrost;
	default:                  return EGloamPart::HallBrass;       // chest and rings
	}
}

EGloamPart GloamCraft::FoePartOf(const FGloamItem& Item)
{
	switch (GloamCraftLocal::SlotOf(Item))
	{
	case EGloamSlot::Weapon:  return EGloamPart::BoarTusk;
	case EGloamSlot::Helmet:
	case EGloamSlot::Amulet:  return EGloamPart::MothWax;
	case EGloamSlot::Chest:   return EGloamPart::ShellPlate;
	case EGloamSlot::Gloves:  return EGloamPart::EelNerve;
	case EGloamSlot::Boots:   return EGloamPart::Quill;
	default:                  return EGloamPart::ToothedWheel;    // off-hand and rings
	}
}

GloamCraft::FBill GloamCraft::Price(const FGloamItem& Item, int32 ToStep, int32 PartsLess)
{
	FBill Bill;
	if (!MayImprove(Item) || ToStep < 1 || ToStep > TopStep)
	{
		return Bill;
	}
	const GloamCraftLocal::FStepRow& Row = GloamCraftLocal::StepRow(ToStep);
	const GloamCraftLocal::FWeight Weight = GloamCraftLocal::WeightOf(Item.Rarity);
	const auto Count = [&Weight, PartsLess](int32 Plain) { return Plain > 0 ? FMath::Max(FMath::RoundToInt32(Plain * Weight.Parts) - FMath::Max(PartsLess, 0), 1) : 0; };
	Bill.Filings = FMath::RoundToInt32(Row.Filings * Weight.Filings * GloamCraftLocal::LevelFactor(Item.ItemLevel));
	Bill.Parts.Add(RegionPartOf(Item), Count(Row.Region));
	if (Row.Foe > 0)
	{
		Bill.Parts.Add(FoePartOf(Item), Count(Row.Foe));
	}
	if (Row.Boss > 0)
	{
		Bill.Parts.Add(EGloamPart::MeridianEye, Row.Boss);        // stands for the token of any boss, see BillFor
	}
	return Bill;
}

GloamCraft::FBill GloamCraft::BillFor(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	const FBill Own = Price(Item, Item.Step + 1, GloamErrands::PartsLess(Hero));
	FBill Bill;
	Bill.Filings = Own.Filings;
	for (const TPair<EGloamPart, int32>& Pair : Own.Parts)
	{
		if (GloamParts::GroupOf(Pair.Key) == GloamParts::EGroup::Boss)
		{
			const EGloamPart Token = GloamCraftLocal::SpareToken(Hero);
			Bill.Parts.Add(Token != EGloamPart::None ? Token : Pair.Key, Pair.Value);
			continue;
		}
		TMap<EGloamPart, int32> Heap;
		bool bOthers = false;
		if (GloamCraftLocal::Gather(Hero, Pair.Key, Pair.Value, Heap, bOthers))
		{
			Bill.Parts.Append(Heap);
			Bill.bStandIns |= bOthers;
		}
		else
		{
			Bill.Parts.Add(Pair.Key, Pair.Value);                  // not enough: then its own kind is what one should look for
		}
	}
	return Bill;
}

bool GloamCraft::CanPay(const FGloamHeroSave& Hero, const FBill& Bill)
{
	if (Hero.Filings < Bill.Filings)
	{
		return false;
	}
	for (const TPair<EGloamPart, int32>& Pair : Bill.Parts)
	{
		if (GloamParts::Have(Hero, Pair.Key) < Pair.Value)
		{
			return false;
		}
	}
	return true;
}

TArray<FGloamAffix> GloamCraft::LineChoices(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	// They hang on the thing and the hero only: neither filings spent elsewhere nor loading again brings others.
	TArray<FGloamAffix> Offers;
	FRandomStream Rng(GloamCraftLocal::Mix(Hero.HeroSeed, Item.Id, 0x4C696E65u));
	TArray<EGloamStat> Open = GloamRulesInner::OpenLines(Item, Hero.HeroClass);
	const float Least = Item.Rarity == EGloamRarity::Abyssal ? 0.65f : 0.35f;
	while (Offers.Num() < ChoiceCount && Open.Num() > 0)
	{
		const int32 Pick = Rng.RandHelper(Open.Num());
		FGloamAffix& Line = Offers.AddDefaulted_GetRef();
		Line.Stat = Open[Pick];
		Line.Value = GloamRulesInner::AffixAt(Line.Stat, Item.ItemLevel, FMath::Lerp(Least, 1.f, Rng.GetFraction()));
		Open.RemoveAt(Pick);
	}
	return Offers;
}

TArray<EGloamPower> GloamCraft::PowerChoices(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	TArray<EGloamPower> Open;
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	if (!Base || Item.Rarity != EGloamRarity::Gilded)
	{
		return Open;
	}
	const uint64 Mine = GloamRulesInner::ClassBit(Hero.HeroClass);
	const uint64 Wearers = (Base->ClassMask & Mine) != 0 ? Mine : Base->ClassMask;       // made ready for another hero
	for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
	{
		const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(static_cast<EGloamPower>(Index));
		if ((Row.Slots & GloamRulesInner::SlotBit(Base->Slot)) != 0 && (Row.ClassMask & Wearers) != 0)
		{
			Open.Add(static_cast<EGloamPower>(Index));
		}
	}
	FRandomStream Rng(GloamCraftLocal::Mix(Hero.HeroSeed, Item.Id, 0x4C656E74u));
	while (Open.Num() > ChoiceCount)
	{
		Open.RemoveAt(Rng.RandHelper(Open.Num()));
	}
	return Open;
}

int32 GloamCraft::ChoicesFor(const FGloamHeroSave& Hero, const FGloamItem& Item)
{
	return Item.Step + 1 == LineStep ? LineChoices(Hero, Item).Num() : Item.Step + 1 == TopStep ? PowerChoices(Hero, Item).Num() : 0;
}

FGloamItem GloamCraft::Improved(const FGloamHeroSave& Hero, const FGloamItem& Item, int32 Choice)
{
	FGloamItem Better = Item;
	if (!MayImprove(Item) || Item.Step >= TopStep)
	{
		return Better;
	}
	Better.Step = FMath::Max(Item.Step, 0) + 1;
	if (Better.Step == LineStep)
	{
		const TArray<FGloamAffix> Offers = LineChoices(Hero, Item);
		if (Offers.IsValidIndex(Choice))
		{
			Better.Affixes.Add(Offers[Choice]);                    // last, where the eye looks for it
		}
	}
	else if (Better.Step == TopStep && Item.Rarity == EGloamRarity::Gilded)
	{
		const TArray<EGloamPower> Offers = PowerChoices(Hero, Item);
		Better.LentPower = Offers.IsValidIndex(Choice) ? Offers[Choice] : EGloamPower::None;
	}
	else if (Better.Step == TopStep && Item.Rarity == EGloamRarity::Moonlit)
	{
		// No power and no set to grow: its weakest line becomes as good as such a line can be.
		FGloamAffix* Weakest = nullptr;
		float Least = 2.f;
		for (FGloamAffix& Line : Better.Affixes)
		{
			const float Part = Line.Stat == EGloamStat::SpellRanks ? 2.f : GloamRulesInner::AffixPart(Line.Stat, Item.ItemLevel, Line.Value);
			if (Part < Least)
			{
				Least = Part;
				Weakest = &Line;
			}
		}
		if (Weakest)
		{
			Weakest->Value = GloamRulesInner::AffixAt(Weakest->Stat, Item.ItemLevel, 1.f);
		}
	}
	MarkName(Better);
	return Better;
}

bool GloamCraft::Improve(FGloamHeroSave& Hero, int32 Place, int32 Choice)
{
	const FGloamItem* Item = ItemAt(Hero, Place);
	if (!Item || !MayImprove(*Item) || Item->Step >= TopStep)
	{
		return false;
	}
	const int32 Offers = ChoicesFor(Hero, *Item);
	const FBill Bill = BillFor(Hero, *Item);
	if ((Offers > 0 && (Choice < 0 || Choice >= Offers)) || !CanPay(Hero, Bill))
	{
		return false;
	}
	FGloamItem Better = Improved(Hero, *Item, Choice);
	if (!GloamParts::Pay(Hero, Bill.Parts))
	{
		return false;
	}
	GloamCraftLocal::Take(Hero, Bill.Filings);
	Better.bSeen = true;
	if (Place >= WornFrom)
	{
		Hero.Worn.Add(static_cast<EGloamSlot>(Place - WornFrom), MoveTemp(Better));
	}
	else
	{
		Hero.Pack[Place] = MoveTemp(Better);
	}
	return true;
}

FText GloamCraft::StepBlurb(const FGloamItem& Item, int32 Step)
{
	const FText Grow = FText::Format(LOCTEXT("StepLines", "All its lines are {0}% stronger."), FMath::RoundToInt32(GloamCraftLocal::StepRow(Step).Lines * 100.f));
	if (Step == LineStep)
	{
		return FText::Format(LOCTEXT("StepThree", "{0} One more line of your choice."), Grow);
	}
	if (Step != TopStep)
	{
		return Grow;
	}
	switch (Item.Rarity)
	{
	case EGloamRarity::Gilded:
		return FText::Format(LOCTEXT("StepGilded", "{0} It borrows a power of your choice, at {1}%."), Grow, FMath::RoundToInt32(LentShare * 100.f));
	case EGloamRarity::Moonlit:
		return FText::Format(LOCTEXT("StepMoonlit", "{0} Its weakest line becomes as good as it can be."), Grow);
	case EGloamRarity::Matched:
		return FText::Format(LOCTEXT("StepMatched", "{0} It counts as two pieces of its set, once for each set."), Grow);
	default:
		return FText::Format(LOCTEXT("StepStoried", "{0} Its power is {1}% stronger."), Grow, FMath::RoundToInt32((StrongShare - 1.f) * 100.f));
	}
}

// ---------------------------------------------------------------- Salvage

GloamCraft::FBill GloamCraft::Returns(const FGloamItem& Item)
{
	FBill Back;
	int32 Region = 0;
	int32 Foe = 0;
	for (int32 Step = 1; Step <= FMath::Min(Item.Step, static_cast<int32>(TopStep)); ++Step)
	{
		const FBill One = Price(Item, Step);
		Region += One.Parts.FindRef(RegionPartOf(Item));
		Foe += One.Parts.FindRef(FoePartOf(Item));
	}
	if (Region / 2 > 0) { Back.Parts.Add(RegionPartOf(Item), Region / 2); }
	if (Foe / 2 > 0) { Back.Parts.Add(FoePartOf(Item), Foe / 2); }
	return Back;
}

void GloamCraft::GiveBack(FGloamHeroSave& Hero, const FGloamItem& Item)
{
	const FBill Back = Returns(Item);
	for (const TPair<EGloamPart, int32>& Pair : Back.Parts)
	{
		GloamParts::Add(Hero, Pair.Key, Pair.Value);
	}
}

// ---------------------------------------------------------------- Making

int32 GloamCraft::MadeLevel(const FGloamHeroSave& Hero)
{
	return FMath::Clamp(FMath::Min(Hero.Level + 2, Hero.DeepestFloor), 1, GloamCraftLocal::TopItemLevel);
}

GloamCraft::FBill GloamCraft::Price(const FGloamHeroSave& Hero, const FPattern& Pattern)
{
	FBill Bill;
	int32 Filings = 0;
	int32 Region = 0;
	int32 Foe = 0;
	switch (Pattern.Rarity)
	{
	case EGloamRarity::Etched:  Filings = 40;  Region = 4;  Foe = 2; break;
	case EGloamRarity::Gilded:  Filings = 150; Region = 8;  Foe = 5; break;
	case EGloamRarity::Matched: Filings = 400; Region = 14; Foe = 9; break;
	default: return Bill;
	}
	Bill.Filings = FMath::RoundToInt32(Filings * GloamCraftLocal::LevelFactor(MadeLevel(Hero)));
	Bill.Parts.Add(Pattern.Region, Region);
	Bill.Parts.Add(Pattern.Foe, Foe);
	return Bill;
}

bool GloamCraft::MayMake(const FGloamHeroSave& Hero, const FPattern& Pattern, FText* OutWhy)
{
	const auto No = [OutWhy](const FText& Why)
	{
		if (OutWhy) { *OutWhy = Why; }
		return false;
	};
	const FGloamItemBase* Base = GloamRules::FindBase(Pattern.Base);
	const bool bKind = Pattern.Rarity == EGloamRarity::Etched || Pattern.Rarity == EGloamRarity::Gilded || Pattern.Rarity == EGloamRarity::Matched;
	if (!Base || !Base->ForClass(Hero.HeroClass) || !bKind)
	{
		return No(LOCTEXT("WhyKind", "That cannot be made for you."));
	}
	if (Pattern.Rarity == EGloamRarity::Matched)
	{
		const FGloamSetInfo* Set = GloamCraftLocal::SetOf(Pattern);
		if (!Set || (Set->ClassMask & GloamRulesInner::ClassBit(Hero.HeroClass)) == 0)
		{
			return No(LOCTEXT("WhyPiece", "No set has such a piece."));
		}
		if (!KnowsSet(Hero, Pattern.Set))
		{
			return No(LOCTEXT("WhySet", "Find one piece of this set first."));
		}
	}
	if (GloamParts::GroupOf(Pattern.Region) != GloamParts::EGroup::Region || GloamParts::GroupOf(Pattern.Foe) != GloamParts::EGroup::Foe)
	{
		return No(LOCTEXT("WhyParts", "It needs one part of a region and one of a foe."));
	}
	if (!Hero.Pack.ContainsByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); }))
	{
		return No(LOCTEXT("WhyRoom", "The satchel is full."));
	}
	const FBill Bill = Price(Hero, Pattern);
	for (const EGloamPart Part : { Pattern.Region, Pattern.Foe })
	{
		if (const int32 Short = Bill.Parts.FindRef(Part) - GloamParts::Have(Hero, Part); Short > 0)
		{
			return No(FText::Format(LOCTEXT("WhyPart", "{0} more {1} needed."), Short, GloamParts::Name(Part)));
		}
	}
	if (Hero.Filings < Bill.Filings)
	{
		return No(FText::Format(LOCTEXT("WhyFilings", "It costs {0} filings."), GloamRules::ShortNumber(Bill.Filings)));
	}
	return true;
}

FGloamItem GloamCraft::Make(FGloamHeroSave& Hero, const FPattern& Pattern)
{
	if (!MayMake(Hero, Pattern))
	{
		return FGloamItem();
	}
	const FGloamItemBase& Base = *GloamRules::FindBase(Pattern.Base);
	const FBill Bill = Price(Hero, Pattern);

	// The roll follows from the hero, the pattern, the purse, the bag and the kills. Loading again gives the same piece again.
	// The name goes in by its letters: the hash of an FName is another one in every run of the game.
	uint32 Seed = HashCombine(GetTypeHash(Hero.HeroSeed), HashCombine(GetTypeHash(Hero.Filings), GetTypeHash(Hero.Kills)));
	Seed = HashCombine(Seed, FCrc::StrCrc32(*Pattern.Base.ToString().ToLower()));
	Seed = HashCombine(Seed, static_cast<uint32>(GloamIndex(Pattern.Rarity) * 10000 + GloamIndex(Pattern.Region) * 100 + GloamIndex(Pattern.Foe)));
	Seed = HashCombine(Seed, static_cast<uint32>(GloamParts::Have(Hero, Pattern.Region) * 1000 + GloamParts::Have(Hero, Pattern.Foe)));
	FRandomStream Rng(static_cast<int32>(Seed));

	if (!GloamParts::Pay(Hero, Bill.Parts))
	{
		return FGloamItem();
	}
	GloamCraftLocal::Take(Hero, Bill.Filings);

	FGloamItem Made;
	const uint32 IdA = Rng.GetUnsignedInt();
	const uint32 IdB = Rng.GetUnsignedInt();
	const uint32 IdC = Rng.GetUnsignedInt();
	const uint32 IdD = Rng.GetUnsignedInt() | 1u;                  // never all zero
	Made.Id = FGuid(IdA, IdB, IdC, IdD);
	Made.Base = Base.Id;
	Made.Rarity = Pattern.Rarity;
	Made.Set = Pattern.Rarity == EGloamRarity::Matched ? Pattern.Set : NAME_None;
	Made.ItemLevel = MadeLevel(Hero);

	int32 Count = Pattern.Rarity == EGloamRarity::Etched ? Rng.RandRange(1, 2) : Pattern.Rarity == EGloamRarity::Gilded ? Rng.RandRange(3, 4) : 4;
	Count += Rng.GetFraction() < GloamErrands::OneMoreLine(Hero) ? 1 : 0;

	const auto Roll = [&Rng, &Made](EGloamStat Stat)
	{
		FGloamAffix& Line = Made.Affixes.AddDefaulted_GetRef();
		Line.Stat = Stat;
		Line.Value = GloamRulesInner::AffixAt(Stat, Made.ItemLevel, Rng.GetFraction());
	};
	if (const EGloamStat Sure = SureStat(Pattern.Base, Pattern.Region, Hero.HeroClass); Sure != EGloamStat::Count)
	{
		Roll(Sure);
	}
	bool bRanksOpen = Pattern.Rarity != EGloamRarity::Etched && (GloamRulesInner::Affix(EGloamStat::SpellRanks).Slots & GloamRulesInner::SlotBit(Base.Slot)) != 0;
	const TArray<EGloamStat>& Liked = LeansTo(Pattern.Foe);
	TArray<EGloamStat> Open = GloamRulesInner::OpenLines(Made, Hero.HeroClass);
	while (Made.Affixes.Num() < Count)
	{
		if (bRanksOpen && Rng.RandHelper(12) == 0)                   // as often as on what is found
		{
			bRanksOpen = false;
			Roll(EGloamStat::SpellRanks);
			continue;
		}
		if (Open.Num() == 0)
		{
			break;
		}
		int32 Whole = 0;
		for (const EGloamStat Stat : Open) { Whole += Liked.Contains(Stat) ? 3 : 1; }
		int32 Ball = Rng.RandHelper(Whole);
		int32 Pick = 0;
		for (; Pick < Open.Num() - 1; ++Pick)
		{
			Ball -= Liked.Contains(Open[Pick]) ? 3 : 1;
			if (Ball < 0) { break; }
		}
		Roll(Open[Pick]);
		Open.RemoveAt(Pick);
	}
	Made.Affixes.StableSort([](const FGloamAffix& A, const FGloamAffix& B) { return A.Stat < B.Stat; });
	GloamRulesInner::NameItem(Made);

	const int32 Cell = Hero.Pack.IndexOfByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); });
	Hero.Pack[Cell] = Made;                                          // MayMake has seen the room
	NoteSet(Hero, Made);
	return Made;
}

EGloamStat GloamCraft::SureStat(FName BaseId, EGloamPart Region, EGloamHeroClass ForClass)
{
	const FGloamItemBase* Base = GloamRules::FindBase(BaseId);
	const GloamCraftLocal::FRegionRow* Row = GloamCraftLocal::RegionRow(Region);
	if (!Base || !Row)
	{
		return EGloamStat::Count;
	}
	// The thing may have that stat by itself already, as armour has armour: then it has it twice. No find can do that.
	const bool bNoRefill = ForClass == EGloamHeroClass::Bellwarden || ForClass == EGloamHeroClass::Wickblade;
	for (const EGloamStat Stat : Row->Stats)
	{
		if ((GloamRulesInner::Affix(Stat).Slots & GloamRulesInner::SlotBit(Base->Slot)) != 0 && !(bNoRefill && Stat == EGloamStat::ManaRegen))
		{
			return Stat;
		}
	}
	return EGloamStat::Count;
}

const TArray<EGloamStat>& GloamCraft::LeansTo(EGloamPart Foe)
{
	using S = EGloamStat;
	static const TArray<EGloamStat> None;
	static const TArray<EGloamStat> Shell = { S::Armour, S::Health };
	static const TArray<EGloamStat> Nerve = { S::VoltPower, S::CastSpeed };
	static const TArray<EGloamStat> Wax = { S::EmberPower, S::Mana, S::ManaRegen };
	static const TArray<EGloamStat> Quill = { S::MoveSpeed, S::DodgeRecharge, S::Reflex };
	static const TArray<EGloamStat> Tusk = { S::SpellPower, S::CritDamage };
	static const TArray<EGloamStat> Wheel = { S::CooldownCut, S::ForcePower };
	switch (Foe)
	{
	case EGloamPart::ShellPlate:   return Shell;
	case EGloamPart::EelNerve:     return Nerve;
	case EGloamPart::MothWax:      return Wax;
	case EGloamPart::Quill:        return Quill;
	case EGloamPart::BoarTusk:     return Tusk;
	case EGloamPart::ToothedWheel: return Wheel;
	default:                       return None;
	}
}

TArray<FName> GloamCraft::BasesFor(EGloamHeroClass Who, EGloamSlot Slot)
{
	TArray<FName> Found;
	for (const FGloamItemBase& Base : GloamRules::ItemBases())
	{
		if (Slot != EGloamSlot::None && Base.ForClass(Who) && GloamRulesInner::SlotBit(Base.Slot) == GloamRulesInner::SlotBit(Slot))
		{
			Found.Add(Base.Id);
		}
	}
	return Found;
}

bool GloamCraft::KnowsSet(const FGloamHeroSave& Hero, FName Set)
{
	return GloamRules::FindSet(Set) && (Hero.Goals.FindRef(GloamCraftLocal::SetNote(Set)) > 0 || GloamCraftLocal::HoldsPiece(Hero, Set));
}

void GloamCraft::NoteSet(FGloamHeroSave& Hero, const FGloamItem& Item)
{
	if (Item.IsValid() && Item.Rarity == EGloamRarity::Matched && GloamRules::FindSet(Item.Set))
	{
		Hero.Goals.Add(GloamCraftLocal::SetNote(Item.Set), 1);
	}
}

void GloamCraft::Repair(FGloamHeroSave& Hero)
{
	// Heroes of earlier versions know the sets of what they carry.
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		NoteSet(Hero, Pair.Value);
	}
	for (const FGloamItem& Item : Hero.Pack)
	{
		NoteSet(Hero, Item);
	}
}

#undef LOCTEXT_NAMESPACE
