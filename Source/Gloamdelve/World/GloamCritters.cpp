#include "GloamCritters.h"

#include "GloamAssets.h"
#include "GloamFloorBuilder.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"

namespace GloamCrittersLocal
{
	constexpr float Awake = 2200.f;
	constexpr float Shy = 330.f;
	constexpr int32 Most = 36;

	const TCHAR* MeshOf(EGloamCritter Kind)
	{
		switch (Kind)
		{
		case EGloamCritter::Crab: return TEXT("SM_CritterCrab");
		case EGloamCritter::Moth: return TEXT("SM_CritterMoth");
		case EGloamCritter::Fish: return TEXT("SM_CritterFish");
		default:                  return TEXT("SM_CritterRat");
		}
	}
}

AGloamCritters::AGloamCritters()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

void AGloamCritters::Fill(AGloamGameMode* InMode, const AGloamFloorBuilder& Builder)
{
	using namespace GloamCrittersLocal;
	Mode = InMode;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const bool bCrabs = Info.Biome == EGloamBiome::KelpGardens || Info.Biome == EGloamBiome::GlassReef || Info.Biome == EGloamBiome::Maw || Info.Biome == EGloamBiome::Salt;
	TArray<FIntPoint> Dry;
	TArray<FIntPoint> Wet;
	for (int32 Index = 0; Index < Info.Cells.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
		if (Info.IsOpen(Cell) && Info.Cells[Index] == EGloamCell::Room) { (Builder.IsWet(Cell) ? Wet : Dry).Add(Cell); }
	}

	constexpr int32 Kinds = static_cast<int32>(EGloamCritter::Count);
	int32 Counts[Kinds] = {};
	auto Put = [&](EGloamCritter Kind, const FVector& Home)
	{
		FCritter& One = List.AddDefaulted_GetRef();
		One.Kind = Kind;
		One.Index = Counts[static_cast<int32>(Kind)]++;
		One.Home = One.At = Home;
		One.Yaw = One.WantYaw = FMath::FRandRange(0.f, 360.f);
		One.Phase = FMath::FRandRange(0.f, 20.f);
		One.Mood = FMath::FRandRange(0.f, 3.f);
	};
	// The Star Vault has nothing that scurries, only moths at its lamps.
	const int32 Scurry = Info.Biome == EGloamBiome::StarVault || Dry.Num() == 0 ? 0 : FMath::Clamp(Dry.Num() / 40, 4, 14);
	for (int32 Index = 0; Index < Scurry; ++Index)
	{
		const FVector Home = Info.CellToWorld(Dry[FMath::RandRange(0, Dry.Num() - 1)]) + FVector(FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(-150.f, 150.f), 0.0);
		Put(bCrabs ? EGloamCritter::Crab : EGloamCritter::Rat, Home);
	}
	for (int32 Index = 0; Index < Wet.Num() && Index < 14; ++Index)
	{
		Put(EGloamCritter::Fish, Info.CellToWorld(Wet[FMath::RandRange(0, Wet.Num() - 1)]) + FVector(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f), 3.0));
	}
	const TArray<FVector>& Lamps = Builder.LampSpots();
	for (int32 Index = 0; Index < Lamps.Num() && List.Num() < Most; Index += 2) { Put(EGloamCritter::Moth, Lamps[Index]); }

	UGloamAssets* Assets = UGloamAssets::Get(this);
	Sheets.SetNum(Kinds);
	Fixes.SetNum(Kinds);
	for (int32 Kind = 0; Kind < Kinds && Assets; ++Kind)
	{
		const FGloamMesh Found = Counts[Kind] > 0 ? Assets->Find(MeshOf(static_cast<EGloamCritter>(Kind))) : FGloamMesh();
		if (!Found.Mesh) { continue; }
		Fixes[Kind] = Found.Fix;
		UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
		Set->SetMobility(EComponentMobility::Movable);
		Set->SetupAttachment(Base);
		Set->SetStaticMesh(Found.Mesh);
		if (Found.Material) { Set->SetMaterial(0, Found.Material); }
		Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Set->SetGenerateOverlapEvents(false);
		Set->SetCanEverAffectNavigation(false);
		Set->SetCastShadow(false);
		Set->RegisterComponent();
		TArray<FTransform> Hidden;
		Hidden.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Counts[Kind]);
		Set->AddInstances(Hidden, false, true, false);
		Sheets[Kind] = Set;
	}
}

void AGloamCritters::Think(FCritter& One, const FVector& Hero)
{
	const FVector Away = One.At - Hero;
	const float Near = One.Kind == EGloamCritter::Fish ? 240.f : GloamCrittersLocal::Shy;
	if (One.Kind != EGloamCritter::Moth && Away.SizeSquared2D() < FMath::Square(Near))
	{
		if (One.Fear <= 0.f) { One.Fear = FMath::FRandRange(1.2f, 2.f); }
		One.WantYaw = Away.Rotation().Yaw + 25.f * FMath::Sin(Clock * 5.f + One.Phase);
		One.Pace = One.Kind == EGloamCritter::Fish ? 260.f : (One.Kind == EGloamCritter::Crab ? 250.f : 430.f);
		return;
	}
	if (One.Fear > 0.f || One.Mood > 0.f) { return; }
	// Some steps, then a stop, never far from home.
	One.Mood = FMath::FRandRange(0.6f, 2.6f);
	const bool bStroll = FMath::FRand() < 0.6f;
	One.Pace = bStroll ? (One.Kind == EGloamCritter::Rat ? 90.f : 45.f) : 0.f;
	const FVector Back = One.Home - One.At;
	One.WantYaw = Back.SizeSquared2D() > FMath::Square(260.0) ? Back.Rotation().Yaw : FMath::FRandRange(0.f, 360.f);
}

void AGloamCritters::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero) { return; }
	Clock += DeltaTime;
	const FVector Here = Hero->GetActorLocation();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (FCritter& One : List)
	{
		UInstancedStaticMeshComponent* Set = Sheets[static_cast<int32>(One.Kind)];
		if (!Set || One.bGone || FVector::DistSquared2D(One.At, Here) > FMath::Square(GloamCrittersLocal::Awake)) { continue; }
		One.Mood -= DeltaTime;
		One.Fear -= DeltaTime;
		FTransform Now;
		if (One.Kind == EGloamCritter::Moth)
		{
			const float Turn = Clock * 2.3f + One.Phase;
			const FVector Spot = One.Home + FVector(FMath::Cos(Turn) * 46.0, FMath::Sin(Turn * 1.3) * 40.0, FMath::Sin(Turn * 2.1) * 26.0);
			const FVector Way = Spot - One.At;
			One.At = Spot;
			// Wing beats: the thin body rolls quickly.
			Now = FTransform(FRotator(12.0, Way.Rotation().Yaw, 34.0 * FMath::Sin(Clock * 38.0 + One.Phase)), Spot);
		}
		else
		{
			Think(One, Here);
			One.Yaw = FMath::FixedTurn(One.Yaw, One.WantYaw, (One.Fear > 0.f ? 900.f : 240.f) * DeltaTime);
			const FVector Next = One.At + FRotator(0.f, One.Yaw, 0.f).Vector() * (One.Pace * DeltaTime);
			const FIntPoint To = Info.WorldToCell(Next);
			if (Mode->IsWalkable(Next)) { One.At = Next; }
			else if (One.Fear > 0.f && One.Kind != EGloamCritter::Fish && !Info.IsOpen(To)) { One.bGone = true; }    // into a hole in the wall
			else { One.WantYaw = One.Yaw + 120.f; One.Mood = 0.4f; }
			if (One.bGone) { Now = FTransform(FQuat::Identity, One.At, FVector::ZeroVector); }
			else
			{
				const float Wag = One.Pace > 0.f ? FMath::Sin(Clock * (One.Kind == EGloamCritter::Fish ? 16.f : 24.f) + One.Phase) : 0.f;
				// Crabs walk sideways.
				const float Turned = One.Yaw + (One.Kind == EGloamCritter::Crab ? 90.f : 0.f) + (One.Kind == EGloamCritter::Fish ? 14.f * Wag : 0.f);
				Now = FTransform(FRotator(0.f, Turned, One.Kind == EGloamCritter::Fish ? 0.f : 5.f * Wag), One.At);
			}
		}
		Set->UpdateInstanceTransform(One.Index, Fixes[static_cast<int32>(One.Kind)] * Now, true, false, false);
	}
}
