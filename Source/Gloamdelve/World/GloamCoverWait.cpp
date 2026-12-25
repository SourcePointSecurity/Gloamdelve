#include "World/GloamCoverWait.h"

void FGloamCoverWait::Begin(bool bInFirst)
{
	*this = FGloamCoverWait();
	bFirst = bInFirst;
}

bool FGloamCoverWait::Holds(double Now, int32 Left)
{
	if (bGaveUp) { return false; }
	Left = FMath::Max(Left, 0);
	if (bWaits) { Spent += FMath::Max(Now - Last, 0.0); }
	Last = Now;
	if (Left != Was || !bWaits) { Moved = Now; }
	Done += FMath::Max(Was - Left, 0);
	Was = Left;
	if (Left == 0)
	{
		// While nothing is left these few pictures cost less than a line of text.
		bWaits = ++Quiet < Calm;
		return bWaits;
	}
	Quiet = 0;
	bWaits = true;
	Best = FMath::Max(Best, FMath::Min(static_cast<int32>(100.0 * Done / (static_cast<double>(Done) + Left)), 99));
	if (Spent > (bFirst ? FirstMost : LaterMost) || Now - Moved > StuckMost)
	{
		bGaveUp = true;
		bWaits = false;
	}
	return bWaits;
}
