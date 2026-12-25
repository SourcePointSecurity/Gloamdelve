// Tests for the parts of the controls that need no world: press memory, cancel windows, lock choice, springs.
#include "Hero/GloamFeel.h"

#include "Hero/GloamLockOn.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamFeelTests
{
	FGloamLockChoice At(double X, double Y, int32 Rank = 0)
	{
		FGloamLockChoice Out;
		Out.At = FVector(X, Y, 90.0);
		Out.Rank = Rank;
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPressMemoryTest, "Gloamdelve.Feel.PressMemory",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPressMemoryTest::RunTest(const FString& Parameters)
{
	FGloamPressMemory Memory;
	TestTrue(TEXT("Empty at first"), !Memory.WantsDodge() && Memory.WantsSkill() == EGloamSpell::None);

	Memory.NoteSkill(EGloamSpell::GlassLance);
	Memory.Age(0.24f);
	TestTrue(TEXT("Kept for 0.24 s"), Memory.WantsSkill() == EGloamSpell::GlassLance);
	Memory.Age(0.02f);
	TestTrue(TEXT("Gone after 0.26 s"), Memory.WantsSkill() == EGloamSpell::None);

	Memory.NoteSkill(EGloamSpell::GlassLance);
	Memory.NoteDodge();
	TestTrue(TEXT("A newer dodge wins"), Memory.WantsDodge() && Memory.WantsSkill() == EGloamSpell::None);
	Memory.NoteSkill(EGloamSpell::TidalRing);
	TestTrue(TEXT("A newer skill wins"), !Memory.WantsDodge() && Memory.WantsSkill() == EGloamSpell::TidalRing);

	Memory.NoteSkill(EGloamSpell::Lodestar, 0.6f);
	Memory.Age(0.5f);
	TestTrue(TEXT("A press in a slow wind-up is kept longer"), Memory.WantsSkill() == EGloamSpell::Lodestar);
	Memory.Forget();
	Memory.Age(1.f);
	TestTrue(TEXT("Forgotten when it is used"), Memory.WantsSkill() == EGloamSpell::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCancelTest, "Gloamdelve.Feel.CancelWindows",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamCancelTest::RunTest(const FString& Parameters)
{
	FGloamCastClock Clock;
	TestTrue(TEXT("Nothing runs: all may start"), Clock.Allows(EGloamWish::Dodge) && Clock.Allows(EGloamWish::OtherSkill)
		&& Clock.Allows(EGloamWish::SameSkill) && Clock.Allows(EGloamWish::Walk));

	Clock.Start(0.2f, 0.5f);
	Clock.Time = 0.1f;
	TestTrue(TEXT("Wind-up"), Clock.Part() == EGloamCastPart::WindUp && !Clock.IsDue());
	TestTrue(TEXT("Only a dodge ends a wind-up"), Clock.Allows(EGloamWish::Dodge) && !Clock.Allows(EGloamWish::OtherSkill)
		&& !Clock.Allows(EGloamWish::SameSkill) && !Clock.Allows(EGloamWish::Walk));
	TestTrue(TEXT("Time to the opening"), FMath::IsNearlyEqual(Clock.UntilOpen(), 0.1f + GloamFeel::StrikeAfter, 0.001f));

	Clock.Time = 0.19f;
	TestTrue(TEXT("Just before the blow a dodge waits"), Clock.Part() == EGloamCastPart::Strike && !Clock.Allows(EGloamWish::Dodge));
	Clock.Time = 0.205f;
	TestTrue(TEXT("The blow is due"), Clock.IsDue());
	Clock.StruckAt = Clock.Time;
	TestTrue(TEXT("The blow itself is not canceled"), Clock.Part() == EGloamCastPart::Strike && !Clock.IsDue() && !Clock.Allows(EGloamWish::Dodge)
		&& !Clock.Allows(EGloamWish::OtherSkill) && !Clock.Allows(EGloamWish::Walk));

	Clock.Time = 0.25f;
	TestTrue(TEXT("Recovery"), Clock.Part() == EGloamCastPart::Recovery);
	TestTrue(TEXT("Dodge, other skills and walking end it"), Clock.Allows(EGloamWish::Dodge) && Clock.Allows(EGloamWish::OtherSkill)
		&& Clock.Allows(EGloamWish::Walk));
	TestFalse(TEXT("The same skill waits for its own end"), Clock.Allows(EGloamWish::SameSkill));
	Clock.Stop();
	TestTrue(TEXT("Over"), Clock.Allows(EGloamWish::SameSkill) && Clock.UntilOpen() <= 0.f);

	Clock.Start(0.3f, 0.1f);
	TestTrue(TEXT("The end is never before the blow"), Clock.End >= Clock.Lead);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamStopGateTest, "Gloamdelve.Feel.HitStop",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamStopGateTest::RunTest(const FString& Parameters)
{
	FGloamStopGate Gate;
	bool bHero = false;
	TestTrue(TEXT("The first victim holds, and the hero"), Gate.Ask(7, 0.03f, true, bHero) && bHero);
	TestTrue(TEXT("The second one of the same blow holds as well"), Gate.Ask(7, 0.03f, true, bHero));
	TestFalse(TEXT("But the hero only once"), bHero);
	Gate.Age(0.1f);
	TestFalse(TEXT("Another blow comes too early"), Gate.Ask(8, 0.03f, true, bHero));
	TestFalse(TEXT("And leaves the hero alone"), bHero);
	TestTrue(TEXT("A ring that still spreads is one blow"), Gate.Ask(7, 0.03f, true, bHero) && !bHero);
	TestTrue(TEXT("A greater blow may follow at once"), Gate.Ask(9, 0.06f, true, bHero) && bHero);
	Gate.Age(0.16f);
	TestTrue(TEXT("After the rest the next one counts, far away without the hero"), Gate.Ask(10, 0.03f, false, bHero) && !bHero);
	TestTrue(TEXT("A nearer victim of it takes the hero along"), Gate.Ask(10, 0.03f, true, bHero) && bHero);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLockChoiceTest, "Gloamdelve.LockOn.Choice",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamLockChoiceTest::RunTest(const FString& Parameters)
{
	using GloamFeelTests::At;
	const FVector Hero = FVector::ZeroVector;
	const FVector Ahead = FVector::ForwardVector;
	TArray<FGloamLockChoice> Foes;
	TestEqual(TEXT("Nobody there"), GloamLock::First(Foes, Hero, Ahead), static_cast<int32>(INDEX_NONE));

	Foes = { At(0.0, 300.0), At(500.0, 40.0), At(-200.0, 0.0) };
	TestEqual(TEXT("The nearest to the aim"), GloamLock::First(Foes, Hero, Ahead), 1);
	Foes.Add(At(-900.0, 200.0, 1));
	TestEqual(TEXT("An elite first, wherever it stands"), GloamLock::First(Foes, Hero, Ahead), 3);
	Foes.Add(At(-1300.0, 0.0, 2));
	TestEqual(TEXT("A boss before an elite"), GloamLock::First(Foes, Hero, Ahead), 4);

	Foes = { At(300.0, 0.0), At(900.0, 50.0), At(-150.0, 0.0), At(0.0, 200.0) };
	TestEqual(TEXT("A flick takes the near one that way"), GloamLock::Beside(Foes, Hero, Ahead), 0);
	TestEqual(TEXT("And back"), GloamLock::Beside(Foes, Hero, -Ahead), 2);
	TestEqual(TEXT("Nobody that way"), GloamLock::Beside(Foes, Hero, FVector(0.0, -1.0, 0.0)), static_cast<int32>(INDEX_NONE));

	TestEqual(TEXT("Next to the fallen one"), GloamLock::Next(Foes, FVector(-100.0, 0.0, 0.0), 700.f), 2);
	TestEqual(TEXT("Too far for the next"), GloamLock::Next(Foes, FVector(5000.0, 0.0, 0.0), 700.f), static_cast<int32>(INDEX_NONE));

	FGloamFlick Flick;
	TestFalse(TEXT("A light touch is no flick"), Flick.Step(FVector(0.4, 0.0, 0.0)));
	TestTrue(TEXT("Out to the side is one"), Flick.Step(FVector(0.9, 0.0, 0.0)));
	TestFalse(TEXT("Held out it does not repeat"), Flick.Step(FVector(1.0, 0.0, 0.0)));
	TestFalse(TEXT("Half way back is not enough"), Flick.Step(FVector(0.45, 0.0, 0.0)) || Flick.Step(FVector(0.9, 0.0, 0.0)));
	Flick.Step(FVector::ZeroVector);
	TestTrue(TEXT("After a rest it counts again"), Flick.Step(FVector(0.0, 0.8, 0.0)));
	Flick.Rest(FVector(0.0, 0.8, 0.0));
	TestFalse(TEXT("A stick that was out already does not count"), Flick.Step(FVector(0.0, 0.9, 0.0)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFeelNumbersTest, "Gloamdelve.Feel.Numbers",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamFeelNumbersTest::RunTest(const FString& Parameters)
{
	// Dv/dt = -(friction v + pull V): the time to stand still does not depend on the speed V.
	const float Stop = FMath::Loge(1.f + GloamFeel::StopFriction / GloamFeel::StopPull) / GloamFeel::StopFriction;
	TestTrue(TEXT("Stands within 0.12 s"), Stop <= 0.12f);
	TestTrue(TEXT("Runs within 0.10 s"), GloamFeel::StartSeconds <= 0.1f);

	// The spring goes to its goal without swinging past, at a slow and at a fast frame rate.
	for (const float Step : { 1.f / 144.f, 1.f / 20.f })
	{
		float Value = 90.f;
		float Rate = 0.f;
		float Lowest = Value;
		float Time = 0.f;
		for (; Time < 0.6f; Time += Step)
		{
			GloamFeel::Settle(Value, Rate, 0.f, Step, GloamFeel::FaceWalk);
			Lowest = FMath::Min(Lowest, Value);
		}
		TestTrue(TEXT("Arrives"), FMath::Abs(Value) < 0.1f);
		TestTrue(TEXT("Never past the goal"), Lowest > -0.01f);
	}

	// A full kick goes as far as KickLength and comes back.
	float Kick = 0.f;
	float KickRate = GloamFeel::KickLength * UE_EULERS_NUMBER / GloamFeel::KickPeak;
	float Furthest = 0.f;
	for (int32 Frame = 0; Frame < 500; ++Frame)
	{
		GloamFeel::Settle(Kick, KickRate, 0.f, 0.001f, 2.f * GloamFeel::KickPeak);
		Furthest = FMath::Max(Furthest, Kick);
	}
	TestTrue(TEXT("Kick length"), FMath::IsNearlyEqual(Furthest, GloamFeel::KickLength, 0.5f));
	TestTrue(TEXT("Kick returns"), FMath::Abs(Kick) < 0.5f);

	TestTrue(TEXT("Heavier blows weigh more"), GloamFeel::WeightOf(0.1f, false, false, false) < GloamFeel::WeightOf(0.1f, true, false, false)
		&& GloamFeel::WeightOf(0.1f, true, false, false) < GloamFeel::WeightOf(0.1f, true, true, true)
		&& GloamFeel::WeightOf(9.f, true, true, true) <= 1.f);

	TestFalse(TEXT("Ten foes are no crowd"), GloamFeel::StandsBack(false, 10, false));
	TestTrue(TEXT("Eleven are"), GloamFeel::StandsBack(false, 11, false));
	TestTrue(TEXT("It does not swing back at once"), GloamFeel::StandsBack(true, 9, false));
	TestFalse(TEXT("But it does later"), GloamFeel::StandsBack(true, 7, false));
	TestTrue(TEXT("Always at a boss"), GloamFeel::StandsBack(false, 1, true));
	return true;
}

#endif
