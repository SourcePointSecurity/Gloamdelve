// The five heroes of the Vigil. Every primary or borrowed hand owns its own combat state.
// Numerical tuning and both routes live in Rules/GloamVigilSpells.inl and GloamVigilPaths.inl.
#pragma once

#include "GloamKit.h"
#include "Hero/GloamPathSkills.h"
#include "GloamVigilKit.generated.h"

// Immutable snapshot for delayed effects. No actor pointers are kept here. The caster owns
// their lifetimes and supplies hit credit for projectiles, lens echoes and future pulses.
struct FGloamVigilCast
{
	EGloamSpell Spell = EGloamSpell::None;
	FGloamSpellNumbers N;
	int32 Rank = 1;
	int32 Route = 0;
	FGloamHit Hit;
	FVector From = FVector::ZeroVector;
	FVector Way = FVector::ForwardVector;
	float Gift = 1.f;
	bool bEcho = false;
	bool bElementLens = false;

	bool First() const { return Route == 1; }
	bool Second() const { return Route == 2; }
	FGloamHit Blow(float Share = 1.f, float Push = 0.f, bool bStagger = false) const
	{
		FGloamHit Out = Hit;
		Out.Amount *= Share;
		Out.PushSpeed += Push;
		Out.bStagger |= bStagger;
		return Out;
	}
};

UCLASS()
class UGloamVigilKit : public UGloamKit
{
	GENERATED_BODY()

public:
	void SetCalling(EGloamHeroClass InCalling) { Calling = InCalling; }
	bool NextIsThird(bool bEcho) const { return (Combo + (bEcho ? 0 : 1)) % 3 == 0; }
	virtual void Begin(EGloamSpell Spell, float& OutLead, float& OutWhole) override;
	virtual bool Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank) override;
	bool CastPath(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank, int32 Path);
	virtual void Reset() override;
	virtual void Step(float DeltaTime, uint32 Held) override;
	virtual float MoveFactor() const override;
	virtual float WalkWhileCasting(EGloamSpell Spell) const override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual bool TurnsShots() const override;
	virtual float HarmFactor(const AGloamCreature* Victim, EGloamSpell Which) const override;
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which) override;
	virtual void Dodged(const FVector& From) override;
	virtual void FoeFell(AGloamCreature* Who) override;
	FString Meter() const;
	static bool HasGesture(EGloamSpell Spell);

private:
	using FSkill = FGloamVigilCast;
	using FTargets = TArray<AGloamCreature*>;
	bool Tidecaller(const FSkill& Skill);
	bool Ashsmith(const FSkill& Skill);
	bool Thornkeeper(const FSkill& Skill);
	bool Stormrunner(const FSkill& Skill);
	bool Gravebinder(const FSkill& Skill);

	// Lives on this particular hand. Switching a calling clears its wards, fields and combo.
	bool ReachCast(FSkill Skill);
	bool ReachStrike(const FSkill& Skill);
	bool ReachManeuver(const FSkill& Skill);
	void ReachZone(const FSkill& Skill);
	void ReachSeries(const FSkill& Skill);
	void ReachGuard(const FSkill& Skill);
	bool AuroraAttack(const FSkill& Skill);
	void AuroraGreat(const FSkill& Skill);
	void AuroraSignature(const FSkill& Spark, const FVector& Quarry, bool Master);
	FVector VisiblePoint(const FVector& From, const FVector& Destination) const;
	void MarkImpact(const FSkill& Skill, const FVector& Spot, float Radius, float Seconds) const;
	FTargets AuroraLine(const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit) const;
	float ReachBlock(FGloamHit& Hit);
	void ReachSpecial(const FSkill& Skill);
	void ReachArc(const FSkill& Skill, int32 Links, float Gap, bool bSnapBack);
	void ReachDelay(float After, TFunction<void()> Do);
	FTargets ReachRing(const FVector& Centre, float Radius, FGloamHit Hit, bool Heavy=false);
	FTargets ReachSweep(const FSkill& Skill, float Degrees, float Reach, const FGloamHit& Hit);
	FVector ReachFocus(const FVector& Centre, float Radius, FVector Fallback) const;
	void ReachSpark(const FSkill& Skill, const FVector& At, float Radius, float Share);
	void ReachTicks(float Seconds, int32 Times, TFunction<void(int32,int32)> Tick);
	void ReachEffect(const FSkill& Skill, const FVector& Centre, float Radius, float Seconds, TFunction<FVector(float)> Travel,
		TFunction<void(const FVector&,int32,int32)> Action, int32 Times);
	float Steady = 0.f;
	float Hardened = 0.f;
	float HiddenEdge = 0.f;
	float StillStorm = 0.f;
	float StormRadius = 0.f;
	FVector StormCentre = FVector::ZeroVector;


	// Common combat primitives. All direct hits follow the caster so crits, armor, hit
	// stop, status reactions, equipment and powers apply to every form of a skill.
	bool Active() const;
	bool Has(EGloamKeystone Stone) const;
	FVector Feet() const;
	FVector AimSpot(const FSkill& Skill, float Lead = 0.f) const;
	void Soon(float After, TFunction<void()> Do);
	FTargets Nearby(const FVector& At, float Radius) const;
	void DrawIn(const FVector& At, float Radius, float Speed) const;
	void Pulse(const FVector& At, float Radius, const FGloamHit& Hit, bool bHeavy = false) const;
	void Ray(const FVector& From, const FVector& To, const FGloamHit& Hit, float Width = 8.f) const;
	FTargets Across(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit) const;
	void Bolts(const FSkill& Skill, int32 Count, float Spread, float Speed, int32 Pierce, bool bReturns, int32 SideArrows = 0);
	void Field(const FSkill& Skill, const FVector& At, float Interval, bool bFollows = false);
	using FRoots = TSet<TWeakObjectPtr<AGloamCreature>>;
	void FieldBeat(const FSkill& Skill, const FVector& At, int32 Beat, int32 Beats, FRoots* Inside);
	void Guard(const FSkill& Skill);
	void EndGuard();
	void Thorns();
	void Haste(float Bonus, float Seconds);
	void Bind(int32 Count);
	void Seed(AGloamCreature* Victim);
	void ArcChain(const FSkill& Skill, AGloamCreature* First);
	void Volley(const FSkill& Skill, int32 Count, float Interval);

	EGloamHeroClass Calling = EGloamHeroClass::Count;
	uint32 Generation = 0;
	int32 Combo = 0;
	int32 Blows = 0;
	int32 Waves = 0;
	int32 Souls = 0;
	float ComboLeft = 0.f;
	float Moving = 0.f;
	float SoulYaw = 0.f;
	float MarksLeft = 0.f;
	float SpeedLeft = 0.f;
	float SpeedBoost = 0.f;
	float SafeLeft = 0.f;
	float GuardLeft = 0.f;
	float CounterLeft = 0.f;
	bool bGuardHit = false;
	FSkill GuardCast;
	TMap<TWeakObjectPtr<AGloamCreature>, float> Seeds;
	TArray<int32> Pools;
};

// The route is carried with the shot and each of its later parts. Changing a path at
// the bench does not change the effect of an already flying arrow.
UCLASS()
class UGloamVigilPath : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	static UClass* ClassFor(FName Id);
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};
