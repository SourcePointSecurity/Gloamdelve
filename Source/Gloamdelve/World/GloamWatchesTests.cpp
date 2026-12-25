// Automation tests of the watches (5-F2) and of the harbour by the hour (5-H3). They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Watches; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamBelow.h"
#include "World/GloamFolkOfMooring.h"
#include "World/GloamWatches.h"

namespace GloamWatchesTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	// One room of 24 by 24 with walls round it.
	FGloamFloorInfo Room()
	{
		FGloamFloorInfo Info;
		Info.Floor = 7;
		Info.Width = Info.Height = 26;
		Info.Cells.Init(EGloamCell::Blocked, Info.Width * Info.Height);
		for (int32 Y = 1; Y < 25; ++Y) { for (int32 X = 1; X < 25; ++X) { Info.Cells[Info.ToIndex(FIntPoint(X, Y))] = EGloamCell::Room; } }
		Info.Start = FIntPoint(2, 2);
		Info.Exit = FIntPoint(23, 23);
		return Info;
	}

	TArray<bool> Pond(const FGloamFloorInfo& Info, const FIntPoint& From, int32 Size)
	{
		TArray<bool> Wet;
		Wet.Init(false, Info.Width * Info.Height);
		for (int32 Y = 0; Y < Size; ++Y) { for (int32 X = 0; X < Size; ++X) { Wet[Info.ToIndex(From + FIntPoint(X, Y))] = true; } }
		return Wet;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatchesTideTest, "Gloamdelve.Watches.Tide", GloamWatchesTestsLocal::Flags)
bool FGloamWatchesTideTest::RunTest(const FString& Parameters)
{
	using namespace GloamWatchesTestsLocal;
	const FGloamFloorInfo Info = Room();
	const TArray<bool> Wet = Pond(Info, FIntPoint(10, 10), 3);
	const TArray<FIntPoint> Cells = GloamWatches::TideCells(Info, Wet, 77);
	TestTrue(TEXT("The same number, the same shore"), Cells == GloamWatches::TideCells(Info, Wet, 77));
	TestTrue(TEXT("All round the pond, and more"), Cells.Num() > 12);
	TSet<FIntPoint> Once;
	for (const FIntPoint& Cell : Cells)
	{
		TestTrue(TEXT("Only open cells"), Info.IsOpen(Cell));
		TestFalse(TEXT("None that is wet already"), Wet[Info.ToIndex(Cell)]);
		Once.Add(Cell);
	}
	TestEqual(TEXT("Each only once"), Once.Num(), Cells.Num());
	TestTrue(TEXT("Never too many"), GloamWatches::TideCells(Info, Pond(Info, FIntPoint(2, 2), 21), 3).Num() <= GloamWatches::MostTideCells);
	TArray<bool> Dry;
	Dry.Init(false, Wet.Num());
	TestEqual(TEXT("No water, no tide"), GloamWatches::TideCells(Info, Dry, 77).Num(), 0);
	TestEqual(TEXT("A list that does not fit"), GloamWatches::TideCells(Info, TArray<bool>(), 77).Num(), 0);
	TestTrue(TEXT("High in the Rising and the Dark"), GloamWatches::HasTide(EGloamWatch::Rising) && GloamWatches::HasTide(EGloamWatch::Dark));
	TestFalse(TEXT("and gone in the Ebb"), GloamWatches::HasTide(EGloamWatch::Ebb));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatchesBareTest, "Gloamdelve.Watches.Bare", GloamWatchesTestsLocal::Flags)
bool FGloamWatchesBareTest::RunTest(const FString& Parameters)
{
	using namespace GloamWatchesTestsLocal;
	const FGloamFloorInfo Info = Room();
	const TArray<bool> Wet = Pond(Info, FIntPoint(6, 14), 5);
	const auto All = [](const FIntPoint&) { return true; };
	const auto Nowhere = [](const FIntPoint&) { return false; };
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		const TArray<FIntPoint> Cells = GloamWatches::BareCells(Info, Wet, Seed, All);
		if (Cells != GloamWatches::BareCells(Info, Wet, Seed, All)) { AddError(TEXT("The same number gives the same places")); return false; }
		if (Cells.Num() < GloamWatches::MostBare - 1 || Cells.Num() > GloamWatches::MostBare) { AddError(FString::Printf(TEXT("%d places with number %d"), Cells.Num(), Seed)); return false; }
		if (!Wet[Info.ToIndex(Cells[0])]) { AddError(TEXT("The first one lies where the water was")); return false; }
		for (const FIntPoint& Cell : Cells) { if (!Info.IsOpen(Cell) || Cell == Info.Start || Cell == Info.Exit) { AddError(TEXT("A place that cannot be")); return false; } }
	}
	TestEqual(TEXT("Nowhere to stand, nothing to find"), GloamWatches::BareCells(Info, Wet, 5, Nowhere).Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatchesRulesTest, "Gloamdelve.Watches.Rules", GloamWatchesTestsLocal::Flags)
bool FGloamWatchesRulesTest::RunTest(const FString& Parameters)
{
	using namespace GloamWatchesTestsLocal;
	FGloamFloorInfo Info = Room();
	TestEqual(TEXT("Sixty of a hundred in the Dark"), GloamWatches::LampShare(EGloamWatch::Dark, Info), GloamWatches::DarkLamps);
	TestEqual(TEXT("All of it otherwise"), GloamWatches::LampShare(EGloamWatch::Rising, Info), 1.f);
	Info.Event = EGloamEvent::Lampfail;
	TestTrue(TEXT("Not twice dark where the lamps fail"), GloamWatches::LampShare(EGloamWatch::Dark, Info) > GloamWatches::DarkLamps);
	Info.Event = EGloamEvent::None;
	Info.bBossFloor = true;
	TestEqual(TEXT("A boss is seen at every hour"), GloamWatches::LampShare(EGloamWatch::Dark, Info), 1.f);
	Info.bBossFloor = false;

	TestEqual(TEXT("Luck from foes"), GloamWatches::LuckOf(EGloamWatch::Dark, GloamFinds::EGiver::Foe), GloamWatches::DarkLuck);
	TestEqual(TEXT("not from chests"), GloamWatches::LuckOf(EGloamWatch::Dark, GloamFinds::EGiver::Chest), 0.f);
	TestEqual(TEXT("and at no other hour"), GloamWatches::LuckOf(EGloamWatch::Ebb, GloamFinds::EGiver::Foe), 0.f);
	GloamFinds::FLoad Load;
	Load.Luck = 0.2f;
	GloamFinds::FGiver Giver;
	Giver.Kind = GloamFinds::EGiver::Elite;
	Info.Below.Watch = EGloamWatch::Dark;
	{
		const GloamWatches::FNight Night(Load, Giver, Info);
		TestEqual(TEXT("More while something is given"), Load.Luck, 0.2f + GloamWatches::DarkLuck, 0.0001f);
	}
	TestEqual(TEXT("and exactly as before afterwards"), Load.Luck, 0.2f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatchesGuestsTest, "Gloamdelve.Watches.Guests", GloamWatchesTestsLocal::Flags)
bool FGloamWatchesGuestsTest::RunTest(const FString& Parameters)
{
	int32 Regions = 0;
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		const EGloamBiome Biome = static_cast<EGloamBiome>(Index);
		TestEqual(TEXT("Nobody new in the Still"), GloamWatches::GuestsOf(EGloamWatch::Still, 30, Biome).Num(), 0);
		TestEqual(TEXT("nor in the Ebb"), GloamWatches::GuestsOf(EGloamWatch::Ebb, 30, Biome).Num(), 0);
		for (const EGloamWatch Watch : { EGloamWatch::Rising, EGloamWatch::Dark })
		{
			const TArray<EGloamFoeKind> Kinds = GloamWatches::GuestsOf(Watch, 30, Biome);
			Regions += Kinds.Num() > 0 ? 1 : 0;
			if (Kinds.Num() == 0) { AddInfo(FString::Printf(TEXT("Nobody comes to %s in %s"), *GloamRules::BiomeName(Biome).ToString(), *GloamBelow::Name(Watch).ToString())); }
			for (const EGloamFoeKind Kind : Kinds)
			{
				TestFalse(TEXT("No boss comes for a visit"), GloamRules::Foe(Kind).bBoss);
				TestTrue(TEXT("Nobody before his floor"), GloamRules::Foe(Kind).MinFloor <= 30);
			}
		}
	}
	TestTrue(TEXT("Somebody comes nearly everywhere"), Regions >= GloamCount<EGloamBiome>());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatchesHarbourTest, "Gloamdelve.Watches.Harbour", GloamWatchesTestsLocal::Flags)
bool FGloamWatchesHarbourTest::RunTest(const FString& Parameters)
{
	for (int32 Hour = 0; Hour < GloamCount<EGloamWatch>(); ++Hour)
	{
		const EGloamWatch Watch = static_cast<EGloamWatch>(Hour);
		TestFalse(TEXT("A line for the floor"), GloamWatches::Does(Watch, false).IsEmpty());
		TestFalse(TEXT("and one for the harbor"), GloamWatches::Does(Watch, true).IsEmpty());
		TestTrue(TEXT("There is a sky over the rafts"), GloamWatches::LightOf(Watch) != EGloamSkyLight::Roof);
		for (int32 Index = 0; Index < GloamCount<EGloamWeather>(); ++Index)
		{
			const EGloamWeather Weather = static_cast<EGloamWeather>(Index);
			const GloamWatches::FHomeLook Look = GloamWatches::HomeLookOf(Watch, Weather);
			TestTrue(TEXT("One always sees something"), Look.KeyShare + Look.FillShare > 0.9f && Look.Lamps > 0.2f);
			TestTrue(TEXT("and it never blinds"), Look.KeyShare < 3.5f && Look.Lamps < 1.7f && Look.Density < 0.08f);
			TestEqual(TEXT("Every weather has a word and an advice"), GloamWatches::Outside(Weather, Watch).IsEmpty(), Weather == EGloamWeather::None);
			TestEqual(TEXT("both of them"), GloamWatches::Advice(Weather).IsEmpty(), Weather == EGloamWeather::None);
		}
	}
	const GloamWatches::FHomeLook Night = GloamWatches::HomeLookOf(EGloamWatch::Dark, EGloamWeather::None);
	const GloamWatches::FHomeLook Day = GloamWatches::HomeLookOf(EGloamWatch::Still, EGloamWeather::None);
	TestTrue(TEXT("Lamps at night, sun by day"), Night.Lamps > Day.Lamps && Night.KeyShare < Day.KeyShare);
	TestEqual(TEXT("Half way is half way"), GloamWatches::Between(Night, Day, 0.5f).Lamps, (Night.Lamps + Day.Lamps) * 0.5f, 0.0001f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWatchesTalkTest, "Gloamdelve.Watches.Talk", GloamWatchesTestsLocal::Flags)
bool FGloamWatchesTalkTest::RunTest(const FString& Parameters)
{
	// Facts are opened for this test only when the parts have not done it.
	const bool bHours = GloamBelow::IsOpen(GloamBelow::EPart::Watches);
	const bool bHarbour = GloamBelow::IsOpen(GloamBelow::EPart::Harbour);
	GloamBelow::Open(GloamBelow::EPart::Watches);
	GloamBelow::Open(GloamBelow::EPart::Harbour);
	FGloamHeroSave Life;
	const GloamFolkLines::FMood Mood{ Life, EGloamFoeKind::OldMeridian, 5 };
	for (int32 Hour = 0; Hour < GloamCount<EGloamWatch>(); ++Hour)
	{
		for (int32 Index = 0; Index < GloamCount<EGloamWeather>(); ++Index)
		{
			Life.Below.WatchClock = GloamBelow::WatchSeconds * Hour + 10.f;
			Life.Below.HarbourWeather = static_cast<EGloamWeather>(Index);
			int32 Fits[static_cast<int32>(EGloamFolk::Count)] = {};
			GloamWatches::TellLines([&Fits, &Mood](EGloamFolk Who, FText Words, GloamWatches::FWhen When) { Fits[GloamIndex(Who)] += When && When(Mood) && !Words.IsEmpty() ? 1 : 0; });
			for (const int32 Count : Fits) { TestEqual(TEXT("One line for the hour, one for the weather"), Count, Index == 0 ? 1 : 2); }
		}
	}
	if (!bHours) { GloamBelow::Shut(GloamBelow::EPart::Watches); }
	if (!bHarbour) { GloamBelow::Shut(GloamBelow::EPart::Harbour); }
	return true;
}

#endif
