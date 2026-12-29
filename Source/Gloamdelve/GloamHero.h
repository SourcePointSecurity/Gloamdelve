// The live hero: level, points, spells, gear and backpack. Owns no actor.
// OWNER: package 1. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamPaths.h"
#include "UObject/Object.h"
#include "GloamHero.generated.h"

// A read-only price and the point pools that a full retraining returns.
struct FGloamRefundQuote
{
	int32 Cost = 0;
	int32 Attributes = 0;
	int32 Skills = 0;
	int32 Masteries = 0;
	bool bHasPoints = false;
};

UCLASS()
class UGloamHero : public UObject
{
	GENERATED_BODY()

public:
	FSimpleMulticastDelegate OnChanged;                                  // anything that affects the sheet or a screen
	FSimpleMulticastDelegate OnXpChanged;
	TMulticastDelegate<void(int32 /*NewLevel*/)> OnLevelUp;

	void LoadFrom(const FGloamHeroSave& InData);                         // repairs array sizes and missing keys
	const FGloamHeroSave& Data() const { return Save; }
	const FGloamSheet& Sheet() const { return Cached; }
	FGloamSheet SheetFor(const FGloamHeroSave& Trial) const;           // same active and permanent bonuses as the live build
	// Round four. The rules of each part are plain functions on the save (Rules/GloamCalling.h, GloamChart.h, GloamCraft.h, GloamErrands.h ...);
	// whoever calls them does it through Change, so that the sheet, the screens and the file follow.
	bool Change(TFunctionRef<bool(FGloamHeroSave&)> Edit);               // Edit returns false when it changed nothing
	int32 PathOf(EGloamSpell Spell) const;                               // 0 below the learned rank 6 or when none is chosen
	bool ChoosePath(EGloamSpell Spell, int32 Path);                      // 0 takes it back; false when there is no such path
	EGloamSpell SecondOn(int32 Place) const;                             // borrowed skill on X, Y, RB: 0..2
	void SetLasting(const TArray<FGloamAffix>& Lines);                   // from the harbour and the field book: GloamHarbour::Lasting. Only UGloamHarbour calls it

	// Progress.
	void AddXp(float Amount);
	float XpFraction() const;
	void CountKill() { ++Save.Kills; }
	void CountDeath();                                                   // loses 10% of the current level's xp
	void SetFloor(int32 Floor);                                          // also updates DeepestFloor and FloorVisits
	void AddPlayTime(float Seconds) { Save.SecondsPlayed += Seconds; }
	// 5-F2 and 5-H2, every frame, so nothing is worked out anew: the hour, and how long he has been on the floor of this visit.
	void SetWatchClock(float Clock) { Save.Below.WatchClock = Clock; }
	void AddTravelTime(int32 Visit, float Seconds) { if (Save.Below.Travels.Num() > 0 && Save.Below.Travels.Last().Visit == Visit) { Save.Below.Travels.Last().Seconds += Seconds; } }

	// Points. Each returns false and changes nothing when not allowed.
	bool SpendAttribute(EGloamAttribute Attribute);
	bool SpendSpellPoint(EGloamSpell Spell);
	FGloamRefundQuote RefundQuote() const;
	bool RefundAll();                                                    // costs filings: 20 x level; masteries too
	EGloamHeroClass HeroClass() const { return Save.HeroClass; }
	int32 MasteryRank(FName Node) const;
	int32 MasteryPoints() const { return Save.MasteryPoints; }           // unspent
	bool CanSpendMastery(FName Node) const;
	bool SpendMastery(FName Node);
	void CountBounty() { ++Save.BountiesDone; }
	void CountBoss() { ++Save.BossesFelled; }

	// Lenses. Tray indices are places in Data().Lenses. Each returns false and changes nothing when not allowed.
	bool AddLens(const FGloamLens& Lens);                                // false when the tray is full
	bool SetLens(EGloamSpell Spell, int32 Place, int32 TrayIndex);       // Place 0 or 1; the one that was there goes back to the tray
	bool TakeLens(EGloamSpell Spell, int32 Place);
	FGloamLens LensOn(EGloamSpell Spell, int32 Place) const;
	bool JoinLenses(int32 TrayIndex);                                    // with another of the same kind and quality; the result stands where the first of the two stood
	bool GrindLens(EGloamLens Kind);                                     // quality 1, for filings
	bool SalvageLens(int32 TrayIndex);

	// Tides and contracts.
	int32 Tide() const { return Save.Tide; }
	bool SetTide(int32 Tide);
	void BossBeatenAt(int32 Tide, EGloamFoeKind Which);                  // may open the next tide
	// ReachFloorInTide: Count is the floor that was reached. StreakOf: the length of the streak. Both keep the best; all others add up.
	void CountContract(EGloamContract Kind, int32 Count = 1, EGloamSpell Skill = EGloamSpell::None, EGloamOmen Omen = EGloamOmen::None);
	bool TakeContractReward(int32 Index);                                // gives everything, then rolls a new one; false when the pack or the tray has no room
	bool DropContract(int32 Index);                                      // rolls another, for filings
	void NoteFellBy(const FString& Name) { Save.LastFellBy = Name; }
	void CountMooring() { ++Save.MooringVisits; }
	TMulticastDelegate<void(const FGloamContractState&)> OnContractDone;
	int32 RankOf(EGloamSpell Spell) const;                               // points + gear; 0 = not learned
	EGloamSpell SpellOn(int32 Button) const;                             // 0..SpellButtons-1
	bool SetButton(int32 Button, EGloamSpell Spell);                     // swaps if already on another button

	// Backpack and gear. Pack indices are 0..PackSize-1.
	bool AddItem(const FGloamItem& Item);                                // false when full
	int32 FreeCells() const;
	const FGloamItem& Worn(EGloamSlot Slot) const;                       // an empty item when nothing is worn
	bool CanWear(const FGloamItem& Item) const;                          // false for the gear of another class
	bool EquipFromPack(int32 PackIndex, EGloamSlot Slot = EGloamSlot::None);  // None picks the slot itself
	bool Unequip(EGloamSlot Slot);                                       // false when the pack is full
	bool MovePack(int32 From, int32 To);
	FGloamItem TakeFromPack(int32 PackIndex);                            // empties the cell; invalid if locked
	bool Salvage(int32 PackIndex);
	int32 SalvageBelow(EGloamRarity Rarity);                             // unlocked items under this rarity; returns count
	void ToggleLock(int32 PackIndex);
	void MarkSeen(int32 PackIndex);
	void SortPack();
	FGloamSheet Preview(const FGloamItem& Item, EGloamSlot Slot) const;  // sheet as if worn

	// Filings and the Tinker's Bench.
	void AddFilings(int32 Amount);
	bool SpendFilings(int32 Amount);                                     // false and no change when short
	bool Reforge(int32 PackIndex);
	bool Raise(int32 PackIndex);                                         // item level up to DeepestFloor
	bool RerollLine(int32 PackIndex, int32 AffixIndex);

	// Boons last until the next floor and are never saved.
	void AddBoon(const FGloamAffix& Boon);
	void ClearBoons();
	const TArray<FGloamAffix>& Boons() const { return ActiveBoons; }

private:
	void Rebuild();                                                      // recompute Cached, then broadcast OnChanged
	void Repair();                                                       // makes any loaded data safe to use
	void ResetAttributes();                                              // back to the starting build, points returned
	void ResetSpells();
	void ResetMasteries();
	const FGloamClassInfo& ClassRow() const;                             // never an empty row: Repair fixes the class
	void TidyButtons();                                                  // right length, no repeats, learned spells only
	void RepairLenses();
	void LensesHome();                                                   // lenses in skills that are no longer learned go back to the tray
	bool HasTrayRoom() const;                                            // 60 places, or 90: GloamErrands::TrayRoom
	FGloamContractState FreshContract(int32 Index) const;
	void PlaceOnButton(EGloamSpell Spell);                               // next empty button, if it is not on one already
	int32 FirstFreeCell() const;
	EGloamSlot PickSlot(const FGloamItem& Item) const;                   // the slot an item goes to when none is named
	const FGloamItem* PackItem(int32 PackIndex) const;                   // null for a bad index or an empty cell

	UPROPERTY() FGloamHeroSave Save;
	TArray<FGloamAffix> ActiveBoons;
	TArray<FGloamAffix> LastingLines;
	FGloamSheet Cached;
};
