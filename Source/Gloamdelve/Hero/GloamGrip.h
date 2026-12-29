#pragma once

#include "CoreMinimal.h"

namespace GloamGrip
{
	// A weapon may be equipped, mirrored as a twin, or lent by another class.
	// Its mesh determines its handle origin independently of the wielder.
	FTransform OnPalm(FName MeshName, const FVector& DefaultShift);
}
