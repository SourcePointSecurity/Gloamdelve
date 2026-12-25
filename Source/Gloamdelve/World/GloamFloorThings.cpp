#include "World/GloamFloorThings.h"

#include "GloamAssets.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

UInstancedStaticMeshComponent* GloamFloorThings::Sheet(AActor& Who, USceneComponent* Seat, FName Mesh, FTransform& OutFix, EGloamMat Skin, const FLinearColor* Tint)
{
	UGloamAssets* Assets = UGloamAssets::Get(&Who);
	const FGloamMesh Found = Assets ? Assets->Find(Mesh) : FGloamMesh();
	OutFix = Found.Fix;
	if (!Found.Mesh) { return nullptr; }
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(&Who);
	Set->SetMobility(EComponentMobility::Movable);
	Set->SetupAttachment(Seat);
	Set->SetStaticMesh(Found.Mesh);
	UMaterialInterface* Dress = Skin != EGloamMat::Count ? Assets->Material(Skin) : Found.Material;
	const int32 Slots = Set->GetNumMaterials();
	if (Dress) { for (int32 Slot = 0; Slot < Slots; ++Slot) { Set->SetMaterial(Slot, Dress); } }
	if (Tint)
	{
		for (int32 Slot = 0; Slot < Slots; ++Slot)
		{
			if (UMaterialInstanceDynamic* Mid = Set->CreateAndSetMaterialInstanceDynamic(Slot)) { UGloamAssets::Paint(Mid, *Tint, 0.f); }
		}
	}
	Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(false);
	Set->RegisterComponent();
	return Set;
}

bool GloamFloorThings::BoxOf(AActor& Who, FName Mesh, FBox& Out, bool& bOutSolid)
{
	UGloamAssets* Assets = UGloamAssets::Get(&Who);
	const FGloamMesh Found = Assets ? Assets->Find(Mesh) : FGloamMesh();
	if (!Found.Mesh) { return false; }
	Out = Found.Mesh->GetBoundingBox().TransformBy(Found.Fix);
	bOutSolid = Found.bSolid;
	return Out.IsValid != 0;
}

UBoxComponent* GloamFloorThings::Block(AActor& Who, USceneComponent* Seat, const FVector& OnFloor, const FVector& Half, float Yaw)
{
	UBoxComponent* Made = NewObject<UBoxComponent>(&Who);
	Made->SetupAttachment(Seat);
	Made->SetRelativeLocationAndRotation(OnFloor + FVector(0.0, 0.0, Half.Z), FRotator(0.f, Yaw, 0.f));
	Made->SetBoxExtent(Half, false);
	Made->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Made->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Made->SetGenerateOverlapEvents(false);
	Made->SetCanEverAffectNavigation(true);
	Made->RegisterComponent();
	return Made;
}

UPointLightComponent* GloamFloorThings::Light(AActor& Who, USceneComponent* Seat, const FVector& At, const FLinearColor& Colour, float Candela, float Radius)
{
	UPointLightComponent* Made = NewObject<UPointLightComponent>(&Who);
	Made->SetMobility(EComponentMobility::Movable);
	Made->SetupAttachment(Seat);
	Made->SetRelativeLocation(At);
	Made->SetIntensityUnits(ELightUnits::Candelas);
	Made->SetIntensity(Candela);
	Made->SetLightColor(Colour);
	Made->SetAttenuationRadius(Radius);
	Made->SetSourceRadius(8.f);
	Made->SetCastShadows(false);
	Made->SetVolumetricScatteringIntensity(0.6f);
	Made->SetMaxDrawDistance(3600.f);
	Made->SetMaxDistanceFadeRange(800.f);
	Made->RegisterComponent();
	return Made;
}
