// Where the forge's rare things come from: a piece with a story at the end of its own way (never by chance), and the cores of the
// drawer from places that are there already. All in one call for each place, so that a new place needs one line.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamForge.h"

class AGloamGameMode;
class UGloamHero;

namespace GloamForgeFinds
{
	void EventWon(AGloamGameMode& Mode, EGloamEvent Kind, const FVector& At);          // from UGloamFloorEvent::Win
	void BossDown(AGloamGameMode& Mode, UGloamHero& Hero, EGloamFoeKind Which, const FVector& At);   // from AGloamGameMode::BossFell
	void ErrandEnded(const UObject* World, FName Id);                                  // the last errand of a person; asked by the forge's hand
	void WayDone(const UObject* World, EGloamStoryWay Way, int32 Roll, const FVector& At);     // for places to come: a den, a debt, one who was spared
	void CoreFound(const UObject* World, FName Core, int32 Count = 1);                 // into the drawer, and says so
	FName CoreOf(EGloamEvent Kind, int32 Seed);                                        // None: this event has none
}
