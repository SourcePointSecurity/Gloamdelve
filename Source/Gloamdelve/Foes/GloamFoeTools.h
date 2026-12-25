// Small things that several foes share: the arithmetic of a fair warning, and the building of bodies.
#pragma once

#include "CoreMinimal.h"

class AGloamFoe;
class UGloamPuppet;

// Every attack must be escapable at the walking speed of the slowest class, without a dodge.
// The rule: the way out of the mark is not longer than (speed - pull) * (warning - reaction).
// The numbers of each attack are checked with these when the file compiles.
namespace GloamFair
{
	inline constexpr float WalkSpeed = 500.f;       // Bellwarden, the slowest
	inline constexpr float Reaction = 0.2f;         // seconds until a player moves
	inline constexpr float Hurry = 1.35f;           // an Overwound boss warns this much shorter
	inline constexpr float HeroRadius = 32.f;       // blows touch the side of the body, so its middle has to go this much further
	inline constexpr float CircleEdge = 22.f;       // AGloamFoe::StrikeCircle and StrikeLine are this much kinder than the mark
	inline constexpr float LineEdge = 11.f;
	inline constexpr float FairReaction = 0.5f;     // a calm player who has just seen the mark; Reaction above is the least of all
	inline constexpr float EliteGrowth = 1.2f;      // an elite's body, and with it what a rush touches; circles and lines do not grow

	constexpr float OutOfCircle(float Radius) { return Radius - CircleEdge + HeroRadius; }      // from its middle, the worst place
	constexpr float OutOfLine(float HalfWidth) { return HalfWidth - LineEdge + HeroRadius; }
	constexpr float OutOfRush(float HalfBody, float Gap) { return HalfBody + HeroRadius + Gap; }   // a body that comes along a line
	constexpr float Walk(float Seconds, float Pull = 0.f) { return (WalkSpeed - Pull) * (Seconds - Reaction); }
	constexpr float Needs(float Way) { return FairReaction + Way / WalkSpeed; }    // the shortest warning that leaves time to look up, then walk
	constexpr bool Leaves(float Way, float Seconds, float Pull = 0.f) { return Seconds > Reaction && Way <= Walk(Seconds, Pull); }
}

namespace GloamFoeTools
{
	FVector Way(float Degrees);                                 // on the floor plane

	// Around a point at a distance. Turns round at a wall; walled in on both sides it comes closer.
	FVector RoundAt(const AGloamFoe& Foe, const FVector& Centre, float Distance, float Ring, float& RoundWay);

	// Meshes are exported with their pivot in the middle or at an end of their box. Seat is where the drawn origin lies
	// from there: the same numbers as SEAT in Tools/blender/kit_animals.py.
	FTransform Seated(const FVector& At, const FVector& Seat, bool bLeft = false, float Scale = 1.f);

	// A walking person out of the parts of the diver, for when no skinned body is there. Hands: joints ArmL and ArmR.
	void BuildPerson(UGloamPuppet& Puppet, float Speed);
}
