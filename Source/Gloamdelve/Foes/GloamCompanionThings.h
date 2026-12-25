// What the companions throw: Isolt's harpoons, Corvin's embers and Wenna's door. They touch only foes that are awake, so
// nothing thrown for the hero ever starts a fight the hero did not want.
#pragma once

#include "Hero/GloamKitActors.h"
#include "GloamCompanionThings.generated.h"

class AGloamCompanion;
class AGloamFoe;

struct FGloamCompanionThrowPlan
{
	FVector From = FVector::ZeroVector;     // where it leaves the hand
	FVector Way = FVector::ForwardVector;   // on the floor plane
	float Speed = 2100.f;
	float Range = 1000.f;
	float Width = 16.f;                     // half of it
	float Multiple = 0.45f;                 // of weapon damage
	EGloamElement Element = EGloamElement::Force;
	float Push = 40.f;
	bool bThroughAll = false;
	bool bWet = false;                      // leaves foes wet
	bool bSticks = false;                   // stays a moment where it ends, as a harpoon does
	FName Mesh;
	FRotator MeshTurn = FRotator::ZeroRotator;
	FVector MeshScale = FVector::OneVector;
	float Glow = -1.f;                      // below zero keeps the mesh's own look
	float Spin = 0.f;                       // degrees a second about the upright axis
	// It lands instead of flying on: a circle around the goal is struck once.
	float LandRadius = 0.f;
	float LandStagger = 0.f;
};

UCLASS()
class AGloamCompanionThrow : public AGloamKitThing
{
	GENERATED_BODY()

public:
	AGloamCompanionThrow();
	static AGloamCompanionThrow* Throw(AGloamCompanion& By, const FGloamCompanionThrowPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	bool StrikeAlong(const FVector& A, const FVector& B);       // true: it is stopped
	void End(bool bAtWall);

	FGloamCompanionThrowPlan Plan;
	TWeakObjectPtr<AGloamCompanion> Thrower;
	TArray<TWeakObjectPtr<AGloamFoe>, TInlineAllocator<8>> Struck;
	float Flown = 0.f;
	float Age = 0.f;
	float RestLeft = 0.f;
	bool bEnded = false;
};
