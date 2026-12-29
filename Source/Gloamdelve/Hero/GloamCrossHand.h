// What the crossroads of the mastery board do in the world (round six, A4). The rows and their needs: Rules/GloamCrossroads.
//
// The kits and the caster tell what happens, with one line each; the hand looks whether the hero has the crossroad and does the rest.
// Without a crossroad every call is one look at a byte. What strikes by itself waits for the next frame, so that nothing begins inside
// a blow, and its blows set off no crossroad again. Nothing is saved.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamLinks.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamCrossHand.generated.h"

class AGloamCreature;
class AGloamMachine;
class AGloamWizard;
class UGloamSpellCaster;

UCLASS()
class UGloamCrossHand : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	static void Released(UGloamSpellCaster* Caster,EGloamSpell Spell);
	static void Steam(AGloamWizard& Wizard,AGloamCreature& Enemy);

	// ---- From UGloamSpellCaster::Strike
	static float StrikeShare(const UGloamSpellCaster* Caster, const AGloamCreature& Victim);          // before a blow: Pointed Prey
	static void Struck(UGloamSpellCaster* Caster, AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit);     // Cut from Nowhere, Pocket Storm

	static void Scorch(UGloamSpellCaster* Caster, AGloamCreature* Victim);                            // a small burning blow, for two of them

	// ---- Wizard
	static void WardStruck(const AGloamWizard& Wizard, AActor* By);                                   // Wet Glass
	static bool LanceBurns(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To, float HalfWidth);   // Burning Glass
	// ---- Bellwarden
	static void GuardStruck(UGloamSpellCaster* Caster);                                               // Ringing Hull
	static void BellRang(const UGloamSpellCaster* Caster, const FVector& At, float Radius);           // Bell Water
	// ---- Harrier
	static float SnareShare(const UGloamSpellCaster* Caster, float Lain);                             // Still Trap
	static void HoundBit(UGloamSpellCaster* Caster, AGloamCreature* Victim);                          // Dragged Home
	// ---- Wickblade
	static float DrainShare(const UGloamSpellCaster* Caster);                                         // Borrowed Breath
	static void OtherSkill(UGloamSpellCaster* Caster, EGloamSpell Spell);                             // Fifth Knife. Only for a skill other than the last
	// ---- Clockwright
	static void Built(const UGloamSpellCaster* Caster, AGloamMachine* Machine);                       // Wound Together
	static float TurretReach(const UGloamSpellCaster* Caster);                                        // Small Orbit

private:
	static bool Has(const UGloamSpellCaster* Caster, EGloamHeroClass Which, int32 Index);
	static UGloamCrossHand* Get(const UObject* WorldContext);
	void Look();                                            // which are lit, now and again
	void Mend(float DeltaTime);                             // Warm Tanks
	void Ring(UGloamSpellCaster& Caster);
	void Knife(UGloamSpellCaster& Caster);
	void Spark(UGloamSpellCaster& Caster, AGloamCreature& Victim);

	uint8 LitNow = 0;
	GloamLinks::FSequence Sequence;
	double SteamRest=0.;
	void Grant(UGloamSpellCaster& Caster,GloamLinks::EGift Gift,EGloamElement Element);
	EGloamHeroClass ClassNow = EGloamHeroClass::Count;
	float LookLeft = 0.f;
	float MendLeft = 1.f;
	float RingRest = 0.f;
	float SparkRest = 0.f;
	float DragRest = 0.f;
	float Rest = 0.f;                                       // Wet Glass, Cut from Nowhere: one hero has only one of them
	bool bRings = false;                                    // these wait for the next frame
	bool bThrows = false;
	TWeakObjectPtr<AGloamCreature> Sparks;
	bool bOwnBlow = false;                                  // a blow of a crossroad itself
	TArray<EGloamSpell, TInlineAllocator<8>> Row;           // different skills since the last knife
};
