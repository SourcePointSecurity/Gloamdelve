// The rules of the player that plays by itself, without a world.
#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Dev/GloamPlayerHead.h"
#include "Dev/GloamPlayerRules.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerPlanTest, "Gloamdelve.Player.Plan", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerPlanTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerRules;
	FPlan Plan;
	FString Why;
	TestFalse(TEXT("Nobody asked"), ReadPlan(TEXT("-game -GloamTour=x"), Plan, Why));
	TestTrue(TEXT("and that is no mistake"), Why.IsEmpty());
	TestTrue(TEXT("All of them"), ReadPlan(TEXT("-game -GloamPlayer=all -windowed"), Plan, Why));
	TestEqual(TEXT("each class once"), Plan.Classes.Num(), GloamCount<EGloamHeroClass>());
	TestTrue(TEXT("Two with numbers"), ReadPlan(TEXT("-GloamPlayer=harrier,Wizard -GloamPlayerFloors=7 -GloamPlayerMinutes=12.5 -GloamPlayerFrom=20 -GloamPlayerSpeed=9 -GloamPlayerSkill=sharp"), Plan, Why));
	TestTrue(TEXT("in their order"), Plan.Classes.Num() == 2 && Plan.Classes[0] == EGloamHeroClass::Harrier && Plan.Classes[1] == EGloamHeroClass::Wizard);
	TestTrue(TEXT("numbers"), Plan.Floors == 7 && Plan.Minutes == 12.5f && Plan.From == 20 && Plan.Skill == ESkill::Sharp);
	TestEqual(TEXT("Never faster than the rules bear"), Plan.Speed, MostSpeed);
	TestFalse(TEXT("A wrong name"), ReadPlan(TEXT("-GloamPlayer=Knight"), Plan, Why));
	TestTrue(TEXT("is named"), Why.Contains(TEXT("Knight")));

	TestEqual(TEXT("A fast computer: as wished"), SpeedFor(3.f, 0.01f), 3.f);
	TestTrue(TEXT("A slow one: no longer steps than at 25 frames"), SpeedFor(4.f, 0.02f) * 0.02f <= LongestStep + 0.0001f);
	TestEqual(TEXT("Never slower than the world itself"), SpeedFor(4.f, 0.2f), 1.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerFrontierTest, "Gloamdelve.Player.Frontier", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerFrontierTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerRules;
	// Floor 2, seed 1234: the route between cells (18,29) and (16,34)
	// doubles back, crossing the cost boundary every few seconds.
	for (const bool bCurrentFirst : {false, true})
	{
		FFrontierChoice Choice;
		if (!bCurrentFirst) { TestTrue(TEXT("Take a provisional cell"), Choice.Offer(2400.0, false)); }
		TestTrue(TEXT("Keep the current cell through a detour"), Choice.Offer(3500.0, true));
		TestFalse(TEXT("A later nearer cell cannot redirect the route"), Choice.Offer(2200.0, false));
		TestFalse(TEXT("A nearby task may interrupt it"), Choice.Beats(3000.0));
		TestFalse(TEXT("A task wins a tie"), Choice.Beats(3500.0));
		TestTrue(TEXT("A distant task waits"), Choice.Beats(4200.0));
	}
	FFrontierChoice Fresh;
	TestFalse(TEXT("No cells offered leaves room for the hatch"), Fresh.Beats(TNumericLimits<double>::Max()));
	TestTrue(TEXT("A seen or shunned goal is no longer offered"), Fresh.Offer(4200.0, false));
	TestTrue(TEXT("Nearest eligible cell wins"), Fresh.Offer(2300.0, false));
	TestFalse(TEXT("Stable order at equal cost"), Fresh.Offer(2300.0, false));
	TestFalse(TEXT("Ignore more distant cells"), Fresh.Offer(3400.0, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerStuckTest, "Gloamdelve.Player.Stuck", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerStuckTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerRules;
	FWatch Watch;
	Watch.Begin();
	TArray<EHelp> Came;
	TArray<int32> When;
	for (int32 Second = 1; Second <= 85; ++Second) { if (const EHelp Now = Watch.Step(1.f); Now != EHelp::None) { Came.Add(Now); When.Add(Second); } }
	TestTrue(TEXT("Each help once, a stronger one each time"), Came.Num() == 3 && Came[0] == EHelp::Wander && Came[1] == EHelp::Carry && Came[2] == EHelp::NextFloor);
	TestTrue(TEXT("after 40, 60 and 80 seconds"), When.Num() == 3 && When[0] == 40 && When[1] == 60 && When[2] == 80);
	Watch.Moved();
	TestTrue(TEXT("Progress begins it anew"), Watch.Step(39.f) == EHelp::None && Watch.Step(2.f) == EHelp::Wander);

	FNearer Nearer;
	TestFalse(TEXT("A new goal is no progress"), Nearer.Note(TEXT("hatch"), 3000.f));
	TestTrue(TEXT("Nearer is"), Nearer.Note(TEXT("hatch"), 2800.f));
	TestFalse(TEXT("Away again is not"), Nearer.Note(TEXT("hatch"), 3000.f));
	TestFalse(TEXT("nor the same way once more"), Nearer.Note(TEXT("hatch"), 2790.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerTableTest, "Gloamdelve.Player.Table", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerTableTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerRules;
	TestEqual(TEXT("Plain"), Cell(TEXT("hatch")), FString(TEXT("hatch")));
	TestEqual(TEXT("A comma"), Cell(TEXT("a, b")), FString(TEXT("\"a, b\"")));
	TestEqual(TEXT("Marks and lines"), Cell(TEXT("say \"no\"\nnow")), FString(TEXT("\"say \"\"no\"\" now\"")));
	TestEqual(TEXT("A row"), Row({ TEXT("1"), TEXT(""), TEXT("x,y") }), FString(TEXT("1,,\"x,y\"")));
	TestEqual(TEXT("The same trouble with other numbers"), Kind(TEXT("Foe 12 at 3.5, 7 of 0x00FFab lost")), Kind(TEXT("Foe 7 at 12.25, 9 of 0x1 lost")));
	TestNotEqual(TEXT("Another trouble"), Kind(TEXT("No mesh A")), Kind(TEXT("No mesh B")));

	FFrames Frames;
	for (int32 Index = 0; Index < 990; ++Index) { Frames.Add(0.010f); }
	for (int32 Index = 0; Index < 10; ++Index) { Frames.Add(0.100f); }
	TestTrue(TEXT("Average"), FMath::IsNearlyEqual(Frames.Average(), 10.9f, 0.05f));
	TestTrue(TEXT("Ten slow ones in a thousand do not count as one in a hundred"), Frames.Slow() < 12.f);
	Frames.Add(0.100f);
	TestTrue(TEXT("eleven do"), Frames.Slow() > 99.f);
	TestTrue(TEXT("Worst"), FMath::IsNearlyEqual(Frames.Worst(), 100.f, 0.01f));

	FTally Tally;
	TestEqual(TEXT("Nothing yet"), Tally.Best(), FString(TEXT("-")));
	Tally.Found[GloamIndex(EGloamRarity::Storied)] = 1;
	Tally.Found[GloamIndex(EGloamRarity::Moonlit)] = 2;
	TestEqual(TEXT("By rank, not by number"), Tally.Best(), FString(TEXT("Storied")));
	Tally.Damage = 500.0;
	Tally.FightSeconds = 0.2f;
	TestEqual(TEXT("A blow in passing is no damage a second"), Tally.PerSecond(), 0.f);
	FTally Sum;
	Sum.Add(Tally);
	Sum.Add(Tally);
	TestEqual(TEXT("Added up"), Sum.Items(), 6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerPagesTest, "Gloamdelve.Player.Pages", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerPagesTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerRules;
	// Three rows of four, and a lone box out of every line.
	TArray<FGloamHot> Hots;
	for (int32 Index = 0; Index < 12; ++Index)
	{
		FGloamHot& One = Hots.AddDefaulted_GetRef();
		One.Id = 100 + Index;
		One.Box = One.Seen = FSlateRect(100.f + (Index % 4) * 100.f, 100.f + (Index / 4) * 100.f, 180.f + (Index % 4) * 100.f, 180.f + (Index / 4) * 100.f);
	}
	for (const FGloamHot& From : Hots)
	{
		for (const FGloamHot& To : Hots)
		{
			// Walk it as the player does: one press, look again.
			int32 Id = From.Id;
			for (int32 Press = 0; Press < 12 && Id != To.Id; ++Press)
			{
				const FGloamHot* Here = Hots.FindByPredicate([Id](const FGloamHot& One) { return One.Id == Id; });
				int32 Steps = 0;
				const EGloamKey Way = WayTo(Hots, Here->Box, Id, To.Id, Steps);
				if (Way == EGloamKey::None) { break; }
				Id = GloamNav::Pick(Hots, Here->Box, Id, Way);
			}
			TestEqual(TEXT("Every box is reached from every other"), Id, To.Id);
		}
	}
	int32 Steps = 0;
	TestTrue(TEXT("Nothing leads to a box that is not there"), WayTo(Hots, Hots[0].Box, 100, 999, Steps) == EGloamKey::None);
	TestTrue(TEXT("Nothing has to be pressed on the spot"), WayTo(Hots, Hots[0].Box, 100, 100, Steps) == EGloamKey::None && Steps == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerSightTest, "Gloamdelve.Player.Sight", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerSightTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerHead;
	constexpr float Frame = 1.f / 30.f;
	FHead Head;
	Head.Begin(GloamPlayerRules::ESkill::Sharp, 1234);
	FView View;
	FFoe& Foe = View.Foes.AddDefaulted_GetRef();
	Foe.Id = 27;
	Foe.At = FVector2D(450.0, 0.0);
	View.Round = FVector2D(0.0, -1.0);
	View.ChangeLine = ChangeLineFor(Foe.Id, View.Keeps, 1.f);
	FHands Hands = Head.Think(View, Frame);
	TestTrue(TEXT("A ranged hero usually backs away while firing"), Hands.Move.X < -0.9 && Hands.Held == 1u);

	View.ChangeLine = ChangeLineFor(Foe.Id, View.Keeps, ChangeLineAfter);
	Hands = Head.Think(View, Frame);
	TestTrue(TEXT("After missing, round the corner without lowering RT"), Hands.Move.Y < -0.9 && Hands.Aim.X > 0.99 && Hands.Held == 1u);
	Foe.bClear = false;
	Hands = Head.Think(View, Frame);
	TestTrue(TEXT("No firing while out of sight"), Hands.Move.Y < -0.9 && Hands.Held == 0u);
	Foe.bClear = true;
	Foe.At = FVector2D(200.0, 0.0);
	Hands = Head.Think(View, Frame);
	TestTrue(TEXT("Circle within reach until a hit lands"), FMath::Abs(Hands.Move.X) < 0.05 && FMath::Abs(Hands.Move.Y) > 0.6 && Hands.Held == 1u);
	View.ChangeLine = ChangeLineFor(Foe.Id, View.Keeps, 0.f);
	TestTrue(TEXT("A hit restores normal distance"), Head.Think(View, Frame).Move.X < -0.9);
	View.ChangeLine = ChangeLineFor(Foe.Id, View.Keeps, 6.f);
	Foe.Id = 28;
	Foe.At = FVector2D(-1300.0, 0.0);
	TestTrue(TEXT("Never follow the old waypoint for a new target"), Head.Think(View, Frame).Move.X < -0.9);
	TestTrue(TEXT("Melee stance is unchanged"), ChangeLineFor(Foe.Id, 50.f, 22.f) == 0u);
	TestTrue(TEXT("No foe, no recovery"), ChangeLineFor(0u, View.Keeps, 22.f) == 0u);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPlayerHeadTest, "Gloamdelve.Player.Head", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPlayerHeadTest::RunTest(const FString& Parameters)
{
	using namespace GloamPlayerHead;
	constexpr float Frame = 1.f / 60.f;
	const FMark Line{ FVector2D(0.0, 0.0), FVector2D(1000.0, 0.0), 50.f, true, 1.f };
	TestTrue(TEXT("Inside a line"), Depth(Line, FVector2D(500.0, 30.0)) > 0.f);
	TestTrue(TEXT("Beside a line"), Depth(Line, FVector2D(500.0, 200.0)) < 0.f);

	// A circle under the feet: whoever sees it stands still for a human moment and is outside before it lands.
	int32 Hit = 0;
	int32 TooSoon = 0;
	constexpr int32 Tries = 60;
	for (int32 Try = 0; Try < Tries; ++Try)
	{
		FHead Head;
		Head.Begin(GloamPlayerRules::ESkill::Sharp, Try + 1);
		FView View;
		View.bDodgeReady = true;
		float Left = 1.2f;
		for (float Time = 0.f; Left > 0.f; Time += Frame, Left -= Frame)
		{
			View.Marks.Reset();
			View.Marks.Add({ FVector2D::ZeroVector, FVector2D::ZeroVector, 220.f, false, Left });
			const FHands Hands = Head.Think(View, Frame);
			TooSoon += Time < 0.12f && !Hands.Move.IsNearlyZero() ? 1 : 0;
			View.Me += Hands.Move * View.Pace * Frame;
		}
		Hit += Depth({ FVector2D::ZeroVector, FVector2D::ZeroVector, 220.f, false, 0.f }, View.Me) > 0.f ? 1 : 0;
	}
	TestEqual(TEXT("Nobody moves before a person could"), TooSoon, 0);
	TestTrue(TEXT("Most get away, and not all"), Hit < Tries / 4);

	// Health is low: one bottle, not the whole belt.
	FHead Thirsty;
	Thirsty.Begin(GloamPlayerRules::ESkill::Fair, 5);
	FView Low;
	Low.Health = 0.2f;
	Low.Tonics = 4;
	int32 Drunk = 0;
	for (float Time = 0.f; Time < 1.2f; Time += Frame) { Drunk += Thirsty.Think(Low, Frame).bTonic ? 1 : 0; }
	TestEqual(TEXT("One tonic"), Drunk, 1);

	// A foe far away is walked up to and aimed at, and the skill that is ready is pressed and let go again.
	FHead Fighter;
	Fighter.Begin(GloamPlayerRules::ESkill::Fair, 9);
	FView Fight;
	FFoe& Foe = Fight.Foes.AddDefaulted_GetRef();
	Foe.Id = 7;
	Foe.At = FVector2D(2000.0, 0.0);
	FHands Hands = Fighter.Think(Fight, Frame);
	TestTrue(TEXT("Goes there"), Hands.Move.X > 0.9 && Hands.Target == 7u && Hands.Held == 0u);
	Foe.At = FVector2D(500.0, 0.0);
	Fight.Skill[2] = { EUse::Single, true, 700.f, false };
	int32 Down = 0;
	int32 Basic = 0;
	for (int32 Index = 0; Index < 60; ++Index)
	{
		Hands = Fighter.Think(Fight, Frame);
		Down += (Hands.Held & (1u << 3)) != 0 ? 1 : 0;
		Basic += (Hands.Held & 1u) != 0 ? 1 : 0;
		TestTrue(TEXT("Aims at it"), Hands.Aim.X > 0.95);
	}
	TestTrue(TEXT("The skill, now and then"), Down > 3 && Down < 40);
	TestTrue(TEXT("and the plain attack between"), Basic > 10);
	return true;
}

#endif
