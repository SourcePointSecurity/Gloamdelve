// Tests of the longer remarks of 6-F5. Those of before are in GloamCompanyTests.cpp and must still pass.
#include "Rules/GloamNoticeTalk.h"

#include "Misc/AutomationTest.h"
#include "Rules/GloamTrust.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamNoticeTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using EWho = EGloamCompanion;

	FGloamHeroSave Friends()
	{
		FGloamHeroSave Out;
		Out.HeroSeed = 77;
		for (int32 Index = 1; Index <= 5; ++Index) { Out.Companions.FindOrAdd(static_cast<EWho>(Index)).bKnown = true; }
		return Out;
	}
	bool Knows(FName Subject) { return GloamNotice::Subjects().Contains(Subject); }
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNoticeWordsTest, "Gloamdelve.Notices.Words", GloamNoticeTestsLocal::Flags)
bool FGloamNoticeWordsTest::RunTest(const FString& Parameters)
{
	using namespace GloamNoticeTestsLocal;
	const TArray<FName>& All = GloamNotice::Subjects();
	TestTrue(TEXT("At least a hundred and fifty subjects"), All.Num() >= 150);
	TSet<FName> Once;
	for (const FName Each : All) { TestFalse(*(FString(TEXT("Only once: ")) + Each.ToString()), Once.Contains(Each)); Once.Add(Each); }
	// The thirty of before stand where they stood: the older tests and Always count on it.
	TestTrue(TEXT("Always1 is the tenth"), All[GloamNotice::FirstAlways()] == FName(TEXT("Always1")));
	TestTrue(TEXT("Answer is the thirtieth"), All[29] == FName(TEXT("Answer")));
	TSet<FString> Said;
	for (int32 Index = 1; Index <= GloamIndex(EWho::Young); ++Index)
	{
		const TArray<FText>& Lines = GloamNotice::Lines(static_cast<EWho>(Index));
		TestEqual(TEXT("A line for each subject"), Lines.Num(), All.Num());
		for (const FText& Line : Lines)
		{
			const FString Text = Line.ToString();
			TestFalse(*(FString(TEXT("Nobody says what somebody else says: ")) + Text), Said.Contains(Text));
			Said.Add(Text);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNoticeWhatTest, "Gloamdelve.Notices.What", GloamNoticeTestsLocal::Flags)
bool FGloamNoticeWhatTest::RunTest(const FString& Parameters)
{
	using namespace GloamNoticeTestsLocal;
	using namespace GloamNotice;
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		const FName Land = OfPlace(static_cast<EGloamBiome>(Index));
		TestTrue(*FString::Printf(TEXT("Land %d has a word"), Index), Knows(Land));
	}
	for (const TCHAR* Middle : { TEXT("Whale"), TEXT("BookTowers"), TEXT("Colonnade"), TEXT("SaltMill"), TEXT("RootStair") }) { TestTrue(Middle, Knows(OfRoom(FName(Middle)))); }
	TestTrue(TEXT("A room nobody knows has none"), OfRoom(TEXT("NoSuchRoom")).IsNone() && OfRoom(FName()).IsNone());
	TestTrue(TEXT("A habit and a scar"), Knows(OfHabit(TEXT("Packrat"))) && Knows(OfScar(TEXT("TornEar"))) && OfHabit(FName()).IsNone());

	FGloamFloorInfo Info;
	Info.Floor = 12;
	TestEqual(TEXT("A plain floor has none"), OfFloor(Info).Num(), 0);
	Info.bBossFloor = true;
	Info.Below.Weather = EGloamWeather::Fog;
	Info.Omens = { EGloamOmen::LongNight, EGloamOmen::IronShoal };
	const TArray<FName> Floor = OfFloor(Info);
	TestEqual(TEXT("Boss, fog, dark and an omen"), Floor.Num(), 4);
	for (const FName Each : Floor) { TestTrue(*Each.ToString(), Knows(Each)); }

	FSaid Said;
	TestTrue(TEXT("Only words"), OfAnswer(Said) == FName(TEXT("Answer")));
	Said.bLater = true;
	TestTrue(TEXT("Something may come of it"), OfAnswer(Said) == FName(TEXT("Answer.Later")));
	Said.bKind = Said.bGains = Said.bTrade = true;
	Said.Filings = 40;
	TestTrue(TEXT("What it cost goes before what it brought"), OfAnswer(Said) == FName(TEXT("Answer.Paid")));
	Said.bFight = true;
	TestTrue(TEXT("A fight goes before all"), OfAnswer(Said) == FName(TEXT("Answer.Fight")));
	for (const TCHAR* Each : { TEXT("Answer.Paid"), TEXT("Answer.Fight"), TEXT("Answer.Gave"), TEXT("Answer.Blood"), TEXT("Answer.Trade"), TEXT("Answer.Took"), TEXT("Answer.Kind"), TEXT("Answer.Later"), TEXT("Floor.War"), TEXT("Floor.Trail") })
	{
		TestTrue(Each, Knows(FName(Each)));
	}

	GloamStoryCore::FStory Story;
	Story.Answers.resize(1);
	GloamStoryCore::FOffer Offer;
	Offer.Tonics = 1;
	TestTrue(TEXT("A tonic given away"), OfStory(&Story, &Offer) == FName(TEXT("Answer.Gave")));
	TestTrue(TEXT("No story, no harm"), OfStory(nullptr, &Offer) == FName(TEXT("Answer")));
	Offer.Answer = 5;
	TestTrue(TEXT("An answer that is not there"), OfStory(&Story, &Offer) == FName(TEXT("Answer")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamNoticeTurnsTest, "Gloamdelve.Notices.Turns", GloamNoticeTestsLocal::Flags)
bool FGloamNoticeTurnsTest::RunTest(const FString& Parameters)
{
	using namespace GloamNoticeTestsLocal;
	using namespace GloamNotice;
	FNow Here;
	Here.Hold({ FName(TEXT("Room.Whale")), FName(TEXT("Floor.Fog")) });
	Here.Add(TEXT("Chest"));
	Here.Hold({ FName(TEXT("Room.Maze")), FName(TEXT("Floor.Fog")) });
	TestTrue(TEXT("The room goes with its room, the deed stays"), !Here.Fresh.Contains(TEXT("Room.Whale")) && Here.Fresh.Contains(TEXT("Room.Maze")) && Here.Fresh.Contains(TEXT("Floor.Fog")) && Here.Fresh.Contains(TEXT("Chest")));
	Here.Step(1000.f);
	TestEqual(TEXT("What is held does not grow old"), Here.Fresh.Num(), 2);

	// A long way down with one friend: nothing twice before all others that had their moment, and what was done goes first.
	FGloamHeroSave Save = Friends();
	FRandomStream Rng(9);
	Here.Add(OfHabit(TEXT("Packrat")), true);
	Here.Add(TEXT("Answer.Paid"));
	TArray<int32> Said = { Pick(Save, EWho::Isolt, Here, Rng) };
	TestTrue(TEXT("The answer goes before the room"), Subjects()[Said[0]] == FName(TEXT("Answer.Paid")));
	for (int32 Count = 0; Count < Always + 3; ++Count)
	{
		const int32 Index = Pick(Save, EWho::Isolt, Here, Rng);
		TestTrue(TEXT("Somebody has something to say"), Index != INDEX_NONE);
		TestFalse(TEXT("None twice"), Said.Contains(Index));
		Said.Add(Index);
	}
	// Then from the beginning, but the newest are still in everybody's ear.
	const int32 Again = Said.Find(Pick(Save, EWho::Isolt, Here, Rng));
	TestTrue(TEXT("Then from the beginning"), Again != INDEX_NONE);
	TestTrue(TEXT("And none of the newest"), Again < Said.Num() - FMath::Min(8, Said.Num() / 2));
	return true;
}

#endif
