// GLOAMDELVE shared contract. FROZEN: nobody edits this file without the lead.
// Shared enums, structs and small inline helpers. No system logic lives here.
#pragma once

#include "CoreMinimal.h"
#include "Rules/GloamWays.h"
#include "Misc/DateTime.h"
#include "Misc/Guid.h"
#include "World/GloamSideSave.h"
#include "Rules/GloamTradesSave.h"
#include "Rules/GloamBelowSave.h"
#include "Rules/GloamDiceSave.h"
#include "Rules/GloamPowerSave.h"
#include "Rules/GloamArmourySave.h"
#include "Rules/GloamForgeSave.h"
#include "Rules/GloamCompanySave.h"
#include "Rules/GloamHireSave.h"
#include "Rules/GloamHomeSave.h"
#include "Rules/GloamChoicesSave.h"
#include "Rules/GloamVowsSave.h"
#include "GloamTypes.generated.h"

// ---------------------------------------------------------------- Constants

namespace GloamConst
{
	inline constexpr float CellSize = 400.f;        // one floor tile, cm
	inline constexpr float WallHeight = 320.f;
	inline constexpr float CameraYaw = 45.f;        // walls on the -X and -Y side of a room are nearest the camera
	inline constexpr float CameraPitch = -52.f;
	inline constexpr int32 PackSize = 40;           // 8 columns x 5 rows
	inline constexpr int32 PackColumns = 8;
	inline constexpr int32 SpellButtons = 5;        // Lamp Dart is always on the basic attack
	inline constexpr int32 MaxRank = 20;            // starting learned limit. GloamCrests::Limit raises it to 40. Gear can add 5.
	inline constexpr int32 MaxTonics = 3;
	inline constexpr int32 BossEvery = 5;
	inline constexpr int32 SaveVersion = 1;         // new fields load as their defaults, so version one saves still work
	inline constexpr int32 MaxGrid = 72;            // cells along one side of a floor
	inline constexpr int32 ClassSpellCount = 8;     // the first is the basic attack
	inline constexpr int32 MasteryBranches = 3;
	inline constexpr int32 MasteryTiers = 6;        // 0..4 stat nodes, 5 the keystone; after it an endless node, tier 6
	inline constexpr int32 TraderStock = 6;
	inline constexpr int32 LensQualities = 5;
	inline constexpr int32 LensTray = 60;           // loose lenses a hero can keep
	inline constexpr int32 SecondLensRank = 8;      // rank at which a skill gets its second lens place
	inline constexpr int32 StashSize = 120;         // shared by all heroes
	inline constexpr int32 StashColumns = 12;
	inline constexpr int32 MaxTide = 10;
	inline constexpr int32 ContractCount = 3;
	inline constexpr int32 MatchedFromFloor = 10;
	inline constexpr int32 MoonlitFromFloor = 8;
	inline constexpr int32 AbyssalFromFloor = 25;
}

// ---------------------------------------------------------------- Enums

UENUM()
enum class EGloamTeam : uint8 { Hero, Foe };

// Hero classes. Saved by name, so add new ones at the end and never rename.
UENUM()
enum class EGloamHeroClass : uint8
{
	Wizard, Bellwarden, Harrier, Wickblade, Clockwright,
	Tidecaller, Ashsmith, Thornkeeper, Stormrunner, Gravebinder,
	// Reach HeroClass
	Sunweaver, Anchorite, Falconer, Rimeblade, Glasswright,
	Mistseer, Wreckdiver, Dunestalker, Mothdancer, Sparkmason,
	Starcaller, Saltknight, Marshwarden, Emberfox, Brewkeeper,
	Hymnist, Ironclad, Moonhunter, Revenant, Runesmith,
	Cloudbinder, Tuskguard, Kitewarden, Thornveil, Sandwright,
	Dreamteller, Pearlguard, Flintlock, Oathbreaker, Swarmkeeper,
	Cometseer, Basaltborn, Fenrider, Mirage, Wirewalker,
	Orchidist, Galeheart, Stagcaller, Cuttleblade, Starforger,
	Tollkeeper, Glacierborn, Spindrifter, Scorchwing, Gravetinker,
	Aurorist, Goldhand, Nightjar, Stormscar, Coralwright,
	// End Reach
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamElement : uint8 {
	Force, Ember, Brine, Volt,
	// Reach Element
	Frost, Venom, Shade, Radiance, Earth, Wind,
	// End Reach
	Count UMETA(Hidden) };

UENUM()
enum class EGloamAttribute : uint8 {
	Insight, Vigor, Clarity, Reflex,
	// Reach Attribute
	Might, Spirit, Fortitude, Fortune, Cunning, Discipline, Agility, Bond,
	// End Reach
	Count UMETA(Hidden) };

constexpr int32 GloamAttributeBase(EGloamAttribute Which)
{
	return Which <= EGloamAttribute::Reflex ? 5 : 0;
}

UENUM()
enum class EGloamSpell : uint16
{
	None, LampDart, GlassLance, TidalRing, VoltTether, StillPool, LensWard, Lodestar, LittleOrrery,
	// Bellwarden. Saved by name: add at the end, never rename.
	MaulSwing, AnchorToss, BellSlam, BreakerCharge, BrassGuard, Riptide, DeepToll, FaultLine,
	// Harrier
	BarbShot, FanVolley, ReelSnare, HoundCall, SmokeLamp, PinningHarpoon, GullFlock, BarbRain,
	// Wickblade
	WickCut, FlickerStep, LampToss, HeelTurn, GutterOut, HookAndPull, ThousandWicks, LastLight,
	// Clockwright
	RivetShot, SpitterTurret, ClockworkMice, CoilPost, Overwind, WalkingEngine, MagnetCrank, GreatOrrery,
	// Tidecaller
	SaltNeedle, BoreWave, SoundingBell, Undertow, FoamMantle, RimeLattice, Moonwell, DrowningSky,
	// Ashsmith
	ForgeBlow, Crucible, CinderFan, AnvilDrop, IronApron, Quench, FurnaceMarch, WhiteHeat,
	// Thornkeeper
	BriarArrow, BramblePatch, SeedBurst, SporeFlight, Barkskin, RootKnot, WildOrchard, CanopyFall,
	// Stormrunner
	ArcKnife, ForkedSky, Cloudburst, FlashLine, StaticVeil, Thunderclap, BallLightning, SkyBreak,
	// Gravebinder
	SoulThread, WakeFlame, BoneChime, PaleRiders, Shroud, MourningPool, LastRites, FuneralPyre,
	// Reach Spell
	Sunbeam, Corona, GoldenHour, Daystride, Sunshield, SolarWind, CrownOfNoon, StarShower,
	RockPick, FaultHammer, CragRoar, StonePlunge, LivingWall, SunkenPit, DeepTremor, MountainHeart,
	Pinion, TalonFan, StoopingHawk, Wingbeat, Feathercloak, JessLine, HighFlock, EyrieStorm,
	IceFlick, ShiverCut, ShatterKnives, FrostSkate, Snowblind, GlacialRing, FrozenMirror, BlackHail,
	PrismShot, SplitLight, LensTower, MirrorHop, SilverBacking, PrismGarden, SunDial, FractureStar,
	Dewdrop, SporeMist, FeverDream, LostHorizon, FogCurtain, VanishingTide, MarshLights, ChokingSea,
	KeelSwing, SalvageHook, HullBreach, DeepDescent, PressureSeal, BilgeBlast, DredgeLine, Shipbreaker,
	FlintArrow, GlassSand, Sandblast, MirageStep, DustVeil, NeedleDune, DevilWind, StoneRain,
	WingEdge, SilkNeedles, LanternLure, VelvetRush, Cocoon, SeverThreads, MidnightDance, MothSwarm,
	CopperBolt, LiveCircuit, FuseBox, RailRush, ShockMesh, SparkTower, ArcWelder, GridFailure,
	NightRay, GravityWell, CometDrop, StarSkip, EventHorizon, SilverStreaks, Planetarium, Skyfall,
	ShellStrike, Consecrate, TideChain, ShoreCharge, SeaGlass, BrightDecree, PillarOfSalt, HighTide,
	ReedArrow, PitcherTrap, BlackBog, BogBound, ReedWall, Fireflies, PlagueFlock, ReedWhirl,
	FoxBite, FoxSparks, AshCircle, RedStreak, CinderTail, ClawFlurry, FlameTrail, WildBlaze,
	AcidGlob, FireFlask, VapourCloud, BottleRocket, CorkArmour, GluePot, Distiller, CausticRain,
	ClearNote, Rebuke, ChoirCall, ResonantCry, QuietHymn, HighNote, SevenVoices, FinalChorus,
	RivetStrike, StampingPress, SteelMarch, BoilerRam, IronGate, SteamVent, HammerMill, FoundryFall,
	CrescentShot, MoonSpike, TrackingStars, TwilightLeap, SilverMoon, StarQuiver, DarkMoon, LunarFall,
	GhostBite, SoulScissors, GraveHook, PaleStep, DeathMask, ColdGrave, NightPassage, SpiritHarvest,
	RuneBolt, StoneScript, SealedSpark, GlyphLine, BronzeSeal, RunicPillar, WordOfStorms, AwakenedScript,
	Skylance, WindShear, BoltTrain, CloudStep, NimbusSkin, ThunderThread, Stormfront, CloudCage,
	TuskSwing, IvorySlam, WinterBellow, HerdRush, BrowGuard, Iceberg, WarTotem, Tuskfall,
	Silkflight, Switchback, KiteSnare, GaleLift, Stormcloth, BoltString, WindSalute, ThunderKites,
	SpineFlick, CutAndSow, Thicket, RootRush, BriarShroud, EarthRose, RoseScythes, GardenOfTeeth,
	GlassGrain, Hourglass, SolarMark, DuneVault, SandShell, SunClock, SandBurial, HighSun,
	DrowsyPin, NightTerror, IceFlower, Sleepwalk, WakingDream, Nightwell, SleepGarden, MidnightBells,
	PearlBash, RollingTide, ShellLight, BreakerRush, NacreMail, DawnChant, MoonLagoon, OceanSong,
	FuseArrow, FlareSkip, PowderKeg, BlastJump, SmokeScreen, LeadShower, Broadside, Shrapnel,
	PromiseCut, BrokenBond, FireTithe, HollowLunge, LastPromise, TraitorBrand, BlackVerdict, WakeOfAsh,
	WorkerSting, WaxNest, WorkerCloud, WingVault, Beeswax, WingChorus, RoyalHive, SwarmFlight,
	TailRay, CometDust, BrightTransit, LightYear, FrostHalo, StellarTrail, BlueComet, TransitOfFire,
	CrustCrack, BasaltSpire, LavaPocket, CraterDive, ObsidianGuard, Eruption, Rockslide, Volcano,
	SedgeShot, BogPike, FenFlood, MarshLeap, ReedMantle, BogSnare, AdderFlight, PeatSpring,
	GlareCut, SplitMirror, SilkFan, Sunvault, RefractedImage, Sirocco, TwinSuns, PalaceOfWind,
	ArcRivet, LiveCable, SnapReel, WireLeap, CoilMail, MotorNest, WireGrid, MagneticRain,
	PetalDart, OrchidHeart, SunPetals, FlowerPath, BudGuard, GrowingLight, FloweringDoom, HealingGrove,
	GustBash, AirBlades, WingCrash, SoaringCharge, EagleGuard, SkyCry, WildGale, LandingStorm,
	AntlerShot, ForkedHorn, PoisonLick, WhiteTail, OakBark, Rotwood, StampedingHerd, DeepForest,
	InkNick, JetStream, AbyssalCord, ReefSlash, InkCloud, DeepFeed, LastEmbrace, BlackWater,
	StarNail, LightForge, AnvilRain, RocketBoots, AlloyShield, SkyPress, ForgeOfStars, FallenAnvil,
	TollRay, SoulTithe, KeyChain, VaultShift, Escrow, Lockbox, FinalDebt, IronLedger,
	FloeBreaker, IceDrift, IcyCliff, GlacierRush, PolarGuard, FjordPillar, FrostHold, WhiteBurial,
	SprayShot, Whitecaps, SkimmingGale, Windward, FoamGuard, TradeWind, SaltyRain, EyeOfTheGale,
	BurningTalon, FlameWings, HotGust, FireDive, Molt, FeatherSpray, PhoenixFall, DanceOfWings,
	SplinterShot, BoneCradle, BuriedGear, BoneVault, MarrowShell, SpineCable, BonePrison, OssuaryFall,
	PolarNeedle, ColdRibbon, SkyCurrent, RibbonStep, AuroraVeil, LightCurtain, PolarDawn, ChargedSnow,
	MintHammer, CoinPress, GoldenPost, CrownCharge, KingsGuard, FlyingCoin, RoyalSanctum, CoinShower,
	QuietArrow, DuskThread, HuntingWind, SilentWing, NightPlumage, FeatherSpike, MidnightHunt, BlackFlock,
	StaticCut, LightningLeech, WaveBlades, StormSlip, ShockingGuard, Undercurrent, ThunderWheel, RisingSea,
	ReefBolt, CoralBed, StingingBloom, SprayLeap, CoralPlate, UrchinMine, BlueLagoon, LivingReef,
	// End Reach
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamSlot : uint8
{
	None, Weapon, Offhand, Helmet, Chest, Gloves, Boots, Amulet, RingLeft, RingRight,
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamRarity : uint8 { Plain, Etched, Gilded, Storied, Matched, Moonlit, Abyssal, Count UMETA(Hidden) };   // Matched: one piece of a set, see FGloamSetInfo

// The numbers above are saved, so new rarities stand at the end. This is their order from common to rarest: compare with it, not with < on the enum.
inline int32 GloamRarityRank(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Plain:   return 0;
	case EGloamRarity::Etched:  return 1;
	case EGloamRarity::Gilded:  return 2;
	case EGloamRarity::Moonlit: return 3;
	case EGloamRarity::Storied: return 4;
	case EGloamRarity::Matched: return 5;
	case EGloamRarity::Abyssal: return 6;
	default:                    return 7;
	}
}

// Flat stats are plain amounts. Stats marked % are stored as fractions (0.12 = 12%).
UENUM()
enum class EGloamStat : uint8
{
	WeaponDamage,   // flat, weapon base only
	Armour,         // flat
	Health,         // flat
	Mana,           // flat
	Insight, Vigor, Clarity, Reflex,                    // flat attribute points
	SpellPower,     // %, all elements
	ForcePower, EmberPower, BrinePower, VoltPower,      // %, one element
	CritChance, CritDamage, CastSpeed, CooldownCut,     // %
	ManaRegen, MoveSpeed, DodgeRecharge, Luck,          // %
	HealthOnKill,   // flat
	SpellRanks,     // flat, whole ranks added to every learned spell
	// Round four: lines that pay for a way to fight, all %. What each one asks for stands in Hero/GloamPowers4.cpp.
	VersusOpen, AfterDodge, PerFoeNear, LowGauge, FullGauge, VersusLone, VersusFar, VersusClose, VersusAiling, LowHealth, StillGuard, Weave,
	// Reach Stat
	Might, Spirit, Fortitude, Fortune, Cunning, Discipline, Agility, Bond,
	FrostPower, VenomPower, ShadePower, RadiancePower, EarthPower, WindPower,
	// End Reach
	Count UMETA(Hidden)
};

// Storied item powers that change spells.
UENUM()
enum class EGloamPower : uint16
{
	None, SplitWick, ReturningGlass, UndertowKnot, LongCircuit, WalkingPool, BrokenMirror, SecondSky, BorrowedMoon,
	EchoStep,
	// Bellwarden
	SecondStroke, ChainedAnchor, RollingThunder, LivingBrass,
	// Harrier
	SplitBarb, TwinHounds, LingeringSmoke, StormGulls,
	// Wickblade
	FourthKnife, WarmShadow, TwinWicks, LongFuse,
	// Clockwright
	SpareParts, IronNursery, LiveWire, PocketSun,
	// Round four, five for each class in the order of the classes. Played by Hero/GloamPowers4.*.
	ThawingDart, ShatterLine, TurningTide, KiteSparks, FallingHour,
	TollingAnchor, SurfBreaker, ClosedGate, HungryFault, ReliefBell,
	HarpoonersDebt, BackwardQuiver, StrayGull, ThornSnare, RainMark,
	BurntShadow, WideNet, ShortFuse, EmptyRoom, OpenCurtain,
	ForemansChalk, MouseKing, SalvageCrank, WarmGears, PocketOrbit,
	// Storied powers of the outer coast, one per skill.
	SaltPrism, PierBreaker, SeafloorEcho, SunkenCompass, SealFur, HoarBloom, PearlTide, CloudSluice,
	HammerTongs, IronRiver, FireBellows, TripHammer, BlackEnamel, SteamJacket, MarchingHearth, OreHeart,
	ForkedYew, FenceThorns, Germination, Puffcap, AnnualRings, Taproot, HighBoughs, WidowmakerBough,
	StormEdge, CopperLadder, SheetRain, LightRail, StElmosVeil, PressureFront, RollingStorm, RainOfGlass,
	CrossStitch, PaleBeacon, HollowBone, NightProcession, LongMourning, BlackWater, LastBreath, AshenWake,
	// Reach Power
	RelicSunbeam, RelicCorona, RelicGoldenHour, RelicDaystride,
	RelicSunshield, RelicSolarWind, RelicCrownOfNoon, RelicStarShower,
	RelicRockPick, RelicFaultHammer, RelicCragRoar, RelicStonePlunge,
	RelicLivingWall, RelicSunkenPit, RelicDeepTremor, RelicMountainHeart,
	RelicPinion, RelicTalonFan, RelicStoopingHawk, RelicWingbeat,
	RelicFeathercloak, RelicJessLine, RelicHighFlock, RelicEyrieStorm,
	RelicIceFlick, RelicShiverCut, RelicShatterKnives, RelicFrostSkate,
	RelicSnowblind, RelicGlacialRing, RelicFrozenMirror, RelicBlackHail,
	RelicPrismShot, RelicSplitLight, RelicLensTower, RelicMirrorHop,
	RelicSilverBacking, RelicPrismGarden, RelicSunDial, RelicFractureStar,
	RelicDewdrop, RelicSporeMist, RelicFeverDream, RelicLostHorizon,
	RelicFogCurtain, RelicVanishingTide, RelicMarshLights, RelicChokingSea,
	RelicKeelSwing, RelicSalvageHook, RelicHullBreach, RelicDeepDescent,
	RelicPressureSeal, RelicBilgeBlast, RelicDredgeLine, RelicShipbreaker,
	RelicFlintArrow, RelicGlassSand, RelicSandblast, RelicMirageStep,
	RelicDustVeil, RelicNeedleDune, RelicDevilWind, RelicStoneRain,
	RelicWingEdge, RelicSilkNeedles, RelicLanternLure, RelicVelvetRush,
	RelicCocoon, RelicSeverThreads, RelicMidnightDance, RelicMothSwarm,
	RelicCopperBolt, RelicLiveCircuit, RelicFuseBox, RelicRailRush,
	RelicShockMesh, RelicSparkTower, RelicArcWelder, RelicGridFailure,
	RelicNightRay, RelicGravityWell, RelicCometDrop, RelicStarSkip,
	RelicEventHorizon, RelicSilverStreaks, RelicPlanetarium, RelicSkyfall,
	RelicShellStrike, RelicConsecrate, RelicTideChain, RelicShoreCharge,
	RelicSeaGlass, RelicBrightDecree, RelicPillarOfSalt, RelicHighTide,
	RelicReedArrow, RelicPitcherTrap, RelicBlackBog, RelicBogBound,
	RelicReedWall, RelicFireflies, RelicPlagueFlock, RelicReedWhirl,
	RelicFoxBite, RelicFoxSparks, RelicAshCircle, RelicRedStreak,
	RelicCinderTail, RelicClawFlurry, RelicFlameTrail, RelicWildBlaze,
	RelicAcidGlob, RelicFireFlask, RelicVapourCloud, RelicBottleRocket,
	RelicCorkArmour, RelicGluePot, RelicDistiller, RelicCausticRain,
	RelicClearNote, RelicRebuke, RelicChoirCall, RelicResonantCry,
	RelicQuietHymn, RelicHighNote, RelicSevenVoices, RelicFinalChorus,
	RelicRivetStrike, RelicStampingPress, RelicSteelMarch, RelicBoilerRam,
	RelicIronGate, RelicSteamVent, RelicHammerMill, RelicFoundryFall,
	RelicCrescentShot, RelicMoonSpike, RelicTrackingStars, RelicTwilightLeap,
	RelicSilverMoon, RelicStarQuiver, RelicDarkMoon, RelicLunarFall,
	RelicGhostBite, RelicSoulScissors, RelicGraveHook, RelicPaleStep,
	RelicDeathMask, RelicColdGrave, RelicNightPassage, RelicSpiritHarvest,
	RelicRuneBolt, RelicStoneScript, RelicSealedSpark, RelicGlyphLine,
	RelicBronzeSeal, RelicRunicPillar, RelicWordOfStorms, RelicAwakenedScript,
	RelicSkylance, RelicWindShear, RelicBoltTrain, RelicCloudStep,
	RelicNimbusSkin, RelicThunderThread, RelicStormfront, RelicCloudCage,
	RelicTuskSwing, RelicIvorySlam, RelicWinterBellow, RelicHerdRush,
	RelicBrowGuard, RelicIceberg, RelicWarTotem, RelicTuskfall,
	RelicSilkflight, RelicSwitchback, RelicKiteSnare, RelicGaleLift,
	RelicStormcloth, RelicBoltString, RelicWindSalute, RelicThunderKites,
	RelicSpineFlick, RelicCutAndSow, RelicThicket, RelicRootRush,
	RelicBriarShroud, RelicEarthRose, RelicRoseScythes, RelicGardenOfTeeth,
	RelicGlassGrain, RelicHourglass, RelicSolarMark, RelicDuneVault,
	RelicSandShell, RelicSunClock, RelicSandBurial, RelicHighSun,
	RelicDrowsyPin, RelicNightTerror, RelicIceFlower, RelicSleepwalk,
	RelicWakingDream, RelicNightwell, RelicSleepGarden, RelicMidnightBells,
	RelicPearlBash, RelicRollingTide, RelicShellLight, RelicBreakerRush,
	RelicNacreMail, RelicDawnChant, RelicMoonLagoon, RelicOceanSong,
	RelicFuseArrow, RelicFlareSkip, RelicPowderKeg, RelicBlastJump,
	RelicSmokeScreen, RelicLeadShower, RelicBroadside, RelicShrapnel,
	RelicPromiseCut, RelicBrokenBond, RelicFireTithe, RelicHollowLunge,
	RelicLastPromise, RelicTraitorBrand, RelicBlackVerdict, RelicWakeOfAsh,
	RelicWorkerSting, RelicWaxNest, RelicWorkerCloud, RelicWingVault,
	RelicBeeswax, RelicWingChorus, RelicRoyalHive, RelicSwarmFlight,
	RelicTailRay, RelicCometDust, RelicBrightTransit, RelicLightYear,
	RelicFrostHalo, RelicStellarTrail, RelicBlueComet, RelicTransitOfFire,
	RelicCrustCrack, RelicBasaltSpire, RelicLavaPocket, RelicCraterDive,
	RelicObsidianGuard, RelicEruption, RelicRockslide, RelicVolcano,
	RelicSedgeShot, RelicBogPike, RelicFenFlood, RelicMarshLeap,
	RelicReedMantle, RelicBogSnare, RelicAdderFlight, RelicPeatSpring,
	RelicGlareCut, RelicSplitMirror, RelicSilkFan, RelicSunvault,
	RelicRefractedImage, RelicSirocco, RelicTwinSuns, RelicPalaceOfWind,
	RelicArcRivet, RelicLiveCable, RelicSnapReel, RelicWireLeap,
	RelicCoilMail, RelicMotorNest, RelicWireGrid, RelicMagneticRain,
	RelicPetalDart, RelicOrchidHeart, RelicSunPetals, RelicFlowerPath,
	RelicBudGuard, RelicGrowingLight, RelicFloweringDoom, RelicHealingGrove,
	RelicGustBash, RelicAirBlades, RelicWingCrash, RelicSoaringCharge,
	RelicEagleGuard, RelicSkyCry, RelicWildGale, RelicLandingStorm,
	RelicAntlerShot, RelicForkedHorn, RelicPoisonLick, RelicWhiteTail,
	RelicOakBark, RelicRotwood, RelicStampedingHerd, RelicDeepForest,
	RelicInkNick, RelicJetStream, RelicAbyssalCord, RelicReefSlash,
	RelicInkCloud, RelicDeepFeed, RelicLastEmbrace, RelicBlackWater,
	RelicStarNail, RelicLightForge, RelicAnvilRain, RelicRocketBoots,
	RelicAlloyShield, RelicSkyPress, RelicForgeOfStars, RelicFallenAnvil,
	RelicTollRay, RelicSoulTithe, RelicKeyChain, RelicVaultShift,
	RelicEscrow, RelicLockbox, RelicFinalDebt, RelicIronLedger,
	RelicFloeBreaker, RelicIceDrift, RelicIcyCliff, RelicGlacierRush,
	RelicPolarGuard, RelicFjordPillar, RelicFrostHold, RelicWhiteBurial,
	RelicSprayShot, RelicWhitecaps, RelicSkimmingGale, RelicWindward,
	RelicFoamGuard, RelicTradeWind, RelicSaltyRain, RelicEyeOfTheGale,
	RelicBurningTalon, RelicFlameWings, RelicHotGust, RelicFireDive,
	RelicMolt, RelicFeatherSpray, RelicPhoenixFall, RelicDanceOfWings,
	RelicSplinterShot, RelicBoneCradle, RelicBuriedGear, RelicBoneVault,
	RelicMarrowShell, RelicSpineCable, RelicBonePrison, RelicOssuaryFall,
	RelicPolarNeedle, RelicColdRibbon, RelicSkyCurrent, RelicRibbonStep,
	RelicAuroraVeil, RelicLightCurtain, RelicPolarDawn, RelicChargedSnow,
	RelicMintHammer, RelicCoinPress, RelicGoldenPost, RelicCrownCharge,
	RelicKingsGuard, RelicFlyingCoin, RelicRoyalSanctum, RelicCoinShower,
	RelicQuietArrow, RelicDuskThread, RelicHuntingWind, RelicSilentWing,
	RelicNightPlumage, RelicFeatherSpike, RelicMidnightHunt, RelicBlackFlock,
	RelicStaticCut, RelicLightningLeech, RelicWaveBlades, RelicStormSlip,
	RelicShockingGuard, RelicUndercurrent, RelicThunderWheel, RelicRisingSea,
	RelicReefBolt, RelicCoralBed, RelicStingingBloom, RelicSprayLeap,
	RelicCoralPlate, RelicUrchinMine, RelicBlueLagoon, RelicLivingReef,
	// End Reach
	Count UMETA(Hidden)
};

// Transient gear effects grow with the enum. Saves continue to store the named powers on each item.
struct FGloamPowerMask
{
	static constexpr int32 WordCount = (static_cast<int32>(EGloamPower::Count) + 63) / 64;
	uint64 Bits[WordCount] = {};

	void Add(EGloamPower Power)
	{
		if (Power <= EGloamPower::None || Power >= EGloamPower::Count) { return; }
		const uint32 I = static_cast<uint32>(Power);
		Bits[I / 64] |= 1ull << (I % 64);
	}
	bool Has(EGloamPower Power) const
	{
		if (Power <= EGloamPower::None || Power >= EGloamPower::Count) { return false; }
		const uint32 I = static_cast<uint32>(Power);
		return (Bits[I / 64] & (1ull << (I % 64))) != 0;
	}
	bool IsEmpty() const
	{
		for (uint64 Word : Bits) { if (Word != 0) { return false; } }
		return true;
	}
	FGloamPowerMask& operator|=(const FGloamPowerMask& Other)
	{
		for (int32 I = 0; I < WordCount; ++I) { Bits[I] |= Other.Bits[I]; }
		return *this;
	}
	bool operator==(const FGloamPowerMask& Other) const = default;
};

// The large node at the end of each mastery branch. Three per class, in branch order.
UENUM()
enum class EGloamKeystone : uint8
{
	None,
	Everburning, DeepCurrent, GlassMind,            // Wizard
	Unmoved, Resonance, HighWater,                  // Bellwarden
	PackBond, ColdPatience, QuickReel,              // Harrier
	BleedingLight, Afterimage, NeverTheSame,        // Wickblade
	SecondShift, TightSpring, CommonCentre,         // Clockwright
	TideTurn, Breakwater, Downswell,               // Tidecaller
	RedMetal, SootCoat, HammerSong,                // Ashsmith
	DeepRoots, WildGraft, GreenHarvest,            // Thornkeeper
	LiveCurrent, RunningStart, StormEye,           // Stormrunner
	LongVigil, Pallbearer, BoneChorus,             // Gravebinder
	// Reach Keystone
	SunweaverSunfire, SunweaverLattice, SunweaverZenith,
	AnchoriteGranite, AnchoriteCairns, AnchoriteBedrock,
	FalconerTalon, FalconerWings, FalconerFlock,
	RimebladeGlacier, RimebladeBlades, RimebladeWhiteout,
	GlasswrightPrisms, GlasswrightRefraction, GlasswrightSpires,
	MistseerDew, MistseerFog, MistseerRain,
	WreckdiverBreach, WreckdiverSalvage, WreckdiverDepth,
	DunestalkerGrit, DunestalkerMirage, DunestalkerDune,
	MothdancerSilk, MothdancerLure, MothdancerWings,
	SparkmasonCopper, SparkmasonCharge, SparkmasonSurge,
	StarcallerOrbit, StarcallerGravity, StarcallerComets,
	SaltknightSalt, SaltknightOath, SaltknightBeacon,
	MarshwardenFen, MarshwardenNettle, MarshwardenThicket,
	EmberfoxKindling, EmberfoxPursuit, EmberfoxFlame,
	BrewkeeperFlasks, BrewkeeperVapour, BrewkeeperBoiling,
	HymnistVerse, HymnistChorus, HymnistFinale,
	IroncladRivets, IroncladPressure, IroncladForge,
	MoonhunterDusk, MoonhunterQuiver, MoonhunterEclipse,
	RevenantHunger, RevenantPassage, RevenantHarvest,
	RunesmithMarks, RunesmithScript, RunesmithSeals,
	CloudbinderCumulus, CloudbinderThunder, CloudbinderMonsoon,
	TuskguardIvory, TuskguardHerd, TuskguardStampede,
	KitewardenTalon, KitewardenCord, KitewardenSkyhook,
	ThornveilSpines, ThornveilSap, ThornveilCanopy,
	SandwrightGrains, SandwrightTime, SandwrightDesert,
	DreamtellerLullaby, DreamtellerNightmare, DreamtellerLucid,
	PearlguardNacre, PearlguardUndertow, PearlguardChorus,
	FlintlockPowder, FlintlockShot, FlintlockMagazine,
	OathbreakerBetrayal, OathbreakerDebt, OathbreakerReckoning,
	SwarmkeeperHoney, SwarmkeeperFlight, SwarmkeeperColony,
	CometseerTail, CometseerTransit, CometseerImpact,
	BasaltbornBasalt, BasaltbornMantle, BasaltbornCaldera,
	FenriderRushes, FenriderMarsh, FenriderLeaping,
	MirageMirror, MirageSilks, MirageOasis,
	WirewalkerReels, WirewalkerCable, WirewalkerOverload,
	OrchidistRoots, OrchidistNectar, OrchidistBlossom,
	GaleheartPlumes, GaleheartAltitude, GaleheartSquall,
	StagcallerAntler, StagcallerTrail, StagcallerHerd,
	CuttlebladeTentacle, CuttlebladeInk, CuttlebladeAbyss,
	StarforgerAlloy, StarforgerAnvil, StarforgerNebula,
	TollkeeperWeight, TollkeeperDebt, TollkeeperVault,
	GlacierbornFjord, GlacierbornFloe, GlacierbornWinter,
	SpindrifterSpray, SpindrifterSwell, SpindrifterTempest,
	ScorchwingTalons, ScorchwingPlume, ScorchwingRebirth,
	GravetinkerMarrow, GravetinkerCogs, GravetinkerOssuary,
	AuroristCurtain, AuroristPrism, AuroristPolar,
	GoldhandCoin, GoldhandTribute, GoldhandTreasury,
	NightjarDusk, NightjarWing, NightjarHunt,
	StormscarSparks, StormscarStorm, StormscarTorrent,
	CoralwrightReef, CoralwrightPolyp, CoralwrightLagoon,
	// End Reach
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamFoeKind : uint8
{
	Siltling, BrassUsher, WickAngler, ChimeTender, Swellcap, GlassHeron,
	OldMeridian, Underbloom,        // bosses
	KelpHound, LanternCrab, GutterEel, CinderMoth, GlassUrchin, InkRay,     // animals
	DrownedDiver, TideCantor,                                               // people, on the motion capture body
	Lampwright, MotherNacre,                                                // bosses
	BellJelly, RustBoar, MirrorEelet, StarOwl,                              // animals
	ShieldBailiff, WickPriest, BombRunner,                                  // people
	ChoirmasterEbb, OrphanEngine,                                           // bosses
	MayorOfTin, TheDream,                                                   // bosses of the regions from floor 36 on
	TinWarden, Shutterback, WaxDancer,                                      // Bellglass Town
	ClingLamprey, PearlDigger, Dreamcalf,                                   // The Sleeper
	HookMan, LampThief,                                                     // of the Free Hands
	// The further reaches. Append only. The field book and the saved floor use the earlier values.
	KilnCaptain, OrchardWidow, FerrymanOfRime, MoonBroker, OssuarySaint, WireMother, PageTurner, CombRegent,
	ChainStar, MireBeacon, RibKing, WellSinger, ShardHeron, TarAdmiral, EclipseTwin, LastAurora,
	AshGunner, ThornDrone, RimeOarsman, GiltDecoy, WireMite, PaperKite, BoneLancer, TarLeech,
	// Deep routes and return visits. Save by name, append only.
	SableMaw, FacetWarden, GaleRook, RootGovernor, CenserBear, TideEmpress,
	BellDiver, TangleHart, PistonDrake, GlassScorpion, MoonHarvester, BlackQuill,
	WhiteCrucible, SaltMatron, OrchidHydra, SapphireJudge, BronzeAbbot, FlourTitan,
	NightPorter, SpoolHound, RoyalDrone, FenOracle, IvoryCarver, KeeperOfDawn,
	SiltSkater, OpalCrab, RiggingWasp, VineSaw, RimeAcolyte, PearlGuard,
	DepthCharge, Mossback, CoalWorm, StarMoth, InkSnail, ChoirMask,
	// The ocean circuit. Preserve earlier save IDs through ChoirMask.
	BaleenMonarch, VerdigrisLord, SkiffOfMirrors, PottersBull, ScarletSleeper, NorthDuelist,
	DustCantor, MotherTallow, HookMarshal, DynamoRay, ReedBaron, NoonJackal,
	FoamSculptor, BasaltAlbatross, SulfurWyrm, ScrewPine, RubyBehemoth, FoldedAdmiral,
	JarBearer, ReefSmith, IronHarpoon, LaceWeaver, SpineColossus, FossilQueen,
	FossilRam, UmbraOracle, CinderIsle, IndigoSpinner, BladeHeron, FloeBreaker,
	SpiralSinger, SawtoothKing, CageMother, LightningStag, EmeraldMeteor, WorldChain,
	SootHound, ThornBride, OssifiedWhaler, WardenOfGlass, Sailmaker, DrownedHeir,
	BoneNavigator, WestViper, WhiteNarwhal, StarCradle, PetalRonin, SunBelow,
	BonePilot, PennySlug, EchoSailor, GlazeTick, DrowseBat, CompassSquire,
	HushMoth, WaxDrifter, ChainHauler, BatteryFry, LilyHopper, SunScarab,
	SoapJelly, CliffGull, VentImp, SpindleCrab, GarnetBorer, PaperSwift,
	ChainPot, CoralAnvil, NetRunner, SailKite, BarbCreeper, ResinWasp,
	ChalkCrawler, ShadowFry, RaftLouse, DyeLeech, SedgeMantis, IceOtter,
	TrumpetSnail, RazorFin, OysterKnight, RodKnight, MeteorWisp, AnchorKeeper,
	AshProwler, RotBud, GraveDiver, PrismJailer, CordWasp, FrostPage,
	BluePilot, RibbonAdder, SpearFry, OrbitWisp, StoneDueller, AnchorSeraph,
	Count UMETA(Hidden)
};

// Elite modifiers.
UENUM()
enum class EGloamTrait : uint8
{
	Kindled, Tidebound, Livewired, Plated, Twinned, Overwound, Siphoning, Shrouded, Magnetic, Brooding,
	Mirrored, Volatile, Chained,
	Homebound, Hollowbacked, Moonlit, Snaring, Resounding, Mourning, Changeling, Ringed,
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamEvent : uint8
{
	None, UnwoundClock, SealedCabinet, LampVigil, TinkersBench, MurkyFont, Lampfail,
	TraderBarge, BeastNest, StrayLantern, SunkenVault,
	DrownedChoir, Smuggler, MirrorDuel, Cartographer,
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamFloorStyle : uint8 { Rings, Galleries, SiltCaves, Arena, Causeways, Hive, Mooring, Count UMETA(Hidden) };   // Mooring is the home of the hero: never picked at random

// The look and the hazards of a floor. Changes after every boss.
UENUM()
enum class EGloamBiome : uint8
{
	DrownedHalls, KelpGardens, BoilerDeeps, GlassReef, StarVault, InkArchive, FrostedPumps, Town, Maw, Salt, Rootwell,
	AshQuay, PearlCourt, BlackOrchard, WhiteFerry, BrassAbbey, MoonMarket, CoralGrave, StormLoom, PaleLibrary, Hive,
	StarPrison, EmberMill, LanternFen, BoneFlats, EchoWells, NeedleSea, TarWharf, TideClock, LastLight,
	SableDelta, OpalMine, CrowsNest, VerdantEngine, RimeTemple, SunkenThrone,
	WhaleRoad, CopperMarsh, MirrorDock, KilnBay, PoppyBanks, CompassCourt,
	MothBelfry, CandleDrift, JettyNine, EelRun, LilySteps, Sundial,
	MarbleBaths, GullRookery, Fumarole, SpindleWood, RubyFissure, PaperFleet,
	Cistern, CoralKilns, ReefHunt, WindFarm, UrchinBed, AmberWake,
	ChalkMaze, MoonPool, PumiceReach, DyeWorks, SwordGarden, Icebreaker,
	ConchHall, SharkTeeth, OysterBanks, ThunderHead, GlassComet, WorldAnchor,
	Count UMETA(Hidden)
};

// A small side goal, one per normal floor.
UENUM()
enum class EGloamBounty : uint8 { None, FellFoes, FellElites, SmashThings, OpenChests, BeastHunt, SwiftDescent, Count UMETA(Hidden) };

UENUM()
enum class EGloamCell : uint8 { Void, Room, Passage, Blocked };

UENUM()
enum class EGloamScreen : uint8
{
	None, Title, HeroSelect, NewHero, Satchel, Spells, Attributes, Bench, Pause, Options, Death, Masteries, Trader,
	Lenses, LensGrinder, Bell, Stash, Contracts,
	Calling, Chart, Harbour, Errand, Craft, Companion, FieldBook, Daily,
	Hatch,
	Saves,
	FloorMap, TravelBook,    // round five, 5-H1 and 5-H3
	Company,                                                        // trust, young ones, jobs
	Home,
	Life, LifeCards, Builds,
	Practice,
	Talk,
	Camp,
	Vows,                                                           // three cards at the bell
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamInput : uint8
{
	Interact, Dodge, Basic, Spell1, Spell2, Spell3, Spell4, Spell5, Tonic, Map, Satchel, Spells, Attributes, Pause,
	LockOn, Peek,           // R3 and L3. Peek opens Masteries when points are unspent, else shows the map while held
	SecondHand,             // keyboard only (Left Alt); on the pad a short press of L3 makes it, from level 30 on
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamMat : uint8
{
	Slate, Silt, Brass, Amber, Teal, Cloth, Shell, Glass, Glow, Veil,
	Skin, Leather, Steel, Linen, Fur, Wood, Bone, Rust, Kelp, Basalt, Cinder, Coral, Crystal, Starstone, Water,
	Paper, Ink, Ice, Moss,
	Count UMETA(Hidden)
};

// Kinds of small particles. See UGloamFx::Motes.
UENUM()
enum class EGloamMote : uint8
{
	Dust, Spark, Ember, Smoke, Steam, Splash, Bubble, Spore, Glint, Chip, Splinter, Blood, Feather, Star, Leaf,
	Page, Frost, Ash, Coal,
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamSurface : uint8 { Stone, Silt, Metal, Kelp, Glass, Water, Wood, Ice, Paper, Salt, Flesh, Snow, Count UMETA(Hidden) };

UENUM()
enum class EGloamVoice : uint8 { Idle, Alert, Attack, Hurt, Fall, Count UMETA(Hidden) };

UENUM()
enum class EGloamCue : uint8
{
	DartCast, LanceCast, RingCast, TetherCast, PoolCast, WardCast, WardBreak, LodestarCall, LodestarLand, OrreryCast,
	Slipstep, Hit, Crit, HeroHurt, HeroFall, FoeWindup, FoeStrike, FoeFall, EliteFall, BossWake, BossFall,
	Pickup, PickupStoried, Filings, LevelUp, Tonic, ChestOpen, LampLit, Bell, Descend,
	Denied, UiMove, UiAccept, UiBack, UiEquip,
	MaulSwing, MaulHit, AnchorThrow, AnchorHit, BellSlam, ChargeRush, GuardUp, GuardHit, RiptideSpin, DeepToll, FaultLine,
	BowShot, BowVolley, SnareSet, SnareSnap, HoundBark, HoundBite, SmokePuff, HarpoonHit, GullCry, BarbRain,
	SmashWood, SmashPot, SmashGlass, BountyDone, MasteryGained, TraderBell, HazardWarn, HazardHit, DoorGrind, WispChime,
	KnifeCut, KnifeCross, Flicker, LampSpin, KnifeThrow, GutterOut, HookThrow, ThousandCuts, MarkSet, MarkBurst,
	RivetShot, TurretShot, MachineBuild, MachineFold, MouseBurst, CoilHum, Overwind, EngineStomp, MagnetPull, OrreryPass,
	LensSet, LensJoin, SetComplete, OmenToll, ContractDone, LockOn, LockOff, BellTravel, StashOpen, CombatHeavy, EliteBurst,
	Lever, BarrelRoll, ChandelierFall, IceCrack, PageRustle, BossRoar,
	// Round five: ways, weather, water, machines, regions, hours, animals, fishing and journeys. World/GloamSoundscape.h says which is for what.
	DoorOpen, DoorShut, DoorLocked, HatchOpen, StairWay, LadderClimb, HoleFall, LiftRun,
	ThunderFar, ThunderStrike, WindGust, WaterRise, WaterDrain, Plunge, AirBell, Surfacing,
	SluiceTurn, FurnaceLight, FanStart, MachineRest,
	GreatBreath, SleeperTurn, CrustCrack, CrustSink, BoomSwing, RootCreak, RootClose, BudOpen, TapRoot, PaneFall, StreetLamp,
	WatchBell, WalkerStep, WalkerCall, ShoalRush, LineCast, FishBite, LineHum, FishLand,
	RudderTurn, BargeHorn, StoneShake, StoneDrop, MapTurn,
	// Version 1.0: finds by rarity, what a blow lands on, and events that were silent. Rules/GloamFindSounds.h picks the first two groups.
	ItemLands, LandEtched, LandGilded, LandMoonlit, LandStoried, LandMatched, LandAbyssal, TakeFine, TakeGrand, TonicFound, MoteTaken,
	HitFlesh, HitShell, HitGlass, HitWood, HitSoft, HitPaper, HeroHurtHard, HeartBeat,
	GroundFreeze, GroundQuench, OilPour, WeaponDown, WorkHammer, WorkDig, BlastSmall,
	PipCall, BrackenCall, CinderCall, RillCall, VesperCall,
	Count UMETA(Hidden)
};

template <typename TEnum>
constexpr int32 GloamCount() { return static_cast<int32>(TEnum::Count); }

template <typename TEnum>
constexpr int32 GloamIndex(TEnum Value) { return static_cast<int32>(Value); }

// Ground glass set into a skill; it changes how the skill works. Saved by name.
UENUM()
enum class EGloamLens : uint8
{
	None, Broad, Long, Split, Swift, Heavy, Thrifty, Hungry, Echo, Ember, Brine, Volt, Gather, Shatter, Guard,
	Force, Frost, Venom, Shade, Radiance, Earth, Wind,
	Count UMETA(Hidden)
};

// What all four pieces of a set do together.
UENUM()
enum class EGloamSetPower : uint8
{
	None, NightWatch, SalvorsLuck, KelpKing, AstronomersVigil, DrownedChoir, OldHuntress, SnuffedLamp, MastersBench,
	LongReckoning, IronTide, MarshWalker, MothsGarb, NightShift,      // round four, one for each class
	MoonSound, ColdAnvil, SeedBank, SwiftCircuit, PaleTithe,
	// Reach SetPower
	SunweaverOath, AnchoriteOath, FalconerOath, RimebladeOath, GlasswrightOath,
	MistseerOath, WreckdiverOath, DunestalkerOath, MothdancerOath, SparkmasonOath,
	StarcallerOath, SaltknightOath, MarshwardenOath, EmberfoxOath, BrewkeeperOath,
	HymnistOath, IroncladOath, MoonhunterOath, RevenantOath, RunesmithOath,
	CloudbinderOath, TuskguardOath, KitewardenOath, ThornveilOath, SandwrightOath,
	DreamtellerOath, PearlguardOath, FlintlockOath, OathbreakerOath, SwarmkeeperOath,
	CometseerOath, BasaltbornOath, FenriderOath, MirageOath, WirewalkerOath,
	OrchidistOath, GaleheartOath, StagcallerOath, CuttlebladeOath, StarforgerOath,
	TollkeeperOath, GlacierbornOath, SpindrifterOath, ScorchwingOath, GravetinkerOath,
	AuroristOath, GoldhandOath, NightjarOath, StormscarOath, CoralwrightOath,
	// End Reach
	Count UMETA(Hidden)
};

// A rule that holds for one whole floor, from tide 2 on.
UENUM()
enum class EGloamOmen : uint8
{
	None, FloodedFloor, LongNight, Swarming, GlassBones, HungryDark, IronShoal, SwiftTide, QuietBells,
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamContract : uint8
{
	None, ElitesWithSkill, BossWithoutTonic, FindSecrets, ReachFloorInTide, SmashMany, StreakOf, OpenChests, BeatOmen,
	Count UMETA(Hidden)
};

// The people of the Mooring.
UENUM()
enum class EGloamFolk : uint8 { Orla, Bram, Pell, Marrow, Tobit, Count UMETA(Hidden) };

// ---- Round four, Docs/DESIGN_V4.md part 6. All are saved: never rename or move, new ones before Count.

UENUM()
enum class EGloamRoad : uint8 { None, Gilded, Still, Hunting, Trader, Drowned, Count UMETA(Hidden) };

UENUM()
enum class EGloamPart : uint8
{
	None,
	HallBrass, KelpCord, BoilerSlag, ReefSplinter, VaultSilver, ArchiveVellum, PumpFrost,      // regions
	ShellPlate, EelNerve, MothWax, Quill, BoarTusk, ToothedWheel,                              // foes
	MeridianEye, BloomHeart, LampwrightsKey, NacrePearl, EbbsBaton, OrphanValve,               // bosses
	TownSpring, SleeperPearl,                                                                  // the regions from floor 36 on
	MayorsChain, ClosedEye,                                                                    // and their bosses
	StairSalt, Heartroot,                                                                      // the regions of round five
	QuayCinder, CourtOpal, ThornSeed, FerryFare, AbbeyClapper, MoonCoin, GraveCoral, StormSilk, WhiteLeaf, RoyalWax,
	StarChain, MillChar, FenReed, GiantRib, EchoStone, NeedleIce, BlackPitch, HourHand, DawnGlass,
	KilnAnchor, WidowSpur, OarBlade, BrokersWeight, SaintsKnuckle, CopperSpool, FrozenQuill, RoyalSting,
	StarShackle, BogFlame, IvoryCrown, SilverTongue, HeronSpine, BlackKeel, BlackSun, LivingPrism,
	SableFang, OpalHeart, StormPinion, ChlorophyllGear, FrostCenser, RegaliaPearl,
	DivingBell, CrownAntler, IronScale, ShardPincer, PhaseBlade, ScriptStone,
	IceValve, SaltRuby, OrchidEye, JurySeal, AbbeyGong, BurntGrain,
	PortersKey, SilkJaw, RoyalComb, MarshCandle, TuskKnife, CrownJewel,
	DeltaInk, MineOpal, CrowQuill, MossCog, RimeIncense, ThroneLace,
	BaleenComb, ReedCopper, GlassKeel, FireGlaze, ScarletPollen, LodestoneNeedle,
	SilkBell, PrayerWick, DockHook, EelFilament, LilyPearl, ShadowHand,
	FoamStone, GullBead, SulphurBloom, SpindleBark, RubySplinter, FoldedSail,
	CisternChain, CoralGlass, TornBarb, FurlingPin, HollowSpine, ResinDrop,
	ChalkFossil, EclipseRing, FloatStone, IndigoPearl, SteelGrass, FrostRivet,
	ShellTrumpet, SerratedTooth, OysterLock, StormWire, CometTail, AnchorSeal,
	// Ocean-circuit trophies. Interspersed with regional parts in older saves.
	BaleenCrown, GreenPenny, SilverOar, PorcelainHorn, PoppyPistil, NorthFoil,
	VelvetAntenna, VotiveHalo, CraneHook, DynamoFin, LilyTongue, NoonFang,
	MarbleChisel, BasaltPlume, SulfurGland, SpiralCone, RubySpine, FoldedFlag,
	BrimmingJar, GlassAnvil, WhalersBarb, SailSpindle, UrchinSceptre, AmberWing,
	ChalkHorn, EclipseLens, PumiceCore, IndigoBobbin, ReedSabre, FrostProw,
	SingingConch, SawtoothCrown, OysterLatch, AntlerRod, CometShard, WorldLink,
	SootCollar, ThornVeil, BoneWhistle, PrisonLens, SailNeedle, SunkenDiadem,
	BaleenSextant, WestNeedle, SpiralTusk, AstralEgg, StoneKatana, LostSun,
	Count UMETA(Hidden)
};

UENUM()
enum class EGloamCompanion : uint8 { None, Wenna, Isolt, Corvin, Biscuit, OldNan, Young, Count UMETA(Hidden) };     // Young: whichever raised animal is along, FGloamCompany::YoungAlong

UENUM()
enum class EGloamPlace : uint8 { Garden, Kennel, Dock, Museum, Count UMETA(Hidden) };

// ---------------------------------------------------------------- Items and saves

USTRUCT()
struct FGloamAffix
{
	GENERATED_BODY()

	UPROPERTY() EGloamStat Stat = EGloamStat::Health;
	UPROPERTY() float Value = 0.f;
};

USTRUCT()
struct FGloamItem
{
	GENERATED_BODY()

	UPROPERTY() FGuid Id;
	UPROPERTY() FName Base;                 // row in the item base table; None means an empty slot
	UPROPERTY() FString Name;               // rolled once, then stored
	UPROPERTY() EGloamRarity Rarity = EGloamRarity::Plain;
	UPROPERTY() int32 ItemLevel = 1;
	UPROPERTY() TArray<FGloamAffix> Affixes; // rolled lines only; base stats come from GloamRules::BaseStats
	UPROPERTY() EGloamPower Power = EGloamPower::None;
	UPROPERTY() bool bLocked = false;       // cannot be salvaged or dropped
	UPROPERTY() bool bSeen = false;         // false draws a "new" mark
	UPROPERTY() FName Set;                  // row in GloamRules::Sets; None for most items
	UPROPERTY() int32 Rerolls = 0;          // lines re-rolled so far; makes the next one dearer
	UPROPERTY() int32 Step = 0;             // improved 0..5 times at the bench, see Rules/GloamCraft.h
	UPROPERTY() EGloamPower LentPower = EGloamPower::None;   // of a Gilded item at step 5, at 60%
	UPROPERTY() TArray<FGloamItemNote> Notes;   // names, quirks, pearls and the like: kind, row and count, see Rules/GloamArmoury.h

	bool IsValid() const { return !Base.IsNone(); }
	void Clear() { *this = FGloamItem(); }
};

USTRUCT()
struct FGloamLens
{
	GENERATED_BODY()

	UPROPERTY() EGloamLens Kind = EGloamLens::None;
	UPROPERTY() int32 Quality = 1;          // 1..LensQualities

	bool IsValid() const { return Kind != EGloamLens::None; }
	bool operator==(const FGloamLens& Other) const { return Kind == Other.Kind && Quality == Other.Quality; }
};

// The lens places of one skill.
USTRUCT()
struct FGloamLensRack
{
	GENERATED_BODY()

	UPROPERTY() FGloamLens First;
	UPROPERTY() FGloamLens Second;          // open from rank SecondLensRank
};

USTRUCT()
struct FGloamContractState
{
	GENERATED_BODY()

	UPROPERTY() EGloamContract Kind = EGloamContract::None;
	UPROPERTY() EGloamSpell Skill = EGloamSpell::None;     // ElitesWithSkill
	UPROPERTY() EGloamOmen Omen = EGloamOmen::None;        // BeatOmen
	UPROPERTY() int32 Tide = 0;
	UPROPERTY() int32 Have = 0;
	UPROPERTY() int32 Need = 1;
	UPROPERTY() int32 Filings = 0;                         // the reward
	UPROPERTY() FGloamLens Lens;
	UPROPERTY() bool bItem = false;                        // and an item of Gilded or better

	bool IsDone() const { return Kind != EGloamContract::None && Have >= Need; }
};

// Everything that is written to disk for one hero. Plain data only.
// The way down since the last boss. See Rules/GloamChart.h.
USTRUCT()
struct FGloamChart
{
	GENERATED_BODY()

	UPROPERTY() int32 Stretch = 0;                       // 1 = floors 1 to 5; 0: never opened
	UPROPERTY() TArray<EGloamRoad> Offers;               // three, four with the dock's mast light
	UPROPERTY() EGloamRoad Road = EGloamRoad::None;      // None: not chosen yet
	UPROPERTY() bool bCrossed = false;                   // changed roads at a crossing: no reward at the end
	UPROPERTY() int32 Seed = 0;
	UPROPERTY() TArray<EGloamRoad> Walked;               // by stretch, the newest 40
};

// One errand of one person. Ids are Orla1 to Tobit5. See Rules/GloamErrands.h.
USTRUCT()
struct FGloamErrandState
{
	GENERATED_BODY()

	UPROPERTY() int32 Stage = 0;                         // 0 open, 1 carried, 2 task done, 3 ended
	UPROPERTY() int32 Have = 0;
	UPROPERTY() int32 Choice = 0;                        // 0 none yet, 1 or 2
	UPROPERTY() int32 SinceFloor = 0;
};

USTRUCT()
struct FGloamCompanionState
{
	GENERATED_BODY()

	UPROPERTY() bool bKnown = false;
	UPROPERTY() float Liking = 0.f;                      // 0..100
	UPROPERTY() TArray<FGloamItem> Gear;                 // people: weapon, ring. Animals: collar
	UPROPERTY() bool bKeepsake = false;
};

// ---- Round six: what a life leaves on a hero. The rules are in Rules/GloamLife.h and Rules/GloamBuilds.h.
// Everything is kept by name, so that rows may come, go and trade places. A name that nobody knows any more is set aside, never lost.

// What was counted at one moment. Two of them say what a hero did in between.
USTRUCT()
struct FGloamTallyNote
{
	GENERATED_BODY()

	UPROPERTY() int32 Level = 0;
	UPROPERTY() TMap<FName, int32> Counts;     // only what habits ask about
};

// Three cards on the table. They are written down when they are dealt: loading again deals the same ones.
USTRUCT()
struct FGloamLifeCards
{
	GENERATED_BODY()

	UPROPERTY() int32 At = 0;                  // habits: the level; memories: the descent; origins: how often they were dealt
	UPROPERTY() TArray<FName> Cards;
};

USTRUCT()
struct FGloamLifeHabit
{
	GENERATED_BODY()

	UPROPERTY() int32 Level = 0;               // the place it stands in: 5, 15, 25 or 35
	UPROPERTY() FName Habit;                   // None: the hero has said no to all three
};

USTRUCT()
struct FGloamLifeScar
{
	GENERATED_BODY()

	UPROPERTY() FName Scar;
	UPROPERTY() FString From;                  // who or what it was, for the page
	UPROPERTY() int32 Floor = 0;
};

// The last fall, until the hero has said what it costs.
USTRUCT()
struct FGloamLifeFall
{
	GENERATED_BODY()

	UPROPERTY() float LostXp = 0.f;
	UPROPERTY() int32 Level = 0;               // it can only be given back inside this level
	UPROPERTY() int32 Floor = 0;
	UPROPERTY() FString From;
	UPROPERTY() TArray<FName> Scars;           // the two that were shown; empty: nothing to choose
};

USTRUCT()
struct FGloamLifeAside
{
	GENERATED_BODY()

	UPROPERTY() FName Part;                    // Origin, Habit, Scar, Mark or Memory
	UPROPERTY() FName Name;
	UPROPERTY() int32 Number = 0;              // its level, side or floor
};

// One saved build. Things are only pointed at: they exist once, wherever they are.
USTRUCT()
struct FGloamSavedBuild
{
	GENERATED_BODY()

	UPROPERTY() bool bKept = false;            // false: this place is still empty
	UPROPERTY() FString Name;
	UPROPERTY() TMap<EGloamSlot, FGuid> Gear;
	UPROPERTY() TMap<EGloamAttribute, int32> Attributes;
	UPROPERTY() TMap<EGloamSpell, int32> SpellRanks;
	UPROPERTY() TArray<EGloamSpell> Buttons;
	UPROPERTY() TArray<EGloamSpell> SecondButtons;
	UPROPERTY() TMap<EGloamSpell, int32> Crests;
	UPROPERTY() TMap<EGloamSpell, int32> Paths;
	UPROPERTY() TMap<EGloamSpell, FGloamLensRack> Lenses;
	UPROPERTY() TMap<FName, int32> Masteries;
	UPROPERTY() TMap<FName, int32> Marks;
};

USTRUCT()
struct FGloamLife
{
	GENERATED_BODY()

	UPROPERTY() TMap<FName, int32> Tally;      // "Foe.Siltling", "Fall.Ember", "Skill.BellSlam" and so on: counted from the first day on
	UPROPERTY() TArray<FGloamTallyNote> Notes; // one at every fifth level; the last three are kept

	UPROPERTY() FName Origin;                  // None: not chosen yet
	UPROPERTY() FGloamLifeCards Origins;
	UPROPERTY() TArray<FGloamLifeHabit> Habits;
	UPROPERTY() FGloamLifeCards HabitCards;
	UPROPERTY() TMap<int32, FName> Memories;   // of Nobody in particular: the descent, and what came back there
	UPROPERTY() FGloamLifeCards MemoryCards;
	UPROPERTY() TMap<FName, int32> Marks;      // "Insight20": 1 the fighting side, 2 the outside one
	UPROPERTY() TArray<FGloamLifeScar> Scars;
	UPROPERTY() FGloamLifeFall Fall;
	UPROPERTY() TMap<FName, int32> Used;       // what works once in a descent: the last descent it was used in, plus one

	UPROPERTY() TArray<FGloamSavedBuild> Builds;
	UPROPERTY() int32 BuildOn = -1;            // the one that was put on last
	UPROPERTY() TArray<FGloamLifeAside> Aside;
};

USTRUCT()
struct FGloamHeroSave
{
	GENERATED_BODY()

	UPROPERTY() FGuid Id;
	UPROPERTY() FString HeroName;
	UPROPERTY() EGloamHeroClass HeroClass = EGloamHeroClass::Wizard;
	UPROPERTY() int32 Level = 1;
	UPROPERTY() uint8 Familiar = 0;           // Pip on earlier saves. 5 rests at home.
	UPROPERTY() float Xp = 0.f;             // progress inside the current level
	UPROPERTY() int32 AttributePoints = 0;  // unspent
	UPROPERTY() int32 SpellPoints = 0;      // unspent
	UPROPERTY() TMap<EGloamAttribute, int32> Attributes;
	UPROPERTY() TMap<EGloamSpell, int32> SpellRanks;
	UPROPERTY() TArray<EGloamSpell> Buttons;   // always SpellButtons long
	UPROPERTY() TArray<FGloamItem> Pack;       // always PackSize long, empty items fill the gaps
	UPROPERTY() TMap<EGloamSlot, FGloamItem> Worn;
	UPROPERTY() EGloamSlot LootFocus = EGloamSlot::None;  // dial choice, snapshotted on entry to the next floor
	UPROPERTY() int32 Filings = 0;
	UPROPERTY() int32 MasteryPoints = 0;    // unspent; version one heroes are given theirs by Repair
	UPROPERTY() TMap<FName, int32> Masteries;  // node id to rank
	UPROPERTY() int32 BountiesDone = 0;
	UPROPERTY() int32 BossesFelled = 0;
	UPROPERTY() TArray<FGloamLens> Lenses;     // loose ones, at most LensTray
	UPROPERTY() TMap<EGloamSpell, FGloamLensRack> SetLenses;
	UPROPERTY() int32 Tide = 0;                // chosen at the Mooring, 0..OpenTide
	UPROPERTY() int32 OpenTide = 0;            // highest that may be chosen
	UPROPERTY() TArray<FGloamContractState> Contracts;     // always ContractCount long after Repair
	UPROPERTY() int32 ContractsDone = 0;
	UPROPERTY() EGloamFoeKind LastBoss = EGloamFoeKind::Siltling;  // Siltling: none yet
	UPROPERTY() FString LastFellBy;            // what the people of the Mooring talk about
	UPROPERTY() int32 MooringVisits = 0;
	UPROPERTY() FGloamHome Home;               // round six: who lives with the hero, what they think, letters, the cabin. Rules/GloamHome.h
	UPROPERTY() int32 CurrentFloor = 1;
	UPROPERTY() int32 DeepestFloor = 1;
	UPROPERTY() int32 HeroSeed = 0;
	UPROPERTY() int32 FloorVisits = 0;      // goes up on every floor load, so a floor never repeats
	UPROPERTY() int32 Kills = 0;
	UPROPERTY() int32 Deaths = 0;
	UPROPERTY() float SecondsPlayed = 0.f;
	UPROPERTY() FDateTime LastPlayed = FDateTime(0);
	// Round four
	UPROPERTY() TMap<EGloamSpell, int32> Crests;
	UPROPERTY() TMap<EGloamSpell, int32> Paths;          // 1 or 2; none: not chosen
	UPROPERTY() EGloamHeroClass Calling = EGloamHeroClass::Count;    // the second one. Count: none yet
	UPROPERTY() TArray<EGloamSpell> SecondButtons;       // borrowed skills on X, Y and RB; three after Repair
	UPROPERTY() int32 PointsGivenTo = 0;                 // level up to which the second spell point of each level has been paid
	UPROPERTY() FGloamChart Chart;
	UPROPERTY() TMap<EGloamPart, int32> Parts;
	UPROPERTY() TMap<FName, FGloamErrandState> Errands;
	UPROPERTY() TMap<EGloamCompanion, FGloamCompanionState> Companions;
	UPROPERTY() EGloamCompanion With = EGloamCompanion::None;
	UPROPERTY() FGloamCompany Company;                      // round six: trust, young ones, jobs, remarks. Rules/GloamCompanySave.h
	UPROPERTY() FGloamHireSave Hire;                        // round six: who works for the hero until the next boss. Rules/GloamHireSave.h
	UPROPERTY() FGloamWaysSave Ways;                     // round five, the ways down: this floor, the last ones, their looks
	UPROPERTY() TMap<FName, int32> Goals;
	UPROPERTY() FGloamTradesSave Trades;                 // round six: trades, camp, larder, brews, trails. Rules/GloamTradesSave.h
	UPROPERTY() FGloamChoicesSave Choices;     // round six: crossings, echoes, debts and rumours. Rules/GloamChoices.h
	UPROPERTY() FGloamLife Life;               // round six: origin, habits, marks, scars, builds and the tally. Rules/GloamLife.h
	UPROPERTY() FGloamVowsSave Vows;           // round six: what he has sworn, and his cord. Rules/GloamVows.h
	// Round eleven
	UPROPERTY() FGloamArmourySave Armoury;
	UPROPERTY() FGloamItem SecondWeapon;                 // on the back. It gives nothing until it is drawn, but counts for its set
	// Round six, the forge
	UPROPERTY() FGloamForgeSave Forge;
	UPROPERTY() FGloamSideSave Sides;                    // round five: side delves and the gift of a rest room
	// Round five: what the dice remember. Rules/GloamSeen.h, World/GloamRoadPick.h, Rules/GloamFinds.h
	UPROPERTY() FGloamSeen Seen;
	UPROPERTY() TArray<FGloamRoadPlan> RoadPlans;
	UPROPERTY() FGloamOwed Owed;
	UPROPERTY() FGloamPowersSave Powers;
	UPROPERTY() FGloamBelowSave Below;                   // hours, weather, travel book, fish, and from where on the new regions come
};

USTRUCT()
struct FGloamOptions
{
	GENERATED_BODY()

	UPROPERTY() float MasterVolume = 0.8f;
	UPROPERTY() float EffectsVolume = 1.f;
	UPROPERTY() float AmbienceVolume = 0.7f;
	UPROPERTY() float ShakeScale = 1.f;
	UPROPERTY() float MoveDeadZone = 0.24f;
	UPROPERTY() float AimDeadZone = 0.30f;
	UPROPERTY() float AimAssist = 1.f;      // 0 off, 1 full
	UPROPERTY() bool bDamageNumbers = true;
	UPROPERTY() bool bRumble = true;
	UPROPERTY() bool bHitStop = true;
	UPROPERTY() bool bLockOn = true;
	UPROPERTY() bool bHandTurnsBack = false; // after one borrowed skill the own hand returns
};

// ---------------------------------------------------------------- Derived values (never saved)

struct FGloamHeroSummary
{
	FGuid Id;
	FString HeroName;
	EGloamHeroClass HeroClass = EGloamHeroClass::Wizard;
	int32 Level = 1;
	int32 CurrentFloor = 1;
	int32 DeepestFloor = 1;
	float SecondsPlayed = 0.f;
	FDateTime LastPlayed = FDateTime(0);
	bool bDamaged = false;                  // neither the save nor its backup could be read
};

// Final hero numbers after attributes, gear and boons.
struct FGloamSheet
{
	float Totals[static_cast<int32>(EGloamStat::Count)] = {};          // raw sums from gear and boons
	int32 Attributes[static_cast<int32>(EGloamAttribute::Count)] = {}; // spent + gear
	float ElementScale[static_cast<int32>(EGloamElement::Count)] = {}; // full damage multiplier per element
	float MaxHealth = 100.f;
	float MaxMana = 100.f;
	float ManaPerSecond = 4.f;
	float WeaponDamage = 10.f;
	float Armour = 0.f;
	float CritChance = 0.05f;
	float CritDamage = 0.5f;                // extra on a crit: 0.5 = +50%
	float CastRate = 1.f;                   // divides cast times
	float CooldownScale = 1.f;              // multiplies cooldowns
	float MoveScale = 1.f;
	float DodgeCooldown = 2.4f;
	float Luck = 0.f;
	int32 BonusRanks = 0;
	FGloamPowerMask PowerMask;                   // one bit per EGloamPower
	TSet<EGloamKeystone> KeystoneMask;
	TSet<EGloamSetPower> SetPowers;          // all four pieces on
	float DamagePerSecond = 0.f;            // of the basic attack with crits, for comparing gear
	float Toughness = 0.f;                  // health a foe of the current floor has to deal, after armour and cuts
	float DamageCut = 0.f;                  // share of every hit removed before armour, 0..0.5
	float CompanionScale = 1.f;             // damage and health of the Harrier's animals

	bool Has(EGloamPower Power) const { return PowerMask.Has(Power); }
	bool Has(EGloamKeystone Stone) const { return KeystoneMask.Contains(Stone); }
	bool Has(EGloamSetPower Power) const { return SetPowers.Contains(Power); }
};

// One spell at one rank. Damage is a multiple of weapon damage. Zero means "not used by this spell".
struct FGloamSpellNumbers
{
	float Damage = 0.f;
	float Mana = 0.f;               // cost; negative restores on hit (Lamp Dart)
	float Cooldown = 0.f;
	float Range = 0.f;
	float Radius = 0.f;             // or half width for a line
	float Seconds = 0.f;            // lifetime, or fall delay for Lodestar
	int32 Count = 0;                // jumps, bodies, darts
};

// What the lenses of a skill do beyond its numbers. All zero and None when there are none.
struct FGloamLensEffect
{
	EGloamElement Element = EGloamElement::Count;   // Count: keeps its own
	float DamageScale = 1.f;                        // already inside FGloamSpellNumbers::Damage; for parts with fixed damage
	float AreaScale = 1.f;                          // already inside Radius; for arcs and parts with a fixed size
	float LengthScale = 1.f;                        // already inside Range and Seconds
	int32 Extra = 0;                                // Split; already inside Count when the skill uses Count
	float Leech = 0.f;                              // share of damage that comes back as health
	float EchoChance = 0.f;                         // the caster casts again for nothing after 0.3 s; an echo never echoes
	float Gather = 0.f;                             // cm a struck foe is drawn to the middle of the hit
	float Shatter = 0.f;                            // multiple of weapon damage, circle 200, when a foe falls to this skill
	float Ward = 0.f;                               // share of maximum health, for 4 s
};

struct FGloamLensInfo
{
	EGloamLens Kind = EGloamLens::None;
	EGloamElement Element = EGloamElement::Count;    // Only transmuting lenses have an element.
	FText Name;
	float First = 0.f;                              // effect at quality 1, then more for each quality above
	float Step = 0.f;
	FLinearColor Colour = FLinearColor::White;
};

struct FGloamSetInfo
{
	FName Id;                               // never rename: saved
	EGloamSetPower Power = EGloamSetPower::None;
	FText Name;
	FText Blurb;                            // what four pieces do
	TArray<FName> Pieces;                   // four item base ids, or six
	TArray<FGloamAffix> Two;                // what two pieces give, at item level 1
	uint64 ClassMask = ~0ull;
};

struct FGloamSpellInfo
{
	EGloamSpell Spell = EGloamSpell::None;
	EGloamHeroClass HeroClass = EGloamHeroClass::Wizard;
	EGloamElement Element = EGloamElement::Force;
	int32 UnlockLevel = 1;
	FText Name;
	FText Blurb;
	FText RankFive;                 // milestone text
	FText RankTen;
};

struct FGloamItemBase
{
	FName Id;
	EGloamSlot Slot = EGloamSlot::None;     // rings use RingLeft; see GloamRules::Fits
	FText Name;
	TArray<FGloamAffix> Stats;              // values at item level 1
	FName HeldMesh;                         // weapons and off-hands only
	uint64 ClassMask = ~0ull;                 // one bit per EGloamHeroClass that may wear it

	bool ForClass(EGloamHeroClass Class) const { return (ClassMask & (1ull << static_cast<uint32>(Class))) != 0; }
};

// How a class plays. The second gauge is stored as Mana everywhere in code; only its name and rules differ.
struct FGloamClassInfo
{
	EGloamHeroClass HeroClass = EGloamHeroClass::Wizard;
	FText Name;                             // "The Bellwarden"
	FText Blurb;
	FText GaugeName;                        // Mana, Pressure, Focus
	FLinearColor GaugeColour = FLinearColor::White;
	bool bGaugeStartsEmpty = false;         // Pressure: built by landing and taking hits, drains out of a fight
	EGloamSpell Spells[GloamConst::ClassSpellCount] = {};   // [0] is the basic attack
	FName StartWeapon;                      // item base id
	FName BodyMesh;                         // skinned mesh, see UGloamBody
	float HealthPerLevel = 8.f;
	float BaseHealth = 80.f;
	float MoveSpeed = 520.f;
};

struct FGloamMasteryNode
{
	FName Id;                               // never rename: saved
	EGloamHeroClass HeroClass = EGloamHeroClass::Wizard;
	int32 Branch = 0;                       // 0..MasteryBranches-1
	int32 Tier = 0;                         // needs 3 points in the tier above; MasteryTiers = the endless node
	int32 MaxRank = 5;                      // 0 = no limit
	FGloamAffix PerRank;                    // unused by keystones
	EGloamKeystone Keystone = EGloamKeystone::None;
	FText Name;
	FText Blurb;
};

struct FGloamBountyState
{
	EGloamBounty Kind = EGloamBounty::None;
	int32 Have = 0;
	int32 Need = 1;
	float SecondsLeft = -1.f;               // SwiftDescent only
	bool bDone = false;
	bool bFailed = false;
};

struct FGloamTraderOffer
{
	FGloamItem Item;
	int32 Price = 0;
	bool bSold = false;
};

struct FGloamFoeInfo
{
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	FText Name;
	float Health = 40.f;                    // at floor 1
	float Damage = 9.f;                     // at floor 1, main attack
	float Xp = 6.f;                         // at floor 1
	float Speed = 300.f;
	float CapsuleRadius = 34.f;
	float CapsuleHalfHeight = 80.f;
	float SpawnWeight = 1.f;                // 0 = never picked at random (bosses)
	float PackCost = 1.f;                   // share of the floor's foe budget
	int32 MinFloor = 1;
	bool bBoss = false;
	bool bAnimal = false;
	FGloamBiomeMask BiomeMask = FGloamBiomeMask::Full();                 // where it lives, one bit per EGloamBiome
};

// ---------------------------------------------------------------- Combat

enum class EGloamHurt : uint8 { Edge, Point, Weight, Count };

struct FGloamHit
{
	float Amount = 0.f;
	EGloamElement Element = EGloamElement::Force;
	bool bCrit = false;
	bool bStatus = true;                    // false for ticks, so they do not reapply their own status
	bool bStagger = false;                  // interrupts a wind-up on non-boss foes
	float PushSpeed = 0.f;                  // cm/s away from Origin; negative pulls
	FVector Origin = FVector::ZeroVector;
	float StaggerExtra = 0.f;               // points on top on the stagger bar
	// Snapshot the weapon when a basic attack leaves the hand. This transient
	// value travels with the projectile and never enters an item or a save.
	EGloamHurt BasicHurt = EGloamHurt::Count;
	bool bAlsoScorch = false;                // Pocket Sun adds scorch while preserving the element of the hit.
};

struct FGloamFoeSpawn
{
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	int32 Floor = 1;
	TArray<EGloamTrait> Traits;             // any trait makes it an elite
	FVector Location = FVector::ZeroVector;
	float HealthScale = 1.f;                // SpawnFoe multiplies the floor event's share into both scales
	float DamageScale = 1.f;
	bool bAwake = false;                    // true: hunts the hero at once
	bool bNoRewards = false;                // summoned or split copies
	int32 Pack = 0;                         // above zero: one of a group with a leader, see Foes/GloamPack.h (trial)
	bool bLeader = false;                   // the one that gives the word
	int32 War = 0;                          // 1 or 2: fights for this side of the war on this floor, see World/GloamPowers.h
	int32 Number = 0;                       // its dice (Rules/GloamDice.h). Given by the game mode, 0 until then. Not to be copied to another foe
};

// ---------------------------------------------------------------- Floor

// What else a floor is, besides its plan: settled by GloamBelow::Of before the plan is used, corrected by the parts of the floor
// (World/GloamFloorParts). As long as nobody has opened a part everything here stands at its default, and the floor is as before.
struct FGloamBelowFacts
{
	EGloamJourney Journey = EGloamJourney::Walk;
	EGloamSkyLight Light = EGloamSkyLight::Roof;
	EGloamWeather Weather = EGloamWeather::None;        // now
	EGloamWeather NextWeather = EGloamWeather::None;    // what it turns into, once at most
	float TurnsIn = 0.f;                                // seconds until then; 0: it stays
	float WindYaw = 0.f;                                // where the wind blows to, in the world
	EGloamWatch Watch = EGloamWatch::Still;             // now
	EGloamMachineKind Machine = EGloamMachineKind::None;
	int32 SunkLevel = INDEX_NONE;                       // the level that lies under water
	int32 Arena = 0;                                    // which of the three halls of this boss; 0: the one of before
	EGloamBiome Border = EGloamBiome::Count;            // the region that still grows into this one; Count: none
	bool bWalker = false;                               // the Long Walker crosses it
	bool bShoal = false;
	bool bFishing = false;                              // may have a still pool, when there is water
	// Filled in by the parts that make them, in Shape.
	FIntPoint MachineCell = FIntPoint(-1, -1);
	TArray<EGloamWater> Water;                          // for each cell as it is now; empty: no water with rules
	TArray<FIntPoint> Pools;

	bool IsOpenSky() const { return Light != EGloamSkyLight::Roof; }
	bool HasOwnPlan() const { return Journey != EGloamJourney::Walk; }
	EGloamWater WaterAt(int32 Index) const { return Water.IsValidIndex(Index) ? Water[Index] : EGloamWater::Dry; }
};

struct FGloamFloorInfo
{
	int32 Floor = 0;                        // 0 = no floor loaded
	int32 Seed = 0;
	EGloamFloorStyle Style = EGloamFloorStyle::Rings;
	EGloamBiome Biome = EGloamBiome::DrownedHalls;
	EGloamEvent Event = EGloamEvent::None;
	bool bBossFloor = false;
	EGloamFoeKind BossKind = EGloamFoeKind::OldMeridian;
	int32 Width = 0;                        // cells; at most MaxGrid x MaxGrid
	int32 Height = 0;
	TArray<EGloamCell> Cells;               // row major: Y * Width + X
	TArray<bool> Seen;                      // same layout, for the map
	TArray<uint8> Slants;                   // same layout, see GloamCuts::ByCell; empty while there are no slanted walls
	FIntPoint Start = FIntPoint::ZeroValue;
	FIntPoint Exit = FIntPoint::ZeroValue;
	FIntPoint EventCell = FIntPoint(-1, -1);
	TArray<FIntPoint> Secrets;              // treasure nooks, off the main path
	int32 Tide = 0;
	TArray<EGloamOmen> Omens;               // none, one or two
	EGloamRoad Road = EGloamRoad::None;     // of the chart; None at the Mooring and on test floors
	FGloamWayDown Way;                      // round five: state of the region, past, danger and gain of this floor
	TArray<FIntPoint> MoreExits;            // the second and the third hatch; for the map
	FGloamBelowFacts Below;                 // sky, weather, hour, water, machine, journey and the like
	bool HasOmen(EGloamOmen Omen) const { return Omens.Contains(Omen); }
	bool IsMooring() const { return Style == EGloamFloorStyle::Mooring; }
	bool bPractice = false;                 // the practice raft: a harbour for all the rest of the game. World/GloamPractice.h

	bool InGrid(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height; }
	int32 ToIndex(const FIntPoint& C) const { return C.Y * Width + C.X; }
	bool IsOpen(const FIntPoint& C) const
	{
		if (!InGrid(C) || !Cells.IsValidIndex(ToIndex(C))) { return false; }
		const EGloamCell Cell = Cells[ToIndex(C)];
		return Cell == EGloamCell::Room || Cell == EGloamCell::Passage;
	}
	// The grid is centred on the world origin. Z = 0 is the walking surface.
	FVector CellToWorld(const FIntPoint& C) const
	{
		return FVector((C.X + 0.5f - Width * 0.5f) * GloamConst::CellSize,
			(C.Y + 0.5f - Height * 0.5f) * GloamConst::CellSize, 0.f);
	}
	FIntPoint WorldToCell(const FVector& P) const
	{
		return FIntPoint(FMath::FloorToInt32(P.X / GloamConst::CellSize + Width * 0.5f),
			FMath::FloorToInt32(P.Y / GloamConst::CellSize + Height * 0.5f));
	}
};

// ---------------------------------------------------------------- Colours

inline FLinearColor GloamElementColour(EGloamElement Element)
{
	switch (Element)
	{
	case EGloamElement::Ember: return FLinearColor(1.00f, 0.42f, 0.10f);
	case EGloamElement::Brine: return FLinearColor(0.12f, 0.55f, 0.85f);
	case EGloamElement::Volt:  return FLinearColor(0.72f, 0.55f, 1.00f);
	case EGloamElement::Frost: return FLinearColor(.39f,.92f,1.f);
	case EGloamElement::Venom: return FLinearColor(.52f,.94f,.14f);
	case EGloamElement::Shade: return FLinearColor(.71f,.29f,.91f);
	case EGloamElement::Radiance: return FLinearColor(1.f,.86f,.36f);
	case EGloamElement::Earth: return FLinearColor(.85f,.54f,.28f);
	case EGloamElement::Wind: return FLinearColor(.37f,1.f,.74f);
	default:                   return FLinearColor(0.85f, 0.92f, 0.88f);
	}
}

inline FLinearColor GloamRarityColour(EGloamRarity Rarity)
{
	switch (Rarity)
	{
	case EGloamRarity::Etched:  return FLinearColor(0.20f, 0.74f, 0.42f);  // green
	case EGloamRarity::Gilded:  return FLinearColor(0.95f, 0.74f, 0.20f);  // gold
	case EGloamRarity::Moonlit: return FLinearColor(0.62f, 0.30f, 0.92f);  // purple
	case EGloamRarity::Storied: return FLinearColor(0.98f, 0.40f, 0.10f);  // orange
	case EGloamRarity::Matched: return FLinearColor(0.16f, 0.55f, 0.92f);  // blue
	case EGloamRarity::Abyssal: return FLinearColor(0.88f, 0.07f, 0.12f);  // red
	default:                    return FLinearColor(0.66f, 0.70f, 0.72f);  // pale grey
	}
}
