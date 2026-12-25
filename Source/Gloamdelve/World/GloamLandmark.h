// Where a region's great landmark stands: in the dark behind a far wall, so that it rises over the wall, is seen from the rooms
// before it, and never stands between the camera and anything that matters. Pure: reads the layout, places nothing.
#pragma once

#include "GloamLayout.h"

namespace GloamLandmarks
{
	// OutCorner: the grid corner in the middle of four closed cells. False when the floor has no such place.
	bool FindSeat(const FGloamLayout& Layout, FIntPoint& OutCorner);
}
