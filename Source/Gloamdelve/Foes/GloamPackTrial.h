// Development-only transitions from a single isolated pack tour. The
// ordinary attack clock is owned by the brain, but some moves have an
// additional, independent warning once the strike is in progress.
#pragma once

#include "CoreMinimal.h"

class AGloamFoe;
struct FGloamFoeMove;

namespace GloamPackTrial
{
#if !UE_BUILD_SHIPPING
	void Report(const AGloamFoe& Foe, const FGloamFoeMove& Move, const TCHAR* Event, int32 Marks);
#else
	inline void Report(const AGloamFoe&, const FGloamFoeMove&, const TCHAR*, int32) {}
#endif
}
