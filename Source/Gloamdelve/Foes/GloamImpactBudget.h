// Presentation only. No warning, collision, impact timer or damage goes through this limiter.
#pragma once

#include "CoreMinimal.h"

struct FGloamImpactCadence
{
	static constexpr double Gap = 0.425;
	double Until = -1.;

	// Real time keeps the spacing intact under time dilation and the fast-forward QA runs.
	bool Take(double Now)
	{
		if (Now < Until) { return false; }
		Until = Now + Gap;
		return true;
	}
};

struct FGloamDamageEdge
{
	FGloamImpactCadence Cadence;
	float Strength = 0.f;
	float Goal = 0.f;
	bool bPreview = false;

	// Adjacent hits share a short ramp. Only the strongest one increases the
	// target, bounded by a single hit. A burst will never stack to a solid frame.
	bool Tick(float Delta, float Lost, double Now)
	{
		const float Dt = FMath::Clamp(Delta, 0.f, 0.05f);
		const bool bStart = Lost > 0.012f && Cadence.Take(Now);
		if (bStart || (Lost > 0.012f && Goal > Strength))
		{
			Goal = FMath::Max(Goal, FMath::Min(0.18f, 0.056f + Lost * 0.42f));
		}
		if (Strength < Goal)
		{
			Strength = FMath::Min(Goal, Strength + Dt * 1.6f);
			if (Strength >= Goal) { Goal = 0.f; }
		}
		else
		{
			Strength = FMath::Max(0.f, Strength - Dt * 0.49f);
			Goal = 0.f;
		}
		return bStart;
	}

	float Alpha(float Health, double Time) const
	{
		const float Low = FMath::Clamp((0.35f - (bPreview ? 0.08f : Health)) / 0.35f, 0.f, 1.f);
		const float Breath = 0.5f - 0.5f * FMath::Cos(static_cast<float>(FMath::Fmod(Time, 1.25)) * (UE_TWO_PI / 1.25f));
		const float Urgency = Low * (0.13f + 0.09f * Breath);
		return FMath::Min(0.31f, Urgency + (bPreview ? 0.f : Strength));
	}
};
