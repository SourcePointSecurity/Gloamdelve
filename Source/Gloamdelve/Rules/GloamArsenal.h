// The arsenal of round four: what a weapon does to the basic attack of its class, the traits ("knacks") of bases, light,
// middle and heavy armour, and the rows that the item tables take from here. Only rules; Hero/GloamPowers4.* plays them.
// Bases of older versions have a neutral row and no knack, so an old hero feels nothing new until something new is worn.
#pragma once

#include "GloamRules.h"

namespace GloamArsenal
{
	// One trait each. A weapon's knack counts for the basic attack, that of any other piece for every skill.
	enum class EKnack : uint8
	{
		None,
		Swell, Stitch, Ricochet, Near, Tip, Far, Drum, Shockline, Salvo, Opener, Bleed, Foreman, Drag, Whirl, Returns,      // of weapons
		AfterSkill, Alms, Bulwark, Thorns, Surprise, Finisher, Wake, Vent, Crew, Brace,                                     // of all the rest
		Count
	};
	static_assert(static_cast<int32>(EKnack::Count) <= 32, "knacks are kept in 32 bits");

	enum class EWeight : uint8 { None, Light, Middle, Heavy };

	// What a weapon does to the basic attack. All of these are shares of the plain attack unless they say otherwise.
	struct FWeapon
	{
		FName Base;
		EGloamHeroClass Who = EGloamHeroClass::Count;   // Count: the neutral row
		float Damage = 1.f;                             // of one blow or shot
		float Every = 1.f;                              // time between blows, and the length of the move
		float Reach = 1.f;
		float Arc = 1.f;                                // width of a swing
		float Round = 1.f;                              // size of a slam
		float Push = 1.f;                               // below zero pulls
		float Speed = 1.f;                              // of a shot
		float Size = 1.f;                               // of a shot
		int32 Shots = 0;                                // more of them
		int32 Pierce = 0;                               // more foes that a shot passes through
		float Spread = 0.f;                             // degrees between shots, 0: as the class does it
		int32 Combo = 0;                                // blows in a row, 0: as the class does it
		float Last = 1.f;                               // strength of the last blow of a row
		bool bReturns = false;
		EKnack Knack = EKnack::None;
	};

	inline constexpr int32 PiecesForWeight = 3;
	inline constexpr float LightMove = 1.25f;           // for LightSeconds after a dodge
	inline constexpr float LightSeconds = 1.5f;
	inline constexpr float MiddleCost = 0.9f;
	inline constexpr float HeavyCut = 0.08f;

	// ---- Rows for the tables.
	void AddBases(TArray<FGloamItemBase>& Rows);
	void AddAffixes(TArray<GloamRulesInner::FAffixRow>& Rows);      // Rows has one entry per EGloamStat already
	void AddPowers(TArray<GloamRulesInner::FPowerRow>& Rows);       // the same per EGloamPower

	// ---- Looking things up. An unknown base gives the neutral row, None and an empty text.
	const FWeapon& WeaponOf(FName Base);
	const FWeapon& WeaponWorn(const FGloamHeroSave& Hero);
	EKnack KnackOf(FName Base);
	EWeight WeightOf(FName Base);
	int32 CountWeight(const FGloamHeroSave& Hero, EWeight Weight);
	uint32 KnacksWorn(const FGloamHeroSave& Hero);                  // one bit per knack, without the weapon's
	FText KnackBlurb(EKnack Knack);
	FText TraitText(FName Base);                                    // what stands on the item card under the base's numbers
	FName IconBase(FName Base);                                     // whose picture to show while a new base has none of its own

	// ---- What the sheet and the skills take from it.
	void Shape(const FGloamHeroSave& Hero, EGloamSpell Which, FGloamSpellNumbers& Numbers);     // at the end of GloamRules::Tuned
	float BlowShare(const FGloamHeroSave& Hero, EGloamSpell Basic);  // on top of BasicBlow: other rows of blows, more shots, the knack
	float WeightCut(const FGloamHeroSave& Hero);                     // of all harm, for three heavy pieces

	// ---- For the balance test and the console: worth of a weapon base against one foe at hand, five around, and one nine metres off.
	enum class EPlace : uint8 { Duel, Crowd, Distance, Count };
	float Merit(const FGloamItemBase& Base, EGloamHeroClass Who, EPlace Place);
}
