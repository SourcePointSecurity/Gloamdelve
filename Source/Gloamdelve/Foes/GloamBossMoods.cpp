#include "GloamBossMoods.h"
#include "GloamGatekeepers.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBosses.h"
#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "GloamBossMoods"

namespace GloamBossMoodsLocal
{
	// ---- The scores. Each number is the warning, half width or radius of a mark.
	// A hero beside the dial needs room to turn back through the gap
	// before the crosswise band arrives, even when the dial blocks one side.
	constexpr float SlabHalf = 210.f;
	constexpr float SlabFuse = 1.3f;
	constexpr float SlabBeat = 1.f;
	constexpr float PlumbRadius = 135.f;
	constexpr float PlumbFuse = 1.f;
	constexpr float PlumbBeat = 0.13f;
	constexpr float VaultRadius = 250.f;
	constexpr float VaultFuse = 1.2f;
	constexpr float VaultCrouch = 0.6f;         // of the fuse: then it is in the air
	constexpr float VaultAir = 0.58f;
	constexpr float FootRadius = 130.f;
	constexpr float FootFuse = 0.9f;
	constexpr float ThornRadius = 95.f;
	constexpr float ThornFuse = 0.8f;
	constexpr float ThornBeat = 0.3f;
	constexpr float RootFuse = 1.f;
	constexpr float RootBeat = 0.45f;
	constexpr float LeafHalf = 85.f;
	constexpr float LeafFuse = 1.05f;
	constexpr float LeafBeat = 0.8f;
	constexpr float SkipRadius = 165.f;
	constexpr float SkipFuse = 1.05f;
	constexpr float SkipBeat = 0.28f;
	constexpr float LashHalf = 55.f;
	constexpr float LashFuse = 1.f;
	constexpr float LashBeat = 0.95f;
	constexpr float BandHalf = 100.f;
	constexpr float BandFuse = 1.2f;
	constexpr float BandBeat = 0.34f;
	constexpr float BandGap = 215.f;            // from the middle of the gap to the end of the mark
	constexpr float CrownRadius = 150.f;
	constexpr float CrownAt = 440.f;
	constexpr float CrownHeart = 195.f;
	constexpr float CrownFuse = 1.1f;
	constexpr float RayHalf = 36.f;
	constexpr float RayFuse = 1.1f;
	constexpr float RayTurn = 0.18f;            // each leg after a wall comes this much later
	constexpr float KeyRadius = 150.f;
	constexpr float KeyGap = 300.f;
	constexpr float KeyFuse = 1.1f;
	constexpr float KeyBeat = 0.95f;
	constexpr float StarHalf = 45.f;
	constexpr float StarFuse = 1.f;
	constexpr float StarBeat = 0.75f;
	constexpr float BankRadius = 100.f;
	constexpr float BankFuse = 1.1f;
	constexpr float BankLump = 150.f;
	constexpr float BankLumpFuse = 1.05f;

	// ---- What is thrown.
	constexpr float SparkSpeed = 340.f;
	constexpr float SparkRadius = 18.f;
	constexpr float SparkFrom = 60.f;           // outside his body
	constexpr float SparkBeat = 0.13f;
	constexpr float SparkStep = 23.f;           // degrees
	constexpr int32 SparkCount = 16;            // once round
	constexpr float VoiceSpeed = 400.f;
	constexpr float VoiceRadius = 22.f;
	constexpr float VoiceWarning = 0.9f;
	constexpr float VoiceHome = 1.5f;
	constexpr int32 VoiceCount = 10;
	constexpr float VoiceSecond = 0.95f;        // the second ring, marked for as long as the first
	constexpr float LumpSpeed = 360.f;
	constexpr float LumpRadius = 26.f;
	constexpr float LumpWarning = 0.9f;
	constexpr int32 LumpCount = 9;
	constexpr float ClinkerRadius = 115.f;
	constexpr float ClinkerFuse = 0.85f;
	constexpr float BallHalf = 44.f;
	constexpr float BallSpeed = 430.f;
	constexpr float BallWarning = 1.f;
	constexpr float BallSeconds = 4.6f;
	constexpr float BallFrom = 95.f;            // outside its body
	constexpr float BallFar = 980.f;

	// ---- The moods.
	constexpr float EarlyTurns[2] = { 0.85f, 0.55f };
	constexpr float UsualTurns[2] = { 0.66f, 0.33f };
	constexpr float PlatesShut = 0.7f;          // of a blow while the plates are shut
	constexpr float PlatesOpen = 1.5f;
	constexpr float CallEvery = 13.f;
	constexpr int32 MostCalled = 4;
	constexpr float LightRadius = 105.f;
	constexpr float LightSpeed = 120.f;
	constexpr float LightWarm = 1.4f;           // it is there, but does not burn yet
	constexpr float LightApart = 480.f;         // from the hero, when it comes
	constexpr float LightRest = 0.9f;
	constexpr float EchoGap = 0.15f;
	constexpr float EchoTilt = 22.5f;           // the mirror stands a little aslant, or an even pattern would be its own mirror image
	constexpr int32 MostEchoes = 45;
	constexpr float EchoReach = 2.f;            // seconds; marks that come later than this are not answered
	constexpr float SmoulderRadius = 80.f;
	constexpr float SmoulderSeconds = 4.f;

	using namespace GloamFair;
	// Half a second to see the mark, then a walk at 500 out of it: Needs(way) is the shortest warning.
	static_assert(SlabFuse >= Needs(OutOfLine(SlabHalf)), "Day line: 231 to walk, 0.97 of 1.30 s");
	static_assert(PlumbFuse >= Needs(OutOfCircle(PlumbRadius)), "Plumb spiral: 145, 0.79 of 1.00 s");
	static_assert(VaultFuse >= Needs(OutOfCircle(VaultRadius)), "Vault: 260, 1.02 of 1.20 s");
	static_assert(FootFuse >= Needs(OutOfCircle(FootRadius)), "Its feet: 140, 0.78 of 0.90 s");
	static_assert(ThornFuse >= Needs(OutOfCircle(ThornRadius)), "Thorns: 105, 0.71 of 0.80 s");
	static_assert(WalkSpeed * ThornFuse > 2.f * OutOfCircle(ThornRadius), "Thorns: whoever walks on leaves the last one 400 behind, 105 are needed");
	static_assert(RootFuse >= Needs(OutOfLine(60.f)), "Root: 81, 0.66 of 1.00 s");
	static_assert(LeafFuse >= Needs(OutOfLine(LeafHalf)), "Leaves: 106, 0.71 of 1.05 s");
	static_assert(SkipFuse >= Needs(OutOfCircle(SkipRadius)), "Skipping lamp: 175, 0.85 of 1.05 s");
	static_assert(LashFuse >= Needs(OutOfLine(LashHalf) * 2.f), "Lash: 76, twice that close to him where the three meet, 0.80 of 1.00 s");
	static_assert(BandFuse >= Needs(OutOfLine(BandHalf)), "Tide: 121, 0.74 of 1.20 s");
	static_assert(BandGap > OutOfLine(BandHalf) + 60.f, "Tide: the gap leaves 188 of free floor");
	static_assert(CrownFuse >= Needs(OutOfCircle(CrownRadius)), "Crown: 160, 0.82 of 1.10 s");
	static_assert(CrownAt - OutOfCircle(CrownRadius) > OutOfCircle(CrownHeart) + 60.f, "Crown: between ring and middle a line stays free, 205 to 280");
	static_assert(RayFuse >= Needs(OutOfLine(RayHalf)), "Prism: 57, 0.61 of 1.10 s");
	static_assert(KeyFuse >= Needs(OutOfCircle(KeyRadius)), "Keys: 160, 0.82 of 1.10 s");
	static_assert(KeyGap > OutOfCircle(KeyRadius) + 100.f, "Keys: the middle of a black key is 140 away from the marks of the white ones");
	static_assert(StarFuse >= Needs(OutOfLine(StarHalf) * 1.42f), "Star: 94 where the two lines cross, 0.69 of 1.00 s");
	static_assert(BankFuse >= Needs(OutOfCircle(BankRadius)), "Banked embers: 110, 0.72 of 1.10 s");
	static_assert(BankLumpFuse >= Needs(OutOfCircle(BankLump)), "The coal between them: 160, 0.82 of 1.05 s");
	// Sparks: rays 23 degrees apart. The first that comes near the hero is the fourth, 0.39 s after the first; from 250 on it flies
	// another 0.2 s, and one step of 50 to the side is enough. That close the rays are 100 apart, as wide as an ember and a body.
	static_assert(3.f * SparkBeat + 0.2f >= FairReaction + 0.05f, "Sparks: 0.59 s to see it coming");
	static_assert(VoiceWarning >= Needs(VoiceRadius + HeroRadius), "Voices: 54, 0.61 of 0.90 s");
	static_assert(LumpWarning >= Needs(LumpRadius + HeroRadius), "Clinker: 58, 0.62 of 0.90 s");
	static_assert(ClinkerFuse >= Needs(OutOfCircle(ClinkerRadius)), "Where a lump bursts: 125, 0.75 of 0.85 s");
	static_assert(BallSpeed < WalkSpeed, "Governor: nobody is overtaken by a ball");
	static_assert(BallWarning >= Needs(OutOfRush(BallHalf, 0.f)), "Governor: 76, 0.65 of 1.00 s");
	static_assert(Leaves(OutOfCircle(LightRadius), LightWarm, LightSpeed), "Wandering light: 115 of 456, even if it drifts the same way");

	// ---- What each boss can draw from.
	struct FPool
	{
		EGloamFoeKind Kind;
		int32 Old[4];                           // zero: none
		int32 OldTaken;
		int32 New[7];                           // zero: none
		int32 NewTaken;                         // fewer than there are, so that some always wait for another day
	};

	const FPool* PoolOf(EGloamFoeKind Kind)
	{
		using namespace GloamBossMove;
		static const FPool Pools[] = {
			{ EGloamFoeKind::OldMeridian,    { Sweep, Stamp, Weights, 0 },               2, { DayLine, PlumbSpiral, Vault, LiveLevel }, 3 },
			{ EGloamFoeKind::Underbloom,     { VineRows, SporePools, Brood, Inhale },    3, { Thorns, RootFork, LeafWheel, SapFire }, 3 },
			{ EGloamFoeKind::Lampwright,     { Swing, Triangle, Hammer, 0 },             2, { LampSkip, SparkWheel, Lash, OilRing }, 3 },
			{ EGloamFoeKind::MotherNacre,    { Charge, Pearls, Claws, Undertow },        3, { TideBand, PearlCrown, Prism, Streams }, 3 },
			{ EGloamFoeKind::ChoirmasterEbb, { Rings, Cones, Lines, Baton },             3, { Keys, Star, Voices, HighTide }, 3 },
			{ EGloamFoeKind::OrphanEngine,   { Vents, Coal, Stomp, Shunt },              3, { Governor, Banked, Clinker, Quench }, 3 },
			{ EGloamFoeKind::MayorOfTin,     { 0, 0, 0, 0 },                             0, { TramLine, ClockHands, Carousel, Overture, ByLaw, March, WireFall }, 5 },
			{ EGloamFoeKind::TheDream,       { 0, 0, 0, 0 },                             0, { FoldingWalls, OpenDoor, TossedThings, Memories, Breath, Lullaby, MistCall }, 5 },
			{ EGloamFoeKind::KilnCaptain, {}, 0, { AnchorFall, CinderTrain, CrucibleMouth, OilRing, Clinker, Quench, LampSkip }, 5 },
			{ EGloamFoeKind::OrchardWidow, {}, 0, { SilkCradle, BlackOrchard, CrookedWeb, Thorns, LeafWheel, RootFork, SapFire }, 5 },
			{ EGloamFoeKind::FerrymanOfRime, {}, 0, { FerryWake, OarsDown, PackIce, TideBand, HighTide, OpenDoor, FoldingWalls }, 5 },
			{ EGloamFoeKind::MoonBroker, {}, 0, { Counterweight, SilverRain, DebtCollector, Governor, Keys, ByLaw, ClockHands }, 5 },
			{ EGloamFoeKind::OssuarySaint, {}, 0, { BoneChoir, Pallbearers, LastRites, Voices, Star, Lullaby, Thorns }, 5 },
			{ EGloamFoeKind::WireMother, {}, 0, { Shuttle, SplitCircuit, CopperWarp, WireFall, Streams, Prism, LiveLevel }, 5 },
			{ EGloamFoeKind::PageTurner, {}, 0, { Blotter, TurnLeaf, Redaction, Keys, OpenDoor, PlumbSpiral, Voices }, 5 },
			{ EGloamFoeKind::CombRegent, {}, 0, { BroodCells, WaxHive, StingFlight, SparkWheel, OilRing, Thorns, PearlCrown }, 5 },
			{ EGloamFoeKind::ChainStar, {}, 0, { LockChain, PrisonBars, BlackOrbit, Governor, LiveLevel, ClockHands, PlumbSpiral }, 5 },
			{ EGloamFoeKind::MireBeacon, {}, 0, { FenLures, MarshGas, WickTrail, Thorns, Streams, TideBand, PearlCrown }, 5 },
			{ EGloamFoeKind::RibKing, {}, 0, { Stampede, JawTrap, Vertebrae, Vault, Lash, Clinker, RootFork }, 5 },
			{ EGloamFoeKind::WellSinger, {}, 0, { Undertone, SoundWaves, Counterpoint, Overture, Star, Voices, HighTide }, 5 },
			{ EGloamFoeKind::ShardHeron, {}, 0, { SpearDive, IcePins, CrystalFan, Prism, Vault, Lash, Streams }, 5 },
			{ EGloamFoeKind::TarAdmiral, {}, 0, { BlackFleet, BilgeFire, Broadside, Clinker, Banked, Quench, LampSkip }, 5 },
			{ EGloamFoeKind::EclipseTwin, {}, 0, { BlackNoon, TwinHands, Sundown, DayLine, ClockHands, Governor, WireFall }, 5 },
			{ EGloamFoeKind::LastAurora, {}, 0, { ColourTide, SkyRibbon, StarNursery, HighTide, SparkWheel, Prism, Voices }, 5 },
			{ EGloamFoeKind::SableMaw, {}, 0, { InkSpill, Floodplain, SnapTrap, TideBand, PearlCrown, Streams, Vault }, 5 },
			{ EGloamFoeKind::FacetWarden, {}, 0, { DiamondCut, PrismBurrow, MineFall, Prism, PlumbSpiral, Clinker, ByLaw }, 5 },
			{ EGloamFoeKind::GaleRook, {}, 0, { RopeStorm, ThunderNest, CrossWind, Lash, Star, SparkWheel, HighTide }, 5 },
			{ EGloamFoeKind::RootGovernor, {}, 0, { LogSaw, Heartwood, RootFire, RootFork, SapFire, Thorns, Governor }, 5 },
			{ EGloamFoeKind::CenserBear, {}, 0, { IncenseTrail, PawDrums, ColdIdol, Vault, PearlCrown, Lullaby, Breath }, 5 },
			{ EGloamFoeKind::TideEmpress, {}, 0, { ImperialTide, PearlEdict, ThroneRoom, HighTide, Keys, Prism, ClockHands }, 5 },
			{ EGloamFoeKind::BellDiver, {}, 0, { Descent, PistonWave, Countercurrent, Vault, LiveLevel, PlumbSpiral, HighTide }, 5 },
			{ EGloamFoeKind::TangleHart, {}, 0, { AntlerLock, BriarStag, GreenHunt, Thorns, RootFork, LeafWheel, March }, 5 },
			{ EGloamFoeKind::PistonDrake, {}, 0, { KilnBlast, BrokenValve, PitchDrift, OilRing, Quench, Clinker, Banked }, 5 },
			{ EGloamFoeKind::GlassScorpion, {}, 0, { TwinClaws, ShardWall, VenomDrop, Prism, Lash, Vault, Streams }, 5 },
			{ EGloamFoeKind::MoonHarvester, {}, 0, { HalfMoon, CrescentWaltz, StarRake, Star, DayLine, ClockHands, Breath }, 5 },
			{ EGloamFoeKind::BlackQuill, {}, 0, { CrossHatch, Watermark, LastPage, Keys, ByLaw, OpenDoor, Thorns }, 5 },
			{ EGloamFoeKind::WhiteCrucible, {}, 0, { PressureLeak, Permafrost, FreezeFrame, Quench, Prism, TideBand, WireFall }, 5 },
			{ EGloamFoeKind::SaltMatron, {}, 0, { SaltFingers, FallingSalt, ThinCrust, Clinker, PlumbSpiral, FoldingWalls, Vault }, 5 },
			{ EGloamFoeKind::OrchidHydra, {}, 0, { TripleBloom, GrassCrown, Trellis, LeafWheel, Thorns, SapFire, Lullaby }, 5 },
			{ EGloamFoeKind::SapphireJudge, {}, 0, { FinalAppeal, Dissent, BrokenSeal, ByLaw, PearlCrown, HighTide, Prism }, 5 },
			{ EGloamFoeKind::BronzeAbbot, {}, 0, { Procession, PrayerWheel, HighChorus, Voices, Overture, Governor, March }, 5 },
			{ EGloamFoeKind::FlourTitan, {}, 0, { Millstones, HotChaff, GrindWheel, Banked, Governor, SparkWheel, Clinker }, 5 },
			{ EGloamFoeKind::NightPorter, {}, 0, { GateLatch, SideDoor, Lockdown, OpenDoor, FoldingWalls, ClockHands, DayLine }, 5 },
			{ EGloamFoeKind::SpoolHound, {}, 0, { Tripwire, Switchback, LiveThread, Lash, WireFall, Streams, Vault }, 5 },
			{ EGloamFoeKind::RoyalDrone, {}, 0, { HoneyBomb, WaxSpires, BoilingWax, OilRing, LeafWheel, Vault, Thorns }, 5 },
			{ EGloamFoeKind::FenOracle, {}, 0, { ReedMaze, SecondSight, ColdSmoke, HighTide, Voices, Streams, Lullaby }, 5 },
			{ EGloamFoeKind::IvoryCarver, {}, 0, { ChiselStroke, SplitTooth, SkullWheel, Vault, March, Clinker, DayLine }, 5 },
			{ EGloamFoeKind::KeeperOfDawn, {}, 0, { Sunrise, SunPillar, HaloBurst, Prism, Star, SparkWheel, DayLine }, 5 },
			{ EGloamFoeKind::BaleenMonarch, {}, 0, { SpoutRun, UndertowDrums, WhaleFall, Streams, HighTide, Vault, PearlCrown }, 5 },
			{ EGloamFoeKind::VerdigrisLord, {}, 0, { PennyRain, VerdantRust, CopperTracks, Thorns, LiveLevel, SparkWheel, Keys }, 5 },
			{ EGloamFoeKind::SkiffOfMirrors, {}, 0, { GhostRace, SilverKeel, MirrorVolley, OpenDoor, ClockHands, Prism, Voices }, 5 },
			{ EGloamFoeKind::PottersBull, {}, 0, { KilnRush, GlazePool, ClayFracture, Vault, Clinker, Banked, Governor }, 5 },
			{ EGloamFoeKind::ScarletSleeper, {}, 0, { SleepWalk, PetalDrift, PollenBlight, Thorns, RootFork, LeafWheel, Lullaby }, 5 },
			{ EGloamFoeKind::NorthDuelist, {}, 0, { TrueNorth, NeedleFlurry, FalseBearing, DayLine, Lash, ClockHands, Prism }, 5 },
			{ EGloamFoeKind::DustCantor, {}, 0, { BellDust, ChoirWings, QuietHour, Voices, HighTide, Star, Breath }, 5 },
			{ EGloamFoeKind::MotherTallow, {}, 0, { WaxWake, LampMarch, LanternFeast, OilRing, LampSkip, SparkWheel, Breath }, 5 },
			{ EGloamFoeKind::HookMarshal, {}, 0, { HookSwing, DroppedCargo, WinchLock, Lash, Governor, Vault, FoldingWalls }, 5 },
			{ EGloamFoeKind::DynamoRay, {}, 0, { PowerLoop, JumpStart, SparkShoal, LiveLevel, Streams, Prism, WireFall }, 5 },
			{ EGloamFoeKind::ReedBaron, {}, 0, { LongTongue, PadLeap, BubbleNest, Vault, PearlCrown, LeafWheel, Thorns }, 5 },
			{ EGloamFoeKind::NoonJackal, {}, 0, { NoonShadow, HourArc, SearingSand, DayLine, PlumbSpiral, SparkWheel, Lash }, 5 },
			{ EGloamFoeKind::FoamSculptor, {}, 0, { BasinFlow, MarbleColumns, LatherBurst, Streams, LeafWheel, TideBand, Breath }, 5 },
			{ EGloamFoeKind::BasaltAlbatross, {}, 0, { Breakwater, ClifftopGust, FeatherFall, Vault, Star, HighTide, ClockHands }, 5 },
			{ EGloamFoeKind::SulfurWyrm, {}, 0, { VentRake, SulfurBreath, FaultLine, Quench, Banked, Clinker, OilRing }, 5 },
			{ EGloamFoeKind::ScrewPine, {}, 0, { SpiralRoot, ThornCage, NeedleBed, Thorns, LeafWheel, RootFork, Governor }, 5 },
			{ EGloamFoeKind::RubyBehemoth, {}, 0, { RedRift, CrystalShoulder, ShatterPoint, Clinker, Vault, FoldingWalls, PlumbSpiral }, 5 },
			{ EGloamFoeKind::FoldedAdmiral, {}, 0, { PaperSquall, FoldLine, SparrowDive, OpenDoor, LeafWheel, Keys, March }, 5 },
			{ EGloamFoeKind::JarBearer, {}, 0, { HangingJars, BrokenVessel, VesselRain, PlumbSpiral, TideBand, Vault, Clinker }, 5 },
			{ EGloamFoeKind::ReefSmith, {}, 0, { CoralForge, SmithsTongs, RedBlow, Vault, Quench, Clinker, SparkWheel }, 5 },
			{ EGloamFoeKind::IronHarpoon, {}, 0, { SpearCast, NetClosing, HuntingHorn, Lash, HighTide, Vault, Streams }, 5 },
			{ EGloamFoeKind::LaceWeaver, {}, 0, { WindRose, SailCloth, MillRace, LeafWheel, ClockHands, Star, FoldingWalls }, 5 },
			{ EGloamFoeKind::SpineColossus, {}, 0, { PinCushion, BarbStorm, NeedleRing, Thorns, PearlCrown, RootFork, LeafWheel }, 5 },
			{ EGloamFoeKind::FossilQueen, {}, 0, { AmberDrop, ResinVeins, HiveWake, OilRing, PlumbSpiral, Vault, Thorns }, 5 },
			{ EGloamFoeKind::FossilRam, {}, 0, { RamGate, HornSweep, WhiteMaze, Vault, DayLine, March, Clinker }, 5 },
			{ EGloamFoeKind::UmbraOracle, {}, 0, { BlackHalo, LunarPull, CrescentRoad, Breath, Star, DayLine, Lullaby }, 5 },
			{ EGloamFoeKind::CinderIsle, {}, 0, { IslandDrift, PumiceRoll, SinkHole, Vault, Clinker, Banked, PlumbSpiral }, 5 },
			{ EGloamFoeKind::IndigoSpinner, {}, 0, { DyeThread, BlueStain, WeftKnife, Streams, Keys, RootFork, ClockHands }, 5 },
			{ EGloamFoeKind::BladeHeron, {}, 0, { ReedFencing, CraneStep, ScissorGarden, Vault, Lash, DayLine, March }, 5 },
			{ EGloamFoeKind::FloeBreaker, {}, 0, { BowWave, IceFracture, FrozenCargo, TideBand, FoldingWalls, March, Quench }, 5 },
			{ EGloamFoeKind::SpiralSinger, {}, 0, { EchoChamber, SonicShell, WhisperWall, Voices, HighTide, Overture, Star }, 5 },
			{ EGloamFoeKind::SawtoothKing, {}, 0, { FrenzyRun, JawClamp, FeedingGround, Vault, Lash, March, Breath }, 5 },
			{ EGloamFoeKind::CageMother, {}, 0, { IronBasket, WhitePearls, DredgingHook, PearlCrown, FoldingWalls, TideBand, ByLaw }, 5 },
			{ EGloamFoeKind::LightningStag, {}, 0, { SkyBranch, ForkFlash, ChargedGround, LiveLevel, WireFall, SparkWheel, Prism }, 5 },
			{ EGloamFoeKind::EmeraldMeteor, {}, 0, { StarCrash, GreenTail, MeteorRain, Vault, OilRing, SparkWheel, PlumbSpiral }, 5 },
			{ EGloamFoeKind::WorldChain, {}, 0, { WorldSink, BrokenChain, DeepestDark, FoldingWalls, March, Lullaby, Governor }, 5 },
			{ EGloamFoeKind::SootHound, {}, 0, { SootTrail, SmogLeap, CharcoalBite, Vault, Banked, Clinker, OilRing }, 5 },
			{ EGloamFoeKind::ThornBride, {}, 0, { WeddingCircle, BriarVeil, WiltedBouquet, Thorns, RootFork, Lullaby, LeafWheel }, 5 },
			{ EGloamFoeKind::OssifiedWhaler, {}, 0, { DeadWater, RibBoat, WidowGong, Lash, March, HighTide, Overture }, 5 },
			{ EGloamFoeKind::WardenOfGlass, {}, 0, { GlassBars, LightCell, LastWindow, Prism, DayLine, OpenDoor, Star }, 5 },
			{ EGloamFoeKind::Sailmaker, {}, 0, { CanvasRip, RiggingKnife, LastGust, LeafWheel, FoldingWalls, HighTide, Keys }, 5 },
			{ EGloamFoeKind::DrownedHeir, {}, 0, { FrostDecree, SilentCourt, IceCoronet, ByLaw, PearlCrown, DayLine, March }, 5 },
			{ EGloamFoeKind::BoneNavigator, {}, 0, { BluePassage, PoleStar, IceSounding, Streams, TideBand, Vault, PlumbSpiral }, 5 },
			{ EGloamFoeKind::WestViper, {}, 0, { CompassCoil, Sidewinder, ThunderFangs, SparkWheel, Vault, Lash, WireFall }, 5 },
			{ EGloamFoeKind::WhiteNarwhal, {}, 0, { IvoryRush, FrostWake, TuskDrill, TideBand, Vault, March, HighTide }, 5 },
			{ EGloamFoeKind::StarCradle, {}, 0, { FirstLight, OrbitNest, CradleSong, Star, PearlCrown, Breath, Lullaby }, 5 },
			{ EGloamFoeKind::PetalRonin, {}, 0, { StoneDraw, SilentCut, LastPetal, DayLine, Lash, March, RootFork }, 5 },
			{ EGloamFoeKind::SunBelow, {}, 0, { FirstDawn, SunWheel, WorldsEnd, Star, Prism, SparkWheel, DayLine }, 5 },
		};
		for (const FPool& Pool : Pools)
		{
			if (Pool.Kind == Kind) { return &Pool; }
		}
		return nullptr;
	}

	// Everything a look needs to fit the boss who throws it.
	struct FLook
	{
		EGloamElement Element;
		EGloamMote First;
		EGloamMote Second;
	};

	FLook LookOf(EGloamFoeKind Kind)
	{
		if (const auto* Gate = GloamGatekeepers::Find(Kind)) { return { Gate->Element, Gate->Mote, Gate->Trace }; }
		switch (Kind)
		{
		case EGloamFoeKind::Underbloom:     return { EGloamElement::Brine, EGloamMote::Spore, EGloamMote::Leaf };
		case EGloamFoeKind::Lampwright:     return { EGloamElement::Ember, EGloamMote::Ember, EGloamMote::Smoke };
		case EGloamFoeKind::MotherNacre:    return { EGloamElement::Brine, EGloamMote::Splash, EGloamMote::Glint };
		case EGloamFoeKind::ChoirmasterEbb: return { EGloamElement::Brine, EGloamMote::Splash, EGloamMote::Page };
		case EGloamFoeKind::OrphanEngine:   return { EGloamElement::Ember, EGloamMote::Coal, EGloamMote::Steam };
		case EGloamFoeKind::MayorOfTin:     return { EGloamElement::Force, EGloamMote::Spark, EGloamMote::Chip };
		case EGloamFoeKind::TheDream:       return { EGloamElement::Force, EGloamMote::Feather, EGloamMote::Star };
		default:                            return { EGloamElement::Force, EGloamMote::Dust, EGloamMote::Chip };
		}
	}

	EGloamFoeKind CalledBy(EGloamFoeKind Kind)
	{
		if (const auto* Gate = GloamGatekeepers::Find(Kind)) { return Gate->Minion; }
		switch (Kind)
		{
		case EGloamFoeKind::Underbloom:     return EGloamFoeKind::Swellcap;
		case EGloamFoeKind::Lampwright:     return EGloamFoeKind::CinderMoth;
		case EGloamFoeKind::MotherNacre:    return EGloamFoeKind::MirrorEelet;
		case EGloamFoeKind::ChoirmasterEbb: return EGloamFoeKind::BellJelly;
		case EGloamFoeKind::OrphanEngine:   return EGloamFoeKind::CinderMoth;
		case EGloamFoeKind::MayorOfTin:     return EGloamFoeKind::BrassUsher;
		case EGloamFoeKind::TheDream:       return EGloamFoeKind::MirrorEelet;
		default:                            return EGloamFoeKind::Siltling;
		}
	}

	// What still flies after the move is over. Nothing makes the next attack come sooner after one of these.
	bool Outlasts(EGloamFoeKind Kind, int32 Move)
	{
		using namespace GloamBossMove;
		return Move == SparkWheel || Move == Voices || Move == Clinker || (Kind == EGloamFoeKind::OldMeridian && Move == Weights)
			|| (Kind == EGloamFoeKind::MotherNacre && Move == Pearls);
	}

	TMap<FGuid, FGloamBossPast> Pasts;          // by hero; gone when the game is closed
	EGloamBossMood ForcedMood = EGloamBossMood::None;

	void AddMark(TArray<FGloamFuse>& Out, FGloamFuse Mark)
	{
		// Of those that land close together only the first is heard.
		for (const FGloamFuse& Other : Out)
		{
			if (!Other.bQuiet && FMath::Abs(Other.Delay + Other.Fuse - Mark.Delay - Mark.Fuse) < 0.2f) { Mark.bQuiet = true; break; }
		}
		Out.Add(Mark);
	}

	FGloamFuse& AddCircle(TArray<FGloamFuse>& Out, int32 Move, const FVector& At, float Radius, float Delay, float Fuse, float Share)
	{
		FGloamFuse Mark;
		Mark.At = At;
		Mark.Radius = Radius;
		Mark.Delay = Delay;
		Mark.Fuse = Fuse;
		Mark.Share = Share;
		Mark.Tag = Move;
		AddMark(Out, Mark);
		return Out.Last();
	}

	void AddLane(TArray<FGloamFuse>& Out, int32 Move, const FVector& From, const FVector& To, float Half, float Delay, float Fuse, float Share)
	{
		FGloamFuse Mark;
		Mark.bLane = true;
		Mark.At = From;
		Mark.To = To;
		Mark.Radius = Half;
		Mark.Delay = Delay;
		Mark.Fuse = Fuse;
		Mark.Share = Share;
		Mark.Tag = Move;
		AddMark(Out, Mark);
	}

	FVector Aside(const FVector& Along) { return FVector(-Along.Y, Along.X, 0.0); }
	float Either(const FRandomStream& Dice) { return Dice.RandHelper(2) == 0 ? 1.f : -1.f; }

	template <typename T>
	void Shuffle(TArray<T>& List, const FRandomStream& Dice)
	{
		for (int32 i = List.Num() - 1; i > 0; --i) { List.Swap(i, Dice.RandHelper(i + 1)); }
	}

	// A round of all attacks in which one of them comes a second time, never twice running.
	TArray<int32> MakeRound(const TArray<int32>& Moves, const FRandomStream& Dice)
	{
		TArray<int32> Round = Moves;
		Shuffle(Round, Dice);
		if (Round.Num() < 4) { return Round; }
		const int32 Again = Round[0];
		Round.Insert(Again, Dice.RandRange(2, Round.Num() - 1));
		// It may begin anywhere in the round.
		const int32 Turn = Dice.RandHelper(Round.Num());
		TArray<int32> Turned;
		for (int32 i = 0; i < Round.Num(); ++i) { Turned.Add(Round[(i + Turn) % Round.Num()]); }
		return Turned;
	}
}

EGloamElement GloamGatekeepers::SignatureElement(EGloamFoeKind Kind)
{
	return GloamBossMoodsLocal::LookOf(Kind).Element;
}

// ---------------------------------------------------------------- Names

const TCHAR* GloamBossMoods::MoodName(EGloamBossMood Mood)
{
	switch (Mood)
	{
	case EGloamBossMood::Restless:  return TEXT("Restless");
	case EGloamBossMood::Armoured:  return TEXT("Armoured");
	case EGloamBossMood::Summoning: return TEXT("Summoning");
	case EGloamBossMood::Lights:    return TEXT("Lights");
	case EGloamBossMood::Mirrored:  return TEXT("Mirrored");
	case EGloamBossMood::EarlyRage: return TEXT("EarlyRage");
	case EGloamBossMood::Pairs:     return TEXT("Pairs");
	case EGloamBossMood::Smoulder:  return TEXT("Smoulder");
	default:                        return TEXT("None");
	}
}

FText GloamBossMoods::MoodLine(EGloamBossMood Mood)
{
	switch (Mood)
	{
	case EGloamBossMood::Restless:  return LOCTEXT("Restless", "Restless: it hardly pauses between blows");
	case EGloamBossMood::Armoured:  return LOCTEXT("Armoured", "Armored: its plates open after each blow");
	case EGloamBossMood::Summoning: return LOCTEXT("Summoning", "Not alone: it keeps calling others");
	case EGloamBossMood::Lights:    return LOCTEXT("Lights", "Wandering lights: they burn whoever they touch");
	case EGloamBossMood::Mirrored:  return LOCTEXT("Mirrored", "Mirrored: marks on the floor come a second time");
	case EGloamBossMood::EarlyRage: return LOCTEXT("EarlyRage", "Short of temper: it changes early");
	case EGloamBossMood::Pairs:     return LOCTEXT("Pairs", "In pairs: two blows, then a long breath");
	case EGloamBossMood::Smoulder:  return LOCTEXT("Smoulder", "Smoldering: the floor burns where it struck");
	default:                        return FText::GetEmpty();
	}
}

const TCHAR* GloamBossMoods::MoveName(EGloamFoeKind Kind, int32 Move)
{
	if (const TCHAR* Name = GloamGatekeepers::MoveName(Move)) { return Name; }
	using namespace GloamBossMove;
	switch (Move)
	{
	case DayLine:     return TEXT("DayLine");
	case PlumbSpiral: return TEXT("PlumbSpiral");
	case Vault:       return TEXT("Vault");
	case Thorns:      return TEXT("Thorns");
	case RootFork:    return TEXT("RootFork");
	case LeafWheel:   return TEXT("LeafWheel");
	case LampSkip:    return TEXT("LampSkip");
	case SparkWheel:  return TEXT("SparkWheel");
	case Lash:        return TEXT("Lash");
	case TideBand:    return TEXT("TideBand");
	case PearlCrown:  return TEXT("PearlCrown");
	case Prism:       return TEXT("Prism");
	case Keys:        return TEXT("Keys");
	case Star:        return TEXT("Star");
	case Voices:      return TEXT("Voices");
	case Governor:    return TEXT("Governor");
	case Banked:      return TEXT("Banked");
	case Clinker:     return TEXT("Clinker");
	case LiveLevel:   return TEXT("LiveLevel");
	case SapFire:     return TEXT("SapFire");
	case OilRing:     return TEXT("OilRing");
	case Streams:     return TEXT("Streams");
	case HighTide:    return TEXT("HighTide");
	case Quench:      return TEXT("Quench");
	case TramLine:    return TEXT("TramLine");
	case ClockHands:  return TEXT("ClockHands");
	case Carousel:    return TEXT("Carousel");
	case Overture:    return TEXT("Overture");
	case ByLaw:       return TEXT("ByLaw");
	case March:       return TEXT("March");
	case WireFall:    return TEXT("WireFall");
	case FoldingWalls: return TEXT("FoldingWalls");
	case OpenDoor:    return TEXT("OpenDoor");
	case TossedThings: return TEXT("TossedThings");
	case Memories:    return TEXT("Memories");
	case Breath:      return TEXT("Breath");
	case Lullaby:     return TEXT("Lullaby");
	case MistCall:    return TEXT("MistCall");
	default:          break;
	}
	static const TCHAR* const Old[6][5] = {
		{ TEXT("Sweep"), TEXT("Stamp"), TEXT("Weights"), TEXT("?"), TEXT("?") },
		{ TEXT("VineRows"), TEXT("SporePools"), TEXT("Brood"), TEXT("Inhale"), TEXT("?") },
		{ TEXT("Swing"), TEXT("Triangle"), TEXT("Hammer"), TEXT("?"), TEXT("?") },
		{ TEXT("Charge"), TEXT("Pearls"), TEXT("Claws"), TEXT("Undertow"), TEXT("?") },
		{ TEXT("Rings"), TEXT("Cones"), TEXT("Lines"), TEXT("Baton"), TEXT("Song") },
		{ TEXT("Vents"), TEXT("Coal"), TEXT("Stomp"), TEXT("Shunt"), TEXT("?") },
	};
	int32 Which = INDEX_NONE;
	switch (Kind)
	{
	case EGloamFoeKind::OldMeridian:    Which = 0; break;
	case EGloamFoeKind::Underbloom:     Which = 1; break;
	case EGloamFoeKind::Lampwright:     Which = 2; break;
	case EGloamFoeKind::MotherNacre:    Which = 3; break;
	case EGloamFoeKind::ChoirmasterEbb: Which = 4; break;
	case EGloamFoeKind::OrphanEngine:   Which = 5; break;
	default:                            break;
	}
	return Which != INDEX_NONE && Move >= 1 && Move <= 5 ? Old[Which][Move - 1] : TEXT("?");
}

// ---------------------------------------------------------------- The draw

void FGloamBossPast::Note(const FGloamBossPlan& Plan)
{
	Fights.Insert(Plan, 0);
	if (Fights.Num() > 24) { Fights.SetNum(24); }
}

bool GloamBossMoods::IsNew(int32 Move) { return Move >= GloamBossMove::FirstNew && Move <= GloamBossMove::LastNew; }

void GloamBossMoods::NewMoves(EGloamFoeKind Kind, TArray<int32>& Out)
{
	Out.Reset();
	if (const GloamBossMoodsLocal::FPool* Pool = GloamBossMoodsLocal::PoolOf(Kind))
	{
		for (const int32 Move : Pool->New)
		{
			if (Move != 0) { Out.Add(Move); }
		}
	}
}

void GloamBossMoods::AllMoves(EGloamFoeKind Kind, TArray<int32>& Out)
{
	Out.Reset();
	const GloamBossMoodsLocal::FPool* Pool = GloamBossMoodsLocal::PoolOf(Kind);
	if (!Pool) { return; }
	for (const int32 Move : Pool->Old)
	{
		if (Move != 0) { Out.Add(Move); }
	}
	for (const int32 Move : Pool->New)
	{
		if (Move != 0) { Out.Add(Move); }
	}
}

bool GloamBossMoods::IsDrawn(EGloamFoeKind Kind, int32 Move)
{
	TArray<int32> All;
	AllMoves(Kind, All);
	return All.Contains(Move);
}

void GloamBossMoods::AllSets(EGloamFoeKind Kind, TArray<TArray<int32>>& Out)
{
	Out.Reset();
	const GloamBossMoodsLocal::FPool* Pool = GloamBossMoodsLocal::PoolOf(Kind);
	if (!Pool) { return; }
	int32 OldCount = 0;
	for (const int32 Move : Pool->Old) { OldCount += Move != 0 ? 1 : 0; }
	int32 NewCount = 0;
	for (const int32 Move : Pool->New) { NewCount += Move != 0 ? 1 : 0; }
	for (int32 Bits = 0; Bits < (1 << OldCount); ++Bits)
	{
		if (FMath::CountBits(static_cast<uint32>(Bits)) != Pool->OldTaken) { continue; }
		for (int32 Picked = 0; Picked < (1 << NewCount); ++Picked)
		{
			if (FMath::CountBits(static_cast<uint32>(Picked)) != Pool->NewTaken) { continue; }
			// The gatekeeper always brings its signature and at least one other exclusive move.
			if (GloamGatekeepers::IsKeeper(Kind) && ((Picked & 1) == 0 || (Picked & 6) == 0)) { continue; }
			TArray<int32>& Set = Out.AddDefaulted_GetRef();
			for (int32 i = 0; i < OldCount; ++i)
			{
				if ((Bits & (1 << i)) != 0) { Set.Add(Pool->Old[i]); }
			}
			for (int32 i = 0; i < NewCount; ++i)
			{
				if ((Picked & (1 << i)) != 0) { Set.Add(Pool->New[i]); }
			}
			Set.Sort();
		}
	}
}

bool GloamBossMoods::SameRound(const TArray<int32>& A, const TArray<int32>& B)
{
	if (A.Num() != B.Num()) { return false; }
	if (A.Num() == 0) { return true; }
	for (int32 Turn = 0; Turn < A.Num(); ++Turn)
	{
		bool bSame = true;
		for (int32 i = 0; i < A.Num() && bSame; ++i) { bSame = A[i] == B[(i + Turn) % B.Num()]; }
		if (bSame) { return true; }
	}
	return false;
}

FGloamBossPlan GloamBossMoods::Draw(int32 Seed, EGloamFoeKind Kind, const FGloamBossPast& Past)
{
	using namespace GloamBossMoodsLocal;
	const FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0xB055u + static_cast<uint32>(GloamIndex(Kind)))));
	FGloamBossPlan Plan;
	Plan.Kind = Kind;

	TArray<EGloamBossMood> Moods;
	for (int32 i = 1; i < static_cast<int32>(EGloamBossMood::Count); ++i) { Moods.Add(static_cast<EGloamBossMood>(i)); }
	TArray<TArray<int32>> Sets;
	AllSets(Kind, Sets);
	if (Past.Fights.Num() > 0) { Moods.Remove(Past.Fights[0].Mood); }
	int32 Seen = 0;
	for (const FGloamBossPlan& Before : Past.Fights)
	{
		if (Before.Kind != Kind) { continue; }
		Moods.Remove(Before.Mood);
		Sets.RemoveAll([&Before](const TArray<int32>& Set) { return Set == Before.Moves; });
		if (++Seen >= 2) { break; }
	}
	if (Moods.Num() > 0) { Plan.Mood = Moods[Dice.RandHelper(Moods.Num())]; }
	if (Sets.Num() == 0) { return Plan; }
	Plan.Moves = Sets[Dice.RandHelper(Sets.Num())];
	for (int32 Third = 0; Third < 3; ++Third)
	{
		for (int32 Try = 0; Try < 24; ++Try)
		{
			Plan.Order[Third] = MakeRound(Plan.Moves, Dice);
			bool bFresh = true;
			for (int32 Before = 0; Before < Third && bFresh; ++Before) { bFresh = !SameRound(Plan.Order[Third], Plan.Order[Before]); }
			if (bFresh) { break; }
		}
	}
	return Plan;
}

// ---------------------------------------------------------------- The scores

FVector GloamBossMoods::MirrorAt(const FVector& Point, const FVector& Through, float AxisDegrees)
{
	const FVector Axis = GloamFoeTools::Way(AxisDegrees);
	const FVector Off(Point.X - Through.X, Point.Y - Through.Y, 0.0);
	const FVector Turned = Axis * (2.0 * (Off | Axis)) - Off;
	return FVector(Through.X + Turned.X, Through.Y + Turned.Y, Point.Z);
}

float GloamBossMoods::Length(const TArray<FGloamFuse>& Marks)
{
	float Whole = 0.f;
	for (const FGloamFuse& Mark : Marks) { Whole = FMath::Max(Whole, Mark.Delay + Mark.Fuse); }
	return Whole;
}

float GloamBossMoods::ScoreSeconds(int32 Move, int32 Stage)
{
	FGloamScoreIn In;
	In.Stage = Stage;
	TArray<FGloamFuse> Marks;
	Write(Move, In, FRandomStream(1), Marks);       // when they fall does not depend on where
	return Length(Marks) + (Move == GloamBossMove::Prism ? 2.f * GloamBossMoodsLocal::RayTurn : 0.f);
}

void GloamBossMoods::Write(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out)
{
	using namespace GloamBossMoodsLocal;
	using GloamFoeTools::Way;
	const FVector Here(In.Boss.X, In.Boss.Y, 0.0);
	const FVector Hero(In.Hero.X, In.Hero.Y, 0.0);
	const FVector Off = Hero - Here;
	const float Far = static_cast<float>(Off.Size2D());
	const float ToHero = Far > 1.f ? static_cast<float>(Off.Rotation().Yaw) : 0.f;
	const int32 Stage = FMath::Clamp(In.Stage, 0, 2);
	if (Move >= GloamBossMove::AnchorFall && Move <= GloamBossMove::LastNew) { GloamGatekeepers::Write(Move, In, Dice, Out); return; }
	if (WriteLater(Move, In, Dice, Out)) { return; }
	switch (Move)
	{
	case GloamBossMove::DayLine:
	{
		// A broad band with the hero in it, then the two beside it, which leaves the first one free. Later the same the other way.
		const float Turn = Dice.FRandRange(0.f, 180.f);
		for (int32 Bar = 0; Bar < 2 + Stage; ++Bar)
		{
			const FVector Along = Way(Turn + (Bar >= 2 ? 90.f : 0.f));
			for (int32 i = -1; i <= 1; ++i)
			{
				if ((i == 0) != (Bar % 2 == 0)) { continue; }
				const FVector Through = Hero + Aside(Along) * (i * 2.0 * SlabHalf);
				AddLane(Out, Move, Through - Along * 1600.0, Through + Along * 1600.0, SlabHalf, Bar * SlabBeat, SlabFuse, 1.f);
			}
		}
		break;
	}
	case GloamBossMove::PlumbSpiral:
	{
		const float Turn = ToHero + Dice.FRandRange(0.f, 60.f);
		const float Round = Either(Dice) * 50.f;
		for (int32 i = 0; i < 12 + 2 * Stage; ++i)
		{
			AddCircle(Out, Move, Here + Way(Turn + i * Round) * (In.Body + 130.0 + i * 62.0), PlumbRadius, i * PlumbBeat, PlumbFuse, 0.85f);
		}
		break;
	}
	case GloamBossMove::Vault:
	{
		AddCircle(Out, Move, Hero, VaultRadius, 0.f, VaultFuse, 1.2f);
		const int32 Feet = Stage >= 1 ? 5 : 3;
		const float Turn = Dice.FRandRange(0.f, 120.f);
		for (int32 i = 0; i < Feet; ++i) { AddCircle(Out, Move, Hero + Way(Turn + i * 360.f / Feet) * 390.0, FootRadius, 1.f, FootFuse, 0.7f); }
		break;
	}
	case GloamBossMove::Thorns:
		for (int32 i = 0; i < 7 + 2 * Stage; ++i) { AddCircle(Out, Move, Hero, ThornRadius, i * ThornBeat, ThornFuse, 0.7f).bAtHero = true; }
		break;
	case GloamBossMove::RootFork:
	{
		const double Stem = FMath::Clamp(Far + 80.f, 450.f, 750.f);
		for (int32 Tree = 0; Tree <= Stage; ++Tree)
		{
			const float Turn = ToHero + Tree * 360.f / (Stage + 1);
			const FVector Tip = Here + Way(Turn) * Stem;
			AddLane(Out, Move, Here + Way(Turn) * (In.Body * 0.6), Tip, 60.f, 0.f, RootFuse, 0.9f);
			for (const float Left : { -1.f, 1.f })
			{
				const float Limb = Turn + Left * 42.f;
				const FVector Fork = Tip + Way(Limb) * 470.0;
				AddLane(Out, Move, Tip, Fork, 55.f, RootBeat, RootFuse, 0.9f);
				for (const float Leaf : { -1.f, 1.f }) { AddLane(Out, Move, Fork, Fork + Way(Limb + Leaf * 30.f) * 430.0, 50.f, 2.f * RootBeat, RootFuse, 0.9f); }
			}
		}
		break;
	}
	case GloamBossMove::LeafWheel:
	{
		// The hero starts in the middle of a gap, and the gap walks on.
		const float Round = Either(Dice) * 30.f;
		for (int32 Bar = 0; Bar < 4 + Stage; ++Bar)
		{
			for (int32 i = 0; i < 4; ++i)
			{
				const FVector Along = Way(ToHero + 45.f + Bar * Round + i * 90.f);
				AddLane(Out, Move, Here + Along * 60.0, Here + Along * 1150.0, LeafHalf, Bar * LeafBeat, LeafFuse, 0.9f);
			}
		}
		break;
	}
	case GloamBossMove::LampSkip:
	{
		constexpr int32 Skips = 5;
		const float Back = Either(Dice) * 24.f;
		for (int32 i = 0; i < (Stage >= 1 ? 2 : 1) * Skips; ++i)
		{
			const bool bHome = i >= Skips;
			const int32 Step = bHome ? 2 * Skips - 1 - i : i;
			AddCircle(Out, Move, Here + Way(ToHero + (bHome ? Back : 0.f)) * (270.0 + Step * 300.0), SkipRadius, i * SkipBeat, SkipFuse, 0.9f);
		}
		break;
	}
	case GloamBossMove::Lash:
		for (int32 Bar = 0; Bar < (Stage >= 2 ? 3 : 2); ++Bar)
		{
			const int32 Count = Bar % 2 == 0 ? 3 : 4;
			for (int32 i = 0; i < Count; ++i)
			{
				const FVector Along = Way(ToHero + (i - (Count - 1) * 0.5f) * 32.f);
				AddLane(Out, Move, Here + Along * 60.0, Here + Along * 950.0, Bar % 2 == 0 ? LashHalf : LashHalf - 5.f, Bar * LashBeat, LashFuse, 0.95f);
			}
		}
		break;
	case GloamBossMove::TideBand:
	{
		// Row after row out to the far wall, later back again. The gap is in the same place in all rows of one wave.
		constexpr int32 Bands = 7;
		const FVector Along = Way(ToHero);
		const FVector Side = Aside(Along);
		for (int32 Wave = 0; Wave < (Stage >= 1 ? 2 : 1); ++Wave)
		{
			const double Gap = Either(Dice) * Dice.FRandRange(180.f, 380.f);
			for (int32 i = 0; i < Bands; ++i)
			{
				const int32 Step = Wave == 0 ? i : Bands - 1 - i;
				const FVector Middle = Here + Along * (160.0 + Step * 210.0);
				const float Delay = (Wave * (Bands + 1) + i) * BandBeat;
				AddLane(Out, Move, Middle - Side * 1000.0, Middle + Side * (Gap - BandGap), BandHalf, Delay, BandFuse, 0.9f);
				AddLane(Out, Move, Middle + Side * (Gap + BandGap), Middle + Side * 1000.0, BandHalf, Delay, BandFuse, 0.9f);
			}
		}
		break;
	}
	case GloamBossMove::PearlCrown:
	{
		const float Turn = Dice.FRandRange(0.f, 40.f);
		for (int32 i = 0; i < 9; ++i) { AddCircle(Out, Move, Hero + Way(Turn + i * 40.f) * CrownAt, CrownRadius, 0.f, CrownFuse, 0.9f); }
		AddCircle(Out, Move, Hero, CrownHeart, 0.55f, CrownFuse, 1.f);
		if (Stage >= 1)
		{
			for (int32 i = 0; i < 9; ++i) { AddCircle(Out, Move, Hero + Way(Turn + 20.f + i * 40.f) * CrownAt, CrownRadius, 1.35f, CrownFuse, 0.9f); }
		}
		if (Stage >= 2) { AddCircle(Out, Move, Hero, CrownHeart, 1.9f, CrownFuse, 1.f); }
		break;
	}
	case GloamBossMove::Prism:
	{
		// In the open the rays go straight on. The boss turns them at the walls.
		const int32 Rays = Stage >= 2 ? 5 : 3;
		for (int32 Bar = 0; Bar < (Stage >= 1 ? 2 : 1); ++Bar)
		{
			for (int32 i = 0; i < Rays + Bar; ++i)
			{
				const FVector Along = Way(ToHero + (i - (Rays + Bar - 1) * 0.5f) * 36.f);
				AddLane(Out, Move, Here + Along * 80.0, Here + Along * 1500.0, RayHalf, Bar * RayFuse, RayFuse, 0.85f);
			}
		}
		break;
	}
	case GloamBossMove::Keys:
	{
		const FVector Along = Way(Dice.FRandRange(0.f, 90.f));
		const FVector Side = Aside(Along);
		for (int32 Bar = 0; Bar < 2 + Stage; ++Bar)
		{
			for (int32 X = -2; X <= 2; ++X)
			{
				for (int32 Y = -2; Y <= 2; ++Y)
				{
					if ((FMath::Abs(X + Y) + Bar) % 2 != 0) { continue; }
					AddCircle(Out, Move, Hero + Along * (X * KeyGap) + Side * (Y * KeyGap), KeyRadius, Bar * KeyBeat, KeyFuse, 0.9f);
				}
			}
		}
		break;
	}
	case GloamBossMove::Star:
	{
		const float Turn = Dice.FRandRange(0.f, 90.f);
		const float Round = Either(Dice) * 30.f;
		for (int32 Bar = 0; Bar < 4 + Stage; ++Bar)
		{
			for (int32 i = 0; i < 2; ++i)
			{
				const FVector Along = Way(Turn + Bar * Round + i * 90.f);
				AddLane(Out, Move, Hero - Along * 1000.0, Hero + Along * 1000.0, StarHalf, Bar * StarBeat, StarFuse, 0.9f);
			}
		}
		break;
	}
	case GloamBossMove::Banked:
	{
		const FVector Along = Way(ToHero);
		for (const double Left : { -1.0, 1.0 })
		{
			for (int32 i = 0; i < 5; ++i)
			{
				AddCircle(Out, Move, Here + Along * (230.0 + i * 230.0) + Aside(Along) * (Left * 300.0), BankRadius, i * 0.08f, BankFuse, 0.6f).PatchSeconds = 5.f;
			}
		}
		for (int32 i = 0; i < 2 + Stage; ++i) { AddCircle(Out, Move, Hero, BankLump, 1.45f + i * 0.7f, BankLumpFuse, 0.9f).bAtHero = true; }
		break;
	}
	default:
		break;
	}
}

// ---------------------------------------------------------------- The fight

void AGloamBoss::DrawFight()
{
	using namespace GloamBossMoodsLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const int32 FloorSeed = Mode ? Mode->GetFloorInfo().Seed : 0;

	// The place counts as well, so that two bosses from the console on one floor are not the same.
	const uint32 Place = HashCombine(static_cast<uint32>(FMath::RoundToInt32(Spawn.Location.X)), static_cast<uint32>(FMath::RoundToInt32(Spawn.Location.Y)));
	const int32 Seed = static_cast<int32>(HashCombine(static_cast<uint32>(FloorSeed), Place));
	FGloamBossPast& Past = Pasts.FindOrAdd(Hero ? Hero->Data().Id : FGuid());
	Fight = GloamBossMoods::Draw(Seed, Spawn.Kind, Past);
	// Give the signature a guaranteed place in the first two attacks. Rotate the round
	// instead of swapping attacks, preserving the spacing of its repeated move.
	if (const auto* Gate = GloamGatekeepers::Find(Spawn.Kind))
	{
		TArray<int32>& First = Fight.Order[0];
		const int32 Start = First.Find(Gate->Signature);
		if (Start > 1)
		{
			TArray<int32> Turned;
			for (int32 At = 0; At < First.Num(); ++At) { Turned.Add(First[(At + Start - 1) % First.Num()]); }
			First = MoveTemp(Turned);
		}
	}
	if (ForcedMood != EGloamBossMood::None) { Fight.Mood = ForcedMood; }
	Past.Note(Fight);
	Score.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x5C0Eu)));
	RoundAt = 0;
	BeginMood();
	UE_LOG(LogGloam, Log, TEXT("BOSS FIGHT %s"), *ReportFight());
}

void AGloamBoss::BeginMood()
{
	EndLights();
	MoodClock = 0.f;
	CallRest = 5.f;
	PairStep = 0;
	bPlatesOpen = false;
	TrailRest = 1.5f;
	if (Spawn.Traits.Num() == 0) { ShowGlow(FLinearColor(0.75f, 0.55f, 0.25f), Fight.Mood == EGloamBossMood::Armoured ? 0.5f : 0.f); }
}

void AGloamBoss::SetMood(EGloamBossMood Wanted)
{
	if (!IsUp()) { return; }
	Fight.Mood = Wanted;
	FGloamBossPast& Past = GloamBossMoodsLocal::Pasts.FindOrAdd(UGloamGameInstance::HeroOf(this) ? UGloamGameInstance::HeroOf(this)->Data().Id : FGuid());
	if (bEntered && Past.Fights.Num() > 0) { Past.Fights[0].Mood = Wanted; }
	BeginMood();
}

FText AGloamBoss::MoodLine() const { return GloamBossMoods::MoodLine(Fight.Mood); }

FString AGloamBoss::ReportFight() const
{
	FString Text = FString::Printf(TEXT("%s, mood %s"), *GetFoeName().ToString(), GloamBossMoods::MoodName(Fight.Mood));
	for (int32 Third = 0; Third < 3; ++Third)
	{
		Text += Third == 0 ? TEXT(", first third:") : (Third == 1 ? TEXT(" | second:") : TEXT(" | last:"));
		for (const int32 Move : Fight.Order[Third])
		{
			Text += TEXT(" ");
			Text += GloamBossMoods::MoveName(Spawn.Kind, Move);
		}
	}
	return Text;
}

float AGloamBoss::TurnsAt(int32 WhichStage) const
{
	const int32 Index = FMath::Clamp(WhichStage, 1, 2) - 1;
	return Fight.Mood == EGloamBossMood::EarlyRage ? GloamBossMoodsLocal::EarlyTurns[Index] : GloamBossMoodsLocal::UsualTurns[Index];
}

// Goes round in the order of this third. An attack that cannot be used from here is passed over until the next round.
int32 AGloamBoss::ChooseMove(const TArray<int32>& Options)
{
	// Nothing moves on here: the brain may turn the choice down and ask again. WindupNew does it once the attack has begun.
	PickedAt = RoundAt;
	if (ForcedMove != 0) { return ForcedMove; }
	if (Options.Num() == 0) { return 0; }
	for (const int32 Move : Options)
	{
		if (!GloamBossMoods::IsDrawn(Spawn.Kind, Move)) { return Move; }     // offered only when its time has come
	}
	const TArray<int32>& Round = Fight.Order[FMath::Clamp(Stage, 0, 2)];
	int32 Spare = INDEX_NONE;
	for (int32 Step = 0; Step < Round.Num(); ++Step)
	{
		const int32 At = (RoundAt + Step) % Round.Num();
		if (!Options.Contains(Round[At])) { continue; }
		if (Round[At] == LastMove)
		{
			if (Spare == INDEX_NONE) { Spare = At; }
			continue;
		}
		Spare = At;
		break;
	}
	if (Spare == INDEX_NONE) { return 0; }
	PickedAt = Spare + 1;
	return Round[Spare];
}

bool AGloamBoss::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	const EGloamBossMood Mood = Fight.Mood;
	// What is quicker or comes twice waits until the floor is free again, so that two patterns never close each other's gaps.
	const bool bWaits = Mood == EGloamBossMood::Mirrored || Mood == EGloamBossMood::Pairs || Mood == EGloamBossMood::Restless;
	if (bWaits && Fuses.Num() > 0) { return false; }
	if (!PickOwn(Distance, bClear, Out)) { return false; }

	const bool bFlies = GloamBossMoodsLocal::Outlasts(Spawn.Kind, Out.Id);
	switch (Mood)
	{
	case EGloamBossMood::Restless:
		if (!bFlies) { Out.Cooldown *= 0.45f; Out.Recover *= 0.8f; }
		break;
	case EGloamBossMood::Armoured:
		Out.Recover = Out.Recover * 1.3f + 0.3f;            // this is when it can be hurt
		break;
	case EGloamBossMood::Summoning:
		Out.Cooldown *= 1.3f;
		break;
	case EGloamBossMood::Lights:
	case EGloamBossMood::Smoulder:
		Out.Cooldown *= 1.15f;
		break;
	case EGloamBossMood::EarlyRage:
		if (GetStage() >= 1 && !bFlies) { Out.Cooldown *= 0.8f; }
		break;
	case EGloamBossMood::Pairs:
		if (PairStep % 2 != 0) { Out.Recover += 0.4f; Out.Cooldown += 1.5f; }
		else if (!bFlies) { Out.Recover *= 0.4f; Out.Cooldown = 0.1f; }
		break;
	default:
		break;
	}
	return true;
}

// Plates: most of a blow glances off while they are shut. They open while it recovers and while it reels.
float AGloamBoss::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Fight.Mood != EGloamBossMood::Armoured || Amount <= 0.f) { return Amount; }
	return Amount * (IsBare() ? GloamBossMoodsLocal::PlatesOpen : GloamBossMoodsLocal::PlatesShut);
}

bool AGloamBoss::IsBare() const
{
	const AGloamBrain* Brain = GetBrain();
	return Brain && (Brain->GetMind() == EGloamMind::Recover || Brain->GetMind() == EGloamMind::Stagger);
}

void AGloamBoss::EndPlay(const EEndPlayReason::Type Reason)
{
	EndLights();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Moods, moment by moment

void AGloamBoss::TickMood(float DeltaTime)
{
	using namespace GloamBossMoodsLocal;
	NewRest = FMath::Max(NewRest - DeltaTime, 0.f);
	MoodClock += DeltaTime;
	switch (Fight.Mood)
	{
	case EGloamBossMood::Restless:
		Hasten(0.15f, 0.4f);
		break;
	case EGloamBossMood::Armoured:
	{
		const bool bOpen = IsBare();
		if (bOpen == bPlatesOpen) { break; }
		bPlatesOpen = bOpen;
		if (Spawn.Traits.Num() == 0) { ShowGlow(FLinearColor(0.75f, 0.55f, 0.25f), bOpen ? 0.f : 0.5f); }
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Cue(bOpen ? EGloamCue::MachineFold : EGloamCue::GuardUp, GetActorLocation(), 0.7f);
			if (bOpen) { Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 26, 320.f, 1.f, 1.6f, FLinearColor(1.f, 0.8f, 0.4f)); }
			else { Fx->Ring(Feet(), GetSimpleCollisionRadius() + 90.f, 0.3f, EGloamElement::Force); }
		}
		break;
	}
	case EGloamBossMood::Summoning:
		TickCalls(DeltaTime);
		break;
	case EGloamBossMood::Lights:
		TickLights(DeltaTime);
		break;
	case EGloamBossMood::Smoulder:
		// Behind it as it walks. Its own body keeps the hero off that spot until it has moved on.
		TrailRest -= DeltaTime;
		if (TrailRest <= 0.f && !IsRooted() && GetVelocity().SizeSquared2D() > FMath::Square(40.0))
		{
			TrailRest = 0.9f;
			AGloamFoePatch::Lay(this, Feet(), SmoulderRadius, SmoulderSeconds, MakeHit(0.2f, LookOf(Spawn.Kind).Element));
		}
		break;
	default:
		break;
	}
}

void AGloamBoss::TickCalls(float DeltaTime)
{
	using namespace GloamBossMoodsLocal;
	CallRest -= DeltaTime;
	if (CallRest > 0.f || !CanAct()) { return; }
	CallRest = CallEvery;
	Called.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Entry) { return !Entry.IsValid() || !Entry->IsUp(); });
	const AGloamWizard* Hero = GetHeroUp();
	UGloamFx* Fx = UGloamFx::Get(this);
	bool bCame = false;
	for (int32 i = 0; i < 2 && Called.Num() < MostCalled; ++i)
	{
		// On the far side of the boss, never beside the hero.
		const float Yaw = (Hero ? static_cast<float>(FacingTo(FeetOf(Hero)).Rotation().Yaw) : 0.f) + 180.f + (i == 0 ? -1.f : 1.f) * Score.FRandRange(30.f, 80.f);
		AGloamFoe* One = Summon(CalledBy(Spawn.Kind), Feet() + GloamFoeTools::Way(Yaw) * (GetSimpleCollisionRadius() + 280.0), 0.5f);
		if (!One) { continue; }
		Called.Add(One);
		bCame = true;
		if (Fx) { Fx->Ring(One->GetActorLocation(), 110.f, 0.4f, LookOf(Spawn.Kind).Element); }
	}
	if (bCame && Fx) { Fx->Cue(EGloamCue::OmenToll, GetActorLocation(), 1.1f); }
}

void AGloamBoss::EndLights()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const FLight& Light : Lights)
		{
			if (Light.Pool != 0) { Fx->EndPool(Light.Pool); }
		}
	}
	Lights.Reset();
	for (UStaticMeshComponent* Part : LightParts)
	{
		if (Part) { Part->SetVisibility(false); }
	}
}

UStaticMeshComponent* AGloamBoss::MakeBall(const FLinearColor& Colour, float Glow, double Size)
{
	UStaticMeshComponent* Part = MakeLoose(TEXT("SM_FxOrreryBall"));
	Part->SetCastShadow(false);
	Part->SetVisibility(false);
	Part->SetWorldScale3D(FVector(Size));
	if (Glow > 0.f && Part->GetStaticMesh() && Part->GetMaterial(0)) { UGloamAssets::Paint(Part->CreateDynamicMaterialInstance(0), Colour, Glow); }
	return Part;
}

// They drift from place to place and never after the hero.
void AGloamBoss::TickLights(float DeltaTime)
{
	using namespace GloamBossMoodsLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	AGloamWizard* Hero = GetHeroUp();
	auto Somewhere = [this, Mode](double Least, double Most)
	{
		for (int32 Try = 0; Try < 8; ++Try)
		{
			const FVector At = FVector(Spawn.Location.X, Spawn.Location.Y, 0.0) + GloamFoeTools::Way(Score.FRandRange(0.f, 360.f)) * Score.FRandRange(Least, Most);
			if (!Mode || Mode->IsWalkable(At)) { return At; }
		}
		return Feet();
	};
	if (Lights.Num() < 3 + GetStage())
	{
		const FVector At = Somewhere(350.0, 1300.0);
		if (!Hero || FVector::DistSquared2D(At, FeetOf(Hero)) > FMath::Square(LightApart))
		{
			FLight& Light = Lights.AddDefaulted_GetRef();
			Light.At = At;
			Light.Goal = Somewhere(200.0, 1500.0);
			Light.Warm = LightWarm;
			if (LightParts.Num() < Lights.Num()) { LightParts.Add(MakeBall(FLinearColor(1.f, 0.25f, 0.2f), 5.f, 1.1)); }
			if (Fx)
			{
				Light.Pool = Fx->Pool(At, LightRadius, 1.0e5f, EGloamElement::Ember);
				Fx->Cue(EGloamCue::WispChime, At, 0.8f);
			}
		}
	}
	LightHurt = FMath::Max(LightHurt - DeltaTime, 0.f);
	const FVector HeroAt = Hero ? FeetOf(Hero) : FVector::ZeroVector;
	bool bBurnt = false;
	for (int32 i = 0; i < Lights.Num(); ++i)
	{
		FLight& Light = Lights[i];
		Light.Warm -= DeltaTime;
		const FVector Way = Light.Goal - Light.At;
		const double Step = LightSpeed * FMath::Min(DeltaTime, 0.1f);
		if (Way.SizeSquared2D() <= FMath::Square(Step + 20.0)) { Light.Goal = Somewhere(200.0, 1500.0); }
		else { Light.At += Way.GetSafeNormal2D() * Step; }
		if (Fx) { Fx->MovePool(Light.Pool, Light.At); }
		if (LightParts.IsValidIndex(i) && LightParts[i])
		{
			const double Rise = FMath::Clamp(1.0 - Light.Warm / LightWarm, 0.05, 1.0);
			LightParts[i]->SetWorldLocation(Light.At + FVector(0.0, 0.0, 85.0 * Rise + 10.0 * FMath::Sin(MoodClock * 2.4 + i * 1.7)));
			LightParts[i]->SetVisibility(true);
		}
		bBurnt |= Hero && Light.Warm <= 0.f && FVector::DistSquared2D(Light.At, HeroAt) < FMath::Square(LightRadius - GloamFair::CircleEdge + GloamFair::HeroRadius);
	}
	if (!bBurnt || LightHurt > 0.f) { return; }
	LightHurt = LightRest;
	StrikeOne(Hero, MakeHit(0.3f, EGloamElement::Ember));      // last: it may end the fight
}

// A mirrored fight answers each pattern with the same one turned over, once the first has landed.
void AGloamBoss::NoteFuses()
{
	using namespace GloamBossMoodsLocal;
	float Whole = 0.f;
	bool bNew = false;
	for (const FGloamFuse& Fuse : Fuses)
	{
		if (Fuse.bNoted) { continue; }
		Whole = FMath::Max(Whole, Fuse.Delay + Fuse.Fuse);
		bNew = true;
	}
	if (!bNew) { return; }
	const AGloamWizard* Hero = GetHeroUp();
	const FVector Here = Feet();
	const FVector HeroAt = Hero ? FeetOf(Hero) : AimPoint;
	const float Axis = static_cast<float>(FacingTo(HeroAt).Rotation().Yaw) + EchoTilt;
	// The steam of the engine blows on for 1.1 s after its lanes have landed; nothing new is marked before it is gone.
	const float Blows = Spawn.Kind == EGloamFoeKind::OrphanEngine && LastMove == GloamBossMove::Vents ? 1.1f : 0.f;
	TArray<FGloamFuse> Answers;
	int32 AtHero = 0;
	for (FGloamFuse& Fuse : Fuses)
	{
		if (Fuse.bNoted) { continue; }
		Fuse.bNoted = true;
		// A long pattern is answered only in its first part, or it would stand idle for as long again.
		if (Fight.Mood != EGloamBossMood::Mirrored || Answers.Num() >= MostEchoes || Fuse.Delay > EchoReach) { continue; }
		FGloamFuse Twin = Fuse;
		Twin.bEcho = true;
		Twin.Delay += Whole + EchoGap + Blows;
		Twin.PatchSeconds *= 0.6f;
		if (Twin.bAtHero)
		{
			if (++AtHero > 2) { continue; }
		}
		else
		{
			Twin.At = GloamBossMoods::MirrorAt(Fuse.At, Here, Axis);
			Twin.To = GloamBossMoods::MirrorAt(Fuse.To, Here, Axis);
			if (!FitMark(Twin, HeroAt)) { continue; }
		}
		Answers.Add(Twin);
	}
	Fuses.Append(Answers);
}

void AGloamBoss::AfterLanding(const FGloamFuse& Fuse)
{
	using namespace GloamBossMoodsLocal;
	if (Fight.Mood != EGloamBossMood::Smoulder || Fuse.bQuiet || Fuse.PatchSeconds > 0.f) { return; }
	const FVector At = Fuse.bLane ? FMath::Lerp(Fuse.At, Fuse.To, static_cast<double>(Score.FRandRange(0.25f, 0.8f))) : Fuse.At;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = GetHeroUp();
	// Never under somebody's feet: this fire has no warning of its own.
	if ((Mode && !Mode->IsWalkable(At)) || (Hero && FVector::DistSquared2D(At, FeetOf(Hero)) < FMath::Square(170.0))) { return; }
	AGloamFoePatch::Lay(this, At, SmoulderRadius, SmoulderSeconds, MakeHit(0.2f, LookOf(Spawn.Kind).Element));
}

// ---------------------------------------------------------------- The new attacks

void AGloamBoss::OfferNew(TArray<int32>& Options, float Distance, bool bClear) const
{
	using namespace GloamBossMove;
	TArray<int32> Mine;
	GloamBossMoods::NewMoves(Spawn.Kind, Mine);
	for (const int32 Move : Mine)
	{
		bool bMay = true;
		switch (Move)
		{
		case Vault:      bMay = bClear && Distance > 330.f && Distance < 1150.f; break;
		case RootFork:   bMay = Distance < 1500.f; break;
		case LeafWheel:  bMay = Distance < 1200.f; break;
		case LampSkip:   bMay = bClear && Distance < 1400.f; break;
		case SparkWheel: bMay = bClear && Distance < 1200.f; break;
		case Lash:       bMay = bClear && Distance < 900.f; break;
		case TideBand:   bMay = Distance < 1500.f; break;
		case Prism:      bMay = Distance < 1500.f; break;
		case Voices:     bMay = bClear && Distance < 1300.f; break;
		case Governor:   bMay = Distance < 950.f; break;
		case Banked:     bMay = Distance < 1200.f; break;
		case Clinker:    bMay = bClear && Distance < 1200.f; break;
		case SapFire:    bMay = Distance < 1500.f; break;
		case Quench:     bMay = Distance < 1400.f; break;
		case ClockHands: bMay = Distance < 1200.f; break;
		case Carousel:   bMay = Distance < 1000.f; break;
		case Overture:   bMay = Distance < 1100.f; break;
		case March:      bMay = bClear && Distance > 260.f && Distance < 1100.f; break;
		case FoldingWalls: bMay = Distance < 1150.f; break;
		case Breath:     bMay = Distance < 900.f; break;
		default:         break;
		}
		if (bMay) { Options.Add(Move); }
	}
}

// The times of a new attack. Out.Id is chosen already. No trait shortens the blow, or it would end before its last mark.
bool AGloamBoss::PickNew(FGloamFoeMove& Out) const
{
	using namespace GloamBossMove;
	using namespace GloamBossMoodsLocal;
	if (!GloamBossMoods::IsNew(Out.Id)) { return false; }
	Out.Recover = 0.9f;
	Out.Cooldown = 1.15f - 0.1f * GetStage();
	float Warning = 0.6f;
	float Blow = GloamBossMoods::ScoreSeconds(Out.Id, GetStage()) + 0.1f;
	switch (Out.Id)
	{
	case Vault:
		Warning = VaultCrouch;
		Blow -= VaultCrouch;                    // its marks begin with the wind-up
		Out.Recover = 1.2f;
		break;
	case SparkWheel:
		Warning = 0.8f;
		Blow = SparkCount * SparkBeat + 0.1f;
		break;
	case Voices:
		Warning = VoiceWarning;
		Blow = VoiceSecond + 0.2f;
		Out.Recover = 1.2f;
		break;
	case Clinker:
		Warning = LumpWarning;
		Blow = 0.4f;
		Out.Recover = 1.1f;
		Out.Cooldown += 0.3f;
		break;
	case Governor:
		Warning = BallWarning;
		Blow = BallSeconds;
		Out.Recover = 1.2f;
		break;
	case DayLine:
	case LeafWheel:
	case Prism:
		Warning = 0.75f;
		break;
	case MistCall:
		Warning = 0.9f;                         // it strikes nobody; those who come do that later
		Blow = 0.7f;
		break;
	default:
		break;
	}
	Out.Windup = Unhurried(Warning, Warning);
	Out.Strike = Unhurried(Blow, Blow);
	return true;
}

// Moves a mark back into the room. False when nobody could stand in it.
bool AGloamBoss::FitMark(FGloamFuse& Mark, const FVector& Near) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return true; }
	if (!Mark.bLane) { return Mode->IsWalkable(Mark.At) || FVector::DistSquared2D(Mark.At, Feet()) < FMath::Square(300.0); }
	// The part of the line that can be seen from its open place nearest to the hero.
	constexpr int32 Looks = 12;
	double Best = UE_DOUBLE_BIG_NUMBER;
	FVector From = Mark.At;
	for (int32 i = 0; i <= Looks; ++i)
	{
		const FVector At = FMath::Lerp(Mark.At, Mark.To, static_cast<double>(i) / Looks);
		const double Off = FVector::DistSquared2D(At, Near);
		if (Off >= Best || !Mode->IsWalkable(At)) { continue; }
		Best = Off;
		From = At;
	}
	if (Best == UE_DOUBLE_BIG_NUMBER) { return false; }
	const FVector Along = (Mark.To - Mark.At).GetSafeNormal2D();
	const FVector Start = StopAtWall(From, -Along, static_cast<float>(FVector::Dist2D(Mark.At, From)));
	const FVector End = StopAtWall(From, Along, static_cast<float>(FVector::Dist2D(Mark.To, From)));
	if (FVector::DistSquared2D(Start, End) < FMath::Square(60.0)) { return false; }
	Mark.At = Start;
	Mark.To = End;
	return true;
}

// Rays that are thrown back by the walls. Each leg is announced a moment after the one before, and warns for as long.
void AGloamBoss::TurnRays(TArray<FGloamFuse>& Marks) const
{
	const UWorld* World = GetWorld();
	const TArray<FGloamFuse> Rays = Marks;
	Marks.Reset();
	for (const FGloamFuse& Ray : Rays)
	{
		FVector From = Ray.At;
		FVector Along = (Ray.To - Ray.At).GetSafeNormal2D();
		double Room = FVector::Dist2D(Ray.At, Ray.To);
		const int32 Legs = Ray.Delay > 0.f ? 2 : 3;
		for (int32 Leg = 0; Leg < Legs && Room > 120.0 && World; ++Leg)
		{
			const FVector Up(0.0, 0.0, 90.0);
			FHitResult Wall;
			const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamBossRay), false);
			const bool bWall = World->LineTraceSingleByObjectType(Wall, From + Up, From + Up + Along * Room, FCollisionObjectQueryParams(ECC_WorldStatic), Params)
				&& !Wall.bStartPenetrating;
			FGloamFuse Mark = Ray;
			Mark.At = From;
			Mark.To = From + Along * (bWall ? static_cast<double>(Wall.Distance) : Room);
			Mark.Delay = Ray.Delay + Leg * GloamBossMoodsLocal::RayTurn;
			Mark.bQuiet = Ray.bQuiet || Leg > 0;
			if (FVector::DistSquared2D(Mark.At, Mark.To) > FMath::Square(40.0)) { Marks.Add(Mark); }
			const FVector Out = Wall.ImpactNormal.GetSafeNormal2D();
			if (!bWall || Out.IsNearlyZero()) { break; }
			Along = (Along - Out * (2.0 * (Along | Out))).GetSafeNormal2D();
			From = FVector(Mark.To.X, Mark.To.Y, 0.0) + Out * 6.0;
			Room = 1100.0;
		}
	}
}

void AGloamBoss::PlaceScore(int32 Move, const FVector& HeroAt)
{
	FGloamScoreIn In;
	In.Boss = Feet();
	In.Hero = HeroAt;
	In.Body = GetSimpleCollisionRadius();
	In.Stage = GetStage();
	TArray<FGloamFuse> Marks;
	GloamBossMoods::Write(Move, In, Score, Marks);
	if (Move == GloamBossMove::Prism) { TurnRays(Marks); }
	for (FGloamFuse& Mark : Marks)
	{
		if (Mark.bAtHero || Move == GloamBossMove::Prism || FitMark(Mark, HeroAt)) { Fuses.Add(Mark); }
	}
}

bool AGloamBoss::WindupNew(const FGloamFoeMove& Move)
{
	using namespace GloamBossMove;
	using namespace GloamBossMoodsLocal;
	// Every attack comes by here, the old ones as well.
	LastMove = Move.Id;
	RoundAt = PickedAt;
	++PairStep;
	if (Move.Id == ForcedMove) { ForcedMove = 0; }
	if (!GloamBossMoods::IsNew(Move.Id)) { return false; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FLook Look = LookOf(Spawn.Kind);
	const FVector Here = Feet();
	const float ToHero = static_cast<float>(FacingTo(AimPoint).Rotation().Yaw);

	EGloamAct Shown = EGloamAct::Slam;
	float After = 0.5f;
	switch (Move.Id)
	{
	case LampSkip:   Shown = EGloamAct::Throw; break;
	case Lash:       Shown = EGloamAct::HeavySwing; break;
	case SparkWheel: Shown = EGloamAct::Spin; After = Move.Strike; break;
	case Voices:     Shown = EGloamAct::CastUp; break;
	case Keys:
	case Star:       Shown = EGloamAct::Conduct; After = Move.Strike; break;
	default:         break;
	}
	Perform(Shown, Move, After);
	if (Fx)
	{
		Fx->Cue(Move.Id == Keys || Move.Id == Star || Move.Id == Voices ? EGloamCue::Bell : EGloamCue::FoeWindup, GetActorLocation(), 0.7f);
		Fx->Motes(Look.First, Here + FVector(0.0, 0.0, 30.0), FVector::UpVector, 16, 260.f, 0.9f, 1.5f);
	}

	NewShots = 0;
	NewClock = 0.f;
	switch (Move.Id)
	{
	case Vault:
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		VaultFrom = Here;
		VaultTo = Mode ? Mode->ClampToFloor(Here, AimPoint) : AimPoint;
		VaultTo.Z = 0.0;
		bAloft = false;
		PlaceScore(Vault, VaultTo);
		break;
	}
	case SparkWheel:
		// The first two fly off to the left and the right of the hero, then the wheel turns towards one of the sides.
		NewWay = Either(Score);
		NewAngle = ToHero + 90.f;
		break;
	case Voices:
		NewAngle = ToHero + Score.FRandRange(0.f, 36.f);
		for (int32 i = 0; i < VoiceCount; ++i)
		{
			const FVector Along = GloamFoeTools::Way(NewAngle + i * 360.f / VoiceCount);
			WarnLine(Here + Along * 90.0, StopAtWall(Here, Along, 100.f + VoiceSpeed * VoiceHome), 2.f * VoiceRadius, Move.Windup);
		}
		break;
	case Clinker:
		NewAngle = ToHero + Score.FRandRange(0.f, 40.f);
		for (int32 i = 0; i < LumpCount; ++i)
		{
			const FVector Along = GloamFoeTools::Way(NewAngle + i * 360.f / LumpCount);
			WarnLine(Here + Along * 170.0, StopAtWall(Here, Along, 560.f), 2.f * LumpRadius, Move.Windup);
		}
		break;
	case Governor:
	{
		// They rise a quarter of the way round from the hero, or as far as three of them allow, and always run away from him first.
		const int32 Count = BallCount();
		NewWay = Either(Score);
		NewAngle = ToHero + (Count == 2 ? 90.f : 60.f);
		while (BallParts.Num() < Count) { BallParts.Add(MakeBall(FLinearColor(0.2f, 0.19f, 0.18f), 0.f, 2.0 * BallHalf / 44.0)); }
		for (int32 i = 0; i < Count; ++i)
		{
			WarnCircle(BallAt(i, 0.f), BallHalf + 30.f, Move.Windup);
			BallParts[i]->SetWorldLocation(BallAt(i, 0.f) + FVector(0.0, 0.0, 70.0));
			BallParts[i]->SetVisibility(true);
		}
		break;
	}
	default:
		break;
	}
	return true;
}

bool AGloamBoss::StrikeNew(const FGloamFoeMove& Move)
{
	using namespace GloamBossMove;
	using namespace GloamBossMoodsLocal;
	if (!GloamBossMoods::IsNew(Move.Id)) { return false; }
	const AGloamWizard* Hero = GetHeroUp();
	const FVector HeroAt = Hero ? FeetOf(Hero) : AimPoint;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Puppet && !Figure) { Puppet->Play(EGloamPose::Strike, FMath::Min(Move.Strike, 0.7f)); }
	switch (Move.Id)
	{
	case Vault:
		bAloft = true;
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		if (Fx)
		{
			Fx->Cue(EGloamCue::ChargeRush, GetActorLocation(), 0.6f);
			Fx->Motes(EGloamMote::Dust, Feet() + FVector(0.0, 0.0, 10.0), FVector::UpVector, 26, 320.f, 0.9f, 1.8f);
		}
		break;
	case SparkWheel:
	case Governor:
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.55f); }
		break;
	case Voices:
		ThrowVoices(NewAngle);
		// The second ring flies between the first. Its lines stand as long as those did.
		for (int32 i = 0; i < VoiceCount; ++i)
		{
			const FVector Along = GloamFoeTools::Way(NewAngle + (i + 0.5f) * 360.f / VoiceCount);
			WarnLine(Feet() + Along * 90.0, StopAtWall(Feet(), Along, 100.f + VoiceSpeed * VoiceHome), 2.f * VoiceRadius, VoiceSecond);
		}
		break;
	case Clinker:
		ThrowClinker();
		break;
	default:
		PlaceScore(Move.Id, HeroAt);
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.7f); }
		break;
	}
	return true;
}

void AGloamBoss::ThrowVoices(float Angle)
{
	using namespace GloamBossMoodsLocal;
	for (int32 i = 0; i < VoiceCount; ++i)
	{
		FGloamShotPlan Plan;
		Plan.Direction = GloamFoeTools::Way(Angle + i * 360.f / VoiceCount);
		Plan.From = Feet() + Plan.Direction * 100.0;
		Plan.Speed = VoiceSpeed;
		Plan.Radius = VoiceRadius;
		Plan.Seconds = 6.f;
		Plan.ReturnAfter = VoiceHome;
		Plan.bTrail = true;
		Plan.TrailOf = EGloamMote::Star;
		Plan.Hit = MakeHit(0.6f, EGloamElement::Brine, 140.f);
		AGloamFoeShot::Throw(this, Plan);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, GetActorLocation(), 1.3f); }
}

void AGloamBoss::ThrowClinker()
{
	using namespace GloamBossMoodsLocal;
	for (int32 i = 0; i < LumpCount; ++i)
	{
		FGloamShotPlan Plan;
		Plan.Direction = GloamFoeTools::Way(NewAngle + i * 360.f / LumpCount);
		Plan.From = Feet() + Plan.Direction * 200.0;
		Plan.Speed = LumpSpeed;
		Plan.Slows = 0.2f;
		Plan.Radius = LumpRadius;
		Plan.Seconds = Score.FRandRange(1.2f, 2.f);
		Plan.Height = 28.f;
		Plan.MeshName = TEXT("SM_EngineCoal");
		Plan.bRolls = true;
		Plan.bPlainLook = true;
		Plan.bTrail = true;
		Plan.TrailOf = EGloamMote::Ember;
		Plan.Hit = MakeHit(0.6f, EGloamElement::Ember, 200.f);
		const TWeakObjectPtr<AGloamBoss> Me(this);
		Plan.Landed = [Me](const FVector& At, bool bWall)
		{
			if (!Me.IsValid() || !Me->IsUp()) { return; }
			FGloamFuse Mark;
			Mark.At = FVector(At.X, At.Y, 0.0);
			Mark.Radius = ClinkerRadius;
			Mark.Fuse = ClinkerFuse;
			Mark.Share = 0.7f;
			Mark.PatchSeconds = 2.4f;
			Mark.Tag = GloamBossMove::Clinker;
			Me->Fuses.Add(Mark);
		};
		AGloamFoeShot::Throw(this, Plan);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::BarrelRoll, GetActorLocation(), 0.8f);
		Fx->Motes(EGloamMote::Smoke, GetActorLocation(), FVector::UpVector, 18, 260.f, 0.7f, 2.2f, FLinearColor(0.12f, 0.11f, 0.1f));
	}
}

int32 AGloamBoss::BallCount() const { return GetStage() >= 2 ? 3 : 2; }

// On a widening way. The nearer to the engine the quicker they are round, but the ball itself always runs equally fast.
FVector AGloamBoss::BallAt(int32 Index, float Elapsed) const
{
	using namespace GloamBossMoodsLocal;
	const float Near = GetSimpleCollisionRadius() + BallFrom;
	const float Grow = FMath::Max((BallFar - Near) / BallSeconds, 1.f);
	const float Out = Near + Grow * Elapsed;
	// The angle is the sum of speed / radius while the radius grows evenly.
	const float Round = FMath::RadiansToDegrees(FMath::Sqrt(BallSpeed * BallSpeed - Grow * Grow) / Grow * FMath::Loge(Out / Near));
	return Feet() + GloamFoeTools::Way(NewAngle + Index * 360.f / BallCount() + NewWay * Round) * Out;
}

bool AGloamBoss::StrikeTickNew(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamBossMove;
	using namespace GloamBossMoodsLocal;
	if (!GloamBossMoods::IsNew(Move.Id)) { return false; }
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Move.Id)
	{
	case Vault:
	{
		if (!bAloft) { break; }
		const float Share = FMath::Clamp(Elapsed / VaultAir, 0.f, 1.f);
		const FVector Wanted = FMath::Lerp(VaultFrom, VaultTo, static_cast<double>(FMath::SmoothStep(0.f, 1.f, Share)));
		Glide(this, Wanted - Feet(), true);
		if (Puppet) { Puppet->SetLift(FMath::Sin(Share * UE_PI) * 330.f); }
		if (Share < 1.f) { break; }
		TouchDown();
		break;
	}
	case SparkWheel:
		NewClock -= DeltaTime;
		while (NewClock <= 0.f && NewShots < SparkCount)
		{
			NewClock += SparkBeat;
			++NewShots;
			for (int32 Arm = 0; Arm < (GetStage() >= 1 ? 2 : 1); ++Arm)
			{
				FGloamShotPlan Plan;
				Plan.Direction = GloamFoeTools::Way(NewAngle + (Arm == 0 ? 0.f : 180.f));
				Plan.From = Feet() + Plan.Direction * (GetSimpleCollisionRadius() + SparkFrom);
				Plan.Speed = SparkSpeed;
				Plan.Radius = SparkRadius;
				Plan.Seconds = 3.6f;
				Plan.bTrail = true;
				Plan.TrailOf = EGloamMote::Ember;
				Plan.Hit = MakeHit(0.45f, EGloamElement::Ember, 120.f);
				AGloamFoeShot::Throw(this, Plan);
			}
			NewAngle += NewWay * SparkStep;
			if (Fx && NewShots % 3 == 1) { Fx->Cue(EGloamCue::KnifeThrow, GetActorLocation(), 0.7f); }
		}
		break;
	case Voices:
		if (NewShots == 0 && Elapsed >= VoiceSecond)
		{
			NewShots = 1;
			ThrowVoices(NewAngle + 180.f / VoiceCount);
		}
		break;
	case Governor:
		TickBalls(Elapsed, DeltaTime);
		break;
	default:
		break;
	}
	return true;
}

void AGloamBoss::TickBalls(float Elapsed, float DeltaTime)
{
	using namespace GloamBossMoodsLocal;
	AGloamWizard* Hero = GetHeroUp();
	UGloamFx* Fx = UGloamFx::Get(this);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bPuff = FMath::Fmod(Elapsed, 0.07f) < DeltaTime;
	bool bHit = false;
	FVector From = Feet();
	for (int32 i = 0; i < BallCount() && i < BallParts.Num(); ++i)
	{
		const FVector At = BallAt(i, Elapsed);
		const bool bThere = !Mode || Mode->IsWalkable(At);
		if (BallParts[i])
		{
			BallParts[i]->SetWorldLocationAndRotation(At + FVector(0.0, 0.0, 70.0), FRotator(Elapsed * 300.f, i * 90.f, 0.f));
			BallParts[i]->SetVisibility(bThere);
		}
		if (!bThere) { continue; }
		if (Fx && bPuff)
		{
			Fx->Motes(EGloamMote::Spark, At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 4, 260.f, 0.7f);
			Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 70.0), FVector::UpVector, 1, 90.f, 0.5f, 1.4f);
		}
		if (!bHit && Hero && FVector::DistSquared2D(At, FeetOf(Hero)) < FMath::Square(BallHalf + HeroRadius - LineEdge))
		{
			bHit = true;
			From = At;
		}
	}
	if (!bHit || NewRest > 0.f) { return; }
	NewRest = 0.9f;
	FGloamHit Hit = MakeHit(0.9f, EGloamElement::Force, 460.f);
	Hit.Origin = From;
	if (Fx) { Fx->Cue(EGloamCue::FoeStrike, From, 0.7f); }
	StrikeOne(Hero, Hit);
}

// Back on the floor. Whoever is still under it is set aside, or two bodies would stand in one place.
void AGloamBoss::TouchDown()
{
	if (!bAloft) { return; }
	bAloft = false;
	if (Puppet) { Puppet->SetLift(0.f); }
	if (!IsUp()) { return; }
	if (AGloamWizard* Hero = GetHeroUp())
	{
		const float Gap = GapTo(Hero);
		if (Gap < 6.f)
		{
			const FVector Away = (FeetOf(Hero) - Feet()).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector));
			Glide(Hero, Away * (6.0 - Gap), true);
		}
	}
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
}

void AGloamBoss::EndNew(const FGloamFoeMove& Move, bool bCut)
{
	if (!GloamBossMoods::IsNew(Move.Id)) { return; }
	TouchDown();
	HideBalls();
	if (bCut) { ClearFuses(); }
}

void AGloamBoss::HideBalls()
{
	for (UStaticMeshComponent* Part : BallParts)
	{
		if (Part) { Part->SetVisibility(false); }
	}
}

bool AGloamBoss::LandNew(const FGloamFuse& Fuse)
{
	using namespace GloamBossMoodsLocal;
	if (!GloamBossMoods::IsNew(Fuse.Tag)) { return false; }
	if (Fuse.Lays != EGloamBossFloor::None)
	{
		PourFloor(Fuse);
		MarkLanded(Fuse);
		return true;
	}
	FLook Look = LookOf(Spawn.Kind);
	if (Fuse.bOwnElement && Fuse.Element != Look.Element)
	{
		Look.Element = Fuse.Element;
		Look.First = Fuse.Element == EGloamElement::Volt ? EGloamMote::Spark : (Fuse.Element == EGloamElement::Ember ? EGloamMote::Ember
			: (Fuse.Element == EGloamElement::Brine ? EGloamMote::Splash : EGloamMote::Dust));
	}
	// Every mark still lands and gets its own feedback. For a quick succession,
	// trace the later footprints with motes instead of peaking the point lights
	// and camera shake once for each ray, ring and echoed strike.
	bStrongImpact = !Fuse.bQuiet && ImpactCadence.Take(FPlatformTime::Seconds());
	MarkLanded(Fuse);
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Up(0.0, 0.0, 20.0);
	const bool bHeavy = !Fuse.bLane && Fuse.Radius >= 190.f;
	if (Fx)
	{
		if (!bStrongImpact)
		{
			const int32 Count = Fuse.bLane ? 9 : 12;
			for (int32 I = 0; I < Count; ++I)
			{
				const FVector At = Fuse.bLane
					? FMath::Lerp(Fuse.At, Fuse.To, (I + 0.5) / Count)
					: Fuse.At + GloamFoeTools::Way(I * 360.f / Count) * (Fuse.Radius * 0.84f);
				Fx->Motes(Look.First, At + Up, FVector::UpVector, 1, 137.f, 0.31f, 0.77f, FLinearColor(0.59f, 0.59f, 0.59f));
			}
			if (!Fuse.bQuiet && !Fuse.bLane) { Fx->Scar(Fuse.At, Fuse.Radius * 0.55f, Look.Element); }
		}
		else if (Fuse.bLane)
		{
			Fx->Beam(Fuse.At + Up * 2.0, Fuse.To + Up * 2.0, Fuse.Radius * 1.5f, 0.3f, Look.Element);
			for (const double T : { 0.2, 0.5, 0.8 }) { Fx->Motes(Look.First, FMath::Lerp(Fuse.At, Fuse.To, T) + Up, FVector::UpVector, Fuse.Radius > 150.f ? 16 : 6, 380.f, 0.5f, 1.4f); }
			Fx->Motes(Look.Second, FMath::Lerp(Fuse.At, Fuse.To, 0.35) + Up, FVector::UpVector, 5, 300.f, 0.7f, 1.2f);
		}
		else
		{
			Fx->Ring(Fuse.At, Fuse.Radius, 0.25f, Look.Element);
			Fx->Motes(Look.First, Fuse.At + Up, FVector::UpVector, bHeavy ? 30 : 8, 360.f, 0.7f, 1.4f);
			Fx->Motes(Look.Second, Fuse.At + Up, FVector::UpVector, bHeavy ? 16 : 4, 420.f, 0.8f, 1.2f);
			if (!Fuse.bQuiet) { Fx->Scar(Fuse.At, Fuse.Radius * 0.55f, Look.Element); }
		}
		if (!Fuse.bQuiet) { Fx->Cue(Fuse.Tag == GloamBossMove::Vault && bHeavy ? EGloamCue::EngineStomp : EGloamCue::FoeStrike, Fuse.At, bHeavy ? 0.65f : 0.9f); }
	}
	if (bHeavy && bStrongImpact)
	{
		if (AGloamWizard* Hero = GetHeroUp()) { Hero->Shake(0.3f); }
	}
	if (Fuse.PatchSeconds > 0.f) { AGloamFoePatch::Lay(this, Fuse.At, FMath::Min(Fuse.Radius, 100.f), Fuse.PatchSeconds, MakeHit(0.22f, Look.Element)); }
	if (NewRest > 0.f) { return true; }             // of marks that land together only one strikes
	const FGloamHit Hit = MakeHit(Fuse.Share, Look.Element, bHeavy ? 480.f : 200.f);
	const float Taken = Fuse.bLane ? StrikeLine(Fuse.At, Fuse.To, Fuse.Radius, Hit) : StrikeCircle(Fuse.At, Fuse.Radius, Hit, false);
	if (Taken > 0.f) { NewRest = 0.35f; }
	return true;
}

// ---------------------------------------------------------------- Commands

#if !UE_BUILD_SHIPPING
namespace GloamBossMoodsLocal
{
	void ForEachBoss(UWorld* World, TFunctionRef<void(AGloamBoss&)> What)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode) { return; }
		const TArray<TWeakObjectPtr<AGloamFoe>> Everyone = Mode->GetFoes();
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Everyone)
		{
			AGloamBoss* Boss = ::Cast<AGloamBoss>(Entry.Get());
			if (Boss && Boss->IsUp()) { What(*Boss); }
		}
	}

	void MoodCommand(const TArray<FString>& Args, UWorld* World)
	{
		FString Names;
		int32 Wanted = INDEX_NONE;
		for (int32 i = 0; i < static_cast<int32>(EGloamBossMood::Count); ++i)
		{
			const TCHAR* Name = GloamBossMoods::MoodName(static_cast<EGloamBossMood>(i));
			Names += TEXT(" ");
			Names += Name;
			if (Args.Num() > 0 && Args[0].Equals(Name, ESearchCase::IgnoreCase)) { Wanted = i; }
		}
		if (Wanted != INDEX_NONE) { ForcedMood = static_cast<EGloamBossMood>(Wanted); }
		else { UE_LOG(LogGloam, Display, TEXT("Gloam.BossMood <name>, one of:%s. It holds for all bosses until Gloam.BossMood None"), *Names); }
		ForEachBoss(World, [Wanted](AGloamBoss& Boss)
		{
			if (Wanted > 0 && Boss.IsAwake()) { Boss.SetMood(ForcedMood); }
			UE_LOG(LogGloam, Display, TEXT("BOSS FIGHT %s"), *Boss.ReportFight());
		});
	}

	void MoveCommand(const TArray<FString>& Args, UWorld* World)
	{
		ForEachBoss(World, [&Args](AGloamBoss& Boss)
		{
			TArray<int32> All;
			GloamBossMoods::AllMoves(Boss.GetKind(), All);
			FString Names;
			for (const int32 Move : All)
			{
				const TCHAR* Name = GloamBossMoods::MoveName(Boss.GetKind(), Move);
				Names += TEXT(" ");
				Names += Name;
				if (Args.Num() > 0 && Args[0].Equals(Name, ESearchCase::IgnoreCase))
				{
					Boss.ForceMove(Move);
					return;
				}
			}
			UE_LOG(LogGloam, Display, TEXT("Gloam.BossMove <name>, one of:%s"), *Names);
		});
	}

	FAutoConsoleCommandWithWorldAndArgs MoodConsole(TEXT("Gloam.BossMood"),
		TEXT("The mood of this boss and of all that follow: Gloam.BossMood <Restless|Armoured|Summoning|Lights|Mirrored|EarlyRage|Pairs|Smoulder|None>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MoodCommand));
	FAutoConsoleCommandWithWorldAndArgs MoveConsole(TEXT("Gloam.BossMove"),
		TEXT("What the living boss does next, whether this fight has it or not: Gloam.BossMove <name>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&MoveCommand));
}
#endif

#undef LOCTEXT_NAMESPACE
