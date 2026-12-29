#include "World/GloamPipelines.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "NaniteSceneProxy.h"
#include "PipelineStateCache.h"
#include "UObject/UObjectIterator.h"
#if WITH_EDITOR
#include "AssetCompilingManager.h"
#endif

#define LOCTEXT_NAMESPACE "GloamPipelines"

namespace GloamPipelinesLocal
{
	constexpr int32 AtOnce = 4;                         // shapes in one picture
	constexpr int32 PartsMost = 16;                     // that may wait for theirs at the same time
	constexpr int32 LeastAge = 3;                       // pictures: the orders are written by the engine's helpers, a moment later
	constexpr int32 GiveUpAge = 1200;                   // pictures
	constexpr int32 ThingsMost = 1200;

	TSet<FName> Asked;                                  // packages, since the program began: the driver keeps what was made

	bool MayStandInRows(const UMaterialInterface* Skin)
	{
		const UMaterial* Base = Skin ? Skin->GetMaterial() : nullptr;
		return Base && Base->MaterialDomain == MD_Surface && Base->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes);
	}
}

int32 GloamPipelines::Left(const UWorld& World)
{
	if (!FApp::CanEverRender()) { return 0; }
	int32 Count = static_cast<int32>(PipelineStateCache::NumActivePrecacheRequests());
	for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
	{
		if (It->IsPSOPrecaching() && It->IsRegistered() && It->GetWorld() == &World) { ++Count; }
	}
#if WITH_EDITOR
	Count += FAssetCompilingManager::Get().GetNumRemainingAssets();
#endif
	return Count;
}

void GloamPipelines::Hurry(bool bOn, bool bFirst)
{
	// 0: every order counts. 1: medium and above, with the engine's own that every picture needs. 2: what a thing in the world cannot be drawn
	// without. Orders of the lowest sort are guesses that may never be used.
	static IConsoleVariable* Least = IConsoleManager::Get().FindConsoleVariable(TEXT("r.PSOPrecaching.MinPriorityForActivePrecacheRequests"));
	static int32 Usual = Least ? Least->GetInt() : 0;
	if (Least) { Least->Set(!bOn ? Usual : bFirst ? 1 : 2, ECVF_SetByCode); }
}

FText GloamPipelines::Words(bool bFirst, int32 Percent)
{
	return bFirst
		? FText::Format(LOCTEXT("First", "Preparing your graphics card: {0}%. This takes long only after an install or a new driver"), Percent)
		: FText::Format(LOCTEXT("Later", "Preparing your graphics card for new sights: {0}%"), Percent);
}

int32 GloamPipelines::MadeInPlay()
{
	static int32 Was = 0;
	const FPSORuntimeCreationStats Stats = PipelineStateCache::GetPSORuntimeCreationStats();
	const int32 Now = static_cast<int32>(Stats.GraphicsPSOHitches + Stats.ComputePSOHitches);
	const int32 New = FMath::Max(Now - Was, 0);
	Was = Now;
	return New;
}

// ---------------------------------------------------------------- Early

void FGloamPrimer::Add(UObject* Thing)
{
	if (!Thing || !FApp::CanEverRender() || !PipelineStateCache::IsPSOPrecachingEnabled() || Things.Num() >= GloamPipelinesLocal::ThingsMost) { return; }
	if (!Thing->IsA<UStaticMesh>() && !Thing->IsA<USkeletalMesh>() && !Thing->IsA<UMaterialInterface>()) { return; }
	bool bThere = false;
	GloamPipelinesLocal::Asked.Add(Thing->GetOutermost()->GetFName(), &bThere);
	if (!bThere) { Things.Add(Thing); }
}

void FGloamPrimer::Ask(UWorld& World, UObject& Thing)
{
	AActor* Owner = World.GetWorldSettings(false, false);
	if (!Owner) { return; }
	const auto Rows = [this, Owner](UStaticMesh* Mesh, UMaterialInterface* Skin)
	{
		// The way the floor builder does it. The order is given when the shape is set, so the skin comes first.
		UInstancedStaticMeshComponent* Part = NewObject<UInstancedStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		Part->SetMobility(EComponentMobility::Static);
		if (Skin)
		{
			// A loose material borrows an arbitrary mesh only to prime its PSOs.
			// Air and water effects need the ordinary instanced path even when
			// the last shape loaded happened to be a Nanite wall.
			const UMaterial* Base = Skin->GetMaterial();
			if (!Base || !Base->GetUsageByFlag(MATUSAGE_Nanite)
				|| !Nanite::IsSupportedBlendMode(Skin->GetBlendMode())
				|| !Nanite::IsSupportedShadingModel(Base->GetShadingModels()))
			{
				Part->SetForceDisableNanite(true);
			}
			Part->SetMaterial(0, Skin);
		}
		Part->SetStaticMesh(Mesh);
		Parts.Emplace(Part);
	};
	if (UStaticMesh* Mesh = ::Cast<UStaticMesh>(&Thing))
	{
		bool bRows = true;
		for (const FStaticMaterial& Slot : Mesh->GetStaticMaterials()) { bRows &= GloamPipelinesLocal::MayStandInRows(Slot.MaterialInterface); }
		if (bRows)
		{
			Any = Mesh;
			Rows(Mesh, nullptr);
		}
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		Part->SetStaticMesh(Mesh);
		Parts.Emplace(Part);
	}
	else if (USkeletalMesh* Body = ::Cast<USkeletalMesh>(&Thing))
	{
		USkeletalMeshComponent* Part = NewObject<USkeletalMeshComponent>(Owner, NAME_None, RF_Transient);
		Part->SetSkeletalMeshAsset(Body);
		Parts.Emplace(Part);
	}
	else if (UMaterialInterface* Skin = ::Cast<UMaterialInterface>(&Thing))
	{
		if (Any.IsValid() && GloamPipelinesLocal::MayStandInRows(Skin)) { Rows(Any.Get(), Skin); }
	}
	++Count;
}

void FGloamPrimer::Step(UWorld& World)
{
	using namespace GloamPipelinesLocal;
	if (!IsBusy()) { return; }
	++Age;
	if (Age >= LeastAge)
	{
		const bool bAll = Age > GiveUpAge;
		for (int32 Index = Parts.Num() - 1; Index >= 0; --Index)
		{
			UPrimitiveComponent* Part = Parts[Index].Get();
			if (Part && Part->IsPSOPrecaching() && !bAll) { continue; }
			if (Part) { Part->DestroyComponent(); }
			Parts.RemoveAtSwap(Index);
		}
	}
	if (Next >= Things.Num())
	{
		Things.Reset();
		Next = 0;
		return;
	}
	if (Parts.Num() >= PartsMost) { return; }
	for (int32 Taken = 0; Taken < AtOnce && Next < Things.Num(); ++Taken)
	{
		UObject* Thing = Things[Next].Get();
#if WITH_EDITOR
		// Asking for one that is still built would stop the game until it is done.
		const UStaticMesh* Still = ::Cast<UStaticMesh>(Thing);
		const USkeletalMesh* Skinned = ::Cast<USkeletalMesh>(Thing);
		if ((Still && Still->IsCompiling()) || (Skinned && Skinned->IsCompiling())) { return; }
#endif
		++Next;
		if (Thing) { Ask(World, *Thing); }
		Age = 0;
	}
}

void FGloamPrimer::Clear()
{
	for (const TStrongObjectPtr<UPrimitiveComponent>& Part : Parts) { if (Part.IsValid()) { Part->DestroyComponent(); } }
	Parts.Reset();
	// What was not asked for yet may be asked for again.
	for (int32 Index = Next; Index < Things.Num(); ++Index)
	{
		if (const UObject* Thing = Things[Index].Get()) { GloamPipelinesLocal::Asked.Remove(Thing->GetOutermost()->GetFName()); }
	}
	Things.Reset();
	Next = Age = 0;
}

#undef LOCTEXT_NAMESPACE
