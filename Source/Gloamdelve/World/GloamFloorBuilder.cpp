#include "GloamFloorBuilder.h"
#include "Rules/GloamAtlas.h"
#include "World/GloamArchitecture.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamArrival.h"
#include "GloamAtmosphere.h"
#include "GloamCity.h"
#include "GloamDebris.h"
#include "GloamFlowGrid.h"
#include "GloamGroundSkin.h"
#include "Rules/GloamHdStone.h"
#include "World/GloamSky.h"
#include "Rules/GloamQuality.h"
#include "World/GloamWaters.h"
#include "GloamLandmark.h"
#include "GloamLayoutCuts.h"
#include "GloamFloorState.h"
#include "GloamMooring.h"
#include "GloamPractice.h"
#include "GloamRoomLight.h"
#include "GloamSleeper.h"
#include "GloamWatches.h"
#include "GloamWizard.h"
#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace GloamFloorBuilderLocal
{
	constexpr float HalfCell = GloamConst::CellSize * 0.5f;
	constexpr float WallOut = 20.f;             // walls stand outside the cell, so rooms keep their full width
	constexpr float BlockHeight = 330.f;        // low walls block as high as tall ones
	constexpr float WellHeight = 60.f;          // rims of wells, chasms and causeways can be shot over, but not walked over
	constexpr float GateDrop = 312.f;
	constexpr float WaterDepth = -95.f;         // under causeways and in chasms
	constexpr int32 MaxLamps = 76;              // with shadows; only those near the camera are drawn
	constexpr int32 MaxGlow = 40;               // small ones without
	constexpr float TallFrom = 170.f;           // anything higher may hide the hero
	constexpr float ViewSlope = 1.28f;          // tangent of the camera pitch

	// For Gloam.Arrive.Report, one for each EStage.
	const ANSICHAR* const StageNames[] = { "build: ground", "build: walls", "build: corners", "build: gate", "build: nooks", "build: chasms", "build: a room", "build: the rest",
		"build: landmark", "build: lights", "build: a sort of piece", "build: air", "build: done" };

	struct FLook
	{
		const TCHAR* Set;           // name of the mesh set, empty for the halls
		FLinearColor Mist;          // fog colour
		FColor Haze;                // tint of the lit fog
		float Density;
		FLinearColor Lamp;
		FLinearColor LampB;         // every third lamp
		float Candela;
		FLinearColor Glow;          // growth, crystals, furnaces
		FLinearColor Deep;          // light that comes up from chasms
		FLinearColor Fill;
		float FillLux;
		FLinearColor Key;
		float KeyLux;
		FVector4 Saturation;
		FVector4 Contrast;
		FVector4 Gain;
		float Bias;                 // exposure
		float GrowthShare;
		EGloamSurface Floor;
		EGloamSurface Alt;
		EGloamSurface Path;
		float GlowPower = 1.f;
	};

	const FLook& LookOf(EGloamBiome Biome)
	{
		static const FLook Looks[] =
		{
			// Drowned Halls: amber lamps against cold blue.
			{ TEXT(""), FLinearColor(0.006f, 0.030f, 0.032f), FColor(170, 205, 200), 0.034f,
				FLinearColor(1.00f, 0.58f, 0.22f), FLinearColor(1.00f, 0.66f, 0.32f), 80.f, FLinearColor(0.05f, 0.75f, 0.62f), FLinearColor(0.04f, 0.40f, 0.48f),
				FLinearColor(0.45f, 0.72f, 0.85f), 2.3f, FLinearColor(0.70f, 0.84f, 1.00f), 1.7f,
				FVector4(1.08, 1.08, 1.08, 1.0), FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.02, 1.0, 1.0, 1.0), 0.95f, 0.8f,
				EGloamSurface::Stone, EGloamSurface::Silt, EGloamSurface::Metal },
			// Kelp Gardens: soft light through water. The growth is green by itself, so the lamps are pale and every third one is warm.
			{ TEXT("Kelp"), FLinearColor(0.004f, 0.040f, 0.026f), FColor(150, 215, 185), 0.044f,
				FLinearColor(0.74f, 1.00f, 0.80f), FLinearColor(1.00f, 0.76f, 0.42f), 74.f, FLinearColor(0.10f, 0.85f, 0.50f), FLinearColor(0.03f, 0.50f, 0.40f),
				FLinearColor(0.50f, 0.74f, 0.78f), 2.3f, FLinearColor(0.88f, 1.00f, 0.88f), 2.1f,
				FVector4(0.92, 0.92, 0.92, 1.0), FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.01, 1.0, 1.0, 1.0), 1.0f, 1.5f,
				EGloamSurface::Stone, EGloamSurface::Kelp, EGloamSurface::Stone },
			// Boiler Deeps: furnaces and hard shadows. The floor stays grey under a cool fill, so that coral warnings stand out on it.
			{ TEXT("Boiler"), FLinearColor(0.019f, 0.012f, 0.010f), FColor(208, 190, 180), 0.034f,
				FLinearColor(1.00f, 0.54f, 0.27f), FLinearColor(1.00f, 0.72f, 0.46f), 72.f, FLinearColor(1.00f, 0.34f, 0.08f), FLinearColor(1.00f, 0.24f, 0.05f),
				FLinearColor(0.52f, 0.62f, 0.82f), 2.9f, FLinearColor(0.96f, 0.88f, 0.80f), 2.0f,
				FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.08, 1.08, 1.08, 1.0), FVector4(1.03, 1.0, 0.97, 1.0), 0.95f, 0.8f,
				EGloamSurface::Metal, EGloamSurface::Metal, EGloamSurface::Metal },
			// Glass Reef: pale ground, so little exposure and little sun; the crystals and the cyan and pink lamps do the work.
			{ TEXT("Reef"), FLinearColor(0.022f, 0.014f, 0.042f), FColor(200, 185, 225), 0.036f,
				FLinearColor(0.42f, 0.78f, 1.00f), FLinearColor(1.00f, 0.44f, 0.80f), 82.f, FLinearColor(0.62f, 0.30f, 1.00f), FLinearColor(0.20f, 0.34f, 0.95f),
				FLinearColor(0.56f, 0.56f, 0.95f), 1.5f, FLinearColor(0.90f, 0.82f, 1.00f), 1.2f,
				FVector4(1.14, 1.14, 1.14, 1.0), FVector4(1.08, 1.08, 1.08, 1.0), FVector4(1.0, 0.99, 1.03, 1.0), 0.50f, 1.3f,
				EGloamSurface::Stone, EGloamSurface::Glass, EGloamSurface::Stone, 2.2f },
			// Star Vault: deep blue, a hard white key.
			{ TEXT("Star"), FLinearColor(0.004f, 0.010f, 0.040f), FColor(160, 185, 230), 0.026f,
				FLinearColor(0.84f, 0.92f, 1.00f), FLinearColor(1.00f, 0.80f, 0.48f), 80.f, FLinearColor(0.34f, 0.56f, 1.00f), FLinearColor(0.10f, 0.20f, 0.80f),
				FLinearColor(0.44f, 0.58f, 1.00f), 2.9f, FLinearColor(0.86f, 0.93f, 1.00f), 2.7f,
				FVector4(1.06, 1.06, 1.06, 1.0), FVector4(1.06, 1.06, 1.06, 1.0), FVector4(0.99, 1.0, 1.04, 1.0), 1.15f, 0.7f,
				EGloamSurface::Stone, EGloamSurface::Metal, EGloamSurface::Stone },
			// Ink Archive: reading lamps on brown wood, and a blue that comes out of the ink.
			{ TEXT("Ink"), FLinearColor(0.014f, 0.012f, 0.022f), FColor(214, 200, 188), 0.030f,
				FLinearColor(1.00f, 0.74f, 0.42f), FLinearColor(0.60f, 0.66f, 1.00f), 76.f, FLinearColor(0.32f, 0.38f, 1.00f), FLinearColor(0.12f, 0.12f, 0.46f),
				FLinearColor(0.54f, 0.60f, 0.84f), 2.1f, FLinearColor(1.00f, 0.92f, 0.78f), 1.9f,
				FVector4(1.03, 1.03, 1.03, 1.0), FVector4(1.07, 1.07, 1.07, 1.0), FVector4(1.02, 1.0, 0.98, 1.0), 0.88f, 0.5f,
				EGloamSurface::Wood, EGloamSurface::Paper, EGloamSurface::Wood },
			// Frosted Pumps: white-blue lamps, one warm one in three, and steam that hangs low.
			{ TEXT("Frost"), FLinearColor(0.010f, 0.030f, 0.046f), FColor(188, 214, 234), 0.040f,
				FLinearColor(0.66f, 0.88f, 1.00f), FLinearColor(1.00f, 0.60f, 0.28f), 70.f, FLinearColor(0.35f, 0.80f, 1.00f), FLinearColor(0.10f, 0.45f, 0.78f),
				FLinearColor(0.52f, 0.74f, 1.00f), 2.1f, FLinearColor(0.86f, 0.95f, 1.00f), 1.9f,
				FVector4(1.07, 1.07, 1.07, 1.0), FVector4(1.06, 1.06, 1.06, 1.0), FVector4(0.98, 1.0, 1.04, 1.0), 0.76f, 0.9f,
				EGloamSurface::Metal, EGloamSurface::Ice, EGloamSurface::Metal, 1.3f },
			// Bellglass Town: a low warm sun and plum shade; the sun does more than the lamps.
			{ TEXT("Town"), FLinearColor(0.030f, 0.020f, 0.034f), FColor(226, 204, 196), 0.014f,
				FLinearColor(1.00f, 0.72f, 0.36f), FLinearColor(0.45f, 0.85f, 0.80f), 62.f, FLinearColor(1.00f, 0.62f, 0.25f), FLinearColor(0.20f, 0.30f, 0.62f),
				FLinearColor(0.46f, 0.46f, 0.80f), 2.2f, FLinearColor(1.00f, 0.78f, 0.50f), 3.6f,
				FVector4(1.06, 1.06, 1.06, 1.0), FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.02, 1.0, 0.99, 1.0), 0.65f, 0.3f,
				EGloamSurface::Stone, EGloamSurface::Stone, EGloamSurface::Stone },
			// The Sleeper: honey light from inside the walls, hardly any sun.
			{ TEXT("Maw"), FLinearColor(0.026f, 0.012f, 0.020f), FColor(226, 190, 188), 0.036f,
				FLinearColor(1.00f, 0.70f, 0.38f), FLinearColor(1.00f, 0.56f, 0.52f), 78.f, FLinearColor(1.00f, 0.66f, 0.34f), FLinearColor(0.62f, 0.34f, 0.14f),
				FLinearColor(0.66f, 0.50f, 0.72f), 2.3f, FLinearColor(1.00f, 0.86f, 0.80f), 1.2f,
				FVector4(1.10, 1.10, 1.10, 1.0), FVector4(1.04, 1.04, 1.04, 1.0), FVector4(1.03, 0.99, 1.0, 1.0), 1.00f, 0.7f,
				EGloamSurface::Flesh, EGloamSurface::Flesh, EGloamSurface::Wood },
			// The Salt Stair: a white sun from one side and blue shade. The ground is pale, so there is little exposure.
			{ TEXT("Salt"), FLinearColor(0.040f, 0.044f, 0.050f), FColor(232, 232, 226), 0.012f,
				FLinearColor(1.00f, 0.80f, 0.50f), FLinearColor(1.00f, 0.66f, 0.34f), 54.f, FLinearColor(0.60f, 0.86f, 0.92f), FLinearColor(0.30f, 0.52f, 0.62f),
				FLinearColor(0.50f, 0.64f, 0.92f), 2.0f, FLinearColor(1.00f, 0.96f, 0.88f), 4.6f,
				FVector4(1.00, 1.00, 1.00, 1.0), FVector4(1.08, 1.08, 1.08, 1.0), FVector4(1.0, 1.0, 1.0, 1.0), 0.45f, 0.3f,
				EGloamSurface::Salt, EGloamSurface::Salt, EGloamSurface::Wood },
			// The Rootwell: earth brown and dark; warm lamps for people, cold buds for what grows.
			{ TEXT("Root"), FLinearColor(0.014f, 0.016f, 0.012f), FColor(196, 206, 180), 0.036f,
				FLinearColor(1.00f, 0.66f, 0.34f), FLinearColor(0.78f, 1.00f, 0.74f), 76.f, FLinearColor(0.70f, 0.95f, 0.62f), FLinearColor(0.16f, 0.34f, 0.22f),
				FLinearColor(0.52f, 0.62f, 0.66f), 2.2f, FLinearColor(0.96f, 0.96f, 0.80f), 1.7f,
				FVector4(1.06, 1.06, 1.06, 1.0), FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.02, 1.01, 0.97, 1.0), 0.98f, 0.8f,
				EGloamSurface::Silt, EGloamSurface::Water, EGloamSurface::Wood },
		};
		static_assert(UE_ARRAY_COUNT(Looks) == GloamAtlas::OldRegions, "One material kit per coast");
		if (GloamAtlas::IsDeep(Biome))
		{
			// The tile kit owns exposure and footsteps. Contrast the walls against it with a
			// separate light for tall objects, reflected colour under bridges, and a second sun.
			static const TArray<FLook> Atlas = []()
			{
				TArray<FLook> Out;
				Out.Reserve(GloamAtlas::NewRegions);
				for (int32 Id = GloamAtlas::OldRegions; Id < GloamCount<EGloamBiome>(); ++Id)
				{
					const GloamAtlas::FLand& Land = *GloamAtlas::Find(static_cast<EGloamBiome>(Id));
					FLook& Look = Out.Add_GetRef(Looks[GloamIndex(Land.Stone)]);
					const FLook& Other = Looks[GloamIndex(Land.Guest)];
					Look.Lamp = Land.Lamp;
					Look.LampB = Land.Glow;
					Look.Glow = FMath::Lerp(Land.Glow, Other.Glow, 0.15f);
					Look.Deep = FMath::Lerp(Land.Glow, Land.Mist, 0.52f);
					Look.Fill = FMath::Lerp(Other.Fill, Land.Glow, 0.22f);
					Look.Key = FMath::Lerp(Look.Key, Land.Lamp, 0.24f);
					Look.Mist = Land.Mist;
					Look.Haze = FMath::Lerp(Other.Glow, FLinearColor::White, 0.56f).ToFColorSRGB();
					Look.GrowthShare = FMath::Lerp(Look.GrowthShare, Other.GrowthShare, 0.4f);
					Look.Density = Land.Weather == EGloamWeather::Fog ? 0.042f : FMath::Lerp(Look.Density, Other.Density, 0.30f);
				}
				return Out;
			}();
			return Atlas[GloamIndex(Biome) - GloamAtlas::OldRegions];
		}
		return Looks[FMath::Clamp(GloamIndex(Biome), 0, GloamAtlas::OldRegions - 1)];
	}

	// The Mooring: a clear night over black water, with moonlight and small warm lamps.
	const FLook& LookNow(EGloamBiome Biome, bool bHome)
	{
		static const FLook Home = { TEXT("Moor"), FLinearColor(0.007f, 0.016f, 0.032f), FColor(170, 190, 224), 0.016f,
			FLinearColor(1.00f, 0.62f, 0.28f), FLinearColor(1.00f, 0.74f, 0.42f), 60.f, FLinearColor(1.00f, 0.55f, 0.20f), FLinearColor(0.05f, 0.22f, 0.40f),
			FLinearColor(0.38f, 0.54f, 0.95f), 2.1f, FLinearColor(0.64f, 0.78f, 1.00f), 2.4f,
			FVector4(1.08, 1.08, 1.08, 1.0), FVector4(1.05, 1.05, 1.05, 1.0), FVector4(1.0, 1.0, 1.02, 1.0), 1.05f, 0.f,
			EGloamSurface::Wood, EGloamSurface::Wood, EGloamSurface::Wood };
		return bHome ? Home : LookOf(Biome);
	}

	template <typename T>
	void Shuffle(TArray<T>& List, FRandomStream& Dice)
	{
		for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, Dice.RandRange(0, Index)); }
	}

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	// Yaw that turns a piece standing on that side of a cell to look back into the cell.
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };

	FVector Flat(const FIntPoint& Way) { return FVector(Way.X, Way.Y, 0.0); }

	// A near-side buttress continues down to a lower pier in open water. A
	// decorated corner must not identify a secret or borrow a neighbour's bay.
	float Cutwater(const FGloamLayout& Layout, FIntPoint Cell, FIntPoint Way, TSet<FIntPoint>& Built)
	{
		const FIntPoint Next(-Way.Y, -Way.X);
		const FIntPoint First = Cell + Way;
		const FIntPoint Last = First + Way;
		const FIntPoint Bay[] = { First, Last, First + Next, Last + Next };
		for (FIntPoint C : Bay)
		{
			if (Layout.At(C) != EGloamCell::Void || Built.Contains(C) || Layout.Vault.Holds(C)) { return 0.f; }
			for (const FGloamNook& Nook : Layout.Secrets)
			{
				if (Nook.Holds(C)) { return 0.f; }
			}
		}
		for (FIntPoint C : Bay) { Built.Add(C); }
		// Use a separate hash. Turning up graphics must leave the floor roll intact.
		const uint32 Roll = HashCombine(GetTypeHash(Layout.Seed), GetTypeHash(First));
		return 258.f + 76.f * static_cast<float>(Roll % 4u);
	}
}

AGloamFloorBuilder::AGloamFloorBuilder()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Square(TEXT("/Engine/BasicShapes/Plane.Plane"));
	WaterSquare = Square.Object;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	Base->SetMobility(EComponentMobility::Static);
	SetRootComponent(Base);

	Fog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("Fog"));
	Fog->SetupAttachment(Base);
	Fog->SetMobility(EComponentMobility::Movable);
	Fog->SetFogDensity(0.035f);
	Fog->SetFogHeightFalloff(0.35f);
	Fog->SetVolumetricFog(true);
	Fog->SetVolumetricFogExtinctionScale(1.2f);
	Fog->SetVolumetricFogDistance(5000.f);

	Post = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Post"));
	Post->SetupAttachment(Base);
	Post->bUnbound = true;
	FPostProcessSettings& Look = Post->Settings;
	// The same lowest and highest value locks the exposure, so dark rooms stay dark.
	Look.bOverride_AutoExposureMinBrightness = true;
	Look.AutoExposureMinBrightness = 0.5f;
	Look.bOverride_AutoExposureMaxBrightness = true;
	Look.AutoExposureMaxBrightness = 0.5f;
	Look.bOverride_AutoExposureBias = true;
	Look.AutoExposureBias = 0.95f;
	Look.bOverride_BloomIntensity = true;
	Look.BloomIntensity = 0.6f;
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = 0.28f;
	Look.bOverride_MotionBlurAmount = true;
	Look.MotionBlurAmount = 0.f;
	Look.bOverride_bMegaLights = true;
	Look.bMegaLights = true;
	Look.bOverride_ColorSaturation = true;
	Look.bOverride_ColorContrast = true;
	Look.bOverride_ColorGain = true;
	// Lifts only the darkest tones, so that a foe in a corner is still a shape.
	Look.bOverride_ColorGammaShadows = true;
	Look.ColorGammaShadows = FVector4(1.08, 1.08, 1.08, 1.0);

	// A faint cold light from the camera side, so shapes never vanish between two lanterns.
	FillLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Fill"));
	FillLight->SetupAttachment(Base);
	FillLight->SetMobility(EComponentMobility::Movable);
	FillLight->SetRelativeRotation(FRotator(-58.f, 20.f, 0.f));
	FillLight->SetIntensity(2.2f);
	FillLight->SetLightColor(FLinearColor(0.45f, 0.72f, 0.85f));
	FillLight->SetCastShadows(false);
	FillLight->SetVolumetricScatteringIntensity(0.f);

	// The key comes over the low walls, casts the shadows that ground things, and makes the shafts in the fog.
	KeyLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Key"));
	KeyLight->SetupAttachment(Base);
	KeyLight->SetMobility(EComponentMobility::Movable);
	KeyLight->SetRelativeRotation(FRotator(-47.f, 104.f, 0.f));
	KeyLight->SetIntensity(1.7f);
	KeyLight->SetCastShadows(true);
	KeyLight->SetLightSourceAngle(2.f);
	KeyLight->SetDynamicShadowDistanceMovableLight(7000.f);
	KeyLight->SetVolumetricScatteringIntensity(1.f);
	KeyLight->SetForwardShadingPriority(1);     // two of them, and translucent things can only use one
}

// ---------------------------------------------------------------- Light

void AGloamFloorBuilder::SetLook(EGloamBiome Which)
{
	Biome = Which;
	const GloamFloorBuilderLocal::FLook& Look = GloamFloorBuilderLocal::LookNow(Which, bHome);
	Fog->SetFogInscatteringColor(Look.Mist);
	Fog->SetVolumetricFogAlbedo(Look.Haze);
	Fog->SetFogDensity(Look.Density);
	FillLight->SetLightColor(Look.Fill);
	KeyLight->SetLightColor(Look.Key);
	Post->Settings.ColorSaturation = Look.Saturation;
	Post->Settings.ColorContrast = Look.Contrast;
	Post->Settings.ColorGain = Look.Gain;
	Post->Settings.AutoExposureBias = Look.Bias + TuneBias;
	GloamState::Tone(Facts, *Fog, *Post, *FillLight, *KeyLight);      // the state of the region, on top of its look
	GloamSky::Tone(bHome, *Fog, *Post, *FillLight, *KeyLight);        // and daylight on top of both
	if (bHome) { GloamWatches::ToneHome(*Fog, *Post, *FillLight, *KeyLight); }        // hour and weather over the rafts
	SendLamps();
}

void AGloamFloorBuilder::Tune(float InFill, float InKey, float InLamp, float InBias)
{
	TuneFill = InFill;
	TuneKey = InKey;
	TuneLamp = InLamp;
	TuneBias = InBias;
	SetLook(Biome);
}

void AGloamFloorBuilder::SetRoomLight(float Scale)
{
	RoomLight = Scale;
	SendLamps();
}

void AGloamFloorBuilder::Dim(float Scale, float Seconds)
{
	DimScale = FMath::Clamp(Scale, 0.f, 1.25f);          // a little above 1: the lamps flare when the Sleeper breathes in
	DimLeft = FMath::Max(0.f, Seconds);
}

void AGloamFloorBuilder::SendLamps()
{
	const GloamFloorBuilderLocal::FLook& Look = GloamFloorBuilderLocal::LookNow(Biome, bHome);
	const float Share = RoomLight * DimNow * HourLight * GloamState::LampShare(Facts);
	const UGloamRoomLight* Trial = RoomLights;
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		if (Lamps[Index]) { Lamps[Index]->SetIntensity(LampStrength[Index] * Share * TuneLamp * (Trial ? Trial->LampShare(LampStrength[Index]) : 1.f)); }
	}
	if (RoomLights) { RoomLights->Send(Share * TuneLamp); }
	// The two suns dim less, or nothing could be seen at all.
	const float Soft = bHome ? 1.f : FMath::Lerp(0.45f, 1.f, Share);
	const FVector2f Suns = bHome ? GloamWatches::HomeSuns() : FVector2f(1.f, 1.f);
	FillLight->SetIntensity(Look.FillLux * Soft * Suns.X * TuneFill * (Trial ? Trial->FillShare() : 1.f));
	KeyLight->SetIntensity(Look.KeyLux * Soft * Suns.Y * TuneKey * (Trial ? Trial->KeyShare() : 1.f));
	GloamSky::Suns(bHome, Soft, TuneFill, TuneKey, *FillLight, *KeyLight);
}

int32 AGloamFloorBuilder::AddLamp(const FVector& At, const FLinearColor& Colour, float Candela, float Radius, bool bShadow)
{
	if (!Plan.Levels.IsFlat()) { Candela *= GloamLevels::Air(Plan.Levels.AirAt(Facts.WorldToCell(At))).LightShare; }
	UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetupAttachment(Base);
	Lamp->SetRelativeLocation(At);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(Candela * RoomLight * TuneLamp);
	Lamp->SetLightColor(GloamState::LampColour(Facts, Colour));
	Lamp->SetAttenuationRadius(Radius);
	Lamp->SetSourceRadius(8.f);
	Lamp->SetCastShadows(bShadow);
	Lamp->SetVolumetricScatteringIntensity(bShadow ? 1.3f : 0.6f);
	Lamp->SetMaxDrawDistance(bShadow ? 4800.f : 3600.f);
	Lamp->SetMaxDistanceFadeRange(800.f);
	if (Nooks.IsValidIndex(PlaceNook))
	{
		Lamp->SetVisibility(false);
		Nooks[PlaceNook].Hidden.Add(Lamp);
	}
	Lamp->RegisterComponent();
	Pieces.Add(Lamp);
	Lamps.Add(Lamp);
	LampStrength.Add(Candela);
	return Lamps.Num() - 1;
}

// ---------------------------------------------------------------- Building

void AGloamFloorBuilder::Clear()
{
	for (const TObjectPtr<USceneComponent>& Piece : Pieces)
	{
		if (Piece) { Piece->DestroyComponent(); }
	}
	Pieces.Empty();
	Lamps.Empty();
	LampStrength.Empty();
	Flames.Empty();
	AtlasWicks.Reset();
	AtlasLamp = NAME_None;
	AtlasBeat = 0.f;
	Batches.Empty();
	TallThings.Empty();
	Nooks.Empty();
	Breaks.Empty();
	Ground.Empty();
	Wet.Empty();
	Laid.Empty();
	GroundSets.Empty();
	if (Skin) { Skin->Clear(); }
	if (RoomLights) { RoomLights->Clear(); }
	Taken.Empty();
	KeepOpen.Empty();
	GateSeat = nullptr;
	GateBlock = nullptr;
	bGateShut = false;
	RoomLight = 1.f;
	DimScale = DimNow = 1.f;
	HourLight = 1.f;
	TideBefore.Empty();
	DimLeft = 0.f;
	Plan = FGloamLayout();
	SetPlan = FGloamSetPlan();
	Recipes.Reset();
	PieceWorks.Reset();
	Sight = FGloamSightWork();
	bHome = false;
	Facts = FGloamFloorInfo();
	FloorBox = FBox(ForceInit);
	Stage = EStage::Done;
	NextRoom = NextBatch = 0;
	PlaceNook = INDEX_NONE;
	GlowLights = 0;
}

void AGloamFloorBuilder::Begin(const FGloamLayout& Layout, const FGloamFloorInfo& Info, bool bWithVault)
{
	Clear();
	const bool bVault = bWithVault && Layout.Vault.IsValid();
	Plan = GloamLayouts::OpenAll(Layout, bVault);
	Facts = Info;
	Facts.Cells = Plan.Cells;
	for (const FGloamNook& Secret : Layout.Secrets) { Nooks.AddDefaulted_GetRef().Plan = Secret; }
	if (bVault)
	{
		FNookState& Last = Nooks.AddDefaulted_GetRef();
		Last.Plan = Layout.Vault;
		Last.bVault = true;
	}
	for (FNookState& Nook : Nooks)
	{
		const FVector Way = GloamFloorBuilderLocal::Flat(Nook.Plan.Throat - Nook.Plan.Door);
		Nook.Wall = Facts.CellToWorld(Nook.Plan.Door) + Way * (GloamFloorBuilderLocal::HalfCell + GloamFloorBuilderLocal::WallOut);
		Nook.Outward = -Way;
	}
	bHome = Info.IsMooring();
	SetLook(Info.Biome);
	if (!bHome && GloamAtlas::IsDeep(Biome)) { AtlasLamp = GloamHdStone::Sconce(Biome); }
	Rng.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x51u)));
	Ground.Init(EGloamSurface::Stone, Plan.Cells.Num());
	Wet.Init(false, Plan.Cells.Num());
	BreaksWanted = FMath::Clamp(25 + Info.Floor * 5 / 4, 25, 70);

	for (const FIntPoint& C : { Plan.Start, Plan.Exit, Plan.BossCell, Plan.EventCell, Plan.ShrineCell }) { Taken.Add(C); }
	for (const FGloamLevelLink& Link : Plan.Levels.Links)
	{
		// The mouth itself is filled by AGloamLevelLink; around it one has to be able to arrive.
		for (const FIntPoint& C : { Link.Top, Link.Foot })
		{
			Taken.Add(C);
			for (int32 Index = 0; Index < 9; ++Index) { KeepOpen.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
		}
	}
	Taken.Append(Plan.LampCells);
	for (const FGloamCut& Cut : Plan.Cuts) { Taken.Add(Cut.Cell); }
	Taken.Append(Plan.ChestCells);
	Taken.Append(Plan.Ways.Kept);                           // hatches, clues, silt, valves: no furniture there
	for (const FNookState& Nook : Nooks) { Taken.Add(Nook.Plan.Door); }
	for (const FIntPoint& C : Plan.HazardCells)
	{
		Taken.Add(C);
		for (int32 Index = 0; Index < 9; ++Index) { KeepOpen.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); }
	}
	// Nothing stands on the rails of a night tram.
	if (Info.Biome == EGloamBiome::Town) { SetPlan.Rails = GloamRegions::Rails(Layout); }
	for (const FGloamRail& Rail : SetPlan.Rails)
	{
		for (int32 Index = 0; Index < Rail.Num(); ++Index) { Taken.Add(Rail.First + Rail.Step() * Index); KeepOpen.Add(Rail.First + Rail.Step() * Index); }
	}

	const FVector Reach(Facts.Width * GloamConst::CellSize * 0.5, Facts.Height * GloamConst::CellSize * 0.5, 0.0);
	FloorBox = FBox(FVector(-Reach.X, -Reach.Y, -200.0), FVector(Reach.X, Reach.Y, 400.0));
	Stage = EStage::Ground;
}

bool AGloamFloorBuilder::Step(FGloamFlowGrid& Grid, double Seconds)
{
	const double Until = FPlatformTime::Seconds() + Seconds;
	while (Stage != EStage::Done)
	{
		static_assert(UE_ARRAY_COUNT(GloamFloorBuilderLocal::StageNames) == static_cast<int32>(EStage::Done) + 1, "a name for each stage");
		const GloamArrival::FStep Timed(GloamFloorBuilderLocal::StageNames[static_cast<int32>(Stage)]);
		switch (Stage)
		{
		case EStage::Ground:
			BuildGround();
			Stage = EStage::Walls;
			if (!bHome) { break; }
			BuildMooring(Grid);
			NextBatch = 0;
			Stage = EStage::Flush;
			break;
		case EStage::Walls:
			BuildWalls();
			Stage = EStage::Corners;
			break;
		case EStage::Corners:
			BuildCorners();
			Stage = EStage::Gate;
			break;
		case EStage::Gate:
			BuildGate();
			Stage = EStage::Nooks;
			break;
		case EStage::Nooks:
			BuildNooks();
			Stage = EStage::Deep;
			break;
		case EStage::Deep:
			BuildDeep();
			NextRoom = 0;
			Stage = EStage::Rooms;
			break;
		case EStage::Rooms:
			if (NextRoom < Plan.Rooms.Num()) { FurnishRoom(Grid, NextRoom++); }
			else { Stage = EStage::Ends; }
			break;
		case EStage::Ends:
			FurnishRest(Grid);
			Place(TEXT("SM_ArrivalPlate"), Facts.CellToWorld(Facts.Start), 0.f);
			Stage = EStage::Landmark;
			break;
		case EStage::Landmark:
			BuildLandmark();
			Stage = EStage::Lights;
			break;
		case EStage::Lights:
			PlanLights();
			NextBatch = 0;
			Stage = EStage::Flush;
			break;
		case EStage::Flush:
			if (NextBatch < Batches.Num()) { FlushOne(Batches[NextBatch++]); }
			else { Batches.Empty(); Stage = EStage::Air; }
			break;
		case EStage::Air:
			AGloamAtmosphere::Arrive(*this, Facts);     // light and air, once for each floor
			Stage = EStage::Done;
			break;
		default:
			break;
		}
		if (Stage != EStage::Done && FPlatformTime::Seconds() >= Until) { return false; }
	}
	return true;
}

FVector AGloamFloorBuilder::CornerAt(const FIntPoint& Corner) const
{
	return Facts.CellToWorld(Corner) - FVector(GloamFloorBuilderLocal::HalfCell, GloamFloorBuilderLocal::HalfCell, 0.0);
}

int32 AGloamFloorBuilder::NookOf(const FIntPoint& Cell) const
{
	for (int32 Index = 0; Index < Nooks.Num(); ++Index)
	{
		if (Nooks[Index].Plan.Holds(Cell)) { return Index; }
	}
	return INDEX_NONE;
}

AGloamFloorBuilder::FBatch& AGloamFloorBuilder::BatchFor(FName Mesh, int32 Nook, bool bMoves, int32 Kind)
{
	for (FBatch& Batch : Batches)
	{
		if (Batch.Mesh == Mesh && Batch.Nook == Nook && Batch.bMoves == bMoves && Batch.Kind == Kind) { return Batch; }
	}
	FBatch& Made = Batches.AddDefaulted_GetRef();
	Made.Mesh = Mesh;
	Made.Nook = Nook;
	Made.bMoves = bMoves;
	Made.Kind = Kind;
	return Made;
}

void AGloamFloorBuilder::Place(FName Mesh, const FVector& At, float Yaw, const FVector& Scale, float TallHeight, float TallRadius)
{
	const bool bMoves = TallHeight > GloamFloorBuilderLocal::TallFrom && PlaceNook == INDEX_NONE;
	FBatch& Batch = BatchFor(Mesh, PlaceNook, bMoves, GloamSleeper::KindAt(Mesh, At, GloamHdStone::KindAt(Mesh, At)));
	Batch.Spots.Add(FTransform(FRotator(0.f, Yaw, 0.f), At, Scale));
	if (bMoves)
	{
		FTall& Row = TallThings.AddDefaulted_GetRef();
		Row.Full = Batch.Spots.Last();
		Row.Radius = TallRadius;
		Row.Height = TallHeight;
		Batch.Talls.Add(TallThings.Num() - 1);
	}
}

void AGloamFloorBuilder::FlushOne(FBatch& Batch)
{
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets) { UE_LOG(LogGloam, Error, TEXT("Floor builder: no asset subsystem, so the floor has no visible pieces")); return; }
	const FGloamMesh Found = Assets->Find(GloamHdStone::Named(Batch.Mesh, Batch.Kind));
	if (!Found.Mesh || Batch.Spots.Num() == 0) { return; }

	TArray<FTransform> Where;
	Where.Reserve(Batch.Spots.Num());
	for (const FTransform& Spot : Batch.Spots) { Where.Add(Found.Fix * Spot); }

	// Collision comes from AddBlock. Only an arch uses its own, because it has a hole.
	const bool bArch = Batch.Mesh == FName(TEXT("SM_WallArch"));
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	const bool bSways = !Found.bStandIn && GloamDebris::Sways(Batch.Mesh);
	Set->SetMobility(Batch.bMoves || bSways ? EComponentMobility::Movable : EComponentMobility::Static);
	Set->SetStaticMesh(Found.Mesh);
	if (Found.Material) { Set->SetMaterial(0, Found.Material); }
	if (GloamGroundSkins::IsTile(Batch.Mesh))
	{
		GroundSets.Add(Set);
		if (Skin) { Skin->Dress(*Set); }
	}
	Set->SetCollisionProfileName(bArch ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	if (bArch) { Set->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(bArch);
	Set->SetupAttachment(Base);
	if (Nooks.IsValidIndex(Batch.Nook))
	{
		Set->SetVisibility(false);
		Nooks[Batch.Nook].Hidden.Add(Set);
	}
	Set->AddInstances(Where, false, true);
	Set->RegisterComponent();
	Pieces.Add(Set);
	if (bSways) { GloamDebris::Sway(Set, Batch.Mesh); }
	for (int32 Index = 0; Index < Batch.Talls.Num(); ++Index)
	{
		FTall& Row = TallThings[Batch.Talls[Index]];
		Row.Sheet = Set;
		Row.Index = Index;
		Row.Fix = Found.Fix;
	}
}

UBoxComponent* AGloamFloorBuilder::AddBlock(const FVector& Centre, const FVector& Extent, float Yaw)
{
	UBoxComponent* Solid = NewObject<UBoxComponent>(this);
	Solid->SetMobility(EComponentMobility::Static);
	Solid->SetupAttachment(Base);
	Solid->SetRelativeLocationAndRotation(Centre, FRotator(0.f, Yaw, 0.f));
	Solid->SetBoxExtent(Extent, false);
	Solid->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Solid->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Solid->SetGenerateOverlapEvents(false);
	Solid->SetCanEverAffectNavigation(true);
	Solid->RegisterComponent();
	Pieces.Add(Solid);
	return Solid;
}

void AGloamFloorBuilder::AddWater(const TArray<FIntPoint>& Cells, float Height, float TileCells)
{
	UGloamAssets* Assets = UGloamAssets::Get(this);
	UMaterialInterface* Liquid = Assets ? Assets->Material(Biome == EGloamBiome::InkArchive || Biome == EGloamBiome::TarWharf || Biome == EGloamBiome::SableDelta ? EGloamMat::Ink : (GloamAtlas::Stone(Biome) == EGloamBiome::BoilerDeeps && Height < 0.f ? EGloamMat::Cinder : EGloamMat::Water)) : nullptr;
	if (!WaterSquare || !Liquid || Cells.Num() == 0) { return; }
	TArray<FTransform> Where;
	Where.Reserve(Cells.Num());
	for (const FIntPoint& C : Cells)
	{
		FVector At = Facts.CellToWorld(C);
		At.Z = Height;
		Where.Add(FTransform(FQuat::Identity, At, FVector(TileCells * GloamConst::CellSize / 100.f, TileCells * GloamConst::CellSize / 100.f, 1.f)));
	}
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Set->SetMobility(EComponentMobility::Static);
	Set->SetStaticMesh(WaterSquare);
	Set->SetMaterial(0, Liquid);
	Set->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(false);
	Set->SetCastShadow(false);
	Set->SetupAttachment(Base);
	Set->AddInstances(Where, false, true);
	Set->RegisterComponent();
	Pieces.Add(Set);
}

FName AGloamFloorBuilder::HallsPart(const TCHAR* Name, int32 Turn)
{
	struct FRow { const TCHAR* Name; const TCHAR* Meshes[3]; };
	static const FRow Rows[] =
	{
		{ TEXT("Floor"), { TEXT("SM_FloorSlate"), TEXT("SM_Halls_FloorWorn"), TEXT("SM_FloorSlate") } },
		{ TEXT("FloorAlt"), { TEXT("SM_FloorSilt"), TEXT("SM_FloorSilt"), TEXT("SM_FloorSilt") } },
		{ TEXT("FloorPath"), { TEXT("SM_FloorGrate"), TEXT("SM_FloorGrate"), TEXT("SM_Halls_FloorMosaic") } },
		{ TEXT("Big"), { TEXT("SM_Telescope"), TEXT("SM_Telescope"), TEXT("SM_Telescope") } },
		{ TEXT("Tall"), { TEXT("SM_GrowthTall"), TEXT("SM_Pillar"), TEXT("SM_Halls_Statue") } },
		{ TEXT("Low"), { TEXT("SM_Halls_Table"), TEXT("SM_BrokenDial"), TEXT("SM_Halls_Table") } },
		{ TEXT("Clutter"), { TEXT("SM_BookPile"), TEXT("SM_SiltMound"), TEXT("SM_Halls_Rubble") } },
		{ TEXT("Breakable"), { TEXT("SM_Halls_Urn"), TEXT("SM_Halls_Urn"), TEXT("SM_Halls_Urn") } },
		{ TEXT("Pillar"), { TEXT("SM_Pillar"), TEXT("SM_Pillar"), TEXT("SM_Pillar") } },
		{ TEXT("Light"), { TEXT("SM_LanternStand"), TEXT("SM_LanternStand"), TEXT("SM_LanternStand") } },
		{ TEXT("Wall"), { TEXT("SM_WallSlate"), TEXT("SM_WallSlate"), TEXT("SM_WallSlate") } },
		{ TEXT("WallAlt"), { TEXT("SM_WallPipes"), TEXT("SM_WallPipes"), TEXT("SM_WallPipes") } },
		{ TEXT("WallLow"), { TEXT("SM_WallLow"), TEXT("SM_WallLow"), TEXT("SM_WallLow") } }
	};
	for (const FRow& Row : Rows) { if (FCString::Strcmp(Row.Name, Name) == 0) { return FName(Row.Meshes[FMath::Abs(Turn) % 3]); } }
	return NAME_None;
}

FName GloamArchitecture::PartFor(EGloamBiome Region, const TCHAR* Role, bool bHome)
{
	// The modules share footprints. Walls, tall furnishings and lights can
	// change independently from the paving without changing the collision grid.
	EGloamBiome Kit = Region;
	if (!bHome)
	{
		if (const auto* Land = GloamAtlas::Find(Region))
		{
			Kit = Land->Stone;
			for (const TCHAR* Part : Borrowed)
			{
				if (FCString::Strcmp(Role, Part) == 0) { Kit = Land->Guest; break; }
			}
		}
		if (Kit == EGloamBiome::DrownedHalls) { return AGloamFloorBuilder::HallsPart(Role, 0); }
	}
	const TCHAR* Set = GloamFloorBuilderLocal::LookNow(Kit, bHome).Set;
	return FName(*FString::Printf(TEXT("SM_%s_%s"), Set, Role));
}

FName AGloamFloorBuilder::Part(const TCHAR* Name) const
{
	return GloamArchitecture::PartFor(Biome, Name, bHome);
}

void AGloamFloorBuilder::BuildGround()
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	const bool bCave = Plan.Style == EGloamFloorStyle::SiltCaves;

	// What each cell is for.
	TSet<FIntPoint> Paved;
	TSet<FIntPoint> Hub;
	float WetShare = 0.f;
	switch (GloamAtlas::Stone(Biome))
	{
	case EGloamBiome::KelpGardens:  WetShare = 0.45f; break;
	case EGloamBiome::GlassReef:    WetShare = 0.14f; break;
	case EGloamBiome::FrostedPumps: WetShare = 0.10f; break;
	case EGloamBiome::DrownedHalls: WetShare = 0.08f; break;
	case EGloamBiome::InkArchive:   WetShare = 0.07f; break;
	case EGloamBiome::Town:         WetShare = 0.06f; break;
	case EGloamBiome::Maw:          WetShare = 0.16f; break;
	case EGloamBiome::Rootwell:     WetShare = 0.18f; break;      // the Salt Stair is dry
	default: break;
	}
	const bool bFlooded = Facts.HasOmen(EGloamOmen::FloodedFloor);
	for (int32 Index = 0; Index < Plan.Rooms.Num(); ++Index)
	{
		const FGloamRoom& Room = Plan.Rooms[Index];
		if (Room.bHub) { Hub.Append(Room.Cells); }
		if (Room.Set == EGloamRoomSet::Statues || Room.Set == EGloamRoomSet::Shrine || Room.Set == EGloamRoomSet::Colonnade || Room.Set == EGloamRoomSet::Ring) 
		{
			// Single showpieces with plain floor between them. A whole room of them is only noise.
			for (const FIntPoint& C : Room.Cells)
			{
				const FIntPoint Off = C - Room.Centre;
				if (bHalls ? (Off.X % 3 == 0 && Off.Y % 3 == 0) : (Off.X % 2 == 0 && Off.Y % 2 == 0)) { Paved.Add(C); }
			}
		}
		const bool bRolledWet = Rng.FRand() < WetShare;
		const bool bPool = (GloamSetPieces::IsWet(Room.Set) && (Room.Set != EGloamRoomSet::Pool || GloamAtlas::Stone(Biome) != EGloamBiome::BoilerDeeps))
			|| (Recipes.IsValidIndex(Index) && GloamRecipes::IsWet(Recipes[Index]));
		if (Plan.Style == EGloamFloorStyle::Arena && Index == 0 && Facts.BossKind == EGloamFoeKind::MotherNacre)
		{
			// Her bays lie under water; the middle, where the fight begins, is dry.
			for (const FIntPoint& C : Room.Cells)
			{
				const FIntPoint Off = C - Plan.BossCell;
				if (Off.X * Off.X + Off.Y * Off.Y >= 16 && Plan.IsOpen(C)) { Wet[Facts.ToIndex(C)] = true; }
			}
		}
		if (bFlooded)
		{
			for (const FIntPoint& C : Room.Cells) { if (Plan.IsOpen(C)) { Wet[Facts.ToIndex(C)] = true; } }
		}
		else if ((bPool || bRolledWet) && Index != Plan.StartRoom && Index != Plan.ExitRoom)
		{
			for (const FIntPoint& C : Room.Cells)
			{
				if (Plan.IsOpen(C) && (bPool || !TouchesPassage(C))) { Wet[Facts.ToIndex(C)] = true; }
			}
		}
	}

	for (int32 Index = 0; Index < Plan.Cells.Num(); ++Index) { if (Plan.Ways.IsWet(Index)) { Wet[Index] = true; } }      // half a region under water, or ankle-deep ink

	// The river runs over its fords.
	for (const FIntPoint& C : Plan.Notes.Fords) { if (Plan.IsOpen(C)) { Wet[Facts.ToIndex(C)] = true; } }
	for (int32 Index = 0; Index < Plan.Cells.Num(); ++Index) { if (GloamWaters::IsOurs(Index)) { Wet[Index] = false; } }      // that water comes and goes: AGloamWaters

	const FVector2D Drift(Rng.FRandRange(0.f, 90.f), Rng.FRandRange(0.f, 90.f));
	for (int32 Y = 0; Y < Plan.Height; ++Y)
	{
		for (int32 X = 0; X < Plan.Width; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (!Plan.IsOpen(Cell)) { continue; }
			const float Roll = Rng.FRand();
			// Patches that run over several tiles look grown; single odd tiles look like a mistake.
			const bool bPatch = FMath::PerlinNoise2D(FVector2D(X * 0.21, Y * 0.21) + Drift) > 0.22f;
			const bool bPath = Hub.Contains(Cell) || Plan.At(Cell) == EGloamCell::Passage;
			FName Tile;
			EGloamSurface Kind = Look.Floor;
			if (bHome) { Tile = Roll < 0.62f ? TEXT("SM_Moor_Raft") : TEXT("SM_Moor_RaftWorn"); }
			else if (bHalls)
			{
				Tile = Roll < 0.45f ? TEXT("SM_Halls_FloorWorn") : TEXT("SM_FloorSlate");
				if (bCave ? !(bPatch && Roll < 0.7f) : (bPatch && Roll < 0.25f)) { Tile = TEXT("SM_FloorSilt"); Kind = Look.Alt; }
				if (Paved.Contains(Cell)) { Tile = TEXT("SM_Halls_FloorMosaic"); Kind = Look.Floor; }
				if (bPath && Roll < 0.5f) { Tile = TEXT("SM_FloorGrate"); Kind = Look.Path; }
			}
			else
			{
				Tile = Part(TEXT("Floor"));
				// The dials of the Star Vault are gold and as wide as a tile. Side by side nobody is seen on them, so no two ever touch.
				const bool bOdd = GloamAtlas::Stone(Biome) == EGloamBiome::StarVault ? (X + 2 * Y) % 5 == 0 && (bPatch || Roll < 0.12f) : bPatch || Roll < 0.06f;
				if (bOdd) { Tile = Part(TEXT("FloorAlt")); Kind = Look.Alt; }
				if (bPath || Paved.Contains(Cell)) { Tile = Part(TEXT("FloorPath")); Kind = Look.Path; }
			}
			if (GloamCity::TileAt(Facts, Cell, Tile, Kind) && !bFlooded && !Plan.Ways.IsWet(Facts.ToIndex(Cell))) { Wet[Facts.ToIndex(Cell)] = false; }      // the floor of a house
			if (Wet[Facts.ToIndex(Cell)]) { Kind = EGloamSurface::Water; }
			Ground[Facts.ToIndex(Cell)] = Kind;
			Laid.Add({ Cell, Tile, 90.f * Rng.RandRange(0, 3) });
		}
	}
	LayTiles();

	// Walking surface: as few flat boxes as a simple sweep can find.
	TArray<bool> Done;
	Done.Init(false, Plan.Width * Plan.Height);
	auto Wanted = [this, &Done](int32 X, int32 Y) { return Plan.IsOpen(FIntPoint(X, Y)) && !Done[Y * Plan.Width + X]; };
	for (int32 Y = 0; Y < Plan.Height; ++Y)
	{
		for (int32 X = 0; X < Plan.Width; ++X)
		{
			if (!Wanted(X, Y)) { continue; }
			int32 EndX = X;
			while (Wanted(EndX + 1, Y)) { ++EndX; }
			int32 EndY = Y;
			for (bool bGrow = true; bGrow;)
			{
				for (int32 Probe = X; Probe <= EndX && bGrow; ++Probe) { bGrow = Wanted(Probe, EndY + 1); }
				if (bGrow) { ++EndY; }
			}
			for (int32 FillY = Y; FillY <= EndY; ++FillY)
			{
				for (int32 FillX = X; FillX <= EndX; ++FillX) { Done[FillY * Plan.Width + FillX] = true; }
			}
			const FVector Low = CornerAt(FIntPoint(X, Y));
			const FVector High = CornerAt(FIntPoint(EndX + 1, EndY + 1));
			const FVector Middle = (Low + High) * 0.5;
			AddBlock(FVector(Middle.X, Middle.Y, -30.0), FVector((High.X - Low.X) * 0.5, (High.Y - Low.Y) * 0.5, 30.0));
		}
	}
}

void AGloamFloorBuilder::BuildWalls()
{
	using namespace GloamFloorBuilderLocal;
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	const bool bPads = Plan.Style == EGloamFloorStyle::Causeways;    // rails all round, and the deep beyond them
	const FName Wall = bHalls ? FName(TEXT("SM_WallSlate")) : Part(TEXT("Wall"));
	const FName WallAlt = bHalls ? FName(TEXT("SM_WallPipes")) : Part(TEXT("WallAlt"));
	const FName WallLow = bHalls ? FName(TEXT("SM_WallLow")) : Part(TEXT("WallLow"));
	// The near wall is a cutaway for the camera. Carry its masonry below the floor,
	// where the camera sees it, without raising the rim or touching the collision map.
	const bool bFoundation = GloamQuality::Level() >= GloamQuality::High && Plan.Levels.IsFlat() &&
		!bPads && !GloamSky::IsOutside() && GloamAtlas::Stone(Biome) != EGloamBiome::StarVault;
	const FName Pier = bFoundation ? Part(TEXT("Pillar")) : NAME_None;
	TSet<FIntPoint> Cutwaters;
	const TArray<uint8> Slants = GloamCuts::ByCell(Plan, Plan.Cuts);

	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FIntPoint Way = Ways[Side];
		const bool bFar = Side < 2;                         // +X and +Y are away from the camera
		const bool bAlongY = Way.X != 0;
		const int32 Rows = bAlongY ? Plan.Width : Plan.Height;
		const int32 Length = bAlongY ? Plan.Height : Plan.Width;
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			// Kind of wall at each place along the row: 0 none, 1 wall, 2 a rim that can be shot over.
			int32 RunKind = 0;
			int32 RunFrom = 0;
			for (int32 Walk = 0; Walk <= Length; ++Walk)
			{
				const FIntPoint Cell = bAlongY ? FIntPoint(Row, Walk) : FIntPoint(Walk, Row);
				int32 Kind = 0;
				if (Walk < Length && Plan.IsOpen(Cell) && !Plan.IsOpen(Cell + Way) && !GloamCuts::Replaces(Slants[Facts.ToIndex(Cell)], Way))
				{
					const bool bDrop = Plan.At(Cell + Way) == EGloamCell::Blocked || bPads;
					PlaceNook = NookOf(Cell);
					Kind = bDrop && PlaceNook == INDEX_NONE ? 2 : 1;
					const FVector At = Facts.CellToWorld(Cell) + Flat(Way) * (HalfCell + WallOut);
					FName Mesh = WallLow;
					if (bFar && Kind == 1) { Mesh = Rng.FRand() < (bHalls ? 0.16f : 0.26f) ? WallAlt : Wall; }
					const bool bTall = bFar && Kind == 1;
					if (bTall) { GloamCity::WallAt(Facts, Cell, Side, Mesh); }
					const int32 Before = TallThings.Num();
					if (Kind == 2 && GloamSky::IsGap(Cell, Side))
					{
						// The rail is broken away: two stumps. What stops the hero stands there all the same.
						for (const double End : { -165.0, 165.0 }) { Place(Mesh, At + FVector(Way.Y, Way.X, 0.0) * End, FacingYaw[Side], FVector(1.0, 0.17, 0.85), 0.f, HalfCell); }
					}
					else { Place(Mesh, At, FacingYaw[Side], FVector::OneVector, bTall ? GloamConst::WallHeight : 0.f, HalfCell); }
					if (TallThings.Num() > Before) { TallThings.Last().Face = FVector2D(Way.X, Way.Y); }
					// The face of the rock under an edge that the camera looks at.
					const bool bCliff = GloamSky::IsOutside() && !bPads && PlaceNook == INDEX_NONE && Plan.Levels.LevelOf(Cell) == 0;      // down to the sea
					const bool bIndoor = bFoundation && Kind == 1 && PlaceNook == INDEX_NONE;
					if (!bFar && (Kind == 2 || bCliff || bIndoor))
					{
						const FVector Foot = Facts.CellToWorld(Cell) + Flat(Way) * (HalfCell - WallOut);
						for (int32 Down = 0; Down < (bCliff ? 3 : 1); ++Down) { Place(Wall, Foot - FVector(0.0, 0.0, 340.0 + 320.0 * Down), FacingYaw[Side] + 180.f); }
						// A projecting support at intervals gives the exposed edge a broken silhouette.
						if (bIndoor && (Walk + Row) % 3 == 1)
						{
							const FVector Joint = Foot + Flat(Way) * 26.0 - FVector(Way.Y, Way.X, 0.0) * HalfCell;
							Place(Pier, Joint - FVector(0.0, 0.0, 502.0), FacingYaw[Side], FVector(1.12, 1.12, 1.5));
							const float Span = Cutwater(Plan, Cell, Way, Cutwaters);
							if (Span > 0.f)
							{
								// Both crowns are well below the floor. Keep the top of the
								// bridge inside the footing, just under the exposed capital.
								const FVector Out = Flat(Way) * Span;
								const double Sink = 222.0 + Span * .22;
								Place(Wall, Joint + Out * .5 - FVector(0,0,Sink + 208.0), FacingYaw[Side] + 90.f,
									FVector(1.68, Span / GloamConst::CellSize, .65));
								Place(Pier, Joint + Out - FVector(0,0,Sink + 391.0), FacingYaw[Side], FVector(1.7, 1.7, 1.4));
							}
						}
					}
				}
				if (Kind == RunKind) { continue; }
				if (RunKind != 0)
				{
					// Close the run with one long box.
					const FIntPoint First = bAlongY ? FIntPoint(Row, RunFrom) : FIntPoint(RunFrom, Row);
					const FIntPoint Last = bAlongY ? FIntPoint(Row, Walk - 1) : FIntPoint(Walk - 1, Row);
					const FVector Middle = (Facts.CellToWorld(First) + Facts.CellToWorld(Last)) * 0.5 + Flat(Way) * (HalfCell + WallOut);
					const float High = (RunKind == 2 ? WellHeight : BlockHeight) * 0.5f;
					const float Long = (Walk - RunFrom) * HalfCell;
					AddBlock(FVector(Middle.X, Middle.Y, High), bAlongY ? FVector(WallOut, Long, High) : FVector(Long, WallOut, High));
				}
				RunKind = Kind;
				RunFrom = Walk;
			}
		}
	}
	PlaceNook = INDEX_NONE;

	// Slanted walls: one piece in place of two, a little longer, and a thin post at both ends.
	for (const FGloamCut& Cut : Plan.Cuts)
	{
		const GloamCuts::FSeat Seat = GloamCuts::SeatOf(GloamCuts::SlantOf(Cut.Way), WallOut);
		const FVector Heart = Facts.CellToWorld(Cut.Cell);
		const FVector At = Heart + FVector(Seat.Off.X, Seat.Off.Y, 0.0);
		const int32 Before = TallThings.Num();
		Place(Seat.bTall ? Wall : WallLow, At, Seat.Yaw, FVector(1.0, Seat.Longer, 1.0), Seat.bTall ? GloamConst::WallHeight : 0.f, HalfCell * Seat.Longer);
		if (TallThings.Num() > Before) { TallThings.Last().Face = FVector2D(Cut.Way.X, Cut.Way.Y) * UE_DOUBLE_INV_SQRT_2; }
		if (bFoundation && !Seat.bTall)
		{
			const FVector Foot = At - Flat(Cut.Way) * (2.0 * WallOut * UE_DOUBLE_INV_SQRT_2);
			Place(Wall, Foot - FVector(0.0, 0.0, 340.0), Seat.Yaw + 180.f, FVector(1.0, Seat.Longer, 1.0));
		}
		AddBlock(FVector(At.X, At.Y, BlockHeight * 0.5f), FVector(WallOut, HalfCell * Seat.Longer, BlockHeight * 0.5f), Seat.Yaw);
		for (const double End : { -1.0, 1.0 })
		{
			// The body of the post stands behind the line of the wall, so it takes nothing from the way.
			const FVector Joint = Heart + FVector(Cut.Way.X * End, -Cut.Way.Y * End, 0.0) * HalfCell + FVector(Seat.Off.X, Seat.Off.Y, 0.0) * 1.4;
			const bool bTallEnd = Seat.bTall || (End > 0.0 ? Cut.Way.X > 0 : Cut.Way.Y > 0);
			if (bHalls) { Place(bTallEnd ? TEXT("SM_CornerPost") : TEXT("SM_CornerLow"), Joint, Seat.Yaw, FVector::OneVector, bTallEnd ? GloamConst::WallHeight : 0.f, 45.f); }
			else { Place(Part(TEXT("Pillar")), Joint, Seat.Yaw, bTallEnd ? FVector(0.64, 0.64, 1.03) : FVector(0.62, 0.62, 0.22), bTallEnd ? GloamConst::WallHeight : 0.f, 45.f); }
		}
	}

	// Where a chasm runs into the tall wall of its room, the wall goes on above it.
	if (!bPads)
	{
		for (int32 Index = 0; Index < Plan.Cells.Num(); ++Index)
		{
			const FIntPoint Cell(Index % Plan.Width, Index / Plan.Width);
			if (Plan.Cells[Index] != EGloamCell::Blocked || GloamSky::IsEdge(Cell)) { continue; }
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (Plan.At(Cell + Ways[Side]) == EGloamCell::Void) { Place(Wall, Facts.CellToWorld(Cell) + Flat(Ways[Side]) * (HalfCell + WallOut), FacingYaw[Side]); }
			}
		}
	}

	// Arches where a passage leaves a room on the far side. On the near side they would hide the room. Only the halls have them.
	if (!bHalls || bPads) { return; }
	for (const FGloamRoom& Room : Plan.Rooms)
	{
		for (const FIntPoint& Cell : Room.Cells)
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				const FIntPoint Way = Ways[Side];
				const FIntPoint Next = Cell + Way;
				if (Plan.At(Next) != EGloamCell::Passage || NookOf(Next) != INDEX_NONE || (Cell == Plan.GateInside && Next == Plan.GateOutside)) { continue; }
				const FIntPoint Across(Way.Y, Way.X);
				if (Plan.IsOpen(Next + Across) || Plan.IsOpen(Next - Across)) { continue; }
				Place(TEXT("SM_WallArch"), Facts.CellToWorld(Cell) + Flat(Way) * (HalfCell + WallOut), FacingYaw[Side]);
			}
		}
	}
}

void AGloamFloorBuilder::BuildCorners()
{
	using namespace GloamFloorBuilderLocal;
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	const bool bPads = Plan.Style == EGloamFloorStyle::Causeways;
	for (int32 Y = 1; Y < Plan.Height; ++Y)
	{
		for (int32 X = 1; X < Plan.Width; ++X)
		{
			const FIntPoint Around[4] = { FIntPoint(X - 1, Y - 1), FIntPoint(X, Y - 1), FIntPoint(X - 1, Y), FIntPoint(X, Y) };
			const FVector Lean[4] = { FVector(-1.0, -1.0, 0.0), FVector(1.0, -1.0, 0.0), FVector(-1.0, 1.0, 0.0), FVector(1.0, 1.0, 0.0) };
			bool bOpen[4];
			int32 Count = 0;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				bOpen[Index] = Plan.IsOpen(Around[Index]);
				Count += bOpen[Index] ? 1 : 0;
			}
			if (Count == 0 || Count == 4) { continue; }
			// The corner that a slanted wall has walled off.
			bool bWalledOff = false;
			for (int32 Index = 0; Index < 4 && Count == 1; ++Index)
			{
				if (!bOpen[Index]) { continue; }
				const FIntPoint To(X - Around[Index].X == 1 ? 1 : -1, Y - Around[Index].Y == 1 ? 1 : -1);
				bWalledOff = Plan.Cuts.ContainsByPredicate([&](const FGloamCut& Cut) { return Cut.Cell == Around[Index] && Cut.Way == To; });
			}
			if (bWalledOff) { continue; }
			const bool bCrossed = Count == 2 && bOpen[0] == bOpen[3];
			if (Count == 2 && !bCrossed) { continue; }          // a straight wall

			FVector Shift = FVector::ZeroVector;
			bool bRim = true;
			int32 Holder = INDEX_NONE;
			bool bShared = false;
			for (int32 Index = 0; Index < 4; ++Index)
			{
				if (Count == 1 && bOpen[Index]) { Shift = Lean[Index] * -WallOut; }
				if (Count == 3 && !bOpen[Index]) { Shift = Lean[Index] * WallOut; }
				if (!bOpen[Index] && Plan.At(Around[Index]) != EGloamCell::Blocked && !bPads) { bRim = false; }
				if (bOpen[Index])
				{
					const int32 Here = NookOf(Around[Index]);
					if (Here == INDEX_NONE) { bShared = true; }
					else { Holder = Here; }
				}
			}
			auto IsTall = [&](int32 From, int32 To) { return !bPads && bOpen[From] && !bOpen[To] && Plan.At(Around[To]) != EGloamCell::Blocked; };
			const bool bTall = IsTall(0, 1) || IsTall(2, 3) || IsTall(0, 2) || IsTall(1, 3);
			const FVector At = CornerAt(FIntPoint(X, Y)) + Shift;
			PlaceNook = bShared ? INDEX_NONE : Holder;
			if (bHalls) { Place(bTall ? TEXT("SM_CornerPost") : TEXT("SM_CornerLow"), At, 0.f, FVector::OneVector, bTall ? GloamConst::WallHeight : 0.f, 45.f); }
			else { Place(Part(TEXT("Pillar")), At, 90.f * ((X + Y) % 4), bTall ? FVector(0.64, 0.64, 1.03) : FVector(0.62, 0.62, 0.22), bTall ? GloamConst::WallHeight : 0.f, 45.f); }
			const float High = (bRim ? WellHeight : BlockHeight) * 0.5f;
			AddBlock(FVector(At.X, At.Y, High), FVector(28.0, 28.0, High));
		}
	}
	PlaceNook = INDEX_NONE;
}

void AGloamFloorBuilder::BuildGate()
{
	using namespace GloamFloorBuilderLocal;
	if (Plan.GateInside.X < 0) { return; }
	const FIntPoint Way = Plan.GateOutside - Plan.GateInside;
	const FVector At = Facts.CellToWorld(Plan.GateInside) + Flat(Way) * (HalfCell + WallOut);
	const FRotator Turn(0.f, Way.X != 0 ? 180.f : -90.f, 0.f);

	GateSeat = NewObject<USceneComponent>(this);
	GateSeat->SetMobility(EComponentMobility::Movable);
	GateSeat->SetupAttachment(Base);
	GateSeat->SetRelativeLocationAndRotation(At - FVector(0.0, 0.0, GateDrop), Turn);
	GateSeat->RegisterComponent();
	Pieces.Add(GateSeat);

	UStaticMeshComponent* Leaf = NewObject<UStaticMeshComponent>(this);
	Leaf->SetMobility(EComponentMobility::Movable);
	Leaf->SetupAttachment(GateSeat);
	Leaf->RegisterComponent();
	Pieces.Add(Leaf);
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Leaf, TEXT("SM_ArenaGate")); }

	// The block does not move with the leaf: it is there the moment the gate starts to close.
	GateBlock = NewObject<UBoxComponent>(this);
	GateBlock->SetMobility(EComponentMobility::Movable);
	GateBlock->SetupAttachment(Base);
	GateBlock->SetRelativeLocationAndRotation(At + FVector(0.0, 0.0, BlockHeight * 0.5), Turn);
	GateBlock->SetBoxExtent(FVector(WallOut, HalfCell, BlockHeight * 0.5), false);
	GateBlock->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	GateBlock->SetGenerateOverlapEvents(false);
	GateBlock->SetCanEverAffectNavigation(false);
	GateBlock->RegisterComponent();
	Pieces.Add(GateBlock);
}

void AGloamFloorBuilder::SetGate(bool bShut)
{
	bGateShut = bShut;
	if (!GateBlock) { return; }
	GateBlock->SetCollisionProfileName(bShut ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	if (bShut) { GateBlock->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
}

// ---------------------------------------------------------------- Shut rooms

void AGloamFloorBuilder::BuildNooks()
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	UGloamAssets* Assets = UGloamAssets::Get(this);
	for (int32 Index = 0; Index < Nooks.Num(); ++Index)
	{
		FNookState& Nook = Nooks[Index];
		const FIntPoint Way = Nook.Plan.Throat - Nook.Plan.Door;
		const FRotator Turn(0.f, Way.X != 0 ? 180.f : -90.f, 0.f);

		USceneComponent* Seat = NewObject<USceneComponent>(this);
		Seat->SetMobility(EComponentMobility::Movable);
		Seat->SetupAttachment(Base);
		Seat->SetRelativeLocationAndRotation(Nook.Wall, Turn);
		Seat->RegisterComponent();
		Pieces.Add(Seat);
		if (Nook.bVault) { Nook.Seat = Seat; }
		else { Nook.Shut.Add(Seat); }

		auto AddPart = [&](FName Mesh, const FVector& At, const FRotator& Spin, const FVector& Scale) -> UStaticMeshComponent*
		{
			USceneComponent* Joint = NewObject<USceneComponent>(this);
			Joint->SetMobility(EComponentMobility::Movable);
			Joint->SetupAttachment(Seat);
			Joint->SetRelativeTransform(FTransform(Spin, At, Scale));
			Joint->RegisterComponent();
			Pieces.Add(Joint);
			UStaticMeshComponent* Leaf = NewObject<UStaticMeshComponent>(this);
			Leaf->SetMobility(EComponentMobility::Movable);
			Leaf->SetupAttachment(Joint);
			Leaf->RegisterComponent();
			Pieces.Add(Leaf);
			if (Assets) { Assets->Dress(Leaf, Mesh); }
			if (!Nook.bVault)
			{
				Nook.Shut.Add(Joint);
				Nook.Shut.Add(Leaf);
			}
			return Leaf;
		};

		const bool bPads = Plan.Style == EGloamFloorStyle::Causeways;
		if (Nook.bVault) { AddPart(TEXT("SM_VaultDoor"), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector); }
		else
		{
			const FName Plain = Biome == EGloamBiome::DrownedHalls ? FName(TEXT("SM_WallSlate")) : Part(TEXT("Wall"));
			AddPart(GloamHdStone::Named(Plain, GloamHdStone::KindAt(Plain, Nook.Wall)), FVector::ZeroVector, FRotator::ZeroRotator, FVector::OneVector);
			// Light shows through the cracks: a branching line of thin glowing slits on the face of the wall.
			struct FCrack { float Y; float Z; float Lean; float Long; };
			static const FCrack Cracks[] = { { -12.f, 60.f, 78.f, 1.15f }, { 14.f, 158.f, 112.f, 1.05f }, { -4.f, 236.f, 70.f, 0.70f }, { 58.f, 118.f, 28.f, 0.75f }, { -58.f, 188.f, 152.f, 0.80f }, { 92.f, 214.f, 60.f, 0.50f } };
			UMaterialInterface* Shine = Assets ? Assets->Material(EGloamMat::Glow) : nullptr;
			for (const FCrack& Crack : Cracks)
			{
				UStaticMeshComponent* Slit = AddPart(TEXT("SM_FxBeam"), FVector(21.f, Crack.Y, Crack.Z),
					FRotator(Crack.Lean, 90.f, 0.f), FVector(Crack.Long, 0.03f, 0.035f));
				Slit->SetCastShadow(false);
				if (UMaterialInstanceDynamic* Mid = Shine && Slit->GetStaticMesh() ? Slit->CreateDynamicMaterialInstance(0, Shine) : nullptr)
				{
					UGloamAssets::Paint(Mid, FLinearColor(1.f, 0.62f, 0.26f), 2.6f);
				}
			}
			// Broken stones at its foot, and a warm patch on the floor.
			AddPart(TEXT("SM_Halls_Rubble"), FVector(46.f, -70.f, 0.f), FRotator(0.f, 40.f, 0.f), FVector(0.42f, 0.36f, 0.6f));
			const int32 Hint = AddLamp(Nook.Wall + Nook.Outward * 62.f + FVector(0.0, 0.0, 120.0), FLinearColor(1.f, 0.60f, 0.24f), 14.f, 520.f, false);
			Nook.Shut.Add(Lamps[Hint].Get());
		}

		UBoxComponent* Block = AddBlock(Nook.Wall + FVector(0.0, 0.0, BlockHeight * 0.5), Way.X != 0 ? FVector(WallOut, HalfCell, BlockHeight * 0.5) : FVector(HalfCell, WallOut, BlockHeight * 0.5));
		Nook.Shut.Add(Block);
		if (bPads && !Nook.bVault) { Place(Biome == EGloamBiome::DrownedHalls ? FName(TEXT("SM_Pillar")) : Part(TEXT("Pillar")), Nook.Wall - FVector(0.0, 0.0, 400.0), 0.f); }

		// Light inside, off until it is found.
		PlaceNook = Index;
		AddLamp(Facts.CellToWorld(Nook.Plan.Centre) + FVector(0.0, 0.0, 230.0), Nook.bVault ? Look.Lamp : FLinearColor(1.f, 0.66f, 0.30f), 60.f, 1100.f, true);
		PlaceNook = INDEX_NONE;
	}
}

void AGloamFloorBuilder::OpenNook(int32 Index)
{
	if (!Nooks.IsValidIndex(Index) || Nooks[Index].bOpen) { return; }
	FNookState& Nook = Nooks[Index];
	Nook.bOpen = true;
	for (USceneComponent* Piece : Nook.Shut)
	{
		const int32 Lamp = Lamps.IndexOfByPredicate([Piece](const TObjectPtr<UPointLightComponent>& One) { return One.Get() == Piece; });
		if (Lamp != INDEX_NONE)
		{
			Lamps.RemoveAt(Lamp);
			LampStrength.RemoveAt(Lamp);
		}
		Pieces.Remove(Piece);
		if (IsValid(Piece)) { Piece->DestroyComponent(); }
	}
	Nook.Shut.Empty();
	for (USceneComponent* Piece : Nook.Hidden)
	{
		if (IsValid(Piece)) { Piece->SetVisibility(true); }
	}
	Nook.Hidden.Empty();
}

// Water or fire far below: under all of a causeway floor, else only where the ground is cut open.
void AGloamFloorBuilder::BuildDeep()
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	const bool bPads = Plan.Style == EGloamFloorStyle::Causeways;
	TArray<FIntPoint> Cells;
	float TileCells = 1.f;
	if (bPads)
	{
		TileCells = 4.f;
		for (int32 Y = -4; Y < Plan.Height + 6; Y += 4)
		{
			for (int32 X = -4; X < Plan.Width + 6; X += 4) { Cells.Add(FIntPoint(X, Y)); }
		}
	}
	else
	{
		TSet<FIntPoint> Seen;
		for (int32 Index = 0; Index < Plan.Cells.Num(); ++Index)
		{
			if (Plan.Cells[Index] != EGloamCell::Blocked || GloamSky::IsEdge(FIntPoint(Index % Plan.Width, Index / Plan.Width))) { continue; }
			for (int32 Near = 0; Near < 9; ++Near) { Seen.Add(FIntPoint(Index % Plan.Width + Near % 3 - 1, Index / Plan.Width + Near / 3 - 1)); }
		}
		Cells = Seen.Array();
	}
	// The Star Vault stands over nothing at all.
	if (GloamAtlas::Stone(Biome) != EGloamBiome::StarVault) { AddWater(Cells, WaterDepth, TileCells); }

	// Light from below, along the cuts and beside the bridges.
	int32 Count = 0;
	TArray<FVector> Lit;
	for (int32 Index = 0; Index < Plan.Cells.Num() && Count < 14; ++Index)
	{
		const FIntPoint Cell(Index % Plan.Width, Index / Plan.Width);
		const bool bCut = Plan.Cells[Index] == EGloamCell::Blocked && !GloamSky::IsEdge(Cell);
		const bool bBeside = bPads && Plan.Cells[Index] == EGloamCell::Void && (Plan.At(Cell + FIntPoint(1, 0)) == EGloamCell::Passage || Plan.At(Cell + FIntPoint(0, 1)) == EGloamCell::Passage);
		if (!bCut && !bBeside) { continue; }
		const FVector At = Facts.CellToWorld(Cell) - FVector(0.0, 0.0, 30.0);
		bool bNear = false;
		for (const FVector& Other : Lit) { bNear |= FVector::DistSquared2D(Other, At) < FMath::Square(bPads ? 2600.0 : 1100.0); }
		if (bNear) { continue; }
		Lit.Add(At);
		AddLamp(At, Look.Deep, Biome == EGloamBiome::BoilerDeeps ? 26.f : 14.f, 900.f, false);
		++Count;
	}
}

// The region's great landmark, in the dark behind a far wall, with a light of its own.
void AGloamFloorBuilder::BuildLandmark()
{
	const FName Mesh = bHome ? FName() : GloamHdStone::Landmark(Biome);
	FIntPoint Corner;
	if (Mesh.IsNone() || Facts.Below.Journey == EGloamJourney::Barge || !GloamLandmarks::FindSeat(Plan, Corner)) { return; }      // nothing stands still beside a barge
	const float Foot = Plan.Style == EGloamFloorStyle::Causeways ? -120.f : 0.f;
	const FVector At = CornerAt(Corner) + FVector(0.0, 0.0, Foot);
	// The seat accepts 660 cm across and 820 cm high. Each vigil is at most 230 x 400.
	const bool bVigil = GloamAtlas::IsDeep(Biome) && Mesh == GloamAtlas::Landmark(Biome);
	Place(Mesh, At, 225.f, FVector(bVigil ? 2.0 : 1.0));
	AddLamp(At + FVector(-380.0, -380.0, 620.0), GloamFloorBuilderLocal::LookNow(Biome, bHome).Lamp, 90.f, 1300.f, false);
}

// The plan is made for every floor, so that the trial can be switched on while it stands.
void AGloamFloorBuilder::PlanLights()
{
	if (bHome) { return; }
	const GloamFloorBuilderLocal::FLook& Look = GloamFloorBuilderLocal::LookNow(Biome, bHome);
	if (!RoomLights) { RoomLights = NewObject<UGloamRoomLight>(this); }
	TArray<GloamRoomLights::FRoom> Rooms;
	GatherLights(Rooms);
	RoomLights->Begin(MoveTemp(Rooms), { Look.Lamp, Look.LampB, Look.Key, Look.Glow }, Facts.Seed);
	RoomLights->Apply(*this, *Base);
	SendLamps();
}

// ---------------------------------------------------------------- Pieces

AGloamFloorBuilder::FPiece AGloamFloorBuilder::PickBig(FRandomStream& Dice) const
{
	const float Roll = Dice.FRand();
	if (Biome != EGloamBiome::DrownedHalls) { return { Part(TEXT("Big")), FVector(260.0, 200.0, 240.0), true }; }
	if (Roll < 0.30f) { return { TEXT("SM_Telescope"), FVector(240.0, 120.0, 200.0), true }; }
	return { TEXT("SM_Halls_Bookcase"), FVector(60.0, 220.0, 260.0), true };
}

AGloamFloorBuilder::FPiece AGloamFloorBuilder::PickTall(FRandomStream& Dice) const
{
	const float Roll = Dice.FRand();
	if (Biome != EGloamBiome::DrownedHalls) { return { Part(TEXT("Tall")), FVector(110.0, 110.0, 280.0), true }; }
	if (Plan.Style == EGloamFloorStyle::SiltCaves || Roll < 0.12f) { return { TEXT("SM_GrowthTall"), FVector(90.0, 90.0, 220.0), true }; }
	return { TEXT("SM_Halls_Statue"), FVector(120.0, 120.0, 300.0), true };
}

AGloamFloorBuilder::FPiece AGloamFloorBuilder::PickLow(FRandomStream& Dice) const
{
	const float Roll = Dice.FRand();
	if (Biome != EGloamBiome::DrownedHalls) { return { Part(TEXT("Low")), FVector(160.0, 160.0, 70.0), true }; }
	if (Roll < 0.55f) { return { TEXT("SM_Halls_Table"), FVector(200.0, 110.0, 90.0), true }; }
	return { TEXT("SM_BrokenDial"), FVector(160.0, 160.0, 60.0), true };
}

AGloamFloorBuilder::FPiece AGloamFloorBuilder::PickClutter(FRandomStream& Dice) const
{
	const float Roll = Dice.FRand();
	if (Biome != EGloamBiome::DrownedHalls) { return { Part(TEXT("Clutter")), FVector(120.0, 120.0, 30.0), false }; }
	if (Roll < 0.45f) { return { TEXT("SM_BookPile"), FVector(80.0, 70.0, 50.0), false }; }
	if (Roll < 0.75f) { return { TEXT("SM_Halls_Rubble"), FVector(200.0, 200.0, 60.0), false }; }
	return { TEXT("SM_SiltMound"), FVector(180.0, 180.0, 40.0), false };
}

AGloamFloorBuilder::FPiece AGloamFloorBuilder::Partition(float Height) const
{
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	return { bHalls ? FName(TEXT("SM_WallSlate")) : Part(TEXT("WallAlt")), FVector(40.0, 340.0, Height), true };
}

FVector AGloamFloorBuilder::StandAt(const FSpot& Spot, float Depth, float Aside) const
{
	using namespace GloamFloorBuilderLocal;
	const FIntPoint Way = Ways[Spot.Side];
	return Facts.CellToWorld(Spot.Cell) + Flat(Way) * (HalfCell - 12.f - Depth * 0.5f) + FVector(Way.Y, Way.X, 0.0) * Aside;
}

double AGloamFloorBuilder::NearestLamp(const FVector& At) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FVector& Flame : Flames) { Best = FMath::Min(Best, FVector::Dist2D(Flame, At)); }
	return Best;
}

bool AGloamFloorBuilder::TouchesPassage(const FIntPoint& Cell) const
{
	for (const FIntPoint& Way : GloamFloorBuilderLocal::Ways)
	{
		if (Plan.At(Cell + Way) == EGloamCell::Passage) { return true; }
	}
	return false;
}

// Puts down a piece unless it would stand in a kept place or cut the floor in two.
bool AGloamFloorBuilder::TryPiece(FGloamFlowGrid& Grid, const FPiece& Piece, const FVector& At, float Yaw, float Scale)
{
	const FVector Size = Piece.Size * Scale;
	const FIntPoint Cell = Facts.WorldToCell(At);
	if (!Plan.IsOpen(Cell)) { return false; }
	if (Piece.bSolid && PlaceNook == INDEX_NONE)
	{
		GloamSetPieces::FScene Scene{ Plan, Facts, Biome, Rng, Grid, Taken, KeepOpen };
		if (!GloamSetPieces::Claim(Scene, Size, At, Yaw)) { return false; }
	}
	if (Piece.bSolid)
	{
		const double High = FMath::Max(Size.Z, 60.0);
		AddBlock(At + FVector(0.0, 0.0, High * 0.5), FVector(Size.X * 0.47, Size.Y * 0.47, High * 0.5), Yaw);
	}
	Place(Piece.Mesh, At, Yaw, FVector(Scale), static_cast<float>(Size.Z), static_cast<float>(FMath::Max(Size.X, Size.Y) * 0.5));
	return true;
}

// A stretch of inner wall on the line between two cells.
bool AGloamFloorBuilder::TryEdge(FGloamFlowGrid& Grid, const FPiece& Piece, const FIntPoint& A, const FIntPoint& B)
{
	if (Plan.At(A) != EGloamCell::Room || Plan.At(B) != EGloamCell::Room || KeepOpen.Contains(A) || KeepOpen.Contains(B)) { return false; }
	const FGloamFlowGrid::FMark Before = Grid.Save();
	Grid.BlockEdge(A, B);
	if (!Grid.IsWhole(Facts.Start)) { Grid.Restore(Before); return false; }
	const FVector At = (Facts.CellToWorld(A) + Facts.CellToWorld(B)) * 0.5;
	const float Yaw = A.X != B.X ? 180.f : -90.f;           // the face that is lit towards the camera
	const FVector Along = A.X != B.X ? FVector::RightVector : FVector::ForwardVector;
	for (int32 Index = -1; Index <= 1; ++Index) { Grid.AddDisc(At + Along * (Piece.Size.Y * 0.36 * Index), 48.f); }
	AddBlock(At + FVector(0.0, 0.0, Piece.Size.Z * 0.5), Piece.Size * 0.5, Yaw);
	const FVector Real(40.0, 400.0, 320.0);                 // walls are the only pieces used here, apart from bookcases
	const FVector Own = Piece.Mesh == FName(TEXT("SM_Halls_Bookcase")) ? FVector(60.0, 220.0, 260.0) : Real;
	Place(Piece.Mesh, At, Yaw, Piece.Size / Own, static_cast<float>(Piece.Size.Z), 150.f);
	return true;
}

bool AGloamFloorBuilder::TryPillar(FGloamFlowGrid& Grid, const FIntPoint& Corner)
{
	// The four cells around that grid corner.
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FIntPoint Cell = Corner - FIntPoint(Index % 2, Index / 2);
		if (Plan.At(Cell) != EGloamCell::Room || TouchesPassage(Cell) || KeepOpen.Contains(Cell) || Cell == Plan.Start || Cell == Plan.Exit) { return false; }
	}
	const FVector At = CornerAt(Corner);
	if (NearestLamp(At) < 260.0) { return false; }
	const FName Mesh = Biome == EGloamBiome::DrownedHalls ? FName(TEXT("SM_Pillar")) : Part(TEXT("Pillar"));
	Place(Mesh, At, 0.f, FVector::OneVector, 320.f, 46.f);
	AddBlock(At + FVector(0.0, 0.0, 160.0), FVector(36.0, 36.0, 160.0));
	Grid.AddDisc(At, 46.f);
	Grid.BlockCorner(Corner);
	return true;
}

// The skyline sculpture is sometimes behind a wall. Its smaller counterpart sits in a lit
// bay near the landing. Keep the centre of a wall cell open and the entire stand within
// the cell. In a very large room try an island off to either side of the camera instead.
bool AGloamFloorBuilder::PutAtlasStand(FGloamFlowGrid& Grid, const FGloamRoom& Room, const TArray<FSpot>& Far)
{
	using namespace GloamFloorBuilderLocal;
	if (AtlasLamp.IsNone() || Flames.Num() >= MaxLamps || Facts.Below.Journey == EGloamJourney::Barge) { return false; }
	const FName Statue = GloamHdStone::Landmark(Biome);
	if (Statue != GloamAtlas::Landmark(Biome)) { return false; }

	const FVector Start = Facts.CellToWorld(Plan.Start);
	const FSpot* Wall = nullptr;
	double Best = TNumericLimits<double>::Max();
	for (const FSpot& Spot : Far)
	{
		if (Taken.Contains(Spot.Cell) || KeepOpen.Contains(Spot.Cell) || !Plan.Levels.IsSame(Spot.Cell, Plan.Start)) { continue; }
		const FVector Off = StandAt(Spot, 128.f) - Start;
		// The camera looks along +X,+Y. A stand above the hero is soon cut off by
		// the top of the screen. A stand to either side has much more room.
		const double Score = Off.Size2D() + 0.38 * FMath::Abs(Off.X + Off.Y);
		if (Score < Best) { Best = Score; Wall = &Spot; }
	}

	const FLook& Look = LookNow(Biome, false);
	auto Illuminate = [this, &Look](const FVector& At, const FVector& TowardRoom)
	{
		const FVector Flame = At + TowardRoom * 112.0 + FVector(0.0, 0.0, 182.0);
		AddLamp(Flame, Look.Lamp, Look.Candela, 1150.f, true);
		Flames.Add(Flame);
		AtlasWicks.Add(At + FVector(0.0, 0.0, 207.0));
		Taken.Add(Facts.WorldToCell(At));
	};

	// On a 16:9 view the right diagonal lands behind the diamond map.
	// Inset only that stand, within its original cell. Its rotated footprint
	// extends 90 cm on each world axis. Cell centres within 106 cm of its
	// local axes are blocked by Claim, so an island keeps its occupied
	// centre (64 * sqrt(2) = 91) and a wall bay stays open (82 * sqrt(2) = 116).
	const FIntPoint MapCell = Plan.Start + FIntPoint(-1, 1);
	auto Island = [&](FIntPoint Cell, double Inset)
	{
		if (!Room.Cells.Contains(Cell) || Taken.Contains(Cell) || KeepOpen.Contains(Cell) || TouchesPassage(Cell)
			|| Plan.At(Cell) != EGloamCell::Room || !Plan.Levels.IsSame(Cell, Plan.Start)) { return false; }
		const FPiece Idol{ Statue, FVector(230.0, 230.0, 400.0), true };
		const FVector At = Facts.CellToWorld(Cell) + FVector(Inset, -Inset, 0.0);
		if (!TryPiece(Grid, Idol, At, 225.f, 0.55f)) { return false; }
		Illuminate(At, FVector(-0.707, -0.707, 0.0));
		return true;
	};
	if (Best > 870.0 && Plan.Style != EGloamFloorStyle::Arena)
	{
		const int32 Side = (Facts.Seed & 1) != 0 ? -1 : 1;
		for (const int32 Sign : { Side, -Side })
		{
			const FIntPoint Cell = Plan.Start + FIntPoint(Sign, -Sign);
			if (Island(Cell, Cell == MapCell ? 64.0 : 0.0)) { return true; }
		}
	}
	if (!Wall) { return false; }
	if (Wall->Cell == MapCell && Plan.Style != EGloamFloorStyle::Arena && Island(MapCell, 82.0)) { return true; }

	const FVector At = StandAt(*Wall, 128.f);
	const float Yaw = FacingYaw[Wall->Side];
	GloamSetPieces::FScene Scene{ Plan, Facts, Biome, Rng, Grid, Taken, KeepOpen };
	if (!GloamSetPieces::Claim(Scene, FVector(128.0, 298.0, 220.0), At, Yaw)) { return false; }
	Place(Statue, At, Yaw, FVector(0.55), 220.f, 64.f);
	AddBlock(At + FVector(0.0, 0.0, 110.0), FVector(55.0, 55.0, 110.0));
	for (const float Side : { -1.f, 1.f })
	{
		const FVector Beside = StandAt(*Wall, 128.f, Side * 108.f);
		Place(AtlasLamp, Beside, Yaw, FVector(0.78));
		AddBlock(Beside + FVector(0.0, 0.0, 45.0), FVector(20.0, 23.0, 45.0));
	}
	Illuminate(At, -Flat(Ways[Wall->Side]));
	return true;
}

void AGloamFloorBuilder::PutLantern(FGloamFlowGrid& Grid, const FSpot& Spot)
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	const FVector At = StandAt(Spot, 60.f);
	const bool bSculpture = !AtlasLamp.IsNone() && Spot.Side < 2 && Flames.Num() % 3 != 1;
	if (bSculpture)
	{
		// The low plinth puts the new fixture at the same flame height as a stock stand.
		Place(TEXT("SM_CornerLow"), At, FacingYaw[Spot.Side], FVector(1.0, 1.0, 1.45));
		Place(AtlasLamp, At + FVector(0.0, 0.0, 101.0), FacingYaw[Spot.Side], FVector::OneVector, 116.f, 50.f);
		AtlasWicks.Add(At + FVector(0.0, 0.0, 203.0));
	}
	else
	{
		const FName Mesh = Biome == EGloamBiome::DrownedHalls ? FName(TEXT("SM_LanternStand")) : Part(TEXT("Light"));
		Place(Mesh, At, FacingYaw[Spot.Side], FVector::OneVector, 220.f, 30.f);
	}
	AddBlock(At + FVector(0.0, 0.0, 110.0), FVector(22.0, 22.0, 110.0));
	Grid.AddDisc(At, 32.f);
	// Beside the stand rather than inside it, or the stand would shade its own light.
	const FVector Flame = At - Flat(Ways[Spot.Side]) * 48.0 + FVector(0.0, 0.0, 205.0);
	AddLamp(Flame, Flames.Num() % 3 == 2 ? Look.LampB : Look.Lamp, Look.Candela, 1200.f, true);
	Flames.Add(Flame);
	Taken.Add(Spot.Cell);
}

// Up to three things side by side against the wall. The middle of the cell stays free to walk through.
void AGloamFloorBuilder::PutBreaks(const FSpot& Spot, int32 Count)
{
	using namespace GloamFloorBuilderLocal;
	if (KeepOpen.Contains(Spot.Cell)) { return; }
	static const float Asides[3] = { -112.f, 0.f, 112.f };
	const int32 First = Rng.RandRange(0, 2);
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	for (int32 Index = 0; Index < FMath::Min(Count, 3); ++Index)
	{
		FGloamBreakSpot& Made = Breaks.AddDefaulted_GetRef();
		Made.Kind = Rng.FRand() < 0.5f ? EGloamBreakable::Crate : (bHalls || Rng.FRand() < 0.2f ? EGloamBreakable::Urn : EGloamBreakable::Native);
		Made.Scale = Made.Kind == EGloamBreakable::Crate ? Rng.FRandRange(0.86f, 1.02f) : Rng.FRandRange(0.8f, 1.1f);
		Made.At = StandAt(Spot, 96.f, Asides[(First + Index) % 3] + Rng.FRandRange(-8.f, 8.f));
		Made.Yaw = FacingYaw[Spot.Side] + Rng.FRandRange(-14.f, 14.f);
	}
	Taken.Add(Spot.Cell);
}

// ---------------------------------------------------------------- Furnishing

void AGloamFloorBuilder::ListSpots(const FGloamRoom& Room, TArray<FSpot>& OutFar, TArray<FSpot>& OutNear) const
{
	using namespace GloamFloorBuilderLocal;
	for (const FIntPoint& Cell : Room.Cells)
	{
		if (Taken.Contains(Cell) || TouchesPassage(Cell)) { continue; }
		for (int32 Side = 0; Side < 4; ++Side)
		{
			if (Plan.At(Cell + Ways[Side]) != EGloamCell::Void) { continue; }
			(Side < 2 ? OutFar : OutNear).Add({ Cell, Side });
			break;
		}
	}
}

void AGloamFloorBuilder::DressSet(FGloamFlowGrid& Grid, const FGloamRoom& Room, const TArray<FSpot>& Far, const TArray<FSpot>& Near)
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	const FVector Heart = Facts.CellToWorld(Room.Centre);
	FIntPoint Low(MAX_int32, MAX_int32);
	for (const FIntPoint& C : Room.Cells) { Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y)); }

	auto PutGlow = [&](const FVector& At, float Candela, float Radius)
	{
		if (GlowLights++ < MaxGlow) { AddLamp(At, Look.Glow, Candela * Look.GlowPower, Radius, false); }
	};
	auto LeanOn = [&](const FSpot& Spot, const FPiece& Piece, float Scale)
	{
		if (Taken.Contains(Spot.Cell)) { return false; }
		if (!TryPiece(Grid, Piece, StandAt(Spot, Piece.Size.X * Scale), FacingYaw[Spot.Side], Scale)) { return false; }
		Taken.Add(Spot.Cell);
		return true;
	};

	switch (Room.Set)
	{
	case EGloamRoomSet::Statues:
	{
		int32 Left = FMath::Clamp(Room.Cells.Num() / 6, 2, 8);
		for (const FSpot& Spot : Far)
		{
			// Every other place along the wall, so they stand in a rhythm.
			if (Left <= 0) { break; }
			if ((Spot.Cell.X + Spot.Cell.Y) % 2 == 0 && LeanOn(Spot, PickTall(Rng), Rng.FRandRange(0.94f, 1.08f))) { --Left; }
		}
		for (const FSpot& Spot : Near)
		{
			if (Left <= 0) { break; }
			if ((Spot.Cell.X + Spot.Cell.Y) % 2 == 0 && LeanOn(Spot, PickLow(Rng), 0.9f)) { --Left; }
		}
		break;
	}

	case EGloamRoomSet::Row:
	{
		int32 Left = FMath::Clamp(Room.Cells.Num() / 7, 2, 7);
		const int32 Side = Far.Num() > 0 ? Far[0].Side : 0;
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			for (const FSpot& Spot : Far)
			{
				if (Left <= 0) { break; }
				if ((Spot.Side == Side) != (Pass == 0)) { continue; }
				FPiece Piece = PickBig(Rng);
				if (!LeanOn(Spot, Piece, 0.92f)) { continue; }
				PutGlow(StandAt(Spot, 330.f) + FVector(0.0, 0.0, 90.0), 11.f, 560.f);
				--Left;
			}
		}
		break;
	}

	case EGloamRoomSet::Shelves:
	{
		// Rows two cells apart, with a gap in every fourth place that shifts from row to row.
		const bool bAlongY = Rng.FRand() < 0.5f;
		FPiece Shelf = bHalls ? FPiece{ TEXT("SM_Halls_Bookcase"), FVector(62.0, 330.0, 225.0), true } : Partition(170.f);
		for (const FIntPoint& C : Room.Cells)
		{
			const int32 Lane = bAlongY ? C.X - Low.X : C.Y - Low.Y;
			const int32 Along = bAlongY ? C.Y - Low.Y : C.X - Low.X;
			if (Lane % 2 != 1 || (Along + Lane) % 4 == 0 || TouchesPassage(C)) { continue; }
			TryEdge(Grid, Shelf, C, C + (bAlongY ? FIntPoint(1, 0) : FIntPoint(0, 1)));
		}
		break;
	}

	case EGloamRoomSet::Maze:
	{
		for (const FIntPoint& C : Room.Cells)
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (Rng.FRand() < 0.36f && !TouchesPassage(C)) { TryEdge(Grid, Partition(Rng.FRandRange(105.f, 150.f)), C, C + Ways[Side]); }
			}
		}
		break;
	}

	case EGloamRoomSet::Ring:
	{
		const int32 Count = 7;
		const float Turn = Rng.FRandRange(0.f, 360.f);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FRotator Spin(0.f, Turn + 360.f * Index / Count, 0.f);
			TryPiece(Grid, PickTall(Rng), Heart + Spin.Vector() * 610.0, Spin.Yaw + 180.f, Rng.FRandRange(0.8f, 1.1f));
		}
		PutGlow(Heart + FVector(0.0, 0.0, 150.0), 30.f, 900.f);
		for (int32 Index = 0; Index < 4; ++Index)
		{
			TryPiece(Grid, PickClutter(Rng), Heart + FRotator(0.f, 90.f * Index + 30.f, 0.f).Vector() * Rng.FRandRange(150.f, 360.f), Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.7f, 1.1f));
		}
		break;
	}

	case EGloamRoomSet::Machine:
	{
		FPiece Great = Biome == EGloamBiome::DrownedHalls ? FPiece{ TEXT("SM_Telescope"), FVector(240.0, 120.0, 200.0), true } : PickBig(Rng);
		if (TryPiece(Grid, Great, Heart, 225.f, 1.45f))
		{
			Taken.Add(Room.Centre);
			PutGlow(Heart + FVector(-190.0, -190.0, 130.0), 26.f, 800.f);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const FRotator Spin(0.f, 90.f * Index + 45.f, 0.f);
				if (Rng.FRand() < 0.75f) { TryPiece(Grid, Index % 2 == 0 ? PickLow(Rng) : PickClutter(Rng), Heart + Spin.Vector() * Rng.FRandRange(500.f, 560.f), Spin.Yaw + 180.f, 0.85f); }
			}
		}
		break;
	}

	case EGloamRoomSet::Bridge:
		// The chasm is in the layout already. Lamps at the crossing are enough to find it.
		for (const FIntPoint& C : Room.Cells)
		{
			int32 Edges = 0;
			for (const FIntPoint& Way : Ways) { Edges += Plan.At(C + Way) == EGloamCell::Blocked ? 1 : 0; }
			if (Edges == 2 && !TouchesPassage(C)) { PutGlow(Facts.CellToWorld(C) + FVector(0.0, 0.0, 110.0), 10.f, 520.f); }
		}
		break;

	case EGloamRoomSet::Shrine:
		for (int32 Index = 0; Index < 4; ++Index)
		{
			TryPillar(Grid, Room.Centre + FIntPoint(Index % 2 == 0 ? -1 : 2, Index / 2 == 0 ? -1 : 2));
			TryPiece(Grid, PickClutter(Rng), Heart + FRotator(0.f, 90.f * Index + 20.f, 0.f).Vector() * 330.0, Rng.FRandRange(0.f, 360.f), 0.8f);
		}
		break;

	case EGloamRoomSet::Nest:
		for (int32 Index = 0; Index < 7; ++Index)
		{
			const FVector At = Heart + FRotator(0.f, Rng.FRandRange(0.f, 360.f), 0.f).Vector() * Rng.FRandRange(180.f, 620.f);
			if (!Taken.Contains(Facts.WorldToCell(At))) { TryPiece(Grid, PickClutter(Rng), At, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.8f, 1.5f)); }
		}
		for (int32 Index = 0; Index < Far.Num() && Index < 2; ++Index) { LeanOn(Far[Index], PickLow(Rng), 1.1f); }
		for (int32 Index = 2; Index < Far.Num() && Index < 5; ++Index) { PutBreaks(Far[Index], 3); }
		PutGlow(Heart + FVector(0.0, 0.0, 120.0), 14.f, 700.f);
		break;

	case EGloamRoomSet::Pool:
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const FVector At = Heart + FRotator(0.f, 60.f * Index + Rng.FRandRange(0.f, 40.f), 0.f).Vector() * Rng.FRandRange(260.f, 560.f);
			if (!Taken.Contains(Facts.WorldToCell(At))) { TryPiece(Grid, PickClutter(Rng), At, Rng.FRandRange(0.f, 360.f), Rng.FRandRange(0.7f, 1.2f)); }
		}
		PutGlow(Heart + FVector(0.0, 0.0, 70.0), 18.f, 900.f);
		break;

	case EGloamRoomSet::Colonnade:
		for (const FIntPoint& C : Room.Cells)
		{
			if ((C.X - Low.X) % 3 == 2 && (C.Y - Low.Y) % 3 == 2) { TryPillar(Grid, C); }
		}
		break;

	case EGloamRoomSet::Store:
	{
		int32 Left = 3;
		for (const TArray<FSpot>* Spots : { &Far, &Near })
		{
			for (const FSpot& Spot : *Spots)
			{
				if (Left <= 0 || Taken.Contains(Spot.Cell)) { continue; }
				PutBreaks(Spot, Rng.RandRange(2, 3));
				--Left;
			}
		}
		break;
	}

	default:
		break;
	}
}

void AGloamFloorBuilder::FurnishRoom(FGloamFlowGrid& Grid, int32 RoomIndex)
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	const bool bCave = Plan.Style == EGloamFloorStyle::SiltCaves;
	const bool bArena = Plan.Style == EGloamFloorStyle::Arena && RoomIndex == 0;
	const FGloamRoom& Room = Plan.Rooms[RoomIndex];
	const int32 Size = Room.Cells.Num();

	if (RoomIndex == 0 && !Sight.Id.IsNone())
	{
		// The largest thing of the floor takes its ground first.
		GloamSetPieces::FScene First{ Plan, Facts, Biome, Rng, Grid, Taken, KeepOpen };
		GloamSightRules::Dress(First, Sight);
	}
	const FGloamRoomRecipe* Recipe = Recipes.IsValidIndex(RoomIndex) ? &Recipes[RoomIndex] : nullptr;

	TArray<FSpot> Far;                                      // along the tall walls: anything may stand here
	TArray<FSpot> Near;                                     // along the low walls: only low things
	ListSpots(Room, Far, Near);
	Shuffle(Far, Rng);
	Shuffle(Near, Rng);

	// Lanterns.
	int32 WantedLamps = bCave ? FMath::Clamp(Size / 24, 1, 3) : FMath::Clamp(FMath::RoundToInt32(Size / 15.f), 1, 6);
	if (RoomIndex == Plan.StartRoom && PutAtlasStand(Grid, Room, Far)) { --WantedLamps; }
	for (const TArray<FSpot>* Spots : { &Far, &Near })
	{
		for (const FSpot& Spot : *Spots)
		{
			if (WantedLamps <= 0 || Flames.Num() >= MaxLamps) { break; }
			if (Taken.Contains(Spot.Cell) || KeepOpen.Contains(Spot.Cell) || NearestLamp(Facts.CellToWorld(Spot.Cell)) < 1150.0) { continue; }
			PutLantern(Grid, Spot);
			--WantedLamps;
		}
	}

	// The first things a new hero sees are two crates to open, beside the arrival plate.
	if (RoomIndex == Plan.StartRoom)
	{
		for (const TArray<FSpot>* Spots : { &Far, &Near })
		{
			for (const FSpot& Spot : *Spots)
			{
				if (Breaks.Num() > 0 || Taken.Contains(Spot.Cell) || KeepOpen.Contains(Spot.Cell)) { continue; }
				PutBreaks(Spot, 3);
				for (FGloamBreakSpot& Made : Breaks) { Made.Kind = EGloamBreakable::Crate; }
			}
		}
	}

	const int32 FirstThing = SetPlan.Things.Num();
	const int32 FirstGlow = SetPlan.Glows.Num();
	GloamSetPieces::FScene Scene{ Plan, Facts, Biome, Rng, Grid, Taken, KeepOpen };
	if (bArena)
	{
		// The fight needs an empty floor: what there is stands at the rim, or hangs over it.
		GloamSetPieces::DressArena(Scene, Facts.BossKind, SetPlan);
		PlaceSet(FirstThing, FirstGlow);
		return;
	}

	if (GloamCity::Furnish(Scene, RoomIndex, SetPlan))          // a house of the city: nothing else goes in there
	{
		PlaceSet(FirstThing, FirstGlow);
		return;
	}

	const FName Middle = Recipe ? Recipe->Of(EGloamRoomPart::Middle) : FName();
	const bool bMade = GloamRecipes::IsPiece(Middle) ? GloamPieceRules::Dress(Scene, RoomIndex, Middle, SetPlan, PieceWorks) : GloamSetPieces::Dress(Scene, RoomIndex, SetPlan);
	if (bMade) { PlaceSet(FirstThing, FirstGlow); }
	else if (!Recipe || !Recipe->IsBare()) { DressSet(Grid, Room, Far, Near); }

	// Pillars one step in from a tall wall, in large plain rooms.
	if (!bCave && !Room.bHub && Size >= 24 && Room.Set == EGloamRoomSet::None)
	{
		int32 Pillars = 1 + Size / 40;
		for (const FSpot& Spot : Far)
		{
			if (Pillars <= 0) { break; }
			if (!Taken.Contains(Spot.Cell) && TryPillar(Grid, Spot.Cell)) { --Pillars; Taken.Add(Spot.Cell); }
		}
	}

	// Things to break, in small groups. A few places are left for the rest.
	const int32 Rooms = FMath::Max(1, Plan.Rooms.Num());
	int32 Share = FMath::DivideAndRoundUp(FMath::Max(0, BreaksWanted - Breaks.Num()), Rooms - RoomIndex);
	Share = FMath::Min(Share + Rng.RandRange(-1, 2), 9);
	for (const TArray<FSpot>* Spots : { &Far, &Near })
	{
		for (const FSpot& Spot : *Spots)
		{
			if (Share <= 0 || Breaks.Num() >= 70) { break; }
			if (Taken.Contains(Spot.Cell) || KeepOpen.Contains(Spot.Cell)) { continue; }
			const int32 Group = FMath::Min(Share, Rng.RandRange(1, 3));
			PutBreaks(Spot, Group);
			Share -= Group;
		}
	}

	if (Recipe && !Recipe->Of(EGloamRoomPart::Edge).IsNone())
	{
		const int32 NextThing = SetPlan.Things.Num();
		const int32 NextGlow = SetPlan.Glows.Num();
		int32 Turn = RoomIndex;
		const auto PartName = [this, &Turn](const TCHAR* Name) { return Biome == EGloamBiome::DrownedHalls && !bHome ? HallsPart(Name, Turn++) : Part(Name); };
		GloamRecipes::DressState(Scene, RoomIndex, *Recipe, PartName, SetPlan);
		if (Room.Set != EGloamRoomSet::Theatre && Room.Set != EGloamRoomSet::MirrorHall) { GloamRecipes::DressEdge(Scene, RoomIndex, *Recipe, PartName, SetPlan); }
		PlaceSet(NextThing, NextGlow);
	}
	else if (Room.Set != EGloamRoomSet::Theatre && Room.Set != EGloamRoomSet::MirrorHall) { LineWalls(Grid, Room, Far, Near); }

	// Growth creeps in from the edges, with its own light.
	int32 WantedGrowth = FMath::RoundToInt32(Size / (bCave ? 11.f : 17.f) * Look.GrowthShare);
	const bool bTeal = Biome == EGloamBiome::DrownedHalls;
	for (const TArray<FSpot>* Spots : { &Near, &Far })
	{
		for (const FSpot& Spot : *Spots)
		{
			if (WantedGrowth <= 0) { break; }
			if (Taken.Contains(Spot.Cell)) { continue; }
			const float Scale = Rng.FRandRange(0.75f, 1.2f);
			const FVector At = StandAt(Spot, 120.f * Scale, Rng.FRandRange(-90.f, 90.f));
			Place(bTeal ? FName(TEXT("SM_GrowthCluster")) : Part(TEXT("Clutter")), At, Rng.FRandRange(0.f, 360.f), FVector(Scale));
			if (GlowLights++ < MaxGlow) { AddLamp(At + FVector(0.0, 0.0, 95.0), Look.Glow, 7.f * Look.GlowPower, 480.f, false); }
			Taken.Add(Spot.Cell);
			--WantedGrowth;
		}
	}
}

// What a set piece planned.
void AGloamFloorBuilder::PlaceSet(int32 FirstThing, int32 FirstGlow)
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	for (int32 Index = FirstThing; Index < SetPlan.Things.Num(); ++Index)
	{
		const FGloamSetThing& One = SetPlan.Things[Index];
		// Two things are asked for by the name they have in the halls and look at home everywhere.
		FName Mesh = One.Mesh;
		if (!bHalls && Mesh == FName(TEXT("SM_Pillar"))) { Mesh = Part(TEXT("Pillar")); }
		if (!bHalls && Mesh == FName(TEXT("SM_GrowthTall"))) { Mesh = Part(TEXT("Tall")); }
		if (One.bSolid)
		{
			const double High = FMath::Max(One.Size.Z, 60.0);
			AddBlock(One.At + FVector(0.0, 0.0, High * 0.5), FVector(One.Size.X * 0.47, One.Size.Y * 0.47, High * 0.5), One.Yaw);
		}
		else if (Mesh == FName(TEXT("SM_WhaleRib")))
		{
			const FVector Aside = FRotator(0.f, One.Yaw, 0.f).RotateVector(FVector::RightVector) * One.Size.Y * 0.45;
			for (const double Side : { -1.0, 1.0 }) { AddBlock(One.At + Aside * Side + FVector(0.0, 0.0, 90.0), FVector(24.0, 24.0, 90.0), One.Yaw); }
		}
		Place(Mesh, One.At, One.Yaw, One.Scale, One.bHangs ? 0.f : static_cast<float>(One.Size.Z), static_cast<float>(FMath::Max(One.Size.X, One.Size.Y) * 0.5));
	}
	for (int32 Index = FirstGlow; Index < SetPlan.Glows.Num(); ++Index)
	{
		const FGloamSetGlow& One = SetPlan.Glows[Index];
		if (GlowLights++ < MaxGlow) { AddLamp(One.At, bHome || Index % 2 == 0 ? Look.Glow : Look.Lamp, One.Candela * Look.GlowPower, One.Radius, false); }
	}
}

// Furniture in groups along the walls, one idea for each room, with a gap after every group. The middle stays a way through.
void AGloamFloorBuilder::LineWalls(FGloamFlowGrid& Grid, const FGloamRoom& Room, const TArray<FSpot>& Far, const TArray<FSpot>& Near)
{
	using namespace GloamFloorBuilderLocal;
	enum class EStand : uint8 { Big, Tall, Low, Clutter };
	static const EStand Themes[5][3] =
	{
		{ EStand::Low, EStand::Big, EStand::Low },              // a place to work
		{ EStand::Tall, EStand::Low, EStand::Tall },            // a place to look at something
		{ EStand::Clutter, EStand::Tall, EStand::Clutter },     // left alone for a long time
		{ EStand::Big, EStand::Clutter, EStand::Big },          // stores
		{ EStand::Low, EStand::Clutter, EStand::Low }           // a place to sit
	};
	const int32 Theme = Rng.RandRange(0, 4);
	int32 Left = FMath::Clamp(Room.Cells.Num() / (Room.Set == EGloamRoomSet::None ? 4 : 7), 2, 12);
	for (const TArray<FSpot>* Spots : { &Far, &Near })
	{
		TArray<FSpot> Line = *Spots;
		// Along each wall in turn, so that neighbours in the list are neighbours in the room.
		Line.Sort([](const FSpot& A, const FSpot& B)
		{
			if (A.Side != B.Side) { return A.Side < B.Side; }
			const int32 RowA = A.Side % 2 == 0 ? A.Cell.X : A.Cell.Y;
			const int32 RowB = B.Side % 2 == 0 ? B.Cell.X : B.Cell.Y;
			if (RowA != RowB) { return RowA < RowB; }
			return A.Side % 2 == 0 ? A.Cell.Y < B.Cell.Y : A.Cell.X < B.Cell.X;
		});
		int32 Step = 0;
		for (const FSpot& Spot : Line)
		{
			if (Left <= 0) { return; }
			const int32 Place3 = Step++ % 4;
			if (Place3 == 3 || Taken.Contains(Spot.Cell)) { continue; }
			EStand Kind = Themes[Theme][Place3];
			if (Spots == &Near && Kind != EStand::Clutter)
			{
				if (Kind == EStand::Tall || Step % 3 != 0) { continue; }    // the low walls stay nearly bare: they are nearest to the camera
				Kind = EStand::Low;
			}
			const FPiece Piece = Kind == EStand::Big ? PickBig(Rng) : (Kind == EStand::Tall ? PickTall(Rng) : (Kind == EStand::Low ? PickLow(Rng) : PickClutter(Rng)));
			if (!TryPiece(Grid, Piece, StandAt(Spot, Piece.Size.X), FacingYaw[Spot.Side] + Rng.FRandRange(-5.f, 5.f), Rng.FRandRange(0.92f, 1.04f))) { continue; }
			Taken.Add(Spot.Cell);
			--Left;
		}
	}
}

// ---------------------------------------------------------------- The Mooring

void AGloamFloorBuilder::BuildMooring(FGloamFlowGrid& Grid)
{
	using namespace GloamFloorBuilderLocal;
	const FLook& Look = LookNow(Biome, bHome);
	// A rail on every edge of the raft.
	for (int32 Y = 0; Y < Plan.Height; ++Y)
	{
		for (int32 X = 0; X < Plan.Width; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (!Plan.IsOpen(Cell)) { continue; }
			for (int32 Side = 0; Side < 4; ++Side)
			{
				if (Plan.IsOpen(Cell + Ways[Side])) { continue; }
				const FVector At = Facts.CellToWorld(Cell) + Flat(Ways[Side]) * (HalfCell - 12.0);
				const bool bGap = Facts.bPractice ? GloamPractice::IsGap(Cell, Side) : Cell == GloamMooring::BoatCell && Side == GloamMooring::BoatSide;
				if (!bGap) { Place(TEXT("SM_Moor_Rail"), At, FacingYaw[Side]); }
				AddBlock(FVector(At.X, At.Y, BlockHeight * 0.5) + Flat(Ways[Side]) * 20.0, Ways[Side].X != 0 ? FVector(WallOut, HalfCell, BlockHeight * 0.5) : FVector(HalfCell, WallOut, BlockHeight * 0.5));
			}
		}
	}
	if (Facts.bPractice) { GloamPractice::Plan(Facts, SetPlan); }
	else { GloamMooring::Plan(Facts, SetPlan); }
	GloamSetPieces::FScene Scene{ Plan, Facts, Biome, Rng, Grid, Taken, KeepOpen };
	for (const FGloamSetThing& One : SetPlan.Things)
	{
		// Things that stand on the water beyond the rails need no ground.
		if (One.bSolid && Plan.IsOpen(Facts.WorldToCell(One.At)) && !GloamSetPieces::Claim(Scene, One.Size, One.At, One.Yaw))
		{
			UE_LOG(LogGloam, Warning, TEXT("The Mooring: %s stands in the way"), *One.Mesh.ToString());
		}
	}
	PlaceSet(0, SetPlan.Glows.Num());
	for (const FGloamSetGlow& One : SetPlan.Glows) { AddLamp(One.At, Lamps.Num() % 3 == 2 ? Look.LampB : Look.Lamp, One.Candela, One.Radius, One.Candela > 45.f); }
	for (int32 Y = -1; Y <= 1; ++Y)
	{
		for (int32 X = -1; X <= 1; ++X) { Place(TEXT("SM_Moor_Water"), FVector(4000.0 * X, 4000.0 * Y, -42.0), 0.f); }
	}
}

void AGloamFloorBuilder::FurnishRest(FGloamFlowGrid& Grid)
{
	using namespace GloamFloorBuilderLocal;

	// Passages: a lantern wherever the last one is out of sight.
	for (int32 Y = 0; Y < Plan.Height; ++Y)
	{
		for (int32 X = 0; X < Plan.Width; ++X)
		{
			const FIntPoint Cell(X, Y);
			if (Flames.Num() >= MaxLamps || Plan.At(Cell) != EGloamCell::Passage || NookOf(Cell) != INDEX_NONE) { continue; }
			if (Cell == Plan.GateOutside || NearestLamp(Facts.CellToWorld(Cell)) < 1900.0) { continue; }
			for (int32 Side = 0; Side < 2; ++Side)
			{
				if (Plan.IsOpen(Cell + Ways[Side])) { continue; }
				PutLantern(Grid, { Cell, Side });
				break;
			}
		}
	}

	// What is still missing stands together: at a wall while there is one free, else as a stack of three in the corner of a cell.
	const bool bHalls = Biome == EGloamBiome::DrownedHalls;
	for (int32 Index = 0; Index < 160 && Breaks.Num() < BreaksWanted; ++Index)
	{
		const FGloamRoom& Room = Plan.Rooms[Rng.RandRange(0, Plan.Rooms.Num() - 1)];
		if (Room.Cells.Num() == 0 || (Plan.Style == EGloamFloorStyle::Arena && Room.Cells.Num() > 60)) { continue; }
		TArray<FSpot> Far;
		TArray<FSpot> Near;
		ListSpots(Room, Far, Near);
		Far.Append(Near);
		Far.RemoveAll([this](const FSpot& Spot) { return KeepOpen.Contains(Spot.Cell); });
		if (Far.Num() > 2) { PutBreaks(Far[Rng.RandRange(0, Far.Num() - 1)], 3); continue; }

		const FIntPoint Cell = Room.Cells[Rng.RandRange(0, Room.Cells.Num() - 1)];
		if (Taken.Contains(Cell) || KeepOpen.Contains(Cell) || TouchesPassage(Cell) || Plan.At(Cell) != EGloamCell::Room) { continue; }
		const FVector Lean(Rng.FRand() < 0.5f ? -1.0 : 1.0, Rng.FRand() < 0.5f ? -1.0 : 1.0, 0.0);
		for (const FVector& Off : { FVector(142.0, 142.0, 0.0), FVector(44.0, 146.0, 0.0), FVector(146.0, 44.0, 0.0) })
		{
			const FVector At = Facts.CellToWorld(Cell) + Lean * Off;
			if (!Grid.IsFree(At, 60.f)) { continue; }
			FGloamBreakSpot& Made = Breaks.AddDefaulted_GetRef();
			Made.Kind = Rng.FRand() < 0.6f ? EGloamBreakable::Crate : (bHalls ? EGloamBreakable::Urn : EGloamBreakable::Native);
			Made.At = At;
			Made.Yaw = Rng.FRandRange(-16.f, 16.f);
			Made.Scale = Rng.FRandRange(0.84f, 0.98f);
		}
		Taken.Add(Cell);
	}
}

// ---------------------------------------------------------------- Facts

EGloamSurface AGloamFloorBuilder::SurfaceAt(const FVector& At) const
{
	const FIntPoint Cell = Facts.WorldToCell(At);
	return Facts.InGrid(Cell) && Ground.IsValidIndex(Facts.ToIndex(Cell)) ? Ground[Facts.ToIndex(Cell)] : EGloamSurface::Stone;
}

bool AGloamFloorBuilder::IsWet(const FIntPoint& Cell) const
{
	return Facts.InGrid(Cell) && Wet.IsValidIndex(Facts.ToIndex(Cell)) && Wet[Facts.ToIndex(Cell)];
}

// ---------------------------------------------------------------- Every frame

void AGloamFloorBuilder::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Clock += DeltaTime;

	if (GateSeat)
	{
		FVector At = GateSeat->GetRelativeLocation();
		const double Goal = bGateShut ? 0.0 : -GloamFloorBuilderLocal::GateDrop;
		if (!FMath::IsNearlyEqual(At.Z, Goal, 0.01))
		{
			At.Z = FMath::FInterpConstantTo(At.Z, Goal, double(DeltaTime), bGateShut ? 900.0 : 260.0);
			GateSeat->SetRelativeLocation(At);
		}
	}
	for (FNookState& Nook : Nooks)
	{
		if (!Nook.bOpen || !IsValid(Nook.Seat)) { continue; }
		FVector At = Nook.Seat->GetRelativeLocation();
		if (At.Z <= -332.0) { continue; }
		At.Z = FMath::FInterpConstantTo(At.Z, -332.0, double(DeltaTime), 190.0);
		Nook.Seat->SetRelativeLocation(At);
	}

	WatchTrials();
	DimLeft = FMath::Max(0.f, DimLeft - DeltaTime);
	const float Goal = DimLeft > 0.f ? DimScale : 1.f;
	if (!FMath::IsNearlyEqual(DimNow, Goal, 0.001f))
	{
		DimNow = FMath::FInterpConstantTo(DimNow, Goal, DeltaTime, 1.6f);
		SendLamps();
	}

	const AGloamWizard* Hero = Stage == EStage::Done ? AGloamWizard::Find(this) : nullptr;
	if (!Hero) { return; }
	// Flames near the hero waver a little. All others are too far away to notice.
	const FVector Here = Hero->GetActorLocation();
	if (Skin) { Skin->Follow(Here, IsWet(Facts.WorldToCell(Here))); }
	TickAtlasLamps(Here, DeltaTime);
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		if (!Lamps[Index] || LampStrength[Index] < 40.f || FVector::DistSquared2D(Lamps[Index]->GetRelativeLocation(), Here) > FMath::Square(2200.0)) { continue; }
		const float Waver = 1.f + 0.05f * FMath::Sin(Clock * 7.3f + Index * 1.7f) + 0.04f * FMath::Sin(Clock * 17.1f + Index * 2.9f);
		Lamps[Index]->SetIntensity(LampStrength[Index] * RoomLight * DimNow * HourLight * TuneLamp * Waver * (RoomLights ? RoomLights->LampShare(LampStrength[Index]) : 1.f));
	}
	TickTall(DeltaTime);
}

// Only nearby lamps emit loose ash, pages, spores, etc. The small number of
// local emitters share a low-rate clock. No per-lamp actor or tick is needed.
void AGloamFloorBuilder::TickAtlasLamps(const FVector& Here, float DeltaTime)
{
	if (AtlasWicks.IsEmpty()) { return; }
	AtlasBeat -= DeltaTime;
	if (AtlasBeat > 0.f) { return; }
	AtlasBeat = 0.29f;
	UGloamFx* Fx = UGloamFx::Get(this);
	const GloamAtlas::FLand* Land = GloamAtlas::Find(Biome);
	if (!Fx || !Land) { return; }
	const EGloamMote Kind = GloamAtlas::Drift(Biome);
	const FLinearColor Hue = FMath::Lerp(FLinearColor::White, Land->Glow, 0.55f);
	for (const FVector& Wick : AtlasWicks)
	{
		if (FVector::DistSquared(Wick, Here) > FMath::Square(1300.0)) { continue; }
		const double Phase = Clock * 2.9 + Wick.Y * 0.019;
		const FVector Wind(0.54 * FMath::Cos(Phase), 0.54 * FMath::Sin(Phase), 0.84);
		Fx->Motes(Kind, Wick, Wind, Kind == EGloamMote::Page ? 1 : 2, 74.f, 0.46f, 0.85f, Hue);
	}
}

// The hero must always be in view. Whatever tall thing comes between them and the camera sinks into the floor for that time;
// its blocking box stays where it is.
void AGloamFloorBuilder::TickTall(float DeltaTime)
{
	using namespace GloamFloorBuilderLocal;
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero) { return; }
	const FVector2D Here(Hero->GetActorLocation());
	const FVector2D Toward(-FMath::Cos(FMath::DegreesToRadians(double(GloamConst::CameraYaw))), -FMath::Sin(FMath::DegreesToRadians(double(GloamConst::CameraYaw))));
	for (FTall& Row : TallThings)
	{
		if (!Row.Sheet) { continue; }
		const FVector2D Off = FVector2D(Row.Full.GetTranslation()) - Here;
		float Goal = 0.f;
		if (!Row.Face.IsZero())
		{
			// A wall: where does the line from the hero to the camera cross it, and how high is that line there?
			const double Closing = Toward | Row.Face;
			const double Cross = FMath::Abs(Closing) > 0.1 ? (Off | Row.Face) / Closing : -1.0;
			const double Beside = FMath::Abs((Off - Toward * Cross) ^ Row.Face);
			if (Cross > 0.0 && Cross < 420.0 && Beside < Row.Radius + 130.0)
			{
				Goal = static_cast<float>(FMath::Max(0.0, Row.Height - FMath::Max(55.0, (Cross - 60.0) * ViewSlope)));
			}
		}
		else if (Off.SizeSquared() < FMath::Square(700.0))
		{
			const double Along = Off | Toward;
			const double Aside = FMath::Abs(Off ^ Toward);
			const double Nearest = FMath::Max(0.0, Along - Row.Radius);
			if (Along > 10.0 && Aside < Row.Radius + 48.0)
			{
				// Low enough that the line of sight to the hero's feet passes over it.
				const double Allowed = FMath::Max(50.0, Nearest * ViewSlope);
				Goal = static_cast<float>(FMath::Max(0.0, Row.Height - Allowed));
			}
		}
		if (FMath::IsNearlyEqual(Row.Sunk, Goal, 0.5f)) { continue; }
		Row.Sunk = FMath::FInterpConstantTo(Row.Sunk, Goal, DeltaTime, Goal > Row.Sunk ? 1500.f : 700.f);
		FTransform Now = Row.Full;
		Now.AddToTranslation(FVector(0.0, 0.0, -Row.Sunk));
		Row.Sheet->UpdateInstanceTransform(Row.Index, Row.Fix * Now, true, false, false);
	}
}

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamAtlasKitTest, "Gloamdelve.Atlas.Architecture",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamAtlasKitTest::RunTest(const FString& Parameters)
{
	// Both halves of every mixed kit must resolve to real packages.
	TSet<FName> Seen;
	for (int32 Index = 0; Index < GloamCount<EGloamBiome>(); ++Index)
	{
		for (const TCHAR* Role : GloamArchitecture::Roles)
		{
			const FName Mesh = GloamArchitecture::PartFor(static_cast<EGloamBiome>(Index), Role);
			if (Seen.Contains(Mesh)) { continue; }
			Seen.Add(Mesh);
			if (Mesh.IsNone() || !FPackageName::DoesPackageExist(FString(TEXT("/Game/Meshes/")) + Mesh.ToString()))
			{
				AddError(FString::Printf(TEXT("Region %d lacks %s (%s)"), Index + 1, Role, *Mesh.ToString()));
			}
		}
	}
	TestTrue(TEXT("Architecture draws on every kit"), Seen.Num() >= GloamAtlas::OldRegions * 12);

	FGloamLayout Floor;
	Floor.Width = Floor.Height = 8;
	Floor.Cells.Init(EGloamCell::Void, Floor.Width * Floor.Height);
	Floor.Seed = -23;
	const FIntPoint From(4,4);
	const FIntPoint West(-1,0);
	const FIntPoint South(0,-1);
	TSet<FIntPoint> Taken;
	auto Seat = [&]() { return GloamFloorBuilderLocal::Cutwater(Floor, From, West, Taken); };
	Floor.Cells[5 * Floor.Width + 2] = EGloamCell::Passage;
	TestEqual(TEXT("The second corner of a cutwater stays clear of passages"), Seat(), 0.f);
	Floor.Cells[5 * Floor.Width + 2] = EGloamCell::Void;
	Floor.Vault.Cells.Add(FIntPoint(3,4));
	TestEqual(TEXT("No cutwater at a vault door"), Seat(), 0.f);
	Floor.Vault.Cells.Reset();
	Floor.Secrets.AddDefaulted_GetRef().Cells.Add(FIntPoint(2,4));
	TestEqual(TEXT("No cutwater at a secret chamber"), Seat(), 0.f);
	Floor.Secrets.Reset();
	TestTrue(TEXT("Rejected locations remain untouched"), Taken.IsEmpty());
	const float Span = Seat();
	TestTrue(TEXT("A short pier in a clear bay"), Span >= 258.f && Span <= 486.f && Taken.Num() == 4);
	TestEqual(TEXT("The next wall cannot claim the same space"), GloamFloorBuilderLocal::Cutwater(Floor, FIntPoint(2,6), South, Taken), 0.f);
	Taken.Reset();
	TestEqual(TEXT("A saved floor has the same supports"), Seat(), Span);
	return true;
}
#endif
