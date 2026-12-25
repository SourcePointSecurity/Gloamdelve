// What single pieces of gear do besides their lines (round six): the oddity of a forged thing, the ending of one that remembers, the
// price of a curse and what is left when it is turned, and the own rule of a piece with a story. All of them are written in the same
// few words, WHEN something happens, IF something is so, DO something, so that a row of a table is the whole piece, its text is made
// from its own numbers and cannot say anything else, and every row is played by the one hand below.
//
// Only rules, no world: Hero/GloamForgeHand tells the hand what happens and does what it asks for. Core/Forge plays fights with it.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

enum class EGloamWhen : uint8
{
	Always,                                         // a share that holds as long as IF is so
	Basic, Skill,                                   // the basic attack or a skill struck somebody
	Used,                                           // a skill went off
	Crit, Fall, EliteFall,                          // EliteFall: elites and bosses
	Dodge, LateDodge, Hurt, Tonic, Floor,
	FightBegins, FightEnds,
	Beat,                                           // the clock: every Rest seconds in a fight
	Count
};

enum class EGloamIf : uint8
{
	None,
	Far, Near,                                      // the foe, beyond or within Ask cm
	Fresh, Failing,                                 // its health above or below Ask
	Large, Small,                                   // elites and bosses, or neither
	Ailing, Behind, Lone,                           // Lone: nobody else within 4 metres of the hero
	Crowded,                                        // at least Ask foes within 4 metres
	Still, Walking,                                 // for Ask seconds
	Hale, Hurting,                                  // health of the hero above or below Ask
	GaugeFull, GaugeLow,
	Dark,
	Dodged, Skilled,                                // within Ask seconds
	Dry,                                            // no tonic since this floor began
	FirstMinute,                                    // Ask seconds since this floor was entered
	Count
};

enum class EGloamDo : uint8
{
	Harm,                                           // the hero does A more. With Seconds: from now on for so long
	Guard,                                          // the hero takes A less
	Pace,                                           // walks A faster
	Haste,                                          // the basic attack comes A sooner
	Size,                                           // skills reach A farther
	Round, RoundAt, Bolt,                           // a blow of A hits around the hero, around the foe (Reach cm), at the nearest other foe
	Again,                                          // the same foe is struck once more for A of that blow
	Mend, Ward,                                     // A of full health
	Gauge,                                          // A of the full gauge
	Sooner,                                         // running cooldowns lose A seconds
	Push, Stagger, Hold, Weaken,                    // Hold: rooted for A seconds. Weaken: does A less harm for Seconds
	Tonic,                                          // so many tonics more; below zero they are lost
	Tonics,                                         // a tonic mends A more
	Filings, Luck,                                  // A more filings on the floor; A more luck
	Self,                                           // costs the hero A of full health, never the last of it
	Loud,                                           // foes wake from A farther away; below zero they notice later
	Life,                                           // full health is A more
	Count
};

struct FGloamGearRule
{
	EGloamWhen When = EGloamWhen::Always;
	EGloamDo Do = EGloamDo::Harm;
	float A = 0.f;
	EGloamIf If = EGloamIf::None;
	float Ask = 0.f;
	int32 Nth = 1;                                  // every so many times
	float Rest = 0.f;                               // seconds before it can happen again
	float Seconds = 0.f;
	float Reach = 0.f;
	EGloamElement Element = EGloamElement::Force;

	// Written one behind the other in the tables.
	FGloamGearRule() = default;
	FGloamGearRule(EGloamWhen InWhen, EGloamDo InDo, float InA) : When(InWhen), Do(InDo), A(InA) {}
	FGloamGearRule& Where(EGloamIf What, float Much = 0.f) { If = What; Ask = Much; return *this; }
	FGloamGearRule& Every(int32 Times) { Nth = Times; return *this; }
	FGloamGearRule& Again(float After) { Rest = After; return *this; }
	FGloamGearRule& For(float Long) { Seconds = Long; return *this; }
	FGloamGearRule& Wide(float Cm) { Reach = Cm; return *this; }
	FGloamGearRule& As(EGloamElement What) { Element = What; return *this; }
};

// How things stand for the hero.
struct FGloamGearNow
{
	float Clock = 0.f;
	float Health = 1.f;
	float Gauge = 0.f;
	float StillFor = 0.f;
	float WalkFor = 0.f;
	int32 Near = 0;                                 // foes within 4 metres
	float SinceDodge = 100.f;
	float SinceSkill = 100.f;
	float OnFloor = 0.f;                            // seconds
	bool bDark = false;
	bool bDry = true;
	bool bFight = false;
};

struct FGloamGearFoe
{
	float Gap = 0.f;                                // from body to body, cm
	float Health = 1.f;
	bool bLarge = false;                            // elite or boss
	bool bAiling = false;
	bool bBehind = false;
};

// Something that has to be done in the world.
struct FGloamGearDeed
{
	const FGloamGearRule* Rule = nullptr;
	FName Source;                                   // whose rule it is, for signs and logs
};

namespace GloamGear
{
	// Shares of always-on kinds, all pieces together. Curses are paid for, so they may go above it (ROUND_6.md).
	inline constexpr float HarmMost = 0.30f;
	inline constexpr float GuardMost = 0.25f;
	inline constexpr float PaceMost = 0.15f;
	inline constexpr float HasteMost = 0.15f;
	inline constexpr float PriceMost = 0.40f;       // the other way: no price is ever more than this

	bool IsShare(EGloamDo What);                    // a share that lasts, not something that happens once
	bool AsksFoe(EGloamIf What);
	bool Holds(const FGloamGearRule& Rule, const FGloamGearNow& Now, const FGloamGearFoe* Foe);
	FText Words(const FGloamGearRule& Rule);        // one short sentence, made from its numbers
	FText Words(const TArray<FGloamGearRule>& Rules);
	bool IsSound(const FGloamGearRule& Rule);       // for the tests of the tables: something happens, with sane numbers
}

class FGloamGearHand
{
public:
	// Everything that is worn. Rows live as long as the program. What was running of things still worn goes on.
	void Clear();
	void Add(FName Source, const TArray<FGloamGearRule>& Rules);
	void Settle();                                  // after the last Add
	void Reset();                                   // new floor: what runs and rests is forgotten
	bool IsEmpty() const { return Worn.Num() == 0; }

	// ---- Shares that hold now. Which: Basic, Skill or Always for anything else.
	float Harm(const FGloamGearNow& Now, const FGloamGearFoe& Foe, EGloamWhen Which) const;    // factors, 1 for nothing
	float Taken(const FGloamGearNow& Now) const;
	float Pace(const FGloamGearNow& Now) const;
	float Haste(const FGloamGearNow& Now) const;
	float Size(const FGloamGearNow& Now) const;
	float Heard(const FGloamGearNow& Now) const;
	float Sum(EGloamDo What, const FGloamGearNow& Now) const;                 // Tonics, Filings, Luck, Life: the plain sum

	// ---- What happens. Out holds what the world has to do; shares for some seconds are kept here.
	void Tell(EGloamWhen What, const FGloamGearNow& Now, const FGloamGearFoe* Foe, TArray<FGloamGearDeed>& Out);
	void Step(const FGloamGearNow& Now, TArray<FGloamGearDeed>& Out);         // the clock of Beat

private:
	struct FOne
	{
		const FGloamGearRule* Rule = nullptr;
		FName Source;
		int32 Times = 0;
		float ReadyAt = -100.f;
		float Until = -100.f;
	};
	float Shares(EGloamDo What, const FGloamGearNow& Now, const FGloamGearFoe* Foe, EGloamWhen Which) const;

	TArray<FOne> Worn;
	TArray<FOne> Before;                            // between Clear and Settle
};
