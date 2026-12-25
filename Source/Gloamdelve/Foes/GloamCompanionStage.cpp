#include "Foes/GloamCompanionStage.h"

#include "Foes/GloamCompanion.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"

namespace GloamCompanionStageLocal
{
	const FVector Below(0.0, 0.0, -9000.0);        // under everything that is ever drawn
	constexpr float PictureEvery = 1.f / 30.f;     // half of the pictures of the screen: it breathes, it does not fight
}

AGloamCompanionStage::AGloamCompanionStage()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Floor = CreateDefaultSubobject<USceneComponent>(TEXT("Floor"));
	SetRootComponent(Floor);

	Eye = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("Eye"));
	Eye->SetupAttachment(Floor);
	Eye->FOVAngle = 30.f;
	Eye->bCaptureEveryFrame = false;
	Eye->bCaptureOnMovement = false;
	Eye->bAlwaysPersistRenderingState = true;
	Eye->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Eye->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	// One body and two lamps: everything that is meant for whole rooms stays out, it would cost as much as the room.
	Eye->ShowFlags.SetLumenGlobalIllumination(false);
	Eye->ShowFlags.SetLumenReflections(false);
	Eye->ShowFlags.SetFog(false);
	Eye->ShowFlags.SetVolumetricFog(false);
	Eye->ShowFlags.SetAtmosphere(false);
	Eye->ShowFlags.SetMotionBlur(false);
	Eye->ShowFlags.SetBloom(false);
	Eye->ShowFlags.SetDecals(false);
	Eye->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	Eye->PostProcessSettings.AutoExposureMinBrightness = 0.5f;
	Eye->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	Eye->PostProcessSettings.AutoExposureMaxBrightness = 0.5f;

	const auto Lamp = [Floor](UPointLightComponent* Light, const FVector& At, const FLinearColor& Colour, float Strength)
	{
		Light->SetupAttachment(Floor);
		Light->SetRelativeLocation(At);
		Light->SetLightColor(Colour);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(Strength);
		Light->SetAttenuationRadius(900.f);
		Light->SetCastShadows(false);
	};
	Key = CreateDefaultSubobject<UPointLightComponent>(TEXT("Key"));
	Lamp(Key, FVector(230.0, -170.0, 210.0), FLinearColor(1.f, 0.80f, 0.56f), 34.f);
	Rim = CreateDefaultSubobject<UPointLightComponent>(TEXT("Rim"));
	Lamp(Rim, FVector(-170.0, 150.0, 190.0), FLinearColor(0.32f, 0.62f, 0.80f), 26.f);
}

void AGloamCompanionStage::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Figure) { Figure->Destroy(); }
	Figure = nullptr;
	Super::EndPlay(Reason);
}

AGloamCompanionStage* AGloamCompanionStage::Open(UWorld* World)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamCompanionStage* Stage = World->SpawnActor<AGloamCompanionStage>(StaticClass(), GloamCompanionStageLocal::Below, FRotator::ZeroRotator, Params);
	if (!Stage) { return nullptr; }
	Stage->Target = NewObject<UTextureRenderTarget2D>(Stage);
	Stage->Target->ClearColor = FLinearColor(0.006f, 0.009f, 0.012f, 1.f);
	// Without an alpha of its own, which the eye would leave empty and the page would take for glass.
	Stage->Target->InitCustomFormat(PictureWide, PictureHigh, PF_FloatR11G11B10, true);
	Stage->Target->UpdateResourceImmediate(true);
	Stage->Eye->TextureTarget = Stage->Target;
	return Stage;
}

void AGloamCompanionStage::Show(EGloamCompanion Who, bool bKnown)
{
	if (Shown == Who && bLit == bKnown && Figure) { return; }
	Shown = Who;
	bLit = bKnown;
	bSeen = false;
	Clock = 0.f;
	if (Figure) { Figure->Destroy(); }
	Eye->ShowOnlyActors.Reset();
	Figure = AGloamCompanion::Bring(GetWorld(), Who, AGloamCompanion::EPost::Model, GetActorLocation(), 0.f);
	if (!Figure) { return; }
	Eye->ShowOnlyActors.Add(Figure);
	// Somebody unknown is a shape against a cold light, no more.
	Key->SetIntensity(bKnown ? 34.f : 0.f);
	Rim->SetIntensity(bKnown ? 26.f : 16.f);
	const bool bAnimal = GloamCompanions::Row(Who).bAnimal;
	const FVector Look(0.0, 0.0, bAnimal ? 48.0 : 98.0);
	const FVector At = Look + FVector(bAnimal ? 330.0 : 470.0, 0.0, bAnimal ? 70.0 : 28.0);
	Eye->SetRelativeLocationAndRotation(At, (Look - At).Rotation());
}

void AGloamCompanionStage::Redress()
{
	if (Figure) { Figure->Regear(); }
}

void AGloamCompanionStage::Step(float DeltaTime, float Yaw)
{
	if (!Figure) { return; }
	Figure->SetActorRotation(FRotator(0.f, Yaw, 0.f));
	Clock -= DeltaTime;
	if (Clock > 0.f) { return; }
	Clock = GloamCompanionStageLocal::PictureEvery;
	Eye->CaptureSceneDeferred();
	bSeen = true;
}
