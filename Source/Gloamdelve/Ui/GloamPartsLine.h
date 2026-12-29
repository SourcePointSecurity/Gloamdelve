// Two small things of the harbour in the play view: the line that says which parts were just picked up, and the brews that are
// left of this stretch, beside the tonics. Called by Ui/GloamHud.cpp.
#pragma once

#include "CoreMinimal.h"

class FGloamGui;
class UObject;

namespace GloamPartsLine
{
	void Draw(FGloamGui& G, const UObject* WorldContext, bool bShowingPrompt);                               // above the bar of experience
	void Brews(FGloamGui& G, const UObject* WorldContext, float X, float MiddleY);      // from X to the right
	int32 BrewsMost(const UObject* WorldContext);                                       // places in that row, full or empty
}
