// How rich the picture may be. The game shares its graphics card with other programs, so there are three levels:
// small needs no more graphics memory than the game always did, high and ultra spend what is free.
// EVERYONE ELSE READS ONLY Level(). It is cheap (one integer), may be asked every frame, and may change while the game runs:
// automatic changes it only behind the cover of a new floor or while no fight is near, so read it when you build something
// and do not keep it. Before the first world has started, and in tests, it is 0.
#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace GloamQuality
{
	constexpr int32 Small = 0;
	constexpr int32 High = 1;
	constexpr int32 Ultra = 2;
	constexpr int32 Levels = 3;
	constexpr int32 Automatic = -1;                 // only as a wish, never as a level

	int32 Level();                                  // 0 small, 1 high, 2 ultra: what runs now
	int32 Motes(int32 Count);                       // how many motes a burst throws: x1, x1.5, x2; bursts of three or less stay

	// For the settings page, the command and tours.
	int32 Wish();                                   // Automatic or a level
	void SetWish(int32 Wanted, bool bKeep = true);  // takes effect within the next frames; kept for the next start unless told not to
	const TCHAR* Name(int32 LevelOrAutomatic);      // "Small", "High", "Ultra", "Automatic"
	FString StateLine();                            // for people: "High now. 6.1 GB of the graphics card's 23.9 GB are free. The game uses 5.0 GB."
	FString AdviceLine();                           // for people: what would allow a higher level, or why there is none; never empty
	FString MeasureLine();                          // for logs: level, average and worst frame time and memory since the last call
}
