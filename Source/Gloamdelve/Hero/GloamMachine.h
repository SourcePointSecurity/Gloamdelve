// What the Clockwright winds up and lets go: turrets, coil posts, magnets, mice, the walking engine and the Great Orrery.
// None of them blocks anybody. The kit counts them, folds the oldest when there are too many, and removes all on Reset.
#pragma once

#include "GloamCreature.h"
#include "Hero/GloamKitActors.h"
#include "GloamMachine.generated.h"

class UGloamWrightKit;

enum class EGloamMachine : uint8 { Turret, Post, Magnet, Engine };

// How long a machine has left and how fast it runs. Needs no world.
struct FGloamSpring
{
	static constexpr float WoundGain = 0.3f;                    // Rivet Shot at rank 10
	static constexpr float OverGain = 0.6f;                     // Overwind

	float Left = 0.f;                                           // seconds of life; endless machines do not look at it
	float Wound = 0.f;                                          // seconds of the first gain
	bool bEndless = false;

	void Wind(float Seconds) { Wound = FMath::Max(Wound, Seconds); }
	float Rate(bool bOver) const { return (1.f + (Wound > 0.f ? WoundGain : 0.f)) * (1.f + (bOver ? OverGain : 0.f)); }
	// False once it has run down. Working faster does not shorten its life.
	bool Step(float DeltaTime)
	{
		Wound = FMath::Max(Wound - DeltaTime, 0.f);
		Left -= DeltaTime;
		return bEndless || Left > 0.f;
	}
};

struct FGloamMachinePlan
{
	EGloamMachine Kind = EGloamMachine::Turret;
	FVector At = FVector::ZeroVector;
	FVector Facing = FVector::ForwardVector;
	float Seconds = 20.f;
	float Range = 900.f;
	float Radius = 0.f;
	int32 Rank = 1;
	FGloamHit Hit;                                              // the companion bonus is inside
};

// Machines that stand where they were put.
UCLASS(Abstract)
class AGloamMachine : public AGloamKitThing
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;

	void Set(UGloamSpellCaster* InCaster, const FGloamMachinePlan& InPlan);      // call right after spawning, inside Cast
	void Wind(float Seconds);
	void Mend();                                                // its time starts again
	void MendShare(float Share);                                // and this much of its time comes back
	void Fold();                                                // stops working at once and is gone a moment later
	bool IsWorking() const { return !bFolding; }
	EGloamMachine GetKind() const { return Plan.Kind; }
	USceneComponent* Crown() const                              // its highest part, for an arc to end on
	{
		return BodyJoints.Num() > 0 && BodyJoints.Last() ? BodyJoints.Last().Get() : GetRootComponent();
	}

protected:
	virtual void Build() {}                                     // adds the bodies
	virtual void Work(float DeltaTime, float Rate) {}
	virtual void Farewell() {}                                  // it ran down by itself; not when it is folded
	UGloamWrightKit* Kit() const;
	float Risen() const { return FMath::Clamp(Age / 0.3f, 0.f, 1.f); }
	friend class UGloamWrightPath;                              // gives it time, and makes another one like it

	FGloamMachinePlan Plan;
	FGloamSpring Spring;
	float Age = 0.f;

private:
	float FoldAge = 0.f;
	float WoundPulse = 0.f;
	bool bFolding = false;
};

UCLASS()
class AGloamTurret : public AGloamMachine
{
	GENERATED_BODY()

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override;

private:
	AGloamCreature* Pick() const;
	void Shoot(const AGloamCreature* Victim);

	TWeakObjectPtr<AGloamCreature> Prey;
	float LookLeft = 0.f;
	float ShotLeft = 0.4f;
	float Yaw = 0.f;
	float Recoil = 0.f;
};

UCLASS()
class AGloamCoil : public AGloamMachine
{
	GENERATED_BODY()

public:
	USceneComponent* Tip() const { return Point; }              // where arcs begin
	const FGloamMachinePlan& GetPlan() const { return Plan; }
	float RateNow() const;
	void Flare();                                               // the look of a beat

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;

private:
	UPROPERTY() TObjectPtr<USceneComponent> Point;
	float Flash = 0.f;
};

UCLASS()
class AGloamMagnet : public AGloamMachine
{
	GENERATED_BODY()

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override;

private:
	float Beat = 0.f;
	float Turn = 0.f;
};

// ---------------------------------------------------------------- Mice

struct FGloamMousePlan
{
	FVector At = FVector::ZeroVector;
	FVector Way = FVector::ForwardVector;
	float Range = 1200.f;
	float Radius = 160.f;
	float Seconds = 8.f;
	float EmberSeconds = 0.f;               // rank 10
	int32 Number = 0;                       // each picks another foe if it can
	FGloamHit Hit;
};

UCLASS()
class AGloamMouse : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamMouse* Let(UGloamSpellCaster* InCaster, const FGloamMousePlan& InPlan);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Look();
	void Burst();
	void StepEmbers(float DeltaTime);
	UGloamWrightKit* Kit() const;

	FGloamMousePlan Plan;
	TWeakObjectPtr<AGloamCreature> Prey;
	FVector Heading = FVector::ForwardVector;
	FVector Wanted = FVector::ForwardVector;
	float Age = 0.f;
	float LookLeft = 0.f;
	float Beat = 0.5f;
	float EmbersLeft = 0.f;
	int32 Mark = 0;
	bool bBurst = false;
};

// ---------------------------------------------------------------- The walking engine

struct FGloamEnginePlan
{
	float Seconds = 25.f;
	float StompRadius = 0.f;                // rank 5
	bool bEndless = false;                  // rank 10
	int32 Number = 0;                       // the second one keeps to the other side
	float HealthShare = 0.f;                // of the hero's; 0: the usual share
	bool bLed = false;                      // a path chooses its prey
	FGloamHit Hit;
};

UCLASS()
class AGloamEngine : public AGloamCreature
{
	GENERATED_BODY()

public:
	AGloamEngine(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static AGloamEngine* Start(UGloamSpellCaster* InCaster, const FGloamEnginePlan& InPlan);
	void Grow(bool bRefill);                                    // health from the hero's sheet
	void Wind(float Seconds) { Spring.Wind(Seconds); }
	void Mend();
	void MendShare(float Share);                                // of its health and of its time
	void Fold();
	bool IsWorking() const { return !bFolding && !bFallen; }

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;

private:
	friend class UGloamWrightPath;
	enum class EDoing : uint8 { Walk, Blow, Stomp, Rest };

	UGloamWrightKit* Kit() const;
	void BuildBody();
	void Think();
	void Follow();
	void Hunt();
	void Go(const FVector& Way, float Speed);
	void Turn(const FVector& Way, float DeltaTime);
	void Fetch();                                               // back to the hero, when it is lost
	void Strike();
	void Animate(float DeltaTime);

	TWeakObjectPtr<UGloamSpellCaster> SourceCaster;
	FGloamEnginePlan Plan;
	FGloamSpring Spring;
	TWeakObjectPtr<AGloamCreature> Prey;
	EDoing Doing = EDoing::Walk;
	float DoingTime = 0.f;
	float ThinkLeft = 0.f;
	float SteamLeft = 0.f;
	float StuckFor = 0.f;
	float FoldAge = 0.f;
	int32 Blows = 0;
	bool bStruck = false;
	bool bFolding = false;

	UPROPERTY() TObjectPtr<USceneComponent> Core;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Limbs;      // leg left, leg right, arm left, arm right
	float Clock = 0.f;
	float Stride = 0.f;
	float Kick = 0.f;
	bool bLeftDown = false;
};

// ---------------------------------------------------------------- The Great Orrery

struct FGloamPlanetPlan
{
	int32 Count = 3;
	float Radius = 520.f;                   // of the widest ring
	float Seconds = 8.f;
	float FallAmount = 0.f;                 // rank 10: damage of one burst at the end
	int32 Falls = 4;
	float FallRadius = 200.f;
	bool bScorches = false;                 // Pocket Sun
	FGloamHit Hit;
};

UCLASS()
class AGloamPlanets : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamPlanets* Raise(UGloamSpellCaster* InCaster, const FGloamPlanetPlan& InPlan);
	virtual void Tick(float DeltaTime) override;
	void End();                                                 // a new one takes its place

private:
	struct FPlanet
	{
		float Ring = 200.f;
		float Angle = 0.f;                                      // degrees
		float Speed = 200.f;                                    // degrees per second
		FVector At = FVector::ZeroVector;
		TMap<TWeakObjectPtr<AGloamCreature>, float> Rest;       // when it may strike this one again
	};
	void Drop();
	void StepFalls(float DeltaTime);
	UGloamWrightKit* Kit() const;

	FGloamPlanetPlan Plan;
	TArray<FPlanet> Planets;
	TArray<FVector> Marks;                                      // where they come down
	TArray<AGloamCreature*> Near;                               // only used within a tick; kept for its memory
	float Age = 0.f;
	float FallAge = -1.f;                                       // below zero until the end
	int32 Fallen = 0;
	float CueLeft = 0.f;
};
