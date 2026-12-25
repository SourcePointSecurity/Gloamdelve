// The vow on the play screen: one line among the others on the right, and only when it matters. Open the map and it always stands there.
#pragma once

#include "GloamTypes.h"

class FGloamGui;
class UObject;

namespace GloamVowMark
{
	float Draw(FGloamGui& G, const UObject* WorldContext, float Edge, float Y, bool bAll);      // one line in UGloamHud::DrawFloor; gives the next free height
}
