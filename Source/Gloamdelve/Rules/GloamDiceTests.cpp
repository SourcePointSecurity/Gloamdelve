#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamDice.h"

namespace GloamDiceTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using GloamDice::EWho;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDiceNumbersTest, "Gloamdelve.Dice.EveryThingRollsForItself", GloamDiceTestsLocal::Flags)
bool FGloamDiceNumbersTest::RunTest(const FString& Parameters)
{
	using namespace GloamDiceTestsLocal;
	// Things of one kind on one floor never share a number.
	TSet<int32> Seen;
	bool bTwice = false;
	for (int32 Which = -2000; Which < 2000; ++Which) { bool bHad = false; Seen.Add(GloamDice::Number(77, EWho::Foe, Which), &bHad); bTwice |= bHad; }
	TestFalse(TEXT("No two foes of a floor have the same dice"), bTwice);

	// Neighbours have nothing in common: neighbouring seeds of a plain FRandomStream give nearly the same first roll.
	double Near = 0.0;
	double NearPlain = 0.0;
	double Mean = 0.0;
	constexpr int32 Count = 20000;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const double A = GloamDice::Stream(Index, EWho::Chest).FRand();
		const double B = GloamDice::Stream(Index + 1, EWho::Chest).FRand();
		Mean += A / Count;
		Near += (A - 0.5) * (B - 0.5) * 12.0 / Count;
		NearPlain += (FRandomStream(Index).FRand() - 0.5) * (FRandomStream(Index + 1).FRand() - 0.5) * 12.0 / Count;
	}
	AddInfo(FString::Printf(TEXT("Neighboring floors: %.4f alike with GloamDice, %.4f with a bare seed. Mean roll %.4f"), Near, NearPlain, Mean));
	TestTrue(TEXT("Rolls are fair"), FMath::Abs(Mean - 0.5) < 0.01);
	TestTrue(TEXT("Neighbors do not follow each other"), FMath::Abs(Near) < 0.03);

	// Numbers and decks.
	bool bBack = true;
	bool bHands = true;
	for (int32 Index = 0; Index < 50000; ++Index)
	{
		const uint32 Value = static_cast<uint32>(Index) * 2654435761u + 12345u;
		bBack &= GloamDice::Unstir(GloamDice::Stir(Value)) == Value;
		uint32 Deck = 0;
		int32 Hand = 0;
		GloamDice::DeckOf(GloamDice::FloorNumber(Value / 8u, Index), Deck, Hand);
		bHands &= Deck == Value / 8u && Hand == Index % GloamDice::Hands;
	}
	TestTrue(TEXT("Stirring can be undone"), bBack);
	TestTrue(TEXT("A floor number knows its deck and its hand"), bHands);
	TestTrue(TEXT("No floor has the number 0"), GloamDice::FloorNumber(0u, 0) != 0);

	int32 Dealt[16] = {};
	bool bApart = true;
	for (int32 Deck = 1; Deck <= 4000; ++Deck)          // the first hand of deck 0 would be the number 0, and is another one
	{
		uint32 Had = 0;
		for (int32 Hand = 0; Hand < GloamDice::Hands; ++Hand)
		{
			const int32 Row = GloamDice::Deal(GloamDice::FloorNumber(static_cast<uint32>(Deck), Hand), EWho::Past, 16);
			bApart &= (Had >> Row & 1u) == 0;
			Had |= 1u << Row;
			++Dealt[Row];
		}
	}
	int32 Least = MAX_int32;
	int32 Most = 0;
	for (const int32 One : Dealt) { Least = FMath::Min(Least, One); Most = FMath::Max(Most, One); }
	TestTrue(TEXT("The hands of a deck hold different cards"), bApart);
	TestTrue(TEXT("Every card is dealt about as often"), Least > 1800 && Most < 2200);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDiceTurnTest, "Gloamdelve.Dice.TurnsDoNotDisturbEachOther", GloamDiceTestsLocal::Flags)
bool FGloamDiceTurnTest::RunTest(const FString& Parameters)
{
	using namespace GloamDiceTestsLocal;
	GloamDice::FCup Cup;
	FRandomStream Loot(1);
	FRandomStream Event(2);
	const auto Open = [&](int32 Chest)
	{
		GloamDice::FTurn Turn(Cup, Loot, Event, EWho::Chest, Chest);
		int32 Print = 0;
		for (int32 Roll = 0; Roll <= Chest % 5; ++Roll) { Print = Print * 31 + Loot.RandHelper(1000) + Event.RandHelper(1000); }
		{
			// A foe jumps out in the middle of it, and rolls as often as it likes.
			GloamDice::FTurn Inner(Cup, Loot, Event, EWho::Foe, Cup.NextBorn());
			for (int32 Roll = 0; Roll < Chest; ++Roll) { Loot.FRand(); }
		}
		return Print * 31 + Loot.RandHelper(1000);
	};
	Cup.Fill(4711);
	TArray<int32> First;
	for (int32 Chest = 0; Chest < 20; ++Chest) { First.Add(Open(Chest)); }
	TestEqual(TEXT("The stream of the floor comes back as it was"), Loot.GetCurrentSeed(), 1);
	TestFalse(TEXT("No turn is left open"), Cup.InTurn());
	Cup.Fill(4711);
	bool bSame = true;
	for (int32 Chest = 19; Chest >= 0; --Chest) { bSame &= Open(Chest) == First[Chest]; }
	TestTrue(TEXT("Chests opened the other way round hold the same"), bSame);

	// Somebody who does not say who he is.
	const auto Drop = [&](int32 Cell) { GloamDice::FTurn Turn(Cup, Loot, Event, Cell); return Loot.RandHelper(1000000); };
	Cup.Fill(4711);
	const int32 A = Drop(10);
	const int32 B = Drop(11);
	const int32 Again = Drop(10);
	TestTrue(TEXT("A second time in one place is another roll"), A != Again && A != B);
	Cup.Fill(4711);
	TestEqual(TEXT("The other place first changes nothing, 11"), Drop(11), B);
	TestEqual(TEXT("The other place first changes nothing, 10"), Drop(10), A);
	{
		GloamDice::FTurn Turn(Cup, Loot, Event, EWho::Chest, 3);
		const int32 Before = Loot.GetCurrentSeed();
		{ GloamDice::FTurn Inner(Cup, Loot, Event, 10); }
		TestEqual(TEXT("Inside a turn the door does nothing"), Loot.GetCurrentSeed(), Before);
	}

	// Foes born during play.
	TSet<int32> Born;
	for (int32 Wave = 0; Wave < 50; ++Wave)
	{
		GloamDice::FTurn Turn(Cup, Loot, Event, EWho::Event, 0, Wave);
		for (int32 Foe = 0; Foe < 8; ++Foe) { Born.Add(Cup.NextBorn()); }
	}
	TestEqual(TEXT("Every one has a number of its own"), Born.Num(), 400);
	bool bBelow = true;
	for (const int32 One : Born) { bBelow &= One < 0; }
	TestTrue(TEXT("None of them is one of the queue"), bBelow);

	// A save in the middle of the floor.
	const TArray<int32> Kept = Cup.Pack();
	const int32 Next = Drop(10);
	GloamDice::FCup Other;
	TestTrue(TEXT("The cup can be read back"), Other.Unpack(4711, Kept));
	{ GloamDice::FTurn Turn(Other, Loot, Event, 10); TestEqual(TEXT("Loading again rolls the same"), Loot.RandHelper(1000000), Next); }
	TestFalse(TEXT("Rubbish is refused"), Other.Unpack(4711, { 1, 2 }));
	return true;
}

#endif
