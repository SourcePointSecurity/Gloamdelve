// What an origin brings that belongs to other parts of round six: a bed at the harbour, a young animal, the forge. The rows are in
// GloamOrigins.cpp; here is what happens to the hero, and who says that those parts are there.
#pragma once

#include "GloamTypes.h"

namespace GloamBirthright
{
	void Introduce();                                       // once at the start of the game: which parts there are, for origins, marks and the people of the house
	void Give(FGloamHeroSave& Hero);                        // right after an origin has been chosen
	bool IsAnimal(EGloamFoeKind Kind);
	bool TakesFilings(const FGloamHeroSave& Hero, EGloamFoeKind From);      // a beast friend leaves those of animals where they are
	bool ForgeIsCursed(const FGloamHeroSave& Hero);         // the first piece of a failed apprentice; ask before it is counted
}
