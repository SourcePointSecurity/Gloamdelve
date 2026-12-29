// No boss fights the same way twice. Each has more attacks than it shows in one fight, a mood that is drawn when it wakes,
// and an order of attacks that changes with every third of its health. This file holds what can be worked out without a world:
// the draw, the memory of a hero's last fights, and the scores, which say where and when the marks of an attack fall.
// How a boss plays them is in GloamBossMoods.cpp as part of AGloamBoss. The scores of round four, second half, are in GloamBossScores.cpp.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

// What a mark pours out instead of striking. It hurts nobody by itself: another mark comes for it later.
enum class EGloamBossFloor : uint8 { None, Water, Oil };

// A delayed blow on the floor: waits, is announced for Fuse seconds, then lands.
struct FGloamFuse
{
	float Delay = 0.f;
	float Fuse = 0.9f;
	FVector At = FVector::ZeroVector;
	float Radius = 200.f;
	FVector To = FVector::ZeroVector;       // the other end, for a lane; Radius is then half its width
	bool bLane = false;
	bool bQuiet = false;                    // one of many that land together: only one of them is heard
	int32 Tag = 0;                          // for the boss's own use; a value of GloamBossMove for the attacks of GloamBossMoods
	float Share = 1.f;                      // of the boss's damage; with a patch, of each beat
	float PatchSeconds = 0.f;               // above zero: leaves a pool instead of striking
	EGloamBossFloor Lays = EGloamBossFloor::None;                   // harmless: this lies there for PatchSeconds
	bool bOwnElement = false;               // Element counts, not the one its boss always strikes with
	EGloamElement Element = EGloamElement::Force;
	bool bAtHero = false;                   // chooses its place when it is announced
	bool bAnnounced = false;
	int32 Warning = 0;
	bool bWarned = false;                   // Warning holds a live handle
	bool bNoted = false;                    // the mood has seen it
	bool bEcho = false;                     // the answer of a mirrored fight to one that has landed
};

enum class EGloamBossMood : uint8
{
	None,
	Restless,       // hardly any rest between attacks
	Armoured,       // plates that open while it recovers
	Summoning,      // small ones come all through the fight
	Lights,         // burning lights wander through the arena
	Mirrored,       // patterns of marks come a second time, turned over
	EarlyRage,      // the changes come at 85% and 55% of its health
	Pairs,          // two attacks in quick succession, then a long rest
	Smoulder,       // the floor burns where it struck and where it walked
	Count
};

// The attacks of all eight. The old ones keep the numbers they have in the files of the bosses.
namespace GloamBossMove
{
	enum EId : int32
	{
		None = 0,
		Sweep = 1, Stamp = 2, Weights = 3,                          // Old Meridian
		VineRows = 1, SporePools = 2, Brood = 3, Inhale = 4,        // The Underbloom
		Swing = 1, Triangle = 2, Hammer = 3,                        // The Lampwright
		Charge = 1, Pearls = 2, Claws = 3, Undertow = 4,            // Mother Nacre
		Rings = 1, Cones = 2, Lines = 3, Baton = 4, Song = 5,       // Choirmaster Ebb
		Vents = 1, Coal = 2, Stomp = 3, Shunt = 4,                  // The Orphan Engine

		FirstNew = 21,
		DayLine = FirstNew,     // Meridian: half the room is struck, then the other half
		PlumbSpiral,            // Meridian: weights fall along a spiral that opens outwards
		Vault,                  // Meridian: it leaps to where the hero stood
		Thorns,                 // Underbloom: they come up behind whoever walks
		RootFork,               // Underbloom: a root that branches twice
		LeafWheel,              // Underbloom: four broad leaves that turn step by step
		LampSkip,               // Lampwright: the lamp skips over the floor like a stone
		SparkWheel,             // Lampwright: embers from the whirling lamp
		Lash,                   // Lampwright: the chain, three ways, then between them
		TideBand,               // Nacre: a wave across the whole room with one gap in it
		PearlCrown,             // Nacre: a ring closes round the hero, then its middle is struck
		Prism,                  // Nacre: rays that turn at the walls
		Keys,                   // Ebb: the floor in squares, first the white ones, then the black
		Star,                   // Ebb: a cross that turns from beat to beat
		Voices,                 // Ebb: voices that go out and come home
		Governor,               // Engine: heavy balls circle it on a widening way
		Banked,                 // Engine: two rows of embers, and coal into the lane between them
		Clinker,                // Engine: lumps roll out on all sides

		// One more for each of the six: first something harmless is poured out, then the blow that answers it.
		LiveLevel,              // Meridian: water at his feet, then live weights into it
		SapFire,                // Underbloom: oily sap in rows, and glowing spores that burn it from the far end back
		OilRing,                // Lampwright: a ring of oil with an opening, the fire that runs round it, then the lamp
		Streams,                // Nacre: two streams that cross under the hero, then a live pearl down each of them
		HighTide,               // Ebb: one wave over a third of the hall, and live notes into what it leaves
		Quench,                 // Engine: cooling water, coals into it, and the steam that comes up

		TramLine,               // Mayor: the tram, along the line from him to the hero as nearly as rails can lie
		ClockHands,             // Mayor: the hands of the tower clock lie on the square and go on by strokes
		Carousel,               // Mayor: two rings of horses that turn against each other
		Overture,               // Mayor: the drums follow the hero, the brass blows in fans
		ByLaw,                  // Mayor: the square is closed but for one paving
		March,                  // Mayor: he marches over whoever stands in the way
		WireFall,               // Mayor: the fountain runs over, then the tram's wires come down

		FoldingWalls,           // Dream: the walls of a room close in, and later go out again
		OpenDoor,               // Dream: five doors side by side, and one that is open
		TossedThings,           // Dream: things that were left on other floors come flying
		Memories,               // Dream: floors that were wet or oily once
		Breath,                 // Dream: breathing in all is struck near it, breathing out all is struck around that
		Lullaby,                // Dream: slow, wide and always where the hero is
		MistCall,               // Dream: foes who have been beaten, made of mist

		// The first move of each triple is the signature that is always in the fight.
		AnchorFall, CinderTrain, CrucibleMouth,  // KilnCaptain
		SilkCradle, BlackOrchard, CrookedWeb,  // OrchardWidow
		FerryWake, OarsDown, PackIce,  // FerrymanOfRime
		Counterweight, SilverRain, DebtCollector,  // MoonBroker
		BoneChoir, Pallbearers, LastRites,  // OssuarySaint
		Shuttle, SplitCircuit, CopperWarp,  // WireMother
		Blotter, TurnLeaf, Redaction,  // PageTurner
		BroodCells, WaxHive, StingFlight,  // CombRegent
		LockChain, PrisonBars, BlackOrbit,  // ChainStar
		FenLures, MarshGas, WickTrail,  // MireBeacon
		Stampede, JawTrap, Vertebrae,  // RibKing
		Undertone, SoundWaves, Counterpoint,  // WellSinger
		SpearDive, IcePins, CrystalFan,  // ShardHeron
		BlackFleet, BilgeFire, Broadside,  // TarAdmiral
		BlackNoon, TwinHands, Sundown,  // EclipseTwin
		ColourTide, SkyRibbon, StarNursery,  // LastAurora
		InkSpill, Floodplain, SnapTrap,  // SableMaw
		DiamondCut, PrismBurrow, MineFall,  // FacetWarden
		RopeStorm, ThunderNest, CrossWind,  // GaleRook
		LogSaw, Heartwood, RootFire,  // RootGovernor
		IncenseTrail, PawDrums, ColdIdol,  // CenserBear
		ImperialTide, PearlEdict, ThroneRoom,  // TideEmpress
		Descent, PistonWave, Countercurrent,  // BellDiver
		AntlerLock, BriarStag, GreenHunt,  // TangleHart
		KilnBlast, BrokenValve, PitchDrift,  // PistonDrake
		TwinClaws, ShardWall, VenomDrop,  // GlassScorpion
		HalfMoon, CrescentWaltz, StarRake,  // MoonHarvester
		CrossHatch, Watermark, LastPage,  // BlackQuill
		PressureLeak, Permafrost, FreezeFrame,  // WhiteCrucible
		SaltFingers, FallingSalt, ThinCrust,  // SaltMatron
		TripleBloom, GrassCrown, Trellis,  // OrchidHydra
		FinalAppeal, Dissent, BrokenSeal,  // SapphireJudge
		Procession, PrayerWheel, HighChorus,  // BronzeAbbot
		Millstones, HotChaff, GrindWheel,  // FlourTitan
		GateLatch, SideDoor, Lockdown,  // NightPorter
		Tripwire, Switchback, LiveThread,  // SpoolHound
		HoneyBomb, WaxSpires, BoilingWax,  // RoyalDrone
		ReedMaze, SecondSight, ColdSmoke,  // FenOracle
		ChiselStroke, SplitTooth, SkullWheel,  // IvoryCarver
		Sunrise, SunPillar, HaloBurst,  // KeeperOfDawn
		SpoutRun, UndertowDrums, WhaleFall,  // BaleenMonarch
		PennyRain, VerdantRust, CopperTracks,  // VerdigrisLord
		GhostRace, SilverKeel, MirrorVolley,  // SkiffOfMirrors
		KilnRush, GlazePool, ClayFracture,  // PottersBull
		SleepWalk, PetalDrift, PollenBlight,  // ScarletSleeper
		TrueNorth, NeedleFlurry, FalseBearing,  // NorthDuelist
		BellDust, ChoirWings, QuietHour,  // DustCantor
		WaxWake, LampMarch, LanternFeast,  // MotherTallow
		HookSwing, DroppedCargo, WinchLock,  // HookMarshal
		PowerLoop, JumpStart, SparkShoal,  // DynamoRay
		LongTongue, PadLeap, BubbleNest,  // ReedBaron
		NoonShadow, HourArc, SearingSand,  // NoonJackal
		BasinFlow, MarbleColumns, LatherBurst,  // FoamSculptor
		Breakwater, ClifftopGust, FeatherFall,  // BasaltAlbatross
		VentRake, SulfurBreath, FaultLine,  // SulfurWyrm
		SpiralRoot, ThornCage, NeedleBed,  // ScrewPine
		RedRift, CrystalShoulder, ShatterPoint,  // RubyBehemoth
		PaperSquall, FoldLine, SparrowDive,  // FoldedAdmiral
		HangingJars, BrokenVessel, VesselRain,  // JarBearer
		CoralForge, SmithsTongs, RedBlow,  // ReefSmith
		SpearCast, NetClosing, HuntingHorn,  // IronHarpoon
		WindRose, SailCloth, MillRace,  // LaceWeaver
		PinCushion, BarbStorm, NeedleRing,  // SpineColossus
		AmberDrop, ResinVeins, HiveWake,  // FossilQueen
		RamGate, HornSweep, WhiteMaze,  // FossilRam
		BlackHalo, LunarPull, CrescentRoad,  // UmbraOracle
		IslandDrift, PumiceRoll, SinkHole,  // CinderIsle
		DyeThread, BlueStain, WeftKnife,  // IndigoSpinner
		ReedFencing, CraneStep, ScissorGarden,  // BladeHeron
		BowWave, IceFracture, FrozenCargo,  // FloeBreaker
		EchoChamber, SonicShell, WhisperWall,  // SpiralSinger
		FrenzyRun, JawClamp, FeedingGround,  // SawtoothKing
		IronBasket, WhitePearls, DredgingHook,  // CageMother
		SkyBranch, ForkFlash, ChargedGround,  // LightningStag
		StarCrash, GreenTail, MeteorRain,  // EmeraldMeteor
		WorldSink, BrokenChain, DeepestDark,  // WorldChain
		SootTrail, SmogLeap, CharcoalBite,  // SootHound
		WeddingCircle, BriarVeil, WiltedBouquet,  // ThornBride
		DeadWater, RibBoat, WidowGong,  // OssifiedWhaler
		GlassBars, LightCell, LastWindow,  // WardenOfGlass
		CanvasRip, RiggingKnife, LastGust,  // Sailmaker
		FrostDecree, SilentCourt, IceCoronet,  // DrownedHeir
		BluePassage, PoleStar, IceSounding,  // BoneNavigator
		CompassCoil, Sidewinder, ThunderFangs,  // WestViper
		IvoryRush, FrostWake, TuskDrill,  // WhiteNarwhal
		FirstLight, OrbitNest, CradleSong,  // StarCradle
		StoneDraw, SilentCut, LastPetal,  // PetalRonin
		FirstDawn, SunWheel, WorldsEnd,  // SunBelow
		LastNew = WorldsEnd
	};
}

// What is drawn when a boss wakes.
struct FGloamBossPlan
{
	EGloamFoeKind Kind = EGloamFoeKind::Count;
	EGloamBossMood Mood = EGloamBossMood::None;
	TArray<int32> Moves;                    // the attacks of this fight, sorted
	TArray<int32> Order[3];                 // how they follow each other, for each third of its health; one of them comes twice in a round
};

// The last fights of one hero, newest first. Kept in memory only, never saved.
struct FGloamBossPast
{
	TArray<FGloamBossPlan> Fights;
	void Note(const FGloamBossPlan& Plan);
};

struct FGloamScoreIn
{
	FVector Boss = FVector::ZeroVector;     // all on the floor plane
	FVector Hero = FVector(600.0, 0.0, 0.0);
	float Body = 100.f;                     // radius of the boss
	int32 Stage = 0;
};

namespace GloamBossMoods
{
	const TCHAR* MoodName(EGloamBossMood Mood);         // for the console
	FText MoodLine(EGloamBossMood Mood);                // for the player
	const TCHAR* MoveName(EGloamFoeKind Kind, int32 Move);
	void AllMoves(EGloamFoeKind Kind, TArray<int32>& Out);              // that can be drawn, old ones first
	void NewMoves(EGloamFoeKind Kind, TArray<int32>& Out);
	bool IsDrawn(EGloamFoeKind Kind, int32 Move);       // false: it comes when it wants to, as Ebb's song does
	bool IsNew(int32 Move);

	// Every set of attacks that a fight can have.
	void AllSets(EGloamFoeKind Kind, TArray<TArray<int32>>& Out);
	// The mood is none of this hero's last fight and none of the last two against this boss; the set is neither of those two either.
	FGloamBossPlan Draw(int32 Seed, EGloamFoeKind Kind, const FGloamBossPast& Past);
	bool SameRound(const TArray<int32>& A, const TArray<int32>& B);     // the same order, wherever it begins

	// The marks of an attack that is made of marks, in the open. Empty for the others.
	void Write(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out);
	float Length(const TArray<FGloamFuse>& Marks);      // seconds until the last one lands
	float ScoreSeconds(int32 Move, int32 Stage);
	bool WriteLater(int32 Move, const FGloamScoreIn& In, const FRandomStream& Dice, TArray<FGloamFuse>& Out);   // from LiveLevel on. In GloamBossScores.cpp
	FVector MirrorAt(const FVector& Point, const FVector& Through, float AxisDegrees);
}
