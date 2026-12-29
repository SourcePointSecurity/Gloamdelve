#pragma once

#include "CoreMinimal.h"

// A shell touches the hero in a disc. The painted floor mesh is a
// rectangle, so its ends have to extend beyond the center of a turn.
// Travel times and direction changes use the unpadded center line.
namespace GloamNacreLane
{
	inline constexpr float ContactGap = 8.f;
	inline constexpr float TurnTolerance = 4.f;
	inline constexpr float StrikeLimit = 5.f;

	constexpr float HalfWidth(float Body)
	{
		return Body + ContactGap + TurnTolerance;
	}

	inline FVector Cap(const FVector& From, const FVector& To, float Half)
	{
		return (To - From).GetSafeNormal2D() * Half;
	}
}
