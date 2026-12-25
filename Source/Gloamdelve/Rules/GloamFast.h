// Time won back on the game thread (groundwork P2): one switch for each way, counters that show whether it works, and the clocks of
// game, drawing and card apart. Every way gives the same picture as before; switched off, the old code runs.
#pragma once

#include "CoreMinimal.h"

class APlayerController;

namespace GloamFast
{
	// Gloam.Fast.Walk, .Breath, .Skins, .View, .Sleep: 1 is on and is how the game starts.
	bool Walk();            // foes remember the floor under them
	bool Breath();          // a body that only breathes is posed in every third frame
	bool Skins();           // parts of one body that wear the same stuff share one skin
	bool View();            // the view is worked out once for all bars and numbers
	bool Sleep();           // things at rest are not asked every frame

	inline constexpr int32 BreathEvery = 3;

	enum class ECount : uint8 { FloorAsked, FloorSpared, PoseAsked, PoseSpared, SkinAsked, SkinSpared, PointAsked, PointSpared, FellAsleep, Count };
	void Note(ECount What, int32 Number = 1);

	// World to pixels of the view, the same as APlayerController::ProjectWorldLocationToScreen(.., true). Between OpenView and the end of
	// the frame the view is taken once; without OpenView, or for another player, the engine is asked.
	void OpenView(const APlayerController* Player);
	bool ToPixels(const APlayerController* Player, const FVector& At, FVector2D& OutPixels);

	// Clocks. Add once for every frame; Line says the means and the worst since the last Line and begins again.
	void AddClocks();
	FString ClockLine();
	FString CountLine();    // begins again as well
}
