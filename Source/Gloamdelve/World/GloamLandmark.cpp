#include "GloamLandmark.h"

namespace GloamLandmarkLocal
{
	bool IsShut(const FGloamLayout& Layout, const FIntPoint& Cell)
	{
		if (Layout.At(Cell) != EGloamCell::Void || Layout.Vault.Holds(Cell)) { return false; }
		for (const FGloamNook& Nook : Layout.Secrets)
		{
			if (Nook.Holds(Cell)) { return false; }             // a secret room that opens later
		}
		return true;
	}
}

bool GloamLandmarks::FindSeat(const FGloamLayout& Layout, FIntPoint& OutCorner)
{
	using namespace GloamLandmarkLocal;
	// The camera looks along +X +Y, about 52 degrees down. 820 cm of height hide some 640 cm of floor behind them, and the
	// foot is 330 cm wide to each side: nothing may be open in the three cells that follow on the diagonal.
	constexpr int32 Behind = 3;
	constexpr int32 Before = 5;
	constexpr int32 Least = 6;
	int32 Best = Least - 1;
	for (int32 Y = 1; Y <= Layout.Height + 1; ++Y)
	{
		for (int32 X = 1; X <= Layout.Width + 1; ++X)
		{
			bool bFree = true;
			for (int32 Dy = -1; Dy < Behind && bFree; ++Dy)
			{
				for (int32 Dx = -1; Dx < Behind && bFree; ++Dx)
				{
					if (Dx - Dy > 2 || Dy - Dx > 2) { continue; }
					const FIntPoint Cell(X + Dx, Y + Dy);
					bFree = (Dx < 1 && Dy < 1) ? IsShut(Layout, Cell) : !Layout.IsOpen(Cell) && IsShut(Layout, Cell);
				}
			}
			if (!bFree) { continue; }
			// Open floor in front of it, counted by how near it is.
			int32 Seen = 0;
			for (int32 Dy = -Before; Dy <= 1; ++Dy)
			{
				for (int32 Dx = -Before; Dx <= 1; ++Dx)
				{
					const FIntPoint Cell(X + Dx, Y + Dy);
					if (Layout.IsOpen(Cell)) { Seen += Dx >= -3 && Dy >= -3 ? 2 : 1; }
				}
			}
			if (Seen > Best)
			{
				Best = Seen;
				OutCorner = FIntPoint(X, Y);
			}
		}
	}
	return Best >= Least;
}
