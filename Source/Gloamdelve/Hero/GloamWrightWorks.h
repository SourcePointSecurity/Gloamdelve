// What the paths of the Clockwright tell the kit and the machines: who works faster, who rests, which foe is meant.
// The kit owns one and asks it at a few places. While no path is open every answer is "as before".
// Filled only by Hero/GloamPathSkillsWright.cpp, which also holds the functions.
#pragma once

#include "GloamTypes.h"

class AActor;
class AGloamCreature;
class AGloamEngine;
class UGloamSpellCaster;

struct FGloamWrightWorks
{
	static constexpr float MostRate = 3.f;                      // no machine ever works faster than this, whatever comes together

	void Wind(const AActor* Thing, float Share, float Seconds);  // the strongest winding counts, they do not multiply
	void Unwind(const AActor* Thing);
	float PaceOf(const AActor* Thing) const;                    // times its own rate; 0 while it rests
	bool Rests(const AActor* Thing) const { return Resting.Num() > 0 && PaceOf(Thing) <= 0.f; }

	AGloamCreature* MarkedFrom(const UGloamSpellCaster* Caster, const FVector& From, float Range) const;     // the foe machines shall take first
	float HarmTo(const AGloamCreature* Victim, EGloamSpell Which) const;                                     // of a blow that a machine deals
	FVector Bend(const UGloamSpellCaster* Caster, const FVector& Way, float Range) const;                    // rivets turn to the Heart of Iron

	struct FWinding
	{
		TWeakObjectPtr<const AActor> Thing;
		float Share = 1.f;
		double Until = 0.0;
	};
	TArray<FWinding> Windings;
	TArray<TWeakObjectPtr<const AActor>> Resting;               // Wind the Maker

	TWeakObjectPtr<AGloamCreature> Signal;                      // Signal Rivet
	float SignalHarm = 0.f;
	TWeakObjectPtr<AGloamCreature> Iron;                        // Heart of Iron
	float IronHarm = 0.f;

	FVector SkyAt = FVector::ZeroVector;                        // Fixed Sky
	float SkyRadius = 0.f;
	float SkyShare = 1.f;

	float MakerHarm = 0.f;                                      // Wind the Maker: for the hero's own hands
	float MakerWalk = 1.f;
	float MakerCast = 1.f;
	int32 Guests = 0;                                           // One Great Turn: machines that do not count
	float BeltCut = 0.f;                                        // Live Belt

	TArray<TWeakObjectPtr<AGloamEngine>> Guards;                // Standing Guard
	bool bHearsVolt = false;                                    // Storm Jar: a post stands that lightning can fill
	TArray<FVector> Volts;
};
