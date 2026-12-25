// Weapon families in the hand (round six, E1): which blow of its row a weapon strikes next, how long and how far, and what its habit
// does with it. The rows themselves, their strength and their words stand in GloamArmoury and nowhere else.
//
// A weapon that a class had from the start is played as it always was, and so are the twenty of round four (GloamArsenal). Every other
// row is played by the hand below. Only rules, no world: Hero/GloamForgeHand plays them, Core/Forge measures them.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamArmoury.h"

namespace GloamFamilies
{
	inline constexpr float RowMemory = 1.1f;        // seconds after a blow in which the row goes on
	inline constexpr float LineHolds = 2.5f;        // seconds that a harpoon keeps its line
	inline constexpr float MostMore = 0.6f;         // what habits may add to one blow, all together

	bool IsOn();                                    // a trial: off, every weapon is played as before
	void SetOn(bool bOn);                           // Hero/GloamForgeHand, from Gloam.Trial.Families
	bool HasRow(const FGloamItem& Weapon, EGloamHeroClass Who);              // false: it is played as always
	float SheetShare(const FGloamHeroSave& Hero);   // harm a second against the first weapon of the class, for the sheet
	float LeadOf(const FGloamMove& Move);           // seconds from the press to the blow
	bool IsShot(EGloamMove Shape);
	FText Blurb(FName Base);                        // rhythm and habit in two short lines; empty for weapons of round four
}

// A foe as the habit sees it.
struct FGloamRowSeen
{
	uint32 Key = 0;                                 // any number that is its own
	float Gap = 0.f;                                // from body to body, cm
	float Health = 1.f;                             // share
	bool bLarge = false;
	bool bBehind = false;                           // the hero stands in its back
	float Bearing = 0.f;                            // from it to the hero, degrees
};

// Something the habit sets going.
struct FGloamRowDeed
{
	enum class EWhat : uint8
	{
		RingAt, RingHere, Turn, Shown,              // Shown: only a sign that a mark began
		Flame,                                      // burns where the foe stood: Share for each half second
		Lift,                                       // into the air for Seconds
		Slow,
		Bump,                                       // it was thrown or dragged: whoever it runs into takes Share, and it as well
		Pin,                                        // holds it and gives what ails it to those around it
		Spread,                                     // gives what ails it to those around it
		Net,                                        // for Seconds, whoever is in it takes Share of what the others take
		Feed                                        // a burning foe passes its fire on
	};

	EWhat What = EWhat::Shown;
	float Reach = 0.f;                              // radius, cm
	float Share = 0.f;                              // of a listed hit of the basic attack
	float Seconds = 0.f;
};

// What the habit adds to one hit before it lands.
struct FGloamRowTouch
{
	float Crit = 0.f;                               // chance on top of the usual one; 1: always
	bool bStagger = false;
	float StaggerExtra = 0.f;
};

class FGloamRowHand
{
public:
	// The weapon in hand. The same weapon again changes nothing, so a new line in the satchel does not break a row.
	void Take(const FGloamItem& Weapon, EGloamHeroClass Who);
	void Reset();                                   // new floor: the row begins again, marks are gone

	bool IsOn() const { return Now.Kind != nullptr; }
	const FGloamKindRow* Kind() const { return Now.Kind; }

	// ---- One blow after the other. Begin chooses it; WentOff says that it was struck and not broken off.
	void Begin(float Clock);
	void WentOff(float Clock);
	const FGloamMove& Move() const;                 // the blow that was begun last
	int32 Place() const { return At; }
	bool IsLast() const;                            // of the row, or before loading
	float Seconds() const;                          // until the next one, with loading behind the last
	float Share() const;                            // in listed hits of the basic attack, with what the habit does to every foe
	float Gauge() const;                            // of the price or gain of one listed hit
	int32 Through() const;                          // foes that a shot passes besides
	float Shove() const;                            // cm that a small foe goes; below zero: it is pulled
	float Wider() const;                            // factor on the arc of this blow
	float Echoes() const;                           // share at which a ring comes back from a wall; 0: it does not
	int32 Bounces(float& OutMore) const;            // off walls, and what each one adds
	bool ComesBack() const;                         // thrown things fly home and are caught
	bool IsSlowShot() const;                        // orbs that drift
	float FrontGuard(float Clock) const;            // less harm from the front, as a share

	// ---- What it strikes.
	void Meets(int32 Foes) { Crowd = Foes; }        // how many this blow will strike, told before the first of them
	FGloamRowTouch Touch(const FGloamRowSeen& Foe, float Clock) const;
	float Harm(const FGloamRowSeen& Foe, float Clock) const;                 // factor of the habit for this foe
	void Landed(const FGloamRowSeen& Foe, float Clock, TArray<FGloamRowDeed>& Out);

	// ---- Around it.
	bool Dodged(float Clock);                       // true: it was loading and is ready now
	void Walked(float Meters);
	void Caught();                                  // a thrown thing is back in the hand
	float TakeNextSkill(float Clock);               // factor on the skill that starts now; used up by it
	float MendsMachine() const { return Mend; }     // share of its health; 0: no such habit
	bool KeepsLine() const { return bLine; }
	bool IsLoading(float Clock) const { return LoadUntil > Clock; }

private:
	struct FMark
	{
		uint32 Key = 0;
		float Until = 0.f;
		float More = 0.f;
	};
	const FGloamArmWork* Word(const TCHAR* Which) const;
	static float More(const TArray<FMark>& Marks, uint32 Key, float Clock);
	static void Put(TArray<FMark>& Marks, uint32 Key, float Until, float MoreHarm, float Clock);
	void Count(float Clock, TArray<FGloamRowDeed>& Out);
	float Sooner() const;                           // factor on the seconds of this blow
	bool TwiceOn(uint32 Key) const;                 // the blow before this one struck it as well
	void LandedMore(const FGloamRowSeen& Foe, float Clock, TArray<FGloamRowDeed>& Out);     // Rules/GloamFamilyHabits.cpp

	FGloamRowNow Now;
	FGuid Id;
	EGloamHeroClass Class = EGloamHeroClass::Count;
	float Plain = 1.f;                              // Worth has everything but the habit

	int32 At = 0;
	bool bStruck = true;                            // the blow At went off
	float LastAt = -100.f;
	float LoadUntil = -100.f;
	int32 Blows = 0;                                // that landed on somebody; a shot counts as one
	int32 LandedAt = INDEX_NONE;                    // number of the blow that has been counted already
	int32 Number = 0;                               // of blows that went off
	int32 Streak = 0;
	float SkillUntil = -100.f;
	TArray<FMark> Marked;
	TArray<FMark> Opened;
	float Mend = 0.f;
	bool bLine = false;
	bool bDodgeLoads = false;

	// The habits of round eleven's weapons.
	struct FTouched
	{
		uint32 Key = 0;
		float At = -100.f;
		float Bearing = 0.f;
	};
	int32 Crowd = 1;
	int32 RowHits = 0;                              // blows of this row that landed
	int32 Catches = 0;
	bool bAfterRing = false;
	float Meters = 0.f;                             // walked since the last blow
	float Run = 0.f;                                // what that adds to this one
	int32 ThisAt = INDEX_NONE;                      // number of the blow that struck This
	int32 LastAtNumber = INDEX_NONE;                // the same for Last
	TArray<uint32> This;
	TArray<uint32> Last;
	TArray<uint32> Met;                             // each foe that this chain has struck
	TArray<FMark> Fogged;
	TArray<FMark> Worn;
	TArray<FTouched> Touched;
};
