// The Bellwarden: weight. Slow wide blows, a gauge that is built by landing them, foes thrown about.
#pragma once

#include "GloamKit.h"
#include "GloamWardenKit.generated.h"

class AGloamGuardPlates;
class UGloamWardenPath;
enum class EGloamAct : uint8;

UCLASS()
class UGloamWardenKit : public UGloamKit
{
	GENERATED_BODY()

public:
	virtual void Setup(UGloamSpellCaster* InCaster) override;
	virtual void Begin(EGloamSpell Spell, float& OutLead, float& OutWhole) override;
	virtual bool Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Interrupted(EGloamSpell Spell) override;
	virtual void Step(float DeltaTime, uint32 Held) override;
	virtual void Reset() override;
	virtual float MoveFactor() const override;
	virtual float WalkWhileCasting(EGloamSpell Spell) const override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) override;
	virtual void FoeFell(AGloamCreature* Who) override;
	virtual void Dodged(const FVector& From) override;
	virtual bool TurnsShots() const override;
	virtual float DamageFactor(EGloamSpell Spell) const override;

	// Skill paths (Hero/GloamPathsWarden.*) that are open have a say in the calls above.
	void Join(UGloamWardenPath* Path);
	void TollAfterSlam();                                       // Drowned Choir
	bool SpendSpareCharge(float Cooldown);                      // Rolling Thunder: true for the first use of two

private:
	struct FDebt                                                // Unmoved: harm that is still to come
	{
		float PerBeat = 0.f;
		int32 Beats = 0;
		TWeakObjectPtr<AActor> Causer;
	};

	void Soon(float Seconds, TFunction<void()> Do);             // like the caster's Later, but safe when the kit is gone
	void Pose(EGloamAct Act, float Lead, float Whole);          // damage lands Lead seconds in
	float Pace() const;                                         // cast speed
	bool IsHighWater() const;
	void Weight(const FVector& Way, float Stop, float Kick) const;                 // hit stop and a push of the camera along the blow
	void Thump(float Shake, float Rumble, float Seconds) const;

	void Swing(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Blow(const FVector& Way, bool bHeavy, bool bEcho, const FGloamSpellNumbers& Numbers, int32 Rank);
	void Toss(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Slam(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Ring(const FVector& At, float Radius, float Share);
	bool Charge(const FGloamSpellNumbers& Numbers, int32 Rank);
	void StepCharge(float DeltaTime);
	void EndCharge();
	void Guard(const FGloamSpellNumbers& Numbers, int32 Rank);
	void EndGuard(bool bBurst);
	void StepSpin(float DeltaTime);
	void EndSpin();
	void Toll(const FGloamSpellNumbers& Numbers, int32 Rank, float Part = 1.f);    // Part below 1: the ring that follows a Bell Slam
	void Crack(const FGloamSpellNumbers& Numbers, int32 Rank);
	void PayDebts(float DeltaTime);
	UGloamWardenPath* PathOf(EGloamSpell Spell) const;          // null when the skill goes the old way
	TArray<UGloamWardenPath*, TInlineAllocator<8>> OpenPaths() const;

	TArray<TWeakObjectPtr<UGloamWardenPath>> Joined;

	// Maul Swing
	int32 Combo = 0;                                            // the blow that comes next, 0-based
	bool bHeavyNow = false;
	bool bHeavyLast = false;                                    // the blow that fell last, for the echo of a lens
	float ComboLeft = 0.f;                                      // the combo is forgotten after this
	float LungeLeft = 0.f;

	// Breaker Charge
	bool bCharging = false;
	float ChargeTime = 0.f;
	int32 ChargeRank = 0;
	bool bChargeKilled = false;
	float ChargeWidth = 90.f;
	float ChargeSeconds = 0.45f;
	FVector ChargeWay = FVector::ForwardVector;
	FVector ChargeSpot = FVector::ZeroVector;
	TArray<TWeakObjectPtr<AGloamCreature>> Carried;
	int32 SpareCharges = 1;                                     // Rolling Thunder
	float SpareClock = 0.f;

	// Brass Guard
	float GuardLeft = 0.f;
	int32 GuardRank = 0;
	float Stopped = 0.f;
	float CounterLeft = 0.f;
	TWeakObjectPtr<AGloamGuardPlates> Plates;

	// Riptide
	bool bSpinning = false;
	float SpinTime = 0.f;
	float SpinBeat = 0.f;
	float SpinAct = 0.f;
	int32 SpinRank = 0;
	int32 SpinTurns = 0;
	float SpinRadius = 230.f;
	float SpinEvery = 0.25f;

	float RousedLeft = 0.f;                                     // Deep Toll at rank 5

	// Keystones
	int32 HitCount = 0;
	bool bRinging = false;
	bool bPaying = false;
	float DebtBeat = 0.5f;
	TArray<FDebt> Debts;
};
