// A freshly lit fuse or floor mark has age zero. Actors and the effects
// subsystem can tick in either order. The incoming delta covers time before
// the effect existed when both ticks land in the creation frame.
#pragma once
#include "CoreMinimal.h"

namespace GloamWarningClock
{
	constexpr float Step(uint64 Began, uint64 Frame, float ScaledDelta)
	{
		return Began == Frame ? 0.f : ScaledDelta;
	}

	// Copy the countdown that actually lands the hit. Guard can switch
	// pace in between a pawn tick and the world FX subsystem tick.
	inline void Follow(float Life, float Left, uint64 Frame, uint64& Last, float& Age)
	{
		Last = Frame;
		// Rounding a tiny positive remainder to zero must not hide a
		// still-armed attack. Actual attacks drive their own expiry.
		Age = Left <= 0.f ? Life : FMath::Max(0.f, Life - FMath::Max(.00001f, Left));
	}

	// Strike starts from zero even when the final windup frame overshot
	// its deadline. Older marks include the windup in their duration.
	constexpr float StrikeAge(int32 Index, int32 WindupMarks, float Windup, float Elapsed)
	{
		return Index < WindupMarks ? Windup + Elapsed : Elapsed;
	}

	// For a timed volley compare offsets directly. Adding windup
	// before subtraction can round a still-positive gap to zero.
	inline float VolleyLeft(int32 Index, float Gap, float Elapsed)
	{
		return Index * Gap - Elapsed;
	}

	// A bouncing charge announces all its legs up front. Between turns
	// measure from the actual feet, so a capped stride during a hitch or
	// a wall contacted early cannot make the next lane disappear early.
	inline float TimeToLeg(const TArray<FVector>& Track, int32 Current, int32 Next, const FVector& Feet, float Speed)
	{
		if (Current < 1 || Next <= Current || Next >= Track.Num() || Speed <= 0.f) { return 0.f; }
		double Length = FVector::Dist2D(Feet, Track[Current]);
		for (int32 I = Current + 1; I < Next; ++I) { Length += FVector::Dist2D(Track[I - 1], Track[I]); }
		// Even a very short leg takes an update to turn the shell.
		return FMath::Max(.00001f, static_cast<float>(Length / Speed));
	}

	inline bool AdvanceBarrel(uint64 Began, uint64 Frame, float ScaledDelta, bool bPushed, float Minimum,
		float& Left, float& Granted)
	{
		// The actor delta already includes any guard slow. Do not replace
		// it with a wall-clock timer or apply the slowdown a second time.
		Left = FMath::Max(0.f, Left - Step(Began, Frame, ScaledDelta));
		if (bPushed && Left < Minimum && Granted < .6f)
		{
			// A knockback draws a new circle this frame. Its minimum
			// starts now, after consuming the old circle's elapsed time.
			Granted += Minimum - Left;
			Left = Minimum;
		}
		return Left <= 0.f;
	}
}
