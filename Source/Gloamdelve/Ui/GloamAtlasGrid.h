// Two facing pages. Vertical movement follows the column across the page break.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamAtlas.h"

namespace GloamAtlasGrid
{
	inline constexpr int32 Regions = GloamCount<EGloamBiome>();
	inline constexpr int32 Across = 6;
	inline constexpr int32 Down = Regions / Across;
	inline constexpr int32 RowsPerPage = 6;
	inline constexpr int32 PerPage = Across * RowsPerPage;
	inline constexpr int32 Pages = Regions / PerPage;
	static_assert(Regions % PerPage == 0);

	constexpr int32 Page(int32 Here) { return Here / PerPage; }
	constexpr int32 TurnPage(int32 Here) { return (Here + PerPage) % Regions; }

	constexpr int32 Step(int32 Here, int32 X, int32 Y)
	{
		return ((Here / Across + Y + Down) % Down) * Across + (Here % Across + X + Across) % Across;
	}

	inline int32 NextMissing(int32 Here, FGloamBiomeMask Seals)
	{
		for (int32 StepBy = 1; StepBy < Regions; ++StepBy)
		{
			const int32 Index = (Here + StepBy) % Regions;
			if (!GloamAtlas::Cleared(Seals, static_cast<EGloamBiome>(Index))) { return Index; }
		}
		return Here;
	}
}
