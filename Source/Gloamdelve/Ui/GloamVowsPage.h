// The page of the vows (6-A6), opened from the bell: three promises to choose from, the one that holds, and the thanks for one that was kept.
// Private to Ui. The rules are in Rules/GloamVows.h.
#pragma once

#include "GloamTypes.h"
#include "Templates/SharedPointer.h"

class FGloamPage;
class UGloamHero;

TSharedPtr<FGloamPage> MakeGloamVowsPage();

namespace GloamVowsPage
{
	// The button at the bell: what it is called, what stands under it, and whether there is something to do.
	struct FDoor
	{
		FString Under;
		bool bCalls = false;
	};
	FDoor Door(const UGloamHero& Hero);
}
