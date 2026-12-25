// The Harrier: speed, places and animals. Light quick shots, ground that works for it, a hound that is always there.
#pragma once

#include "GloamKit.h"
#include "GloamHarrierKit.generated.h"

class AGloamHound;
class AGloamSmoke;
class AGloamSnare;
class UGloamHarrierPath;

UCLASS()
class UGloamHarrierKit : public UGloamKit
{
	GENERATED_BODY()

public:
	virtual void Begin(EGloamSpell Spell, float& OutLead, float& OutWhole) override;
	virtual bool Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Interrupted(EGloamSpell Spell) override;
	virtual void Step(float DeltaTime, uint32 Held) override;
	virtual void Reset() override;
	virtual void SheetChanged() override;
	virtual float MoveFactor() const override;
	virtual float WalkWhileCasting(EGloamSpell Spell) const override;
	virtual void Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) override;
	virtual void Dodged(const FVector& From) override;
	virtual float DamageFactor(EGloamSpell Spell) const override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;       // these two only ask the skill paths
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which) override;

	const TArray<TWeakObjectPtr<AGloamHound>>& GetHounds() const { return Hounds; }
	void LendHound(float Seconds);                              // second calling: it comes with Hound Call and goes a little after it

private:
	friend class UGloamHarrierPath;                             // Hero/GloamPathsHarrier: the paths of its skills

	void Soon(float Seconds, TFunction<void()> Do);             // like the caster's Later, but safe when the kit is gone
	bool InSmoke() const;
	void ReadyShot(int32 Rank);                                 // works out ShotBoost and uses up what it is made of
	void KeepHounds(float DeltaTime);

	void Shoot(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Volley(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Snare(const FGloamSpellNumbers& Numbers, int32 Rank);
	bool CallHound(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Lamp(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Harpoon(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Spear(const FVector& Way, const FGloamHit& Hit, const FGloamSpellNumbers& Numbers, int32 Rank, bool bMain, bool bBoosted);   // one line of it
	void Flock(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Rain(const FGloamSpellNumbers& Numbers, int32 Rank);
	void PuffSmoke(const FVector& At, float Radius, float Seconds, float Scorch, EGloamElement Look = EGloamElement::Ember);

	TArray<TWeakObjectPtr<AGloamHound>> Hounds;
	TArray<TWeakObjectPtr<AGloamSnare>> Snares;                 // oldest first
	TArray<TWeakObjectPtr<AGloamSmoke>> Smokes;
	float HoundCheck = 0.f;
	float HoundStays = 0.f;                                     // second calling only: seconds until it leaves

	int32 Shots = 0;                                            // every fifth is a crit at rank 10
	float ShotBoost = 1.f;                                      // set only while a shot goes off
	bool bSmokeShot = false;                                    // Smoke Lamp at rank 5: the next hit from smoke
	float StillFor = 0.f;                                       // Cold Patience
	bool bPatient = false;

	// Skill paths.
	TArray<TWeakObjectPtr<UGloamHarrierPath>> Ways;             // open now; they come and go by themselves
	bool bVeiled = false;                                       // Carried Smoke: as good as standing in smoke
	float SmokeBonus = 2.f;                                     // of the first hit from smoke
	float SinceShot = 10.f;                                     // seconds since a barb, bolt or harpoon left the bow
};
