// Tests for the rules of smooth play that need no world: kept presses, sticks, aim help, the camera's follower, first uses.
#include "Hero/GloamFlow4.h"

#include "Hero/GloamFeel.h"
#include "Hero/GloamLockOn.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamFlow4Tests
{
	constexpr float Step = 1.f / 60.f;

	FVector Along(double Degrees)
	{
		return FVector(FMath::Cos(FMath::DegreesToRadians(Degrees)), FMath::Sin(FMath::DegreesToRadians(Degrees)), 0.0);
	}

	double Turn(const FVector& Way)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(Way.Y, Way.X));
	}

	// A steady run, cut into frames of the given lengths, over the same time.
	FVector Chase(TConstArrayView<float> Lengths, float Seconds)
	{
		const FVector Pace(520.0, 0.0, 0.0);
		FVector At = FVector::ZeroVector;
		FVector Goal = FVector::ZeroVector;
		float Clock = 0.f;
		for (int32 Index = 0; Clock < Seconds - 0.00001f; ++Index)
		{
			const float Length = FMath::Min(Lengths[Index % Lengths.Num()], Seconds - Clock);
			const FVector Next = Goal + Pace * Length;
			At = GloamFlow4Rules::Follow(At, Goal, Next, 7.5f, Length, 230.f);
			Goal = Next;
			Clock += Length;
		}
		return At;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFlowPressTest, "Gloamdelve.Flow.Presses",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFlowPressTest::RunTest(const FString& Parameters)
{
	FGloamKeptPress Press;
	TestFalse(TEXT("Nothing pressed"), Press.Wants(false, 0.3f, 0.1f));
	TestTrue(TEXT("At once"), Press.Wants(true, 0.3f, 0.1f));
	TestTrue(TEXT("Still wanted"), Press.Wants(false, 0.3f, 0.1f) && Press.Wants(false, 0.3f, 0.1f));
	Press.Wants(false, 0.3f, 0.1f);
	TestFalse(TEXT("Then forgotten"), Press.Wants(false, 0.3f, 0.1f));
	Press.Wants(true, 0.3f, 0.1f);
	Press.Forget();
	TestFalse(TEXT("An answered press does not come again"), Press.Wants(false, 0.3f, 0.01f));
	TestTrue(TEXT("Without a memory only the press itself counts"), Press.Wants(true, 0.f, 0.01f) && !Press.Wants(false, 0.f, 0.01f));

	TestEqual(TEXT("A ready dodge is kept as before"), GloamFlow4Rules::KeepDodge(0.f), GloamFeel::PressSeconds);
	TestTrue(TEXT("One that is nearly there is waited for"), GloamFlow4Rules::KeepDodge(0.35f) > 0.35f);
	TestEqual(TEXT("One that is far off is not"), GloamFlow4Rules::KeepDodge(1.5f), 0.f);

	TestTrue(TEXT("Enough is enough"), GloamFlow4Rules::NearlyPaid(30.f, 30.f, 0.f, 0.f));
	TestTrue(TEXT("A little short"), GloamFlow4Rules::NearlyPaid(28.f, 30.f, 4.f, 100.f));
	TestFalse(TEXT("Far too little"), GloamFlow4Rules::NearlyPaid(10.f, 30.f, 4.f, 100.f));
	TestFalse(TEXT("Absurd numbers do not pay"), GloamFlow4Rules::NearlyPaid(10.f, 30.f, -4.f, -100.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFlowStickTest, "Gloamdelve.Flow.Stick",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFlowStickTest::RunTest(const FString& Parameters)
{
	using namespace GloamFlow4Tests;
	const FVector2D Right(1.0, 0.0);

	FGloamStickCalm Push;
	TestTrue(TEXT("A push comes through in the same frame"), Push.Step(Right, Step).Equals(Right, 0.0001));
	TestTrue(TEXT("So does a turn at the rim"), Push.Step(FVector2D(0.0, 1.0), Step).Equals(FVector2D(0.0, 1.0), 0.0001));
	TestTrue(TEXT("And the way straight back, once it is far out"), Push.Step(FVector2D(0.0, -1.0), Step).Equals(FVector2D(0.0, -1.0), 0.0001));

	FGloamStickCalm Slip;
	Slip.Step(Right, Step);
	const FVector2D Home = Slip.Step(FVector2D(0.4, 0.3), Step);
	TestTrue(TEXT("Letting go keeps the direction"), Home.X > 0.3 && FMath::Abs(Home.Y) < 0.001);
	TestTrue(TEXT("The spring that swings past is nothing"), Slip.Step(FVector2D(-0.35, 0.0), Step).IsNearlyZero());
	Slip.Step(FVector2D::ZeroVector, Step);
	for (int32 Index = 0; Index < 15; ++Index) { Slip.Step(FVector2D::ZeroVector, Step); }
	TestTrue(TEXT("A light push after that is meant"), Slip.Step(FVector2D(-0.35, 0.0), Step).X < -0.3);

	TestTrue(TEXT("Full tilt stays full"), GloamFlow4Rules::Ease(Right).Equals(Right, 0.0001));
	TestTrue(TEXT("Half a tilt is a little slower"), GloamFlow4Rules::Ease(Right * 0.5).X < 0.5 && GloamFlow4Rules::Ease(Right * 0.5).X > 0.4);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFlowAimTest, "Gloamdelve.Flow.Aim",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFlowAimTest::RunTest(const FString& Parameters)
{
	using namespace GloamFlow4Tests;
	TestEqual(TEXT("Full help inside"), GloamFlow4Rules::AimPull(10.f, 14.f, 9.f), 1.f);
	TestEqual(TEXT("None beyond the edge"), GloamFlow4Rules::AimPull(30.f, 14.f, 9.f), 0.f);
	const float Half = GloamFlow4Rules::AimPull(18.5f, 14.f, 9.f);
	TestTrue(TEXT("Half way in the middle"), FMath::IsNearlyEqual(Half, 0.5f, 0.01f));

	const FVector Foe = FVector(600.0, 0.0, 0.0);
	FGloamAimBend Bend;
	TestTrue(TEXT("The first aim goes to the foe"), FMath::Abs(Turn(Bend.Step(Along(8.0), Foe, 34.f, 1, 14.f, 1.f, false, Step))) < 0.1);

	// The stick sweeps slowly over the foe and away: no jump anywhere, and in the end the aim is the stick's own.
	FGloamAimBend Sweep;
	double Last = Turn(Sweep.Step(Along(-40.0), Foe, 34.f, 1, 14.f, 1.f, false, Step));
	double Most = 0.0;
	for (double Stick = -39.5; Stick <= 40.0; Stick += 0.5)
	{
		const double Now = Turn(Sweep.Step(Along(Stick), Foe, 34.f, 1, 14.f, 1.f, false, Step));
		Most = FMath::Max(Most, FMath::Abs(Now - Last));
		Last = Now;
	}
	TestTrue(FString::Printf(TEXT("A slow sweep has no jump, the most was %.2f degrees in a frame"), Most), Most < 5.0);
	TestTrue(TEXT("Past the foe the stick is followed"), FMath::Abs(Last - 40.0) < 0.5);

	// From one foe to another: a glide of a few frames, unless a blow is on its way.
	FGloamAimBend Change;
	Change.Step(Along(0.0), Along(0.0) * 600.0, 34.f, 1, 14.f, 1.f, false, Step);
	const double First = Turn(Change.Step(Along(1.0), Along(12.0) * 600.0, 34.f, 2, 14.f, 1.f, false, Step));
	TestTrue(TEXT("It does not leap to the other"), First < 6.0);
	double There = First;
	for (int32 Index = 0; Index < 12; ++Index) { There = Turn(Change.Step(Along(1.0), Along(12.0) * 600.0, 34.f, 2, 14.f, 1.f, false, Step)); }
	TestTrue(TEXT("But it is there soon"), FMath::Abs(There - 12.0) < 0.5);
	TestTrue(TEXT("A blow points where it should at once"),
		FMath::Abs(Turn(Change.Step(Along(1.0), Along(-9.0) * 600.0, 34.f, 1, 14.f, 1.f, true, Step)) + 9.0) < 0.1);

	FGloamAimBend Alone;
	TestTrue(TEXT("Without a foe the stick is the aim"), FMath::Abs(Turn(Alone.Step(Along(33.0), FVector::ZeroVector, 0.f, 0, 14.f, 1.f, false, Step)) - 33.0) < 0.01);
	TestTrue(TEXT("Help switched off as well"), FMath::Abs(Turn(Alone.Step(Along(8.0), Foe, 34.f, 1, 0.f, 0.f, false, Step)) - 8.0) < 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFlowCameraTest, "Gloamdelve.Flow.Camera",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFlowCameraTest::RunTest(const FString& Parameters)
{
	using namespace GloamFlow4Tests;
	const float Even[] = { 1.f / 60.f };
	const float Fast[] = { 1.f / 240.f };
	const float Rough[] = { 0.012f, 0.012f, 0.045f };
	const FVector Smooth = Chase(Even, 1.5f);
	TestTrue(TEXT("The same place at 240 pictures a second"), Chase(Fast, 1.5f).Equals(Smooth, 0.5));
	TestTrue(TEXT("And at uneven ones"), Chase(Rough, 1.5f).Equals(Smooth, 0.5));

	const FVector Far(5000.0, 0.0, 0.0);
	TestTrue(TEXT("Never further behind than allowed"), FVector::Dist(GloamFlow4Rules::Follow(FVector::ZeroVector, FVector::ZeroVector, Far, 7.5f, Step, 230.f), Far) < 230.1);
	TestTrue(TEXT("A frame without time moves nothing"), GloamFlow4Rules::Follow(FVector::ZeroVector, Far, Far, 7.5f, 0.f, 230.f).IsNearlyZero());
	TestTrue(TEXT("Without a speed it is simply there"), GloamFlow4Rules::Follow(FVector::ZeroVector, Far, Far, 0.f, Step, 230.f).Equals(Far));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFlowLockTest, "Gloamdelve.Flow.Lock",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFlowLockTest::RunTest(const FString& Parameters)
{
	auto Foe = [](double X, double Y, bool bAwake)
	{
		FGloamLockChoice Out;
		Out.At = FVector(X, Y, 90.0);
		Out.bAwake = bAwake;
		return Out;
	};
	const FVector Hero = FVector::ZeroVector;
	const FVector Ahead = FVector::ForwardVector;
	TArray<FGloamLockChoice> Foes = { Foe(300.0, 0.0, false), Foe(500.0, 60.0, true) };
	TestEqual(TEXT("One that fights goes before one that sleeps"), GloamLock::First(Foes, Hero, Ahead), 1);

	const FVector Fell(300.0, 0.0, 0.0);
	Foes = { Foe(560.0, 0.0, true), Foe(-250.0, 0.0, true) };
	TestEqual(TEXT("Not the one behind his back"), GloamLock::Next(Foes, Fell, 700.f, Hero, Ahead), 0);
	Foes = { Foe(320.0, 40.0, false), Foe(600.0, 0.0, true) };
	TestEqual(TEXT("A sleeper beside the fallen one is left alone"), GloamLock::Next(Foes, Fell, 700.f, Hero, Ahead), 1);
	Foes = { Foe(300.0, 500.0, false) };
	TestEqual(TEXT("And never sought far away"), GloamLock::Next(Foes, Fell, 700.f, Hero, Ahead), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFlowUsesTest, "Gloamdelve.Flow.FirstUses",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFlowUsesTest::RunTest(const FString& Parameters)
{
	FGloamFirstUse Use;
	TestTrue(TEXT("A good line"), GloamFlow4Rules::ReadUse(TEXT("1|2|/Game/Meshes/SM_Gull"), Use) && Use.Class == 1 && Use.Biome == 2);
	FGloamFirstUse Again;
	TestTrue(TEXT("Written and read is the same"), GloamFlow4Rules::ReadUse(GloamFlow4Rules::WriteUse(Use), Again) && Again == Use);
	Use.Biome = GloamCount<EGloamBiome>();
	TestTrue(TEXT("The Mooring keeps its place when a region is added"), GloamFlow4Rules::WriteUse(Use).StartsWith(TEXT("1|-1|")) && GloamFlow4Rules::ReadUse(GloamFlow4Rules::WriteUse(Use), Again) && Again == Use);
	for (const TCHAR* Bad : { TEXT(""), TEXT("1|2"), TEXT("x|2|/Game/Meshes/SM_Gull"), TEXT("99|2|/Game/Meshes/SM_Gull"), TEXT("1|-4|/Game/Meshes/SM_Gull"),
		TEXT("1|2|/Engine/BasicShapes/Cube"), TEXT("1|2|/Game/Maps/Delve"), TEXT("1|2|C:/somewhere"), TEXT("1|2|/Game/a b*?") })
	{
		TestFalse(FString::Printf(TEXT("No sense in '%s'"), Bad), GloamFlow4Rules::ReadUse(Bad, Again));
	}

	auto One = [](int32 Class, int32 Biome, const TCHAR* Package)
	{
		FGloamFirstUse Out;
		Out.Class = Class;
		Out.Biome = Biome;
		Out.Package = Package;
		return Out;
	};
	const TArray<FGloamFirstUse> All = { One(0, 1, TEXT("/Game/A")), One(0, 2, TEXT("/Game/B")), One(0, 3, TEXT("/Game/B")), One(1, 1, TEXT("/Game/C")) };
	const TArray<FString> Here = GloamFlow4Rules::UsesFor(All, 0, 1, 10);
	TestTrue(TEXT("What this region asked for, and what two others did"), Here.Num() == 2 && Here.Contains(TEXT("/Game/A")) && Here.Contains(TEXT("/Game/B")));
	TestTrue(TEXT("Nothing of another class"), !Here.Contains(TEXT("/Game/C")));
	TestEqual(TEXT("No more than asked"), GloamFlow4Rules::UsesFor(All, 0, 1, 1).Num(), 1);
	return true;
}

#endif
