// Creature voices, murmurs, footsteps, distant noises and music. See GloamVoices.h for the instrument they are played on.
#include "GloamVoices.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamScore.h"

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
		238.f, 0.12f, 10.f, 0.40f, 640.f, 1500.f, 2600.f, 0.45f, 0.70f,    // Lamp Thief: a whistle through the teeth, and away
		58.f, 0.61f, 13.f, 0.26f, 235.f, 690.f, 1470.f, 1.9f, 1.f,    // The Kiln Captain
		119.f, 0.45f, 21.f, 0.54f, 520.f, 1410.f, 2310.f, 1.45f, 0.92f,    // The Orchard Widow
		50.f, 0.12f, 7.f, 0.56f, 197.f, 490.f, 1050.f, 2.2f, 1.f,    // Ferryman of Rime
		152.f, 0.25f, 27.f, 0.24f, 530.f, 990.f, 2260.f, 1.3f, 0.9f,    // The Moon Broker
		67.f, 0.19f, 8.f, 0.47f, 219.f, 730.f, 1640.f, 2.1f, 1.f,    // The Ossuary Saint
		110.f, 0.76f, 59.f, 0.14f, 310.f, 1110.f, 2780.f, 1.6f, 0.98f,    // Wire Mother
		243.f, 0.13f, 14.f, 0.66f, 580.f, 1040.f, 2110.f, 1.39f, 0.94f,    // The Page Turner
		141.f, 0.77f, 46.f, 0.12f, 290.f, 980.f, 2550.f, 1.46f, 0.96f,    // The Comb Regent
		42.f, 0.37f, 18.f, 0.37f, 238.f, 647.f, 2050.f, 2.24f, 1.f,    // The Chained Star
		73.f, 0.39f, 17.f, 0.61f, 395.f, 930.f, 1832.f, 1.71f, 0.94f,    // The Mire Beacon
		52.f, 0.79f, 23.f, 0.29f, 322.f, 670.f, 1690.f, 1.72f, 1.f,    // The Rib King
		178.f, 0.04f, 6.f, 0.37f, 425.f, 950.f, 1810.f, 2.26f, 1.f,    // The Well Singer
		378.f, 0.21f, 41.f, 0.18f, 740.f, 1590.f, 2860.f, 1.11f, 0.95f,    // The Shard Heron
		48.f, 0.61f, 8.f, 0.48f, 240.f, 560.f, 1310.f, 1.99f, 1.f,    // The Tar Admiral
		96.f, 0.22f, 16.f, 0.22f, 408.f, 890.f, 1610.f, 1.79f, 1.f,    // The Eclipse Twin
		58.f, 0.08f, 4.f, 0.43f, 264.f, 690.f, 1320.f, 2.42f, 1.f,    // The Last Aurora
		91.f, 0.47f, 15.f, 0.31f, 347.f, 1070.f, 2170.f, 1.f, 0.38f,    // Ash Gunner
		480.f, 0.78f, 53.f, 0.21f, 981.f, 1960.f, 3100.f, 0.54f, 0.25f,    // Thorn Drone
		104.f, 0.33f, 17.f, 0.56f, 292.f, 826.f, 2020.f, 1.17f, 0.43f,    // Rime Oarsman
		302.f, 0.22f, 23.f, 0.19f, 731.f, 1540.f, 2630.f, 0.84f, 0.4f,    // Gilt Decoy
		388.f, 0.71f, 65.f, 0.2f, 600.f, 1660.f, 2820.f, 0.55f, 0.19f,    // Wire Mite
		332.f, 0.19f, 27.f, 0.7f, 741.f, 1480.f, 2400.f, 0.72f, 0.34f,    // Paper Kite
		121.f, 0.54f, 27.f, 0.24f, 468.f, 884.f, 1990.f, 1.08f, 0.5f,    // Bone Lancer
		151.f, 0.39f, 32.f, 0.61f, 520.f, 1081.f, 2110.f, 0.87f, 0.33f,    // Tar Leech
		51.f, 0.73f, 13.f, 0.51f, 295.f, 640.f, 1850.f, 1.89f, 0.99f,    // SableMaw
		115.f, 0.15f, 11.f, 0.24f, 408.f, 1210.f, 2670.f, 1.83f, 1.00f,    // FacetWarden
		211.f, 0.53f, 42.f, 0.35f, 640.f, 1560.f, 2890.f, 1.29f, 0.96f,    // GaleRook
		72.f, 0.62f, 22.f, 0.22f, 338.f, 776.f, 1440.f, 1.94f, 1.00f,    // RootGovernor
		60.f, 0.72f, 28.f, 0.46f, 278.f, 890.f, 1760.f, 2.14f, 1.00f,    // CenserBear
		148.f, 0.08f, 7.f, 0.34f, 490.f, 1130.f, 2150.f, 2.09f, 1.00f,    // TideEmpress
		80.f, 0.20f, 15.f, 0.54f, 318.f, 681.f, 1776.f, 1.73f, 0.96f,    // BellDiver
		104.f, 0.56f, 22.f, 0.23f, 311.f, 977.f, 2094.f, 1.74f, 0.96f,    // TangleHart
		47.f, 0.81f, 38.f, 0.37f, 231.f, 784.f, 1570.f, 1.81f, 1.00f,    // PistonDrake
		302.f, 0.54f, 48.f, 0.17f, 690.f, 1590.f, 2780.f, 1.18f, 0.94f,    // GlassScorpion
		91.f, 0.14f, 5.f, 0.57f, 329.f, 741.f, 1762.f, 2.24f, 0.98f,    // MoonHarvester
		201.f, 0.26f, 26.f, 0.42f, 501.f, 1490.f, 2510.f, 1.52f, 0.95f,    // BlackQuill
		63.f, 0.36f, 31.f, 0.25f, 308.f, 802.f, 1572.f, 1.87f, 1.00f,    // WhiteCrucible
		153.f, 0.33f, 19.f, 0.18f, 398.f, 1170.f, 2330.f, 1.68f, 0.94f,    // SaltMatron
		108.f, 0.64f, 33.f, 0.36f, 419.f, 1154.f, 2440.f, 1.55f, 1.00f,    // OrchidHydra
		99.f, 0.12f, 8.f, 0.28f, 343.f, 1128.f, 2143.f, 1.99f, 0.97f,    // SapphireJudge
		65.f, 0.29f, 12.f, 0.12f, 244.f, 793.f, 1770.f, 2.07f, 1.00f,    // BronzeAbbot
		49.f, 0.66f, 19.f, 0.62f, 306.f, 705.f, 1510.f, 1.80f, 1.00f,    // FlourTitan
		132.f, 0.47f, 23.f, 0.44f, 441.f, 939.f, 2120.f, 1.22f, 0.94f,    // NightPorter
		128.f, 0.67f, 26.f, 0.14f, 398.f, 1390.f, 2330.f, 1.27f, 0.93f,    // SpoolHound
		236.f, 0.91f, 67.f, 0.22f, 523.f, 1720.f, 2822.f, 1.39f, 0.91f,    // RoyalDrone
		180.f, 0.21f, 8.f, 0.72f, 347.f, 987.f, 2023.f, 2.01f, 0.97f,    // FenOracle
		76.f, 0.62f, 32.f, 0.43f, 381.f, 1024.f, 1964.f, 1.71f, 0.96f,    // IvoryCarver
		118.f, 0.09f, 5.f, 0.39f, 288.f, 779.f, 1538.f, 2.34f, 1.00f,    // KeeperOfDawn
		288.f, 0.21f, 26.f, 0.33f, 604.f, 1533.f, 2442.f, 0.67f, 0.16f,    // SiltSkater
		190.f, 0.49f, 29.f, 0.14f, 548.f, 1188.f, 2294.f, 0.78f, 0.27f,    // OpalCrab
		435.f, 0.88f, 84.f, 0.17f, 842.f, 2070.f, 3150.f, 0.49f, 0.20f,    // RiggingWasp
		178.f, 0.78f, 44.f, 0.42f, 510.f, 1070.f, 1980.f, 0.93f, 0.37f,    // VineSaw
		178.f, 0.17f, 9.f, 0.36f, 490.f, 1420.f, 2350.f, 1.06f, 0.44f,    // RimeAcolyte
		88.f, 0.48f, 12.f, 0.18f, 367.f, 972.f, 1960.f, 1.21f, 0.46f,    // PearlGuard
		94.f, 0.55f, 37.f, 0.12f, 347.f, 712.f, 1992.f, 0.76f, 0.36f,    // DepthCharge
		67.f, 0.62f, 17.f, 0.40f, 354.f, 802.f, 1614.f, 1.18f, 0.58f,    // Mossback
		224.f, 0.74f, 49.f, 0.27f, 511.f, 1224.f, 2450.f, 0.75f, 0.27f,    // CoalWorm
		331.f, 0.22f, 26.f, 0.44f, 725.f, 1801.f, 2941.f, 0.56f, 0.14f,    // StarMoth
		89.f, 0.23f, 14.f, 0.60f, 284.f, 694.f, 1431.f, 1.10f, 0.35f,    // InkSnail
		246.f, 0.14f, 18.f, 0.21f, 547.f, 1387.f, 2614.f, 1.17f, 0.45f,    // ChoirMask
		51.f, 0.12f, 8.f, 0.54f, 261.f, 563.f, 1321.f, 2.14f, 1.00f,    // BaleenMonarch
		74.f, 0.64f, 21.f, 0.43f, 348.f, 789.f, 1412.f, 1.75f, 0.96f,    // VerdigrisLord
		128.f, 0.12f, 16.f, 0.47f, 507.f, 1147.f, 2180.f, 1.89f, 0.98f,    // SkiffOfMirrors
		63.f, 0.72f, 34.f, 0.28f, 320.f, 665.f, 1580.f, 1.92f, 1.00f,    // PottersBull
		97.f, 0.11f, 8.f, 0.62f, 346.f, 850.f, 1740.f, 2.17f, 0.92f,    // ScarletSleeper
		136.f, 0.39f, 23.f, 0.21f, 507.f, 1339.f, 2423.f, 1.47f, 0.91f,    // NorthDuelist
		207.f, 0.16f, 7.f, 0.41f, 674.f, 1497.f, 2688.f, 1.77f, 1.00f,    // DustCantor
		151.f, 0.08f, 13.f, 0.50f, 555.f, 1048.f, 2111.f, 2.01f, 0.95f,    // MotherTallow
		88.f, 0.61f, 36.f, 0.24f, 466.f, 934.f, 1868.f, 1.70f, 0.99f,    // HookMarshal
		124.f, 0.42f, 61.f, 0.18f, 387.f, 983.f, 2310.f, 1.54f, 0.97f,    // DynamoRay
		79.f, 0.68f, 39.f, 0.53f, 338.f, 758.f, 1751.f, 1.82f, 0.94f,    // ReedBaron
		186.f, 0.50f, 27.f, 0.36f, 607.f, 1446.f, 2376.f, 1.34f, 0.94f,    // NoonJackal
		169.f, 0.22f, 11.f, 0.55f, 625.f, 1386.f, 2656.f, 1.75f, 0.96f,    // FoamSculptor
		236.f, 0.45f, 49.f, 0.43f, 716.f, 1576.f, 2716.f, 1.59f, 1.00f,    // BasaltAlbatross
		71.f, 0.80f, 26.f, 0.55f, 381.f, 856.f, 1963.f, 2.02f, 1.00f,    // SulfurWyrm
		58.f, 0.75f, 14.f, 0.29f, 287.f, 650.f, 1781.f, 1.92f, 1.00f,    // ScrewPine
		55.f, 0.59f, 17.f, 0.24f, 259.f, 542.f, 1471.f, 2.12f, 1.00f,    // RubyBehemoth
		143.f, 0.21f, 32.f, 0.47f, 510.f, 1312.f, 2174.f, 1.38f, 0.91f,    // FoldedAdmiral
		67.f, 0.19f, 10.f, 0.38f, 284.f, 674.f, 1376.f, 1.97f, 1.00f,    // JarBearer
		92.f, 0.76f, 22.f, 0.37f, 443.f, 961.f, 1833.f, 1.73f, 0.99f,    // ReefSmith
		103.f, 0.51f, 29.f, 0.30f, 454.f, 1125.f, 1924.f, 1.62f, 0.95f,    // IronHarpoon
		201.f, 0.28f, 33.f, 0.49f, 601.f, 1512.f, 2504.f, 1.44f, 0.93f,    // LaceWeaver
		59.f, 0.71f, 23.f, 0.51f, 289.f, 714.f, 1522.f, 1.83f, 1.00f,    // SpineColossus
		198.f, 0.16f, 53.f, 0.30f, 552.f, 1640.f, 2780.f, 1.48f, 0.96f,    // FossilQueen
		70.f, 0.77f, 18.f, 0.22f, 332.f, 706.f, 1530.f, 1.75f, 0.99f,    // FossilRam
		145.f, 0.10f, 9.f, 0.40f, 487.f, 1135.f, 2364.f, 2.15f, 0.98f,    // UmbraOracle
		52.f, 0.68f, 28.f, 0.42f, 272.f, 564.f, 1398.f, 2.08f, 1.00f,    // CinderIsle
		169.f, 0.42f, 27.f, 0.55f, 602.f, 1231.f, 2673.f, 1.67f, 0.93f,    // IndigoSpinner
		222.f, 0.38f, 35.f, 0.28f, 735.f, 1605.f, 2861.f, 1.36f, 0.91f,    // BladeHeron
		69.f, 0.74f, 31.f, 0.34f, 345.f, 847.f, 1646.f, 1.81f, 1.00f,    // FloeBreaker
		156.f, 0.07f, 5.f, 0.24f, 593.f, 1281.f, 2225.f, 2.13f, 0.99f,    // SpiralSinger
		61.f, 0.82f, 43.f, 0.28f, 339.f, 750.f, 1899.f, 1.77f, 1.00f,    // SawtoothKing
		120.f, 0.38f, 14.f, 0.51f, 497.f, 1036.f, 1973.f, 1.81f, 0.99f,    // CageMother
		126.f, 0.57f, 47.f, 0.31f, 463.f, 976.f, 1905.f, 1.61f, 0.97f,    // LightningStag
		114.f, 0.29f, 19.f, 0.60f, 404.f, 887.f, 2116.f, 1.72f, 1.00f,    // EmeraldMeteor
		49.f, 0.65f, 12.f, 0.39f, 255.f, 583.f, 1296.f, 2.21f, 1.00f,    // WorldChain
		100.f, 0.73f, 41.f, 0.31f, 410.f, 971.f, 1728.f, 1.40f, 0.90f,    // SootHound
		158.f, 0.21f, 21.f, 0.42f, 562.f, 1286.f, 2184.f, 1.65f, 0.96f,    // ThornBride
		70.f, 0.71f, 18.f, 0.54f, 334.f, 786.f, 1519.f, 1.90f, 0.99f,    // OssifiedWhaler
		134.f, 0.11f, 12.f, 0.33f, 543.f, 1216.f, 2654.f, 1.78f, 0.97f,    // WardenOfGlass
		107.f, 0.28f, 15.f, 0.47f, 442.f, 1167.f, 2013.f, 1.64f, 0.95f,    // Sailmaker
		142.f, 0.14f, 17.f, 0.28f, 563.f, 1295.f, 2707.f, 1.63f, 0.98f,    // DrownedHeir
		80.f, 0.42f, 11.f, 0.49f, 374.f, 714.f, 1529.f, 1.60f, 0.94f,    // BoneNavigator
		183.f, 0.68f, 50.f, 0.44f, 588.f, 1489.f, 2795.f, 1.43f, 0.94f,    // WestViper
		67.f, 0.22f, 8.f, 0.49f, 323.f, 723.f, 1554.f, 2.22f, 1.00f,    // WhiteNarwhal
		171.f, 0.15f, 13.f, 0.54f, 591.f, 1488.f, 2163.f, 2.19f, 0.96f,    // StarCradle
		124.f, 0.33f, 21.f, 0.24f, 472.f, 1232.f, 2302.f, 1.43f, 0.93f,    // PetalRonin
		93.f, 0.31f, 18.f, 0.26f, 433.f, 941.f, 1799.f, 1.88f, 1.00f,    // SunBelow
		133.f, 0.60f, 43.f, 0.27f, 540.f, 1232.f, 2538.f, 0.97f, 0.41f,    // BonePilot
		89.f, 0.32f, 17.f, 0.57f, 387.f, 816.f, 1445.f, 1.14f, 0.33f,    // PennySlug
		160.f, 0.20f, 18.f, 0.40f, 538.f, 1253.f, 2232.f, 1.06f, 0.48f,    // EchoSailor
		347.f, 0.46f, 41.f, 0.11f, 878.f, 1766.f, 2982.f, 0.58f, 0.11f,    // GlazeTick
		320.f, 0.37f, 57.f, 0.39f, 820.f, 2032.f, 3065.f, 0.72f, 0.19f,    // DrowseBat
		178.f, 0.28f, 19.f, 0.20f, 527.f, 1390.f, 2440.f, 0.97f, 0.33f,    // CompassSquire
		376.f, 0.13f, 26.f, 0.58f, 859.f, 1984.f, 3289.f, 0.64f, 0.13f,    // HushMoth
		145.f, 0.24f, 17.f, 0.49f, 474.f, 1250.f, 2221.f, 1.04f, 0.46f,    // WaxDrifter
		82.f, 0.71f, 47.f, 0.19f, 375.f, 767.f, 1822.f, 1.23f, 0.54f,    // ChainHauler
		306.f, 0.49f, 79.f, 0.20f, 762.f, 1811.f, 2793.f, 0.57f, 0.17f,    // BatteryFry
		233.f, 0.74f, 53.f, 0.14f, 559.f, 1127.f, 2096.f, 0.78f, 0.28f,    // LilyHopper
		317.f, 0.47f, 38.f, 0.18f, 707.f, 1796.f, 3093.f, 0.63f, 0.14f,    // SunScarab
		258.f, 0.17f, 13.f, 0.54f, 625.f, 1424.f, 2656.f, 0.87f, 0.23f,    // SoapJelly
		346.f, 0.61f, 56.f, 0.28f, 789.f, 1852.f, 3042.f, 0.74f, 0.23f,    // CliffGull
		197.f, 0.67f, 39.f, 0.50f, 684.f, 1304.f, 2392.f, 0.77f, 0.29f,    // VentImp
		149.f, 0.39f, 24.f, 0.29f, 476.f, 1173.f, 2337.f, 0.90f, 0.31f,    // SpindleCrab
		286.f, 0.74f, 69.f, 0.21f, 573.f, 1359.f, 2481.f, 0.71f, 0.19f,    // GarnetBorer
		411.f, 0.21f, 28.f, 0.37f, 954.f, 1896.f, 3329.f, 0.60f, 0.11f,    // PaperSwift
		92.f, 0.16f, 14.f, 0.33f, 436.f, 869.f, 1640.f, 1.24f, 0.51f,    // ChainPot
		73.f, 0.53f, 36.f, 0.29f, 327.f, 777.f, 1662.f, 1.30f, 0.60f,    // CoralAnvil
		147.f, 0.43f, 27.f, 0.36f, 650.f, 1245.f, 2437.f, 0.85f, 0.37f,    // NetRunner
		283.f, 0.16f, 16.f, 0.44f, 683.f, 1777.f, 2893.f, 0.70f, 0.18f,    // SailKite
		160.f, 0.47f, 52.f, 0.53f, 530.f, 1107.f, 2207.f, 0.92f, 0.31f,    // BarbCreeper
		332.f, 0.64f, 76.f, 0.18f, 709.f, 1907.f, 3201.f, 0.57f, 0.17f,    // ResinWasp
		116.f, 0.54f, 33.f, 0.25f, 421.f, 987.f, 1878.f, 0.97f, 0.39f,    // ChalkCrawler
		266.f, 0.21f, 21.f, 0.58f, 652.f, 1472.f, 2652.f, 0.78f, 0.25f,    // ShadowFry
		302.f, 0.66f, 42.f, 0.27f, 676.f, 1568.f, 2915.f, 0.61f, 0.16f,    // RaftLouse
		123.f, 0.33f, 34.f, 0.62f, 448.f, 1006.f, 1813.f, 0.98f, 0.28f,    // DyeLeech
		221.f, 0.68f, 55.f, 0.19f, 652.f, 1487.f, 2627.f, 0.67f, 0.22f,    // SedgeMantis
		282.f, 0.41f, 40.f, 0.37f, 736.f, 1562.f, 2780.f, 0.79f, 0.25f,    // IceOtter
		107.f, 0.14f, 8.f, 0.48f, 401.f, 924.f, 1634.f, 1.08f, 0.35f,    // TrumpetSnail
		228.f, 0.59f, 47.f, 0.31f, 655.f, 1634.f, 2869.f, 0.71f, 0.26f,    // RazorFin
		92.f, 0.34f, 19.f, 0.24f, 389.f, 923.f, 1722.f, 1.18f, 0.55f,    // OysterKnight
		97.f, 0.49f, 34.f, 0.26f, 403.f, 947.f, 1843.f, 1.21f, 0.54f,    // RodKnight
		359.f, 0.20f, 29.f, 0.53f, 864.f, 1935.f, 3382.f, 0.65f, 0.14f,    // MeteorWisp
		74.f, 0.63f, 18.f, 0.21f, 332.f, 825.f, 1686.f, 1.35f, 0.65f,    // AnchorKeeper
		119.f, 0.65f, 47.f, 0.36f, 474.f, 1148.f, 1991.f, 0.88f, 0.37f,    // AshProwler
		246.f, 0.36f, 17.f, 0.46f, 586.f, 1454.f, 2754.f, 0.79f, 0.19f,    // RotBud
		99.f, 0.56f, 23.f, 0.40f, 416.f, 934.f, 1742.f, 1.15f, 0.49f,    // GraveDiver
		114.f, 0.15f, 14.f, 0.19f, 456.f, 1043.f, 2251.f, 1.12f, 0.45f,    // PrismJailer
		321.f, 0.59f, 75.f, 0.21f, 751.f, 1729.f, 3259.f, 0.57f, 0.16f,    // CordWasp
		176.f, 0.24f, 16.f, 0.42f, 571.f, 1374.f, 2660.f, 0.94f, 0.31f,    // FrostPage
		129.f, 0.12f, 9.f, 0.45f, 443.f, 1026.f, 2211.f, 1.08f, 0.45f,    // BluePilot
		251.f, 0.66f, 61.f, 0.57f, 678.f, 1606.f, 2921.f, 0.72f, 0.22f,    // RibbonAdder
		316.f, 0.36f, 41.f, 0.30f, 713.f, 1700.f, 3019.f, 0.70f, 0.17f,    // SpearFry
		381.f, 0.14f, 8.f, 0.32f, 900.f, 1905.f, 3434.f, 0.66f, 0.15f,    // OrbitWisp
		137.f, 0.50f, 28.f, 0.36f, 452.f, 1075.f, 2115.f, 1.02f, 0.42f,    // StoneDueller
		187.f, 0.11f, 10.f, 0.21f, 658.f, 1541.f, 2854.f, 1.32f, 0.63f,    // AnchorSeraph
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
		// Wide mouths.
		case EGloamFoeKind::BaleenMonarch:
		case EGloamFoeKind::WhiteNarwhal:
		case EGloamFoeKind::SawtoothKing:
		case EGloamFoeKind::ReedBaron:
		case EGloamFoeKind::BonePilot:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Band(0.f, Seconds, Hz * 2.18f, Hz * (bEnd ? 1.12f : 4.29f), 4.2f, .32f, .06f, 1.4f);
			Track.Tone(GloamTones::Hollow, Seconds * .21f, Seconds * .83f, Hz * 1.38f, Hz * (bEnd ? .56f : .94f), .23f, .11f, 1.6f);
			if (bLoud) { Track.Drop(.08f, Hz * 6.f, .17f); }
			break;
		}
		// Wet shells.
		case EGloamFoeKind::VerdigrisLord:
		case EGloamFoeKind::FoamSculptor:
		case EGloamFoeKind::CageMother:
		case EGloamFoeKind::PennySlug:
		case EGloamFoeKind::LilyHopper:
		case EGloamFoeKind::SoapJelly:
		case EGloamFoeKind::IceOtter:
		case EGloamFoeKind::TrumpetSnail:
		case EGloamFoeKind::DyeLeech:
		case EGloamFoeKind::RazorFin:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Drop(.04f, Hz * 2.27f, .25f);
			Track.Drop(.23f * Seconds, Hz * 3.41f, .19f);
			Track.Drop(.43f * Seconds, Hz * 2.82f, .14f);
			if (bEnd) { Track.Band(.27f * Seconds, .87f * Seconds, 661.f, 170.f, 3.f, .23f, .034f, 1.8f); }
			break;
		}
		// Glass reflections.
		case EGloamFoeKind::SkiffOfMirrors:
		case EGloamFoeKind::WardenOfGlass:
		case EGloamFoeKind::EchoSailor:
		case EGloamFoeKind::PrismJailer:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			for (int32 I = 0; I < 3; ++I)
			{
				const float Echo = Hz * (2.75f + .07f * I);
				Track.Tone(GloamTones::Glass, I * Seconds * .18f, Seconds * .72f, Echo, Echo * (bEnd ? .65f : 1.06f), .18f - I * .04f, .022f, 2.34f);
			}
			break;
		}
		// Bellows.
		case EGloamFoeKind::PottersBull:
		case EGloamFoeKind::SulfurWyrm:
		case EGloamFoeKind::ReefSmith:
		case EGloamFoeKind::CinderIsle:
		case EGloamFoeKind::SootHound:
		case EGloamFoeKind::VentImp:
		case EGloamFoeKind::AshProwler:
		case EGloamFoeKind::CoralAnvil:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Thump(.01f, Hz * .86f, bLoud ? .37f : .21f, 6.7f);
			Track.Hiss(Seconds * .18f, Seconds * .74f, 2250.f, bEnd ? 165.f : 980.f, Hz * 3.f, .31f, .04f, 2.74f);
			if (bEnd) { Track.Grains(.08f, Seconds, 15, 550.f, 1900.f, .15f, 44.f); }
			break;
		}
		// Night wings.
		case EGloamFoeKind::ScarletSleeper:
		case EGloamFoeKind::DustCantor:
		case EGloamFoeKind::DrowseBat:
		case EGloamFoeKind::HushMoth:
		case EGloamFoeKind::PaperSwift:
		case EGloamFoeKind::SailKite:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			for (int32 I = 0; I < 4; ++I)
			{
				Track.Hiss(Seconds * (.03f + I * .2f), Seconds * .15f, 1770.f, 820.f, 170.f, bLoud ? .26f : .15f, .012f, 7.f);
			}
			Track.Tone(GloamTones::Hollow, .06f, .65f * Seconds, Hz * 1.62f, Hz * (bEnd ? .71f : 2.09f), .16f, .04f, 3.1f);
			break;
		}
		// Steel blades.
		case EGloamFoeKind::NorthDuelist:
		case EGloamFoeKind::IronHarpoon:
		case EGloamFoeKind::BladeHeron:
		case EGloamFoeKind::PetalRonin:
		case EGloamFoeKind::CompassSquire:
		case EGloamFoeKind::NetRunner:
		case EGloamFoeKind::SedgeMantis:
		case EGloamFoeKind::StoneDueller:
		case EGloamFoeKind::OysterKnight:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			const float Edge = Hz * 3.27f;
			Track.Tone(GloamTones::Brass, .005f, .53f * Seconds, Edge, Edge * (bEnd ? .72f : .98f), .19f, .002f, 6.7f);
			Track.Grains(.13f * Seconds, .55f * Seconds, bLoud ? 9 : 3, 1280.f, 2900.f, .14f, 62.f);
			break;
		}
		// Resonant wax.
		case EGloamFoeKind::MotherTallow:
		case EGloamFoeKind::WaxDrifter:
		case EGloamFoeKind::ThornBride:
		case EGloamFoeKind::RotBud:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Pad(.01f, Seconds, 1.88f * Hz, .15f, .13f, .2f, .22f, .73f);
			Track.Drop(.35f * Seconds, 3.57f * Hz, .23f);
			if (bLoud || bEnd) { Track.Drop(.57f * Seconds, 2.31f * Hz, .19f); }
			break;
		}
		// Suspended chains.
		case EGloamFoeKind::HookMarshal:
		case EGloamFoeKind::JarBearer:
		case EGloamFoeKind::WorldChain:
		case EGloamFoeKind::ChainHauler:
		case EGloamFoeKind::ChainPot:
		case EGloamFoeKind::AnchorKeeper:
		case EGloamFoeKind::GraveDiver:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			for (int32 I = 0; I < (bEnd ? 7 : 3); ++I)
			{
				const float Link = Track.Random(Hz * 3.4f, Hz * 5.8f);
				Track.Tone(GloamTones::Bell, .017f + .127f * Seconds * I, .42f * Seconds, Link, Link * .92f, .17f, .001f, 9.f);
			}
			Track.Thump(.03f, .83f * Hz, .17f, 5.f);
			break;
		}
		// Shorting coils.
		case EGloamFoeKind::DynamoRay:
		case EGloamFoeKind::LightningStag:
		case EGloamFoeKind::WestViper:
		case EGloamFoeKind::BatteryFry:
		case EGloamFoeKind::RodKnight:
		case EGloamFoeKind::RibbonAdder:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			for (int32 I = 0; I < 7; ++I)
			{
				const float Arc = Track.Random(820.f, 1920.f);
				Track.Tone(GloamTones::Tick, Seconds * (.03f + .105f * I), Seconds * .09f, Arc, Arc * .47f, bLoud ? .17f : .11f, .001f, 18.f);
			}
			Track.Band(.12f, Seconds * .42f, Hz * 3.f, Hz * 1.4f, 7.f, .19f, .018f, 4.9f);
			break;
		}
		// Rasp and grit.
		case EGloamFoeKind::ScrewPine:
		case EGloamFoeKind::RubyBehemoth:
		case EGloamFoeKind::SpineColossus:
		case EGloamFoeKind::FossilRam:
		case EGloamFoeKind::FloeBreaker:
		case EGloamFoeKind::SpindleCrab:
		case EGloamFoeKind::GarnetBorer:
		case EGloamFoeKind::BarbCreeper:
		case EGloamFoeKind::ChalkCrawler:
		case EGloamFoeKind::RaftLouse:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Grains(.01f, Seconds, bLoud ? 17 : 8, Hz * 3.4f, Hz * 8.7f, .15f, 49.f);
			Track.Tone(GloamTones::Wood, .04f, Seconds * .56f, Hz * 1.9f, Hz * (bEnd ? .67f : 1.2f), .21f, .005f, 5.f);
			break;
		}
		// Flock cries.
		case EGloamFoeKind::NoonJackal:
		case EGloamFoeKind::BasaltAlbatross:
		case EGloamFoeKind::FoldedAdmiral:
		case EGloamFoeKind::CliffGull:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Band(.04f, Seconds * .58f, Hz * 2.76f, Hz * 4.12f, 4.3f, .22f, .033f, 2.2f);
			Track.Band(Seconds * .37f, Seconds * .67f, Hz * 3.93f, Hz * (bEnd ? .93f : 1.78f), 3.7f, .27f, .018f, 2.f);
			break;
		}
		// Insect wings.
		case EGloamFoeKind::LaceWeaver:
		case EGloamFoeKind::FossilQueen:
		case EGloamFoeKind::IndigoSpinner:
		case EGloamFoeKind::Sailmaker:
		case EGloamFoeKind::SunScarab:
		case EGloamFoeKind::GlazeTick:
		case EGloamFoeKind::CordWasp:
		case EGloamFoeKind::ResinWasp:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			const float Wing = Hz * 1.13f;
			Track.Tone(GloamTones::Hollow, .02f, Seconds, Wing, Wing * (bEnd ? .43f : 1.21f), .21f, .034f, 2.3f);
			Track.Grains(.05f, Seconds * .89f, 14, 1060.f, 2490.f, .11f, 41.f);
			break;
		}
		// Watchers and singers.
		case EGloamFoeKind::UmbraOracle:
		case EGloamFoeKind::SpiralSinger:
		case EGloamFoeKind::EmeraldMeteor:
		case EGloamFoeKind::StarCradle:
		case EGloamFoeKind::SunBelow:
		case EGloamFoeKind::MeteorWisp:
		case EGloamFoeKind::ShadowFry:
		case EGloamFoeKind::OrbitWisp:
		case EGloamFoeKind::AnchorSeraph:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Pad(.025f, Seconds, Hz * 1.81f, .18f, .11f, .2f, .47f, .98f);
			Track.Tone(GloamTones::Hollow, Seconds * .15f, Seconds * .81f, Hz * 2.05f, Hz * (bEnd ? .63f : 1.49f), .16f, .115f, 1.87f);
			if (bLoud) { Track.Hiss(.035f, .41f * Seconds, 1320.f, 3700.f, 550.f, .16f, .07f, 2.4f); }
			break;
		}
		// Cold bone.
		case EGloamFoeKind::OssifiedWhaler:
		case EGloamFoeKind::DrownedHeir:
		case EGloamFoeKind::BoneNavigator:
		case EGloamFoeKind::FrostPage:
		case EGloamFoeKind::BluePilot:
		case EGloamFoeKind::SpearFry:
		{
			const float Hz = VoiceCell(static_cast<int32>(Who), 0);
			Track.Tone(GloamTones::Glass, .016f, Seconds, Hz * 4.21f, Hz * (bEnd ? 2.3f : 4.19f), .24f, .005f, 3.68f);
			Track.Grains(Seconds * .43f, Seconds * .53f, 7, 490.f, 1785.f, .12f, 89.f);
			break;
		}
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
		// Across the outer coast a body and its surroundings answer one another.
		// Tie accents to the duration of the call so even a very short hurt sound fits.
		case EGloamFoeKind::SableMaw:
		case EGloamFoeKind::InkSnail:
		case EGloamFoeKind::TarLeech:
		case EGloamFoeKind::TarAdmiral:
			Track.Band(0.f, Seconds, 530.f, 190.f, 2.9f, .33f, .043f, 4.f);
			for (int32 I = 0; I < (bEnd ? 7 : 3); ++I)
			{
				Track.Drop(Seconds * Track.Random(.05f, .88f), Track.Random(188.f, 472.f), .19f);
			}
			break;
		case EGloamFoeKind::OpalCrab:
		case EGloamFoeKind::FacetWarden:
		case EGloamFoeKind::SapphireJudge:
		case EGloamFoeKind::GlassScorpion:
		case EGloamFoeKind::ShardHeron:
		{
			const float Cut = Who == EGloamFoeKind::SapphireJudge ? 574.f : Who == EGloamFoeKind::FacetWarden ? 402.f : 981.f;
			Track.Tone(GloamTones::Glass, .012f, Seconds, Cut, Cut * (bEnd ? .64f : .998f), .18f, .005f, 3.8f);
			Track.Grains(Seconds * .33f, Seconds * .6f, bEnd ? 18 : 6, 1200.f, 3380.f, .1f, 34.f);
			break;
		}
		case EGloamFoeKind::GaleRook:
		case EGloamFoeKind::PaperKite:
		case EGloamFoeKind::BlackQuill:
		case EGloamFoeKind::PageTurner:
			for (int32 I = 0; I < 3; ++I)
			{
				Track.Hiss(I * Seconds * .29f, Seconds * .26f, 4750.f, 1400.f, 780.f, .32f - I * .065f, .021f, 9.f);
			}
			if (bLoud && Who == EGloamFoeKind::GaleRook) { Track.Tone(GloamTones::Hollow, .03f, Seconds * .44f, 580.f, 360.f, .15f, .022f, 3.f); }
			break;
		case EGloamFoeKind::RootGovernor:
		case EGloamFoeKind::TangleHart:
		case EGloamFoeKind::Mossback:
		case EGloamFoeKind::OrchardWidow:
		case EGloamFoeKind::VineSaw:
			Track.Tone(GloamTones::Wood, .01f, Seconds * .65f, 161.f, bEnd ? 85.f : 208.f, .24f, .017f, 6.2f);
			Track.Grains(Seconds * .26f, Seconds * .68f, bLoud ? 13 : 7, 385.f, 1200.f, .135f, 56.f);
			break;
		case EGloamFoeKind::KilnCaptain:
		case EGloamFoeKind::PistonDrake:
		case EGloamFoeKind::WhiteCrucible:
		case EGloamFoeKind::CenserBear:
			Track.Thump(.006f, 54.f, bLoud ? .43f : .22f, 8.f);
			Track.Hiss(Seconds * .22f, Seconds * .78f, 3600.f, 710.f, 270.f, .39f, .037f, 4.1f);
			if (bEnd) { Track.Grains(.06f, Seconds, 13, 400.f, 1500.f, .17f, 42.f); }
			break;
		case EGloamFoeKind::TideEmpress:
		case EGloamFoeKind::KeeperOfDawn:
		case EGloamFoeKind::LastAurora:
		case EGloamFoeKind::WellSinger:
		case EGloamFoeKind::ChoirMask:
		{
			const float Note = 1.5f * VoiceCell(static_cast<int32>(Who), 0);
			Track.Tone(GloamTones::Hollow, Seconds * .06f, Seconds, Note, bEnd ? Note * .51f : Note * 1.12f, .27f, .11f, 1.15f);
			if (bLoud || bEnd) { Track.Pad(.02f, Seconds + .17f, Note * 2.01f, .16f, .14f, .23f, .32f, 1.03f); }
			break;
		}
		case EGloamFoeKind::BellDiver:
		case EGloamFoeKind::BronzeAbbot:
		case EGloamFoeKind::RimeAcolyte:
		case EGloamFoeKind::EclipseTwin:
		case EGloamFoeKind::FerrymanOfRime:
		{
			const float Clapper = VoiceCell(static_cast<int32>(Who), 0) * (Who == EGloamFoeKind::BronzeAbbot ? 2.f : 3.f);
			Track.Tone(GloamTones::Bell, .012f, Seconds + .18f, Clapper, Clapper * (bEnd ? .83f : 1.f), .22f, .009f, 2.2f);
			if (bLoud) { Track.Grains(Seconds * .46f, Seconds * .4f, 5, 1380.f, 2020.f, .1f, 66.f); }
			break;
		}
		case EGloamFoeKind::WireMother:
		case EGloamFoeKind::SpoolHound:
		case EGloamFoeKind::RiggingWasp:
		case EGloamFoeKind::RoyalDrone:
		case EGloamFoeKind::CombRegent:
		case EGloamFoeKind::ThornDrone:
		case EGloamFoeKind::WireMite:
			for (int32 I = 0; I < 5; ++I)
			{
				const float Click = Track.Random(900.f, 1800.f);
				Track.Tone(GloamTones::Tick, I * Seconds * .19f, Seconds * .12f, Click, Click * .69f, .13f, .0015f, 26.f);
			}
			break;
		case EGloamFoeKind::NightPorter:
		case EGloamFoeKind::MoonBroker:
		case EGloamFoeKind::PearlGuard:
		case EGloamFoeKind::ChainStar:
		case EGloamFoeKind::GiltDecoy:
		case EGloamFoeKind::RimeOarsman:
			Track.Grains(.016f, Seconds * .87f, bEnd ? 14 : 5, 680.f, 1960.f, .16f, 39.f);
			if (bLoud || bEnd) { Track.Tone(GloamTones::Brass, Seconds * .18f, Seconds * .62f, 302.f, 292.f, .15f, .009f, 6.7f); }
			break;
		case EGloamFoeKind::OrchidHydra:
		case EGloamFoeKind::FenOracle:
		case EGloamFoeKind::MireBeacon:
		case EGloamFoeKind::SiltSkater:
			Track.Drop(.03f, Track.Random(260.f, 560.f), .24f);
			Track.Drop(.5f * Seconds, Track.Random(540.f, 860.f), .17f);
			if (Who == EGloamFoeKind::OrchidHydra)
			{
				// Two small heads answer the dominant call from opposite sides of its register.
				Track.Tone(GloamTones::Hollow, .09f, Seconds, 172.f, bEnd ? 94.f : 288.f, .23f, .08f, 2.f);
				Track.Tone(GloamTones::Hollow, .21f, Seconds, 286.f, 158.f, .17f, .09f, 2.4f);
			}
			break;
		case EGloamFoeKind::MoonHarvester:
		case EGloamFoeKind::StarMoth:
			Track.Pad(0.f, Seconds, Who == EGloamFoeKind::StarMoth ? 648.f : 157.f, .20f, .13f, .15f, .39f, 1.4f);
			Track.Band(.005f, Seconds, 1300.f, bEnd ? 220.f : 2300.f, 1.6f, .16f, .08f, 3.f);
			break;
		case EGloamFoeKind::IvoryCarver:
		case EGloamFoeKind::RibKing:
		case EGloamFoeKind::OssuarySaint:
		case EGloamFoeKind::BoneLancer:
		case EGloamFoeKind::SaltMatron:
			Track.Grains(.02f, Seconds, bLoud ? 13 : 7, 380.f, 1220.f, .17f, 54.f);
			if (bEnd) { Track.Tone(GloamTones::Wood, Seconds * .56f, .47f, 235.f, 113.f, .21f, .004f, 7.f); }
			break;
		case EGloamFoeKind::FlourTitan:
		case EGloamFoeKind::DepthCharge:
		case EGloamFoeKind::AshGunner:
		case EGloamFoeKind::CoalWorm:
			Track.Thump(.023f, 88.f, .23f, 14.f);
			Track.Band(Seconds * .22f, Seconds * .67f, 1620.f, 260.f, 1.43f, .31f, .021f, 5.f);
			if (bEnd) { Track.Hiss(.21f, Seconds * .75f, 4150.f, 573.f, 237.f, .43f, .01f, 5.6f); }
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

	// The chart has more ports than the ship has instruments. Reuse the original
	// score of the underlying stone, but keep the two menu rows out of the map.
	int32 ScoreRow(int32 Place)
	{
		if (Place >= GloamSynth::HomePlace) { return HomeRow; }
		if (Place == GloamSynth::TitlePlace) { return TitleRow; }
		if (Place < 0) { return 0; }
		return GloamIndex(GloamAtlas::Stone(static_cast<EGloamBiome>(Place)));
	}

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

	const int32 Row = ScoreRow(Place);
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

	const int32 Row = ScoreRow(Place);
	// The short discovery, arrival and clock phrases sit on the same tuning as all four stems.
	const auto Pitch = [Place, Row](int32 Degree)
	{
		return Place >= 0 && Place < GloamSynth::TitlePlace ? GloamScore::Hz(Place, Degree) : NoteHz(Row, Degree);
	};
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
			Strike(Track, Row, At, Pitch(FMath::Max(5, Tune.Step[Index] - 5)), 0.55f);
			At += 0.80f;
		}
		Track.Pad(0.1f, 5.4f, Pitch(5), 0.34f, 1.4f, 2.6f, 0.35f, 0.2f);
		Track.Pad(0.6f, 4.9f, Pitch(8), 0.20f, 1.4f, 2.4f, 0.30f, 0.3f);
		break;
	}
	case EGloamPhrase::Hour:                     // two strokes far away, and the first notes as an answer
		Track.Tone(GloamTones::Bell, 0.05f, 3.6f, Pitch(10), Pitch(10), 0.50f, 0.01f, 1.2f);
		Track.Tone(GloamTones::Bell, 1.00f, 3.6f, Pitch(10), Pitch(10), 0.42f, 0.01f, 1.2f);
		At = 1.9f;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			Strike(Track, Row, At, Pitch(Tune.Step[Index]), 0.32f);
			At += Beat * 1.2f;
		}
		break;
	case EGloamPhrase::Turn:                     // backwards, from below, with a deep note under it
		Track.Pad(0.05f, 5.2f, Pitch(5) * 0.5f, 0.40f, 0.6f, 3.0f, 0.55f, 0.3f);
		for (int32 Index = Tune.Num - 1; Index >= 0; --Index)
		{
			Strike(Track, Row, At, Pitch(FMath::Max(5, Tune.Step[Index] - (Index > Tune.Num / 2 ? 5 : 0))), 0.45f);
			At += Beat * Tune.Beats[Index] * 0.9f;
		}
		break;
	case EGloamPhrase::Find:                     // quick, an octave up, and it runs out into a high open fifth
		for (int32 Index = 0; Index < FMath::Min(Tune.Num, 5); ++Index)
		{
			Track.Tone(GloamTones::Glass, At, 1.6f, Pitch(Tune.Step[Index] + 5), Pitch(Tune.Step[Index] + 5), 0.40f, 0.004f, 3.4f);
			Strike(Track, Row, At, Pitch(Tune.Step[Index]), 0.22f);
			At += 0.17f;
		}
		Track.Tone(GloamTones::Glass, At, 3.0f, Pitch(20), Pitch(20), 0.45f, 0.006f, 1.8f);
		Track.Tone(GloamTones::Glass, At + 0.05f, 3.0f, Pitch(20) * 1.4983f, Pitch(20) * 1.4983f, 0.24f, 0.006f, 2.0f);
		break;
	default:                                     // the tune as it is, with one held note
		for (int32 Index = 0; Index < Tune.Num; ++Index)
		{
			Strike(Track, Row, At, Pitch(Tune.Step[Index]), Index == 0 || Index + 1 == Tune.Num ? 0.52f : 0.42f);
			At += Beat * Tune.Beats[Index];
		}
		Track.Pad(0.3f, 5.2f, Pitch(5), 0.24f, 1.2f, 2.6f, 0.35f, 0.2f);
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
		{ EGloamFar::SteamSigh, EGloamFar::ChainRattle, EGloamFar::GullFar, EGloamFar::HullKnock, EGloamFar::MetalGroan, EGloamFar::DeepBoom }, // AshQuay
		{ EGloamFar::GlassChime, EGloamFar::WhaleCall, EGloamFar::FarBell, EGloamFar::WaterLap, EGloamFar::BubbleRun, EGloamFar::StarHum }, // PearlCourt
		{ EGloamFar::RootGroan, EGloamFar::WoodCreak, EGloamFar::SlowBreath, EGloamFar::FarCry, EGloamFar::StoneFall, EGloamFar::CaveDrips }, // BlackOrchard
		{ EGloamFar::IceGroan, EGloamFar::RopeCreak, EGloamFar::WindHowl, EGloamFar::HullKnock, EGloamFar::FarBell, EGloamFar::WhaleCall }, // WhiteFerry
		{ EGloamFar::FarBell, EGloamFar::MetalGroan, EGloamFar::TramBell, EGloamFar::ChainRattle, EGloamFar::SteamSigh, EGloamFar::GlassChime }, // BrassAbbey
		{ EGloamFar::GlassChime, EGloamFar::PageFall, EGloamFar::TramBell, EGloamFar::FarCry, EGloamFar::RopeCreak, EGloamFar::StarHum }, // MoonMarket
		{ EGloamFar::WhaleCall, EGloamFar::BubbleRun, EGloamFar::SlowBreath, EGloamFar::StoneFall, EGloamFar::WaterLap, EGloamFar::CaveDrips }, // CoralGrave
		{ EGloamFar::DeepBoom, EGloamFar::PumpThud, EGloamFar::WindHowl, EGloamFar::MetalGroan, EGloamFar::StarHum, EGloamFar::SteamSigh }, // StormLoom
		{ EGloamFar::PageFall, EGloamFar::IceGroan, EGloamFar::WoodCreak, EGloamFar::WindHowl, EGloamFar::InkGurgle, EGloamFar::GlassChime }, // PaleLibrary
		{ EGloamFar::SlowBreath, EGloamFar::GrainRun, EGloamFar::BubbleRun, EGloamFar::MetalGroan, EGloamFar::DeepBoom, EGloamFar::HullKnock }, // Hive
		{ EGloamFar::StarHum, EGloamFar::ChainRattle, EGloamFar::FarCry, EGloamFar::DeepBoom, EGloamFar::GlassChime, EGloamFar::MetalGroan }, // StarPrison
		{ EGloamFar::PageFall, EGloamFar::SteamSigh, EGloamFar::WoodCreak, EGloamFar::PumpThud, EGloamFar::InkGurgle, EGloamFar::GrainRun }, // EmberMill
		{ EGloamFar::CaveDrips, EGloamFar::WaterLap, EGloamFar::RootGroan, EGloamFar::BubbleRun, EGloamFar::WhaleCall, EGloamFar::FarCry }, // LanternFen
		{ EGloamFar::WindHowl, EGloamFar::GrainRun, EGloamFar::StoneFall, EGloamFar::SlowBreath, EGloamFar::FarCry, EGloamFar::GullFar }, // BoneFlats
		{ EGloamFar::CaveDrips, EGloamFar::StarHum, EGloamFar::RootGroan, EGloamFar::DeepBoom, EGloamFar::FarBell, EGloamFar::WhaleCall }, // EchoWells
		{ EGloamFar::GlassChime, EGloamFar::IceGroan, EGloamFar::WindHowl, EGloamFar::WhaleCall, EGloamFar::StoneFall, EGloamFar::StarHum }, // NeedleSea
		{ EGloamFar::InkGurgle, EGloamFar::HullKnock, EGloamFar::RopeCreak, EGloamFar::WaterLap, EGloamFar::SteamSigh, EGloamFar::GullFar }, // TarWharf
		{ EGloamFar::FarBell, EGloamFar::StarHum, EGloamFar::PumpThud, EGloamFar::TramBell, EGloamFar::WindHowl, EGloamFar::GullFar }, // TideClock
		{ EGloamFar::WhaleCall, EGloamFar::WaterLap, EGloamFar::GlassChime, EGloamFar::StarHum, EGloamFar::BubbleRun, EGloamFar::GullFar }, // LastLight
		{ EGloamFar::InkGurgle, EGloamFar::PageFall, EGloamFar::NightCall, EGloamFar::BubbleRun, EGloamFar::CaveDrips, EGloamFar::RopeCreak }, // SableDelta
		{ EGloamFar::StoneFall, EGloamFar::GlassChime, EGloamFar::PumpThud, EGloamFar::ChainRattle, EGloamFar::GrainRun, EGloamFar::DeepBoom }, // OpalMine
		{ EGloamFar::WindHowl, EGloamFar::GullFar, EGloamFar::WoodCreak, EGloamFar::Thunder, EGloamFar::RopeCreak, EGloamFar::HullKnock }, // CrowsNest
		{ EGloamFar::RootGroan, EGloamFar::PumpThud, EGloamFar::SteamSigh, EGloamFar::SlowBreath, EGloamFar::WoodCreak, EGloamFar::MetalGroan }, // VerdantEngine
		{ EGloamFar::FarBell, EGloamFar::IceGroan, EGloamFar::PageFall, EGloamFar::FarCry, EGloamFar::WindHowl, EGloamFar::GlassChime }, // RimeTemple
		{ EGloamFar::WhaleCall, EGloamFar::StarHum, EGloamFar::WaterLap, EGloamFar::ChainRattle, EGloamFar::FarBell, EGloamFar::BubbleRun }, // SunkenThrone
		{ EGloamFar::WhaleCall, EGloamFar::BubbleRun, EGloamFar::SlowBreath, EGloamFar::DeepBoom, EGloamFar::FarCry, EGloamFar::WaterLap }, // WhaleRoad
		{ EGloamFar::RootGroan, EGloamFar::MetalGroan, EGloamFar::BubbleRun, EGloamFar::NightCall, EGloamFar::WaterLap, EGloamFar::CaveDrips }, // CopperMarsh
		{ EGloamFar::GlassChime, EGloamFar::RopeCreak, EGloamFar::HullKnock, EGloamFar::GullFar, EGloamFar::SteamSigh, EGloamFar::WaterLap }, // MirrorDock
		{ EGloamFar::PumpThud, EGloamFar::MetalGroan, EGloamFar::DeepBoom, EGloamFar::GrainRun, EGloamFar::SteamSigh, EGloamFar::GlassChime }, // KilnBay
		{ EGloamFar::SlowBreath, EGloamFar::NightCall, EGloamFar::WindHowl, EGloamFar::PageFall, EGloamFar::FarCry, EGloamFar::RootGroan }, // PoppyBanks
		{ EGloamFar::TramBell, EGloamFar::FarBell, EGloamFar::StarHum, EGloamFar::MetalGroan, EGloamFar::ChainRattle, EGloamFar::DeepBoom }, // CompassCourt
		{ EGloamFar::FarBell, EGloamFar::NightCall, EGloamFar::WindHowl, EGloamFar::TramBell, EGloamFar::PageFall, EGloamFar::SlowBreath }, // MothBelfry
		{ EGloamFar::WaterLap, EGloamFar::WindHowl, EGloamFar::CaveDrips, EGloamFar::WoodCreak, EGloamFar::HullKnock, EGloamFar::FarCry }, // CandleDrift
		{ EGloamFar::ChainRattle, EGloamFar::PumpThud, EGloamFar::MetalGroan, EGloamFar::GullFar, EGloamFar::RopeCreak, EGloamFar::HullKnock }, // JettyNine
		{ EGloamFar::PumpThud, EGloamFar::BubbleRun, EGloamFar::StarHum, EGloamFar::SteamSigh, EGloamFar::CaveDrips, EGloamFar::Thunder }, // EelRun
		{ EGloamFar::WaterLap, EGloamFar::RootGroan, EGloamFar::FarCry, EGloamFar::CaveDrips, EGloamFar::NightCall, EGloamFar::BubbleRun }, // LilySteps
		{ EGloamFar::StarHum, EGloamFar::GrainRun, EGloamFar::FarBell, EGloamFar::StoneFall, EGloamFar::WindHowl, EGloamFar::DeepBoom }, // Sundial
		{ EGloamFar::SteamSigh, EGloamFar::WaterLap, EGloamFar::BubbleRun, EGloamFar::StoneFall, EGloamFar::CaveDrips, EGloamFar::FarCry }, // MarbleBaths
		{ EGloamFar::GullFar, EGloamFar::FarCry, EGloamFar::WindHowl, EGloamFar::RopeCreak, EGloamFar::Thunder, EGloamFar::HullKnock }, // GullRookery
		{ EGloamFar::SteamSigh, EGloamFar::CaveDrips, EGloamFar::DeepBoom, EGloamFar::PumpThud, EGloamFar::StoneFall, EGloamFar::SlowBreath }, // Fumarole
		{ EGloamFar::WoodCreak, EGloamFar::RootGroan, EGloamFar::NightCall, EGloamFar::SlowBreath, EGloamFar::PageFall, EGloamFar::WaterLap }, // SpindleWood
		{ EGloamFar::GlassChime, EGloamFar::StoneFall, EGloamFar::DeepBoom, EGloamFar::MetalGroan, EGloamFar::StarHum, EGloamFar::CaveDrips }, // RubyFissure
		{ EGloamFar::PageFall, EGloamFar::InkGurgle, EGloamFar::WaterLap, EGloamFar::GullFar, EGloamFar::RopeCreak, EGloamFar::WindHowl }, // PaperFleet
		{ EGloamFar::ChainRattle, EGloamFar::WaterLap, EGloamFar::CaveDrips, EGloamFar::PumpThud, EGloamFar::DeepBoom, EGloamFar::MetalGroan }, // Cistern
		{ EGloamFar::GlassChime, EGloamFar::SteamSigh, EGloamFar::DeepBoom, EGloamFar::BubbleRun, EGloamFar::PumpThud, EGloamFar::RootGroan }, // CoralKilns
		{ EGloamFar::RopeCreak, EGloamFar::FarCry, EGloamFar::WhaleCall, EGloamFar::WaterLap, EGloamFar::WoodCreak, EGloamFar::HullKnock }, // ReefHunt
		{ EGloamFar::WindHowl, EGloamFar::WoodCreak, EGloamFar::RopeCreak, EGloamFar::PumpThud, EGloamFar::GrainRun, EGloamFar::GullFar }, // WindFarm
		{ EGloamFar::BubbleRun, EGloamFar::FarCry, EGloamFar::GlassChime, EGloamFar::WaterLap, EGloamFar::RootGroan, EGloamFar::NightCall }, // UrchinBed
		{ EGloamFar::SlowBreath, EGloamFar::RootGroan, EGloamFar::StarHum, EGloamFar::DeepBoom, EGloamFar::NightCall, EGloamFar::GlassChime }, // AmberWake
		{ EGloamFar::GrainRun, EGloamFar::StoneFall, EGloamFar::CaveDrips, EGloamFar::PageFall, EGloamFar::InkGurgle, EGloamFar::WindHowl }, // ChalkMaze
		{ EGloamFar::StarHum, EGloamFar::NightCall, EGloamFar::WaterLap, EGloamFar::FarBell, EGloamFar::GlassChime, EGloamFar::WhaleCall }, // MoonPool
		{ EGloamFar::StoneFall, EGloamFar::BubbleRun, EGloamFar::SteamSigh, EGloamFar::Thunder, EGloamFar::WaterLap, EGloamFar::HullKnock }, // PumiceReach
		{ EGloamFar::InkGurgle, EGloamFar::PumpThud, EGloamFar::SteamSigh, EGloamFar::WaterLap, EGloamFar::PageFall, EGloamFar::WoodCreak }, // DyeWorks
		{ EGloamFar::MetalGroan, EGloamFar::WindHowl, EGloamFar::RootGroan, EGloamFar::FarCry, EGloamFar::NightCall, EGloamFar::StoneFall }, // SwordGarden
		{ EGloamFar::IceGroan, EGloamFar::HullKnock, EGloamFar::RopeCreak, EGloamFar::DeepBoom, EGloamFar::WaterLap, EGloamFar::WindHowl }, // Icebreaker
		{ EGloamFar::WhaleCall, EGloamFar::FarBell, EGloamFar::FarCry, EGloamFar::GlassChime, EGloamFar::WaterLap, EGloamFar::SlowBreath }, // ConchHall
		{ EGloamFar::SlowBreath, EGloamFar::StoneFall, EGloamFar::FarCry, EGloamFar::DeepBoom, EGloamFar::WhaleCall, EGloamFar::BubbleRun }, // SharkTeeth
		{ EGloamFar::CaveDrips, EGloamFar::WaterLap, EGloamFar::ChainRattle, EGloamFar::GlassChime, EGloamFar::GullFar, EGloamFar::RopeCreak }, // OysterBanks
		{ EGloamFar::Thunder, EGloamFar::WindHowl, EGloamFar::MetalGroan, EGloamFar::StarHum, EGloamFar::IceGroan, EGloamFar::DeepBoom }, // ThunderHead
		{ EGloamFar::StarHum, EGloamFar::GlassChime, EGloamFar::IceGroan, EGloamFar::StoneFall, EGloamFar::DeepBoom, EGloamFar::WindHowl }, // GlassComet
		{ EGloamFar::ChainRattle, EGloamFar::DeepBoom, EGloamFar::MetalGroan, EGloamFar::WhaleCall, EGloamFar::Thunder, EGloamFar::SlowBreath }, // WorldAnchor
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
static_assert(UE_ARRAY_COUNT(GloamVoicesLocal::RootTable) == GloamAtlas::OldRegions + 2 && UE_ARRAY_COUNT(GloamVoicesLocal::ScaleTable) == (GloamAtlas::OldRegions + 2) * 5, "A scale per original score");
static_assert(GloamVoicesLocal::TitleRow == GloamAtlas::OldRegions && GloamVoicesLocal::HomeRow == GloamAtlas::OldRegions + 1, "The last two scores belong to the title and the harbour");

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
