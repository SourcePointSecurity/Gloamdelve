// The hero's body in the world, whatever the class: movement, aiming, spells, dodge, mana, ward, tonics and camera.
// OWNER: package 2. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamBody.h"
#include "GloamCreature.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamLockOn.h"
#include "GloamWizard.generated.h"

class AGloamBoss;
class UCameraComponent;
class UGloamHero;
class UGloamFamiliar;
class UGloamPathSkill;
class UGloamPuppet;
class UGloamSecondHand;
class UGloamSpellCaster;
class UPointLightComponent;
class USpringArmComponent;
class UStaticMeshComponent;

// One frame of play input, already turned into floor directions. Made by the controller only.
struct FGloamIntent
{
	static constexpr int32 BasicBit = 0;    // bits 1..5 are the spell buttons

	FVector Move = FVector::ZeroVector;     // length 0..1
	FVector Look = FVector::ZeroVector;     // right stick, length 0..1
	uint32 Held = 0;
	uint32 Pressed = 0;
	bool bDodge = false;
	bool bTonic = false;
	bool bLockOn = false;
	bool bPad = true;
};

UCLASS()
class AGloamWizard : public AGloamCreature
{
	GENERATED_BODY()

public:
	AGloamWizard(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual bool TurnsShots() const override;                  // Lens Ward at rank 5

	static AGloamWizard* Find(const UObject* WorldContext);    // null when there is no wizard yet
	static void FigureOf(EGloamHeroClass Which, FName& Figure, EGloamStance& Stance);      // the body of a class and how it stands

	// World calls these.
	void Restore();                                            // full health, mana and tonics; clears cooldowns
	void AddTonic(int32 Count = 1);
	void TakeRoadGift(bool bFullGauge);                        // one tonic more than fits, see World/GloamRoads.cpp
	void Shake(float Strength);                                // 0..1, scaled by the option
	void SetInputEnabled(bool bEnabled);                       // off while a floor loads or after death

	// The HUD reads these.
	float GetMana() const { return Mana; }
	float GetMaxMana() const;
	float GetWard() const { return Ward; }
	int32 GetTonics() const { return Tonics; }
	float CooldownLeft(EGloamSpell Spell) const;               // seconds
	float CooldownFraction(EGloamSpell Spell) const;           // 1 just cast, 0 ready
	float DodgeFraction() const;                               // 1 just used, 0 ready
	bool CanAfford(EGloamSpell Spell) const;
	FVector GetAim() const { return Aim; }                     // unit vector on the floor plane
	AActor* GetAimTarget() const { return AimTarget.Get(); }
	AActor* GetLocked() const;                                 // the foe held by lock-on, or null
	void HitStop(float Seconds, AGloamCreature* Victim);       // hero and victim only; respects the option
	void KickCamera(const FVector& Direction, float Strength); // along a blow, 0..1
	bool MayCallHome() const;                                  // no foe awake within 1500

	// Class kits call these (see GloamKit.h).
	UGloamBody* GetBody() const { return Body; }               // null when the skinned body is missing: use the puppet
	EGloamHeroClass HeroClass() const;
	UGloamSpellCaster* GetCaster() const { return Caster; }
	UGloamSecondHand* GetSecondHand() const { return HandTwo; }
	bool Rush(const FVector& Direction, float Length, float Seconds, bool bPassFoes);  // carried along the floor, never through walls
	bool IsRushing() const;
	void Shield(float Amount) { RaiseWard(Amount); }
	void Perform(EGloamAct What, float Seconds, float Strike = 0.45f);     // the body's act, or the puppet's nearest pose
	FVector HandAt(bool bRight = true) const;                  // world place of what the hand holds
	void GlowHand(EGloamElement Element, float Strength);      // a short light at the hand, 0..1
	void FaceFor(const FVector& Direction, float Seconds);     // the body keeps looking that way unless the player aims elsewhere

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;                // then AGloamGameMode::HeroFell
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	friend class AGloamController;
	friend class UGloamSpellCaster;
	friend class UGloamSecondHand;                             // gives a dodge or some gauge back
	friend class UGloamPathSkill;                              // aim and mana
	friend class UGloamWizardPath;                             // sticks, cursor and dodge
	friend class UGloamWickPath;                               // stick, basic button and the end of a rush
	friend struct FGloamWizardCommands;
	friend struct FGloamExtrasHand;                            // health and gauge carried through the small door
	friend struct FGloamTradesHand;                            // round six: World/GloamTradesHand.h
	friend struct FGloamBrews;                                 // what the harbour's garden gives in place of a tonic
	friend class UGloamForgeHand;                              // prices that gear takes, and its tonics
	friend class UGloamPowers4;                                // the Moth's Garb gives the dodge back
	friend class UGloamGuard;                                  // trial: dodges by itself in the tours
	friend class UGloamLifeHand;                               // the last breath, the gauge, and walking through foes

	void TakeIntent(const FGloamIntent& In);                   // called before movement ticks, so there is no added delay
	const FGloamSheet& SheetNow() const;
	void BindHero();
	void HeroChanged();
	void BuildBody();
	void DressHands();
	void RefreshSpeed();
	void DressClass();                                         // body, stance and gait of the hero's class
	void TickGauge(float DeltaTime);
	bool HoldsStill() const;                                   // rooted, rushing, getting up, or the kit says so
	void FootDown(bool bRight, const FVector& At);             // from the body; the puppet is stepped by distance
	void StepPuppetFeet(float DeltaTime);
	void LevelUp(int32 NewLevel);
	void Hurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit);

	void UpdateAim(float DeltaTime);
	bool ReadCursor(FVector& OutFloor, AActor*& OutFoe) const;
	AActor* AssistTarget(const FVector& Direction, float MaxDegrees) const;
	void UpdateFacing(float DeltaTime);
	void UpdateFeel(float DeltaTime);                          // shake, lantern flicker, ward shell
	void UpdateCamera(float DeltaTime);                        // looks a little ahead, steps back from a crowd
	const AGloamBoss* EnteringBoss() const;                    // the one that makes its entrance now, or null
	bool AimsElsewhere() const;                                // since FaceFor was called
	void KeepOnFloor();

	bool CarryAlong(const FVector& Stride);                    // one step of a dodge or rush; false when a wall stopped it
	void StepRush(float DeltaTime);
	void EndRush();

	bool TryDodge();
	void StepDodge(float DeltaTime);
	void EndDodge();
	void SetGhost(bool bOn);                                   // passes through foes while on
	bool TryTonic();
	void StopEverything();

	// Shared with the caster.
	bool PayMana(float Cost);
	void GainMana(float Amount);
	void RaiseWard(float Amount);
	void DropWard();
	FVector FloorPoint() const;                                // feet, Z = 0
	bool UsingPad() const { return Intent.bPad; }
	void ThawPuppets();                                        // all of them, at once

	UPROPERTY() TObjectPtr<USpringArmComponent> Boom;
	UPROPERTY() TObjectPtr<UCameraComponent> Eye;
	UPROPERTY() TObjectPtr<UPointLightComponent> LanternLight;
	UPROPERTY() TObjectPtr<UPointLightComponent> HandLight;
	UPROPERTY() TObjectPtr<USceneComponent> Ears;              // audio listener; keeps the camera's heading
	UPROPERTY() TObjectPtr<USceneComponent> WardPivot;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> WardShell;
	UPROPERTY() TObjectPtr<UGloamSpellCaster> Caster;
	UPROPERTY() TObjectPtr<UGloamSecondHand> HandTwo;
	UPROPERTY() TObjectPtr<UGloamBody> Body;

	UPROPERTY() TObjectPtr<UGloamFamiliar> Familiar;
	TWeakObjectPtr<UGloamHero> BoundHero;
	FDelegateHandle HeroHandle;
	FDelegateHandle LevelHandle;
	FGloamIntent Intent;
	FVector RawAim = FVector::ForwardVector;                   // before the assist bends it
	FVector CursorPoint = FVector::ZeroVector;
	FVector LastSafe = FVector::ZeroVector;
	FName WornStaff;
	EGloamRarity WornMetal[2] = { EGloamRarity::Plain, EGloamRarity::Plain };
	FName WornOffhand;

	EGloamHeroClass DressedAs = EGloamHeroClass::Count;        // Count: not dressed yet

	bool bInputOn = true;
	bool bBodyBuilt = false;
	bool bGod = false;
	bool bFreeMana = false;
	float LookHold = 0.f;                                      // the aim stays put this long after the right stick is let go

	bool bDodging = false;
	bool bGhost = false;
	float GhostLeft = 0.f;                                     // longest time it stays on after a dodge ends inside a foe
	float DodgeTime = 0.f;
	float DodgeLeft = 0.f;                                     // cooldown
	float DodgeTotal = 1.f;
	float SafeLeft = 0.f;                                      // cannot be hurt
	FVector DodgeDirection = FVector::ForwardVector;
	int32 DodgesReady = 1;                                     // two with Quick Reel

	bool bRushing = false;
	float RushTime = 0.f;
	float RushSeconds = 0.f;
	float RushLength = 0.f;
	FVector RushDirection = FVector::ForwardVector;

	float TonicLeft = 0.f;
	float TonicTick = 0.f;
	float TonicPerSecond = 0.f;
	float ShakeLevel = 0.f;
	float Clock = 0.f;
	float WardFull = 1.f;
	float WardPulse = 0.f;
	float LastMaxMana = 0.f;

	// Feel.
	float FaceYaw = 0.f;                                       // where the body wants to look
	float FaceRate = 0.f;                                      // degrees per second, kept by the spring
	FGloamLockOn Lock;
	TWeakObjectPtr<AActor> LastCauser;                         // of the hit that FilterHit saw last
	struct FStilled
	{
		TWeakObjectPtr<UGloamPuppet> Doll;
		float Left = 0.f;
	};
	TArray<FStilled> Stilled;                                  // a puppet has no Freeze of its own, so its tick rests
	FGloamStopGate StopGate;
	FVector FaceWay = FVector::ForwardVector;                  // FaceFor
	float FaceLeft = 0.f;
	FVector FaceLook = FVector::ZeroVector;                    // where the stick and the cursor were when it was called
	FVector2D FaceCursor = FVector2D::ZeroVector;
	float WalkShare = 1.f;                                     // what a cast leaves of the speed, smoothed
	FVector KickNow = FVector::ZeroVector;                     // cm, world space
	FVector KickRate = FVector::ZeroVector;
	FVector CameraLead = FVector::ZeroVector;
	FVector LeadRate = FVector::ZeroVector;
	float CrowdClock = 0.f;
	float CrowdZoom = 0.f;                                     // 0..1: how much of the step back is taken
	float CrowdRate = 0.f;
	bool bStandsBack = false;
	float FallTime = 0.f;
	float HandGlow = 0.f;
	FLinearColor HandColour = FLinearColor::White;
	float LevelGlow = 0.f;
	float LevelPulse = 0.f;
	float StillLeft = 0.f;                                     // getting up: no walking for this long
	float StepLeft = 0.f;                                      // cm to the puppet's next footstep
	bool bStepRight = false;
	double LastStep[2] = { 0.0, 0.0 };
	int32 TintShown = 0;                                       // status colour on the body: 0 none, 1 scorch, 2 chill, 3 jolt

	float Mana = 100.f;
	float Ward = 0.f;
	int32 Tonics = GloamConst::MaxTonics;
	FVector Aim = FVector::ForwardVector;
	TWeakObjectPtr<AActor> AimTarget;
};
