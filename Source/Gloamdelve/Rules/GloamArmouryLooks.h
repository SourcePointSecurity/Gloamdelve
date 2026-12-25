// What a thing of the great armoury looks like until art of its own is there: the picture of an older thing in the satchel, and in the
// hand one of the sixty shapes of round four. Without this a new weapon was a colored disc on the page and nothing at all in the hand.
#pragma once

#include "CoreMinimal.h"

namespace GloamArmouryLooks
{
	FName Older(FName Base);                        // an older base of the same sort and weight; the base itself when it has its own art
	TConstArrayView<const TCHAR*> Shapes(FName Base);       // without SM_Held, as in GloamHdProps; empty: the shape of the older one
}
