// What the Bellwarden and the Harrier leave in the world for a while, and the tools that all four kits share.
#pragma once

#include "GloamTypes.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GloamKitActors.generated.h"

class AGloamCreature;
class AGloamWizard;
class UGloamSpellCaster;
class USceneComponent;
class UStaticMeshComponent;

namespace GloamKitLib
{
	FVector Flat(const FVector& At);                            // on the floor plane
	FVector FeetOf(const AActor* Actor);
	float RadiusOf(const AGloamCreature* Who);
	void Say(const UObject* Context, EGloamCue Cue, const FVector& At, float Pitch = 1.f);
	void Buzz(const UObject* Context, float Strength, float Seconds);
	const FGloamSheet& SheetOf(const UObject* Context);
	bool HasStone(const UObject* Context, EGloamKeystone Stone);
	bool OnPad(const UObject* Context);
	float AimHelp(const UObject* Context);                      // the option, 0..1
	bool IsBoss(const AGloamCreature* Who);
	bool IsCommon(const AGloamCreature* Who);                   // neither boss nor elite
	bool CanBeMoved(const AGloamCreature* Who);
	FName MeshOr(const UObject* Context, FName Wanted, FName Fallback);   // for art that may not be there yet

	FVector StopAtWall(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To);
	int32 SmashAround(const UGloamSpellCaster* Caster, const FVector& At, float Radius);
	int32 SmashAlong(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To, float HalfWidth);

	// All of these roll crits for each victim, need a clear line, and return who was struck.
	TArray<AGloamCreature*> StrikeArc(UGloamSpellCaster* Caster, const FVector& Centre, const FVector& Direction, float Radius,
		float Degrees, const FGloamHit& Hit);
	TArray<AGloamCreature*> StrikeRound(UGloamSpellCaster* Caster, const FVector& Centre, float Radius, const FGloamHit& Hit);
	TArray<AGloamCreature*> FoesOnLine(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To, float HalfWidth);  // nearest first
	float Strike(UGloamSpellCaster* Caster, AGloamCreature* Victim, const FGloamHit& Hit, bool bForceCrit = false);   // the kit sharpens it first

	// The foe that lies best along a direction, nearest first among equals. Null when none is in reach and in sight.
	AGloamCreature* BestFoe(const UGloamSpellCaster* Caster, const FVector& From, const FVector& Direction, float Range, float MaxDegrees);
	bool Carry(AGloamCreature* Who, const FVector& Delta);      // moves a foe along the floor, never into a wall

	// Aiming. The aim is bent on the pad only, by the share the player chose.
	FVector MeleeAim(const UGloamSpellCaster* Caster, float Reach);                          // towards a foe that stands close by
	FVector ShotAim(const UGloamSpellCaster* Caster, float Speed);                           // to where a running target will be
	AGloamCreature* Quarry(const UGloamSpellCaster* Caster, float Range, float MaxDegrees);  // what the hero means: locked, aimed at, or nearest the aim

	// The floor.
	FVector Footing(const UObject* Context, const FVector& From, const FVector& Wanted);     // where a body can stand, on the way there; never through a wall
	bool OpenBetween(const UObject* Context, const FVector& From, const FVector& To);        // no wall in between; bodies do not count
	// A free place right beside a foe, on the side Way points to if possible, else around it. False: there is none.
	bool PlaceBeside(const UGloamSpellCaster* Caster, const AGloamCreature* Foe, const FVector& Way, FVector& OutSpot);

	FVector Steer(const UObject* Context, const FVector& From, const FVector& Way, float Ahead, bool bMirror = false);   // around what stands in the way
	void LookTo(AGloamWizard* Me, const FVector& Way);          // after a jump: the hero faces this way until the stick says otherwise
	FVector Muzzle(const UGloamSpellCaster* Caster, const FVector& Way);                     // where a shot starts; never behind a wall
	int32 DrawLoose(const UObject* Context, const FVector& From, float Reach, const FVector& To);   // loose things on the floor fly there
	bool InTriangle(const FVector& Point, const FVector& A, const FVector& B, const FVector& C);    // on the floor plane

	// Lenses. Tuned numbers already hold most of it; these are for arcs, for parts with a size of their own and for Split.
	const FGloamLensEffect& LensOf(const UGloamSpellCaster* Caster, EGloamSpell Spell);
	float AreaOf(const UGloamSpellCaster* Caster, EGloamSpell Spell);
	float ArcOf(const UGloamSpellCaster* Caster, EGloamSpell Spell, float Degrees);          // never more than a full turn
	FGloamSpellNumbers NumbersOf(const UObject* Context, EGloamSpell Spell);                 // tuned, at the hero's rank, for a skill that is not being cast

	template <typename T>
	T* Spawn(UWorld* World, const FVector& At, const FRotator& Facing = FRotator::ZeroRotator)
	{
		if (!World)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), At, Facing, Params);
	}
}

// Shared root: joints that carry one mesh each.
UCLASS(Abstract)
class AGloamKitThing : public AActor
{
	GENERATED_BODY()

public:
	AGloamKitThing();

protected:
	// The joint may be moved, turned and scaled freely; the mesh hangs on it. Glow below zero keeps the mesh's own look.
	USceneComponent* AddBody(FName MeshName, const FLinearColor& Colour, float Glow, const FVector& Scale);
	UGloamSpellCaster* Source() const { return SourceCaster.Get(); }
	AGloamWizard* Wielder() const;
	void LayChain(int32 First, const FVector& From, const FVector& To, float Sag);     // spreads the joints from First on along a line

	TWeakObjectPtr<UGloamSpellCaster> SourceCaster;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> BodyJoints;
};

// ---------------------------------------------------------------- Harrier: bolts

struct FGloamBarbPlan
{
	FVector From = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	float Speed = 2200.f;
	float Range = 1500.f;
	float Width = 18.f;
	int32 Pierce = 0;
	float FocusPerHit = 0.f;
	float Size = 1.f;
	float SplitShare = 0.f;                 // Split Barb: three more at this share on the first hit
	bool bSureCrit = false;
	bool bReturns = false;                  // turns at the end of its range and strikes again on the way home
	bool bFromFoe = false;                  // a shot thrown back: starts a little higher and glows
	FName Mesh;                             // none: a sliver of light
	FVector MeshScale = FVector(3.1, 0.75, 0.75);
	FLinearColor Colour = FLinearColor(0.62f, 0.68f, 0.70f);
	float Glow = 2.2f;                      // below zero keeps the mesh's own look
	float Roll = 0.f;                       // degrees per second, for things that tumble
	bool bTrail = false;
	TFunction<void(AGloamCreature* /*Victim*/, const FVector& /*At*/)> OnHit;     // after the blow; the victim may have fallen
	TFunction<void(const FVector& /*At*/)> OnEnd;                                 // where it stopped, once
	TFunction<float(AGloamCreature* /*Victim*/)> Scale;                           // asked before the blow: its share of the damage
	FGloamHit Hit;
};

UCLASS()
class AGloamBarb : public AGloamKitThing
{
	GENERATED_BODY()

public:
	AGloamBarb();
	static AGloamBarb* Shoot(UGloamSpellCaster* InCaster, const FGloamBarbPlan& InPlan, AGloamCreature* Skip = nullptr);
	virtual void Tick(float DeltaTime) override;

private:
	void Split(const FVector& At, AGloamCreature* Struck);

	FGloamBarbPlan Plan;
	float Flown = 0.f;
	float Age = 0.f;
	bool bHoming = false;
	bool bSplitDone = false;
	TArray<TWeakObjectPtr<AGloamCreature>> Hurt;
};

// Pinning Harpoon: only the look. It stays in whoever it pinned, on its line.
UCLASS()
class AGloamHarpoon : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static void Show(UGloamSpellCaster* InCaster, const FVector& From, const FVector& To, AGloamCreature* Pinned, float Seconds,
		EGloamElement InLook = EGloamElement::Volt);
	virtual void Tick(float DeltaTime) override;

private:
	TWeakObjectPtr<AGloamCreature> Held;
	FVector Start = FVector::ZeroVector;
	FVector Tip = FVector::ZeroVector;
	FVector Way = FVector::ForwardVector;
	float Age = 0.f;
	float Stays = 0.5f;
	EGloamElement Look = EGloamElement::Volt;
};

// ---------------------------------------------------------------- Harrier: ground and air

struct FGloamSnarePlan
{
	float Radius = 180.f;
	float Seconds = 20.f;
	float RootSeconds = 2.5f;
	float PullRadius = 0.f;                 // rank 10: gathers this far before it shuts
	float WeakenShare = 0.f;
	FGloamHit Hit;
};

UCLASS()
class AGloamSnare : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Set(UGloamSpellCaster* InCaster, const FGloamSnarePlan& InPlan);
	virtual void Tick(float DeltaTime) override;
	bool IsOpen() const { return Stage == 0; }

private:
	void Snap();

	FGloamSnarePlan Plan;
	int32 Stage = 0;                        // 0 open, 1 pulling, 2 shut
	float Age = 0.f;
	float StageTime = 0.f;
	float Pulse = 0.f;
};

UCLASS()
class AGloamSmoke : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Puff(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, float InScorch, EGloamElement InLook = EGloamElement::Ember);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	bool Covers(const FVector& At) const;

private:
	float Reach = 320.f;
	float TimeLeft = 5.f;
	float Beat = 0.f;
	float ScorchBeat = 0.4f;
	float Billow = 0.f;
	float Scorch = 0.f;                     // damage of a beat twice a second, 0 for none
	EGloamElement Look = EGloamElement::Ember;
	int32 Mark = 0;
	bool bMarked = false;
};

struct FGloamFlockPlan
{
	int32 Birds = 6;
	float Seconds = 10.f;
	float Reach = 1000.f;                   // around the hero
	bool bLonger = false;                   // rank 10: every kill adds a second
	bool bStorm = false;                    // Storm Gulls: volt that jumps once
	FGloamHit Hit;
};

USTRUCT()
struct FGloamGull
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<USceneComponent> Joint;
	TWeakObjectPtr<AGloamCreature> Prey;
	FVector At = FVector::ZeroVector;
	FVector Speed = FVector::ZeroVector;
	float Rest = 0.f;
	float Phase = 0.f;
	float Roll = 0.f;
	float Chase = 0.f;                      // seconds after the same prey; it gives up in the end
};

UCLASS()
class AGloamGullFlock : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Release(UGloamSpellCaster* InCaster, const FGloamFlockPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void FindPrey(FGloamGull& Bird, const FVector& Home) const;
	void Peck(const FVector& From, AGloamCreature* Victim);

	FGloamFlockPlan Plan;
	UPROPERTY() TArray<FGloamGull> Birds;
	float TimeLeft = 10.f;
	float Age = 0.f;
	float CryLeft = 0.6f;
};

struct FGloamRainPlan
{
	float Radius = 380.f;
	float Seconds = 4.f;
	float Every = 0.3f;
	bool bSlows = false;
	bool bFollows = false;
	FGloamHit Hit;
};

UCLASS()
class AGloamBarbRain : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Pour(UGloamSpellCaster* InCaster, const FGloamRainPlan& InPlan);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void DropAgain(int32 Index, float Head);

	struct FFalling
	{
		FVector Spot = FVector::ZeroVector;
		float Height = 0.f;
	};
	FGloamRainPlan Plan;
	TArray<FFalling> Falling;
	float TimeLeft = 4.f;
	float Beat = 0.f;
	float CueLeft = 0.f;
	int32 Mark = 0;
	bool bMarked = false;
};

// ---------------------------------------------------------------- Bellwarden

struct FGloamAnchorPlan
{
	FVector Direction = FVector::ForwardVector;
	float Length = 900.f;
	float HalfWidth = 60.f;
	float Speed = 4400.f;
	float RootSeconds = 0.f;
	int32 Hops = 0;                         // Chained Anchor
	FGloamHit Hit;
};

UCLASS()
class AGloamAnchor : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamAnchor* Throw(UGloamSpellCaster* InCaster, const FGloamAnchorPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void Hook(AGloamCreature* Victim);
	AGloamCreature* NextHop() const;
	void DrawChain();

	FGloamAnchorPlan Plan;
	int32 Stage = 0;                        // 0 out, 1 hopping, 2 home
	FVector Head = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	TWeakObjectPtr<AGloamCreature> Hopping;
	TArray<TWeakObjectPtr<AGloamCreature>> Hooked;
	float Age = 0.f;
	float ChainAge = 0.f;
};

struct FGloamCrack
{
	FVector From = FVector::ZeroVector;
	FVector Direction = FVector::ForwardVector;
	float Length = 1200.f;
	float Delay = 0.f;
	float Next = 0.f;                       // distance of the next burst
};

struct FGloamFaultPlan
{
	TArray<FGloamCrack> Cracks;
	float HalfWidth = 110.f;
	float Speed = 2800.f;
	float BurnDamage = 0.f;                 // per half second, 0 for none
	float BurnSeconds = 3.f;
	FGloamHit Hit;
};

UCLASS()
class AGloamFault : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Open(UGloamSpellCaster* InCaster, const FGloamFaultPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void Erupt(const FVector& At, const FVector& Along);

	struct FStone
	{
		int32 Joint = 0;
		FVector At = FVector::ZeroVector;
		float Born = 0.f;
	};
	FGloamFaultPlan Plan;
	TArray<FStone> Stones;
	TArray<TWeakObjectPtr<AGloamCreature>> Hurt;
	float Age = 0.f;
	float BurnLeft = 0.f;
	float BurnBeat = 0.5f;
	int32 Eruptions = 0;
	bool bOpen = true;
};

// Brass Guard: plates that circle the hero while it holds.
UCLASS()
class AGloamGuardPlates : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Raise(UGloamSpellCaster* InCaster);
	void Rattle() { Pulse = 1.f; }
	void Drop() { bDropping = true; }
	virtual void Tick(float DeltaTime) override;

private:
	float Age = 0.f;
	float Pulse = 0.f;
	float Shown = 0.f;
	bool bDropping = false;
};
