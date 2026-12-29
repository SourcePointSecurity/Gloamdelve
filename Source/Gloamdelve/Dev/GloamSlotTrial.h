// Only used by a non-shipping tour with its own marked user directory.
#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace GloamSlotTrial
{
	bool Step(UWorld* World, const FString& Action);
}
