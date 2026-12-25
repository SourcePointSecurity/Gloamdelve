// Checks of the group with a leader that need no world: Gloamdelve.Trial.Pack*
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Foes/GloamPack.h"
#include "GloamRules.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialPackCourseTest, "Gloamdelve.Trial.PackCourse",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialPackCourseTest::RunTest(const FString& Parameters)
{
	FGloamPackMind Mind;
	TestFalse(TEXT("nothing changes while they are strong"), Mind.Step(true, 0.9f, false, 0.1f));
	TestTrue(TEXT("at half strength they fall back"), Mind.Step(true, 0.5f, false, 0.1f));
	TestTrue(TEXT("falling back"), Mind.Phase == EGloamPackPhase::Regroup);
	TestFalse(TEXT("not over at once, even when they stand there already"), Mind.Step(true, 0.5f, true, 1.f));
	TestTrue(TEXT("gathered"), Mind.Step(true, 0.5f, true, 0.6f));
	TestTrue(TEXT("they fight again"), Mind.Phase == EGloamPackPhase::Fight);
	TestFalse(TEXT("only once"), Mind.Step(true, 0.2f, false, 5.f));
	TestTrue(TEXT("the leader falls"), Mind.Step(false, 0.2f, false, 0.1f));
	TestTrue(TEXT("they lose heart"), Mind.Phase == EGloamPackPhase::Shaken);
	TestFalse(TEXT("for two seconds"), Mind.Step(false, 0.2f, false, 1.9f));
	TestTrue(TEXT("and no longer"), Mind.Step(false, 0.2f, false, 0.2f));
	TestTrue(TEXT("then each for itself"), Mind.Phase == EGloamPackPhase::Done);
	TestFalse(TEXT("for good"), Mind.Step(false, 0.1f, false, 60.f));

	FGloamPackMind Late;
	Late.Step(true, 0.4f, false, 0.1f);
	TestTrue(TEXT("whoever cannot get there gives up falling back"), Late.Step(true, 0.4f, false, GloamPackRules::RegroupMost));
	FGloamPackMind Lost;
	Lost.Step(true, 0.4f, false, 0.1f);
	Lost.Step(false, 0.3f, false, 0.1f);
	TestTrue(TEXT("the leader may fall on the way back"), Lost.Phase == EGloamPackPhase::Shaken);

	const TArray<FVector2f> Health = { FVector2f(50.f, 100.f), FVector2f(0.f, 40.f), FVector2f(60.f, 60.f) };
	TestEqual(TEXT("strength counts the fallen"), GloamPackRules::Strength(Health), 0.55f, 0.001f);
	TestEqual(TEXT("nobody has none"), GloamPackRules::Strength(TArray<FVector2f>()), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialPackRunnersTest, "Gloamdelve.Trial.PackRunners",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialPackRunnersTest::RunTest(const FString& Parameters)
{
	FGloamRunnerMind Mind;
	for (int32 i = 0; i < 50; ++i) { Mind.Step(false, false, 0.1f); }
	TestFalse(TEXT("they wait while the front is quiet"), Mind.MayRush());
	Mind.Step(true, false, 0.1f);
	TestTrue(TEXT("they come when the hero is busy"), Mind.MayRush());
	for (int32 i = 0; i < 25; ++i) { Mind.Step(false, false, 0.1f); }
	TestTrue(TEXT("and do not turn back at once"), Mind.MayRush());
	for (int32 i = 0; i < 10; ++i) { Mind.Step(false, false, 0.1f); }
	TestFalse(TEXT("but in the end"), Mind.MayRush());
	Mind.Step(false, true, 0.1f);
	TestTrue(TEXT("whoever is struck does not wait"), Mind.MayRush());
	Mind.CallBack();
	TestFalse(TEXT("called back"), Mind.MayRush());
	for (int32 i = 0; i < 62; ++i) { Mind.Step(false, false, 0.1f); }
	TestTrue(TEXT("nobody waits for ever"), Mind.MayRush());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialPackPlacesTest, "Gloamdelve.Trial.PackPlaces",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialPackPlacesTest::RunTest(const FString& Parameters)
{
	const FVector Hero(0.0, 0.0, 0.0);
	const FVector Leader(400.0, 0.0, 0.0);
	for (const float Side : { 1.f, -1.f })
	{
		// A hound that starts beside the leader comes to its side of the hero, and never runs through him on the way.
		FVector Here(520.0, 60.0, 0.0);
		const FVector Wanted = GloamPackRules::Turned((Leader - Hero).GetSafeNormal2D(), GloamPackRules::RunnerTurn * Side);
		float Left = 1000.f;
		double Nearest = 1.0e6;
		int32 Steps = 0;
		for (; Steps < 80; ++Steps)
		{
			const FVector Way = GloamPackRules::WayRound(Here, Hero, Wanted, GloamPackRules::RunnerRing, Left);
			if (Way.IsNearlyZero()) { break; }
			Here += Way * 55.0;                         // 0.15 s at 365
			Nearest = FMath::Min(Nearest, Here.Size2D());
		}
		TestTrue(TEXT("it gets there"), Left < 60.f && Steps < 80);
		TestTrue(TEXT("round the hero, not through him"), Nearest > 420.0);
		TestTrue(TEXT("on its own side"), Here.Y * Side > 300.0);
	}

	// The healer: from in front of the leader to behind him.
	FVector Here(200.0, 10.0, 0.0);
	float Left = 1000.f;
	for (int32 i = 0; i < 60; ++i)
	{
		const FVector Way = GloamPackRules::WayRound(Here, Leader, FVector::ForwardVector, GloamPackRules::HealerBehind, Left);
		if (Way.IsNearlyZero()) { break; }
		Here += Way * 36.0;
	}
	TestTrue(TEXT("the leader stands between healer and hero"), Here.X > Leader.X + 150.0 && FMath::Abs(Here.Y) < 80.0);

	const TArray<FGloamFoeSpawn> Group = GloamPackRules::Group(7, FVector(1000.0, 0.0, 0.0), FVector(-1.0, 0.0, 0.0), 5);
	TestEqual(TEXT("four of them"), Group.Num(), 4);
	if (Group.Num() == 4)
	{
		TestTrue(TEXT("a shield in front"), Group[0].Kind == EGloamFoeKind::ShieldBailiff && Group[0].Location.X < Group[2].Location.X);
		TestTrue(TEXT("a healer behind"), Group[1].Kind == EGloamFoeKind::WickPriest && Group[1].Location.X > Group[2].Location.X);
		TestTrue(TEXT("a runner on either side"), Group[2].Location.Y * Group[3].Location.Y < 0.0);
		float Price = 0.f;
		for (const FGloamFoeSpawn& One : Group)
		{
			TestEqual(TEXT("one group"), One.Pack, 5);
			Price += GloamRules::Foe(One.Kind).PackCost;
		}
		TestEqual(TEXT("the floor pays what they cost"), GloamPackRules::Cost, Price, 0.75f);
	}
	TestEqual(TEXT("a common foe has no group"), FGloamFoeSpawn().Pack, 0);
	return true;
}

#endif
