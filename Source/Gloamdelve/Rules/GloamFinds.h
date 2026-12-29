// What lies in a thing before it is opened, and drops that see the hero (8-B7).
//
// A foe, a chest or a bounty holds what its own dice say (GloamDice), whoever falls first. Two rules used to look at what had
// dropped before, and both are decided by lot now: which thing of a floor keeps the one Storied find, and who pays what is owed.
//
// Luck, the sheet and the skills are read once, when the floor begins (FLoad). So putting on a ring of luck helps from the next
// floor on, and swapping gear before every chest is no game any more.
//
// Pure: no world, no actors.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamFindPlace.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamDiceSave.h"

namespace GloamFinds
{
	// ---------------------------------------------------------------- Chances. The game mode reads them here too
	inline constexpr float ItemChance = 0.14f;          // of a plain foe
	inline constexpr float FilingsChance = 0.25f;
	inline constexpr float MoteChance = 0.10f;
	inline constexpr float LensFromElite = 0.14f;
	inline constexpr float LensFromLeader = 0.25f;
	inline constexpr float LensFromChest = 0.07f;
	inline constexpr float LensFromBounty = 0.22f;
	inline constexpr float SecondLensFromBoss = 0.35f;
	inline constexpr float LampfailGain = 0.5f;

	// ---------------------------------------------------------------- What the hero uses
	enum class ELean : uint8 { Free, Suits, Other };    // as it falls, for this build, for one the hero does not play
	inline constexpr float SuitsShare = 0.35f;
	inline constexpr float OtherShare = 0.15f;

	struct FEyes
	{
		FGloamPowerMask Powers;                              // one bit for each EGloamPower whose skill lies on a button
		FGloamPowerMask OtherPowers;                         // of the same class, for skills that do not
		uint64 Lines = 0;                               // one bit for each EGloamStat that suits: element powers and ways to fight
		uint64 OtherLines = 0;
		EGloamSlot Focus = EGloamSlot::None;
		EGloamSlot CatchUp = EGloamSlot::None;
		bool bFallenBehind = false;                     // even the most recent equipped item is four floors behind
		EGloamSlot Protection = EGloamSlot::None;       // oldest defence if the first offer was of no use
		TArray<FName, TInlineAllocator<4>> Sets;        // of which something is worn
	};
	FEyes EyesOf(const FGloamHeroSave& Hero);
	// An extra mark on the base metal. Independent of quality, power, level and set.
	constexpr int32 TemperPercent=18;
	bool Tempered(const FGloamItem& Item);
	// Both ring positions seek the same base items.
	EGloamSlot FocusSlot(EGloamSlot Slot);
	bool ToggleFocus(FGloamHeroSave& Hero, EGloamSlot Slot);
	FString FocusName(EGloamSlot Slot);
	EGloamSlot WeighSlot(const FEyes& Eyes, FRandomStream& Rng);
	bool SkillsOf(EGloamPower Power, TArray<EGloamSpell, TInlineAllocator<2>>& Out);     // which skills a power needs; false: any hero can use it
	bool IsFamilyLine(EGloamStat Stat);                 // an element, or one of the twelve ways to fight

	// Something makes one power likelier where a power is drawn: the sought item (9-A8), the place where a name is heard (11-D2).
	// Helps never add up: for each power the strongest one counts.
	struct FHelp { EGloamPower Power = EGloamPower::None; float Times = 1.f; };

	// ---------------------------------------------------------------- One floor
	struct FLoad
	{
		int32 Seed = 0;
		int32 Floor = 1;
		int32 Tide = 0;
		float Luck = 0.f;                               // AGloamGameMode::LuckNow(0) when the floor begins
		bool bLampfail = false;
		bool bBossFloor = false;
		bool bSalvor = false;                           // one item more from elites, bosses and chests
		int32 MoreItems = 0;                            // of an elite, from omens
		EGloamHeroClass Class = EGloamHeroClass::Count;
		FEyes Eyes;
		TArray<FHelp> Helps;
		EGloamBiome Region = EGloamBiome::Count;        // names are three times as likely where they belong ...
		EGloamFoeKind Boss = EGloamFoeKind::Count;      // ... and from the boss they belong to, the one of this floor
		FGloamFinder Finder;                            // weapons: what he fights with, and what he has never held
		bool bKnowsFinder = false;
		TFunction<EGloamSlot(FRandomStream&)> SlotOf;   // what the past of a floor likes to give (5-C2). Unset: any slot. Only its dice may decide
	};

	enum class EGiver : uint8 { Foe, Elite, Boss, Chest, Bounty, Other };

	// One thing that gives something. Who and Which are those of its turn.
	struct FGiver
	{
		GloamDice::EWho Who = GloamDice::EWho::Foe;
		int32 Which = 0;
		EGiver Kind = EGiver::Foe;
		bool bLeader = false;                           // of a pack
		int32 Count = 1;                                // items, of a chest or of Other
		float ExtraLuck = 0.f;                          // of Other
		EGloamRarity AtLeast = EGloamRarity::Plain;     // of a chest, a bounty or Other
	};

	// On a floor without a boss one thing keeps its Storied find, the others that would have one give the next kind below. Of all
	// that stand there at the start the lowest lot decides. What comes later (a wave, the chest of an event) gets it only when nobody
	// has it, and is told so when it comes, not when it falls. So the order in which things fall changes nothing.
	class FKeeper
	{
	public:
		void Fill(const FLoad& Load, TConstArrayView<FGiver> Givers);
		void Offer(const FLoad& Load, const FGiver& Late);
		bool Keeps(uint32 Lot) const { return bHeld && Lot == Held; }
		bool IsHeld() const { return bHeld; }
		// For a floor that is kept (5-A1): who keeps it was decided when the floor began, and stays decided.
		uint32 GetLot() const { return Held; }
		void Restore(bool bIsHeld, uint32 Lot) { bHeld = bIsHeld; Held = bIsHeld ? Lot : 0; }
		static uint32 LotOf(int32 Seed, const FGiver& Giver, int32 Item);

	private:
		static bool LowestLot(const FLoad& Load, const FGiver& Giver, uint32& Out);
		uint32 Held = 0;
		bool bHeld = false;
	};

	struct FFound
	{
		TArray<FGloamItem> Items;
		TArray<FGloamLens> Lenses;
		int32 Filings = 0;                              // one heap
		int32 Motes = 0;
	};
	FFound Open(const FLoad& Load, const FGiver& Giver, const FKeeper& Keeper);
	// A chest shows its best thing from across the room.
	EGloamRarity Best(const FLoad& Load, const FGiver& Chest, const FKeeper& Keeper);

	// One item with the lean of 8-B7. Without eyes (a trader, whose offers are made again from their dice) it is GloamRules::RollItem.
	FGloamItem Roll(int32 Dice, int32 ItemLevel, EGloamRarity Rarity, EGloamHeroClass Class, const FEyes* Eyes, TConstArrayView<FHelp> Helps = {}, ELean* OutLean = nullptr, EGloamSlot Slot = EGloamSlot::None,
		const FGloamFindPlace* Place = nullptr);
	ELean LeanOf(int32 Dice);
	bool Suits(const FGloamItem& Item, const FEyes& Eyes, ELean Way);       // its power, its set or one of its family lines does

	// ---------------------------------------------------------------- An end to bad luck
	inline constexpr int32 StoriedAfter = 25;           // floors
	inline constexpr int32 RedAfter = 12;               // roads past floor 25

	bool OwesStoried(const FGloamOwed& Owed);           // the next elite has one, besides all it has anyway
	bool OwesRed(const FGloamOwed& Owed, int32 Floor);  // the boss of this floor has one
	FGloamItem Pay(const FLoad& Load, EGloamRarity Rarity);        // the same one whoever falls first
	void Note(FGloamOwed& Owed, EGloamRarity Dropped);  // for everything that drops
	void FloorDone(FGloamOwed& Owed);                   // the hero has gone down from a floor
	void RoadDone(FGloamOwed& Owed, int32 LastFloor);   // the boss at the end of a road has fallen, and its things lie there
	void Repair(FGloamOwed& Owed);
	TArray<FText> BenchLines(const FGloamOwed& Owed, int32 DeepestFloor);
}
