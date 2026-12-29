// Measures how different the fights with a boss are, and whether every written pattern leaves a way out: Gloamdelve.Foes.BossFights,
// Gloamdelve.Foes.BossPatterns. Neither needs a world.
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GloamBossMoods.h"
#include "GloamGatekeepers.h"
#include "GloamFoeTools.h"

namespace GloamBossMoodsTestLocal
{
	const EGloamFoeKind Everyone[] = { EGloamFoeKind::OldMeridian, EGloamFoeKind::Underbloom, EGloamFoeKind::Lampwright,
		EGloamFoeKind::MotherNacre, EGloamFoeKind::ChoirmasterEbb, EGloamFoeKind::OrphanEngine, EGloamFoeKind::MayorOfTin, EGloamFoeKind::TheDream,
		EGloamFoeKind::KilnCaptain, EGloamFoeKind::OrchardWidow, EGloamFoeKind::FerrymanOfRime, EGloamFoeKind::MoonBroker,
		EGloamFoeKind::OssuarySaint, EGloamFoeKind::WireMother, EGloamFoeKind::PageTurner, EGloamFoeKind::CombRegent,
		EGloamFoeKind::ChainStar, EGloamFoeKind::MireBeacon, EGloamFoeKind::RibKing, EGloamFoeKind::WellSinger,
		EGloamFoeKind::ShardHeron, EGloamFoeKind::TarAdmiral, EGloamFoeKind::EclipseTwin, EGloamFoeKind::LastAurora,
		EGloamFoeKind::SableMaw, EGloamFoeKind::FacetWarden, EGloamFoeKind::GaleRook, EGloamFoeKind::RootGovernor,
		EGloamFoeKind::CenserBear, EGloamFoeKind::TideEmpress, EGloamFoeKind::BellDiver, EGloamFoeKind::TangleHart,
		EGloamFoeKind::PistonDrake, EGloamFoeKind::GlassScorpion, EGloamFoeKind::MoonHarvester, EGloamFoeKind::BlackQuill,
		EGloamFoeKind::WhiteCrucible, EGloamFoeKind::SaltMatron, EGloamFoeKind::OrchidHydra, EGloamFoeKind::SapphireJudge,
		EGloamFoeKind::BronzeAbbot, EGloamFoeKind::FlourTitan, EGloamFoeKind::NightPorter, EGloamFoeKind::SpoolHound,
		EGloamFoeKind::RoyalDrone, EGloamFoeKind::FenOracle, EGloamFoeKind::IvoryCarver, EGloamFoeKind::KeeperOfDawn,
		EGloamFoeKind::BaleenMonarch, EGloamFoeKind::VerdigrisLord, EGloamFoeKind::SkiffOfMirrors, EGloamFoeKind::PottersBull,
		EGloamFoeKind::ScarletSleeper, EGloamFoeKind::NorthDuelist, EGloamFoeKind::DustCantor, EGloamFoeKind::MotherTallow,
		EGloamFoeKind::HookMarshal, EGloamFoeKind::DynamoRay, EGloamFoeKind::ReedBaron, EGloamFoeKind::NoonJackal,
		EGloamFoeKind::FoamSculptor, EGloamFoeKind::BasaltAlbatross, EGloamFoeKind::SulfurWyrm, EGloamFoeKind::ScrewPine,
		EGloamFoeKind::RubyBehemoth, EGloamFoeKind::FoldedAdmiral, EGloamFoeKind::JarBearer, EGloamFoeKind::ReefSmith,
		EGloamFoeKind::IronHarpoon, EGloamFoeKind::LaceWeaver, EGloamFoeKind::SpineColossus, EGloamFoeKind::FossilQueen,
		EGloamFoeKind::FossilRam, EGloamFoeKind::UmbraOracle, EGloamFoeKind::CinderIsle, EGloamFoeKind::IndigoSpinner,
		EGloamFoeKind::BladeHeron, EGloamFoeKind::FloeBreaker, EGloamFoeKind::SpiralSinger, EGloamFoeKind::SawtoothKing,
		EGloamFoeKind::CageMother, EGloamFoeKind::LightningStag, EGloamFoeKind::EmeraldMeteor, EGloamFoeKind::WorldChain,
		EGloamFoeKind::SootHound, EGloamFoeKind::ThornBride, EGloamFoeKind::OssifiedWhaler, EGloamFoeKind::WardenOfGlass,
		EGloamFoeKind::Sailmaker, EGloamFoeKind::DrownedHeir, EGloamFoeKind::BoneNavigator, EGloamFoeKind::WestViper,
		EGloamFoeKind::WhiteNarwhal, EGloamFoeKind::StarCradle, EGloamFoeKind::PetalRonin, EGloamFoeKind::SunBelow,
	};

	FString NameOf(EGloamFoeKind Kind) { return StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(Kind)); }

	FString KeyOf(const TArray<int32>& Moves)
	{
		FString Key;
		for (const int32 Move : Moves) { Key += FString::Printf(TEXT("%d,"), Move); }
		return Key;
	}

	struct FScored
	{
		EGloamFoeKind Kind;
		float Body;                 // radius
		int32 Move;
	};

	// Those that are made of marks. The thrown ones are checked by the arithmetic in GloamBossMoods.cpp only.
	const FScored Scored[] = {
		{ EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::DayLine }, { EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::PlumbSpiral },
		{ EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::Vault }, { EGloamFoeKind::Underbloom, 170.f, GloamBossMove::Thorns },
		{ EGloamFoeKind::Underbloom, 170.f, GloamBossMove::RootFork }, { EGloamFoeKind::Underbloom, 170.f, GloamBossMove::LeafWheel },
		{ EGloamFoeKind::Lampwright, 90.f, GloamBossMove::LampSkip }, { EGloamFoeKind::Lampwright, 90.f, GloamBossMove::Lash },
		{ EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::TideBand }, { EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::PearlCrown },
		{ EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::Prism }, { EGloamFoeKind::ChoirmasterEbb, 80.f, GloamBossMove::Keys },
		{ EGloamFoeKind::ChoirmasterEbb, 80.f, GloamBossMove::Star }, { EGloamFoeKind::OrphanEngine, 170.f, GloamBossMove::Banked },
		{ EGloamFoeKind::OldMeridian, 120.f, GloamBossMove::LiveLevel }, { EGloamFoeKind::Underbloom, 170.f, GloamBossMove::SapFire },
		{ EGloamFoeKind::Lampwright, 90.f, GloamBossMove::OilRing }, { EGloamFoeKind::MotherNacre, 170.f, GloamBossMove::Streams },
		{ EGloamFoeKind::ChoirmasterEbb, 80.f, GloamBossMove::HighTide }, { EGloamFoeKind::OrphanEngine, 170.f, GloamBossMove::Quench },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::TramLine }, { EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::ClockHands },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::Carousel }, { EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::Overture },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::ByLaw }, { EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::March },
		{ EGloamFoeKind::MayorOfTin, 95.f, GloamBossMove::WireFall }, { EGloamFoeKind::TheDream, 90.f, GloamBossMove::FoldingWalls },
		{ EGloamFoeKind::TheDream, 90.f, GloamBossMove::OpenDoor }, { EGloamFoeKind::TheDream, 90.f, GloamBossMove::TossedThings },
		{ EGloamFoeKind::TheDream, 90.f, GloamBossMove::Memories }, { EGloamFoeKind::TheDream, 90.f, GloamBossMove::Breath },
		{ EGloamFoeKind::TheDream, 90.f, GloamBossMove::Lullaby },
		{ EGloamFoeKind::KilnCaptain, 130.f, GloamBossMove::AnchorFall }, { EGloamFoeKind::KilnCaptain, 130.f, GloamBossMove::CinderTrain }, { EGloamFoeKind::KilnCaptain, 130.f, GloamBossMove::CrucibleMouth },
		{ EGloamFoeKind::OrchardWidow, 135.f, GloamBossMove::SilkCradle }, { EGloamFoeKind::OrchardWidow, 135.f, GloamBossMove::BlackOrchard }, { EGloamFoeKind::OrchardWidow, 135.f, GloamBossMove::CrookedWeb },
		{ EGloamFoeKind::FerrymanOfRime, 119.f, GloamBossMove::FerryWake }, { EGloamFoeKind::FerrymanOfRime, 119.f, GloamBossMove::OarsDown }, { EGloamFoeKind::FerrymanOfRime, 119.f, GloamBossMove::PackIce },
		{ EGloamFoeKind::MoonBroker, 106.f, GloamBossMove::Counterweight }, { EGloamFoeKind::MoonBroker, 106.f, GloamBossMove::SilverRain }, { EGloamFoeKind::MoonBroker, 106.f, GloamBossMove::DebtCollector },
		{ EGloamFoeKind::OssuarySaint, 120.f, GloamBossMove::BoneChoir }, { EGloamFoeKind::OssuarySaint, 120.f, GloamBossMove::Pallbearers }, { EGloamFoeKind::OssuarySaint, 120.f, GloamBossMove::LastRites },
		{ EGloamFoeKind::WireMother, 121.f, GloamBossMove::Shuttle }, { EGloamFoeKind::WireMother, 121.f, GloamBossMove::SplitCircuit }, { EGloamFoeKind::WireMother, 121.f, GloamBossMove::CopperWarp },
		{ EGloamFoeKind::PageTurner, 103.f, GloamBossMove::Blotter }, { EGloamFoeKind::PageTurner, 103.f, GloamBossMove::TurnLeaf }, { EGloamFoeKind::PageTurner, 103.f, GloamBossMove::Redaction },
		{ EGloamFoeKind::CombRegent, 113.f, GloamBossMove::BroodCells }, { EGloamFoeKind::CombRegent, 113.f, GloamBossMove::WaxHive }, { EGloamFoeKind::CombRegent, 113.f, GloamBossMove::StingFlight },
		{ EGloamFoeKind::ChainStar, 138.f, GloamBossMove::LockChain }, { EGloamFoeKind::ChainStar, 138.f, GloamBossMove::PrisonBars }, { EGloamFoeKind::ChainStar, 138.f, GloamBossMove::BlackOrbit },
		{ EGloamFoeKind::MireBeacon, 138.f, GloamBossMove::FenLures }, { EGloamFoeKind::MireBeacon, 138.f, GloamBossMove::MarshGas }, { EGloamFoeKind::MireBeacon, 138.f, GloamBossMove::WickTrail },
		{ EGloamFoeKind::RibKing, 142.f, GloamBossMove::Stampede }, { EGloamFoeKind::RibKing, 142.f, GloamBossMove::JawTrap }, { EGloamFoeKind::RibKing, 142.f, GloamBossMove::Vertebrae },
		{ EGloamFoeKind::WellSinger, 109.f, GloamBossMove::Undertone }, { EGloamFoeKind::WellSinger, 109.f, GloamBossMove::SoundWaves }, { EGloamFoeKind::WellSinger, 109.f, GloamBossMove::Counterpoint },
		{ EGloamFoeKind::ShardHeron, 104.f, GloamBossMove::SpearDive }, { EGloamFoeKind::ShardHeron, 104.f, GloamBossMove::IcePins }, { EGloamFoeKind::ShardHeron, 104.f, GloamBossMove::CrystalFan },
		{ EGloamFoeKind::TarAdmiral, 144.f, GloamBossMove::BlackFleet }, { EGloamFoeKind::TarAdmiral, 144.f, GloamBossMove::BilgeFire }, { EGloamFoeKind::TarAdmiral, 144.f, GloamBossMove::Broadside },
		{ EGloamFoeKind::EclipseTwin, 122.f, GloamBossMove::BlackNoon }, { EGloamFoeKind::EclipseTwin, 122.f, GloamBossMove::TwinHands }, { EGloamFoeKind::EclipseTwin, 122.f, GloamBossMove::Sundown },
		{ EGloamFoeKind::LastAurora, 146.f, GloamBossMove::ColourTide }, { EGloamFoeKind::LastAurora, 146.f, GloamBossMove::SkyRibbon }, { EGloamFoeKind::LastAurora, 146.f, GloamBossMove::StarNursery },
		{ EGloamFoeKind::SableMaw, 128.f, GloamBossMove::InkSpill }, { EGloamFoeKind::SableMaw, 128.f, GloamBossMove::Floodplain }, { EGloamFoeKind::SableMaw, 128.f, GloamBossMove::SnapTrap },
		{ EGloamFoeKind::FacetWarden, 136.f, GloamBossMove::DiamondCut }, { EGloamFoeKind::FacetWarden, 136.f, GloamBossMove::PrismBurrow }, { EGloamFoeKind::FacetWarden, 136.f, GloamBossMove::MineFall },
		{ EGloamFoeKind::GaleRook, 113.f, GloamBossMove::RopeStorm }, { EGloamFoeKind::GaleRook, 113.f, GloamBossMove::ThunderNest }, { EGloamFoeKind::GaleRook, 113.f, GloamBossMove::CrossWind },
		{ EGloamFoeKind::RootGovernor, 144.f, GloamBossMove::LogSaw }, { EGloamFoeKind::RootGovernor, 144.f, GloamBossMove::Heartwood }, { EGloamFoeKind::RootGovernor, 144.f, GloamBossMove::RootFire },
		{ EGloamFoeKind::CenserBear, 147.f, GloamBossMove::IncenseTrail }, { EGloamFoeKind::CenserBear, 147.f, GloamBossMove::PawDrums }, { EGloamFoeKind::CenserBear, 147.f, GloamBossMove::ColdIdol },
		{ EGloamFoeKind::TideEmpress, 131.f, GloamBossMove::ImperialTide }, { EGloamFoeKind::TideEmpress, 131.f, GloamBossMove::PearlEdict }, { EGloamFoeKind::TideEmpress, 131.f, GloamBossMove::ThroneRoom },
		{ EGloamFoeKind::BellDiver, 130.f, GloamBossMove::Descent }, { EGloamFoeKind::BellDiver, 130.f, GloamBossMove::PistonWave }, { EGloamFoeKind::BellDiver, 130.f, GloamBossMove::Countercurrent },
		{ EGloamFoeKind::TangleHart, 128.f, GloamBossMove::AntlerLock }, { EGloamFoeKind::TangleHart, 128.f, GloamBossMove::BriarStag }, { EGloamFoeKind::TangleHart, 128.f, GloamBossMove::GreenHunt },
		{ EGloamFoeKind::PistonDrake, 146.f, GloamBossMove::KilnBlast }, { EGloamFoeKind::PistonDrake, 146.f, GloamBossMove::BrokenValve }, { EGloamFoeKind::PistonDrake, 146.f, GloamBossMove::PitchDrift },
		{ EGloamFoeKind::GlassScorpion, 139.f, GloamBossMove::TwinClaws }, { EGloamFoeKind::GlassScorpion, 139.f, GloamBossMove::ShardWall }, { EGloamFoeKind::GlassScorpion, 139.f, GloamBossMove::VenomDrop },
		{ EGloamFoeKind::MoonHarvester, 110.f, GloamBossMove::HalfMoon }, { EGloamFoeKind::MoonHarvester, 110.f, GloamBossMove::CrescentWaltz }, { EGloamFoeKind::MoonHarvester, 110.f, GloamBossMove::StarRake },
		{ EGloamFoeKind::BlackQuill, 112.f, GloamBossMove::CrossHatch }, { EGloamFoeKind::BlackQuill, 112.f, GloamBossMove::Watermark }, { EGloamFoeKind::BlackQuill, 112.f, GloamBossMove::LastPage },
		{ EGloamFoeKind::WhiteCrucible, 133.f, GloamBossMove::PressureLeak }, { EGloamFoeKind::WhiteCrucible, 133.f, GloamBossMove::Permafrost }, { EGloamFoeKind::WhiteCrucible, 133.f, GloamBossMove::FreezeFrame },
		{ EGloamFoeKind::SaltMatron, 146.f, GloamBossMove::SaltFingers }, { EGloamFoeKind::SaltMatron, 146.f, GloamBossMove::FallingSalt }, { EGloamFoeKind::SaltMatron, 146.f, GloamBossMove::ThinCrust },
		{ EGloamFoeKind::OrchidHydra, 143.f, GloamBossMove::TripleBloom }, { EGloamFoeKind::OrchidHydra, 143.f, GloamBossMove::GrassCrown }, { EGloamFoeKind::OrchidHydra, 143.f, GloamBossMove::Trellis },
		{ EGloamFoeKind::SapphireJudge, 125.f, GloamBossMove::FinalAppeal }, { EGloamFoeKind::SapphireJudge, 125.f, GloamBossMove::Dissent }, { EGloamFoeKind::SapphireJudge, 125.f, GloamBossMove::BrokenSeal },
		{ EGloamFoeKind::BronzeAbbot, 128.f, GloamBossMove::Procession }, { EGloamFoeKind::BronzeAbbot, 128.f, GloamBossMove::PrayerWheel }, { EGloamFoeKind::BronzeAbbot, 128.f, GloamBossMove::HighChorus },
		{ EGloamFoeKind::FlourTitan, 143.f, GloamBossMove::Millstones }, { EGloamFoeKind::FlourTitan, 143.f, GloamBossMove::HotChaff }, { EGloamFoeKind::FlourTitan, 143.f, GloamBossMove::GrindWheel },
		{ EGloamFoeKind::NightPorter, 117.f, GloamBossMove::GateLatch }, { EGloamFoeKind::NightPorter, 117.f, GloamBossMove::SideDoor }, { EGloamFoeKind::NightPorter, 117.f, GloamBossMove::Lockdown },
		{ EGloamFoeKind::SpoolHound, 126.f, GloamBossMove::Tripwire }, { EGloamFoeKind::SpoolHound, 126.f, GloamBossMove::Switchback }, { EGloamFoeKind::SpoolHound, 126.f, GloamBossMove::LiveThread },
		{ EGloamFoeKind::RoyalDrone, 111.f, GloamBossMove::HoneyBomb }, { EGloamFoeKind::RoyalDrone, 111.f, GloamBossMove::WaxSpires }, { EGloamFoeKind::RoyalDrone, 111.f, GloamBossMove::BoilingWax },
		{ EGloamFoeKind::FenOracle, 141.f, GloamBossMove::ReedMaze }, { EGloamFoeKind::FenOracle, 141.f, GloamBossMove::SecondSight }, { EGloamFoeKind::FenOracle, 141.f, GloamBossMove::ColdSmoke },
		{ EGloamFoeKind::IvoryCarver, 152.f, GloamBossMove::ChiselStroke }, { EGloamFoeKind::IvoryCarver, 152.f, GloamBossMove::SplitTooth }, { EGloamFoeKind::IvoryCarver, 152.f, GloamBossMove::SkullWheel },
		{ EGloamFoeKind::KeeperOfDawn, 135.f, GloamBossMove::Sunrise }, { EGloamFoeKind::KeeperOfDawn, 135.f, GloamBossMove::SunPillar }, { EGloamFoeKind::KeeperOfDawn, 135.f, GloamBossMove::HaloBurst },
		{ EGloamFoeKind::BaleenMonarch, 145.f, GloamBossMove::SpoutRun }, { EGloamFoeKind::BaleenMonarch, 145.f, GloamBossMove::UndertowDrums }, { EGloamFoeKind::BaleenMonarch, 145.f, GloamBossMove::WhaleFall },
		{ EGloamFoeKind::VerdigrisLord, 140.f, GloamBossMove::PennyRain }, { EGloamFoeKind::VerdigrisLord, 140.f, GloamBossMove::VerdantRust }, { EGloamFoeKind::VerdigrisLord, 140.f, GloamBossMove::CopperTracks },
		{ EGloamFoeKind::SkiffOfMirrors, 124.f, GloamBossMove::GhostRace }, { EGloamFoeKind::SkiffOfMirrors, 124.f, GloamBossMove::SilverKeel }, { EGloamFoeKind::SkiffOfMirrors, 124.f, GloamBossMove::MirrorVolley },
		{ EGloamFoeKind::PottersBull, 145.f, GloamBossMove::KilnRush }, { EGloamFoeKind::PottersBull, 145.f, GloamBossMove::GlazePool }, { EGloamFoeKind::PottersBull, 145.f, GloamBossMove::ClayFracture },
		{ EGloamFoeKind::ScarletSleeper, 119.f, GloamBossMove::SleepWalk }, { EGloamFoeKind::ScarletSleeper, 119.f, GloamBossMove::PetalDrift }, { EGloamFoeKind::ScarletSleeper, 119.f, GloamBossMove::PollenBlight },
		{ EGloamFoeKind::NorthDuelist, 119.f, GloamBossMove::TrueNorth }, { EGloamFoeKind::NorthDuelist, 119.f, GloamBossMove::NeedleFlurry }, { EGloamFoeKind::NorthDuelist, 119.f, GloamBossMove::FalseBearing },
		{ EGloamFoeKind::DustCantor, 112.f, GloamBossMove::BellDust }, { EGloamFoeKind::DustCantor, 112.f, GloamBossMove::ChoirWings }, { EGloamFoeKind::DustCantor, 112.f, GloamBossMove::QuietHour },
		{ EGloamFoeKind::MotherTallow, 131.f, GloamBossMove::WaxWake }, { EGloamFoeKind::MotherTallow, 131.f, GloamBossMove::LampMarch }, { EGloamFoeKind::MotherTallow, 131.f, GloamBossMove::LanternFeast },
		{ EGloamFoeKind::HookMarshal, 143.f, GloamBossMove::HookSwing }, { EGloamFoeKind::HookMarshal, 143.f, GloamBossMove::DroppedCargo }, { EGloamFoeKind::HookMarshal, 143.f, GloamBossMove::WinchLock },
		{ EGloamFoeKind::DynamoRay, 131.f, GloamBossMove::PowerLoop }, { EGloamFoeKind::DynamoRay, 131.f, GloamBossMove::JumpStart }, { EGloamFoeKind::DynamoRay, 131.f, GloamBossMove::SparkShoal },
		{ EGloamFoeKind::ReedBaron, 131.f, GloamBossMove::LongTongue }, { EGloamFoeKind::ReedBaron, 131.f, GloamBossMove::PadLeap }, { EGloamFoeKind::ReedBaron, 131.f, GloamBossMove::BubbleNest },
		{ EGloamFoeKind::NoonJackal, 129.f, GloamBossMove::NoonShadow }, { EGloamFoeKind::NoonJackal, 129.f, GloamBossMove::HourArc }, { EGloamFoeKind::NoonJackal, 129.f, GloamBossMove::SearingSand },
		{ EGloamFoeKind::FoamSculptor, 123.f, GloamBossMove::BasinFlow }, { EGloamFoeKind::FoamSculptor, 123.f, GloamBossMove::MarbleColumns }, { EGloamFoeKind::FoamSculptor, 123.f, GloamBossMove::LatherBurst },
		{ EGloamFoeKind::BasaltAlbatross, 111.f, GloamBossMove::Breakwater }, { EGloamFoeKind::BasaltAlbatross, 111.f, GloamBossMove::ClifftopGust }, { EGloamFoeKind::BasaltAlbatross, 111.f, GloamBossMove::FeatherFall },
		{ EGloamFoeKind::SulfurWyrm, 129.f, GloamBossMove::VentRake }, { EGloamFoeKind::SulfurWyrm, 129.f, GloamBossMove::SulfurBreath }, { EGloamFoeKind::SulfurWyrm, 129.f, GloamBossMove::FaultLine },
		{ EGloamFoeKind::ScrewPine, 139.f, GloamBossMove::SpiralRoot }, { EGloamFoeKind::ScrewPine, 139.f, GloamBossMove::ThornCage }, { EGloamFoeKind::ScrewPine, 139.f, GloamBossMove::NeedleBed },
		{ EGloamFoeKind::RubyBehemoth, 147.f, GloamBossMove::RedRift }, { EGloamFoeKind::RubyBehemoth, 147.f, GloamBossMove::CrystalShoulder }, { EGloamFoeKind::RubyBehemoth, 147.f, GloamBossMove::ShatterPoint },
		{ EGloamFoeKind::FoldedAdmiral, 117.f, GloamBossMove::PaperSquall }, { EGloamFoeKind::FoldedAdmiral, 117.f, GloamBossMove::FoldLine }, { EGloamFoeKind::FoldedAdmiral, 117.f, GloamBossMove::SparrowDive },
		{ EGloamFoeKind::JarBearer, 144.f, GloamBossMove::HangingJars }, { EGloamFoeKind::JarBearer, 144.f, GloamBossMove::BrokenVessel }, { EGloamFoeKind::JarBearer, 144.f, GloamBossMove::VesselRain },
		{ EGloamFoeKind::ReefSmith, 147.f, GloamBossMove::CoralForge }, { EGloamFoeKind::ReefSmith, 147.f, GloamBossMove::SmithsTongs }, { EGloamFoeKind::ReefSmith, 147.f, GloamBossMove::RedBlow },
		{ EGloamFoeKind::IronHarpoon, 123.f, GloamBossMove::SpearCast }, { EGloamFoeKind::IronHarpoon, 123.f, GloamBossMove::NetClosing }, { EGloamFoeKind::IronHarpoon, 123.f, GloamBossMove::HuntingHorn },
		{ EGloamFoeKind::LaceWeaver, 125.f, GloamBossMove::WindRose }, { EGloamFoeKind::LaceWeaver, 125.f, GloamBossMove::SailCloth }, { EGloamFoeKind::LaceWeaver, 125.f, GloamBossMove::MillRace },
		{ EGloamFoeKind::SpineColossus, 138.f, GloamBossMove::PinCushion }, { EGloamFoeKind::SpineColossus, 138.f, GloamBossMove::BarbStorm }, { EGloamFoeKind::SpineColossus, 138.f, GloamBossMove::NeedleRing },
		{ EGloamFoeKind::FossilQueen, 122.f, GloamBossMove::AmberDrop }, { EGloamFoeKind::FossilQueen, 122.f, GloamBossMove::ResinVeins }, { EGloamFoeKind::FossilQueen, 122.f, GloamBossMove::HiveWake },
		{ EGloamFoeKind::FossilRam, 137.f, GloamBossMove::RamGate }, { EGloamFoeKind::FossilRam, 137.f, GloamBossMove::HornSweep }, { EGloamFoeKind::FossilRam, 137.f, GloamBossMove::WhiteMaze },
		{ EGloamFoeKind::UmbraOracle, 125.f, GloamBossMove::BlackHalo }, { EGloamFoeKind::UmbraOracle, 125.f, GloamBossMove::LunarPull }, { EGloamFoeKind::UmbraOracle, 125.f, GloamBossMove::CrescentRoad },
		{ EGloamFoeKind::CinderIsle, 149.f, GloamBossMove::IslandDrift }, { EGloamFoeKind::CinderIsle, 149.f, GloamBossMove::PumiceRoll }, { EGloamFoeKind::CinderIsle, 149.f, GloamBossMove::SinkHole },
		{ EGloamFoeKind::IndigoSpinner, 117.f, GloamBossMove::DyeThread }, { EGloamFoeKind::IndigoSpinner, 117.f, GloamBossMove::BlueStain }, { EGloamFoeKind::IndigoSpinner, 117.f, GloamBossMove::WeftKnife },
		{ EGloamFoeKind::BladeHeron, 118.f, GloamBossMove::ReedFencing }, { EGloamFoeKind::BladeHeron, 118.f, GloamBossMove::CraneStep }, { EGloamFoeKind::BladeHeron, 118.f, GloamBossMove::ScissorGarden },
		{ EGloamFoeKind::FloeBreaker, 133.f, GloamBossMove::BowWave }, { EGloamFoeKind::FloeBreaker, 133.f, GloamBossMove::IceFracture }, { EGloamFoeKind::FloeBreaker, 133.f, GloamBossMove::FrozenCargo },
		{ EGloamFoeKind::SpiralSinger, 132.f, GloamBossMove::EchoChamber }, { EGloamFoeKind::SpiralSinger, 132.f, GloamBossMove::SonicShell }, { EGloamFoeKind::SpiralSinger, 132.f, GloamBossMove::WhisperWall },
		{ EGloamFoeKind::SawtoothKing, 139.f, GloamBossMove::FrenzyRun }, { EGloamFoeKind::SawtoothKing, 139.f, GloamBossMove::JawClamp }, { EGloamFoeKind::SawtoothKing, 139.f, GloamBossMove::FeedingGround },
		{ EGloamFoeKind::CageMother, 135.f, GloamBossMove::IronBasket }, { EGloamFoeKind::CageMother, 135.f, GloamBossMove::WhitePearls }, { EGloamFoeKind::CageMother, 135.f, GloamBossMove::DredgingHook },
		{ EGloamFoeKind::LightningStag, 132.f, GloamBossMove::SkyBranch }, { EGloamFoeKind::LightningStag, 132.f, GloamBossMove::ForkFlash }, { EGloamFoeKind::LightningStag, 132.f, GloamBossMove::ChargedGround },
		{ EGloamFoeKind::EmeraldMeteor, 123.f, GloamBossMove::StarCrash }, { EGloamFoeKind::EmeraldMeteor, 123.f, GloamBossMove::GreenTail }, { EGloamFoeKind::EmeraldMeteor, 123.f, GloamBossMove::MeteorRain },
		{ EGloamFoeKind::WorldChain, 150.f, GloamBossMove::WorldSink }, { EGloamFoeKind::WorldChain, 150.f, GloamBossMove::BrokenChain }, { EGloamFoeKind::WorldChain, 150.f, GloamBossMove::DeepestDark },
		{ EGloamFoeKind::SootHound, 133.f, GloamBossMove::SootTrail }, { EGloamFoeKind::SootHound, 133.f, GloamBossMove::SmogLeap }, { EGloamFoeKind::SootHound, 133.f, GloamBossMove::CharcoalBite },
		{ EGloamFoeKind::ThornBride, 124.f, GloamBossMove::WeddingCircle }, { EGloamFoeKind::ThornBride, 124.f, GloamBossMove::BriarVeil }, { EGloamFoeKind::ThornBride, 124.f, GloamBossMove::WiltedBouquet },
		{ EGloamFoeKind::OssifiedWhaler, 128.f, GloamBossMove::DeadWater }, { EGloamFoeKind::OssifiedWhaler, 128.f, GloamBossMove::RibBoat }, { EGloamFoeKind::OssifiedWhaler, 128.f, GloamBossMove::WidowGong },
		{ EGloamFoeKind::WardenOfGlass, 121.f, GloamBossMove::GlassBars }, { EGloamFoeKind::WardenOfGlass, 121.f, GloamBossMove::LightCell }, { EGloamFoeKind::WardenOfGlass, 121.f, GloamBossMove::LastWindow },
		{ EGloamFoeKind::Sailmaker, 116.f, GloamBossMove::CanvasRip }, { EGloamFoeKind::Sailmaker, 116.f, GloamBossMove::RiggingKnife }, { EGloamFoeKind::Sailmaker, 116.f, GloamBossMove::LastGust },
		{ EGloamFoeKind::DrownedHeir, 126.f, GloamBossMove::FrostDecree }, { EGloamFoeKind::DrownedHeir, 126.f, GloamBossMove::SilentCourt }, { EGloamFoeKind::DrownedHeir, 126.f, GloamBossMove::IceCoronet },
		{ EGloamFoeKind::BoneNavigator, 131.f, GloamBossMove::BluePassage }, { EGloamFoeKind::BoneNavigator, 131.f, GloamBossMove::PoleStar }, { EGloamFoeKind::BoneNavigator, 131.f, GloamBossMove::IceSounding },
		{ EGloamFoeKind::WestViper, 129.f, GloamBossMove::CompassCoil }, { EGloamFoeKind::WestViper, 129.f, GloamBossMove::Sidewinder }, { EGloamFoeKind::WestViper, 129.f, GloamBossMove::ThunderFangs },
		{ EGloamFoeKind::WhiteNarwhal, 143.f, GloamBossMove::IvoryRush }, { EGloamFoeKind::WhiteNarwhal, 143.f, GloamBossMove::FrostWake }, { EGloamFoeKind::WhiteNarwhal, 143.f, GloamBossMove::TuskDrill },
		{ EGloamFoeKind::StarCradle, 118.f, GloamBossMove::FirstLight }, { EGloamFoeKind::StarCradle, 118.f, GloamBossMove::OrbitNest }, { EGloamFoeKind::StarCradle, 118.f, GloamBossMove::CradleSong },
		{ EGloamFoeKind::PetalRonin, 121.f, GloamBossMove::StoneDraw }, { EGloamFoeKind::PetalRonin, 121.f, GloamBossMove::SilentCut }, { EGloamFoeKind::PetalRonin, 121.f, GloamBossMove::LastPetal },
		{ EGloamFoeKind::SunBelow, 139.f, GloamBossMove::FirstDawn }, { EGloamFoeKind::SunBelow, 139.f, GloamBossMove::SunWheel }, { EGloamFoeKind::SunBelow, 139.f, GloamBossMove::WorldsEnd },
	};

	bool Touches(const FGloamFuse& Mark, const FVector& Hero)
	{
		if (!Mark.bLane) { return FVector::DistSquared2D(Mark.At, Hero) < FMath::Square(GloamFair::OutOfCircle(Mark.Radius)); }
		return FVector::DistSquared2D(FMath::ClosestPointOnSegment(Hero, Mark.At, Mark.To), Hero) < FMath::Square(GloamFair::OutOfLine(Mark.Radius));
	}

	float LandsAt(const FGloamFuse& Mark) { return Mark.Delay + Mark.Fuse; }

	// The time that is left over for whoever stands in the worst place, looks for half a second and walks straight out.
	float LeastSpare(const TArray<FGloamFuse>& Marks, float Body)
	{
		float Least = 9.f;
		TArray<float> Times;
		for (const FGloamFuse& Mark : Marks)
		{
			if (!Mark.bAtHero) { Times.AddUnique(LandsAt(Mark)); }
		}
		for (const float Time : Times)
		{
			TArray<FGloamFuse> Own;
			TArray<FGloamFuse> Near;            // and what lands so soon after that nobody can wait for it
			float Announced = 0.f;
			for (const FGloamFuse& Mark : Marks)
			{
				if (Mark.bAtHero || FMath::Abs(LandsAt(Mark) - Time) > 0.14f) { continue; }
				Near.Add(Mark);
				if (FMath::Abs(LandsAt(Mark) - Time) > 0.02f) { continue; }
				Own.Add(Mark);
				Announced = FMath::Max(Announced, Mark.Delay);
			}
			auto Struck = [](const TArray<FGloamFuse>& List, const FVector& At)
			{
				return List.ContainsByPredicate([&At](const FGloamFuse& Mark) { return Touches(Mark, At); });
			};
			for (double X = -1300.0; X <= 1300.0; X += 100.0)
			{
				for (double Y = -1300.0; Y <= 1300.0; Y += 100.0)
				{
					const FVector From(X, Y, 0.0);
					if (From.Size2D() < Body + 32.0 || !Struck(Own, From)) { continue; }
					float Way = 0.f;
					for (bool bOut = false; !bOut && Way < 1000.f;)
					{
						Way += 20.f;
						for (int32 Turn = 0; Turn < 24 && !bOut; ++Turn)
						{
							const FVector To = From + GloamFoeTools::Way(Turn * 15.f) * Way;
							bOut = To.Size2D() >= Body + 32.0 && !Struck(Near, To);
						}
					}
					Least = FMath::Min(Least, Time - Announced - GloamFair::FairReaction - Way / GloamFair::WalkSpeed);
				}
			}
		}
		return Least;
	}

	// How many places there are from which no walk at 500 cm/s gets through the whole pattern. Backwards from its end, on a grid.
	int32 DeadPlaces(const TArray<FGloamFuse>& Marks, float Body)
	{
		constexpr int32 Half = 68;
		constexpr int32 Side = 2 * Half + 1;
		constexpr float Cell = 25.f;
		constexpr float Step = Cell / GloamFair::WalkSpeed;
		auto Place = [](int32 X, int32 Y) { return FVector((X - Half) * Cell, (Y - Half) * Cell, 0.0); };
		TArray<uint8> Free;
		Free.Init(1, Side * Side);
		for (int32 i = 0; i < Free.Num(); ++i) { Free[i] = Place(i / Side, i % Side).Size2D() < Body + 32.f ? 0 : 1; }
		TArray<uint8> Safe = Free;
		TArray<uint8> Next;
		float End = 0.f;
		for (const FGloamFuse& Mark : Marks) { End = FMath::Max(End, LandsAt(Mark)); }
		for (int32 Beat = FMath::FloorToInt32(End / Step) + 1; Beat > FMath::FloorToInt32(GloamFair::FairReaction / Step); --Beat)
		{
			Next = Safe;
			for (int32 X = 0; X < Side; ++X)
			{
				for (int32 Y = 0; Y < Side; ++Y)
				{
					const int32 i = X * Side + Y;
					if (Safe[i] || !Free[i]) { continue; }
					Next[i] = (X > 0 && Safe[i - Side]) || (X < Side - 1 && Safe[i + Side]) || (Y > 0 && Safe[i - 1]) || (Y < Side - 1 && Safe[i + 1]) ? 1 : 0;
				}
			}
			Swap(Safe, Next);
			for (const FGloamFuse& Mark : Marks)
			{
				const float Time = LandsAt(Mark);
				if (Mark.bAtHero || Time <= (Beat - 1) * Step || Time > Beat * Step) { continue; }
				for (int32 i = 0; i < Safe.Num(); ++i)
				{
					if (Safe[i] && Touches(Mark, Place(i / Side, i % Side))) { Safe[i] = 0; }
				}
			}
		}
		int32 Dead = 0;
		for (int32 i = 0; i < Safe.Num(); ++i)
		{
			if (Free[i] && !Safe[i] && FMath::Abs(i / Side - Half) < 52 && FMath::Abs(i % Side - Half) < 52) { ++Dead; }
		}
		return Dead;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBossFightsTest, "Gloamdelve.Foes.BossFights", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamBossFightsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBossMoodsTestLocal;
	TestTrue(TEXT("At least six moods"), static_cast<int32>(EGloamBossMood::Count) - 1 >= 6);
	for (int32 i = 1; i < static_cast<int32>(EGloamBossMood::Count); ++i)
	{
		TestFalse(TEXT("Every mood has its line"), GloamBossMoods::MoodLine(static_cast<EGloamBossMood>(i)).IsEmpty());
	}
	const FRandomStream Dice(77);
	for (const EGloamFoeKind Kind : Everyone)
	{
		const FString Name = NameOf(Kind);
		TArray<TArray<int32>> Sets;
		GloamBossMoods::AllSets(Kind, Sets);
		TArray<int32> New;
		GloamBossMoods::NewMoves(Kind, New);
		TestEqual(*(Name + TEXT(": new attacks")), New.Num(), GloamGatekeepers::IsKeeper(Kind) || Kind == EGloamFoeKind::MayorOfTin || Kind == EGloamFoeKind::TheDream ? 7 : 4);
		TSet<FString> SetsSeen;
		TSet<FString> PairsSeen;                // set and mood
		TSet<FString> OrdersSeen;               // and the order of all three thirds
		int32 MoodsSeen[static_cast<int32>(EGloamBossMood::Count)] = {};
		int32 Fights = 0;
		int32 SameMood = 0;
		int32 SameSet = 0;
		int32 BadOrder = 0;
		double Shared = 0.0;                    // of the attacks of two fights in a row, how many are in both
		for (int32 Career = 0; Career < 300; ++Career)
		{
			FGloamBossPast Past;
			for (int32 Fight = 0; Fight < 6; ++Fight)
			{
				const FGloamBossPlan Plan = GloamBossMoods::Draw(Dice.RandHelper(1 << 30), Kind, Past);
				++Fights;
				for (int32 Back = 0; Back < 2 && Back < Past.Fights.Num(); ++Back)
				{
					SameMood += Past.Fights[Back].Mood == Plan.Mood ? 1 : 0;
					SameSet += Past.Fights[Back].Moves == Plan.Moves ? 1 : 0;
				}
				if (Past.Fights.Num() > 0)
				{
					int32 Both = 0;
					for (const int32 Move : Plan.Moves) { Both += Past.Fights[0].Moves.Contains(Move) ? 1 : 0; }
					Shared += static_cast<double>(Both) / FMath::Max(Plan.Moves.Num(), 1);
				}
				for (int32 Third = 0; Third < 3; ++Third)
				{
					const TArray<int32>& Round = Plan.Order[Third];
					bool bGood = Round.Num() == Plan.Moves.Num() + 1;
					for (const int32 Move : Plan.Moves) { bGood &= Round.Contains(Move); }
					for (int32 i = 0; i < Round.Num(); ++i) { bGood &= Round[i] != Round[(i + 1) % Round.Num()]; }
					for (int32 Before = 0; Before < Third; ++Before) { bGood &= !GloamBossMoods::SameRound(Round, Plan.Order[Before]); }
					BadOrder += bGood ? 0 : 1;
				}
				++MoodsSeen[static_cast<int32>(Plan.Mood)];
				const FString Set = KeyOf(Plan.Moves);
				const FString Pair = Set + GloamBossMoods::MoodName(Plan.Mood);
				SetsSeen.Add(Set);
				PairsSeen.Add(Pair);
				OrdersSeen.Add(Pair + KeyOf(Plan.Order[0]) + TEXT("|") + KeyOf(Plan.Order[1]) + TEXT("|") + KeyOf(Plan.Order[2]));
				Past.Note(Plan);
			}
		}
		TestEqual(*(Name + TEXT(": a mood of one of the last two fights again")), SameMood, 0);
		TestEqual(*(Name + TEXT(": a set of one of the last two fights again")), SameSet, 0);
		TestEqual(*(Name + TEXT(": an order that repeats an attack, leaves one out or is the one of another third")), BadOrder, 0);
		TestEqual(*(Name + TEXT(": every set comes up")), SetsSeen.Num(), Sets.Num());
		for (int32 i = 1; i < static_cast<int32>(EGloamBossMood::Count); ++i)
		{
			TestTrue(*(Name + TEXT(": every mood comes up")), MoodsSeen[i] > Fights / (4 * static_cast<int32>(EGloamBossMood::Count)));
		}
		TestTrue(*(Name + TEXT(": at least sixty kinds of fight")), PairsSeen.Num() >= 60);
		TestTrue(*(Name + TEXT(": hardly two fights with the same course")), OrdersSeen.Num() > Fights * 95 / 100);
		AddInfo(FString::Printf(TEXT("%s: %d sets of attacks x %d moods, %d of them seen in %d fights, %d different courses. Two fights in a row share %.0f%% of their attacks"),
			*Name, Sets.Num(), static_cast<int32>(EGloamBossMood::Count) - 1, PairsSeen.Num(), Fights, OrdersSeen.Num(), 100.0 * Shared / (Fights - 300)));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamBossPatternsTest, "Gloamdelve.Foes.BossPatterns", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamBossPatternsTest::RunTest(const FString& Parameters)
{
	using namespace GloamBossMoodsTestLocal;
	for (const FScored& One : Scored)
	{
		const FString Name = GloamBossMoods::MoveName(One.Kind, One.Move);
		float Spare = 9.f;
		int32 Dead = 0;
		int32 Most = 0;
		float Longest = 0.f;
		for (int32 Stage = 0; Stage < 3; ++Stage)
		{
			const float Said = GloamBossMoods::ScoreSeconds(One.Move, Stage);
			// Day Line at an oblique angle can pin the hero against the dial.
			// Keep the adverse layouts found in the open-floor stress run.
			constexpr int32 Layouts[] = { 0, 2, 10, 53, 55, 56 };
			const int32 Tries = One.Move == GloamBossMove::DayLine ? 4 * static_cast<int32>(UE_ARRAY_COUNT(Layouts)) : 4;
			for (int32 Try = 0; Try < Tries; ++Try)
			{
				const float Far[] = { One.Body + 40.f, 350.f, 600.f, 900.f };
				const FRandomStream Dice(100 * One.Move + 10 * Stage + Try % 4 + 500003 * Layouts[Try / 4]);
				FGloamScoreIn In;
				In.Body = One.Body;
				In.Stage = Stage;
				const float Yaw = Dice.FRandRange(0.f, 360.f);
				In.Hero = GloamFoeTools::Way(Yaw) * Far[Try % 4];
				TArray<FGloamFuse> Marks;
				GloamBossMoods::Write(One.Move, In, Dice, Marks);
				TestTrue(*(Name + TEXT(": it has marks")), Marks.Num() > 0);
				TestTrue(*(Name + TEXT(": the blow lasts until the last mark has landed")), GloamBossMoods::Length(Marks) <= Said + 0.01f);
				Marks.RemoveAll([](const FGloamFuse& Mark) { return Mark.Lays != EGloamBossFloor::None; });      // water and oil hurt nobody
				TestTrue(*(Name + TEXT(": something of it strikes")), Marks.Num() > 0);
				for (const FGloamFuse& Mark : Marks)
				{
					const float Way = Mark.bLane ? GloamFair::OutOfLine(Mark.Radius) : GloamFair::OutOfCircle(Mark.Radius);
					TestTrue(*(Name + TEXT(": time to walk out of each mark")), Mark.Fuse >= GloamFair::Needs(Way));
				}
				Most = FMath::Max(Most, Marks.Num());
				Longest = FMath::Max(Longest, GloamBossMoods::Length(Marks));
				Spare = FMath::Min(Spare, LeastSpare(Marks, One.Body));
				Dead = FMath::Max(Dead, DeadPlaces(Marks, One.Body));
			}
		}
		TestTrue(*(Name + TEXT(": half a second to look, and time left over")), Spare >= 0.f);
		TestEqual(*(Name + TEXT(": places without a way through")), Dead, 0);
		AddInfo(FString::Printf(TEXT("%s: at most %d marks in %.1f s, %.2f s to spare in the worst place"), *Name, Most, Longest, Spare));
	}
	// Turned over twice, everything is back where it was, and as far from the middle as before.
	const FVector Through(100.0, -40.0, 0.0);
	const FVector Point(730.0, 210.0, 0.0);
	const FVector Once = GloamBossMoods::MirrorAt(Point, Through, 33.f);
	TestTrue(TEXT("Mirrored at the same distance"), FMath::IsNearlyEqual(FVector::Dist2D(Once, Through), FVector::Dist2D(Point, Through), 0.1));
	TestTrue(TEXT("Mirrored twice"), GloamBossMoods::MirrorAt(Once, Through, 33.f).Equals(Point, 0.1));
	return true;
}

#endif
