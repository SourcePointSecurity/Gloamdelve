// The marks of the three powers on the play screen (6-D1): each has its own shape as well as its own colour, so that nobody needs
// to tell colours apart. A square seal is the Brass Office, a ring with a drop is the Low Choir, a split arrowhead is the Free Hands.
// Over the head of whoever fights a war, stands at peace, helps, or has not noticed the hero yet; and, in a war, one bar for each
// side at the top of the screen.
#pragma once

#include "GloamTypes.h"
#include "Foes/GloamPowerRules.h"

class FGloamGui;
class UObject;

namespace GloamPowerMarks
{
	void Draw(FGloamGui& G, const UObject* WorldContext);       // one line in UGloamHud::NativePaint
	// Also for pages: the chart, commissions. Size is half its height.
	void Mark(FGloamGui& G, const FVector2f& At, float Size, GloamPowerRules::EPower Power, float A = 1.f);
}
