#include "Hero/GloamBossFrame.h"

#include "GloamTypes.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamLens.h"
#include "Misc/AutomationTest.h"

namespace GloamBossFrameInner
{
	constexpr double LensWide = 0.46631;                // tangent of half the lens of 50 degrees
	constexpr double LensTall = LensWide * 9.0 / 16.0;

	double Sine() { return FMath::Sin(FMath::DegreesToRadians(-static_cast<double>(GloamConst::CameraPitch))); }
	double Cosine() { return FMath::Cos(FMath::DegreesToRadians(-static_cast<double>(GloamConst::CameraPitch))); }
	FVector Up() { return FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector(); }

	// How far up the picture, in cm on the floor, something of this height may stand so that its top is at the place Y.
	double FloorAt(double Y, double High, double Arm)
	{
		const double Tan = Y * LensTall;
		return (Tan * (Arm - High * Sine()) - High * Cosine()) / (Sine() - Tan * Cosine());
	}

	struct FRange
	{
		double Low = 0.0;
		double High = 0.0;
		double Into(double X) const { return FMath::Clamp(X, FMath::Min(Low, High), FMath::Max(Low, High)); }
	};

	// First where the first range allows it, and there as near to the second one as it gets. True: both hold.
	bool Choose(const FRange& First, const FRange& Second, double Wish, double& Out)
	{
		Out = First.Into(Second.Into(Wish));
		return FMath::Max(First.Low, Second.Low) <= FMath::Min(First.High, Second.High) + 0.01;
	}

	bool Try(double Far, double Aside, double Tall, double Scale, bool bEntrance, double& OutFar, double& OutAside)
	{
		using namespace GloamBossFrame;
		const double Arm = GloamFeel::ArmLength * Scale;
		const double Part = bEntrance ? ShareShow : Share;
		// The point looked at, measured from the hero: he then stands at minus that, the boss at the gap minus that.
		const FRange HeroFar{ -FloorAt(HeroTall, 0.0, Arm), -FloorAt(-HeroTall, 0.0, Arm) };
		const FRange BossFar{ Far - FloorAt(BossTop, Tall, Arm), Far - FloorAt(-BossLow, 0.0, Arm) };
		const bool bTall = bEntrance ? Choose(BossFar, HeroFar, Far * Part, OutFar) : Choose(HeroFar, BossFar, Far * Part, OutFar);
		// Nearer to the camera less fits in from side to side.
		const double HeroHalf = HeroWide * LensWide * (Arm - OutFar * Cosine());
		const double BossHalf = BossWide * LensWide * (Arm + FMath::Min(Far - OutFar, 0.0) * Cosine());
		const FRange HeroAside{ -HeroHalf, HeroHalf };
		const FRange BossAside{ Aside - BossHalf, Aside + BossHalf };
		const bool bWide = bEntrance ? Choose(BossAside, HeroAside, Aside * Part, OutAside) : Choose(HeroAside, BossAside, Aside * Part, OutAside);
		return bTall && bWide;
	}
}

FVector2D GloamBossFrame::InPicture(const FVector& At, float High, float Arm)
{
	using namespace GloamBossFrameInner;
	const FVector Ahead = Up();
	const double Far = At | Ahead;
	const double Aside = At | FVector(-Ahead.Y, Ahead.X, 0.0);
	const double Deep = FMath::Max(GloamFeel::ArmLength * Arm + Far * Cosine() - High * Sine(), 1.0);
	return FVector2D(Aside / (Deep * LensWide), (Far * Sine() + High * Cosine()) / (Deep * LensTall));
}

GloamBossFrame::FPictureHold GloamBossFrame::Of(const FVector& Gap, float Tall, float Least, bool bEntrance)
{
	using namespace GloamBossFrameInner;
	const FVector Ahead = Up();
	const FVector Right(-Ahead.Y, Ahead.X, 0.0);
	const double Far = Gap | Ahead;
	const double Aside = Gap | Right;
	double OutFar = 0.0;
	double OutAside = 0.0;
	double Low = 1.0 + FMath::Min(Least, OpenMost);
	double High = 1.0 + OpenMost;
	FPictureHold Out;
	Out.bBoth = Try(Far, Aside, Tall, Low, bEntrance, OutFar, OutAside);
	if (Out.bBoth)
	{
		High = Low;
	}
	else
	{
		// The nearest one from which both are seen. Ten halvings are finer than a centimeter.
		Out.bBoth = Try(Far, Aside, Tall, High, bEntrance, OutFar, OutAside);
		for (int32 Step = 0; Out.bBoth && Step < 10; ++Step)
		{
			const double Middle = (Low + High) * 0.5;
			(Try(Far, Aside, Tall, Middle, bEntrance, OutFar, OutAside) ? High : Low) = Middle;
		}
		Try(Far, Aside, Tall, High, bEntrance, OutFar, OutAside);
	}
	Out.Open = static_cast<float>(High - 1.0);
	Out.Lead = Ahead * OutFar + Right * OutAside;
	return Out;
}

float GloamBossFrame::Weight(double Far)
{
	return FMath::SmoothStep(0.f, 1.f, static_cast<float>((Reach + ReachFade - Far) / ReachFade));
}

FVector GloamBossFrame::Hold(const FVector& Lead, float Arm)
{
	const FVector Ahead = GloamBossFrameInner::Up();
	const FVector Right(-Ahead.Y, Ahead.X, 0.0);
	const double Far = Lead | Ahead;
	const double Aside = Lead | Right;
	const double Size = FMath::Clamp(Arm, 0.5f, 2.f);
	const double Tall = Size * (Far > 0.0 ? GloamViewRules::ShowUp : GloamViewRules::ShowDown);
	const double Over = FMath::Pow(FMath::Pow(FMath::Abs(Far / Tall), 6.0) + FMath::Pow(FMath::Abs(Aside / (Size * GloamViewRules::ShowSide)), 6.0), 1.0 / 6.0);
	return (Ahead * Far + Right * Aside) / FMath::Max(Over, 1.0);
}

FVector GloamBossFrame::Follow(const FVector& Held, const FVector& Now)
{
	const FVector Off(Now.X - Held.X, Now.Y - Held.Y, 0.0);
	const double Far = Off.Size();
	return Far > Leash ? Held + Off * ((Far - Leash) / Far) : Held;
}

// ---------------------------------------------------------------- Tests

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBossFrameTest, "Gloamdelve.View.BossFrame",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamBossFrameTest::RunTest(const FString& Parameters)
{
	using namespace GloamBossFrame;
	constexpr float Tall = 320.f;
	constexpr float Least = GloamViewRules::OpenBoss;
	for (int32 Way = 0; Way < 24; ++Way)
	{
		const FVector Along = FRotator(0.f, Way * 15.f, 0.f).Vector();
		FPictureHold Last = Of(FVector::ZeroVector, Tall, Least, false);
		TestTrue(TEXT("Right beside each other nothing moves"), Last.bBoth && Last.Lead.Size2D() < 1.0 && FMath::IsNearlyEqual(Last.Open, Least, 0.001f));
		for (double Far = 50.0; Far <= 2600.0; Far += 50.0)
		{
			const FVector Gap = Along * Far;
			const FString Where = FString::Printf(TEXT(" at %.0f cm, %d degrees"), Far, Way * 15);
			const FPictureHold One = Of(Gap, Tall, Least, false);
			const float Arm = 1.f + One.Open;
			const FVector2D Hero = InPicture(-One.Lead, 0.f, Arm);
			const FVector2D Feet = InPicture(Gap - One.Lead, 0.f, Arm);
			const FVector2D Head = InPicture(Gap - One.Lead, Tall, Arm);
			TestTrue(TEXT("The hero is well inside") + Where, FMath::Abs(Hero.X) < 0.66 && FMath::Abs(Hero.Y) < 0.62);
			if (One.bBoth)
			{
				TestTrue(TEXT("So is the boss") + Where, FMath::Abs(Feet.X) < 0.8 && Feet.Y > -0.85 && Head.Y < 0.85);
			}
			TestTrue(TEXT("Never past the longest arm") + Where, One.Open >= Least - 0.001f && One.Open <= OpenMost + 0.001f);
			TestTrue(TEXT("It looks at a point between the two") + Where, (One.Lead | Along) > -1.0 && One.Lead.Size2D() <= Far + 1.0);
			TestTrue(TEXT("No jumps") + Where, FVector::Dist2D(One.Lead, Last.Lead) < 75.0 && FMath::Abs(One.Open - Last.Open) < 0.12f);
			TestTrue(TEXT("What holds the hero does not undo it") + Where, FVector::Dist2D(Hold(One.Lead, Arm), One.Lead) < 90.0);
			if (Far <= 850.0)
			{
				TestTrue(TEXT("At the distance of a fight both are seen") + Where, One.bBoth);
			}
			const FPictureHold Show = Of(Gap, Tall, Least, true);
			const FVector2D Shown = InPicture(Gap - Show.Lead, Tall * 0.5f, 1.f + Show.Open);
			TestTrue(TEXT("At its entrance the boss is always seen") + Where, FMath::Abs(Shown.X) < 0.84 && FMath::Abs(Shown.Y) < 0.85);
			Last = One;
		}
	}
	TestTrue(TEXT("It lets go of a boss far away"), Weight(1000.0) > 0.99f && Weight(2600.0) > 0.99f && Weight(3300.0) < 0.01f);
	const FVector Held(500.0, 200.0, 0.0);
	TestTrue(TEXT("A boss that shuffles moves nothing"), Follow(Held, Held + FVector(90.0, 60.0, 80.0)).Equals(Held, 0.01));
	TestTrue(TEXT("One that walks is followed"), FVector::Dist2D(Follow(Held, Held + FVector(900.0, 0.0, 0.0)), Held + FVector(900.0, 0.0, 0.0)) <= Leash + 0.1);
	return true;
}

#endif
