// Automation tests of the second hand. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.SecondHand; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamGrip.h"
#include "Rules/GloamVigil.h"
#include "Hero/GloamWrightKit.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"

namespace GloamSecondHandTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr float Frame = 1.f / 60.f;

	using EPeek = GloamSecondHandRules::EPeek;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSecondHandPeekTest, "Gloamdelve.SecondHand.Peek", GloamSecondHandTestsLocal::Flags)
bool FGloamSecondHandPeekTest::RunTest(const FString& Parameters)
{
	using namespace GloamSecondHandTestsLocal;
	GloamSecondHandRules::FPeekClock Clock;
	TestTrue(TEXT("Nothing happens by itself"), Clock.Step(false, false, Frame) == EPeek::None);

	// Short: the hand turns when the stick is let go, and only once.
	TestTrue(TEXT("Going down says nothing yet"), Clock.Step(true, true, Frame) == EPeek::None);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		TestTrue(TEXT("Still waiting"), Clock.Step(false, true, Frame) == EPeek::None);
	}
	TestTrue(TEXT("Let go early turns"), Clock.Step(false, false, Frame) == EPeek::Turn);
	TestTrue(TEXT("Once"), Clock.Step(false, false, Frame) == EPeek::None);

	// Long: the map opens while it is held and closes with it, and the hand does not turn.
	Clock.Step(true, true, Frame);
	int32 Opened = 0;
	int32 Turned = 0;
	float Waited = 0.f;
	for (int32 Index = 0; Index < 60; ++Index)
	{
		const EPeek Now = Clock.Step(false, true, Frame);
		Waited += Opened == 0 ? Frame : 0.f;
		Opened += Now == EPeek::Open ? 1 : 0;
		Turned += Now == EPeek::Turn ? 1 : 0;
	}
	TestEqual(TEXT("The map opens once"), Opened, 1);
	TestEqual(TEXT("A long press never turns"), Turned, 0);
	TestTrue(TEXT("After a quarter of a second"), FMath::Abs(Waited - GloamSecondHandRules::ShortPress) <= 2.f * Frame);
	TestTrue(TEXT("The map goes with the button"), Clock.Step(false, false, Frame) == EPeek::Close);

	// A slow picture between press and release is still a short press, and so is one inside a single picture.
	Clock.Step(true, true, 0.5f);
	TestTrue(TEXT("One long picture"), Clock.Step(false, false, 0.5f) == EPeek::Turn);
	TestTrue(TEXT("Down and up at once"), Clock.Step(true, false, Frame) == EPeek::Turn);

	// A skill button right behind it: the turn comes before that skill, and not a second time afterwards.
	Clock.Step(true, true, Frame);
	TestTrue(TEXT("Hurry turns now"), Clock.Hurry());
	TestFalse(TEXT("Only once"), Clock.Hurry());
	TestTrue(TEXT("Letting go adds nothing"), Clock.Step(false, false, Frame) == EPeek::None);

	Clock.Step(true, true, Frame);
	Clock.Forget();
	TestTrue(TEXT("Forgotten"), Clock.Step(false, false, Frame) == EPeek::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSecondHandToolsTest, "Gloamdelve.SecondHand.Tools", GloamSecondHandTestsLocal::Flags)
bool FGloamSecondHandToolsTest::RunTest(const FString& Parameters)
{
	// What needs no tool: animals, clockwork that runs off by itself, and a snare that lies on the floor.
	const TSet<EGloamSpell> Bare = { EGloamSpell::ReelSnare, EGloamSpell::HoundCall, EGloamSpell::GullFlock, EGloamSpell::ClockworkMice };
	for (int32 Class = 0; Class < GloamCount<EGloamHeroClass>(); ++Class)
	{
		for (const EGloamSpell Spell : GloamCalling::Lends(static_cast<EGloamHeroClass>(Class)))
		{
			const GloamSecondHandRules::FTool* Row = GloamSecondHandRules::ToolOf(Spell);
			const FString Name = GloamRules::Spell(Spell).Name.ToString();
			TestTrue(*FString::Printf(TEXT("%s has a tool, or needs none"), *Name), (Row != nullptr) != Bare.Contains(Spell));
			if (Row)
			{
				TestTrue(*FString::Printf(TEXT("%s: the tool has a mesh"), *Name), Row->Mesh != nullptr && FCString::Strlen(Row->Mesh) > 3);
				const FTransform Grip = GloamGrip::OnPalm(FName(Row->Mesh), Row->Shift);
				TestTrue(*FString::Printf(TEXT("%s: it is in the fist"), *Name), Grip.GetTranslation().Size() < 40.0);
				const FName Id(*FString(Row->Mesh).Mid(7));
				const FName Family = GloamVigil::Fitting(Id);
				if (Id != Family && Family == TEXT("ReelBow"))
				{
					TestTrue(Name + TEXT(" centers the riser on the left and turns the string inward"),
						!Row->bRight && Grip.GetTranslation().IsNearlyZero() && Grip.TransformVector(FVector::ForwardVector).X < -.95);
				}
				if (Id != Family && Family == TEXT("WickKnives"))
				{
					TestTrue(Name + TEXT(" lends the right handed knife at its leather grip"),
						Row->bRight && Grip.GetTranslation().Equals(FVector(0., 0., 9.)));
				}
			}
		}
		TestNull(TEXT("A basic attack is never lent"), GloamSecondHandRules::ToolOf(GloamRules::Class(static_cast<EGloamHeroClass>(Class)).Spells[0]));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSecondHandAgainTest, "Gloamdelve.SecondHand.Again", GloamSecondHandTestsLocal::Flags)
bool FGloamSecondHandAgainTest::RunTest(const FString& Parameters)
{
	int32 Found = 0;
	for (const FGloamPathInfo& Row : GloamPaths::All())
	{
		Found += GloamSecondHandRules::Answers(Row.Id) ? 1 : 0;
	}
	TestEqual(TEXT("All nine paths that wait for their button exist under the names used here"), Found, 9);
	TestFalse(TEXT("The old skill waits for nothing"), GloamSecondHandRules::Answers(FName()));
	TestFalse(TEXT("A path that may be pressed at any time does not wait"), GloamSecondHandRules::Answers(TEXT("BreathingOrbit")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSecondHandReachTest, "Gloamdelve.SecondHand.Reach", GloamSecondHandTestsLocal::Flags)
bool FGloamSecondHandReachTest::RunTest(const FString& Parameters)
{
	using GloamSecondHandRules::Reaches;
	const FVector Here(100.0, 100.0, 90.0);
	const FVector East(1.0, 0.0, 0.0);
	TestTrue(TEXT("Straight ahead"), Reaches(Here, East, 200.f, 90.f, Here + FVector(180.0, 0.0, -90.0), 40.f));
	TestTrue(TEXT("Its edge is enough"), Reaches(Here, East, 200.f, 90.f, Here + FVector(230.0, 0.0, 0.0), 40.f));
	TestFalse(TEXT("Too far"), Reaches(Here, East, 200.f, 90.f, Here + FVector(250.0, 0.0, 0.0), 40.f));
	TestFalse(TEXT("Behind"), Reaches(Here, East, 200.f, 90.f, Here + FVector(-150.0, 0.0, 0.0), 40.f));
	TestTrue(TEXT("Behind, but all round"), Reaches(Here, East, 200.f, 360.f, Here + FVector(-150.0, 0.0, 0.0), 40.f));
	TestFalse(TEXT("Beside a narrow blow"), Reaches(Here, East, 200.f, 60.f, Here + FVector(0.0, 150.0, 0.0), 40.f));
	TestTrue(TEXT("Standing in it"), Reaches(Here, East, 200.f, 10.f, Here, 40.f));
	TestTrue(TEXT("No way at all does no harm"), Reaches(Here, FVector::ZeroVector, 200.f, 90.f, Here + FVector(100.0, 0.0, 0.0), 40.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSecondHandNumbersTest, "Gloamdelve.SecondHand.Numbers", GloamSecondHandTestsLocal::Flags)
bool FGloamSecondHandNumbersTest::RunTest(const FString& Parameters)
{
	using namespace GloamSecondHandRules;
	TestEqual(TEXT("Own machines"), MachineLimit(false, false), 6);
	TestEqual(TEXT("Own, with the bench"), MachineLimit(false, true), 9);
	TestEqual(TEXT("Borrowed machines"), MachineLimit(true, false), 4);
	TestEqual(TEXT("Borrowed, with the bench"), MachineLimit(true, true), 7);

	TestTrue(TEXT("60 of 100"), IsFull(60.f, 100.f, FlowShare));
	TestFalse(TEXT("59 of 100"), IsFull(59.f, 100.f, FlowShare));
	TestTrue(TEXT("Any gauge: 90 of 150"), IsFull(90.f, 150.f, FlowShare));
	TestFalse(TEXT("No gauge at all"), IsFull(0.f, 0.f, FlowShare));

	TestEqual(TEXT("The plates and the rules have the same three places"), GloamCalling::Places, 3);
	TestTrue(TEXT("A borrowed skill gives less"), GloamCalling::GiveShare < 1.f && GloamCalling::GiveShare > 0.5f);
	return true;
}

#endif
