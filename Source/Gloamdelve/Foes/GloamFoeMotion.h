// Combat postures and movement between blows. All outputs are local animation
// or walk preferences. Target selection, warnings and hits still belong to
// each actor. Tools/pack_lab.py exercises the same curves outside the engine.
#pragma once

#include "GloamTypes.h"

namespace GloamFoeMotion
{
	enum class EBeat : uint8
	{
		Spring, Hammer, Cast, Toll, Bloom, Aim, Wheel, Snap, Coil, Flap, Glide, Thrust, Ram, Guard, Count
	};
	enum class ETime : uint8 { Windup, Strike, Cast };
	struct FKey
	{
		EGloamFoeKind Kind;
		EBeat Beat;
		int8 Pitch;     // inclination of the spine at full tension
		int8 Side;      // handedness and breadth of the sweep
		int8 Height;    // dip or lift of the chest, in centimetres
		uint8 Beats;    // wing, throat, shoulder or antenna beats
	};

	inline constexpr FKey Keys[] =
	{
		{ EGloamFoeKind::Siltling, EBeat::Spring, 12, 4, -4, 1 },
		{ EGloamFoeKind::BrassUsher, EBeat::Hammer, 19, 26, -9, 1 },
		{ EGloamFoeKind::WickAngler, EBeat::Cast, -8, 9, 10, 2 },
		{ EGloamFoeKind::ChimeTender, EBeat::Toll, 11, -15, 8, 2 },
		{ EGloamFoeKind::Swellcap, EBeat::Bloom, 4, 5, 6, 4 },
		{ EGloamFoeKind::GlassHeron, EBeat::Aim, 14, -11, 4, 1 },
		{ EGloamFoeKind::OldMeridian, EBeat::Wheel, 5, -34, 13, 3 },
		{ EGloamFoeKind::Underbloom, EBeat::Bloom, -15, -18, 21, 3 },
		{ EGloamFoeKind::KelpHound, EBeat::Spring, 16, -7, -6, 2 },
		{ EGloamFoeKind::LanternCrab, EBeat::Snap, -9, 17, 2, 1 },
		{ EGloamFoeKind::GutterEel, EBeat::Coil, 8, -27, 5, 2 },
		{ EGloamFoeKind::CinderMoth, EBeat::Flap, -6, 14, 13, 4 },
		{ EGloamFoeKind::GlassUrchin, EBeat::Bloom, 6, -23, 9, 3 },
		{ EGloamFoeKind::InkRay, EBeat::Glide, 8, -26, 14, 1 },
		{ EGloamFoeKind::DrownedDiver, EBeat::Thrust, -5, 13, -4, 1 },
		{ EGloamFoeKind::TideCantor, EBeat::Toll, 9, -24, 5, 3 },
		{ EGloamFoeKind::Lampwright, EBeat::Cast, 13, -22, 16, 3 },
		{ EGloamFoeKind::MotherNacre, EBeat::Snap, -13, 12, 5, 2 },
		{ EGloamFoeKind::BellJelly, EBeat::Toll, 3, 9, 18, 4 },
		{ EGloamFoeKind::RustBoar, EBeat::Ram, -17, 8, -9, 2 },
		{ EGloamFoeKind::MirrorEelet, EBeat::Coil, 11, -31, 3, 3 },
		{ EGloamFoeKind::StarOwl, EBeat::Flap, 18, 16, 19, 2 },
		{ EGloamFoeKind::ShieldBailiff, EBeat::Guard, -8, -17, -4, 1 },
		{ EGloamFoeKind::WickPriest, EBeat::Cast, 7, 21, 6, 2 },
		{ EGloamFoeKind::BombRunner, EBeat::Guard, -19, 12, -8, 3 },
		{ EGloamFoeKind::ChoirmasterEbb, EBeat::Toll, 16, 27, 8, 4 },
		{ EGloamFoeKind::OrphanEngine, EBeat::Hammer, -14, 27, 7, 2 },
		{ EGloamFoeKind::MayorOfTin, EBeat::Guard, 12, -23, 4, 2 },
		{ EGloamFoeKind::TheDream, EBeat::Glide, -15, 28, 17, 3 },
		{ EGloamFoeKind::TinWarden, EBeat::Guard, 14, 17, -5, 1 },
		{ EGloamFoeKind::Shutterback, EBeat::Ram, -11, -15, -7, 3 },
		{ EGloamFoeKind::WaxDancer, EBeat::Wheel, 7, 30, 5, 2 },
		{ EGloamFoeKind::ClingLamprey, EBeat::Snap, 14, -9, 3, 3 },
		{ EGloamFoeKind::PearlDigger, EBeat::Spring, 15, 14, -8, 2 },
		{ EGloamFoeKind::Dreamcalf, EBeat::Ram, -14, 26, -3, 1 },
		{ EGloamFoeKind::HookMan, EBeat::Thrust, -7, 19, -5, 1 },
		{ EGloamFoeKind::LampThief, EBeat::Spring, -5, -17, -3, 1 },
		{ EGloamFoeKind::KilnCaptain, EBeat::Hammer, 14, 31, -8, 1 },
		{ EGloamFoeKind::OrchardWidow, EBeat::Snap, -16, 26, 7, 2 },
		{ EGloamFoeKind::FerrymanOfRime, EBeat::Thrust, 11, -28, 9, 1 },
		{ EGloamFoeKind::MoonBroker, EBeat::Toll, 9, 21, 13, 2 },
		{ EGloamFoeKind::OssuarySaint, EBeat::Cast, 14, 10, 11, 4 },
		{ EGloamFoeKind::WireMother, EBeat::Wheel, -9, 36, 18, 3 },
		{ EGloamFoeKind::PageTurner, EBeat::Flap, 19, -28, 22, 2 },
		{ EGloamFoeKind::CombRegent, EBeat::Flap, -13, 19, 19, 5 },
		{ EGloamFoeKind::ChainStar, EBeat::Wheel, -8, 28, 16, 4 },
		{ EGloamFoeKind::MireBeacon, EBeat::Coil, 17, 19, -4, 3 },
		{ EGloamFoeKind::RibKing, EBeat::Ram, -18, -11, -8, 2 },
		{ EGloamFoeKind::WellSinger, EBeat::Toll, 6, 25, 23, 3 },
		{ EGloamFoeKind::ShardHeron, EBeat::Glide, 15, -23, 7, 2 },
		{ EGloamFoeKind::TarAdmiral, EBeat::Aim, -15, 34, -3, 2 },
		{ EGloamFoeKind::EclipseTwin, EBeat::Wheel, 8, -39, 16, 2 },
		{ EGloamFoeKind::LastAurora, EBeat::Flap, 13, 27, 25, 4 },
		{ EGloamFoeKind::AshGunner, EBeat::Aim, -9, 18, -4, 1 },
		{ EGloamFoeKind::ThornDrone, EBeat::Flap, 12, -15, 12, 5 },
		{ EGloamFoeKind::RimeOarsman, EBeat::Thrust, 17, -29, -2, 2 },
		{ EGloamFoeKind::GiltDecoy, EBeat::Wheel, -7, 23, 10, 2 },
		{ EGloamFoeKind::WireMite, EBeat::Spring, -8, 24, -3, 4 },
		{ EGloamFoeKind::PaperKite, EBeat::Glide, 8, 26, 17, 2 },
		{ EGloamFoeKind::BoneLancer, EBeat::Thrust, -14, 22, -8, 1 },
		{ EGloamFoeKind::TarLeech, EBeat::Coil, 9, 24, -2, 3 },
		{ EGloamFoeKind::SableMaw, EBeat::Snap, -6, 16, -4, 2 },
		{ EGloamFoeKind::FacetWarden, EBeat::Guard, 12, 19, -8, 3 },
		{ EGloamFoeKind::GaleRook, EBeat::Flap, 18, 27, 22, 4 },
		{ EGloamFoeKind::RootGovernor, EBeat::Wheel, -11, 31, 6, 3 },
		{ EGloamFoeKind::CenserBear, EBeat::Hammer, -9, -21, -7, 2 },
		{ EGloamFoeKind::TideEmpress, EBeat::Cast, 19, -34, 21, 3 },
		{ EGloamFoeKind::BellDiver, EBeat::Spring, 12, 18, -10, 1 },
		{ EGloamFoeKind::TangleHart, EBeat::Ram, -16, 18, -6, 3 },
		{ EGloamFoeKind::PistonDrake, EBeat::Flap, -15, 23, 8, 2 },
		{ EGloamFoeKind::GlassScorpion, EBeat::Snap, 8, -33, 12, 3 },
		{ EGloamFoeKind::MoonHarvester, EBeat::Wheel, 17, 37, 17, 1 },
		{ EGloamFoeKind::BlackQuill, EBeat::Glide, 11, -31, 18, 4 },
		{ EGloamFoeKind::WhiteCrucible, EBeat::Guard, 5, 24, -11, 3 },
		{ EGloamFoeKind::SaltMatron, EBeat::Snap, -8, -18, -6, 4 },
		{ EGloamFoeKind::OrchidHydra, EBeat::Bloom, 14, -21, 15, 4 },
		{ EGloamFoeKind::SapphireJudge, EBeat::Hammer, 22, 26, 13, 1 },
		{ EGloamFoeKind::BronzeAbbot, EBeat::Toll, 4, -19, 7, 4 },
		{ EGloamFoeKind::FlourTitan, EBeat::Wheel, -8, -34, -2, 2 },
		{ EGloamFoeKind::NightPorter, EBeat::Guard, 15, 24, 8, 1 },
		{ EGloamFoeKind::SpoolHound, EBeat::Spring, 14, 21, -6, 3 },
		{ EGloamFoeKind::RoyalDrone, EBeat::Flap, -8, -27, 23, 5 },
		{ EGloamFoeKind::FenOracle, EBeat::Cast, 15, 25, 19, 2 },
		{ EGloamFoeKind::IvoryCarver, EBeat::Snap, -16, 31, -4, 2 },
		{ EGloamFoeKind::KeeperOfDawn, EBeat::Glide, 19, 34, 24, 1 },
		{ EGloamFoeKind::SiltSkater, EBeat::Glide, 4, -18, 4, 2 },
		{ EGloamFoeKind::OpalCrab, EBeat::Snap, -5, -22, -2, 1 },
		{ EGloamFoeKind::RiggingWasp, EBeat::Flap, -6, -16, 14, 3 },
		{ EGloamFoeKind::VineSaw, EBeat::Wheel, 12, 32, 9, 3 },
		{ EGloamFoeKind::RimeAcolyte, EBeat::Toll, 11, 24, 6, 3 },
		{ EGloamFoeKind::PearlGuard, EBeat::Guard, -12, -24, -6, 1 },
		{ EGloamFoeKind::DepthCharge, EBeat::Wheel, -15, 16, 14, 1 },
		{ EGloamFoeKind::Mossback, EBeat::Hammer, 17, -20, -6, 2 },
		{ EGloamFoeKind::CoalWorm, EBeat::Coil, -10, 22, -4, 1 },
		{ EGloamFoeKind::StarMoth, EBeat::Flap, 15, -23, 19, 4 },
		{ EGloamFoeKind::InkSnail, EBeat::Cast, -10, -21, 4, 2 },
		{ EGloamFoeKind::ChoirMask, EBeat::Toll, -4, 12, 18, 3 },
		{ EGloamFoeKind::BaleenMonarch, EBeat::Coil, 15, -16, -5, 2 },
		{ EGloamFoeKind::VerdigrisLord, EBeat::Snap, -11, 33, -4, 4 },
		{ EGloamFoeKind::SkiffOfMirrors, EBeat::Glide, 8, -31, 17, 3 },
		{ EGloamFoeKind::PottersBull, EBeat::Ram, -18, 13, -9, 2 },
		{ EGloamFoeKind::ScarletSleeper, EBeat::Bloom, 13, -21, 21, 3 },
		{ EGloamFoeKind::NorthDuelist, EBeat::Thrust, 21, 35, -6, 3 },
		{ EGloamFoeKind::DustCantor, EBeat::Flap, 11, -32, 20, 5 },
		{ EGloamFoeKind::MotherTallow, EBeat::Toll, 9, 32, 24, 4 },
		{ EGloamFoeKind::HookMarshal, EBeat::Hammer, -16, -26, -3, 2 },
		{ EGloamFoeKind::DynamoRay, EBeat::Glide, 15, 36, 14, 4 },
		{ EGloamFoeKind::ReedBaron, EBeat::Spring, 14, 21, -8, 2 },
		{ EGloamFoeKind::NoonJackal, EBeat::Ram, -15, -21, -6, 3 },
		{ EGloamFoeKind::FoamSculptor, EBeat::Bloom, 9, 28, 19, 3 },
		{ EGloamFoeKind::BasaltAlbatross, EBeat::Flap, 17, 33, 27, 2 },
		{ EGloamFoeKind::SulfurWyrm, EBeat::Coil, -14, 28, 18, 4 },
		{ EGloamFoeKind::ScrewPine, EBeat::Wheel, 6, -36, -6, 4 },
		{ EGloamFoeKind::RubyBehemoth, EBeat::Hammer, 22, 19, -8, 1 },
		{ EGloamFoeKind::FoldedAdmiral, EBeat::Flap, -15, -28, 26, 4 },
		{ EGloamFoeKind::JarBearer, EBeat::Toll, 8, -33, 6, 3 },
		{ EGloamFoeKind::ReefSmith, EBeat::Hammer, 19, 36, -4, 2 },
		{ EGloamFoeKind::IronHarpoon, EBeat::Thrust, -9, 29, -8, 2 },
		{ EGloamFoeKind::LaceWeaver, EBeat::Wheel, 11, 37, 16, 5 },
		{ EGloamFoeKind::SpineColossus, EBeat::Bloom, -12, 22, 15, 5 },
		{ EGloamFoeKind::FossilQueen, EBeat::Flap, 15, -24, 26, 3 },
		{ EGloamFoeKind::FossilRam, EBeat::Ram, -21, 21, -8, 3 },
		{ EGloamFoeKind::UmbraOracle, EBeat::Cast, 13, 31, 22, 2 },
		{ EGloamFoeKind::CinderIsle, EBeat::Guard, -12, 19, -6, 4 },
		{ EGloamFoeKind::IndigoSpinner, EBeat::Wheel, 16, -33, 14, 5 },
		{ EGloamFoeKind::BladeHeron, EBeat::Thrust, 15, -31, 9, 3 },
		{ EGloamFoeKind::FloeBreaker, EBeat::Ram, -12, -27, -8, 4 },
		{ EGloamFoeKind::SpiralSinger, EBeat::Toll, 12, -33, 17, 5 },
		{ EGloamFoeKind::SawtoothKing, EBeat::Snap, 21, -27, 14, 3 },
		{ EGloamFoeKind::CageMother, EBeat::Guard, -14, -33, 4, 2 },
		{ EGloamFoeKind::LightningStag, EBeat::Spring, 15, 19, -9, 4 },
		{ EGloamFoeKind::EmeraldMeteor, EBeat::Glide, -16, -35, 24, 2 },
		{ EGloamFoeKind::WorldChain, EBeat::Wheel, -11, 34, -8, 4 },
		{ EGloamFoeKind::SootHound, EBeat::Spring, 15, -25, -8, 5 },
		{ EGloamFoeKind::ThornBride, EBeat::Bloom, 21, -18, 13, 3 },
		{ EGloamFoeKind::OssifiedWhaler, EBeat::Coil, 14, 31, -4, 4 },
		{ EGloamFoeKind::WardenOfGlass, EBeat::Guard, -14, 34, 16, 3 },
		{ EGloamFoeKind::Sailmaker, EBeat::Flap, 19, -32, 24, 5 },
		{ EGloamFoeKind::DrownedHeir, EBeat::Toll, 14, 26, 18, 2 },
		{ EGloamFoeKind::BoneNavigator, EBeat::Glide, -11, 31, 15, 3 },
		{ EGloamFoeKind::WestViper, EBeat::Coil, 19, -38, -4, 5 },
		{ EGloamFoeKind::WhiteNarwhal, EBeat::Thrust, 16, 25, 16, 4 },
		{ EGloamFoeKind::StarCradle, EBeat::Cast, 9, -37, 23, 5 },
		{ EGloamFoeKind::PetalRonin, EBeat::Thrust, 17, 36, -4, 3 },
		{ EGloamFoeKind::SunBelow, EBeat::Bloom, 19, -38, 27, 4 },
		{ EGloamFoeKind::BonePilot, EBeat::Glide, 13, -18, 15, 2 },
		{ EGloamFoeKind::PennySlug, EBeat::Snap, 6, -19, -2, 4 },
		{ EGloamFoeKind::EchoSailor, EBeat::Thrust, 13, 19, 8, 2 },
		{ EGloamFoeKind::GlazeTick, EBeat::Wheel, 6, 29, 3, 3 },
		{ EGloamFoeKind::DrowseBat, EBeat::Flap, -12, -25, 17, 3 },
		{ EGloamFoeKind::CompassSquire, EBeat::Guard, -14, 19, -5, 1 },
		{ EGloamFoeKind::HushMoth, EBeat::Flap, 9, -12, 19, 5 },
		{ EGloamFoeKind::WaxDrifter, EBeat::Toll, 13, 19, 14, 4 },
		{ EGloamFoeKind::ChainHauler, EBeat::Hammer, 19, 24, -5, 2 },
		{ EGloamFoeKind::BatteryFry, EBeat::Coil, 11, -23, 12, 4 },
		{ EGloamFoeKind::LilyHopper, EBeat::Spring, 17, 14, -7, 1 },
		{ EGloamFoeKind::SunScarab, EBeat::Guard, -6, -18, -3, 4 },
		{ EGloamFoeKind::SoapJelly, EBeat::Bloom, 5, -19, 17, 2 },
		{ EGloamFoeKind::CliffGull, EBeat::Glide, 15, -19, 18, 3 },
		{ EGloamFoeKind::VentImp, EBeat::Spring, -9, 28, -6, 3 },
		{ EGloamFoeKind::SpindleCrab, EBeat::Snap, -13, -28, 3, 2 },
		{ EGloamFoeKind::GarnetBorer, EBeat::Ram, -16, 23, -7, 2 },
		{ EGloamFoeKind::PaperSwift, EBeat::Flap, -11, 27, 19, 4 },
		{ EGloamFoeKind::ChainPot, EBeat::Hammer, -9, -16, 7, 3 },
		{ EGloamFoeKind::CoralAnvil, EBeat::Hammer, 18, 19, -8, 2 },
		{ EGloamFoeKind::NetRunner, EBeat::Thrust, 11, -26, -4, 2 },
		{ EGloamFoeKind::SailKite, EBeat::Glide, 6, 31, 21, 3 },
		{ EGloamFoeKind::BarbCreeper, EBeat::Bloom, 4, -27, 7, 3 },
		{ EGloamFoeKind::ResinWasp, EBeat::Flap, -14, 22, 14, 5 },
		{ EGloamFoeKind::ChalkCrawler, EBeat::Wheel, -15, 29, 7, 3 },
		{ EGloamFoeKind::ShadowFry, EBeat::Coil, -6, -27, 13, 4 },
		{ EGloamFoeKind::RaftLouse, EBeat::Spring, 14, -18, -4, 2 },
		{ EGloamFoeKind::DyeLeech, EBeat::Coil, 7, -31, -5, 3 },
		{ EGloamFoeKind::SedgeMantis, EBeat::Snap, -11, 24, -3, 2 },
		{ EGloamFoeKind::IceOtter, EBeat::Glide, 7, 27, -2, 3 },
		{ EGloamFoeKind::TrumpetSnail, EBeat::Toll, 13, -31, 6, 4 },
		{ EGloamFoeKind::RazorFin, EBeat::Snap, 17, 25, 14, 2 },
		{ EGloamFoeKind::OysterKnight, EBeat::Guard, -9, -21, -8, 2 },
		{ EGloamFoeKind::RodKnight, EBeat::Thrust, 12, 26, -7, 4 },
		{ EGloamFoeKind::MeteorWisp, EBeat::Glide, -15, 23, 19, 3 },
		{ EGloamFoeKind::AnchorKeeper, EBeat::Hammer, 21, -29, -7, 3 },
		{ EGloamFoeKind::AshProwler, EBeat::Spring, 17, 19, -4, 4 },
		{ EGloamFoeKind::RotBud, EBeat::Bloom, -12, 24, 5, 4 },
		{ EGloamFoeKind::GraveDiver, EBeat::Ram, -13, 18, -7, 2 },
		{ EGloamFoeKind::PrismJailer, EBeat::Guard, 15, 21, -4, 3 },
		{ EGloamFoeKind::CordWasp, EBeat::Flap, 9, 19, 17, 4 },
		{ EGloamFoeKind::FrostPage, EBeat::Cast, -11, 18, 6, 3 },
		{ EGloamFoeKind::BluePilot, EBeat::Glide, 14, 25, 14, 3 },
		{ EGloamFoeKind::RibbonAdder, EBeat::Coil, 15, 32, 8, 5 },
		{ EGloamFoeKind::SpearFry, EBeat::Thrust, -14, -15, 9, 3 },
		{ EGloamFoeKind::OrbitWisp, EBeat::Toll, 6, -28, 18, 5 },
		{ EGloamFoeKind::StoneDueller, EBeat::Thrust, 19, 33, -5, 1 },
		{ EGloamFoeKind::AnchorSeraph, EBeat::Flap, 16, 32, 23, 4 },
	};

	constexpr bool InOrder()
	{
		if (UE_ARRAY_COUNT(Keys) != GloamCount<EGloamFoeKind>()) { return false; }
		for (int32 I = 0; I < GloamCount<EGloamFoeKind>(); ++I)
		{
			if (GloamIndex(Keys[I].Kind) != I || Keys[I].Beat >= EBeat::Count || Keys[I].Beats == 0) { return false; }
		}
		return true;
	}
	static_assert(InOrder());

	struct FStroke
	{
		float Pitch = 0.f, Yaw = 0.f, Roll = 0.f, Height = 0.f, Reach = 0.f;
		float Head = 0.f, Left = 0.f, Right = 0.f, Spread = 0.f;
		float Wing = 0.f, Tuck = 0.f, Jaw = 0.f;
	};

	inline float Ease(float T)
	{
		const float U = FMath::Clamp(T, 0.f, 1.f);
		return U * U * (3.f - 2.f * U);
	}

	// One held frame at wind-up's end is strike frame zero. Overshoot and
	// follow-through are bounded lobes; no creature stores a pose on the actor.
	inline FStroke Sample(const FKey& Key, ETime Time, float T)
	{
		const bool bPrepare = Time == ETime::Windup;
		const bool bThrow = Time == ETime::Strike;
		const float U = FMath::Clamp(T, 0.f, 1.f);
		const float Set = Ease(U * 1.63f) * 0.74f + 0.26f * Ease(U);
		const float Snap = Ease(U * 3.4f);
		const float Settle = 1.f - Ease((U - 0.33f) / 0.67f);
		const float CastArc = Ease(U * 2.5f) * (1.f - Ease((U - 0.4f) / 0.6f));
		const float Hold = bPrepare ? Set : bThrow ? 1.f - Snap : CastArc;
		const float Hit = bThrow ? Snap * Settle : 0.f;
		const float Echo = bThrow ? Ease((U - 0.40f) * 3.6f) * (1.f - Ease((U - 0.68f) / 0.32f)) : 0.f;
		const float Beat = FMath::Sin(UE_PI * Key.Beats * U) * 4.f * U * (1.f - U);
		const float Turn = Key.Side * (Hold - 0.71f * Hit + 0.28f * Echo);
		const float Side = Key.Side < 0 ? -1.f : 1.f;
		const float Body = Key.Pitch * (Hold - Hit + 0.26f * Echo);
		FStroke P;
		P.Pitch = 0.52f * Body;
		P.Yaw = 0.46f * Turn;
		P.Roll = 0.14f * Turn;
		P.Height = Key.Height * (Hold - 0.26f * Hit + 0.24f * Beat);
		P.Head = -0.48f * P.Pitch;
		const float Main = (Hold - Hit) * Side;
		switch (Key.Beat)
		{
		case EBeat::Spring:
			P.Pitch -= 8.f * Hold;
			P.Reach = -7.f * Hold + 6.f * Hit;
			P.Tuck = -14.f * Hold + 13.f * Hit;
			P.Head = 14.f * Hold - 7.f * Hit;
			P.Wing = 19.f * Hit;
			break;
		case EBeat::Hammer:
			P.Right = 16.f * Main + 6.f * Beat;
			P.Left = -24.f * Main;
			P.Pitch += 11.f * Hold - 10.f * Hit + 7.f * Echo;
			P.Height -= 4.f * Hit;
			P.Reach = 8.f * Hit;
			break;
		case EBeat::Cast:
			P.Height += 6.f * Beat;
			P.Spread = 20.f * Hold + 12.f * Hit;
			P.Right = -28.f * Hold + 29.f * Hit;
			P.Left = 15.f * Hold + 14.f * Beat;
			P.Head = 13.f * Hold - 12.f * Hit;
			break;
		case EBeat::Toll:
			P.Roll = 0.47f * Turn + 6.f * Beat;
			P.Right = 13.f * Beat - 20.f * Echo;
			P.Left = 19.f * (Hold - Beat);
			P.Jaw = 0.27f * Beat;
			P.Yaw *= 0.46f;
			break;
		case EBeat::Bloom:
			P.Pitch *= 0.47f;
			P.Height += 5.f * Beat;
			P.Spread = 22.f * Hit + 6.f * Beat;
			P.Wing = 29.f * Hit - 17.f * Hold;
			P.Jaw = 0.34f * (Hit - Hold);
			break;
		case EBeat::Aim:
			P.Head = -0.81f * Body;
			P.Yaw = 0.18f * Turn;
			P.Reach = 5.f * Hold - 16.f * Hit;
			P.Pitch = 0.73f * Body + 15.f * Hit;
			P.Roll += 4.f * Beat;
			break;
		case EBeat::Wheel:
			P.Yaw = 0.82f * Turn;
			P.Spread = 24.f * Hit - 11.f * Hold;
			P.Height += 4.f * Beat;
			P.Roll += Side * 9.f * Beat;
			break;
		case EBeat::Snap:
			P.Head = 13.f * Hold - 17.f * Hit;
			P.Spread = 18.f * Hold - 12.f * Hit;
			P.Right = -24.f * Main;
			P.Left = 25.f * Main;
			P.Jaw = -0.30f * Hold + 0.27f * Beat;
			P.Reach = 7.f * Hit;
			break;
		case EBeat::Coil:
			P.Roll = 0.32f * Turn + 9.f * Beat;
			P.Yaw = 0.59f * Turn - 7.f * Beat;
			P.Head = 9.f * Beat;
			P.Jaw = 0.33f * Hit - 0.16f * Hold;
			P.Reach = -6.f * Hold + 9.f * Hit;
			break;
		case EBeat::Flap:
			P.Wing = -22.f * Hold + 31.f * Hit + 16.f * Beat;
			P.Height += 5.f * Beat;
			P.Roll = 0.53f * Turn;
			P.Pitch += 6.f * Echo;
			P.Tuck = 8.f * Hold;
			break;
		case EBeat::Glide:
			P.Roll = 0.66f * Turn;
			P.Wing = 13.f * Hold - 22.f * Hit + 8.f * Beat;
			P.Head = -14.f * Hold + 9.f * Hit;
			P.Reach = 6.f * Hold - 5.f * Hit;
			break;
		case EBeat::Thrust:
			P.Right = -24.f * Hold + 31.f * Hit;
			P.Left = 18.f * Main;
			P.Roll = -0.18f * Turn;
			P.Head = 8.f * Hold;
			P.Reach = -7.f * Hold + 11.f * Hit - 4.f * Echo;
			break;
		case EBeat::Ram:
			P.Yaw *= 0.42f;
			P.Pitch = Body - 10.f * Hold;
			P.Head = -13.f * Hold + 15.f * Hit;
			P.Reach = -7.f * Hold + 9.f * Hit;
			P.Tuck = -8.f * Hold + 6.f * Beat;
			break;
		case EBeat::Guard:
			P.Left = 36.f * Hold + 22.f * Hit;
			P.Right = -46.f * Hold + 13.f * Beat;
			P.Spread = -8.f * Hold;
			P.Yaw = 0.69f * Turn;
			P.Head = -7.f * Hold;
			break;
		default: break;
		}
		return P;
	}

	// The destination is a preferred distance within the creature's existing
	// reach. A shooter can open space after a volley while a diver cuts back in.
	// Wall avoidance and the speed cap remain in the normal walk controller.
	struct FFootwork { float Range, Pace; };
	inline FFootwork Circle(const FKey& Key, bool bRecovering, bool bSecond)
	{
		switch (Key.Beat)
		{
		case EBeat::Spring: return { bRecovering ? 0.79f : 0.18f, 0.88f };
		case EBeat::Hammer: return { 0.21f, bRecovering ? 0.42f : 0.72f };
		case EBeat::Cast: return { bSecond ? 0.90f : 0.59f, 0.67f };
		case EBeat::Toll: return { bRecovering ? 0.79f : 0.54f, 0.61f };
		case EBeat::Bloom: return { bSecond ? 0.72f : 0.34f, 0.59f };
		case EBeat::Aim: return { bRecovering ? 0.94f : 0.63f, bRecovering ? 0.84f : 0.47f };
		case EBeat::Wheel: return { bSecond ? 0.25f : 0.71f, 0.81f };
		case EBeat::Snap: return { 0.27f, bRecovering ? 0.47f : 0.78f };
		case EBeat::Coil: return { bSecond ? 0.21f : 0.74f, 0.85f };
		case EBeat::Flap: return { bRecovering ? 0.84f : 0.28f, 0.93f };
		case EBeat::Glide: return { bSecond ? 0.86f : 0.42f, 0.90f };
		case EBeat::Thrust: return { bRecovering ? 0.63f : 0.36f, 0.72f };
		case EBeat::Ram: return { bRecovering ? 0.71f : 0.24f, 0.79f };
		case EBeat::Guard: return { 0.36f, bRecovering ? 0.38f : 0.69f };
		default: return { 0.5f, 0.74f };
		}
	}
}
