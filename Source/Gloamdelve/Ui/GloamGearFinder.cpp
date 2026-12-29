#include "Ui/GloamGearFinder.h"

#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamStarSigns.h"
#include "Ui/GloamHeroScreens.h"

void FGloamGearFinder::Open(const UGloamHero& Who, int32 From)
{
	for (auto& List : Matches) { List.Reset(); }
	const auto& Save = Who.Data();
	const auto& Now = Who.Sheet();
	using S = EGloamSlot;
	for (int32 I = 0; I < Save.Pack.Num(); ++I)
	{
		const FGloamItem& Item = Save.Pack[I];
		if (!Item.IsValid()) { continue; }
		const S Target = GloamHeroScreens::SlotFor(Who, Item);
		const bool bFits = Target != S::None && Who.CanWear(Item);
		const FMatch Picked{ I, bFits ? Target : S::None };
		Matches[All].Add(Picked);
		if (Item.bLocked) { Matches[Locked].Add(Picked); }
		if (!Item.Set.IsNone()) { Matches[Sets].Add(Picked); }
		if (GloamRarityRank(Item.Rarity) >= GloamRarityRank(EGloamRarity::Moonlit)) { Matches[Rare].Add(Picked); }
		if (Target == S::None) { continue; }
		if (GloamFinds::FocusSlot(Target) == GloamFinds::FocusSlot(Save.LootFocus)) { Matches[Favoured].Add(Picked); }
		switch (Target)
		{
		case S::Weapon: Matches[Weapons].Add(Picked); break;
		case S::Offhand: Matches[Shields].Add(Picked); break;
		case S::RingLeft: case S::RingRight: case S::Amulet: Matches[Jewellery].Add(Picked); break;
		default: Matches[Armour].Add(Picked); break;
		}
		if (!bFits) { continue; }

		// Compare a ring against either hand when both are full. Keep a single
		// result per item and present the actual swap behind the best number.
		FMatch Attack = Picked, Guard = Picked;
		S Match = S::None;
		auto Assess = [&](S Slot)
		{
			if (Match == S::None && GloamStarSigns::PairedAfter(Save, Item, Slot)) { Match = Slot; }
			const FGloamSheet After = Who.Preview(Item, Slot);
			const float Hits = After.DamagePerSecond / FMath::Max(.01f, Now.DamagePerSecond) - 1.f;
			const float Takes = After.Toughness / FMath::Max(.01f, Now.Toughness) - 1.f;
			if (Hits > Attack.Score) { Attack = {I, Slot, Hits}; }
			if (Takes > Guard.Score) { Guard = {I, Slot, Takes}; }
		};
		Assess(Target);
		if (Target == S::RingLeft && Who.Worn(S::RingLeft).IsValid() && Who.Worn(S::RingRight).IsValid()) { Assess(S::RingRight); }
		if (Attack.Score >= .0005f) { Matches[Damage].Add(Attack); }
		if (Guard.Score >= .0005f) { Matches[Toughness].Add(Guard); }
		if (Match != S::None) { Matches[Stars].Add(FMatch{I, Match}); }
	}
	auto Higher = [](const FMatch& A, const FMatch& B)
	{
		return A.Score == B.Score ? A.Index < B.Index : A.Score > B.Score;
	};
	Matches[Damage].Sort(Higher);
	Matches[Toughness].Sort(Higher);
	bOpen = true;
	Group(All);
	Pick(From);
}

bool FGloamGearFinder::Includes(int32 Index) const
{
	return Matches[Choice].ContainsByPredicate([Index](const FMatch& M) { return M.Index == Index; });
}

bool FGloamGearFinder::Pick(int32 Index)
{
	const int32 Where = Matches[Choice].IndexOfByPredicate([Index](const FMatch& M) { return M.Index == Index; });
	if (Where == INDEX_NONE) { return false; }
	Current = Where;
	return true;
}

void FGloamGearFinder::Group(int32 Which)
{
	Choice = static_cast<EFilter>((Which % Count + Count) % Count);
	Current = Matches[Choice].IsEmpty() ? INDEX_NONE : 0;
}

void FGloamGearFinder::Next(int32 Step)
{
	const int32 Size = Total(Choice);
	if (Size > 0) { Current = (Current + Step % Size + Size) % Size; }
}

const TCHAR* FGloamGearFinder::Name(EFilter Filter)
{
	static constexpr const TCHAR* Labels[] = {
		TEXT("Everything"), TEXT("Higher damage"), TEXT("More toughness"), TEXT("Star pairs"),
		TEXT("Loot focus"), TEXT("Weapons"), TEXT("Off-hands"), TEXT("Armor"),
		TEXT("Rings and amulets"), TEXT("Set pieces"), TEXT("Moonlit or better"), TEXT("Locked") };
	static_assert(UE_ARRAY_COUNT(Labels) == Count);
	return Labels[Filter];
}

const TCHAR* FGloamGearFinder::Tip(EFilter Filter)
{
	static constexpr const TCHAR* Notes[] = {
		TEXT("Browse every piece in your satchel. Nothing moves while you look."),
		TEXT("The biggest gain in damage per second comes first. Check toughness before swapping."),
		TEXT("The biggest gain in toughness comes first. Check damage before swapping."),
		TEXT("These pieces match a star on gear you would keep wearing. A sign grants its pair bonus once."),
		TEXT("Matches your chosen slot. Use Y on a worn slot in the satchel to change your focus."),
		TEXT("Check the weapon type on its card. Edge, Point and Weight work best against different hides."),
		TEXT("Find a companion for your main weapon. Check the class requirements before equipping."),
		TEXT("Helmets, chest pieces, gloves and boots. The comparison includes the stars you would gain or lose."),
		TEXT("Both rings count. When both hands are full, compare either ring before deciding."),
		TEXT("Matched gear gains a bonus in pairs. Check the card for the pieces you already wear."),
		TEXT("Moonlit, Storied, Matched and Abyssal gear, including items for another hero."),
		TEXT("Locked items are safe from dropping and salvage. Press Y on a find in the satchel to unlock it.") };
	static_assert(UE_ARRAY_COUNT(Notes) == Count);
	return Notes[Filter];
}
