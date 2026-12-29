// Local body trajectories shared by the encounter actor and the motion tests.
#pragma once

#include "GloamGatekeepers.h"

namespace GloamKeeperMotion
{
	// The strike moves only the rig. Nothing unseen can deal damage.
	struct FGesture
	{
		float Pitch, Yaw, Roll, Lift;
		int32 Beats;
	};

	constexpr FGesture Gestures[] =
	{
		{ -18.f, 27.f, 7.f, 16.f, 1 },  // KilnCaptain, heaves the anchor over the right shoulder.
		{ 12.f, 37.f, 9.f, 23.f, 3 },  // OrchardWidow braces on the hind legs.
		{ 16.f, 19.f, 24.f, 28.f, 2 },  // FerrymanOfRime, heavy oar stroke.
		{ -7.f, 41.f, 32.f, 35.f, 2 },  // MoonBroker tilts the scales.
		{ 25.f, 26.f, 11.f, 62.f, 4 },  // OssuarySaint
		{ -13.f, 94.f, 16.f, 53.f, 4 },  // WireMother
		{ 24.f, 72.f, 37.f, 116.f, 3 },  // PageTurner opens the binding.
		{ 18.f, 43.f, 22.f, 95.f, 5 },  // CombRegent
		{ 9.f, 111.f, 13.f, 47.f, 3 },  // ChainStar
		{ 23.f, 29.f, 12.f, -37.f, 2 },  // MireBeacon dips to trail the lure.
		{ -27.f, 15.f, 9.f, 14.f, 2 },  // RibKing
		{ 11.f, 28.f, 26.f, 71.f, 2 },  // WellSinger
		{ 32.f, 26.f, 29.f, 75.f, 3 },  // ShardHeron
		{ -14.f, 62.f, 11.f, 15.f, 3 },  // TarAdmiral, broadside recoil.
		{ 17.f, 113.f, 17.f, 54.f, 2 },  // EclipseTwin
		{ 31.f, 93.f, 23.f, 127.f, 4 },  // LastAurora
		{ 11.f, 26.f, 18.f, 17.f, 3 },  // SableMaw
		{ -18.f, 54.f, 4.f, -34.f, 4 },  // FacetWarden
		{ 25.f, 23.f, 35.f, 79.f, 3 },  // GaleRook
		{ -9.f, 111.f, 5.f, 19.f, 2 },  // RootGovernor
		{ -29.f, 15.f, 16.f, 12.f, 4 },  // CenserBear
		{ 13.f, 53.f, 11.f, 57.f, 2 },  // TideEmpress
		{ 22.f, 39.f, 9.f, 28.f, 1 },  // BellDiver
		{ 26.f, 34.f, 9.f, 18.f, 3 },  // TangleHart
		{ -14.f, 67.f, 17.f, 24.f, 2 },  // PistonDrake
		{ -21.f, 29.f, 11.f, 16.f, 4 },  // GlassScorpion
		{ 17.f, 104.f, 32.f, 72.f, 1 },  // MoonHarvester
		{ 31.f, 55.f, 25.f, 64.f, 3 },  // BlackQuill
		{ 16.f, 43.f, 9.f, -26.f, 3 },  // WhiteCrucible
		{ -17.f, 23.f, 7.f, 14.f, 4 },  // SaltMatron
		{ 14.f, 34.f, 21.f, 43.f, 3 },  // OrchidHydra
		{ -18.f, 13.f, 6.f, 57.f, 1 },  // SapphireJudge
		{ 12.f, 19.f, 8.f, 19.f, 4 },  // BronzeAbbot
		{ -14.f, 77.f, 13.f, 21.f, 2 },  // FlourTitan
		{ 8.f, 93.f, 3.f, 44.f, 1 },  // NightPorter
		{ 22.f, 13.f, 19.f, 26.f, 3 },  // SpoolHound
		{ -26.f, 41.f, 36.f, 77.f, 4 },  // RoyalDrone
		{ 11.f, 27.f, 12.f, 42.f, 2 },  // FenOracle
		{ -17.f, 30.f, 17.f, 13.f, 2 },  // IvoryCarver
		{ 24.f, 91.f, 7.f, 102.f, 1 },  // KeeperOfDawn
		{ 25.f, 24.f, 14.f, -42.f, 2 },  // BaleenMonarch
		{ -16.f, 46.f, 7.f, 13.f, 4 },  // VerdigrisLord
		{ 13.f, 51.f, 23.f, 65.f, 3 },  // SkiffOfMirrors
		{ -28.f, 14.f, 7.f, 35.f, 2 },  // PottersBull
		{ 21.f, 69.f, 29.f, 103.f, 3 },  // ScarletSleeper
		{ -9.f, 111.f, 16.f, 26.f, 4 },  // NorthDuelist
		{ 24.f, 35.f, 41.f, 89.f, 5 },  // DustCantor
		{ 13.f, 86.f, 8.f, 53.f, 4 },  // MotherTallow
		{ -25.f, 97.f, 10.f, 12.f, 3 },  // HookMarshal
		{ 18.f, 58.f, 37.f, 86.f, 5 },  // DynamoRay
		{ 37.f, 24.f, 17.f, 61.f, 2 },  // ReedBaron
		{ -13.f, 79.f, 14.f, 33.f, 4 },  // NoonJackal
		{ 18.f, 37.f, 25.f, 49.f, 3 },  // FoamSculptor
		{ 32.f, 49.f, 34.f, 139.f, 3 },  // BasaltAlbatross
		{ -22.f, 66.f, 13.f, 54.f, 5 },  // SulfurWyrm
		{ 17.f, 122.f, 9.f, -34.f, 4 },  // ScrewPine
		{ -24.f, 15.f, 7.f, 18.f, 2 },  // RubyBehemoth
		{ 18.f, 61.f, 42.f, 117.f, 5 },  // FoldedAdmiral
		{ -25.f, 55.f, 31.f, 12.f, 3 },  // JarBearer
		{ -36.f, 34.f, 14.f, 22.f, 4 },  // ReefSmith
		{ -18.f, 43.f, 9.f, 15.f, 3 },  // IronHarpoon
		{ 21.f, 125.f, 25.f, 91.f, 4 },  // LaceWeaver
		{ 13.f, 89.f, 18.f, 26.f, 5 },  // SpineColossus
		{ 24.f, 57.f, 36.f, 109.f, 3 },  // FossilQueen
		{ -29.f, 31.f, 13.f, 18.f, 3 },  // FossilRam
		{ 17.f, 92.f, 35.f, 84.f, 2 },  // UmbraOracle
		{ -12.f, 24.f, 29.f, -37.f, 4 },  // CinderIsle
		{ 19.f, 114.f, 12.f, 46.f, 5 },  // IndigoSpinner
		{ -21.f, 69.f, 17.f, 73.f, 3 },  // BladeHeron
		{ 23.f, 31.f, 25.f, -43.f, 4 },  // FloeBreaker
		{ 14.f, 134.f, 16.f, 67.f, 5 },  // SpiralSinger
		{ -19.f, 38.f, 32.f, 47.f, 3 },  // SawtoothKing
		{ 14.f, 56.f, 8.f, 18.f, 2 },  // CageMother
		{ -23.f, 42.f, 13.f, 67.f, 4 },  // LightningStag
		{ -34.f, 71.f, 32.f, 134.f, 2 },  // EmeraldMeteor
		{ -21.f, 88.f, 22.f, -51.f, 4 },  // WorldChain
		{ -24.f, 57.f, 18.f, 44.f, 5 },  // SootHound
		{ 24.f, 78.f, 27.f, 49.f, 3 },  // ThornBride
		{ 19.f, 49.f, 33.f, -39.f, 4 },  // OssifiedWhaler
		{ -13.f, 55.f, 18.f, 73.f, 3 },  // WardenOfGlass
		{ 17.f, 92.f, 39.f, 116.f, 5 },  // Sailmaker
		{ 26.f, 39.f, 6.f, 42.f, 2 },  // DrownedHeir
		{ -12.f, 63.f, 24.f, 71.f, 3 },  // BoneNavigator
		{ 18.f, 119.f, 26.f, -35.f, 5 },  // WestViper
		{ 31.f, 39.f, 32.f, 54.f, 4 },  // WhiteNarwhal
		{ 14.f, 126.f, 18.f, 96.f, 5 },  // StarCradle
		{ -21.f, 98.f, 17.f, 39.f, 3 },  // PetalRonin
		{ 28.f, 142.f, 14.f, 149.f, 4 },  // SunBelow
	};
	static_assert(UE_ARRAY_COUNT(Gestures) == GloamGatekeepers::Count);

	// Artificial body offsets only. The actor and hit tests follow the same
	// telegraph as before. Use the full local interval for each gesture so a
	// vault or charge meets the wind-up and the recovery with zero offsets.
	struct FSignatureFrame { float Pitch, Yaw, Roll, Lift; };

	inline FSignatureFrame Strike(int32 Index, int32 Stage, bool bSignature, float Side, float Elapsed,
		float Duration, float Delay, float Travel, float Height)
	{
		if (Index < 0 || Index >= static_cast<int32>(UE_ARRAY_COUNT(Gestures)) || Elapsed <= 0.f || Elapsed >= Duration)
		{
			return {};
		}
		const auto& Key = Gestures[Index];
		float U = Elapsed / Duration;
		float Reach = bSignature ? 1.f : 0.48f;
		if (Travel > 0.f)
		{
			const float Arrival = Delay + Travel;
			if (Elapsed < Delay)
			{
				// Coil down, tip the weapon away from the target and extend it
				// again just before the first travelled frame.
				const float Cock = FMath::Sin(UE_PI * Elapsed / Delay);
				return { 0.55f * Key.Pitch * Cock, Side * 0.18f * Key.Yaw * Cock,
					-Side * Key.Roll * 0.34f * Cock, -FMath::Min(16.f, 0.20f * FMath::Abs(Height) + 5.f) * Cock };
			}
			if (Elapsed < Arrival)
			{
				U = (Elapsed - Delay) / Travel;
				const float Arch = 4.f * U * (1.f - U);
				const float Pitch = Height > 0.f ? 34.f * FMath::Sin(2.f * U * UE_PI) : -17.f * Arch;
				return { Pitch, 0.f, Side * Key.Roll * 0.37f * Arch, Height * Arch };
			}
			// Short landing dip; never restart the main gesture mid-swing.
			const float Span = FMath::Min(Duration - Arrival, 0.48f);
			if (Span <= 0.02f || Elapsed >= Arrival + Span) { return {}; }
			const float Land = FMath::Sin(UE_PI * (Elapsed - Arrival) / Span);
			return { -8.f * Land, 0.f, -Side * 0.20f * Key.Roll * Land, -12.f * Land };
		}
		const float Swing = FMath::Sin(2.f * UE_PI * U);
		const float Sway = FMath::Sin(UE_PI * U);
		const float Beat = FMath::Sin(UE_PI * U * (Key.Beats + Stage));
		// Several beats build with each phase. Settle the glides into the
		// last beat so no alias or shoulder twitch remains after a long cast.
		const float Envelope = Reach * Sway;
		return { Key.Pitch * (0.68f + 0.32f * Beat) * Envelope, Side * Key.Yaw * Swing * Reach,
			Side * Key.Roll * Beat * Envelope, Key.Lift * Envelope * (0.72f + 0.28f * Beat) };
	}
}
