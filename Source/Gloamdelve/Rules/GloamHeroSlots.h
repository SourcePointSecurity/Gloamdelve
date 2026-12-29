// Physical saves and their backups retain the hero GUID. The 15 numbered places are
// independent of last-played order and can be rebuilt even if the order file is lost.
#pragma once

#include "GloamTypes.h"

namespace GloamHeroSlots
{
	inline constexpr int32 Capacity = 15;
	inline constexpr int32 PageSize = 5;
	static_assert(Capacity % PageSize == 0);

	// Invalid Id means a visibly empty place. Older directories with more than fifteen
	// live heroes keep all of them accessible on additional pages until space opens up.
	TArray<FGloamHeroSummary> Arrange(TArray<FGloamHeroSummary> Live, TConstArrayView<FGuid> Order);
	int32 Find(TConstArrayView<FGloamHeroSummary> Slots, const FGuid& Id);   // one-based, 0 if absent
	int32 Available(TConstArrayView<FGloamHeroSummary> Slots, int32 Preferred = 0);  // 0 for full or unavailable
	int32 Used(TConstArrayView<FGloamHeroSummary> Slots);
	TArray<FGuid> ReadOrder();
	bool WriteOrder(TConstArrayView<FGloamHeroSummary> Slots);
}
