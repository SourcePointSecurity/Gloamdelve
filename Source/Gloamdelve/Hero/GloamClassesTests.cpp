// Automation tests for package 3, the four class kits. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Classes; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamMachine.h"
#include "Hero/GloamWickKit.h"
#include "Hero/GloamWrightKit.h"

namespace GloamClassesTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesRowTest, "Gloamdelve.Classes.SkillRow", GloamClassesTestsLocal::Flags)
bool FGloamClassesRowTest::RunTest(const FString& Parameters)
{
	FGloamSkillRow Row;
	TestTrue(TEXT("the first skill is a change"), Row.Note(EGloamSpell::WickCut));
	TestFalse(TEXT("the same again is not"), Row.Note(EGloamSpell::WickCut));
	Row.Note(EGloamSpell::FlickerStep);
	Row.Note(EGloamSpell::LampToss);
	Row.Note(EGloamSpell::HeelTurn);
	TestEqual(TEXT("four different ones"), Row.Length(), 4);
	TestFalse(TEXT("four are not enough"), Row.IsFull());
	Row.Note(EGloamSpell::GutterOut);
	TestTrue(TEXT("the fifth fills the row"), Row.IsFull());

	Row.Spend();
	TestEqual(TEXT("spent"), Row.Length(), 0);
	TestFalse(TEXT("the last skill is still known after that"), Row.Note(EGloamSpell::GutterOut));

	// A, B, C, B: the row goes on from behind the first B.
	Row.Forget();
	Row.Note(EGloamSpell::WickCut);
	Row.Note(EGloamSpell::FlickerStep);
	Row.Note(EGloamSpell::LampToss);
	Row.Note(EGloamSpell::FlickerStep);
	TestEqual(TEXT("a repeat drops what lies before it"), Row.Length(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesFlowTest, "Gloamdelve.Classes.Flow", GloamClassesTestsLocal::Flags)
bool FGloamClassesFlowTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("no Flow, no bonus"), UGloamWickKit::FlowFactor(0.f), 1.f, 0.0001f);
	TestEqual(TEXT("half"), UGloamWickKit::FlowFactor(50.f), 1.2f, 0.0001f);
	TestEqual(TEXT("a full gauge gives 40%"), UGloamWickKit::FlowFactor(100.f), 1.4f, 0.0001f);
	TestEqual(TEXT("never below one"), UGloamWickKit::FlowFactor(-20.f), 1.f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesSpringTest, "Gloamdelve.Classes.Spring", GloamClassesTestsLocal::Flags)
bool FGloamClassesSpringTest::RunTest(const FString& Parameters)
{
	FGloamSpring Spring;
	Spring.Left = 1.f;
	TestEqual(TEXT("plain"), Spring.Rate(false), 1.f, 0.0001f);
	TestEqual(TEXT("overwound"), Spring.Rate(true), 1.6f, 0.0001f);
	Spring.Wind(0.5f);
	Spring.Wind(0.2f);
	TestEqual(TEXT("a shorter winding does not cut a longer one"), Spring.Wound, 0.5f, 0.0001f);
	TestEqual(TEXT("wound up"), Spring.Rate(false), 1.3f, 0.0001f);
	TestEqual(TEXT("both"), Spring.Rate(true), 2.08f, 0.0001f);
	TestTrue(TEXT("still runs"), Spring.Step(0.6f));
	TestEqual(TEXT("the winding is over"), Spring.Rate(false), 1.f, 0.0001f);
	TestFalse(TEXT("has run down"), Spring.Step(0.6f));
	Spring.bEndless = true;
	TestTrue(TEXT("an endless one goes on"), Spring.Step(100.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesMachinesTest, "Gloamdelve.Classes.Machines", GloamClassesTestsLocal::Flags)
bool FGloamClassesMachinesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("at most six"), int32(UGloamWrightKit::MostMachines), 6);
	TestEqual(TEXT("nine with the bench"), int32(UGloamWrightKit::MostWithBench), 9);
	TestEqual(TEXT("Common Center, none"), UGloamWrightKit::CommonCentreFactor(0), 1.f, 0.0001f);
	TestEqual(TEXT("Common Center, six"), UGloamWrightKit::CommonCentreFactor(6), 1.24f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesTriangleTest, "Gloamdelve.Classes.Triangle", GloamClassesTestsLocal::Flags)
bool FGloamClassesTriangleTest::RunTest(const FString& Parameters)
{
	const FVector A(0.0, 0.0, 0.0);
	const FVector B(400.0, 0.0, 0.0);
	const FVector C(0.0, 400.0, 0.0);
	TestTrue(TEXT("inside"), GloamKitLib::InTriangle(FVector(100.0, 100.0, 50.0), A, B, C));
	TestTrue(TEXT("the other way round"), GloamKitLib::InTriangle(FVector(100.0, 100.0, 0.0), A, C, B));
	TestTrue(TEXT("on a corner"), GloamKitLib::InTriangle(A, A, B, C));
	TestFalse(TEXT("beyond the long side"), GloamKitLib::InTriangle(FVector(250.0, 250.0, 0.0), A, B, C));
	TestFalse(TEXT("behind"), GloamKitLib::InTriangle(FVector(-10.0, 100.0, 0.0), A, B, C));
	return true;
}

// The kits count on these numbers of the skill rows: how many bodies, rings and cracks there are at rank 10.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamClassesCountsTest, "Gloamdelve.Classes.Counts", GloamClassesTestsLocal::Flags)
bool FGloamClassesCountsTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("one anchor"), GloamRules::SpellNumbers(EGloamSpell::AnchorToss, 1).Count, 1);
	TestEqual(TEXT("a second one behind"), GloamRules::SpellNumbers(EGloamSpell::AnchorToss, 10).Count, 2);
	TestEqual(TEXT("two rings"), GloamRules::SpellNumbers(EGloamSpell::BellSlam, 10).Count, 2);
	TestEqual(TEXT("three cracks"), GloamRules::SpellNumbers(EGloamSpell::FaultLine, 10).Count, 3);
	TestEqual(TEXT("one barb"), GloamRules::SpellNumbers(EGloamSpell::BarbShot, 1).Count, 1);
	TestEqual(TEXT("nine in a volley"), GloamRules::SpellNumbers(EGloamSpell::FanVolley, 5).Count, 9);
	return true;
}

#endif
