// Borrowing and paying back at a trader's (6-C5). The trader's page has one key for it, X; everything else is the short talk.
#pragma once

#include "GloamTypes.h"

namespace GloamLender
{
	// What X says on the trader's page now; empty when he neither owes nor may borrow.
	FString Prompt(const FGloamHeroSave& Hero, int32 Price);

	// Opens the talk. Offer and Price: the thing he is looking at, INDEX_NONE for none. It is offered on credit when he is short.
	// The page is found again afterwards with the money, the thing or the receipt.
	bool Open(const UObject* WorldContext, int32 Offer, int32 Price);
}
