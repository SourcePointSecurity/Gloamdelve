// Automation tests of the travel book (5-H2). They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Travels; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamBelow.h"
#include "Rules/GloamTravels.h"

namespace GloamTravelsTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamTravelEntry Floor(int32 Visit)
	{
		FGloamTravelEntry Out;
		Out.Visit = Visit;
		Out.Recipe.Floor = 1 + Visit % 40;
		Out.Recipe.Seed = 5000 + Visit * 17;
		Out.Recipe.Style = GloamIndex(EGloamFloorStyle::Rings);
		Out.Recipe.Biome = Visit % GloamCount<EGloamBiome>();
		return Out;
	}

	FGloamItem Thing(const TCHAR* Name, EGloamRarity Rarity)
	{
		FGloamItem Out;
		Out.Id = FGuid::NewGuid();
		Out.Base = TEXT("Anything");                // without one it is an empty slot
		Out.Name = Name;
		Out.Rarity = Rarity;
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTravelsKeepTest, "Gloamdelve.Travels.Sixty", GloamTravelsTestsLocal::Flags)
bool FGloamTravelsKeepTest::RunTest(const FString& Parameters)
{
	using namespace GloamTravelsTestsLocal;
	FGloamBelowSave Save;
	TestTrue(TEXT("A new floor is written down"), GloamTravels::Begin(Save, Floor(1)));
	TestFalse(TEXT("but only once"), GloamTravels::Begin(Save, Floor(1)));
	TestFalse(TEXT("Nothing without a recipe"), GloamTravels::Begin(Save, FGloamTravelEntry()));
	TestTrue(TEXT("The first one becomes a favorite"), GloamTravels::Mark(Save, 0) == GloamTravels::EMark::Set);
	for (int32 Visit = 2; Visit <= 120; ++Visit) { GloamTravels::Begin(Save, Floor(Visit)); }
	TestEqual(TEXT("Sixty and the favorite"), Save.Travels.Num(), FGloamBelowSave::MostTravels + 1);
	TestNotNull(TEXT("The favorite is still there"), GloamTravels::Of(Save, 1));
	TestNull(TEXT("One of the old ones is not"), GloamTravels::Of(Save, 30));
	TestEqual(TEXT("The newest stands last"), Save.Travels.Last().Visit, 120);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTravelsMarkTest, "Gloamdelve.Travels.Favourites", GloamTravelsTestsLocal::Flags)
bool FGloamTravelsMarkTest::RunTest(const FString& Parameters)
{
	using namespace GloamTravelsTestsLocal;
	FGloamHeroSave Hero;
	for (int32 Visit = 1; Visit <= 8; ++Visit) { GloamTravels::Begin(Hero.Below, Floor(Visit)); }
	FGloamFloorRecipe Old;
	TestFalse(TEXT("Without favorites the Old Floor looks elsewhere"), GloamTravels::PickOld(Hero, 1, Old));
	for (int32 Index = 0; Index < FGloamBelowSave::MostFavourites; ++Index) { TestTrue(TEXT("Five may be marked"), GloamTravels::Mark(Hero.Below, Index) == GloamTravels::EMark::Set); }
	TestTrue(TEXT("The sixth not"), GloamTravels::Mark(Hero.Below, 6) == GloamTravels::EMark::Full);
	TestTrue(TEXT("A mark comes off"), GloamTravels::Mark(Hero.Below, 0) == GloamTravels::EMark::Taken);
	TestTrue(TEXT("No such row"), GloamTravels::Mark(Hero.Below, 99) == GloamTravels::EMark::Nothing);
	TestEqual(TEXT("Four are left"), GloamTravels::NumFavourites(Hero.Below), 4);

	TSet<int32> Seen;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		FGloamFloorRecipe Again;
		if (!GloamTravels::PickOld(Hero, Seed, Old) || !GloamTravels::PickOld(Hero, Seed, Again)) { AddError(TEXT("There is a favorite")); return false; }
		if (Old.Seed != Again.Seed) { AddError(TEXT("The same floor gives the same old one")); return false; }
		Seen.Add(Old.Seed);
	}
	TestEqual(TEXT("Every favorite comes at some time"), Seen.Num(), 4);
	for (const FGloamTravelEntry& One : Hero.Below.Travels) { if (!One.bFavourite) { TestFalse(TEXT("and nothing else"), Seen.Contains(One.Recipe.Seed)); } }

	// The hall of a boss never, and a floor not inside itself.
	FGloamHeroSave Lone;
	FGloamTravelEntry Hall = Floor(5);
	Hall.Recipe.Style = GloamIndex(EGloamFloorStyle::Arena);
	GloamTravels::Begin(Lone.Below, Hall);
	GloamTravels::Begin(Lone.Below, Floor(6));
	GloamTravels::Mark(Lone.Below, 0);
	GloamTravels::Mark(Lone.Below, 1);
	TestFalse(TEXT("Not in itself, and no hall"), GloamTravels::PickOld(Lone, Floor(6).Recipe.Seed, Old));
	TestTrue(TEXT("Elsewhere the other one"), GloamTravels::PickOld(Lone, 3, Old) && Old.Seed == Floor(6).Recipe.Seed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTravelsFindTest, "Gloamdelve.Travels.BestFind", GloamTravelsTestsLocal::Flags)
bool FGloamTravelsFindTest::RunTest(const FString& Parameters)
{
	using namespace GloamTravelsTestsLocal;
	FGloamBelowSave Save;
	GloamTravels::Begin(Save, Floor(1));
	TestTrue(TEXT("The first thing is the best so far"), GloamTravels::Found(Save, 1, Thing(TEXT("Boots"), EGloamRarity::Etched)));
	TestFalse(TEXT("A plain one is not better"), GloamTravels::Found(Save, 1, Thing(TEXT("Rag"), EGloamRarity::Plain)));
	TestFalse(TEXT("Nor one of the same kind"), GloamTravels::Found(Save, 1, Thing(TEXT("More boots"), EGloamRarity::Etched)));
	TestTrue(TEXT("A storied one is"), GloamTravels::Found(Save, 1, Thing(TEXT("The Coat"), EGloamRarity::Storied)));
	TestEqual(TEXT("It is written down"), Save.Travels[0].BestFind, FString(TEXT("The Coat")));
	TestFalse(TEXT("Nothing on a floor that is not in the book"), GloamTravels::Found(Save, 2, Thing(TEXT("Hat"), EGloamRarity::Storied)));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamTravelsWordsTest, "Gloamdelve.Travels.Words", GloamTravelsTestsLocal::Flags)
bool FGloamTravelsWordsTest::RunTest(const FString& Parameters)
{
	using namespace GloamTravelsTestsLocal;
	// A damaged save, and names that a later game may know: there are always words, and nothing falls over.
	FGloamTravelEntry Odd = Floor(1);
	Odd.Recipe.Biome = 4000;
	Odd.Past = TEXT("NobodyKnowsThis");
	Odd.Condition = TEXT("NorThis");
	Odd.BestRarity = -7;
	Odd.Weather = static_cast<EGloamWeather>(200);
	Odd.Light = static_cast<EGloamSkyLight>(200);
	TestFalse(TEXT("A title"), GloamTravels::Title(Odd).IsEmpty());
	TestFalse(TEXT("A place"), GloamTravels::Place(Odd).IsEmpty());
	TestFalse(TEXT("A sky"), GloamTravels::Sky(Odd).IsEmpty());
	TestTrue(TEXT("A rarity there is"), GloamTravels::Rarity(Odd) < EGloamRarity::Count);
	TestEqual(TEXT("Short"), GloamTravels::Stay(20.f), FString(TEXT("under a minute")));
	TestEqual(TEXT("Minutes"), GloamTravels::Stay(370.f), FString(TEXT("6 min")));
	TestEqual(TEXT("Hours"), GloamTravels::Stay(3900.f), FString(TEXT("1 h 5 min")));
	TestEqual(TEXT("No number at all"), GloamTravels::Stay(NAN), FString(TEXT("under a minute")));
	return true;
}

#endif
