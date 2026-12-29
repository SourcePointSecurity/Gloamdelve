#include "Rules/GloamScore.h"

namespace GloamScoreLocal
{
	using GloamScore::FPlan;
	using GloamScore::Hz;
	using B = EGloamBiome;
	enum class EVoice : uint8 { Lute, Reed, Bow, Chime, Flute, Hammer, Lyre, Choir };
	using V = EVoice;
	struct FPort
	{
		B Region;
		float Root;
		int32 Scale;
		V Call;
		V Answer;
		int32 Tempo;
		int32 Meter;
		int32 Shape[5];
	};

	// Five scale degrees per octave. The floor's short incidental phrases use these
	// pitches too, so an arrival or a discovery can answer any of the long parts.
	constexpr int32 Steps[][5] = {
		{ 0, 3, 5, 7, 10 }, { 0, 2, 5, 7, 9 }, { 0, 1, 5, 7, 8 }, { 0, 4, 6, 7, 11 },
		{ 0, 2, 4, 7, 9 }, { 0, 2, 3, 7, 8 }, { 0, 2, 6, 7, 11 }, { 0, 3, 5, 8, 10 },
		{ 0, 2, 5, 7, 10 }, { 0, 1, 3, 7, 10 }, { 0, 4, 5, 7, 11 }, { 0, 3, 5, 7, 9 },
	};

	// The interval shape stays recognisable when the response moves to another
	// voice, starts on a different beat, or follows a different bass line.
	constexpr FPort Ports[] = {
		{ B::DrownedHalls, 55.00f, 0, V::Lute,   V::Choir,  78, 4, {0, 3, 2, 4, 1} },
		{ B::KelpGardens,  49.00f, 1, V::Flute,  V::Lyre,   86, 3, {2, 4, 5, 1, 0} },
		{ B::BoilerDeeps,  46.25f, 2, V::Hammer, V::Reed,   96, 4, {0, 0, 3, 1, 2} },
		{ B::GlassReef,    58.27f, 3, V::Chime,  V::Flute,  80, 5, {3, 5, 1, 4, 2} },
		{ B::StarVault,    51.91f, 8, V::Choir,  V::Chime,  70, 4, {0, 5, 4, 2, 3} },
		{ B::InkArchive,   43.65f, 5, V::Lyre,   V::Reed,   83, 3, {3, 2, 0, 1, 4} },
		{ B::FrostedPumps, 61.74f, 6, V::Chime,  V::Bow,    74, 4, {4, 3, 5, 2, 1} },
		{ B::Town,         58.27f, 4, V::Hammer, V::Lute,   95, 3, {0, 1, 4, 2, 3} },
		{ B::Maw,          41.20f, 9, V::Reed,   V::Choir,  72, 4, {1, 0, 1, 3, 2} },
		{ B::Salt,         49.00f, 8, V::Bow,    V::Flute,  78, 5, {2, 1, 0, 4, 3} },
		{ B::Rootwell,     38.89f, 7, V::Lute,   V::Bow,    87, 4, {0, 2, 1, 5, 4} },
		{ B::AshQuay,      51.91f, 9, V::Hammer, V::Bow,    92, 5, {0, 3, 0, 2, 1} },
		{ B::PearlCourt,   65.41f, 3, V::Lyre,   V::Choir,  75, 3, {4, 2, 5, 3, 1} },
		{ B::BlackOrchard, 43.65f, 7, V::Reed,   V::Lute,   85, 4, {3, 1, 0, 2, 4} },
		{ B::WhiteFerry,   49.00f, 5, V::Flute,  V::Bow,    71, 3, {0, 4, 2, 3, 1} },
		{ B::BrassAbbey,   46.25f, 8, V::Choir,  V::Hammer, 84, 4, {0, 2, 5, 3, 0} },
		{ B::MoonMarket,   58.27f, 1, V::Lute,   V::Chime,  96, 5, {3, 1, 5, 4, 0} },
		{ B::CoralGrave,   41.20f, 5, V::Choir,  V::Reed,   73, 3, {2, 0, 4, 3, 1} },
		{ B::StormLoom,    61.74f, 6, V::Hammer, V::Lyre,  100, 4, {4, 1, 3, 2, 5} },
		{ B::PaleLibrary,  55.00f, 5, V::Lyre,   V::Flute,  76, 3, {1, 3, 4, 1, 2} },
		{ B::Hive,         49.00f, 2, V::Reed,   V::Hammer, 99, 5, {1, 3, 1, 0, 4} },
		{ B::StarPrison,   46.25f, 6, V::Bow,    V::Chime,  80, 4, {3, 5, 0, 2, 1} },
		{ B::EmberMill,    55.00f, 0, V::Hammer, V::Lute,  101, 4, {0, 2, 4, 1, 3} },
		{ B::LanternFen,   51.91f,11, V::Flute,  V::Chime,  84, 3, {0, 3, 4, 5, 2} },
		{ B::BoneFlats,    38.89f, 2, V::Reed,   V::Bow,    81, 4, {0, 3, 1, 2, 0} },
		{ B::EchoWells,    58.27f, 8, V::Chime,  V::Reed,   77, 5, {3, 0, 3, 1, 4} },
		{ B::NeedleSea,    65.41f, 6, V::Bow,    V::Lyre,   80, 4, {4, 5, 2, 1, 3} },
		{ B::TarWharf,     43.65f,11, V::Lute,   V::Reed,   90, 3, {2, 5, 1, 3, 2} },
		{ B::TideClock,    55.00f,10, V::Hammer, V::Chime,  86, 5, {1, 2, 3, 1, 0} },
		{ B::LastLight,    49.00f, 4, V::Choir,  V::Lyre,   74, 4, {3, 4, 1, 2, 0} },
		{ B::SableDelta,   46.25f, 7, V::Flute,  V::Lute,   90, 3, {0, 2, 1, 4, 3} },
		{ B::OpalMine,     61.74f, 3, V::Chime,  V::Hammer, 93, 5, {1, 5, 2, 4, 3} },
		{ B::CrowsNest,    51.91f, 0, V::Bow,    V::Reed,   97, 3, {0, 4, 3, 2, 4} },
		{ B::VerdantEngine,41.20f,11, V::Reed,   V::Lyre,  100, 5, {0, 1, 3, 4, 2} },
		{ B::RimeTemple,   58.27f,10, V::Lyre,   V::Chime,  72, 4, {4, 2, 1, 5, 3} },
		{ B::SunkenThrone, 43.65f, 9, V::Choir,  V::Bow,    82, 4, {0, 5, 3, 4, 1} },
		{ B::WhaleRoad, 41.20f, 8, V::Choir, V::Reed, 69, 5, {0, 5, 3, 2, 1} },
		{ B::CopperMarsh, 46.25f, 11, V::Hammer, V::Flute, 92, 3, {2, 0, 1, 4, 2} },
		{ B::MirrorDock, 61.74f, 6, V::Chime, V::Lyre, 76, 5, {4, 2, 0, 2, 4} },
		{ B::KilnBay, 49.00f, 2, V::Hammer, V::Choir, 98, 4, {0, 2, 0, 3, 1} },
		{ B::PoppyBanks, 55.00f, 7, V::Flute, V::Choir, 74, 3, {4, 5, 1, 3, 2} },
		{ B::CompassCourt, 58.27f, 3, V::Lyre, V::Bow, 89, 4, {0, 4, 0, 5, 2} },
		{ B::MothBelfry, 65.41f, 5, V::Chime, V::Lute, 91, 5, {3, 1, 4, 0, 2} },
		{ B::CandleDrift, 51.91f, 1, V::Lute, V::Flute, 75, 3, {2, 4, 5, 2, 0} },
		{ B::JettyNine, 43.65f, 9, V::Hammer, V::Bow, 99, 4, {3, 0, 3, 2, 1} },
		{ B::EelRun, 46.25f, 6, V::Reed, V::Hammer, 96, 5, {0, 3, 1, 5, 4} },
		{ B::LilySteps, 58.27f, 4, V::Flute, V::Chime, 86, 3, {2, 1, 0, 5, 4} },
		{ B::Sundial, 55.00f, 10, V::Choir, V::Lute, 80, 4, {0, 0, 5, 3, 2} },
		{ B::MarbleBaths, 61.74f, 1, V::Lyre, V::Flute, 72, 5, {4, 1, 5, 3, 0} },
		{ B::GullRookery, 65.41f, 5, V::Reed, V::Flute, 94, 3, {4, 2, 5, 0, 3} },
		{ B::Fumarole, 38.89f, 2, V::Bow, V::Hammer, 97, 4, {0, 2, 2, 0, 1} },
		{ B::SpindleWood, 43.65f, 11, V::Lute, V::Reed, 85, 5, {1, 3, 2, 4, 5} },
		{ B::RubyFissure, 51.91f, 6, V::Chime, V::Bow, 89, 4, {5, 3, 1, 0, 3} },
		{ B::PaperFleet, 58.27f, 0, V::Flute, V::Hammer, 87, 3, {0, 4, 2, 0, 1} },
		{ B::Cistern, 41.20f, 7, V::Reed, V::Chime, 76, 5, {0, 3, 1, 2, 5} },
		{ B::CoralKilns, 55.00f, 10, V::Hammer, V::Lute, 101, 3, {0, 2, 3, 0, 4} },
		{ B::ReefHunt, 43.65f, 8, V::Bow, V::Lute, 90, 4, {1, 1, 3, 2, 0} },
		{ B::WindFarm, 49.00f, 11, V::Flute, V::Lyre, 93, 5, {1, 3, 5, 4, 0} },
		{ B::UrchinBed, 58.27f, 2, V::Lyre, V::Hammer, 99, 3, {4, 0, 4, 3, 1} },
		{ B::AmberWake, 51.91f, 7, V::Choir, V::Chime, 78, 4, {2, 0, 5, 3, 2} },
		{ B::ChalkMaze, 46.25f, 1, V::Lute, V::Bow, 81, 4, {3, 1, 3, 0, 2} },
		{ B::MoonPool, 65.41f, 3, V::Chime, V::Choir, 71, 5, {5, 4, 2, 1, 3} },
		{ B::PumiceReach, 43.65f, 9, V::Hammer, V::Lyre, 96, 3, {3, 4, 0, 2, 1} },
		{ B::DyeWorks, 55.00f, 5, V::Reed, V::Lute, 87, 4, {1, 0, 2, 4, 3} },
		{ B::SwordGarden, 61.74f, 11, V::Bow, V::Flute, 98, 5, {3, 1, 2, 0, 4} },
		{ B::Icebreaker, 46.25f, 6, V::Bow, V::Choir, 85, 3, {5, 0, 3, 4, 1} },
		{ B::ConchHall, 51.91f, 4, V::Reed, V::Bow, 79, 5, {1, 2, 5, 3, 0} },
		{ B::SharkTeeth, 38.89f, 9, V::Lute, V::Hammer, 99, 4, {3, 0, 4, 1, 3} },
		{ B::OysterBanks, 58.27f, 8, V::Lyre, V::Choir, 84, 3, {2, 4, 3, 5, 0} },
		{ B::ThunderHead, 49.00f, 2, V::Bow, V::Chime, 100, 5, {4, 1, 0, 3, 2} },
		{ B::GlassComet, 61.74f, 3, V::Lyre, V::Reed, 88, 3, {5, 4, 1, 3, 0} },
		{ B::WorldAnchor, 41.20f, 0, V::Choir, V::Hammer, 70, 4, {0, 5, 0, 3, 1} },
	};
	constexpr bool AllPorts()
	{
		for (int32 I = 0; I < GloamCount<B>(); ++I)
		{
			if (GloamIndex(Ports[I].Region) != I || Ports[I].Scale >= static_cast<int32>(UE_ARRAY_COUNT(Steps))) { return false; }
		}
		return true;
	}
	static_assert(UE_ARRAY_COUNT(Ports) == GloamCount<B>() && AllPorts());

	// One independent random stream per part. The left and right players make
	// the same choices. Panning and the tuning of bowed strings separate them.
	struct FDice
	{
		uint32 Value;
		int32 Pick(int32 Num)
		{
			Value = Value * 1664525u + 1013904223u;
			return static_cast<int32>((Value >> 8) % static_cast<uint32>(Num));
		}
	};
}

GloamScore::FPlan GloamScore::Write(int32 Region, int32 Floor, int32 Seed)
{
	using namespace GloamScoreLocal;
	FPlan Plan;
	Plan.Region = FMath::Clamp(Region, 0, GloamCount<B>() - 1);
	Plan.Floor = FMath::Max(1, Floor);
	const FPort& Port = Ports[Plan.Region];
	FDice Dice{ static_cast<uint32>(Seed) ^ (static_cast<uint32>(Plan.Floor) * 2654435761u) ^ (static_cast<uint32>(Plan.Region) * 2246822519u) };
	Dice.Pick(2);
	Plan.Pattern = Dice.Value;
	Plan.Beats = Port.Meter;
	const int32 Bpm = Port.Tempo + Dice.Pick(11) - 5 + (Plan.Floor % 5 == 0 ? 6 : 0);
	Plan.FramesPerBeat = FMath::RoundToInt32(60.f * GloamSynth::MusicRate / Bpm);
	Plan.Swing = 0.50f + 0.025f * Dice.Pick(5);
	Plan.bReverse = Dice.Pick(4) == 0;
	Plan.bTrade = Dice.Pick(3) == 0;
	constexpr int32 Changes[][4] = {
		{0, 3, 2, 0}, {0, 4, 1, 3}, {0, 1, 3, 2}, {0, 2, 4, 3},
		{0, 4, 2, 1}, {0, 2, 1, 4}, {0, 3, 4, 2}, {0, 1, 4, 0},
	};
	const int32* Progression = Changes[Dice.Pick(UE_ARRAY_COUNT(Changes))];
	for (int32 I = 0; I < 4; ++I) { Plan.Harmony[I] = Progression[I]; }
	for (int32 I = 0; I < 5; ++I) { Plan.Subject[I] = Port.Shape[Plan.bReverse ? 4 - I : I]; }
	// Leave the first and last degree intact. The middle changes one step at a time.
	const int32 Ornament = 1 + Dice.Pick(3);
	Plan.Subject[Ornament] = FMath::Clamp(Plan.Subject[Ornament] + (Dice.Pick(2) ? 1 : -1), 0, 6);
	return Plan;
}

int32 GloamScore::Bars(EGloamLayer Layer)
{
	// Four-bar cadences line up, but the three variations in the accompaniment
	// and four in the melody take 48 bars to come round together.
	return Layer == EGloamLayer::Bed ? 12 : Layer == EGloamLayer::Notes ? 16 : 8;
}

float GloamScore::Hz(int32 Region, int32 Step)
{
	using namespace GloamScoreLocal;
	const FPort& Port = Ports[FMath::Clamp(Region, 0, GloamCount<B>() - 1)];
	const int32 Degree = FMath::Max(Step, 0);
	return Port.Root * FMath::Pow(2.f, Degree / 5 + Steps[Port.Scale][Degree % 5] / 12.f);
}

GloamScore::FMix GloamScore::Balance(float Heat, bool bBoss)
{
	const float T = FMath::Clamp(Heat, 0.f, 1.f);
	// Pull melody and drums back to make room for the brass on a boss entrance.
	return { 0.82f - 0.25f * T, bBoss ? 0.35f : 0.51f + 0.07f * T,
		bBoss ? 0.38f + 0.13f * T : 0.68f * T, bBoss ? 0.60f + 0.24f * T : 0.f };
}

namespace GloamScoreLocal
{
	// Harmonic spectra. Fast transients are kept out of the bowed parts to leave
	// the first few milliseconds of a combat cue clear.
	constexpr float Gut[] = {1.f, 1.f, 2.f, .39f, 3.01f, .17f, 4.02f, .095f, 6.08f, .04f};
	constexpr float Cane[] = {1.f, 1.f, 2.f, .12f, 3.f, .39f, 5.f, .18f, 7.f, .065f};
	constexpr float String[] = {1.f, 1.f, 2.f, .47f, 3.f, .28f, 4.f, .13f, 5.f, .08f};
	constexpr float ReedPipe[] = {1.f, 1.f, 2.f, .15f, 3.f, .09f};
	constexpr float Horn[] = {1.f, 1.f, 2.f, .63f, 3.f, .37f, 4.f, .17f, 5.f, .10f};

	void Voice(FGloamTrack& T, V Player, float At, float Pitch, float Length, float Gain, float Ear)
	{
		switch (Player)
		{
		case V::Lute:
			T.Tone(Gut, At, 2.35f, Pitch, Pitch, Gain, .004f, 2.65f);
			T.Band(At, .057f, 1900.f, 850.f, 1.8f, .055f * Gain, .001f, 51.f);
			break;
		case V::Reed:
			T.Tone(Cane, At, Length, Pitch * .989f, Pitch, .95f * Gain, .075f, 1.4f);
			T.Tone(ReedPipe, At + .014f, Length, Pitch * 1.004f, Pitch, .23f * Gain, .18f, 1.35f);
			break;
		case V::Bow:
			T.Pad(At, Length + .30f, Pitch * (1.f + Ear * .0011f), Gain, .16f, .42f, .62f, 1.2f);
			T.Tone(String, At, Length, Pitch, Pitch * .998f, Gain * .23f, .067f, 1.5f);
			break;
		case V::Chime:
			T.Tone(GloamTones::Glass, At, 2.6f, Pitch, Pitch, Gain * .46f, .007f, 2.2f);
			T.Tone(ReedPipe, At + .009f, 3.35f, Pitch * .5f, Pitch * .5f, Gain * .63f, .03f, 1.52f);
			break;
		case V::Flute:
			T.Tone(ReedPipe, At, Length + .2f, Pitch * .995f, Pitch * 1.004f, Gain, .085f, 1.16f);
			T.Band(At, .30f, 2100.f, 1250.f, 1.4f, Gain * .047f, .04f, 12.f);
			break;
		case V::Hammer:
			T.Tone(GloamTones::Wood, At, 1.2f, Pitch, Pitch, Gain * .69f, .004f, 4.3f);
			T.Tone(Gut, At + .008f, 2.f, Pitch * .5f, Pitch * .5f, Gain * .73f, .009f, 2.45f);
			break;
		case V::Lyre:
			T.Tone(Gut, At, 2.7f, Pitch, Pitch, Gain * .65f, .014f, 1.82f);
			T.Tone(ReedPipe, At + .012f, 2.5f, Pitch * 2.004f, Pitch * 1.996f, Gain * .27f, .007f, 2.4f);
			break;
		case V::Choir:
			T.Pad(At, Length + .84f, Pitch * .5f, Gain * .97f, .39f, .74f, .54f, .44f);
			T.Pad(At + .069f, Length + .6f, Pitch * (1.f - Ear * .0019f), Gain * .45f, .42f, .65f, .23f, .81f);
			break;
		}
	}


	// Every third bar the room answers with a sound from one of its two
	// instruments. Their pitches belong to the current bass chord. They live
	// in the quiet part too, where the drums and horn are hardly audible.
	void Overtones(FGloamTrack& T, const FPlan& P, int32 I, float Beat, float Ear)
	{
		if (I % 3 != 0) { return; }
		const FPort& Port = Ports[P.Region];
		const V Player = (I % 2 == 0) != P.bTrade ? Port.Call : Port.Answer;
		const float Offset = static_cast<float>((P.Pattern >> (I + 1)) & 3u) * .13f;
		const float At = Beat * (P.Beats * I + .36f + Offset);
		const float Pan = 1.f + Ear * (I % 2 == 0 ? -.31f : .31f);
		const float Open = Hz(P.Region, 15 + P.Harmony[I % 4]);
		const float Fifth = Open * .75f;
		switch (Player)
		{
		case V::Lute:
			T.Tone(Gut, At, 1.35f, Fifth, Fifth, .16f * Pan, .009f, 3.5f);
			T.Tone(Gut, At + Beat * .48f, 1.9f, Open, Open, .14f, .012f, 2.7f);
			T.Tone(ReedPipe, At + Beat * 1.45f, 1.4f, Fifth * 2.f, Fifth * 2.f, .074f * (2.f - Pan), .024f, 3.2f);
			break;
		case V::Reed:
			T.Band(At, Beat, 530.f, 1320.f, 2.3f, .082f, .12f, 2.1f);
			T.Tone(Cane, At + .15f, 1.7f * Beat, Fifth * .975f, Fifth * 1.009f, .15f * Pan, .16f, .96f);
			break;
		case V::Bow:
			T.Pad(At, 2.3f * Beat, Open * (1.f + Ear * .0023f), .122f, .61f * Beat, Beat, .65f, .52f);
			T.Tone(String, At + Beat, Beat, Fifth * 1.025f, Fifth, .079f * Pan, .14f, .96f);
			break;
		case V::Chime:
			T.Tone(GloamTones::Glass, At, 2.8f, Open, Open, .135f * Pan, .009f, 1.2f);
			T.Tone(GloamTones::Glass, At + Beat * P.Swing, 2.4f, Fifth * 2.f, Fifth * 2.f, .073f * (2.f - Pan), .009f, 1.35f);
			break;
		case V::Flute:
			T.Hiss(At, .85f, 1200.f, 2500.f, 880.f, .03f, .08f, 3.3f);
			T.Tone(ReedPipe, At, Beat, Open * .99f, Open * 1.006f, .16f * Pan, .079f, 1.46f);
			T.Tone(ReedPipe, At + Beat, Beat, Fifth, Fifth * .986f, .135f, .1f, 1.51f);
			break;
		case V::Hammer:
			for (int32 Hit = 0; Hit < 3; ++Hit)
			{
				const float Pitch = Hit == 1 ? Fifth : Open;
				T.Tone(GloamTones::Wood, At + Hit * Beat / 3.f, .71f, Pitch, Pitch, (.21f - Hit * .044f) * Pan, .004f, 7.6f);
			}
			break;
		case V::Lyre:
			for (int32 Pluck = 0; Pluck < 4; ++Pluck)
			{
				const float Pitch = Hz(P.Region, 12 + P.Harmony[I % 4] + P.Subject[Pluck]);
				T.Tone(Gut, At + Pluck * .24f * Beat, 1.82f, Pitch, Pitch, .096f * (Pluck % 2 ? Pan : 2.f - Pan), .01f, 2.5f);
			}
			break;
		case V::Choir:
			T.Pad(At, 2.8f * Beat, Fifth * (1.f - Ear * .002f), .17f, .78f * Beat, Beat, .22f, .4f);
			T.Tone(ReedPipe, At + .24f, 1.9f * Beat, Open * 1.01f, Open, .107f * Pan, .28f, .54f);
			break;
		}
	}

	void Bed(FGloamTrack& T, const FPlan& P, int32 Count, float Beat, float Ear, FDice& Dice)
	{
		const float Bar = P.Beats * Beat;
		for (int32 I = 0; I < Count; ++I)
		{
			const float At = I * Bar;
			const int32 Low = P.Harmony[I % 4];
			const float Root = Hz(P.Region, Low);
			const float Rise = 0.7f * Beat;
			Overtones(T, P, I, Beat, Ear);
			// Sub bass is mono. The bowed fifth has a slow independent shimmer.
			T.Pad(At, Bar + Rise, Root, .61f, Rise, Rise, .56f, .17f);
			const float Bright = .31f + .04f * Dice.Pick(5);
			T.Pad(At + .065f, Bar + Rise, Root * 1.499f * (1.f + Ear * .0019f), .25f, Rise, Rise, Bright, .33f);
			if (I % 4 != 2)
			{
				const int32 Colour = (I / 4 + Dice.Pick(2)) % 2 == 0 ? 7 : 9;
				const float Top = Hz(P.Region, Low + Colour);
				T.Pad(At + Beat * .34f, Bar + Beat, Top * (1.f - Ear * .0014f), .17f, Beat, Beat, .38f, .51f);
			}
			if (I % 4 == 3)
			{
				T.Band(At + Bar * .38f, Bar * .78f, 450.f, 1450.f, 2.1f, .054f, Bar * .42f, 1.35f);
			}
		}
		T.Tame(3800.f);
	}

	void Notes(FGloamTrack& T, const FPlan& P, int32 Count, float Beat, float Ear, FDice& Dice)
	{
		const FPort& Port = Ports[P.Region];
		for (int32 I = 0; I < Count; ++I)
		{
			const bool Reply = I % 4 >= 2;
			const bool End = I % 2 == 1;
			const int32 Variation = I / 4;
			const V Lead = Reply != P.bTrade ? Port.Answer : Port.Call;
			const V Other = Reply != P.bTrade ? Port.Call : Port.Answer;
			const float Seat = 1.f + Ear * (Reply ? .22f : -.22f);
			const int32 Low = P.Harmony[I % 4];
			const float Bar = I * P.Beats * Beat;
			const int32 N = End ? 1 + Dice.Pick(2) : 3 + (P.Beats > 3 ? Dice.Pick(2) : 0);
			const bool Upbeat = (Reply && !End) || (Variation == 2 && !End);
			for (int32 J = 0; J < N; ++J)
			{
				const int32 Slot = (J * P.Beats) / N;
				const float Offset = J == 0 ? (Upbeat ? P.Swing : 0.f) : Dice.Pick(3) ? 0.f : P.Swing;
				const float At = Bar + Beat * (Slot + Offset) + Dice.Pick(16) * .001f;
				int32 D = End ? 3 + J : J;
				if (Reply) { D = 4 - D; }
				const int32 Motif = P.Subject[(D + (Variation == 2 ? 2 : 0)) % 5];
				const int32 Step = End && J == N - 1 ? 10 + Low : 10 + Motif + (Variation == 1 ? 1 : 0);
				const float Pitch = Hz(P.Region, Step) * (Variation == 3 && Reply ? .5f : 1.f);
				const float Gain = Seat * (J == 0 ? .66f : .53f) * (.91f + .02f * Dice.Pick(9));
				const float Length = Beat * (End ? 2.25f : 1.34f);
				Voice(T, Lead, At, Pitch, Length, Gain, Ear);
				if (Variation != 0 && !End && J == 1 && Dice.Pick(3) != 0)
				{
					Voice(T, Other, At + Beat * .35f, Hz(P.Region, Step + 1), .79f * Beat, Gain * .31f, Ear);
				}
			}
			if (End && Variation != 2)
			{
				Voice(T, Other, Bar + (P.Beats - .74f) * Beat, Hz(P.Region, Low + 7), Beat, .23f * (2.f - Seat), Ear);
			}
		}
		T.Space(.074f + .004f * Ear, .68f, .52f, .61f);
		T.Tame(6100.f);
	}

	// Each family favours a different subdivision. X is a drum, o a stick or
	// cup, + a brush. Read three, four or five pairs according to the meter.
	constexpr const char* Rhythm[] = {
		"X..+X.oo.+", // lute
		"X.o..+X.o+", // cane
		"X..o.+.oX.", // bow
		"X+.oX..o.o", // bell
		"X..+o+..X+", // flute
		"X.oX.oX.o+", // hammer
		"Xo..+o.Xo.", // lyre
		"X...o..+X.", // choir
	};
	static_assert(UE_ARRAY_COUNT(Rhythm) == static_cast<int32>(V::Choir) + 1);
	static_assert([]()
	{
		for (const char* Pattern : Rhythm)
		{
			if (Pattern[0] != 'X') { return false; }
			int32 Slots = 0;
			while (Pattern[Slots] != '\0')
			{
				const char Hit = Pattern[Slots++];
				if (Hit != 'X' && Hit != 'o' && Hit != '+' && Hit != '.') { return false; }
			}
			if (Slots != 10) { return false; }
		}
		return true;
	}(), "Each instrument needs a downbeat and ten subdivisions for the longest meter");

	void Pulse(FGloamTrack& T, const FPlan& P, int32 Count, float Beat, float Ear, FDice& Dice)
	{
		const FPort& Port = Ports[P.Region];
		for (int32 I = 0; I < Count; ++I)
		{
			const int32 Low = P.Harmony[I % 4];
			const float Pitch = Hz(P.Region, Low);
			const V Leader = (I >= 4) == P.bTrade ? Port.Call : Port.Answer;
			const bool Metal = Leader == V::Hammer || Leader == V::Chime;
			const bool Hide = Leader == V::Reed || Leader == V::Bow || Leader == V::Choir;
			const char* Row = Rhythm[static_cast<int32>(Leader)];
			for (int32 Slot = 0; Slot < 2 * P.Beats; ++Slot)
			{
				const int32 Bx = Slot / 2;
				const float At = Beat * (I * P.Beats + Bx + (Slot % 2 ? P.Swing : 0.f));
				const float Seat = 1.f + Ear * ((I + Bx) % 2 ? .38f : -.38f);
				const char Hit = Row[Slot];
				const bool Pickup = I % 4 == 3 && Bx + 1 == P.Beats;
				if (Hit == 'X')
				{
					const float Weight = Slot == 0 ? .96f : .58f;
					T.Thump(At, FMath::Clamp(Pitch, 44.f, 82.f), Weight, Hide ? 6.4f : 8.f);
					T.Band(At, .12f, Hide ? 470.f : 950.f, 195.f, 2.f, Weight * .29f, .003f, 24.f);
					T.Tone(String, At + .015f, Beat * .91f, Pitch * 2.f, Pitch * 2.f, Weight * .44f, .027f, 4.6f);
				}
				else if (Hit == 'o' || Pickup)
				{
					T.Band(At, .23f, 1060.f, 500.f, 1.9f, .16f * Seat, .005f, 19.f);
					if (Metal) { T.Tone(GloamTones::Brass, At, .53f, Pitch * 6.f, Pitch * 6.f, .13f * Seat, .002f, 10.f); }
					else { T.Tone(GloamTones::Wood, At, .44f, Pitch * 3.f, Pitch * 2.97f, .23f * Seat, .003f, 13.f); }
				}
				if (Hit == '+' || Pickup || (Hit == '.' && Dice.Pick(7) == 0))
				{
					T.Hiss(At, .115f, 5400.f, 2150.f, 1450.f, .17f * Seat, .002f, 27.f);
				}
				if (Pickup || (Hit == 'o' && Dice.Pick(2)))
				{
					const float Turn = Hz(P.Region, 5 + Low + (Bx == P.Beats - 1 ? 2 : 0));
					T.Tone(Gut, At, Beat * .47f, Turn, Turn, .24f * Seat, .004f, 8.f);
				}
			}
		}
		T.Drive(1.12f);
		T.Tame(5600.f);
	}

	void Boss(FGloamTrack& T, const FPlan& P, int32 Count, float Beat, float Ear, FDice& Dice)
	{
		for (int32 I = 0; I < Count; ++I)
		{
			const int32 Low = P.Harmony[I % 4];
			const float At = I * P.Beats * Beat;
			const float Pitch = Hz(P.Region, 5 + Low);
			const float Hold = Beat * (I % 2 == 0 ? 1.67f : 1.14f);
			T.Tone(Horn, At, Hold, Pitch * .98f, Pitch, .64f, .063f, 1.6f);
			T.Tone(String, At + .025f, Hold, 1.5f * Pitch, 1.5f * Pitch, .39f, .12f, 1.3f);
			T.Thump(At, 45.f, .82f, 5.2f);
			if (I % 4 == 0)
			{
				// A pitched plate and a reverse brush lead into each horn entry.
				// Wrap the brush across the seam on the first bar.
				const float Roll = (I == 0 ? Count : I) * P.Beats * Beat - .85f * Beat;
				T.Band(Roll, 1.03f * Beat, 450.f, 3500.f, 1.5f, .36f, .82f * Beat, .43f);
				T.Tone(GloamTones::Brass, At, 1.9f, Pitch * 4.f, Pitch * 3.98f, .095f, .002f, 2.25f);
				T.Hiss(At, 1.5f, 5800.f, 1600.f, 1150.f, .16f, .003f, 3.5f);
			}
			// A keeper calls in the region's own voice. On the second four bars
			// the answering instrument returns the motif in the opposite direction.
			if (I % 4 == 1 || I % 4 == 3)
			{
				const FPort& Port = Ports[P.Region];
				const V Player = (I >= 4) == P.bTrade ? Port.Call : Port.Answer;
				const float Pan = 1.f + Ear * (I % 4 == 1 ? -.23f : .23f);
				for (int32 K = 0; K < 3; ++K)
				{
					const int32 Note = (I % 4 == 1 ? K : K + 2);
					const int32 Step = P.Subject[I >= 4 ? 4 - Note : Note];
					const float Start = At + Beat * (1.f + K * P.Swing);
					Voice(T, Player, Start, Hz(P.Region, 10 + Step), .86f * Beat, Pan * (K == 2 ? .31f : .23f), Ear);
				}
			}
			for (int32 J = 0; J < P.Beats; ++J)
			{
				const float After = At + (J + P.Swing) * Beat;
				const int32 Turn = J == P.Beats - 1 ? 3 : I % 2 ? 2 : 0;
				const float HzNow = Hz(P.Region, 5 + Low + Turn);
				T.Tone(String, After, .58f * Beat, HzNow, HzNow, .36f, .034f, 4.6f);
				if (J + 1 == P.Beats || Dice.Pick(3) == 0)
				{
					T.Thump(After, 78.f, .38f, 12.f);
					T.Band(After, .25f, 1500.f, 850.f, 1.3f, .22f, .003f, 22.f);
				}
				// The high strings answer the horn on the second pass, double time
				// against the large slow drum. The last beat leaves a breath before the next entry.
				if (I >= 4 && J + 1 < P.Beats)
				{
					const float High = Hz(P.Region, 10 + Low + ((J + P.Region) % 2 == 0 ? 0 : 2));
					const float Offset = At + J * Beat;
					const float Pan = 1.f + Ear * (J % 2 == 0 ? .27f : -.27f);
					T.Tone(String, Offset, Beat * .45f, High, High, .19f * Pan, .024f, 5.4f);
					T.Tone(String, After, Beat * .4f, High, High, .14f * Pan, .032f, 6.4f);
				}
				if (I >= 4 && J % 2 == 1)
				{
					const float Call = Hz(P.Region, 10 + P.Subject[(I + J) % 5]) * (1.f + Ear * .002f);
					T.Tone(Cane, At + J * Beat, 1.12f * Beat, Call, Call, .28f, .075f, 2.f);
				}
			}
		}
		T.Space(.062f - Ear * .003f, .61f, .54f, .36f);
		T.Drive(1.24f);
		T.Tame(5050.f);
	}
}

TArray<int16> GloamScore::Render(const FPlan& Plan, EGloamLayer Layer)
{
	using namespace GloamScoreLocal;
	if (Plan.Region < 0 || Plan.Region >= GloamCount<EGloamBiome>() || Layer >= EGloamLayer::Count
		|| Plan.Beats < 3 || Plan.Beats > 5 || Plan.FramesPerBeat < GloamSynth::MusicRate / 2 || Plan.FramesPerBeat > GloamSynth::MusicRate) { return {}; }
	const int32 Count = Bars(Layer);
	const int32 Frames = Count * Plan.FramesPerBar();
	const float Beat = static_cast<float>(Plan.FramesPerBeat) / GloamSynth::MusicRate;
	const uint32 Pattern = Plan.Pattern + static_cast<uint32>(Layer) * 21841u;
	TArray<int16> Both;
	Both.SetNumUninitialized(2 * Frames);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FGloamTrack T;
		// A precisely integral number of frames per beat prevents a one-frame drift
		// every loop when the seconds argument would round upward.
		T.Start(0.f, GloamSynth::MusicRate, static_cast<int32>(Pattern));
		T.Samples.SetNumZeroed(Frames);
		T.bWrap = true;
		FDice Dice{ Pattern };
		const float Ear = Side == 0 ? -1.f : 1.f;
		switch (Layer)
		{
		case EGloamLayer::Bed:   Bed(T, Plan, Count, Beat, Ear, Dice); break;
		case EGloamLayer::Notes: Notes(T, Plan, Count, Beat, Ear, Dice); break;
		case EGloamLayer::Pulse: Pulse(T, Plan, Count, Beat, Ear, Dice); break;
		case EGloamLayer::Boss:  Boss(T, Plan, Count, Beat, Ear, Dice); break;
		default: break;
		}
		const float Level = Layer == EGloamLayer::Bed ? .123f : Layer == EGloamLayer::Notes ? .128f : .17f;
		const TArray<int16> PCM = T.Finish(.58f, Level);
		for (int32 Frame = 0; Frame < Frames; ++Frame) { Both[2 * Frame + Side] = PCM[Frame]; }
	}
	return Both;
}
