// The title: the harbor at night behind the menu, with the hero of the last game standing by the bell. Built with the harbor's own
// pieces by the same builder, a few milliseconds in each picture, while the flat drawing of old is shown; that one fades out when all
// is there, and simply stays when something is missing. Nothing of a hero is touched: no floor is entered and no visit is counted.
// Console: Gloam.Title.Scene 0 keeps the flat drawing. Gloam.Title.View moves the camera (not in the shipped game).
#pragma once

#include "GloamTypes.h"

class AGloamGameMode;

namespace GloamTitleScene
{
	// Called by AGloamGameMode only.
	void Open(AGloamGameMode& Mode);                    // the title screen is up and no floor stands
	void Tick(AGloamGameMode& Mode, float DeltaTime);   // while the title is up
	void Leave(AGloamGameMode& Mode);                   // before a floor is made, and before the title comes up again

	// For the pages: 0 the flat drawing, 1 the scene alone.
	float Share(const UObject* WorldContext);
	void Newest(const UObject* WorldContext, const FGloamHeroSummary* Who);     // who stands by the bell from now on; null: nobody

	// Where the camera is, this many seconds after it began. Pure.
	struct FShot
	{
		FVector At = FVector::ZeroVector;
		FRotator Look = FRotator::ZeroRotator;
		float Wide = 58.f;                              // degrees from left to right
	};
	FShot ShotAt(double Seconds);
	FTransform HeroSpot();                              // on the planks
	float AcrossAt(const FShot& Shot, const FVector& Point);            // 0 the left edge of the picture, 1 the right one; below 0 when behind
}
