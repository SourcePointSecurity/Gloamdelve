// Round six in the play view: what stands before the hero and what it wants (above the prompt), the ring that fills while he holds
// the button, the face of a lock, and the colour of a brew in the vials beside the health. Called by Ui/GloamHud.cpp.
#pragma once

#include "CoreMinimal.h"

class FGloamGui;
class UObject;

namespace GloamTradeDial
{
	void Draw(FGloamGui& G, const UObject* WorldContext, bool bPrompt);     // bPrompt: the word "press A" stands there
	bool HidesPrompt(const UObject* WorldContext);                          // both hands are busy
	void Flasks(FGloamGui& G, const UObject* WorldContext, float X, float Y, float Pitch, int32 Tonics);       // over the vials: X the middle of the first, Y its top
}
