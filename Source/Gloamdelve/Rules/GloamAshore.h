// Heroes who stay ashore. From level 40 on a hero may settle: he lives in the harbour of all your other heroes, with a name, a place
// by the rail and one service of his class, once in each of their descents. At most three. His own file stays as it is; who plays
// him again brings him back, and nothing is lost either way. Round six, G6.
//
// The list lives in the harbour's file (FGloamHarbourSave::Ashore), so everything here takes the list and not the harbour: change
// it inside UGloamHarbour::Change.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamHomeSave.h"

namespace GloamAshore
{
	inline constexpr int32 Most = 3;
	inline constexpr int32 LevelNeeded = 40;

	bool MaySettle(const TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, FText* OutWhy = nullptr);
	bool Settle(TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, FName Origin = NAME_None, FName Habit = NAME_None);
	bool ComeBack(TArray<FGloamAshore>& All, const FGuid& HeroId);         // he is played again, or was sent for
	const FGloamAshore* Find(const TArray<FGloamAshore>& All, const FGuid& HeroId);

	EGloamHeroClass ClassOf(const FGloamAshore& One);                      // Count: a class this build does not know
	FText Offers(const FGloamAshore& One);                                 // what he does, one line
	bool MayHelp(const FGloamAshore& One, const FGloamHeroSave& Hero, FText* OutWhy = nullptr);
	// Marks him, and gives the hero what he gives. Both saves change, so the caller holds both.
	bool Help(FGloamAshore& One, FGloamHeroSave& Hero, FText& OutLine);
	FText Line(const FGloamAshore& One, int32 Roll);                       // what he says by the rail

	// For the birth of a new hero: what those ashore pass on. Origins and habits by name, no name twice.
	struct FCard { FGuid From; FName Origin; FName Habit; FText Who; };
	TArray<FCard> Cards(const TArray<FGloamAshore>& All);

	void Repair(TArray<FGloamAshore>& All);                                // from GloamHarbour::Repair
}
