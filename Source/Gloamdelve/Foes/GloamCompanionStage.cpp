#include "Foes/GloamCompanionStage.h"

#include "Foes/GloamCompanion.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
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
	// The little stage lives well below the gameplay camera. Ask for the
	// active model's mips only, expiring naturally when its page closes.
	Figure->PrestreamTextures(4.f, true);
	NextStream = 2.f;
	// Somebody unknown is a shape against a cold light, no more.
	Key->SetIntensity(bKnown ? 34.f : 0.f);
	Rim->SetIntensity(bKnown ? 26.f : 16.f);
	// Frame the *visible* panel above the story. Isolt carries a spear
	// much taller than she is. Her old framing cut the tip off mid-turn.
	double Distance = Who == EGloamCompanion::Isolt ? 535.0 : 470.0;
	double Aim = Who == EGloamCompanion::Isolt ? 90.0 : 81.0;
	double Rise = 28.0;
	if (GloamCompanions::Row(Who).bAnimal || Who == EGloamCompanion::Young)
	{
		// Raised animals vary in size and proportions. Sweep every static
		// part's local box around the spindle once, including the pincers,
		// wing tips and tail. Keep a fixed camera while the actor turns.
		const TInlineComponentArray<UStaticMeshComponent*> Parts(Figure.Get());
		const FVector Base = GetActorLocation();
		FBox Span(ForceInit);
		double Sweep = 0.0;
		for (const UStaticMeshComponent* Piece : Parts)
		{
			if (!Piece || !Piece->GetStaticMesh() || !Piece->IsVisible()) { continue; }
			FVector Low, High;
			Piece->GetLocalBounds(Low, High);
			for (int32 Corner = 0; Corner < 8; ++Corner)
			{
				const FVector Tip((Corner & 1) ? High.X : Low.X, (Corner & 2) ? High.Y : Low.Y, (Corner & 4) ? High.Z : Low.Z);
				const FVector Offset = Piece->GetComponentTransform().TransformPosition(Tip) - Base;
				Sweep = FMath::Max(Sweep, Offset.Size2D());
				Span += Offset;
			}
		}
		// At a 30-degree field of view, tangent coverage needs ~3.87
		// radii. Allow for idle motion, perspective and the inset border.
		Distance = Span.IsValid ? FMath::Max3(245.0, Sweep * 4.48, Span.GetExtent().Z * 4.70) : 420.0;
		double Elevation = .198;
		const GloamYoung::FKind* Young = Who == EGloamCompanion::Young ? GloamYoung::Kind(Figure->GetYoung().Kind) : nullptr;
		if (Who == EGloamCompanion::OldNan) { Distance *= .91; }
		if (Young)
		{
			// The jelly's strands trail below the resting mesh as it pulses.
			// A higher angle shows the long, low bodies and swept wings end on.
			switch (Young->Foe)
			{
			case EGloamFoeKind::BellJelly:   Distance *= 1.16; break;
			case EGloamFoeKind::GutterEel:   Distance *= .68; Elevation = .52; break;
			case EGloamFoeKind::InkRay:      Distance *= .82; Elevation = .39; break;
			case EGloamFoeKind::CinderMoth:  Distance *= .94; Elevation = .28; break;
			case EGloamFoeKind::KelpHound:   Distance *= .86; break;
			case EGloamFoeKind::LanternCrab: Distance *= .93; break;
			default: break;
			}
		}
		Aim = Span.IsValid ? Span.GetCenter().Z - Distance * .067 : 44.0;
		Rise = Distance * Elevation;
	}
	const FVector Look(0.0, 0.0, Aim);
	const FVector At = Look + FVector(Distance, 0.0, Rise);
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
	NextStream -= DeltaTime;
	if (NextStream <= 0.f) { Figure->PrestreamTextures(4.f, true); NextStream = 2.f; }
	Clock -= DeltaTime;
	if (Clock > 0.f) { return; }
	Clock = GloamCompanionStageLocal::PictureEvery;
	Eye->CaptureSceneDeferred();
	bSeen = true;
}
