// Skill paths: from rank 6 a skill can take one of two ways, and each makes another thing of it. Docs/DESIGN_V4.md, part 1.
// Here are only the table, the rules and the arithmetic; what happens in the world is in Hero/GloamPathSkills.*.
// What a hero has chosen is saved in FGloamHeroSave::Paths. Ask UGloamHero::PathOf, which knows about sleeping paths.
//
// To give a skill its paths: two rows in GloamPaths.cpp, and for each one a class of UGloamPathSkill that
// UGloamPathBook::ClassFor finds by the id. The caster needs nothing new.
//
// With Gloam.Trial.Paths at 0 every skill is the old one, for comparing.
#pragma once

#include "GloamTypes.h"

// How a path is used, for the arithmetic only.
enum class EGloamPathWay : uint8
{
	Old,                    // press, and it goes off
	Held,                   // goes on for as long as the button is down
	Standing,               // the first press sets it, the second one sets it off
};

// Shares of the old skill with its lenses in it, so that ranks, lenses and gear work on a path as they do on the skill.
struct FGloamPathNumbers
{
	float Damage = 1.f;
	float Mana = 1.f;       // of one cast. Held: for each turn, see GloamPaths::Turn
	float Cooldown = 1.f;   // Held: from letting go. Standing: from the burst
	float Range = 1.f;
	float Radius = 1.f;
	// Held
	int32 Beats = 0;        // blows in one turn
	float Walk = 1.f;       // share of full speed while it is held
	float Near = 0.f;       // degrees per second at which its near end follows the aim
	float Far = 0.f;        // and its far end
	// Standing
	float First = 0.f;      // share of the damage when it sticks
	float Low = 0.f;        // of the burst right after that
	float High = 0.f;       // and of the burst once it has stood long enough; it grows no further
	float Full = 0.f;       // how long that is, in cooldowns of the old skill
	float Reach = 0.f;      // radius of the burst, times the half width of the old skill
	float Seconds = 0.f;    // then it goes off by itself
};

struct FGloamPathInfo
{
	EGloamSpell Spell = EGloamSpell::None;
	int32 Path = 0;         // 1 or 2; 0 is the old skill
	FName Id;               // never rename: icons, tours and the field book ask by it
	FText Name;
	FText Blurb;
	EGloamPathWay Way = EGloamPathWay::Old;
	FGloamPathNumbers Numbers;
};

// What the caster's clock does with a skill, for the arithmetic.
struct FGloamPathPace
{
	float Lead = 0.14f;     // press to blow, before cast speed
	float Rest = 0.13f;     // blow to the next press
	float CastRate = 1.f;
	float CooldownScale = 1.f;
};

struct FGloamPathTally
{
	float Damage = 0.f;     // multiples of weapon damage
	float Mana = 0.f;       // spent, before what comes back
	int32 Blows = 0;
};

namespace GloamPaths
{
	inline constexpr int32 FirstRank = 6;                      // of the LEARNED rank: gear neither opens a path nor takes one away

	// The rules of the choice, on the save. UGloamHero::PathOf and ChoosePath go through them.
	bool IsThere(EGloamSpell Spell, int32 Path);               // the skill has such a path; 0, the old skill, is always there
	int32 Chosen(const FGloamHeroSave& Hero, EGloamSpell Spell);     // what was picked, awake or asleep; 0 for none
	int32 At(const FGloamHeroSave& Hero, EGloamSpell Spell);         // what works now: 0 while the learned rank is below FirstRank
	bool IsOpen(const FGloamHeroSave& Hero, EGloamSpell Spell);      // the skill has paths and its learned rank is high enough
	bool IsWaiting(const FGloamHeroSave& Hero, EGloamSpell Spell);   // open, and none taken yet: the plate shows a small fork
	// For the page: empty when the hero may take it now. The first choice can be made anywhere, a change only at the Mooring.
	FText WhyNot(const FGloamHeroSave& Hero, EGloamSpell Spell, int32 Path, bool bAtMooring);
	bool Choose(FGloamHeroSave& Hero, EGloamSpell Spell, int32 Path);  // no questions about the place: the console and tests use it too. 0 takes it back
	// Drops what is no path. A path of a skill that sleeps, or that belongs to a class the hero borrowed from once, is kept.
	void Repair(FGloamHeroSave& Hero);



	bool IsOn();                                               // Gloam.Trial.Paths
	void SwitchOn();                                           // for the console command that chooses
	const TArray<FGloamPathInfo>& All();
	const TArray<EGloamSpell>& Skills();                       // those that have paths
	const FGloamPathInfo& Row(EGloamSpell Spell, int32 Path);  // an empty row, which changes nothing, for the old skill

	FGloamSpellNumbers Shape(const FGloamPathInfo& Path, FGloamSpellNumbers Old);

	// Seconds from one blow of the old skill to the next with its button held down. Everything a held path does is spread
	// over this time, so a shorter cooldown makes it hotter and hungrier, just as it makes the old skill quicker.
	float Turn(float OldCooldown, float Lead, float Rest);
	// Share of the damage in the burst of a standing path. Stood: 0 just set, 1 long enough.
	float BurstShare(const FGloamPathNumbers& Numbers, float Stood);

	// The skill alone against one foe that never gets away, from the first press. No crits, statuses, armour or powers.
	// Old: the numbers of the old skill, lenses included. Standing paths burst when they are at their strongest.
	FGloamPathTally Against(const FGloamSpellNumbers& Old, const FGloamPathInfo& Path, float Seconds, const FGloamPathPace& Pace = FGloamPathPace());
	FString Sums(EGloamSpell Spell, int32 Rank);               // the same for ten seconds, all three ways, to read
}
