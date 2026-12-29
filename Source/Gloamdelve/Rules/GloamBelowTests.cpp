// Automation tests of what round five adds below: where the new regions join a hero's way, what a floor is besides its plan, the
// hours, and the save. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Below; Quit" -nullrhi
#include "Misc/AutomationTest.h"
#include <limits>

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamRules.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDice.h"
#include "World/GloamAir.h"
#include "World/GloamFloorParts.h"
#include "World/GloamLevels.h"

namespace GloamBelowTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FGloamHeroSave Someone(int32 Seed, int32 LandsFrom)
	{
		FGloamHeroSave Data;
		Data.Id = FGuid::NewGuid();
		Data.HeroSeed = Seed;
		Data.Below.LandsFrom = LandsFrom;
		return Data;
	}

	bool IsLand(EGloamBiome Biome) { return Biome == EGloamBiome::Salt || Biome == EGloamBiome::Rootwell; }

	// Opens every fact, and leaves everything as it was: in the game the parts have opened theirs already.
	struct FAllOpen
	{
		bool bWas[static_cast<int32>(GloamBelow::EPart::Count)] = {};
		FAllOpen() { for (int32 Index = 0; Index < UE_ARRAY_COUNT(bWas); ++Index) { bWas[Index] = GloamBelow::IsOpen(At(Index)); GloamBelow::Open(At(Index)); } }
		~FAllOpen() { for (int32 Index = 0; Index < UE_ARRAY_COUNT(bWas); ++Index) { if (!bWas[Index]) { GloamBelow::Shut(At(Index)); } } }
		static GloamBelow::EPart At(int32 Index) { return static_cast<GloamBelow::EPart>(Index); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowLandsTest, "Gloamdelve.Below.LandsJoinTheWay", GloamBelowTestsLocal::Flags)
bool FGloamBelowLandsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBelowTestsLocal;
	int32 Wrong = 0;
	int32 Twice = 0;
	int32 Early = 0;
	int32 Changed = 0;
	for (int32 Seed = 1; Seed <= 400; ++Seed)
	{
		const FGloamHeroSave New = Someone(Seed * 7919, 1);
		int32 Salt = 0;
		int32 Root = 0;
		for (int32 Stretch = 1; Stretch < GloamChart::RegionsFrom; ++Stretch)
		{
			const int32 Last = GloamChart::LastFloorOf(Stretch);
			const EGloamBiome Here = GloamChart::BiomeAt(New, Last);
			Salt += Here == EGloamBiome::Salt ? 1 : 0;
			Root += Here == EGloamBiome::Rootwell ? 1 : 0;
			Early += Stretch < GloamChart::LandsFirst && IsLand(Here) ? 1 : 0;
			Changed += GloamChart::BiomeAt(New, Last - 4) != Here ? 1 : 0;
			if (Stretch > 1) { Twice += GloamChart::BiomeAt(New, Last - GloamChart::Floors) == Here ? 1 : 0; }
		}
		Wrong += Salt != 1 || Root != 1 ? 1 : 0;
	}
	TestEqual(TEXT("A new hero meets each of the two once before floor 36"), Wrong, 0);
	TestEqual(TEXT("and never before floor 16"), Early, 0);
	TestEqual(TEXT("A region holds for a whole stretch"), Changed, 0);
	TestEqual(TEXT("No region comes twice running"), Twice, 0);

	int32 Old = 0;
	int32 Moved = 0;
	int32 Missed = 0;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		const FGloamHeroSave Before = Someone(Seed * 104729, 0);
		for (int32 Floor = 1; Floor <= 35; ++Floor) { Old += GloamChart::BiomeAt(Before, Floor) != GloamRules::BiomeFor(Floor, Before.HeroSeed) ? 1 : 0; }

		// A hero of an older version who stands in the middle of a stretch.
		FGloamHeroSave Hero = Before;
		Hero.CurrentFloor = Hero.DeepestFloor = 1 + Seed % 33;
		GloamBelow::Repair(Hero);
		const int32 From = Hero.Below.LandsFrom;
		Missed += From <= Hero.CurrentFloor || From > Hero.CurrentFloor + 2 * GloamConst::BossEvery || (From - 1) % GloamConst::BossEvery != 0 ? 1 : 0;
		for (int32 Floor = 1; Floor < From && Floor <= 35; ++Floor) { Moved += GloamChart::BiomeAt(Hero, Floor) != GloamRules::BiomeFor(Floor, Hero.HeroSeed) ? 1 : 0; }
	}
	TestEqual(TEXT("A save that does not know them walks the old way"), Old, 0);
	TestEqual(TEXT("They join behind the next boss"), Missed, 0);
	TestEqual(TEXT("and nothing changes before that"), Moved, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowFactsTest, "Gloamdelve.Below.Facts", GloamBelowTestsLocal::Flags)
bool FGloamBelowFactsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBelowTestsLocal;
	FAllOpen Open;
	int32 Bad = 0;
	int32 Differs = 0;
	int32 Middle = 0;
	int32 Sky = 0;
	int32 Rides = 0;
	int32 AsHome = 0;
	for (int32 Index = 0; Index < 20000; ++Index)
	{
		GloamBelow::FAsk Ask;
		Ask.Floor = 1 + Index % 60;
		Ask.Seed = GloamDice::FloorNumber(static_cast<uint32>(Index / GloamDice::Hands), Index % GloamDice::Hands);
		// Rotate regions independently of floors. This keeps the sample independent of
		// any common divisors between the number of regions and the depth range.
		Ask.Biome = static_cast<EGloamBiome>((Index / 60) % GloamCount<EGloamBiome>());
		Ask.Before = static_cast<EGloamBiome>((Index / 7) % GloamCount<EGloamBiome>());
		Ask.Harbour = EGloamWeather::Rain;
		Ask.Levels = 1 + Index % 3;
		Ask.bMachine = Index % 4 == 0;
		const FGloamBelowFacts One = GloamBelow::Of(Ask);
		const FGloamBelowFacts Two = GloamBelow::Of(Ask);
		Differs += One.Light != Two.Light || One.Weather != Two.Weather || One.Journey != Two.Journey || One.WindYaw != Two.WindYaw || One.Arena != Two.Arena ? 1 : 0;
		const bool bBoss = Ask.Floor % GloamConst::BossEvery == 0;
		Bad += One.HasOwnPlan() && (bBoss || One.IsOpenSky() || One.Machine != EGloamMachineKind::None || One.bWalker || One.SunkLevel != INDEX_NONE) ? 1 : 0;
		Bad += One.IsOpenSky() && !GloamBelow::MayBeOpen(Ask.Biome) ? 1 : 0;
		Bad += One.Weather != EGloamWeather::None && !One.IsOpenSky() ? 1 : 0;
		Bad += One.Weather == EGloamWeather::Snow && Ask.Biome == EGloamBiome::Salt ? 1 : 0;
		Bad += One.TurnsIn > 0.f && One.NextWeather == One.Weather && One.Weather != EGloamWeather::None ? 1 : 0;
		Bad += One.SunkLevel >= Ask.Levels ? 1 : 0;
		Bad += bBoss && Ask.Biome == EGloamBiome::Salt && !One.IsOpenSky() ? 1 : 0;
		Bad += One.Border != EGloamBiome::Count && (Ask.Floor % GloamConst::BossEvery != 1 || One.Border == Ask.Biome) ? 1 : 0;
		if (!bBoss && Ask.Floor > 11 && Ask.Biome == EGloamBiome::DrownedHalls)
		{
			++Middle;
			Sky += One.IsOpenSky() ? 1 : 0;
			Rides += One.HasOwnPlan() ? 1 : 0;
			AsHome += One.Weather == EGloamWeather::Rain ? 1 : 0;
		}
	}
	TestEqual(TEXT("Nothing stands together that shuts each other out"), Bad, 0);
	TestEqual(TEXT("The same question gets the same answer"), Differs, 0);
	const float Share = Sky / static_cast<float>(FMath::Max(1, Middle));
	TestTrue(FString::Printf(TEXT("One or two of four floors lie under open sky (%.2f)"), Share), Share > 0.25f && Share < 0.5f);
	TestTrue(TEXT("Journeys are rare"), Rides > 0 && Rides < Middle / 6);
	TestTrue(TEXT("The weather of the harbor is the likeliest"), AsHome > Sky / 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowShutTest, "Gloamdelve.Below.ShutPartsChangeNothing", GloamBelowTestsLocal::Flags)
bool FGloamBelowShutTest::RunTest(const FString& Parameters)
{
	using namespace GloamBelowTestsLocal;
	bool bWas[static_cast<int32>(GloamBelow::EPart::Count)] = {};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(bWas); ++Index) { bWas[Index] = GloamBelow::IsOpen(FAllOpen::At(Index)); GloamBelow::Shut(FAllOpen::At(Index)); }
	int32 Set = 0;
	for (int32 Seed = 1; Seed <= 500; ++Seed)
	{
		GloamBelow::FAsk Ask;
		Ask.Floor = Seed % 50 + 1;
		Ask.Seed = Seed * 31337;
		Ask.Biome = static_cast<EGloamBiome>(Seed % GloamCount<EGloamBiome>());
		Ask.Watch = EGloamWatch::Dark;
		Ask.Levels = 3;
		Ask.bMachine = true;
		const FGloamBelowFacts One = GloamBelow::Of(Ask);
		Set += One.HasOwnPlan() || One.IsOpenSky() || One.Weather != EGloamWeather::None || One.Watch != EGloamWatch::Still || One.Machine != EGloamMachineKind::None
			|| One.SunkLevel != INDEX_NONE || One.Arena != 0 || One.Border != EGloamBiome::Count || One.bWalker || One.bShoal || One.bFishing ? 1 : 0;
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(bWas); ++Index) { if (bWas[Index]) { GloamBelow::Open(FAllOpen::At(Index)); } }
	TestEqual(TEXT("A part that is not in the game leaves every floor as it was"), Set, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowHoursTest, "Gloamdelve.Below.Hours", GloamBelowTestsLocal::Flags)
bool FGloamBelowHoursTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("It begins with the still one"), GloamBelow::WatchAt(0.f) == EGloamWatch::Still);
	TestTrue(TEXT("Eight minutes later it rises"), GloamBelow::WatchAt(GloamBelow::WatchSeconds + 1.f) == EGloamWatch::Rising);
	TestTrue(TEXT("The last one is the ebb"), GloamBelow::WatchAt(GloamBelow::DaySeconds - 1.f) == EGloamWatch::Ebb);
	TestTrue(TEXT("and then it begins again"), GloamBelow::NextWatch(EGloamWatch::Ebb) == EGloamWatch::Still && GloamBelow::Advance(GloamBelow::DaySeconds - 1.f, 2.f) < 2.f);
	// Not INFINITY: that word is a sum too large for a float, and the compiler of the packaged game refuses it (C4756).
	const volatile float Odds[] = { -5.f, 1.e30f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity() };
	for (const volatile float& Each : Odds)
	{
		const float Odd = Each;
		const float Now = GloamBelow::Advance(Odd, 1.f);
		TestTrue(TEXT("No clock leaves the day"), Now >= 0.f && Now < GloamBelow::DaySeconds && GloamBelow::WatchAt(Odd) < EGloamWatch::Count);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowRepairTest, "Gloamdelve.Below.Repair", GloamBelowTestsLocal::Flags)
bool FGloamBelowRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamBelowTestsLocal;
	for (const int32 Odd : { 0, -1, 3, 17, MAX_int32, MIN_int32, 9996 })
	{
		FGloamHeroSave Hero = Someone(77, Odd);
		Hero.CurrentFloor = Hero.DeepestFloor = 13;
		GloamBelow::Repair(Hero);
		TestEqual(FString::Printf(TEXT("%d becomes the floor behind the next boss"), Odd), Hero.Below.LandsFrom, 16);
	}
	FGloamHeroSave Hero = Someone(78, 1);
	Hero.CurrentFloor = Hero.DeepestFloor = 40;
	Hero.FloorVisits = 9;
	Hero.Below.WatchClock = NAN;
	Hero.Below.HarbourWeather = static_cast<EGloamWeather>(200);
	Hero.Below.FishCaught = { { TEXT("Eel"), 3 }, { TEXT("Bad"), -4 }, { TEXT("Many"), MAX_int32 } };
	Hero.Below.FishBest = { { TEXT("Eel"), 2.5f }, { TEXT("Bad"), NAN } };
	Hero.Below.MarkVisit = 8;
	Hero.Below.MarkCell = FIntPoint(4, 4);
	for (int32 Index = 0; Index < 90; ++Index)
	{
		FGloamTravelEntry& One = Hero.Below.Travels.AddDefaulted_GetRef();
		One.Recipe.Floor = Index + 1;
		One.Recipe.Seed = Index == 40 ? 0 : 1000 + Index;
		One.bFavourite = Index < 7;
		One.Seconds = Index == 50 ? -3.f : 60.f;
	}
	GloamBelow::Repair(Hero);
	TestEqual(TEXT("A good value stays"), Hero.Below.LandsFrom, 1);
	TestEqual(TEXT("The clock begins again"), Hero.Below.WatchClock, 0.f);
	TestTrue(TEXT("An unknown weather is none"), Hero.Below.HarbourWeather == EGloamWeather::None);
	TestTrue(TEXT("Counts below one go, absurd ones are cut"), Hero.Below.FishCaught.Num() == 2 && Hero.Below.FishCaught[TEXT("Many")] < 10000 && Hero.Below.FishBest.Num() == 1);
	TestTrue(TEXT("The mark of another floor goes"), Hero.Below.MarkVisit == 0 && Hero.Below.MarkCell.X < 0);
	int32 Favourites = 0;
	for (const FGloamTravelEntry& One : Hero.Below.Travels) { Favourites += One.bFavourite ? 1 : 0; }
	TestEqual(TEXT("Five favorites at most"), Favourites, FGloamBelowSave::MostFavourites);
	TestEqual(TEXT("and sixty others"), Hero.Below.Travels.Num() - Favourites, FGloamBelowSave::MostTravels);
	TestEqual(TEXT("The newest one is still there"), Hero.Below.Travels.Last().Recipe.Floor, 90);
	const int32 Before = Hero.Below.Travels.Num();
	GloamBelow::Repair(Hero);
	TestEqual(TEXT("A second time changes nothing"), Hero.Below.Travels.Num(), Before);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowPartsTest, "Gloamdelve.Below.Parts", GloamBelowTestsLocal::Flags)
bool FGloamBelowPartsTest::RunTest(const FString& Parameters)
{
	TSet<FString> Names;
	for (const FGloamFloorPart* Part : GloamFloorParts::All())
	{
		const FString Name = ANSI_TO_TCHAR(Part->Id());
		TestTrue(FString::Printf(TEXT("%s has a name of its own that begins with Part"), *Name), Name.StartsWith(TEXT("Part"), ESearchCase::CaseSensitive) && !Names.Contains(Name));
		Names.Add(Name);
	}
	TestEqual(TEXT("The Rootwell has three levels"), GloamLevels::CountFor(5, 20, EGloamFloorStyle::Rings, EGloamBiome::Rootwell), GloamLevels::MostLevels);
	TestEqual(TEXT("but not in the hall of a boss"), GloamLevels::CountFor(5, 20, EGloamFloorStyle::Arena, EGloamBiome::Rootwell), 1);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBelowAirTest, "Gloamdelve.Below.Air", GloamBelowTestsLocal::Flags)
bool FGloamBelowAirTest::RunTest(const FString& Parameters)
{
	// The floor that is loaded gets its air back.
	const FVector Was = GloamAir::Wind();
	const float Saw = GloamAir::Sight();
	GloamAir::Clear();
	GloamAir::Blow(GloamAir::EFrom::Weather, FVector(100.0, 0.0, 50.0));
	GloamAir::Blow(GloamAir::EFrom::Sleeper, FVector(0.0, 120.0, 0.0));
	TestTrue(TEXT("Two winds are one, and it is level"), GloamAir::Wind().Equals(FVector(100.0, 120.0, 0.0)));
	GloamAir::Blow(GloamAir::EFrom::Fan, FVector(5000.0, 0.0, 0.0));
	TestTrue(TEXT("Nobody is blown away"), GloamAir::Wind().Size() <= GloamAir::MostWind + 0.1);
	GloamAir::Blow(GloamAir::EFrom::Fan, FVector::ZeroVector);
	GloamAir::Blow(GloamAir::EFrom::Weather, FVector::ZeroVector);
	TestTrue(TEXT("Each takes back only its own"), GloamAir::Wind().Equals(FVector(0.0, 120.0, 0.0)));
	GloamAir::Veil(GloamAir::EFrom::Weather, 700.f);
	GloamAir::Veil(GloamAir::EFrom::Salt, 600.f);
	TestEqual(TEXT("The thickest veil counts"), GloamAir::SightOf(1500.f), 600.f);
	TestEqual(TEXT("and gives nobody better eyes"), GloamAir::SightOf(300.f), 300.f);
	GloamAir::Clear();
	TestEqual(TEXT("Clear air hides nothing"), GloamAir::SightOf(1500.f), 1500.f);
	GloamAir::Blow(GloamAir::EFrom::Weather, Was);
	GloamAir::Veil(GloamAir::EFrom::Weather, Saw);
	return true;
}

#endif
