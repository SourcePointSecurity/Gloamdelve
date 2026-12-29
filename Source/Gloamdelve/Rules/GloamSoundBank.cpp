// Makes every short sound in code and hands all sounds out. Three families keep it readable by ear: glass and struck
// brass for the hero, wet and hollow sounds for foes, bell tones for events.
#include "GloamSoundBank.h"
#include "Rules/GloamScore.h"

#include "Containers/Queue.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWavePCMBuffer.h"
#include <atomic>

int32 GloamSynth::Variants(EGloamCue Which)
{
	if (const FLaterCue* Row = LaterCue(Which)) { return Row->Variants; }
	switch (Which)
	{
	case EGloamCue::DartCast: case EGloamCue::Hit: case EGloamCue::FoeStrike: case EGloamCue::FoeFall: case EGloamCue::HeroHurt:
	case EGloamCue::Filings: case EGloamCue::MaulSwing: case EGloamCue::MaulHit: case EGloamCue::GuardHit: case EGloamCue::BowShot:
	case EGloamCue::RiptideSpin: case EGloamCue::HoundBite: case EGloamCue::KnifeCut: case EGloamCue::KnifeThrow: case EGloamCue::RivetShot:
	case EGloamCue::TurretShot: case EGloamCue::CombatHeavy:
		return MostVariants;
	default:
		return 4;
	}
}

float GloamSynth::Loudness(EGloamCue Which)
{
	if (const FLaterCue* Row = LaterCue(Which)) { return Row->Loud; }
	switch (Which)
	{
	case EGloamCue::UiMove: return 0.16f;
	case EGloamCue::LockOn: case EGloamCue::LockOff: return 0.20f;
	case EGloamCue::UiBack: case EGloamCue::UiAccept: case EGloamCue::DartCast: case EGloamCue::BowShot:
	case EGloamCue::LensSet: case EGloamCue::PageRustle: case EGloamCue::TurretShot: case EGloamCue::OrreryPass: return 0.34f;
	case EGloamCue::Hit: case EGloamCue::Filings: case EGloamCue::Denied: case EGloamCue::UiEquip: case EGloamCue::MaulSwing:
	case EGloamCue::RiptideSpin: case EGloamCue::GullCry: case EGloamCue::WispChime: case EGloamCue::KnifeCut: case EGloamCue::KnifeThrow:
	case EGloamCue::RivetShot: case EGloamCue::MachineFold: case EGloamCue::CoilHum: return 0.38f;
	case EGloamCue::Pickup: case EGloamCue::FoeWindup: case EGloamCue::FoeStrike: case EGloamCue::Slipstep: case EGloamCue::BowVolley:
	case EGloamCue::SnareSet: case EGloamCue::HoundBark: case EGloamCue::HoundBite: case EGloamCue::TraderBell:
	case EGloamCue::KnifeCross: case EGloamCue::Flicker: case EGloamCue::HookThrow: case EGloamCue::MarkSet: case EGloamCue::MachineBuild:
	case EGloamCue::LensJoin: case EGloamCue::Lever: case EGloamCue::BarrelRoll: case EGloamCue::MagnetPull: return 0.46f;
	case EGloamCue::FoeFall: case EGloamCue::Crit: case EGloamCue::Tonic: case EGloamCue::ChestOpen: case EGloamCue::GuardHit:
	case EGloamCue::SmashPot: case EGloamCue::SmashWood: case EGloamCue::DoorGrind: return 0.54f;
	case EGloamCue::SmashGlass: return 0.42f;                                                        // glass and high bells are felt louder than they measure at once
	case EGloamCue::PickupStoried: case EGloamCue::WardBreak: return 0.50f;                          // below what a Storied thing sounds like
	case EGloamCue::StashOpen: return 0.56f;
	case EGloamCue::LodestarLand: case EGloamCue::BossWake: case EGloamCue::BossFall: case EGloamCue::HeroFall: case EGloamCue::BellSlam:
	case EGloamCue::DeepToll: case EGloamCue::FaultLine: case EGloamCue::ChandelierFall: case EGloamCue::BossRoar: return 0.90f;
	case EGloamCue::EliteBurst: case EGloamCue::OmenToll: return 0.78f;
	default: return 0.64f;
	}
}

// <synth>
bool GloamSynth::IsTuned(EGloamCue Which)
{
	if (const FLaterCue* Row = LaterCue(Which)) { return Row->bTuned; }
	return Which == EGloamCue::LevelUp || Which == EGloamCue::BountyDone || Which == EGloamCue::MasteryGained || Which == EGloamCue::PickupStoried || Which == EGloamCue::Bell
		|| Which == EGloamCue::LensSet || Which == EGloamCue::LensJoin || Which == EGloamCue::SetComplete || Which == EGloamCue::ContractDone;
}

int32 GloamSynth::RateOf(EGloamCue Which)
{
	if (const FLaterCue* Row = LaterCue(Which)) { return Row->Rate; }
	switch (Which)
	{
	case EGloamCue::BossWake: case EGloamCue::BossFall: case EGloamCue::BellSlam: case EGloamCue::DeepToll: case EGloamCue::FaultLine:
	case EGloamCue::LodestarCall: case EGloamCue::LodestarLand: case EGloamCue::EliteFall: case EGloamCue::HeroFall: case EGloamCue::Descend:
	case EGloamCue::DoorGrind: case EGloamCue::Bell: case EGloamCue::LevelUp: case EGloamCue::PickupStoried: case EGloamCue::BountyDone:
	case EGloamCue::RingCast: case EGloamCue::PoolCast: case EGloamCue::OrreryCast: case EGloamCue::MasteryGained:
	case EGloamCue::ThousandCuts: case EGloamCue::MachineBuild: case EGloamCue::MachineFold: case EGloamCue::CoilHum: case EGloamCue::Overwind:
	case EGloamCue::EngineStomp: case EGloamCue::MagnetPull: case EGloamCue::SetComplete: case EGloamCue::OmenToll: case EGloamCue::ContractDone:
	case EGloamCue::BellTravel: case EGloamCue::StashOpen: case EGloamCue::EliteBurst: case EGloamCue::BarrelRoll: case EGloamCue::ChandelierFall:
	case EGloamCue::BossRoar: case EGloamCue::LensJoin:
		return VoiceRate;
	default:
		return CueRate;
	}
}

TArray<int16> GloamSynth::BakeCue(EGloamCue Which, int32 Variant)
{
	const FLaterCue* Later = LaterCue(Which);
	FGloamTrack Track;
	Track.Start(Later ? Later->Seconds : 3.2f, RateOf(Which), 7919 * (static_cast<int32>(Which) + 1) + 104729 * Variant);
	Track.Loose = 0.6f;                              // variants differ in pitch, in balance and in their noise
	Track.Tune = 1.f + 0.030f * (Variant % 2 == 0 ? 1 : -1) * ((Variant + 1) / 2);
	// Tones that belong to a scale stay in tune.
	const bool bTuned = IsTuned(Which);
	if (bTuned) { Track.Tune = 1.f + 0.004f * (Variant - 1); Track.Loose = 0.25f; }

	switch (Which)
	{
	// ---- The hero: glass taps and struck brass
	case EGloamCue::DartCast:
		Track.Tone(GloamTones::Glass, 0.f, 0.20f, 1180.f, 1420.f, 0.8f, 0.002f, 20.f);
		Track.Hiss(0.f, 0.12f, 5200.f, 1400.f, 700.f, 0.5f, 0.002f, 26.f);
		break;
	case EGloamCue::LanceCast:
		Track.Tone(GloamTones::Glass, 0.f, 0.80f, 1660.f, 1630.f, 0.9f, 0.001f, 6.f);
		Track.Tone(GloamTones::Glass, 0.02f, 0.70f, 2210.f, 2190.f, 0.5f, 0.001f, 8.f);
		Track.Hiss(0.f, 0.25f, 9000.f, 2200.f, 1500.f, 0.9f, 0.001f, 16.f);
		break;
	case EGloamCue::RingCast:
		Track.Hiss(0.f, 1.05f, 500.f, 3600.f, 120.f, 1.4f, 0.09f, 3.6f);
		Track.Tone(GloamTones::Hollow, 0.f, 0.60f, 95.f, 210.f, 0.6f, 0.03f, 5.f);
		break;
	case EGloamCue::TetherCast:
		for (int32 Snap = 0; Snap < 6; ++Snap)
		{
			const float At = 0.07f * Snap + Track.Random(0.f, 0.02f);
			Track.Hiss(At, 0.06f, 9500.f, 3000.f, 1800.f, 1.1f - 0.12f * Snap, 0.001f, 45.f);
			Track.Tone(GloamTones::Pure, At, 0.05f, 900.f, 240.f, 0.5f, 0.001f, 40.f);
		}
		break;
	case EGloamCue::PoolCast:
		Track.Tone(GloamTones::Hollow, 0.f, 0.90f, 130.f, 62.f, 0.9f, 0.05f, 3.f);
		for (int32 Index = 0; Index < 5; ++Index) { Track.Drop(0.10f + 0.13f * Index, Track.Random(320.f, 620.f), 0.45f); }
		break;
	case EGloamCue::WardCast:
		Track.Tone(GloamTones::Glass, 0.f, 0.85f, 520.f, 780.f, 0.7f, 0.12f, 3.f);
		Track.Tone(GloamTones::Glass, 0.05f, 0.80f, 783.f, 1170.f, 0.35f, 0.15f, 3.f);
		break;
	case EGloamCue::WardBreak:
		for (int32 Index = 0; Index < 9; ++Index)
		{
			Track.Tone(GloamTones::Glass, Track.Random(0.f, 0.16f), 0.45f, Track.Random(1300.f, 4200.f), Track.Random(1200.f, 3900.f), 0.4f, 0.001f, 13.f);
		}
		Track.Hiss(0.f, 0.30f, 11000.f, 3000.f, 2000.f, 0.9f, 0.001f, 14.f);
		break;
	case EGloamCue::LodestarCall:
		Track.Tone(GloamTones::Brass, 0.f, 1.05f, 620.f, 190.f, 0.7f, 0.25f, 0.8f);
		Track.Hiss(0.1f, 0.95f, 700.f, 2600.f, 300.f, 0.7f, 0.5f, 0.4f);
		break;
	case EGloamCue::LodestarLand:
		Track.Tone(GloamTones::Hollow, 0.f, 1.10f, 88.f, 34.f, 1.3f, 0.002f, 3.4f);
		Track.Tone(GloamTones::Brass, 0.f, 1.50f, 146.f, 143.f, 0.6f, 0.001f, 2.6f);
		Track.Hiss(0.f, 0.60f, 5200.f, 300.f, 60.f, 1.6f, 0.001f, 7.f);
		break;
	case EGloamCue::OrreryCast:
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Track.Tone(GloamTones::Brass, 0.13f * Index, 0.75f, 410.f + 130.f * Index, 415.f + 130.f * Index, 0.55f, 0.003f, 4.5f);
		}
		break;
	case EGloamCue::Slipstep:
		Track.Hiss(0.f, 0.32f, 900.f, 5200.f, 350.f, 1.3f, 0.05f, 9.f);
		Track.Tone(GloamTones::Glass, 0.02f, 0.30f, 700.f, 1250.f, 0.25f, 0.02f, 9.f);
		break;
	case EGloamCue::Hit:
		Track.Tone(GloamTones::Brass, 0.f, 0.18f, 340.f, 270.f, 0.7f, 0.001f, 24.f);
		Track.Hiss(0.f, 0.07f, 4200.f, 900.f, 250.f, 1.0f, 0.001f, 40.f);
		break;
	case EGloamCue::Crit:
		Track.Tone(GloamTones::Glass, 0.f, 0.42f, 1480.f, 1460.f, 0.6f, 0.001f, 10.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.30f, 300.f, 210.f, 0.9f, 0.001f, 14.f);
		Track.Hiss(0.f, 0.10f, 7000.f, 1200.f, 300.f, 1.1f, 0.001f, 30.f);
		break;
	case EGloamCue::HeroHurt:
		Track.Tone(GloamTones::Hollow, 0.f, 0.40f, 190.f, 92.f, 1.f, 0.002f, 9.f);
		Track.Tone(GloamTones::Glass, 0.f, 0.30f, 610.f, 480.f, 0.3f, 0.001f, 14.f);
		Track.Hiss(0.f, 0.15f, 2200.f, 500.f, 100.f, 0.8f, 0.001f, 20.f);
		break;
	case EGloamCue::HeroFall:
		Track.Tone(GloamTones::Brass, 0.f, 2.30f, 220.f, 55.f, 0.9f, 0.01f, 1.4f);
		Track.Tone(GloamTones::Hollow, 0.15f, 2.10f, 82.f, 40.f, 0.9f, 0.10f, 1.3f);
		Track.Hiss(0.f, 1.80f, 1800.f, 160.f, 40.f, 0.6f, 0.02f, 2.2f);
		break;
	case EGloamCue::Tonic:
		for (int32 Index = 0; Index < 4; ++Index) { Track.Drop(0.05f + 0.11f * Index, 300.f + 75.f * Index, 0.7f); }
		Track.Tone(GloamTones::Glass, 0.f, 0.30f, 1050.f, 1040.f, 0.3f, 0.001f, 14.f);
		break;

	// ---- Foes: wet and hollow
	case EGloamCue::FoeWindup:
		Track.Tone(GloamTones::Hollow, 0.f, 1.05f, 150.f, 430.f, 0.9f, 0.18f, 0.2f);
		Track.Tone(GloamTones::Pure, 0.f, 1.05f, 153.f, 441.f, 0.5f, 0.30f, 0.f);
		break;
	case EGloamCue::FoeStrike:
		Track.Hiss(0.f, 0.26f, 700.f, 2400.f, 120.f, 1.2f, 0.03f, 10.f);
		Track.Tone(GloamTones::Hollow, 0.04f, 0.30f, 170.f, 84.f, 0.9f, 0.004f, 12.f);
		break;
	case EGloamCue::FoeFall:
		Track.Tone(GloamTones::Hollow, 0.f, 0.45f, 260.f, 70.f, 0.8f, 0.004f, 8.f);
		Track.Hiss(0.f, 0.40f, 1500.f, 260.f, 80.f, 1.0f, 0.004f, 9.f);
		for (int32 Index = 0; Index < 3; ++Index) { Track.Drop(0.12f + 0.12f * Index, Track.Random(260.f, 520.f), 0.35f); }
		break;
	case EGloamCue::EliteFall:
		Track.Tone(GloamTones::Hollow, 0.f, 0.90f, 220.f, 48.f, 1.f, 0.004f, 4.f);
		Track.Tone(GloamTones::Bell, 0.08f, 1.45f, 311.f, 309.f, 0.5f, 0.003f, 2.6f);
		Track.Hiss(0.f, 0.80f, 2600.f, 220.f, 70.f, 1.1f, 0.003f, 5.f);
		break;
	case EGloamCue::BossWake:
		Track.Tone(GloamTones::Bell, 0.f, 2.30f, 98.f, 97.f, 1.f, 0.004f, 1.2f);
		Track.Tone(GloamTones::Hollow, 0.20f, 2.10f, 41.f, 74.f, 1.f, 0.60f, 0.5f);
		Track.Hiss(0.20f, 2.f, 260.f, 1100.f, 40.f, 0.8f, 0.80f, 0.6f);
		break;
	case EGloamCue::BossFall:
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Track.Tone(GloamTones::Brass, 0.22f * Index, 1.30f, 190.f - 32.f * Index, 150.f - 30.f * Index, 0.7f, 0.002f, 2.6f);
		}
		Track.Tone(GloamTones::Hollow, 0.f, 2.20f, 70.f, 28.f, 1.1f, 0.01f, 1.4f);
		Track.Hiss(0.f, 2.20f, 3200.f, 120.f, 40.f, 1.0f, 0.01f, 1.8f);
		break;

	// ---- Things and events: bells, brass and paper
	case EGloamCue::Pickup:
		Track.Tone(GloamTones::Brass, 0.f, 0.25f, 640.f, 650.f, 0.5f, 0.002f, 13.f);
		Track.Hiss(0.f, 0.14f, 3000.f, 1600.f, 500.f, 0.7f, 0.01f, 18.f);
		break;
	case EGloamCue::PickupStoried:
		Track.Tone(GloamTones::Bell, 0.f, 1.50f, 466.f, 466.f, 0.8f, 0.003f, 2.4f);
		Track.Tone(GloamTones::Bell, 0.09f, 1.45f, 659.f, 660.f, 0.6f, 0.003f, 2.8f);
		Track.Echo(0.17f, 0.25f);
		break;
	case EGloamCue::Filings:
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Track.Tone(GloamTones::Brass, Track.Random(0.f, 0.16f), 0.12f, Track.Random(2100.f, 3600.f), Track.Random(2000.f, 3400.f), 0.35f, 0.001f, 32.f);
		}
		break;
	case EGloamCue::LevelUp:
		// One chord that opens from the middle, not a tune.
		Track.Tone(GloamTones::Bell, 0.f, 2.30f, 294.f, 294.f, 0.8f, 0.004f, 1.5f);
		Track.Tone(GloamTones::Bell, 0.05f, 2.20f, 441.f, 441.f, 0.6f, 0.05f, 1.7f);
		Track.Tone(GloamTones::Glass, 0.10f, 2.10f, 882.f, 884.f, 0.35f, 0.20f, 1.6f);
		Track.Echo(0.23f, 0.22f);
		break;
	case EGloamCue::ChestOpen:
		Track.Hiss(0.f, 0.55f, 420.f, 900.f, 160.f, 1.1f, 0.12f, 3.5f);
		Track.Tone(GloamTones::Brass, 0.f, 0.20f, 230.f, 180.f, 0.6f, 0.001f, 18.f);
		Track.Tone(GloamTones::Brass, 0.50f, 0.35f, 330.f, 325.f, 0.7f, 0.001f, 11.f);
		break;
	case EGloamCue::LampLit:
		Track.Hiss(0.f, 0.45f, 700.f, 3200.f, 200.f, 1.0f, 0.06f, 7.f);
		Track.Tone(GloamTones::Bell, 0.10f, 0.95f, 523.f, 523.f, 0.6f, 0.02f, 3.2f);
		break;
	case EGloamCue::Bell:
		Track.Tone(GloamTones::Bell, 0.f, 2.35f, 233.f, 232.f, 1.f, 0.002f, 1.3f);
		Track.Hiss(0.f, 0.05f, 6000.f, 2000.f, 600.f, 0.5f, 0.001f, 50.f);
		break;
	case EGloamCue::Descend:
		Track.Tone(GloamTones::Brass, 0.f, 2.20f, 174.f, 66.f, 0.8f, 0.02f, 1.1f);
		for (int32 Index = 0; Index < 8; ++Index)
		{
			Track.Tone(GloamTones::Brass, 0.16f + 0.22f * Index, 0.12f, 760.f - 40.f * Index, 700.f - 40.f * Index, 0.4f, 0.001f, 34.f);
		}
		Track.Hiss(0.f, 2.20f, 900.f, 220.f, 60.f, 0.7f, 0.20f, 1.2f);
		break;

	// ---- Interface: small and dry
	case EGloamCue::Denied:
		Track.Tone(GloamTones::Hollow, 0.f, 0.12f, 165.f, 150.f, 0.9f, 0.003f, 14.f);
		Track.Tone(GloamTones::Hollow, 0.14f, 0.16f, 140.f, 126.f, 0.9f, 0.003f, 14.f);
		break;
	case EGloamCue::UiMove:
		Track.Tone(GloamTones::Brass, 0.f, 0.05f, 1450.f, 1400.f, 0.7f, 0.001f, 60.f);
		break;
	case EGloamCue::UiAccept:
		Track.Tone(GloamTones::Glass, 0.f, 0.25f, 880.f, 885.f, 0.7f, 0.001f, 15.f);
		Track.Hiss(0.f, 0.03f, 5000.f, 2500.f, 900.f, 0.5f, 0.001f, 60.f);
		break;
	case EGloamCue::UiBack:
		Track.Tone(GloamTones::Brass, 0.f, 0.16f, 520.f, 430.f, 0.7f, 0.001f, 22.f);
		break;
	case EGloamCue::UiEquip:
		Track.Tone(GloamTones::Brass, 0.f, 0.16f, 410.f, 400.f, 0.7f, 0.001f, 22.f);
		Track.Tone(GloamTones::Brass, 0.09f, 0.24f, 610.f, 606.f, 0.7f, 0.001f, 16.f);
		break;
	// ---- The Bellwarden: heavy brass, big water, deep bells
	case EGloamCue::MaulSwing:
		Track.Band(0.f, 0.34f, 240.f, 760.f, 2.2f, 1.2f, 0.11f, 4.f);
		Track.Hiss(0.03f, 0.28f, 700.f, 1900.f, 180.f, 0.45f, 0.10f, 7.f);
		break;
	case EGloamCue::MaulHit:
		Track.Thump(0.f, 62.f, 1.3f, 11.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.60f, 187.f, 180.f, 0.55f, 0.001f, 9.f);
		Track.Hiss(0.f, 0.12f, 3400.f, 600.f, 120.f, 0.9f, 0.001f, 28.f);
		Track.Grains(0.03f, 0.22f, 6, 600.f, 1700.f, 0.12f, 40.f);
		break;
	case EGloamCue::AnchorThrow:
		Track.Band(0.f, 0.36f, 380.f, 900.f, 2.f, 1.0f, 0.05f, 6.f);
		for (int32 Index = 0; Index < 9; ++Index) { Track.Tone(GloamTones::Brass, 0.05f * Index, 0.09f, Track.Random(620.f, 980.f), 640.f, 0.22f, 0.001f, 34.f); }
		break;
	case EGloamCue::AnchorHit:
		Track.Thump(0.f, 78.f, 1.1f, 13.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.50f, 312.f, 300.f, 0.6f, 0.001f, 10.f);
		for (int32 Index = 0; Index < 5; ++Index) { Track.Tone(GloamTones::Brass, 0.08f + 0.05f * Index, 0.10f, Track.Random(560.f, 860.f), 540.f, 0.18f, 0.001f, 30.f); }
		break;
	case EGloamCue::BellSlam:
		Track.Thump(0.f, 48.f, 1.4f, 5.f);
		Track.Tone(GloamTones::Bell, 0.f, 1.70f, 147.f, 146.f, 1.0f, 0.001f, 2.3f);
		Track.Hiss(0.f, 0.45f, 3200.f, 260.f, 60.f, 1.1f, 0.001f, 9.f);
		break;
	case EGloamCue::ChargeRush:
		Track.Band(0.f, 0.62f, 170.f, 620.f, 1.8f, 1.3f, 0.12f, 2.4f);
		Track.Hiss(0.f, 0.60f, 520.f, 2300.f, 120.f, 0.7f, 0.16f, 3.f);
		for (int32 Index = 0; Index < 4; ++Index) { Track.Thump(0.05f + 0.13f * Index, 66.f, 0.6f, 20.f); }
		break;
	case EGloamCue::GuardUp:
		Track.Tone(GloamTones::Brass, 0.f, 0.80f, 262.f, 392.f, 0.6f, 0.05f, 4.f);
		Track.Tone(GloamTones::Bell, 0.10f, 0.75f, 392.f, 392.f, 0.45f, 0.02f, 4.f);
		Track.Thump(0.f, 88.f, 0.5f, 14.f);
		break;
	case EGloamCue::GuardHit:
		Track.Tone(GloamTones::Brass, 0.f, 0.42f, 348.f, 336.f, 0.8f, 0.001f, 11.f);
		Track.Hiss(0.f, 0.05f, 4200.f, 1600.f, 500.f, 0.6f, 0.001f, 50.f);
		Track.Thump(0.f, 110.f, 0.6f, 24.f);
		break;
	case EGloamCue::RiptideSpin:
		Track.Band(0.f, 0.46f, 300.f, 680.f, 1.8f, 1.0f, 0.12f, 2.5f);
		Track.Hiss(0.f, 0.46f, 900.f, 2100.f, 200.f, 0.6f, 0.14f, 3.f);
		Track.Drop(0.12f, Track.Random(300.f, 460.f), 0.20f);
		Track.Drop(0.26f, Track.Random(360.f, 560.f), 0.16f);
		break;
	case EGloamCue::DeepToll:
		Track.Tone(GloamTones::Bell, 0.f, 2.60f, 98.f, 97.6f, 1.2f, 0.003f, 1.1f);
		Track.Tone(GloamTones::Bell, 0.f, 2.40f, 196.6f, 196.f, 0.5f, 0.003f, 1.6f);
		Track.Thump(0.f, 42.f, 1.0f, 3.5f);
		Track.Throat(0.05f, 1.2f, 92.f, 118.f, 80.f, 0.3f, 15.f, 0.2f, 420.f, 880.f, 1900.f, 1.4f, 0.7f);
		break;
	case EGloamCue::FaultLine:
		for (int32 Index = 0; Index < 7; ++Index)
		{
			Track.Thump(0.11f * Index, 54.f - 2.f * Index, 1.0f - 0.08f * Index, 12.f);
			Track.Hiss(0.11f * Index, 0.18f, 2600.f, 420.f, 70.f, 0.7f, 0.001f, 18.f);
		}
		Track.Grains(0.05f, 1.2f, 26, 420.f, 1700.f, 0.16f, 44.f);
		Track.Hiss(0.f, 1.5f, 420.f, 130.f, 30.f, 0.9f, 0.05f, 2.f);
		break;

	// ---- The Harrier: string, wood, wings and teeth
	case EGloamCue::BowShot:
		Track.Tone(GloamTones::Wood, 0.f, 0.20f, 208.f, 176.f, 0.8f, 0.001f, 20.f);
		Track.Band(0.01f, 0.16f, 1400.f, 700.f, 2.f, 0.7f, 0.008f, 16.f);
		Track.Hiss(0.f, 0.02f, 3800.f, 1800.f, 500.f, 0.5f, 0.001f, 70.f);
		break;
	case EGloamCue::BowVolley:
		for (int32 Index = 0; Index < 5; ++Index)
		{
			Track.Tone(GloamTones::Wood, 0.028f * Index, 0.18f, 230.f - 9.f * Index, 184.f, 0.5f, 0.001f, 20.f);
			Track.Band(0.01f + 0.03f * Index, 0.20f, 1500.f, 620.f, 2.f, 0.5f, 0.01f, 13.f);
		}
		break;
	case EGloamCue::SnareSet:
		for (int32 Index = 0; Index < 6; ++Index) { Track.Tone(GloamTones::Wood, 0.045f * Index, 0.07f, 520.f + 40.f * Index, 500.f, 0.45f, 0.001f, 50.f); }
		Track.Tone(GloamTones::Brass, 0.30f, 0.22f, 392.f, 388.f, 0.4f, 0.001f, 18.f);
		break;
	case EGloamCue::SnareSnap:
		Track.Tone(GloamTones::Brass, 0.f, 0.36f, 440.f, 300.f, 0.8f, 0.001f, 13.f);
		Track.Hiss(0.f, 0.05f, 4600.f, 1400.f, 400.f, 0.8f, 0.001f, 50.f);
		Track.Band(0.02f, 0.28f, 900.f, 380.f, 3.f, 0.6f, 0.01f, 9.f);
		break;
	case EGloamCue::HoundBark:
		Track.Throat(0.f, 0.17f, 190.f, 290.f, 150.f, 0.5f, 34.f, 0.25f, 620.f, 1250.f, 2500.f, 1.7f, 1.f);
		Track.Throat(0.22f, 0.20f, 180.f, 270.f, 130.f, 0.5f, 34.f, 0.25f, 600.f, 1200.f, 2500.f, 1.6f, 0.85f);
		break;
	case EGloamCue::HoundBite:
		Track.Throat(0.f, 0.26f, 130.f, 165.f, 96.f, 0.8f, 30.f, 0.30f, 480.f, 1100.f, 2300.f, 1.4f, 1.f);
		Track.Hiss(0.02f, 0.05f, 2400.f, 900.f, 260.f, 0.7f, 0.001f, 45.f);
		Track.Thump(0.03f, 120.f, 0.5f, 26.f);
		break;
	case EGloamCue::SmokePuff:
		Track.Hiss(0.f, 0.80f, 1500.f, 340.f, 90.f, 1.3f, 0.02f, 4.5f);
		Track.Thump(0.f, 70.f, 0.8f, 12.f);
		Track.Grains(0.05f, 0.5f, 8, 600.f, 1500.f, 0.06f, 60.f);
		break;
	case EGloamCue::HarpoonHit:
		Track.Thump(0.f, 96.f, 1.0f, 16.f);
		Track.Tone(GloamTones::Wood, 0.f, 0.40f, 262.f, 240.f, 0.7f, 0.001f, 12.f);
		Track.Hiss(0.f, 0.08f, 4000.f, 900.f, 240.f, 0.8f, 0.001f, 34.f);
		for (int32 Index = 0; Index < 4; ++Index) { Track.Hiss(0.05f + 0.045f * Index, 0.03f, 5200.f, 2200.f, 1200.f, 0.35f, 0.001f, 60.f); }
		break;
	case EGloamCue::GullCry:
		Track.Throat(0.f, 0.20f, 620.f, 860.f, 560.f, 0.25f, 44.f, 0.18f, 1050.f, 2000.f, 3000.f, 1.3f, 1.f);
		Track.Throat(0.24f, 0.17f, 600.f, 800.f, 520.f, 0.25f, 44.f, 0.18f, 1050.f, 2000.f, 3000.f, 1.3f, 0.75f);
		Track.Tone(GloamTones::Brass, 0.f, 0.14f, 760.f, 700.f, 0.12f, 0.002f, 24.f);
		break;
	case EGloamCue::BarbRain:
		for (int32 Index = 0; Index < 10; ++Index)
		{
			const float At = 0.045f * Index + Track.Random(0.f, 0.03f);
			Track.Band(At, 0.12f, 2100.f, 900.f, 2.f, 0.35f, 0.02f, 14.f);
			Track.Thump(At + 0.09f, Track.Random(100.f, 170.f), 0.35f, 30.f);
		}
		Track.Grains(0.1f, 0.5f, 10, 500.f, 1500.f, 0.10f, 50.f);
		break;

	// ---- Things that break, move and warn
	case EGloamCue::SmashWood:
		Track.Thump(0.f, 104.f, 0.9f, 19.f);
		Track.Tone(GloamTones::Wood, 0.f, 0.24f, 236.f, 212.f, 0.6f, 0.001f, 17.f);
		Track.Hiss(0.f, 0.09f, 3600.f, 900.f, 260.f, 0.9f, 0.001f, 32.f);
		for (int32 Index = 0; Index < 6; ++Index) { Track.Tone(GloamTones::Wood, 0.06f + Track.Random(0.f, 0.32f), 0.09f, Track.Random(300.f, 720.f), 320.f, 0.26f, 0.001f, 40.f); }
		break;
	case EGloamCue::SmashPot:
		Track.Tone(GloamTones::Wood, 0.f, 0.18f, 420.f, 350.f, 0.6f, 0.001f, 24.f);
		Track.Hiss(0.f, 0.08f, 4200.f, 1200.f, 400.f, 0.9f, 0.001f, 36.f);
		Track.Grains(0.01f, 0.42f, 22, 620.f, 2100.f, 0.40f, 44.f);
		Track.Thump(0.f, 130.f, 0.5f, 26.f);
		break;
	case EGloamCue::SmashGlass:
		Track.Hiss(0.f, 0.10f, 6000.f, 2200.f, 900.f, 0.6f, 0.001f, 32.f);
		for (int32 Index = 0; Index < 8; ++Index) { Track.Tone(GloamTones::Glass, Track.Random(0.f, 0.20f), 0.40f, Track.Random(700.f, 2100.f), 1200.f, 0.28f, 0.001f, 14.f); }
		Track.Grains(0.03f, 0.5f, 16, 1200.f, 3200.f, 0.16f, 40.f);
		Track.Thump(0.f, 140.f, 0.4f, 30.f);
		break;
	case EGloamCue::BountyDone:
		Track.Tone(GloamTones::Bell, 0.f, 1.50f, 392.f, 392.f, 0.7f, 0.003f, 2.4f);
		Track.Tone(GloamTones::Bell, 0.13f, 1.45f, 523.f, 523.f, 0.6f, 0.003f, 2.4f);
		Track.Tone(GloamTones::Brass, 0.13f, 0.90f, 261.f, 261.f, 0.3f, 0.03f, 3.f);
		Track.Echo(0.19f, 0.22f);
		break;
	case EGloamCue::MasteryGained:
		Track.Tone(GloamTones::Glass, 0.f, 1.20f, 587.f, 587.f, 0.6f, 0.004f, 3.f);
		Track.Tone(GloamTones::Bell, 0.07f, 1.40f, 440.f, 440.f, 0.6f, 0.02f, 2.4f);
		Track.Band(0.f, 0.5f, 700.f, 2000.f, 5.f, 0.25f, 0.2f, 3.f);
		break;
	case EGloamCue::TraderBell:
		Track.Tone(GloamTones::Bell, 0.f, 0.90f, 659.f, 658.f, 0.7f, 0.001f, 4.f);
		Track.Tone(GloamTones::Bell, 0.20f, 1.00f, 659.f, 658.f, 0.5f, 0.001f, 4.f);
		break;
	case EGloamCue::HazardWarn:
		Track.Hiss(0.f, 0.80f, 700.f, 1900.f, 260.f, 0.8f, 0.25f, 0.6f);
		Track.Tone(GloamTones::Hollow, 0.f, 0.80f, 180.f, 330.f, 0.6f, 0.15f, 0.4f);
		break;
	case EGloamCue::HazardHit:
		Track.Thump(0.f, 72.f, 1.0f, 12.f);
		Track.Hiss(0.f, 0.40f, 3600.f, 500.f, 140.f, 1.1f, 0.001f, 11.f);
		break;
	case EGloamCue::DoorGrind:
		Track.Hiss(0.f, 1.50f, 380.f, 300.f, 60.f, 1.6f, 0.10f, 0.5f);
		Track.Band(0.05f, 1.40f, 260.f, 210.f, 7.f, 0.7f, 0.12f, 0.6f);
		Track.Grains(0.05f, 1.3f, 26, 240.f, 800.f, 0.22f, 40.f);
		Track.Thump(1.42f, 56.f, 1.1f, 9.f);
		break;
	case EGloamCue::WispChime:
		Track.Tone(GloamTones::Glass, 0.f, 0.90f, 784.f, 790.f, 0.5f, 0.02f, 4.f);
		Track.Tone(GloamTones::Glass, 0.14f, 0.90f, 1047.f, 1040.f, 0.35f, 0.02f, 4.5f);
		Track.Band(0.f, 0.8f, 1200.f, 1900.f, 9.f, 0.12f, 0.2f, 2.f);
		break;

	// ---- The Wickblade: thin steel, breath and small flames
	case EGloamCue::KnifeCut:
		Track.Band(0.f, 0.17f, 1500.f, 820.f, 2.2f, 0.9f, 0.014f, 15.f);
		Track.Tone(GloamTones::Brass, 0.01f, 0.15f, 830.f, 800.f, 0.20f, 0.0015f, 24.f);
		Track.Hiss(0.f, 0.03f, 3600.f, 1800.f, 600.f, 0.35f, 0.002f, 50.f);
		break;
	case EGloamCue::KnifeCross:
		Track.Band(0.f, 0.17f, 1600.f, 900.f, 2.2f, 0.8f, 0.012f, 16.f);
		Track.Band(0.075f, 0.22f, 1250.f, 640.f, 2.2f, 1.0f, 0.012f, 13.f);
		Track.Tone(GloamTones::Brass, 0.085f, 0.40f, 622.f, 610.f, 0.40f, 0.0015f, 11.f);
		Track.Thump(0.085f, 112.f, 0.5f, 24.f);
		break;
	case EGloamCue::Flicker:
		Track.Hiss(0.f, 0.24f, 600.f, 3000.f, 260.f, 1.0f, 0.06f, 11.f);
		Track.Tone(GloamTones::Hollow, 0.02f, 0.24f, 780.f, 330.f, 0.35f, 0.02f, 12.f);
		Track.Band(0.10f, 0.22f, 900.f, 420.f, 3.f, 0.5f, 0.02f, 13.f);
		break;
	case EGloamCue::LampSpin:
		Track.Band(0.f, 0.60f, 260.f, 760.f, 2.f, 1.1f, 0.14f, 2.6f);
		Track.Hiss(0.05f, 0.55f, 500.f, 1500.f, 140.f, 0.8f, 0.15f, 3.f);
		for (int32 Index = 0; Index < 6; ++Index) { Track.Tone(GloamTones::Brass, 0.04f + 0.085f * Index, 0.09f, Track.Random(700.f, 1050.f), 700.f, 0.16f, 0.0015f, 34.f); }
		break;
	case EGloamCue::KnifeThrow:
		Track.Band(0.f, 0.20f, 1900.f, 980.f, 3.f, 0.7f, 0.01f, 13.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.11f, 960.f, 940.f, 0.24f, 0.0012f, 30.f);
		Track.Thump(0.f, 150.f, 0.25f, 34.f);
		break;
	case EGloamCue::GutterOut:
		// A flame that is pinched out, and the dark after it.
		Track.Hiss(0.f, 0.50f, 2800.f, 320.f, 110.f, 1.1f, 0.006f, 7.f);
		Track.Tone(GloamTones::Hollow, 0.03f, 0.75f, 250.f, 88.f, 0.8f, 0.01f, 5.f);
		Track.Thump(0.02f, 58.f, 0.9f, 8.f);
		break;
	case EGloamCue::HookThrow:
		Track.Band(0.f, 0.26f, 520.f, 1150.f, 2.2f, 0.8f, 0.03f, 8.f);
		for (int32 Index = 0; Index < 7; ++Index) { Track.Tone(GloamTones::Brass, 0.03f * Index, 0.08f, Track.Random(820.f, 1300.f), 820.f, 0.18f, 0.0012f, 40.f); }
		Track.Tone(GloamTones::Wood, 0.24f, 0.18f, 300.f, 272.f, 0.6f, 0.0012f, 20.f);
		Track.Thump(0.24f, 108.f, 0.8f, 20.f);
		break;
	case EGloamCue::ThousandCuts:
		for (int32 Index = 0; Index < 13; ++Index)
		{
			const float At = 0.062f * Index + Track.Random(0.f, 0.02f);
			Track.Band(At, 0.12f, Track.Random(1300.f, 1900.f), 800.f, 2.4f, 0.45f + 0.02f * Index, 0.008f, 20.f);
			Track.Tone(GloamTones::Brass, At, 0.10f, Track.Random(700.f, 1150.f), 720.f, 0.12f, 0.0012f, 32.f);
		}
		Track.Tone(GloamTones::Brass, 0.86f, 0.55f, 466.f, 460.f, 0.5f, 0.0015f, 8.f);
		Track.Thump(0.86f, 84.f, 0.9f, 13.f);
		break;
	case EGloamCue::MarkSet:
		Track.Tone(GloamTones::Glass, 0.f, 0.40f, 740.f, 698.f, 0.6f, 0.002f, 10.f);
		Track.Tone(GloamTones::Hollow, 0.02f, 0.45f, 370.f, 349.f, 0.5f, 0.01f, 8.f);
		Track.Hiss(0.f, 0.10f, 2600.f, 1200.f, 500.f, 0.3f, 0.01f, 24.f);
		break;
	case EGloamCue::MarkBurst:
		Track.Thump(0.f, 74.f, 1.1f, 13.f);
		Track.Hiss(0.f, 0.32f, 4000.f, 480.f, 120.f, 1.0f, 0.0015f, 13.f);
		for (int32 Index = 0; Index < 5; ++Index) { Track.Tone(GloamTones::Glass, 0.02f + 0.035f * Index, 0.40f, 1100.f - 130.f * Index, 1060.f - 130.f * Index, 0.26f, 0.0012f, 11.f); }
		break;

	// ---- The Clockwright: rivets, ratchets, springs and steam
	case EGloamCue::RivetShot:
		Track.Thump(0.f, 138.f, 0.9f, 27.f);
		Track.Hiss(0.f, 0.06f, 3800.f, 1200.f, 300.f, 0.9f, 0.0012f, 38.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.14f, 520.f, 430.f, 0.45f, 0.0012f, 24.f);
		Track.Hiss(0.05f, 0.16f, 1800.f, 900.f, 500.f, 0.22f, 0.02f, 16.f);
		break;
	case EGloamCue::TurretShot:
		Track.Thump(0.f, 176.f, 0.7f, 34.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.11f, 700.f, 640.f, 0.40f, 0.0012f, 32.f);
		Track.Hiss(0.f, 0.05f, 3400.f, 1300.f, 400.f, 0.6f, 0.0012f, 44.f);
		break;
	case EGloamCue::MachineBuild:
		for (int32 Index = 0; Index < 6; ++Index)
		{
			Track.Tone(GloamTones::Wood, 0.062f * Index, 0.07f, 430.f + 34.f * Index, 420.f + 34.f * Index, 0.45f, 0.0012f, 46.f);
			Track.Tone(GloamTones::Brass, 0.062f * Index + 0.008f, 0.07f, 900.f, 880.f, 0.14f, 0.0012f, 44.f);
		}
		Track.Tone(GloamTones::Brass, 0.42f, 0.50f, 294.f, 288.f, 0.7f, 0.0012f, 9.f);
		Track.Thump(0.42f, 92.f, 0.9f, 16.f);
		Track.Hiss(0.46f, 0.30f, 1600.f, 700.f, 260.f, 0.35f, 0.03f, 9.f);
		break;
	case EGloamCue::MachineFold:
		for (int32 Index = 0; Index < 6; ++Index) { Track.Tone(GloamTones::Wood, 0.05f * Index, 0.07f, 600.f - 44.f * Index, 580.f - 44.f * Index, 0.42f, 0.0012f, 44.f); }
		Track.Hiss(0.10f, 0.55f, 2200.f, 600.f, 240.f, 0.7f, 0.04f, 6.f);
		Track.Tone(GloamTones::Brass, 0.32f, 0.30f, 262.f, 196.f, 0.5f, 0.0015f, 12.f);
		Track.Thump(0.34f, 82.f, 0.7f, 17.f);
		break;
	case EGloamCue::MouseBurst:
		Track.Tone(GloamTones::Hollow, 0.f, 0.07f, 1150.f, 1600.f, 0.28f, 0.004f, 20.f);
		Track.Thump(0.06f, 88.f, 1.1f, 15.f);
		Track.Hiss(0.06f, 0.24f, 3800.f, 520.f, 140.f, 1.0f, 0.0012f, 15.f);
		Track.Grains(0.07f, 0.35f, 12, 700.f, 2100.f, 0.20f, 44.f);
		break;
	case EGloamCue::CoilHum:
		Track.Throat(0.f, 0.95f, 98.f, 104.f, 98.f, 0.55f, 50.f, 0.10f, 420.f, 1250.f, 2300.f, 1.2f, 0.9f);
		Track.Band(0.f, 0.9f, 1500.f, 1900.f, 7.f, 0.30f, 0.20f, 2.f);
		for (int32 Index = 0; Index < 5; ++Index) { Track.Hiss(Track.Random(0.05f, 0.75f), 0.04f, 4200.f, 2200.f, 1000.f, 0.40f, 0.0012f, 50.f); }
		break;
	case EGloamCue::Overwind:
		for (int32 Index = 0; Index < 16; ++Index)
		{
			// The ratchet runs faster and faster.
			const float At = 0.95f * (1.f - (1.f - Index / 16.f) * (1.f - Index / 16.f) * 0.75f) - 0.23f;
			Track.Tone(GloamTones::Wood, At, 0.06f, 400.f + 26.f * Index, 390.f + 26.f * Index, 0.40f, 0.0012f, 52.f);
		}
		Track.Tone(GloamTones::Hollow, 0.f, 0.95f, 150.f, 440.f, 0.5f, 0.30f, 0.6f);
		Track.Tone(GloamTones::Brass, 0.80f, 0.70f, 440.f, 436.f, 0.6f, 0.002f, 6.f);
		Track.Thump(0.80f, 96.f, 0.7f, 14.f);
		break;
	case EGloamCue::EngineStomp:
		Track.Thump(0.f, 54.f, 1.3f, 8.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.55f, 139.f, 131.f, 0.5f, 0.0015f, 9.f);
		Track.Hiss(0.f, 0.14f, 2600.f, 500.f, 90.f, 0.8f, 0.0015f, 24.f);
		Track.Hiss(0.14f, 0.55f, 1800.f, 800.f, 300.f, 0.45f, 0.06f, 7.f);
		break;
	case EGloamCue::MagnetPull:
		Track.Tone(GloamTones::Hollow, 0.f, 1.25f, 70.f, 168.f, 0.9f, 0.45f, 0.4f);
		Track.Band(0.f, 1.25f, 300.f, 980.f, 7.f, 0.6f, 0.50f, 0.4f);
		for (int32 Index = 0; Index < 14; ++Index)
		{
			// Filings arrive one by one, then all at once.
			const float Share = Index / 14.f;
			Track.Tone(GloamTones::Brass, 1.2f * (1.f - (1.f - Share) * (1.f - Share)), 0.08f, Track.Random(700.f, 1500.f), 800.f, 0.10f + 0.10f * Share, 0.0012f, 38.f);
		}
		break;
	case EGloamCue::OrreryPass:
		Track.Band(0.f, 0.55f, 280.f, 520.f, 2.4f, 0.9f, 0.20f, 5.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.55f, 402.f, 378.f, 0.35f, 0.16f, 5.f);
		break;

	// ---- Lenses, sets, omens and contracts
	case EGloamCue::LensSet:
		Track.Tone(GloamTones::Glass, 0.05f, 0.55f, 1047.f, 1046.f, 0.5f, 0.002f, 8.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.14f, 523.f, 518.f, 0.5f, 0.0012f, 26.f);
		Track.Hiss(0.f, 0.05f, 2600.f, 1500.f, 600.f, 0.25f, 0.004f, 34.f);
		break;
	case EGloamCue::LensJoin:
		Track.Band(0.f, 0.60f, 700.f, 1700.f, 6.f, 0.45f, 0.25f, 3.f);
		Track.Tone(GloamTones::Glass, 0.f, 0.70f, 784.f, 784.f, 0.45f, 0.02f, 5.f);
		Track.Tone(GloamTones::Glass, 0.16f, 0.80f, 1047.f, 1047.f, 0.45f, 0.01f, 5.f);
		Track.Tone(GloamTones::Bell, 0.40f, 1.10f, 659.f, 659.f, 0.6f, 0.003f, 3.4f);
		break;
	case EGloamCue::SetComplete:
		Track.Tone(GloamTones::Bell, 0.f, 2.00f, 294.f, 294.f, 0.7f, 0.003f, 1.8f);
		Track.Tone(GloamTones::Bell, 0.11f, 1.90f, 392.f, 392.f, 0.6f, 0.003f, 1.9f);
		Track.Tone(GloamTones::Bell, 0.22f, 1.80f, 494.f, 494.f, 0.5f, 0.003f, 2.0f);
		Track.Tone(GloamTones::Bell, 0.33f, 1.70f, 587.f, 587.f, 0.5f, 0.003f, 2.0f);
		Track.Thump(0.33f, 73.f, 0.6f, 7.f);
		Track.Echo(0.21f, 0.22f);
		break;
	case EGloamCue::OmenToll:
		// Two bells that do not agree.
		Track.Tone(GloamTones::Bell, 0.f, 2.70f, 110.f, 109.6f, 1.f, 0.003f, 1.1f);
		Track.Tone(GloamTones::Bell, 0.05f, 2.50f, 233.f, 232.f, 0.40f, 0.003f, 1.5f);
		Track.Tone(GloamTones::Hollow, 0.3f, 2.20f, 58.f, 55.f, 0.6f, 0.60f, 0.9f);
		Track.Hiss(0.2f, 2.0f, 320.f, 700.f, 90.f, 0.5f, 0.70f, 1.0f);
		break;
	case EGloamCue::ContractDone:
		Track.Hiss(0.f, 0.12f, 2400.f, 1300.f, 500.f, 0.5f, 0.02f, 18.f);                // the paper
		Track.Thump(0.13f, 112.f, 1.0f, 20.f);                                            // the seal
		Track.Tone(GloamTones::Wood, 0.13f, 0.14f, 260.f, 250.f, 0.5f, 0.0012f, 26.f);
		Track.Tone(GloamTones::Bell, 0.30f, 1.40f, 440.f, 440.f, 0.6f, 0.003f, 2.6f);
		Track.Tone(GloamTones::Bell, 0.42f, 1.40f, 659.f, 659.f, 0.5f, 0.003f, 2.6f);
		break;
	case EGloamCue::LockOn:
		Track.Tone(GloamTones::Brass, 0.f, 0.07f, 880.f, 876.f, 0.6f, 0.0012f, 40.f);
		Track.Tone(GloamTones::Brass, 0.055f, 0.14f, 1175.f, 1170.f, 0.6f, 0.0012f, 26.f);
		break;
	case EGloamCue::LockOff:
		Track.Tone(GloamTones::Brass, 0.f, 0.07f, 1047.f, 1040.f, 0.5f, 0.0012f, 40.f);
		Track.Tone(GloamTones::Brass, 0.055f, 0.13f, 784.f, 776.f, 0.5f, 0.0012f, 28.f);
		break;

	// ---- The Mooring and the floors
	case EGloamCue::BellTravel:
		for (int32 Index = 0; Index < 14; ++Index) { Track.Tone(GloamTones::Brass, 0.11f * Index, 0.12f, Track.Random(420.f, 640.f), 430.f, 0.26f, 0.0012f, 30.f); }
		Track.Tone(GloamTones::Bell, 0.f, 2.60f, 165.f, 164.f, 0.8f, 0.003f, 1.2f);
		Track.Hiss(0.9f, 1.9f, 420.f, 1300.f, 110.f, 1.0f, 0.60f, 1.1f);
		for (int32 Index = 0; Index < 9; ++Index) { Track.Drop(1.3f + 0.12f * Index, Track.Random(180.f, 420.f), 0.30f); }
		break;
	case EGloamCue::StashOpen:
		Track.Tone(GloamTones::Brass, 0.f, 0.14f, 420.f, 410.f, 0.6f, 0.0012f, 26.f);
		Track.Throat(0.12f, 0.60f, 62.f, 96.f, 78.f, 0.85f, 26.f, 0.3f, 460.f, 1050.f, 1800.f, 1.3f, 0.7f);
		Track.Tone(GloamTones::Wood, 0.68f, 0.24f, 190.f, 178.f, 0.8f, 0.0012f, 17.f);
		Track.Thump(0.68f, 96.f, 0.7f, 18.f);
		break;
	case EGloamCue::CombatHeavy:
		Track.Thump(0.f, 58.f, 1.2f, 10.f);
		Track.Hiss(0.f, 0.18f, 2800.f, 380.f, 90.f, 1.0f, 0.0012f, 20.f);
		Track.Tone(GloamTones::Brass, 0.f, 0.34f, 158.f, 146.f, 0.5f, 0.0012f, 14.f);
		Track.Grains(0.02f, 0.20f, 6, 400.f, 1300.f, 0.14f, 44.f);
		break;
	case EGloamCue::EliteBurst:
		// Slow and bright: it gathers, opens and rings on.
		Track.Band(0.f, 0.45f, 420.f, 1500.f, 5.f, 0.6f, 0.30f, 0.6f);
		Track.Thump(0.34f, 52.f, 1.2f, 6.f);
		Track.Hiss(0.34f, 0.90f, 3000.f, 420.f, 90.f, 0.9f, 0.004f, 5.f);
		Track.Tone(GloamTones::Bell, 0.34f, 1.90f, 392.f, 391.f, 0.55f, 0.004f, 2.2f);
		Track.Tone(GloamTones::Glass, 0.40f, 1.60f, 784.f, 783.f, 0.30f, 0.03f, 2.8f);
		break;
	case EGloamCue::Lever:
		Track.Tone(GloamTones::Brass, 0.f, 0.20f, 246.f, 238.f, 0.6f, 0.0012f, 20.f);
		for (int32 Index = 0; Index < 4; ++Index) { Track.Tone(GloamTones::Wood, 0.04f + 0.04f * Index, 0.06f, 480.f, 470.f, 0.28f, 0.0012f, 50.f); }
		Track.Thump(0.22f, 88.f, 1.0f, 17.f);
		Track.Tone(GloamTones::Brass, 0.22f, 0.36f, 174.f, 170.f, 0.5f, 0.0012f, 12.f);
		break;
	case EGloamCue::BarrelRoll:
		Track.Band(0.f, 1.30f, 190.f, 160.f, 1.6f, 1.2f, 0.12f, 0.8f);
		for (int32 Index = 0; Index < 8; ++Index)
		{
			Track.Tone(GloamTones::Wood, 0.04f + 0.155f * Index + Track.Random(0.f, 0.02f), 0.12f, Track.Random(130.f, 180.f), 140.f, 0.45f, 0.002f, 24.f);
			Track.Thump(0.04f + 0.155f * Index, 78.f, 0.45f, 22.f);
		}
		break;
	case EGloamCue::ChandelierFall:
		Track.Tone(GloamTones::Brass, 0.f, 0.20f, 620.f, 420.f, 0.6f, 0.0012f, 18.f);           // the chain lets go
		Track.Hiss(0.05f, 0.50f, 420.f, 1700.f, 120.f, 0.7f, 0.30f, 1.f);
		Track.Thump(0.55f, 50.f, 1.4f, 7.f);
		Track.Tone(GloamTones::Brass, 0.55f, 1.20f, 131.f, 127.f, 0.6f, 0.0012f, 5.f);
		Track.Hiss(0.55f, 0.35f, 4200.f, 600.f, 120.f, 1.0f, 0.0012f, 12.f);
		for (int32 Index = 0; Index < 14; ++Index)
		{
			const float Hz = Track.Random(620.f, 1900.f);
			Track.Tone(GloamTones::Glass, 0.56f + Track.Random(0.f, 0.55f), 0.45f, Hz, Hz * 0.98f, 0.20f, 0.0012f, 12.f);
		}
		break;
	case EGloamCue::IceCrack:
		Track.Hiss(0.f, 0.04f, 4200.f, 1800.f, 600.f, 0.9f, 0.0012f, 50.f);
		Track.Band(0.f, 0.32f, 1900.f, 420.f, 9.f, 0.9f, 0.002f, 12.f);
		Track.Band(0.06f, 0.34f, 1400.f, 300.f, 9.f, 0.7f, 0.002f, 10.f);
		Track.Grains(0.02f, 0.40f, 16, 900.f, 2600.f, 0.20f, 46.f);
		Track.Thump(0.f, 96.f, 0.8f, 17.f);
		break;
	case EGloamCue::PageRustle:
		for (int32 Index = 0; Index < 4; ++Index) { Track.Hiss(0.085f * Index + Track.Random(0.f, 0.03f), 0.13f, 2900.f, 1400.f, 480.f, Track.Random(0.4f, 0.9f), 0.03f, 13.f); }
		Track.Band(0.05f, 0.30f, 700.f, 460.f, 2.f, 0.22f, 0.05f, 9.f);
		break;
	case EGloamCue::BossRoar:
		Track.Throat(0.f, 2.10f, 66.f, 104.f, 44.f, 0.55f, 16.f, 0.25f, 380.f, 860.f, 1900.f, 1.8f, 1.f);
		Track.Throat(0.04f, 2.00f, 33.f, 52.f, 22.f, 0.40f, 11.f, 0.25f, 240.f, 560.f, 1300.f, 1.7f, 0.9f);
		Track.Hiss(0.f, 1.80f, 700.f, 1500.f, 120.f, 0.5f, 0.35f, 1.2f);
		Track.Thump(0.f, 48.f, 1.0f, 4.f);
		break;

	default:
		PlayLater(Track, Which);                     // round five, GloamCues5.cpp
		break;
	}

	const bool bGrand = (Later && Later->bGrand) || Which == EGloamCue::BossWake || Which == EGloamCue::BossFall || Which == EGloamCue::BellSlam || Which == EGloamCue::DeepToll || Which == EGloamCue::FaultLine
		|| Which == EGloamCue::LodestarLand || Which == EGloamCue::EliteFall || Which == EGloamCue::HeroFall || Which == EGloamCue::Descend || Which == EGloamCue::DoorGrind || Which == EGloamCue::Bell
		|| Which == EGloamCue::OmenToll || Which == EGloamCue::BellTravel || Which == EGloamCue::EliteBurst || Which == EGloamCue::ChandelierFall || Which == EGloamCue::BossRoar;
	if (bGrand) { Track.Space(0.067f, 0.62f, 0.45f, 0.5f); }
	Track.Tame(bGrand ? 6000.f : 8000.f);
	Track.Trim();
	return Track.Finish(0.85f, 9.f);                 // full height; the bank evens out how loud they feel
}
// </synth>

TArray<int16> GloamSynth::BakeLoop(EGloamLoop Which)
{
	const int32 Place = Which == EGloamLoop::Title ? TitlePlace : Which == EGloamLoop::UpperFloors ? 0 : Which == EGloamLoop::LowerFloors ? 2 : 4;
	const TArray<int16> Both = BakeMusic(Place, EGloamLayer::Pulse);
	TArray<int16> One;
	One.SetNumUninitialized(Both.Num() / 2);
	for (int32 Index = 0; Index < One.Num(); ++Index)
	{
		One[Index] = Both[Index * 2];
	}
	return One;
}

// ---------------------------------------------------------------- Bank

namespace GloamSoundBankLocal
{
	constexpr int32 Cues = GloamCount<EGloamCue>();
	constexpr int32 Kinds = GloamCount<EGloamFoeKind>();
	constexpr int32 Sayings = GloamCount<EGloamVoice>();
	constexpr int32 Surfaces = GloamCount<EGloamSurface>();
	constexpr int32 Fars = GloamCount<EGloamFar>();
	constexpr int32 Layers = GloamCount<EGloamLayer>();
	constexpr int32 Folk = GloamCount<EGloamFolk>();
	using GloamSynth::MusicPlaces;

	// Where each family of sounds begins in the list of waves.
	constexpr int32 FirstVoice = Cues * GloamSynth::MostVariants;
	constexpr int32 FirstStep = FirstVoice + Kinds * Sayings * GloamSynth::VoiceVariants;
	constexpr int32 FirstFar = FirstStep + Surfaces * 2 * GloamSynth::StepVariants;
	constexpr int32 FirstMurmur = FirstFar + Fars * GloamSynth::FarVariants;
	constexpr int32 WaveCount = FirstMurmur + Folk * GloamSynth::MurmurVariants;

	// The same for "what was played last", which has one entry per set of variants.
	constexpr int32 VoiceFamily = Cues;
	constexpr int32 StepFamily = VoiceFamily + Kinds * Sayings;
	constexpr int32 FarFamily = StepFamily + Surfaces * 2;
	constexpr int32 MurmurFamily = FarFamily + Fars;
	constexpr int32 FamilyCount = MurmurFamily + Folk;

	// And for how many of a sort may play at once.
	constexpr int32 StepLimitAt = Cues + Kinds;
	constexpr int32 MurmurLimitAt = StepLimitAt + 1;
	constexpr int32 LimitCount = MurmurLimitAt + 1;

	constexpr int32 MostWorkers = 4;
	constexpr int32 WavesPerCollect = 10;
	constexpr int32 PlacesKept = 2;              // the music of the last two places stays in memory
	constexpr int32 Phrases = static_cast<int32>(EGloamPhrase::Count);
	constexpr double HumsForget = 240.0;         // seconds after which a loop nobody asked for goes

	struct FJob
	{
		int32 Wave = INDEX_NONE;                 // index into Waves, or
		int32 Music = INDEX_NONE;                // index into MusicWaves, or
		int32 Hum = INDEX_NONE;                  // EGloamHum, or
		int32 Phrase = INDEX_NONE;               // EGloamPhrase of this place and this floor number
		int32 Place = 0;
		int32 Seed = 0;
		int32 Floor = 0;
		uint32 Version = 0;
	};

	struct FBaked
	{
		FJob Job;
		TArray<int16> Samples;
		int32 Rate = 48000;
		float Level = 1.f;
	};

	// Evens out how loud the short sounds feel: the loudest tenth of a second counts, not the highest point.
	float EvenLevel(const TArray<int16>& Samples, int32 Rate)
	{
		const int32 Window = FMath::Max(1, Rate / 10);
		double Sum = 0.0;
		double Fullest = 0.0;
		for (int32 Index = 0; Index < Samples.Num(); ++Index)
		{
			const double Value = Samples[Index] / 32768.0;
			Sum += Value * Value;
			if ((Index + 1) % Window == 0 || Index + 1 == Samples.Num())
			{
				Fullest = FMath::Max(Fullest, Sum / Window);
				Sum = 0.0;
			}
		}
		return Fullest > 0.0 ? static_cast<float>(FMath::Clamp(0.24 / FMath::Sqrt(Fullest), 0.3, 1.0)) : 1.f;
	}

	FBaked Bake(const FJob& Job)
	{
		FBaked Out;
		Out.Job = Job;
		if (Job.Hum != INDEX_NONE)
		{
			const EGloamHum Which = static_cast<EGloamHum>(Job.Hum);
			Out.Rate = GloamSynth::HumRate(Which);
			Out.Samples = GloamSynth::BakeHum(Which);
			Out.Level = GloamSynth::HumLoudness(Which);
		}
		else if (Job.Phrase != INDEX_NONE)
		{
			Out.Rate = GloamSynth::MusicRate;
			Out.Samples = GloamSynth::BakePhrase(Job.Place, static_cast<EGloamPhrase>(Job.Phrase), Job.Seed);
		}
		else if (Job.Music != INDEX_NONE)
		{
			Out.Rate = GloamSynth::MusicRate;
			const EGloamLayer Layer = static_cast<EGloamLayer>(Job.Music % Layers);
			Out.Samples = Job.Place < GloamSynth::TitlePlace
				? GloamScore::Render(GloamScore::Write(Job.Place, Job.Floor, Job.Seed), Layer)
				: GloamSynth::BakeMusic(Job.Place, Layer);
		}
		else if (Job.Wave >= FirstMurmur)
		{
			const int32 Spot = Job.Wave - FirstMurmur;
			Out.Rate = GloamSynth::VoiceRate;
			Out.Samples = GloamSynth::BakeMurmur(static_cast<EGloamFolk>(Spot / GloamSynth::MurmurVariants), Spot % GloamSynth::MurmurVariants);
		}
		else if (Job.Wave >= FirstFar)
		{
			const int32 Spot = Job.Wave - FirstFar;
			Out.Rate = GloamSynth::FarRate;
			Out.Samples = GloamSynth::BakeFar(static_cast<EGloamFar>(Spot / GloamSynth::FarVariants), Spot % GloamSynth::FarVariants);
		}
		else if (Job.Wave >= FirstStep)
		{
			const int32 Spot = Job.Wave - FirstStep;
			const int32 Set = Spot / GloamSynth::StepVariants;
			Out.Rate = GloamSynth::VoiceRate;
			Out.Samples = GloamSynth::BakeStep(static_cast<EGloamSurface>(Set / 2), Set % 2 == 1, Spot % GloamSynth::StepVariants);
		}
		else if (Job.Wave >= FirstVoice)
		{
			const int32 Spot = Job.Wave - FirstVoice;
			const int32 Set = Spot / GloamSynth::VoiceVariants;
			Out.Rate = GloamSynth::VoiceRate;
			Out.Samples = GloamSynth::BakeVoice(static_cast<EGloamFoeKind>(Set / Sayings), static_cast<EGloamVoice>(Set % Sayings), Spot % GloamSynth::VoiceVariants);
		}
		else
		{
			const EGloamCue Which = static_cast<EGloamCue>(Job.Wave / GloamSynth::MostVariants);
			Out.Rate = GloamSynth::RateOf(Which);
			Out.Samples = GloamSynth::BakeCue(Which, Job.Wave % GloamSynth::MostVariants);
			Out.Level = EvenLevel(Out.Samples, Out.Rate);
		}
		return Out;
	}
}

// Shared with the workers, so it may outlive the bank for a moment.
struct FGloamBakery
{
	TArray<GloamSoundBankLocal::FJob> Jobs;                              // fixed once the workers run
	std::atomic<int32> NextJob{ 0 };
	TQueue<GloamSoundBankLocal::FJob, EQueueMode::Spsc> MusicJobs;       // asked for later; read by the one music worker only
	TQueue<GloamSoundBankLocal::FBaked, EQueueMode::Mpsc> Ready;
	TQueue<GloamSoundBankLocal::FBaked, EQueueMode::Mpsc> Live;

	// Give one out of three handoffs to the current floor. The other two
	// keep UI and combat effects loading, even across rapid scene changes.
	// Reuse every slot if only one queue has work. The per-frame cap stands.
	bool Take(int32 Slot, GloamSoundBankLocal::FBaked& Out)
	{
		return Slot % 3 == 0 ? (Live.Dequeue(Out) || Ready.Dequeue(Out))
			: (Ready.Dequeue(Out) || Live.Dequeue(Out));
	}
	TQueue<GloamSoundBankLocal::FJob, EQueueMode::Spsc> HumJobs;         // the same for loops and short tunes, so neither waits for the music
	std::atomic<uint32> MusicVersion[GloamSynth::MusicPlaces]{};
	std::atomic<bool> bMusicBusy{ false };
	std::atomic<bool> bHumBusy{ false };
	std::atomic<bool> bStop{ false };
};

UGloamSoundBank* UGloamSoundBank::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UGloamSoundBank>() : nullptr;
}

void UGloamSoundBank::Initialize(FSubsystemCollectionBase& Collection)
{
	using namespace GloamSoundBankLocal;

	Super::Initialize(Collection);

	Waves.SetNum(WaveCount);
	MusicWaves.SetNum(MusicPlaces * Layers);
	MusicKeys.Init(0ull, MusicPlaces);
	HumWaves.SetNum(GloamHums::Num);
	HumAsked.Init(-1.0, GloamHums::Num);
	PhraseWaves.SetNum(Phrases);
	Limits.SetNum(LimitCount);
	LastPlayed.Init(-1.0, FamilyCount);
	LastVariant.Init(0, FamilyCount);
	if (!FApp::CanEverRenderAudio())
	{
		return;
	}

	Falloff = NewObject<USoundAttenuation>(this);
	Falloff->Attenuation.bAttenuate = true;
	Falloff->Attenuation.bSpatialize = true;
	Falloff->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
	Falloff->Attenuation.AttenuationShapeExtents = FVector(700.0, 0.0, 0.0);
	Falloff->Attenuation.FalloffDistance = 2400.f;
	// What is further away has more of the room in it.
	Falloff->Attenuation.bEnableReverbSend = true;
	Falloff->Attenuation.ReverbSendMethod = EReverbSendMethod::Linear;
	Falloff->Attenuation.ReverbWetLevelMin = 0.12f;
	Falloff->Attenuation.ReverbWetLevelMax = 0.55f;
	Falloff->Attenuation.ReverbDistanceMin = 700.f;
	Falloff->Attenuation.ReverbDistanceMax = 3000.f;

	WideFalloff = NewObject<USoundAttenuation>(this);
	WideFalloff->Attenuation = Falloff->Attenuation;
	WideFalloff->Attenuation.AttenuationShapeExtents = FVector(1400.0, 0.0, 0.0);
	WideFalloff->Attenuation.FalloffDistance = 4200.f;

	Whereabouts = NewObject<USoundAttenuation>(this);
	Whereabouts->Attenuation = Falloff->Attenuation;
	Whereabouts->Attenuation.bAttenuate = false;

	Bakery = MakeShared<FGloamBakery, ESPMode::ThreadSafe>();
	Bakery->Jobs.Reserve(WaveCount);
	const auto Add = [this](int32 Wave)
	{
		FJob& Job = Bakery->Jobs.AddDefaulted_GetRef();
		Job.Wave = Wave;
	};
	// What is heard first is made first: the menu, then one variant of everything, then the rest.
	for (const EGloamCue Early : { EGloamCue::UiMove, EGloamCue::UiAccept, EGloamCue::UiBack, EGloamCue::Denied, EGloamCue::UiEquip })
	{
		Add(GloamIndex(Early) * GloamSynth::MostVariants);
	}
	for (int32 Variant = 0; Variant < GloamSynth::MostVariants; ++Variant)
	{
		for (int32 Cue = 0; Cue < Cues; ++Cue)
		{
			const EGloamCue Which = static_cast<EGloamCue>(Cue);
			const bool bDone = Variant == 0 && (Which == EGloamCue::UiMove || Which == EGloamCue::UiAccept || Which == EGloamCue::UiBack || Which == EGloamCue::Denied || Which == EGloamCue::UiEquip);
			if (!bDone && Variant < GloamSynth::Variants(Which)) { Add(Cue * GloamSynth::MostVariants + Variant); }
		}
		for (int32 Set = 0; Set < Surfaces * 2; ++Set) { Add(FirstStep + Set * GloamSynth::StepVariants + Variant); }
		for (int32 Set = 0; Variant < GloamSynth::VoiceVariants && Set < Kinds * Sayings; ++Set) { Add(FirstVoice + Set * GloamSynth::VoiceVariants + Variant); }
		for (int32 Set = 0; Variant < GloamSynth::FarVariants && Set < Fars; ++Set) { Add(FirstFar + Set * GloamSynth::FarVariants + Variant); }
		for (int32 Set = 0; Variant < GloamSynth::MurmurVariants && Set < Folk; ++Set) { Add(FirstMurmur + Set * GloamSynth::MurmurVariants + Variant); }
	}
	static_assert(GloamSynth::StepVariants <= GloamSynth::MostVariants && GloamSynth::MurmurVariants <= GloamSynth::MostVariants, "the loop above makes one of each per round");

	Began = FPlatformTime::Seconds();
	Launch(FMath::Clamp(FPlatformMisc::NumberOfCores() / 3, 1, MostWorkers));
}

void UGloamSoundBank::Launch(int32 Workers)
{
	for (int32 Worker = 0; Worker < Workers; ++Worker)
	{
		BakeTasks.Add(UE::Tasks::Launch(TEXT("GloamBakeSound"), [Work = Bakery]()
		{
			while (!Work->bStop)
			{
				const int32 Mine = Work->NextJob.fetch_add(1);
				if (Mine >= Work->Jobs.Num()) { return; }
				Work->Ready.Enqueue(GloamSoundBankLocal::Bake(Work->Jobs[Mine]));
			}
		}, UE::Tasks::ETaskPriority::BackgroundLow));
	}
}

void UGloamSoundBank::Deinitialize()
{
	if (Bakery)
	{
		Bakery->bStop = true;                    // each worker finishes the sound it is on
		UE::Tasks::Wait(BakeTasks);
		BakeTasks.Reset();
		Bakery.Reset();
	}
	Super::Deinitialize();
}

void UGloamSoundBank::WantMusic(int32 Place, int32 Floor, int32 Seed)
{
	using namespace GloamSoundBankLocal;

	if (!Bakery || Place < 0 || Place >= MusicPlaces) { return; }
	const uint64 Key = GloamScore::Key(Place, Floor, Seed);

	// Audio components still hold their waves during a crossfade. Releasing the
	// bank's reference here is safe. Invalidate unfinished jobs for this slot too.
	const auto Forget = [this](int32 Old)
	{
		++Bakery->MusicVersion[Old];
		for (int32 Layer = 0; Layer < GloamSoundBankLocal::Layers; ++Layer)
		{
			const int32 Slot = Old * GloamSoundBankLocal::Layers + Layer;
			if (const USoundWavePCMBuffer* Wave = MusicWaves[Slot]) { Bytes -= Wave->GetPCMData().Num() * sizeof(int16); }
			MusicWaves[Slot] = nullptr;
		}
	};
	if (Places.Remove(Place) > 0)
	{
		Places.Add(Place);
		if (MusicKeys[Place] == Key) { return; }
		Forget(Place);
	}
	else
	{
		Places.Add(Place);
		while (Places.Num() > PlacesKept)
		{
			Forget(Places[0]);
			Places.RemoveAt(0);
		}
	}
	MusicKeys[Place] = Key;
	const int32 Wanted = Place >= GloamSynth::TitlePlace ? static_cast<int32>(EGloamLayer::Pulse) : Layers;
	for (int32 Layer = 0; Layer < Wanted; ++Layer)
	{
		FJob Job;
		Job.Music = Place * Layers + Layer;
		Job.Place = Place;
		Job.Floor = Floor;
		Job.Seed = Seed;
		Job.Version = Bakery->MusicVersion[Place].load();
		Bakery->MusicJobs.Enqueue(Job);
	}
}

bool UGloamSoundBank::MusicReady(int32 Place, uint64 Key) const
{
	if (!Places.Contains(Place) || MusicKeys[Place] != Key) { return false; }
	const int32 Wanted = Place >= GloamSynth::TitlePlace ? GloamIndex(EGloamLayer::Pulse) : GloamCount<EGloamLayer>();
	for (int32 I = 0; I < Wanted; ++I)
	{
		if (!PickMusic(Place, static_cast<EGloamLayer>(I))) { return false; }
	}
	return true;
}

void UGloamSoundBank::Collect()
{
	using namespace GloamSoundBankLocal;

	if (!Bakery)
	{
		return;
	}
	// One worker at a time looks after the music.
	if (!Bakery->MusicJobs.IsEmpty() && !Bakery->bMusicBusy)
	{
		Bakery->bMusicBusy = true;
		BakeTasks.RemoveAll([](const UE::Tasks::FTask& Task) { return Task.IsCompleted(); });
		BakeTasks.Add(UE::Tasks::Launch(TEXT("GloamBakeMusic"), [Work = Bakery]()
		{
			FJob Job;
			while (!Work->bStop && Work->MusicJobs.Dequeue(Job))
			{
				// A quick series of descents should not queue minutes of obsolete arrangements.
				if (Work->MusicVersion[Job.Place].load() == Job.Version) { Work->Live.Enqueue(Bake(Job)); }
			}
			Work->bMusicBusy = false;
		}, UE::Tasks::ETaskPriority::BackgroundNormal));
	}
	if (!Bakery->HumJobs.IsEmpty() && !Bakery->bHumBusy)
	{
		Bakery->bHumBusy = true;
		BakeTasks.RemoveAll([](const UE::Tasks::FTask& Task) { return Task.IsCompleted(); });
		BakeTasks.Add(UE::Tasks::Launch(TEXT("GloamBakeHums"), [Work = Bakery]()
		{
			FJob Job;
			while (!Work->bStop && Work->HumJobs.Dequeue(Job))
			{
				Work->Live.Enqueue(Bake(Job));
			}
			Work->bHumBusy = false;
		}, UE::Tasks::ETaskPriority::BackgroundNormal));
	}

	FBaked Baked;
	for (int32 Count = 0; Count < WavesPerCollect && Bakery->Take(Count, Baked); ++Count)
	{
		if (Baked.Job.Hum != INDEX_NONE || Baked.Job.Phrase != INDEX_NONE)
		{
			TakeLater(Baked);
			Baked = FBaked();
			continue;
		}
		const bool bMusic = Baked.Job.Music != INDEX_NONE;
		if (!bMusic)
		{
			++Collected;
			if (Collected == Bakery->Jobs.Num()) { Finished = FPlatformTime::Seconds(); }
		}
		if (bMusic && (!Places.Contains(Baked.Job.Place) || Bakery->MusicVersion[Baked.Job.Place].load() != Baked.Job.Version))
		{
			continue;                            // the hero has moved on since
		}
		USoundWavePCMBuffer* Wave = NewObject<USoundWavePCMBuffer>(this);
		Bytes += Baked.Samples.Num() * sizeof(int16);
		Wave->SetPCMData(MoveTemp(Baked.Samples), bMusic ? 2 : 1, Baked.Rate);
		Wave->Volume = Baked.Level;
		if (bMusic)
		{
			Wave->bLooping = true;
			Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;     // survives a volume of zero
			MusicWaves[Baked.Job.Music] = Wave;
		}
		else
		{
			Waves[Baked.Job.Wave] = Wave;
		}
		Baked = FBaked();
	}
}

// A loop or a short tune of round five.
void UGloamSoundBank::TakeLater(GloamSoundBankLocal::FBaked& Baked)
{
	using namespace GloamSoundBankLocal;

	const bool bHum = Baked.Job.Hum != INDEX_NONE;
	if (bHum ? !HumAsked.IsValidIndex(Baked.Job.Hum) || HumAsked[Baked.Job.Hum] < 0.0 : Baked.Job.Place != PhrasePlace || Baked.Job.Seed != PhraseSeed)
	{
		return;                                  // nobody waits for it any more
	}
	USoundWavePCMBuffer* Wave = NewObject<USoundWavePCMBuffer>(this);
	Bytes += Baked.Samples.Num() * sizeof(int16);
	Wave->SetPCMData(MoveTemp(Baked.Samples), bHum && GloamSynth::IsWide(static_cast<EGloamHum>(Baked.Job.Hum)) ? 2 : 1, Baked.Rate);
	Wave->Volume = Baked.Level;
	if (bHum)
	{
		Wave->bLooping = true;
		Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
		HumWaves[Baked.Job.Hum] = Wave;
	}
	else
	{
		PhraseWaves[Baked.Job.Phrase] = Wave;
	}
}

USoundWavePCMBuffer* UGloamSoundBank::PickHum(EGloamHum Which)
{
	using namespace GloamSoundBankLocal;

	const int32 Row = static_cast<int32>(Which);
	if (!Bakery || !HumWaves.IsValidIndex(Row))
	{
		return nullptr;
	}
	const double Now = FPlatformTime::Seconds();
	if (HumAsked[Row] < 0.0)
	{
		for (int32 Old = 0; Old < HumWaves.Num(); ++Old)
		{
			if (!HumWaves[Old] || Now - HumAsked[Old] < HumsForget) { continue; }
			Bytes -= HumWaves[Old]->GetPCMData().Num() * sizeof(int16);
			HumWaves[Old] = nullptr;             // whoever still plays it keeps it until it has faded
			HumAsked[Old] = -1.0;
		}
		FJob Job;
		Job.Hum = Row;
		Bakery->HumJobs.Enqueue(Job);
	}
	HumAsked[Row] = Now;
	if (!HumWaves[Row]) { Collect(); }
	return HumWaves[Row];
}

void UGloamSoundBank::WantPhrases(int32 Place, int32 Seed)
{
	using namespace GloamSoundBankLocal;

	if (!Bakery || Place < 0 || Place >= MusicPlaces || (Place == PhrasePlace && Seed == PhraseSeed))
	{
		return;
	}
	PhrasePlace = Place;
	PhraseSeed = Seed;
	for (int32 Index = 0; Index < Phrases; ++Index)
	{
		if (PhraseWaves[Index]) { Bytes -= PhraseWaves[Index]->GetPCMData().Num() * sizeof(int16); }
		PhraseWaves[Index] = nullptr;
		FJob Job;
		Job.Phrase = Index;
		Job.Place = Place;
		Job.Seed = Seed;
		Bakery->HumJobs.Enqueue(Job);
	}
}

USoundWavePCMBuffer* UGloamSoundBank::PickPhrase(EGloamPhrase Which) const
{
	const int32 Index = static_cast<int32>(Which);
	return PhraseWaves.IsValidIndex(Index) ? PhraseWaves[Index].Get() : nullptr;
}

USoundWavePCMBuffer* UGloamSoundBank::PickFrom(int32 Family, int32 First, int32 Count, double Guard)
{
	if (!LastPlayed.IsValidIndex(Family) || !Waves.IsValidIndex(First) || Count < 1)
	{
		return nullptr;
	}
	Collect();

	// Many foes struck in one frame would stack one sound into a single loud smack.
	const double Now = FPlatformTime::Seconds();
	if (Now - LastPlayed[Family] < Guard)
	{
		return nullptr;
	}
	int32 Variant = Count > 1 ? (LastVariant[Family] + 1 + FMath::RandHelper(Count - 1)) % Count : 0;
	if (!Waves[First + Variant])
	{
		Variant = 0;                             // still being made; the first one is ready long before the others
	}
	USoundWavePCMBuffer* Wave = Waves[First + Variant];
	if (Wave)
	{
		LastPlayed[Family] = Now;
		LastVariant[Family] = Variant;
	}
	return Wave;
}

USoundWavePCMBuffer* UGloamSoundBank::PickCue(EGloamCue Which)
{
	const int32 Cue = GloamIndex(Which);
	return Cue < GloamSoundBankLocal::Cues ? PickFrom(Cue, Cue * GloamSynth::MostVariants, GloamSynth::Variants(Which), 0.035) : nullptr;
}

USoundWavePCMBuffer* UGloamSoundBank::PickVoice(EGloamFoeKind Who, EGloamVoice What)
{
	using namespace GloamSoundBankLocal;

	if (GloamIndex(Who) >= Kinds || GloamIndex(What) >= Sayings)
	{
		return nullptr;
	}
	// A crowd is a few throats, not twenty at once. Falls and alarms always get through.
	const double Now = FPlatformTime::Seconds();
	const bool bMatters = What == EGloamVoice::Fall || What == EGloamVoice::Alert || GloamSynth::VoiceReach(Who) > 0.9f;
	if (!bMatters && Now - LastVoice < 0.07)
	{
		return nullptr;
	}
	const int32 Set = GloamIndex(Who) * Sayings + GloamIndex(What);
	USoundWavePCMBuffer* Wave = PickFrom(VoiceFamily + Set, FirstVoice + Set * GloamSynth::VoiceVariants, GloamSynth::VoiceVariants, What == EGloamVoice::Idle ? 0.9 : 0.12);
	if (Wave)
	{
		LastVoice = Now;
	}
	return Wave;
}

USoundWavePCMBuffer* UGloamSoundBank::PickStep(EGloamSurface Surface, bool bHeavy)
{
	using namespace GloamSoundBankLocal;

	if (GloamIndex(Surface) >= Surfaces)
	{
		return nullptr;
	}
	const int32 Set = GloamIndex(Surface) * 2 + (bHeavy ? 1 : 0);
	return PickFrom(StepFamily + Set, FirstStep + Set * GloamSynth::StepVariants, GloamSynth::StepVariants, 0.045);
}

USoundWavePCMBuffer* UGloamSoundBank::PickFar(int32 Place)
{
	using namespace GloamSoundBankLocal;

	const int32 Which = static_cast<int32>(GloamSynth::FarFor(Place, FMath::RandHelper(GloamSynth::FarPerBiome)));
	return PickFrom(FarFamily + Which, FirstFar + Which * GloamSynth::FarVariants, GloamSynth::FarVariants, 12.0);
}

USoundWavePCMBuffer* UGloamSoundBank::PickFar(EGloamFar Which)
{
	using namespace GloamSoundBankLocal;

	const int32 Row = static_cast<int32>(Which);
	return Row < Fars ? PickFrom(FarFamily + Row, FirstFar + Row * GloamSynth::FarVariants, GloamSynth::FarVariants, 7.0) : nullptr;
}

USoundWavePCMBuffer* UGloamSoundBank::PickMurmur(EGloamFolk Who)
{
	using namespace GloamSoundBankLocal;

	const int32 Row = GloamIndex(Who);
	return Row < Folk ? PickFrom(MurmurFamily + Row, FirstMurmur + Row * GloamSynth::MurmurVariants, GloamSynth::MurmurVariants, 0.25) : nullptr;
}

USoundWavePCMBuffer* UGloamSoundBank::PickMusic(int32 Place, EGloamLayer Layer) const
{
	const int32 Index = Place * GloamSoundBankLocal::Layers + static_cast<int32>(Layer);
	return Place >= 0 && MusicWaves.IsValidIndex(Index) ? MusicWaves[Index].Get() : nullptr;
}

USoundConcurrency* UGloamSoundBank::MakeLimit(int32 Most)
{
	USoundConcurrency* Limit = NewObject<USoundConcurrency>(this);
	Limit->Concurrency.MaxCount = Most;
	Limit->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
	Limit->Concurrency.VoiceStealReleaseTime = 0.04f;
	return Limit;
}

USoundConcurrency* UGloamSoundBank::LimitFor(EGloamCue Which)
{
	const int32 Cue = GloamIndex(Which);
	if (Cue >= GloamSoundBankLocal::Cues || !Limits.IsValidIndex(Cue))
	{
		return nullptr;
	}
	if (!Limits[Cue])
	{
		const bool bCommon = Which == EGloamCue::Hit || Which == EGloamCue::Crit || Which == EGloamCue::FoeFall || Which == EGloamCue::DartCast || Which == EGloamCue::MaulHit
			|| Which == EGloamCue::KnifeCut || Which == EGloamCue::RivetShot || Which == EGloamCue::TurretShot
			|| (Which >= EGloamCue::HitFlesh && Which <= EGloamCue::HitPaper);
		Limits[Cue] = MakeLimit(bCommon ? 5 : 3);
	}
	return Limits[Cue];
}

USoundConcurrency* UGloamSoundBank::VoiceLimit(EGloamFoeKind Who)
{
	const int32 Index = GloamSoundBankLocal::Cues + GloamIndex(Who);
	if (GloamIndex(Who) >= GloamSoundBankLocal::Kinds || !Limits.IsValidIndex(Index))
	{
		return nullptr;
	}
	if (!Limits[Index])
	{
		Limits[Index] = MakeLimit(3);
	}
	return Limits[Index];
}

USoundConcurrency* UGloamSoundBank::StepLimit()
{
	using namespace GloamSoundBankLocal;

	if (!Limits.IsValidIndex(StepLimitAt))
	{
		return nullptr;
	}
	if (!Limits[StepLimitAt])
	{
		Limits[StepLimitAt] = MakeLimit(8);
	}
	return Limits[StepLimitAt];
}

USoundConcurrency* UGloamSoundBank::MurmurLimit()
{
	using namespace GloamSoundBankLocal;

	if (!Limits.IsValidIndex(MurmurLimitAt))
	{
		return nullptr;
	}
	if (!Limits[MurmurLimitAt])
	{
		Limits[MurmurLimitAt] = MakeLimit(1);
	}
	return Limits[MurmurLimitAt];
}

FString UGloamSoundBank::Report() const
{
	const int32 All = Bakery ? Bakery->Jobs.Num() : 0;
	int32 Songs = 0;
	for (const TObjectPtr<USoundWavePCMBuffer>& Wave : MusicWaves)
	{
		Songs += Wave ? 1 : 0;
	}
	int32 Loops = 0;
	for (const TObjectPtr<USoundWavePCMBuffer>& Wave : HumWaves) { Loops += Wave ? 1 : 0; }
	return FString::Printf(TEXT("%d of %d sounds ready, %d music layers, %d loops, %.1f MB, all short sounds made in %.1f s"), Collected, All, Songs, Loops, Bytes / 1048576.0,
		Finished > 0.0 ? Finished - Began : FPlatformTime::Seconds() - Began);
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLiveQueueTest, "Gloamdelve.Sound.LiveQueue",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamLiveQueueTest::RunTest(const FString& Parameters)
{
	using namespace GloamSoundBankLocal;
	FGloamBakery Batch;
	FBaked Out;
	TestFalse(TEXT("An idle mixer takes nothing"), Batch.Take(0, Out));
	for (int32 Index = 0; Index < 40; ++Index)
	{
		FBaked Take;
		Take.Job.Wave = Index;
		Batch.Ready.Enqueue(MoveTemp(Take));
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		FBaked Layer;
		Layer.Job.Music = Index;
		Batch.Live.Enqueue(MoveTemp(Layer));
	}
	int32 ShortCount = 0;
	int32 LiveCount = 0;
	for (int32 Slot = 0; Slot < 44; ++Slot)
	{
		if (!Batch.Take(Slot % WavesPerCollect, Out)) { AddError(TEXT("Lost queued audio")); return false; }
		if (Out.Job.Music != INDEX_NONE) { TestEqual(TEXT("Floor layer order"), Out.Job.Music, LiveCount++); }
		else { TestEqual(TEXT("Effect order"), Out.Job.Wave, ShortCount++); }
		if (Slot == WavesPerCollect - 1)
		{
			TestEqual(TEXT("Four layers ready on first collect"), LiveCount, 4);
			TestTrue(TEXT("Combat takes keep moving"), ShortCount > 0);
		}
	}
	TestEqual(TEXT("All effects delivered once"), ShortCount, 40);
	TestFalse(TEXT("Nothing queued twice"), Batch.Take(0, Out));
	FBaked Hum;
	Hum.Job.Hum = 2;
	Batch.Live.Enqueue(MoveTemp(Hum));
	TestTrue(TEXT("An idle effects slot services a nearby sound"), Batch.Take(1, Out) && Out.Job.Hum == 2);
	return true;
}
#endif
