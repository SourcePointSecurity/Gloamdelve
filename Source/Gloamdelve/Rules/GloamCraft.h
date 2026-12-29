// Making gear after a pattern, and improving it in five steps. Docs/DESIGN_V4.md 6.6.
//
// Making: a pattern says place, base, rarity, one part of a region (it decides one line for sure) and one part of a foe (its
// lines are three times as likely). The rest is rolled. Storied, Moonlit and Abyssal things are never made, only found.
//
// Improving: Gilded, Moonlit, Storied, Matched and Abyssal things go from step 0 to 5 and stay themselves. The lines are saved
// as they were rolled; whoever shows or adds them goes through Lines or Shown here, and what the thing has by itself through
// GloamRules::BaseStats, which knows the step.
//
// Everything here is a plain rule on the saved hero: call what changes it inside Hero->Change.
#pragma once

#include "GloamTypes.h"

namespace GloamCraft
{
	inline constexpr int32 TopStep = 5;
	inline constexpr int32 LineStep = 3;            // this step brings one more line
	inline constexpr int32 MostLines = 6;           // five found ones and that one
	inline constexpr int32 ChoiceCount = 3;
	inline constexpr float LentShare = 0.6f;        // how strong a lent power is
	inline constexpr float StrongShare = 1.15f;     // the power of a Storied or Abyssal thing at the last step

	// What something costs. In Parts stand the kinds that would really be paid.
	struct FBill
	{
		int32 Filings = 0;
		TMap<EGloamPart, int32> Parts;
		bool bStandIns = false;                     // other parts take the place of missing ones, two for one
	};

	// ---- What the steps do to a thing.
	float LineScale(const FGloamItem& Item);        // factor on all rolled lines: 1 to 1.2
	float BaseScale(const FGloamItem& Item);        // factor on the weapon damage, armour and health it has by itself: 1 to 1.04
	FGloamAffix Shown(const FGloamItem& Item, const FGloamAffix& Line);       // one of its lines as it counts, rounded as it is read
	TArray<FGloamAffix> Lines(const FGloamItem& Item);                        // all of them
	FGloamPowerMask PowerBits(const FGloamItem& Item);       // for the PowerMask of the sheet: its own power and the lent one
	float PowerShare(const FGloamItem& Item, EGloamPower Power);              // 0 when it has not got it, 0.6 lent, 1, or 1.15
	float PowerShare(const FGloamHeroSave& Hero, EGloamPower Power);          // the best of all that is worn
	FText PowerTitle(const FGloamItem& Item, EGloamPower Power);   // its name, and how strong it is when that is not as usual
	float SkillShare(float Share);                  // for powers without a number of their own: a factor on the damage of the skill they change
	int32 HowMany(int32 Full, float Share);         // for powers that give so many things more: never none
	int32 SetCount(const FGloamItem& Item);         // for how many pieces of its set it stands: 1, or 2 at the last step
	int32 MorePieces(const FGloamHeroSave& Hero, FName Set);                  // 0 or 1, however many such pieces are worn
	int32 LinesFor(const FGloamItem& Item, int32 Had, int32 Count);           // lines a reforge gives: what steps and patterns added stays
	void MarkName(FGloamItem& Item);                // "Nimble Cog Ring +2". From NameItem and Improve; safe to call again
	void RepairItem(FGloamItem& Item);              // from GloamRulesInner::RepairItem
	float Worth(const FGloamItem& Item);            // one number for tests and limits: a common line of its level is worth 1

	// ---- Improving. A place is a cell of the pack, or WornPlace of something worn.
	inline constexpr int32 WornFrom = 1000;
	inline constexpr int32 WornPlace(EGloamSlot Slot) { return WornFrom + static_cast<int32>(Slot); }
	const FGloamItem* ItemAt(const FGloamHeroSave& Hero, int32 Place);        // null for an empty place
	bool MayImprove(const FGloamItem& Item);        // its kind can be improved at all
	EGloamPart RegionPartOf(const FGloamItem& Item);                          // what improving it asks for goes by its place
	EGloamPart FoePartOf(const FGloamItem& Item);
	FBill Price(const FGloamItem& Item, int32 ToStep, int32 PartsLess = 0);   // of that one step, in its own kinds of parts
	FBill BillFor(const FGloamHeroSave& Hero, const FGloamItem& Item);        // of the next step, as this hero would pay it
	bool CanPay(const FGloamHeroSave& Hero, const FBill& Bill);
	TArray<FGloamAffix> LineChoices(const FGloamHeroSave& Hero, const FGloamItem& Item);      // for step 3; always the same three for one thing
	TArray<EGloamPower> PowerChoices(const FGloamHeroSave& Hero, const FGloamItem& Item);     // for step 5 of a Gilded thing
	int32 ChoicesFor(const FGloamHeroSave& Hero, const FGloamItem& Item);     // how many the next step offers; 0: nothing to choose
	bool Improve(FGloamHeroSave& Hero, int32 Place, int32 Choice);            // pays and does it. Choice counts from 0 and is read only where there is one
	FGloamItem Improved(const FGloamHeroSave& Hero, const FGloamItem& Item, int32 Choice);    // as it would be, for nothing
	FText StepBlurb(const FGloamItem& Item, int32 Step);                      // what that step gives

	// ---- Salvage: half of the parts of the steps comes back, in its own kinds.
	FBill Returns(const FGloamItem& Item);
	void GiveBack(FGloamHeroSave& Hero, const FGloamItem& Item);

	// ---- Making.
	struct FPattern
	{
		FName Base;
		EGloamRarity Rarity = EGloamRarity::Etched;                           // Etched, Gilded or Matched
		FName Set;                                                            // Matched only
		EGloamPart Region = EGloamPart::HallBrass;
		EGloamPart Foe = EGloamPart::ShellPlate;
	};

	int32 MadeLevel(const FGloamHeroSave& Hero);                              // two above the hero, at most the deepest floor
	FBill Price(const FGloamHeroSave& Hero, const FPattern& Pattern);
	bool MayMake(const FGloamHeroSave& Hero, const FPattern& Pattern, FText* OutWhy = nullptr);       // says what is missing
	FGloamItem Make(FGloamHeroSave& Hero, const FPattern& Pattern);           // pays, puts it into the pack and returns a copy; an empty item when it may not
	EGloamStat SureStat(FName Base, EGloamPart Region, EGloamHeroClass ForClass);             // the line this region gives this base; Count: none
	const TArray<EGloamStat>& LeansTo(EGloamPart Foe);                        // empty for a part that is of no foe
	TArray<FName> BasesFor(EGloamHeroClass Who, EGloamSlot Slot);             // rings: RingLeft
	bool KnowsSet(const FGloamHeroSave& Hero, FName Set);                     // a piece of it has been in these hands
	void NoteSet(FGloamHeroSave& Hero, const FGloamItem& Item);               // from UGloamHero::AddItem
	void Repair(FGloamHeroSave& Hero);                                        // from UGloamHero::Repair, after the items
}
