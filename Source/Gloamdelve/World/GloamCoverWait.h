// Version 1.0: how long the cover of a new floor stays for what the graphics card is still being prepared for. The part that needs no
// world. World/GloamPipelines.h counts what is left, World/GloamArrival.h asks here in every picture behind the cover.
//
// Why at all: what has no pipeline yet is not drawn (r.PSOPrecache.ProxyCreationStrategy 1, the engine's default), so a floor that is
// shown too early has holes, and even the hero is missing. After an install or a new driver that takes seconds; later the driver
// has them all, and nothing is waited for.
#pragma once

#include "CoreMinimal.h"

class FGloamCoverWait
{
public:
	static constexpr double FirstMost = 75.0;           // seconds in all, the first time since the program began
	static constexpr double LaterMost = 12.0;
	static constexpr double StuckMost = 20.0;           // the number has not moved for so long: something is wrong, and playing is better than waiting
	static constexpr double TellAfter = 1.0;            // seconds of waiting until a line says why
	static constexpr int32 Calm = 3;                    // pictures in a row with nothing left. Orders are given a moment after a thing is put up

	// A new cover.
	void Begin(bool bInFirst);
	// Something new has been put up behind the same cover, so one quiet picture proves nothing.
	void Stage() { Quiet = 0; }
	// Once in each picture, with what is left to make. True: the cover stays.
	bool Holds(double Now, int32 Left);

	bool IsFirst() const { return bFirst; }
	bool GaveUp() const { return bGaveUp; }             // nothing is waited for any more behind this cover
	double Waited() const { return Spent; }
	int32 Made() const { return Done; }
	bool ShouldTell() const { return bWaits && Was > 0 && Spent > TellAfter; }
	int32 Percent() const { return Best; }              // of what is known so far; never goes back, and says 100 only at the end

private:
	double Spent = 0.0;
	double Last = 0.0;                                  // when it was asked last
	double Moved = 0.0;                                 // when the number changed last
	int32 Was = 0;
	int32 Done = 0;
	int32 Best = 0;
	int32 Quiet = 0;
	bool bWaits = false;
	bool bFirst = false;
	bool bGaveUp = false;
};
