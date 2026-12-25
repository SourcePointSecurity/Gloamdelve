// Checks of the late dodge and the stagger bar that need no world: Gloamdelve.Trial.Guard*
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Hero/GloamGuard.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialGuardDodgeTest, "Gloamdelve.Trial.GuardDodge",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialGuardDodgeTest::RunTest(const FString& Parameters)
{
	FGloamLateDodge Late;
	TestFalse(TEXT("no dodge, no reward"), Late.Take());
	Late.Begin(FVector(100.0, 0.0, 0.0));
	Late.Step(0.15f);
	TestTrue(TEXT("0.15 s before the blow is late enough"), Late.Take());
	TestFalse(TEXT("one reward for one dodge"), Late.Take());
	Late.Begin(FVector::ZeroVector);
	Late.Step(0.2f);
	TestFalse(TEXT("0.2 s before the blow is a common dodge"), Late.Take());

	const FVector Spot(100.0, 0.0, 0.0);
	TestTrue(TEXT("a circle over the place"), GloamGuardRules::Covers(Spot, FVector(180.0, 0.0, 0.0), FVector(180.0, 0.0, 0.0), 60.f));
	TestFalse(TEXT("a circle beside it"), GloamGuardRules::Covers(Spot, FVector(200.0, 0.0, 0.0), FVector(200.0, 0.0, 0.0), 60.f));
	TestTrue(TEXT("a line across it"), GloamGuardRules::Covers(Spot, FVector(0.0, 40.0, 0.0), FVector(300.0, 40.0, 90.0), 20.f));
	TestFalse(TEXT("a line that ends before it"), GloamGuardRules::Covers(Spot, FVector(-300.0, 0.0, 0.0), FVector(0.0, 0.0, 0.0), 20.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialGuardAnswerTest, "Gloamdelve.Trial.GuardAnswer",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialGuardAnswerTest::RunTest(const FString& Parameters)
{
	FGloamAnswer Answer;
	const EGloamSpell Dart = EGloamSpell::LampDart;
	const EGloamSpell Lance = EGloamSpell::GlassLance;
	TestEqual(TEXT("nothing without a late dodge"), Answer.Factor(Dart, true), 1.f);
	Answer.Ready();
	TestEqual(TEXT("a shot that was in the air already"), Answer.Factor(Dart, true), 1.f);
	Answer.Began(Lance);
	TestEqual(TEXT("still that shot"), Answer.Factor(Dart, true), 1.f);
	TestEqual(TEXT("the beat of a pool does not use it up"), Answer.Factor(Lance, false), 1.f);
	TestEqual(TEXT("the answer"), Answer.Factor(Lance, true), 1.6f, 0.001f);
	TestEqual(TEXT("everybody whom the same blow strikes"), Answer.Factor(Lance, true), 1.6f, 0.001f);
	Answer.Step(0.3f);
	TestEqual(TEXT("one blow only"), Answer.Factor(Lance, true), 1.f);
	Answer.Ready();
	Answer.Step(GloamGuardRules::AnswerHolds + 0.1f);
	Answer.Began(Lance);
	TestEqual(TEXT("it does not wait for ever"), Answer.Factor(Lance, true), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialGuardBarTest, "Gloamdelve.Trial.GuardBar",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialGuardBarTest::RunTest(const FString& Parameters)
{
	using namespace GloamGuardRules;
	auto Blows = [](float Multiple, bool bHeavy, float Tough)
	{
		FGloamStaggerBar Bar;
		for (int32 i = 1; i <= 200; ++i) { if (Bar.Add(WeightOf(Multiple, bHeavy, false), Tough)) { return i; } }
		return 999;
	};
	const int32 Common = Blows(3.f, true, Toughness(false, false));
	TestTrue(TEXT("a large foe opens after a few heavy blows"), Common >= 3 && Common <= 5);
	const int32 Boss = Blows(3.f, true, Toughness(false, true));
	TestTrue(TEXT("a boss after about a dozen"), Boss >= 9 && Boss <= 14);
	TestTrue(TEXT("light blows are not the way"), Blows(1.f, false, 1.f) > 50);

	FGloamStaggerBar Bar;
	TestTrue(TEXT("full"), Bar.Add(1.f, 1.f));
	TestTrue(TEXT("open"), Bar.IsOpen());
	TestEqual(TEXT("takes more"), Bar.Taken(), 1.35f, 0.001f);
	TestFalse(TEXT("cannot be filled while open"), Bar.Add(1.f, 1.f));
	Bar.Step(OpenSeconds + 0.01f);
	TestFalse(TEXT("closed"), Bar.IsOpen());
	TestEqual(TEXT("takes what it took before"), Bar.Taken(), 1.f);
	TestFalse(TEXT("rests"), Bar.Add(1.f, 1.f));
	Bar.Step(CloseSeconds + 0.01f);
	Bar.Add(0.5f, 1.f);
	TestEqual(TEXT("half"), Bar.Fill, 0.5f, 0.001f);
	Bar.Step(1.f);
	TestEqual(TEXT("holds for a moment"), Bar.Fill, 0.5f, 0.001f);
	for (int32 i = 0; i < 50; ++i) { Bar.Step(0.1f); }
	TestTrue(TEXT("drains slowly"), Bar.Fill < 0.45f && Bar.Fill > 0.2f);
	return true;
}

#endif
