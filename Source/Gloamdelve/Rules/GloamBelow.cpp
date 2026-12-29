#include "Rules/GloamBelow.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamFirsts.h"

#include "Foes/GloamWildRules.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFish.h"

#define LOCTEXT_NAMESPACE "GloamBelow"

namespace GloamBelowLocal
{
	using EPart = GloamBelow::EPart;
	constexpr int32 Parts = static_cast<int32>(EPart::Count);
	constexpr int32 Weathers = static_cast<int32>(EGloamWeather::Count);
	constexpr float HarbourShare = 0.6f;                // so often the next open floor has the weather of the harbour
	constexpr float TurnShare = 0.35f;                  // of the floors with open sky on which the weather turns
	constexpr int32 MostFish = 9999;

	uint32& Opened()
	{
		static uint32 Bits = 0;
		return Bits;
	}

	static_assert(static_cast<int32>(EGloamWatch::Count) == static_cast<int32>(GloamWildRules::EWatch::Count)
		&& static_cast<int32>(EGloamWatch::Rising) == static_cast<int32>(GloamWildRules::EWatch::Rising)
		&& static_cast<int32>(EGloamWatch::Dark) == static_cast<int32>(GloamWildRules::EWatch::Dark), "The animals keep the same hours");

	bool Hits(const GloamBelow::FAsk& Ask, EPart Part, GloamDice::EWho Who, int32 Which = 0)
	{
		const GloamBelow::FRow& One = GloamBelow::Row(Part);
		return GloamBelow::IsOpen(Part) && Ask.Floor >= One.FromFloor && GloamDice::Stream(Ask.Seed, Who, Which).FRand() < One.Share;
	}

	EGloamWeather PickWeather(FRandomStream& Rng, EGloamBiome Biome, EGloamWeather Not = EGloamWeather::Count)
	{
		float Sum = 0.f;
		for (int32 Index = 0; Index < Weathers; ++Index) { if (Index != static_cast<int32>(Not)) { Sum += GloamBelow::WeatherShare(Biome, static_cast<EGloamWeather>(Index)); } }
		float Left = Rng.FRand() * Sum;
		for (int32 Index = 0; Index < Weathers; ++Index)
		{
			const EGloamWeather One = static_cast<EGloamWeather>(Index);
			const float Share = One == Not ? 0.f : GloamBelow::WeatherShare(Biome, One);
			if (Share <= 0.f) { continue; }
			if ((Left -= Share) <= 0.f) { return One; }
		}
		return EGloamWeather::None;
	}

	void RepairFish(TMap<FName, int32>& Fish)
	{
		for (auto It = Fish.CreateIterator(); It; ++It)
		{
			if (It.Key().IsNone() || It.Value() <= 0) { It.RemoveCurrent(); }
			else { It.Value() = FMath::Min(It.Value(), MostFish); }
		}
	}
}

// ---------------------------------------------------------------- The list

const GloamBelow::FRow& GloamBelow::Row(EPart Part)
{
	// Sky: of the floors between two bosses in regions that may lie open. Journeys: of those that are neither boss floor nor the
	// first behind one. Sunk: of the floors with levels. Border: of the first floors behind a boss. Walker: of the open floors.
	static const FRow List[] =
	{
		{ TEXT("Sky"), 0.375f, GloamFirsts::Floor(EGloamFirst::Weather) },
		{ TEXT("Weather"), 1.f, GloamFirsts::Floor(EGloamFirst::Weather) },
		{ TEXT("Watches"), 1.f, 1 },
		{ TEXT("Harbour"), 1.f, 1 },
		{ TEXT("Machine"), 1.f, GloamFirsts::Floor(EGloamFirst::Machine) },              // its share stands in the floor menu
		{ TEXT("Sunk"), 0.125f, GloamFirsts::Floor(EGloamFirst::Sunk) },
		{ TEXT("Barge"), 0.06f, GloamFirsts::Floor(EGloamFirst::Barge) },
		{ TEXT("Falling"), 0.05f, GloamFirsts::Floor(EGloamFirst::Falling) },
		{ TEXT("Border"), 0.4f, GloamFirsts::Floor(EGloamFirst::Border) },
		{ TEXT("Arena"), 1.f, 5 },
		{ TEXT("Walker"), 1.f / 12.f, GloamFirsts::Floor(EGloamFirst::Walker) },
		{ TEXT("Shoal"), 1.f / 15.f, GloamFirsts::Floor(EGloamFirst::Shoal) },
		{ TEXT("Fishing"), 0.25f, GloamFirsts::Floor(EGloamFirst::Fishing) },
	};
	static_assert(UE_ARRAY_COUNT(List) == GloamBelowLocal::Parts, "One row for each part");
	return List[FMath::Clamp(static_cast<int32>(Part), 0, GloamBelowLocal::Parts - 1)];
}

void GloamBelow::Open(EPart Part) { if (Part < EPart::Count) { GloamBelowLocal::Opened() |= 1u << static_cast<int32>(Part); } }
void GloamBelow::Shut(EPart Part) { if (Part < EPart::Count) { GloamBelowLocal::Opened() &= ~(1u << static_cast<int32>(Part)); } }
bool GloamBelow::IsOpen(EPart Part) { return Part < EPart::Count && (GloamBelowLocal::Opened() & (1u << static_cast<int32>(Part))) != 0; }

// ---------------------------------------------------------------- What a floor is

GloamBelow::FAsk GloamBelow::AskOf(const FGloamHeroSave& Hero, int32 Floor, int32 Seed, EGloamBiome Biome)
{
	FAsk Ask;
	Ask.Floor = FMath::Max(1, Floor);
	Ask.Seed = Seed;
	Ask.Biome = Biome;
	if (Ask.Floor > GloamConst::BossEvery) { Ask.Before = GloamChart::BiomeAt(Hero, Ask.Floor - 1); }
	Ask.Harbour = Hero.Below.HarbourWeather;
	Ask.Watch = WatchAt(Hero.Below.WatchClock);
	return Ask;
}

FGloamBelowFacts GloamBelow::Of(const FAsk& Ask)
{
	using namespace GloamBelowLocal;
	using EWho = GloamDice::EWho;
	FGloamBelowFacts Out;
	if (IsOpen(EPart::Watches)) { Out.Watch = Ask.Watch; }
	const int32 Step = (FMath::Max(1, Ask.Floor) - 1) % GloamConst::BossEvery;
	const bool bBoss = Step == GloamConst::BossEvery - 1;
	const bool bLevels = Ask.Levels > 1;

	// Each fact has dice of its own, so one that is opened later moves no other, except where the two shut each other out.
	if (!bBoss && Step > 0 && !Ask.bNeedsPlan && !IsAlwaysOpen(Ask.Biome) && Ask.Biome != EGloamBiome::Rootwell && Ask.Biome != EGloamBiome::Maw)
	{
		if (Hits(Ask, EPart::Barge, EWho::Journey, 0)) { Out.Journey = EGloamJourney::Barge; }
		else if (Hits(Ask, EPart::Falling, EWho::Journey, 1)) { Out.Journey = EGloamJourney::Falling; }
		if (Out.HasOwnPlan()) { return Out; }           // nothing else has time or room beside a journey
	}

	if (IsOpen(EPart::Sky) && (IsAlwaysOpen(Ask.Biome) || (!bBoss && MayBeOpen(Ask.Biome) && Hits(Ask, EPart::Sky, EWho::Sky))))
	{
		FRandomStream Rng = GloamDice::Stream(Ask.Seed, EWho::Sky, 1);
		Out.Light = static_cast<EGloamSkyLight>(1 + Rng.RandHelper(static_cast<int32>(EGloamSkyLight::Count) - 1));
	}
	if (Out.IsOpenSky() && IsOpen(EPart::Weather))
	{
		FRandomStream Rng = GloamDice::Stream(Ask.Seed, EWho::Weather);
		const bool bAsHome = Rng.FRand() < HarbourShare;
		Out.Weather = PickWeather(Rng, Ask.Biome);
		if (bAsHome && Ask.Harbour != EGloamWeather::None && WeatherShare(Ask.Biome, Ask.Harbour) > 0.f) { Out.Weather = Ask.Harbour; }
		Out.WindYaw = Rng.FRandRange(-180.f, 180.f);
		// Not in a boss fight: there the weather is part of what the hero prepared for.
		if (!bBoss && Rng.FRand() < TurnShare)
		{
			Out.NextWeather = PickWeather(Rng, Ask.Biome, Out.Weather);
			Out.TurnsIn = Rng.FRandRange(120.f, 300.f);
		}
	}

	if (bBoss)
	{
		if (IsOpen(EPart::Arena)) { Out.Arena = GloamDice::Stream(Ask.Seed, EWho::Arena).RandHelper(3); }
		return Out;
	}
	if (Ask.bMachine && IsOpen(EPart::Machine) && Ask.Floor >= Row(EPart::Machine).FromFloor)
	{
		Out.Machine = static_cast<EGloamMachineKind>(1 + GloamDice::Stream(Ask.Seed, EWho::Machine).RandHelper(static_cast<int32>(EGloamMachineKind::Count) - 1));
	}
	// Two waters with different rules on one floor would only confuse: with a sluice no level is sunk.
	if (bLevels && Ask.Biome != EGloamBiome::Salt && Hits(Ask, EPart::Sunk, EWho::Sunk))
	{
		Out.SunkLevel = 1 + GloamDice::Stream(Ask.Seed, EWho::Sunk, 1).RandHelper(Ask.Levels - 1);
		if (Out.Machine == EGloamMachineKind::Sluice) { Out.Machine = EGloamMachineKind::Fan; }
	}
	if (Step == 0 && Ask.Before < EGloamBiome::Count && Ask.Before != Ask.Biome && Hits(Ask, EPart::Border, EWho::Border)) { Out.Border = Ask.Before; }
	Out.bWalker = Out.IsOpenSky() && !bLevels && Hits(Ask, EPart::Walker, EWho::Walker);
	Out.bShoal = !Out.bWalker && Hits(Ask, EPart::Shoal, EWho::Shoal);
	Out.bFishing = Ask.Biome != EGloamBiome::Salt && Hits(Ask, EPart::Fishing, EWho::Pool);
	return Out;
}

// ---------------------------------------------------------------- Regions

bool GloamBelow::IsAlwaysOpen(EGloamBiome Biome)
{
	switch (Biome)
	{
	case EGloamBiome::Salt:
	case EGloamBiome::WhiteFerry:
	case EGloamBiome::StormLoom:
	case EGloamBiome::BoneFlats:
	case EGloamBiome::NeedleSea:
	case EGloamBiome::TideClock:
	case EGloamBiome::LastLight:
	case EGloamBiome::SableDelta:
	case EGloamBiome::CrowsNest: return true;
	default: return false;
	}
}

bool GloamBelow::MayBeOpen(EGloamBiome Biome)
{
	switch (Biome)
	{
	case EGloamBiome::Town:                             // a ceiling of glass is what this one is about
	case EGloamBiome::Maw:                              // inside the sleeper
	case EGloamBiome::Hive:
	case EGloamBiome::BrassAbbey:
	case EGloamBiome::StarPrison:
	case EGloamBiome::EchoWells:
	case EGloamBiome::Rootwell: return false;           // at the bottom of a well
	default: return Biome < EGloamBiome::Count;
	}
}

float GloamBelow::WeatherShare(EGloamBiome Biome, EGloamWeather Weather)
{
	if (!MayBeOpen(Biome) || Weather >= EGloamWeather::Count) { return 0.f; }
	if (const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome))
	{
		if (Land->Weather == Weather) { return 4.8f; }
		if (Land->Weather == EGloamWeather::Snow && Weather == EGloamWeather::HotSun) { return 0.f; }
		if (Weather == EGloamWeather::Snow && (Land->Weather == EGloamWeather::HotSun || Land->Stone == EGloamBiome::BoilerDeeps || Biome == EGloamBiome::EmberMill)) { return 0.f; }
		if (Weather == EGloamWeather::None) { return 0.8f; }
		return Weather == EGloamWeather::Wind || Weather == EGloamWeather::Fog ? 1.f : 0.45f;
	}
	switch (Weather)
	{
	case EGloamWeather::None: return Biome == EGloamBiome::Salt ? 0.5f : 1.5f;
	case EGloamWeather::Rain: return Biome == EGloamBiome::Salt ? 0.3f : Biome == EGloamBiome::DrownedHalls || Biome == EGloamBiome::KelpGardens ? 1.6f : Biome == EGloamBiome::FrostedPumps ? 0.4f : 1.f;
	case EGloamWeather::Fog: return Biome == EGloamBiome::KelpGardens || Biome == EGloamBiome::InkArchive ? 1.5f : 0.9f;
	case EGloamWeather::Storm: return Biome == EGloamBiome::StarVault || Biome == EGloamBiome::BoilerDeeps ? 1.4f : 0.8f;
	case EGloamWeather::Wind: return Biome == EGloamBiome::Salt ? 2.f : 1.f;
	case EGloamWeather::HotSun: return Biome == EGloamBiome::Salt ? 2.f : Biome == EGloamBiome::FrostedPumps ? 0.f : Biome == EGloamBiome::GlassReef ? 1.4f : 0.7f;
	case EGloamWeather::Snow: return Biome == EGloamBiome::Salt || Biome == EGloamBiome::BoilerDeeps ? 0.f : Biome == EGloamBiome::FrostedPumps ? 3.f : 0.5f;
	default: return 0.f;
	}
}

// ---------------------------------------------------------------- The hour

float GloamBelow::Advance(float Clock, float Seconds)
{
	const float From = FMath::IsFinite(Clock) ? Clock : 0.f;
	const float More = FMath::IsFinite(Seconds) ? FMath::Max(0.f, Seconds) : 0.f;
	const float Now = FMath::Fmod(From + More, DaySeconds);
	return Now < 0.f ? Now + DaySeconds : Now;
}

EGloamWatch GloamBelow::WatchAt(float Clock) { return static_cast<EGloamWatch>(FMath::Clamp(static_cast<int32>(Advance(Clock, 0.f) / WatchSeconds), 0, 3)); }
EGloamWatch GloamBelow::NextWatch(EGloamWatch Watch) { return static_cast<EGloamWatch>((static_cast<int32>(Watch) + 1) % static_cast<int32>(EGloamWatch::Count)); }
float GloamBelow::WatchLeft(float Clock) { return WatchSeconds - FMath::Fmod(Advance(Clock, 0.f), WatchSeconds); }

// ---------------------------------------------------------------- Water

float GloamBelow::Pace(EGloamWater Water, bool bLarge)
{
	if (Water == EGloamWater::Deep) { return SwimPace; }
	return Water == EGloamWater::Knee && !bLarge ? KneePace : 1.f;
}

bool GloamBelow::IsWet(EGloamWater Water) { return Water > EGloamWater::Dry && Water < EGloamWater::Count; }
bool GloamBelow::IsShut(EGloamWater Water, bool bSwims) { return Water == EGloamWater::Deep && !bSwims; }

EGloamWeather GloamBelow::HarbourWeather(int32 HeroSeed, int32 Visit)
{
	// The rafts lie under the same sky as the halls next to them.
	FRandomStream Rng = GloamDice::Stream(HeroSeed, GloamDice::EWho::Weather, FMath::Max(0, Visit), 1);
	return GloamBelowLocal::PickWeather(Rng, EGloamBiome::DrownedHalls);
}

// ---------------------------------------------------------------- The save

void GloamBelow::TrimTravels(FGloamBelowSave& Save)
{
	int32 Favourites = 0;
	int32 Others = 0;
	// From the newest to the oldest: whoever is too many is one of the old ones.
	for (int32 Index = Save.Travels.Num() - 1; Index >= 0; --Index)
	{
		FGloamTravelEntry& One = Save.Travels[Index];
		if (One.bFavourite && ++Favourites > FGloamBelowSave::MostFavourites) { One.bFavourite = false; }
		if (!One.bFavourite && ++Others > FGloamBelowSave::MostTravels) { Save.Travels.RemoveAt(Index); }
	}
}

void GloamBelow::Repair(FGloamHeroSave& Hero)
{
	using namespace GloamBelowLocal;
	FGloamBelowSave& Save = Hero.Below;
	// A hero of an older version meets the new regions behind the next boss, so that nothing changes in the middle of five floors.
	const int32 Due = GloamChart::LandsFromFor(Hero);
	const bool bFits = Save.LandsFrom >= 1 && (Save.LandsFrom - 1) % GloamConst::BossEvery == 0 && Save.LandsFrom <= FMath::Max(Due, Hero.DeepestFloor + 2 * GloamConst::BossEvery);
	if (!bFits) { Save.LandsFrom = Due; }
	// Preserve a promised region, including a road chosen at the bell but not yet walked.
	const int32 Furthest = FMath::Max(Hero.CurrentFloor, Hero.DeepestFloor);
	const int32 Promised = Hero.Chart.Road == EGloamRoad::None ? 0 : FMath::Clamp(Hero.Chart.Stretch, 0, GloamChart::TopStretch);
	const int32 First = FMath::Clamp(FMath::Max(GloamChart::StretchOf(Furthest), Promised) + 1,
		GloamChart::RegionsFrom, GloamChart::TopStretch + 1);
	if (Save.AtlasFrom < GloamChart::RegionsFrom || Save.AtlasFrom > First)
	{
		Save.AtlasFrom = First;
		Save.AtlasRoute.Reset();
		if (First > GloamChart::RegionsFrom)
		{
			// Snapshot legacy roads before the rolling forty-road log forgets them. The new
			// chart must keep both a previously promised boss and the approach to that boss.
			const TArray<EGloamBiome> Old = GloamChart::BossRegions(Hero, First - 1);
			Save.AtlasRoute.SetNumZeroed(Old.Num());
			for (int32 At = GloamChart::RegionsFrom - 1; At < Old.Num(); ++At)
			{
				Save.AtlasRoute[At] = static_cast<uint8>(GloamIndex(Old[At]) + 1);
			}
		}
	}
	Save.SetSeals(Save.Seals() & GloamAtlas::All);
	if (Save.AtlasRoute.Num() > GloamChart::TopStretch) { Save.AtlasRoute.SetNum(GloamChart::TopStretch); }
	for (int32 Index = 0; Index < Save.AtlasRoute.Num(); ++Index)
	{
		uint8& Id = Save.AtlasRoute[Index];
		if (Index + 1 < GloamChart::RegionsFrom || Id > GloamCount<EGloamBiome>() || (Index + 1 < Save.AtlasFrom && Id > GloamAtlas::OldRegions)) { Id = 0; }
	}

	Save.WatchClock = Advance(Save.WatchClock, 0.f);
	if (Save.HarbourWeather >= EGloamWeather::Count) { Save.HarbourWeather = EGloamWeather::None; }
	Save.Travels.RemoveAll([](const FGloamTravelEntry& One) { return !One.Recipe.IsValid(); });
	for (FGloamTravelEntry& One : Save.Travels)
	{
		One.Seconds = FMath::IsFinite(One.Seconds) ? FMath::Max(0.f, One.Seconds) : 0.f;
		if (One.Weather >= EGloamWeather::Count) { One.Weather = EGloamWeather::None; }
		if (One.Light >= EGloamSkyLight::Count) { One.Light = EGloamSkyLight::Roof; }
		One.BestRarity = FMath::Clamp(One.BestRarity, 0, GloamCount<EGloamRarity>() - 1);
		One.BestFind.LeftInline(120);
	}
	TrimTravels(Save);
	RepairFish(Save.FishCaught);
	RepairFish(Save.FishHeld);
	GloamFish::Repair(Save);
	for (auto It = Save.FishBest.CreateIterator(); It; ++It) { if (It.Key().IsNone() || !FMath::IsFinite(It.Value()) || It.Value() <= 0.f || It.Value() > 1000.f) { It.RemoveCurrent(); } }
	if (Save.MarkVisit != Hero.FloorVisits || Save.MarkCell.X < 0 || Save.MarkCell.Y < 0 || Save.MarkCell.X >= GloamConst::MaxGrid || Save.MarkCell.Y >= GloamConst::MaxGrid)
	{
		Save.MarkVisit = 0;
		Save.MarkCell = FIntPoint(-1, -1);
	}
}

// ---------------------------------------------------------------- Words

FText GloamBelow::Name(EGloamWatch Watch)
{
	switch (Watch)
	{
	case EGloamWatch::Still:  return LOCTEXT("Still", "The Still Watch");
	case EGloamWatch::Rising: return LOCTEXT("Rising", "The Rising Watch");
	case EGloamWatch::Dark:   return LOCTEXT("Dark", "The Dark Watch");
	case EGloamWatch::Ebb:    return LOCTEXT("Ebb", "The Ebb Watch");
	default: return FText::GetEmpty();
	}
}

FText GloamBelow::Name(EGloamWeather Weather)
{
	switch (Weather)
	{
	case EGloamWeather::None:   return LOCTEXT("Calm", "Calm");
	case EGloamWeather::Rain:   return LOCTEXT("Rain", "Rain");
	case EGloamWeather::Fog:    return LOCTEXT("Fog", "Fog");
	case EGloamWeather::Storm:  return LOCTEXT("Storm", "Thunderstorm");
	case EGloamWeather::Wind:   return LOCTEXT("Wind", "Wind");
	case EGloamWeather::HotSun: return LOCTEXT("HotSun", "Hot sun");
	case EGloamWeather::Snow:   return LOCTEXT("Snow", "Snow");
	default: return FText::GetEmpty();
	}
}

FText GloamBelow::Name(EGloamSkyLight Light)
{
	switch (Light)
	{
	case EGloamSkyLight::Roof:    return LOCTEXT("Roof", "Under a roof");
	case EGloamSkyLight::Morning: return LOCTEXT("Morning", "Morning");
	case EGloamSkyLight::Noon:    return LOCTEXT("Noon", "Noon");
	case EGloamSkyLight::Dusk:    return LOCTEXT("Dusk", "Dusk");
	case EGloamSkyLight::Moon:    return LOCTEXT("Moon", "Moonlight");
	default: return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
