#include "Hero/GloamVisibleGear.h"

#include "GloamBody.h"
#include "Gloamdelve.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Rules/GloamReach.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/Crc.h"
#include "Misc/PackageName.h"
#include "ReferenceSkeleton.h"
#include "Rules/GloamArmouryLooks.h"
#include "Rules/GloamHdProps.h"
#include "Rules/GloamQuality.h"

namespace GloamVisibleGearLocal
{
	TAutoConsoleVariable<int32> GearSwitch(TEXT("Gloam.Look.VisibleGear"), 1,
		TEXT("1: what the hero wears is seen on the body. 0: the bare figure of the class"));

	constexpr int32 PlaceCount = static_cast<int32>(EGloamGearPlace::Count);
	constexpr float ArmShare = 0.45f;                // a shoulder piece turns so far with the arm, the rest with the collar bone

	// Where a place hangs: bone and anchor in the space of the figure at rest (it faces +Y, its left hand is at +X).
	// The same numbers as in Tools/blender/art4b_armour_*.py, with y turned round. Limbs are modelled along their bone.
	struct FSeat
	{
		const TCHAR* Bone;
		FVector Anchor;
		FVector Ahead;                               // x and z of the piece's own space; zero when it is that of the figure
		FVector Up;
		bool bPair;                                  // modelled for the left side, the right one is its mirror
	};

	const FSeat Seats[PlaceCount] = {
		{ TEXT("head"),       FVector(0.0, 0.663, 162.575),        FVector::ZeroVector, FVector::ZeroVector, false },
		{ TEXT("upperarm_l"), FVector(19.01, -2.557, 143.584),     FVector::ZeroVector, FVector::ZeroVector, true },
		{ TEXT("spine_04"),   FVector(0.0, 3.718, 121.926),        FVector::ZeroVector, FVector::ZeroVector, false },
		{ TEXT("lowerarm_l"), FVector(35.007, -1.907, 120.892),    FVector(-0.39639, 0.76328, 0.51017), FVector(0.46831, 0.64607, -0.60273), true },
		{ TEXT("hand_l"),     FVector(47.769, 15.699, 104.467),    FVector::ZeroVector, FVector::ZeroVector, true },
		{ TEXT("calf_l"),     FVector(12.332, 2.596, 50.266),      FVector(0.00355, 0.99638, -0.08496), FVector(0.04159, -0.08504, -0.99551), true },
		{ TEXT("foot_l"),     FVector(14.088, -0.994, 8.238),      FVector::ZeroVector, FVector::ZeroVector, true },
		{ TEXT("pelvis"),     FVector(0.0, 2.281, 95.897),         FVector::ZeroVector, FVector::ZeroVector, false },
		{ TEXT("spine_05"),   FVector(0.0, 0.525, 141.102),        FVector::ZeroVector, FVector::ZeroVector, false },
		{ TEXT("pelvis"),     FVector(0.0, 0.0, 0.0),              FVector::ZeroVector, FVector::ZeroVector, false } };

	struct FFit { FVector Scale; FVector Shift; };

	// Written by Tools/blender/art4b_armour_table.py out of art4b_armour_wear.py; change it there.
	// FIT TABLE BEGINS
	const FFit Fits[5][PlaceCount] = {
		{   // Wizard
			{ FVector(1.160, 1.220, 1.100), FVector(0.00, -2.60, -1.00) },   // Head
			{ FVector(1.120, 1.120, 1.100), FVector(1.50, 0.00, 1.50) },   // Shoulder
			{ FVector(1.100, 1.240, 1.060), FVector(0.00, 0.60, 0.00) },   // Chest
			{ FVector(1.120, 1.120, 1.050), FVector(0.00, 0.00, 0.00) },   // Glove
			{ FVector(1.040, 1.040, 1.040), FVector(0.00, 0.00, 0.00) },   // Hand
			{ FVector(1.220, 1.180, 1.000), FVector(0.00, 0.00, 0.00) },   // Boot
			{ FVector(1.060, 1.050, 1.060), FVector(0.00, 0.00, 0.00) },   // Foot
			{ FVector(1.120, 1.240, 1.050), FVector(0.00, 0.80, 2.00) },   // Belt
			{ FVector(1.120, 1.020, 1.000), FVector(0.00, -6.00, 0.00) },   // Back
			{ FVector(1.300, 1.300, 1.300), FVector(-25.50, 5.00, 99.00) },   // Lantern
		},
		{   // Bellwarden
			{ FVector(1.360, 1.240, 1.280), FVector(0.00, 0.80, -1.50) },   // Head
			{ FVector(1.280, 1.260, 1.240), FVector(3.00, 0.00, 2.00) },   // Shoulder
			{ FVector(1.200, 1.260, 1.060), FVector(0.00, -0.60, 0.00) },   // Chest
			{ FVector(1.220, 1.220, 1.050), FVector(0.00, 0.00, 0.00) },   // Glove
			{ FVector(1.100, 1.100, 1.100), FVector(0.00, 0.00, 0.00) },   // Hand
			{ FVector(1.290, 1.290, 1.050), FVector(0.00, 0.00, 0.00) },   // Boot
			{ FVector(1.160, 1.140, 1.120), FVector(0.00, 0.00, 0.00) },   // Foot
			{ FVector(1.220, 1.320, 1.120), FVector(0.00, 0.00, 2.00) },   // Belt
			{ FVector(1.160, 1.050, 1.020), FVector(0.00, -14.00, 0.00) },   // Back
			{ FVector(1.460, 1.460, 1.460), FVector(28.50, 5.00, 98.00) },   // Lantern
		},
		{   // Harrier
			{ FVector(0.960, 1.020, 0.970), FVector(0.00, -0.60, 0.00) },   // Head
			{ FVector(0.950, 0.950, 0.950), FVector(-0.50, 0.00, 0.00) },   // Shoulder
			{ FVector(0.980, 1.120, 1.000), FVector(0.00, 0.60, 0.00) },   // Chest
			{ FVector(0.980, 0.980, 1.000), FVector(0.00, 0.00, 0.00) },   // Glove
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Hand
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Boot
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Foot
			{ FVector(0.980, 1.050, 1.000), FVector(0.00, 0.00, 0.00) },   // Belt
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, -5.00, 0.00) },   // Back
			{ FVector(1.200, 1.200, 1.200), FVector(-24.00, 4.00, 98.00) },   // Lantern
		},
		{   // Wickblade
			{ FVector(1.000, 1.040, 1.000), FVector(0.00, -0.40, 0.50) },   // Head
			{ FVector(0.980, 0.980, 0.980), FVector(0.00, 0.00, 0.00) },   // Shoulder
			{ FVector(1.000, 1.140, 1.000), FVector(0.00, 0.00, 0.00) },   // Chest
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Glove
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Hand
			{ FVector(1.020, 1.020, 1.000), FVector(0.00, 0.00, 0.00) },   // Boot
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Foot
			{ FVector(1.000, 1.120, 1.000), FVector(0.00, 0.00, 0.00) },   // Belt
			{ FVector(1.020, 1.000, 1.000), FVector(0.00, -7.00, 0.00) },   // Back
			{ FVector(1.200, 1.200, 1.200), FVector(-23.00, 4.00, 98.00) },   // Lantern
		},
		{   // Clockwright
			{ FVector(1.200, 1.360, 1.120), FVector(0.00, -1.20, 1.00) },   // Head
			{ FVector(1.050, 1.050, 1.050), FVector(1.00, 0.00, 1.00) },   // Shoulder
			{ FVector(1.040, 1.300, 1.020), FVector(0.00, 2.20, 0.00) },   // Chest
			{ FVector(1.080, 1.080, 1.000), FVector(0.00, 0.00, 0.00) },   // Glove
			{ FVector(1.000, 1.000, 1.000), FVector(0.00, 0.00, 0.00) },   // Hand
			{ FVector(1.080, 1.080, 1.000), FVector(0.00, 0.00, 0.00) },   // Boot
			{ FVector(1.050, 1.050, 1.050), FVector(0.00, 0.00, 0.00) },   // Foot
			{ FVector(1.120, 1.240, 1.050), FVector(0.00, 1.00, 1.00) },   // Belt
			{ FVector(1.120, 1.030, 1.000), FVector(0.00, -6.00, 0.00) },   // Back
			{ FVector(1.300, 1.300, 1.300), FVector(26.00, 4.00, 99.00) },   // Lantern
		},
	};

	struct FLivery { FLinearColor Cloth; FLinearColor Linen; };
	const FLivery Liveries[5] = {
		{ FLinearColor(0.030f, 0.062f, 0.090f), FLinearColor(0.340f, 0.330f, 0.290f) },   // Wizard
		{ FLinearColor(0.150f, 0.090f, 0.036f), FLinearColor(0.330f, 0.290f, 0.220f) },   // Bellwarden
		{ FLinearColor(0.060f, 0.092f, 0.060f), FLinearColor(0.350f, 0.340f, 0.280f) },   // Harrier
		{ FLinearColor(0.040f, 0.036f, 0.042f), FLinearColor(0.240f, 0.210f, 0.180f) },   // Wickblade
		{ FLinearColor(0.028f, 0.110f, 0.092f), FLinearColor(0.360f, 0.310f, 0.220f) },   // Clockwright
	};
	// FIT TABLE ENDS

	// The dyes on equipped armour echo the two shades woven into each body atlas.
	const FLivery CoastLiveries[] = {
		{ FLinearColor(0.462f, 0.415f, 0.299f), FLinearColor(0.667f, 0.316f, 0.052f) },  // Sunweaver
		{ FLinearColor(0.021f, 0.031f, 0.033f), FLinearColor(0.140f, 0.225f, 0.186f) },  // Anchorite
		{ FLinearColor(0.155f, 0.041f, 0.015f), FLinearColor(0.646f, 0.400f, 0.143f) },  // Falconer
		{ FLinearColor(0.039f, 0.166f, 0.235f), FLinearColor(0.443f, 0.653f, 0.777f) },  // Rimeblade
		{ FLinearColor(0.381f, 0.112f, 0.139f), FLinearColor(0.456f, 0.505f, 0.450f) },  // Glasswright
		{ FLinearColor(0.030f, 0.097f, 0.090f), FLinearColor(0.337f, 0.329f, 0.171f) },  // Mistseer
		{ FLinearColor(0.041f, 0.075f, 0.076f), FLinearColor(0.424f, 0.163f, 0.064f) },  // Wreckdiver
		{ FLinearColor(0.242f, 0.107f, 0.033f), FLinearColor(0.548f, 0.342f, 0.144f) },  // Dunestalker
		{ FLinearColor(0.110f, 0.020f, 0.154f), FLinearColor(0.644f, 0.517f, 0.310f) },  // Mothdancer
		{ FLinearColor(0.016f, 0.044f, 0.214f), FLinearColor(0.532f, 0.210f, 0.040f) },  // Sparkmason
		{ FLinearColor(0.012f, 0.018f, 0.056f), FLinearColor(0.297f, 0.364f, 0.499f) },  // Starcaller
		{ FLinearColor(0.432f, 0.384f, 0.279f), FLinearColor(0.459f, 0.292f, 0.167f) },  // Saltknight
		{ FLinearColor(0.048f, 0.084f, 0.018f), FLinearColor(0.364f, 0.234f, 0.054f) },  // Marshwarden
		{ FLinearColor(0.330f, 0.035f, 0.012f), FLinearColor(0.383f, 0.259f, 0.128f) },  // Emberfox
		{ FLinearColor(0.023f, 0.141f, 0.085f), FLinearColor(0.358f, 0.213f, 0.163f) },  // Brewkeeper
		{ FLinearColor(0.179f, 0.014f, 0.039f), FLinearColor(0.539f, 0.263f, 0.078f) },  // Hymnist
		{ FLinearColor(0.020f, 0.023f, 0.030f), FLinearColor(0.178f, 0.159f, 0.163f) },  // Ironclad
		{ FLinearColor(0.046f, 0.030f, 0.137f), FLinearColor(0.386f, 0.453f, 0.620f) },  // Moonhunter
		{ FLinearColor(0.017f, 0.013f, 0.019f), FLinearColor(0.262f, 0.257f, 0.177f) },  // Revenant
		{ FLinearColor(0.017f, 0.044f, 0.162f), FLinearColor(0.399f, 0.198f, 0.061f) },  // Runesmith
		{ FLinearColor(0.253f, 0.458f, 0.446f), FLinearColor(0.361f, 0.409f, 0.455f) },  // Cloudbinder
		{ FLinearColor(0.200f, 0.016f, 0.014f), FLinearColor(0.641f, 0.444f, 0.228f) },  // Tuskguard
		{ FLinearColor(0.016f, 0.073f, 0.388f), FLinearColor(0.657f, 0.207f, 0.063f) },  // Kitewarden
		{ FLinearColor(0.010f, 0.080f, 0.037f), FLinearColor(0.505f, 0.157f, 0.041f) },  // Thornveil
		{ FLinearColor(0.324f, 0.150f, 0.031f), FLinearColor(0.401f, 0.271f, 0.097f) },  // Sandwright
		{ FLinearColor(0.032f, 0.025f, 0.144f), FLinearColor(0.478f, 0.374f, 0.655f) },  // Dreamteller
		{ FLinearColor(0.408f, 0.422f, 0.419f), FLinearColor(0.472f, 0.340f, 0.410f) },  // Pearlguard
		{ FLinearColor(0.028f, 0.034f, 0.036f), FLinearColor(0.357f, 0.262f, 0.279f) },  // Flintlock
		{ FLinearColor(0.223f, 0.023f, 0.010f), FLinearColor(0.268f, 0.156f, 0.061f) },  // Oathbreaker
		{ FLinearColor(0.464f, 0.191f, 0.015f), FLinearColor(0.397f, 0.257f, 0.073f) },  // Swarmkeeper
		{ FLinearColor(0.007f, 0.122f, 0.153f), FLinearColor(0.399f, 0.572f, 0.667f) },  // Cometseer
		{ FLinearColor(0.015f, 0.016f, 0.020f), FLinearColor(0.146f, 0.130f, 0.116f) },  // Basaltborn
		{ FLinearColor(0.032f, 0.118f, 0.041f), FLinearColor(0.498f, 0.390f, 0.095f) },  // Fenrider
		{ FLinearColor(0.324f, 0.008f, 0.071f), FLinearColor(0.764f, 0.415f, 0.074f) },  // Mirage
		{ FLinearColor(0.016f, 0.186f, 0.168f), FLinearColor(0.332f, 0.130f, 0.039f) },  // Wirewalker
		{ FLinearColor(0.329f, 0.011f, 0.116f), FLinearColor(0.400f, 0.319f, 0.075f) },  // Orchidist
		{ FLinearColor(0.044f, 0.193f, 0.354f), FLinearColor(0.531f, 0.605f, 0.653f) },  // Galeheart
		{ FLinearColor(0.015f, 0.071f, 0.027f), FLinearColor(0.364f, 0.145f, 0.050f) },  // Stagcaller
		{ FLinearColor(0.029f, 0.120f, 0.126f), FLinearColor(0.404f, 0.320f, 0.405f) },  // Cuttleblade
		{ FLinearColor(0.009f, 0.013f, 0.021f), FLinearColor(0.337f, 0.369f, 0.477f) },  // Starforger
		{ FLinearColor(0.249f, 0.025f, 0.012f), FLinearColor(0.372f, 0.291f, 0.089f) },  // Tollkeeper
		{ FLinearColor(0.295f, 0.412f, 0.492f), FLinearColor(0.522f, 0.589f, 0.610f) },  // Glacierborn
		{ FLinearColor(0.078f, 0.148f, 0.214f), FLinearColor(0.479f, 0.537f, 0.561f) },  // Spindrifter
		{ FLinearColor(0.095f, 0.007f, 0.080f), FLinearColor(0.685f, 0.169f, 0.036f) },  // Scorchwing
		{ FLinearColor(0.035f, 0.020f, 0.056f), FLinearColor(0.472f, 0.413f, 0.333f) },  // Gravetinker
		{ FLinearColor(0.046f, 0.211f, 0.286f), FLinearColor(0.280f, 0.527f, 0.384f) },  // Aurorist
		{ FLinearColor(0.093f, 0.013f, 0.143f), FLinearColor(0.550f, 0.290f, 0.040f) },  // Goldhand
		{ FLinearColor(0.009f, 0.012f, 0.018f), FLinearColor(0.300f, 0.378f, 0.460f) },  // Nightjar
		{ FLinearColor(0.052f, 0.067f, 0.095f), FLinearColor(0.220f, 0.274f, 0.358f) },  // Stormscar
		{ FLinearColor(0.036f, 0.199f, 0.188f), FLinearColor(0.686f, 0.323f, 0.202f) },  // Coralwright
	};
	static_assert(UE_ARRAY_COUNT(CoastLiveries) == GloamReach::Total, "Every Reach hero has armour colours.");

	// The new bodies use the same underlying cuts as the original clothes.
	int32 FitIndex(EGloamHeroClass Class)
	{
		if (GloamReach::Is(Class)) { return GloamIndex(GloamReach::Parent(Class)); }
		switch (Class)
		{
		case EGloamHeroClass::Tidecaller:
		case EGloamHeroClass::Gravebinder: return GloamIndex(EGloamHeroClass::Wizard);
		case EGloamHeroClass::Ashsmith:    return GloamIndex(EGloamHeroClass::Bellwarden);
		case EGloamHeroClass::Thornkeeper: return GloamIndex(EGloamHeroClass::Harrier);
		case EGloamHeroClass::Stormrunner: return GloamIndex(EGloamHeroClass::Wickblade);
		default: return FMath::Clamp<int32>(GloamIndex(Class), 0, UE_ARRAY_COUNT(Fits) - 1);
		}
	}

	FLivery LiveryOf(EGloamHeroClass Class)
	{
		if (GloamReach::Is(Class)) { return CoastLiveries[GloamReach::Index(Class)]; }
		switch (Class)
		{
		case EGloamHeroClass::Tidecaller: return { FLinearColor(0.012f, 0.119f, 0.151f), FLinearColor(0.37f, 0.58f, 0.55f) };
		case EGloamHeroClass::Ashsmith: return { FLinearColor(0.21f, 0.041f, 0.012f), FLinearColor(0.55f, 0.28f, 0.095f) };
		case EGloamHeroClass::Thornkeeper: return { FLinearColor(0.021f, 0.13f, 0.044f), FLinearColor(0.41f, 0.48f, 0.19f) };
		case EGloamHeroClass::Stormrunner: return { FLinearColor(0.019f, 0.046f, 0.16f), FLinearColor(0.24f, 0.42f, 0.63f) };
		case EGloamHeroClass::Gravebinder: return { FLinearColor(0.082f, 0.03f, 0.123f), FLinearColor(0.50f, 0.41f, 0.62f) };
		default: return Liveries[FitIndex(Class)];
		}
	}

	// ---- which pieces go with which base

	enum class EWeight : uint8 { Light, Middle, Heavy };

	struct FBaseRow
	{
		const TCHAR* Base;
		EWeight Weight;
		TArray<const TCHAR*> First;                  // head, chest, glove or boot: one of these
		TArray<const TCHAR*> Shoulders;              // only for chests
		TArray<const TCHAR*> Belts;
		TArray<const TCHAR*> Backs;
	};

	const TArray<FBaseRow>& BaseRows()
	{
		static const TArray<FBaseRow> Rows = {
			{ TEXT("ReadingHood"), EWeight::Light, { TEXT("ReadingHood"), TEXT("PorcelainMask"), TEXT("MothMask"), TEXT("OrreryHat") }, {}, {}, {} },
			{ TEXT("WickCap"), EWeight::Light, { TEXT("WickCap"), TEXT("StormHat"), TEXT("OrreryHat"), TEXT("MothMask") }, {}, {}, {} },
			{ TEXT("DiversCowl"), EWeight::Middle, { TEXT("DiverCowl"), TEXT("NetCoif"), TEXT("GullVisor"), TEXT("PortHelm") }, {}, {}, {} },
			{ TEXT("BarnacleHelm"), EWeight::Heavy, { TEXT("BarnacleHelm"), TEXT("LanternHelm"), TEXT("BellHelm"), TEXT("DomeHelm") }, {}, {}, {} },

			{ TEXT("OilclothRobe"), EWeight::Light, { TEXT("Oilcloth"), TEXT("Quilted"), TEXT("Usher") },
				{ TEXT("Rope"), TEXT("Pages"), TEXT("Feather"), TEXT("Candle") }, { TEXT("Rope"), TEXT("Books"), TEXT("Vials"), TEXT("Charts") },
				{ TEXT("CloakLong"), TEXT("CloakTorn"), TEXT("CloakStar"), TEXT("Bedroll"), TEXT("CloakHalf") } },
			{ TEXT("UshersCoat"), EWeight::Middle, { TEXT("Usher"), TEXT("Harness"), TEXT("Quilted") },
				{ TEXT("Dial"), TEXT("Candle"), TEXT("Lames"), TEXT("Feather") }, { TEXT("Keys"), TEXT("Bells"), TEXT("Pouches"), TEXT("Charts") },
				{ TEXT("CloakHalf"), TEXT("CloakFeather"), TEXT("ChartRack"), TEXT("CloakLong") } },
			{ TEXT("NetmendersVest"), EWeight::Middle, { TEXT("Net"), TEXT("Scale"), TEXT("Harness") },
				{ TEXT("Floats"), TEXT("Nautilus"), TEXT("Rope"), TEXT("Lames") }, { TEXT("Tools"), TEXT("Pouches"), TEXT("Rope"), TEXT("Bells") },
				{ TEXT("Quiver"), TEXT("Buoys"), TEXT("Fins"), TEXT("CloakTorn") } },
			{ TEXT("BoilerplateCoat"), EWeight::Heavy, { TEXT("Boiler"), TEXT("Dial"), TEXT("Ribs"), TEXT("Lames") },
				{ TEXT("Bell"), TEXT("Fluted"), TEXT("Anchor"), TEXT("Porthole") }, { TEXT("LeadWeights"), TEXT("Gauge") },
				{ TEXT("TwinTanks"), TEXT("Boiler"), TEXT("CloakTorn"), TEXT("CloakLong") } },

			{ TEXT("WaxedGloves"), EWeight::Light, { TEXT("Waxed"), TEXT("Feather"), TEXT("Wire") }, {}, {}, {} },
			{ TEXT("WireMitts"), EWeight::Light, { TEXT("Wire"), TEXT("Scale"), TEXT("WristDial") }, {}, {}, {} },
			{ TEXT("LinesmansGrips"), EWeight::Middle, { TEXT("Linesman"), TEXT("Reel"), TEXT("WristDial"), TEXT("Scale") }, {}, {}, {} },
			{ TEXT("HaulersGauntlets"), EWeight::Heavy, { TEXT("Hauler"), TEXT("Piston"), TEXT("Fluke") }, {}, {}, {} },

			{ TEXT("FeltSlippers"), EWeight::Light, { TEXT("Felt"), TEXT("Gullfoot"), TEXT("Buckle") }, {}, {}, {} },
			{ TEXT("GullfootBoots"), EWeight::Light, { TEXT("Gullfoot"), TEXT("Spring"), TEXT("Buckle") }, {}, {}, {} },
			{ TEXT("SiltWaders"), EWeight::Middle, { TEXT("Wader"), TEXT("Cork"), TEXT("Scale") }, {}, {}, {} },
			{ TEXT("LeadSoles"), EWeight::Heavy, { TEXT("Lead"), TEXT("Greave"), TEXT("Boiler") }, {}, {}, {} } };
		return Rows;
	}

	const TCHAR* const PlaceNames[PlaceCount] = { TEXT("Head"), TEXT("Shoulder"), TEXT("Chest"), TEXT("Glove"), TEXT("Hand"), TEXT("Boot"), TEXT("Foot"), TEXT("Belt"), TEXT("Back"), TEXT("Lantern") };

	// The same on every computer and in every session, unlike GetTypeHash of a name.
	uint32 Fixed(const FString& Text) { return FCrc::StrCrc32(*Text); }

	uint32 SeedOf(const FGloamItem& Item)
	{
		return Item.Set.IsNone() ? GetTypeHash(Item.Id) : Fixed(Item.Set.ToString());
	}

	const TCHAR* Pick(const TArray<const TCHAR*>& From, uint32 Seed, uint32 Salt)
	{
		return From.IsEmpty() ? nullptr : From[HashCombineFast(Seed, Salt * 2654435761u) % static_cast<uint32>(From.Num())];
	}

	// A base that this file does not know (new ones may come) borrows the pieces of one that it knows, always the same.
	const FBaseRow* RowOf(FName Base, EGloamSlot Slot)
	{
		const FString Name = GloamArmouryLooks::Older(Base).ToString();
		for (const FBaseRow& Row : BaseRows())
		{
			if (Name == Row.Base) { return &Row; }
		}
		static const TCHAR* const Known[4][4] = {
			{ TEXT("ReadingHood"), TEXT("WickCap"), TEXT("DiversCowl"), TEXT("BarnacleHelm") },
			{ TEXT("OilclothRobe"), TEXT("UshersCoat"), TEXT("NetmendersVest"), TEXT("BoilerplateCoat") },
			{ TEXT("WaxedGloves"), TEXT("WireMitts"), TEXT("LinesmansGrips"), TEXT("HaulersGauntlets") },
			{ TEXT("FeltSlippers"), TEXT("GullfootBoots"), TEXT("SiltWaders"), TEXT("LeadSoles") } };
		int32 Family = INDEX_NONE;
		switch (Slot)
		{
		case EGloamSlot::Helmet: Family = 0; break;
		case EGloamSlot::Chest: Family = 1; break;
		case EGloamSlot::Gloves: Family = 2; break;
		case EGloamSlot::Boots: Family = 3; break;
		default: return nullptr;
		}
		const FString Loan = Known[Family][Fixed(Name) % 4u];
		return BaseRows().FindByPredicate([&Loan](const FBaseRow& Row) { return Loan == Row.Base; });
	}

	const TCHAR* GradeOf(EGloamRarity Rarity)
	{
		switch (Rarity)
		{
		case EGloamRarity::Gilded:
		case EGloamRarity::Moonlit: return TEXT("Fine");
		case EGloamRarity::Storied:
		case EGloamRarity::Matched:
		case EGloamRarity::Abyssal: return TEXT("Wondrous");
		default: return TEXT("Plain");
		}
	}

	bool IsCloak(const TCHAR* Name) { return FCString::Strncmp(Name, TEXT("Cloak"), 5) == 0; }

	FTransform RestOf(const USkeletalMesh* Mesh, FName Bone)
	{
		const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
		FTransform Whole = FTransform::Identity;
		for (int32 i = Skeleton.FindBoneIndex(Bone); i != INDEX_NONE; i = Skeleton.GetParentIndex(i))
		{
			Whole = Whole * Skeleton.GetRefBonePose()[i];
		}
		return Whole;
	}

	FName SideName(const TCHAR* LeftBone, bool bRight)
	{
		FString Name(LeftBone);
		if (bRight && Name.RemoveFromEnd(TEXT("_l"), ESearchCase::CaseSensitive)) { Name += TEXT("_r"); }
		return FName(*Name);
	}

	// The turn of a piece in the space of the figure at rest. A mirrored one has its X scale below 0 beside this turn.
	FQuat TurnOf(const FSeat& Seat, bool bRight)
	{
		if (Seat.Up.IsZero()) { return FQuat::Identity; }
		const FQuat Left = FRotationMatrix::MakeFromZX(Seat.Up, Seat.Ahead).ToQuat();
		return bRight ? FQuat(Left.X, -Left.Y, -Left.Z, Left.W) : Left;        // mirrored on the plane x = 0
	}

	bool IsAPack(const FGloamItem& Offhand)
	{
		const FGloamItemBase* Base = Offhand.IsValid() ? GloamRules::FindBase(Offhand.Base) : nullptr;
		if (!Base) { return false; }
		const FString Held = Base->HeldMesh.ToString();
		if (Held.Contains(TEXT("Quiver")) || Held.Contains(TEXT("GearCase"))) { return true; }
		// Of the great armoury, once they have their own shape: what stands in for them until then is not worn on the back.
		const FString Shown = GloamHdProps::Held(*Base, Offhand).ToString();
		return Shown.Contains(TEXT("SpareBlade")) || Shown.Contains(TEXT("PsalmSlate")) || Shown.Contains(TEXT("BrassRat")) || Shown.Contains(TEXT("SpringArm"));
	}

	const EGloamSlot SeenSlots[] = { EGloamSlot::Helmet, EGloamSlot::Chest, EGloamSlot::Gloves, EGloamSlot::Boots, EGloamSlot::Amulet };

	// One filigree piece sculpted for every armor base. Cuffs and
	// pauldrons follow both limbs, using the same bone transforms as the shell.
	// Lookup keys are the item bases, so a found suit retains its identity
	// through rarity upgrades, transplants, stance changes and old saves.
	const TMap<FName,FName>& Fittings()
	{
		static const TMap<FName,FName> All=[]()
		{
			TMap<FName,FName> Out;
			for (const FGloamItemBase& Base : GloamRules::ItemBases())
			{
				const TCHAR* Seat = nullptr;
				switch (Base.Slot)
				{
				case EGloamSlot::Helmet: Seat = TEXT("Head"); break;
				case EGloamSlot::Chest: Seat = TEXT("Shoulder"); break;
				case EGloamSlot::Gloves: Seat = TEXT("Glove"); break;
				case EGloamSlot::Boots: Seat = TEXT("Boot"); break;
				default: continue;
				}
				Out.Add(Base.Id, FName(*FString::Printf(TEXT("SM_Gear%sCrest_%s"), Seat, *Base.Id.ToString())));
			}
			return Out;
		}();
		return All;
	}
}

UGloamVisibleGear::UGloamVisibleGear()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bTickEvenWhenPaused = true;                          // the figure in the satchel changes while the game waits
	PrimaryComponentTick.TickGroup = TG_PostPhysics;                          // the pose of this frame is ready by then
}

UGloamVisibleGear* UGloamVisibleGear::Wear(UGloamBody* Figure, const UGloamHero* Who)
{
	AActor* Owner = Figure ? Figure->GetOwner() : nullptr;
	if (!Owner || !Who) { return nullptr; }
	UGloamVisibleGear* Mine = nullptr;
	TInlineComponentArray<UGloamVisibleGear*> All(Owner);
	for (UGloamVisibleGear* Each : All)
	{
		if (Each && Each->Body.Get() == Figure) { Mine = Each; break; }
	}
	if (!Mine)
	{
		Mine = NewObject<UGloamVisibleGear>(Owner);
		Mine->Body = Figure;
		Mine->RegisterComponent();
		Mine->AddTickPrerequisiteComponent(Figure);
	}
	Mine->Hero = Who;
	Mine->Refresh();
	return Mine;
}

void UGloamVisibleGear::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	Clear();
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UGloamVisibleGear::Clear()
{
	for (FGloamGearPart& Row : Parts)
	{
		if (IsValid(Row.Part)) { Row.Part->DestroyComponent(); }
	}
	Parts.Reset();
}

uint32 UGloamVisibleGear::Look() const
{
	using namespace GloamVisibleGearLocal;
	const UGloamBody* Figure = Body.Get();
	const UGloamHero* Who = Hero.Get();
	if (!Figure || !Who || !Figure->GetSkeletalMeshAsset() || GearSwitch.GetValueOnGameThread() == 0) { return 1u; }
	uint32 Sum = HashCombineFast(GetTypeHash(Figure->GetSkeletalMeshAsset()), static_cast<uint32>(Who->HeroClass()) + 17u);
	Sum = HashCombineFast(Sum, GloamQuality::Level() == GloamQuality::Small ? 3u : 5u);
	Sum = HashCombineFast(Sum, IsAPack(Who->Worn(EGloamSlot::Offhand)) ? 7u : 11u);
	for (EGloamSlot Slot : SeenSlots)
	{
		const FGloamItem& Item = Who->Worn(Slot);
		Sum = HashCombineFast(Sum, Item.IsValid() ? HashCombineFast(GetTypeHash(Item.Id), GetTypeHash(Item.Base) + static_cast<uint32>(Item.Rarity)) : 13u);
	}
	return Sum > 1u ? Sum : 2u;
}

void UGloamVisibleGear::PiecesOf(const FGloamItem& Item, EGloamSlot Slot, bool bBackIsTaken, TArray<FName>& Out)
{
	using namespace GloamVisibleGearLocal;
	if (!Item.IsValid()) { return; }
	const uint32 Seed = SeedOf(Item);
	const TCHAR* Grade = GradeOf(Item.Rarity);
	auto Put = [&Out, Grade](EGloamGearPlace Place, const TCHAR* Name)
	{
		if (Name) { Out.Add(FName(*FString::Printf(TEXT("SM_Gear%s%s_%s"), PlaceNames[static_cast<int32>(Place)], Name, Grade))); }
	};
	if (Slot == EGloamSlot::Amulet)
	{
		static const TArray<const TCHAR*> Lamps = { TEXT("Storm"), TEXT("Jar"), TEXT("Candles"), TEXT("Star"), TEXT("Bell"), TEXT("Nautilus"), TEXT("Bullseye"), TEXT("Orrery") };
		Put(EGloamGearPlace::Lantern, Pick(Lamps, Seed, 6u));
		return;
	}
	const FBaseRow* Row = RowOf(Item.Base, Slot);
	if (!Row) { return; }
	if (const FName* Decoration=Fittings().Find(Item.Base)) { Out.Add(*Decoration); }
	const int32 Weight = static_cast<int32>(Row->Weight);
	switch (Slot)
	{
	case EGloamSlot::Helmet:
		Put(EGloamGearPlace::Head, Pick(Row->First, Seed, 1u));
		break;
	case EGloamSlot::Chest:
		Put(EGloamGearPlace::Chest, Pick(Row->First, Seed, 2u));
		Put(EGloamGearPlace::Belt, Pick(Row->Belts, Seed, 3u));
		Put(EGloamGearPlace::Shoulder, Pick(Row->Shoulders, Seed, 4u));
		if (Item.Rarity != EGloamRarity::Plain)                               // the first thing that a better coat brings
		{
			const TCHAR* Load = Pick(Row->Backs, Seed, 5u);
			if (Load && bBackIsTaken && !IsCloak(Load)) { Load = TEXT("CloakHalf"); }
			Put(EGloamGearPlace::Back, Load);
		}
		break;
	case EGloamSlot::Gloves:
		{
			static const TCHAR* const Plates[] = { TEXT("Strap"), TEXT("Plate"), TEXT("Knuckles") };
			Put(EGloamGearPlace::Glove, Pick(Row->First, Seed, 1u));
			Put(EGloamGearPlace::Hand, Plates[Weight]);
			break;
		}
	case EGloamSlot::Boots:
		{
			static const TCHAR* const Soles[] = { TEXT("Strap"), TEXT("Plate"), TEXT("Sole") };
			Put(EGloamGearPlace::Boot, Pick(Row->First, Seed, 1u));
			Put(EGloamGearPlace::Foot, Soles[Weight]);
			break;
		}
	default:
		break;
	}
}

void UGloamVisibleGear::Refresh()
{
	using namespace GloamVisibleGearLocal;
	const uint32 Now = Look();
	if (Now == Shown) { return; }
	Shown = Now;
	Clear();
	const UGloamHero* Who = Hero.Get();
	if (Now == 1u || !Who) { return; }
	const bool bBackIsTaken = IsAPack(Who->Worn(EGloamSlot::Offhand));
	for (EGloamSlot Slot : SeenSlots)
	{
		const FGloamItem& Item = Who->Worn(Slot);
		TArray<FName> Names;
		PiecesOf(Item, Slot, bBackIsTaken, Names);
		for (const FName& Name : Names)
		{
			const FString Text = Name.ToString().RightChop(7);                 // behind SM_Gear
			for (int32 i = 0; i < PlaceCount; ++i)
			{
				if (!Text.StartsWith(PlaceNames[i], ESearchCase::CaseSensitive)) { continue; }
				if (static_cast<EGloamGearPlace>(i) == EGloamGearPlace::Boot && FitIndex(Who->HeroClass()) == 0) { break; }   // under the long robe, where only corners would poke through
				Add(Name, static_cast<EGloamGearPlace>(i), false, Item.Rarity);
				if (Seats[i].bPair) { Add(Name, static_cast<EGloamGearPlace>(i), true, Item.Rarity); }
				break;
			}
		}
	}
	for (FGloamGearPart& Row : Parts) { Move(Row, 0.f); }
}

UStaticMesh* UGloamVisibleGear::Shape(FName Piece)
{
	if (const TObjectPtr<UStaticMesh>* Known = Shapes.Find(Piece)) { return Known->Get(); }
	UStaticMesh* Found = nullptr;
	const FString Package = TEXT("/Game/Meshes/") + Piece.ToString();
	if (FPackageName::DoesPackageExist(Package))
	{
		Found = LoadObject<UStaticMesh>(nullptr, *(Package + TEXT(".") + Piece.ToString()), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	Shapes.Add(Piece, Found);
	return Found;
}

UMaterialInterface* UGloamVisibleGear::Skin(const FString& Name)
{
	const FName Key(*Name);
	if (const TObjectPtr<UMaterialInterface>* Known = Skins.Find(Key)) { return Known->Get(); }
	UMaterialInterface* Found = nullptr;
	const FString Package = TEXT("/Game/Materials/") + Name;
	if (FPackageName::DoesPackageExist(Package))
	{
		Found = LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
	Skins.Add(Key, Found);
	return Found;
}

void UGloamVisibleGear::Add(FName Piece, EGloamGearPlace Place, bool bRight, EGloamRarity Rarity)
{
	UGloamBody* Figure = Body.Get();
	AActor* Owner = GetOwner();
	if (!Figure || !Owner) { return; }
	const bool bRich = GloamQuality::Level() != GloamQuality::Small;
	const FName Rich(*(Piece.ToString() + TEXT("_HD")));
	const bool bHasVariant=!Piece.ToString().Contains(TEXT("Crest_"));
	UStaticMesh* Mesh = Shape(bRich && bHasVariant ? Rich : Piece);
	if (!Mesh) { Mesh = Shape(bRich ? Piece : Rich); }
	if (!Mesh)
	{
		static TSet<FName> Missed;
		bool bBefore = false;
		Missed.Add(Piece, &bBefore);
		if (!bBefore) { UE_LOG(LogGloam, Log, TEXT("No armor piece %s, so it is left out"), *Piece.ToString()); }
		return;
	}
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Owner);
	Part->SetStaticMesh(Mesh);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->SetupAttachment(Figure);
	Part->RegisterComponent();
	Dye(Part, Rarity);
	FGloamGearPart& Row = Parts.AddDefaulted_GetRef();
	Row.Part = Part;
	Row.Place = Place;
	Row.bRight = bRight;
}

void UGloamVisibleGear::Dye(UStaticMeshComponent* Part, EGloamRarity Rarity)
{
	using namespace GloamVisibleGearLocal;
	const UStaticMesh* Mesh = Part->GetStaticMesh();
	const UGloamHero* Who = Hero.Get();
	if (!Mesh || !Who) { return; }
	const FString Grade = GloamHdProps::GradeName(Rarity);
	const TArray<FStaticMaterial>& Slots = Mesh->GetStaticMaterials();
	for (int32 i = 0; i < Slots.Num(); ++i)
	{
		const FString Name = Slots[i].MaterialSlotName.ToString();
		if (Name.StartsWith(TEXT("Trim_"))) { if (UMaterialInterface* Metal = Skin(TEXT("MI_Trim_") + Grade)) { Part->SetMaterial(i, Metal); } }
		else if (Name.StartsWith(TEXT("Heart_"))) { if (UMaterialInterface* Gem = Skin(TEXT("MI_Heart_") + Grade)) { Part->SetMaterial(i, Gem); } }
		else if (Name == TEXT("Cloth") || Name == TEXT("Linen"))
		{
			const FLivery Colours = LiveryOf(Who->HeroClass());
			if (UMaterialInstanceDynamic* Dyed = Part->CreateDynamicMaterialInstance(i))
			{
				Dyed->SetVectorParameterValue(TEXT("Tint"), Name == TEXT("Cloth") ? Colours.Cloth : Colours.Linen);
			}
		}
	}
}

void UGloamVisibleGear::Move(FGloamGearPart& Row, float DeltaTime)
{
	using namespace GloamVisibleGearLocal;
	UGloamBody* Figure = Body.Get();
	const UGloamHero* Who = Hero.Get();
	const USkeletalMesh* Mesh = Figure ? Figure->GetSkeletalMeshAsset() : nullptr;
	if (!Mesh || !Who || !Row.Part) { return; }
	const FSeat& Seat = Seats[static_cast<int32>(Row.Place)];
	const FFit& Fit = Fits[FitIndex(Who->HeroClass())][static_cast<int32>(Row.Place)];
	const double Side = Row.bRight ? -1.0 : 1.0;
	const FName Bone = SideName(Seat.Bone, Row.bRight);
	const FTransform Rest = RestOf(Mesh, Bone);
	const FTransform Now = Figure->GetSocketTransform(Bone, RTS_Component);
	const FVector At((Seat.Anchor.X + Fit.Shift.X) * Side, Seat.Anchor.Y + Fit.Shift.Y, Seat.Anchor.Z + Fit.Shift.Z);

	FQuat Turned = Now.GetRotation() * Rest.GetRotation().Inverse();            // how the bone has turned since the figure was made
	if (Row.Place == EGloamGearPlace::Shoulder)
	{
		const FName Collar = SideName(TEXT("clavicle_l"), Row.bRight);
		const FQuat CollarTurned = Figure->GetSocketTransform(Collar, RTS_Component).GetRotation() * RestOf(Mesh, Collar).GetRotation().Inverse();
		Turned = FQuat::Slerp(CollarTurned, Turned, ArmShare);
	}
	const FVector Place = Now.GetLocation() + Turned.RotateVector(At - Rest.GetLocation());

	if (Row.Place == EGloamGearPlace::Lantern || Row.Place == EGloamGearPlace::Back)
	{
		// A weak spring that runs behind the figure: out to the back in a run, aside in a turn.
		const AActor* Owner = GetOwner();
		const FVector Way = Owner ? Figure->GetComponentTransform().InverseTransformVectorNoScale(Owner->GetVelocity()) : FVector::ZeroVector;
		const bool bLamp = Row.Place == EGloamGearPlace::Lantern;
		const double Reach = bLamp ? 0.55 : 0.34;
		FVector2D Goal(FMath::Clamp(Way.Y / 900.0, bLamp ? -1.0 : -0.15, 1.0) * Reach, FMath::Clamp(-Way.X / 900.0, -1.0, 1.0) * Reach * 0.6);
		const float Step = FMath::Min(DeltaTime, 0.05f);
		const double Pull = bLamp ? 90.0 : 42.0, Drag = bLamp ? 5.0 : 8.0;
		Row.LeanRate += ((Goal - Row.Lean) * Pull - Row.LeanRate * Drag) * Step;
		Row.Lean += Row.LeanRate * Step;
		Row.Lean.X = FMath::Clamp(Row.Lean.X, bLamp ? -0.9 : -0.10, 0.9);
		Row.Lean.Y = FMath::Clamp(Row.Lean.Y, -0.6, 0.6);
		// The figure looks along +Y, so a turn about X by a negative angle takes what hangs down towards its back.
		const FQuat Swing = FQuat(FVector::ForwardVector, -Row.Lean.X) * FQuat(FVector::RightVector, -Row.Lean.Y);
		Turned = bLamp ? Swing : Turned * Swing;                               // a lantern hangs down, whatever the hips do
	}
	const FQuat Spin = Turned * TurnOf(Seat, Row.bRight);
	Row.Part->SetRelativeTransform(FTransform(Spin, Place, FVector(Fit.Scale.X * Side, Fit.Scale.Y, Fit.Scale.Z)));
}

void UGloamVisibleGear::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(DeltaTime, TickType, ThisTick);
	const UGloamBody* Figure = Body.Get();
	if (!Figure || !Hero.IsValid())
	{
		if (!Figure) { DestroyComponent(); }
		return;
	}
	Refresh();
	const bool bSeen = Figure->IsVisible() && (Figure->GoneAge < 0.f || Figure->GoneAge < Figure->GoneSeconds * 0.35f);
	for (FGloamGearPart& Row : Parts)
	{
		if (!Row.Part) { continue; }
		if (Row.Part->GetVisibleFlag() != bSeen) { Row.Part->SetVisibility(bSeen); }
		if (bSeen) { Move(Row, DeltaTime); }
	}
}

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamVisibleGearTest, "Gloamdelve.Hero.VisibleGear",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamVisibleGearTest::RunTest(const FString& Parameters)
{
	using namespace GloamVisibleGearLocal;
	for (const GloamReach::FCrew& Crew : GloamReach::Crews())
	{
		const int32 Cut = FitIndex(Crew.Hero);
		TestTrue(TEXT("Armour is cut for a supported body"), Cut >= 0 && Cut < int32(UE_ARRAY_COUNT(Fits)));
		const FLivery Colours = LiveryOf(Crew.Hero);
		TestTrue(TEXT("Equipped armour carries two dyes"), !Colours.Cloth.Equals(Colours.Linen));
	}
	// Every base of the four slots gives pieces, an unknown one too, and the same item always the same.
	for (const FBaseRow& Row : BaseRows()) { TestNotNull(*FString::Printf(TEXT("Base %s"), Row.Base), GloamRules::FindBase(FName(Row.Base))); }
	FGloamItem Item;
	Item.Id = FGuid(1, 2, 3, 4);
	Item.Base = TEXT("NobodyKnowsThis");
	Item.Rarity = EGloamRarity::Storied;
	TArray<FName> First, Second;
	UGloamVisibleGear::PiecesOf(Item, EGloamSlot::Chest, false, First);
	UGloamVisibleGear::PiecesOf(Item, EGloamSlot::Chest, false, Second);
	TestEqual(TEXT("Pieces of a chest"), First.Num(), 4);
	TestTrue(TEXT("The same twice"), First == Second);
	// Many coats of one kind look different.
	TSet<FName> Seen;
	Item.Base = TEXT("BoilerplateCoat");
	for (int32 i = 0; i < 40; ++i)
	{
		Item.Id = FGuid(i * 77 + 5, i * 13, 9, i);
		First.Reset();
		UGloamVisibleGear::PiecesOf(Item, EGloamSlot::Chest, false, First);
		Seen.Append(First);
	}
	TestEqual(TEXT("All pieces of the heavy coat turn up"), Seen.Num(), 4 + 4 + 2 + 4 + 1);
	TestEqual(TEXT("Guild and harbour armor castings"),Fittings().Num(),667);
	TSet<FName> Designs;
	for (const auto& Pair : Fittings())
	{
		Designs.Add(Pair.Value);
		TestTrue(*Pair.Value.ToString(), FPackageName::DoesPackageExist(TEXT("/Game/Meshes/") + Pair.Value.ToString()));
		const FGloamItemBase* Base=GloamRules::FindBase(Pair.Key);
		if (!TestNotNull(*Pair.Key.ToString(),Base)) { continue; }
		Item.Base=Pair.Key;
		First.Reset();
		UGloamVisibleGear::PiecesOf(Item,Base->Slot,false,First);
		TestTrue(TEXT("Guild fitting follows its armor"),First.Contains(Pair.Value));
	}
	TestEqual(TEXT("Unique designs"),Designs.Num(),667);
	return true;
}

#endif
