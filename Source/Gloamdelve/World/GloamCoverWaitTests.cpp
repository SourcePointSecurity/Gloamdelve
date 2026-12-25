// Automation tests for the cover that waits for the graphics card. They need no world, no map and no content, and pass with -nullrhi.
#include "World/GloamArrivalRules.h"
#include "World/GloamCoverWait.h"
#include "World/GloamPipelines.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamCoverWaitTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr double Picture = 1.0 / 60.0;

	// Asks until the cover may open, at most Most seconds. LeftAt: what is left after so many seconds.
	double Until(FGloamCoverWait& Wait, double& Now, double Most, TFunctionRef<int32(double)> LeftAt)
	{
		const double From = Now;
		while (Now - From < Most && Wait.Holds(Now, LeftAt(Now - From))) { Now += Picture; }
		return Now - From;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCoverWaitTest, "Gloamdelve.Arrive.CoverWait", GloamCoverWaitTestsLocal::Flags)
bool FGloamCoverWaitTest::RunTest(const FString& Parameters)
{
	using namespace GloamCoverWaitTestsLocal;
	double Now = 1000.0;
	FGloamCoverWait Wait;

	Wait.Begin(false);
	TestTrue(TEXT("Nothing to make costs a few pictures only"), Until(Wait, Now, 5.0, [](double) { return 0; }) < 0.1);
	TestFalse(TEXT("And no line of text"), Wait.ShouldTell());

	// Orders that come a moment late are not missed.
	Wait.Begin(false);
	TestTrue(TEXT("A quiet picture before the first order does not open the cover"), Until(Wait, Now, 5.0, [](double At) { return At < 0.02 ? 0 : At < 0.5 ? 40 : 0; }) >= 0.5);

	// An install: 900 pipelines in 9 seconds.
	Wait.Begin(true);
	int32 Before = 0;
	bool bBack = false;
	bool bTold = false;
	const double Took = Until(Wait, Now, 60.0, [&](double At)
	{
		bBack |= Wait.Percent() < Before;
		Before = Wait.Percent();
		bTold |= Wait.ShouldTell();
		return FMath::Max(900 - static_cast<int32>(At * 100.0), 0);
	});
	TestTrue(TEXT("The first start waits until all are made"), Took >= 8.9 && Took < 9.2);
	TestTrue(TEXT("It says so"), bTold);
	TestFalse(TEXT("The share never goes back"), bBack);
	TestTrue(TEXT("And ends near the whole"), Before > 95 && Before < 100);
	TestFalse(TEXT("It did not give up"), Wait.GaveUp());
	Wait.Stage();
	TestTrue(TEXT("What is put up afterwards is waited for too"), Wait.Holds(Now, 5));

	// More orders than are finished: the share stands still, it does not jump back.
	Wait.Begin(true);
	Wait.Holds(Now, 100);
	Wait.Holds(Now + 1.0, 50);
	const int32 Half = Wait.Percent();
	Wait.Holds(Now + 2.0, 500);
	TestTrue(TEXT("New orders do not turn the share back"), Half == 50 && Wait.Percent() == Half);

	// Never without an end.
	Wait.Begin(true);
	TestTrue(TEXT("A number that does not move is not waited for for ever"), FMath::IsNearlyEqual(Until(Wait, Now, 200.0, [](double) { return 7; }), FGloamCoverWait::StuckMost, 0.1));
	TestTrue(TEXT("It gave up"), Wait.GaveUp());
	TestFalse(TEXT("And asks no more behind this cover"), Wait.Holds(Now, 7));
	Wait.Begin(true);
	TestTrue(TEXT("The first cover has a limit"), FMath::IsNearlyEqual(Until(Wait, Now, 200.0, [](double At) { return 100000 - static_cast<int32>(At * 10.0); }), FGloamCoverWait::FirstMost, 0.1));
	Wait.Begin(false);
	TestTrue(TEXT("Later ones a shorter one"), FMath::IsNearlyEqual(Until(Wait, Now, 200.0, [](double At) { return 100000 - static_cast<int32>(At * 10.0); }), FGloamCoverWait::LaterMost, 0.1));
	TestTrue(TEXT("The line names the share"), GloamPipelines::Words(true, 42).ToString().Contains(TEXT("42%")) && GloamPipelines::Words(false, 42).ToString().Contains(TEXT("42%")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCoverBookTest, "Gloamdelve.Arrive.ShippedBook", GloamCoverWaitTestsLocal::Flags)
bool FGloamCoverBookTest::RunTest(const FString& Parameters)
{
	using namespace GloamArrivalRules;
	const FName Kelp(TEXT("KelpGardens"));
	const FName Home(TEXT("Mooring"));
	TArray<FNeed> Own = { { Kelp, 0, 0, FName(TEXT("/Game/Meshes/SM_Own")) } };
	const TArray<FNeed> Shipped = { { Kelp, 0, 0, FName(TEXT("/Game/Meshes/SM_Old")) }, { Kelp, 1, 0, FName(TEXT("/Game/Meshes/SM_Rich")) },
		{ Home, 0, 0, FName(TEXT("/Game/Meshes/SM_HomeA")) }, { Home, 0, 0, FName(TEXT("/Game/Meshes/SM_HomeB")) } };
	AddUnknown(Own, Shipped);
	TestEqual(TEXT("Where the player has been his own list counts"), Known(Own, Kelp, 0, 10).Num(), 1);
	TestEqual(TEXT("Another picture level comes with the game"), Known(Own, Kelp, 1, 10).Num(), 1);
	TestEqual(TEXT("All rows of an unknown place come"), Known(Own, Home, 0, 10).Num(), 2);
	return true;
}

#endif
