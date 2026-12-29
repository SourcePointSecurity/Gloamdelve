#pragma once

#include "CoreMinimal.h"

// Timed charges use the same actor clock as the attack state, including
// guard dilation. A hitch may need several swept moves for contact checks.
namespace GloamStrikeTravel
{
	inline constexpr float MaxStep = .05f;
	inline constexpr float MaxStride = 63.f; // fastest shell at 20 Hz

	// Elapsed is the end of this actor tick. On the last tick, use only
	// the portion preceding the announced endpoint, never the overrun.
	inline float FrameTime(float Elapsed, float DeltaTime, float Duration)
	{
		return FMath::Clamp(Duration - (Elapsed - DeltaTime), 0.f, DeltaTime);
	}

	inline float TakeStep(float& Budget, float Speed)
	{
		const float Limit = Speed > MaxStride / MaxStep ? MaxStride / Speed : MaxStep;
		const float Used = FMath::Min(Budget, Limit);
		Budget -= Used;
		if (Budget < .000001f) { Budget = 0.f; }
		return Used;
	}
}
