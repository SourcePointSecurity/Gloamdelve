#include "GloamGreatSights.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "GloamGreatSights"

namespace GloamGreatSightsLocal
{
	constexpr double ViewSlope = 1.15;          // as in GloamRegionRooms: how much lower a thing may be for each cm it stands nearer to the camera
	constexpr float Candela = 70.f;
	constexpr double LitWithin = 5200.0;        // further away its light reaches nothing that is on the screen
}

AGloamGreatSight::AGloamGreatSight()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Seat = CreateDefaultSubobject<USceneComponent>(TEXT("Seat"));
	Seat->SetupAttachment(Base);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Seat);
	Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Block"));
	Block->SetupAttachment(Base);
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Base);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(0.f);
	Glow->SetAttenuationRadius(GloamSightRules::LightReach);
	Glow->SetSourceRadius(60.f);
	Glow->SetCastShadows(false);                // so that it falls through one wall, and because a shadow of this size costs a millisecond
}

AGloamGreatSight* AGloamGreatSight::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AGloamGreatSight> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

void AGloamGreatSight::Arrive(AGloamGameMode* InMode, const FGloamSightWork& Work)
{
	const FGloamSightRow* Row = GloamSightRules::Find(Work.Id);
	if (!InMode || !InMode->GetWorld() || !Row) { return; }
	if (AGloamGreatSight* Made = InMode->GetWorld()->SpawnActor<AGloamGreatSight>()) { Made->Fill(Work, *Row); }
}

void AGloamGreatSight::Fill(const FGloamSightWork& InWork, const FGloamSightRow& InRow)
{
	Work = InWork;
	Row = &InRow;
	Seat->SetRelativeLocationAndRotation(Work.At + FVector(0.0, 0.0, Row->Hangs), FRotator(0.f, Work.Yaw, 0.f));
	Seat->SetRelativeScale3D(FVector(Row->Scale));
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, FName(Row->Mesh)); }
	if (!Row->Foot.IsZero())
	{
		Block->SetRelativeLocationAndRotation(Work.At + FVector(0.0, 0.0, Row->Foot.Z * 0.5), FRotator(0.f, Work.Yaw, 0.f));
		Block->SetBoxExtent(Row->Foot * 0.5, false);
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Block->SetGenerateOverlapEvents(false);
		Block->SetCanEverAffectNavigation(true);
		Block->CanCharacterStepUpOn = ECB_No;
	}
	// On the side of the camera, at half its height: the thing itself is lit and stands out before the dark.
	const FVector Front = FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f).Vector();
	Glow->SetRelativeLocation(Work.At + Front * (FMath::Max(Row->Foot.X, Row->Foot.Y) * 0.5 + 160.0) + FVector(0.0, 0.0, FMath::Clamp<double>(Row->High * 0.55, 260.0, 640.0)));
	Glow->SetLightColor(Row->Light);
	Glow->SetVisibility(false);
}

void AGloamGreatSight::AddMarks(const UObject* WorldContext, TArray<FVector>& Out)
{
	const AGloamGreatSight* Here = Find(WorldContext);
	if (Here && Here->Row) { Out.Add(Here->Work.At); }
}

FText AGloamGreatSight::NameOf(FName Id)
{
	const auto Is = [Id](const TCHAR* Name) { return Id == FName(Name); };
	if (Is(TEXT("HangingShip"))) { return LOCTEXT("HangingShip", "the Hanging Ship"); }
	if (Is(TEXT("GiantBell"))) { return LOCTEXT("GiantBell", "the Giant Bell"); }
	if (Is(TEXT("DeadLighthouse"))) { return LOCTEXT("DeadLighthouse", "the Dead Lighthouse"); }
	if (Is(TEXT("GreatSkull"))) { return LOCTEXT("GreatSkull", "the Great Skull"); }
	if (Is(TEXT("LostAnchor"))) { return LOCTEXT("LostAnchor", "the Lost Anchor"); }
	if (Is(TEXT("Colossus"))) { return LOCTEXT("Colossus", "the Colossus"); }
	if (Is(TEXT("WorldGlobe"))) { return LOCTEXT("WorldGlobe", "the World Globe"); }
	if (Is(TEXT("HeartPump"))) { return LOCTEXT("HeartPump", "the Heart Pump"); }
	if (Is(TEXT("MotherPress"))) { return LOCTEXT("MotherPress", "the Mother Press"); }
	if (Is(TEXT("DrownedOrgan"))) { return LOCTEXT("DrownedOrgan", "the Drowned Organ"); }
	if (Is(TEXT("BlindMirror"))) { return LOCTEXT("BlindMirror", "the Blind Mirror"); }
	if (Is(TEXT("DrownedCrane"))) { return LOCTEXT("DrownedCrane", "the Drowned Crane"); }
	if (Is(TEXT("IronDiver"))) { return LOCTEXT("IronDiver", "the Iron Diver"); }
	if (Is(TEXT("FrozenCascade"))) { return LOCTEXT("FrozenCascade", "the Frozen Cascade"); }
	if (Is(TEXT("StoppedCarousel"))) { return LOCTEXT("StoppedCarousel", "the Stopped Carousel"); }
	if (Is(TEXT("WatchingLamp"))) { return LOCTEXT("WatchingLamp", "the Watching Lamp"); }
	return FText::GetEmpty();
}

FText AGloamGreatSight::FloorName(const UObject* WorldContext, const FText& Region)
{
	const AGloamGreatSight* Here = Find(WorldContext);
	if (!Here || !Here->Row) { return Region; }
	return FText::Format(Here->Row->Hangs > 0.f ? LOCTEXT("Below", "{0}, below {1}") : LOCTEXT("About", "{0}, about {1}"), Region, NameOf(Here->Work.Id));
}

void AGloamGreatSight::Tick(float DeltaTime)
{
	using namespace GloamGreatSightsLocal;
	Super::Tick(DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Row || !Hero || !Mode || !Mode->IsFloorReady()) { return; }
	Clock += DeltaTime;
	const FVector At = Hero->GetActorLocation();
	const double Far = FVector::Dist2D(At, Work.At);
	const bool bLit = Far < LitWithin;
	if (bLit != Glow->IsVisible()) { Glow->SetVisibility(bLit); }
	if (!bLit) { return; }
	// A slow breath, never dark.
	Glow->SetIntensity(Candela * (0.82f + 0.18f * FMath::Sin(Clock * 1.1f)));

	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat = 1.6f;
		if (UGloamFx* Fx = Far < 2600.0 ? UGloamFx::Get(this) : nullptr) { Fx->Motes(EGloamMote::Glint, Work.At + FVector(0.0, 0.0, Row->High * 0.6), FVector::UpVector, 6, 90.f, 0.9f, 1.4f, Row->Light); }
	}
	if (!bNamed && Far < 1500.0)
	{
		bNamed = true;
		FString Name = NameOf(Work.Id).ToString();
		if (!Name.IsEmpty()) { Name[0] = FChar::ToUpper(Name[0]); }          // here it stands alone
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::FromString(Name), Row->Light); }
	}

	// Out of the way: what stands sinks when the hero is behind it, what hangs rises when he is under it.
	float Goal = 0.f;
	if (Row->Hangs > 0.f) { Goal = Far < 1100.0 ? 1100.f : 0.f; }
	else
	{
		const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
		const FVector2D Toward(-FMath::Cos(Angle), -FMath::Sin(Angle));
		const FVector2D Off = FVector2D(Work.At) - FVector2D(At);
		const double Radius = FMath::Max(Row->Foot.X, Row->Foot.Y) * 0.5;
		const double Along = Off | Toward;
		if (Far < 2200.0 && Along > 10.0 && FMath::Abs(Off ^ Toward) < Radius + 60.0) { Goal = static_cast<float>(FMath::Max(0.0, Row->High - FMath::Max(60.0, FMath::Max(0.0, Along - Radius) * ViewSlope))); }
	}
	if (FMath::IsNearlyEqual(Moved, Goal, 0.5f)) { return; }
	Moved = FMath::FInterpConstantTo(Moved, Goal, DeltaTime, Goal > Moved ? 2600.f : 1000.f);
	Seat->SetRelativeLocation(Work.At + FVector(0.0, 0.0, Row->Hangs > 0.f ? Row->Hangs + Moved : -Moved));
}

#undef LOCTEXT_NAMESPACE
