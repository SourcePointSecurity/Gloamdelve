// What the play screen shows over the head of the companion: health while it is hurt, and while it is down the seconds until
// it gets up by itself, with a ring that fills while the hero stands by.
#pragma once

#include "CoreMinimal.h"

class FGloamGui;
class UObject;

namespace GloamCompanionMark
{
	void Draw(FGloamGui& G, const UObject* WorldContext);       // one line in UGloamHud::NativePaint
}
