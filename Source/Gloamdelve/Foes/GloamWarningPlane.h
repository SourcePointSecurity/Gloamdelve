// A telegraph may cross the raised fittings at the beginning or end of
// a floor. Only the *picture* of a mark moves. Its danger area stays put.
#pragma once
#include "GloamTypes.h"

namespace GloamWarningPlane
{
	// SM_ArrivalPlate and SM_DescentHatch, dimensions in kit_world and
	// kit_hd_props. The normal 3 cm floor gap is added on top of these.
	inline constexpr double DiscRadius = 180.;
	inline constexpr float Arrival = 14.f;
	inline constexpr float Hatch = 66.f;

	struct FMark
	{
		FVector From;
		FVector To;
		float Radius;
		bool bLine;

		bool Crosses(const FVector& At) const
		{
			const FVector Way = To - From;
			const double Length = bLine ? Way.Size2D() : 0.;
			if (Length < UE_SMALL_NUMBER)
			{
				return FVector::DistSquared2D(At, From) <= FMath::Square(DiscRadius + Radius);
			}
			// Use the actual square ends of a projected line. A capsule
			// would lift short stripes that stop well before the fitting.
			const FVector Offset = At - From;
			const double Along = (Way.X * Offset.X + Way.Y * Offset.Y) / Length;
			const double Across = FMath::Abs((Way.X * Offset.Y - Way.Y * Offset.X) / Length);
			const double EndGap = Along - FMath::Clamp(Along, 0., Length);
			const double SideGap = FMath::Max(Across - Radius, 0.);
			return EndGap * EndGap + SideGap * SideGap <= DiscRadius * DiscRadius;
		}

		float ExtraLift(const FGloamFloorInfo& Info) const
		{
			if (Info.Floor <= 0) { return 0.f; }
			auto Covers = [&](const FIntPoint& Cell) { return Info.InGrid(Cell) && Crosses(Info.CellToWorld(Cell)); };
			if (Covers(Info.Exit)) { return Hatch; }
			for (const FIntPoint& Other : Info.MoreExits) { if (Covers(Other)) { return Hatch; } }
			return Covers(Info.Start) ? Arrival : 0.f;
		}

		FMark Raised(const FVector& Eye, float Lift) const
		{
			// Draw every corner on the ray through its original point.
			// Simply adding height would slide and widen a stripe on screen.
			// Ordinary marks keep their original sub-centimetre sort steps.
			const double Height = Eye.Z - From.Z;
			if (Lift < Arrival || Height <= Lift + 1.)
			{
				const FVector Up(0., 0., Lift);
				return { From + Up, To + Up, Radius, bLine };
			}
			const double Scale = 1. - Lift / Height;
			const FVector A = Eye + (From - Eye) * Scale;
			const FVector B = bLine ? Eye + (To - Eye) * Scale : A;
			return { A, B, static_cast<float>(Radius * Scale), bLine };
		}
	};
}
