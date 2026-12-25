// What the falling floor, the Long Walker and the shoals share: hurting by shares, putting the hero somewhere, and the switches of
// their console commands (World/GloamFallCommands.cpp).
#pragma once

#include "CoreMinimal.h"

class AGloamCreature;
class AGloamGameMode;
class AGloamWizard;
enum class EGloamElement : uint8;

namespace GloamFallTools
{
	// A share of the hero's health that no armour softens. The last of it goes the way of every blow, so that what saves a hero still can.
	void Drain(AGloamWizard& Hero, float Share, EGloamElement Element);
	// A blow of so much of the victim's own health. It can be dodged and warded like any other. Causer: null, or what dealt it.
	void Strike(AGloamCreature& Who, float Share, EGloamElement Element, const FVector& From, float Push, AActor* Causer);
	void PutHero(AGloamGameMode& Mode, AGloamWizard& Hero, const FVector& At);          // on his feet, at rest, where nothing stands

	// For the console: the next floors have it whatever their number says. Nothing of this is on by itself.
	struct FForce { bool bFalling = false; bool bWalker = false; bool bShoal = false; };
	FForce& Forced();
}
