// Local follow-through for early expedition foes. A body can stop at a wall
// halfway through a vault. Its limbs still finish their arc and settle.
// No offsets here are applied to a capsule, target point or damage shape.
#pragma once

#include "GloamOuterFoes.h"

namespace GloamAttackMotion
{
	struct FAction
	{
		GloamOuterFoes::EAttack Id;
		int16 Height;
		int8 Pitch, Swing, Roll, Recoil;
	};

	// Pitch is the sustained lean. Recoil, sweep and bank are independent.
	// Signs in the last three channels reflect handedness on alternating blows.
	inline constexpr FAction Actions[] =
	{
		{ GloamOuterFoes::Scatter, 7, 6, 22, 3, 13 },
		{ GloamOuterFoes::Mortar, 14, 24, -4, -6, 19 },
		{ GloamOuterFoes::Spines, 41, 17, 53, 26, 12 },
		{ GloamOuterFoes::Sting, 32, -28, 6, 21, 7 },
		{ GloamOuterFoes::SweepOar, 8, -13, 47, -5, 13 },
		{ GloamOuterFoes::FreezeWake, 13, -21, -12, 9, 17 },
		{ GloamOuterFoes::Rally, 51, 26, 35, 20, -8 },
		{ GloamOuterFoes::TossCoins, 24, -17, 29, -13, 9 },
		{ GloamOuterFoes::Discharge, 29, 6, 48, 11, 29 },
		{ GloamOuterFoes::ArcJump, 112, -4, 9, -8, 32 },
		{ GloamOuterFoes::Fold, 48, -23, 24, 48, -12 },
		{ GloamOuterFoes::ReturnLeaf, 59, 14, -37, 32, -14 },
		{ GloamOuterFoes::Thrust, 6, -17, 9, 6, 16 },
		{ GloamOuterFoes::Joust, 17, -24, 4, -7, 7 },
		{ GloamOuterFoes::Drain, 5, 14, -12, 9, -21 },
		{ GloamOuterFoes::PitchPool, 16, 11, 15, 14, -31 },
		{ GloamOuterFoes::Slipstream, 13, -17, 8, 29, -10 },
		{ GloamOuterFoes::SiltScreen, 21, 14, -16, 18, -9 },
		{ GloamOuterFoes::JewelVice, 16, -13, 4, -2, -22 },
		{ GloamOuterFoes::CrystalFork, 9, 12, 28, 4, 12 },
		{ GloamOuterFoes::CablePull, 35, 17, -9, -12, -29 },
		{ GloamOuterFoes::SquallFan, 82, -9, 23, -36, 16 },
		{ GloamOuterFoes::SawRoll, 10, -18, 0, 0, 4 },
		{ GloamOuterFoes::RootShear, 8, -13, 53, 7, 11 },
		{ GloamOuterFoes::ColdPsalm, 21, 19, 26, 8, 6 },
		{ GloamOuterFoes::RimeSeal, 6, -17, -22, -8, -13 },
		{ GloamOuterFoes::ShieldDrive, 8, -29, 6, 4, -8 },
		{ GloamOuterFoes::SpearTriplet, 8, -9, -32, 6, 14 },
		{ GloamOuterFoes::Breach, 164, 0, 0, 9, 0 },
		{ GloamOuterFoes::BurstPlate, 24, -8, 57, 12, 19 },
		{ GloamOuterFoes::MossPound, 13, -22, -8, -4, -18 },
		{ GloamOuterFoes::SeedBeds, 8, 9, 17, 13, 21 },
		{ GloamOuterFoes::Underfire, -57, 0, 11, 0, -36 },
		{ GloamOuterFoes::SlagSpit, 13, 8, -19, -9, -19 },
		{ GloamOuterFoes::StarReturn, 82, -15, -19, -36, 22 },
		{ GloamOuterFoes::MidnightDive, 132, -8, 17, 42, 25 },
		{ GloamOuterFoes::InkWake, 7, 21, 14, 7, -9 },
		{ GloamOuterFoes::SpiralJet, 12, -13, 24, -8, -17 },
		{ GloamOuterFoes::CallToArms, 54, 23, 28, 27, 7 },
		{ GloamOuterFoes::ChorusFall, 37, -23, -36, -14, 19 },
	};
	constexpr bool InOrder()
	{
		if (UE_ARRAY_COUNT(Actions) != GloamOuterFoes::BaleenFlight - 1) { return false; }
		for (int32 Index = 0; Index < static_cast<int32>(UE_ARRAY_COUNT(Actions)); ++Index)
		{
			if (Actions[Index].Id != Index + 1) { return false; }
		}
		return true;
	}
	static_assert(InOrder());

	struct FLocalPose { float Height, Pitch, Yaw, Roll; };

	inline FLocalPose Sample(int32 Id, float U, float Side)
	{
		if (Id <= GloamOuterFoes::Wait || Id >= GloamOuterFoes::BaleenFlight || U <= 0.f || U >= 1.f) { return {}; }
		const auto& Action = Actions[Id-1];
		const float Arc = FMath::Sin(UE_PI * U);
		const float Kick = FMath::Sin(2.f * UE_PI * U);
		// A leap decelerates evenly under gravity. Other motions are powered
		// at both ends so they can dip, rock back or bow in place.
		const float Size = Action.Height > 100 ? 4.f * U * (1.f - U) : Arc;
		const float Twist = Id == GloamOuterFoes::SweepOar || Id == GloamOuterFoes::RootShear ? Kick : Arc;
		FLocalPose Out = { Action.Height * Size, Action.Pitch * Arc + Action.Recoil * Kick,
			Side * Action.Swing * Twist, Side * Action.Roll * Arc };
		if (Id == GloamOuterFoes::SawRoll) { Out.Roll = 720.f * U * Side; }
		if (Id == GloamOuterFoes::Breach) { Out.Pitch = 360.f * U; }
		return Out;
	}
}
