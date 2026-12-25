// The water, ice, slag and fog one sees, walks through and is stopped by. The rules stand in GloamWaters.cpp.
#include "World/GloamWaters.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamCreature.h"
#include "GloamFloorBuilder.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamWaterSkin.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace GloamWatersBelowLocal
{
	constexpr double Cell = GloamConst::CellSize;
	constexpr float WallHigh = 300.f;
	constexpr float SkirtOut = 90.f;            // cm the slope of a water's edge reaches over the lower cell
	constexpr float LeastStep = 8.f;            // a lower step than this has no slope
	constexpr double Shown = 1900.0;            // from the hero; what changes further away makes no splash
	constexpr int32 MostShown = 5;              // rings and splashes in one tick
	constexpr float LearnEvery = 0.7f;
	constexpr float FlotsamEvery = 1.f;
	constexpr float ShoreEvery = 0.05f;         // the shore wanders at so many pictures while the water moves
	constexpr double LiveHigh[3] = { 5.0, 15.0, 6.2 };                  // of the sheets: ankle-deep as the builder's, knee-deep hides a calf, deep lies under the planks of a raft
	constexpr float LiveDeep[3] = { -1.f, 150.f, 480.f };               // cm that they seem to be deep; below zero as the region has it
	constexpr float LiveDark[3] = { 1.f, 0.75f, 0.35f };
	constexpr float LiveFoam[3] = { 1.f, 0.35f, 0.25f };
	constexpr int32 LiveSort = -19;             // over the water of the builder, under every mark on the floor

	const FTransform Nowhere(FQuat(0.0, 0.0, 0.0, 1.0), FVector(0.0, 0.0, -900.0), FVector(0.001));

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
	bool IsHard(EGloamLie Lie) { return Lie == EGloamLie::Ice || Lie == EGloamLie::Clinker; }
}

AGloamWaters::AGloamWaters()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Square(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Sheet = Square.Object;
}

AGloamWaters* AGloamWaters::Find(const UObject* WorldContext) { return GloamFindOne<AGloamWaters>(WorldContext); }

AGloamWaters* AGloamWaters::Arrive(AGloamGameMode& InMode)
{
	if (AGloamWaters* Old = Find(&InMode)) { Old->Destroy(); }
	const FGloamLies& Lies = GloamWaters::Now();
	if (Lies.IsEmpty() || Lies.First.Num() != InMode.GetFloorInfo().Cells.Num()) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamWaters* Me = InMode.GetWorld()->SpawnActor<AGloamWaters>(AGloamWaters::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return nullptr; }
	Me->Mode = &InMode;
	Me->Build();
	return Me;
}

// ---------------------------------------------------------------- Building

bool AGloamWaters::BuildShores(const bool (&bUsed)[static_cast<int32>(EGloamLie::Count)])
{
	using namespace GloamWatersBelowLocal;
	const FGloamLies& Lies = GloamWaters::Now();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	int32 Deepest = 0;
	for (int32 Lie = 0; Lie < static_cast<int32>(EGloamLie::Count); ++Lie) { if (bUsed[Lie]) { Deepest = FMath::Max(Deepest, GloamWaters::DepthOf(static_cast<EGloamLie>(Lie))); } }
	if (Deepest == 0) { return true; }
	if (!Sheet) { return false; }
	LaidWet.Init(0, Info.Cells.Num());
	for (TActorIterator<AGloamFloorBuilder> It(GetWorld()); It; ++It)
	{
		for (int32 Index = 0; Index < LaidWet.Num(); ++Index) { LaidWet[Index] = Numbers[Index] == INDEX_NONE && It->IsWet(FIntPoint(Index % Info.Width, Index / Info.Width)) ? 1 : 0; }
		break;
	}
	for (int32 Depth = 1; Depth <= Deepest; ++Depth)
	{
		UTexture2D* Map = UTexture2D::CreateTransient(Info.Width * GloamWaters::ShoreDots, Info.Height * GloamWaters::ShoreDots, PF_B8G8R8A8);
		if (Map)
		{
			Map->SRGB = false;
			Map->Filter = TF_Bilinear;
			Map->AddressX = TA_Clamp;
			Map->AddressY = TA_Clamp;
			Map->NeverStream = true;
			Map->UpdateResource();
		}
		UMaterialInstanceDynamic* Skin = Map ? UGloamWaterSkin::Lend(this, Map, LiveDeep[Depth - 1], LiveDark[Depth - 1], LiveFoam[Depth - 1]) : nullptr;
		if (!Skin)
		{
			ShoreMaps.Reset();
			ShoreSkins.Reset();
			return false;
		}
		ShoreMaps.Add(Map);
		ShoreSkins.Add(Skin);
	}
	const auto Reaches = [&Lies, &Info](const FIntPoint& C, int32 Depth)
	{
		if (!Info.InGrid(C)) { return false; }
		const int32 Index = Info.ToIndex(C);
		return Lies.Has(Index) && FMath::Max(GloamWaters::DepthOf(Lies.First[Index]), GloamWaters::DepthOf(Lies.Other[Index])) >= Depth;
	};
	for (int32 Depth = 1; Depth <= Deepest; ++Depth)
	{
		// One cell beyond, because a shore wanders to both sides of the border.
		TArray<FTransform> Where;
		for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
		{
			const FIntPoint C(Index % Info.Width, Index / Info.Width);
			if (!Info.IsOpen(C)) { continue; }
			// Nothing higher than its planks over a raft.
			if (Depth == 2 && Lies.Has(Index) && (Lies.First[Index] == EGloamLie::Raft || Lies.Other[Index] == EGloamLie::Raft)) { continue; }
			bool bNear = false;
			for (int32 Side = 0; Side < 9 && !bNear; ++Side) { bNear = Reaches(C + FIntPoint(Side % 3 - 1, Side / 3 - 1), Depth); }
			if (!bNear) { continue; }
			const FVector Middle = Info.CellToWorld(C);
			Where.Add(FTransform(FQuat::Identity, FVector(Middle.X, Middle.Y, LiveHigh[Depth - 1]), FVector(Cell / 100.0, Cell / 100.0, 1.0)));
		}
		if (Where.Num() == 0) { continue; }
		UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
		Set->SetMobility(EComponentMobility::Movable);
		Set->SetupAttachment(Base);
		Set->SetStaticMesh(Sheet);
		Set->SetMaterial(0, ShoreSkins[Depth - 1]);
		Set->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Set->SetGenerateOverlapEvents(false);
		Set->SetCanEverAffectNavigation(false);
		Set->SetCastShadow(false);
		Set->SetTranslucentSortPriority(LiveSort + Depth - 1);
		Set->AddInstances(Where, false, false);
		Set->RegisterComponent();
		Parts.Add(Set);
	}
	return true;
}

void AGloamWaters::PaintShores()
{
	bShoreDirty = false;
	if (ShoreMaps.Num() == 0) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	TArray<float> Shares;
	TArray<FColor> Painted;
	for (int32 Depth = 1; Depth <= ShoreMaps.Num(); ++Depth)
	{
		Shares.Init(0.f, Info.Cells.Num());
		for (int32 Index = 0; Index < Shares.Num(); ++Index)
		{
			if (!Info.IsOpen(FIntPoint(Index % Info.Width, Index / Info.Width))) { Shares[Index] = -1.f; continue; }
			if (Numbers[Index] == INDEX_NONE)
			{
				if (Depth == 1 && LaidWet[Index] != 0) { Shares[Index] = 1.f; }
				continue;
			}
			const FSpot& Spot = Spots[Numbers[Index]];
			const float Soft = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Spot.Shift, 0.f, 1.f), 2.f);
			Shares[Index] = (GloamWaters::DepthOf(Spot.Now) >= Depth ? Soft : 0.f) + (GloamWaters::DepthOf(Spot.Was) >= Depth ? 1.f - Soft : 0.f);
		}
		GloamWaters::PaintShore(Info.Width, Info.Height, Shares, Info.Seed + Depth, Painted);
		UTexture2D* Map = ShoreMaps[Depth - 1];
		const int32 Across = Info.Width * GloamWaters::ShoreDots;
		const int32 Bytes = Painted.Num() * sizeof(FColor);
		uint8* Copy = static_cast<uint8*>(FMemory::Malloc(Bytes));
		FMemory::Memcpy(Copy, Painted.GetData(), Bytes);
		FUpdateTextureRegion2D* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, Across, Info.Height * GloamWaters::ShoreDots);
		Map->UpdateTextureRegions(0, 1, Region, Across * sizeof(FColor), sizeof(FColor), Copy,
			[](uint8* Data, const FUpdateTextureRegion2D* Regions) { FMemory::Free(Data); delete Regions; });
	}
}

void AGloamWaters::AddLayer(EGloamLie Lie, UStaticMesh* Mesh, UMaterialInterface* Skin, const FLinearColor& Colour, float Glow, const FTransform& Fix, const FVector& Scale, bool bSheet)
{
	if (!Mesh) { return; }
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Set->SetMobility(EComponentMobility::Movable);
	Set->SetupAttachment(Base);
	Set->SetStaticMesh(Mesh);
	if (Skin)
	{
		// The liquids are lit by their own colour, so it tells the depth in every light of a floor.
		UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Skin, this);
		if (Own) { UGloamAssets::Paint(Own, Colour, Glow); }
		Set->SetMaterial(0, Own ? static_cast<UMaterialInterface*>(Own) : Skin);
	}
	Set->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(false);
	Set->SetCastShadow(!bSheet);
	TArray<FTransform> Where;
	Where.Init(GloamWatersBelowLocal::Nowhere, Spots.Num());
	Set->AddInstances(Where, false, false);
	Set->RegisterComponent();
	Parts.Add(Set);
	FLayer& Layer = Sets.AddDefaulted_GetRef();
	Layer.Lie = Lie;
	Layer.Set = Set;
	Layer.Fix = Fix;
	Layer.Scale = Scale;
	Layer.bSheet = bSheet;
}

void AGloamWaters::Build()
{
	using namespace GloamWatersBelowLocal;
	const FGloamLies& Lies = GloamWaters::Now();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	Numbers.Init(INDEX_NONE, Info.Cells.Num());
	bool bUsed[static_cast<int32>(EGloamLie::Count)] = {};
	for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
	{
		if (!Lies.Has(Index)) { continue; }
		Numbers[Index] = Spots.Num();
		FSpot& Spot = Spots.AddDefaulted_GetRef();
		Spot.Index = Index;
		Spot.Cell = FIntPoint(Index % Info.Width, Index / Info.Width);
		Spot.Now = Spot.Was = Lies.First[Index];
		bUsed[static_cast<int32>(Lies.First[Index])] = bUsed[static_cast<int32>(Lies.Other[Index])] = true;
	}
	bAnyRuns = Lies.Runs.ContainsByPredicate([](uint8 Way) { return Way != 0; });
	bAnyFog = bUsed[static_cast<int32>(EGloamLie::Fog)];
	Moving.Reserve(Spots.Num());
	Caught.Reserve(24);
	if (Spots.Num() == 0) { return; }

	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets) { return; }
	const bool bInk = Info.Biome == EGloamBiome::InkArchive;
	UMaterialInterface* Liquid = Assets->Material(bInk ? EGloamMat::Ink : EGloamMat::Water);
	const FVector Tile(Cell / 100.0, Cell / 100.0, 1.0);
	const auto Pour = [&](EGloamLie Lie, EGloamMat Mat, const FLinearColor& Colour, float Glow)
	{
		if (bUsed[static_cast<int32>(Lie)]) { AddLayer(Lie, Sheet, Mat == EGloamMat::Water ? Liquid : Assets->Material(Mat), Colour, Glow, FTransform::Identity, Tile, true); }
	};
	// The deeper, the darker. A floor of ink stays black and only gets less shine.
	const bool bRaft = bUsed[static_cast<int32>(EGloamLie::Raft)];
	bUsed[static_cast<int32>(EGloamLie::Deep)] |= bRaft;
	const FLinearColor Ankle = bInk ? FLinearColor(0.10f, 0.09f, 0.16f) : FLinearColor(0.30f, 0.52f, 0.54f);
	const FLinearColor Knee = bInk ? FLinearColor(0.05f, 0.04f, 0.10f) : FLinearColor(0.08f, 0.28f, 0.36f);
	const FLinearColor Deep = bInk ? FLinearColor(0.01f, 0.01f, 0.02f) : FLinearColor(0.012f, 0.055f, 0.105f);
	const bool bLive = BuildShores(bUsed);
	if (!bLive)
	{
		Pour(EGloamLie::Ankle, EGloamMat::Water, Ankle, 0.f);
		Pour(EGloamLie::Knee, EGloamMat::Water, Knee, 0.f);
		Pour(EGloamLie::Deep, EGloamMat::Water, Deep, 0.f);
	}
	Pour(EGloamLie::Frozen, EGloamMat::Ice, FLinearColor(0.55f, 0.78f, 0.90f), 0.05f);
	Pour(EGloamLie::Crust, EGloamMat::Basalt, FLinearColor(0.10f, 0.07f, 0.06f), 0.f);
	Pour(EGloamLie::Molten, EGloamMat::Cinder, FLinearColor(0.42f, 0.06f, 0.012f), 0.7f);
	// Ragged outlines that sink at their rim: over the tiles of the others, so that their borders are not ruled, and all there is of the fog.
	const auto Fray = [&](EGloamLie Lie, EGloamMat Mat, const FLinearColor& Colour, float Glow, const FVector& Scale, float Lift)
	{
		if (!bUsed[static_cast<int32>(Lie)]) { return; }
		static const FName Outlines[] = { TEXT("SM_FxPatchA"), TEXT("SM_FxPatchB"), TEXT("SM_FxPatchC") };
		const FGloamMesh Found = Assets->Find(Outlines[static_cast<int32>(Lie) % 3]);
		if (!Found.Mesh) { return; }
		AddLayer(Lie, Found.Mesh, Assets->Material(Mat), Colour, Glow, Found.Fix, Scale, false);
		Sets.Last().Lift = Lift;
		Sets.Last().Set->SetCastShadow(false);
	};
	const FVector Rim(5.3, 5.3, 1.0);
	Fray(EGloamLie::Frozen, EGloamMat::Ice, FLinearColor(0.55f, 0.78f, 0.90f), 0.05f, Rim, 2.4f);
	Fray(EGloamLie::Crust, EGloamMat::Basalt, FLinearColor(0.10f, 0.07f, 0.06f), 0.f, Rim, 2.4f);
	Fray(EGloamLie::Molten, EGloamMat::Cinder, FLinearColor(1.f, 0.30f, 0.06f), 2.2f, Rim, 2.4f);
	Fray(EGloamLie::Fog, EGloamMat::Veil, FLinearColor(0.36f, 0.52f, 0.20f, 0.26f), 0.25f, FVector(6.4, 6.4, 4.0), 46.f);
	const auto Stand = [&](EGloamLie Lie, FName Name, const FVector& Scale, EGloamMat Mat, const FLinearColor& Colour, bool bOwnSkin)
	{
		if (!bUsed[static_cast<int32>(Lie)]) { return; }
		const FGloamMesh Found = Assets->Find(Name);
		AddLayer(Lie, Found.Mesh, bOwnSkin ? Assets->Material(Mat) : Found.Material, Colour, 0.05f, Found.Fix, Scale, false);
	};
	Stand(EGloamLie::Ice, TEXT("SM_IceBlock"), FVector(2.1, 2.1, 1.05), EGloamMat::Ice, FLinearColor(0.55f, 0.80f, 0.92f), true);
	Stand(EGloamLie::Clinker, TEXT("SM_SiltMound"), FVector(2.3, 2.3, 3.4), EGloamMat::Basalt, FLinearColor(0.09f, 0.06f, 0.05f), true);
	Stand(EGloamLie::Raft, TEXT("SM_Moor_Raft"), FVector(0.94, 0.94, 1.0), EGloamMat::Wood, FLinearColor(0.33f, 0.23f, 0.14f), false);

	if (!bLive && (bUsed[static_cast<int32>(EGloamLie::Knee)] || bUsed[static_cast<int32>(EGloamLie::Deep)]) && Sheet && Liquid)
	{
		const int32 Before = Sets.Num();
		AddLayer(EGloamLie::Knee, Sheet, Liquid, Knee, 0.f, FTransform::Identity, Tile, true);
		if (Sets.Num() > Before)
		{
			Skirts = Sets.Pop();
			TArray<FTransform> More;
			More.Init(Nowhere, Spots.Num() * 3);            // four for each spot
			Skirts.Set->AddInstances(More, false, false);
		}
	}

	for (FSpot& Spot : Spots)
	{
		if (!GloamWaters::IsShut(Lies.First[Spot.Index]) && !GloamWaters::IsShut(Lies.Other[Spot.Index])) { continue; }
		bAnyShut = true;
		const FVector Middle = Info.CellToWorld(Spot.Cell);
		Spot.Wall = MakeBlock(FVector(Middle.X, Middle.Y, WallHigh * 0.5), FVector(Cell - 4.0, Cell - 4.0, WallHigh), 0.f, false);
		SetWall(Spot, false);
	}
}

// ---------------------------------------------------------------- What one sees

float AGloamWaters::ShareOf(const FSpot& Spot, EGloamLie Lie) const
{
	const auto Holds = [Lie](EGloamLie One) { return One == Lie || (Lie == EGloamLie::Deep && One == EGloamLie::Raft); };
	const float Soft = FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Spot.Shift, 0.f, 1.f), 2.f);
	return (Holds(Spot.Now) ? Soft : 0.f) + (Holds(Spot.Was) ? 1.f - Soft : 0.f);
}

float AGloamWaters::LevelOf(int32 Number) const
{
	if (!Spots.IsValidIndex(Number)) { return 0.f; }
	const FSpot& Spot = Spots[Number];
	return FMath::Lerp(GloamWaters::HeightOf(Spot.Was), GloamWaters::HeightOf(Spot.Now), FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Spot.Shift, 0.f, 1.f), 2.f));
}

void AGloamWaters::Show(int32 Number)
{
	using namespace GloamWatersBelowLocal;
	const FSpot& Spot = Spots[Number];
	const FVector Middle = Mode->GetFloorInfo().CellToWorld(Spot.Cell);
	for (FLayer& Layer : Sets)
	{
		const float Share = ShareOf(Spot, Layer.Lie);
		FTransform Where = Nowhere;
		if (Share > 0.004f)
		{
			// All water of a cell lies at one height while it changes: ankle-deep turns into knee-deep, it does not go first.
			const float Low = 6.f * (1.f - Share);
			if (Layer.bSheet)
			{
				float High = 4.f;
				if (GloamWaters::HeightOf(Layer.Lie) > 0.f) { High = LevelOf(Number); }
				if (Layer.Lie == EGloamLie::Deep && (Spot.Now == EGloamLie::Raft || Spot.Was == EGloamLie::Raft)) { High = FMath::Max(4.f, LevelOf(Number)); }
				if (Layer.Lie == EGloamLie::Fog) { High = 62.f; }
				Where = FTransform(FQuat::Identity, FVector(Middle.X, Middle.Y, High - (Layer.Lie == EGloamLie::Fog ? 70.f * (1.f - Share) : Low)), Layer.Scale);
			}
			else if (Layer.Lie == EGloamLie::Raft)
			{
				// It drifts off, or in: along the row of cells it lies in.
				const float Yaw = (Spot.Index % 2) * 90.f;
				const FVector Off = FRotator(0.f, Yaw, 0.f).Vector() * (Cell * 0.9 * (1.f - Share));
				Where = Layer.Fix * FTransform(FRotator(0.f, Yaw, 0.f), FVector(Middle.X + Off.X, Middle.Y + Off.Y, 7.0 - 30.0 * (1.f - Share)), Layer.Scale);
			}
			else
			{
				const float Yaw = 90.f * ((Spot.Index * 7 + Spot.Cell.X) % 4);
				Where = Layer.Fix * FTransform(FRotator(0.f, Yaw, 0.f), Middle + FVector(0.0, 0.0, Layer.Lift), FVector(Layer.Scale.X * (0.75 + 0.25 * Share), Layer.Scale.Y * (0.75 + 0.25 * Share), Layer.Scale.Z * FMath::Max(0.02f, Share)));
			}
		}
		Layer.Set->UpdateInstanceTransform(Number, Where, false, false, true);
		Layer.bDirty = true;
	}
}

// Knee-deep water has no walls: it slopes down to what lies beside it.
void AGloamWaters::ShowSkirts(int32 Number)
{
	using namespace GloamWatersBelowLocal;
	if (!Skirts.Set || !Spots.IsValidIndex(Number)) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FSpot& Spot = Spots[Number];
	const float High = LevelOf(Number);
	const FVector Middle = Info.CellToWorld(Spot.Cell);
	for (int32 Side = 0; Side < 4; ++Side)
	{
		const FIntPoint Way = GloamWaters::Ways[Side];
		const FIntPoint Beside = Spot.Cell + Way;
		FTransform Where = Nowhere;
		if (High > LeastStep && Info.IsOpen(Beside))
		{
			const int32 Other = Numbers[Info.ToIndex(Beside)];
			const float Low = Other != INDEX_NONE ? LevelOf(Other) : 2.f;
			if (High - Low > LeastStep)
			{
				const FVector Edge = Middle + FVector(Way.X, Way.Y, 0.0) * (Cell * 0.5);
				const FVector Down(Way.X * SkirtOut, Way.Y * SkirtOut, Low - High);
				const FQuat Lean = FRotationMatrix::MakeFromXY(Down, FVector(-Way.Y, Way.X, 0.0)).ToQuat();
				Where = FTransform(Lean, FVector(Edge.X, Edge.Y, High) + Down * 0.5, FVector(Down.Size() / 100.0, Cell / 100.0, 1.0));
			}
		}
		Skirts.Set->UpdateInstanceTransform(Number * 4 + Side, Where, false, false, true);
	}
	Skirts.bDirty = true;
}

void AGloamWaters::Flush()
{
	for (FLayer& Layer : Sets)
	{
		if (Layer.bDirty) { Layer.bDirty = false; Layer.Set->MarkRenderStateDirty(); }
	}
	if (Skirts.bDirty && Skirts.Set) { Skirts.bDirty = false; Skirts.Set->MarkRenderStateDirty(); }
}

// ---------------------------------------------------------------- What stops somebody

void AGloamWaters::SetWall(FSpot& Spot, bool bOn)
{
	Spot.bWalled = bOn;
	UBoxComponent* Wall = Spot.Wall;
	if (!Wall) { return; }
	if (!bOn)
	{
		Wall->SetCanEverAffectNavigation(false);
		Wall->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		return;
	}
	Wall->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	if (GloamWatersBelowLocal::IsHard(Spot.Now)) { Wall->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
	else
	{
		// Shots and looks go over water; only whoever walks is stopped. Our lines of sight ask for WorldStatic things by their kind.
		Wall->SetCollisionObjectType(ECC_WorldDynamic);
		Wall->SetCollisionResponseToAllChannels(ECR_Ignore);
		Wall->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	Wall->SetCanEverAffectNavigation(true);
}

void AGloamWaters::Close(FSpot& Spot)
{
	Spot.bClosing = false;
	if (Spot.bClosed) { return; }
	Spot.bClosed = true;
	FGloamExtrasHand::Flow(*Mode).SetDeep(Spot.Cell, true);
	bFlowDirty = true;
}

void AGloamWaters::Open(FSpot& Spot)
{
	Spot.bClosing = false;
	if (Spot.bWalled) { SetWall(Spot, false); }
	if (!Spot.bClosed) { return; }
	Spot.bClosed = false;
	FGloamExtrasHand::Flow(*Mode).SetDeep(Spot.Cell, false);
	bFlowDirty = true;
}

void AGloamWaters::Lay(int32 Index, EGloamLie Lie, bool bShown)
{
	using namespace GloamWatersBelowLocal;
	const int32 Number = Numbers.IsValidIndex(Index) ? Numbers[Index] : INDEX_NONE;
	if (Number == INDEX_NONE) { return; }
	FSpot& Spot = Spots[Number];
	if (Spot.Now == Lie) { return; }
	// Turned round half way: it goes back from where it is, as near as two states can say it.
	Spot.Shift = Lie == Spot.Was ? 1.f - Spot.Shift : 0.f;
	Spot.Was = Spot.Now;
	Spot.Now = Lie;
	FGloamFloorInfo& Info = FGloamExtrasHand::Info(*Mode);
	if (Info.Below.Water.IsValidIndex(Index)) { Info.Below.Water[Index] = GloamWaters::WaterOf(Lie); }
	if (!bSettled) { Spot.Shift = 1.f; Spot.Was = Lie; return; }

	const bool bShut = GloamWaters::IsShut(Lie);
	if (!bShut) { Open(Spot); }
	else if (!Spot.bClosed) { Spot.bClosing = true; Spot.Warn = GloamWaters::ShutWarn; }
	Moving.AddUnique(Number);

	UGloamFx* Fx = bShown && ShownNow < MostShown ? GetFx() : nullptr;
	const AGloamWizard* Hero = Fx ? GetHero() : nullptr;
	const FVector Middle = Info.CellToWorld(Spot.Cell);
	if (!Hero || FVector::DistSquared2D(Middle, Hero->GetActorLocation()) > FMath::Square(Shown)) { return; }
	++ShownNow;
	// Many cells turn in the same moment: one sound for all of them, and the next not before this one is over.
	static double NextHeard = 0.0;
	const double Second = FPlatformTime::Seconds();
	if (Second >= NextHeard)
	{
		const bool bWasHot = Spot.Was == EGloamLie::Molten || Spot.Was == EGloamLie::Clinker;
		const bool bWasHard = Spot.Was == EGloamLie::Ice || Spot.Was == EGloamLie::Frozen;
		EGloamCue Heard = EGloamCue::Count;
		switch (Lie)
		{
		case EGloamLie::Molten: Heard = EGloamCue::CrustSink; break;
		case EGloamLie::Crust:
		case EGloamLie::Clinker: Heard = bWasHot ? EGloamCue::GroundQuench : EGloamCue::CrustCrack; break;
		case EGloamLie::Ice:
		case EGloamLie::Frozen: Heard = EGloamCue::GroundFreeze; break;
		case EGloamLie::Fog: break;                              // makes no sound, and that is right for it
		default: Heard = bWasHot ? EGloamCue::GroundQuench : bWasHard ? EGloamCue::IceCrack : EGloamCue::Count; break;
		}
		if (Heard != EGloamCue::Count) { NextHeard = Second + 0.9; Fx->Cue(Heard, Middle, FMath::FRandRange(0.94f, 1.06f)); }
	}
	if (bShut) { Fx->WarnCircle(Middle, 185.f, GloamWaters::ShutWarn); }
	const FVector Low = Middle + FVector(0.0, 0.0, 12.0);
	switch (Lie)
	{
	case EGloamLie::Molten: Fx->Motes(EGloamMote::Ember, Low, FVector::UpVector, 16, 190.f, 0.7f, 1.1f); break;
	case EGloamLie::Crust:
	case EGloamLie::Clinker: Fx->Motes(EGloamMote::Smoke, Low, FVector::UpVector, 10, 120.f, 0.7f, 1.4f); break;
	case EGloamLie::Ice:
	case EGloamLie::Frozen: Fx->Motes(EGloamMote::Frost, Low, FVector::UpVector, 16, 120.f, 0.9f, 1.1f); break;
	case EGloamLie::Fog: Fx->Motes(EGloamMote::Spore, Low, FVector::UpVector, 12, 60.f, 0.9f, 1.3f); break;
	default:
		if (Spot.Was == EGloamLie::Ice || Spot.Was == EGloamLie::Clinker || Spot.Was == EGloamLie::Molten) { Fx->Motes(EGloamMote::Steam, Low, FVector::UpVector, 14, 230.f, 0.6f, 1.6f); }
		else if (Spot.Was == EGloamLie::Fog) { Fx->Motes(EGloamMote::Dust, Low, FVector(1.0, 0.2, 0.2), 10, 420.f, 0.4f, 1.2f); }
		else { Fx->Motes(EGloamMote::Splash, Low, FVector::UpVector, 14, 200.f, 0.9f, 1.2f); }
		break;
	}
}

void AGloamWaters::Settle()
{
	if (!Mode) { return; }
	Moving.Reset();
	for (int32 Number = 0; Number < Spots.Num(); ++Number)
	{
		FSpot& Spot = Spots[Number];
		Spot.Shift = 1.f;
		Spot.Was = Spot.Now;
		Spot.bClosing = false;
		if (GloamWaters::IsShut(Spot.Now)) { Close(Spot); }
		else { Open(Spot); }
	}
	for (int32 Number = 0; Number < Spots.Num(); ++Number) { Show(Number); ShowSkirts(Number); }
	Flush();
	PaintShores();
	if (ShoreMaps.Num() > 0) { UGloamWaterSkin::Relook(this); }
	bSettled = true;
	Learn();

	// Whoever was put into deep water by the dice of the floor, or by a floor that comes back, stands at its edge.
	const auto Ashore = [this](AGloamCreature* Body)
	{
		const int32 Number = Body && Body->IsUp() ? NumberAt(Body->GetActorLocation()) : INDEX_NONE;
		if (Number != INDEX_NONE && Spots[Number].bClosed && !Crosses(*Body)) { PutAshore(*Body, Spots[Number].Index); }
	};
	if (bAnyShut)
	{
		for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(GetWorld())) { Ashore(Entry.Get()); }
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { Ashore(Entry.Get()); }
	}
	for (FSpot& Spot : Spots) { if (Spot.bClosed) { SetWall(Spot, true); } }
	FGloamExtrasHand::Flowed(*Mode);
	bFlowDirty = false;
}

// ---------------------------------------------------------------- Questions

int32 AGloamWaters::NumberAt(const FVector& Place) const
{
	if (!Mode) { return INDEX_NONE; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Here = Info.WorldToCell(Place);
	if (!Info.InGrid(Here)) { return INDEX_NONE; }
	const int32 Index = Info.ToIndex(Here);
	return Numbers.IsValidIndex(Index) ? Numbers[Index] : INDEX_NONE;
}

EGloamLie AGloamWaters::LieOf(int32 Index) const
{
	const int32 Number = Numbers.IsValidIndex(Index) ? Numbers[Index] : INDEX_NONE;
	return Number != INDEX_NONE ? Spots[Number].Now : EGloamLie::Dry;
}

EGloamLie AGloamWaters::LieAt(const FVector& Place) const
{
	const int32 Number = NumberAt(Place);
	return Number != INDEX_NONE ? Spots[Number].Now : EGloamLie::Dry;
}

bool AGloamWaters::IsClosed(int32 Index) const
{
	const int32 Number = Numbers.IsValidIndex(Index) ? Numbers[Index] : INDEX_NONE;
	return Number != INDEX_NONE && Spots[Number].bClosed;
}

bool AGloamWaters::IsStill() const { return Moving.Num() == 0 && !bFlowDirty; }

bool AGloamWaters::PullAt(const FVector& Place, FVector& Way) const
{
	if (!bAnyRuns || !Mode) { return false; }
	const FGloamLies& Lies = GloamWaters::Now();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Here = Info.WorldToCell(Place);
	if (!Info.InGrid(Here)) { return false; }
	const int32 Index = Info.ToIndex(Here);
	if (!Lies.Runs.IsValidIndex(Index) || Lies.Runs[Index] == 0) { return false; }
	// What a machine sets in motion comes to rest again. A river never does.
	if (Lies.Has(Index) && (RunLeft <= 0.f || !GloamWaters::IsWet(LieOf(Index)))) { return false; }
	const FIntPoint To = GloamWaters::Ways[(Lies.Runs[Index] - 1) % 4];
	Way = FVector(To.X, To.Y, 0.0);
	return true;
}

bool AGloamWaters::Crosses(const AGloamCreature& Body) const
{
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(&Body);
	return Foe && (Foe->IsBoss() || Foe->IsBuried() || GloamWaters::Swims(Foe->GetKind()) || GloamWaters::Flies(Foe->GetKind()) || GloamRules::Foe(Foe->GetKind()).Speed <= 0.f);
}

bool AGloamWaters::IsCaught(const AGloamCreature& Who) const
{
	const int32 Number = bAnyShut ? NumberAt(Who.GetActorLocation()) : INDEX_NONE;
	return Number != INDEX_NONE && Spots[Number].bClosed && !Crosses(Who);
}

// ---------------------------------------------------------------- Every frame

void AGloamWaters::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !bSettled || !Mode->IsFloorReady()) { return; }
	++Turn;
	Clock += DeltaTime;
	ShownNow = 0;
	RunLeft = FMath::Max(0.f, RunLeft - DeltaTime);

	// The deeper, the slower and higher the waves.
	for (FLayer& Layer : Sets)
	{
		const float High = Layer.Lie == EGloamLie::Deep ? 3.2f : Layer.Lie == EGloamLie::Knee ? 1.4f : Layer.Lie == EGloamLie::Fog ? 9.f : 0.f;
		if (High > 0.f) { Layer.Set->SetRelativeLocation(FVector(0.0, 0.0, High * FMath::Sin(Clock * (Layer.Lie == EGloamLie::Knee ? 1.9f : 1.05f)))); }
	}
	if (Skirts.Set) { Skirts.Set->SetRelativeLocation(FVector(0.0, 0.0, 1.4 * FMath::Sin(Clock * 1.9f))); }

	if (bAnyShut) { TickBodies(DeltaTime); }
	if (Moving.Num() > 0) { TickSpots(DeltaTime); }
	NextShore -= DeltaTime;
	if (bShoreDirty)
	{
		const bool bMoves = Moving.ContainsByPredicate([this](int32 Number) { return Spots[Number].Shift < 1.f; });
		if (!bMoves || NextShore <= 0.f)
		{
			NextShore = GloamWatersBelowLocal::ShoreEvery;
			PaintShores();
			if (!bMoves && ShoreMaps.Num() > 0) { UGloamWaterSkin::Relook(this); }
		}
	}
	if (bAnyRuns) { TickCurrents(DeltaTime); }
	if (bAnyFog) { TickFog(DeltaTime); }
	if (bAnyShut)
	{
		NextLearn -= DeltaTime;
		if (NextLearn <= 0.f) { NextLearn = GloamWatersBelowLocal::LearnEvery; Learn(); }
		TickFlotsam(DeltaTime);
	}
	NextFlow -= DeltaTime;
	if (bFlowDirty && NextFlow <= 0.f)
	{
		NextFlow = GloamWaters::FlowEvery;
		bFlowDirty = false;
		FGloamExtrasHand::Flowed(*Mode);
	}
}

void AGloamWaters::TickSpots(float DeltaTime)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Next = Moving.Num() - 1; Next >= 0; --Next)
	{
		const int32 Number = Moving[Next];
		FSpot& Spot = Spots[Number];
		const bool bShift = Spot.Shift < 1.f;
		if (bShift) { Spot.Shift = FMath::Min(1.f, Spot.Shift + DeltaTime / GloamWaters::ShutWarn); }
		if (Spot.bClosing)
		{
			Spot.Warn -= DeltaTime;
			if (Spot.Warn <= 0.f) { Close(Spot); }
		}
		// Nobody is walled in: first all have to be out of it. TickBodies has looked just now, and carries them out.
		else if (Spot.bClosed && !Spot.bWalled && Spot.Inside != Turn) { SetWall(Spot, true); }
		if (bShift)
		{
			bShoreDirty = true;
			Show(Number);
			ShowSkirts(Number);
			for (const FIntPoint& Way : GloamWaters::Ways)
			{
				const FIntPoint Beside = Spot.Cell + Way;
				if (Info.InGrid(Beside) && Numbers[Info.ToIndex(Beside)] != INDEX_NONE) { ShowSkirts(Numbers[Info.ToIndex(Beside)]); }
			}
		}
		if (Spot.Shift >= 1.f && !Spot.bClosing && (!Spot.bClosed || Spot.bWalled)) { Moving.RemoveAtSwap(Next, EAllowShrinking::No); }
	}
	Flush();
}

void AGloamWaters::TickBodies(float DeltaTime)
{
	const auto Look = [this, DeltaTime](AGloamCreature* Body)
	{
		if (!Body || !Body->IsUp() || Crosses(*Body)) { return; }
		const FVector Here = Body->GetActorLocation();
		const double Wide = Body->GetSimpleCollisionRadius() + 6.0;
		for (const FIntPoint& Way : GloamWaters::Ways)
		{
			const int32 Near = NumberAt(Here + FVector(Way.X, Way.Y, 0.0) * Wide);
			if (Near != INDEX_NONE) { Spots[Near].Inside = Turn; }
		}
		const int32 Number = NumberAt(Here);
		if (Number == INDEX_NONE) { return; }
		Spots[Number].Inside = Turn;
		if (Spots[Number].bClosed) { Carry(*Body, Spots[Number], DeltaTime); }
	};
	for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(GetWorld())) { Look(Entry.Get()); }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { Look(Entry.Get()); }
	for (int32 Index = Caught.Num() - 1; Index >= 0; --Index) { if (Caught[Index].Seen != Turn) { Caught.RemoveAtSwap(Index, EAllowShrinking::No); } }
}

// To the nearest ground that is always open. He may swim himself, at half his pace; the water does the rest.
void AGloamWaters::Carry(AGloamCreature& Body, const FSpot& Spot, float DeltaTime)
{
	FCaught* Mine = Caught.FindByPredicate([&Body](const FCaught& One) { return One.Who.Get() == &Body; });
	if (!Mine)
	{
		Mine = &Caught.AddDefaulted_GetRef();
		Mine->Who = &Body;
		UGloamFx* Fx = GetFx();
		if (Fx && Body.GetTeam() == EGloamTeam::Hero) { Fx->Cue(EGloamCue::Plunge, Body.GetActorLocation()); }
	}
	Mine->Seen = Turn;
	Mine->For += DeltaTime;
	// Somebody who is where a wall stands already was brought there by something else: no way leads him out on foot.
	if (Spot.bWalled || Mine->For > GloamWaters::CarryMost)
	{
		if (PutAshore(Body, Spot.Index)) { return; }
	}
	const FGloamLies& Lies = GloamWaters::Now();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const int32 Goal = Lies.Out.IsValidIndex(Spot.Index) ? Lies.Out[Spot.Index] : INDEX_NONE;
	if (Goal == INDEX_NONE) { return; }
	const FVector Way = (Info.CellToWorld(FIntPoint(Goal % Info.Width, Goal / Info.Width)) - Body.GetActorLocation()).GetSafeNormal2D();
	Body.AddActorWorldOffset(Way * (GloamWaters::CarrySpeed * DeltaTime), true);
}

bool AGloamWaters::PutAshore(AGloamCreature& Body, int32 Index)
{
	const FGloamLies& Lies = GloamWaters::Now();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const int32 Goal = Lies.Out.IsValidIndex(Index) ? Lies.Out[Index] : INDEX_NONE;
	FVector Place = Info.CellToWorld(Goal != INDEX_NONE ? FIntPoint(Goal % Info.Width, Goal / Info.Width) : Info.Start);
	FGloamExtrasHand::Flow(*Mode).FindFreeNear(Place, Body.GetSimpleCollisionRadius() + 8.f, Place);
	Place.Z = Body.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
	if (UCharacterMovementComponent* Walk = Body.GetCharacterMovement()) { Walk->StopMovementImmediately(); }
	return Body.TeleportTo(Place, Body.GetActorRotation(), false, true);
}

void AGloamWaters::TickCurrents(float DeltaTime)
{
	const auto Drift = [this, DeltaTime](AGloamCreature& Body)
	{
		FVector Way;
		if (PullAt(Body.GetActorLocation(), Way)) { Body.AddActorWorldOffset(Way * (GloamBelow::Current * DeltaTime), true); }
	};
	for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(GetWorld())) { if (AGloamCreature* Body = Entry.Get()) { if (Body->IsUp()) { Drift(*Body); } } }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Crosses(*Foe)) { Drift(*Foe); }
	}
	NextMote -= DeltaTime;
	if (NextMote > 0.f) { return; }
	NextMote = 0.09f;
	const AGloamWizard* Hero = GetHero();
	UGloamFx* Fx = Hero ? GetFx() : nullptr;
	if (!Fx) { return; }
	const FVector Somewhere = Hero->GetActorLocation() + FVector(FMath::FRandRange(-1300.f, 1300.f), FMath::FRandRange(-1300.f, 1300.f), 0.0);
	FVector Way;
	// A few looks, so that a narrow ford shows it too. Only the picture is random here.
	for (int32 Try = 0; Try < 10; ++Try)
	{
		const FVector Place = Try == 0 ? Somewhere : Hero->GetActorLocation() + FVector(FMath::FRandRange(-1100.f, 1100.f), FMath::FRandRange(-1100.f, 1100.f), 0.0);
		if (!PullAt(Place, Way)) { continue; }
		Fx->Motes(EGloamMote::Bubble, GloamWatersBelowLocal::Flat(Place) + FVector(0.0, 0.0, 10.0), Way, 3, 330.f, 0.06f, 1.4f, FLinearColor(0.7f, 0.92f, 1.f));
		return;
	}
}

// Fog that lies still takes the breath of whoever stays in it. It never takes the last of it.
void AGloamWaters::TickFog(float DeltaTime)
{
	AGloamWizard* Hero = GetHero();
	if (!Hero || LieAt(Hero->GetActorLocation()) != EGloamLie::Fog)
	{
		FogFor = FMath::Max(0.f, FogFor - 2.f * DeltaTime);
		FogBeat = 0.f;
		return;
	}
	FogFor = FMath::Min(FogFor + DeltaTime, 10.f);
	if (FogFor < GloamWaters::FogSparing) { return; }
	FogBeat -= DeltaTime;
	if (FogBeat > 0.f) { return; }
	FogBeat = GloamWaters::FogEvery;
	if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Spore, Hero->GetActorLocation(), FVector::UpVector, 14, 90.f, 0.9f, 1.2f, FLinearColor(0.6f, 0.9f, 0.35f)); }
	if (Hero->HealthFraction() <= GloamWaters::FogShare * 2.f) { return; }
	FGloamHit Hit;
	Hit.Amount = Hero->GetMaxHealth() * GloamWaters::FogShare;
	Hit.bStatus = false;
	Hit.Origin = Hero->GetActorLocation();
	Hero->TakeHit(Hit, nullptr);
}

// Nothing that a hero has won lies where he cannot get it.
void AGloamWaters::TickFlotsam(float DeltaTime)
{
	NextFlotsam -= DeltaTime;
	if (NextFlotsam > 0.f) { return; }
	NextFlotsam = GloamWatersBelowLocal::FlotsamEvery;
	const FGloamLies& Lies = GloamWaters::Now();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It)
	{
		const int32 Number = NumberAt(It->GetRest());
		if (Number == INDEX_NONE || !Spots[Number].bClosed) { continue; }
		const int32 Goal = Lies.Out.IsValidIndex(Spots[Number].Index) ? Lies.Out[Spots[Number].Index] : INDEX_NONE;
		if (Goal == INDEX_NONE) { continue; }
		FVector Place = Info.CellToWorld(FIntPoint(Goal % Info.Width, Goal / Info.Width));
		Place += FVector(((It->GetUniqueID() % 5) - 2.0) * 45.0, ((It->GetUniqueID() / 5 % 5) - 2.0) * 45.0, 0.0);       // not all on one spot
		FGloamExtrasHand::Flow(*Mode).FindFreeNear(Place, 10.f, Place);
		It->Wash(Place);
	}
}

void AGloamWaters::Learn()
{
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Crosses(*Foe) && !Foe->GetCapsuleComponent()->GetMoveIgnoreActors().Contains(this)) { Foe->MoveIgnoreActorAdd(this); }
	}
}

FString AGloamWaters::Report() const
{
	int32 Count[static_cast<int32>(EGloamLie::Count)] = {};
	int32 Shut = 0;
	int32 Walled = 0;
	for (const FSpot& Spot : Spots) { ++Count[static_cast<int32>(Spot.Now)]; Shut += Spot.bClosed ? 1 : 0; Walled += Spot.bWalled ? 1 : 0; }
	FString Line;
	for (int32 Lie = 1; Lie < static_cast<int32>(EGloamLie::Count); ++Lie) { if (Count[Lie] > 0) { Line += FString::Printf(TEXT("%d %s, "), Count[Lie], GloamWaters::NameOf(static_cast<EGloamLie>(Lie))); } }
	return FString::Printf(TEXT("%s%d cells no way at all (%d walled), %d on their way, %d caught, %s"), *Line, Shut, Walled, Moving.Num(), Caught.Num(), bAnyRuns ? TEXT("with currents") : TEXT("no currents"));
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING

namespace GloamWatersBelowLocal
{
	void PondCommand(const TArray<FString>& Args, UWorld* World)
	{
		GloamWaters::AskForPond();
		UE_LOG(LogGloam, Display, TEXT("The next floor without a machine gets a pond, where it has a room for one"));
	}

	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWaters* Water = AGloamWaters::Find(World);
		UE_LOG(LogGloam, Display, TEXT("Waters: %s"), Water ? *Water->Report() : TEXT("nothing but what the builder has laid"));
	}

	// To the edge of the nearest cell in which this lies: ankle, knee, deep, ice, frozen, clinker, crust, molten, fog, raft or run.
	void GoCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		const AGloamWaters* Water = AGloamWaters::Find(World);
		if (!Mode || !Hero || !Water || !Mode->IsFloorReady()) { UE_LOG(LogGloam, Display, TEXT("No water with rules on this floor")); return; }
		const FString Name = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("deep"));
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		double Best = TNumericLimits<double>::Max();
		FVector Goal = FVector::ZeroVector;
		for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
		{
			const FVector Place = Info.CellToWorld(FIntPoint(Index % Info.Width, Index / Info.Width));
			FVector Way;
			const EGloamLie Lie = Water->LieOf(Index);
			const bool bThis = Name == TEXT("run") ? Water->PullAt(Place, Way) : Lie != EGloamLie::Dry && FString(GloamWaters::NameOf(Lie)).Contains(Name);
			const double Far = FVector::DistSquared2D(Place, Hero->GetActorLocation());
			if (bThis && Far < Best) { Best = Far; Goal = Place; }
		}
		if (Best == TNumericLimits<double>::Max()) { UE_LOG(LogGloam, Display, TEXT("Nothing of that kind here: %s"), *Name); return; }
		FVector Place = Goal;
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Goal, 45.f, Place)) { return; }
		const FVector Look = (Goal - Place).GetSafeNormal2D();
		Place.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		Hero->TeleportTo(Place, Look.IsNearlyZero() ? Hero->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	FAutoConsoleCommandWithWorldAndArgs PondCall(TEXT("Gloam.Waters.Pond"), TEXT("The next floor gets a pond to walk round. Use it before Gloam.Biome, Gloam.Descend and the like"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PondCommand));
	FAutoConsoleCommandWithWorldAndArgs ReportCall(TEXT("Gloam.Waters.Report"), TEXT("What lies on the cells of this floor, and how many of them are no way"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReportCommand));
	FAutoConsoleCommandWithWorldAndArgs GoCall(TEXT("Gloam.Waters.Go"), TEXT("To the nearest cell of a kind: Gloam.Waters.Go ankle|knee|deep|ice|frozen|clinker|crust|molten|fog|raft|run"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GoCommand));
}

#endif
