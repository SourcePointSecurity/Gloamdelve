// Creature voices, murmurs, footsteps, distant noises and music. See GloamVoices.h for the instrument they are played on.
#include "GloamVoices.h"

// <synth>
namespace GloamVoicesLocal
{
	// One row per kind of foe, in the order of EGloamFoeKind: pitch, roughness 0..1, its rate, breath 0..1, three
	// resonances, length, reach 0..1.
	constexpr int32 VoiceWidth = 9;
	const float VoiceTable[] =
	{
		330.f, 0.55f, 31.f, 0.25f, 720.f, 1650.f, 2900.f, 0.65f, 0.10f,    // Siltling: wet chitter
		 74.f, 0.45f, 17.f, 0.12f, 260.f,  820.f, 1900.f, 1.25f, 0.55f,    // Brass Usher: groaning metal
		205.f, 0.25f, 11.f, 0.18f, 380.f,  900.f, 2100.f, 0.90f, 0.25f,    // Wick Angler: gulps
		290.f, 0.10f,  6.f, 0.45f, 480.f, 1250.f, 2500.f, 1.10f, 0.30f,    // Chime Tender: a breathy hum
		128.f, 0.30f, 13.f, 0.75f, 330.f,  760.f, 1500.f, 0.95f, 0.30f,    // Swellcap: puffing
		430.f, 0.20f, 47.f, 0.15f, 980.f, 2050.f, 3200.f, 0.80f, 0.35f,    // Glass Heron: a hard clear cry
		 47.f, 0.60f,  9.f, 0.08f, 190.f,  560.f, 1300.f, 1.90f, 1.00f,    // Old Meridian: a great machine
		 41.f, 0.50f,  7.f, 0.40f, 170.f,  430.f, 1100.f, 2.00f, 1.00f,    // The Underbloom: a wet cave
		152.f, 0.65f, 27.f, 0.22f, 520.f, 1180.f, 2400.f, 0.75f, 0.35f,    // Kelp Hound: snarl
		176.f, 0.70f, 23.f, 0.55f, 640.f, 1500.f, 2700.f, 0.70f, 0.35f,    // Lantern Crab: hiss and clicks
		 96.f, 0.85f, 55.f, 0.20f, 420.f, 1350.f, 2800.f, 0.85f, 0.35f,    // Gutter Eel: a live wire under water
		470.f, 0.80f, 38.f, 0.50f, 900.f, 1900.f, 3000.f, 0.50f, 0.05f,    // Cinder Moth: flutter
		520.f, 0.15f, 19.f, 0.30f, 1100.f, 2300.f, 3100.f, 0.60f, 0.10f,   // Glass Urchin: ringing spines
		148.f, 0.08f,  5.f, 0.20f, 340.f,  820.f, 1800.f, 1.50f, 0.45f,    // Ink Ray: a long soft moan
		104.f, 0.38f, 19.f, 0.30f, 480.f, 1080.f, 2350.f, 0.95f, 0.45f,    // Drowned Diver: a man behind glass
		232.f, 0.04f,  6.f, 0.22f, 560.f, 1020.f, 2600.f, 1.30f, 0.40f,    // Tide Cantor: singing
		 63.f, 0.42f, 14.f, 0.22f, 360.f,  780.f, 2000.f, 1.60f, 1.00f,    // The Lampwright: a giant
		 53.f, 0.18f,  4.f, 0.30f, 210.f,  500.f, 1200.f, 2.10f, 1.00f,    // Mother Nacre: a horn from the deep
		262.f, 0.06f,  8.f, 0.40f, 520.f, 1150.f, 2300.f, 1.05f, 0.25f,    // Bell Jelly: a soft bell with breath in it
		 82.f, 0.80f, 29.f, 0.38f, 340.f,  900.f, 2100.f, 0.95f, 0.55f,    // Rust Boar: grunts through rusty plates
		590.f, 0.30f, 41.f, 0.30f, 1050.f, 2100.f, 3000.f, 0.42f, 0.05f,   // Mirror Eelet: a chirp, one of many
		312.f, 0.05f,  9.f, 0.42f, 400.f,  820.f, 2000.f, 1.20f, 0.35f,    // Star Owl: a hollow call
		116.f, 0.28f, 15.f, 0.25f, 500.f, 1120.f, 2400.f, 0.80f, 0.42f,    // Shield Bailiff: a man in a helmet
		174.f, 0.05f,  5.f, 0.30f, 430.f,  880.f, 2400.f, 1.35f, 0.38f,    // Wick Priest: a chant
		240.f, 0.32f, 25.f, 0.36f, 680.f, 1450.f, 2600.f, 0.68f, 0.32f,    // Bomb Runner: out of breath and in a hurry
		 70.f, 0.10f,  6.f, 0.20f, 420.f,  800.f, 2200.f, 1.90f, 1.00f,    // Choirmaster Ebb: many throats, one breath
		 44.f, 0.62f, 11.f, 0.38f, 240.f,  640.f, 1500.f, 2.00f, 1.00f,    // The Orphan Engine: a boiler that wants something
		 98.f, 0.22f, 21.f, 0.10f, 610.f, 1380.f, 2700.f, 1.30f, 1.00f,    // The Mayor of Tin: a speech through a tin funnel
		 88.f, 0.03f,  3.f, 0.55f, 300.f,  690.f, 1700.f, 2.30f, 1.00f,    // The Dream: a word that is almost a word
		190.f, 0.20f, 33.f, 0.06f, 760.f, 1700.f, 2900.f, 0.70f, 0.42f,    // Tin Warden: orders through a tin plate
		 91.f, 0.50f, 12.f, 0.34f, 280.f,  700.f, 1700.f, 1.10f, 0.50f,    // Shutterback: a big dog in a small house
		348.f, 0.03f,  7.f, 0.46f, 600.f, 1300.f, 2500.f, 1.00f, 0.22f,    // Wax Dancer: a hummed bar of a waltz
		410.f, 0.60f, 49.f, 0.60f, 820.f, 1750.f, 2900.f, 0.45f, 0.10f,    // Cling Lamprey: a smack and a hiss
		122.f, 0.44f, 16.f, 0.28f, 450.f, 1000.f, 2200.f, 0.90f, 0.40f,    // Pearl Digger: a man with sand in his throat
		 94.f, 0.04f,  4.f, 0.62f, 270.f,  620.f, 1500.f, 1.70f, 0.55f,    // Dreamcalf: a sigh from a very large pillow
		118.f, 0.30f, 14.f, 0.22f, 420.f,  980.f, 2100.f, 0.80f, 0.45f,    // Hook Man: a docker who has had enough of this crate
		238.f, 0.12f, 10.f, 0.40f, 640.f, 1500.f, 2600.f, 0.45f, 0.70f     // Lamp Thief: a whistle through the teeth, and away
	};

	// One row per person at the Mooring, in the order of EGloamFolk: pitch, roughness, its rate, breath, three resonances,
	// seconds per syllable, how much the pitch moves.
	constexpr int32 FolkWidth = 9;
	const float FolkTable[] =
	{
		206.f, 0.07f,  9.f, 0.22f, 560.f, 1600.f, 2600.f, 0.170f, 0.16f,   // Orla: clear and measured
		103.f, 0.22f, 13.f, 0.20f, 480.f, 1050.f, 2350.f, 0.200f, 0.10f,   // Bram: low, in no hurry
		262.f, 0.04f,  7.f, 0.28f, 620.f, 1800.f, 2800.f, 0.135f, 0.24f,   // Pell: quick and high
		142.f, 0.34f, 17.f, 0.32f, 600.f, 1350.f, 2500.f, 0.155f, 0.28f,   // Marrow: always selling
		 82.f, 0.30f, 10.f, 0.38f, 430.f,  920.f, 2150.f, 0.260f, 0.08f    // Old Tobit: slow, with water in it
	};

	float FolkCell(int32 Who, int32 Column) { return FolkTable[Who * FolkWidth + Column]; }

	// Five open mouths as shares of the first two resonances.
	const float VowelTable[] = { 1.25f, 0.92f, 0.92f, 1.22f, 0.86f, 0.68f, 0.62f, 1.36f, 0.68f, 0.62f };

	float VoiceCell(int32 Who, int32 Column) { return VoiceTable[Who * VoiceWidth + Column]; }

	// What the creature adds to its throat: shell clicks, brass, bubbles, bells.
	void Garnish(FGloamTrack& Track, EGloamFoeKind Who, EGloamVoice What, float Seconds)
	{
		const bool bLoud = What == EGloamVoice::Attack || What == EGloamVoice::Alert;
		const bool bEnd = What == EGloamVoice::Fall;
		switch (Who)
		{
		case EGloamFoeKind::Siltling:
			Track.Grains(0.f, Seconds, bLoud ? 7 : 4, 900.f, 2400.f, 0.10f, 60.f);
			if (bEnd) { Track.Drop(0.10f, 380.f, 0.25f); Track.Drop(0.22f, 300.f, 0.20f); }
			break;
		case EGloamFoeKind::BrassUsher:
			Track.Tone(GloamTones::Brass, 0.02f, Seconds, bEnd ? 168.f : 142.f, bEnd ? 84.f : 150.f, 0.20f, 0.05f, 3.f);
			Track.Band(0.05f, Seconds * 0.7f, 620.f, 880.f, 9.f, 0.16f, 0.10f, 2.f);
			break;
		case EGloamFoeKind::WickAngler:
			Track.Drop(Seconds * 0.25f, 250.f, 0.35f);
			Track.Drop(Seconds * 0.50f, 330.f, 0.30f);
			if (bLoud || bEnd) { Track.Drop(Seconds * 0.70f, 420.f, 0.25f); }
			break;
		case EGloamFoeKind::ChimeTender:
			Track.Tone(GloamTones::Bell, 0.03f, Seconds, 587.f, 585.f, bLoud ? 0.22f : 0.12f, 0.004f, 5.f);
			break;
		case EGloamFoeKind::Swellcap:
			Track.Hiss(0.f, Seconds, 700.f, 1500.f, 200.f, 0.45f, 0.08f, 2.5f);
			break;
		case EGloamFoeKind::GlassHeron:
			Track.Tone(GloamTones::Glass, 0.f, Seconds, 880.f, bEnd ? 520.f : 940.f, 0.16f, 0.01f, 6.f);
			break;
		case EGloamFoeKind::OldMeridian:
			for (int32 Tooth = 0; Tooth < 5; ++Tooth) { Track.Tone(GloamTones::Brass, 0.08f + 0.17f * Tooth, 0.30f, 236.f - 14.f * Tooth, 220.f - 14.f * Tooth, 0.22f, 0.002f, 12.f); }
			Track.Thump(0.f, 46.f, 0.7f, 3.f);
			break;
		case EGloamFoeKind::Underbloom:
			for (int32 Gulp = 0; Gulp < 6; ++Gulp) { Track.Drop(Seconds * (0.1f + 0.14f * Gulp), Track.Random(120.f, 260.f), 0.30f); }
			Track.Hiss(0.f, Seconds, 260.f, 520.f, 60.f, 0.6f, 0.2f, 1.2f);
			break;
		case EGloamFoeKind::KelpHound:
			if (bLoud) { Track.Hiss(0.f, 0.12f, 2200.f, 800.f, 300.f, 0.35f, 0.004f, 18.f); }
			break;
		case EGloamFoeKind::LanternCrab:
			Track.Grains(0.f, Seconds, bLoud ? 12 : 6, 500.f, 1700.f, 0.35f, 70.f);
			break;
		case EGloamFoeKind::GutterEel:
			Track.Hiss(0.f, Seconds, 2600.f, 1500.f, 700.f, 0.22f, 0.01f, 3.f);
			Track.Drop(Seconds * 0.6f, 210.f, 0.25f);
			break;
		case EGloamFoeKind::CinderMoth:
			Track.Grains(0.f, Seconds, 5, 700.f, 1600.f, 0.08f, 50.f);
			break;
		case EGloamFoeKind::GlassUrchin:
			for (int32 Spine = 0; Spine < 4; ++Spine) { Track.Tone(GloamTones::Glass, 0.05f * Spine, 0.35f, 760.f + 130.f * Spine, 750.f + 130.f * Spine, 0.20f, 0.002f, 12.f); }
			break;
		case EGloamFoeKind::DrownedDiver:
			for (int32 Bubble = 0; Bubble < 3; ++Bubble) { Track.Drop(Seconds * (0.35f + 0.2f * Bubble), Track.Random(170.f, 300.f), 0.22f); }
			break;
		case EGloamFoeKind::TideCantor:
			Track.Tone(GloamTones::Hollow, 0.02f, Seconds, 348.f, bEnd ? 260.f : 352.f, 0.16f, 0.12f, 1.5f);
			break;
		case EGloamFoeKind::Lampwright:
			for (int32 Link = 0; Link < 4; ++Link) { Track.Tone(GloamTones::Brass, Seconds * (0.2f + 0.17f * Link), 0.16f, Track.Random(480.f, 760.f), 470.f, 0.10f, 0.001f, 26.f); }
			break;
		case EGloamFoeKind::MotherNacre:
			Track.Tone(GloamTones::Hollow, 0.f, Seconds, 106.f, bEnd ? 62.f : 124.f, 0.45f, 0.30f, 0.8f);
			break;
		case EGloamFoeKind::BellJelly:
			Track.Tone(GloamTones::Bell, 0.f, Seconds, 523.f, bEnd ? 440.f : 520.f, bLoud ? 0.30f : 0.18f, 0.02f, 4.f);
			Track.Drop(Seconds * 0.3f, 300.f, 0.16f);
			break;
		case EGloamFoeKind::RustBoar:
			Track.Grains(0.f, Seconds, bLoud ? 10 : 5, 300.f, 1100.f, 0.28f, 46.f);
			Track.Hiss(0.f, Seconds * 0.6f, 900.f, 420.f, 120.f, 0.6f, 0.03f, 6.f);
			if (bLoud) { Track.Tone(GloamTones::Brass, 0.03f, 0.30f, 188.f, 170.f, 0.20f, 0.004f, 11.f); }
			break;
		case EGloamFoeKind::MirrorEelet:
			Track.Tone(GloamTones::Glass, 0.02f, Seconds, 1180.f, bEnd ? 760.f : 1240.f, 0.14f, 0.004f, 16.f);
			break;
		case EGloamFoeKind::StarOwl:
			Track.Tone(GloamTones::Hollow, 0.f, Seconds * 0.45f, 340.f, 322.f, 0.55f, 0.05f, 4.f);
			Track.Tone(GloamTones::Hollow, Seconds * 0.5f, Seconds * 0.5f, 326.f, bEnd ? 210.f : 300.f, 0.65f, 0.05f, 4.f);
			break;
		case EGloamFoeKind::ShieldBailiff:
			if (bLoud || bEnd) { Track.Tone(GloamTones::Brass, 0.04f, 0.28f, 268.f, 260.f, 0.24f, 0.0012f, 14.f); }
			Track.Band(0.f, Seconds, 380.f, 420.f, 6.f, 0.14f, 0.05f, 3.f);
			break;
		case EGloamFoeKind::WickPriest:
			Track.Tone(GloamTones::Hollow, 0.02f, Seconds, 261.f, bEnd ? 196.f : 261.f, 0.24f, 0.12f, 1.8f);
			Track.Tone(GloamTones::Hollow, 0.06f, Seconds, 174.f, bEnd ? 130.f : 174.f, 0.20f, 0.16f, 1.6f);
			break;
		case EGloamFoeKind::BombRunner:
			Track.Hiss(0.f, Seconds, 3400.f, 2600.f, 1200.f, 0.20f, 0.02f, 1.5f);      // the fuse
			Track.Grains(0.f, Seconds, 6, 1100.f, 2400.f, 0.10f, 60.f);
			break;
		case EGloamFoeKind::ChoirmasterEbb:
			Track.Tone(GloamTones::Hollow, 0.05f, Seconds, 140.f, bEnd ? 93.f : 140.f, 0.34f, 0.25f, 0.9f);
			Track.Tone(GloamTones::Hollow, 0.10f, Seconds, 210.f, bEnd ? 125.f : 210.f, 0.26f, 0.30f, 0.9f);
			Track.Tone(GloamTones::Hollow, 0.16f, Seconds, 280.f, bEnd ? 187.f : 281.f, 0.20f, 0.35f, 1.0f);
			if (bLoud) { Track.Tone(GloamTones::Bell, 0.f, 1.2f, 420.f, 419.f, 0.22f, 0.002f, 3.f); }
			break;
		case EGloamFoeKind::OrphanEngine:
			for (int32 Beat = 0; Beat < 5; ++Beat) { Track.Thump(Seconds * 0.17f * Beat, 54.f, 0.55f, 9.f); }
			Track.Hiss(Seconds * 0.25f, Seconds * 0.7f, 1700.f, 700.f, 260.f, 0.55f, 0.10f, 1.8f);
			Track.Tone(GloamTones::Brass, 0.f, Seconds, 132.f, bEnd ? 58.f : 126.f, 0.20f, 0.05f, 2.f);
			break;
		case EGloamFoeKind::MayorOfTin:
			// A tram bell, struck twice, and the ratchet of a spring behind it.
			Track.Tone(GloamTones::Bell, 0.f, 0.9f, bEnd ? 392.f : 494.f, bEnd ? 300.f : 492.f, 0.26f, 0.002f, 4.f);
			if (!bEnd) { Track.Tone(GloamTones::Bell, 0.22f, 0.9f, 494.f, 492.f, 0.20f, 0.002f, 4.f); }
			Track.Grains(0.05f, Seconds, bEnd ? 22 : 9, 900.f, 1900.f, 0.12f, 70.f);
			break;
		case EGloamFoeKind::TheDream:
			// The same call a little beside itself, as if another room answered.
			Track.Tone(GloamTones::Hollow, 0.f, Seconds, 176.f, bEnd ? 88.f : 170.f, 0.26f, 0.35f, 0.8f);
			Track.Tone(GloamTones::Hollow, 0.18f, Seconds, 179.f, bEnd ? 91.f : 181.f, 0.22f, 0.40f, 0.8f);
			Track.Tone(GloamTones::Glass, Seconds * 0.4f, 1.2f, 706.f, 703.f, 0.10f, 0.05f, 3.f);
			break;
		case EGloamFoeKind::TinWarden:
			// Two notes of a whistle with a pea in it, and the click of the spring.
			if (bLoud) { Track.Tone(GloamTones::Glass, 0.f, 0.35f, 1480.f, 1560.f, 0.14f, 0.01f, 3.f); }
			Track.Grains(0.02f, Seconds, bEnd ? 14 : 5, 1100.f, 2300.f, 0.10f, 70.f);
			Track.Tone(GloamTones::Brass, 0.f, Seconds, 212.f, bEnd ? 96.f : 206.f, 0.16f, 0.03f, 4.f);
			break;
		case EGloamFoeKind::Shutterback:
			// Wood on wood, and the little bell over the door.
			Track.Thump(0.f, 82.f, 0.45f, 11.f);
			if (bLoud) { Track.Thump(0.13f, 96.f, 0.35f, 13.f); }
			Track.Tone(GloamTones::Bell, 0.05f, 0.6f, 988.f, 985.f, 0.10f, 0.002f, 6.f);
			break;
		case EGloamFoeKind::WaxDancer:
			for (int32 Beat = 0; Beat < 3; ++Beat) { Track.Tone(GloamTones::Glass, Seconds * 0.28f * Beat, 0.5f, Beat == 0 ? 523.f : 659.f, Beat == 0 ? 522.f : (bEnd ? 440.f : 658.f), 0.12f, 0.01f, 5.f); }
			break;
		case EGloamFoeKind::ClingLamprey:
			Track.Drop(0.02f, 520.f, 0.30f);
			Track.Hiss(0.05f, Seconds, 2600.f, 1500.f, 500.f, 0.25f, 0.02f, 3.f);
			break;
		case EGloamFoeKind::PearlDigger:
			Track.Grains(0.f, Seconds, bLoud ? 12 : 7, 600.f, 1700.f, 0.12f, 60.f);      // gravel
			if (bEnd) { Track.Tone(GloamTones::Glass, 0.15f, 0.7f, 1175.f, 1170.f, 0.10f, 0.004f, 4.f); }
			break;
		case EGloamFoeKind::Dreamcalf:
			Track.Hiss(0.f, Seconds, 900.f, 420.f, 180.f, 0.35f, 0.30f, 1.4f);
			Track.Tone(GloamTones::Hollow, 0.05f, Seconds, 147.f, bEnd ? 98.f : 139.f, 0.22f, 0.25f, 1.1f);
			break;
		case EGloamFoeKind::HookMan:
			Track.Grains(0.f, Seconds, bEnd ? 16 : 7, 700.f, 1500.f, 0.12f, 60.f);      // chain
			if (bLoud || bEnd) { Track.Tone(GloamTones::Brass, 0.03f, 0.4f, 311.f, 300.f, 0.16f, 0.002f, 9.f); }
			break;
		case EGloamFoeKind::LampThief:
			if (bLoud) { Track.Tone(GloamTones::Glass, 0.f, 0.25f, 1180.f, 1420.f, 0.12f, 0.01f, 4.f); }
			Track.Grains(0.02f, Seconds, bEnd ? 12 : 4, 2100.f, 3600.f, 0.08f, 80.f);   // coins
			break;
		default:
			break;
		}
	}

	// Music: the lowest note of each place and five steps above it, in half tones. The biomes, then the title screen, then
	// the Mooring, which is the only one in a plain major.
	const float RootTable[] = { 55.f, 49.f, 46.25f, 58.27f, 51.91f, 43.65f, 61.74f, 58.27f, 41.20f, 49.f, 38.89f, 55.f, 65.41f };
	const float ScaleTable[] =
	{
		0.f, 3.f, 5.f, 7.f, 10.f,
		0.f, 2.f, 5.f, 7.f, 9.f,
		0.f, 1.f, 5.f, 6.f, 10.f,
		0.f, 4.f, 6.f, 7.f, 11.f,
		0.f, 2.f, 7.f, 9.f, 14.f,
		0.f, 2.f, 3.f, 7.f, 8.f,
		0.f, 2.f, 6.f, 7.f, 11.f,
		0.f, 2.f, 4.f, 8.f, 9.f,
		0.f, 5.f, 6.f, 7.f, 12.f,
		0.f, 2.f, 7.f, 9.f, 12.f,
		0.f, 3.f, 5.f, 8.f, 10.f,
		0.f, 5.f, 7.f, 10.f, 12.f,
		0.f, 2.f, 4.f, 7.f, 9.f
	};
	constexpr int32 TownRow = 7;
	constexpr int32 MawRow = 8;
	constexpr int32 SaltRow = 9;
	constexpr int32 RootRow = 10;
	constexpr int32 TitleRow = 11;
	constexpr int32 HomeRow = 12;

	// Every place keeps the dice it was tuned with, however many regions came in before it: the title screen five, the Ink Archive
	// seven, the Mooring eight. The regions of round four and five take the free numbers.
	int32 SeedRow(int32 Place)
	{
		switch (Place)
		{
		case 5:        return 7;
		case TitleRow: return 5;
		case HomeRow:  return 8;
		case TownRow:  return 9;
		case MawRow:   return 10;
		case SaltRow:  return 11;
		case RootRow:  return 12;
		default:       return Place;
		}
	}

	// Twelve bars of the slow dance at the Mooring: the bass of each bar in half tones, and the third above it.
	const float HomeBass[] = { 0.f, 0.f, 5.f, 0.f, 9.f, 5.f, 2.f, 7.f, 5.f, 0.f, 7.f, 0.f };
	const float HomeThird[] = { 4.f, 4.f, 4.f, 4.f, 3.f, 4.f, 3.f, 4.f, 4.f, 4.f, 4.f, 4.f };

	// Exact fit into the loop, so a held note has no seam.
	float Whole(float Hz, float Seconds) { return FMath::RoundToInt32(Hz * Seconds) / Seconds; }

	float NoteHz(int32 Place, int32 Step)
	{
		const int32 Octave = Step / 5;
		return RootTable[Place] * FMath::Pow(2.f, Octave + ScaleTable[Place * 5 + Step % 5] / 12.f);
	}

	float LayerSeconds(EGloamLayer Layer)
	{
		return Layer == EGloamLayer::Bed ? 40.f : Layer == EGloamLayer::Notes ? 34.f : Layer == EGloamLayer::Pulse ? 24.f : 19.2f;
	}

	// The struck note of each place.
	void Strike(FGloamTrack& Track, int32 Place, float At, float Hz, float Gain)
	{
		switch (Place)
		{
		case 1:  Track.Tone(GloamTones::Hollow, At, 3.2f, Hz, Hz, Gain, 0.05f, 1.5f); break;
		case 2:  Track.Tone(GloamTones::Brass, At, 2.6f, Hz * 0.5f, Hz * 0.5f, Gain * 0.8f, 0.03f, 1.8f); break;
		case 3:  Track.Tone(GloamTones::Glass, At, 3.0f, Hz, Hz, Gain * 0.8f, 0.004f, 1.7f); break;
		case 4:  Track.Pad(At, 5.0f, Hz, Gain * 0.7f, 0.9f, 3.6f, 0.35f, 0.3f); break;
		case 5:
			Track.Tone(GloamTones::Wood, At, 1.4f, Hz, Hz, Gain * 0.7f, 0.004f, 5.f);          // a felt hammer
			Track.Tone(GloamTones::Hollow, At, 2.6f, Hz * 0.5f, Hz * 0.5f, Gain * 0.5f, 0.02f, 2.2f);
			break;
		case 6:
			Track.Tone(GloamTones::Glass, At, 4.0f, Hz * 2.f, Hz * 2.f, Gain * 0.45f, 0.006f, 1.3f);
			Track.Tone(GloamTones::Hollow, At + 0.02f, 3.4f, Hz, Hz, Gain * 0.4f, 0.25f, 1.2f);
			break;
		case TownRow:                            // a carillon somebody never tuned: the second bell is a hair flat
			Track.Tone(GloamTones::Bell, At, 2.8f, Hz * 2.f, Hz * 2.f, Gain * 0.42f, 0.003f, 1.9f);
			Track.Tone(GloamTones::Bell, At + 0.05f, 2.4f, Hz * 1.982f, Hz * 1.982f, Gain * 0.26f, 0.003f, 2.2f);
			break;
		case MawRow:                             // heard through a wall of flesh
			Track.Pad(At, 4.6f, Hz * 0.5f, Gain * 0.6f, 0.7f, 3.4f, 0.4f, 0.2f);
			Track.Tone(GloamTones::Hollow, At, 3.0f, Hz, Hz, Gain * 0.35f, 0.12f, 1.6f);
			break;
		case SaltRow:                            // a stay of a dead ship, plucked by the wind
			Track.Tone(GloamTones::Brass, At, 2.2f, Hz * 2.f, Hz * 1.996f, Gain * 0.34f, 0.003f, 2.6f);
			Track.Pad(At + 0.1f, 4.4f, Hz, Gain * 0.4f, 1.1f, 3.0f, 0.3f, 0.2f);
			break;
		case RootRow:                            // wood that is struck far down
			Track.Tone(GloamTones::Wood, At, 1.8f, Hz * 0.5f, Hz * 0.5f, Gain * 0.7f, 0.006f, 3.4f);
			Track.Tone(GloamTones::Hollow, At + 0.03f, 3.2f, Hz, Hz, Gain * 0.4f, 0.08f, 1.5f);
			break;
		default: Track.Tone(GloamTones::Bell, At, 3.4f, Hz, Hz, Gain * 0.7f, 0.006f, 1.4f); break;
		}
	}

	// The Mooring: a warm floor of held notes, water under planks, ropes and a small fire.
	void PlayHomeBed(FGloamTrack& Track, int32 Side, float Long)
	{
		const float Apart = Side == 0 ? 0.9988f : 1.0012f;
		const float Root = RootTable[HomeRow];
		FGloamTrack Dice;
		Dice.Start(0.01f, 24000, 6101);
		Track.Pad(0.f, Long + 4.f, Whole(Root * 2.f * Apart, Long), 0.17f, 4.f, 4.f, 0.40f, 0.08f);
		Track.Pad(0.f, Long + 4.f, Whole(Root * 3.f, Long), 0.09f, 4.f, 4.f, 0.32f, 0.11f);
		for (int32 Chord = 0; Chord < 5; ++Chord)
		{
			const int32 Low = Chord == 1 ? 14 : Chord == 3 ? 11 : 10;
			for (int32 Voice = 0; Voice < 3; ++Voice)
			{
				const float Lean = Dice.Roll();
				const float Gain = 0.10f * FMath::Sqrt(Side == 0 ? 1.f - 0.7f * Lean : 0.3f + 0.7f * Lean);
				Track.Pad(8.f * Chord + 0.5f * Voice, 12.f, NoteHz(HomeRow, Low + 2 * Voice) * Apart, Gain, 4.5f, 5.5f, 0.30f, 0.12f);
			}
		}
		// Water laps against wood, each ear its own waves.
		for (int32 Wave = 0; Wave < 13; ++Wave)
		{
			const float Now = 3.07f * Wave + Track.Random(0.f, 0.9f);
			Track.Hiss(Now, 2.6f, 380.f, 620.f, 110.f, Track.Random(0.45f, 0.85f), 0.9f, 1.3f);
			Track.Band(Now + 0.7f, 0.5f, 300.f, 420.f, 5.f, 0.30f, 0.12f, 7.f);
			if (Track.Roll() < 0.7f) { Track.Drop(Now + Track.Random(0.6f, 1.8f), Track.Random(210.f, 420.f), 0.10f); }
			if (Track.Roll() < 0.4f) { Track.Drop(Now + Track.Random(0.8f, 2.2f), Track.Random(260.f, 520.f), 0.07f); }
		}
		for (int32 Rope = 0; Rope < 4; ++Rope)
		{
			const float Lean = Dice.Roll();
			const float Now = 9.7f * Rope + 5.f * Dice.Roll();
			Track.Throat(Now, 0.9f, 58.f, 76.f, 62.f, 0.85f, 24.f, 0.35f, 420.f, 960.f, 1700.f, 1.2f, 0.10f * (Side == 0 ? 1.f - 0.7f * Lean : 0.3f + 0.7f * Lean));
		}
		// The fire.
		for (int32 Snap = 0; Snap < 130; ++Snap)
		{
			Track.Tone(GloamTones::Tick, Track.Random(0.f, Long), 0.05f, Track.Random(420.f, 1700.f), 500.f, 0.10f * Track.Roll() * Track.Roll() + 0.01f, 0.0012f, 70.f);
		}
		for (int32 Breath = 0; Breath < 5; ++Breath) { Track.Band(8.f * Breath, 12.f, 150.f, 170.f, 1.5f, 0.16f, 3.f, 0.2f); }
		Track.Space(0.047f, 0.55f, 0.55f, 0.25f);
	}

	// An old record of a slow dance. The notes are thrown here; the first four bars come back as the last four.
	void PlayHomeNotes(FGloamTrack& Track, int32 Side, float Long)
	{
		const float Beat = Long / 36.f;
		const float Root = RootTable[HomeRow] * 2.f;
		for (int32 Bar = 0; Bar < 12; ++Bar)
		{
			const float Now = Beat * 3.f * Bar;
			const float Bass = Root * FMath::Pow(2.f, HomeBass[Bar] / 12.f);
			const float Third = Bass * FMath::Pow(2.f, HomeThird[Bar] / 12.f);
			Track.Tone(GloamTones::Hollow, Now, 1.9f, Bass, Bass, 0.62f, 0.02f, 1.9f);
			for (int32 Off = 1; Off < 3; ++Off)
			{
				Track.Tone(GloamTones::Wood, Now + Beat * Off, 0.75f, Third * 2.f, Third * 2.f, 0.16f, 0.012f, 5.f);
				Track.Tone(GloamTones::Wood, Now + Beat * Off + 0.012f, 0.75f, Bass * 3.f, Bass * 3.f, 0.14f, 0.012f, 5.f);
			}
			FGloamTrack Dice;
			Dice.Start(0.01f, 24000, 7307 + 61 * (Bar % 4) + (Bar / 4 == 1 ? 1009 : 0));
			int32 Step = 13 + static_cast<int32>(Dice.Roll() * 4.f);
			if (Bar == 11) { Step = 15; }
			for (int32 Count = 0; Count < 3; ++Count)
			{
				const float Chance = Dice.Roll();
				const float Turn = Dice.Roll();
				if (Count > 0 && (Chance > (Count == 1 ? 0.55f : 0.70f) || Bar == 11)) { continue; }
				if (Count > 0) { Step = FMath::Clamp(Step + (Turn < 0.45f ? 1 : Turn < 0.85f ? -1 : 2), 11, 18); }
				const float Hz = NoteHz(HomeRow, Step);
				const float Late = 0.03f * Dice.Roll();
				Track.Tone(GloamTones::Hollow, Now + Beat * Count + Late, Bar == 11 ? 2.8f : 1.7f, Hz, Hz, 0.50f, 0.045f, 1.7f);
				Track.Tone(GloamTones::Glass, Now + Beat * Count + Late, 1.2f, Hz, Hz, 0.10f, 0.006f, 4.f);
			}
		}
		Track.Wow(0.0016f, 19);
		Track.Wow(0.0002f, 131);
		// Dust in the groove: the same on both ears, as on a record with one groove.
		FGloamTrack Dust;
		Dust.Start(0.01f, 24000, 8803);
		for (int32 Snap = 0; Snap < 150; ++Snap)
		{
			const float When = Dust.Random(0.f, Long);
			const float Hz = Dust.Random(900.f, 2200.f);
			const float Loud = Dust.Roll();
			Track.Tone(GloamTones::Tick, When, 0.02f, Hz, 900.f, 0.06f * Loud * Loud * Loud + 0.006f, 0.0012f, 160.f);
		}
		Track.Thin(210.f);
		Track.Tame(2500.f);
		Track.Tame(4200.f);
		Track.Space(0.041f, 0.55f, 0.55f, Side == 0 ? 0.34f : 0.38f);
	}

	// One ear of one layer. Both ears throw the same dice for the notes and differ only in where each note sits.
	void PlayLayer(FGloamTrack& Track, int32 Place, EGloamLayer Layer, int32 Side)
	{
		const float Long = LayerSeconds(Layer);
		if (Place == HomeRow && Layer == EGloamLayer::Bed) { PlayHomeBed(Track, Side, Long); return; }
		if (Place == HomeRow && Layer == EGloamLayer::Notes) { PlayHomeNotes(Track, Side, Long); return; }
		FGloamTrack Dice;
		Dice.Start(0.01f, 24000, 4001 + 131 * SeedRow(Place) + 17 * static_cast<int32>(Layer));
		const float Apart = Side == 0 ? 0.9985f : 1.0015f;
		if (Layer == EGloamLayer::Bed)
		{
			const float Root = RootTable[Place];
			Track.Pad(0.f, Long + 4.f, Whole(Root * Apart, Long), 0.42f, 4.f, 4.f, 0.62f, 0.11f);
			Track.Pad(0.f, Long + 4.f, Whole(Root * 2.f * (2.f - Apart), Long), 0.16f, 4.f, 4.f, 0.50f, 0.07f);
			Track.Pad(0.f, Long + 4.f, Whole(Root * 1.5f, Long), 0.13f, 4.f, 4.f, 0.40f, 0.09f);
			for (int32 Chord = 0; Chord < 5; ++Chord)
			{
				const int32 Low = 5 + static_cast<int32>(Dice.Roll() * 5.f);
				for (int32 Voice = 0; Voice < 3; ++Voice)
				{
					const float Lean = Dice.Roll();
					const float Gain = 0.15f * FMath::Sqrt(Side == 0 ? 1.f - 0.8f * Lean : 0.2f + 0.8f * Lean);
					Track.Pad(8.f * Chord + 0.6f * Voice, 12.f, NoteHz(Place, Low + 2 * Voice) * Apart, Gain, 4.5f, 5.5f, 0.42f, 0.13f);
				}
			}
			// The air of the place.
			for (int32 Breath = 0; Breath < 5; ++Breath)
			{
				Track.Hiss(8.f * Breath, 13.f, 210.f, 260.f, 50.f, Place == 1 ? 0.7f : 0.5f, 5.f, 0.22f);
				if (Place == 2) { Track.Band(8.f * Breath + 2.f, 9.f, 95.f, 78.f, 5.f, 0.35f, 3.f, 0.3f); }
				if (Place == 3) { Track.Band(8.f * Breath + 1.f, 10.f, 1900.f, 2300.f, 12.f, 0.05f, 4.f, 0.3f); }
				if (Place == 4) { Track.Band(8.f * Breath + 3.f, 10.f, 520.f, 760.f, 8.f, 0.08f, 5.f, 0.3f); }
				if (Place == 5)
				{
					// A page turns somewhere, and ink drips off a shelf.
					Track.Hiss(8.f * Breath + 2.6f + Track.Roll(), 0.34f, 1500.f, 800.f, 380.f, 0.16f, 0.12f, 6.f);
					Track.Drop(8.f * Breath + 4.f + 2.f * Track.Roll(), Track.Random(150.f, 260.f), 0.14f);
				}
				if (Place == 6)
				{
					Track.Band(8.f * Breath + 1.f, 11.f, 430.f, 610.f, 7.f, 0.20f, 4.5f, 0.25f);         // wind over the crack in the roof
					Track.Band(8.f * Breath + 3.f, 9.f, 1750.f, 2050.f, 14.f, 0.05f, 4.f, 0.3f);
				}
				if (Place == TownRow) { Track.Band(8.f * Breath + 2.f, 9.f, 760.f, 980.f, 6.f, 0.06f, 4.f, 0.3f); }          // a warm draught in the lanes
				if (Place == MawRow) { Track.Hiss(8.f * Breath, 7.4f, 420.f, 150.f, 60.f, 0.42f, 3.4f, 0.5f); }              // in, and out
				if (Place == SaltRow)
				{
					// Open air: one long wind that never quite stops, and a thin one in the rigging.
					Track.Band(8.f * Breath + 0.5f, 12.f, 300.f, 520.f, 4.f, 0.26f, 4.5f, 0.25f);
					Track.Band(8.f * Breath + 3.f, 8.f, 1250.f, 1700.f, 12.f, 0.05f, 3.5f, 0.3f);
				}
				if (Place == RootRow)
				{
					// Something grows, and drops fall a long way.
					Track.Hiss(8.f * Breath + 1.f + Track.Roll(), 2.6f, 260.f, 190.f, 70.f, 0.20f, 0.9f, 1.2f);
					Track.Drop(8.f * Breath + 4.f + 3.f * Track.Roll(), Track.Random(260.f, 520.f), 0.16f);
				}
			}
			if (Place == TownRow)
			{
				// Every clock of the town ticks, none of them together.
				for (int32 Tick = 0; Tick < 40; ++Tick)
				{
					Track.Tone(GloamTones::Wood, 1.f * Tick, 0.06f, 1450.f, 1300.f, Tick % 2 == 0 ? 0.050f : 0.034f, 0.001f, 60.f);
					if (Side == 0) { Track.Tone(GloamTones::Brass, 1.f * Tick + 0.37f, 0.05f, 620.f, 600.f, 0.022f, 0.001f, 60.f); }
				}
			}
			if (Place == MawRow)
			{
				// One great heart, every four seconds.
				for (int32 Beat = 0; Beat < 10; ++Beat) { Track.Thump(4.f * Beat, 36.f, 0.60f, 3.2f); Track.Thump(4.f * Beat + 0.42f, 31.f, 0.34f, 3.6f); }
			}
			if (Place == 0 || Place == TitleRow)
			{
				for (int32 Tick = 0; Tick < 20; ++Tick) { Track.Tone(GloamTones::Brass, 2.f * Tick, 0.10f, 310.f, 300.f, Tick % 2 == 0 ? 0.045f : 0.030f, 0.001f, 40.f); }
			}
			Track.Space(0.083f, 0.74f, 0.45f, 0.45f);
		}
		else if (Layer == EGloamLayer::Notes)
		{
			const float Grid = Long / 32.f;
			int32 Step = 11;
			for (int32 Slot = 0; Slot < 32; ++Slot)
			{
				const float Chance = Dice.Roll();
				const int32 Move = static_cast<int32>(Dice.Roll() * 7.f) - 3;
				const float Lean = Dice.Roll();
				const float Gain = Dice.Random(0.30f, 0.75f);
				if (Chance > (Slot % 4 == 0 ? 0.62f : 0.22f)) { continue; }
				Step = FMath::Clamp(Step + Move, 9, 18);
				const float Seat = FMath::Sqrt(Side == 0 ? 1.f - 0.75f * Lean : 0.25f + 0.75f * Lean);
				Strike(Track, Place, Grid * Slot, NoteHz(Place, Step), Gain * Seat);
			}
			Track.Tame(3800.f);
			Track.Space(0.097f, 0.80f, 0.40f, 1.1f);
		}
		else if (Layer == EGloamLayer::Pulse)
		{
			const float Beat = Long / 32.f;
			for (int32 Count = 0; Count < 32; ++Count)
			{
				const float Now = Beat * Count;
				const float Lucky = Dice.Roll();
				if (Count % 4 == 0) { Track.Thump(Now, 47.f, 0.85f, 5.f); Track.Thump(Now + Beat * 0.36f, 43.f, 0.45f, 6.f); }
				if (Count % 8 == 6) { Track.Thump(Now, 62.f, 0.35f, 7.f); }
				if (Count % 2 == 1) { Track.Band(Now, 0.09f, 1700.f, 1200.f, 2.f, (Side == 0) == (Count % 4 == 1) ? 0.20f : 0.09f, 0.002f, 38.f); }
				if (Lucky < 0.55f)
				{
					const float Hz = NoteHz(Place, 5 + (Lucky < 0.12f ? 3 : Lucky < 0.22f ? 1 : 0));
					Track.Tone(GloamTones::Hollow, Now, 0.65f, Hz * Apart, Hz * Apart, 0.30f, 0.012f, 5.f);
				}
			}
			Track.Space(0.061f, 0.62f, 0.5f, 0.35f);
		}
		else
		{
			const float Beat = Long / 48.f;
			for (int32 Count = 0; Count < 48; ++Count)
			{
				const float Now = Beat * Count;
				const int32 Spot = Count % 12;
				const float Lucky = Dice.Roll();
				if (Spot == 0 || Spot == 5 || Spot == 8) { Track.Thump(Now, 41.f, 1.0f, 4.5f); Track.Hiss(Now, 0.12f, 900.f, 250.f, 60.f, 0.35f, 0.001f, 26.f); }
				if (Spot == 3 || Spot == 10) { Track.Thump(Now, 74.f, 0.50f, 8.f); }
				if (Spot == 6) { Track.Tone(GloamTones::Brass, Now, 0.9f, 196.f, 193.f, Side == 0 ? 0.20f : 0.12f, 0.001f, 6.f); }
				if (Lucky < 0.35f) { Track.Band(Now, 0.07f, 2100.f, 1500.f, 2.f, 0.16f, 0.002f, 42.f); }
			}
			for (int32 Swell = 0; Swell < 4; ++Swell)
			{
				const int32 Step = Swell == 2 ? 6 : Swell == 3 ? 7 : 5;
				const float Hz = NoteHz(Place, Step) * Apart;
				Track.Throat(4.8f * Swell, 4.9f, Hz, Hz, Hz * 0.97f, 0.12f, 5.f, 0.06f, 320.f, 760.f, 1500.f, 1.7f, 0.42f);
				Track.Pad(4.8f * Swell, 6.0f, Hz * 0.5f, 0.30f, 1.0f, 3.f, 0.75f, 0.4f);
			}
			Track.Space(0.071f, 0.66f, 0.5f, 0.35f);
		}
	}
}

TArray<int16> GloamSynth::BakeVoice(EGloamFoeKind Who, EGloamVoice What, int32 Variant)
{
	using namespace GloamVoicesLocal;

	const int32 Row = static_cast<int32>(Who);
	const float Hz = VoiceCell(Row, 0);
	const float Rough = VoiceCell(Row, 1);
	const float RoughHz = VoiceCell(Row, 2);
	const float Breath = VoiceCell(Row, 3);
	const float Form1 = VoiceCell(Row, 4);
	const float Form2 = VoiceCell(Row, 5);
	const float Form3 = VoiceCell(Row, 6);
	const float Big = VoiceCell(Row, 8);

	float Seconds = 0.55f;
	float RiseBy = 0.95f;
	float TopBy = 1.06f;
	float EndBy = 0.84f;
	float Open = 1.15f;
	float Harsh = 0.8f;
	switch (What)
	{
	case EGloamVoice::Alert:  Seconds = 0.55f; RiseBy = 0.80f; TopBy = 1.36f; EndBy = 1.20f; Open = 1.55f; Harsh = 1.0f; break;
	case EGloamVoice::Attack: Seconds = 0.44f; RiseBy = 1.00f; TopBy = 1.45f; EndBy = 0.78f; Open = 1.80f; Harsh = 1.25f; break;
	case EGloamVoice::Hurt:   Seconds = 0.30f; RiseBy = 1.45f; TopBy = 1.62f; EndBy = 1.02f; Open = 1.35f; Harsh = 1.1f; break;
	case EGloamVoice::Fall:   Seconds = 0.95f; RiseBy = 1.22f; TopBy = 1.05f; EndBy = 0.46f; Open = 0.72f; Harsh = 1.1f; break;
	default: break;
	}
	Seconds *= VoiceCell(Row, 7) * (1.f + 0.10f * (Variant - 1));

	FGloamTrack Track;
	const float Tail = 0.10f + 0.45f * Big;
	Track.Start(Seconds + Tail, VoiceRate, 60013 + 1009 * Row + 101 * static_cast<int32>(What) + 13 * Variant);
	Track.Loose = 0.7f;
	Track.Tune = 1.f + 0.06f * (Variant % 2 == 0 ? Variant : -Variant) / 2.f;
	const float Gravel = FMath::Min(Rough * Harsh, 0.95f);

	const bool bTwice = Variant % 2 == 1 && (What == EGloamVoice::Idle || What == EGloamVoice::Alert || What == EGloamVoice::Attack) && Big < 0.9f;
	if (bTwice)
	{
		// Two syllables.
		Track.Throat(0.f, Seconds * 0.42f, Hz * RiseBy, Hz * TopBy, Hz * EndBy, Gravel, RoughHz, Breath, Form1, Form2, Form3, Open, 0.8f);
		Track.Throat(Seconds * 0.46f, Seconds * 0.54f, Hz * RiseBy * 1.08f, Hz * TopBy * 1.05f, Hz * EndBy, Gravel, RoughHz, Breath, Form1, Form2, Form3, Open, 1.f);
	}
	else
	{
		Track.Throat(0.f, Seconds, Hz * RiseBy, Hz * TopBy, Hz * EndBy, Gravel, RoughHz, Breath, Form1, Form2, Form3, Open, 1.f);
	}
	if (Big > 0.9f)
	{
		// A second, lower throat behind the first.
		Track.Throat(0.03f, Seconds * 0.96f, Hz * RiseBy * 0.502f, Hz * TopBy * 0.5f, Hz * EndBy * 0.5f, Gravel * 0.7f, RoughHz * 0.6f, Breath, Form1 * 0.6f, Form2 * 0.7f, Form3 * 0.7f, Open, 0.9f);
	}
	Garnish(Track, Who, What, Seconds);
	if (Big > 0.2f) { Track.Drive(0.8f + Big); }
	Track.Tame(Big > 0.9f ? 3600.f : 6500.f);
	if (Big > 0.4f) { Track.Space(0.05f + 0.03f * Big, 0.60f, 0.5f, 0.35f * Big); }
	return Track.Finish(0.85f, 0.24f);
}

TArray<int16> GloamSynth::BakeMurmur(EGloamFolk Who, int32 Variant)
{
	using namespace GloamVoicesLocal;

	const int32 Row = static_cast<int32>(Who);
	const float Hz = FolkCell(Row, 0);
	const float Rough = FolkCell(Row, 1);
	const float RoughHz = FolkCell(Row, 2);
	const float Breath = FolkCell(Row, 3);
	const float Beat = FolkCell(Row, 7);
	const float Lilt = FolkCell(Row, 8);
	const int32 Count = 4 + (Variant * 2) % 5;
	const bool bAsks = Variant % 3 == 2;

	FGloamTrack Track;
	Track.Start(Beat * (Count + 3) * 1.25f + 0.25f, VoiceRate, 50021 + 1013 * Row + 37 * Variant);
	Track.Loose = 0.35f;
	float Now = 0.01f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Part = static_cast<float>(Index) / FMath::Max(Count - 1, 1);
		// A statement sinks to its end; a question lifts the last syllable.
		const float Line = 1.f + Lilt * (0.8f - 1.5f * Part) + (bAsks && Index == Count - 1 ? 2.6f * Lilt : 0.f);
		const float High = Hz * Line * (1.f + Lilt * 0.5f * (Track.Roll() * 2.f - 1.f));
		const int32 Vowel = FMath::Min(static_cast<int32>(Track.Roll() * 5.f), 4);
		const bool bLast = Index == Count - 1;
		const float Long = Beat * Track.Random(0.85f, 1.25f) * (bLast ? 1.7f : 1.f);
		const float Loud = (Index % 3 == 0 ? 1.f : 0.72f) * (bLast ? 0.8f : 1.f);
		const float Start = Track.Roll();
		if (Start < 0.30f) { Track.Hiss(Now, 0.05f, 3000.f, 2000.f, 900.f, 0.22f, 0.012f, 22.f); Now += 0.030f; }
		else if (Start < 0.55f) { Track.Thump(Now, 150.f, 0.16f, 34.f); Now += 0.012f; }
		Track.Throat(Now, Long, High * 0.96f, High * (1.f + 0.4f * Lilt), High * (bAsks && bLast ? 1.16f : 0.90f), Rough, RoughHz, Breath,
			FolkCell(Row, 4) * VowelTable[Vowel * 2], FolkCell(Row, 5) * VowelTable[Vowel * 2 + 1], FolkCell(Row, 6), 1.22f, Loud);
		Now += Long * 0.80f + (Track.Roll() < 0.18f ? Beat * 0.7f : 0.f);
	}
	if (Who == EGloamFolk::Tobit) { Track.Drop(Now * 0.55f, 210.f, 0.10f); }
	Track.Tame(4200.f);
	Track.Space(0.023f, 0.42f, 0.5f, 0.16f);
	Track.Trim();
	return Track.Finish(0.80f, 0.20f);
}

TArray<int16> GloamSynth::BakeStep(EGloamSurface Surface, bool bHeavy, int32 Variant)
{
	FGloamTrack Track;
	Track.Start(bHeavy ? 0.42f : 0.24f, VoiceRate, 90001 + 211 * static_cast<int32>(Surface) + 17 * Variant + (bHeavy ? 5003 : 0));
	Track.Loose = 1.f;
	Track.Tune = (bHeavy ? 0.74f : 1.f) * Track.Random(0.93f, 1.07f);
	const float Body = bHeavy ? 1.f : 0.45f;
	const float Long = bHeavy ? 1.5f : 1.f;
	switch (Surface)
	{
	case EGloamSurface::Silt:
		Track.Hiss(0.f, 0.13f * Long, 1300.f, 420.f, 110.f, 0.9f, 0.012f, 20.f);
		Track.Band(0.02f, 0.10f * Long, 340.f, 520.f, 3.f, 0.35f, 0.02f, 18.f);
		Track.Thump(0.f, 82.f, 0.6f * Body, 26.f);
		break;
	case EGloamSurface::Metal:
		Track.Tone(GloamTones::Brass, 0.f, 0.22f * Long, 268.f, 262.f, 0.30f, 0.0012f, 20.f);
		Track.Hiss(0.f, 0.03f, 3600.f, 1500.f, 500.f, 0.5f, 0.0012f, 60.f);
		Track.Thump(0.f, 104.f, 0.8f * Body, 22.f);
		Track.Grains(0.02f, 0.10f, 3, 900.f, 2100.f, 0.08f, 60.f);
		break;
	case EGloamSurface::Kelp:
		Track.Band(0.f, 0.14f * Long, 420.f, 1150.f, 3.5f, 0.9f, 0.015f, 14.f);
		Track.Drop(0.03f, Track.Random(260.f, 420.f), 0.20f);
		Track.Thump(0.f, 76.f, 0.6f * Body, 24.f);
		break;
	case EGloamSurface::Glass:
		Track.Grains(0.f, 0.12f * Long, bHeavy ? 12 : 8, 1300.f, 3600.f, 0.22f, 60.f);
		Track.Hiss(0.f, 0.05f, 4200.f, 1800.f, 700.f, 0.35f, 0.0012f, 40.f);
		Track.Thump(0.f, 98.f, 0.8f * Body, 26.f);
		break;
	case EGloamSurface::Water:
		Track.Hiss(0.f, 0.20f * Long, 2700.f, 620.f, 220.f, 0.9f, 0.012f, 12.f);
		Track.Drop(0.05f, Track.Random(380.f, 640.f), 0.22f);
		Track.Drop(0.11f, Track.Random(480.f, 760.f), 0.14f);
		Track.Thump(0.f, 70.f, 0.5f * Body, 20.f);
		break;
	case EGloamSurface::Wood:
		Track.Tone(GloamTones::Wood, 0.f, 0.18f * Long, 172.f, 158.f, 0.65f, 0.0015f, 20.f);
		Track.Band(0.f, 0.05f, 1150.f, 700.f, 1.8f, 0.55f, 0.0012f, 40.f);
		Track.Thump(0.f, 94.f, 1.0f * Body, 22.f);
		if (Variant % 3 == 1) { Track.Throat(0.05f, 0.14f * Long, 88.f, 112.f, 92.f, 0.85f, 34.f, 0.3f, 480.f, 1050.f, 1800.f, 1.2f, 0.16f); }     // this plank complains
		break;
	case EGloamSurface::Ice:
		Track.Hiss(0.f, 0.05f, 3600.f, 1700.f, 700.f, 0.55f, 0.0015f, 34.f);
		Track.Grains(0.005f, 0.12f * Long, bHeavy ? 11 : 7, 1000.f, 2900.f, 0.17f, 52.f);
		Track.Band(0.01f, 0.09f * Long, 1500.f, 850.f, 4.f, 0.30f, 0.004f, 26.f);
		Track.Thump(0.f, 100.f, 0.8f * Body, 26.f);
		break;
	case EGloamSurface::Paper:
		Track.Hiss(0.f, 0.06f, 2900.f, 1500.f, 500.f, 0.55f, 0.006f, 26.f);
		Track.Hiss(0.055f, 0.09f * Long, 2300.f, 1100.f, 420.f, 0.50f, 0.012f, 22.f);
		Track.Thump(0.f, 84.f, 0.75f * Body, 26.f);
		break;
	case EGloamSurface::Salt:                    // a dry crust that gives a little
		Track.Grains(0.f, 0.15f * Long, bHeavy ? 16 : 10, 1400.f, 3400.f, 0.20f, 64.f);
		Track.Hiss(0.f, 0.11f * Long, 3600.f, 1300.f, 600.f, 0.60f, 0.004f, 22.f);
		Track.Thump(0.f, 88.f, 0.75f * Body, 28.f);
		break;
	case EGloamSurface::Flesh:                   // soft, wet, and it gives the foot back
		Track.Throat(0.f, 0.15f * Long, 96.f, 74.f, 62.f, 0.30f, 20.f, 0.70f, 260.f, 640.f, 1300.f, 1.5f, 0.55f);
		Track.Band(0.05f, 0.11f * Long, 300.f, 760.f, 4.f, 0.70f, 0.03f, 18.f);
		Track.Drop(0.10f, Track.Random(170.f, 260.f), 0.22f);
		Track.Thump(0.f, 64.f, 0.8f * Body, 20.f);
		break;
	case EGloamSurface::Snow:                    // it creaks when it is pressed together
		Track.Band(0.f, 0.15f * Long, 1500.f, 820.f, 5.f, 0.85f, 0.03f, 13.f);
		Track.Hiss(0.f, 0.14f * Long, 2400.f, 900.f, 450.f, 0.55f, 0.03f, 16.f);
		Track.Thump(0.02f, 78.f, 0.45f * Body, 26.f);
		break;
	default:
		Track.Band(0.f, 0.05f, 1700.f, 1000.f, 1.6f, 0.9f, 0.0012f, 46.f);
		Track.Hiss(0.03f, 0.10f * Long, 1500.f, 700.f, 300.f, 0.22f, 0.02f, 18.f);
		Track.Thump(0.f, 92.f, 0.9f * Body, 28.f);
		break;
	}
	Track.Tame(5200.f);
	return Track.Finish(0.80f, bHeavy ? 0.24f : 0.17f);
}

TArray<int16> GloamSynth::BakeFar(EGloamFar Which, int32 Variant)
{
	FGloamTrack Track;
	Track.Start(5.f, FarRate, 70001 + 307 * static_cast<int32>(Which) + 29 * Variant);
	Track.Loose = 1.f;
	Track.Tune = Track.Random(0.86f, 1.14f);
	switch (Which)
	{
	case EGloamFar::MetalGroan:
		Track.Throat(0.1f, 2.4f, 62.f, 88.f, 48.f, 0.4f, 8.f, 0.1f, 210.f, 520.f, 1150.f, 1.5f, 1.f);
		Track.Tone(GloamTones::Brass, 0.3f, 2.2f, 118.f, 96.f, 0.35f, 0.5f, 1.2f);
		Track.Band(0.4f, 1.6f, 420.f, 640.f, 14.f, 0.35f, 0.5f, 1.2f);
		break;
	case EGloamFar::WhaleCall:
		Track.Throat(0.f, 2.6f, 118.f, 236.f, 150.f, 0.04f, 5.f, 0.12f, 280.f, 620.f, 1300.f, 1.6f, 1.f);
		Track.Tone(GloamTones::Hollow, 0.05f, 2.5f, 120.f, 214.f, 0.45f, 0.6f, 0.4f);
		break;
	case EGloamFar::CaveDrips:
		for (int32 Index = 0; Index < 7; ++Index) { Track.Drop(0.32f * Index + Track.Random(0.f, 0.25f), Track.Random(420.f, 980.f), Track.Random(0.3f, 1.f)); }
		break;
	case EGloamFar::StoneFall:
		for (int32 Index = 0; Index < 9; ++Index)
		{
			const float At = 0.13f * Index + Track.Random(0.f, 0.10f);
			Track.Thump(At, Track.Random(70.f, 150.f), Track.Random(0.3f, 1.f), 17.f);
			Track.Hiss(At, 0.10f, 1800.f, 500.f, 160.f, 0.5f, 0.002f, 28.f);
		}
		Track.Grains(0.2f, 1.6f, 22, 500.f, 1700.f, 0.18f, 50.f);
		break;
	case EGloamFar::FarBell:
		Track.Tone(GloamTones::Bell, 0.f, 4.f, 174.6f, 174.2f, 1.f, 0.01f, 0.9f);
		if (Variant % 2 == 1) { Track.Tone(GloamTones::Bell, 1.6f, 3.f, 174.6f, 174.2f, 0.6f, 0.01f, 1.1f); }
		break;
	case EGloamFar::BubbleRun:
		for (int32 Index = 0; Index < 16; ++Index) { Track.Drop(0.09f * Index + Track.Random(0.f, 0.06f), Track.Random(160.f, 420.f) * (1.f + 0.04f * Index), Track.Random(0.3f, 0.9f)); }
		break;
	case EGloamFar::WoodCreak:
		Track.Throat(0.f, 1.3f, 52.f, 71.f, 60.f, 0.85f, 22.f, 0.3f, 420.f, 980.f, 1800.f, 1.3f, 1.f);
		Track.Grains(0.1f, 1.2f, 14, 380.f, 1100.f, 0.35f, 46.f);
		break;
	case EGloamFar::SteamSigh:
		Track.Hiss(0.f, 2.4f, 1500.f, 700.f, 260.f, 1.f, 0.25f, 1.4f);
		Track.Band(0.f, 2.0f, 900.f, 640.f, 8.f, 0.3f, 0.2f, 1.6f);
		Track.Thump(0.f, 64.f, 0.6f, 9.f);
		break;
	case EGloamFar::GlassChime:
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const float Hz = 440.f * FMath::Pow(2.f, FMath::RoundToInt32(Track.Random(0.f, 8.f)) * 2.f / 12.f);
			Track.Tone(GloamTones::Glass, 0.24f * Index, 1.8f, Hz, Hz, Track.Random(0.3f, 0.8f), 0.004f, 2.6f);
		}
		break;
	case EGloamFar::ChainRattle:
		for (int32 Index = 0; Index < 16; ++Index) { Track.Tone(GloamTones::Brass, 0.07f * Index + Track.Random(0.f, 0.05f), 0.20f, Track.Random(380.f, 900.f), 400.f, Track.Random(0.2f, 0.7f), 0.0012f, 22.f); }
		break;
	case EGloamFar::DeepBoom:
		Track.Thump(0.f, 38.f, 1.f, 2.6f);
		Track.Thump(0.f, 96.f, 0.55f, 4.f);              // small speakers play nothing below this
		Track.Hiss(0.f, 1.6f, 520.f, 140.f, 60.f, 1.8f, 0.02f, 2.6f);
		break;
	case EGloamFar::StarHum:
		Track.Pad(0.f, 4.2f, 207.6f * Track.Tune, 0.8f, 1.6f, 2.2f, 0.4f, 0.8f);
		Track.Pad(0.3f, 3.8f, 311.4f * Track.Tune, 0.5f, 1.6f, 2.0f, 0.3f, 0.6f);
		break;
	case EGloamFar::WaterLap:
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Track.Hiss(0.75f * Index, 1.3f, 520.f, 900.f, 160.f, Track.Random(0.5f, 1.f), 0.35f, 3.f);
			Track.Drop(0.75f * Index + Track.Random(0.3f, 0.7f), Track.Random(260.f, 520.f), Track.Random(0.2f, 0.5f));
		}
		break;
	case EGloamFar::RopeCreak:
		Track.Throat(0.f, 0.8f, 92.f, 126.f, 98.f, 0.85f, 30.f, 0.3f, 480.f, 1100.f, 1900.f, 1.2f, 1.f);
		Track.Throat(1.2f, 0.6f, 118.f, 96.f, 88.f, 0.85f, 26.f, 0.3f, 460.f, 1050.f, 1900.f, 1.2f, 0.7f);
		Track.Thump(1.9f, 92.f, 0.4f, 14.f);
		break;
	case EGloamFar::GullFar:
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Track.Throat(0.32f * Index + Track.Random(0.f, 0.08f), 0.24f, 560.f, 780.f - 40.f * Index, 500.f, 0.25f, 44.f, 0.2f, 950.f, 1800.f, 2800.f, 1.3f, 1.f - 0.2f * Index);
		}
		break;
	case EGloamFar::PageFall:
		for (int32 Index = 0; Index < 7; ++Index)
		{
			Track.Hiss(0.16f * Index + Track.Random(0.f, 0.08f), 0.20f, 2100.f, 1000.f, 350.f, Track.Random(0.4f, 1.f), 0.06f, 9.f);
		}
		Track.Band(1.2f, 0.25f, 900.f, 500.f, 2.f, 0.5f, 0.02f, 14.f);
		break;
	case EGloamFar::InkGurgle:
		for (int32 Index = 0; Index < 7; ++Index) { Track.Drop(0.24f * Index + Track.Random(0.f, 0.14f), Track.Random(90.f, 190.f), Track.Random(0.5f, 1.f)); }
		Track.Throat(0.2f, 1.7f, 58.f, 74.f, 50.f, 0.6f, 9.f, 0.4f, 240.f, 520.f, 1100.f, 1.4f, 0.5f);
		break;
	case EGloamFar::IceGroan:
		Track.Band(0.f, 0.7f, 1300.f, 260.f, 12.f, 0.8f, 0.004f, 5.f);
		Track.Band(0.35f, 1.1f, 900.f, 190.f, 12.f, 0.7f, 0.004f, 3.5f);
		Track.Throat(0.2f, 2.0f, 70.f, 52.f, 43.f, 0.5f, 7.f, 0.2f, 260.f, 620.f, 1300.f, 1.3f, 0.7f);
		Track.Thump(0.f, 74.f, 0.7f, 7.f);
		break;
	case EGloamFar::WindHowl:
		Track.Band(0.f, 2.6f, 340.f, 620.f, 9.f, 1.f, 1.0f, 0.6f);
		Track.Band(1.4f, 2.6f, 560.f, 300.f, 9.f, 0.9f, 0.9f, 0.6f);
		Track.Hiss(0.f, 3.8f, 500.f, 700.f, 180.f, 0.5f, 1.2f, 0.5f);
		break;
	case EGloamFar::PumpThud:
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Track.Thump(0.8f * Index, 66.f, 1.f - 0.1f * Index, 8.f);
			Track.Hiss(0.8f * Index + 0.18f, 0.42f, 900.f, 420.f, 150.f, 0.5f, 0.06f, 7.f);
			Track.Tone(GloamTones::Brass, 0.8f * Index + 0.02f, 0.3f, 182.f, 176.f, 0.22f, 0.002f, 12.f);
		}
		break;

	// ---- Round five
	case EGloamFar::Thunder:
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const float At = 0.1f + 0.45f * Index + Track.Random(0.f, 0.15f);
			Track.Hiss(At, 1.3f, 420.f, 120.f, 45.f, Track.Random(0.8f, 1.8f) * (1.f - 0.11f * Index), 0.15f, 2.6f);
			Track.Thump(At, Track.Random(48.f, 100.f), Track.Random(0.2f, 0.6f), 4.f);
		}
		break;
	case EGloamFar::NightCall:                   // two low notes and a third that is not always there
		Track.Tone(GloamTones::Hollow, 0.f, 0.55f, 293.f, 286.f, 0.8f, 0.07f, 3.f);
		Track.Tone(GloamTones::Hollow, 0.72f, 0.9f, 262.f, 246.f, 1.f, 0.07f, 2.4f);
		if (Variant % 2 == 0) { Track.Tone(GloamTones::Hollow, 2.0f, 0.8f, 293.f, 220.f, 0.6f, 0.07f, 3.f); }
		break;
	case EGloamFar::GrainRun:                    // a slope of salt that slides
		Track.Hiss(0.f, 3.2f, 1100.f, 1900.f, 420.f, 0.8f, 0.9f, 0.9f);
		Track.Grains(0.3f, 2.6f, 46, 900.f, 2400.f, 0.20f, 60.f);
		break;
	case EGloamFar::RootGroan:
		Track.Throat(0.f, 1.9f, 36.f, 54.f, 41.f, 0.88f, 13.f, 0.25f, 320.f, 820.f, 1500.f, 1.4f, 1.f);
		Track.Throat(1.7f, 1.3f, 47.f, 69.f, 50.f, 0.88f, 19.f, 0.25f, 360.f, 900.f, 1600.f, 1.3f, 0.7f);
		Track.Thump(3.0f, 58.f, 0.5f, 7.f);
		break;
	case EGloamFar::TramBell:                    // a tram that has not run for a hundred years
		for (int32 Index = 0; Index < 3; ++Index) { Track.Tone(GloamTones::Bell, 0.26f * Index, 1.6f, 523.f, 522.f, 0.7f - 0.15f * Index, 0.003f, 3.4f); }
		Track.Band(0.8f, 2.6f, 520.f, 400.f, 10.f, 0.4f, 0.8f, 0.7f);
		break;
	case EGloamFar::HullKnock:                   // two hulls that touch in the swell
		Track.Thump(0.f, 62.f, 1.f, 6.f);
		Track.Tone(GloamTones::Wood, 0.f, 0.9f, 112.f, 106.f, 0.7f, 0.002f, 6.f);
		Track.Throat(0.5f, 1.2f, 62.f, 88.f, 66.f, 0.8f, 21.f, 0.3f, 380.f, 900.f, 1700.f, 1.3f, 0.6f);
		Track.Thump(1.9f, 70.f, 0.6f, 7.f);
		break;
	case EGloamFar::SlowBreath:
		Track.Hiss(0.f, 2.0f, 260.f, 520.f, 60.f, 1.0f, 0.9f, 0.6f);
		Track.Hiss(2.1f, 2.6f, 520.f, 180.f, 50.f, 1.5f, 0.3f, 1.2f);
		Track.Throat(2.1f, 2.2f, 41.f, 50.f, 36.f, 0.3f, 6.f, 0.6f, 180.f, 440.f, 980.f, 1.5f, 0.6f);
		break;
	default:
		Track.Throat(0.f, 1.1f, 210.f, 330.f, 190.f, 0.25f, 24.f, 0.3f, 560.f, 1150.f, 2300.f, 1.6f, 1.f);
		if (Variant % 2 == 0) { Track.Throat(1.3f, 0.8f, 230.f, 300.f, 170.f, 0.25f, 24.f, 0.3f, 560.f, 1150.f, 2300.f, 1.5f, 0.6f); }
		break;
	}
	// Distance: dull and full of echo.
	Track.Tame(1500.f);
	Track.Space(0.113f, 0.78f, 0.45f, 1.3f);
	Track.Trim();
	return Track.Finish(0.70f, 0.16f);
}

TArray<int16> GloamSynth::BakeMusic(int32 Place, EGloamLayer Layer)
{
	using namespace GloamVoicesLocal;

	const int32 Row = FMath::Clamp(Place, 0, HomeRow);
	TArray<int16> Left;
	TArray<int16> Right;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FGloamTrack Track;
		Track.Start(LayerSeconds(Layer), MusicRate, 31013 + 977 * SeedRow(Row) + 53 * static_cast<int32>(Layer) + 7 * Side);
		Track.bWrap = true;
		PlayLayer(Track, Row, Layer, Side);
		const float Level = Layer == EGloamLayer::Bed ? 0.13f : Layer == EGloamLayer::Notes ? 0.12f : 0.18f;
		if (Side == 0) { Left = Track.Finish(0.70f, Level); }
		else { Right = Track.Finish(0.70f, Level); }
	}
	TArray<int16> Both;
	Both.SetNumZeroed(Left.Num() * 2);
	for (int32 Index = 0; Index < Left.Num(); ++Index)
	{
		Both[Index * 2] = Left[Index];
		Both[Index * 2 + 1] = Right[Index];
	}
	return Both;
}

// The tune of a floor in one of its five shapes, on the instrument of the place and in its scale.
TArray<int16> GloamSynth::BakePhrase(int32 Place, EGloamPhrase Which, int32 Seed)
{
	using namespace GloamVoicesLocal;

	const int32 Row = FMath::Clamp(Place, 0, HomeRow);
	const GloamHums::FTune Tune = GloamHums::TuneOf(Seed);
	FGloamTrack Track;
	Track.Start(PhraseSeconds, MusicRate, 43117 + 977 * SeedRow(Row) + 53 * static_cast<int32>(Which));
	float Sum = 0.f;
	for (int32 Index = 0; Index < Tune.Num; ++Index) { Sum += Tune.Beats[Index]; }
	const float Beat = FMath::Min(0.46f, 3.1f / FMath::Max(Sum, 1.f));
	float At = 0.05f;
	switch (Which)
	{
	case EGloamPhrase::Calm:                     // its end only, slow and low, over two held notes
	{
		const int32 First = FMath::Max(0, Tune.Num - 3);
		for (int32 Index = First; Index < Tune.Num; ++Index)
		{
			Strike(Track, Row, At, NoteHz(Row, FMath::Max(5, Tune.Step[Index] - 5)), 0.55f);
			At += 0.80f;
		}
		Track.Pad(0.1f, 5.4f, NoteHz(Row, 5), 0.34f, 1.4f, 2.6f, 0.35f, 0.2f);
		Track.Pad(0.6f, 4.9f, NoteHz(Row, 8), 0.20f, 1.4f, 2.4f, 0.30f, 0.3f);
		break;
	}
	case EGloamPhrase::Hour:                     // two strokes far away, and the first notes as an answer
		Track.Tone(GloamTones::Bell, 0.05f, 3.6f, NoteHz(Row, 10), NoteHz(Row, 10), 0.50f, 0.01f, 1.2f);
		Track.Tone(GloamTones::Bell, 1.00f, 3.6f, NoteHz(Row, 10), NoteHz(Row, 10), 0.42f, 0.01f, 1.2f);
		At = 1.9f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Strike(Track, Row, At, NoteHz(Row, Tune.Step[Index]), 0.32f);
			At += Beat * 1.2f;
		}
		break;
	case EGloamPhrase::Turn:                     // backwards, from below, with a deep note under it
		Track.Pad(0.05f, 5.2f, NoteHz(Row, 5) * 0.5f, 0.40f, 0.6f, 3.0f, 0.55f, 0.3f);
		for (int32 Index = Tune.Num - 1; Index >= 0; --Index)
		{
			Strike(Track, Row, At, NoteHz(Row, FMath::Max(5, Tune.Step[Index] - (Index > Tune.Num / 2 ? 5 : 0))), 0.45f);
			At += Beat * Tune.Beats[Index] * 0.9f;
		}
		break;
	case EGloamPhrase::Find:                     // quick, an octave up, and it runs out into a high open fifth
		for (int32 Index = 0; Index < FMath::Min(Tune.Num, 5); ++Index)
		{
			Track.Tone(GloamTones::Glass, At, 1.6f, NoteHz(Row, Tune.Step[Index] + 5), NoteHz(Row, Tune.Step[Index] + 5), 0.40f, 0.004f, 3.4f);
			Strike(Track, Row, At, NoteHz(Row, Tune.Step[Index]), 0.22f);
			At += 0.17f;
		}
		Track.Tone(GloamTones::Glass, At, 3.0f, NoteHz(Row, 20), NoteHz(Row, 20), 0.45f, 0.006f, 1.8f);
		Track.Tone(GloamTones::Glass, At + 0.05f, 3.0f, NoteHz(Row, 20) * 1.4983f, NoteHz(Row, 20) * 1.4983f, 0.24f, 0.006f, 2.0f);
		break;
	default:                                     // the tune as it is, with one held note
		for (int32 Index = 0; Index < Tune.Num; ++Index)
		{
			Strike(Track, Row, At, NoteHz(Row, Tune.Step[Index]), Index == 0 || Index + 1 == Tune.Num ? 0.52f : 0.42f);
			At += Beat * Tune.Beats[Index];
		}
		Track.Pad(0.3f, 5.2f, NoteHz(Row, 5), 0.24f, 1.2f, 2.6f, 0.35f, 0.2f);
		break;
	}
	Track.Tame(4200.f);
	Track.Space(0.097f, 0.74f, 0.45f, 0.55f);
	return Track.Finish(0.70f, 0.13f);
}
// </synth>

// The last row is the Mooring.
EGloamFar GloamSynth::FarFor(int32 Place, int32 Index)
{
	static const EGloamFar Table[][FarPerBiome] =
	{
		{ EGloamFar::CaveDrips, EGloamFar::WoodCreak, EGloamFar::FarBell, EGloamFar::MetalGroan, EGloamFar::StoneFall, EGloamFar::ChainRattle },
		{ EGloamFar::BubbleRun, EGloamFar::WhaleCall, EGloamFar::CaveDrips, EGloamFar::FarCry, EGloamFar::WoodCreak, EGloamFar::DeepBoom },
		{ EGloamFar::SteamSigh, EGloamFar::MetalGroan, EGloamFar::ChainRattle, EGloamFar::DeepBoom, EGloamFar::StoneFall, EGloamFar::FarCry },
		{ EGloamFar::GlassChime, EGloamFar::WhaleCall, EGloamFar::BubbleRun, EGloamFar::StoneFall, EGloamFar::StarHum, EGloamFar::FarCry },
		{ EGloamFar::StarHum, EGloamFar::FarBell, EGloamFar::DeepBoom, EGloamFar::GlassChime, EGloamFar::MetalGroan, EGloamFar::WhaleCall },
		{ EGloamFar::PageFall, EGloamFar::InkGurgle, EGloamFar::WoodCreak, EGloamFar::CaveDrips, EGloamFar::RopeCreak, EGloamFar::FarCry },
		{ EGloamFar::IceGroan, EGloamFar::WindHowl, EGloamFar::PumpThud, EGloamFar::GlassChime, EGloamFar::CaveDrips, EGloamFar::MetalGroan },
		{ EGloamFar::FarBell, EGloamFar::GullFar, EGloamFar::RopeCreak, EGloamFar::TramBell, EGloamFar::GlassChime, EGloamFar::WoodCreak },
		{ EGloamFar::DeepBoom, EGloamFar::WhaleCall, EGloamFar::BubbleRun, EGloamFar::WaterLap, EGloamFar::SlowBreath, EGloamFar::SlowBreath },
		{ EGloamFar::WindHowl, EGloamFar::RopeCreak, EGloamFar::GullFar, EGloamFar::HullKnock, EGloamFar::ChainRattle, EGloamFar::GrainRun },
		{ EGloamFar::RootGroan, EGloamFar::CaveDrips, EGloamFar::DeepBoom, EGloamFar::StoneFall, EGloamFar::WoodCreak, EGloamFar::FarCry },
		{ EGloamFar::WaterLap, EGloamFar::RopeCreak, EGloamFar::GullFar, EGloamFar::WoodCreak, EGloamFar::FarBell, EGloamFar::WhaleCall },
	};
	static_assert(UE_ARRAY_COUNT(Table) == GloamCount<EGloamBiome>() + 1, "distant noises for each biome and the Mooring");
	const int32 Row = FMath::Clamp(Place, 0, GloamCount<EGloamBiome>());
	return Table[Row][FMath::Clamp(Index, 0, FarPerBiome - 1)];
}

float GloamSynth::VoiceReach(EGloamFoeKind Who)
{
	return GloamIndex(Who) < GloamCount<EGloamFoeKind>() ? GloamVoicesLocal::VoiceCell(GloamIndex(Who), 8) : 0.f;
}

float GloamSynth::VoiceLoudness(EGloamFoeKind Who, EGloamVoice What)
{
	const float Size = 0.32f + 0.42f * VoiceReach(Who);
	switch (What)
	{
	case EGloamVoice::Idle:   return Size * 0.45f;
	case EGloamVoice::Alert:  return Size * 0.85f;
	case EGloamVoice::Hurt:   return Size * 0.70f;
	default:                  return Size;
	}
}

static_assert(UE_ARRAY_COUNT(GloamVoicesLocal::VoiceTable) == GloamVoicesLocal::VoiceWidth * static_cast<int32>(EGloamFoeKind::Count), "one voice per kind of foe");
static_assert(UE_ARRAY_COUNT(GloamVoicesLocal::FolkTable) == GloamVoicesLocal::FolkWidth * static_cast<int32>(EGloamFolk::Count), "one murmur per person");
static_assert(UE_ARRAY_COUNT(GloamVoicesLocal::RootTable) == GloamSynth::MusicPlaces && UE_ARRAY_COUNT(GloamVoicesLocal::ScaleTable) == GloamSynth::MusicPlaces * 5, "one scale per place");
static_assert(GloamVoicesLocal::TitleRow == GloamSynth::TitlePlace && GloamVoicesLocal::HomeRow == GloamSynth::HomePlace, "rows of music in the order of the places");

// ---------------------------------------------------------------- Tests

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
namespace GloamVoicesLocal
{
	// Loud enough, no click at either end.
	bool SoundsWell(const TArray<int16>& Samples, int32 Least, int32 PeakWanted)
	{
		int32 Peak = 0;
		for (const int16 Value : Samples) { Peak = FMath::Max(Peak, FMath::Abs(static_cast<int32>(Value))); }
		return Samples.Num() > Least && Peak > PeakWanted && FMath::Abs(static_cast<int32>(Samples[0])) < 1500 && FMath::Abs(static_cast<int32>(Samples.Last())) < 200;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamSoundFamiliesTest, "Gloamdelve.Sound.Families", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamSoundFamiliesTest::RunTest(const FString& Parameters)
{
	using namespace GloamVoicesLocal;

	for (int32 Who = 0; Who < GloamCount<EGloamFoeKind>(); ++Who)
	{
		for (int32 What = 0; What < GloamCount<EGloamVoice>(); ++What)
		{
			TestTrue(FString::Printf(TEXT("voice of foe %d, saying %d"), Who, What), SoundsWell(GloamSynth::BakeVoice(static_cast<EGloamFoeKind>(Who), static_cast<EGloamVoice>(What), 0), 3000, 6000));
		}
	}
	for (int32 Surface = 0; Surface < GloamCount<EGloamSurface>(); ++Surface)
	{
		TestTrue(FString::Printf(TEXT("light step on surface %d"), Surface), SoundsWell(GloamSynth::BakeStep(static_cast<EGloamSurface>(Surface), false, 0), 3000, 6000));
		TestTrue(FString::Printf(TEXT("heavy step on surface %d"), Surface), SoundsWell(GloamSynth::BakeStep(static_cast<EGloamSurface>(Surface), true, 0), 3000, 6000));
	}
	for (int32 Who = 0; Who < GloamCount<EGloamFolk>(); ++Who)
	{
		TestTrue(FString::Printf(TEXT("murmur of person %d"), Who), SoundsWell(GloamSynth::BakeMurmur(static_cast<EGloamFolk>(Who), 0), 8000, 6000));
	}
	for (int32 Which = 0; Which < GloamCount<EGloamFar>(); ++Which)
	{
		TestTrue(FString::Printf(TEXT("distant noise %d"), Which), SoundsWell(GloamSynth::BakeFar(static_cast<EGloamFar>(Which), 0), 16000, 6000));
	}

	// The record at the Mooring closes without a jump.
	const TArray<int16> Song = GloamSynth::BakeMusic(GloamSynth::HomePlace, EGloamLayer::Notes);
	TestEqual(TEXT("length of the song"), Song.Num(), 34 * GloamSynth::MusicRate * 2);
	int32 Biggest = 0;
	for (int32 Index = 2; Index < Song.Num(); ++Index) { Biggest = FMath::Max(Biggest, FMath::Abs(static_cast<int32>(Song[Index]) - Song[Index - 2])); }
	TestTrue(TEXT("no jump where the song closes"), Song.Num() > 2 && FMath::Abs(static_cast<int32>(Song[0]) - Song[Song.Num() - 2]) <= Biggest);
	return true;
}
#endif
