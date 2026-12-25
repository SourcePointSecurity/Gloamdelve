// What the Wizard's paths do in the world, without those of Glass Lance (Hero/GloamPathSkills.*). Their numbers are in
// Rules/GloamPathsWizard.*. One class for each path, and the things they leave in the world.
//
// The Wizard has no kit, so nobody tells him what he struck. The caster asks the five static functions of UGloamWizardPath
// instead, at one line each. With none of these paths open every answer is "change nothing".
#pragma once

#include "GloamTypes.h"
#include "Hero/GloamPathSkills.h"
#include "Hero/GloamSpellActors.h"
#include "Rules/GloamPathRowsWizard.h"
#include "GloamPathsWizard.generated.h"

class AGloamCreature;
class AGloamFoeShot;
class AGloamWizard;
class UBoxComponent;
class UGloamSpellCaster;
class UPointLightComponent;
struct FGloamIntent;

namespace GloamWizardPaths
{
	UClass* ClassFor(FName Id);                                // null for a path of somebody else
}

UCLASS(Abstract)
class UGloamWizardPath : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	// ---- The caster and the hero ask these. Spell None: a blow that belongs to no skill, or to a burst that a skill set off.
	static float DamageShare(const UGloamSpellCaster* Who, EGloamSpell Spell);                              // in all damage of a skill
	static float StrikeShare(const UGloamSpellCaster* Who, const AGloamCreature& Victim, EGloamSpell Spell);  // in one blow
	static void Struck(UGloamSpellCaster* Who, AGloamCreature* Victim, EGloamSpell Spell);                  // a blow took health
	static void SpellOff(UGloamSpellCaster* Who, EGloamSpell Spell);                                        // a skill is about to go off
	static float WalkShare(const UGloamSpellCaster* Who);                                                   // of the hero's speed

	// ---- For the things in the world.
	static bool IsLooseShot(const AGloamFoeShot* Shot);        // flies at the hero's side
	static FVector FlightOf(const AGloamFoeShot* Shot);
	static float HarmOf(const AGloamFoeShot* Shot);
	static void Soften(AGloamFoeShot* Shot, float Share);
	static void SendHome(AGloamFoeShot* Shot, AGloamCreature* Turner);

	virtual void Step(float DeltaTime) override final;
	virtual void Clear() override final;

protected:
	virtual void Go(float DeltaTime) {}                        // every frame
	virtual void Drop() {}                                     // remove everything made
	virtual float OwnDamage(EGloamSpell Spell) const { return 1.f; }
	virtual float OwnStrike(const AGloamCreature& Victim, EGloamSpell Spell) const { return 1.f; }
	virtual void OnStruck(AGloamCreature* Victim, EGloamSpell Spell) {}
	virtual void OnSpellOff(EGloamSpell Spell) {}
	virtual float OwnWalk() const { return 1.f; }

	FGloamWizardWay Way() const;                               // the numbers of this path at the rank of now
	const FGloamLensEffect& Lens() const;
	float GatherPush() const;                                  // what a Gather lens takes off the push of each hit; add it to undo that
	bool IsTen() const { return RankNow() >= 10; }
	void LongJolt(AGloamCreature* Victim) const;               // jolts it once more just before the first jolt ends

	// Parts of the caster and the hero that are closed to everybody else.
	const FGloamIntent& Stick() const;
	FVector Cursor() const;
	bool IsDodging() const;
	void OldDart() const;
	AGloamCreature* FirstTie(float Range) const;
	void Crackle(const FVector& From, const FVector& To, float Width, EGloamElement Element) const;
	void WardOn(float Amount, float Seconds, int32 AsRank) const;
	bool HasWard() const;                                      // the one of Lens Ward, not one that a lens lent
	void WardOff() const;

private:
	static TArray<TWeakObjectPtr<UGloamWizardPath>>& Everyone();
	static TArray<UGloamWizardPath*, TInlineAllocator<8>> OpenFor(const UGloamSpellCaster* Who);
};

// ================================================================ Lamp Dart

// Wax Seals: small lumps of glowing wax that stick to a foe.
UCLASS()
class AGloamWaxMark : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Stick(UGloamSpellCaster* InCaster, AGloamCreature* On, EGloamElement InLook);
	void Show(int32 Count);
	virtual void Tick(float DeltaTime) override;

private:
	TWeakObjectPtr<AGloamCreature> Foe;
	EGloamElement Look = EGloamElement::Ember;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Lumps;
	float Age = 0.f;
};

UCLASS()
class UGloamWaxSeals : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Go(float DeltaTime) override;
	virtual void Drop() override;
	virtual void OnStruck(AGloamCreature* Victim, EGloamSpell Spell) override;

private:
	struct FSealed
	{
		TWeakObjectPtr<AGloamCreature> Foe;
		TWeakObjectPtr<AGloamWaxMark> Mark;
		TArray<float> Left;                                    // seconds of each seal
	};
	void Break(const TWeakObjectPtr<AGloamCreature>& Foe);

	TArray<FSealed> Sealed;
	int32 Hits = 0;
	bool bBreaking = false;
};

struct FGloamMothPlan
{
	FGloamHit Hit;
	float Second = 0.f;                     // share of the harm for the foe after the first
	float BurstRadius = 0.f;
	float BurstDamage = 0.f;
	float ManaPerFoe = 0.f;
	float Speed = 950.f;
	float Turn = 220.f;
	float Range = 1400.f;
};

UCLASS()
class AGloamKeptMoth : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Hatch(UGloamSpellCaster* InCaster, EGloamElement InLook, float InPhase, float Size);
	void LetGo(const FGloamMothPlan& InPlan, AGloamCreature* At, const FVector& InWay);
	void Vanish();                          // lost by a dodge
	virtual void Tick(float DeltaTime) override;

private:
	AGloamCreature* Seek() const;
	void Bite(AGloamCreature* Victim);

	FGloamMothPlan Plan;
	EGloamElement Look = EGloamElement::Ember;
	UPROPERTY() TObjectPtr<USceneComponent> Joint;
	TWeakObjectPtr<AGloamCreature> Prey;
	TArray<TWeakObjectPtr<AGloamCreature>> Bitten;
	FVector Heading = FVector::ForwardVector;
	float Phase = 0.f;
	float Age = 0.f;
	float Flown = 0.f;
	float Harm = 1.f;
	bool bFree = false;
};

UCLASS()
class UGloamMothKeeping : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override;

protected:
	virtual void Go(float DeltaTime) override;
	virtual void Drop() override;
	virtual float OwnWalk() const override;

private:
	int32 Room() const;                                        // how many he can keep
	void Hatch();
	void LetGo();

	TArray<TWeakObjectPtr<AGloamKeptMoth>> Kept;
	float FullFor = 0.f;
};

// ================================================================ Tidal Ring

struct FGloamTideWallPlan
{
	float Radius = 370.f;
	float Seconds = 3.5f;
	float Every = 1.f;
	float Push = 500.f;
	float Gather = 0.f;                     // cm per second at which foes outside are drawn to it
	float EndReach = 0.f;                   // the ring at the end runs so far beyond
	int32 Touches = 3;
	bool bRunsOut = false;
	FGloamHit Hit;                          // its push already makes good what a Gather lens takes off
	FGloamHit EndHit;
};

UCLASS()
class AGloamTideWall : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Rise(UGloamSpellCaster* InCaster, const FGloamTideWallPlan& InPlan);
	void Again() { bAgain = true; }         // an echo: it falls and stands once more
	virtual void Tick(float DeltaTime) override;

private:
	struct FTouched
	{
		TWeakObjectPtr<AGloamCreature> Foe;
		float Last = -100.f;
		int32 Times = 0;
	};
	void Shape(float Reach, float Height);
	void HoldFoes(float DeltaTime, float Reach);
	void HoldShots(float Reach);

	FGloamTideWallPlan Plan;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Rings;
	TArray<FTouched> Touched;
	TArray<TWeakObjectPtr<AGloamFoeShot>> Seen;      // shots that are inside, or were slowed already
	float Age = 0.f;
	float SprayLeft = 0.f;
	bool bAgain = false;
};

UCLASS()
class UGloamStandingWave : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Drop() override;

private:
	TWeakObjectPtr<AGloamTideWall> Wall;
};

struct FGloamTideFrontPlan
{
	FVector Direction = FVector::ForwardVector;
	float Width = 540.f;
	float Length = 1100.f;
	float Speed = 1000.f;
	float Gather = 0.f;                     // cm towards the middle of the front, over the whole way
	float Height = 1.f;
	FGloamHit Hit;
	FGloamHit WallHit;
	bool bEndsAtHero = false;               // Undertow Knot: it runs back to the hero, and what arrives with it is struck again
};

UCLASS()
class AGloamTideFront : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Run(UGloamSpellCaster* InCaster, const FGloamTideFrontPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	FGloamTideFrontPlan Plan;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Crest;
	TArray<TWeakObjectPtr<AGloamCreature>> Met;
	TArray<TWeakObjectPtr<AGloamCreature>> Carried;
	FVector Start = FVector::ZeroVector;
	float Gone = 0.f;
	float SprayLeft = 0.f;
};

UCLASS()
class UGloamBreaker : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Drop() override;

private:
	void Send(const FVector& Direction, float Share, float Scale);

	TArray<TWeakObjectPtr<AGloamTideFront>> Fronts;
	float Surge = 1.f;                                         // of the cast that sent the first one
};

// ================================================================ Volt Tether

UCLASS()
class UGloamTiedLine : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Go(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FTie
	{
		TArray<TWeakObjectPtr<AGloamCreature>> Foes;           // from the hero outwards
		TArray<int32> Links;                                   // the picture, one line for each of them
		float Left = 0.f;
		float Beat = 0.f;
		int32 Beats = 0;
	};
	void Draw(FTie& Tie) const;
	void Untie(FTie& Tie) const;
	bool Holds(FTie& Tie) const;                               // lets go of the fallen and of those out of reach; false: nothing is left

	TArray<FTie> Ties;
};

UCLASS()
class UGloamHomeward : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Go(float DeltaTime) override;
	virtual void Drop() override;
	virtual void OnSpellOff(EGloamSpell Spell) override;
	virtual float OwnDamage(EGloamSpell Spell) const override;

private:
	struct FHop
	{
		FVector At = FVector::ZeroVector;
		TArray<TWeakObjectPtr<AGloamCreature>> Trail;
		FGloamHit Hit;
		int32 JumpsLeft = 0;
		float Reach = 500.f;
		float Wait = 0.f;
		bool bMayReturn = false;
		bool bLongJolt = false;
		bool bCharges = true;
	};
	void Zap(AGloamCreature* Victim, const FGloamHit& Hit, bool bLongJolt);
	void ComeHome(const FVector& From, int32 Foes, bool bCharges, EGloamElement Element);

	TArray<FHop> Hops;
	float Charge = 0.f;                                        // share for the next other skill
	float ChargeLeft = 0.f;
	float Glimmer = 0.f;
	EGloamSpell Charged = EGloamSpell::None;                   // the skill that took it, until it goes off again
	float ChargedShare = 0.f;
};

// ================================================================ Still Pool

struct FGloamPathPoolPlan
{
	float Radius = 170.f;
	float Seconds = 8.f;
	float Every = 0.5f;
	float Middle = 0.f;                     // within this it does more
	float MiddleShare = 1.f;                // so many times as much
	float RootSeconds = 0.f;
	float MaxExtra = 0.f;                   // seconds that falls inside may add
	float Splash = 0.f;                     // radius of what a fall inside throws up
	bool bFollow = false;                   // Walking Pool
	FGloamHit Hit;
};

UCLASS()
class AGloamPathPool : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Lay(UGloamSpellCaster* InCaster, const FGloamPathPoolPlan& InPlan);
	bool Covers(const FVector& At) const;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Mark();
	void NoteFalls();
	void Beat();

	FGloamPathPoolPlan Plan;
	TArray<TWeakObjectPtr<AGloamCreature>> Inside;
	TArray<TWeakObjectPtr<AGloamCreature>> Held;     // rooted once
	float TimeLeft = 0.f;
	float NextBeat = 0.05f;
	float NextLook = 0.f;
	float NextMote = 0.f;
	float Extra = 0.f;
	int32 MarkHandle = 0;
	bool bMarked = false;
};

UCLASS()
class UGloamDeepWater : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Drop() override;
	virtual float OwnWalk() const override;

private:
	TArray<TWeakObjectPtr<AGloamPathPool>> Pools;
};

// The same with other numbers: wide and thin, and the hero runs on it.
UCLASS()
class UGloamShallows : public UGloamDeepWater
{
	GENERATED_BODY()
};

// ================================================================ Lens Ward

struct FGloamPanePlan
{
	float Width = 340.f;
	float Seconds = 6.f;
	float Health = 100.f;
	float Bonus = 0.f;
};

UCLASS()
class AGloamStandingGlassPane : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	AGloamStandingGlassPane();
	void Stand(UGloamSpellCaster* InCaster, const FGloamPanePlan& InPlan, const FVector& InFacing);
	bool Crosses(const FVector& From, const FVector& To) const;
	float Bonus() const { return Plan.Bonus; }
	void Shine() { Pulse = 1.f; }
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Wear(float Harm);

	UPROPERTY() TObjectPtr<UBoxComponent> Body;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
	TArray<int32> Edges;
	FGloamPanePlan Plan;
	FVector Facing = FVector::ForwardVector;
	float Health = 1.f;
	float TimeLeft = 0.f;
	float Age = 0.f;
	float Pulse = 0.f;
	float PressBeat = 0.f;
};

UCLASS()
class UGloamStandingPane : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Drop() override;
	virtual float OwnStrike(const AGloamCreature& Victim, EGloamSpell Spell) const override;

private:
	TWeakObjectPtr<AGloamStandingGlassPane> Pane;
};

UCLASS()
class UGloamBrittleWard : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return bUp; }

protected:
	virtual void Go(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Burst(float Used, float Share);

	bool bUp = false;
	float Age = 0.f;
	float Left = 0.f;
	float Full = 1.f;
	float Surge = 1.f;
	float Glint = 0.f;
};

// ================================================================ Lodestar

struct FGloamHungStarPlan
{
	FGloamWizardWay Way;
	float Scale = 1.f;                      // of all radii: lenses and Deep Current
	float Stays = 4.f;                      // then it falls by itself
	float Fixed = 0.f;                      // above zero: this share, whatever its age. The second star of an echo
	float BurnDamage = 0.f;
	FGloamHit Hit;                          // with the harm of a whole old star
	bool bSecondSky = false;
	float SecondSky = 0.5f;                 // the share of its two stars
	bool bVigil = false;
};

UCLASS()
class AGloamHungStar : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Hang(UGloamSpellCaster* InCaster, const FGloamHungStarPlan& InPlan);
	void Fall();
	bool IsHanging() const { return FallTime < 0.f; }
	float GetAge() const { return Age; }
	virtual void Tick(float DeltaTime) override;

private:
	float Height() const;
	void Land();

	FGloamHungStarPlan Plan;
	UPROPERTY() TObjectPtr<USceneComponent> Joint;
	float Age = 0.f;
	float FallTime = -1.f;                  // below zero while it hangs
	float RingLeft = 0.f;
	bool bFullShown = false;
};

UCLASS()
class UGloamHungStarPath : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override;

protected:
	virtual void Drop() override;

private:
	TWeakObjectPtr<AGloamHungStar> Star;
	TWeakObjectPtr<AGloamHungStar> Second;
};

UCLASS()
class UGloamStarRain : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override { return StarsLeft > 0; }

protected:
	virtual void Go(float DeltaTime) override;
	virtual void Drop() override { StarsLeft = 0; }
	virtual float OwnWalk() const override { return StarsLeft > 0 ? Way().Walk : 1.f; }

private:
	void Lead(float DeltaTime);

	int32 StarsLeft = 0;
	float Wait = 0.f;
	float Range = 900.f;
	float Scale = 1.f;                                         // of the radii
	FGloamHit Hit;                                             // with the harm of a whole old star
	FVector Place = FVector::ZeroVector;
	float RingLeft = 0.f;
};

// ================================================================ Little Orrery

struct FGloamPathMoonPlan
{
	FGloamWizardWay Way;
	int32 Moons = 4;
	float Seconds = 12.f;
	float Area = 1.f;
	float Length = 1.f;
	float FlyOut = 0.f;                     // Breathing Orbit: damage of each moon at the end
	float DartDamage = 0.f;                 // Borrowed Moon
	FGloamHit Hit;                          // with the harm of one old touch
};

// Both paths: the moons and what they have in common.
UCLASS(Abstract)
class AGloamPathMoons : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	virtual void Assemble(UGloamSpellCaster* InCaster, const FGloamPathMoonPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void Turn(UGloamSpellCaster* Source, float DeltaTime) {}     // moves them and strikes
	virtual void Finish(UGloamSpellCaster* Source) {}
	void Gun(UGloamSpellCaster* Source, float DeltaTime);

	FGloamPathMoonPlan Plan;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	TArray<FVector> Spots;                  // of each moon, on the floor plane
	float Time = 0.f;

private:
	float DartClock = 0.f;
	int32 NextGun = 0;
};

UCLASS()
class AGloamMoonsAround : public AGloamPathMoons
{
	GENERATED_BODY()

public:
	virtual void Assemble(UGloamSpellCaster* InCaster, const FGloamPathMoonPlan& InPlan) override;
	void Breathe();                         // wide or close, unless it has just changed

protected:
	virtual void Turn(UGloamSpellCaster* Source, float DeltaTime) override;
	virtual void Finish(UGloamSpellCaster* Source) override;

private:
	TMap<TWeakObjectPtr<AGloamCreature>, float> LastTouch;
	float Angle = 0.f;
	float Orbit = 0.f;
	float SinceBreath = 10.f;
	float SmashLeft = 0.f;
	bool bWide = true;
};

UCLASS()
class AGloamMoonsOnFoes : public AGloamPathMoons
{
	GENERATED_BODY()

protected:
	virtual void Turn(UGloamSpellCaster* Source, float DeltaTime) override;

private:
	struct FPost
	{
		TWeakObjectPtr<AGloamCreature> Foe;
		FVector LastAt = FVector::ZeroVector;
		float Beat = 0.f;
		bool bHad = false;
	};
	AGloamCreature* Appoint(UGloamSpellCaster* Source, int32 Index) const;

	TArray<FPost> Posts;
	float Angle = 0.f;
};

UCLASS()
class UGloamBreathingOrbit : public UGloamWizardPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return Moons.IsValid(); }

protected:
	virtual void Drop() override;
	void Fill(FGloamPathMoonPlan& Plan) const;
	void Greet(AGloamPathMoons* Made, float Reach) const;      // light, sound and memory

	TWeakObjectPtr<AGloamPathMoons> Moons;
};

UCLASS()
class UGloamAppointedMoons : public UGloamBreathingOrbit
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override { return false; }
};
