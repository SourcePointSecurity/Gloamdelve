// A bout with Bo on the deck: what he throws, in which order, and who wins. Round six, G1 (his service). Rules only; the ring itself
// is World/GloamBoxingRing. Nobody loses health: a blow that lands is counted, and so is every opening that was used.
//
// Every blow is shown on the boards before it lands, for so long that a hero at 500 cm/s who needs half a second to understand it
// has left it, wherever in it he stood. The tests go through all of them.
#pragma once

#include "CoreMinimal.h"

namespace GloamBoxing
{
	inline constexpr float Pace = 500.f;                // cm a second: the slowest hero
	inline constexpr float React = 0.5f;                // seconds
	inline constexpr float HeroWide = 34.f;             // radius of the hero's capsule
	inline constexpr float BoWide = 34.f;
	inline constexpr float RingWide = 620.f;            // the hero is asked to stay in here; outside for three seconds ends the bout
	inline constexpr float OpenReach = 200.f;           // from Bo, to use an opening
	inline constexpr int32 Rounds = 3;

	enum class EBlow : uint8 { Jab, Straight, Round, Open };        // a circle where the hero stands, a line towards him, a circle about Bo, and an opening
	struct FBlow
	{
		EBlow What = EBlow::Jab;
		float Seconds = 1.f;                            // from the mark to the blow; for an opening how long it stays open
		float Size = 100.f;                             // radius, or half the width of the line
		float Rest = 0.5f;                              // after it
	};
	float LeastSeconds(EBlow What, float Size);         // so long it has to be seen
	TArray<FBlow> Plan(int32 Seed, bool bHard);         // the whole bout, rounds behind each other
	int32 BlowsOfRound(bool bHard);                     // openings counted

	struct FScore
	{
		int32 Struck = 0;                               // blows that landed on the hero
		int32 Used = 0;                                 // openings
		int32 Openings = 0;
	};
	inline constexpr int32 MostStruck = 3;              // one more and he is out
	int32 Needed(const FScore& Score, bool bHard);      // openings to be used of those in the bout
	bool IsOut(const FScore& Score);
	bool HasWon(const FScore& Score, bool bHard);
	bool Lands(const FBlow& Blow, const FVector& BoAt, const FVector& Mark, const FVector& HeroAt);      // Mark: where the hero stood when it was shown
}
