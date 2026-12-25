// Round five, 5-H1: the map in the play view. The small one stands in the corner and shows the level the hero is on; the large one lies
// over the view while L3 is held, or for as long as the page has left it there. UGloamHud keeps one of these and calls it.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamFloorMapSheet.h"
#include "Ui/GloamFloorMapSigns.h"

class AGloamGameMode;
class AGloamWizard;
class FGloamGui;
class UObject;

class FGloamHudMap
{
public:
	void Step(const UObject* WorldContext, float DeltaTime);
	void Forget();                                  // a new floor
	void Hurry() { SheetWait = SignWait = 0.f; }    // look again with the next step

	void DrawSmall(FGloamGui& G, const AGloamGameMode& Mode, const AGloamWizard& Wizard, const FVector2f& Middle, float Half) const;
	void DrawLarge(FGloamGui& G, const AGloamGameMode& Mode, const AGloamWizard& Wizard, bool bTurns) const;       // bTurns: the shoulder buttons turn its pages now

private:
	FGloamMapSheet Sheet;
	FGloamMapSigns Signs;
	float SheetWait = 0.f;
	float SignWait = 0.f;
	int32 Page = INDEX_NONE;                        // the level both belong to
	FIntPoint Place = FIntPoint(-1, 0);             // floor and seed of the same
};
