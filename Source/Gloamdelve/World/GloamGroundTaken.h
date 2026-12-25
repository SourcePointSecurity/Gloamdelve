// Cells of a floor that the parts of round five have given away: hatches, stairs, deep water, the machine and the pools. Whoever puts
// something on a floor later stays off them. Templates, so that it also compiles while a floor has none of these.
#pragma once

#include "GloamTypes.h"
#include <type_traits>

namespace GloamGroundTaken
{
	// A barge or a floor that falls: it has a plan of its own, and no quiet corner.
	template <typename TInfo>
	bool IsJourney(const TInfo& Info)
	{
		if constexpr (requires { Info.Below.HasOwnPlan(); }) { return Info.Below.HasOwnPlan(); }
		else { return false; }
	}

	inline void Round(const FIntPoint& Middle, int32 Reach, TSet<FIntPoint>& Out)
	{
		for (int32 X = -Reach; X <= Reach; ++X) { for (int32 Y = -Reach; Y <= Reach; ++Y) { Out.Add(Middle + FIntPoint(X, Y)); } }
	}

	template <typename TLayout, typename TInfo>
	void Add(const TLayout& Layout, const TInfo& Info, TSet<FIntPoint>& Out)
	{
		if constexpr (requires { Layout.Ways.Hatches; Layout.Ways.Kept; })
		{
			for (const FIntPoint& Cell : Layout.Ways.Hatches) { Round(Cell, 2, Out); }
			for (const FIntPoint& Cell : Layout.Ways.Kept) { Out.Add(Cell); }
		}
		if constexpr (requires { Layout.Levels.IsMouth(FIntPoint(0, 0), 1); })
		{
			for (int32 Y = 0; Y < Layout.Height; ++Y) { for (int32 X = 0; X < Layout.Width; ++X) { if (Layout.Levels.IsMouth(FIntPoint(X, Y), 1)) { Out.Add(FIntPoint(X, Y)); } } }
		}
		if constexpr (requires { Info.Below.WaterAt(0); Info.Below.MachineCell; Info.Below.Pools; })
		{
			using EWater = std::decay_t<decltype(Info.Below.WaterAt(0))>;
			for (int32 Index = 0; Index < Info.Below.Water.Num(); ++Index)
			{
				if (Info.Below.WaterAt(Index) >= EWater::Knee) { Out.Add(FIntPoint(Index % Layout.Width, Index / Layout.Width)); }
			}
			if (Info.Below.MachineCell.X >= 0) { Round(Info.Below.MachineCell, 2, Out); }
			for (const FIntPoint& Cell : Info.Below.Pools) { Round(Cell, 1, Out); }
		}
	}
}
