// Tests of the pure half of Bellglass City: no map and no content needed.
#include "GloamCity.h"

#include "GloamFlowGrid.h"
#include "GloamLayoutShapes5.h"
#include "GloamLevels.h"
#include "GloamSetPieces.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace GloamCityTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	constexpr int32 Seeds = 60;

	FGloamLayout Town(int32 Index)
	{
		const EGloamFloorStyle Styles[] = { EGloamFloorStyle::Rings, EGloamFloorStyle::Galleries, EGloamFloorStyle::SiltCaves, EGloamFloorStyle::Causeways, EGloamFloorStyle::Hive };
		FGloamLayout Made = GloamLayouts::Make(1000 + Index * 7919, Styles[Index % UE_ARRAY_COUNT(Styles)], 31 + Index % 4, EGloamBiome::Town);
		GloamCity::ClearHouses(Made);
		return Made;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCityFairTest, "Gloamdelve.City.Fair", GloamCityTestsLocal::Flags)
bool FGloamCityFairTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Every danger can be left in time"), GloamCity::AllFair());
	TestTrue(TEXT("The ring of a pane shows for 1.2 s"), FMath::IsNearlyEqual(GloamCity::PaneWarn, 1.2f));
	TestTrue(TEXT("The glass lies for 8 s"), FMath::IsNearlyEqual(GloamCity::GlassSeconds, 8.f));
	TestTrue(TEXT("Between two panes there is a way out"), GloamCity::PanesApart > GloamCity::PaneReach * 2.f + 80.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCityHousesTest, "Gloamdelve.City.Houses", GloamCityTestsLocal::Flags)
bool FGloamCityHousesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Twelve kinds"), GloamCity::Houses().Num(), 12);
	TSet<FString> Ids;
	TSet<FName> Things;
	for (int32 Index = 0; Index < GloamCity::Houses().Num(); ++Index)
	{
		const GloamCity::FHouse& Row = GloamCity::Houses()[Index];
		TestEqual(TEXT("In the order of the enum"), static_cast<int32>(Row.Kind), Index);
		TestFalse(FString::Printf(TEXT("%s has words"), Row.Id), Row.Name.IsEmpty() || Row.Line.IsEmpty() || Row.Verb.IsEmpty());
		TestTrue(FString::Printf(TEXT("%s has more than its thing"), Row.Id), Row.Rest.Num() >= 2);
		EGloamHouse Found = EGloamHouse::Count;
		TestTrue(TEXT("Found by its id"), GloamCity::FindHouse(FString(Row.Id), Found) && Found == Row.Kind);
		Ids.Add(FString(Row.Id));
		Things.Add(Row.Main.Mesh);
	}
	TestEqual(TEXT("No id twice"), Ids.Num(), 12);
	TestEqual(TEXT("No thing twice"), Things.Num(), 12);
	EGloamHouse None = EGloamHouse::Count;
	TestFalse(TEXT("An unknown word of a save is no house"), GloamCity::FindHouse(TEXT("Lighthouse?"), None));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCityPlanTest, "Gloamdelve.City.Plan", GloamCityTestsLocal::Flags)
bool FGloamCityPlanTest::RunTest(const FString& Parameters)
{
	int32 Enough = 0;
	int32 Exact = 0;
	TSet<int32> Kinds;
	TSet<FString> Different;
	for (int32 Index = 0; Index < GloamCityTestsLocal::Seeds; ++Index)
	{
		const FGloamLayout Layout = GloamCityTestsLocal::Town(Index);
		const GloamCity::FBarred Barred;
		const GloamCity::FPlan Plan = GloamCity::Make(Layout, Barred);
		const FString Wrong = GloamCity::Check(Layout, Barred, Plan);
		TestTrue(FString::Printf(TEXT("Floor %d: %s"), Index, *Wrong), Wrong.IsEmpty());
		TestTrue(TEXT("Never more than seven"), Plan.Homes.Num() <= GloamCity::MostHouses);
		Enough += Plan.Homes.Num() >= GloamCity::LeastHouses ? 1 : 0;
		Exact += Plan.Fronts.Num() == Plan.Homes.Num() * GloamCity::FrontsPerHouse ? 1 : 0;

		FString Said;
		for (const GloamCity::FHome& Home : Plan.Homes) { Kinds.Add(static_cast<int32>(Home.Kind)); Said += FString::Printf(TEXT("%d:%d:%d "), Home.Room, static_cast<int32>(Home.Kind), static_cast<int32>(Home.Behind)); }
		Different.Add(Said);

		// Loading again rolls nothing again.
		const GloamCity::FPlan Again = GloamCity::Make(Layout, Barred);
		bool bSame = Again.Homes.Num() == Plan.Homes.Num() && Again.Lamps.Num() == Plan.Lamps.Num() && Again.Fronts.Num() == Plan.Fronts.Num();
		for (int32 Home = 0; bSame && Home < Plan.Homes.Num(); ++Home) { bSame = Again.Homes[Home].Kind == Plan.Homes[Home].Kind && Again.Homes[Home].Room == Plan.Homes[Home].Room && Again.Homes[Home].Behind == Plan.Homes[Home].Behind; }
		TestTrue(TEXT("The same floor has the same city"), bSame);
	}
	AddInfo(FString::Printf(TEXT("%d of %d floors have 4 to 7 houses, %d have just two shut doors for each"), Enough, GloamCityTestsLocal::Seeds, Exact));
	TestTrue(TEXT("Four houses on nine floors of ten"), Enough * 10 >= GloamCityTestsLocal::Seeds * 9);
	TestTrue(TEXT("One house in three can be entered"), Exact * 10 >= GloamCityTestsLocal::Seeds * 9);
	TestEqual(TEXT("Every kind comes up"), Kinds.Num(), 12);
	TestTrue(TEXT("Hardly two floors alike"), Different.Num() * 10 >= GloamCityTestsLocal::Seeds * 9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCityBarredTest, "Gloamdelve.City.Barred", GloamCityTestsLocal::Flags)
bool FGloamCityBarredTest::RunTest(const FString& Parameters)
{
	for (int32 Index = 0; Index < 12; ++Index)
	{
		const FGloamLayout Layout = GloamCityTestsLocal::Town(Index);
		GloamCity::FBarred Barred;
		Barred.bLamps = false;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); Room += 2) { Barred.Rooms.Add(Room); }
		const GloamCity::FPlan Plan = GloamCity::Make(Layout, Barred);
		TestEqual(TEXT("No lamps when the region has its own"), Plan.Lamps.Num(), 0);
		for (const GloamCity::FHome& Home : Plan.Homes)
		{
			TestFalse(TEXT("No house in a room of somebody else"), Barred.Rooms.Contains(Home.Room));
			TestTrue(TEXT("No lamplighter without lamps"), Home.Kind != EGloamHouse::Lamplighter);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCityStreetsTest, "Gloamdelve.City.Streets", GloamCityTestsLocal::Flags)
bool FGloamCityStreetsTest::RunTest(const FString& Parameters)
{
	// Streets is one of the two shapes of every floor of the town that is laid out on one level.
	int32 Flat = 0;
	int32 With = 0;
	for (int32 Index = 0; Index < GloamCityTestsLocal::Seeds; ++Index)
	{
		const FGloamLayout Layout = GloamCityTestsLocal::Town(Index);
		if (!Layout.Levels.IsFlat()) { continue; }
		++Flat;
		With += Layout.Notes.First == EGloamShape5::Streets || Layout.Notes.Second == EGloamShape5::Streets ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("%d of %d floors on one level have streets"), With, Flat));
	TestTrue(TEXT("Streets on nearly every one"), Flat > 0 && With * 10 >= Flat * 9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCityForgetTest, "Gloamdelve.City.Forget", GloamCityTestsLocal::Flags)
bool FGloamCityForgetTest::RunTest(const FString& Parameters)
{
	// Only with a city that nobody plays in: the tests may run while a floor stands.
	if (GloamCity::Now().IsThere()) { AddInfo(TEXT("Left out: a city is being played")); return true; }
	const FGloamLayout Layout = GloamCityTestsLocal::Town(3);
	FGloamFloorInfo Facts;
	Facts.Width = Layout.Width;
	Facts.Height = Layout.Height;
	Facts.Cells = Layout.Cells;
	Facts.Seed = Layout.Seed;
	Facts.Biome = EGloamBiome::Town;
	GloamCity::Now() = GloamCity::Make(Layout, GloamCity::FBarred());
	FName Tile(TEXT("Old"));
	EGloamSurface Kind = EGloamSurface::Stone;
	bool bAny = false;
	for (int32 Cell = 0; Cell < Layout.Cells.Num(); ++Cell) { bAny |= GloamCity::TileAt(Facts, FIntPoint(Cell % Layout.Width, Cell / Layout.Width), Tile, Kind); }
	const bool bHomes = GloamCity::Now().Homes.Num() > 0;
	TestTrue(TEXT("Floors of its own in the houses"), bAny == bHomes);
	GloamCity::Forget();
	bAny = false;
	Tile = FName(TEXT("Old"));
	for (int32 Cell = 0; Cell < Layout.Cells.Num(); ++Cell) { bAny |= GloamCity::TileAt(Facts, FIntPoint(Cell % Layout.Width, Cell / Layout.Width), Tile, Kind); }
	TestFalse(TEXT("And none on any other floor"), bAny || Tile != FName(TEXT("Old")));
	return true;
}

#endif
