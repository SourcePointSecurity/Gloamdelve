// Choices as they stand in a hero's save: which floors have a crossing, which echo comes when, what is owed, what was heard.
// Plain functions on the save, without a world; whoever calls them does it through UGloamHero::Change. ROUND_6.md, C1 to C6.
//
// A STEP is a floor entered. Floors that are tried again belong to the same step, so a fall never rolls anything again.
// All dice come from the number of the hero and the step.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamStoryCore.h"

struct FGloamHarbourSave;

namespace GloamChoices
{
	inline constexpr int32 MostMade = 12;
	inline constexpr int32 MostLately = 12;
	inline constexpr int32 WorkSteps = 4;               // to work a debt off
	inline constexpr int32 OriginDebt = 600;
	inline constexpr int32 AngryFrom = 3;               // the collector's third call does not begin with words
	inline constexpr int32 ListeningTells = 2;          // the grade that hears which rumour is false

	// Once, before the first hero is loaded or born: opens the crossing's row in the floor menu, and tells the life of a hero that
	// there are echoes and debts now, and what of them is still open. Parts that are not in the game are left out.
	void Introduce();

	// ---- The floor
	// The hero comes to this floor. False when it is the same step as before. Called once the floor and its number are settled and
	// before it is built (AGloamGameMode::MakeFloor). Asks the floor menu for a crossing when one is due.
	bool Enter(FGloamHeroSave& Hero, int32 Floor);
	uint32 SeedOf(const FGloamHeroSave& Hero, uint32 Salt);      // of this step
	bool WantsCrossing(const FGloamHeroSave& Hero, int32 Floor);

	// The crossing of this step. bPlace: the floor menu has given it a place. None when there is none, or it has been answered.
	FName CrossingHere(FGloamHeroSave& Hero, const TArray<FName>& Pile, EGloamBiome Land, int32 Floor, bool bPlace);
	void MovePile(FGloamHarbourSave& Harbour, FName Crossing);

	// ---- An answer: what it costs in filings is paid, what it plants is planted, and it is written down. False when the hero
	// cannot give it, and then nothing has changed. Tonics, health and what the answer does belong to the world.
	bool Answer(FGloamHeroSave& Hero, const GloamStoryCore::FStory& Story, const GloamStoryCore::FOffer& Offer, int32 Floor);
	bool Plant(FGloamHeroSave& Hero, FName Echo, FName From, int32 Floor);
	void EchoIsOver(FGloamHeroSave& Hero);
	// This floor has no room for anybody, such as a barge: what was to happen here happens on the next one.
	void Postpone(FGloamHeroSave& Hero, bool bCrossing);

	// ---- Debts
	int32 Owing(const FGloamHeroSave& Hero);            // all of them together
	bool MayBorrow(const FGloamHeroSave& Hero);
	bool Borrow(FGloamHeroSave& Hero, int32 Amount, bool bAsFilings);        // false: a thing was taken on credit, and no filings are handed out
	int32 NextToPay(const FGloamHeroSave& Hero);        // index of the one that is due first; INDEX_NONE without debts
	bool Repay(FGloamHeroSave& Hero, int32 Index);      // all of it; false when he is short
	int32 LateOne(const FGloamHeroSave& Hero);          // index of a debt the collector comes for on this floor; INDEX_NONE for none
	void Called(FGloamHeroSave& Hero, int32 Index);     // she has come
	bool TakeWork(FGloamHeroSave& Hero, int32 Index);
	bool Worked(FGloamHeroSave& Hero, GloamStoryCore::EWork Work, int32 By);  // true when a debt has just been worked off
	void Forgive(FGloamHeroSave& Hero, int32 Index);    // the collector has been beaten
	int32 StepsLeft(const FGloamHeroSave& Hero, const FGloamDebt& Debt);
	FText DebtLine(const FGloamHeroSave& Hero, const FGloamDebt& Debt);

	// ---- Rumours
	// The three rumours of the roads that lie on the chart. Does nothing when they have been told already.
	bool Listen(FGloamHeroSave& Hero);
	bool KnowsFalse(const FGloamHeroSave& Hero);
	FText RumourLine(const FGloamRumour& Rumour);
	const FGloamRumour* RumourOf(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road);     // told about this floor of this road, whether true or not

	// ---- For the life page: what is still open, in one line each
	TArray<FText> Matters(const FGloamHeroSave& Hero);

	void Repair(FGloamHeroSave& Hero);
	void RepairPile(TArray<FName>& Pile);
}
