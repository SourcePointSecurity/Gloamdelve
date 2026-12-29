// The window the game stands in: full screen or a window, and how fast pictures come. It belongs to the computer, not to the
// saved options, so the engine's own file of settings (GameUserSettings.ini) keeps it.
#pragma once

#include "CoreMinimal.h"

namespace GloamWindow
{
	bool IsFull();                                  // what stands now, also after Alt+Enter
	void SetFull(bool bFull);                       // at once, and kept for the next start
	// The size of a window on a screen: the largest picture of 16:9 that leaves room around it. Never larger than the screen.
	FIntPoint SizeFor(const FIntPoint& Screen);
	// Zero follows the monitor. The choice stays with this computer.
	int32 FrameCap();
	int32 NextCap(int32 Previous, int32 Direction);
	void SetCap(int32 FramesPerSecond);
}
