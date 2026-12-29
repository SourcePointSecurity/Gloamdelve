#include "GloamAtmosphere.h"
#include "Rules/GloamAtlas.h"

#include "Gloamdelve.h"
#include "GloamFloorBuilder.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Rules/GloamQuality.h"
#include "World/GloamSky.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

namespace GloamAirLocal
{
	TAutoConsoleVariable<int32> AllSwitch(TEXT("Gloam.Look.Air"), 1, TEXT("Light and air of round four as a whole. 0: the look before it. Works while the floor stands, as do all its parts"));
	TAutoConsoleVariable<int32> FogSwitch(TEXT("Gloam.Look.AirFog"), 1, TEXT("Mist that drifts round the hero"));
	TAutoConsoleVariable<int32> ShaftSwitch(TEXT("Gloam.Look.AirShafts"), 1, TEXT("Shafts of light from openings above"));
	TAutoConsoleVariable<int32> PatternSwitch(TEXT("Gloam.Look.AirCaustics"), 1, TEXT("Light that came through water, leaves, panes or ice"));
	TAutoConsoleVariable<int32> MatterSwitch(TEXT("Gloam.Look.AirMatter"), 1, TEXT("Things that float near the camera and far below"));
	TAutoConsoleVariable<int32> GradeSwitch(TEXT("Gloam.Look.AirGrade"), 1, TEXT("Cold shadows, warm lights, local exposure and a gentle bloom"));
	TAutoConsoleVariable<int32> LampSwitch(TEXT("Gloam.Look.AirLamps"), 1, TEXT("Lamps that breathe and have a halo"));
	TAutoConsoleVariable<int32> SpellSwitch(TEXT("Gloam.Look.AirSpells"), 1, TEXT("Spells light the room, with shadows"));
	TAutoConsoleVariable<int32> TurnSwitch(TEXT("Gloam.Look.AirWeather"), 1, TEXT("Currents, silt storms and failing lamps now and then"));
	TAutoConsoleVariable<int32> ContactSwitch(TEXT("Gloam.Look.AirContact"), 1, TEXT("Small shadows where things stand on the floor"));

	constexpr int32 PartFog = 1;
	constexpr int32 PartShafts = 2;
	constexpr int32 PartPattern = 4;
	constexpr int32 PartMatter = 8;
	constexpr int32 PartGrade = 16;
	constexpr int32 PartLamps = 32;
	constexpr int32 PartSpells = 64;
	constexpr int32 PartTurns = 128;
	constexpr int32 PartContact = 256;

	int32 PartsWanted()
	{
		if (AllSwitch.GetValueOnGameThread() == 0) { return 0; }
		int32 Sum = 0;
		auto Ask = [&Sum](TAutoConsoleVariable<int32>& Switch, int32 Part) { if (Switch.GetValueOnGameThread() != 0) { Sum |= Part; } };
		Ask(FogSwitch, PartFog);
		Ask(ShaftSwitch, PartShafts);
		Ask(PatternSwitch, PartPattern);
		Ask(MatterSwitch, PartMatter);
		Ask(GradeSwitch, PartGrade);
		Ask(LampSwitch, PartLamps);
		Ask(SpellSwitch, PartSpells);
		Ask(TurnSwitch, PartTurns);
		Ask(ContactSwitch, PartContact);
		return Sum;
	}

	// For trying things out: Gloam.AirTune.
	struct FAirDials
	{
		float Mist = 0.38f;             // more than this lays grey over the whole picture
		float Shafts = 1.f;
		float Pattern = 1.f;
		float Matter = 1.f;
	};
	FAirDials AirDials;

	// By quality level: small, high, ultra.
	constexpr int32 AirLevels = GloamQuality::Levels;
	constexpr int32 MostShafts[AirLevels] = { 7, 11, 15 };
	constexpr float ShaftSight[AirLevels] = { 2700.f, 3600.f, 4800.f };
	constexpr int32 SpellLights[AirLevels] = { 8, 14, 22 };
	constexpr int32 SpellShadows[AirLevels] = { 2, 6, 12 };
	constexpr int32 NearCount[AirLevels] = { 24, 40, 64 };
	constexpr int32 DeepCount[AirLevels] = { 70, 130, 220 };
	constexpr int32 StormCount[AirLevels] = { 150, 300, 520 };

	constexpr double SheetSize = 420.0;          // the cube is 100 cm wide: large enough to be culled nowhere on the largest floor
	constexpr double ShaftHeight = 1150.0;
	constexpr double BeamHeight = 900.0;         // as in the material
	constexpr float NearBox[2] = { 1500.f, 520.f };     // width and height of the box the particles live in
	constexpr float DeepBox[2] = { 3400.f, 620.f };
	constexpr float StormBox[2] = { 2400.f, 430.f };

	constexpr float TurnTell = 4.f;              // seconds of warning, coming, and going
	constexpr float TurnRise = 5.f;
	constexpr float TurnFade = 6.f;

	// The shapes of M_AirGobo, and how bright each is on average (measured from the same formulas).
	enum EGobo { GoboWater, GoboGrating, GoboFacets, GoboStars, GoboWindows, GoboIce, GoboRipples, GoboFronds };
	constexpr float GoboMean[] = { 0.44f, 0.64f, 0.58f, 0.41f, 0.62f, 0.69f, 0.57f, 0.41f };
	enum EOpening { OpenSky, OpenEye, OpenGrate, OpenPanes, OpenCrack, OpenFan };
	enum EFleck { FleckBokeh, FleckSoft, FleckLeaf, FleckStreak, FleckCrystal };

	struct FAir
	{
		const TCHAR* Name;
		// Mist
		FLinearColor Mist;
		FLinearColor Own;           // light of its own; mostly seen over chasms
		float Thick;
		float Size;                 // cm
		float Low;                  // cm in which it thins out upwards
		float Pace;                 // cm a second
		// What light came through
		EGobo Gobo;
		float Tile;                 // cm
		float Speed;
		float Depth;                // 0 none, 1 full contrast
		// Shafts
		FLinearColor Shaft;
		float Lux;                  // on the floor
		EOpening Opening;
		EOpening Other;
		float Cone;                 // half of it, degrees
		// Lamps
		float Rate;
		float Breath;
		float Wave;
		float Halo;
		// Colour
		float WhiteTemp;
		FVector4 DarkGain;
		FVector4 DarkOffset;
		FVector4 LightGain;
		float Bloom;
		float LocalLight;           // contrast that is left between bright parts
		float LocalDark;
		// What floats
		EFleck NearShape;
		FLinearColor NearTint;
		float NearSize;
		EFleck DeepShape;
		FLinearColor DeepTint;
		float DeepSize;
		float Fall;                 // cm a second; below 0 it sinks
		// Weather
		EFleck StormShape;
		FLinearColor StormTint;
		EGloamMote Blow;
	};

	float DarkLeft(const FAir& Air) { return FMath::Lerp(1.f, Air.LocalDark, 0.25f); }        // dark places stay dark: lifted ones made every region look the same

	const FAir& AirOf(int32 Which)
	{
		static const FAir Rows[] =
		{
			// Drowned Halls: water light on cold stone, amber lamps in it.
			{ TEXT("Halls"), FLinearColor(0.62f, 0.82f, 0.84f), FLinearColor(0.0006f, 0.0040f, 0.0050f), 0.036f, 430.f, 250.f, 16.f,
				GoboWater, 1050.f, 0.85f, 0.62f,
				FLinearColor(0.62f, 0.90f, 1.00f), 4.6f, OpenEye, OpenCrack, 15.f,
				0.9f, 0.10f, 0.05f, 1.5f,
				6420.f, FVector4(0.90, 1.01, 1.07, 1.0), FVector4(-0.0015, 0.0, 0.0025, 0.0), FVector4(1.04, 1.0, 0.94, 1.0), 0.55f, 0.80f, 0.76f,
				FleckBokeh, FLinearColor(0.20f, 0.34f, 0.36f), 9.f, FleckSoft, FLinearColor(0.10f, 0.42f, 0.46f), 7.f, 5.f,
				FleckStreak, FLinearColor(0.34f, 0.44f, 0.42f), EGloamMote::Dust },
			// Kelp Gardens: green water light, broken by fronds that sway.
			{ TEXT("Kelp"), FLinearColor(0.52f, 0.88f, 0.66f), FLinearColor(0.0005f, 0.0052f, 0.0030f), 0.044f, 520.f, 290.f, 20.f,
				GoboFronds, 1250.f, 0.80f, 0.72f,
				FLinearColor(0.78f, 1.00f, 0.66f), 5.2f, OpenSky, OpenCrack, 18.f,
				0.6f, 0.12f, 0.08f, 1.7f,
				6560.f, FVector4(0.88, 1.01, 1.03, 1.0), FVector4(-0.0015, 0.0008, 0.0012, 0.0), FVector4(1.05, 1.02, 0.90, 1.0), 0.60f, 0.80f, 0.74f,
				FleckLeaf, FLinearColor(0.12f, 0.26f, 0.13f), 15.f, FleckSoft, FLinearColor(0.12f, 0.60f, 0.34f), 8.f, 9.f,
				FleckLeaf, FLinearColor(0.30f, 0.46f, 0.20f), EGloamMote::Spore },
			// Boiler Deeps: light through gratings and slow fans. The shadows go blue, so that not everything is orange.
			{ TEXT("Boiler"), FLinearColor(0.86f, 0.78f, 0.72f), FLinearColor(0.0052f, 0.0016f, 0.0005f), 0.038f, 340.f, 300.f, 26.f,
				GoboGrating, 900.f, 1.10f, 0.45f,
				FLinearColor(1.00f, 0.80f, 0.56f), 5.0f, OpenFan, OpenGrate, 16.f,
				0.5f, 0.13f, 0.03f, 1.6f,
				6350.f, FVector4(0.84, 0.98, 1.16, 1.0), FVector4(-0.0025, 0.0, 0.0040, 0.0), FVector4(1.05, 1.0, 0.92, 1.0), 0.58f, 0.74f, 0.76f,
				FleckBokeh, FLinearColor(0.36f, 0.20f, 0.10f), 7.f, FleckSoft, FLinearColor(1.00f, 0.34f, 0.08f), 5.f, 22.f,
				FleckStreak, FLinearColor(0.16f, 0.14f, 0.13f), EGloamMote::Ash },
			// Glass Reef: facets of violet and rose light.
			{ TEXT("Reef"), FLinearColor(0.78f, 0.70f, 0.96f), FLinearColor(0.0024f, 0.0014f, 0.0060f), 0.030f, 480.f, 230.f, 13.f,
				GoboFacets, 980.f, 1.00f, 0.60f,
				FLinearColor(0.98f, 0.78f, 1.00f), 3.4f, OpenCrack, OpenSky, 15.f,
				0.7f, 0.10f, 0.06f, 1.4f,
				6500.f, FVector4(0.94, 0.96, 1.10, 1.0), FVector4(0.0, -0.0008, 0.0030, 0.0), FVector4(1.05, 1.0, 0.97, 1.0), 0.52f, 0.72f, 0.80f,
				FleckCrystal, FLinearColor(0.32f, 0.24f, 0.44f), 8.f, FleckCrystal, FLinearColor(0.50f, 0.32f, 1.00f), 6.f, 7.f,
				FleckStreak, FLinearColor(0.50f, 0.42f, 0.66f), EGloamMote::Glint },
			// Star Vault: thin clear air under a pierced dome.
			{ TEXT("Star"), FLinearColor(0.62f, 0.74f, 1.00f), FLinearColor(0.0008f, 0.0018f, 0.0078f), 0.022f, 640.f, 190.f, 9.f,
				GoboStars, 1150.f, 0.60f, 0.70f,
				FLinearColor(0.88f, 0.94f, 1.00f), 5.4f, OpenEye, OpenPanes, 14.f,
				0.4f, 0.07f, 0.04f, 1.3f,
				6400.f, FVector4(0.88, 0.96, 1.14, 1.0), FVector4(-0.0012, -0.0004, 0.0040, 0.0), FVector4(1.05, 1.01, 0.93, 1.0), 0.60f, 0.78f, 0.74f,
				FleckBokeh, FLinearColor(0.20f, 0.26f, 0.42f), 8.f, FleckSoft, FLinearColor(0.40f, 0.58f, 1.00f), 5.f, 3.f,
				FleckStreak, FLinearColor(0.34f, 0.40f, 0.58f), EGloamMote::Star },
			// Ink Archive: tall windows, warm dust, blue ink in the dark.
			{ TEXT("Ink"), FLinearColor(0.84f, 0.78f, 0.74f), FLinearColor(0.0010f, 0.0010f, 0.0052f), 0.030f, 460.f, 260.f, 10.f,
				GoboWindows, 1400.f, 0.90f, 0.60f,
				FLinearColor(1.00f, 0.86f, 0.62f), 5.0f, OpenPanes, OpenEye, 16.f,
				1.3f, 0.09f, 0.03f, 1.5f,
				6480.f, FVector4(0.90, 0.95, 1.14, 1.0), FVector4(-0.0010, -0.0006, 0.0032, 0.0), FVector4(1.05, 1.01, 0.91, 1.0), 0.52f, 0.78f, 0.75f,
				FleckBokeh, FLinearColor(0.32f, 0.27f, 0.20f), 8.f, FleckSoft, FLinearColor(0.20f, 0.24f, 0.90f), 7.f, -6.f,
				FleckLeaf, FLinearColor(0.56f, 0.50f, 0.40f), EGloamMote::Page },
			// Frosted Pumps: a roof of ice with light moving behind it.
			{ TEXT("Frost"), FLinearColor(0.80f, 0.92f, 1.00f), FLinearColor(0.0010f, 0.0040f, 0.0068f), 0.042f, 380.f, 170.f, 24.f,
				GoboIce, 1200.f, 0.70f, 0.70f,
				FLinearColor(0.80f, 0.95f, 1.00f), 4.0f, OpenGrate, OpenCrack, 16.f,
				0.8f, 0.10f, 0.05f, 1.6f,
				6440.f, FVector4(0.90, 0.99, 1.10, 1.0), FVector4(-0.0012, 0.0, 0.0030, 0.0), FVector4(1.06, 1.0, 0.94, 1.0), 0.54f, 0.72f, 0.80f,
				FleckBokeh, FLinearColor(0.34f, 0.40f, 0.46f), 6.f, FleckCrystal, FLinearColor(0.34f, 0.70f, 1.00f), 5.f, -26.f,
				FleckStreak, FLinearColor(0.70f, 0.78f, 0.86f), EGloamMote::Frost },
			// Bellglass Town: clear air, late sun through shop windows, dust that takes its time.
			{ TEXT("Town"), FLinearColor(0.98f, 0.86f, 0.72f), FLinearColor(0.0022f, 0.0012f, 0.0024f), 0.012f, 620.f, 180.f, 9.f,
				GoboWindows, 1650.f, 0.95f, 0.72f,
				FLinearColor(1.00f, 0.80f, 0.50f), 6.6f, OpenSky, OpenPanes, 19.f,
				0.5f, 0.05f, 0.03f, 1.2f,
				6300.f, FVector4(0.96, 0.94, 1.12, 1.0), FVector4(0.0004, -0.0006, 0.0026, 0.0), FVector4(1.06, 1.01, 0.92, 1.0), 0.50f, 0.82f, 0.80f,
				FleckBokeh, FLinearColor(0.42f, 0.32f, 0.18f), 7.f, FleckSoft, FLinearColor(1.00f, 0.72f, 0.36f), 4.f, 3.f,
				FleckLeaf, FLinearColor(0.58f, 0.46f, 0.32f), EGloamMote::Page },
			// The Sleeper: light that comes through a living wall, and a mist that moves with the breath.
			{ TEXT("Maw"), FLinearColor(1.00f, 0.80f, 0.74f), FLinearColor(0.0056f, 0.0026f, 0.0018f), 0.040f, 520.f, 260.f, 14.f,
				GoboWater, 1700.f, 0.35f, 0.40f,
				FLinearColor(1.00f, 0.80f, 0.60f), 2.4f, OpenCrack, OpenSky, 20.f,
				0.25f, 0.14f, 0.09f, 1.8f,
				6380.f, FVector4(1.02, 0.94, 1.02, 1.0), FVector4(0.0010, -0.0006, 0.0010, 0.0), FVector4(1.05, 1.0, 0.94, 1.0), 0.66f, 0.80f, 0.80f,
				FleckSoft, FLinearColor(0.44f, 0.26f, 0.20f), 10.f, FleckSoft, FLinearColor(1.00f, 0.60f, 0.40f), 6.f, 8.f,
				FleckStreak, FLinearColor(0.56f, 0.40f, 0.36f), EGloamMote::Bubble },
			// The Salt Stair: open sky, hard light, hardly any haze, and sand that runs along the ground.
			{ TEXT("Salt"), FLinearColor(1.00f, 0.98f, 0.92f), FLinearColor(0.0024f, 0.0026f, 0.0030f), 0.010f, 700.f, 110.f, 34.f,
				GoboFronds, 2300.f, 0.95f, 0.30f,
				FLinearColor(1.00f, 0.96f, 0.86f), 2.2f, OpenSky, OpenSky, 24.f,
				0.4f, 0.12f, 0.05f, 1.2f,
				6150.f, FVector4(0.95, 0.98, 1.08, 1.0), FVector4(-0.0004, 0.0, 0.0018, 0.0), FVector4(1.03, 1.01, 0.96, 1.0), 0.46f, 0.84f, 0.82f,
				FleckBokeh, FLinearColor(0.44f, 0.43f, 0.38f), 5.f, FleckCrystal, FLinearColor(0.80f, 0.92f, 1.00f), 4.f, 2.f,
				FleckStreak, FLinearColor(0.84f, 0.82f, 0.74f), EGloamMote::Dust },
			// The Rootwell: a little daylight far above, cold buds, damp air.
			{ TEXT("Root"), FLinearColor(0.80f, 0.88f, 0.70f), FLinearColor(0.0014f, 0.0024f, 0.0014f), 0.040f, 480.f, 240.f, 9.f,
				GoboFronds, 1500.f, 0.80f, 0.50f,
				FLinearColor(0.92f, 1.00f, 0.80f), 4.6f, OpenEye, OpenCrack, 15.f,
				0.4f, 0.09f, 0.05f, 1.7f,
				6420.f, FVector4(0.94, 1.00, 1.02, 1.0), FVector4(-0.0004, 0.0004, 0.0010, 0.0), FVector4(1.05, 1.02, 0.92, 1.0), 0.60f, 0.78f, 0.80f,
				FleckSoft, FLinearColor(0.26f, 0.32f, 0.20f), 8.f, FleckSoft, FLinearColor(0.76f, 1.00f, 0.66f), 6.f, -5.f,
				FleckLeaf, FLinearColor(0.42f, 0.34f, 0.20f), EGloamMote::Spore },
			// The Mooring: moonlight on open water.
			{ TEXT("Mooring"), FLinearColor(0.66f, 0.76f, 0.96f), FLinearColor(0.0004f, 0.0010f, 0.0026f), 0.020f, 620.f, 140.f, 22.f,
				GoboRipples, 1500.f, 0.90f, 0.40f,
				FLinearColor(0.70f, 0.84f, 1.00f), 0.f, OpenSky, OpenSky, 15.f,
				1.1f, 0.10f, 0.05f, 1.4f,
				6480.f, FVector4(0.92, 0.98, 1.08, 1.0), FVector4(-0.0008, 0.0, 0.0024, 0.0), FVector4(1.05, 1.0, 0.92, 1.0), 0.56f, 0.80f, 0.76f,
				FleckBokeh, FLinearColor(0.18f, 0.24f, 0.34f), 7.f, FleckSoft, FLinearColor(0.24f, 0.46f, 0.70f), 5.f, 4.f,
				FleckStreak, FLinearColor(0.34f, 0.40f, 0.50f), EGloamMote::Dust },
		};
		static_assert(UE_ARRAY_COUNT(Rows) == GloamAtlas::OldRegions + 1, "Eleven air profiles and the Mooring");
		if (Which >= GloamCount<EGloamBiome>()) { return Rows[GloamAtlas::OldRegions]; }
		if (Which < GloamAtlas::OldRegions) { return Rows[FMath::Max(0, Which)]; }
		// In a new land shafts fall through the windows of its walls. Spores and ground
		// fog are coloured by what grows there, so they also fit its air during storms.
		static const TArray<FAir> DeepAir = []()
		{
			TArray<FAir> Out;
			Out.Reserve(GloamAtlas::NewRegions);
			for (int32 Id = GloamAtlas::OldRegions; Id < GloamCount<EGloamBiome>(); ++Id)
			{
				const GloamAtlas::FLand& Land = *GloamAtlas::Find(static_cast<EGloamBiome>(Id));
				const FAir& Wall = Rows[GloamIndex(Land.Guest)];
				FAir& Air = Out.Add_GetRef(Rows[GloamIndex(Land.Stone)]);
				Air.Name = Land.Key;
				Air.Mist = FMath::Lerp(Air.Mist, Land.Glow, 0.22f);
				Air.Own = Land.Mist * 0.16f;
				Air.Thick = Land.Weather == EGloamWeather::Fog ? 0.042f : FMath::Lerp(Air.Thick, Wall.Thick, 0.4f);
				Air.Gobo = Wall.Gobo;
				Air.Opening = Wall.Opening;
				Air.Tile = Wall.Tile;
				Air.Speed = Wall.Speed;
				Air.Shaft = FMath::Lerp(Wall.Shaft, Land.Lamp, 0.35f);
				Air.NearTint = FMath::Lerp(Air.NearTint, Land.Lamp * 0.5f, 0.68f);
				Air.DeepTint = Land.Glow * 0.76f;
				Air.DeepShape = Wall.DeepShape;
				Air.StormTint = FMath::Lerp(Wall.StormTint, Land.Glow, 0.3f);
				Air.StormShape = Wall.StormShape;
				Air.Fall = Land.Weather == EGloamWeather::Snow ? -34.f : Wall.Fall;
				if (Land.Weather == EGloamWeather::Snow) { Air.Blow = EGloamMote::Frost; }
				if (Land.Weather == EGloamWeather::Storm) { Air.Blow = EGloamMote::Spark; }
			}
			return Out;
		}();
		return DeepAir[Which - GloamAtlas::OldRegions];
	}

	const TCHAR* TurnName(EGloamAirTurn Which)
	{
		switch (Which)
		{
		case EGloamAirTurn::Current:  return TEXT("current");
		case EGloamAirTurn::Silt:     return TEXT("silt");
		case EGloamAirTurn::LampFail: return TEXT("lamps");
		default:                      return TEXT("none");
		}
	}

	// Sounds that exist already, played low. The one for a warning of danger is not used, because this is none.
	EGloamCue TurnCue(EGloamAirTurn Which, EGloamBiome Biome, float& Pitch)
	{
		const bool bInk = Biome == EGloamBiome::InkArchive;
		const bool bFrost = Biome == EGloamBiome::FrostedPumps;
		switch (Which)
		{
		case EGloamAirTurn::LampFail:
			Pitch = 0.45f;
			return EGloamCue::CoilHum;
		case EGloamAirTurn::Silt:
			Pitch = bInk ? 0.60f : (bFrost ? 0.55f : 0.40f);
			return bInk ? EGloamCue::PageRustle : (bFrost ? EGloamCue::IceCrack : EGloamCue::RiptideSpin);
		default:
			Pitch = bInk ? 0.80f : 0.55f;
			return bInk ? EGloamCue::PageRustle : EGloamCue::RiptideSpin;
		}
	}

	float Ease(float Value)
	{
		const float X = FMath::Clamp(Value, 0.f, 1.f);
		return X * X * (3.f - 2.f * X);
	}

	FLinearColor AsVector(const FVector& Value, float W = 0.f) { return FLinearColor(static_cast<float>(Value.X), static_cast<float>(Value.Y), static_cast<float>(Value.Z), W); }

	TWeakObjectPtr<AGloamAtmosphere> AirNow;
}

// ---------------------------------------------------------------- Coming and going

AGloamAtmosphere::AGloamAtmosphere()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	Base->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Base);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SquareFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Cube = CubeFinder.Object;
	Square = SquareFinder.Object;
}

AGloamAtmosphere* AGloamAtmosphere::Find(const UObject* WorldContext)
{
	AGloamAtmosphere* Air = GloamAirLocal::AirNow.Get();
	return Air && WorldContext && !Air->IsActorBeingDestroyed() && Air->GetWorld() == WorldContext->GetWorld() ? Air : nullptr;
}

void AGloamAtmosphere::Arrive(AGloamFloorBuilder& Builder, const FGloamFloorInfo& Info)
{
	UWorld* World = Builder.GetWorld();
	if (!World) { return; }
	if (AGloamAtmosphere* Old = Find(&Builder))
	{
		if (Old->Facts.Seed == Info.Seed && Old->Facts.Floor == Info.Floor && Old->Facts.Style == Info.Style) { return; }
		Old->Destroy();
	}
	AGloamAtmosphere* Air = World->SpawnActor<AGloamAtmosphere>();
	if (!Air) { return; }
	GloamAirLocal::AirNow = Air;
	Air->Floor = &Builder;
	Air->Facts = Info;
	Air->AddTickPrerequisiteActor(&Builder);     // the builder's lamps flicker first, then we breathe on top of that
	Air->Setup();
	Air->PlanTurns();
}

void AGloamAtmosphere::EndPlay(const EEndPlayReason::Type Reason)
{
	Undo();
	if (GloamAirLocal::AirNow.Get() == this) { GloamAirLocal::AirNow.Reset(); }
	Super::EndPlay(Reason);
}

void AGloamAtmosphere::FDimmer::Send(ULightComponent& Light, float Share)
{
	if (Last < 0.f || !FMath::IsNearlyEqual(Light.Intensity, Last, FMath::Max(0.0005f, Last * 0.0001f))) { Base = Light.Intensity; }
	Last = Base * FMath::Max(0.f, Share);
	Light.SetIntensity(Last);
}

void AGloamAtmosphere::FDimmer::Undo(ULightComponent& Light) const
{
	if (Last >= 0.f && FMath::IsNearlyEqual(Light.Intensity, Last, FMath::Max(0.0005f, Last * 0.0001f))) { Light.SetIntensity(Base); }
}

void AGloamAtmosphere::Setup()
{
	using namespace GloamAirLocal;
	AGloamFloorBuilder* Builder = Floor.Get();
	if (!Builder) { return; }
	Parts = PartsWanted();
	Level = FMath::Clamp(GloamQuality::Level(), 0, AirLevels - 1);
	Region = Facts.IsMooring() ? GloamCount<EGloamBiome>() : GloamIndex(Facts.Biome);

	Fog = Builder->FindComponentByClass<UExponentialHeightFogComponent>();
	Post = Builder->FindComponentByClass<UPostProcessComponent>();
	TArray<UDirectionalLightComponent*> Suns;
	Builder->GetComponents(Suns);
	for (UDirectionalLightComponent* Sun : Suns)
	{
		if (Sun->CastShadows) { Key = Sun; }
		else { Fill = Sun; }
	}

	// The temper of this floor. Always the same dice in the same order, so that switching a part does not change the others.
	Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Facts.Seed), 0xA17u)));
	const FAir& Air = AirOf(Region);
	Thicker = Dice.FRandRange(0.75f, 1.35f);
	Grain = Dice.FRandRange(0.78f, 1.28f);
	Warmer = Dice.FRandRange(-1.f, 1.f);
	GoboSeed = static_cast<float>(Dice.RandRange(0, 40));
	Wind = FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector();
	// Away from the camera or to the side, so that a beam climbs the screen and never stands before the eye.
	SunLean = FRotator(0.f, GloamConst::CameraYaw + Dice.FRandRange(-62.f, 62.f), 0.f).Vector() * Dice.FRandRange(0.30f, 0.55f);
	if (Facts.HasOmen(EGloamOmen::LongNight)) { Thicker *= 1.15f; }
	Clock = GoboNow = Dice.FRandRange(0.f, 60.f);
	if (Parts == 0) { return; }

	if (Has(PartFog)) { SetFog(); }
	SetKey();
	if (Has(PartGrade)) { SetGrade(); }
	if (Has(PartShafts) && Air.Lux > 0.f && !Facts.Below.IsOpenSky()) { SetShafts(); }        // no holes in a roof that is not there
	if (Has(PartMatter | PartTurns)) { SetMatter(); }
	SetLamps();
	if (Has(PartSpells)) { SetSpells(); }
}

void AGloamAtmosphere::Undo()
{
	for (const FLampState& Row : Lamps)
	{
		UPointLightComponent* Lamp = Row.Lamp.Get();
		if (!Lamp) { continue; }
		Row.Dimmer.Undo(*Lamp);
		Lamp->SetVolumetricScatteringIntensity(Row.Haze);
	}
	Lamps.Empty();
	if (UDirectionalLightComponent* Sun = Key.Get())
	{
		KeyDimmer.Undo(*Sun);
		if (bKeySet)
		{
			Sun->SetLightFunctionMaterial(nullptr);
			Sun->SetLightFunctionScale(KeyScaleBefore);
			Sun->SetLightFunctionDisabledBrightness(KeyBefore[2]);
			Sun->SetVolumetricScatteringIntensity(KeyBefore[0]);
			Sun->ContactShadowLength = KeyBefore[1];
			Sun->ContactShadowLengthInWS = bContactBefore;
			Sun->MarkRenderStateDirty();
		}
	}
	if (UDirectionalLightComponent* Sun = Fill.Get()) { FillDimmer.Undo(*Sun); }
	KeyDimmer = FDimmer();
	FillDimmer = FDimmer();
	bKeySet = false;

	if (UExponentialHeightFogComponent* Haze = bFogSet ? Fog.Get() : nullptr)
	{
		Haze->SetVolumetricFogDistance(FogBefore[0]);
		Haze->SetVolumetricFogScatteringDistribution(FogBefore[1]);
		FExponentialHeightFogData Second;
		Second.FogDensity = FogBefore[2];
		Second.FogHeightFalloff = FogBefore[3];
		Second.FogHeightOffset = FogBefore[4];
		Haze->SetSecondFogData(Second);
	}
	bFogSet = false;

	if (UPostProcessComponent* Grade = bGradeSet ? Post.Get() : nullptr)
	{
		// These belong to the builder and may have been tuned since.
		GradeBefore.ColorSaturation = Grade->Settings.ColorSaturation;
		GradeBefore.ColorContrast = Grade->Settings.ColorContrast;
		GradeBefore.ColorGain = Grade->Settings.ColorGain;
		Grade->Settings = GradeBefore;
	}
	bGradeSet = false;

	for (UActorComponent* Part : Made)
	{
		if (IsValid(Part)) { Part->DestroyComponent(); }
	}
	Made.Empty();
	Bank = nullptr;
	StormSheet = nullptr;
	ShaftLights.Empty();
	SpellLamps.Empty();
	ShaftSkins.Empty();
	MatterSkins.Empty();
	BankSkin = KeySkin = BeamSkin = nullptr;
	Shafts.Empty();
	Flashes.Empty();
	Glare = 0.f;
}

// ---------------------------------------------------------------- Parts

UMaterialInstanceDynamic* AGloamAtmosphere::Skin(const TCHAR* Name)
{
	const FString Package = FString(TEXT("/Game/Fx/")) + Name;
	if (!FPackageName::DoesPackageExist(Package)) { return nullptr; }
	UMaterialInterface* Master = LoadObject<UMaterialInterface>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
	return Master ? UMaterialInstanceDynamic::Create(Master, this) : nullptr;
}

void AGloamAtmosphere::Quiet(UPrimitiveComponent& Part) const
{
	Part.SetMobility(EComponentMobility::Movable);
	Part.SetupAttachment(Base);
	Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part.SetGenerateOverlapEvents(false);
	Part.SetCanEverAffectNavigation(false);
	Part.SetCastShadow(false);
	Part.bReceivesDecals = false;
	Part.bAffectDynamicIndirectLighting = false;
	Part.bAffectDistanceFieldLighting = false;
	Part.bVisibleInRayTracing = false;
}

void AGloamAtmosphere::Track(UActorComponent* Part)
{
	Part->RegisterComponent();
	Made.Add(Part);
}

UInstancedStaticMeshComponent* AGloamAtmosphere::MakeSheet(UStaticMesh* Mesh, UMaterialInstanceDynamic* Look, const TArray<FTransform>& Places, const TArray<float>& Numbers)
{
	if (!Mesh || !Look || Places.Num() == 0) { return nullptr; }
	UInstancedStaticMeshComponent* Sheet = NewObject<UInstancedStaticMeshComponent>(this);
	Quiet(*Sheet);
	Sheet->SetTranslucentSortPriority(-13);       // over the water at -20, under every mark, spell, light on loot and warning (RankOf in GloamFx.cpp)
	Sheet->SetNumCustomDataFloats(Numbers.Num() / Places.Num());
	Sheet->SetStaticMesh(Mesh);
	Sheet->SetMaterial(0, Look);
	Track(Sheet);
	Sheet->AddInstances(Places, false, false, false);
	Sheet->SetCustomData(0, Places.Num() - 1, TConstArrayView<float>(Numbers), true);
	return Sheet;
}

void AGloamAtmosphere::SetFog()
{
	using namespace GloamAirLocal;
	const FAir& Air = AirOf(Region);
	UExponentialHeightFogComponent* Haze = Fog.Get();
	if (Haze)
	{
		bFogSet = true;
		FogBefore[0] = Haze->VolumetricFogDistance;
		FogBefore[1] = Haze->VolumetricFogScatteringDistribution;
		FogBefore[2] = Haze->SecondFogData.FogDensity;
		FogBefore[3] = Haze->SecondFogData.FogHeightFalloff;
		FogBefore[4] = Haze->SecondFogData.FogHeightOffset;
		// The camera sees no farther than 25 metres, so the slices of the fog may lie closer together.
		Haze->SetVolumetricFogDistance(4200.f);
		Haze->SetVolumetricFogScatteringDistribution(0.32f);
	}
	BankSkin = Cube ? Skin(TEXT("M_AirBank")) : nullptr;
	if (!BankSkin)
	{
		// Without the material: a second fog that lies flat on the floor.
		if (Haze)
		{
			FExponentialHeightFogData Second;
			Second.FogDensity = 0.03f * Thicker;
			Second.FogHeightFalloff = 1.2f;
			Second.FogHeightOffset = -20.f;
			Haze->SetSecondFogData(Second);
		}
		return;
	}
	BankSkin->SetScalarParameterValue(TEXT("Size"), Air.Size * Grain);
	BankSkin->SetScalarParameterValue(TEXT("Low"), Air.Low);
	BankSkin->SetScalarParameterValue(TEXT("Detail"), static_cast<float>(Level));
	BankSkin->SetScalarParameterValue(TEXT("Clear"), 620.f);
	BankSkin->SetVectorParameterValue(TEXT("Own"), Air.Own * (3.f / FMath::Max(Air.Thick, 0.01f)));
	Bank = NewObject<UStaticMeshComponent>(this);
	Quiet(*Bank);
	Bank->SetStaticMesh(Cube);
	Bank->SetMaterial(0, BankSkin);
	Bank->SetRelativeScale3D(FVector(38.0, 38.0, 10.0));      // from 300 cm below the floor to 700 above
	Bank->SetRelativeLocation(FVector(0.0, 0.0, 200.0));
	Track(Bank);
}

void AGloamAtmosphere::SetKey()
{
	using namespace GloamAirLocal;
	UDirectionalLightComponent* Sun = Key.Get();
	KeyGain = 1.f;
	if (!Sun || !Has(PartPattern | PartShafts | PartContact)) { return; }
	const FAir& Air = AirOf(Region);
	bKeySet = true;
	KeyBefore[0] = Sun->VolumetricScatteringIntensity;
	KeyBefore[1] = Sun->ContactShadowLength;
	KeyBefore[2] = Sun->DisabledBrightness;
	KeyScaleBefore = Sun->LightFunctionScale;
	bContactBefore = Sun->ContactShadowLengthInWS;

	KeySkin = Has(PartPattern) ? Skin(TEXT("M_AirGobo")) : nullptr;
	if (KeySkin)
	{
		// Under open sky it is the shade of clouds that goes over the floor: long soft bands, wide apart and slow.
		const bool bClouds = Facts.Below.IsOpenSky();
		const EGobo Pattern = bClouds ? GoboRipples : Air.Gobo;
		float Deep = (bClouds ? GloamSky::CloudDepth : Air.Depth) * AirDials.Pattern;
		if (Facts.HasOmen(EGloamOmen::FloodedFloor)) { Deep += 0.12f; }
		Deep = FMath::Clamp(Deep, 0.f, 0.85f);
		KeySkin->SetScalarParameterValue(TEXT("Kind"), static_cast<float>(Pattern));
		KeySkin->SetScalarParameterValue(TEXT("Open"), static_cast<float>(OpenSky));
		KeySkin->SetScalarParameterValue(TEXT("Depth"), Deep);
		KeySkin->SetScalarParameterValue(TEXT("Seed"), GoboSeed);
		// The floor stays as bright as it was on average, and what is lit is brighter.
		const float Mean = 1.f - Deep * (1.f - GoboMean[Pattern]);
		KeyGain = FMath::Min(1.15f / Mean, 1.9f);
		Sun->SetLightFunctionScale(FVector((bClouds ? GloamSky::CloudTile : Air.Tile) * Grain));
		Sun->SetLightFunctionDisabledBrightness(Mean);
		Sun->SetLightFunctionMaterial(KeySkin);
	}
	if (Has(PartShafts)) { Sun->SetVolumetricScatteringIntensity(KeyBefore[0] * 1.15f); }
	if (Has(PartContact))
	{
		Sun->ContactShadowLength = 20.f;                  // cm
		Sun->ContactShadowLengthInWS = true;
		Sun->MarkRenderStateDirty();
	}
}

void AGloamAtmosphere::SetGrade()
{
	using namespace GloamAirLocal;
	UPostProcessComponent* Grade = Post.Get();
	if (!Grade) { return; }
	const FAir& Air = AirOf(Region);
	bGradeSet = true;
	GradeBefore = Grade->Settings;
	FPostProcessSettings& Look = Grade->Settings;
	Look.bOverride_WhiteTemp = true;
	Look.WhiteTemp = Air.WhiteTemp + 120.f * Warmer;
	Look.bOverride_ColorGainShadows = true;
	Look.ColorGainShadows = Air.DarkGain;
	Look.bOverride_ColorOffsetShadows = true;
	Look.ColorOffsetShadows = Air.DarkOffset;
	Look.bOverride_ColorGainHighlights = true;
	Look.ColorGainHighlights = Air.LightGain;
	Look.bOverride_BloomIntensity = true;
	Look.BloomIntensity = Air.Bloom;
	// Bright and dark parts of one picture are brought closer together, so a lamp keeps its shape and so does a corner.
	Look.bOverride_LocalExposureHighlightContrastScale = true;
	Look.LocalExposureHighlightContrastScale = FMath::Lerp(1.f, Air.LocalLight, 0.6f);
	Look.bOverride_LocalExposureShadowContrastScale = true;
	Look.LocalExposureShadowContrastScale = DarkLeft(Air);
	Look.bOverride_LocalExposureDetailStrength = true;
	Look.LocalExposureDetailStrength = 1.06f;
}

void AGloamAtmosphere::SetShafts()
{
	using namespace GloamAirLocal;
	AGloamFloorBuilder* Builder = Floor.Get();
	if (!Builder) { return; }
	const FAir& Air = AirOf(Region);

	// Only in the middle of what everybody can see: a beam over a shut room would give it away.
	auto IsSecret = [Builder](const FIntPoint& Cell)
	{
		for (int32 Index = 0; Index < Builder->NumNooks(); ++Index) { if (Builder->NookPlan(Index).Holds(Cell)) { return true; } }
		return false;
	};
	TArray<FIntPoint> Cells;
	int32 Rooms = 0;
	for (int32 Index = 0; Index < Facts.Cells.Num(); ++Index)
	{
		if (Facts.Cells[Index] != EGloamCell::Room) { continue; }
		++Rooms;
		const FIntPoint Cell(Index % Facts.Width, Index / Facts.Width);
		if (Facts.IsOpen(Cell + FIntPoint(1, 0)) && Facts.IsOpen(Cell + FIntPoint(-1, 0)) && Facts.IsOpen(Cell + FIntPoint(0, 1))
			&& Facts.IsOpen(Cell + FIntPoint(0, -1)) && !IsSecret(Cell)) { Cells.Add(Cell); }
	}
	for (int32 Index = Cells.Num() - 1; Index > 0; --Index) { Cells.Swap(Index, Dice.RandRange(0, Index)); }

	// Narrow lights that shine on something already have their own place.
	TArray<FVector> Lit;
	TArray<USpotLightComponent*> Spots;
	Builder->GetComponents(Spots);
	for (const USpotLightComponent* Spot : Spots)
	{
		const FVector From = Spot->GetComponentLocation();
		const FVector Way = Spot->GetForwardVector();
		if (Spot->OuterConeAngle < 24.f && Way.Z < -0.2) { Lit.Add(From - Way * (From.Z / Way.Z)); }
	}

	const int32 Wanted = FMath::Clamp(Rooms / 26, 2, MostShafts[Level]);
	TArray<FVector> Feet;
	for (const FIntPoint& Cell : Cells)
	{
		if (Feet.Num() >= Wanted) { break; }
		const FVector At = Facts.CellToWorld(Cell) + FVector(Dice.FRandRange(-90.f, 90.f), Dice.FRandRange(-90.f, 90.f), 0.0);
		auto IsFar = [&At](const TArray<FVector>& Others, double Gap)
		{
			for (const FVector& Other : Others) { if (FVector::DistSquared2D(Other, At) < FMath::Square(Gap)) { return false; } }
			return true;
		};
		if (IsFar(Feet, 1350.0) && IsFar(Builder->LampSpots(), 430.0) && IsFar(Lit, 700.0)) { Feet.Add(At); }
	}
	if (Feet.Num() == 0) { return; }

	// Three kinds of opening for a floor, each one small picture that all its lights share.
	const EOpening Kinds[3] = { Air.Opening, Air.Other, Dice.FRand() < 0.5f ? OpenCrack : OpenEye };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UMaterialInstanceDynamic* Look = Skin(TEXT("M_AirGobo"));
		if (!Look) { break; }
		Look->SetScalarParameterValue(TEXT("Kind"), static_cast<float>(Air.Gobo == GoboWindows || Air.Gobo == GoboGrating ? GoboWater : Air.Gobo));
		Look->SetScalarParameterValue(TEXT("Open"), static_cast<float>(Kinds[Index]));
		Look->SetScalarParameterValue(TEXT("Depth"), Has(PartPattern) ? (Air.Gobo == GoboWindows || Air.Gobo == GoboGrating ? 0.18f : 0.45f) : 0.f);
		Look->SetScalarParameterValue(TEXT("Seed"), GoboSeed + 3.f + Index);
		ShaftSkins.Add(Look);
	}

	const float Power = AirDials.Shafts * (Facts.Event == EGloamEvent::Lampfail ? 1.3f : 1.f) * (Facts.HasOmen(EGloamOmen::LongNight) ? 0.7f : 1.f);
	const FVector ToEye = -FRotator(GloamConst::CameraPitch, GloamConst::CameraYaw, 0.f).Vector();
	TArray<FTransform> Places;
	TArray<float> Numbers;
	for (const FVector& Foot : Feet)
	{
		const FVector Lean = SunLean.RotateAngleAxis(Dice.FRandRange(-10.f, 10.f), FVector::UpVector);
		const FVector Way = (Lean + FVector::UpVector).GetSafeNormal();
		const FVector From = Foot + Way * (ShaftHeight / Way.Z);
		const double Far = FVector::Dist(From, Foot);
		const float Cone = Air.Cone * Dice.FRandRange(0.8f, 1.25f);
		const FLinearColor Colour = FMath::Lerp(Air.Shaft, FLinearColor(1.f, 0.92f, 0.80f), Dice.FRandRange(0.f, 0.22f));

		FShaft& Row = Shafts.AddDefaulted_GetRef();
		Row.Foot = Foot;
		Row.Candela = Air.Lux * Dice.FRandRange(0.8f, 1.2f) * Power * static_cast<float>(FMath::Square(Far * 0.01));
		Row.Phase = Dice.FRandRange(0.f, 40.f);

		USpotLightComponent* Light = NewObject<USpotLightComponent>(this);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(Base);
		FRotator Aim = (-Way).Rotation();
		Aim.Roll = Dice.FRandRange(-40.f, 40.f);
		Light->SetRelativeLocationAndRotation(From, Aim);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Row.Candela);
		Light->SetLightColor(Colour);
		Light->SetAttenuationRadius(static_cast<float>(Far) + 700.f);
		Light->SetOuterConeAngle(Cone);
		Light->SetInnerConeAngle(Cone * 0.9f);
		Light->SetSourceRadius(12.f);
		Light->SetCastShadows(true);
		Light->SetVolumetricScatteringIntensity(3.f);
		Light->SetMaxDrawDistance(ShaftSight[Level]);
		Light->SetMaxDistanceFadeRange(600.f);
		if (ShaftSkins.Num() > 0) { Light->SetLightFunctionMaterial(ShaftSkins[(Shafts.Num() - 1) % ShaftSkins.Num()]); }
		Track(Light);
		ShaftLights.Add(Light);

		const double Long = BeamHeight / Way.Z;
		const double Wide = 2.1 * Far * FMath::Tan(FMath::DegreesToRadians(double(Cone)));
		Places.Add(FTransform(FRotationMatrix::MakeFromXZ(Way, ToEye).ToQuat(), Foot + Way * (Long * 0.5), FVector(Long * 0.01, Wide * 0.01, 1.0)));
		Numbers.Append({ Colour.R, Colour.G, Colour.B, Dice.FRand() });
	}
	BeamSkin = Skin(TEXT("M_AirBeam"));
	MakeSheet(Square, BeamSkin, Places, Numbers);
}

void AGloamAtmosphere::SetMatter()
{
	using namespace GloamAirLocal;
	const FAir& Air = AirOf(Region);
	MatterSkins.SetNum(3);
	// Its own dice, so that the number of shafts does not matter here.
	FRandomStream Roll(static_cast<int32>(HashCombine(static_cast<uint32>(Facts.Seed), 0xF1Eu)));
	auto Layer = [&](int32 Index, int32 Count, const float (&Room)[2], float Low, float Size, EFleck Shape, const FLinearColor& Tint, float Cover, float Body, float Clear, float Stretch)
	{
		UMaterialInstanceDynamic* Look = Cube && Count > 0 ? Skin(TEXT("M_AirMatter")) : nullptr;
		if (!Look) { return static_cast<UInstancedStaticMeshComponent*>(nullptr); }
		Look->SetVectorParameterValue(TEXT("Box"), FLinearColor(Room[0], Room[1], Low, Size));
		Look->SetVectorParameterValue(TEXT("Tint"), Tint);
		Look->SetVectorParameterValue(TEXT("Wind"), AsVector(Wind, Stretch));
		Look->SetScalarParameterValue(TEXT("Shape"), static_cast<float>(Shape));
		Look->SetScalarParameterValue(TEXT("Cover"), Cover);
		Look->SetScalarParameterValue(TEXT("Body"), Body);
		Look->SetScalarParameterValue(TEXT("Clear"), Clear);
		Look->SetScalarParameterValue(TEXT("Share"), Index == 2 ? 0.f : 1.f);
		TArray<FTransform> Places;
		Places.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector(SheetSize)), Count);
		TArray<float> Numbers;
		for (int32 One = 0; One < Count * 4; ++One) { Numbers.Add(Roll.FRand()); }
		MatterSkins[Index] = Look;
		return MakeSheet(Cube, Look, Places, Numbers);
	};
	const float Many = FMath::Clamp(AirDials.Matter, 0.f, 4.f);
	if (Has(PartMatter))
	{
		// Near the eye and out of focus, but never between the eye and the hero. Then far below, over the chasms.
		Layer(0, FMath::RoundToInt32(NearCount[Level] * Many), NearBox, 420.f, Air.NearSize, Air.NearShape, Air.NearTint, 0.16f, 0.5f, 210.f, 0.f);
		Layer(1, FMath::RoundToInt32(DeepCount[Level] * Many), DeepBox, -700.f, Air.DeepSize, Air.DeepShape, Air.DeepTint * 0.8f, 0.55f, 0.2f, 0.f, 0.f);
	}
	if (Has(PartTurns))
	{
		const bool bLeaf = Air.StormShape == FleckLeaf;
		StormSheet = Layer(2, FMath::RoundToInt32(StormCount[Level] * (bLeaf ? 0.4f : 1.f) * Many), StormBox, 8.f, bLeaf ? 10.f : 4.f, Air.StormShape,
			Air.StormTint * 0.8f, 0.62f, 0.7f, 95.f, bLeaf ? 0.4f : 5.f);
		if (StormSheet) { StormSheet->SetVisibility(false); }
	}
}

void AGloamAtmosphere::SetLamps()
{
	using namespace GloamAirLocal;
	AGloamFloorBuilder* Builder = Floor.Get();
	if (!Builder || !Has(PartLamps | PartTurns)) { return; }
	TArray<UPointLightComponent*> Found;
	Builder->GetComponents(Found);
	const FAir& Air = AirOf(Region);
	for (UPointLightComponent* Lamp : Found)
	{
		FLampState& Row = Lamps.AddDefaulted_GetRef();
		Row.Lamp = Lamp;
		Row.bSpot = Lamp->IsA<USpotLightComponent>();                      // the main light of a room, which only fails with the others
		Row.Phase = Dice.FRandRange(0.f, 100.f);
		Row.Haze = Lamp->VolumetricScatteringIntensity;
		if (Has(PartLamps) && !Row.bSpot) { Lamp->SetVolumetricScatteringIntensity(Row.Haze * Air.Halo); }
	}
}

void AGloamAtmosphere::SetSpells()
{
	using namespace GloamAirLocal;
	for (int32 Index = 0; Index < SpellLights[Level]; ++Index)
	{
		UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetupAttachment(Base);
		Lamp->SetIntensityUnits(ELightUnits::Candelas);
		Lamp->SetIntensity(0.f);
		Lamp->SetSourceRadius(14.f);
		Lamp->SetCastShadows(Index < SpellShadows[Level]);
		Lamp->SetVolumetricScatteringIntensity(1.1f);                      // more would leave a trail in the fog, which remembers a few frames
		Lamp->SetVisibility(false);
		Track(Lamp);
		SpellLamps.Add(Lamp);
	}
	Flashes.SetNum(SpellLamps.Num());
}

// ---------------------------------------------------------------- Light from spells

bool AGloamAtmosphere::SpellLight(const UObject* WorldContext, const FVector& At, const FLinearColor& Colour, float Radius, float Peak, float Seconds)
{
	AGloamAtmosphere* Air = Find(WorldContext);
	return Air && Air->AddSpell(At, Colour, Radius, Peak, Seconds);
}

bool AGloamAtmosphere::AddSpell(const FVector& At, const FLinearColor& Colour, float Radius, float Peak, float Seconds)
{
	if (!Has(GloamAirLocal::PartSpells) || SpellLamps.Num() == 0) { return false; }
	auto Now = [this](int32 Index)
	{
		const FSpellFlash& Row = Flashes[Index];
		return Row.Life > 0.f && SpellLamps[Index] ? SpellLamps[Index]->Intensity : 0.f;
	};
	// The more light there was a moment ago, the less a new one adds. A fast staff must not make the screen blink.
	const float Strength = Peak * 1.6f / (1.f + Glare / 150.f);
	Glare += Peak;

	int32 Best = INDEX_NONE;
	bool bSame = false;
	for (int32 Index = 0; Index < Flashes.Num() && !bSame; ++Index)
	{
		if (Flashes[Index].Life > 0.f && Flashes[Index].Age < 0.14f && FVector::DistSquared(Flashes[Index].At, At) < FMath::Square(170.0))
		{
			Best = Index;
			bSame = true;
		}
	}
	if (!bSame)
	{
		// Large ones take the lights with shadows, which come first; small ones begin at the other end.
		float BestNow = TNumericLimits<float>::Max();
		const bool bLarge = Peak >= 18.f;
		for (int32 Step = 0; Step < Flashes.Num(); ++Step)
		{
			const int32 Index = bLarge ? Step : Flashes.Num() - 1 - Step;
			const float Light = Now(Index);
			if (Light < BestNow)
			{
				BestNow = Light;
				Best = Index;
			}
		}
		if (Best == INDEX_NONE || BestNow > Strength) { return true; }
	}
	UPointLightComponent* Lamp = SpellLamps[Best];
	if (!Lamp) { return true; }
	FSpellFlash& Row = Flashes[Best];
	Row.From = bSame ? Now(Best) : 0.f;
	Row.Peak = bSame ? FMath::Max(Row.Peak, Strength) : Strength;
	Row.Life = FMath::Max(bSame ? Row.Life : 0.f, FMath::Max(Seconds, 0.12f) * 1.5f);
	Row.Colour = bSame ? FMath::Lerp(Row.Colour, Colour, 0.5f) : Colour;
	Row.Age = 0.f;
	Row.At = At;
	Lamp->SetWorldLocation(At);
	Lamp->SetAttenuationRadius(FMath::Max(bSame ? Lamp->AttenuationRadius : 0.f, Radius * 1.35f));
	Lamp->SetIntensity(Row.From);
	Lamp->SetVisibility(true);
	return true;
}

void AGloamAtmosphere::TickSpells(float DeltaTime)
{
	constexpr float Rise = 0.045f;
	Glare *= FMath::Exp(-2.6f * DeltaTime);
	for (int32 Index = 0; Index < Flashes.Num(); ++Index)
	{
		FSpellFlash& Row = Flashes[Index];
		UPointLightComponent* Lamp = SpellLamps[Index];
		if (Row.Life <= 0.f || !Lamp) { continue; }
		Row.Age += DeltaTime;
		const float Left = 1.f - FMath::Clamp((Row.Age - Rise) / Row.Life, 0.f, 1.f);
		if (Left <= 0.f)
		{
			Row.Life = 0.f;
			Lamp->SetIntensity(0.f);
			Lamp->SetVisibility(false);
			continue;
		}
		Lamp->SetIntensity(FMath::Lerp(Row.From, Row.Peak, GloamAirLocal::Ease(Row.Age / Rise)) * FMath::Pow(Left, 1.9f));
		// Nearly white at first, then its own colour.
		Lamp->SetLightColor(FMath::Lerp(Row.Colour, FLinearColor::White, 0.45f * FMath::Clamp(1.f - Row.Age / 0.16f, 0.f, 1.f)));
	}
}

// ---------------------------------------------------------------- Weather

void AGloamAtmosphere::PlanTurns()
{
	Coming.Empty();
	FRandomStream Roll(static_cast<int32>(HashCombine(static_cast<uint32>(Facts.Seed), 0x7E4u)));
	NextTurn = Roll.FRandRange(40.f, 90.f);
	if (Facts.bBossFloor || Facts.Below.IsOpenSky()) { return; }           // open sky has weather of its own: World/GloamSky
	if (Facts.IsMooring())
	{
		Coming.Add(EGloamAirTurn::Current);                                // only a wind from the water
		return;
	}
	TArray<EGloamAirTurn> Bag = { EGloamAirTurn::Current, EGloamAirTurn::Silt };
	if (Facts.Event != EGloamEvent::Lampfail && !Facts.HasOmen(EGloamOmen::LongNight)) { Bag.Add(EGloamAirTurn::LampFail); }
	const int32 Count = FMath::Min(Roll.RandRange(1, 3), Bag.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 Pick = Roll.RandRange(0, Bag.Num() - 1);
		Coming.Add(Bag[Pick]);
		Bag.RemoveAtSwap(Pick);
	}
}

bool AGloamAtmosphere::StartTurn(EGloamAirTurn Which)
{
	using namespace GloamAirLocal;
	if (Which == EGloamAirTurn::None)
	{
		if (Turn != EGloamAirTurn::None) { TurnEbb = FMath::Min(TurnEbb, TurnClock); }
		return true;
	}
	if (!Has(PartTurns) || Turn != EGloamAirTurn::None) { return false; }
	Turn = Which;
	++TurnsSeen;
	TurnClock = 0.f;
	TurnEbb = TurnTell + TurnRise + Dice.FRandRange(14.f, 26.f);
	NextGust = 0.f;
	NextSound = 5.f;
	bTurnTold = false;
	Wind = FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector();
	TurnFrom = Middle - Wind * 1000.0;
	if (MatterSkins.IsValidIndex(2) && MatterSkins[2])
	{
		MatterSkins[2]->SetVectorParameterValue(TEXT("Wind"), AsVector(Wind, AirOf(Region).StormShape == FleckLeaf ? 0.4f : 5.f));
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		float Pitch = 1.f;
		const EGloamCue Sound = TurnCue(Turn, Facts.Biome, Pitch);
		Fx->Cue(Sound, Middle - Wind * 700.0 + FVector(0.0, 0.0, 200.0), Pitch);
	}
	return true;
}

float AGloamAtmosphere::TurnPower() const
{
	using namespace GloamAirLocal;
	return Turn == EGloamAirTurn::None ? 0.f : Ease((TurnClock - TurnTell) / TurnRise) * (1.f - Ease((TurnClock - TurnEbb) / TurnFade));
}

void AGloamAtmosphere::TickTurn(float DeltaTime, const FVector& Focus)
{
	using namespace GloamAirLocal;
	const AGloamGameMode* Game = AGloamGameMode::Get(this);
	const bool bBoss = Game && Game->GetBoss() != nullptr;
	if (Turn == EGloamAirTurn::None)
	{
		if (!Has(PartTurns) || Coming.Num() == 0 || !Game || !Game->IsFloorReady()) { return; }
		NextTurn -= DeltaTime;
		if (NextTurn > 0.f) { return; }
		// Never on top of a hard fight.
		if (bBoss || Game->GetDanger() > 0.55f) { NextTurn = 6.f; return; }
		StartTurn(Coming.Pop());
		return;
	}
	TurnClock += DeltaTime;
	if (bBoss) { TurnEbb = FMath::Min(TurnEbb, TurnClock); }
	const float Power = TurnPower();
	UGloamFx* Fx = UGloamFx::Get(this);

	NextGust -= DeltaTime;
	if (Fx && Turn != EGloamAirTurn::LampFail && NextGust <= 0.f && TurnClock < TurnEbb + 1.f)
	{
		// A first few flakes tell what comes.
		NextGust = FMath::Lerp(0.9f, 0.4f, Power);
		const FVector Aside = FVector::CrossProduct(Wind, FVector::UpVector);
		const FVector At = Focus - Wind * 850.0 + Aside * FMath::FRandRange(-750.f, 750.f) + FVector(0.0, 0.0, FMath::FRandRange(50.f, 260.f));
		Fx->Motes(AirOf(Region).Blow, At, Wind, 3 + FMath::RoundToInt32(7.f * Power), FMath::Lerp(260.f, 560.f, Power), 0.14f, 0.9f);
	}
	NextSound -= DeltaTime;
	if (Fx && NextSound <= 0.f && TurnClock < TurnEbb)
	{
		NextSound = FMath::FRandRange(5.f, 8.f);
		float Pitch = 1.f;
		const EGloamCue Sound = TurnCue(Turn, Facts.Biome, Pitch);
		Fx->Cue(Sound, Focus - Wind.RotateAngleAxis(FMath::FRandRange(-60.f, 60.f), FVector::UpVector) * 1100.0, Pitch * FMath::FRandRange(0.85f, 1.05f));
	}
	if (Fx && Turn == EGloamAirTurn::LampFail && !bTurnTold && TurnClock > TurnEbb + 1.f)
	{
		bTurnTold = true;
		Fx->Cue(EGloamCue::LampLit, Focus + Wind * 500.0, 0.85f);
	}
	if (TurnClock > TurnEbb + TurnFade)
	{
		Turn = EGloamAirTurn::None;
		NextTurn = Dice.FRandRange(60.f, 130.f);
	}
}

float AGloamAtmosphere::LampTurn(const FVector& At, float Phase) const
{
	using namespace GloamAirLocal;
	if (Turn == EGloamAirTurn::None) { return 1.f; }
	// All of it is announced by two slow dips of the lamps.
	const float Tell = TurnClock < TurnTell ? 0.20f * FMath::Square(FMath::Sin(TurnClock * UE_PI * 2.f / TurnTell)) : 0.f;
	const float Power = TurnPower();
	if (Turn == EGloamAirTurn::Current)
	{
		const float Along = static_cast<float>((At - TurnFrom) | Wind) / 420.f;
		return 1.f - Tell - Power * (0.24f + 0.20f * FMath::Sin(TurnClock * 2.4f - Along));
	}
	if (Turn == EGloamAirTurn::Silt) { return 1.f - Tell - 0.35f * Power; }
	// They go out one after another, away from one place, and come back the same way.
	const float Wait = FMath::Min(static_cast<float>(FVector::Dist2D(At, TurnFrom)) / 700.f, 3.2f) + 0.8f * FMath::Frac(Phase);
	const float Gone = Ease((TurnClock - TurnTell - Wait) / 1.3f) * (1.f - Ease((TurnClock - TurnEbb - Wait) / 1.3f));
	return (1.f - Tell) * FMath::Lerp(1.f, 0.07f + 0.04f * FMath::Sin(TurnClock * 1.1f + Phase), Gone);
}

// ---------------------------------------------------------------- Every frame

void AGloamAtmosphere::TickLamps(const FVector& Focus)
{
	using namespace GloamAirLocal;
	if (Lamps.Num() == 0) { return; }
	const FAir& Air = AirOf(Region);
	const float Breath = Has(PartLamps) ? Air.Breath : 0.f;
	const float Wave = Has(PartLamps) ? Air.Wave : 0.f;
	for (FLampState& Row : Lamps)
	{
		UPointLightComponent* Lamp = Row.Lamp.Get();
		if (!Lamp) { continue; }
		const FVector At = Lamp->GetComponentLocation();
		if (FVector::DistSquared2D(At, Focus) > FMath::Square(3000.0)) { continue; }       // the camera sees about 12 metres to each side
		if (Row.bSpot)
		{
			Row.Dimmer.Send(*Lamp, FMath::Lerp(1.f, LampTurn(At, Row.Phase), 0.7f));
			continue;
		}
		const float Own = Breath * FMath::PerlinNoise1D(Clock * Air.Rate + Row.Phase) + 0.4f * Breath * FMath::Sin(Clock * Air.Rate * 1.3f + Row.Phase);
		const float Passing = Wave * FMath::Sin(Clock * 0.8f - static_cast<float>(At | Wind) / 520.f);
		Row.Dimmer.Send(*Lamp, (1.f + Own + Passing) * LampTurn(At, Row.Phase));
	}
}

void AGloamAtmosphere::SendSkins(const FVector& Focus, const FVector& Eye)
{
	using namespace GloamAirLocal;
	static const FName NowName(TEXT("Now"));
	static const FName FocusName(TEXT("Focus"));
	static const FName DriftName(TEXT("Drift"));
	static const FName EyeName(TEXT("Eye"));
	static const FName ShareName(TEXT("Share"));
	const FAir& Air = AirOf(Region);
	const float Power = TurnPower();
	const float Silt = Turn == EGloamAirTurn::Silt ? Power : 0.f;
	const float Gust = Turn == EGloamAirTurn::Current ? Power : 0.f;
	const float Dark = Turn == EGloamAirTurn::LampFail ? Power : 0.f;
	const FLinearColor Here = AsVector(Focus);

	if (BankSkin && Bank)
	{
		Bank->SetRelativeLocation(FVector(Focus.X, Focus.Y, 200.0));
		BankSkin->SetVectorParameterValue(FocusName, Here);
		BankSkin->SetVectorParameterValue(TEXT("Shift"), AsVector(-Drift));
		BankSkin->SetVectorParameterValue(TEXT("Tint"), FMath::Lerp(Air.Mist, Air.StormTint, 0.75f * Silt));
		BankSkin->SetScalarParameterValue(TEXT("Thick"), Air.Thick * Thicker * AirDials.Mist * (1.f - 0.6f * Dark) + 0.034f * Silt + 0.008f * Gust);     // weather is not thinned with the rest
		BankSkin->SetScalarParameterValue(TEXT("Storm"), FMath::Max(0.8f * Silt, 0.35f * Gust));
		BankSkin->SetScalarParameterValue(TEXT("Gap"), FMath::Lerp(0.45f, 0.28f, Silt));
	}
	if (KeySkin) { KeySkin->SetScalarParameterValue(NowName, GoboNow); }
	for (UMaterialInstanceDynamic* Look : ShaftSkins)
	{
		if (!Look) { continue; }
		Look->SetScalarParameterValue(NowName, GoboNow);
		Look->SetScalarParameterValue(TEXT("Turn"), FanTurn);
	}
	if (BeamSkin)
	{
		// Dust makes a beam, so it is seen best in a storm.
		BeamSkin->SetScalarParameterValue(NowName, Clock);
		BeamSkin->SetScalarParameterValue(TEXT("Glow"), 0.15f * AirDials.Shafts * (1.f + 0.7f * Silt + 0.35f * Dark + 0.2f * Gust));
	}
	for (int32 Index = 0; Index < MatterSkins.Num(); ++Index)
	{
		UMaterialInstanceDynamic* Look = MatterSkins[Index];
		if (!Look || (Index == 2 && !StormSheet)) { continue; }
		const float Share = Index == 2 ? FMath::Max(Silt, 0.55f * Gust) : 1.f;
		if (Index == 2)
		{
			StormSheet->SetVisibility(Share > 0.01f);
			if (Share <= 0.01f) { continue; }
			Look->SetScalarParameterValue(ShareName, Share);
		}
		// Only what is left after whole boxes counts; large numbers would make the motion jump.
		const float* Room = Index == 0 ? NearBox : (Index == 1 ? DeepBox : StormBox);
		const double Faster = Index == 0 ? 0.7 : (Index == 1 ? 0.5 : 3.2);
		const double Climb = Index == 2 ? 0.0 : double(Clock) * Air.Fall * (Index == 0 ? 1.6 : 1.0);
		Look->SetScalarParameterValue(NowName, Clock);
		Look->SetVectorParameterValue(FocusName, Here);
		Look->SetVectorParameterValue(EyeName, AsVector(Eye));
		Look->SetVectorParameterValue(DriftName, FLinearColor(static_cast<float>(FMath::Fmod(Drift.X * Faster, double(Room[0]))),
			static_cast<float>(FMath::Fmod(Drift.Y * Faster, double(Room[0]))), static_cast<float>(FMath::Fmod(Climb, double(Room[1])))));
	}

	for (int32 Index = 0; Index < Shafts.Num() && Index < ShaftLights.Num(); ++Index)
	{
		if (!ShaftLights[Index]) { continue; }
		const FShaft& Row = Shafts[Index];
		// As if something large and slow passed high above.
		const float Slow = 0.90f + 0.10f * FMath::Sin(Clock * 0.32f + Row.Phase);
		ShaftLights[Index]->SetIntensity(Row.Candela * Slow * (1.f - 0.40f * Silt + 0.60f * Dark));
	}
	if (UDirectionalLightComponent* Sun = Has(PartPattern | PartTurns) ? Key.Get() : nullptr)
	{
		KeyDimmer.Send(*Sun, KeyGain * (1.f - 0.35f * Silt - 0.45f * Dark) * (1.f + 0.04f * FMath::Sin(Clock * 0.21f)));
	}
	// When the lamps are out, the light from the camera's side grows a little: a foe stays a shape.
	if (UDirectionalLightComponent* Sun = Has(PartTurns) ? Fill.Get() : nullptr) { FillDimmer.Send(*Sun, 1.f + 0.10f * Dark - 0.05f * Silt); }

	if (UPostProcessComponent* Grade = bGradeSet ? Post.Get() : nullptr)
	{
		Grade->Settings.WhiteTemp = Air.WhiteTemp + 120.f * Warmer - 700.f * Dark + 350.f * Silt;
		Grade->Settings.AutoExposureBias = GradeBefore.AutoExposureBias - 0.45f * Dark - 0.15f * Silt;
		Grade->Settings.BloomIntensity = Air.Bloom * (1.f + 0.15f * Dark);
		Grade->Settings.LocalExposureShadowContrastScale = DarkLeft(Air) - 0.08f * Dark;
	}
}

void AGloamAtmosphere::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamAirLocal;
	if (!Floor.IsValid()) { return; }
	if (Parts != PartsWanted() || Level != FMath::Clamp(GloamQuality::Level(), 0, AirLevels - 1))
	{
		Undo();
		Setup();
		if (!Has(PartTurns)) { Turn = EGloamAirTurn::None; }
	}
	if (Parts == 0) { return; }

	const FAir& Air = AirOf(Region);
	const float Power = TurnPower();
	const float Rush = Turn == EGloamAirTurn::Current ? 9.f * Power : (Turn == EGloamAirTurn::Silt ? 6.f * Power : 0.f);
	Clock += DeltaTime;
	GoboNow += DeltaTime * (Facts.Below.IsOpenSky() ? GloamSky::CloudSpeed : Air.Speed) * (1.f + 0.09f * Rush);
	FanTurn = FMath::Frac(FanTurn + DeltaTime * 0.07f);                    // one turn in fourteen seconds
	Drift += Wind * (DeltaTime * Air.Pace * (1.f + Rush));
	TickSpells(DeltaTime);

	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero) { return; }
	FVector Goal = Hero->GetActorLocation();
	Goal.Z = 0.0;
	if (!bPlaced || FVector::DistSquared2D(Goal, Middle) > FMath::Square(900.0)) { Middle = Goal; bPlaced = true; }
	else { Middle = FMath::VInterpTo(Middle, Goal, DeltaTime, 6.f); }

	FVector Eye = Middle - FRotator(GloamConst::CameraPitch, GloamConst::CameraYaw, 0.f).Vector() * 1500.0;
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (Player && Player->PlayerCameraManager) { Eye = Player->PlayerCameraManager->GetCameraLocation(); }

	TickTurn(DeltaTime, Middle);
	TickLamps(Middle);
	SendSkins(Middle, Eye);
}

// ---------------------------------------------------------------- For the console and the tours

FString AGloamAtmosphere::Report() const
{
	FString Next;
	for (int32 Index = Coming.Num() - 1; Index >= 0; --Index) { Next += FString::Printf(TEXT(" %s"), GloamAirLocal::TurnName(Coming[Index])); }
	int32 Busy = 0;
	for (const FSpellFlash& Row : Flashes) { Busy += Row.Life > 0.f ? 1 : 0; }
	return FString::Printf(TEXT("Air %s: parts %d, level %d, mist %.2f grain %.2f warm %.2f, bank %d pattern %d beams %d shafts %d lamps %d, spell lights %d of %d, weather %s %.2f at %.1f s, had %d, to come in %.0f s:%s"),
		GloamAirLocal::AirOf(Region).Name, Parts, Level, Thicker, Grain, Warmer, Bank ? 1 : 0, KeySkin ? 1 : 0, BeamSkin ? 1 : 0, Shafts.Num(), Lamps.Num(),
		Busy, Flashes.Num(), GloamAirLocal::TurnName(Turn), TurnPower(), TurnClock, TurnsSeen, NextTurn, Next.IsEmpty() ? TEXT(" none") : *Next);
}

namespace GloamAirLocal
{
	void RunAirReport(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamAtmosphere* Air = AGloamAtmosphere::Find(World);
		UE_LOG(LogGloam, Display, TEXT("%s"), Air ? *Air->Report() : TEXT("There is no air yet: no floor stands"));
	}

	void RunAirTurn(const TArray<FString>& Args, UWorld* World)
	{
		AGloamAtmosphere* Air = AGloamAtmosphere::Find(World);
		if (!Air) { return; }
		EGloamAirTurn Which = EGloamAirTurn::None;
		for (int32 Index = 0; Index < static_cast<int32>(EGloamAirTurn::Count) && Args.Num() > 0; ++Index)
		{
			if (Args[0].Equals(TurnName(static_cast<EGloamAirTurn>(Index)), ESearchCase::IgnoreCase)) { Which = static_cast<EGloamAirTurn>(Index); }
		}
		const bool bDone = Air->StartTurn(Which);
		UE_LOG(LogGloam, Display, TEXT("Weather %s: %s"), TurnName(Which), bDone ? TEXT("yes") : TEXT("no, one is on already or the part is off"));
	}

	// Takes effect with the next floor, or when a part is switched off and on again, except for mist and beams.
	void RunAirTune(const TArray<FString>& Args, UWorld* World)
	{
		auto Read = [&Args](int32 Index, float& Out) { if (Args.IsValidIndex(Index)) { Out = FMath::Clamp(FCString::Atof(*Args[Index]), 0.f, 5.f); } };
		Read(0, AirDials.Mist);
		Read(1, AirDials.Shafts);
		Read(2, AirDials.Pattern);
		Read(3, AirDials.Matter);
		UE_LOG(LogGloam, Display, TEXT("Air: mist %.2f, shafts %.2f, pattern %.2f, matter %.2f"), AirDials.Mist, AirDials.Shafts, AirDials.Pattern, AirDials.Matter);
	}

	FAutoConsoleCommandWithWorldAndArgs AirReportCommand(TEXT("Gloam.AirReport"), TEXT("What the air of this floor is made of, and the weather to come"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunAirReport));
	FAutoConsoleCommandWithWorldAndArgs AirTurnCommand(TEXT("Gloam.AirTurn"), TEXT("Start weather: Gloam.AirTurn current|silt|lamps, nothing ends it"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunAirTurn));
	FAutoConsoleCommandWithWorldAndArgs AirTuneCommand(TEXT("Gloam.AirTune"), TEXT("Try other strengths: Gloam.AirTune <mist> <shafts> <pattern> <matter>, 1 is normal"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunAirTune));
}
