// What heroes who stay ashore pass on to a new one, 6-G6: where they come from lies among the first three origins, and whoever takes
// that card finds the habit of the same hero among the cards of his own first habit. Nothing is saved for it but the cards themselves.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamHomeSave.h"

namespace GloamAshore
{
	using FMay = bool (*)(FName Card);                       // is there such a card in this build, and the part of the game that it needs?

	FName HabitToPass(const FGloamHeroSave& Hero);           // his first one
	// Both change the cards on the table, and only when none of those ashore is there already. True: something is different.
	bool PassOrigin(const TArray<FGloamAshore>& All, FGloamHeroSave& Hero, FMay May);
	bool PassHabit(const TArray<FGloamAshore>& All, FGloamHeroSave& Hero, FMay May);
	const FGloamAshore* PassedBy(const TArray<FGloamAshore>& All, const FGloamHeroSave& Hero, FName Card);      // null: nobody ashore
}
