// Private to the game module. A regular room roll uses no actors.
// Side delves, quiet rooms and events with their own budgets stay with
// the game mode. Tests can use the exact same dice on freshly made layouts.
#pragma once

#include "GloamTypes.h"

struct FGloamLayout;

namespace GloamRoomPlan
{
	using FHomes = TArray<TArray<FIntPoint>>;

	constexpr float SafeStart = 1400.f;
	constexpr int32 MostFoes = 110;
	bool IsSupport(EGloamFoeKind Kind);
	bool IsHeavy(EGloamFoeKind Kind);

	// Record the first spawn of each ordinary pack, if requested. This
	// excludes a possible champions trio and any reserved event groups.
	void Queue(const FGloamFloorInfo& Info, const FGloamLayout& Layout, TArray<FGloamFoeSpawn>& Waiting,
		TFunctionRef<bool(int32)> Quiet, TFunctionRef<void(float, float&, FHomes&)> Reserve,
		TArray<int32>* PackStarts = nullptr);
}
