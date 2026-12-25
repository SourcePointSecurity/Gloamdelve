// The eight elite traits of round four. Each one asks the hero to stand somewhere else, or to strike at another moment.
// The rules alone are here, for the tests; what they do in the world is part of UGloamTraits, in GloamTraits4.cpp.
//   Homebound     strong in the circle of its lamp, soft outside of it: lure it out
//   Hollowbacked  hard in front, open behind, where a light burns: walk round it
//   Moonlit       dull and hard, then bright and open, in turn: wait for the light
//   Snaring       three rings close round the hero: step out, or walk slowly for a while
//   Resounding    every blow lands once more on the same spot: do not go back there at once
//   Mourning      each fellow that falls near it leaves it a flame: fell this one first
//   Changeling    two rings, one on each of you: stay in yours and you change places, leave it and it comes alone and dizzy
//   Ringed        three stones go round it: step in between them, or stagger it and they lie still
#pragma once

#include "GloamTypes.h"

namespace GloamTraits4
{
	inline constexpr float HomeRadius = 380.f;
	inline constexpr float HomeInside = 0.3f;           // of a blow, while it stands in its light
	inline constexpr float HomeOutside = 1.25f;
	inline constexpr float HomePatience = 8.f;          // seconds outside until it puts its lamp down again

	inline constexpr float HollowFront = 0.5f;
	inline constexpr float HollowBack = 1.6f;

	inline constexpr float MoonDull = 0.25f;
	inline constexpr float MoonBright = 1.6f;
	inline constexpr float MoonSeconds = 4.f;           // of each

	inline constexpr float SnareRadius = 110.f;
	inline constexpr float SnareWarning = 1.f;
	inline constexpr float SnareEvery = 5.f;
	inline constexpr float SnareSlow = 0.45f;
	inline constexpr float SnareSeconds = 2.5f;
	inline constexpr float SnareReach = 950.f;
	inline constexpr float SnareAside = 195.f;          // the second and the third ring, to the left and right of the way he came

	inline constexpr float EchoLeast = 1.f;
	inline constexpr float EchoRadius = 140.f;          // under its feet, when the blow was one of its body
	inline constexpr float EchoShare = 0.7f;
	inline constexpr int32 EchoMost = 6;

	inline constexpr float MournReach = 900.f;
	inline constexpr int32 MournMost = 5;
	inline constexpr float MournGain = 0.1f;            // harder by this for each flame
	inline constexpr float MournHeal = 0.08f;

	inline constexpr float SwapRadius = 120.f;
	inline constexpr float SwapWarning = 1.f;
	inline constexpr float SwapEvery = 6.f;
	inline constexpr float SwapReach = 750.f;
	inline constexpr float SwapDizzy = 1.2f;

	inline constexpr float StoneRing = 190.f;
	inline constexpr float StoneTurn = 130.f;           // degrees per second
	inline constexpr float StoneHalf = 24.f;
	inline constexpr float StoneShare = 0.3f;           // a knock, not a blow: it needs no warning, one sees them all the time
	inline constexpr int32 Stones = 3;

	float HomeShare(bool bInside);
	float BackShare(const FVector& Body, const FVector& Facing, const FVector& Blow);
	float MoonShare(bool bLight);
	float EchoSeconds(float Reach, bool bLine);         // until it lands again: never too soon for a walk out of it
	float MournBlow(int32 Flames);
	bool StoneTouches(const FVector& Body, float Ring, float Turn, const FVector& Hero, float HeroRadius);   // Turn in degrees
	bool MaySuitBoss(EGloamTrait Trait);                // a boss stays itself: it does not split, hide, hang on a chain, wander or change places
}
