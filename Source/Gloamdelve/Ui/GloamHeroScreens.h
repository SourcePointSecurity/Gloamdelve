// Satchel, spells, attributes, masteries, the Trader and the Tinker's Bench. The pages themselves are private to the .cpp;
// open them with UGloamUi::OpenScreen.
#pragma once

#include "GloamTypes.h"

class UGloamHero;

namespace GloamHeroScreens
{
	// The slot an item goes to: an empty ring place first, then the left hand.
	EGloamSlot SlotFor(const UGloamHero& Hero, const FGloamItem& Item);
}
