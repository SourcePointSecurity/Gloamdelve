// Automation tests of the map: what is drawn and what is not, water, walls, the hero's own mark, the cursor. No world, no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Map; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamBelow.h"
#include "Ui/GloamFloorMapPaint.h"
#include "Ui/GloamFloorMapSheet.h"
#include "Ui/GloamFloorMapSigns.h"
#include "Ui/GloamFloorMapWords.h"
#include "Ui/GloamPages4.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamFloorPlan.h"
#include "World/GloamLevels.h"

namespace GloamFloorMapTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	// Two rooms of 4 x 4 cells beside each other with solid rock between them, as two levels lie. All of it seen.
	FGloamFloorInfo TwoRooms()
	{
		FGloamFloorInfo Info;
		Info.Floor = 7;
		Info.Seed = 11;
		Info.Width = 22;
		Info.Height = 6;
		Info.Cells.Init(EGloamCell::Void, Info.Width * Info.Height);
		Info.Seen.Init(true, Info.Cells.Num());
		for (int32 Y = 1; Y <= 4; ++Y)
		{
			for (int32 X = 1; X <= 4; ++X)
			{
				Info.Cells[Info.ToIndex(FIntPoint(X, Y))] = EGloamCell::Room;
				Info.Cells[Info.ToIndex(FIntPoint(X + 15, Y))] = EGloamCell::Room;
			}
		}
		return Info;
	}

	FGloamLevelPlan TwoLevels()
	{
		FGloamLevelPlan Plan;
		Plan.Levels.SetNum(2);
		Plan.Levels[0].Low = FIntPoint(1, 1);
		Plan.Levels[0].High = FIntPoint(4, 4);
		Plan.Levels[1].Low = FIntPoint(16, 1);
		Plan.Levels[1].High = FIntPoint(19, 4);
		return Plan;
	}

	FGloamMapSpot Spot(float X, float Y, EGloamMapSign Sign)
	{
		FGloamMapSpot One;
		One.At = FVector2f(X, Y);
		One.Sign = Sign;
		return One;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapOnlySeenTest, "Gloamdelve.Map.OnlyWhatWasSeen", GloamFloorMapTestsLocal::Flags)
bool FGloamMapOnlySeenTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorMapTestsLocal;
	FGloamFloorInfo Info = TwoRooms();
	Info.Seen.Init(false, Info.Cells.Num());
	const FGloamLevelPlan Flat{};
	const FGloamFloorPlan Ways{};
	FGloamMapSheet Sheet;
	TestTrue(TEXT("The first sheet is a new one"), Sheet.Renew(Info, Flat, Ways, FGloamMapAsk()));
	TestTrue(TEXT("Nothing seen, nothing drawn"), Sheet.IsEmpty());
	TestFalse(TEXT("The same again changes nothing"), Sheet.Renew(Info, Flat, Ways, FGloamMapAsk()));
	Info.Seen[Info.ToIndex(FIntPoint(2, 2))] = true;
	Info.Seen[Info.ToIndex(FIntPoint(0, 0))] = true;
	TestTrue(TEXT("One step on"), Sheet.Renew(Info, Flat, Ways, FGloamMapAsk()));
	TestEqual(TEXT("One cell, and rock is never drawn"), Sheet.SeenCells, 1);
	TestTrue(TEXT("The right one"), Sheet.IsSeen(FIntPoint(2, 2)) && !Sheet.IsSeen(FIntPoint(3, 2)) && !Sheet.IsSeen(FIntPoint(0, 0)));
	TestEqual(TEXT("Its neighbors are open, so it has no walls"), static_cast<int32>(Sheet.WallsAt(2, 2)), 0);
	FGloamMapAsk Whole;
	Whole.bWhole = true;
	Sheet.Renew(Info, Flat, Ways, Whole);
	TestEqual(TEXT("The console sees all"), Sheet.SeenCells, 32);
	TestEqual(TEXT("A corner has two walls"), static_cast<int32>(Sheet.WallsAt(1, 1)), static_cast<int32>(FGloamMapSheet::WallLowX | FGloamMapSheet::WallLowY));
	TestTrue(TEXT("Outside the sheet there is nothing"), !Sheet.IsSeen(FIntPoint(-1, 3)) && !Sheet.IsSeen(FIntPoint(99, 3)) && Sheet.WaterAt(-4, 0) == EGloamWater::Dry);

	Info.Cells.SetNum(3);                               // a floor that is half made
	Sheet.Renew(Info, Flat, Ways, Whole);
	TestTrue(TEXT("A broken floor gives an empty sheet"), Sheet.IsEmpty() && Sheet.Width == 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapLevelsTest, "Gloamdelve.Map.OneLevelEach", GloamFloorMapTestsLocal::Flags)
bool FGloamMapLevelsTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorMapTestsLocal;
	const FGloamFloorInfo Info = TwoRooms();
	const FGloamLevelPlan Levels = TwoLevels();
	const FGloamFloorPlan Ways{};
	FGloamMapSheet Sheet;
	FGloamMapAsk Ask;
	Sheet.Renew(Info, Levels, Ways, Ask);
	TestTrue(TEXT("Above"), Sheet.SeenCells == 16 && Sheet.IsSeen(FIntPoint(1, 1)) && !Sheet.IsSeen(FIntPoint(16, 1)));
	Ask.Level = 1;
	TestTrue(TEXT("Another page"), Sheet.Renew(Info, Levels, Ways, Ask));
	TestTrue(TEXT("Below"), Sheet.SeenCells == 16 && !Sheet.IsSeen(FIntPoint(1, 1)) && Sheet.IsSeen(FIntPoint(16, 1)));
	TestTrue(TEXT("The picture is as large as this level"), Sheet.CellLow == FIntPoint(16, 1) && Sheet.CellHigh == FIntPoint(19, 4));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapWaterTest, "Gloamdelve.Map.WaterAsItIsNow", GloamFloorMapTestsLocal::Flags)
bool FGloamMapWaterTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorMapTestsLocal;
	FGloamFloorInfo Info = TwoRooms();
	const FGloamLevelPlan Flat{};
	FGloamFloorPlan Ways;
	FGloamMapSheet Sheet;
	Sheet.Renew(Info, Flat, Ways, FGloamMapAsk());
	TestFalse(TEXT("Dry"), Sheet.bAnyWater);
	Info.Below.Water.Init(EGloamWater::Dry, Info.Cells.Num());
	Info.Below.Water[Info.ToIndex(FIntPoint(2, 2))] = EGloamWater::Deep;
	Info.Below.Water[Info.ToIndex(FIntPoint(0, 0))] = EGloamWater::Deep;
	TestTrue(TEXT("Water that comes changes the map"), Sheet.Renew(Info, Flat, Ways, FGloamMapAsk()));
	TestTrue(TEXT("Deep where it is deep, and never on rock"), Sheet.WaterAt(2, 2) == EGloamWater::Deep && Sheet.WaterAt(3, 2) == EGloamWater::Dry && Sheet.WaterAt(0, 0) == EGloamWater::Dry);
	Info.Below.Water[Info.ToIndex(FIntPoint(2, 2))] = EGloamWater::Ankle;
	TestTrue(TEXT("And water that goes"), Sheet.Renew(Info, Flat, Ways, FGloamMapAsk()) && Sheet.WaterAt(2, 2) == EGloamWater::Ankle);

	// The state of the region and its leaks.
	Ways.Soak.Init(EGloamSoak::None, Info.Cells.Num());
	Ways.Soak[Info.ToIndex(FIntPoint(3, 3))] = EGloamSoak::Water;
	Ways.Soak[Info.ToIndex(FIntPoint(4, 3))] = EGloamSoak::Oil;
	Ways.Spread = { FIntPoint(1, 1), FIntPoint(1, 2), FIntPoint(-5, 2) };
	FGloamMapAsk Ask;
	Ask.Spreads = 1;
	Sheet.Renew(Info, Flat, Ways, Ask);
	TestTrue(TEXT("Flooded rooms are waded through, oil is no water"), Sheet.WaterAt(3, 3) == EGloamWater::Knee && Sheet.WaterAt(4, 3) == EGloamWater::Dry);
	TestTrue(TEXT("The leak has come so far"), Sheet.WaterAt(1, 1) == EGloamWater::Knee && Sheet.WaterAt(1, 2) == EGloamWater::Dry);
	Ask.Spreads = 99;
	Sheet.Renew(Info, Flat, Ways, Ask);
	TestTrue(TEXT("More than there is does no harm"), Sheet.WaterAt(1, 2) == EGloamWater::Knee);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapTurnTest, "Gloamdelve.Map.UpIsUp", GloamFloorMapTestsLocal::Flags)
bool FGloamMapTurnTest::RunTest(const FString& Parameters)
{
	const FVector2f Ahead = GloamFloorMap::Turn(1.f, 1.f);         // the way the camera looks
	TestTrue(TEXT("What lies ahead lies up"), Ahead.Y < -1.f && FMath::Abs(Ahead.X) < 0.001f);
	bool bBack = true;
	for (int32 Y = -3; Y < 70; Y += 7) { for (int32 X = -3; X < 70; X += 9) { bBack &= FVector2f::Distance(GloamFloorMap::TurnBack(GloamFloorMap::Turn(X + 0.5f, Y + 0.25f)), FVector2f(X + 0.5f, Y + 0.25f)) < 0.01f; } }
	TestTrue(TEXT("There and back"), bBack);
	FGloamMapView View;
	View.Middle = FVector2f(700.f, 500.f);
	View.Focus = FVector2f(20.f, 31.f);
	View.CellSize = 13.f;
	TestTrue(TEXT("The mouse finds the cell it points at"), FVector2f::Distance(View.Back(View.Put(FVector2f(4.f, 9.f))), FVector2f(4.f, 9.f)) < 0.01f);
	View.Reach = 8;
	TestTrue(TEXT("The small map ends softly"), View.FadeAt(20.f, 31.f) == 1.f && View.FadeAt(20.f, 40.f) == 0.f);
	FGloamFloorInfo Info;
	Info.Width = 30;
	Info.Height = 40;
	TestTrue(TEXT("World and map agree"), FVector2f::Distance(GloamFloorMap::CellsOf(Info, Info.CellToWorld(FIntPoint(7, 8))), GloamFloorMap::MidOf(FIntPoint(7, 8))) < 0.01f);
	// The largest floor there can be still fits on the page.
	const FVector2f Largest(GloamConst::MaxGrid * 1.42f + 2.f, GloamConst::MaxGrid * 1.42f + 2.f);
	const float Size = GloamFloorMap::CellSizeFor(Largest, FVector2f(1250.f, 730.f), 6.f, 34.f);
	TestTrue(TEXT("A floor of 72 cells fits"), Size > 6.f && Largest.Y * Size <= 731.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapSignRowsTest, "Gloamdelve.Map.EverySignHasItsRow", GloamFloorMapTestsLocal::Flags)
bool FGloamMapSignRowsTest::RunTest(const FString& Parameters)
{
	TSet<int32> Ranks;
	TSet<FString> Names;
	for (int32 Index = 0; Index < GloamCount<EGloamMapSign>(); ++Index)
	{
		const FGloamMapSignRow& Row = GloamFloorMap::Row(static_cast<EGloamMapSign>(Index));
		TestEqual(FString::Printf(TEXT("Row %d stands in its place"), Index), GloamIndex(Row.Sign), Index);
		Ranks.Add(Row.Rank);
		Names.Add(Row.One);
	}
	TestEqual(TEXT("No two of one rank, so nothing flickers"), Ranks.Num(), GloamCount<EGloamMapSign>());
	TestEqual(TEXT("No two of one name"), Names.Num(), GloamCount<EGloamMapSign>());
	TestEqual(TEXT("One"), GloamFloorMap::Words(EGloamMapSign::Chest, 1, EGloamEvent::None), FString(TEXT("Chest")));
	TestEqual(TEXT("Many"), GloamFloorMap::Words(EGloamMapSign::Chest, 3, EGloamEvent::None), FString(TEXT("3 chests")));
	TestTrue(TEXT("The page is there"), MakeGloamPage4(EGloamScreen::FloorMap).IsValid());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapOwnMarkTest, "Gloamdelve.Map.OneMarkOfHisOwn", GloamFloorMapTestsLocal::Flags)
bool FGloamMapOwnMarkTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorMapTestsLocal;
	const FGloamFloorInfo Info = TwoRooms();
	FGloamHeroSave Hero;
	Hero.FloorVisits = 5;
	TestFalse(TEXT("None at first"), GloamFloorMap::IsMarked(Hero, Info, false));
	GloamFloorMap::SetMark(Hero, FIntPoint(2, 3));
	TestTrue(TEXT("Set"), GloamFloorMap::IsMarked(Hero, Info, false) && Hero.Below.MarkCell == FIntPoint(2, 3));
	GloamFloorMap::SetMark(Hero, FIntPoint(4, 1));
	TestTrue(TEXT("Moved: there is only one"), GloamFloorMap::IsMarked(Hero, Info, false) && Hero.Below.MarkCell == FIntPoint(4, 1));
	GloamFloorMap::SetMark(Hero, FIntPoint(4, 1));
	TestFalse(TEXT("Taken away on the same place"), GloamFloorMap::IsMarked(Hero, Info, false));
	GloamFloorMap::SetMark(Hero, FIntPoint(4, 1));
	TestFalse(TEXT("Not in a side delve, which has other cells"), GloamFloorMap::IsMarked(Hero, Info, true));
	FGloamFloorInfo Home = Info;
	Home.Style = EGloamFloorStyle::Mooring;
	TestFalse(TEXT("Not at home"), GloamFloorMap::IsMarked(Hero, Home, false));
	++Hero.FloorVisits;
	TestFalse(TEXT("Not on the next floor"), GloamFloorMap::IsMarked(Hero, Info, false));
	Hero.Below.MarkVisit = Hero.FloorVisits;
	Hero.Below.MarkCell = FIntPoint(21, 60);
	TestFalse(TEXT("Not beside the floor, whatever the save says"), GloamFloorMap::IsMarked(Hero, Info, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapCursorTest, "Gloamdelve.Map.Cursor", GloamFloorMapTestsLocal::Flags)
bool FGloamMapCursorTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorMapTestsLocal;
	const FVector2f Low(-10.f, -10.f);
	const FVector2f High(10.f, 10.f);
	TestTrue(TEXT("A first step is a small one, and it grows"), GloamFloorMap::StrideFor(0) == 1.f && GloamFloorMap::StrideFor(4) == 2.f && GloamFloorMap::StrideFor(500) == 4.f);
	TestTrue(TEXT("One to the right"), GloamFloorMap::Along(FVector2f(0.f, 0.f), FIntPoint(1, 0), 1.f, Low, High) == FVector2f(1.f, 0.f));
	TestTrue(TEXT("Never off the map"), GloamFloorMap::Along(FVector2f(9.5f, 0.f), FIntPoint(1, 0), 4.f, Low, High) == FVector2f(10.f, 0.f));

	const TArray<FGloamMapSpot> Spots = { Spot(2.5f, 2.5f, EGloamMapSign::Chest), Spot(2.5f, 2.5f, EGloamMapSign::Own), Spot(9.5f, 2.5f, EGloamMapSign::Shrine) };
	const FVector2f On = GloamFloorMap::Turn(2.5f, 2.5f);
	TestEqual(TEXT("Of two on one place the higher"), GloamFloorMap::PickSign(Spots, On, GloamFloorMap::SnapReach), 1);
	TestEqual(TEXT("Near enough"), GloamFloorMap::PickSign(Spots, GloamFloorMap::Turn(9.5f, 2.5f) + FVector2f(0.f, 0.9f), GloamFloorMap::SnapReach), 2);
	TestEqual(TEXT("Too far"), GloamFloorMap::PickSign(Spots, GloamFloorMap::Turn(6.f, 2.5f), GloamFloorMap::SnapReach), static_cast<int32>(INDEX_NONE));

	// From sign to sign: each once, then none.
	TSet<int32> Met;
	int32 Now = INDEX_NONE;
	for (int32 Turn = 0; Turn < Spots.Num(); ++Turn)
	{
		Now = GloamFloorMap::NextSign(Spots, Now, FVector2f(3.f, 3.f));
		Met.Add(Now);
	}
	TestTrue(TEXT("Every sign has its turn"), Met.Num() == 3 && !Met.Contains(INDEX_NONE));
	TestEqual(TEXT("After the last one none"), GloamFloorMap::NextSign(Spots, Now, FVector2f(3.f, 3.f)), static_cast<int32>(INDEX_NONE));
	TestEqual(TEXT("No signs at all"), GloamFloorMap::NextSign(TArray<FGloamMapSpot>(), INDEX_NONE, FVector2f(3.f, 3.f)), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMapHeadTest, "Gloamdelve.Map.SkyAndHour", GloamFloorMapTestsLocal::Flags)
bool FGloamMapHeadTest::RunTest(const FString& Parameters)
{
	using namespace GloamFloorMapTestsLocal;
	FGloamFloorInfo Info = TwoRooms();
	TestTrue(TEXT("Nothing to say below a roof"), GloamFloorMapWords::SkyLine(Info).IsEmpty());
	Info.Below.Light = EGloamSkyLight::Moon;
	Info.Below.Weather = EGloamWeather::Rain;
	TestEqual(TEXT("Sky"), GloamFloorMapWords::SkyLine(Info), FString(TEXT("Moonlight, rain")));
	Info.Below.NextWeather = EGloamWeather::Fog;
	Info.Below.TurnsIn = 170.f;
	TestEqual(TEXT("And what comes"), GloamFloorMapWords::SkyLine(Info), FString(TEXT("Moonlight, rain. In 3 min: fog")));

	const bool bWas = GloamBelow::IsOpen(GloamBelow::EPart::Watches);
	GloamBelow::Shut(GloamBelow::EPart::Watches);
	TestTrue(TEXT("No hours yet"), GloamFloorMapWords::WatchLine(Info, 10.f).IsEmpty());
	GloamBelow::Open(GloamBelow::EPart::Watches);
	const FString Line = GloamFloorMapWords::WatchLine(Info, 10.f);
	TestTrue(TEXT("This watch and the next one"), Line.Contains(GloamBelow::Name(EGloamWatch::Still).ToString()) && Line.Contains(GloamBelow::Name(EGloamWatch::Rising).ToString()) && Line.Contains(TEXT("8 min")));
	if (!bWas) { GloamBelow::Shut(GloamBelow::EPart::Watches); }
	return true;
}

#endif
