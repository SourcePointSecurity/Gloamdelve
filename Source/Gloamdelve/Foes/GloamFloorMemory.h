#pragma once

// Remembers the floor under a walking foe, so that it need not be looked for again in every frame. Without Unreal, so that
// Core/FloorMemory can walk it over a million steps of made up floors.
//
// Why that is right here: every floor is a set of whole cells at height zero (GloamFloorBuilder::BuildFloor lays blocks from corner to
// corner of cells). Pits, walls and the deep begin on lines between cells and nowhere else. So a floor that was found right under the
// middle of a foe goes on at least to the next line. Lines are taken every half cell: grids with an odd count of cells are shifted by that.

#include <cmath>

struct FGloamFloorMemory
{
	static constexpr double Half = 200.0;       // half of GloamConst::CellSize
	static constexpr double Seconds = 0.2;      // then it is looked for again, because floors can sink and bridges can break
	static constexpr double NearLine = 1.0;     // this near to a line nothing is kept: the block may be the one beside
	static constexpr double Straight = 0.3;     // farther from the middle than this, it was the rim of something
	static constexpr double LeastGap = 0.0;
	static constexpr double MostGap = 2.4;      // UCharacterMovementComponent::MAX_FLOOR_DIST: beyond it the engine sets the foe down again

	bool bKept = false;
	double Z = 0.0;                             // of the capsule when the floor was found
	double Gap = 0.0;                           // between its end and the floor then
	double Until = 0.0;
	long long LineX = 0;
	long long LineY = 0;

	static long long LineOf(double At) { return static_cast<long long>(std::floor(At / Half)); }
	static bool IsNearLine(double At)
	{
		const double Into = At - static_cast<double>(LineOf(At)) * Half;
		return Into < NearLine || Into > Half - NearLine;
	}

	void Forget() { bKept = false; }

	// After a real look downwards. ImpactX.. is where the floor was touched, NormalZ how level it is.
	void Learn(double X, double Y, double InZ, double ImpactX, double ImpactY, double ImpactZ, double NormalZ, double InGap, double Now)
	{
		bKept = NormalZ > 0.9999 && std::fabs(ImpactZ) < 0.5 && std::fabs(ImpactX - X) < Straight && std::fabs(ImpactY - Y) < Straight
			&& !IsNearLine(X) && !IsNearLine(Y) && InGap >= LeastGap && InGap <= MostGap;
		Z = InZ;
		Gap = InGap;
		Until = Now + Seconds;
		LineX = LineOf(X);
		LineY = LineOf(Y);
	}

	// True: the same floor is under this place, OutGap away from the end of the capsule.
	bool Holds(double X, double Y, double InZ, double Now, double& OutGap) const
	{
		if (!bKept || Now >= Until || LineOf(X) != LineX || LineOf(Y) != LineY) { return false; }
		OutGap = Gap + (InZ - Z);
		return OutGap >= LeastGap && OutGap <= MostGap;
	}
};
