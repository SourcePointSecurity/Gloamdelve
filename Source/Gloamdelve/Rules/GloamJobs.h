// Work for those who are not along (6-F4). Three offers hang at the harbour; two may be away at a time, for two to five floors.
// Six of ten come back with what was promised, a quarter with more, the rest with trouble: half the pay, and the other half lies
// guarded on a floor the hero comes through. Nobody is lost. Who goes decides what comes besides and how likely each end is.
//
// The end is rolled when they go and saved with them, so loading again changes nothing. The page shows the odds before.
// Pure; Foes/GloamCompanyKeeper pays out and puts up the trouble.
#pragma once

#include "GloamTypes.h"

namespace GloamJobs
{
	inline constexpr int32 Offered = 3;
	inline constexpr int32 MostAway = 2;
	inline constexpr int32 NewOffersAfter = 4;              // floors
	inline constexpr int32 MostWaiting = 8;                 // back and not looked at: more and nobody else goes

	enum ETag : uint32 { Strong = 1, Quick = 2, Kind = 4, Nose = 8, Water = 16, Fire = 32, Talk = 64 };
	enum class EPay : uint8 { Filings, RegionPart, FoePart, Item, Lens, Egg };

	struct FRow
	{
		FName Id;                                           // saved. Never rename
		FText Name;                                         // "Mend the sluice"
		FText Asks;                                         // at most forty words
		uint32 Tags = 0;                                    // two
		int32 Floors = 2;                                   // 2 to 5
		EPay Pays = EPay::Filings;
		FText Good;                                         // said when they are back
		FText More;
		FText Trouble;
		EGloamFoeKind Foe = EGloamFoeKind::KelpHound;       // who sits on the other half
	};
	const TArray<FRow>& Rows();
	const FRow* Row(FName Id);
	FText TagName(uint32 Tag);

	// Who can go.
	struct FWho
	{
		EGloamCompanion Who = EGloamCompanion::None;        // or
		int32 Young = 0;
	};
	uint32 TagsOf(const FGloamHeroSave& Hero, const FWho& Who);
	FText NameOf(const FGloamHeroSave& Hero, const FWho& Who);
	bool MayGo(const FGloamHeroSave& Hero, const FWho& Who, FText* OutWhy = nullptr);
	TArray<FWho> All(const FGloamHeroSave& Hero);           // everybody the hero knows, fit to go or not
	int32 AwayNow(const FGloamHeroSave& Hero);

	struct FOdds { int32 Good = 60; int32 More = 25; int32 Trouble = 15; };     // of a hundred
	int32 Suits(const FGloamHeroSave& Hero, const FRow& Row, const FWho& Who);  // 0 to 2 of the tags
	FOdds Odds(int32 Suited);

	// ---- The board.
	bool Refresh(FGloamHeroSave& Hero);                     // writes offers when it is time. Call it when a floor is done and when the page opens
	bool Send(FGloamHeroSave& Hero, int32 Offer, const FWho& Who, int32 FloorsLess = 0);
	void FloorDone(FGloamHeroSave& Hero, TArray<int32>& OutBack);               // places in Jobs of those who came home now

	// ---- What they bring. The same run always brings the same.
	struct FPay
	{
		int32 Filings = 0;
		TMap<EGloamPart, int32> Parts;
		bool bItem = false;
		EGloamRarity Rarity = EGloamRarity::Gilded;
		bool bLens = false;
		bool bEgg = false;
		float Trust = 0.f;                                  // of the one who went: from nobody but themselves
		int32 Seed = 0;                                     // for the item, the lens and the egg
		int32 Level = 1;
	};
	bool IsBack(const FGloamJobRun& Run);
	bool HasTrouble(const FGloamJobRun& Run);               // the other half is still out there
	FPay PayOf(const FGloamHeroSave& Hero, const FGloamJobRun& Run);
	FText Promise(const FRow& Row, const FGloamHeroSave& Hero, int32 Seed);   // base pay, including the actual regional material
	FText Tale(const FGloamJobRun& Run);                    // what they tell
	int32 NextTrouble(const FGloamHeroSave& Hero);          // place in Jobs, INDEX_NONE
	bool Settle(FGloamHeroSave& Hero, int32 Index);         // the guards are felled
	bool Collect(FGloamHeroSave& Hero, int32 Index, FPay& OutPay);              // takes it off the list and pays the trust

	void Repair(FGloamHeroSave& Hero);
}
