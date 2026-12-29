// The live hero: points, spells, gear, backpack and filings. Every change goes through here.
#include "GloamHero.h"

#include "GloamRules.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamCrossroads.h"
#include "Rules/GloamBuilds.h"
#include "Rules/GloamLife.h"
#include "Rules/GloamJobs.h"
#include "Rules/GloamNotice.h"
#include "Rules/GloamHire.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamYoung.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamForge.h"
#include "Foes/GloamCompanion.h"
#include "Rules/GloamStanding.h"
#include "Gloamdelve.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamSeen.h"
#include "World/GloamRoadPick.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"



namespace GloamHeroLocal
{
	constexpr int32 AttributePointsPerLevel = 3;
	constexpr int32 TopHeroLevel = 100000;       // only a guard against broken data
	constexpr int32 TopFloor = 1000000;
	constexpr int32 TopFilings = 2000000000;
	constexpr int32 TopItemLevel = 900;

	// The same with a second calling: each of the three borrowed skills begins at rank 1 too.
	int32 GiftRank(const FGloamHeroSave& Data, const FGloamClassInfo& Who, EGloamSpell Spell)
	{
		return GloamCalling::IsBorrowed(Data, Spell) ? 1 : GloamRules::TrainingRank(Who, Spell);
	}

	// Every skill this hero may put points in: the eight of the class, then the three borrowed ones.
	TArray<EGloamSpell, TInlineAllocator<12>> AllSkills(const FGloamHeroSave& Data, const FGloamClassInfo& Who)
	{
		TArray<EGloamSpell, TInlineAllocator<12>> Out;
		for (const EGloamSpell Each : Who.Spells)
		{
			if (Each != EGloamSpell::None) { Out.Add(Each); }
		}
		for (const EGloamSpell Each : Data.SecondButtons)
		{
			if (GloamCalling::IsBorrowed(Data, Each)) { Out.AddUnique(Each); }
		}
		return Out;
	}

	bool IsOwnSpell(const FGloamClassInfo& Who, EGloamSpell Spell)
	{
		for (const EGloamSpell Each : Who.Spells)
		{
			if (Each == Spell && Spell != EGloamSpell::None)
			{
				return true;
			}
		}
		return false;
	}

	bool IsRealSlot(EGloamSlot Slot)
	{
		return Slot > EGloamSlot::None && Slot < EGloamSlot::Count;
	}
}

// ---------------------------------------------------------------- Items, for the pack and the stash

bool GloamRulesInner::RepairItem(FGloamItem& Item)
{
	const FGloamItemBase* Base = Item.IsValid() ? GloamRules::FindBase(Item.Base) : nullptr;
	if (!Base)
	{
		return false;
	}
	if (!Item.Id.IsValid())
	{
		Item.Id = FGuid::NewGuid();
	}
	if (Item.Rarity >= EGloamRarity::Count)
	{
		Item.Rarity = EGloamRarity::Plain;
	}
	Item.ItemLevel = FMath::Clamp(Item.ItemLevel, 1, GloamHeroLocal::TopItemLevel);
	const uint32 Bit = SlotBit(Base->Slot);
	if (Item.Power >= EGloamPower::Count || (Item.Rarity != EGloamRarity::Storied && Item.Rarity != EGloamRarity::Abyssal)
		|| (Power(Item.Power).Slots & Bit) == 0)
	{
		Item.Power = EGloamPower::None;
	}
	Item.Rerolls = FMath::Clamp(Item.Rerolls, 0, 1000);
	const FGloamSetInfo* Set = Item.Rarity == EGloamRarity::Matched ? GloamRules::FindSet(Item.Set) : nullptr;
	if (!Set || !Set->Pieces.Contains(Item.Base))
	{
		Item.Set = NAME_None;
		Item.Rarity = Item.Rarity == EGloamRarity::Matched ? EGloamRarity::Gilded : Item.Rarity;
	}

	uint64 Used = 0;                                     // there are more than 32 kinds of lines
	for (int32 Index = 0; Index < Item.Affixes.Num();)
	{
		FGloamAffix& Line = Item.Affixes[Index];
		const bool bReal = Line.Stat < EGloamStat::Count && FMath::IsFinite(Line.Value)
			&& (Affix(Line.Stat).Slots & Bit) != 0 && (Used & (1ull << GloamIndex(Line.Stat))) == 0;
		if (!bReal)
		{
			Item.Affixes.RemoveAt(Index);
			continue;
		}
		Used |= 1ull << GloamIndex(Line.Stat);
		Line.Value = FMath::Clamp(Line.Value, AffixAt(Line.Stat, Item.ItemLevel, 0.f),
			AffixAt(Line.Stat, Item.ItemLevel, 1.f));
		++Index;
	}
	if (Item.Name.IsEmpty())
	{
		NameItem(Item);
	}
	GloamCraft::RepairItem(Item);
	GloamArmoury::RepairItem(Item);
	GloamForge::RepairItem(Item);
	return true;
}

void GloamRulesInner::SortItems(TArray<FGloamItem>& Items)
{
	Items.StableSort([](const FGloamItem& A, const FGloamItem& B)
	{
		if (A.IsValid() != B.IsValid()) { return A.IsValid(); }
		if (!A.IsValid()) { return false; }
		if (A.Rarity != B.Rarity) { return GloamRarityRank(A.Rarity) > GloamRarityRank(B.Rarity); }
		if (A.Set != B.Set) { return A.Set.LexicalLess(B.Set); }
		const FGloamItemBase* BaseA = GloamRules::FindBase(A.Base);
		const FGloamItemBase* BaseB = GloamRules::FindBase(B.Base);
		const EGloamSlot SlotA = BaseA ? BaseA->Slot : EGloamSlot::None;
		const EGloamSlot SlotB = BaseB ? BaseB->Slot : EGloamSlot::None;
		if (SlotA != SlotB) { return SlotA < SlotB; }
		if (A.ItemLevel != B.ItemLevel) { return A.ItemLevel > B.ItemLevel; }
		return A.Name < B.Name;
	});
}

// ---------------------------------------------------------------- Loading

void UGloamHero::LoadFrom(const FGloamHeroSave& InData)
{
	FGloamHeroSave Copy = InData;            // InData may be our own data
	Save = MoveTemp(Copy);
	ActiveBoons.Reset();
	Repair();
	Rebuild();
	OnXpChanged.Broadcast();
}

void UGloamHero::Repair()
{
	using namespace GloamHeroLocal;

	if (!Save.Id.IsValid()) { Save.Id = FGuid::NewGuid(); }
	Save.HeroName.TrimStartAndEndInline();
	if (Save.HeroClass >= EGloamHeroClass::Count) { Save.HeroClass = EGloamHeroClass::Wizard; }
	Save.Trades.Repair();
	Save.Vows.Repair();
	Save.Sides.Repair();
	const FGloamClassInfo& Who = ClassRow();
	if (Save.HeroName.IsEmpty())
	{
		Save.HeroName = StaticEnum<EGloamHeroClass>()->GetNameStringByValue(static_cast<int64>(Save.HeroClass));
	}

	Save.Level = FMath::Clamp(Save.Level, 1, TopHeroLevel);
	const float Need = GloamRules::XpToNext(Save.Level);
	Save.Xp = FMath::IsFinite(Save.Xp) ? FMath::Clamp(Save.Xp, 0.f, Need * 0.999f) : 0.f;
	Save.Filings = FMath::Clamp(Save.Filings, 0, TopFilings);
	Save.CurrentFloor = FMath::Clamp(Save.CurrentFloor, 1, TopFloor);
	Save.DeepestFloor = FMath::Clamp(Save.DeepestFloor, Save.CurrentFloor, TopFloor);
	Save.FloorVisits = FMath::Max(Save.FloorVisits, 0);
	Save.Kills = FMath::Max(Save.Kills, 0);
	Save.Deaths = FMath::Max(Save.Deaths, 0);
	Save.BountiesDone = FMath::Max(Save.BountiesDone, 0);
	Save.BossesFelled = FMath::Max(Save.BossesFelled, 0);
	Save.SecondsPlayed = FMath::IsFinite(Save.SecondsPlayed) ? FMath::Max(Save.SecondsPlayed, 0.f) : 0.f;
	if (Save.HeroSeed == 0)
	{
		Save.HeroSeed = static_cast<int32>(GetTypeHash(Save.Id) | 1u);
	}

	// Unspent points follow from the level and what is spent, so they cannot drift or be lost.
	int32 SpentPoints = 0;
	TMap<EGloamAttribute, int32> KeptAttributes;
	for (int32 Index = 0; Index < GloamCount<EGloamAttribute>(); ++Index)
	{
		const EGloamAttribute Which = static_cast<EGloamAttribute>(Index);
		const int32* Found = Save.Attributes.Find(Which);
		const int32 StartAttribute = GloamAttributeBase(Which);
		const int32 Value = FMath::Clamp(Found ? *Found : StartAttribute, StartAttribute,
			StartAttribute + AttributePointsPerLevel * (Save.Level - 1));
		KeptAttributes.Add(Which, Value);
		SpentPoints = FMath::Min(SpentPoints + Value - StartAttribute, TopHeroLevel * 4);
	}
	Save.Attributes = MoveTemp(KeptAttributes);
	Save.AttributePoints = AttributePointsPerLevel * (Save.Level - 1) - SpentPoints;
	if (Save.AttributePoints < 0)
	{
		ResetAttributes();
	}

	GloamHome::Repair(Save);
	GloamLife::Repair(Save);
	GloamBuilds::Repair(Save);
	GloamCalling::Repair(Save);
	GloamPaths::Repair(Save);
	for (auto It = Save.Crests.CreateIterator(); It; ++It)
	{
		if (!GloamHeroLocal::IsOwnSpell(Who,It.Key()) || It.Value()<1 || It.Value()>3) { It.RemoveCurrent(); }
	}
	if (Save.Familiar > 5) { Save.Familiar = 0; }
	if (Save.LootFocus>=EGloamSlot::Count) { Save.LootFocus=EGloamSlot::None; }
	GloamErrands::Repair(Save);
	GloamParts::Repair(Save);
	GloamChart::Repair(Save);
	GloamChoices::Repair(Save);
	GloamWays::Repair(Save.Ways);
	GloamBelow::Repair(Save);
	GloamSeen::Repair(Save.Seen);
	GloamRoadPick::Repair(Save);
	GloamFinds::Repair(Save.Owed);
	GloamStanding::Repair(Save.Powers);
	GloamFieldBook::Repair(Save);
	int32 SpentRanks = 0;
	TMap<EGloamSpell, int32> Ranks;
	for (const EGloamSpell Which : AllSkills(Save, Who))  // skills that are neither own nor borrowed are dropped and their points returned
	{
		const int32* Found = Save.SpellRanks.Find(Which);
		const int32 Gift = GiftRank(Save, Who, Which);
		const int32 Rank = FMath::Clamp(Found ? *Found : 0, Gift, GloamCalling::TopRank(Save, Which));
		if (Rank > 0)
		{
			Ranks.Add(Which, Rank);
		}
		SpentRanks += Rank - Gift;
	}
	Save.SpellRanks = MoveTemp(Ranks);
	Save.SpellPoints = GloamCalling::SpellPointsFor(Save) - SpentRanks;
	if (Save.SpellPoints < 0)
	{
		ResetSpells();
	}
	TidyButtons();

	// Masteries. Points follow from the level in the same way, so a version one hero gets all of its points here, and
	// loading it again gives nothing more. The board is sorted from top to bottom, so one pass finds nodes that hang loose.
	int64 SpentMastery = 0;
	TMap<FName, int32> KeptMasteries;
	for (const FGloamMasteryNode& Node : GloamRules::Masteries(Save.HeroClass))
	{
		const int32* Found = Save.Masteries.Find(Node.Id);
		const int32 Rank = FMath::Clamp(Found ? *Found : 0, 0, Node.MaxRank > 0 ? Node.MaxRank : TopHeroLevel);
		if (Rank > 0 && GloamRulesInner::MasteryOpen(KeptMasteries, Node))
		{
			KeptMasteries.Add(Node.Id, Rank);
			SpentMastery += Rank;
		}
	}
	SpentMastery += GloamCrossroads::Keep(Save.Masteries, Save.HeroClass, KeptMasteries);     // they stand on the branches, so they come last
	Save.Masteries = MoveTemp(KeptMasteries);
	Save.MasteryPoints = static_cast<int32>(FMath::Max<int64>((Save.Level - 1) - SpentMastery, 0));
	if (SpentMastery > Save.Level - 1)
	{
		ResetMasteries();
	}

	RepairLenses();
	Save.ContractsDone = FMath::Max(Save.ContractsDone, 0);
	Save.MooringVisits = FMath::Max(Save.MooringVisits, 0);
	if (Save.LastBoss >= EGloamFoeKind::Count) { Save.LastBoss = EGloamFoeKind::Siltling; }
	Save.OpenTide = FMath::Clamp(Save.OpenTide, 0, GloamConst::MaxTide);
	if (Save.OpenTide == 0 && (Save.BossesFelled > 0 || Save.DeepestFloor > GloamConst::BossEvery))
	{
		Save.OpenTide = 1;                   // a hero of an earlier version who has beaten a boss already
	}
	Save.Tide = FMath::Clamp(Save.Tide, 0, Save.OpenTide);

	// Gear. An item that cannot stay where it is moves to the pack; only unknown items are dropped.
	TArray<FGloamItem> Loose;
	TSet<FGuid> Known;
	const auto Admit = [&Known](FGloamItem& Item)
	{
		if (!Item.IsValid())
		{
			return false;
		}
		if (!GloamRulesInner::RepairItem(Item))
		{
			UE_LOG(LogGloam, Warning, TEXT("Dropped an unknown item '%s' from a saved hero."), *Item.Base.ToString());
			return false;
		}
		if (Known.Contains(Item.Id))
		{
			Item.Id = FGuid::NewGuid();
		}
		Known.Add(Item.Id);
		return true;
	};

	TMap<EGloamSlot, FGloamItem> KeptWorn;
	for (TPair<EGloamSlot, FGloamItem>& Pair : Save.Worn)
	{
		if (Admit(Pair.Value))
		{
			if (IsRealSlot(Pair.Key) && CanWear(Pair.Value) && GloamRules::Fits(Pair.Value, Pair.Key))
			{
				KeptWorn.Add(Pair.Key, MoveTemp(Pair.Value));
			}
			else
			{
				Loose.Add(MoveTemp(Pair.Value));
			}
		}
	}
	Save.Worn = MoveTemp(KeptWorn);
	if (!Admit(Save.SecondWeapon))
	{
		Save.SecondWeapon.Clear();
	}
	else if (!CanWear(Save.SecondWeapon) || !GloamRules::Fits(Save.SecondWeapon, EGloamSlot::Weapon))
	{
		Loose.Add(MoveTemp(Save.SecondWeapon));
		Save.SecondWeapon.Clear();
	}

	for (int32 Index = 0; Index < Save.Pack.Num(); ++Index)
	{
		if (!Admit(Save.Pack[Index]))
		{
			Save.Pack[Index].Clear();
		}
		else if (Index >= GloamErrands::PackRoom(Save))
		{
			Loose.Add(MoveTemp(Save.Pack[Index]));
		}
	}
	Save.Pack.SetNum(GloamErrands::PackRoom(Save));
	for (FGloamItem& Item : Loose)
	{
		const int32 Cell = FirstFreeCell();
		if (Cell == INDEX_NONE)
		{
			UE_LOG(LogGloam, Warning, TEXT("No room for '%s' while repairing a saved hero."), *Item.Name);
			continue;
		}
		Save.Pack[Cell] = MoveTemp(Item);
	}

	GloamCraft::Repair(Save);
	GloamArmoury::RepairHero(Save);
	GloamForge::RepairHero(Save);
	GloamCompanions::Repair(Save);                          // after the pack: what they wore may have to go there
	GloamYoung::Repair(Save);                               // before the jobs: these name the animals by number
	GloamJobs::Repair(Save);
	GloamNotice::Repair(Save);
	GloamHire::Repair(Save);
	GloamTrust::Repair(Save);                               // last: it asks who is at work

	// Contracts, last because a new one looks at the skills, the floor and the tide. Heroes of earlier versions get their
	// first three here.
	Save.Contracts.SetNum(GloamConst::ContractCount);
	for (int32 Index = 0; Index < Save.Contracts.Num(); ++Index)
	{
		FGloamContractState& Each = Save.Contracts[Index];
		bool bSound = Each.Kind > EGloamContract::None && Each.Kind < EGloamContract::Count && Each.Need > 0;
		bSound = bSound && (Each.Kind != EGloamContract::ElitesWithSkill || GloamCalling::Knows(Save, Each.Skill));
		bSound = bSound && (Each.Kind != EGloamContract::BeatOmen || (Each.Omen > EGloamOmen::None && Each.Omen < EGloamOmen::Count));
		for (int32 Before = 0; Before < Index && bSound; ++Before)
		{
			bSound = Save.Contracts[Before].Kind != Each.Kind;
		}
		if (!bSound)
		{
			Each = FGloamContractState();
			Each = FreshContract(Index);
			continue;
		}
		Each.Have = FMath::Max(Each.Have, 0);
		Each.Tide = FMath::Clamp(Each.Tide, 0, GloamConst::MaxTide);
		Each.Filings = FMath::Clamp(Each.Filings, 0, TopFilings);
		if (Each.Lens.Kind >= EGloamLens::Count) { Each.Lens = FGloamLens(); }
		Each.Lens.Quality = FMath::Clamp(Each.Lens.Quality, 1, GloamConst::LensQualities);
	}
}

FGloamSheet UGloamHero::SheetFor(const FGloamHeroSave& Trial) const
{
	TArray<FGloamAffix> More = ActiveBoons;
	More.Append(LastingLines);
	return GloamRules::BuildSheet(Trial, More);
}

void UGloamHero::Rebuild()
{
	Cached = SheetFor(Save);
	OnChanged.Broadcast();
}

bool UGloamHero::Change(TFunctionRef<bool(FGloamHeroSave&)> Edit)
{
	const bool bDone = Edit(Save);
	if (bDone) { Rebuild(); }
	return bDone;
}

int32 UGloamHero::PathOf(EGloamSpell Spell) const
{
	return GloamPaths::At(Save, Spell);
}

bool UGloamHero::ChoosePath(EGloamSpell Spell, int32 Path)
{
	return Change([Spell, Path](FGloamHeroSave& Data) { return GloamPaths::Choose(Data, Spell, Path); });
}

EGloamSpell UGloamHero::SecondOn(int32 Place) const
{
	return Save.SecondButtons.IsValidIndex(Place) && Save.Calling != EGloamHeroClass::Count ? Save.SecondButtons[Place] : EGloamSpell::None;
}

void UGloamHero::SetLasting(const TArray<FGloamAffix>& Lines)
{
	LastingLines = Lines;
	Rebuild();
}

// ---------------------------------------------------------------- Progress

void UGloamHero::AddXp(float Amount)
{
	if (!FMath::IsFinite(Amount) || Amount <= 0.f)
	{
		return;
	}
	Save.Xp += Amount;
	int32 Gained = 0;
	float Need = GloamRules::XpToNext(Save.Level);
	while (Save.Xp >= Need && Gained < 200)
	{
		Save.Xp -= Need;
		++Save.Level;
		++Gained;
		Need = GloamRules::XpToNext(Save.Level);
	}
	Save.Xp = FMath::Min(Save.Xp, Need * 0.999f);

	if (Gained > 0)
	{
		Save.AttributePoints += GloamHeroLocal::AttributePointsPerLevel * Gained;
		Save.SpellPoints += Gained;
		GloamCalling::PayPoints(Save);       // the second one of each level from 30 on
		Save.MasteryPoints += Gained;
		Rebuild();
	}
	OnXpChanged.Broadcast();
	if (Gained > 0)
	{
		OnLevelUp.Broadcast(Save.Level);
	}
}

float UGloamHero::XpFraction() const
{
	return FMath::Clamp(Save.Xp / GloamRules::XpToNext(Save.Level), 0.f, 1.f);
}

void UGloamHero::CountDeath()
{
	++Save.Deaths;
	Save.Xp = FMath::Max(0.f, Save.Xp - GloamHome::LossOfFall(Save, 0.10f) * GloamRules::XpToNext(Save.Level));
	OnXpChanged.Broadcast();
}

void UGloamHero::SetFloor(int32 Floor)
{
	Save.CurrentFloor = FMath::Clamp(Floor, 1, GloamHeroLocal::TopFloor);
	Save.DeepestFloor = FMath::Max(Save.DeepestFloor, Save.CurrentFloor);
	if (Save.OpenTide == 0 && Save.DeepestFloor > GloamConst::BossEvery)
	{
		Save.OpenTide = 1;                   // nobody gets past floor 5 without beating a boss; Repair says the same
	}
	++Save.FloorVisits;
	ActiveBoons.Reset();
	Rebuild();
}

// ---------------------------------------------------------------- Points

const FGloamClassInfo& UGloamHero::ClassRow() const
{
	return GloamRules::Class(Save.HeroClass < EGloamHeroClass::Count ? Save.HeroClass : EGloamHeroClass::Wizard);
}

void UGloamHero::ResetAttributes()
{
	Save.Attributes.Reset();
	for (int32 Index = 0; Index < GloamCount<EGloamAttribute>(); ++Index)
	{
		Save.Attributes.Add(static_cast<EGloamAttribute>(Index), GloamAttributeBase(static_cast<EGloamAttribute>(Index)));
	}
	Save.AttributePoints = GloamHeroLocal::AttributePointsPerLevel * (Save.Level - 1);
}

void UGloamHero::ResetSpells()
{
	Save.SpellRanks.Reset();
	const FGloamClassInfo& Who = ClassRow();
	for (const EGloamSpell Which : GloamHeroLocal::AllSkills(Save, Who))
	{
		if (const int32 Rank = GloamHeroLocal::GiftRank(Save, Who, Which); Rank > 0)
		{
			Save.SpellRanks.Add(Which, Rank);
		}
	}
	Save.SpellPoints = GloamCalling::SpellPointsFor(Save);     // paths are kept: they sleep until the skill is at rank 6 again
}

void UGloamHero::ResetMasteries()
{
	Save.Masteries.Reset();
	Save.MasteryPoints = Save.Level - 1;
}

void UGloamHero::TidyButtons()
{
	const FGloamClassInfo& Who = ClassRow();
	Save.Buttons.SetNum(GloamConst::SpellButtons);
	TSet<EGloamSpell> Used;
	for (EGloamSpell& Spell : Save.Buttons)
	{
		if (GloamHeroLocal::IsOwnSpell(Who, Spell) && Spell != Who.Spells[0] && Save.SpellRanks.Contains(Spell) && !Used.Contains(Spell))
		{
			Used.Add(Spell);
		}
		else { Spell = EGloamSpell::None; }
	}
	GloamRules::FillBar(Who, Save.Buttons);
}

void UGloamHero::PlaceOnButton(EGloamSpell Spell)
{
	if (Spell == EGloamSpell::None || Spell == ClassRow().Spells[0] || Save.Buttons.Contains(Spell))
	{
		return;
	}
	const int32 Free = Save.Buttons.Find(EGloamSpell::None);
	if (Save.Buttons.IsValidIndex(Free))
	{
		Save.Buttons[Free] = Spell;
	}
}

bool UGloamHero::SpendAttribute(EGloamAttribute Attribute)
{
	if (Save.AttributePoints <= 0 || Attribute >= EGloamAttribute::Count)
	{
		return false;
	}
	--Save.AttributePoints;
	++Save.Attributes.FindOrAdd(Attribute, GloamAttributeBase(Attribute));
	Rebuild();
	return true;
}

bool UGloamHero::SpendSpellPoint(EGloamSpell Spell)
{
	const int32 Bought = Save.SpellRanks.FindRef(Spell);
	if (Save.SpellPoints <= 0 || !GloamCalling::Knows(Save, Spell) || Save.Level < GloamRules::Spell(Spell).UnlockLevel
		|| Bought >= GloamCalling::TopRank(Save, Spell))
	{
		return false;
	}
	--Save.SpellPoints;
	Save.SpellRanks.Add(Spell, Bought + 1);
	if (Bought == 0 && GloamCalling::IsOwn(Save, Spell))
	{
		PlaceOnButton(Spell);
	}
	Rebuild();
	return true;
}

FGloamRefundQuote UGloamHero::RefundQuote() const
{
	FGloamRefundQuote Quote;
	Quote.Cost = 20 * FMath::Min(Save.Level, GloamHeroLocal::TopHeroLevel);
	Quote.Attributes = GloamHeroLocal::AttributePointsPerLevel * (Save.Level - 1) - Save.AttributePoints;
	Quote.Skills = GloamCalling::SpellPointsFor(Save) - Save.SpellPoints;
	Quote.Masteries = Save.Level - 1 - Save.MasteryPoints;
	Quote.bHasPoints = Quote.Attributes != 0 || Quote.Skills != 0 || Save.Masteries.Num() > 0;
	return Quote;
}

bool UGloamHero::RefundAll()
{
	const FGloamRefundQuote Quote = RefundQuote();
	if (!Quote.bHasPoints || Save.Filings < Quote.Cost)
	{
		return false;
	}
	Save.Filings -= Quote.Cost;
	ResetAttributes();
	ResetSpells();
	ResetMasteries();
	TidyButtons();
	LensesHome();
	Rebuild();
	return true;
}

int32 UGloamHero::MasteryRank(FName Node) const
{
	const int32* Rank = Save.Masteries.Find(Node);
	return Rank ? *Rank : 0;
}

bool UGloamHero::CanSpendMastery(FName Node) const
{
	const FGloamMasteryNode* Row = GloamRules::FindMastery(Node);
	if (!Row || Row->HeroClass != Save.HeroClass || Save.MasteryPoints <= 0)
	{
		return false;
	}
	const int32 Rank = MasteryRank(Node);
	return Rank < (Row->MaxRank > 0 ? Row->MaxRank : GloamHeroLocal::TopHeroLevel) && GloamRulesInner::MasteryOpen(Save.Masteries, *Row);
}

bool UGloamHero::SpendMastery(FName Node)
{
	if (!CanSpendMastery(Node))
	{
		return false;
	}
	--Save.MasteryPoints;
	++Save.Masteries.FindOrAdd(Node, 0);
	Rebuild();
	return true;
}

int32 UGloamHero::RankOf(EGloamSpell Spell) const
{
	const int32* Rank = Save.SpellRanks.Find(Spell);
	return Rank && *Rank > 0 ? *Rank + Cached.BonusRanks + GloamErrands::MoreRank(Save, Spell) : 0;
}

EGloamSpell UGloamHero::SpellOn(int32 Button) const
{
	return Save.Buttons.IsValidIndex(Button) ? Save.Buttons[Button] : EGloamSpell::None;
}

bool UGloamHero::SetButton(int32 Button, EGloamSpell Spell)
{
	if (!Save.Buttons.IsValidIndex(Button))
	{
		return false;
	}
	if (Spell != EGloamSpell::None)
	{
		// A borrowed skill has its own three buttons in the second hand: GloamCalling::SetSecond.
		if (Spell == ClassRow().Spells[0] || RankOf(Spell) == 0 || !GloamCalling::IsOwn(Save, Spell))
		{
			return false;
		}
		const int32 Other = Save.Buttons.Find(Spell);
		if (Other != INDEX_NONE)
		{
			Save.Buttons[Other] = Save.Buttons[Button];
		}
	}
	Save.Buttons[Button] = Spell;
	OnChanged.Broadcast();
	return true;
}

// ---------------------------------------------------------------- Backpack and gear

int32 UGloamHero::FirstFreeCell() const
{
	return Save.Pack.IndexOfByPredicate([](const FGloamItem& Item) { return !Item.IsValid(); });
}

const FGloamItem* UGloamHero::PackItem(int32 PackIndex) const
{
	return Save.Pack.IsValidIndex(PackIndex) && Save.Pack[PackIndex].IsValid() ? &Save.Pack[PackIndex] : nullptr;
}

EGloamSlot UGloamHero::PickSlot(const FGloamItem& Item) const
{
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	if (!Base)
	{
		return EGloamSlot::None;
	}
	if (GloamRulesInner::SlotBit(Base->Slot) == GloamRulesInner::SlotBit(EGloamSlot::RingLeft))
	{
		return Worn(EGloamSlot::RingLeft).IsValid() && !Worn(EGloamSlot::RingRight).IsValid()
			? EGloamSlot::RingRight : EGloamSlot::RingLeft;
	}
	return Base->Slot;
}

bool UGloamHero::AddItem(const FGloamItem& Item)
{
	const int32 Cell = FirstFreeCell();
	if (Cell == INDEX_NONE || !GloamRules::FindBase(Item.Base))
	{
		return false;
	}
	FGloamItem Added = Item;                 // Item may live in our own pack
	if (!Added.Id.IsValid())
	{
		Added.Id = FGuid::NewGuid();
	}
	GloamCraft::NoteSet(Save, Added);
	Save.Pack[Cell] = MoveTemp(Added);
	OnChanged.Broadcast();
	return true;
}

int32 UGloamHero::FreeCells() const
{
	int32 Free = 0;
	for (const FGloamItem& Item : Save.Pack)
	{
		Free += Item.IsValid() ? 0 : 1;
	}
	return Free;
}

const FGloamItem& UGloamHero::Worn(EGloamSlot Slot) const
{
	static const FGloamItem Nothing;
	const FGloamItem* Found = Save.Worn.Find(Slot);
	return Found ? *Found : Nothing;
}

bool UGloamHero::CanWear(const FGloamItem& Item) const
{
	const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
	return Base && Base->ForClass(Save.HeroClass);
}

bool UGloamHero::EquipFromPack(int32 PackIndex, EGloamSlot Slot)
{
	const FGloamItem* Item = PackItem(PackIndex);
	if (!Item || !CanWear(*Item))
	{
		return false;
	}
	const EGloamSlot Target = Slot == EGloamSlot::None ? PickSlot(*Item) : Slot;
	if (!GloamRules::Fits(*Item, Target))
	{
		return false;
	}
	FGloamItem Incoming = MoveTemp(Save.Pack[PackIndex]);
	Incoming.bSeen = true;
	Save.Pack[PackIndex].Clear();
	if (FGloamItem* Current = Save.Worn.Find(Target); Current && Current->IsValid())
	{
		Save.Pack[PackIndex] = MoveTemp(*Current);
	}
	const FName Base = Incoming.Base;
	const FGloamNamedRow* Named = GloamArmoury::NameOf(Incoming);
	Save.Worn.Add(Target, MoveTemp(Incoming));
	if (Target == EGloamSlot::Weapon) { GloamArmoury::Held(Save, Base); }
	if (Named) { GloamArmoury::WakeIfRoom(Save, Named->Id); }
	Rebuild();
	return true;
}

bool UGloamHero::Unequip(EGloamSlot Slot)
{
	FGloamItem* Current = Save.Worn.Find(Slot);
	const int32 Cell = FirstFreeCell();
	if (!Current || !Current->IsValid() || Cell == INDEX_NONE)
	{
		return false;
	}
	Save.Pack[Cell] = MoveTemp(*Current);
	Save.Worn.Remove(Slot);
	Rebuild();
	return true;
}

bool UGloamHero::MovePack(int32 From, int32 To)
{
	if (!PackItem(From) || !Save.Pack.IsValidIndex(To) || From == To)
	{
		return false;
	}
	Save.Pack.Swap(From, To);
	OnChanged.Broadcast();
	return true;
}

FGloamItem UGloamHero::TakeFromPack(int32 PackIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	if (!Item || Item->bLocked)
	{
		return FGloamItem();
	}
	FGloamItem Taken = MoveTemp(Save.Pack[PackIndex]);
	Save.Pack[PackIndex].Clear();
	OnChanged.Broadcast();
	return Taken;
}

bool UGloamHero::Salvage(int32 PackIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	if (!Item || Item->bLocked || GloamErrands::IsSigned(Save, *Item))
	{
		return false;
	}
	const int32 Value = GloamErrands::SalvageWorth(Save, *Item);
	GloamCraft::GiveBack(Save, *Item);
	GloamArmoury::KeepStone(Save, *Item);
	GloamArmoury::PearlsBack(Save, Save.Pack[PackIndex]);
	Save.Pack[PackIndex].Clear();
	AddFilings(Value);                       // broadcasts
	return true;
}

int32 UGloamHero::SalvageBelow(EGloamRarity Rarity)
{
	int32 Count = 0;
	int32 Value = 0;
	for (FGloamItem& Item : Save.Pack)
	{
		// A piece of a set is never swept up with the rest, whatever the limit is.
		if (Item.IsValid() && !Item.bLocked && GloamRarityRank(Item.Rarity) < GloamRarityRank(Rarity) && Item.Rarity != EGloamRarity::Matched && !GloamErrands::IsSigned(Save, Item))
		{
			Value += GloamErrands::SalvageWorth(Save, Item);
			GloamCraft::GiveBack(Save, Item);
			GloamArmoury::KeepStone(Save, Item);
			GloamArmoury::PearlsBack(Save, Item);
			Item.Clear();
			++Count;
		}
	}
	if (Count > 0)
	{
		AddFilings(Value);
	}
	return Count;
}

void UGloamHero::ToggleLock(int32 PackIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	if (Item && (!Item->bLocked || !GloamErrands::IsSigned(Save, *Item)))         // what Bram has signed stays locked
	{
		Save.Pack[PackIndex].bLocked = !Save.Pack[PackIndex].bLocked;
		OnChanged.Broadcast();
	}
}

void UGloamHero::MarkSeen(int32 PackIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	if (Item && !Item->bSeen)
	{
		Save.Pack[PackIndex].bSeen = true;
		OnChanged.Broadcast();
	}
}

void UGloamHero::SortPack()
{
	GloamRulesInner::SortItems(Save.Pack);
	OnChanged.Broadcast();
}

FGloamSheet UGloamHero::Preview(const FGloamItem& Item, EGloamSlot Slot) const
{
	const EGloamSlot Target = Slot == EGloamSlot::None ? PickSlot(Item) : Slot;
	if (!GloamRules::Fits(Item, Target) || !CanWear(Item))
	{
		return Cached;
	}
	FGloamHeroSave Trial;                    // only what BuildSheet reads
	Trial.HeroClass = Save.HeroClass;
	Trial.Level = Save.Level;
	Trial.CurrentFloor = Save.CurrentFloor;
	Trial.SpellRanks = Save.SpellRanks;
	Trial.SetLenses = Save.SetLenses;
	Trial.Masteries = Save.Masteries;
	Trial.Attributes = Save.Attributes;
	Trial.Life = Save.Life;                  // habits and scars stand on the sheet
	Trial.Worn = Save.Worn;
	Trial.SecondWeapon = Save.SecondWeapon;
	Trial.Worn.Add(Target, Item);
	if (!GloamHarbour::HungBits(Save).IsEmpty()) { Trial.Id = Save.Id; }     // the museum lends its power by the id, and the pack is not in here
	return SheetFor(Trial);
}

// ---------------------------------------------------------------- Filings and the bench

void UGloamHero::AddFilings(int32 Amount)
{
	const int64 Total = static_cast<int64>(Save.Filings) + Amount;
	Save.Filings = static_cast<int32>(FMath::Clamp<int64>(Total, 0, GloamHeroLocal::TopFilings));
	OnChanged.Broadcast();
}

bool UGloamHero::SpendFilings(int32 Amount)
{
	if (Amount < 0 || Save.Filings < Amount)
	{
		return false;
	}
	Save.Filings -= Amount;
	OnChanged.Broadcast();
	return true;
}

bool UGloamHero::Reforge(int32 PackIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	const int32 Cost = GloamChart::Priced(Save, Item ? GloamRules::ReforgeCost(*Item) : 0);
	if (Cost <= 0 || Save.Filings < Cost)
	{
		return false;
	}
	// The result follows from the item, the purse and the kill count, so reloading a save does not reroll it.
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Item->Id), HashCombine(GetTypeHash(Save.Filings), GetTypeHash(Save.Kills)))));
	Save.Filings -= Cost;
	GloamRulesInner::RollAffixes(Rng, Save.Pack[PackIndex], Save.HeroClass);
	Rebuild();
	return true;
}

bool UGloamHero::Raise(int32 PackIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	const int32 Target = FMath::Min(Save.DeepestFloor, GloamHeroLocal::TopItemLevel);
	const int32 Cost = GloamChart::Priced(Save, Item ? GloamErrands::RaiseCost(Save, *Item, Target) : 0);
	if (Cost <= 0 || Save.Filings < Cost)
	{
		return false;
	}
	Save.Filings -= Cost;
	FGloamItem& Raised = Save.Pack[PackIndex];
	for (FGloamAffix& Line : Raised.Affixes)
	{
		const float Part = GloamRulesInner::AffixPart(Line.Stat, Raised.ItemLevel, Line.Value);
		Line.Value = GloamRulesInner::AffixAt(Line.Stat, Target, Part);
	}
	Raised.ItemLevel = Target;
	Rebuild();
	return true;
}

bool UGloamHero::RerollLine(int32 PackIndex, int32 AffixIndex)
{
	const FGloamItem* Item = PackItem(PackIndex);
	const int32 Cost = GloamChart::Priced(Save, Item && Item->Affixes.IsValidIndex(AffixIndex) ? GloamErrands::RerollCost(Save, *Item) : 0);
	if (Cost <= 0 || Save.Filings < Cost)
	{
		return false;
	}
	// As with a reforge, loading the save again gives the same line again.
	FRandomStream Rng(static_cast<int32>(HashCombine(HashCombine(GetTypeHash(Item->Id), GetTypeHash(Item->Rerolls * 16 + AffixIndex)),
		HashCombine(GetTypeHash(Save.Filings), GetTypeHash(Save.Kills)))));
	FGloamItem& Changed = Save.Pack[PackIndex];
	if (!GloamRulesInner::RerollOne(Rng, Changed, AffixIndex, Save.HeroClass))
	{
		return false;
	}
	++Changed.Rerolls;
	Save.Filings -= Cost;
	Rebuild();
	return true;
}

// ---------------------------------------------------------------- Lenses

void UGloamHero::RepairLenses()
{
	const auto Tidy = [](FGloamLens& Lens)
	{
		if (Lens.Kind >= EGloamLens::Count) { Lens.Kind = EGloamLens::None; }
		Lens.Quality = Lens.IsValid() ? FMath::Clamp(Lens.Quality, 1, GloamConst::LensQualities) : 1;
	};
	for (FGloamLens& Lens : Save.Lenses) { Tidy(Lens); }
	Save.Lenses.RemoveAll([](const FGloamLens& Lens) { return !Lens.IsValid(); });

	// What cannot stay in its skill goes back to the tray, even if that makes it a little fuller than it should be.
	TMap<EGloamSpell, FGloamLensRack> Kept;
	for (TPair<EGloamSpell, FGloamLensRack>& Pair : Save.SetLenses)
	{
		FGloamLensRack Rack = Pair.Value;
		Tidy(Rack.First);
		Tidy(Rack.Second);
		const bool bKnown = Save.SpellRanks.Contains(Pair.Key);        // only own skills are left in there by now
		const auto Release = [this](FGloamLens& Lens)
		{
			if (Lens.IsValid())
			{
				Save.Lenses.Add(Lens);
				Lens = FGloamLens();
			}
		};
		if (!bKnown || !GloamRules::LensFits(Rack.First.Kind, Pair.Key)) { Release(Rack.First); }
		if (!bKnown || !GloamRules::LensFits(Rack.Second.Kind, Pair.Key) || Rack.Second.Kind == Rack.First.Kind) { Release(Rack.Second); }
		if (Rack.First.IsValid() || Rack.Second.IsValid())
		{
			Kept.Add(Pair.Key, Rack);
		}
	}
	Save.SetLenses = MoveTemp(Kept);
}

void UGloamHero::LensesHome()
{
	for (auto It = Save.SetLenses.CreateIterator(); It; ++It)
	{
		const int32 Places = GloamRules::LensPlaces(RankOf(It->Key));
		FGloamLens* const Glass[] = { &It->Value.First, &It->Value.Second };
		for (int32 Place = Places; Place < 2; ++Place)
		{
			if (Glass[Place]->IsValid() && HasTrayRoom())              // without room it waits where it is
			{
				Save.Lenses.Add(*Glass[Place]);
				*Glass[Place] = FGloamLens();
			}
		}
		if (!It->Value.First.IsValid() && !It->Value.Second.IsValid())
		{
			It.RemoveCurrent();
		}
	}
}

bool UGloamHero::AddLens(const FGloamLens& Lens)
{
	if (!Lens.IsValid() || Lens.Kind >= EGloamLens::Count || !HasTrayRoom())
	{
		return false;
	}
	FGloamLens Added = Lens;                 // Lens may live in our own tray
	Added.Quality = FMath::Clamp(Added.Quality, 1, GloamConst::LensQualities);
	Save.Lenses.Add(Added);
	OnChanged.Broadcast();
	return true;
}

FGloamLens UGloamHero::LensOn(EGloamSpell Spell, int32 Place) const
{
	const FGloamLensRack* Rack = Save.SetLenses.Find(Spell);
	return !Rack || Place < 0 || Place > 1 ? FGloamLens() : Place == 0 ? Rack->First : Rack->Second;
}

bool UGloamHero::SetLens(EGloamSpell Spell, int32 Place, int32 TrayIndex)
{
	if (!Save.Lenses.IsValidIndex(TrayIndex) || Place < 0 || Place >= GloamRules::LensPlaces(RankOf(Spell)))
	{
		return false;
	}
	const FGloamLens Glass = Save.Lenses[TrayIndex];
	if (!GloamRules::LensFits(Glass.Kind, Spell) || LensOn(Spell, 1 - Place).Kind == Glass.Kind)
	{
		return false;
	}
	FGloamLensRack& Rack = Save.SetLenses.FindOrAdd(Spell);
	FGloamLens& Target = Place == 0 ? Rack.First : Rack.Second;
	if (Target.IsValid())
	{
		Save.Lenses[TrayIndex] = Target;
	}
	else
	{
		Save.Lenses.RemoveAt(TrayIndex);
	}
	Target = Glass;
	Rebuild();
	return true;
}

bool UGloamHero::TakeLens(EGloamSpell Spell, int32 Place)
{
	const FGloamLens Glass = LensOn(Spell, Place);
	if (!Glass.IsValid() || !HasTrayRoom())
	{
		return false;
	}
	FGloamLensRack& Rack = Save.SetLenses.FindChecked(Spell);
	(Place == 0 ? Rack.First : Rack.Second) = FGloamLens();
	if (!Rack.First.IsValid() && !Rack.Second.IsValid())
	{
		Save.SetLenses.Remove(Spell);
	}
	Save.Lenses.Add(Glass);
	Rebuild();
	return true;
}

bool UGloamHero::HasTrayRoom() const { return Save.Lenses.Num() < GloamErrands::TrayRoom(Save); }

bool UGloamHero::JoinLenses(int32 TrayIndex)
{
	if (!Save.Lenses.IsValidIndex(TrayIndex) || Save.Lenses[TrayIndex].Quality >= GloamConst::LensQualities)
	{
		return false;
	}
	const FGloamLens Glass = Save.Lenses[TrayIndex];
	int32 Other = INDEX_NONE;
	for (int32 Index = 0; Index < Save.Lenses.Num() && Other == INDEX_NONE; ++Index)
	{
		Other = Index != TrayIndex && Save.Lenses[Index] == Glass ? Index : INDEX_NONE;
	}
	if (Other == INDEX_NONE)
	{
		return false;
	}
	FRandomStream Rng(static_cast<int32>(HashCombine(HashCombine(GetTypeHash(Save.HeroSeed), GetTypeHash(GloamIndex(Glass.Kind) * 16 + Glass.Quality)),
		HashCombine(GetTypeHash(Save.Lenses.Num()), GetTypeHash(Save.Kills)))));       // as with a reforge: loading again changes nothing
	const int32 Up = Rng.GetFraction() < GloamErrands::JoinSkips(Save) ? 2 : 1;
	int32& Quality = Save.Lenses[FMath::Min(TrayIndex, Other)].Quality;
	Quality = FMath::Min(Quality + Up, GloamConst::LensQualities);
	Save.Lenses.RemoveAt(FMath::Max(TrayIndex, Other));
	OnChanged.Broadcast();
	return true;
}

bool UGloamHero::GrindLens(EGloamLens Kind)
{
	const int32 Price = GloamErrands::GrindPrice(Save, Kind, 1);
	const EGloamLens Second = GloamErrands::GrindsTwo(Save) ? GloamErrands::SecondLens(Save, Kind) : EGloamLens::None;
	if (Kind <= EGloamLens::None || Kind >= EGloamLens::Count || !HasTrayRoom() || Save.Filings < Price)
	{
		return false;
	}
	Save.Filings -= Price;
	FGloamLens Made;
	Made.Kind = Kind;
	Save.Lenses.Add(Made);
	if (Second != EGloamLens::None && HasTrayRoom())
	{
		Made.Kind = Second;
		Save.Lenses.Add(Made);
	}
	OnChanged.Broadcast();
	return true;
}

bool UGloamHero::SalvageLens(int32 TrayIndex)
{
	if (!Save.Lenses.IsValidIndex(TrayIndex))
	{
		return false;
	}
	const int32 Worth = GloamRules::LensWorth(Save.Lenses[TrayIndex].Quality);
	Save.Lenses.RemoveAt(TrayIndex);
	AddFilings(Worth);                       // broadcasts
	return true;
}

// ---------------------------------------------------------------- Tides and contracts

bool UGloamHero::SetTide(int32 Wanted)
{
	if (Wanted < 0 || Wanted > FMath::Min(Save.OpenTide, GloamConst::MaxTide))
	{
		return false;
	}
	Save.Tide = Wanted;
	OnChanged.Broadcast();
	return true;
}

void UGloamHero::BossBeatenAt(int32 At, EGloamFoeKind Which)
{
	Save.LastBoss = Which < EGloamFoeKind::Count ? Which : EGloamFoeKind::Siltling;
	if (At >= Save.OpenTide)
	{
		Save.OpenTide = FMath::Clamp(Save.OpenTide + 1, 0, GloamConst::MaxTide);
	}
	OnChanged.Broadcast();
}

FGloamContractState UGloamHero::FreshContract(int32 Index) const
{
	// The one that is replaced still counts as held, so the new one is always of another kind.
	const uint32 Seed = HashCombine(HashCombine(GetTypeHash(Save.HeroSeed), GetTypeHash(Save.ContractsDone * 4 + Index)),
		HashCombine(GetTypeHash(Save.Filings), GetTypeHash(Save.Kills)));
	FRandomStream Rng(static_cast<int32>(Seed));
	return GloamRules::RollContract(Rng, Save);
}

void UGloamHero::CountContract(EGloamContract Kind, int32 Count, EGloamSpell Skill, EGloamOmen Omen)
{
	if (Kind == EGloamContract::None || Count <= 0)
	{
		return;
	}
	const bool bBest = Kind == EGloamContract::ReachFloorInTide || Kind == EGloamContract::StreakOf;
	for (int32 Index = 0; Index < Save.Contracts.Num(); ++Index)
	{
		FGloamContractState& Each = Save.Contracts[Index];
		if (Each.Kind != Kind || Each.IsDone()
			|| (Kind == EGloamContract::ElitesWithSkill && Each.Skill != Skill)
			|| (Kind == EGloamContract::BeatOmen && Each.Omen != Omen)
			|| (Kind == EGloamContract::ReachFloorInTide && Save.Tide < Each.Tide))
		{
			continue;
		}
		Each.Have = bBest ? FMath::Max(Each.Have, Count) : static_cast<int32>(FMath::Min<int64>(static_cast<int64>(Each.Have) + Count, Each.Need));
		if (Each.IsDone())
		{
			// Steps on the way are not announced: smashing a crate must not rebuild every screen. They are saved with the next change.
			const FGloamContractState Done = Each;       // a listener may change the list
			OnContractDone.Broadcast(Done);
			OnChanged.Broadcast();
			return;                                      // no two contracts are of one kind
		}
	}
}

bool UGloamHero::TakeContractReward(int32 Index)
{
	if (!Save.Contracts.IsValidIndex(Index) || !Save.Contracts[Index].IsDone())
	{
		return false;
	}
	const FGloamContractState Paid = Save.Contracts[Index];
	if ((Paid.Lens.IsValid() && !HasTrayRoom()) || (Paid.bItem && FreeCells() <= 0))
	{
		return false;
	}

	// Everything changes before anybody is told, so no save can hold half of it.
	if (Paid.bItem)
	{
		FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Save.HeroSeed), HashCombine(GetTypeHash(Save.ContractsDone), GetTypeHash(Save.Kills)))));
		const int32 Level = FMath::Clamp(Save.DeepestFloor, 1, GloamHeroLocal::TopItemLevel);
		const float Roll = Rng.GetFraction();
		const EGloamRarity Rarity = Roll < 0.40f && Level >= GloamConst::MatchedFromFloor ? EGloamRarity::Matched
			: Roll > 0.80f ? EGloamRarity::Storied : EGloamRarity::Gilded;
		const int32 Cell = FirstFreeCell();
		Save.Pack[Cell] = GloamRules::RollItem(Rng, Level, Rarity, EGloamSlot::None, Save.HeroClass);
		GloamCraft::NoteSet(Save, Save.Pack[Cell]);        // it does not come through AddItem
	}
	if (Paid.Lens.IsValid())
	{
		Save.Lenses.Add(Paid.Lens);
	}
	++Save.ContractsDone;
	Save.Filings = static_cast<int32>(FMath::Clamp<int64>(static_cast<int64>(Save.Filings) + Paid.Filings, 0, GloamHeroLocal::TopFilings));
	Save.Contracts[Index] = FreshContract(Index);
	OnChanged.Broadcast();
	return true;
}

bool UGloamHero::DropContract(int32 Index)
{
	const int32 Price = GloamRules::DropContractPrice(Save);
	if (!Save.Contracts.IsValidIndex(Index) || Save.Contracts[Index].IsDone() || Save.Filings < Price)
	{
		return false;
	}
	Save.Filings -= Price;
	Save.Contracts[Index] = FreshContract(Index);
	OnChanged.Broadcast();
	return true;
}

// ---------------------------------------------------------------- Boons

void UGloamHero::AddBoon(const FGloamAffix& Boon)
{
	if (Boon.Stat < EGloamStat::Count && FMath::IsFinite(Boon.Value))
	{
		ActiveBoons.Add(Boon);
		Rebuild();
	}
}

void UGloamHero::ClearBoons()
{
	if (ActiveBoons.Num() > 0)
	{
		ActiveBoons.Reset();
		Rebuild();
	}
}
