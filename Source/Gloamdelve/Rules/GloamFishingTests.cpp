// Automation tests of fishing: the thirty kinds, what bites, the kind each pool has for itself, the odd things, the line, the save and
// the wall at the museum. They need no world and no renderer:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Fishing; Quit" -nullrhi
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFish.h"
#include "Rules/GloamHarbour.h"

namespace GloamFishingTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	GloamFish::FPlace Pool(int32 Number)
	{
		GloamFish::FPlace Out;
		Out.HeroSeed = 7919 * (1 + Number / 40);
		Out.Floor = 2 + Number % 40;
		Out.Seed = GloamDice::FloorNumber(static_cast<uint32>(Number / GloamDice::Hands) * 31u + 5u, Number % GloamDice::Hands);
		Out.Biome = static_cast<EGloamBiome>(Number % GloamCount<EGloamBiome>());
		Out.Watch = static_cast<EGloamWatch>((Number / 3) % static_cast<int32>(EGloamWatch::Count));
		Out.Weather = static_cast<EGloamWeather>((Number / 7) % static_cast<int32>(EGloamWeather::Count));
		return Out;
	}

	// A player who hears the hum, needs a quarter of a second for everything and lets a running fish run, or does not.
	struct FPlayed { float Seconds = 0.f; GloamFish::FLine::ETell End = GloamFish::FLine::ETell::Nothing; };
	FPlayed Play(float Fight, int32 Seed, bool bLetsRun)
	{
		constexpr float Frame = 1.f / 60.f;
		constexpr int32 Late = 15;
		using ETell = GloamFish::FLine::ETell;
		GloamFish::FLine Line;
		Line.Begin(Fight, Seed);
		bool Meant[Late] = {};
		bool bWants = true;
		FPlayed Out;
		for (int32 Step = 0; Step < 60 * 90; ++Step)
		{
			if (Line.IsHumming()) { bWants = false; }
			else if (Line.Strain() <= 0.3f) { bWants = true; }
			if (bLetsRun && Line.Runs()) { bWants = false; }
			const bool bPull = Meant[Step % Late];
			Meant[Step % Late] = bWants;
			Out.End = Line.Step(Frame, bPull);
			Out.Seconds += Frame;
			if (Out.End == ETell::Landed || Out.End == ETell::Snapped || Out.End == ETell::Slipped) { break; }
		}
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingKindsTest, "Gloamdelve.Fishing.Kinds", GloamFishingTestsLocal::Flags)
bool FGloamFishingKindsTest::RunTest(const FString& Parameters)
{
	const TArray<GloamFish::FKind>& Kinds = GloamFish::Kinds();
	TestEqual(TEXT("Thirty kinds"), Kinds.Num(), GloamFish::NumKinds);
	TSet<FName> Ids;
	TSet<FString> Names;
	const TSet<FName> Foods = { TEXT("BrownEel"), TEXT("LampCrab"), TEXT("Herring"), TEXT("GlassShrimp"), TEXT("BlindCarp"), TEXT("Mussel") };
	for (const GloamFish::FKind& One : Kinds)
	{
		const FString Who = One.Id.ToString();
		Ids.Add(One.Id);
		Names.Add(One.Name.ToString());
		TestTrue(Who + TEXT(" lives somewhere, at some hour, in some weather"), One.Regions != 0 && (One.Watches & 0xFu) != 0 && (One.Weathers & 0x7Fu) != 0);
		TestTrue(Who + TEXT(" weighs something"), One.Least > 0.f && One.Most > One.Least && One.Most <= GloamFish::MostWeight);
		TestTrue(Who + TEXT(" has words, a draw and a food"), !One.Words.IsEmpty() && One.Draws != 0 && Foods.Contains(One.Food));
		TestTrue(Who + TEXT(" fights within reason"), One.Often > 0.f && One.Fight >= 0.f && One.Fight <= 1.f);
		TestTrue(Who + TEXT(" can be told where to find"), !GloamFish::PlaceWords(One).IsEmpty());
		TestTrue(Who + TEXT(" is found by its name"), GloamFish::Find(One.Id) == &One);
	}
	TestEqual(TEXT("No name twice"), Ids.Num(), Kinds.Num());
	TestEqual(TEXT("and none that reads the same"), Names.Num(), Kinds.Num());
	TestTrue(TEXT("Nobody is nobody"), GloamFish::Find(NAME_None) == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingBitesTest, "Gloamdelve.Fishing.Bites", GloamFishingTestsLocal::Flags)
bool FGloamFishingBitesTest::RunTest(const FString& Parameters)
{
	int32 None = 0, Foreign = 0, Few = 0, Same = 0;
	for (int32 Biome = 0; Biome <= GloamCount<EGloamBiome>(); ++Biome)
	{
		GloamFish::FPlace Place;
		Place.bHarbour = Biome == GloamCount<EGloamBiome>();
		if (!Place.bHarbour && Biome == GloamIndex(EGloamBiome::Salt)) { continue; }           // there is no pool on the salt
		Place.Biome = Place.bHarbour ? EGloamBiome::DrownedHalls : static_cast<EGloamBiome>(Biome);
		TSet<FName> Met;
		TSet<FName> Still;
		for (int32 Watch = 0; Watch < static_cast<int32>(EGloamWatch::Count); ++Watch)
		{
			for (int32 Weather = 0; Weather < static_cast<int32>(EGloamWeather::Count); ++Weather)
			{
				Place.Watch = static_cast<EGloamWatch>(Watch);
				Place.Weather = static_cast<EGloamWeather>(Weather);
				for (int32 Hero = 1; Hero <= 40; ++Hero)
				{
					Place.HeroSeed = Hero * 104729;
					Place.Floor = 1 + Hero % 40;
					const TArray<const GloamFish::FKind*> May = GloamFish::BitesAt(Place);
					None += May.Num() == 0 ? 1 : 0;
					for (const GloamFish::FKind* One : May)
					{
						Foreign += (One->Regions & GloamFish::RegionBit(Place)) == 0 ? 1 : 0;
						Met.Add(One->Id);
						if (Watch == 0 && Weather == 0) { Still.Add(One->Id); }
					}
				}
			}
		}
		Few += Met.Num() < 4 ? 1 : 0;
		Same += Met.Num() == Still.Num() ? 1 : 0;
	}
	TestEqual(TEXT("Something always bites"), None, 0);
	TestEqual(TEXT("and it lives there"), Foreign, 0);
	TestEqual(TEXT("Every region has four kinds at least"), Few, 0);
	TestEqual(TEXT("and hours or weather bring others everywhere"), Same, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingOwnKindTest, "Gloamdelve.Fishing.OwnKind", GloamFishingTestsLocal::Flags)
bool FGloamFishingOwnKindTest::RunTest(const FString& Parameters)
{
	int32 Twice = 0, Boss = 0, Elsewhere = 0, NotOnce = 0;
	TSet<FName> Ever;
	for (int32 Hero = 1; Hero <= 60; ++Hero)
	{
		for (int32 Stretch = 0; Stretch < 8; ++Stretch)
		{
			TArray<FName> Road;
			for (int32 Step = 1; Step <= GloamConst::BossEvery; ++Step)
			{
				const FName Own = GloamFish::OwnOf(Hero * 7919, Stretch * GloamConst::BossEvery + Step);
				if (Step == GloamConst::BossEvery) { Boss += Own.IsNone() ? 0 : 1; continue; }
				Twice += Own.IsNone() || Road.Contains(Own) ? 1 : 0;
				Road.Add(Own);
				Ever.Add(Own);
			}
			for (int32 Step = 1; Step < GloamConst::BossEvery; ++Step)
			{
				GloamFish::FPlace Place = GloamFishingTestsLocal::Pool(Hero * 50 + Stretch * 5 + Step);
				Place.HeroSeed = Hero * 7919;
				Place.Floor = Stretch * GloamConst::BossEvery + Step;
				int32 Own = 0;
				for (int32 Index = 0; Index < GloamFish::CatchesEach; ++Index)
				{
					const GloamFish::FCatch One = GloamFish::CatchOf(Place, Index);
					if (One.bOwn) { ++Own; Elsewhere += One.Fish == Road[Step - 1] ? 0 : 1; }
					else { Elsewhere += Road.Contains(One.Fish) ? 1 : 0; }
				}
				NotOnce += Own == 1 ? 0 : 1;
			}
		}
	}
	TestEqual(TEXT("Four floors of a road have four kinds of their own"), Twice, 0);
	TestEqual(TEXT("A floor with a boss has none"), Boss, 0);
	TestEqual(TEXT("Nobody meets them in another pool of that road"), Elsewhere, 0);
	TestEqual(TEXT("and in their own just once"), NotOnce, 0);
	TestEqual(TEXT("Sooner or later every kind is one of these"), Ever.Num(), GloamFish::NumKinds);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingCatchesTest, "Gloamdelve.Fishing.Catches", GloamFishingTestsLocal::Flags)
bool FGloamFishingCatchesTest::RunTest(const FString& Parameters)
{
	using namespace GloamFishingTestsLocal;
	using EOdd = GloamFish::EOdd;
	int32 Casts = 0, Odd = 0, Other = 0, Bad = 0, HomeBad = 0;
	int32 Kinds[8] = {};
	for (int32 Number = 0; Number < 8000; ++Number)
	{
		GloamFish::FPlace Place = Pool(Number);
		if (Place.Floor % GloamConst::BossEvery == 0) { continue; }
		for (int32 Index = 0; Index < GloamFish::CatchesEach; ++Index)
		{
			const GloamFish::FCatch One = GloamFish::CatchOf(Place, Index);
			const GloamFish::FCatch Again = GloamFish::CatchOf(Place, Index);
			++Casts;
			Other += One.Fish != Again.Fish || One.Odd != Again.Odd || One.Weight != Again.Weight || One.Wait != Again.Wait || One.Stir != Again.Stir ? 1 : 0;
			if (One.Odd != EOdd::None) { ++Odd; ++Kinds[static_cast<int32>(One.Odd)]; Bad += One.Fish.IsNone() ? 0 : 1; }
			else
			{
				const GloamFish::FKind* Kind = GloamFish::Find(One.Fish);
				Bad += Kind && One.Weight >= Kind->Least && One.Weight <= Kind->Most && One.Fight >= 0.f && One.Fight <= 1.f ? 0 : 1;
			}
			Bad += One.Stir.Size() <= 0.86 && One.Nibbles >= 1 && One.Nibbles <= 2 ? 0 : 1;
		}
		Place.bHarbour = true;
		for (int32 Index = 0; Index < GloamFish::CatchesEach; ++Index)
		{
			const GloamFish::FCatch One = GloamFish::CatchOf(Place, Index);
			HomeBad += One.bOwn || One.Odd == EOdd::Eel || One.Odd == EOdd::Chest ? 1 : 0;
		}
	}
	const float Share = static_cast<float>(Odd) / FMath::Max(1, Casts);
	TestTrue(FString::Printf(TEXT("One cast in twelve is something else (%.4f)"), Share), FMath::Abs(Share - 1.f / GloamFish::OddOneIn) < 0.008f);
	TestTrue(TEXT("A lens, a chest and an eel, each of them"), Kinds[static_cast<int32>(EOdd::Lens)] > 200 && Kinds[static_cast<int32>(EOdd::Chest)] > 200 && Kinds[static_cast<int32>(EOdd::Eel)] > 200);
	TestEqual(TEXT("Asked again it is the same"), Other, 0);
	TestEqual(TEXT("Weights and waits stay within the table"), Bad, 0);
	TestEqual(TEXT("Nothing bites a hero at the harbor"), HomeBad, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingLineTest, "Gloamdelve.Fishing.Line", GloamFishingTestsLocal::Flags)
bool FGloamFishingLineTest::RunTest(const FString& Parameters)
{
	using namespace GloamFishingTestsLocal;
	using ETell = GloamFish::FLine::ETell;
	int32 NotLanded = 0, TooShort = 0, TooLong = 0;
	float Least = 1000.f, Most = 0.f;
	for (int32 Number = 0; Number < 900; ++Number)
	{
		const GloamFish::FCatch Catch = GloamFish::CatchOf(Pool(Number), Number % GloamFish::CatchesEach);
		const FPlayed Run = Play(Catch.Fight, Number * 31 + 7, Number % 2 == 0);
		NotLanded += Run.End == ETell::Landed ? 0 : 1;
		// From the cast to the shore: the wait, a third of a second to feel the bite, and the pull.
		const float Whole = GloamFish::WaitFor(Catch, Number % 3 == 0 ? Catch.Stir : -Catch.Stir) + 0.35f + Run.Seconds;
		Least = FMath::Min(Least, Whole);
		Most = FMath::Max(Most, Whole);
		TooShort += Whole < 9.f ? 1 : 0;
		TooLong += Whole > 27.f ? 1 : 0;
	}
	AddInfo(FString::Printf(TEXT("A catch takes %.1f to %.1f seconds"), Least, Most));
	TestEqual(TEXT("Whoever lets go when it hums lands them all"), NotLanded, 0);
	TestEqual(TEXT("No catch is over in a blink"), TooShort, 0);
	TestEqual(TEXT("and none takes for ever"), TooLong, 0);

	// Whoever never lets go: how long does it hum before the line parts?
	float Shortest = 1000.f;
	int32 Held = 0;
	int32 Unwarned = 0;
	for (int32 Seed = 1; Seed <= 200; ++Seed)
	{
		GloamFish::FLine Line;
		Line.Begin(1.f, Seed);
		float Hum = 0.f, SinceWarning = -1.f;
		for (int32 Step = 0; Step < 4000; ++Step)
		{
			const ETell News = Line.Step(0.01f, true);
			if (Line.IsHumming()) { Hum += 0.01f; }
			if (SinceWarning >= 0.f) { SinceWarning += 0.01f; }
			if (News == ETell::RunSoon) { SinceWarning = 0.f; }
			if (News == ETell::Run) { Unwarned += SinceWarning < 0.5f ? 1 : 0; SinceWarning = -1.f; }
			if (News == ETell::Snapped) { ++Held; Shortest = FMath::Min(Shortest, Hum); }
			if (News == ETell::Snapped || News == ETell::Landed) { break; }
		}
	}
	TestTrue(TEXT("A strong fish breaks the line of whoever only pulls"), Held > 150);
	TestTrue(FString::Printf(TEXT("The hum leaves half a second (%.2f)"), Shortest), Shortest >= 0.5f);
	TestEqual(TEXT("Every run is shown half a second before"), Unwarned, 0);

	GloamFish::FLine Slack;
	Slack.Begin(0.2f, 5);
	float Until = 0.f;
	while (Until < 20.f && Slack.Step(0.05f, false) != ETell::Slipped) { Until += 0.05f; }
	TestTrue(TEXT("A line that nobody pulls lets the fish go"), Until > 4.f && Until < 8.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingSaveTest, "Gloamdelve.Fishing.Save", GloamFishingTestsLocal::Flags)
bool FGloamFishingSaveTest::RunTest(const FString& Parameters)
{
	FGloamHeroSave Hero;
	Hero.Id = FGuid::NewGuid();
	Hero.HeroSeed = 4711;
	Hero.FloorVisits = 12;
	const FName Sprat = TEXT("LanternSprat");
	GloamFish::FNews News = GloamFish::Note(Hero.Below, Sprat, 0.2f);
	TestTrue(TEXT("The first is new"), News.bNew && !News.bBest);
	News = GloamFish::Note(Hero.Below, Sprat, 0.1f);
	TestTrue(TEXT("A smaller one is neither"), !News.bNew && !News.bBest);
	News = GloamFish::Note(Hero.Below, Sprat, 0.3f);
	TestTrue(TEXT("A heavier one is a record"), !News.bNew && News.bBest);
	TestEqual(TEXT("Three caught"), Hero.Below.FishCaught.FindRef(Sprat), 3);
	TestEqual(TEXT("three held"), Hero.Below.FishHeld.FindRef(Sprat), 3);
	TestEqual(TEXT("one kind known"), GloamFish::Known(Hero.Below), 1);
	GloamFish::Note(Hero.Below, TEXT("NoSuchFish"), 5.f);
	TestFalse(TEXT("What is no kind leaves nothing behind"), Hero.Below.FishCaught.Contains(TEXT("NoSuchFish")));

	TestEqual(TEXT("Three catches at the dock"), GloamFish::LeftAtHarbour(Hero), GloamFish::CatchesEach);
	for (int32 Time = 0; Time < 5; ++Time) { GloamFish::UseAtHarbour(Hero); }
	TestEqual(TEXT("and then none"), GloamFish::LeftAtHarbour(Hero), 0);
	++Hero.FloorVisits;
	TestEqual(TEXT("until he has been on another floor"), GloamFish::LeftAtHarbour(Hero), GloamFish::CatchesEach);

	Hero.Below.HarbourFished = -2000000000;
	Hero.Below.HarbourFishedOn = Hero.FloorVisits;
	Hero.Below.FishBest.Add(Sprat, 1.0e9f);
	GloamBelow::Repair(Hero);
	TestEqual(TEXT("An absurd number does no harm"), GloamFish::LeftAtHarbour(Hero), GloamFish::CatchesEach);
	Hero.Below.HarbourFished = 2000000000;
	GloamBelow::Repair(Hero);
	TestEqual(TEXT("in either direction"), GloamFish::LeftAtHarbour(Hero), 0);
	TestFalse(TEXT("A sprat of a million tons is forgotten"), Hero.Below.FishBest.Contains(Sprat));
	TestEqual(TEXT("but the sprats are not"), Hero.Below.FishCaught.FindRef(Sprat), 3);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamFishingWallTest, "Gloamdelve.Fishing.Wall", GloamFishingTestsLocal::Flags)
bool FGloamFishingWallTest::RunTest(const FString& Parameters)
{
	FGloamHeroSave Hero;
	for (const GloamFish::FKind& One : GloamFish::Kinds()) { GloamFish::Note(Hero.Below, One.Id, One.Most); }
	GloamFish::Note(Hero.Below, TEXT("TinHerring"), 0.2f);
	FGloamHarbourSave Harbour;
	TestEqual(TEXT("One of each goes up"), GloamFish::Hang(Hero, Harbour.Fish), GloamFish::NumKinds);
	TestEqual(TEXT("The second herring stays in the bucket"), Hero.Below.FishHeld.FindRef(TEXT("TinHerring")), 1);
	TestEqual(TEXT("and it is the only one"), Hero.Below.FishHeld.Num(), 1);
	TestEqual(TEXT("Nothing goes up twice"), GloamFish::Hang(Hero, Harbour.Fish), 0);
	TestEqual(TEXT("A full wall"), GloamFish::LuckOf(Harbour.Fish), GloamFish::LuckEach * GloamFish::NumKinds, 0.0001f);
	TestTrue(TEXT("stays far below what the harbor may give"), GloamFish::LuckOf(Harbour.Fish) <= GloamHarbour::MostLuck * 0.25f);
	Harbour.Fish.Add(TEXT("SunMullet"), -5.f);
	Harbour.Fish.Add(NAME_None, 1.f);
	Harbour.Fish.Add(TEXT("KindOfLater"), 2.f);
	GloamHarbour::Repair(Harbour);
	TestTrue(TEXT("A broken weight is mended"), Harbour.Fish.FindRef(TEXT("SunMullet")) > 0.f);
	TestFalse(TEXT("Nobody is no fish"), Harbour.Fish.Contains(NAME_None));
	TestTrue(TEXT("A kind of a later version is kept"), Harbour.Fish.Contains(TEXT("KindOfLater")));
	TestEqual(TEXT("and counts for nothing"), GloamFish::LuckOf(Harbour.Fish), GloamFish::LuckEach * GloamFish::NumKinds, 0.0001f);
	return true;
}

#endif
