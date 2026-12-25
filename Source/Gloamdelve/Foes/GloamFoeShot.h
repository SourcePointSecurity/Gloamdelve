// What foes throw and leave behind: shots, returning weights, and patches of bad ground.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "Templates/Function.h"
#include "GloamFoeShot.generated.h"

class AGloamCreature;
class AGloamFoe;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

struct FGloamShotPlan
{
	FVector From = FVector::ZeroVector;     // on the floor plane
	FVector Direction = FVector::ForwardVector;
	float Speed = 520.f;
	float Radius = 16.f;
	float Seconds = 3.f;
	float ReturnAfter = 0.f;                // above zero: it comes back to its thrower and passes through the hero
	float Size = 1.f;
	FName MeshName = TEXT("SM_FxDart");
	FGloamHit Hit;

	// Version two.
	float Height = 80.f;                    // it flies at this height
	float Slows = 0.f;                      // share of its speed it loses each second
	FRotator Turn = FRotator::ZeroRotator;  // of the mesh, for meshes that do not point along X
	bool bRolls = false;                    // turns over its way, like a ball
	bool bPlainLook = false;                // keeps its own colours instead of danger coral
	bool bTrail = false;
	EGloamMote TrailOf = EGloamMote::Bubble;
	TFunction<void(const FVector& /*At*/, bool /*bWall*/)> Landed;     // where it ended; not called after its thrower fell
};

UCLASS()
class AGloamFoeShot : public AActor
{
	GENERATED_BODY()

public:
	AGloamFoeShot();
	virtual void Tick(float DeltaTime) override;

	static AGloamFoeShot* Throw(AGloamFoe* By, const FGloamShotPlan& InPlan);

	// For skills of the hero that meddle with shots (the gulls of the Harrier).
	bool IsHostile() const { return ShotTeam == EGloamTeam::Foe && !bDone; }
	bool ComesBack() const { return Plan.ReturnAfter > 0.f; }   // a weight that returns to its thrower: too heavy to take
	AGloamFoe* GetThrower() const;                              // null once it is gone
	void Stray(float Degrees);                                  // turns its way
	void Snatch();                                              // it is gone and lands nowhere

protected:
	virtual void BeginPlay() override;

private:
	friend class UGloamGuard;               // trial: which shots pass the place the hero left
	friend class UGloamWizardPath;          // his wave halves shots, his pane turns them
	friend class AGloamTurnedPole;          // trial: slows shots and lets them fall
	void Touch(AGloamCreature* Victim);
	void SendBack(AGloamCreature* Turner);
	void TurnHome();
	void Finish(bool bSparks, bool bWall = false);
	void Colour(const FLinearColor& Tint);

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Look;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Skin;

	FGloamShotPlan Plan;
	EGloamTeam ShotTeam = EGloamTeam::Foe;
	TWeakObjectPtr<AGloamFoe> Thrower;
	TWeakObjectPtr<AActor> HitCauser;       // changes when the shot is turned
	TArray<TWeakObjectPtr<AGloamCreature>> Struck;
	FVector Flight = FVector::ZeroVector;
	float Age = 0.f;
	bool bGoingHome = false;
	bool bTurned = false;
	bool bDone = false;
};

// Burning trails and spore pools. Hurts the hero every half second while they stand in it.
UCLASS()
class AGloamFoePatch : public AActor
{
	GENERATED_BODY()

public:
	AGloamFoePatch();
	virtual void Tick(float DeltaTime) override;

	static AGloamFoePatch* Lay(AGloamFoe* By, const FVector& At, float Radius, float Seconds, const FGloamHit& HitPerBeat,
		bool bKeepStatus = false);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	TWeakObjectPtr<AGloamFoe> Layer;
	FGloamHit BeatHit;
	float PatchRadius = 80.f;
	float SecondsLeft = 3.f;
	float BeatLeft = 0.25f;
	int32 PoolHandle = 0;
	bool bPoolShown = false;
};
