// Version 1.0: finds by rarity, what a blow lands on, a hard blow taken, and events that were silent. Same instrument and same habits
// as GloamCues5.cpp; the rows (how loud, how long, how many variants) stand there with the others.
#include "Rules/GloamVoices.h"

namespace GloamCues7Local
{
	// All finds are built on D, A and E, open enough to fit any music under them.
	constexpr float D4 = 293.66f, A4 = 440.f, D5 = 587.33f, E5 = 659.26f, FSharp5 = 739.99f, A5 = 880.f, D6 = 1174.66f, E6 = 1318.51f, A6 = 1760.f;

	// The satchel itself: leather, buckles, and the floor under it.
	void Satchel(FGloamTrack& Track, float At, float Gain)
	{
		Track.Thump(At, 104.f, 0.9f * Gain, 24.f);
		Track.Hiss(At, 0.11f, 1500.f, 500.f, 160.f, 0.7f * Gain, 0.002f, 26.f);
		Track.Tone(GloamTones::Brass, At + 0.035f, 0.14f, 910.f, 880.f, 0.16f * Gain, 0.0015f, 30.f);
	}

	// A struck note with a little glass over it.
	void Chime(FGloamTrack& Track, float At, float Seconds, float Hz, float Gain, float Fall)
	{
		Track.Tone(GloamTones::Bell, At, Seconds, Hz, Hz, 0.75f * Gain, 0.003f, Fall);
		Track.Tone(GloamTones::Glass, At, Seconds * 0.8f, Hz * 2.f, Hz * 2.f, 0.20f * Gain, 0.004f, Fall * 1.3f);
	}

	// Fine dust that goes on ringing: single high notes of the chord, thinning out.
	void Shimmer(FGloamTrack& Track, float From, float Seconds, int32 HowMany, float Gain)
	{
		const float Notes[] = { D6, E6, A6, D6 * 2.f };
		for (int32 Spark = 0; Spark < HowMany; ++Spark)
		{
			const float Part = (Spark + Track.Roll()) / HowMany;
			const float Hz = Notes[FMath::Min(3, static_cast<int32>(Track.Roll() * 4.f))];
			Track.Tone(GloamTones::Pure, From + Seconds * Part, 0.7f, Hz, Hz, Gain * (1.f - 0.7f * Part) * Track.Random(0.5f, 1.f), 0.004f, 7.f);
		}
	}
}

void GloamSynth::PlayNewest(FGloamTrack& Track, EGloamCue Which)
{
	using namespace GloamCues7Local;
	switch (Which)
	{
	// ---- What falls to the floor. Every step up adds a note, a longer tail and more light.
	case EGloamCue::ItemLands:
		Satchel(Track, 0.f, 1.f);
		break;
	case EGloamCue::LandEtched:                             // one tap
		Satchel(Track, 0.f, 0.7f);
		Chime(Track, 0.02f, 0.55f, A5, 0.55f, 7.f);
		break;
	case EGloamCue::LandGilded:                             // two, upwards
		Satchel(Track, 0.f, 0.7f);
		Chime(Track, 0.02f, 0.80f, D5, 0.65f, 4.6f);
		Chime(Track, 0.13f, 0.95f, A5, 0.65f, 4.4f);
		break;
	case EGloamCue::LandMoonlit:                            // three, and they ring on
		Satchel(Track, 0.f, 0.6f);
		Chime(Track, 0.02f, 1.30f, D5, 0.65f, 3.2f);
		Chime(Track, 0.14f, 1.40f, A5, 0.60f, 3.0f);
		Chime(Track, 0.27f, 1.60f, E6, 0.45f, 2.8f);
		Track.Pad(0.10f, 1.8f, D4, 0.22f, 0.35f, 1.2f, 0.4f, 0.8f);
		Shimmer(Track, 0.40f, 1.0f, 7, 0.08f);
		break;
	case EGloamCue::LandStoried:                            // a low bell answers the floor, four steps climb out of it
		Satchel(Track, 0.f, 0.6f);
		Track.Thump(0.02f, 73.4f, 0.8f, 5.f);
		Track.Tone(GloamTones::Bell, 0.02f, 2.6f, D4, D4, 0.70f, 0.004f, 1.6f);
		Chime(Track, 0.16f, 1.9f, A4, 0.55f, 2.2f);
		Chime(Track, 0.30f, 2.0f, D5, 0.60f, 2.1f);
		Chime(Track, 0.44f, 2.1f, A5, 0.60f, 2.0f);
		Chime(Track, 0.60f, 2.2f, E6, 0.42f, 1.9f);
		Track.Pad(0.30f, 2.5f, D4, 0.30f, 0.6f, 1.6f, 0.5f, 0.7f);
		Shimmer(Track, 0.75f, 1.8f, 14, 0.09f);
		break;
	case EGloamCue::LandMatched:                            // two voices that answer each other: it belongs to something
		Satchel(Track, 0.f, 0.6f);
		Track.Thump(0.02f, 73.4f, 0.8f, 5.f);
		Track.Tone(GloamTones::Bell, 0.02f, 2.8f, D4, D4, 0.65f, 0.004f, 1.5f);
		for (int32 Turn = 0; Turn < 2; ++Turn)
		{
			const float Off = 0.16f + 0.48f * Turn;
			const float Up = Turn == 0 ? 1.f : 1.4983f;     // the second a fifth higher
			Chime(Track, Off, 1.9f, D5 * Up, 0.55f, 2.1f);
			Chime(Track, Off + 0.12f, 1.9f, E5 * Up, 0.50f, 2.1f);
			Chime(Track, Off + 0.24f, 2.2f, A5 * Up, 0.55f, 1.8f);
		}
		Track.Pad(0.30f, 3.0f, D4, 0.28f, 0.7f, 1.8f, 0.5f, 0.6f);
		Track.Pad(0.78f, 2.6f, A4, 0.20f, 0.6f, 1.7f, 0.4f, 0.6f);
		Shimmer(Track, 1.10f, 2.0f, 20, 0.09f);
		break;
	case EGloamCue::LandAbyssal:                            // the deep draws breath, one great stroke, and then everything above it lights up
		Satchel(Track, 0.f, 0.5f);
		Track.Band(0.02f, 0.62f, 160.f, 900.f, 4.f, 0.75f, 0.50f, 0.3f);
		Track.Thump(0.62f, 55.f, 1.2f, 3.2f);
		Track.Tone(GloamTones::Bell, 0.62f, 3.6f, D4 * 0.5f, D4 * 0.5f, 0.95f, 0.004f, 1.0f);
		Track.Tone(GloamTones::Bell, 0.64f, 3.4f, A4 * 0.5f, A4 * 0.5f, 0.55f, 0.006f, 1.2f);
		Chime(Track, 0.86f, 2.4f, D5, 0.55f, 1.7f);
		Chime(Track, 0.99f, 2.4f, FSharp5, 0.50f, 1.7f);
		Chime(Track, 1.12f, 2.5f, A5, 0.55f, 1.6f);
		Chime(Track, 1.25f, 2.6f, D6, 0.45f, 1.6f);
		Chime(Track, 1.42f, 2.8f, E6, 0.42f, 1.5f);
		Track.Pad(0.70f, 3.8f, D4, 0.36f, 0.9f, 2.2f, 0.55f, 0.5f);
		Track.Pad(1.10f, 3.4f, A4, 0.24f, 0.8f, 2.1f, 0.45f, 0.5f);
		Shimmer(Track, 1.50f, 2.6f, 30, 0.10f);
		break;

	// ---- What the hand takes
	case EGloamCue::TakeFine:                               // Etched and Gilded: the strap, and one clear note
		Track.Hiss(0.f, 0.15f, 2800.f, 1300.f, 450.f, 0.6f, 0.012f, 17.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.22f, 587.f, 592.f, 0.35f, 0.002f, 15.f);
		Chime(Track, 0.05f, 0.75f, A5, 0.45f, 5.5f);
		break;
	case EGloamCue::TakeGrand:                              // Storied and above: the chord of its landing at once, and a breath
		Track.Hiss(0.f, 0.30f, 1200.f, 3600.f, 450.f, 0.55f, 0.12f, 7.f);
		Track.Tone(GloamTones::Bell, 0.05f, 2.2f, D4, D4, 0.55f, 0.004f, 1.9f);
		Chime(Track, 0.06f, 1.9f, D5, 0.50f, 2.2f);
		Chime(Track, 0.10f, 1.9f, A5, 0.50f, 2.2f);
		Chime(Track, 0.18f, 2.0f, E6, 0.35f, 2.1f);
		Track.Pad(0.10f, 2.1f, D4, 0.25f, 0.4f, 1.4f, 0.5f, 0.7f);
		Shimmer(Track, 0.30f, 1.2f, 10, 0.08f);
		break;
	case EGloamCue::TonicFound:                             // a full flask against the belt
		Track.Tone(GloamTones::Glass, 0.f, 0.32f, 1240.f, 1230.f, 0.45f, 0.0015f, 13.f);
		Track.Tone(GloamTones::Glass, 0.07f, 0.28f, 1480.f, 1470.f, 0.30f, 0.0015f, 14.f);
		Track.Drop(0.06f, 410.f, 0.55f);
		Track.Drop(0.15f, 520.f, 0.40f);
		break;
	case EGloamCue::MoteTaken:                              // warmth that goes in: a soft swell, no stroke
		Track.Tone(GloamTones::Pure, 0.f, 0.55f, 440.f, 587.f, 0.55f, 0.09f, 5.f);
		Track.Tone(GloamTones::Pure, 0.05f, 0.55f, 659.f, 880.f, 0.32f, 0.10f, 5.f);
		Track.Hiss(0.f, 0.45f, 700.f, 2200.f, 250.f, 0.45f, 0.10f, 6.f);
		break;

	// ---- What a blow lands on. Brass and tin keep the old Hit.
	case EGloamCue::HitFlesh:
		Track.Thump(0.f, 112.f, 1.0f, 27.f);
		Track.Hiss(0.f, 0.09f, 1500.f, 420.f, 110.f, 1.2f, 0.0012f, 32.f);
		Track.Drop(0.018f, 230.f, 0.28f);
		break;
	case EGloamCue::HitShell:                               // a dry crack, hollow behind it
		Track.Tone(GloamTones::Wood, 0.f, 0.13f, 780.f, 640.f, 0.75f, 0.0012f, 34.f);
		Track.Thump(0.f, 176.f, 0.6f, 30.f);
		Track.Hiss(0.f, 0.045f, 5200.f, 1800.f, 700.f, 0.9f, 0.0012f, 60.f);
		Track.Grains(0.02f, 0.10f, 5, 900.f, 2400.f, 0.22f, 60.f);
		break;
	case EGloamCue::HitGlass:
		Track.Tone(GloamTones::Glass, 0.f, 0.26f, 1320.f, 1290.f, 0.55f, 0.0012f, 17.f);
		Track.Tone(GloamTones::Glass, 0.004f, 0.20f, 1910.f, 1880.f, 0.28f, 0.0012f, 21.f);
		Track.Thump(0.f, 150.f, 0.45f, 32.f);
		Track.Grains(0.015f, 0.13f, 7, 1900.f, 4200.f, 0.16f, 48.f);
		break;
	case EGloamCue::HitWood:
		Track.Tone(GloamTones::Wood, 0.f, 0.20f, 262.f, 236.f, 0.95f, 0.0012f, 22.f);
		Track.Thump(0.f, 122.f, 0.6f, 27.f);
		Track.Hiss(0.f, 0.06f, 2600.f, 700.f, 220.f, 0.8f, 0.0012f, 44.f);
		break;
	case EGloamCue::HitSoft:                                // silt, wax, jelly and stalks: it gives way
		Track.Thump(0.f, 86.f, 0.85f, 21.f);
		Track.Hiss(0.f, 0.17f, 820.f, 260.f, 70.f, 1.2f, 0.006f, 17.f);
		Track.Drop(0.03f, 310.f, 0.42f);
		Track.Drop(0.075f, 225.f, 0.28f);
		break;
	case EGloamCue::HitPaper:                               // wings, feathers and wet pages: a slap with air in it
		Track.Hiss(0.f, 0.13f, 3300.f, 1100.f, 420.f, 1.2f, 0.0025f, 23.f);
		Track.Thump(0.f, 138.f, 0.5f, 32.f);
		Track.Band(0.02f, 0.20f, 900.f, 420.f, 2.f, 0.55f, 0.03f, 13.f);
		break;

	// ---- The hero
	case EGloamCue::HeroHurtHard:                           // the ordinary one is a knock; this one takes the breath
		Track.Thump(0.f, 62.f, 1.2f, 8.f);
		Track.Tone(GloamTones::Hollow, 0.f, 0.55f, 165.f, 70.f, 0.9f, 0.002f, 6.5f);
		Track.Hiss(0.f, 0.22f, 2600.f, 380.f, 80.f, 1.0f, 0.0015f, 14.f);
		Track.Tone(GloamTones::Glass, 0.f, 0.50f, 540.f, 400.f, 0.30f, 0.0015f, 8.f);
		Track.Band(0.10f, 0.45f, 700.f, 330.f, 2.5f, 0.35f, 0.10f, 6.f);
		break;
	case EGloamCue::HeartBeat:                              // two pairs, at the times the pad beats them: Beats in Hero/GloamFlow4.cpp
		for (int32 Pair = 0; Pair < 2; ++Pair)
		{
			Track.Thump(0.78f * Pair, 64.f, 1.0f - 0.15f * Pair, 15.f);
			Track.Hiss(0.78f * Pair, 0.05f, 420.f, 200.f, 50.f, 0.4f, 0.004f, 40.f);
			Track.Thump(0.78f * Pair + 0.17f, 54.f, 0.75f - 0.15f * Pair, 13.f);
		}
		break;

	// ---- The ground
	case EGloamCue::GroundFreeze:                           // it creeps, and then it carries
		Track.Grains(0.f, 0.9f, 26, 1500.f, 3800.f, 0.20f, 55.f);
		Track.Band(0.f, 0.9f, 1300.f, 2900.f, 5.f, 0.35f, 0.25f, 2.6f);
		Track.Tone(GloamTones::Glass, 0.62f, 0.50f, 660.f, 610.f, 0.40f, 0.0015f, 9.f);
		Track.Thump(0.62f, 92.f, 0.45f, 18.f);
		break;
	case EGloamCue::GroundQuench:                           // water on something hot
		Track.Hiss(0.f, 1.3f, 6200.f, 1500.f, 700.f, 1.1f, 0.02f, 3.0f);
		Track.Band(0.05f, 0.9f, 420.f, 200.f, 1.5f, 0.6f, 0.05f, 4.f);
		for (int32 Pop = 0; Pop < 7; ++Pop) { Track.Drop(Track.Random(0.05f, 0.8f), Track.Random(200.f, 420.f), 0.30f); }
		break;
	case EGloamCue::OilPour:
		Track.Band(0.f, 0.95f, 260.f, 190.f, 2.f, 0.8f, 0.10f, 2.2f);
		for (int32 Gulp = 0; Gulp < 7; ++Gulp) { Track.Drop(0.05f + 0.12f * Gulp + Track.Random(0.f, 0.03f), Track.Random(140.f, 230.f), 0.65f - 0.05f * Gulp); }
		break;

	// ---- People
	case EGloamCue::WeaponDown:                             // it falls, it bounces twice, and a knee comes down beside it
		Track.Tone(GloamTones::Brass, 0.f, 0.42f, 520.f, 512.f, 0.70f, 0.0012f, 11.f);
		Track.Thump(0.f, 120.f, 0.5f, 26.f);
		Track.Tone(GloamTones::Brass, 0.19f, 0.32f, 566.f, 560.f, 0.42f, 0.0012f, 14.f);
		Track.Tone(GloamTones::Brass, 0.30f, 0.30f, 545.f, 540.f, 0.26f, 0.0012f, 16.f);
		Track.Thump(0.52f, 88.f, 0.8f, 19.f);
		Track.Hiss(0.52f, 0.20f, 900.f, 400.f, 120.f, 0.6f, 0.01f, 16.f);
		break;
	case EGloamCue::WorkHammer:                             // somebody else's work: a stroke and its echo off the anvil
		Track.Tone(GloamTones::Brass, 0.f, 0.36f, 690.f, 684.f, 0.70f, 0.0012f, 13.f);
		Track.Thump(0.f, 150.f, 0.55f, 27.f);
		Track.Tone(GloamTones::Brass, 0.15f, 0.20f, 712.f, 706.f, 0.22f, 0.0012f, 20.f);
		break;
	case EGloamCue::WorkDig:                                // a spade goes in, and what it brings falls
		Track.Hiss(0.f, 0.17f, 1900.f, 800.f, 260.f, 0.95f, 0.012f, 17.f);
		Track.Thump(0.02f, 132.f, 0.45f, 26.f);
		Track.Grains(0.24f, 0.35f, 11, 420.f, 1500.f, 0.28f, 48.f);
		break;
	case EGloamCue::PipCall:
		Track.Tone(GloamTones::Hollow,0.f,.28f,710.f,1120.f,.55f,.02f,10.f);
		Track.Tone(GloamTones::Glass,.08f,.75f,876.f,820.f,.44f,.012f,6.f);
		break;
	case EGloamCue::BrackenCall:
		Track.Grains(0.f,.29f,15,430.f,2400.f,.26f,54.f);
		Track.Tone(GloamTones::Wood,.05f,.39f,440.f,184.f,.9f,.004f,13.f);
		break;
	case EGloamCue::CinderCall:
		Track.Thump(.03f,142.f,.69f,24.f);
		Track.Hiss(.02f,.31f,3700.f,680.f,170.f,.82f,.004f,16.f);
		Track.Tone(GloamTones::Brass,0.f,.24f,670.f,430.f,.4f,.002f,19.f);
		break;
	case EGloamCue::RillCall:
		Track.Band(0.f,.56f,470.f,1840.f,7.f,.45f,.04f,8.f);
		Track.Tone(GloamTones::Glass,.12f,.52f,1254.f,930.f,.36f,.01f,7.f);
		break;
	case EGloamCue::VesperCall:
		Track.Tone(GloamTones::Bell,0.f,.76f,532.f,465.f,.41f,.018f,6.f);
		Track.Band(.05f,.55f,1970.f,394.f,5.f,.35f,.03f,7.f);
		Track.Grains(.02f,.25f,8,740.f,1920.f,.17f,49.f);
		break;
	case EGloamCue::BlastSmall:                             // a cork, not a cannon
		Track.Thump(0.f, 92.f, 0.9f, 15.f);
		Track.Hiss(0.f, 0.32f, 2400.f, 420.f, 130.f, 1.0f, 0.003f, 12.f);
		Track.Grains(0.03f, 0.25f, 6, 700.f, 1900.f, 0.16f, 50.f);
		break;
	default:
		break;
	}
}
