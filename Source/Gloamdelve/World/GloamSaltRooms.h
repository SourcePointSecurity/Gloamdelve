// The four rooms of the Salt Stair, 5-B3: stranded ship, salt mill, salt pans and dig site. Only the plan, pure like GloamSetPieces,
// whose Dress hands these rooms over. What turns, opens or can be dug out in them is for the builder of the Salt Stair.
#pragma once

#include "CoreMinimal.h"

enum class EGloamRoomSet : uint8;
struct FGloamSetPlan;
namespace GloamSetPieces { struct FScene; }

namespace GloamSaltRooms
{
	bool Owns(EGloamRoomSet Set);
	// Always true for a room of ours, also when there was no place for its thing.
	bool Dress(GloamSetPieces::FScene& Scene, int32 Room, FGloamSetPlan& Out);
}
