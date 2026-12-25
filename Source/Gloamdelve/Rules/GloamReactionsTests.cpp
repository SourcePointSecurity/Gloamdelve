// Checks of the reacting elements that need no world: Gloamdelve.Trial.Reactions.*
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamReactions.h"
#include "Foes/GloamFoeTools.h"

namespace GloamReactionsTestLocal
{
	GloamReactions::FNode Body(double X, double Y)
	{
		GloamReactions::FNode Node;
		Node.At = FVector2D(X, Y);
		Node.bBody = true;
		return Node;
	}

	GloamReactions::FNode Cell(int32 X, int32 Y)
	{
		GloamReactions::FNode Node;
		Node.At = FVector2D(X * GloamConst::CellSize, Y * GloamConst::CellSize);
		Node.Half = GloamConst::CellSize * 0.5f;
		return Node;
	}

	GloamReactions::FNode Puddle(double X, double Y, float Radius)
	{
		GloamReactions::FNode Node;
		Node.At = FVector2D(X, Y);
		Node.Round = Radius;
		return Node;
	}

	const GloamReactions::FRow& ShockRow() { return GloamReactions::RowOf(EGloamReaction::Shock); }

	TArray<GloamReactions::FStep> Run(const TArray<GloamReactions::FNode>& Nodes)
	{
		return GloamReactions::Spread(Nodes, 0, ShockRow(), [](int32, int32) { return true; });
	}

	bool Reaches(const TArray<GloamReactions::FStep>& Way, int32 Node)
	{
		return Way.ContainsByPredicate([Node](const GloamReactions::FStep& Step) { return Step.Node == Node; });
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialReactionRowsTest, "Gloamdelve.Trial.Reactions.Rows",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialReactionRowsTest::RunTest(const FString& Parameters)
{
	using namespace GloamReactions;
	const FRow& Shock = RowOf(EGloamReaction::Shock);
	const FRow& Steam = RowOf(EGloamReaction::Steam);
	const FRow& Explosion = RowOf(EGloamReaction::Explosion);
	TestEqual(TEXT("There are three rows"), Table().Num(), 3);
	TestTrue(TEXT("Volt on wet is a shock"), Answers(Shock, EGloamElement::Volt, Wet, true));
	TestTrue(TEXT("Also when it is chilled as well, as brine leaves it"), Answers(Shock, EGloamElement::Volt, Wet | Chilled, true));
	TestTrue(TEXT("The arcs of a coil post are ticks, and count"), Answers(Shock, EGloamElement::Volt, Wet, false));
	TestFalse(TEXT("Volt on a dry foe is not"), Answers(Shock, EGloamElement::Volt, Dry, true));
	TestFalse(TEXT("Ember on wet is not"), Answers(Shock, EGloamElement::Ember, Wet, true));
	TestTrue(TEXT("Ember on chilled is steam"), Answers(Steam, EGloamElement::Ember, Chilled, true));
	TestFalse(TEXT("Burning on is not a blow of ember"), Answers(Steam, EGloamElement::Ember, Chilled, false));
	TestTrue(TEXT("Volt on scorched is an explosion"), Answers(Explosion, EGloamElement::Volt, Scorched, true));
	TestTrue(TEXT("At most 24 jumps"), Shock.MostJumps > 0 && Shock.MostJumps <= 24);
	TestTrue(TEXT("At most one shock a second"), Shock.Rest >= 1.f);
	TestTrue(TEXT("The steps can be seen"), Shock.StepSeconds >= 0.05f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialReactionSpreadTest, "Gloamdelve.Trial.Reactions.Spread",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialReactionSpreadTest::RunTest(const FString& Parameters)
{
	using namespace GloamReactions;
	using namespace GloamReactionsTestLocal;

	// Foes in a row, each one leap from the next.
	const TArray<FNode> Line = { Body(0, 0), Body(300, 0), Body(600, 0), Body(900, 0) };
	const TArray<FStep> Along = Run(Line);
	TestEqual(TEXT("Everybody in the row, each once"), Along.Num(), 4);
	for (int32 Index = 1; Index < Along.Num(); ++Index)
	{
		TestEqual(TEXT("One step after the other"), Along[Index].Step, Index);
		TestEqual(TEXT("Each from the one before"), Along[Index].From, Index - 1);
		TestTrue(TEXT("Weaker every time"), Along[Index].Strength < Along[Index - 1].Strength);
	}
	TestEqual(TEXT("A gap that is too wide ends it"), Run({ Body(0, 0), Body(300, 0), Body(1200, 0) }).Num(), 2);
	TestEqual(TEXT("Nobody near: only the start"), Run({ Body(0, 0), Cell(0, 0), Cell(1, 0) }).Num(), 1);

	// Water carries it to somebody no leap would reach.
	const TArray<FNode> Pool = { Body(0, 0), Body(1200, 0), Cell(0, 0), Cell(1, 0), Cell(2, 0), Cell(3, 0) };
	TestTrue(TEXT("Through four cells of water"), Reaches(Run(Pool), 1));
	TestFalse(TEXT("Not without them"), Reaches(Run({ Body(0, 0), Body(1200, 0) }), 1));
	TestFalse(TEXT("Not over the corner of two cells"), Links(Cell(0, 0), Cell(1, 1), ShockRow()));
	TestFalse(TEXT("Not over a dry cell"), Links(Cell(0, 0), Cell(2, 0), ShockRow()));

	// Puddles.
	TestTrue(TEXT("From puddle to puddle"), Reaches(Run({ Body(0, 0), Body(1100, 0), Puddle(200, 0, 300.f), Puddle(850, 0, 300.f) }), 1));
	TestFalse(TEXT("Not when they lie too far apart"), Links(Puddle(0, 0, 200.f), Puddle(700, 0, 200.f), ShockRow()));
	TestTrue(TEXT("A puddle beside water"), Links(Cell(0, 0), Puddle(500, 0, 200.f), ShockRow()));
	TestTrue(TEXT("The nearest point of a puddle lies on its edge"), Nearest(Puddle(0, 0, 200.f), FVector2D(500, 0)).Equals(FVector2D(200, 0), 0.1));
	TestTrue(TEXT("And of a cell on its side"), Nearest(Cell(0, 0), FVector2D(900, 50)).Equals(FVector2D(200, 50), 0.1));

	// A wall between the first two sends it the long way round.
	const TArray<FNode> Corner = { Body(0, 0), Body(400, 0), Body(200, 300) };
	const TArray<FStep> Round = Spread(Corner, 0, ShockRow(), [](int32 A, int32 B) { return A + B != 1; });
	const FStep* Second = Round.FindByPredicate([](const FStep& Step) { return Step.Node == 1; });
	TestTrue(TEXT("Round the wall in two steps"), Second && Second->Step == 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialReactionLimitTest, "Gloamdelve.Trial.Reactions.Limit",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialReactionLimitTest::RunTest(const FString& Parameters)
{
	using namespace GloamReactions;
	using namespace GloamReactionsTestLocal;

	// Sixty foes on a flooded floor.
	TArray<FNode> Nodes;
	for (int32 Index = 0; Index < 60; ++Index) { Nodes.Add(Body((Index % 10) * 150.0, (Index / 10) * 150.0)); }
	for (int32 Y = -3; Y <= 3; ++Y)
	{
		for (int32 X = -3; X <= 3; ++X) { Nodes.Add(Cell(X, Y)); }
	}
	const TArray<FStep> Way = Run(Nodes);
	TestEqual(TEXT("All jumps are used, and no more"), Way.Num() - 1, ShockRow().MostJumps);
	TSet<int32> Once;
	for (int32 Index = 0; Index < Way.Num(); ++Index)
	{
		bool bKnown = false;
		Once.Add(Way[Index].Node, &bKnown);
		TestFalse(TEXT("Nothing twice"), bKnown);
		if (Index == 0) { continue; }
		TestTrue(TEXT("The one before comes before"), Way[Index].From >= 0 && Way[Index].From < Index);
		TestTrue(TEXT("In the order of the steps"), Way[Index].Step >= Way[Index - 1].Step);
		TestTrue(TEXT("Never stronger, never nothing"), Way[Index].Strength <= Way[Way[Index].From].Strength && Way[Index].Strength >= ShockRow().Weakest);
	}

	// Much water and one foe: the way to it counts, and only a few cells light up beside it.
	TArray<FNode> Lake = { Body(0, 0), Body(1200, 0) };
	for (int32 Y = -4; Y <= 4; ++Y)
	{
		for (int32 X = -4; X <= 4; ++X) { Lake.Add(Cell(X, Y)); }
	}
	const TArray<FStep> Across = Run(Lake);
	TestTrue(TEXT("The foe across the lake"), Reaches(Across, 1));
	int32 Length = 0;
	for (int32 Up = Across.IndexOfByPredicate([](const FStep& Step) { return Step.Node == 1; }); Up > 0; Up = Across[Up].From) { ++Length; }
	TestTrue(TEXT("Few idle rings"), Across.Num() - 1 - Length <= ShockRow().MostIdle);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTrialReactionFairTest, "Gloamdelve.Trial.Reactions.Fair",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamTrialReactionFairTest::RunTest(const FString& Parameters)
{
	using namespace GloamReactions;
	const FRow& Shock = RowOf(EGloamReaction::Shock);
	// The mark counts the middle of the hero, and it is under him: the whole radius is the way out.
	TestTrue(TEXT("Out of live water at 500 cm/s, half a second after the mark"), GloamFair::Needs(LiveRadius) <= LiveWarning);
	constexpr float Chill = 0.65f;              // of full speed: AGloamCreature takes 0.35 away
	TestTrue(TEXT("Chilled as well"), GloamFair::FairReaction + LiveRadius / (GloamFair::WalkSpeed * Chill) <= LiveWarning);
	TestTrue(TEXT("Never two marks at once"), LiveRest > LiveWarning + 0.6f && Shock.StepSeconds > 0.f);
	return true;
}

#endif
