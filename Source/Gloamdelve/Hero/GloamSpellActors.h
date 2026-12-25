// The parts of spells that live in the world for a while. Made only by UGloamSpellCaster.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamSpellActors.generated.h"

class AGloamCreature;
class UGloamSpellCaster;
class UPointLightComponent;
class UStaticMeshComponent;

struct FGloamDartPlan
{
	FVector From = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	float Speed = 1600.f;
	float Range = 1400.f;
	float Width = 16.f;                     // radius for hitting foes
	int32 Pierce = 0;                       // foes it passes through before it stops
	float BurstRadius = 0.f;                // bursts once, at the first thing it meets
	float ManaPerFoe = 0.f;
	FGloamHit Hit;
	FName Mesh = TEXT("SM_FxDart");
	float MeshScale = 1.f;
	FVector HandAt = FVector::ZeroVector;   // where the picture of it starts; zero: at From
	bool bGlows = false;                    // carries a small light
	bool bTrail = true;
};

struct FGloamGroundPlan                     // Still Pool and burning ground
{
	EGloamElement Element = EGloamElement::Brine;
	float Radius = 300.f;
	float Seconds = 6.f;
	float TickDamage = 0.f;
	bool bStatus = true;
	bool bFollow = false;                   // Walking Pool
	float MaxExtra = 0.f;                   // seconds that falls inside may add
};

struct FGloamStarPlan
{
	float Delay = 0.8f;
	float Radius = 320.f;
	float Scale = 1.f;
	float CritInside = 0.f;                 // a foe this close to the centre is always a crit
	float BurnDamage = 0.f;                 // per half second, 0 for none
	float BurnSeconds = 3.f;
	FGloamHit Hit;
};

struct FGloamOrreryPlan
{
	int32 Bodies = 3;
	float Orbit = 190.f;
	float Seconds = 12.f;
	float FlyOut = 0.f;                     // damage of each body at the end, 0 for none
	float DartDamage = 0.f;                 // Borrowed Moon, 0 for none
	FGloamHit Hit;
};

// Shared root: a joint that carries one mesh.
UCLASS(Abstract)
class AGloamSpellThing : public AActor
{
	GENERATED_BODY()

public:
	AGloamSpellThing();

protected:
	UStaticMeshComponent* AddBody(FName MeshName, const FLinearColor& Colour, float Glow, float Scale, USceneComponent*& OutJoint);
	UGloamSpellCaster* GetCaster() const { return Caster.Get(); }
	UPointLightComponent* AddGlow(USceneComponent* Holder, const FLinearColor& Colour, float Candela, float Radius);
	void AddTrail(EGloamMote Kind, USceneComponent* Follow, float PerSecond, float Scale, const FLinearColor& Colour);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;       // lets the trails go

	TWeakObjectPtr<UGloamSpellCaster> Caster;

private:
	TArray<int32> Trails;
};

UCLASS()
class AGloamDart : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	AGloamDart();
	void Launch(UGloamSpellCaster* InCaster, const FGloamDartPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void Pop(const FVector& At, const AGloamCreature* Skip);

	FGloamDartPlan Plan;
	float Flown = 0.f;
	bool bPopped = false;
	UPROPERTY() TObjectPtr<USceneComponent> Joint;
	FVector HandGap = FVector::ZeroVector;  // from the true path to the picture, fading out
	TArray<TWeakObjectPtr<AGloamCreature>> Struck;
};

UCLASS()
class AGloamGround : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Lay(UGloamSpellCaster* InCaster, const FGloamGroundPlan& InPlan);
	bool IsBurning() const { return Plan.Element == EGloamElement::Ember && TimeLeft > 0.f; }
	float GetReach() const { return Plan.Radius; }
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Mark();

	FGloamGroundPlan Plan;
	float TimeLeft = 0.f;
	float NextTick = 0.f;
	float NextMote = 0.f;
	float Extra = 0.f;
	int32 MarkHandle = 0;
	bool bMarked = false;
	TArray<TWeakObjectPtr<AGloamCreature>> Inside;
};

UCLASS()
class AGloamStar : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Call(UGloamSpellCaster* InCaster, const FGloamStarPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void Land();

	FGloamStarPlan Plan;
	FVector Target = FVector::ZeroVector;
	float Time = 0.f;
	UPROPERTY() TObjectPtr<USceneComponent> Joint;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
};

UCLASS()
class AGloamOrrery : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Assemble(UGloamSpellCaster* InCaster, const FGloamOrreryPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	FVector BodyAt(int32 Index, float Reach) const;

	FGloamOrreryPlan Plan;
	float Time = 0.f;
	float Turn = 0.f;
	float DartClock = 0.f;
	int32 NextGun = 0;
	float NextSmash = 0.f;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	TMap<TWeakObjectPtr<AGloamCreature>, float> LastTouch;
};

// Echo Step: draws foes, then bursts.
UCLASS()
class AGloamEchoLantern : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	AGloamEchoLantern();
	void Light(UGloamSpellCaster* InCaster, float InDamage);
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
	float Damage = 0.f;
	float TimeLeft = 1.5f;
	float NextPulse = 0.f;
};
