// Holds the aim on one foe: R3 or T takes it and lets it go, a flick of the right stick moves it on.
#pragma once

#include "GloamTypes.h"
#include "Containers/ArrayView.h"

class AGloamCreature;
class AGloamWizard;

struct FGloamLockChoice
{
	FVector At = FVector::ZeroVector;
	float Radius = 34.f;
	int32 Rank = 0;                         // 0 common, 1 elite, 2 boss
	bool bAwake = true;                     // a sleeper is taken only when nobody else will do
};

// The choices alone, without a world, so that they can be tested. Each returns an index, or INDEX_NONE.
namespace GloamLock
{
	// The nearest to the aim. A boss goes before an elite, and an elite before the rest.
	int32 First(TConstArrayView<FGloamLockChoice> Choices, const FVector& From, const FVector& Aim);
	// The one that lies best in a direction, seen from the foe held now.
	int32 Beside(TConstArrayView<FGloamLockChoice> Choices, const FVector& Held, const FVector& Way);
	// Near where the last one fell. With an aim, how near it stands to the hero and how far he would have to turn count as well,
	// and a sleeper must lie within half the reach.
	int32 Next(TConstArrayView<FGloamLockChoice> Choices, const FVector& Fell, float Reach,
		const FVector& Hero = FVector::ZeroVector, const FVector& Aim = FVector::ZeroVector);
}

// A flick is one push of the stick out from the middle. It has to come back before the next one counts.
struct FGloamFlick
{
	bool Step(const FVector& Look);         // true on the frame of the flick
	void Rest(const FVector& Look);         // a stick that is out already when the lock begins is not a flick
	bool bOut = false;
};

class FGloamLockOn
{
public:
	AGloamCreature* Get() const;            // null when nothing is held or it has fallen
	void Press(AGloamWizard& Hero, const FVector& Look);
	void Step(AGloamWizard& Hero, const FVector& Look, float DeltaTime);
	void Drop(const UObject* Context, bool bSay);

private:
	void Take(AGloamWizard& Hero, AGloamCreature* Whom, bool bSay);
	void Unmark(const UObject* Context);
	bool TakeNear(AGloamWizard& Hero, const AGloamCreature* Skip);      // somebody awake and in sight around the hero
	static void Collect(const AGloamWizard& Hero, const FVector& Around, float Reach, const AGloamCreature* Skip,
		TArray<AGloamCreature*>& OutFoes, TArray<FGloamLockChoice>& OutChoices);

	TWeakObjectPtr<AGloamCreature> Held;
	FVector LastAt = FVector::ZeroVector;
	FGloamFlick Flick;
	float Hidden = 0.f;                     // seconds behind a wall
	int32 Mark = 0;
	bool bHolds = false;                    // stays true for the moment in which the held one has just gone
};
