// The three rooms of the Rootwell, 5-B4: root stair, well mouth and sap press. Only the plan, pure like GloamSetPieces, whose Dress
// hands these rooms over. What can be used in them is for the builder of the Rootwell.
#pragma once

#include "CoreMinimal.h"

enum class EGloamRoomSet : uint8;
struct FGloamSetPlan;
namespace GloamSetPieces { struct FScene; }

namespace GloamRootRooms
{
	bool Owns(EGloamRoomSet Set);
	// Always true for a room of ours, also when there was no place for its thing.
	bool Dress(GloamSetPieces::FScene& Scene, int32 Room, FGloamSetPlan& Out);
}
