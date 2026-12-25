// What a skill does once it has taken a path: one class for each path. The table and the arithmetic are in Rules/GloamPaths.*.
// The caster keeps the book and asks it at a few fixed places; with no path open every answer is "do as before".
//
// Who does what:
// - The caster does buttons, wind-up, cost, cooldown and the echo, as for any skill. Its numbers are already those of the path.
// - A path does what happens. Everything it strikes goes through UGloamSpellCaster::Strike inside an FGloamCredit, so lenses,
//   hit stop and all that counts blows work by themselves.
// - A blow can end the fight or the hero, and then Clear runs in the middle of it: ask for your own things again after each one.
#pragma once

#include "GloamTypes.h"
#include "Hero/GloamSpellActors.h"
#include "Rules/GloamPaths.h"
#include "UObject/Object.h"
#include "GloamPathSkills.generated.h"

class AGloamCreature;
class AGloamWizard;
class UGloamSpellCaster;

UCLASS(Abstract)
class UGloamPathSkill : public UObject
{
	GENERATED_BODY()

public:
	void Setup(UGloamSpellCaster* InCaster, const FGloamPathInfo& InRow);
	const FGloamPathInfo& GetRow() const { return Row; }

	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) { return false; }    // the blow of a cast; false: refused, nothing is paid
	virtual bool Press() { return false; }                     // its button goes down; true: that was an answer and no new cast
	virtual bool IsBusy() const { return false; }              // true: no new cast now, ready or not

	virtual bool IsHeld() const { return false; }              // runs while the button is down, from GoOff to Released
	virtual float HoldCost(float DeltaTime) { return 0.f; }    // mana for this frame
	bool PayHold(float DeltaTime);                             // false: the gauge is empty
	virtual void Hold(float DeltaTime) {}
	virtual void Released() {}                                 // let go, out of mana, dodged or another skill
	virtual float ActSeconds(float Own) const { return Own; }  // length of the body's move
	virtual bool LetsBasic() const { return true; }            // held: the basic attack goes on beside it
	virtual bool IsDone() const { return false; }              // held: it ends by itself now, button or not

	virtual void Step(float DeltaTime) {}                      // every frame while the path is open
	virtual void Clear() {}                                    // new floor, death or another path: remove everything made

protected:
	// The parts of the caster and the hero that every path may use.
	AGloamWizard* Hero() const;
	FVector Feet() const;
	int32 RankNow() const;
	FGloamSpellNumbers NumbersNow() const;                     // of the path, with lenses
	bool IsSteered() const;                                    // the player aims: mouse, right stick or a lock. Else the thumb is on the button
	float SurgeNow() const;                                    // above 1 inside the GoOff of a free cast by Deep Current
	float OldCooldown() const;                                 // of the skill without its path, lenses and gear included
	float LeadNow() const;                                     // of the cast that goes off, cast speed included
	float RestNow() const;
	void StartCooldown() const;
	void CooldownTo(float Share) const;                        // starts it with only this share of it left
	void GuardAgain() const;                                   // the ward of a Guard lens
	void Jolt(AGloamCreature* Victim) const;
	void Line(const FVector& From, const FVector& To, float HalfWidth, float Amount, bool bJolts) const;    // one old lance
	void Buzz(float Strength, float Seconds) const;
	FVector StopAt(const FVector& From, const FVector& To, bool& bOutWall) const;
	int32 Smash(const FVector& From, const FVector& To, float HalfWidth) const;       // crates and urns; returns how many broke
	void StrikeAlong(const TArray<FVector>& Way, float HalfWidth, const FGloamHit& Hit, bool bJolts) const;    // each foe once, along a bent line

	UPROPERTY() TObjectPtr<UGloamSpellCaster> Caster;
	FGloamPathInfo Row;
};

// The paths that are open now. Owned by the caster.
UCLASS()
class UGloamPathBook : public UObject
{
	GENERATED_BODY()

public:
	void Setup(UGloamSpellCaster* InCaster) { Caster = InCaster; }
	static UClass* ClassFor(FName Id);                         // null for an unknown path

	void Shape(EGloamSpell Spell, FGloamSpellNumbers& Numbers) const;
	bool Takes(EGloamSpell Spell) const { return Of(Spell) != nullptr; }
	bool GoOff(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank);
	bool Press(EGloamSpell Spell);
	bool IsBusy(EGloamSpell Spell) const;
	float ActSeconds(EGloamSpell Spell, float Own) const;

	bool IsHeld(EGloamSpell Spell) const;
	bool PayHold(float DeltaTime);
	void Hold(float DeltaTime);
	void Ended(EGloamSpell Spell);
	bool LetsRun(EGloamSpell Spell) const;                     // the basic attack goes on beside a held path
	float WalkShare() const;

	void Step(float DeltaTime);
	void Reset();

private:
	UGloamPathSkill* Of(EGloamSpell Spell) const { return Open.FindRef(Spell); }
	UGloamPathSkill* Running() const;                          // the held one that runs now
	void Refresh();                                            // after the switch, the choice or the rank changed

	UPROPERTY() TObjectPtr<UGloamSpellCaster> Caster;
	UPROPERTY() TMap<EGloamSpell, TObjectPtr<UGloamPathSkill>> Open;
};

// ---------------------------------------------------------------- Glass Lance, first path: Held Light

// The look of the beam: a chain of light from the hand through a few knots.
UCLASS()
class AGloamGlassBeam : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Shine(UGloamSpellCaster* InCaster, EGloamElement Element, int32 Knots);
	void Follow(const FVector& Hand, const TArray<FVector>& Way);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	TArray<int32> Links;
};

UCLASS()
class UGloamHeldLight : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsHeld() const override { return true; }
	virtual float HoldCost(float DeltaTime) override;
	virtual void Hold(float DeltaTime) override;
	virtual void Released() override { Clear(); }
	virtual float ActSeconds(float Own) const override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

	// One frame of bending. Yaws: from the hero's hand outward, degrees. Every part of the beam trails the one before it.
	static void Bend(TArrayView<float> Turns, float Goal, float Near, float Far, float DeltaTime);

private:
	static constexpr int32 Parts = 4;

	float OneTurn() const;
	void Steer(float DeltaTime);
	AGloamCreature* PickMark() const;
	void Lay();                                                // works out Way
	void Beat();
	void TurnDone();                                           // as much damage as one old lance has been dealt

	TWeakObjectPtr<AGloamGlassBeam> Beam;
	TWeakObjectPtr<AGloamCreature> Mark;                       // held on to while nobody steers
	TArray<FVector> Way;                                       // on the floor, from the hero outward
	float Yaws[Parts] = {};
	bool bWall = false;
	float NextBeat = 0.f;
	int32 Beats = 0;
	bool bPaidFirst = false;
	float FreeLeft = 0.f;                                      // Deep Current
	float Wide = 1.f;
	float Lead = 0.14f;
	float Rest = 0.13f;
	float LookRest = 0.f;
};

// ---------------------------------------------------------------- Glass Lance, second path: Standing Glass

UCLASS()
class AGloamStuckLance : public AGloamSpellThing
{
	GENERATED_BODY()

public:
	void Stick(UGloamSpellCaster* InCaster, AGloamCreature* InHost, const FVector& Direction, EGloamElement InElement);
	virtual void Tick(float DeltaTime) override;               // stays with its host, and shows how strong it is
	float Share() const { return FMath::Clamp(Stood / FMath::Max(Full, 0.01f), 0.f, 1.f); }

	// Kept by UGloamStandingGlass.
	float Stood = 0.f;
	float Full = 1.f;                                          // seconds until it is at its strongest
	float Life = 5.f;
	float Radius = 200.f;                                      // of the burst
	float HalfWidth = 45.f;
	bool bWanted = false;                                      // the second press has come
	bool bKept = false;                                        // the button is still down since the throw
	bool bEcho = false;                                        // thrown by an Echo lens

private:
	TWeakObjectPtr<AGloamCreature> Host;
	FVector Gap = FVector::ZeroVector;
	EGloamElement Element = EGloamElement::Force;
	float Pulse = 0.f;
	bool bShone = false;
	UPROPERTY() TObjectPtr<USceneComponent> Joint;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
};

UCLASS()
class UGloamStandingGlass : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return Own() != nullptr; }
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	AGloamStuckLance* Own() const;                          // the one the player threw; echoes do not count
	AGloamCreature* FirstAlong(const FVector& From, const FVector& To, float HalfWidth) const;
	void Burst(AGloamStuckLance& Glass);

	TArray<TWeakObjectPtr<AGloamStuckLance>> Standing;
	bool bSoon = false;                                        // pressed again before the lance had left the hand
};
