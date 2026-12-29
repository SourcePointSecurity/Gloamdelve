// What a floor sounds like while nothing happens: tables and plain rules. See GloamHums.h.
#include "Rules/GloamHums.h"

#include "Rules/GloamDice.h"
#include "Rules/GloamVoices.h"

namespace GloamHumsLocal
{
	using GloamConditions::ERule;

	constexpr float HalfDown = 0.94387f;                // one half tone, and two
	constexpr float WholeDown = 0.89090f;
	constexpr float HalfUp = 1.05946f;
	constexpr EGloamFar NoFar = static_cast<EGloamFar>(255);

	// What a state of a region adds to the sound of the place. The hum of the region itself goes on below it.
	struct FStateRow
	{
		ERule Rule;
		EGloamHum Hum;                                  // Count: none
		float Loud;
		float Pitch;                                    // of the music
		float Dull;                                     // Hz, 0: clear
		float Bed;
		float Notes;
		float Least;                                    // danger the music never falls below
		float FarPace;
		EGloamFar FarA;
		EGloamFar FarB;
	};

	const FStateRow StateRows[] =
	{
		{ ERule::LowWater,     EGloamHum::Drips,     0.60f, 1.f,       0.f,    0.75f, 0.90f, 0.f,   1.4f, EGloamFar::CaveDrips,   EGloamFar::StoneFall },
		{ ERule::HighWater,    EGloamHum::Lap,       0.70f, 1.f,       2600.f, 1.00f, 0.85f, 0.f,   1.0f, EGloamFar::WaterLap,    EGloamFar::BubbleRun },
		{ ERule::Silted,       EGloamHum::Count,     0.f,   HalfDown,  1500.f, 1.00f, 0.60f, 0.f,   0.6f, EGloamFar::DeepBoom,    EGloamFar::WoodCreak },
		{ ERule::InFlower,     EGloamHum::Blossom,   0.65f, HalfUp,    0.f,    0.85f, 1.15f, 0.f,   0.9f, EGloamFar::WaterLap,    EGloamFar::GlassChime },
		{ ERule::DyingBack,    EGloamHum::Crackle,   0.45f, HalfDown,  0.f,    0.90f, 0.70f, 0.f,   1.1f, EGloamFar::WoodCreak,   EGloamFar::WindHowl },
		{ ERule::Overgrown,    EGloamHum::Leaves,    0.65f, 1.f,       2200.f, 1.00f, 0.80f, 0.f,   1.2f, EGloamFar::FarCry,      EGloamFar::WoodCreak },
		{ ERule::GoneCold,     EGloamHum::Frost,     0.55f, WholeDown, 2400.f, 0.80f, 0.55f, 0.f,   0.9f, EGloamFar::IceGroan,    EGloamFar::MetalGroan },
		{ ERule::Overpressure, EGloamHum::Hiss,      0.70f, HalfUp,    0.f,    1.00f, 0.80f, 0.18f, 1.6f, EGloamFar::SteamSigh,   EGloamFar::PumpThud },
		{ ERule::Leaking,      EGloamHum::Drips,     0.50f, 1.f,       0.f,    0.90f, 0.90f, 0.f,   1.2f, EGloamFar::SteamSigh,   EGloamFar::CaveDrips },
		{ ERule::Singing,      EGloamHum::Glass,     0.75f, HalfUp,    0.f,    0.70f, 1.20f, 0.f,   1.2f, EGloamFar::GlassChime,  EGloamFar::StarHum },
		{ ERule::Broken,       EGloamHum::Count,     0.f,   HalfDown,  0.f,    0.90f, 0.75f, 0.f,   1.5f, EGloamFar::StoneFall,   EGloamFar::GlassChime },
		{ ERule::Milky,        EGloamHum::Fog,       0.45f, 1.f,       1700.f, 1.00f, 0.80f, 0.f,   0.7f, EGloamFar::WhaleCall,   EGloamFar::HullKnock },
		{ ERule::Stopped,      EGloamHum::Count,     0.f,   WholeDown, 0.f,    0.70f, 0.40f, 0.f,   0.4f, EGloamFar::StarHum,     EGloamFar::MetalGroan },
		{ ERule::Turning,      EGloamHum::Clockwork, 0.75f, 1.f,       0.f,    0.90f, 1.05f, 0.10f, 1.1f, EGloamFar::StarHum,     EGloamFar::ChainRattle },
		{ ERule::FallenStar,   EGloamHum::Crackle,   0.45f, HalfUp,    0.f,    1.00f, 1.00f, 0.f,   1.1f, EGloamFar::DeepBoom,    EGloamFar::StarHum },
		{ ERule::InkFlood,     EGloamHum::Lap,       0.60f, HalfDown,  1800.f, 1.00f, 0.70f, 0.f,   1.1f, EGloamFar::InkGurgle,   EGloamFar::WaterLap },
		{ ERule::Burnt,        EGloamHum::Crackle,   0.75f, HalfDown,  0.f,    0.90f, 0.55f, 0.f,   1.2f, EGloamFar::PageFall,    EGloamFar::WoodCreak },
		{ ERule::GoodOrder,    EGloamHum::Clockwork, 0.50f, 1.f,       0.f,    0.95f, 1.20f, 0.f,   0.8f, EGloamFar::FarBell,     EGloamFar::PageFall },
		{ ERule::Thaw,         EGloamHum::Drips,     0.75f, HalfUp,    0.f,    0.90f, 1.05f, 0.f,   1.3f, EGloamFar::CaveDrips,   EGloamFar::IceGroan },
		{ ERule::DeepFreeze,   EGloamHum::Frost,     0.75f, WholeDown, 0.f,    0.85f, 0.70f, 0.f,   1.0f, EGloamFar::IceGroan,    EGloamFar::WindHowl },
		{ ERule::PumpsRunning, EGloamHum::Stream,    0.55f, 1.f,       0.f,    0.95f, 0.90f, 0.12f, 1.4f, EGloamFar::PumpThud,    EGloamFar::MetalGroan },
		{ ERule::LampsLit,     EGloamHum::Count,     0.f,   1.f,       0.f,    0.95f, 1.15f, 0.f,   1.1f, EGloamFar::TramBell,    EGloamFar::FarBell },
		{ ERule::LampsOut,     EGloamHum::Count,     0.f,   HalfDown,  1900.f, 1.00f, 0.50f, 0.f,   0.7f, EGloamFar::NightCall,   EGloamFar::RopeCreak },
		{ ERule::CrackedBell,  EGloamHum::Drips,     0.75f, 1.f,       0.f,    0.95f, 0.80f, 0.f,   1.4f, EGloamFar::GlassChime,  EGloamFar::DeepBoom },
		{ ERule::Dreaming,     EGloamHum::Blossom,   0.35f, HalfDown,  1500.f, 1.05f, 1.00f, 0.f,   0.7f, EGloamFar::SlowBreath,  EGloamFar::WhaleCall },
		{ ERule::Restless,     EGloamHum::Count,     0.f,   HalfUp,    0.f,    1.00f, 0.75f, 0.20f, 1.7f, EGloamFar::DeepBoom,    EGloamFar::SlowBreath },
		{ ERule::Feverish,     EGloamHum::Hiss,      0.55f, HalfUp,    2600.f, 1.00f, 0.85f, 0.10f, 1.2f, EGloamFar::SteamSigh,   EGloamFar::DeepBoom },
		{ ERule::DustWind,     EGloamHum::Wind,      0.80f, HalfDown,  2200.f, 0.80f, 0.60f, 0.10f, 1.2f, EGloamFar::WindHowl,    EGloamFar::GrainRun },
		{ ERule::Mirror,       EGloamHum::Lap,       0.45f, HalfUp,    0.f,    0.80f, 1.20f, 0.f,   0.8f, EGloamFar::WaterLap,    EGloamFar::GullFar },
		{ ERule::NightFrost,   EGloamHum::Frost,     0.60f, WholeDown, 0.f,    0.80f, 0.85f, 0.f,   0.9f, EGloamFar::HullKnock,   EGloamFar::IceGroan },
		{ ERule::InBud,        EGloamHum::Blossom,   0.60f, HalfUp,    0.f,    0.90f, 1.15f, 0.f,   0.9f, EGloamFar::CaveDrips,   EGloamFar::RootGroan },
		{ ERule::Drought,      EGloamHum::Crackle,   0.50f, HalfDown,  0.f,    0.85f, 0.70f, 0.f,   1.2f, EGloamFar::WoodCreak,   EGloamFar::RootGroan },
		{ ERule::RootWar,      EGloamHum::Growth,    1.00f, 1.f,       0.f,    1.00f, 0.80f, 0.22f, 1.9f, EGloamFar::RootGroan,   EGloamFar::DeepBoom },
	};
	static_assert(UE_ARRAY_COUNT(StateRows) == static_cast<int32>(ERule::Count), "one row of sound for each state of a region");

	const FStateRow* StateOf(ERule Rule)
	{
		for (const FStateRow& Row : StateRows) { if (Row.Rule == Rule) { return &Row; } }
		return nullptr;
	}

	const TCHAR* const HumNames[] =
	{
		TEXT("Rain"), TEXT("Fog"), TEXT("Storm"), TEXT("Wind"), TEXT("Heat"), TEXT("Snow"),
		TEXT("Night"), TEXT("Lap"), TEXT("Stream"), TEXT("Deep"), TEXT("Sluice"), TEXT("Furnace"), TEXT("Fan"),
		TEXT("Street"), TEXT("Heart"), TEXT("Grit"), TEXT("Growth"),
		TEXT("Crackle"), TEXT("Frost"), TEXT("Drips"), TEXT("Hiss"), TEXT("Glass"), TEXT("Leaves"), TEXT("Blossom"), TEXT("Clockwork"),
		TEXT("Draught"), TEXT("Barge"), TEXT("Rumble")
	};
	static_assert(UE_ARRAY_COUNT(HumNames) == GloamHums::Num, "one name for each hum");

	const TCHAR* const PhraseNames[] = { TEXT("Arrive"), TEXT("Calm"), TEXT("Hour"), TEXT("Turn"), TEXT("Find") };
	static_assert(UE_ARRAY_COUNT(PhraseNames) == static_cast<int32>(EGloamPhrase::Count), "one name for each short tune");

	void Raise(GloamHums::FMix& Out, EGloamHum Which, float Level)
	{
		if (Which < EGloamHum::Count) { Out.Of(Which) = FMath::Max(Out.Of(Which), FMath::Clamp(Level, 0.f, 1.f)); }
	}
	float Duller(float A, float B) { return A <= 0.f ? B : B <= 0.f ? A : FMath::Min(A, B); }
}

EGloamHum GloamHums::OfWeather(EGloamWeather Weather)
{
	const int32 Row = static_cast<int32>(Weather) - 1;
	return Row >= 0 && Weather < EGloamWeather::Count ? static_cast<EGloamHum>(Row) : EGloamHum::Count;
}
static_assert(static_cast<int32>(EGloamHum::Rain) == static_cast<int32>(EGloamWeather::Rain) - 1 && static_cast<int32>(EGloamHum::Fog) == static_cast<int32>(EGloamWeather::Fog) - 1
	&& static_cast<int32>(EGloamHum::Storm) == static_cast<int32>(EGloamWeather::Storm) - 1 && static_cast<int32>(EGloamHum::Wind) == static_cast<int32>(EGloamWeather::Wind) - 1
	&& static_cast<int32>(EGloamHum::Heat) == static_cast<int32>(EGloamWeather::HotSun) - 1 && static_cast<int32>(EGloamHum::Snow) == static_cast<int32>(EGloamWeather::Snow) - 1, "the hums of the weather in its order");

EGloamHum GloamHums::OfMachine(EGloamMachineKind Kind)
{
	switch (Kind)
	{
	case EGloamMachineKind::Sluice:  return EGloamHum::Sluice;
	case EGloamMachineKind::Furnace: return EGloamHum::Furnace;
	case EGloamMachineKind::Fan:     return EGloamHum::Fan;
	default:                         return EGloamHum::Count;
	}
}

namespace GloamHumsLocal
{
	// The first sound carries the room. A quieter second sound hints at what
	// stands behind it, such as a mill wheel, dry reeds or a boat against a pier.
	using B = EGloamBiome;
	using H = EGloamHum;
	struct FRoomTone { B Region; H Main; H Detail; };
	constexpr FRoomTone Rooms[] = {
		{ B::DrownedHalls,     H::Drips,      H::Lap },
		{ B::KelpGardens,      H::Leaves,     H::Stream },
		{ B::BoilerDeeps,      H::Furnace,    H::Hiss },
		{ B::GlassReef,        H::Glass,      H::Lap },
		{ B::StarVault,        H::Night,      H::Glass },
		{ B::InkArchive,       H::Draught,    H::Drips },
		{ B::FrostedPumps,     H::Frost,      H::Sluice },
		{ B::Town,             H::Street,     H::Lap },
		{ B::Maw,              H::Heart,      H::Rumble },
		{ B::Salt,             H::Grit,       H::Drips },
		{ B::Rootwell,         H::Growth,     H::Leaves },
		{ B::AshQuay,          H::Furnace,    H::Lap },
		{ B::PearlCourt,       H::Glass,      H::Street },
		{ B::BlackOrchard,     H::Leaves,     H::Night },
		{ B::WhiteFerry,       H::Frost,      H::Barge },
		{ B::BrassAbbey,       H::Clockwork,  H::Draught },
		{ B::MoonMarket,       H::Street,     H::Night },
		{ B::CoralGrave,       H::Lap,        H::Growth },
		{ B::StormLoom,        H::Fan,        H::Hiss },
		{ B::PaleLibrary,      H::Draught,    H::Frost },
		{ B::Hive,             H::Heart,      H::Fan },
		{ B::StarPrison,       H::Rumble,     H::Glass },
		{ B::EmberMill,        H::Crackle,    H::Clockwork },
		{ B::LanternFen,       H::Blossom,    H::Drips },
		{ B::BoneFlats,        H::Grit,       H::Draught },
		{ B::EchoWells,        H::Drips,      H::Glass },
		{ B::NeedleSea,        H::Frost,      H::Lap },
		{ B::TarWharf,         H::Hiss,       H::Barge },
		{ B::TideClock,        H::Clockwork,  H::Sluice },
		{ B::LastLight,        H::Stream,     H::Glass },
		{ B::SableDelta,       H::Stream,     H::Grit },
		{ B::OpalMine,         H::Glass,      H::Grit },
		{ B::CrowsNest,        H::Draught,    H::Barge },
		{ B::VerdantEngine,    H::Furnace,    H::Growth },
		{ B::RimeTemple,       H::Frost,      H::Glass },
		{ B::SunkenThrone,     H::Lap,        H::Heart },
		{ B::WhaleRoad,        H::Lap,        H::Rumble },
		{ B::CopperMarsh,      H::Drips,      H::Hiss },
		{ B::MirrorDock,       H::Glass,      H::Barge },
		{ B::KilnBay,          H::Furnace,    H::Grit },
		{ B::PoppyBanks,       H::Blossom,    H::Leaves },
		{ B::CompassCourt,     H::Clockwork,  H::Street },
		{ B::MothBelfry,       H::Night,      H::Clockwork },
		{ B::CandleDrift,      H::Crackle,    H::Draught },
		{ B::JettyNine,        H::Barge,      H::Street },
		{ B::EelRun,           H::Stream,     H::Hiss },
		{ B::LilySteps,        H::Lap,        H::Blossom },
		{ B::Sundial,          H::Grit,       H::Clockwork },
		{ B::MarbleBaths,      H::Hiss,       H::Lap },
		{ B::GullRookery,      H::Draught,    H::Lap },
		{ B::Fumarole,         H::Rumble,     H::Hiss },
		{ B::SpindleWood,      H::Leaves,     H::Clockwork },
		{ B::RubyFissure,      H::Crackle,    H::Glass },
		{ B::PaperFleet,       H::Draught,    H::Leaves },
		{ B::Cistern,          H::Drips,      H::Sluice },
		{ B::CoralKilns,       H::Furnace,    H::Crackle },
		{ B::ReefHunt,         H::Barge,      H::Rumble },
		{ B::WindFarm,         H::Fan,        H::Draught },
		{ B::UrchinBed,        H::Growth,     H::Grit },
		{ B::AmberWake,        H::Heart,      H::Crackle },
		{ B::ChalkMaze,        H::Grit,       H::Rumble },
		{ B::MoonPool,         H::Night,      H::Lap },
		{ B::PumiceReach,      H::Sluice,     H::Rumble },
		{ B::DyeWorks,         H::Sluice,     H::Street },
		{ B::SwordGarden,      H::Draught,    H::Glass },
		{ B::Icebreaker,       H::Frost,      H::Rumble },
		{ B::ConchHall,        H::Draught,    H::Heart },
		{ B::SharkTeeth,       H::Rumble,     H::Stream },
		{ B::OysterBanks,      H::Lap,        H::Grit },
		{ B::ThunderHead,      H::Rumble,     H::Fan },
		{ B::GlassComet,       H::Glass,      H::Hiss },
		{ B::WorldAnchor,      H::Clockwork,  H::Rumble },
	};
	static_assert(UE_ARRAY_COUNT(Rooms) == GloamCount<EGloamBiome>());
	static_assert([]()
	{
		for (int32 I = 0; I < GloamCount<EGloamBiome>(); ++I)
		{
			const FRoomTone& R = Rooms[I];
			if (GloamIndex(R.Region) != I || R.Main == R.Detail || R.Main == H::Deep || R.Detail == H::Deep) { return false; }
			// Weather is decided by the sky and roof, not by the room.
			if (R.Main <= H::Snow || R.Detail <= H::Snow || R.Main >= H::Count || R.Detail >= H::Count) { return false; }
		}
		return true;
	}(), "Two dry-land sounds per place, in region order");
}

EGloamHum GloamHums::OfRegion(EGloamBiome Biome)
{
	return Biome < EGloamBiome::Count ? GloamHumsLocal::Rooms[GloamIndex(Biome)].Main : EGloamHum::Count;
}

EGloamHum GloamHums::OfWater(EGloamWater Water, bool bRuns)
{
	if (Water == EGloamWater::Dry || Water >= EGloamWater::Count) { return EGloamHum::Count; }
	return bRuns ? EGloamHum::Stream : EGloamHum::Lap;
}

void GloamHums::Mix(const FAsk& Ask, FMix& Out)
{
	using namespace GloamHumsLocal;
	Out = FMix();
	// Weather is where the sky is; the harbour always has one over it.
	const bool bOpen = Ask.bHome || Ask.Light != EGloamSkyLight::Roof;
	const EGloamWeather Weather = bOpen ? Ask.Weather : EGloamWeather::None;
	Raise(Out, OfWeather(Weather), Weather == EGloamWeather::Storm ? 0.95f : Weather == EGloamWeather::Rain ? 0.80f : Weather == EGloamWeather::Wind ? 0.80f : 0.60f);
	if (Weather == EGloamWeather::Storm || Weather == EGloamWeather::Snow) { Raise(Out, EGloamHum::Wind, Weather == EGloamWeather::Storm ? 0.45f : 0.20f); }
	else if (bOpen && !Ask.bHome && Weather == EGloamWeather::None) { Raise(Out, EGloamHum::Wind, 0.18f); }           // open air is never quite still
	if (Ask.bBelow) { for (float& One : Out.Level) { One *= 0.3f; } }               // through the ceiling

	// The hour. Bad weather sends whatever sings at night home.
	const bool bRough = Weather == EGloamWeather::Rain || Weather == EGloamWeather::Storm || Weather == EGloamWeather::Snow;
	if (Ask.Watch == EGloamWatch::Dark && !bRough) { Raise(Out, EGloamHum::Night, bOpen ? 0.60f : 0.38f); }
	if (Ask.Watch == EGloamWatch::Rising && !Ask.bHome) { Raise(Out, EGloamHum::Lap, 0.32f); }
	if (Ask.Watch == EGloamWatch::Ebb && !bOpen) { Raise(Out, EGloamHum::Drips, 0.30f); }

	if (!Ask.bHome)
	{
		if (Ask.Place >= 0 && Ask.Place < GloamCount<EGloamBiome>())
		{
			const FRoomTone& Room = Rooms[Ask.Place];
			Raise(Out, Room.Main, 0.55f);
			if (!Ask.bBoss && !Ask.bUnder)
			{
				// The second voice sits farther away on some floors. It yields
				// first to weather, moving terrain and a change of watch.
				const uint32 Distance = (static_cast<uint32>(Ask.Seed) * 2654435761u) >> 28;
				Raise(Out, Room.Detail, .13f + .007f * Distance);
			}
		}
		if (const FStateRow* Row = StateOf(Ask.Rule)) { Raise(Out, Row->Hum, Row->Loud); }
		if (Ask.Journey == EGloamJourney::Barge) { Raise(Out, EGloamHum::Barge, 0.85f); }
		if (Ask.Journey == EGloamJourney::Falling) { Raise(Out, EGloamHum::Rumble, 0.80f); }
	}

	// Through water only the deep is left; a boss is to be heard above everything.
	for (float& One : Out.Level) { One *= Ask.bUnder ? 0.22f : Ask.bBoss ? 0.55f : 1.f; }
	if (Ask.bUnder) { Out.Of(EGloamHum::Deep) = 0.95f; }

	int32 Count = 0;
	for (const float One : Out.Level) { Count += One > 0.f ? 1 : 0; }
	while (Count > MostInAir)
	{
		int32 Least = INDEX_NONE;
		for (int32 Index = 0; Index < Num; ++Index) { if (Out.Level[Index] > 0.f && (Least == INDEX_NONE || Out.Level[Index] < Out.Level[Least])) { Least = Index; } }
		Out.Level[Least] = 0.f;
		--Count;
	}
}

FGloamMood GloamHums::MoodOf(const FAsk& Ask)
{
	using namespace GloamHumsLocal;
	FGloamMood Mood;
	Mood.Tune = Ask.Seed;
	const bool bOpen = Ask.bHome || (Ask.Light != EGloamSkyLight::Roof && !Ask.bBelow);
	const FStateRow* Row = Ask.bHome ? nullptr : StateOf(Ask.Rule);
	if (Row)
	{
		Mood.Pitch = Row->Pitch;
		Mood.Dull = Row->Dull;
		Mood.Bed = Row->Bed;
		Mood.Notes = Row->Notes;
		Mood.Least = Row->Least;
		Mood.FarPace = Row->FarPace;
		Mood.FarA = Row->FarA;
		Mood.FarB = Row->FarB;
		Mood.FarShare = 0.45f;
	}
	switch (Ask.Watch)
	{
	case EGloamWatch::Still:  Mood.Notes *= 0.90f; Mood.FarPace *= 0.8f; break;
	case EGloamWatch::Rising: Mood.Notes *= 1.05f; Mood.FarPace *= 1.1f; break;
	case EGloamWatch::Dark:
		Mood.Pitch *= HalfDown;
		Mood.Notes *= 0.85f;
		if (!Row || Mood.FarB == NoFar) { Mood.FarA = EGloamFar::NightCall; }
		Mood.FarB = EGloamFar::NightCall;                                    // something calls, whatever the state is
		Mood.FarShare = FMath::Max(Mood.FarShare, 0.35f);
		break;
	case EGloamWatch::Ebb:    Mood.Bed *= 0.85f; Mood.FarPace *= 1.2f; break;
	default: break;
	}
	if (bOpen)
	{
		switch (Ask.Weather)
		{
		case EGloamWeather::Rain:   Mood.Notes *= 0.85f; break;
		case EGloamWeather::Fog:    Mood.Dull = Duller(Mood.Dull, 1900.f); Mood.FarPace *= 0.8f; break;
		case EGloamWeather::Storm:
			// Thunder that is far away; the strokes that hurt are told by whoever throws them.
			Mood.Notes *= 0.70f;
			Mood.Least = FMath::Max(Mood.Least, 0.15f);
			Mood.FarA = EGloamFar::Thunder;
			Mood.FarB = Mood.FarB == NoFar ? EGloamFar::Thunder : Mood.FarB;
			Mood.FarShare = 0.75f;
			Mood.FarPace *= 1.5f;
			break;
		case EGloamWeather::HotSun: Mood.Bed *= 0.90f; Mood.FarPace *= 0.7f; break;
		case EGloamWeather::Snow:   Mood.Dull = Duller(Mood.Dull, 2600.f); Mood.FarPace *= 0.6f; Mood.bSnow = true; break;
		default: break;
		}
	}
	if (!Ask.bHome && Ask.Journey == EGloamJourney::Barge) { Mood.Least = FMath::Max(Mood.Least, 0.30f); }
	if (!Ask.bHome && Ask.Journey == EGloamJourney::Falling) { Mood.Least = FMath::Max(Mood.Least, 0.70f); }
	if (Ask.bUnder)
	{
		Mood.Dull = 620.f;
		Mood.Notes *= 0.7f;
		Mood.FarA = EGloamFar::WhaleCall;
		Mood.FarB = EGloamFar::BubbleRun;
		Mood.FarShare = 0.8f;
	}
	if (Ask.bBoss) { Mood.Dull = Ask.bUnder ? Mood.Dull : 0.f; Mood.Least = 0.f; }          // a boss has music of his own, and he is heard clearly
	Mood.Pitch = FMath::Clamp(Mood.Pitch, LowestPitch, HighestPitch);
	Mood.Bed = FMath::Clamp(Mood.Bed, 0.4f, 1.2f);
	Mood.Notes = FMath::Clamp(Mood.Notes, 0.3f, 1.3f);
	Mood.Least = FMath::Clamp(Mood.Least, 0.f, 0.8f);
	Mood.FarPace = FMath::Clamp(Mood.FarPace, 0.3f, 2.4f);
	return Mood;
}

const TCHAR* GloamHums::Name(EGloamHum Which) { return Which < EGloamHum::Count ? GloamHumsLocal::HumNames[static_cast<int32>(Which)] : TEXT("None"); }
const TCHAR* GloamHums::Name(EGloamPhrase Which) { return Which < EGloamPhrase::Count ? GloamHumsLocal::PhraseNames[static_cast<int32>(Which)] : TEXT("None"); }

EGloamHum GloamHums::Find(const FString& Word)
{
	for (int32 Index = 0; Index < Num; ++Index) { if (Word.Equals(GloamHumsLocal::HumNames[Index], ESearchCase::IgnoreCase)) { return static_cast<EGloamHum>(Index); } }
	return EGloamHum::Count;
}

EGloamPhrase GloamHums::FindPhrase(const FString& Word)
{
	for (int32 Index = 0; Index < static_cast<int32>(EGloamPhrase::Count); ++Index) { if (Word.Equals(GloamHumsLocal::PhraseNames[Index], ESearchCase::IgnoreCase)) { return static_cast<EGloamPhrase>(Index); } }
	return EGloamPhrase::Count;
}

// Steps rather than leaps, one leap at most, and it ends on the lowest note of the scale or the one a third above it. Its own dice
// from the floor number: hearing it moves nobody else's.
GloamHums::FTune GloamHums::TuneOf(int32 Seed)
{
	FTune Out;
	const FRandomStream Dice(static_cast<int32>(GloamDice::Stir(static_cast<uint32>(Seed) ^ 0x54756E65u)));
	Out.Num = 4 + Dice.RandHelper(3);
	int32 Step = 10 + Dice.RandHelper(5);
	const int32 LeapAt = 1 + Dice.RandHelper(Out.Num - 2);
	int32 Way = Dice.RandHelper(2) == 0 ? 1 : -1;
	for (int32 Index = 0; Index < Out.Num; ++Index)
	{
		if (Index > 0)
		{
			if (Dice.FRand() < 0.35f) { Way = -Way; }
			Step += Way * (Index == LeapAt ? 2 + Dice.RandHelper(2) : 1);
			if (Step < 9 || Step > 17) { Way = -Way; Step += Way * 4; }
			Step = FMath::Clamp(Step, 9, 17);
		}
		Out.Step[Index] = Step;
		const float Roll = Dice.FRand();
		Out.Beats[Index] = Roll < 0.45f ? 1.f : Roll < 0.70f ? 0.5f : Roll < 0.88f ? 1.5f : 2.f;
	}
	Out.Step[Out.Num - 1] = Out.Step[Out.Num - 2] >= 13 ? 15 : Dice.RandHelper(3) == 0 ? 11 : 10;
	Out.Beats[Out.Num - 1] = 2.f;
	return Out;
}

bool GloamHums::IsSame(const FTune& A, const FTune& B)
{
	if (A.Num != B.Num) { return false; }
	for (int32 Index = 0; Index < A.Num; ++Index) { if (A.Step[Index] != B.Step[Index] || A.Beats[Index] != B.Beats[Index]) { return false; } }
	return true;
}

bool GloamHums::FCalm::Step(float Danger, float DeltaTime)
{
	Rest = FMath::Max(0.f, Rest - DeltaTime);
	if (Danger > 0.10f)
	{
		Worst = FMath::Max(Worst, Danger);
		Fought += DeltaTime;
		return false;
	}
	const bool bHard = Worst >= 0.45f && Fought >= CalmAfter && Rest <= 0.f;
	Worst = Fought = 0.f;
	if (bHard) { Rest = CalmRest; }
	return bHard;
}
