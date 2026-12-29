// Round five: the cues of ways, weather, water, machines, regions, hours, animals, fishing and journeys, and the loops of GloamHums.h.
// Same instrument and same habits as GloamVoices.cpp.
#include "Rules/GloamVoices.h"

namespace GloamCues5Local
{
	using GloamSynth::FLaterCue;

	constexpr int32 FirstLater = static_cast<int32>(EGloamCue::DoorOpen);

	// How loud, samples per second, variants, seconds at most, echo of a large room, in tune. In the order of the names, from DoorOpen on.
	const FLaterCue LaterRows[] =
	{
		// ---- Ways
		{ 0.46f, 32000, 3, 1.8f, false, false },    // DoorOpen
		{ 0.54f, 32000, 3, 1.4f, false, false },    // DoorShut
		{ 0.46f, 32000, 3, 0.9f, false, false },    // DoorLocked
		{ 0.64f, 32000, 2, 2.8f, true,  false },    // HatchOpen
		{ 0.40f, 32000, 2, 1.8f, false, false },    // StairWay
		{ 0.40f, 32000, 2, 1.6f, false, false },    // LadderClimb
		{ 0.54f, 32000, 2, 2.0f, true,  false },    // HoleFall
		{ 0.54f, 32000, 2, 3.2f, false, false },    // LiftRun
		// ---- Weather
		{ 0.60f, 24000, 3, 5.0f, true,  false },    // ThunderFar
		{ 0.90f, 32000, 3, 4.0f, true,  false },    // ThunderStrike
		{ 0.50f, 24000, 3, 3.2f, false, false },    // WindGust
		// ---- Water
		{ 0.60f, 24000, 2, 4.0f, true,  false },    // WaterRise
		{ 0.60f, 24000, 2, 4.0f, true,  false },    // WaterDrain
		{ 0.64f, 32000, 3, 1.8f, false, false },    // Plunge
		{ 0.46f, 32000, 3, 1.6f, false, false },    // AirBell
		{ 0.40f, 32000, 3, 1.6f, false, false },    // Surfacing
		// ---- Machines
		{ 0.72f, 24000, 2, 4.0f, true,  false },    // SluiceTurn
		{ 0.72f, 24000, 2, 3.6f, true,  false },    // FurnaceLight
		{ 0.72f, 24000, 2, 4.2f, true,  false },    // FanStart
		{ 0.64f, 24000, 2, 3.6f, true,  false },    // MachineRest
		// ---- Regions
		{ 0.72f, 24000, 2, 5.0f, true,  false },    // GreatBreath
		{ 0.90f, 24000, 2, 5.0f, true,  false },    // SleeperTurn
		{ 0.64f, 32000, 3, 1.6f, false, false },    // CrustCrack
		{ 0.72f, 32000, 2, 3.0f, true,  false },    // CrustSink
		{ 0.60f, 32000, 2, 2.4f, false, false },    // BoomSwing
		{ 0.60f, 24000, 3, 3.0f, true,  false },    // RootCreak
		{ 0.64f, 32000, 2, 2.0f, true,  false },    // RootClose
		{ 0.50f, 32000, 3, 1.5f, false, false },    // BudOpen
		{ 0.46f, 32000, 2, 2.0f, false, false },    // TapRoot
		{ 0.46f, 32000, 3, 1.8f, false, false },    // PaneFall
		{ 0.46f, 32000, 2, 1.6f, false, true  },    // StreetLamp
		// ---- Hours and animals
		{ 0.60f, 32000, 1, 5.0f, true,  true  },    // WatchBell
		{ 0.78f, 24000, 3, 2.6f, true,  false },    // WalkerStep
		{ 0.78f, 24000, 2, 5.0f, true,  false },    // WalkerCall
		{ 0.46f, 32000, 3, 2.0f, false, false },    // ShoalRush
		// ---- Fishing
		{ 0.40f, 32000, 3, 1.4f, false, false },    // LineCast
		{ 0.60f, 32000, 2, 0.8f, false, false },    // FishBite
		{ 0.40f, 32000, 2, 1.0f, false, false },    // LineHum
		{ 0.60f, 32000, 3, 1.8f, false, false },    // FishLand
		// ---- Journeys and paper
		{ 0.46f, 32000, 2, 1.6f, false, false },    // RudderTurn
		{ 0.78f, 24000, 2, 3.6f, true,  false },    // BargeHorn
		{ 0.60f, 24000, 3, 2.2f, false, false },    // StoneShake
		{ 0.72f, 32000, 3, 2.8f, true,  false },    // StoneDrop
		{ 0.34f, 32000, 3, 0.8f, false, false },    // MapTurn
		// ---- Version 1.0: finds. From LandEtched to LandAbyssal each is louder and longer than the one before; a test holds that.
		{ 0.26f, 32000, 4, 0.4f, false, false },    // ItemLands
		{ 0.35f, 32000, 3, 0.8f, false, true  },    // LandEtched
		{ 0.38f, 32000, 3, 1.4f, false, true  },    // LandGilded
		{ 0.46f, 32000, 3, 2.3f, false, true  },    // LandMoonlit
		{ 0.58f, 32000, 2, 3.4f, true,  true  },    // LandStoried
		{ 0.62f, 32000, 2, 4.0f, true,  true  },    // LandMatched
		{ 0.80f, 32000, 2, 5.2f, true,  true  },    // LandAbyssal
		{ 0.40f, 32000, 3, 1.0f, false, true  },    // TakeFine
		{ 0.66f, 32000, 2, 2.6f, false, true  },    // TakeGrand
		{ 0.42f, 32000, 3, 0.6f, false, false },    // TonicFound
		{ 0.38f, 24000, 3, 0.8f, false, false },    // MoteTaken
		// ---- Blows: heard all the time, so they are short, and there are six of each
		{ 0.40f, 32000, 6, 0.4f, false, false },    // HitFlesh
		{ 0.40f, 32000, 6, 0.3f, false, false },    // HitShell
		{ 0.34f, 32000, 6, 0.4f, false, false },    // HitGlass
		{ 0.42f, 32000, 6, 0.4f, false, false },    // HitWood
		{ 0.40f, 32000, 6, 0.4f, false, false },    // HitSoft
		{ 0.38f, 32000, 6, 0.4f, false, false },    // HitPaper
		{ 0.88f, 32000, 4, 0.8f, false, false },    // HeroHurtHard
		{ 0.54f, 24000, 2, 1.5f, false, false },    // HeartBeat
		// ---- Events that were silent
		{ 0.46f, 32000, 3, 1.3f, false, false },    // GroundFreeze
		{ 0.34f, 32000, 3, 1.5f, false, false },    // GroundQuench
		{ 0.38f, 24000, 3, 1.1f, false, false },    // OilPour
		{ 0.50f, 32000, 3, 1.0f, false, false },    // WeaponDown
		{ 0.34f, 32000, 4, 0.5f, false, false },    // WorkHammer
		{ 0.32f, 32000, 4, 0.7f, false, false },    // WorkDig
		{ 0.38f, 24000, 6, 0.7f, false, false },    // BlastSmall: what goes off as a gift of a gem, a power or a path, often several at once
		{ 0.30f, 32000, 4, 0.94f, false, false },    // Pip
		{ 0.31f, 32000, 4, 0.63f, false, false },    // Bracken
		{ 0.27f, 32000, 5, 0.54f, false, false },    // Cinder
		{ 0.30f, 32000, 4, 0.75f, false, false },    // Rill
		{ 0.32f, 32000, 4, 0.90f, false, false },    // Vesper
	};
	static_assert(UE_ARRAY_COUNT(LaterRows) == GloamCount<EGloamCue>() - FirstLater, "one row for each cue from round five on");

	const float HumSeconds = 11.f;

	// A place both ears are in: events are thrown once for the two of them, and lean to one side.
	struct FHumScene
	{
		FGloamTrack Dice;
		int32 Side = 0;
		float Lean = 0.7f;                              // of the event that was thrown last, for this ear

		float Next(float Share = 1.f)                   // seconds of the loop; and which ear is nearer
		{
			const float To = 0.5f + (Dice.Roll() - 0.5f) * 0.8f;
			Lean = FMath::Sqrt(Side == 0 ? 1.f - To : To);
			return HumSeconds * Share * Dice.Roll();
		}
		float Any(float Low, float High) { return Dice.Random(Low, High); }
	};

	// Exact fit into the loop, so a held note has no seam.
	float Fitting(float Hz) { return FMath::RoundToInt32(Hz * HumSeconds) / HumSeconds; }

	void Held(FGloamTrack& Track, float Hz, float Gain, float Bright, float Sway)
	{
		Track.Pad(0.f, HumSeconds + 2.f, Fitting(Hz), Gain, 2.f, 2.f, Bright, Sway);
	}

	// Air or water that never stops: noise round one pitch. It swells Cycles times in the loop by Depth, 0..1, and goes Slide times
	// higher as it does; the end is laid over the beginning. Q below 0.6 lets everything under the pitch through as well.
	void Air(FGloamTrack& Track, float Hz, float Q, float Gain, int32 Cycles, float Depth, float Slide)
	{
		const int32 Total = Track.Samples.Num();
		const int32 Over = Track.Rate / 2;
		const float Lag = Track.Roll();
		const float Other = Track.Roll();
		const float K = 1.f / FMath::Max(Q, 0.5f);
		const float Loud = Gain * FMath::Sqrt(FMath::Max(Q, 0.5f)) * 0.8f;
		float G = 0.f;
		float A = 1.f;
		float S1 = 0.f;
		float S2 = 0.f;
		float Level = 0.f;
		float Aim = 0.f;
		for (int32 Index = -Over; Index < Total + Over; ++Index)
		{
			if ((Index + Over) % 32 == 0)
			{
				const float Turn = static_cast<float>(Index) / Total;
				const float Swell = 0.5f + 0.32f * FMath::Sin(UE_TWO_PI * (Turn * Cycles + Lag)) + 0.18f * FMath::Sin(UE_TWO_PI * (Turn * (Cycles * 2 + 1) + Other));
				Aim = Loud * (1.f - Depth + Depth * Swell);
				G = FMath::Tan(UE_PI * FMath::Min(Hz * FMath::Pow(Slide, Swell), Track.Rate * 0.40f) / Track.Rate);
				A = 1.f / (1.f + G * (G + K));
				if (Index == -Over) { Level = Aim; }
			}
			Level += (Aim - Level) * 0.02f;
			const float In = Track.Roll() * 2.f - 1.f;
			const float V1 = A * (S1 + G * (In - S2));
			const float V2 = S2 + G * V1;
			S1 = 2.f * V1 - S1;
			S2 = 2.f * V2 - S2;
			if (Index < 0) { continue; }                 // the filter swings in
			const float Value = (Q < 0.6f ? V2 : V1 * K) * Level;
			if (Index >= Total) { Track.Samples[Index - Total] += Value * FMath::Cos(UE_PI * 0.5f * (Index - Total) / Over); }
			else if (Index < Over) { Track.Samples[Index] += Value * FMath::Sin(UE_PI * 0.5f * Index / Over); }
			else { Track.Samples[Index] += Value; }
		}
	}

	// Many small knocks all over the loop: rain on stone, embers, salt.
	void Patter(FGloamTrack& Track, FHumScene& Scene, int32 HowMany, float LowHz, float HighHz, float Gain, float Ring)
	{
		for (int32 Knock = 0; Knock < HowMany; ++Knock)
		{
			const float At = Scene.Next();
			const float Hz = LowHz * FMath::Pow(HighHz / LowHz, Scene.Any(0.f, 1.f));
			const float Size = Scene.Any(0.2f, 1.f);
			Track.Tone(GloamTones::Tick, At, FMath::Min(4.f / Ring, 0.3f), Hz, Hz * 0.93f, Gain * Size * Size * Scene.Lean, 0.0012f, Ring);
		}
	}

	void Bubbles(FGloamTrack& Track, FHumScene& Scene, int32 HowMany, float LowHz, float HighHz, float Gain)
	{
		for (int32 Bubble = 0; Bubble < HowMany; ++Bubble)
		{
			const float At = Scene.Next();
			const float Hz = Scene.Any(LowHz, HighHz);
			Track.Drop(At, Hz, Gain * Scene.Any(0.3f, 1.f) * Scene.Lean);
		}
	}

	void Waves(FGloamTrack& Track, FHumScene& Scene, int32 HowMany, float Gain)
	{
		for (int32 Wave = 0; Wave < HowMany; ++Wave)
		{
			const float At = HumSeconds * (Wave + Scene.Any(-0.2f, 0.2f) + 0.3f) / HowMany;
			Scene.Next();
			Track.Hiss(At, 2.0f, 480.f, 950.f, 150.f, Gain * Scene.Any(0.5f, 1.f) * Scene.Lean, 0.55f, 2.6f);
			Track.Drop(At + Scene.Any(0.3f, 1.1f), Scene.Any(260.f, 520.f), Gain * 0.25f * Scene.Lean);
		}
	}

	void Creaks(FGloamTrack& Track, FHumScene& Scene, int32 HowMany, float Hz, float Gain)
	{
		for (int32 Creak = 0; Creak < HowMany; ++Creak)
		{
			const float At = HumSeconds * (Creak + Scene.Any(0.05f, 0.6f)) / HowMany;
			Scene.Next();
			const float Low = Hz * Scene.Any(0.8f, 1.25f);
			Track.Throat(At, Scene.Any(0.6f, 1.3f), Low, Low * Scene.Any(1.1f, 1.45f), Low * 0.9f, 0.85f, Scene.Any(16.f, 30.f), 0.3f, 400.f, 980.f, 1800.f, 1.25f, Gain * Scene.Lean);
		}
	}

	void PlayHum(FGloamTrack& Track, FHumScene& Scene, EGloamHum Which)
	{
		switch (Which)
		{
		// ---- Weather
		case EGloamHum::Rain:
			Air(Track, 3600.f, 0.5f, 0.20f, 1, 0.25f, 1.15f);
			Air(Track, 1500.f, 0.8f, 0.55f, 2, 0.35f, 1.2f);
			Patter(Track, Scene, 260, 900.f, 3400.f, 0.10f, 70.f);
			Bubbles(Track, Scene, 26, 420.f, 980.f, 0.10f);
			break;
		case EGloamHum::Fog:
			Air(Track, 230.f, 1.2f, 0.9f, 1, 0.55f, 1.4f);
			Air(Track, 900.f, 0.9f, 0.16f, 2, 0.7f, 1.3f);
			Bubbles(Track, Scene, 5, 520.f, 860.f, 0.09f);
			break;
		case EGloamHum::Storm:
			Air(Track, 4200.f, 0.5f, 0.26f, 2, 0.35f, 1.3f);
			Air(Track, 1300.f, 0.8f, 0.60f, 1, 0.45f, 1.5f);
			Air(Track, 380.f, 4.f, 0.85f, 2, 0.8f, 1.9f);
			Air(Track, 90.f, 1.f, 1.4f, 1, 0.6f, 1.2f);
			Patter(Track, Scene, 340, 800.f, 2800.f, 0.12f, 60.f);
			break;
		case EGloamHum::Wind:
			Air(Track, 300.f, 5.f, 0.9f, 2, 0.85f, 2.0f);
			Air(Track, 520.f, 7.f, 0.5f, 3, 0.9f, 1.7f);
			Air(Track, 700.f, 0.5f, 0.22f, 1, 0.7f, 1.5f);
			break;
		case EGloamHum::Heat:                               // the air stands, and something in it sings without a pause
			Air(Track, 4300.f, 7.f, 0.30f, 132, 0.9f, 1.02f);
			Air(Track, 3700.f, 8.f, 0.16f, 99, 0.9f, 1.02f);
			Air(Track, 260.f, 1.f, 0.7f, 1, 0.5f, 1.2f);
			Patter(Track, Scene, 14, 900.f, 1900.f, 0.10f, 60.f);
			break;
		case EGloamHum::Snow:
			Air(Track, 560.f, 0.5f, 0.35f, 1, 0.6f, 1.3f);
			Air(Track, 2600.f, 0.8f, 0.07f, 2, 0.7f, 1.2f);
			Patter(Track, Scene, 46, 1700.f, 3400.f, 0.025f, 80.f);
			break;

		// ---- The hour and the water
		case EGloamHum::Night:
			// Three singers who do not keep the same time, two frogs, and the air between them.
			for (int32 Singer = 0; Singer < 3; ++Singer)
			{
				const int32 Songs = 9 + 4 * Singer;
				const float Hz = 2350.f + 330.f * Singer;
				const float Near = Singer == 1 ? 0.7f : (Singer == 0) == (Scene.Side == 0) ? 1.f : 0.3f;
				for (int32 Song = 0; Song < Songs; ++Song)
				{
					const float At = HumSeconds * Song / Songs + 0.21f * Singer;
					for (int32 Rub = 0; Rub < 3; ++Rub) { Track.Tone(GloamTones::Pure, At + 0.055f * Rub, 0.045f, Hz, Hz * 1.01f, 0.055f * Near, 0.012f, 12.f); }
				}
			}
			for (int32 Frog = 0; Frog < 5; ++Frog)
			{
				const float At = HumSeconds * (Frog + Scene.Any(0.1f, 0.8f)) / 5.f;
				Scene.Next();
				const float Low = Frog % 2 == 0 ? 92.f : 118.f;
				Track.Throat(At, 0.26f, Low, Low * 1.1f, Low * 0.95f, 0.8f, 36.f, 0.15f, 380.f, 900.f, 1700.f, 1.3f, 0.30f * Scene.Lean);
				Track.Throat(At + 0.34f, 0.22f, Low * 1.08f, Low * 1.2f, Low, 0.8f, 38.f, 0.15f, 400.f, 940.f, 1700.f, 1.3f, 0.24f * Scene.Lean);
			}
			Air(Track, 280.f, 0.9f, 0.26f, 1, 0.5f, 1.2f);
			break;
		case EGloamHum::Lap:
			Waves(Track, Scene, 7, 1.f);
			Air(Track, 420.f, 0.9f, 0.20f, 1, 0.5f, 1.3f);
			Bubbles(Track, Scene, 6, 240.f, 520.f, 0.18f);
			break;
		case EGloamHum::Stream:
			Air(Track, 900.f, 0.7f, 0.60f, 2, 0.25f, 1.15f);
			Air(Track, 2100.f, 0.9f, 0.20f, 3, 0.4f, 1.2f);
			Bubbles(Track, Scene, 90, 300.f, 1000.f, 0.20f);
			break;
		case EGloamHum::Deep:
			Air(Track, 170.f, 0.5f, 0.9f, 1, 0.45f, 1.2f);
			Air(Track, 340.f, 5.f, 0.22f, 2, 0.8f, 1.35f);
			Held(Track, 73.f, 0.22f, 0.3f, 0.12f);
			Held(Track, 110.f, 0.10f, 0.25f, 0.17f);
			Bubbles(Track, Scene, 9, 150.f, 330.f, 0.22f);
			break;

		// ---- Machines
		case EGloamHum::Sluice:
			Air(Track, 1100.f, 0.5f, 0.75f, 2, 0.2f, 1.1f);
			Air(Track, 420.f, 1.f, 0.5f, 11, 0.4f, 1.2f);
			for (int32 Board = 0; Board < 11; ++Board)       // the wheel, one board after the other
			{
				Track.Thump(1.f * Board + 0.05f, Board % 2 == 0 ? 78.f : 72.f, 0.55f, 11.f);
				Track.Hiss(1.f * Board + 0.12f, 0.6f, 1600.f, 700.f, 250.f, 0.7f, 0.08f, 5.f);
			}
			Creaks(Track, Scene, 3, 66.f, 0.30f);
			break;
		case EGloamHum::Furnace:
			Air(Track, 260.f, 0.5f, 1.0f, 8, 0.35f, 1.3f);
			Air(Track, 720.f, 1.f, 0.35f, 17, 0.6f, 1.3f);
			for (int32 Beat = 0; Beat < 11; ++Beat) { Track.Thump(1.f * Beat + 0.02f, 58.f, 0.40f, 8.f); }
			Patter(Track, Scene, 60, 700.f, 2200.f, 0.20f, 55.f);
			break;
		case EGloamHum::Fan:
			Air(Track, 460.f, 1.2f, 0.9f, 44, 0.75f, 1.35f);      // four blades a second
			Air(Track, 1300.f, 0.5f, 0.14f, 1, 0.2f, 1.1f);
			Held(Track, 87.f, 0.24f, 0.5f, 0.3f);
			Held(Track, 130.5f, 0.10f, 0.4f, 0.4f);
			for (int32 Blade = 0; Blade < 44; ++Blade) { Track.Thump(0.25f * Blade, 64.f, Blade % 4 == 0 ? 0.34f : 0.22f, 16.f); }
			break;

		// ---- The regions of round four and five
		case EGloamHum::Street:                              // gutters, wires, a clock behind a wall
			Air(Track, 640.f, 0.8f, 0.20f, 1, 0.5f, 1.2f);
			Held(Track, 116.5f, 0.10f, 0.45f, 0.2f);
			Held(Track, 233.4f, 0.035f, 0.4f, 0.5f);
			Bubbles(Track, Scene, 12, 480.f, 900.f, 0.14f);
			for (int32 Tick = 0; Tick < 11; ++Tick) { Track.Tone(GloamTones::Wood, 1.f * Tick, 0.08f, Tick % 2 == 0 ? 640.f : 560.f, 520.f, 0.05f, 0.0015f, 40.f); }
			for (int32 Pane = 0; Pane < 3; ++Pane) { const float At = Scene.Next(); const float Hz = Scene.Any(1500.f, 2300.f); Track.Tone(GloamTones::Glass, At, 0.7f, Hz, Hz, 0.035f * Scene.Lean, 0.002f, 7.f); }
			break;
		case EGloamHum::Heart:
			for (int32 Beat = 0; Beat < 4; ++Beat)
			{
				Track.Thump(2.75f * Beat + 0.10f, 44.f, 0.85f, 6.f);
				Track.Thump(2.75f * Beat + 0.10f, 92.f, 0.30f, 8.f);       // small speakers play nothing below this
				Track.Thump(2.75f * Beat + 0.52f, 40.f, 0.60f, 7.f);
				Track.Thump(2.75f * Beat + 0.52f, 84.f, 0.20f, 9.f);
			}
			Air(Track, 240.f, 0.9f, 0.75f, 2, 0.85f, 1.5f);               // breath, twice in the loop
			Bubbles(Track, Scene, 10, 110.f, 260.f, 0.22f);
			break;
		case EGloamHum::Grit:
			Air(Track, 430.f, 3.f, 0.34f, 2, 0.85f, 1.6f);
			Air(Track, 2800.f, 0.9f, 0.07f, 3, 0.9f, 1.2f);
			Patter(Track, Scene, 170, 1500.f, 3600.f, 0.045f, 90.f);
			Creaks(Track, Scene, 2, 104.f, 0.14f);
			break;
		case EGloamHum::Growth:
			Creaks(Track, Scene, 4, 48.f, 0.34f);
			Held(Track, 77.8f, 0.14f, 0.35f, 0.15f);
			Air(Track, 300.f, 1.f, 0.24f, 1, 0.5f, 1.2f);
			Bubbles(Track, Scene, 14, 280.f, 620.f, 0.13f);
			Patter(Track, Scene, 30, 500.f, 1500.f, 0.08f, 50.f);
			break;

		// ---- What has become of a region
		case EGloamHum::Crackle:
			Air(Track, 360.f, 0.8f, 0.30f, 5, 0.6f, 1.4f);
			Patter(Track, Scene, 120, 700.f, 2600.f, 0.24f, 65.f);
			for (int32 Snap = 0; Snap < 9; ++Snap) { const float At = Scene.Next(); Track.Hiss(At, 0.05f, 3000.f, 1200.f, 400.f, 0.7f * Scene.Lean, 0.0015f, 50.f); }
			break;
		case EGloamHum::Frost:
			Air(Track, 1900.f, 6.f, 0.10f, 2, 0.9f, 1.2f);
			Air(Track, 380.f, 2.f, 0.26f, 1, 0.7f, 1.4f);
			for (int32 Ping = 0; Ping < 7; ++Ping) { const float At = Scene.Next(); const float Hz = Scene.Any(1100.f, 2300.f); Track.Tone(GloamTones::Glass, At, 1.2f, Hz, Hz * 0.985f, 0.06f * Scene.Lean, 0.002f, 4.f); }
			Patter(Track, Scene, 36, 1200.f, 3000.f, 0.05f, 60.f);
			break;
		case EGloamHum::Drips:
			Bubbles(Track, Scene, 34, 380.f, 1050.f, 0.5f);
			Air(Track, 520.f, 0.8f, 0.10f, 1, 0.5f, 1.2f);
			break;
		case EGloamHum::Hiss:
			Air(Track, 2300.f, 0.8f, 0.42f, 3, 0.6f, 1.25f);
			Air(Track, 520.f, 1.5f, 0.32f, 2, 0.5f, 1.2f);
			for (int32 Puff = 0; Puff < 5; ++Puff) { const float At = Scene.Next(); Track.Hiss(At, 0.9f, 3200.f, 1300.f, 400.f, 0.55f * Scene.Lean, 0.03f, 4.5f); }
			Patter(Track, Scene, 18, 300.f, 800.f, 0.12f, 30.f);
			break;
		case EGloamHum::Glass:                               // rims that are rubbed with a wet finger
			Held(Track, 466.f, 0.11f, 0.25f, 0.21f);
			Held(Track, 699.f, 0.08f, 0.2f, 0.33f);
			Held(Track, 932.6f, 0.035f, 0.2f, 0.47f);
			Air(Track, 1400.f, 12.f, 0.10f, 2, 0.9f, 1.05f);
			break;
		case EGloamHum::Leaves:
			Air(Track, 2600.f, 0.7f, 0.32f, 3, 0.85f, 1.3f);
			Air(Track, 900.f, 1.f, 0.20f, 2, 0.8f, 1.4f);
			Patter(Track, Scene, 80, 900.f, 2400.f, 0.06f, 70.f);
			Creaks(Track, Scene, 2, 84.f, 0.12f);
			break;
		case EGloamHum::Blossom:                             // small wings
			Held(Track, 196.f, 0.09f, 0.65f, 2.1f);
			Held(Track, 207.f, 0.06f, 0.65f, 3.3f);
			Air(Track, 1700.f, 1.f, 0.07f, 2, 0.7f, 1.2f);
			Bubbles(Track, Scene, 7, 700.f, 1300.f, 0.05f);
			break;
		case EGloamHum::Clockwork:
			for (int32 Tick = 0; Tick < 22; ++Tick)
			{
				const float At = 0.5f * Tick;
				Track.Tone(GloamTones::Wood, At, 0.10f, Tick % 2 == 0 ? 460.f : 380.f, 360.f, 0.34f, 0.0015f, 34.f);
				if (Tick % 4 == 0) { Track.Tone(GloamTones::Brass, At + 0.02f, 0.4f, 330.f, 328.f, 0.10f, 0.002f, 9.f); }
				for (int32 Tooth = 0; Tooth < 4; ++Tooth) { Track.Tone(GloamTones::Tick, At + 0.11f * Tooth + 0.05f, 0.04f, 1300.f, 1200.f, 0.035f, 0.0012f, 80.f); }
			}
			Held(Track, 110.f, 0.05f, 0.5f, 0.4f);
			break;

		// ---- Where one goes on
		case EGloamHum::Draught:
			Air(Track, 210.f, 3.f, 0.9f, 2, 0.8f, 1.7f);
			Air(Track, 620.f, 6.f, 0.25f, 3, 0.9f, 1.4f);
			Bubbles(Track, Scene, 5, 500.f, 900.f, 0.10f);
			break;
		case EGloamHum::Barge:
			Air(Track, 620.f, 0.5f, 0.85f, 4, 0.5f, 1.3f);
			Waves(Track, Scene, 5, 0.6f);
			Creaks(Track, Scene, 3, 78.f, 0.34f);
			for (int32 Knock = 0; Knock < 4; ++Knock) { Track.Thump(2.75f * Knock + 0.3f, 88.f, 0.40f, 9.f); }
			break;
		case EGloamHum::Rumble:
			Air(Track, 95.f, 0.7f, 1.9f, 5, 0.45f, 1.3f);
			Air(Track, 300.f, 0.8f, 0.50f, 9, 0.6f, 1.3f);
			for (int32 Stone = 0; Stone < 9; ++Stone) { const float At = Scene.Next(); Track.Thump(At, Scene.Any(60.f, 130.f), 0.6f * Scene.Lean, 14.f); }
			Patter(Track, Scene, 50, 300.f, 1200.f, 0.20f, 45.f);
			break;
		default:
			break;
		}
	}
}

const GloamSynth::FLaterCue* GloamSynth::LaterCue(EGloamCue Which)
{
	const int32 Row = static_cast<int32>(Which) - GloamCues5Local::FirstLater;
	return Row >= 0 && Row < static_cast<int32>(UE_ARRAY_COUNT(GloamCues5Local::LaterRows)) ? &GloamCues5Local::LaterRows[Row] : nullptr;
}

bool GloamSynth::IsWide(EGloamHum Which)
{
	switch (Which)
	{
	case EGloamHum::Lap: case EGloamHum::Stream: case EGloamHum::Sluice: case EGloamHum::Furnace: case EGloamHum::Fan: case EGloamHum::Draught: return false;
	default: return true;
	}
}

int32 GloamSynth::HumRate(EGloamHum Which)
{
	switch (Which)
	{
	case EGloamHum::Rain: case EGloamHum::Storm: case EGloamHum::Heat: case EGloamHum::Snow: case EGloamHum::Night: case EGloamHum::Grit:
	case EGloamHum::Crackle: case EGloamHum::Frost: case EGloamHum::Hiss: case EGloamHum::Leaves: case EGloamHum::Stream: return MusicRate;
	default: return FarRate;
	}
}

float GloamSynth::HumLoudness(EGloamHum Which)
{
	switch (Which)
	{
	// Hiss that never stops counts for more than a stroke of the same height: a storm must not cover the blows.
	case EGloamHum::Wind: case EGloamHum::Rumble: return 0.50f;
	case EGloamHum::Rain: return 0.40f;
	case EGloamHum::Storm: return 0.46f;
	case EGloamHum::Leaves: case EGloamHum::Hiss: return 0.30f;
	case EGloamHum::Heat: case EGloamHum::Glass: case EGloamHum::Blossom: case EGloamHum::Snow: case EGloamHum::Clockwork: return 0.24f;
	case EGloamHum::Night: case EGloamHum::Drips: case EGloamHum::Frost: case EGloamHum::Crackle: case EGloamHum::Growth: case EGloamHum::Grit: return 0.30f;
	case EGloamHum::Sluice: case EGloamHum::Furnace: case EGloamHum::Fan: return 0.70f;
	default: return 0.40f;
	}
}

TArray<int16> GloamSynth::BakeHum(EGloamHum Which)
{
	using namespace GloamCues5Local;

	const int32 Sides = IsWide(Which) ? 2 : 1;
	TArray<int16> Out;
	for (int32 Side = 0; Side < Sides; ++Side)
	{
		FGloamTrack Track;
		Track.Start(HumSeconds, HumRate(Which), 52021 + 1013 * static_cast<int32>(Which) + 7 * Side);
		Track.bWrap = true;
		FHumScene Scene;
		Scene.Dice.Start(0.01f, FarRate, 61031 + 1013 * static_cast<int32>(Which));
		Scene.Side = Side;
		PlayHum(Track, Scene, Which);
		if (Which == EGloamHum::Drips || Which == EGloamHum::Glass || Which == EGloamHum::Frost || Which == EGloamHum::Growth || Which == EGloamHum::Night) { Track.Space(0.083f, 0.70f, 0.45f, 0.6f); }
		Track.Tame(Which == EGloamHum::Deep ? 700.f : Which == EGloamHum::Rain || Which == EGloamHum::Storm || Which == EGloamHum::Hiss ? 5200.f : 4200.f);
		const TArray<int16> One = Track.Finish(0.80f, 0.12f);
		if (Sides == 1) { return One; }
		if (Side == 0) { Out.SetNumZeroed(One.Num() * 2); }
		for (int32 Index = 0; Index < One.Num(); ++Index) { Out[Index * 2 + Side] = One[Index]; }
	}
	return Out;
}

void GloamSynth::PlayLater(FGloamTrack& Track, EGloamCue Which)
{
	switch (Which)
	{
	// ---- Doors: a latch, a hinge, and the wood
	case EGloamCue::DoorOpen:
		Track.Tone(GloamTones::Brass, 0.f, 0.12f, 520.f, 480.f, 0.40f, 0.0012f, 30.f);
		Track.Thump(0.05f, 118.f, 0.45f, 22.f);
		Track.Throat(0.10f, 0.95f, 74.f, 118.f, 92.f, 0.80f, 27.f, 0.30f, 460.f, 1080.f, 1900.f, 1.3f, 0.70f);
		Track.Hiss(0.12f, 1.0f, 500.f, 900.f, 160.f, 0.25f, 0.30f, 2.5f);
		Track.Thump(1.05f, 84.f, 0.40f, 16.f);
		break;
	case EGloamCue::DoorShut:
		Track.Throat(0.f, 0.26f, 104.f, 82.f, 70.f, 0.80f, 30.f, 0.30f, 440.f, 1000.f, 1800.f, 1.2f, 0.35f);
		Track.Thump(0.24f, 74.f, 1.0f, 11.f);
		Track.Tone(GloamTones::Wood, 0.24f, 0.35f, 146.f, 138.f, 0.60f, 0.0015f, 13.f);
		Track.Hiss(0.24f, 0.16f, 2200.f, 500.f, 120.f, 0.70f, 0.0015f, 22.f);
		Track.Tone(GloamTones::Brass, 0.33f, 0.16f, 440.f, 420.f, 0.30f, 0.0012f, 26.f);
		break;
	case EGloamCue::DoorLocked:                             // it gives a finger's breadth, twice
		for (int32 Pull = 0; Pull < 2; ++Pull)
		{
			const float At = 0.17f * Pull;
			Track.Thump(At, 104.f, 0.8f - 0.15f * Pull, 20.f);
			Track.Tone(GloamTones::Brass, At + 0.012f, 0.22f, 318.f, 312.f, 0.45f, 0.0012f, 18.f);
			Track.Grains(At + 0.02f, 0.10f, 5, 600.f, 1500.f, 0.20f, 50.f);
		}
		break;
	case EGloamCue::HatchOpen:                              // the bolt, the lid, and the cold from below
		Track.Tone(GloamTones::Brass, 0.f, 0.30f, 240.f, 228.f, 0.60f, 0.0015f, 14.f);
		Track.Grains(0.03f, 0.25f, 10, 500.f, 1300.f, 0.25f, 44.f);
		Track.Throat(0.22f, 0.95f, 54.f, 86.f, 60.f, 0.70f, 17.f, 0.25f, 320.f, 840.f, 1600.f, 1.4f, 0.80f);
		Track.Thump(1.15f, 56.f, 1.1f, 6.f);
		Track.Thump(1.15f, 112.f, 0.4f, 10.f);
		Track.Band(1.10f, 1.6f, 240.f, 480.f, 5.f, 0.70f, 0.40f, 1.8f);
		break;
	case EGloamCue::StairWay:
		for (int32 Tread = 0; Tread < 4; ++Tread)
		{
			Track.Thump(0.24f * Tread, 96.f - 7.f * Tread, 0.75f - 0.08f * Tread, 20.f);
			Track.Hiss(0.24f * Tread + 0.02f, 0.12f, 1500.f, 600.f, 250.f, 0.40f, 0.01f, 18.f);
		}
		break;
	case EGloamCue::LadderClimb:
		for (int32 Rung = 0; Rung < 4; ++Rung)
		{
			Track.Tone(GloamTones::Wood, 0.21f * Rung, 0.16f, 205.f + 12.f * Rung, 190.f + 12.f * Rung, 0.65f, 0.0015f, 21.f);
			Track.Thump(0.21f * Rung, 116.f, 0.45f, 24.f);
		}
		Track.Throat(0.30f, 0.34f, 98.f, 126.f, 104.f, 0.85f, 32.f, 0.30f, 480.f, 1050.f, 1800.f, 1.2f, 0.25f);
		break;
	case EGloamCue::HoleFall:
		Track.Band(0.f, 0.85f, 900.f, 240.f, 3.f, 1.0f, 0.10f, 1.4f);
		Track.Thump(0.86f, 52.f, 1.3f, 6.5f);
		Track.Thump(0.86f, 106.f, 0.5f, 11.f);
		Track.Hiss(0.86f, 0.35f, 2000.f, 400.f, 100.f, 0.9f, 0.002f, 12.f);
		Track.Grains(0.92f, 0.6f, 12, 400.f, 1400.f, 0.20f, 44.f);
		break;
	case EGloamCue::LiftRun:
		Track.Thump(0.f, 70.f, 0.9f, 10.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.5f, 196.f, 192.f, 0.45f, 0.0015f, 8.f);
		for (int32 Link = 0; Link < 17; ++Link) { Track.Tone(GloamTones::Brass, 0.18f + 0.145f * Link, 0.12f, Link % 2 == 0 ? 410.f : 366.f, 350.f, 0.20f, 0.0012f, 30.f); }
		Track.Throat(0.15f, 2.3f, 48.f, 62.f, 50.f, 0.55f, 13.f, 0.20f, 260.f, 700.f, 1400.f, 1.3f, 0.55f);
		Track.Thump(2.62f, 64.f, 1.0f, 9.f);
		break;

	// ---- Weather
	case EGloamCue::ThunderFar:
		for (int32 Roll = 0; Roll < 7; ++Roll)
		{
			const float At = 0.10f + 0.42f * Roll + Track.Random(-0.08f, 0.14f);
			const float Size = (Roll < 2 ? 0.7f : 1.0f - 0.12f * Roll) * Track.Random(0.6f, 1.f);
			Track.Hiss(At, 1.3f, 330.f, 110.f, 40.f, 1.8f * Size, 0.16f, 2.6f);
			Track.Thump(At + 0.05f, Track.Random(46.f, 62.f), 0.5f * Size, 3.6f);
			Track.Thump(At + 0.05f, Track.Random(92.f, 118.f), 0.22f * Size, 5.f);
		}
		break;
	case EGloamCue::ThunderStrike:
		for (int32 Tear = 0; Tear < 5; ++Tear) { Track.Hiss(0.022f * Tear + Track.Random(0.f, 0.012f), 0.10f, 7800.f, 1800.f, 500.f, 1.3f - 0.15f * Tear, 0.0012f, 30.f); }
		Track.Hiss(0.10f, 2.2f, 2400.f, 150.f, 50.f, 3.6f, 0.004f, 2.0f);
		Track.Thump(0.10f, 44.f, 1.5f, 2.8f);
		Track.Thump(0.10f, 98.f, 0.7f, 4.5f);
		for (int32 Roll = 0; Roll < 4; ++Roll) { Track.Hiss(0.8f + 0.45f * Roll, 1.0f, 380.f, 130.f, 45.f, 4.0f - 0.8f * Roll, 0.14f, 2.6f); }
		break;
	case EGloamCue::WindGust:
		Track.Band(0.f, 2.8f, 280.f, 640.f, 5.f, 1.0f, 0.90f, 0.7f);
		Track.Band(0.4f, 2.4f, 620.f, 380.f, 7.f, 0.55f, 0.80f, 0.8f);
		Track.Hiss(0.f, 2.8f, 600.f, 1500.f, 220.f, 0.65f, 1.1f, 0.6f);
		break;

	// ---- Water
	case EGloamCue::WaterRise:
		Track.Hiss(0.f, 3.8f, 320.f, 1500.f, 110.f, 1.2f, 1.6f, 0.35f);
		Track.Band(0.f, 3.8f, 160.f, 420.f, 3.f, 0.9f, 1.2f, 0.3f);
		for (int32 Bubble = 0; Bubble < 24; ++Bubble) { Track.Drop(0.3f + 0.13f * Bubble + Track.Random(0.f, 0.08f), Track.Random(180.f, 380.f) * (1.f + 0.05f * Bubble), Track.Random(0.15f, 0.40f)); }
		break;
	case EGloamCue::WaterDrain:
		Track.Hiss(0.f, 3.4f, 1500.f, 340.f, 110.f, 1.2f, 0.30f, 0.7f);
		for (int32 Gulp = 0; Gulp < 9; ++Gulp) { Track.Throat(0.5f + 0.31f * Gulp, 0.27f, 74.f, 118.f, 62.f, 0.55f, 15.f, 0.45f, 230.f, 560.f, 1200.f, 1.6f, 0.45f + 0.05f * Gulp); }
		for (int32 Bubble = 0; Bubble < 12; ++Bubble) { Track.Drop(0.4f + 0.24f * Bubble, Track.Random(150.f, 330.f), 0.25f); }
		break;
	case EGloamCue::Plunge:
		Track.Hiss(0.f, 0.70f, 4200.f, 500.f, 160.f, 1.4f, 0.004f, 6.f);
		Track.Thump(0.f, 62.f, 1.1f, 9.f);
		Track.Thump(0.f, 118.f, 0.4f, 13.f);
		for (int32 Bubble = 0; Bubble < 15; ++Bubble) { Track.Drop(0.12f + 0.075f * Bubble + Track.Random(0.f, 0.04f), Track.Random(190.f, 520.f), 0.45f - 0.022f * Bubble); }
		break;
	case EGloamCue::AirBell:                                // a gulp of air under a bell
		Track.Throat(0.f, 0.55f, 150.f, 215.f, 170.f, 0.05f, 8.f, 0.92f, 620.f, 1350.f, 2500.f, 1.7f, 0.60f);
		Track.Tone(GloamTones::Bell, 0.04f, 1.3f, 392.f, 391.f, 0.22f, 0.004f, 3.4f);
		for (int32 Bubble = 0; Bubble < 8; ++Bubble) { Track.Drop(0.06f * Bubble, 260.f + 55.f * Bubble, 0.36f); }
		break;
	case EGloamCue::Surfacing:
		Track.Hiss(0.f, 0.60f, 900.f, 4000.f, 260.f, 1.1f, 0.10f, 5.f);
		Track.Throat(0.16f, 0.60f, 160.f, 236.f, 180.f, 0.05f, 8.f, 0.95f, 700.f, 1450.f, 2600.f, 1.8f, 0.55f);
		for (int32 Bubble = 0; Bubble < 9; ++Bubble) { Track.Drop(0.30f + 0.09f * Bubble + Track.Random(0.f, 0.05f), Track.Random(420.f, 920.f), 0.28f); }
		break;

	// ---- The great machines
	case EGloamCue::SluiceTurn:
		Track.Tone(GloamTones::Brass, 0.f, 0.6f, 148.f, 142.f, 0.6f, 0.002f, 6.f);
		for (int32 Tooth = 0; Tooth < 9; ++Tooth) { Track.Tone(GloamTones::Brass, 0.12f + 0.17f * Tooth, 0.22f, 262.f, 250.f, 0.32f, 0.0012f, 20.f); Track.Thump(0.12f + 0.17f * Tooth, 88.f, 0.35f, 18.f); }
		Track.Throat(0.2f, 1.6f, 44.f, 64.f, 52.f, 0.65f, 12.f, 0.2f, 240.f, 640.f, 1300.f, 1.4f, 0.7f);
		Track.Hiss(1.3f, 2.6f, 500.f, 2200.f, 120.f, 3.0f, 0.7f, 0.8f);
		break;
	case EGloamCue::FurnaceLight:
		for (int32 Spark = 0; Spark < 3; ++Spark) { Track.Hiss(0.16f * Spark, 0.06f, 5200.f, 2000.f, 900.f, 0.6f, 0.0012f, 45.f); }
		Track.Hiss(0.52f, 2.8f, 420.f, 1100.f, 60.f, 6.0f, 0.12f, 1.1f);
		Track.Thump(0.52f, 46.f, 1.4f, 4.f);
		Track.Thump(0.52f, 98.f, 0.55f, 6.f);
		Track.Grains(0.6f, 2.4f, 34, 600.f, 2000.f, 0.38f, 48.f);
		break;
	case EGloamCue::FanStart:
		Track.Thump(0.f, 74.f, 0.9f, 9.f);
		Track.Tone(GloamTones::Brass, 0.02f, 3.6f, 52.f, 174.f, 0.35f, 0.9f, 0.4f);
		for (int32 Blade = 0; Blade < 15; ++Blade)
		{
			const float At = 3.7f * FMath::Pow((Blade + 1) / 16.f, 0.6f);       // slow at first, then faster
			Track.Band(At, 0.34f, 340.f + 14.f * Blade, 560.f, 2.f, 0.35f + 0.04f * Blade, 0.10f, 5.f);
		}
		Track.Hiss(0.4f, 3.5f, 260.f, 1100.f, 90.f, 0.8f, 2.2f, 0.4f);
		break;
	case EGloamCue::MachineRest:
		Track.Tone(GloamTones::Brass, 0.f, 2.6f, 168.f, 44.f, 0.45f, 0.05f, 0.9f);
		Track.Hiss(0.f, 2.8f, 1300.f, 180.f, 70.f, 1.0f, 0.05f, 1.1f);
		for (int32 Beat = 0; Beat < 5; ++Beat) { Track.Thump(0.18f * Beat * (1.f + 0.42f * Beat), 78.f - 5.f * Beat, 0.7f - 0.1f * Beat, 12.f); }
		Track.Thump(2.55f, 54.f, 0.9f, 7.f);
		break;

	// ---- The regions
	case EGloamCue::GreatBreath:                            // it blows at once: whoever calls it has given his warning before
		Track.Hiss(0.f, 3.9f, 260.f, 760.f, 50.f, 1.9f, 0.35f, 0.8f);
		Track.Band(0.f, 3.4f, 210.f, 390.f, 2.5f, 0.55f, 0.50f, 0.8f);
		Track.Throat(0.05f, 3.4f, 38.f, 52.f, 34.f, 0.35f, 6.f, 0.55f, 170.f, 430.f, 1000.f, 1.7f, 0.9f);
		break;
	case EGloamCue::SleeperTurn:
		Track.Throat(0.f, 4.2f, 33.f, 46.f, 28.f, 0.55f, 7.f, 0.25f, 150.f, 400.f, 900.f, 1.8f, 2.2f);
		Track.Thump(0.9f, 36.f, 1.3f, 2.6f);
		Track.Thump(0.9f, 88.f, 0.55f, 4.f);
		Track.Thump(2.3f, 40.f, 1.1f, 2.8f);
		Track.Hiss(0.7f, 3.4f, 420.f, 120.f, 50.f, 1.5f, 0.7f, 0.8f);
		for (int32 Gulp = 0; Gulp < 7; ++Gulp) { Track.Drop(0.8f + 0.42f * Gulp, Track.Random(90.f, 190.f), 0.45f); }
		break;
	case EGloamCue::CrustCrack:
		Track.Hiss(0.f, 0.07f, 4800.f, 1300.f, 400.f, 1.0f, 0.0012f, 34.f);
		Track.Thump(0.f, 108.f, 0.7f, 18.f);
		Track.Grains(0.02f, 0.9f, 26, 700.f, 2900.f, 0.30f, 55.f);
		Track.Band(0.08f, 0.5f, 1500.f, 420.f, 9.f, 0.5f, 0.004f, 6.f);
		break;
	case EGloamCue::CrustSink:
		Track.Thump(0.f, 50.f, 1.2f, 6.f);
		Track.Thump(0.f, 102.f, 0.5f, 10.f);
		Track.Hiss(0.f, 2.6f, 2600.f, 600.f, 180.f, 2.0f, 0.02f, 1.4f);
		Track.Grains(0.05f, 2.3f, 48, 800.f, 3000.f, 0.22f, 58.f);
		for (int32 Bubble = 0; Bubble < 6; ++Bubble) { Track.Drop(0.8f + 0.26f * Bubble, Track.Random(140.f, 260.f), 0.35f); }
		break;
	case EGloamCue::BoomSwing:                              // rope first, then the spar goes by
		Track.Throat(0.f, 0.75f, 98.f, 138.f, 108.f, 0.85f, 33.f, 0.30f, 480.f, 1100.f, 1900.f, 1.2f, 0.60f);
		Track.Band(0.65f, 0.95f, 240.f, 780.f, 2.5f, 1.3f, 0.35f, 2.4f);
		Track.Thump(1.55f, 82.f, 0.9f, 11.f);
		Track.Tone(GloamTones::Wood, 1.55f, 0.5f, 128.f, 122.f, 0.5f, 0.0015f, 9.f);
		break;
	case EGloamCue::RootCreak:
		Track.Throat(0.f, 1.5f, 38.f, 56.f, 46.f, 0.90f, 14.f, 0.25f, 330.f, 860.f, 1650.f, 1.4f, 1.0f);
		Track.Throat(1.1f, 1.7f, 46.f, 71.f, 52.f, 0.90f, 21.f, 0.25f, 380.f, 960.f, 1750.f, 1.3f, 0.8f);
		Track.Grains(0.2f, 2.4f, 26, 350.f, 1200.f, 0.24f, 44.f);
		break;
	case EGloamCue::RootClose:
		Track.Throat(0.f, 0.7f, 52.f, 88.f, 60.f, 0.85f, 24.f, 0.30f, 360.f, 900.f, 1700.f, 1.3f, 0.8f);
		Track.Thump(0.62f, 60.f, 1.2f, 7.f);
		Track.Tone(GloamTones::Wood, 0.62f, 0.6f, 104.f, 98.f, 0.7f, 0.0015f, 8.f);
		Track.Grains(0.66f, 0.8f, 16, 400.f, 1500.f, 0.22f, 46.f);
		break;
	case EGloamCue::BudOpen:                                // wet, soft, and a sigh
		for (int32 Leaf = 0; Leaf < 5; ++Leaf) { Track.Drop(0.09f * Leaf, 210.f + 60.f * Leaf, 0.50f); Track.Hiss(0.09f * Leaf, 0.12f, 1300.f, 700.f, 250.f, 0.45f, 0.02f, 14.f); }
		Track.Hiss(0.42f, 0.9f, 900.f, 2400.f, 350.f, 0.45f, 0.12f, 4.f);
		Track.Tone(GloamTones::Hollow, 0.42f, 0.9f, 330.f, 392.f, 0.18f, 0.10f, 4.f);
		break;
	case EGloamCue::TapRoot:
		Track.Tone(GloamTones::Wood, 0.f, 0.3f, 176.f, 168.f, 0.6f, 0.0015f, 12.f);
		Track.Thump(0.f, 96.f, 0.5f, 16.f);
		for (int32 Run = 0; Run < 13; ++Run) { Track.Drop(0.22f + 0.12f * Run + Track.Random(0.f, 0.04f), Track.Random(230.f, 420.f), 0.40f); }
		Track.Hiss(0.2f, 1.6f, 900.f, 600.f, 220.f, 0.30f, 0.20f, 1.8f);
		break;
	case EGloamCue::PaneFall:
		Track.Hiss(0.f, 0.10f, 6500.f, 2200.f, 900.f, 1.0f, 0.0012f, 28.f);
		for (int32 Shard = 0; Shard < 11; ++Shard) { const float Hz = Track.Random(900.f, 2900.f); Track.Tone(GloamTones::Glass, Track.Random(0.f, 0.55f), 0.45f, Hz, Hz * 0.97f, 0.30f, 0.0012f, 11.f); }
		Track.Thump(0.f, 92.f, 0.45f, 18.f);
		Track.Grains(0.10f, 1.0f, 20, 1500.f, 3600.f, 0.14f, 50.f);
		break;
	case EGloamCue::StreetLamp:
		Track.Hiss(0.f, 0.28f, 1200.f, 2600.f, 500.f, 0.40f, 0.03f, 9.f);
		Track.Tone(GloamTones::Glass, 0.05f, 1.2f, 587.f, 587.f, 0.45f, 0.006f, 4.f);
		Track.Tone(GloamTones::Glass, 0.16f, 1.2f, 880.f, 880.f, 0.30f, 0.006f, 4.f);
		break;

	// ---- Hours and animals
	case EGloamCue::WatchBell:                              // one stroke; how many strokes says which watch it is
		Track.Tone(GloamTones::Bell, 0.f, 4.6f, 220.f, 219.6f, 1.0f, 0.004f, 1.0f);
		Track.Tone(GloamTones::Bell, 0.f, 3.4f, 330.f, 329.6f, 0.30f, 0.004f, 1.6f);
		Track.Thump(0.f, 110.f, 0.4f, 9.f);
		break;
	case EGloamCue::WalkerStep:
		Track.Thump(0.f, 34.f, 1.5f, 3.2f);
		Track.Thump(0.f, 80.f, 1.05f, 5.f);
		Track.Hiss(0.f, 1.2f, 700.f, 150.f, 45.f, 3.4f, 0.004f, 3.0f);
		Track.Grains(0.10f, 1.3f, 24, 300.f, 1300.f, 0.22f, 42.f);
		Track.Throat(0.5f, 1.1f, 44.f, 58.f, 46.f, 0.80f, 11.f, 0.20f, 240.f, 640.f, 1300.f, 1.3f, 0.35f);
		break;
	case EGloamCue::WalkerCall:
		Track.Throat(0.f, 3.6f, 58.f, 92.f, 44.f, 0.18f, 5.f, 0.15f, 190.f, 460.f, 1050.f, 1.8f, 1.0f);
		Track.Tone(GloamTones::Hollow, 0.1f, 3.5f, 92.f, 66.f, 0.55f, 0.7f, 0.5f);
		Track.Tone(GloamTones::Hollow, 0.4f, 3.0f, 138.f, 101.f, 0.30f, 0.8f, 0.7f);
		break;
	case EGloamCue::ShoalRush:
		Track.Hiss(0.f, 1.5f, 900.f, 2600.f, 300.f, 0.9f, 0.35f, 2.2f);
		for (int32 Fin = 0; Fin < 26; ++Fin) { Track.Drop(0.05f + 0.05f * Fin + Track.Random(0.f, 0.03f), Track.Random(520.f, 1200.f), 0.26f); }
		break;

	// ---- Fishing
	case EGloamCue::LineCast:
		Track.Band(0.f, 0.34f, 700.f, 2200.f, 3.f, 0.9f, 0.08f, 6.f);
		for (int32 Click = 0; Click < 9; ++Click) { Track.Tone(GloamTones::Tick, 0.10f + 0.045f * Click, 0.05f, 1050.f, 980.f, 0.16f, 0.0012f, 60.f); }
		Track.Drop(0.72f, 420.f, 0.7f);
		Track.Hiss(0.72f, 0.28f, 2200.f, 700.f, 250.f, 0.45f, 0.004f, 14.f);
		break;
	case EGloamCue::FishBite:                               // the float goes under, and the reel says so
		Track.Drop(0.f, 300.f, 0.9f);
		Track.Drop(0.07f, 460.f, 0.7f);
		Track.Tone(GloamTones::Glass, 0.02f, 0.45f, 1175.f, 1170.f, 0.35f, 0.002f, 9.f);
		for (int32 Click = 0; Click < 7; ++Click) { Track.Tone(GloamTones::Tick, 0.10f + 0.030f * Click, 0.05f, 1400.f, 1300.f, 0.30f, 0.0012f, 60.f); }
		break;
	case EGloamCue::LineHum:                                // the line before it breaks
		Track.Throat(0.f, 0.85f, 196.f, 262.f, 294.f, 0.10f, 9.f, 0.05f, 900.f, 1700.f, 2600.f, 1.2f, 0.7f);
		Track.Tone(GloamTones::Brass, 0.f, 0.85f, 392.f, 587.f, 0.30f, 0.10f, 1.5f);
		break;
	case EGloamCue::FishLand:
		Track.Hiss(0.f, 0.5f, 3400.f, 700.f, 220.f, 1.0f, 0.006f, 8.f);
		for (int32 Slap = 0; Slap < 5; ++Slap) { Track.Thump(0.30f + 0.15f * Slap + Track.Random(0.f, 0.04f), 122.f, 0.75f - 0.1f * Slap, 24.f); Track.Hiss(0.30f + 0.15f * Slap, 0.07f, 1900.f, 700.f, 250.f, 0.45f, 0.002f, 30.f); }
		Track.Drop(0.2f, 520.f, 0.4f);
		break;

	// ---- Journeys and paper
	case EGloamCue::RudderTurn:
		Track.Throat(0.f, 1.0f, 66.f, 96.f, 74.f, 0.85f, 22.f, 0.30f, 420.f, 980.f, 1800.f, 1.3f, 0.8f);
		for (int32 Pawl = 0; Pawl < 5; ++Pawl) { Track.Tone(GloamTones::Wood, 0.15f + 0.18f * Pawl, 0.12f, 250.f, 235.f, 0.35f, 0.0015f, 26.f); }
		Track.Hiss(0.2f, 1.2f, 700.f, 1200.f, 200.f, 0.35f, 0.40f, 2.f);
		break;
	case EGloamCue::BargeHorn:
		Track.Throat(0.f, 2.2f, 87.f, 98.f, 93.f, 0.12f, 6.f, 0.08f, 330.f, 720.f, 1500.f, 1.25f, 1.0f);
		Track.Tone(GloamTones::Hollow, 0.05f, 2.2f, 98.f, 97.f, 0.50f, 0.20f, 0.5f);
		Track.Tone(GloamTones::Hollow, 0.05f, 2.2f, 147.f, 146.f, 0.35f, 0.25f, 0.6f);
		break;
	case EGloamCue::StoneShake:                             // the slab under one's feet, before it goes
		for (int32 Knock = 0; Knock < 11; ++Knock) { Track.Thump(0.11f * Knock + Track.Random(0.f, 0.04f), Track.Random(76.f, 124.f), 0.35f + 0.05f * Knock, 20.f); }
		Track.Hiss(0.f, 1.5f, 260.f, 620.f, 60.f, 1.1f, 0.60f, 0.8f);
		Track.Grains(0.1f, 1.5f, 26, 500.f, 1700.f, 0.24f, 50.f);
		break;
	case EGloamCue::StoneDrop:
		Track.Hiss(0.f, 0.12f, 2600.f, 700.f, 160.f, 1.1f, 0.0015f, 20.f);
		Track.Thump(0.f, 64.f, 1.2f, 7.f);
		Track.Thump(0.f, 116.f, 0.5f, 11.f);
		Track.Grains(0.05f, 0.8f, 18, 400.f, 1600.f, 0.25f, 44.f);
		Track.Band(0.15f, 1.2f, 600.f, 180.f, 3.f, 0.5f, 0.15f, 2.f);
		Track.Thump(1.55f, 48.f, 0.7f, 4.5f);                // it arrives, far below
		Track.Hiss(1.55f, 0.9f, 500.f, 150.f, 60.f, 0.7f, 0.01f, 5.f);
		break;
	case EGloamCue::MapTurn:
		Track.Hiss(0.f, 0.14f, 1500.f, 3200.f, 500.f, 0.7f, 0.05f, 9.f);
		Track.Hiss(0.13f, 0.20f, 2800.f, 1300.f, 450.f, 0.6f, 0.02f, 13.f);
		Track.Thump(0.20f, 130.f, 0.25f, 24.f);
		break;
	default:
		PlayNewest(Track, Which);                    // GloamCues7.cpp
		break;
	}
}
