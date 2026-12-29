// Resolve the same physical kit for construction, warmup and destruction.
// The first seabed predates the SM_<kit>_<piece> convention.
#pragma once

#include "GloamTypes.h"

namespace GloamArchitecture
{
	inline constexpr const TCHAR* Roles[] = {
		TEXT("Floor"), TEXT("FloorAlt"), TEXT("FloorPath"), TEXT("Wall"), TEXT("WallAlt"), TEXT("WallLow"),
		TEXT("Light"), TEXT("Pillar"), TEXT("Tall"), TEXT("Low"), TEXT("Big"), TEXT("Clutter"), TEXT("Breakable")
	};
	inline constexpr const TCHAR* Borrowed[] = {
		TEXT("Wall"), TEXT("WallLow"), TEXT("Light"), TEXT("Tall"), TEXT("Clutter"), TEXT("Breakable")
	};

	FName PartFor(EGloamBiome Region, const TCHAR* Role, bool bHome = false);
}
