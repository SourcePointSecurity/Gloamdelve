// Formulas, the hero sheet and item rolls. Numbers come from Docs/DESIGN.md sections 2, 5 and 6, DESIGN_V2.md and DESIGN_V3.md.
#include "GloamRules.h"
#include "Rules/GloamStarSigns.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamReach.h"
#include "Rules/GloamLife.h"

#include "Misc/ScopeExit.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamArsenal.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamForge.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamHarbour.h"


#define LOCTEXT_NAMESPACE "GloamRules"

namespace GloamRulesLocal
{
	constexpr int32 TopLevel = 900;          // beyond this, boss health no longer fits a float
	constexpr int32 LastStepLevel = 60;      // affixes with a plain step stop growing here
	constexpr float MaxGearRanks = 5.f;

	double Steps(int32 Level)
	{
		return static_cast<double>(FMath::Clamp(Level, 1, TopLevel) - 1);
	}

	float LevelFactor(const FGloamItem& Item)
	{
		return 1.f + 0.1f * static_cast<float>(FMath::Clamp(Item.ItemLevel, 1, TopLevel));
	}

	int32 ByRarity(EGloamRarity Rarity, int32 Plain, int32 Etched, int32 Gilded, int32 Storied, int32 Matched)
	{
		switch (Rarity)
		{
		case EGloamRarity::Etched:  return Etched;
		case EGloamRarity::Gilded:  return Gilded;
		case EGloamRarity::Storied: return Storied;
		case EGloamRarity::Matched: return Matched;
		case EGloamRarity::Moonlit: return (Gilded + Storied) / 2;
		case EGloamRarity::Abyssal: return Matched * 9 / 5;
		default:                    return Plain;
		}
	}

	// The rarest things never roll a poor value.
	float LeastPart(EGloamRarity Rarity)
	{
		return Rarity == EGloamRarity::Abyssal ? 0.65f : (Rarity == EGloamRarity::Moonlit ? 0.35f : 0.f);
	}

	FGuid RollId(FRandomStream& Rng)
	{
		const uint32 A = Rng.GetUnsignedInt();
		const uint32 B = Rng.GetUnsignedInt();
		const uint32 C = Rng.GetUnsignedInt();
		const uint32 D = Rng.GetUnsignedInt() | 1u;   // never all zero
		return FGuid(A, B, C, D);
	}

	using FStatList = TArray<EGloamStat, TInlineAllocator<32>>;

	// Stats that may stand on a line of this item: not on its base, not on another line than Skip, and of use to a wearer.
	// Spell ranks are left out: they have a chance of their own.
	FStatList OpenStats(const FGloamItem& Item, const FGloamItemBase& Base, EGloamHeroClass ForClass, int32 Skip)
	{
		using namespace GloamRulesInner;
		const uint32 Bit = SlotBit(Base.Slot);
		uint64 Wearers = Base.ClassMask & (ForClass < EGloamHeroClass::Count ? ClassBit(ForClass) : ~0ull);
		Wearers = Wearers != 0 ? Wearers : Base.ClassMask;      // reforged by somebody who cannot wear it
		constexpr uint64 NoRefill = ClassBit(EGloamHeroClass::Bellwarden) | ClassBit(EGloamHeroClass::Wickblade);
		const bool bNoRegen = (Wearers & ~NoRefill) == 0;       // Pressure and Flow never come back by themselves
		FStatList Open;
		for (int32 Index = 0; Index < GloamCount<EGloamStat>(); ++Index)
		{
			const EGloamStat Stat = static_cast<EGloamStat>(Index);
			if (Stat == EGloamStat::SpellRanks || (Affix(Stat).Slots & Bit) == 0 || (bNoRegen && Stat == EGloamStat::ManaRegen)
				|| Base.Stats.ContainsByPredicate([Stat](const FGloamAffix& Line) { return Line.Stat == Stat; }))
			{
				continue;
			}
			bool bTaken = false;
			for (int32 Line = 0; Line < Item.Affixes.Num(); ++Line)
			{
				bTaken |= Line != Skip && Item.Affixes[Line].Stat == Stat;
			}
			if (!bTaken)
			{
				Open.Add(Stat);
			}
		}
		return Open;
	}

	constexpr int32 RanksOdds = 12;          // one line in twelve gives spell ranks, on Gilded items and better

	void Sum(FGloamSheet& Sheet, const TArray<FGloamAffix>& Lines)
	{
		for (const FGloamAffix& Line : Lines)
		{
			const int32 Index = GloamIndex(Line.Stat);
			if (Index >= 0 && Index < GloamCount<EGloamStat>() && FMath::IsFinite(Line.Value))
			{
				Sheet.Totals[Index] += Line.Value;
			}
		}
	}
}

// ---------------------------------------------------------------- Scaling

// The middle floors were a walk: the self-player, slow and blind to half of the marks, lost less than one life a floor on floors 4 to 24 and never
// drank a tonic, while floor 60 and below cost two. So this grows from nothing on floor 3 to all of it on floor 10, and is gone by floor 60.
static double MiddleFloors(double N)
{
	return FMath::Min(FMath::Clamp((N - 2.0) / 7.0, 0.0, 1.0), FMath::Clamp((59.0 - N) / 20.0, 0.0, 1.0));
}

float GloamRules::FoeHealthScale(int32 Floor)
{
	const double N = GloamRulesLocal::Steps(Floor);
	// From the hundredth floor onward match the compound growth of gear.
	// The linear component still asks for trained skills and attributes. Keeping
	// the original exponent indefinitely made one old foe take 37x longer by
	// the first circuit and hundreds of times longer on the next one.
	const double Early=FMath::Min(N,99.);
	return static_cast<float>(FMath::Pow(1.085, Early) * FMath::Pow(1.07, N-Early)
		* (1.0 + 0.06 * N) * (1.0 + 0.35 * MiddleFloors(N)));
}

float GloamRules::FoeDamageScale(int32 Floor)
{
	// The added share stops at floor 30. What a hero wears grows by the 1.055 alone, so with the share going on he stood a third as many
	// blows on floor 50 as on floor 10, and three on floor 100: a wall, whatever he found. Gloamdelve.Finds.HundredFloors prints it.
	const double N = GloamRulesLocal::Steps(Floor);
	return static_cast<float>(FMath::Pow(1.055, N) * (1.0 + 0.04 * FMath::Min(N, 29.0)) * (1.0 + 0.4 * MiddleFloors(N)));
}

float GloamRules::FoeXpScale(int32 Floor)
{
	return static_cast<float>(FMath::Pow(1.07, GloamRulesLocal::Steps(Floor)));
}

float GloamRules::ItemOffence(int32 ItemLevel)
{
	return static_cast<float>(FMath::Pow(1.07, GloamRulesLocal::Steps(ItemLevel)));
}

float GloamRules::ItemDefence(int32 ItemLevel)
{
	return static_cast<float>(FMath::Pow(1.055, GloamRulesLocal::Steps(ItemLevel)));
}

float GloamRules::XpToNext(int32 Level)
{
	const double N = GloamRulesLocal::Steps(Level);
	return static_cast<float>(90.0 * FMath::Pow(1.07, N) * (1.0 + 0.03 * N));
}

float GloamRules::ArmourCut(float Armour, int32 Floor)
{
	if (!(Armour > 0.f))
	{
		return 0.f;
	}
	const double Wall = 60.0 * FMath::Pow(1.055, GloamRulesLocal::Steps(Floor));
	return static_cast<float>(FMath::Min(Armour / (Armour + Wall), 0.75));
}

int32 GloamRules::FoeBudget(int32 Floor)
{
	return FMath::Min(26 + FMath::Clamp(Floor, 1, GloamRulesLocal::TopLevel) * 11 / 10, 95);      // whole numbers, so no rounding surprises
}

int32 GloamRules::RoomCount(int32 Floor)
{
	return FMath::Clamp(9 + FMath::Clamp(Floor, 1, GloamRulesLocal::TopLevel) * 11 / 20, 9, 30);
}

EGloamBiome GloamRules::BiomeFor(int32 Floor, int32 HeroSeed)
{
	static constexpr int32 Kinds = 7;                                          // the regions of the first 35 floors, for good
	static constexpr int32 AllKinds = 9;                                       // with those of round four. Later regions join in GloamChart, so that no old hero's way changes
	static_assert(AllKinds == Kinds + 2 && static_cast<int32>(EGloamBiome::Town) == Kinds && static_cast<int32>(EGloamBiome::Maw) == Kinds + 1, "Say when a new biome is met first");
	const int32 Block = (FMath::Max(Floor, 1) - 1) / GloamConst::BossEvery;
	const int32 Round = Block / AllKinds;
	const int32 Place = Block % AllKinds;
	// Every hero has an own way down. It begins in the halls, where the first floors are balanced; the next ten floors choose from the
	// four biomes that have enough of their own foes so high up. Without a seed, as in tours and tests, the order is the plain one.
	const auto Route = [HeroSeed](int32 (&Order)[Kinds])
	{
		static constexpr EGloamBiome Early[] = { EGloamBiome::KelpGardens, EGloamBiome::BoilerDeeps, EGloamBiome::GlassReef, EGloamBiome::FrostedPumps };
		static constexpr int32 EarlyBlocks = 2;
		static constexpr int32 EarlyKinds = static_cast<int32>(UE_ARRAY_COUNT(Early));
		static_assert(EarlyKinds + 3 == Kinds, "The halls, the early ones, and the two that come late");
		for (int32 Index = 0; Index < Kinds; ++Index) { Order[Index] = Index; }
		if (HeroSeed == 0) { return; }
		FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(HeroSeed), 0x526F7574u)));
		for (int32 Index = 0; Index < EarlyKinds; ++Index) { Order[1 + Index] = static_cast<int32>(Early[Index]); }
		Order[1 + EarlyKinds] = static_cast<int32>(EGloamBiome::StarVault);
		Order[2 + EarlyKinds] = static_cast<int32>(EGloamBiome::InkArchive);
		for (int32 Index = EarlyKinds; Index > 1; --Index) { Swap(Order[Index], Order[1 + Rng.RandHelper(Index)]); }
		const int32 Late = 1 + EarlyBlocks;
		for (int32 Index = Kinds - 1; Index > Late; --Index) { Swap(Order[Index], Order[Late + Rng.RandHelper(Index - Late + 1)]); }
	};
	// Bellglass Town and The Sleeper are the two regions right after that, floors 36 to 45, so everybody who gets so far sees them.
	const auto Longest = [HeroSeed, &Route](int32 (&Order)[AllKinds])
	{
		int32 First[Kinds];
		Route(First);
		for (int32 Index = 0; Index < Kinds; ++Index) { Order[Index] = First[Index]; }
		const bool bTownLast = HeroSeed != 0 && (HashCombine(GetTypeHash(HeroSeed), 0x546F776Eu) & 1u) != 0;
		Order[Kinds] = static_cast<int32>(bTownLast ? EGloamBiome::Maw : EGloamBiome::Town);
		Order[Kinds + 1] = static_cast<int32>(bTownLast ? EGloamBiome::Town : EGloamBiome::Maw);
	};
	if (Round == 0)
	{
		int32 First[AllKinds];
		Longest(First);
		return static_cast<EGloamBiome>(First[Place]);
	}

	// After the first round of 45 floors every round of nine blocks shows all nine biomes in a new order. A round that would begin
	// with the biome the last one ended on swaps its first two. That never moves a last one, so one look back is enough.
	const auto Shuffled = [HeroSeed, &Longest](int32 Which, int32 (&Order)[AllKinds])
	{
		if (Which == 0) { Longest(Order); return; }
		for (int32 Index = 0; Index < AllKinds; ++Index)
		{
			Order[Index] = Index;
		}
		if (Which > 0)
		{
			FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(HeroSeed), GetTypeHash(Which))));
			for (int32 Index = AllKinds - 1; Index > 0; --Index)
			{
				Swap(Order[Index], Order[Rng.RandHelper(Index + 1)]);
			}
		}
	};
	int32 Before[AllKinds];
	int32 Now[AllKinds];
	Shuffled(Round - 1, Before);
	Shuffled(Round, Now);
	if (Now[0] == Before[AllKinds - 1])
	{
		Swap(Now[0], Now[1]);
	}
	return static_cast<EGloamBiome>(Now[Place]);
}

int32 GloamRules::EliteTraitCount(int32 Floor)
{
	if (Floor < 2) { return 0; }
	if (Floor < 12) { return 1; }
	if (Floor < 25) { return 2; }
	return Floor < 45 ? 3 : 4;
}

// ---------------------------------------------------------------- Affix values

void GloamRulesInner::AffixRange(EGloamStat Stat, int32 ItemLevel, float& OutLow, float& OutHigh)
{
	const FAffixRow& Row = Affix(Stat);
	if (Row.Curve == ECurve::Defence)
	{
		const float Scale = GloamRules::ItemDefence(ItemLevel);
		OutLow = Row.Low * Scale;
		OutHigh = Row.High * Scale;
	}
	else
	{
		const float Extra = Row.Grow * static_cast<float>(FMath::Clamp(ItemLevel, 1, GloamRulesLocal::LastStepLevel) - 1);
		OutLow = Row.Low + Extra;
		OutHigh = Row.High + Extra;
	}
}

float GloamRulesInner::AffixAt(EGloamStat Stat, int32 ItemLevel, float Part)
{
	float Low = 0.f;
	float High = 0.f;
	AffixRange(Stat, ItemLevel, Low, High);
	const float Value = FMath::Lerp(Low, High, FMath::Clamp(Part, 0.f, 1.f));
	// Whole numbers and tenths of a percent, so what a player reads is what the hero gets.
	return Affix(Stat).bPercent ? FMath::RoundToFloat(Value * 1000.f) / 1000.f : FMath::RoundToFloat(Value);
}

float GloamRulesInner::AffixPart(EGloamStat Stat, int32 ItemLevel, float Value)
{
	float Low = 0.f;
	float High = 0.f;
	AffixRange(Stat, ItemLevel, Low, High);
	return High > Low ? FMath::Clamp((Value - Low) / (High - Low), 0.f, 1.f) : 0.f;
}

// ---------------------------------------------------------------- Items

bool GloamRules::Fits(const FGloamItem& Item, EGloamSlot Slot)
{
	const FGloamItemBase* Base = Item.IsValid() ? FindBase(Item.Base) : nullptr;
	if (!Base || Slot == EGloamSlot::None || Slot >= EGloamSlot::Count)
	{
		return false;
	}
	return GloamRulesInner::SlotBit(Base->Slot) == GloamRulesInner::SlotBit(Slot);
}

TArray<FGloamAffix> GloamRules::BaseStats(const FGloamItem& Item)
{
	const FGloamItemBase* Base = Item.IsValid() ? FindBase(Item.Base) : nullptr;
	if (!Base)
	{
		return TArray<FGloamAffix>();
	}
	TArray<FGloamAffix> Lines = Base->Stats;
	const float Strength = RarityStrength(GloamForge::StrengthOf(Item)) * GloamCraft::BaseScale(Item)
		* (GloamFinds::Tempered(Item) ? 1.f + .01f*GloamFinds::TemperPercent : 1.f);
	for (FGloamAffix& Line : Lines)
	{
		if (Line.Stat == EGloamStat::WeaponDamage)
		{
			Line.Value *= ItemOffence(Item.ItemLevel) * Strength;
		}
		else if (Line.Stat == EGloamStat::Health || Line.Stat == EGloamStat::Armour)
		{
			Line.Value *= ItemDefence(Item.ItemLevel) * Strength;
		}
	}
	return Lines;
}

float GloamRules::RarityStrength(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Etched:  return 1.03f;
	case EGloamRarity::Gilded:  return 1.06f;
	case EGloamRarity::Moonlit:
	case EGloamRarity::Storied:
	case EGloamRarity::Matched: return 1.12f;
	case EGloamRarity::Abyssal: return 1.22f;
	default:                    return 1.f;
	}
}

EGloamRarity GloamRules::RollRarity(FRandomStream& Rng, int32 Floor, float Luck)
{
	const float Depth = static_cast<float>(FMath::Max(Floor, 1));
	const float Lucky = FMath::IsFinite(Luck) ? FMath::Max(1.f + Luck, 0.f) : 1.f;
	// Up here nearly everything is common. The way down turns that round: at floor 50 one find in seven is plain, and each
	// better kind joins at its own depth and grows from there. Luck only helps what is better than Etched.
	const auto Grows = [Depth](float From, float To, float AtFrom, float AtTo) { return FMath::Lerp(AtFrom, AtTo, FMath::Clamp((Depth - From) / (To - From), 0.f, 1.f)); };
	// Below floor 50 it goes on more slowly, down to floor 100: what is simple grows rarer still, and the four best kinds take its place.
	const auto Deeper = [&Grows](float From, float More) { return Grows(From, 100.f, 0.f, More); };
	const float Plain = Grows(1.f, 50.f, 72.f, 14.f) - Deeper(50.f, 8.f);
	const float Etched = Grows(1.f, 50.f, 24.f, 26.f) - Deeper(50.f, 8.f);
	const float Gilded = Grows(1.f, 50.f, 4.f, 34.f) * Lucky;
	const float Moonlit = Floor >= GloamConst::MoonlitFromFloor ? (Grows(8.f, 50.f, 1.f, 13.f) + Deeper(50.f, 6.f)) * Lucky : 0.f;
	const float Storied = Floor >= 3 ? (Grows(3.f, 50.f, 0.6f, 6.f) + Deeper(50.f, 3.f)) * Lucky : 0.f;
	const float Matched = Floor >= GloamConst::MatchedFromFloor ? (Grows(10.f, 50.f, 0.6f, 4.f) + Deeper(50.f, 3.f)) * Lucky : 0.f;
	const float Abyssal = Floor >= GloamConst::AbyssalFromFloor ? (Grows(25.f, 70.f, 0.3f, 2.5f) + Deeper(70.f, 2.5f)) * Lucky : 0.f;

	float Roll = Rng.GetFraction() * (Plain + Etched + Gilded + Moonlit + Storied + Matched + Abyssal);
	if ((Roll -= Abyssal) < 0.f) { return EGloamRarity::Abyssal; }
	if ((Roll -= Matched) < 0.f) { return EGloamRarity::Matched; }
	if ((Roll -= Storied) < 0.f) { return EGloamRarity::Storied; }
	if ((Roll -= Moonlit) < 0.f) { return EGloamRarity::Moonlit; }
	if ((Roll -= Gilded) < 0.f) { return EGloamRarity::Gilded; }
	if ((Roll -= Etched) < 0.f) { return EGloamRarity::Etched; }
	return EGloamRarity::Plain;
}

void GloamRulesInner::RollAffixes(FRandomStream& Rng, FGloamItem& Item, EGloamHeroClass ForClass)
{
	const int32 Had = Item.Affixes.Num();
	Item.Affixes.Reset();
	const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
	if (!Base)
	{
		return;
	}

	int32 Count = 0;
	switch (Item.Rarity)
	{
	case EGloamRarity::Etched:  Count = Rng.RandRange(1, 2); break;
	case EGloamRarity::Gilded:  Count = Rng.RandRange(3, 4); break;
	case EGloamRarity::Storied:
	case EGloamRarity::Matched: Count = 4; break;
	case EGloamRarity::Moonlit:
	case EGloamRarity::Abyssal: Count = 5; break;
	default: break;
	}
	Count = GloamCraft::LinesFor(Item, Had, Count);          // a line that an improvement added stays when all are rolled anew

	GloamRulesLocal::FStatList Open = GloamRulesLocal::OpenStats(Item, *Base, ForClass, INDEX_NONE);

	// Spell ranks sit outside the normal pool: one roll in twelve, on Gilded items and better only.
	bool bRanksOpen = Item.Rarity >= EGloamRarity::Gilded && (Affix(EGloamStat::SpellRanks).Slots & SlotBit(Base->Slot)) != 0;
	for (int32 Line = 0; Line < Count; ++Line)
	{
		FGloamAffix Rolled;
		if (bRanksOpen && Rng.RandHelper(GloamRulesLocal::RanksOdds) == 0)
		{
			bRanksOpen = false;
			Rolled.Stat = EGloamStat::SpellRanks;
		}
		else if (Open.Num() > 0)
		{
			const int32 Pick = Rng.RandHelper(Open.Num());
			Rolled.Stat = Open[Pick];
			Open.RemoveAt(Pick);
		}
		else
		{
			break;
		}
		Rolled.Value = AffixAt(Rolled.Stat, Item.ItemLevel, FMath::Lerp(GloamRulesLocal::LeastPart(Item.Rarity), 1.f, Rng.GetFraction()));
		Item.Affixes.Add(Rolled);
	}
	Item.Affixes.Sort([](const FGloamAffix& A, const FGloamAffix& B) { return A.Stat < B.Stat; });
	NameItem(Item);
}

TArray<EGloamStat> GloamRulesInner::OpenLines(const FGloamItem& Item, EGloamHeroClass ForClass)
{
	const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
	return Base ? TArray<EGloamStat>(GloamRulesLocal::OpenStats(Item, *Base, ForClass, INDEX_NONE)) : TArray<EGloamStat>();
}

bool GloamRulesInner::RerollOne(FRandomStream& Rng, FGloamItem& Item, int32 Line, EGloamHeroClass ForClass)
{
	const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
	if (!Base || !Item.Affixes.IsValidIndex(Line))
	{
		return false;
	}
	const GloamRulesLocal::FStatList Open = GloamRulesLocal::OpenStats(Item, *Base, ForClass, Line);
	bool bRanksOpen = Item.Rarity >= EGloamRarity::Gilded && (Affix(EGloamStat::SpellRanks).Slots & SlotBit(Base->Slot)) != 0;
	for (int32 Other = 0; Other < Item.Affixes.Num(); ++Other)
	{
		bRanksOpen &= Item.Affixes[Other].Stat != EGloamStat::SpellRanks;
	}
	FGloamAffix& Rolled = Item.Affixes[Line];
	if (bRanksOpen && Rng.RandHelper(GloamRulesLocal::RanksOdds) == 0)
	{
		Rolled.Stat = EGloamStat::SpellRanks;
	}
	else if (Open.Num() > 0)
	{
		Rolled.Stat = Open[Rng.RandHelper(Open.Num())];
	}
	else
	{
		return false;
	}
	Rolled.Value = AffixAt(Rolled.Stat, Item.ItemLevel, FMath::Lerp(GloamRulesLocal::LeastPart(Item.Rarity), 1.f, Rng.GetFraction()));
	NameItem(Item);                                      // the lines keep their order, so the player's eye stays on this one
	return true;
}

void GloamRulesInner::NameItem(FGloamItem& Item)
{
	const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
	if (!Base)
	{
		Item.Name.Reset();
		return;
	}
	ON_SCOPE_EXIT { GloamForge::MarkName(Item); GloamCraft::MarkName(Item); };           // whatever it is called, the mark of its steps stands behind it
	if (const FString Own = GloamArmoury::OwnName(Item); !Own.IsEmpty())
	{
		Item.Name = Own;
		return;
	}
	Item.Name = Base->Name.ToString();
	if ((Item.Rarity == EGloamRarity::Storied || Item.Rarity == EGloamRarity::Abyssal) && Item.Power != EGloamPower::None)
	{
		Item.Name = (Item.Rarity == EGloamRarity::Abyssal ? TEXT("Abyssal ") : TEXT("")) + Power(Item.Power).Name.ToString();
		return;
	}
	if (const FText& Piece = PieceName(Item.Set, Item.Base); Item.Rarity == EGloamRarity::Matched && !Piece.IsEmpty())
	{
		Item.Name = Piece.ToString();
		return;
	}

	const FGloamAffix* Strongest = nullptr;
	float Best = -1.f;
	for (const FGloamAffix& Line : Item.Affixes)
	{
		const float Part = Line.Stat == EGloamStat::SpellRanks ? 2.f : AffixPart(Line.Stat, Item.ItemLevel, Line.Value);
		if (Part > Best)
		{
			Best = Part;
			Strongest = &Line;
		}
	}
	if (Strongest)
	{
		Item.Name = FString::Printf(TEXT("%s %s"), Affix(Strongest->Stat).Word, *Item.Name);
	}
}

FGloamItem GloamRulesInner::PlainItem(FName Base, int32 ItemLevel)
{
	FGloamItem Item;
	if (GloamRules::FindBase(Base))
	{
		Item.Id = FGuid::NewGuid();
		Item.Base = Base;
		Item.ItemLevel = FMath::Clamp(ItemLevel, 1, GloamRulesLocal::TopLevel);
		NameItem(Item);
	}
	return Item;
}

FGloamItem GloamRules::RollItem(FRandomStream& Rng, int32 ItemLevel, EGloamRarity Rarity, EGloamSlot Slot, EGloamHeroClass ForClass, const FGloamFindPlace* Place)
{
	const uint64 Wanted = ForClass < EGloamHeroClass::Count ? GloamRulesInner::ClassBit(ForClass) : ~0ull;
	if (Rarity == EGloamRarity::Matched)
	{
		FGloamItem Piece;
		if (ItemLevel >= GloamConst::MatchedFromFloor)
		{
			GloamRulesInner::RollMatched(Rng, Piece, Wanted, Slot);
		}
		if (Piece.IsValid())
		{
			Piece.Id = GloamRulesLocal::RollId(Rng);
			Piece.Rarity = Rarity;
			Piece.ItemLevel = FMath::Min(ItemLevel, GloamRulesLocal::TopLevel);
			GloamRulesInner::RollAffixes(Rng, Piece, ForClass);
			return Piece;
		}
		Rarity = EGloamRarity::Gilded;               // too early for sets
	}
	FGloamItem Item;
	const FGloamFindPick Pick = GloamArmoury::PickBase(Rng, Rarity, Slot, ForClass, Place ? *Place : FGloamFindPlace());
	const FGloamItemBase* Found = FindBase(Pick.Base);
	if (!Found)
	{
		return Item;
	}
	const FGloamItemBase& Base = *Found;
	Item.Id = GloamRulesLocal::RollId(Rng);
	Item.Base = Base.Id;
	Item.Rarity = Rarity < EGloamRarity::Count ? Rarity : EGloamRarity::Plain;
	Item.ItemLevel = FMath::Clamp(ItemLevel, 1, GloamRulesLocal::TopLevel);

	if (Item.Rarity == EGloamRarity::Storied || Item.Rarity == EGloamRarity::Abyssal)
	{
		TArray<EGloamPower, TInlineAllocator<16>> Powers;
		for (int32 Index = 1; Index < GloamCount<EGloamPower>(); ++Index)
		{
			const EGloamPower Which = static_cast<EGloamPower>(Index);
			const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(Which);
			if ((Row.Slots & GloamRulesInner::SlotBit(Base.Slot)) != 0 && (Row.ClassMask & Base.ClassMask & Wanted) != 0)
			{
				Powers.Add(Which);
			}
		}
		if (Powers.Num() > 0)
		{
			Item.Power = Powers[Rng.RandHelper(Powers.Num())];
		}
	}
	GloamRulesInner::RollAffixes(Rng, Item, ForClass);
	GloamArmoury::Finish(Item, Pick.Named);
	GloamForge::Found(Item, ForClass);
	return Item;
}

int32 GloamRules::BuyPrice(const FGloamItem& Item)
{
	// A floor brings in about 15 filings plus salvage at first, so a Gilded piece costs the takings of two or three floors.
	return Item.IsValid()
		? FMath::RoundToInt32(GloamRulesLocal::ByRarity(Item.Rarity, 5, 14, 45, 160, 190) * GloamRulesLocal::LevelFactor(Item)) : 0;
}

int32 GloamRules::SalvageValue(const FGloamItem& Item)
{
	return Item.IsValid()
		? FMath::RoundToInt32(GloamRulesLocal::ByRarity(Item.Rarity, 1, 3, 8, 25, 30) * GloamRulesLocal::LevelFactor(Item)) : 0;
}

int32 GloamRules::ReforgeCost(const FGloamItem& Item)
{
	return Item.IsValid()
		? FMath::RoundToInt32(GloamRulesLocal::ByRarity(Item.Rarity, 0, 6, 15, 40, 45) * GloamRulesLocal::LevelFactor(Item)) : 0;
}

int32 GloamRules::RaiseCost(const FGloamItem& Item, int32 ToLevel)
{
	const int32 Gained = FMath::Clamp(ToLevel, 1, GloamRulesLocal::TopLevel) - Item.ItemLevel;
	return Item.IsValid() && Gained > 0 ? Gained * GloamRulesLocal::ByRarity(Item.Rarity, 2, 4, 8, 20, 22) : 0;
}

int32 GloamRules::RerollCost(const FGloamItem& Item)
{
	// A little less than a whole reforge the first time, then half as much again for every line changed before.
	const double Base = GloamRulesLocal::ByRarity(Item.Rarity, 0, 5, 12, 30, 34) * GloamRulesLocal::LevelFactor(Item);
	const double Cost = Base * FMath::Pow(1.5, static_cast<double>(FMath::Clamp(Item.Rerolls, 0, 30)));
	return Item.IsValid() ? static_cast<int32>(FMath::Min(FMath::RoundToDouble(Cost), 1.0e9)) : 0;
}

// ---------------------------------------------------------------- Sheet

FGloamSheet GloamRules::BuildSheet(const FGloamHeroSave& Hero, const TArray<FGloamAffix>& Boons)
{
	FGloamSheet Sheet;
	const FGloamClassInfo& Info = Class(Hero.HeroClass);
	for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
	{
		const FGloamItem& Item = Pair.Value;
		if (!Item.IsValid())
		{
			continue;
		}
		GloamRulesLocal::Sum(Sheet, BaseStats(Item));
		GloamRulesLocal::Sum(Sheet, GloamCraft::Lines(Item));
		Sheet.PowerMask |= GloamCraft::PowerBits(Item);
	}
	Sheet.PowerMask |= GloamHarbour::HungBits(Hero);                      // the Storied thing in the museum
	GloamRulesLocal::Sum(Sheet, GloamArmoury::WorksOf(Hero).Lines);
	GloamRulesLocal::Sum(Sheet, Boons);
	GloamRulesLocal::Sum(Sheet, GloamLife::Lines(Hero));
	GloamRulesLocal::Sum(Sheet, GloamForge::SheetLines(Hero));
	GloamStarSigns::Apply(Hero, Sheet);

	// Sets. What two pieces give grows with the better two of them, so an old piece never pulls the others down.
	for (const FGloamSetInfo& Set : Sets())
	{
		const int32 Pieces = PiecesWorn(Hero, Set.Id);
		if (Pieces < 2)
		{
			continue;
		}
		int32 Best = 1;
		int32 Second = 1;
		for (const TPair<EGloamSlot, FGloamItem>& Pair : Hero.Worn)
		{
			if (Pair.Value.Set == Set.Id)
			{
				const int32 Level = FMath::Clamp(Pair.Value.ItemLevel, 1, GloamRulesLocal::TopLevel);
				for (int32 Times = GloamCraft::SetCount(Pair.Value); Times > 0; --Times)      // one that stands for two pieces carries both
				{
					Second = Level > Best ? Best : FMath::Max(Second, Level);
					Best = FMath::Max(Best, Level);
				}
			}
		}
		for (const FGloamAffix& Line : Set.Two)
		{
			const bool bGrows = Line.Stat == EGloamStat::Health || Line.Stat == EGloamStat::Armour;
			Sheet.Totals[GloamIndex(Line.Stat)] += Line.Value * (bGrows ? ItemDefence(Second) : 1.f);
		}
		if (Set.Power != EGloamSetPower::None && Pieces >= Set.Pieces.Num())
		{
			Sheet.SetPowers.Add(Set.Power);
		}
	}

	// Masteries. Most give a stat like an item line does; a few also give a share of health, armour and so on.
	GloamRulesInner::FMasteryExtra Bonus;
	for (const FGloamMasteryNode& Node : Masteries(Hero.HeroClass))
	{
		const int32* Bought = Hero.Masteries.Find(Node.Id);
		if (!Bought || *Bought <= 0)
		{
			continue;
		}
		if (Node.Keystone != EGloamKeystone::None)
		{
			Sheet.KeystoneMask.Add(Node.Keystone);
			continue;
		}
		const float Ranks = static_cast<float>(Node.MaxRank > 0 ? FMath::Min(*Bought, Node.MaxRank) : *Bought);
		Sheet.Totals[GloamIndex(Node.PerRank.Stat)] += Node.PerRank.Value * Ranks;
		const GloamRulesInner::FMasteryExtra& Extra = GloamRulesInner::MasteryExtra(Node.Id);
		Bonus.Health += Extra.Health * Ranks;
		Bonus.Armour += Extra.Armour * Ranks;
		Bonus.DamageCut += Extra.DamageCut * Ranks;
		Bonus.Companion += Extra.Companion * Ranks;
	}

	const auto Total = [&Sheet](EGloamStat Stat) { return Sheet.Totals[GloamIndex(Stat)]; };
	const EGloamStat FromGear[] = { EGloamStat::Insight, EGloamStat::Vigor, EGloamStat::Clarity, EGloamStat::Reflex,
		EGloamStat::Might, EGloamStat::Spirit, EGloamStat::Fortitude, EGloamStat::Fortune, EGloamStat::Cunning, EGloamStat::Discipline, EGloamStat::Agility, EGloamStat::Bond };
	static_assert(UE_ARRAY_COUNT(FromGear) == static_cast<int32>(EGloamAttribute::Count), "one stat per attribute");
	for (int32 Index = 0; Index < GloamCount<EGloamAttribute>(); ++Index)
	{
		const int32* Spent = Hero.Attributes.Find(static_cast<EGloamAttribute>(Index));
		Sheet.Attributes[Index] = FMath::Max(0, (Spent ? *Spent : 0) + FMath::RoundToInt32(Total(FromGear[Index])));
	}
	const float Insight = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Insight)]);
	const float Vigor = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Vigor)]);
	const float Clarity = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Clarity)]);
	const float Reflex = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Reflex)]);
	const float Might = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Might)]);
	const float Spirit = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Spirit)]);
	const float Fortitude = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Fortitude)]);
	const float Fortune = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Fortune)]);
	const float Cunning = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Cunning)]);
	const float Discipline = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Discipline)]);
	const float Agility = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Agility)]);
	const float Bond = static_cast<float>(Sheet.Attributes[GloamIndex(EGloamAttribute::Bond)]);

	const EGloamStat PerElement[] = { EGloamStat::ForcePower, EGloamStat::EmberPower, EGloamStat::BrinePower, EGloamStat::VoltPower,
		EGloamStat::FrostPower, EGloamStat::VenomPower, EGloamStat::ShadePower, EGloamStat::RadiancePower, EGloamStat::EarthPower, EGloamStat::WindPower };
	static_assert(UE_ARRAY_COUNT(PerElement) == static_cast<int32>(EGloamElement::Count), "one stat per element");
	for (int32 Index = 0; Index < GloamCount<EGloamElement>(); ++Index)
	{
		Sheet.ElementScale[Index] = FMath::Max(0.1f, 1.f + 0.01f * Insight + Total(EGloamStat::SpellPower) + Total(PerElement[Index]));
	}

	// The lower limits only matter for drawbacks from a Murky Font.
	// Guarantee some staying power even without a flat health affix. On deep floors
	// the incoming damage curve otherwise outruns all level and attribute health.
	// Preserve the opening progression. Past floor 100 the raw, additive
	// level bonuses are tiny compared with scaled items. Make class growth
	// and the player's Vigor investment continue to matter on later circuits.
	// Use depth rather than level here so levelling cannot make health drop.
	const float Trained=FMath::Clamp((Vigor-5.f)/FMath::Max(1.f,Hero.CurrentFloor-1.f),0.f,3.f);
	const float LateHealth=32.f+4.f*Info.HealthPerLevel+4.f*Trained;
	const float Share=FMath::Clamp((Hero.CurrentFloor-100.f)/75.f,0.f,1.f);
	const float DepthTraining=FMath::Lerp(45.f,LateHealth,Share)*ItemDefence(Hero.CurrentFloor)*FMath::Clamp((Hero.CurrentFloor-40)/44.f,0.f,1.f);
	Sheet.MaxHealth = FMath::Max(1.f, (Info.BaseHealth + Info.HealthPerLevel * Hero.Level + 4.f * Vigor + Total(EGloamStat::Health) + DepthTraining)
		* (1.f + Bonus.Health) * GloamForge::LifeShare(Hero));
	Sheet.MaxMana = FMath::Max(1.f, 90.f + 2.f * Clarity + Total(EGloamStat::Mana));
	// The gauge holds 100 at the start for every class. Pressure and Flow are built by fighting only; Focus comes back at
	// 14 a second, Tension at 7.
	float Refill = 4.f;
	switch (Hero.HeroClass)
	{
	case EGloamHeroClass::Harrier:     Refill = 13.7f; break;
	case EGloamHeroClass::Clockwright: Refill = 6.7f;  break;
	case EGloamHeroClass::Tidecaller:  Refill = 6.7f;  break;
	case EGloamHeroClass::Ashsmith:    Refill = 2.7f;  break;
	case EGloamHeroClass::Thornkeeper: Refill = 9.7f;  break;
	case EGloamHeroClass::Stormrunner: Refill = 2.7f;  break;
	case EGloamHeroClass::Gravebinder: Refill = 5.7f;  break;
	default: break;
	}
	if (GloamReach::Is(Hero.HeroClass))
	{
		static constexpr float Rates[] = {5.7f,3.7f,9.7f,4.2f,6.7f};
		Refill = Rates[GloamReach::Index(Hero.HeroClass) % 5];
	}
	const float GaugeRate = Info.bGaugeStartsEmpty ? 0.f : Refill + 0.06f * Clarity;
	Sheet.ManaPerSecond = GaugeRate * FMath::Max(0.1f, 1.f + .0125f * Spirit + Total(EGloamStat::ManaRegen));
	Sheet.WeaponDamage = Total(EGloamStat::WeaponDamage) > 0.f ? Total(EGloamStat::WeaponDamage) : 6.f * ItemOffence(Hero.Level);
	Sheet.WeaponDamage *= 1.f + .0035f * Might;
	Sheet.Armour = FMath::Max(0.f, Total(EGloamStat::Armour) + Fortitude) * (1.f + Bonus.Armour + .0025f * Fortitude);
	Sheet.DamageCut = FMath::Clamp(Bonus.DamageCut + GloamArsenal::WeightCut(Hero), 0.f, 0.5f);
	Sheet.CompanionScale = 1.f + FMath::Max(0.f, Bonus.Companion + .008f * Bond);
	Sheet.CritChance = FMath::Clamp(0.05f + 0.001f * Reflex + Total(EGloamStat::CritChance), 0.f, 0.60f);
	Sheet.CritDamage = FMath::Max(0.f, 0.5f + .0065f * Cunning + Total(EGloamStat::CritDamage));
	Sheet.CastRate = FMath::Clamp(1.f + Total(EGloamStat::CastSpeed), 0.5f, 1.75f);
	Sheet.CooldownScale = 1.f - FMath::Clamp(.0016f * Discipline + Total(EGloamStat::CooldownCut), -0.25f, 0.40f);       // below zero: the omen Quiet Bells
	Sheet.MoveScale = FMath::Clamp(1.f + .002f * Agility + Total(EGloamStat::MoveSpeed), 0.5f, 1.40f);
	Sheet.DodgeCooldown = FMath::Max(1.f, 2.4f / FMath::Max(0.5f, 1.f + 0.004f * Reflex + .0025f * Agility + Total(EGloamStat::DodgeRecharge)));
	Sheet.Luck = .005f * Fortune + Total(EGloamStat::Luck);
	Sheet.BonusRanks = FMath::RoundToInt32(FMath::Clamp(Total(EGloamStat::SpellRanks), 0.f, GloamRulesLocal::MaxGearRanks));

	// For comparing gear at a glance.
	const EGloamSpell Basic = Info.Spells[0];
	const int32* Learned = Hero.SpellRanks.Find(Basic);
	const int32 Rank = FMath::Max(Learned ? *Learned : 1, 1) + Sheet.BonusRanks;
	FGloamLensEffect Glass;
	const FGloamSpellNumbers Blow = Tuned(Hero, Basic, Rank, &Glass);
	Sheet.DamagePerSecond = TunedDamage(Sheet, Hero, Basic, Rank) * GloamRulesInner::BasicBlow(Basic) * GloamArsenal::BlowShare(Hero, Basic) * static_cast<float>(1 + Glass.Extra)
		* (1.f + Sheet.CritChance * Sheet.CritDamage) * Sheet.CastRate / FMath::Max(Blow.Cooldown, 0.05f);
	Sheet.Toughness = Sheet.MaxHealth / ((1.f - ArmourCut(Sheet.Armour, Hero.CurrentFloor)) * (1.f - Sheet.DamageCut));
	return Sheet;
}

float GloamRulesInner::BasicBlow(EGloamSpell Basic)
{
	switch (Basic)
	{
	case EGloamSpell::MaulSwing: return (1.f + 1.f + 1.6f) / 3.f;                       // the third blow is a slam of 1.6 times
	case EGloamSpell::WickCut:   return (1.f + 1.f + 1.f + 1.6f / 0.7f) / 4.f;          // the fourth cut crosses both knives for 1.6
	default:                     return 1.f;
	}
}

float GloamRules::SpellDamage(const FGloamSheet& Sheet, EGloamSpell Which, int32 Rank)
{
	const FGloamSpellNumbers Numbers = SpellNumbers(Which, Rank);
	if (Which == EGloamSpell::LensWard)
	{
		return Sheet.MaxHealth * Numbers.Damage;     // what the ward absorbs
	}
	const int32 Element = FMath::Clamp(GloamIndex(Spell(Which).Element), 0, GloamCount<EGloamElement>() - 1);
	return Sheet.WeaponDamage * Numbers.Damage * Sheet.ElementScale[Element];
}

// ---------------------------------------------------------------- Tides and omens

namespace GloamRulesLocal
{
	double Tides(int32 Tide)
	{
		return static_cast<double>(FMath::Clamp(Tide, 0, GloamConst::MaxTide));
	}

	constexpr int32 OmensFrom = 2;           // tide with one omen on every floor
	constexpr int32 TwoOmensFrom = 6;
}

float GloamRules::TideHealth(int32 Tide)
{
	return static_cast<float>(FMath::Pow(1.22, GloamRulesLocal::Tides(Tide)));
}

float GloamRules::TideDamage(int32 Tide)
{
	return static_cast<float>(FMath::Pow(1.12, GloamRulesLocal::Tides(Tide)));
}

float GloamRules::TideXp(int32 Tide)
{
	return static_cast<float>(FMath::Pow(1.15, GloamRulesLocal::Tides(Tide)));
}

float GloamRules::TideLuck(int32 Tide)
{
	return static_cast<float>(0.08 * GloamRulesLocal::Tides(Tide));
}

TArray<EGloamOmen> GloamRules::OmensFor(int32 Floor, int32 Tide, int32 Seed)
{
	TArray<EGloamOmen> Omens;
	if (Tide < GloamRulesLocal::OmensFrom || Floor < 1 || Floor % GloamConst::BossEvery == 0)
	{
		return Omens;
	}
	constexpr int32 Kinds = static_cast<int32>(EGloamOmen::Count) - 1;       // without None
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Seed), HashCombine(GetTypeHash(Floor), 0x4F4D454Eu))));
	const int32 First = Rng.RandHelper(Kinds);
	Omens.Add(static_cast<EGloamOmen>(1 + First));
	if (Tide >= GloamRulesLocal::TwoOmensFrom)
	{
		Omens.Add(static_cast<EGloamOmen>(1 + (First + 1 + Rng.RandHelper(Kinds - 1)) % Kinds));       // never the same twice
	}
	return Omens;
}

FText GloamRules::OmenName(EGloamOmen Omen)
{
	switch (Omen)
	{
	case EGloamOmen::FloodedFloor: return LOCTEXT("FloodedFloor", "Flooded Floor");
	case EGloamOmen::LongNight:    return LOCTEXT("LongNight", "Long Night");
	case EGloamOmen::Swarming:     return LOCTEXT("Swarming", "Swarming");
	case EGloamOmen::GlassBones:   return LOCTEXT("GlassBones", "Glass Bones");
	case EGloamOmen::HungryDark:   return LOCTEXT("HungryDark", "Hungry Dark");
	case EGloamOmen::IronShoal:    return LOCTEXT("IronShoal", "Iron Shoal");
	case EGloamOmen::SwiftTide:    return LOCTEXT("SwiftTide", "Swift Tide");
	case EGloamOmen::QuietBells:   return LOCTEXT("QuietBells", "Quiet Bells");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::OmenBlurb(EGloamOmen Omen)
{
	switch (Omen)
	{
	case EGloamOmen::FloodedFloor: return LOCTEXT("FloodedFloorBlurb", "Everything is wet. Brine deals 30% more, and volt jumps on.");
	case EGloamOmen::LongNight:    return LOCTEXT("LongNightBlurb", "Low lamps, and only the elites shine. 25% more experience.");
	case EGloamOmen::Swarming:     return LOCTEXT("SwarmingBlurb", "40% more foes, each with 25% less health.");
	case EGloamOmen::GlassBones:   return LOCTEXT("GlassBonesBlurb", "All damage is 40% higher, yours and theirs.");
	case EGloamOmen::HungryDark:   return LOCTEXT("HungryDarkBlurb", "Stand still for 3 seconds and the dark bites.");
	case EGloamOmen::IronShoal:    return LOCTEXT("IronShoalBlurb", "Every elite has one trait more and drops one item more.");
	case EGloamOmen::SwiftTide:    return LOCTEXT("SwiftTideBlurb", "Foes are 20% faster, and you are 10% faster.");
	case EGloamOmen::QuietBells:   return LOCTEXT("QuietBellsBlurb", "Cooldowns are 20% longer, and you deal 25% more damage.");
	default: return FText::GetEmpty();
	}
}

// ---------------------------------------------------------------- Contracts

FGloamContractState GloamRules::RollContract(FRandomStream& Rng, const FGloamHeroSave& Hero)
{
	TArray<EGloamContract, TInlineAllocator<16>> Kinds;
	for (int32 Index = 1; Index < GloamCount<EGloamContract>(); ++Index)
	{
		const EGloamContract Kind = static_cast<EGloamContract>(Index);
		const bool bHas = Hero.Contracts.ContainsByPredicate([Kind](const FGloamContractState& Each) { return Each.Kind == Kind; });
		const bool bTooEarly = Kind == EGloamContract::BeatOmen && Hero.OpenTide < GloamRulesLocal::OmensFrom;       // no omens yet
		if (!bHas && !bTooEarly)
		{
			Kinds.Add(Kind);
		}
	}

	FGloamContractState Made;
	if (Kinds.Num() == 0)
	{
		return Made;                         // cannot happen with three contracts and eight kinds
	}
	const int32 Deep = FMath::Clamp(FMath::Max(Hero.CurrentFloor, Hero.DeepestFloor), 1, GloamRulesLocal::TopLevel);
	Made.Kind = Kinds[Rng.RandHelper(Kinds.Num())];
	switch (Made.Kind)
	{
	case EGloamContract::ElitesWithSkill:
	{
		// A skill the hero has learned and that hurts; the basic attack only when there is no other.
		const FGloamClassInfo& Who = Class(Hero.HeroClass);
		TArray<EGloamSpell, TInlineAllocator<12>> Skills;
		for (int32 Index = 1; Index < GloamConst::ClassSpellCount; ++Index)
		{
			const int32* Rank = Hero.SpellRanks.Find(Who.Spells[Index]);
			if (Rank && *Rank > 0 && LensFits(EGloamLens::Hungry, Who.Spells[Index]))
			{
				Skills.Add(Who.Spells[Index]);
			}
		}
		for (const EGloamSpell Each : Hero.SecondButtons)
		{
			if (GloamCalling::IsBorrowed(Hero, Each) && LensFits(EGloamLens::Hungry, Each)) { Skills.AddUnique(Each); }
		}
		Made.Skill = Skills.Num() > 0 ? Skills[Rng.RandHelper(Skills.Num())] : Who.Spells[0];
		Made.Need = Rng.RandRange(4, 7);
		break;
	}
	case EGloamContract::BossWithoutTonic:
		break;
	case EGloamContract::FindSecrets:
		Made.Need = 3;
		break;
	case EGloamContract::ReachFloorInTide:
		Made.Need = Deep + Rng.RandRange(3, 6);
		Made.Tide = FMath::Clamp(Hero.Tide, 0, GloamConst::MaxTide);
		break;
	case EGloamContract::SmashMany:
		Made.Need = 10 * Rng.RandRange(6, 12);
		break;
	case EGloamContract::StreakOf:
		Made.Need = 5 * Rng.RandRange(4, 7);
		break;
	case EGloamContract::OpenChests:
		Made.Need = Rng.RandRange(6, 10);
		break;
	case EGloamContract::BeatOmen:
		Made.Omen = static_cast<EGloamOmen>(1 + Rng.RandHelper(GloamCount<EGloamOmen>() - 1));
		break;
	default:
		break;
	}
	Made.Filings = 5 * FMath::RoundToInt32((40.f + 6.f * static_cast<float>(FMath::Min(Deep, 200))) * Rng.FRandRange(0.85f, 1.15f) / 5.f);
	Made.Lens = RollLens(Rng, Deep + 6, 0.5f);           // a little better than what lies about
	Made.bItem = Rng.RandHelper(3) == 0;
	return Made;
}

FText GloamRules::ContractLine(const FGloamContractState& Contract)
{
	FText Goal;
	switch (Contract.Kind)
	{
	case EGloamContract::ElitesWithSkill:
		Goal = FText::Format(LOCTEXT("ContractElites", "Fell {0} {0}|plural(one=elite,other=elites) with {1}"), Contract.Need, Spell(Contract.Skill).Name);
		break;
	case EGloamContract::BossWithoutTonic: Goal = LOCTEXT("ContractBoss", "Fell a boss without a tonic"); break;
	case EGloamContract::FindSecrets:
		Goal = FText::Format(LOCTEXT("ContractSecrets", "Find {0} {0}|plural(one=secret,other=secrets)"), Contract.Need);
		break;
	case EGloamContract::ReachFloorInTide:
		Goal = Contract.Tide > 0 ? FText::Format(LOCTEXT("ContractFloorTide", "Reach floor {0} in tide {1} or higher"), Contract.Need, Contract.Tide)
			: FText::Format(LOCTEXT("ContractFloor", "Reach floor {0}"), Contract.Need);
		break;
	case EGloamContract::SmashMany:
		Goal = FText::Format(LOCTEXT("ContractSmash", "Smash {0} {0}|plural(one=thing,other=things)"), Contract.Need);
		break;
	case EGloamContract::StreakOf:
		Goal = FText::Format(LOCTEXT("ContractStreak", "Fell {0} foes in one streak"), Contract.Need);
		break;
	case EGloamContract::OpenChests:
		Goal = FText::Format(LOCTEXT("ContractChests", "Open {0} {0}|plural(one=chest,other=chests)"), Contract.Need);
		break;
	case EGloamContract::BeatOmen:
		Goal = FText::Format(LOCTEXT("ContractOmen", "Reach the hatch under {0}"), OmenName(Contract.Omen));
		break;
	default:
		return FText::GetEmpty();
	}
	if (Contract.IsDone())
	{
		return FText::Format(LOCTEXT("ContractDone", "{0}: done"), Goal);
	}
	// A floor is not counted up to, and a single thing needs no count.
	const bool bCount = Contract.Need > 1 && Contract.Kind != EGloamContract::ReachFloorInTide;
	return bCount ? FText::Format(LOCTEXT("ContractCount", "{0}: {1}"), Goal, FMath::Clamp(Contract.Have, 0, Contract.Need)) : Goal;
}

int32 GloamRules::DropContractPrice(const FGloamHeroSave& Hero)
{
	return 15 + 3 * FMath::Clamp(Hero.DeepestFloor, 1, 200);
}

// ---------------------------------------------------------------- The people of the Mooring

FText GloamRules::FolkName(EGloamFolk Who)
{
	switch (Who)
	{
	case EGloamFolk::Orla:   return LOCTEXT("Orla", "Orla Quill");
	case EGloamFolk::Bram:   return LOCTEXT("Bram", "Bram Copperwright");
	case EGloamFolk::Pell:   return LOCTEXT("Pell", "Pell");
	case EGloamFolk::Marrow: return LOCTEXT("Marrow", "Marrow");
	case EGloamFolk::Tobit:  return LOCTEXT("Tobit", "Old Tobit");
	default: return FText::GetEmpty();
	}
}

FText GloamRules::FolkTrade(EGloamFolk Who)
{
	switch (Who)
	{
	case EGloamFolk::Orla:   return LOCTEXT("OrlaTrade", "chart keeper");
	case EGloamFolk::Bram:   return LOCTEXT("BramTrade", "smith");
	case EGloamFolk::Pell:   return LOCTEXT("PellTrade", "lens grinder");
	case EGloamFolk::Marrow: return LOCTEXT("MarrowTrade", "ragpicker");
	case EGloamFolk::Tobit:  return LOCTEXT("TobitTrade", "diver");
	default: return FText::GetEmpty();
	}
}

// ---------------------------------------------------------------- Text built from numbers

FText GloamRules::ShortNumber(double Value)
{
	if (!FMath::IsFinite(Value))
	{
		return FText::AsCultureInvariant(FString(TEXT("-")));
	}
	double Size = FMath::Abs(Value);
	const TCHAR* Sign = Value < 0.0 && Size >= 0.5 ? TEXT("-") : TEXT("");
	if (Size < 999.5)
	{
		return FText::AsCultureInvariant(FString::Printf(TEXT("%s%.0f"), Sign, Size));
	}
	if (Size < 9999.5)
	{
		const int32 Whole = FMath::RoundToInt32(Size);                  // "1,284": below ten thousand every one counts
		return FText::AsCultureInvariant(FString::Printf(TEXT("%s%d,%03d"), Sign, Whole / 1000, Whole % 1000));
	}
	static const TCHAR* const Units[] = { TEXT("K"), TEXT("M"), TEXT("B"), TEXT("T") };
	constexpr int32 LastUnit = UE_ARRAY_COUNT(Units) - 1;
	int32 Unit = -1;
	while (Size >= 999.5 && Unit < LastUnit)
	{
		Size /= 1000.0;
		++Unit;
	}
	if (Size >= 999.5)
	{
		return FText::AsCultureInvariant(FString::Printf(TEXT("%.1e"), Value));
	}
	const double Tenths = FMath::RoundToDouble(Size * 10.0);
	return FText::AsCultureInvariant(Size < 99.95 && FMath::Fmod(Tenths, 10.0) > 0.5      // "50K", not "50.0K"
		? FString::Printf(TEXT("%s%.1f%s"), Sign, Size, Units[Unit])
		: FString::Printf(TEXT("%s%.0f%s"), Sign, Size, Units[Unit]));
}

FText GloamRules::StatLine(const FGloamAffix& Affix)
{
	return StatLineFor(Affix, EGloamHeroClass::Wizard);
}

FText GloamRules::StatLineFor(const FGloamAffix& Affix, EGloamHeroClass Reader)
{
	const GloamRulesInner::FAffixRow& Row = GloamRulesInner::Affix(Affix.Stat);
	FText Label = Row.Label;
	if (Reader > EGloamHeroClass::Wizard && Reader < EGloamHeroClass::Count)
	{
		if (Affix.Stat == EGloamStat::Mana)
		{
			Label = Class(Reader).GaugeName;
		}
		else if (Affix.Stat == EGloamStat::ManaRegen)
		{
			Label = FText::Format(LOCTEXT("GaugeRegen", "{0} Regeneration"), Class(Reader).GaugeName);
		}
	}
	const TCHAR* Sign = Affix.Value < 0.f ? TEXT("-") : TEXT("+");
	const float Size = FMath::Abs(Affix.Value);
	FString Amount;
	if (Row.bPercent)
	{
		const float Percent = FMath::RoundToFloat(Size * 1000.f) / 10.f;
		Amount = FMath::IsNearlyEqual(Percent, FMath::RoundToFloat(Percent), 0.01f)
			? FString::Printf(TEXT("%s%.0f%%"), Sign, Percent) : FString::Printf(TEXT("%s%.1f%%"), Sign, Percent);
	}
	else if (Affix.Stat == EGloamStat::WeaponDamage && Size < 100.f)
	{
		Amount = FString::Printf(TEXT("%s%.1f"), Sign, Size);
	}
	else
	{
		Amount = Sign + ShortNumber(Size).ToString();
	}
	if (Affix.Stat == EGloamStat::StillGuard)				// the only line whose number takes away: words instead of a sign
	{
		Amount.RightChopInline(1);
		return FText::Format(Affix.Value < 0.f ? LOCTEXT("StillGuardMore", "{0} more harm taken while standing still") : LOCTEXT("StillGuardLess", "{0} less harm taken while standing still"),
			FText::AsCultureInvariant(MoveTemp(Amount)));
	}
	return FText::Format(LOCTEXT("StatLine", "{0} {1}"), FText::AsCultureInvariant(MoveTemp(Amount)), Label);
}

#undef LOCTEXT_NAMESPACE
