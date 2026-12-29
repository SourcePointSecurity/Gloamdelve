#include "Foes/GloamWarningClock.h"
#include "Foes/GloamNacreLane.h"
#include "Foes/GloamStrikeTravel.h"
#include "Hero/GloamGuard.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamWarningTests
{
	struct FCount
	{
		int32 Cases = 0;
		int32 Frames = 0;
		int32 Slowed = 0;
		int32 Pushed = 0;
		int32 Turns = 0;
		int32 Delays = 0;
	};

	const TCHAR* Exercise(FCount& Count)
	{
		using namespace GloamWarningClock;
		constexpr float Fuse = 1.05f;
		constexpr float Minimum = .6f;
		constexpr uint64 Lit = 0x10000007bULL;   // frame counter past its first 32 bits
		// 190 ms reproduces the cold-load hitch in the 97-enemy actor tour.
		for (const float Hitch : { .0f, .015f, .19f, .46f, 1.5f })
		for (const int32 Rate : { 24, 30, 60, 90, 120, 144, 240 })
		for (const bool bActorFirst : { false, true })
		for (const bool bFxFirst : { false, true })
		for (const bool bPush : { false, true })
		for (const int32 Guard : { 0, 1, 2 })
		{
			// A subsystem or actor that ran before the fuse lit must make
			// the same decision as one that runs later in that frame.
			float Left = Fuse, Granted = 0.f;
			float Age = bFxFirst ? 0.f : Step(Lit, Lit, Hitch);
			if (!bActorFirst && AdvanceBarrel(Lit, Lit, Hitch, false, Minimum, Left, Granted))
			{
				return TEXT("Barrel burst while its mark was being drawn");
			}
			if (Left != Fuse || Age != 0.f) { return TEXT("Old frame time was charged to a new mark"); }
			float Life = Fuse;
			uint64 Shown = Lit;
			bool bMoved = false, bEnded = false;
			double ActorTime = 0., WallTime = 0., MovedAt = -1.;
			const float FrameSeconds = 1.f / Rate;
			for (int32 I = 1; I < 6 * Rate; ++I)
			{
				// Slow the entire fuse, or slow it for the actual guard
				// interval, including both edges while the fuse is burning.
				const bool bSlow = Guard == 1 || (Guard == 2 && WallTime >= .15 && WallTime < .15 + GloamGuardRules::SlowSeconds);
				const float Pace = bSlow ? GloamGuardRules::SlowPace : 1.f;
				const float Delta = FrameSeconds * Pace;
				const bool bShift = bPush && !bMoved && Left < .25f;
				ActorTime += Delta;
				WallTime += FrameSeconds;
				const uint64 Frame = Lit + I;
				const bool bBurst = AdvanceBarrel(Lit, Frame, Delta, bShift, Minimum, Left, Granted);
				if (bShift)
				{
					bMoved = true;
					MovedAt = ActorTime;
					Age = 0.f;
					Life = Left;
					Shown = Frame;
					if (Left != Minimum || bBurst) { return TEXT("Moved mark lost some of its warning interval"); }
				}
				// Stress a stale guard pace at *every* subsystem tick,
				// including the real transition where this happened once.
				if (bBurst || !bShift) { Follow(Life, Left, Frame, Shown, Age); }
				const float OtherPace = bSlow ? 1.f : GloamGuardRules::SlowPace;
				Age += Step(Shown, Frame, OtherPace * FrameSeconds);
				if (!bBurst && Age >= Life) { return TEXT("Last armed tick lost the live mark"); }
				++Count.Frames;
				if (FMath::Abs(FMath::Max(0.f, Life - Age) - Left) > .0001f)
				{
					return TEXT("Barrel and indicator clocks disagree");
				}
				if (!bBurst)
				{
					if (Age > Life + .0001f) { return TEXT("Warning disappeared before the fuse burned down"); }
					continue;
				}
				if (ActorTime + .0001 < Fuse || ActorTime > Fuse + Granted + Delta + .0001 || Age + .0001f < Life)
				{
					return TEXT("Burst was early or left an active circle after impact");
				}
				if (bPush && (!bMoved || ActorTime - MovedAt + .0001 < Minimum)) { return TEXT("No time to leave a moved warning"); }
				if (Guard == 1 && WallTime + .0001 < Fuse / GloamGuardRules::SlowPace) { return TEXT("Guard slow was not applied"); }
				bEnded = true;
				break;
			}
			if (!bEnded) { return TEXT("Fuse never ended"); }
			++Count.Cases;
			if (Guard) { ++Count.Slowed; }
			if (bMoved) { ++Count.Pushed; }
		}
		// Reproduce the last actor tick of the early-guard trial and an
		// even smaller remainder, then check a lane lasting past windup.
		for (const float Life : { .05f, 1.05f, 1.15f, 1.3f, 3.2f })
		for (const float Left : { .00081f, .00000001f, .02f, .04f, 0.f })
		{
			float Age = .5f;
			uint64 Frame = Lit;
			Follow(Life, Left, Lit + 1, Frame, Age);
			Age += Step(Frame, Lit + 1, .00575f);
			if ((Age < Life) != (Left > 0.f) || FMath::Abs((Life - Age) - Left) > .000011f)
			{
				return TEXT("A stale guard delta ended an actor's mark early");
			}
			if (Step(Frame, Lit + 2, .04f) != .04f) { return TEXT("An unguided mark stopped aging"); }
			++Count.Frames;
		}
		// A strike starts at zero after an overshooting windup tick.
		// Undertow includes windup, a second wave of voices does not.
		for (const float Windup : { .48f, .74f, 1.25f, 2.1f })
		for (const float Hitch : { .001f, .12f, .42f, 1.5f })
		for (const float Elapsed : { .0f, .001f, .159f, .161f, .32f, .49f, .949f, .951f })
		{
			const float AtTurn = FMath::Min(Windup + Hitch, Windup);
			const float Pull = StrikeAge(3, 4, AtTurn, Elapsed);
			const float Voices = StrikeAge(4, 4, AtTurn, Elapsed);
			if (FMath::Abs(Pull - Windup - Elapsed) > .000001f || Voices != Elapsed
				|| (Pull >= Windup + .48f) != (Elapsed >= .48f) || (Voices >= .95f) != (Elapsed >= .95f))
			{
				return TEXT("A delayed strike consumed part of its countdown during windup");
			}
			++Count.Delays;
		}
		// At 30 Hz, the second guard interval left the third raindrop
		// one float below 320 ms. It must stay visible for that frame.
		for (const float Elapsed : { .0f, .15999998f, .16f, .319999963f, .32f, .47999996f, .48f, .60f })
		for (int32 Drop = 0; Drop < 4; ++Drop)
		{
			const float Left = VolleyLeft(Drop, .16f, Elapsed);
			const float Life = 1.25f + Drop * .16f;
			float Age = 0.f;
			uint64 Frame = Lit;
			Follow(Life, Left, Lit + 1, Frame, Age);
			if ((Age >= Life) != (Elapsed >= Drop * .16f))
			{
				return TEXT("A rain mark disappeared on the frame before its hit");
			}
			++Count.Delays;
		}
		// The red rectangle covers the whole rotating shell, including
		// the exposed quarter at a right-angle corner, on either lane.
		constexpr float Half = GloamNacreLane::HalfWidth(170.f);
		for (const float Yaw : { 0.f, 90.f, -90.f, 37.f, -145.f })
		{
			const FVector Corner(570., -187., 0.);
			const FVector Along = FRotator(0.f, Yaw, 0.f).Vector();
			const FVector Offset = GloamNacreLane::Cap(Corner, Corner + Along * 60., Half);
			if (FMath::Abs(Offset.Size2D() - Half) > .001 || (Offset | Along) <= 0.)
			{
				return TEXT("Charge lane lost its cap at a short turn");
			}
			for (int32 Angle = 0; Angle < 360; ++Angle)
			{
				const FVector Reach = FRotator(0.f, Angle, 0.f).Vector() * 182.;
				const FVector Across(-Along.Y, Along.X, 0.);
				if (FMath::Abs(Reach | Along) > Offset.Size2D() + .001 || FMath::Abs(Reach | Across) > Half + .001)
				{
					return TEXT("A rolling shell can reach outside its painted turn");
				}
			}
		}
		// The strike clock consumes all of a slow actor frame. A single
		// capped move used to leave the shell behind on every one of them.
		for (const float Delta : { .001f, .016667f, .033333f, .05f, .051f, .17f, .275f, .5f, 1.5f, 5.f })
		for (const float Dilation : { 1.f, .4f })
		{
			float Budget = Delta * Dilation;
			float Applied = 0.f;
			int32 Sweeps = 0;
			while (Budget > 0.f)
			{
				const float Used = GloamStrikeTravel::TakeStep(Budget, 1260.f);
				if (Used <= 0.f || Used > .05f || ++Sweeps > 101)
				{
					return TEXT("A slow frame exceeded the shell contact sweep limit");
				}
				Applied += Used;
			}
			if (FMath::Abs(Applied - Delta * Dilation) > .00001f || (Delta * Dilation <= .05f && Sweeps != 1))
			{
				return TEXT("Charge movement lost actor time or subdivided a normal frame");
			}
			++Count.Frames;
		}
		// The mirror's blink and rush last 0.3/0.6 s. The orphan
		// engine shunts 760 cm in 760/900 + 0.1 s. Both end inside a
		// frame at most rates. Do not slide beyond the painted lane.
		for (const float Duration : { .3f, .6f, 760.f / 900.f + .1f })
		for (const float Pace : { .8f, 1.f, 1.35f })
		for (const float Slow : { .58f, 1.f })
		for (const float Rate : { 2.f, 5.f, 8.f, 14.f, 20.f, 30.f, 60.f, 120.f })
		for (int32 Profile = 0; Profile < 3; ++Profile)
		{
			const float Whole = Duration / Pace;
			const float Speed = 760.f * Slow / Whole;
			float Elapsed = 0.f;
			double Distance = 0.;
			int32 Contacts = 0;
			for (int32 Frame = 0; Frame < 512 && Elapsed < Whole; ++Frame)
			{
				const float Real = Profile > 0 && Frame % 3 == 1 ? .274f : 1.f / Rate;
				const float Delta = Profile == 2 && Frame < 8 ? Real * .4f : Real;
				Elapsed += Delta;
				float Budget = GloamStrikeTravel::FrameTime(Elapsed, Delta, Whole);
				while (Budget > 0.f)
				{
					const float StepTime = GloamStrikeTravel::TakeStep(Budget, Speed);
					if (StepTime <= 0.f || StepTime > .05f || StepTime * Speed > 63.001f)
					{
						return TEXT("A shunt or mirror rush skipped a contact check");
					}
					Distance += StepTime * Speed;
					if (!Contacts && FMath::Abs(Distance - 342.) < 40.) { ++Contacts; }
				}
			}
			if (FMath::Abs(Distance - 760. * Slow) > .02 || !Contacts
				|| GloamStrikeTravel::FrameTime(Whole + .5f, .1f, Whole) != 0.f)
			{
				return TEXT("A shunt or mirror rush missed a target or overran its lane");
			}
			++Count.Frames;
		}
		// Two wall bounces on real launch and final-stage speeds.
		// Recompute the next turn from the moving shell rather than
		// assuming half a second between every pair of corners.
		for (const float Speed : { 1050.f, 1260.f })
		for (const float First : { 60.f, 190.f, 525.f, 1499.f })
		for (const float Second : { .01f, 90.f, 420.f, 1400.f })
		for (const float Part : { 0.f, .25f, .5f, .99f, 1.f })
		{
			TArray<FVector> Corners;
			Corners.Add(FVector(0., 0., 0.));
			Corners.Add(FVector(First, 0., 0.));
			Corners.Add(FVector(First, Second, 0.));
			Corners.Add(FVector(First - 290.f, Second, 0.));
			const FVector Here(First * Part, 0., 72.);
			const float Remaining = TimeToLeg(Corners, 1, 2, Here, Speed);
			const float Twice = TimeToLeg(Corners, 1, 3, Here, Speed);
			const float FirstLeft = First * (1.f - Part);
			if (Remaining <= 0.f || Twice <= 0.f || FMath::Abs(Remaining * Speed - FirstLeft) > .02f
				|| FMath::Abs(Twice * Speed - FirstLeft - Second) > .02f
				|| TimeToLeg(Corners, 2, 2, Here, Speed) != 0.f
				|| TimeToLeg(Corners, 3, 3, Here, Speed) != 0.f
				|| TimeToLeg(Corners, 1, 4, Here, Speed) != 0.f)
			{
				return TEXT("Charge lane expired before its turn or survived the bounce");
			}
			// With a blocked glide the next leg starts from the actual
			// stopping point instead of the estimated wall position.
			const float FromHit = TimeToLeg(Corners, 2, 3, Here, Speed);
			if (FMath::Abs(FromHit * Speed - FVector::Dist2D(Here, Corners[2])) > .02)
			{
				return TEXT("Short collision did not correct the next lane's countdown");
			}
			++Count.Turns;
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWarningClockTest, "Gloamdelve.Gatekeepers.WarningClock",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamWarningClockTest::RunTest(const FString& Parameters)
{
	GloamWarningTests::FCount Count;
	if (const TCHAR* Error = GloamWarningTests::Exercise(Count)) { AddError(Error); return false; }
	AddInfo(FString::Printf(TEXT("%d lighting orders and hitches, %d guard slows, %d moved barrels, %d frame comparisons, %d delayed strikes, %d shell turns"),
		Count.Cases, Count.Slowed, Count.Pushed, Count.Frames, Count.Delays, Count.Turns));
	return true;
}
#endif
