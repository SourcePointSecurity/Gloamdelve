// Plays what round six puts into the hero's hands: the rows of the weapon families (Rules/GloamFamilies.h) and the rules that single
// pieces carry (Rules/GloamForge.h). The caster owns one, beside UGloamPowers4, and calls it in one line at each place.
//
// Weapons: the first weapon of a class and those of round four are not touched. For the others Begins chooses the blow. Shots of the
// three shooting classes stay with their kit, so that its perks and paths work on, and only take rhythm, strength and reach from here;
// every other blow is struck by GoesOff.
// Gear: blows that a rule sets going belong to no skill (FGloamCredit with None), so nothing in here can set itself off again.
#pragma once

#include "GloamTypes.h"
#include "GloamBody.h"
#include "Rules/GloamFamilies.h"
#include "Rules/GloamForge.h"
#include "UObject/Object.h"
#include "GloamForgeHand.generated.h"

class AGloamCreature;
class AGloamWizard;
class UGloamSpellCaster;
struct FGloamBarbPlan;
struct FGloamDartPlan;
struct FGloamDeed;

UCLASS()
class UGloamForgeHand : public UObject
{
	GENERATED_BODY()

public:
	static UGloamForgeHand* Of(const UGloamSpellCaster* From);     // null before the first hero
	static bool WantsFamilies();                                // Gloam.Trial.Families

	void Setup(UGloamSpellCaster* InCaster);
	virtual void BeginDestroy() override;
	void HeroChanged();                                         // reads what is worn
	void Reset();                                               // new floor or death
	void Step(float DeltaTime);

	// ---- The basic attack.
	bool Begins(EGloamSpell Spell, float& OutLead, float& OutWhole);         // true: this hand strikes it, the kit stays out of it
	bool GoesOff(EGloamSpell Spell);                            // true: struck here
	void WentOff(EGloamSpell Spell);                            // any skill, just before it does anything; not for echoes
	static bool Pace(const UGloamSpellCaster* From, EGloamSpell Spell, float& Lead, float& Whole, float& Act);     // true: the row says how long
	void Dress(EGloamSpell Spell, FGloamSpellNumbers& Numbers) const;
	float BlowShare(EGloamSpell Spell) const;                   // on the damage of the basic attack
	static void DressBolt(const UGloamSpellCaster* From, FGloamBarbPlan& Plan);
	static void DressDart(const UGloamSpellCaster* From, FGloamDartPlan& Plan);

	// ---- Moments of a fight, told by the caster.
	float StrikeShare(const AGloamCreature& Victim, EGloamSpell Which, const FGloamHit& Hit);     // None: a blow of no skill
	void Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit);
	void FoeFell(AGloamCreature* Who, EGloamSpell Which);
	void HurtBy(bool bLoud);
	void Dodged(const FVector& From);

	// ---- For the wizard, the foes and the loot.
	static float HurtShare(const UGloamSpellCaster* From, const FGloamHit* Hit = nullptr);     // with the hit: also what guards the front
	static float MoveShare(const UGloamSpellCaster* From);
	static float TonicShare(const UGloamSpellCaster* From);     // ask before the tonic is told of
	static float Heard(const AGloamWizard* Hero);               // on the distance from which foes wake

	FString Describe() const;                                   // for the console

private:
	friend struct FGloamForgeCommands;

	AGloamWizard* Hero() const;
	bool IsBasic(EGloamSpell Spell) const { return Spell != EGloamSpell::None && Spell == Basic; }
	bool RowFor(EGloamSpell Spell) const { return Row.IsOn() && IsBasic(Spell); }
	bool IsKitShot(EGloamMove Shape) const;                     // the class shoots that itself
	FGloamRowSeen SeenBy(const AGloamCreature& Foe) const;
	FGloamGearFoe GearSeen(const AGloamCreature& Foe) const;
	const FGloamGearNow& Now() const;                           // looked at twice in a frame it is worked out once

	// Blows of a row.
	EGloamAct ActFor(const FGloamMove& Move, int32 Place) const;
	void StrikeRow(const FGloamMove& Move, const FVector& Way, float Reach, bool bLast, bool bEcho);
	void ShootOwn(const FGloamMove& Move, const FVector& Way, float Reach);
	void RowDeeds(AGloamCreature* Victim, const TArray<FGloamRowDeed>& Deeds);

	// The habits of the later weapons: GloamForgeHandRows.cpp.
	void StrikeAll(const TArray<AGloamCreature*>& Foes, const FGloamHit& Hit);           // each with what the habit adds to it
	TArray<AGloamCreature*> FoesInArc(const FVector& Feet, const FVector& Way, float Reach, float Degrees) const;
	TArray<AGloamCreature*> FoesAround(const FVector& At, float Reach, const AGloamCreature* But = nullptr) const;
	void HabitDeed(AGloamCreature* Victim, const FGloamRowDeed& Deed);
	void Collide(TWeakObjectPtr<AGloamCreature> Thrown, float Reach, float Share);
	void Infect(AGloamCreature* From, float Reach);             // what ails it now ails those around it
	void CatchInNet(AGloamCreature* Foe, float Share, float Seconds);
	void NetShare(const AGloamCreature* Struck, const FGloamHit& Hit);
	void RingBack(const FVector& Feet, float Reach, const FGloamHit& Hit, float Share);
	void DressThrow(FGloamBarbPlan& Plan);
	void BounceOn(const FGloamBarbPlan& Before, const FVector& At, int32 Left, float More);
	void StepHabits(float DeltaTime);
	void DropHabits();
	FGloamHit Listed(float Share);                        // a hit of the basic attack without the strength of this blow
	void Ring(const FVector& At, float Reach, const FGloamHit& Hit);
	void HoldLine(AGloamCreature* Foe);                         // the harpoon's line
	void DropLine();
	void JerkLine();                                            // at a dodge

	// Rules of gear.
	void Tell(EGloamWhen What, AGloamCreature* Foe = nullptr);
	void Work(const FGloamGearDeed& Deed, TWeakObjectPtr<AGloamCreature> Foe, const FVector& At);
	void Soon(float Seconds, TFunction<void()> Do);             // as a blow of no skill; dropped by a reset
	void Hears(const UWorld* World, const FGloamDeed& Deed);    // from GloamDeeds
	void Note(EGloamFeat What, int32 Count = 1);
	void NoteFall(const AGloamCreature& Who, EGloamSpell Which);
	void WriteNotes();                                          // progress goes into the hero

	UPROPERTY() TObjectPtr<UGloamSpellCaster> Caster;
	EGloamSpell Basic = EGloamSpell::None;
	EGloamHeroClass Class = EGloamHeroClass::Wizard;
	FGloamRowHand Row;
	FGloamGearHand Gear;
	bool bOwn = false;                                          // the blow that was begun is struck here
	bool bListed = false;                                       // inside Listed

	// Time.
	float Clock = 0.f;
	float DodgedAt = -100.f;
	float SkillAt = -100.f;
	float FloorAt = 0.f;
	float StillFor = 0.f;
	float WalkFor = 0.f;
	float LookLeft = 0.f;
	int32 NearFoes = 0;
	bool bDark = false;
	bool bDry = true;
	bool bFought = false;
	mutable FGloamGearNow Seen;
	mutable uint64 SeenIn = MAX_uint64;                         // GFrameCounter

	// Skill after a ringing hit.
	EGloamSpell Stronger = EGloamSpell::None;
	float StrongerBy = 1.f;

	// The harpoon's line.
	TWeakObjectPtr<AGloamCreature> OnLine;
	float LineUntil = -100.f;
	int32 LineLook = 0;                                         // handle of the chain that is drawn
	float LeapRest = 0.f;                                       // of machines under a Spring Hammer

	// The later weapons.
	struct FLifted
	{
		TWeakObjectPtr<AGloamCreature> Who;
		float Age = 0.f;
		float Whole = 0.6f;
		float Up = 0.f;                                         // cm that its figure stands too high now
	};
	TArray<FLifted> Lifted;
	TArray<TWeakObjectPtr<AGloamCreature>> InNet;
	float NetUntil = -100.f;
	float NetPart = 0.f;
	float NetRest = 0.f;
	float NetAt = -100.f;
	TArray<uint32> Bumped;                                      // by one blow: nobody is hurt twice by the same throw
	float BumpedAt = -100.f;
	FVector WalkedFrom = FVector::ZeroVector;

	// What was done since it was last written.
	int32 Times[GloamCount<EGloamFeat>()] = {};
	bool bAnyNote = false;
	bool bListens = false;
	float WriteLeft = 0.f;
	float LeastHealth = 1.f;                                    // on this floor

	// The blow that lands right now, as it met its victim: the fall it may cause is told by it.
	struct FBlow
	{
		uint32 Key = 0;
		FGloamGearFoe Foe;
		EGloamElement Element = EGloamElement::Force;
		bool bCrit = false;
	};
	FBlow Blow;
	float FloorIn = -1.f;                                       // above zero: seconds until "each new floor" happens

	FDelegateHandle DeedHandle;
};
