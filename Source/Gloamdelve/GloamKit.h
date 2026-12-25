// The skills of one class. The Wizard's spells stay in UGloamSpellCaster; every other class is a kit that the caster runs.
// The caster does buttons, queueing, cooldowns and cost; a kit does what happens. OWNER of this header: package 2.
//
// Who does what with the gauge:
// - The caster takes the cost of a skill (Mana in its numbers) once Cast returned true.
// - A skill that is held down (Riptide) costs nothing at Cast. While its button stays down the caster takes Mana per second,
//   and calls Interrupted(Spell) once the button is let go, the gauge is empty or the hero dodges. Its cooldown starts then.
// - Pressure that comes from being hurt, its slow drain out of a fight, and the drain of Flow after three seconds without a hit
//   are done by the wizard.
// - The caster ends the recovery of a skill as soon as the hero walks or asks for another one, so a kit must not hold the hero
//   after the blow unless it rushes, spins or slams. Until the blow the caster slows the walk to WalkWhileCasting.
// - Lenses: Numbers and HitOf have them inside. Echo calls Cast a second time (UGloamSpellCaster::IsEcho is true in there).
//   Leech, Gather, Shatter and Struck follow from Strike; a thing that strikes in its own Tick puts FGloamCredit at the top of it.
// - What a skill gives back (Maul Swing, Barb Shot, Deep Toll) is handed out by the kit with UGloamSpellCaster::GainMana.
#pragma once

#include "GloamTypes.h"
#include "UObject/Object.h"
#include "GloamKit.generated.h"

class AGloamCreature;
class AGloamWizard;
class UGloamSpellCaster;

UCLASS(Abstract)
class UGloamKit : public UObject
{
	GENERATED_BODY()

public:
	static UGloamKit* Make(EGloamHeroClass Class, UGloamSpellCaster* Caster);      // null for the Wizard. Defined in GloamKits.cpp (package 3)
	virtual void Setup(UGloamSpellCaster* InCaster) { Caster = InCaster; }

	// Of the second calling (Hero/GloamSecondHand.h): lends its skills, but not what its class does by itself to gauge, damage or helpers.
	bool IsSecond() const { return bSecond; }
	void MarkSecond() { bSecond = true; }

	// Seconds from the press to Cast, and the whole length, both before cast speed. Also starts the body's act.
	virtual void Begin(EGloamSpell Spell, float& OutLead, float& OutWhole) {}
	virtual bool Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank) { return false; }  // false: refused, nothing is paid
	virtual void Interrupted(EGloamSpell Spell) {}             // a cast that never went off, or the end of a held skill

	virtual void Step(float DeltaTime, uint32 Held) {}         // every frame; Held has the bits of FGloamIntent
	virtual void Reset() {}                                    // new floor or death: remove everything made
	virtual void SheetChanged() {}
	virtual float MoveFactor() const { return 1.f; }
	virtual bool BlocksMove() const { return false; }

	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) { return Hit.Amount; }                 // guard, damage cuts
	virtual void Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) {}               // every hit by the hero
	virtual void FoeFell(AGloamCreature* Who) {}
	virtual void Dodged(const FVector& From) {}
	virtual bool TurnsShots() const { return false; }          // Brass Guard at rank 5
	virtual float DamageFactor(EGloamSpell Spell) const { return 1.f; }    // already inside HitOf and PowerDamage; None for powers

	// ---- Version three.
	virtual float WalkWhileCasting(EGloamSpell Spell) const { return 0.7f; }   // share of full speed until the strike; 0 for skills that stand or rush
	virtual float BuildFactor() const { return 1.f; }                          // multiplies all damage: Flow, Common Centre
	virtual int32 CountMachines() const { return 0; }                          // for the interface
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which) {}          // like Landed, with the skill that did it
	virtual bool IsFree(EGloamSpell Spell) const { return false; }             // the next cast of it costs nothing (Never the Same)
	virtual float HarmFactor(const AGloamCreature* Victim, EGloamSpell Which) const { return 1.f; }      // for one victim, before armour: marks of a path

protected:
	AGloamWizard* Hero() const;                                // defined in GloamSpellCaster.cpp
	UPROPERTY() TObjectPtr<UGloamSpellCaster> Caster;

private:
	bool bSecond = false;
};
