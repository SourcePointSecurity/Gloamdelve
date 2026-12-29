// The chart: after every boss the hero chooses one of three roads for the next five floors. Docs/DESIGN_V4.md 6.1.
// Everything here is a plain rule on the saved hero. What a road does to a floor that is being built stands in World/GloamRoads,
// the page that shows it in Ui/GloamChartPage.
//
// A stretch is five floors: 1 to 5, 6 to 10 and so on. Its number begins at 1 and its last floor has a boss.
//
// Saved in Chart of the hero. The few things that struct has no room for stand in Goals, under names that begin with "Chart.".
// All dice come from HeroSeed and the number of the stretch, so loading again never rolls again.
#pragma once

#include "GloamTypes.h"

namespace GloamChart
{
	inline constexpr int32 Floors = GloamConst::BossEvery;
	inline constexpr int32 StillUntil = 3;              // stretches in which Still Water is always offered: down to floor 15
	inline constexpr int32 RegionsFrom = 8;             // from this stretch on, floor 36, each road leads through a region of its own
	inline constexpr int32 LandsFirst = 4;              // the Salt Stair and the Rootwell come from this stretch on, floor 16
	inline constexpr int32 DrownedFrom = 11;            // from floor 51 on a drowned road lies beside the others
	inline constexpr int32 MostWalked = 40;
	inline constexpr int32 TopStretch = 2000;           // no loop below runs further than this, whatever a save says

	// What a road does to its floors. Shares are factors, Luck is added to what there is.
	struct FRules
	{
		float FoeHealth = 1.f;
		float FoeDamage = 1.f;
		float FoeCount = 1.f;
		float Luck = 0.f;
		float Xp = 1.f;
		float Parts = 1.f;                              // how often foes leave a part
		float Prices = 1.f;                             // trader, bench, and Marrow and Bram while the hero is on this road
		int32 MoreChests = 0;                           // on every floor without a boss; may be negative
		int32 MoreSecrets = 0;
		int32 Omens = 0;                                // on every floor without a boss, besides those of the tide
		bool bAllGroups = false;                        // every pack has a leader and a plan
		bool bBeast = false;                            // one marked beast on every floor
		bool bNoChampions = false;
		bool bTrader = false;                           // trader or bench on the second and fourth floor
		bool bCart = false;                             // the smuggler once
		// Besides what the seams page asks for.
		float EliteChance = 0.f;                        // for each pack; 0: as everywhere
		float Elites = 1.f;                             // factor on that chance
		float WakeReach = 0.f;                          // how far a woken foe wakes others; 0: as everywhere
		int32 Deeper = 0;                               // foes are as strong as this many floors further down
	};
	const FRules& Of(EGloamRoad Road);

	// Floors and stretches.
	int32 StretchOf(int32 Floor);                       // from 1
	int32 StepOf(int32 Floor);                          // 1 to 5 inside the stretch
	int32 LastFloorOf(int32 Stretch);                   // the one with the boss

	// The way of a chart. Roll does nothing when this stretch lies on the table already.
	void Roll(FGloamHeroSave& Hero, int32 Stretch, int32 HowMany);
	TArray<EGloamRoad> OffersFor(const FGloamHeroSave& Hero, int32 Stretch, int32 HowMany);     // what Roll would lay out
	bool NeedsChoice(const FGloamHeroSave& Hero);       // asked at the bell and at the hatch
	bool IsOpen(const FGloamHeroSave& Hero);            // roads lie on the table and none is taken yet
	int32 StretchToChoose(const FGloamHeroSave& Hero);  // the stretch NeedsChoice speaks of; 0: none
	bool Take(FGloamHeroSave& Hero, EGloamRoad Road);
	bool Settle(FGloamHeroSave& Hero, int32 Floor);     // the hero goes down without having chosen: Still Water. False: nothing to settle
	bool MayCross(const FGloamHeroSave& Hero, int32 Floor);
	bool Cross(FGloamHeroSave& Hero, EGloamRoad Road);  // for the rest of the stretch
	bool MayRedraw(const FGloamHeroSave& Hero);         // Orla's fifth errand: once a stretch
	bool Redraw(FGloamHeroSave& Hero, int32 HowMany);
	EGloamRoad RoadAt(const FGloamHeroSave& Hero, int32 Floor);    // the one that was chosen for this floor; None: none was

	// Regions.
	EGloamBiome BiomeOf(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road);
	EGloamBiome BiomeAt(const FGloamHeroSave& Hero, int32 Floor);  // on the road that was chosen for it
	int32 LandsFromFor(const FGloamHeroSave& Hero);     // the first floor on which a hero of an older version may meet the regions of round five: after the next boss
	TArray<EGloamBiome> BossRegions(const FGloamHeroSave& Hero, int32 Stretch, EGloamRoad LastRoad = EGloamRoad::None);     // where each boss up to this stretch lives; LastRoad: as if it were taken for the last one

	// Shares that errands have a word in.
	float LuckOf(const FGloamHeroSave& Hero, EGloamRoad Road);
	int32 OmensOn(const FGloamHeroSave& Hero, EGloamRoad Road, int32 Floor);
	float PriceShare(const FGloamHeroSave& Hero);       // on the floor the hero stands on or would go back to
	int32 Priced(const FGloamHeroSave& Hero, int32 Price);         // never below 1 when it was above 0

	// ---- What waits at the end of a road.
	inline constexpr int32 PrizeChoices = 3;
	inline constexpr int32 MostOwed = 3;                // prizes that may wait for a hero with a full satchel
	inline constexpr int32 MostKept = 2;

	struct FReward
	{
		bool bGiven = false;                            // false: this boss ends no road
		EGloamRoad Road = EGloamRoad::None;
		int32 Stretch = 0;
		bool bHalf = false;                             // crossed, and Orla has a word for that
		int32 AtlasSeals = 0;                            // new lifetime total, 0 if already sealed
		int32 AtlasStock = 0;                            // parts of each sealed land, paid every six
		bool bPrize = false;                            // three items to choose from wait on the chart
		bool bToken = false;                            // of the boss that fell
		bool bTonic = false;                            // at the start of the next stretch
		bool bGauge = false;
		int32 LensQuality = 0;                          // at least
		EGloamFoeKind Page = EGloamFoeKind::Count;      // the hardest foe of the stretch, for the field book
		int32 Keeps = 0;                                // offers Marrow puts aside
	};
	// The boss of this floor has fallen: pays what stands in the hero (token, lens, prize, promises), and lays out the next roads.
	// The rest (the page in the field book, words) is for the caller. A second call for the same stretch gives nothing.
	FReward BossFelled(FGloamHeroSave& Hero, int32 Floor, EGloamFoeKind Boss, int32 HowMany);

	EGloamRoad EndedRoad(const FGloamHeroSave& Hero, int32 Floor);         // the road that led to this boss; None when it was met by the bell

	bool PrizeWaits(const FGloamHeroSave& Hero);
	int32 PrizeStretch(const FGloamHeroSave& Hero);     // of the one that is handed out first; 0: none
	FGloamItem Prize(const FGloamHeroSave& Hero, int32 Index);     // 0 to 2, always the same three
	bool PrizeTaken(FGloamHeroSave& Hero);              // after the item is in the satchel
	bool GiftDue(const FGloamHeroSave& Hero, int32 Floor, bool& bOutGauge);      // of Still Water, on the first floor of the next stretch
	bool GiftGiven(FGloamHeroSave& Hero);
	bool NoteFoe(FGloamHeroSave& Hero, EGloamFoeKind Kind);        // true when it is harder than any before in this stretch
	EGloamFoeKind HardestFoe(const FGloamHeroSave& Hero);          // Count: none yet

	// What Marrow keeps: the dice an offer was made from, so that the same item can be made again.
	struct FKept { int32 Dice = 0; int32 Floor = 1; int32 Tide = 0; bool bFirst = false; bool IsValid() const { return Floor > 0; } };
	int32 KeepsLeft(const FGloamHeroSave& Hero);
	TArray<FKept> Kept(const FGloamHeroSave& Hero);
	bool Keep(FGloamHeroSave& Hero, const FKept& Offer);
	bool Unkeep(FGloamHeroSave& Hero, int32 Dice);      // bought, or given back
	FGloamItem OfferItem(const FKept& Offer, EGloamHeroClass Class);

	void Repair(FGloamHeroSave& Hero);                  // from UGloamHero::Repair

	// ---- Words. Each road says in three lines what changes; the numbers in them come from Of.
	FText Name(EGloamRoad Road);
	FText Blurb(EGloamRoad Road);                       // one sentence
	TArray<FText> Lines(const FGloamHeroSave& Hero, EGloamRoad Road);
	FText AtTheEnd(EGloamRoad Road);
	FName Icon(EGloamRoad Road);                        // T_Icon_Road_<enum name>, may be missing
	FString Letter(EGloamRoad Road);                    // for when it is
	FLinearColor Colour(EGloamRoad Road);

	// ---- One stretch walked with numbers only, the same dice each time: how much a road is worth for the time it takes.
	struct FHaul
	{
		float Xp = 0.f;                                 // in siltlings of the floor
		float Items = 0.f;                              // in filings Marrow would ask for them
		float Filings = 0.f;                            // found, and saved by lower prices
		float Minutes = 0.f;
		int32 Foes = 0;
		int32 Elites = 0;
		int32 Chests = 0;
		int32 Secrets = 0;
		int32 Pieces = 0;                               // items
		int32 Good = 0;                                 // of them Gilded or better
		int32 Lenses = 0;
		int32 Parts = 0;

		void Add(const FHaul& Other);
	};
	FHaul Walk(EGloamRoad Road, int32 Stretch, int32 Seed);
	FHaul Average(EGloamRoad Road, int32 Stretch, int32 Seeds);
	float WorthPerMinute(const FHaul& Haul, const FHaul& Plain);   // 1: as much as the same stretch without a road
}
