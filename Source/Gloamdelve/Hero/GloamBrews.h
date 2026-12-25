// The free brews of the harbour's garden, drunk with the tonic button before any tonic. Docs/DESIGN_V4.md 6.3.
// What is in the pots and how many are left says Rules/GloamHarbour.h; this is the drinking.
#pragma once

#include "CoreMinimal.h"

class AGloamCreature;
class AGloamWizard;
class UObject;

struct FGloamBrews
{
	static bool Drink(AGloamWizard& Wizard);                    // false: there is none, or it would be wasted now. Then a tonic may follow
	static float TakeSalt(const AActor* Causer);                // factor on the reaction that starts now: 2 once after Salt, else 1
	static bool HasSalt(const UObject* WorldContext);           // for the HUD
	static void Pour(AGloamWizard& Wizard, uint8 Brew);         // what an EGloamBrew does, without looking for a pot
};
