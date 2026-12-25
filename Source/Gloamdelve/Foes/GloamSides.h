// One question for sides: are these two enemies? (Groundwork P5.)
//   EGloamTeam stays as it is, saved nowhere and frozen: Hero or Foe says on whose behalf a blow is dealt. Who is whose enemy is
//   asked here and nowhere else, so that animals can hunt one another and, later, powers can be at war with each other or at
//   peace with the hero (round six, 6-D1) and a third side can walk in (the bees of 12-B7), without another walk through all files.
// Docs: Join/r5-wild.md lists every place that asks, with its new line.
#pragma once

#include "GloamTypes.h"

class AActor;
class AGloamCreature;
class UWorld;

enum class EGloamSide : uint8
{
	Hero,                                   // he and whoever walks with him
	Below,                                  // every foe without a side of its own; bosses belong here for good
	Wild,                                   // animals that live for themselves, see Foes/GloamWild.h
	BrassOffice, LowChoir, FreeHands,       // the three powers: nobody is counted to them before UsePowers(true)
	Swarm,                                  // a guest with own quarrels
	Count
};

enum class EGloamRegard : uint8 { Friend, Neutral, Enemy };     // Neutral: they let each other be, but a stray blow is a blow

// How much harm a creature has taken, and from whom. A member of AGloamCreature; new with every body, so it is never saved.
struct FGloamHarm
{
	float Hero = 0.f;                       // the hero, his friends, and what nobody dealt: fire, traps, falling lamps
	float Foes = 0.f;
};

namespace GloamSides
{
	inline constexpr float Softer = 0.5f;   // foes strike one another at half strength

	EGloamSide SideOf(const AGloamCreature& Who);
	EGloamSide PowerOf(EGloamFoeKind Kind);                                     // the kinds of the three powers, as 6-D1 lists them; Below for all others
	EGloamRegard Between(const AGloamCreature& One, const AGloamCreature& Other);
	bool AreEnemies(const AGloamCreature& One, const AGloamCreature& Other);

	// The hero's view, for aim, lock-on, skills and counts. For whatever is no creature all of these say no.
	bool IsHeroSide(const AActor* Who);
	bool IsFoe(const AActor* Who);                                              // on the other side of the hero, and not at peace with him

	// Does this blow count for this body? Struck names whom the blow is meant for, as HitCircle and HitLine always had it:
	//   Foe: all foes, unless the hero deals it and they are his friends now.
	//   Hero: him and his; and, when a foe deals it, also those other foes that are its enemies. An animal that is busy with its
	//   own life does the hero no harm: he has not been warned of it.
	bool IsStruck(const AGloamCreature& Victim, EGloamTeam Struck, const AActor* Causer);
	inline EGloamTeam Against(EGloamTeam Mine) { return Mine == EGloamTeam::Hero ? EGloamTeam::Foe : EGloamTeam::Hero; }

	float Softened(const AGloamCreature& Victim, const AActor* Causer);         // Softer between two foes that are enemies, else 1
	void Harmed(AGloamCreature& Victim, FGloamHarm& Harm, float Taken, AActor* Causer);     // TakeHit, once the health is taken
	bool IsWholePrize(const FGloamHarm& Harm);                                  // a third of the harm was the hero's, or no foe did any
	inline constexpr float HalfPrize = 0.5f;                                    // of the experience; and nothing to pick up

	// Powers. All off until round six: then every foe is Below and Below is of one mind.
	void UsePowers(bool bOn);
	void SetRegard(EGloamSide One, EGloamSide Other, EGloamRegard How);         // both ways. Never for Wild and never within one side
	EGloamRegard GetRegard(EGloamSide One, EGloamSide Other);
	void Reset();                                                               // as it is before anybody has changed anything

	const TCHAR* Name(EGloamSide Side);
}
