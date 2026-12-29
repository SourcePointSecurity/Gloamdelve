// Anything that can be hurt: the wizard and all foes. The one damage path of the game.
// OWNER: package 4 (Creatures). Public and protected sections are frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamElements.h"
#include "Foes/GloamSides.h"
#include "GameFramework/Character.h"
#include "GloamCreature.generated.h"

class AGloamCreature;
class UGloamPuppet;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FGloamHurt, AGloamCreature* /*Who*/, float /*Amount*/, const FGloamHit&);
DECLARE_MULTICAST_DELEGATE_TwoParams(FGloamFallen, AGloamCreature* /*Who*/, AActor* /*Causer*/);

UCLASS(Abstract)
class AGloamCreature : public ACharacter
{
	GENERATED_BODY()

public:
	AGloamCreature(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void Tick(float DeltaTime) override;

	FGloamHurt OnHurt;
	FGloamFallen OnFallen;

	EGloamTeam GetTeam() const { return Team; }
	bool IsUp() const { return !bFallen; }
	const FGloamHarm& GetHarm() const { return HarmTaken; }    // who has hurt it, for the prize
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	float HealthFraction() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }
	bool IsChilled() const { return ChillLeft > 0.f; }
	void ChillFor(float Seconds) { ChillLeft = FMath::Max(ChillLeft,Seconds); }
	bool IsExposed() const { return ExposedLeft > 0.f; }
	void ExposeFor(float Seconds) { ExposedLeft = FMath::Max(ExposedLeft,Seconds); }
	bool IsScorched() const { return ScorchLeft > 0.f; }
	bool IsJolted() const { return JoltLeft > 0.f; }
	bool IsRootedNow() const { return RootLeft > 0.f; }
	void Root(float Seconds);                                  // cannot walk, can still attack; bosses take a third
	void Weaken(float Share, float Seconds);                   // deals this much less damage for a while
	float DealtScale() const { return WeakLeft > 0.f ? 1.f - WeakShare : 1.f; }
	float SpeedFactor() const;                                 // chill slow, 1 when free
	UGloamPuppet* GetPuppet() const { return Puppet; }

	// Applies resistances (FilterHit), status, push, flash, number, sound; calls Fall at zero. Returns damage dealt.
	// Causer is the creature behind the hit, never the shot or pool itself. (AActor already has a ReceiveHit.)
	float TakeHit(FGloamHit Hit, AActor* Causer);
	virtual bool TurnsShots() const { return false; }          // a shot asks this before it hits; true sends it back
	void Heal(float Amount);
	void SetMaxHealth(float NewMax, bool bRefill);             // without refill, keeps the health fraction

	// Hit every standing member of VictimTeam once. Walls block when bNeedSight is true.
	static TArray<AGloamCreature*> HitCircle(UWorld* World, const FVector& Centre, float Radius, const FGloamHit& Hit,
		EGloamTeam VictimTeam, AActor* Causer, bool bNeedSight = true);
	static TArray<AGloamCreature*> HitLine(UWorld* World, const FVector& From, const FVector& To, float HalfWidth,
		const FGloamHit& Hit, EGloamTeam VictimTeam, AActor* Causer);

	// Everyone standing on the hero's side: the hero, the hound and other companions. Refreshed a few times a second.
	static const TArray<TWeakObjectPtr<AGloamCreature>>& HeroSide(UWorld* World);

protected:
	// Change or cancel a hit before it lands (armour, ward, dodge, plating). Return the final amount.
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) { return Hit.Amount; }
	float LeaveOneHealth(float Amount);                       // protect this blow inside FilterHit
	virtual void Fall(AActor* Causer);                         // sets bFallen, stops collision, broadcasts OnFallen
	virtual void HurtShown(const FGloamHit& Hit, float Amount);    // the look of a blow that landed: flash, flinch, spray

	UPROPERTY() TObjectPtr<UGloamPuppet> Puppet;
	EGloamTeam Team = EGloamTeam::Foe;
	float Health = 1.f;
	float MaxHealth = 1.f;
	bool bFallen = false;
	bool bLeaveOneHealth = false;                            // scoped to the hit being filtered
	FGloamHarm HarmTaken;                                      // new with every body; on a floor that is kept it goes along
	float ChillLeft = 0.f;
	float ExposedLeft = 0.f;
	GloamElements::FPrimer Primer;
	GloamElements::FDose Poison;
	TWeakObjectPtr<AActor> PoisonCauser;
	void ClearReactions();
	void ApplyReaction(const GloamElements::FCombo& Pair, const FGloamHit& Hit, float Raw, AActor* Causer);
	float ScorchLeft = 0.f;
	float ScorchPerSecond = 0.f;
	float JoltLeft = 0.f;
	float RootLeft = 0.f;
	float WeakLeft = 0.f;
	float WeakShare = 0.f;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	friend struct FGloamTradesHand;                            // round six: World/GloamTradesHand.h
	friend class AGloamFoe;
	friend struct FGloamChoicesHand;                           // a price in health, and the mercy of those who kneel
	friend struct FGloamSkyHand;                               // over the edge of a floor: World/GloamSkyThings.h

	// True when no wall or solid prop stands between two points of the floor plane.
	static bool SightClear(const UWorld* World, const FVector& From, const FVector& To);
	void ApplyStatus(const FGloamHit& Hit, float RawAmount, AActor* Causer);
	void ApplyPush(const FGloamHit& Hit, AActor* Causer);
	void TickStatus(float DeltaTime);
	void TickPush(float DeltaTime);

	FVector PushVelocity = FVector::ZeroVector;
	TWeakObjectPtr<AActor> ScorchCauser;
	float ScorchBeat = 0.f;                                    // time to the next scorch tick
	float ChillShare = 0.35f;                                  // speed lost while chilled; bosses lose less
};
