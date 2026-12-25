// Plays the arsenal of round four: the powers from ThawingDart on, the five class sets that came with them, the affix lines
// that ask for a way to fight, the knacks of bases, the weights of armour and the shape of the basic attack.
// The caster owns one and calls it in one line at each place. The rows, texts and pure rules are in Rules/GloamArsenal.*.
//
// Blows of a power belong to no skill (FGloamCredit with None), so nothing in here can set itself off again.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamArsenal.h"
#include "UObject/Object.h"
#include "GloamPowers4.generated.h"

class AGloamCreature;
class AGloamWizard;
class UGloamSpellCaster;
struct FGloamBarbPlan;
struct FGloamDartPlan;

UCLASS()
class UGloamPowers4 : public UObject
{
	GENERATED_BODY()

public:
	static UGloamPowers4* Of(const UGloamSpellCaster* From);    // null before the first hero

	void Setup(UGloamSpellCaster* InCaster);
	void HeroChanged();                                         // after every change of the hero: reads what is worn
	void Reset();                                               // new floor or death
	void Step(float DeltaTime);

	// ---- Moments of a fight, told by the caster.
	void SkillWentOff(EGloamSpell Spell);                       // a real cast, just before it does anything; not for echoes
	void Dodged(const FVector& From);
	float StrikeShare(AGloamCreature& Victim, EGloamSpell Which, const FGloamHit& Hit);     // of the damage. None: a blow of no skill
	void Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit);
	void FoeFell(AGloamCreature* Who, EGloamSpell Which);
	void HurtBy(AActor* Causer, bool bLoud);
	static float HurtShare(const UGloamSpellCaster* From);      // of the harm to the hero
	static float MoveShare(const UGloamSpellCaster* From);      // of the speed

	// ---- The basic attack, as the worn weapon has it. All of these give back what they were given for an older weapon.
	static void Pace(const UGloamSpellCaster* From, EGloamSpell Spell, float& Lead, float& Whole, float& Act);
	static int32 Combo(const UGloamSpellCaster* From, int32 Plain);
	static float LastBlow(const UGloamSpellCaster* From);       // on the strength of the last blow of a row
	static float Arc(const UGloamSpellCaster* From, float Degrees);
	static float Push(const UGloamSpellCaster* From, float Plain);
	static float Spread(const UGloamSpellCaster* From, float Plain);
	static void DressBolt(const UGloamSpellCaster* From, FGloamBarbPlan& Plan);
	static void DressDart(const UGloamSpellCaster* From, FGloamDartPlan& Plan);

	FString Describe() const;                                   // for the console

private:
	static const GloamArsenal::FWeapon& WeaponIn(const UGloamSpellCaster* From);
	AGloamWizard* Hero() const;
	bool HasKnack(GloamArsenal::EKnack Knack, EGloamSpell Which) const;     // on the weapon for the basic attack, or on any other piece
	bool HasPower(EGloamPower Power) const;
	float Part(EGloamPower Power) const;                        // strength of a power, 1 for a common one
	bool HasSet(EGloamSetPower Power) const;
	bool IsBasic(EGloamSpell Which) const;
	int32 MachinesNow() const;

	void Soon(float Seconds, TFunction<void()> Do);             // as a blow of no skill; dropped by a reset
	void Round(const FVector& At, float Radius, float Multiple, EGloamElement Element, AGloamCreature* Skip = nullptr, bool bStagger = false);
	void RoundSoon(float Seconds, const FVector& At, float Radius, float Multiple, EGloamElement Element);
	void One(AGloamCreature* Victim, float Multiple, EGloamElement Element, bool bLoud = true, float PushSpeed = 0.f, bool bStagger = false);
	void Shave(EGloamSpell Spell, float Seconds);               // takes time off a cooldown that runs
	AGloamCreature* NearestOther(const FVector& At, float Reach, const AGloamCreature* Not) const;
	float AffixShare(const AGloamCreature& Victim, EGloamSpell Which, float Gap) const;
	void KnacksStruck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit);
	void PowersStruck(AGloamCreature* Victim, EGloamSpell Which);

	UPROPERTY() TObjectPtr<UGloamSpellCaster> Caster;
	const GloamArsenal::FWeapon* Weapon = nullptr;              // a row of a table that lives as long as the program
	uint32 Knacks = 0;
	EGloamSpell Basic = EGloamSpell::None;
	bool bLight = false;

	// Time.
	float Clock = 0.f;
	float DodgedAt = -100.f;
	float SkillAt = -100.f;
	float StillFor = 0.f;
	float Stride = 0.f;                                         // seconds of walking, for the Marsh Walkers
	float LookLeft = 0.f;
	float SwellRest = 0.f;
	float NetRest = 0.f;
	float SnareRest = 0.f;
	float SplashRest = 0.f;

	// Who stands where, refreshed four times a second.
	TArray<AGloamCreature*> Around;                             // only used inside Step
	int32 NearFoes = 0;                                         // within 4 metres
	int32 WideFoes = 0;                                         // within 6

	// Hits in a row on one foe.
	TWeakObjectPtr<AGloamCreature> RowFoe;
	int32 RowHits = 0;

	// Waiting to be used.
	bool bSurprise = false;
	bool bAfterSkill = false;
	int32 BasicHits = 0;                                        // for Weave
	float WeaveUntil = -100.f;
	float GateUntil = -100.f;
	float WarmUntil = -100.f;
	float SplashUntil = -100.f;
	int32 Splashes = 0;

	// Counts.
	int32 Basics = 0;
	int32 Skills = 0;
	int32 Tolls = 0;
	int32 SurfHits = 0;
	int32 GullHits = 0;
	int32 TideHits = 0;
	int32 BellHits = 0;
	int32 Shatters = 0;
	int32 HoursLeft = 0;
	float OrbitLeft = 1.f;
	EGloamSpell LastSkill = EGloamSpell::None;
	int32 Reckoning = 0;

	// Marks on foes.
	TWeakObjectPtr<AGloamCreature> ChalkFoe;
	float ChalkUntil = -100.f;
	TWeakObjectPtr<AGloamCreature> ForemanFoe;
	float ForemanUntil = -100.f;
	TMap<TWeakObjectPtr<AGloamCreature>, float> RainMarks;      // until when
	TArray<TWeakObjectPtr<AGloamCreature>> Cranked;             // by the Magnet Crank that runs now
	bool bWasChilled = false;                                   // the victim of the blow that lands right now
	bool bWasScorched = false;
};
