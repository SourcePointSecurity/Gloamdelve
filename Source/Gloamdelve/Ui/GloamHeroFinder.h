#pragma once

#include "GloamTypes.h"

// Read-only roster filters. Uses the base class, including its two reserve skills,
// never a save's gear, training choices or lenses. Matches follow roster order.
namespace GloamHeroFinder
{
	int32 CategoryCount();
	FString Label(int32 Category);
	FString Detail(int32 Category);
	TArray<EGloamHeroClass> Matches(int32 Category);
	FString Reason(int32 Category, EGloamHeroClass Hero);
}
