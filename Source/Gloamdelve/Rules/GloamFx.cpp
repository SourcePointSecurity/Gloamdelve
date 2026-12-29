// Pooled effects. Hero magic is drawn as boiling bursts, shock rings and crackling lines with particles around them; foe
// warnings are always coral. A fixed set of parts is reused, so a busy fight costs no more than the pool.
#include "GloamFx.h"
#include "Foes/GloamWarningClock.h"
#include "Foes/GloamWarningPlane.h"
#include "Rules/GloamElements.h"

#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GloamAssets.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamMotes.h"
#include "GloamSoundBank.h"
#include "Rules/GloamScore.h"
#include "Gloamdelve.h"
#include "Fx/GloamSparks.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamLens.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamQuality.h"
#include "Rules/GloamSurfaces.h"
#include "World/GloamWaterSkin.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "World/GloamAtmosphere.h"
#include "World/GloamSky.h"
#include "Sound/ReverbEffect.h"
#include "Sound/SoundWavePCMBuffer.h"

namespace GloamFxLocal
{
	float MusicBack = 1.f;                              // how much of the music is let through right now, see TickSoundscape
	// Pool sizes, in the order Shell, Ring, Disc, Beam, Mark, Ribbon, Blast, Haze.
	constexpr int32 PartLimits[] = { 24, 64, 64, 64, 144, 72, 32, 14 };
	constexpr int32 MostScars = 28;
	constexpr int32 MostTrails = 96;
	constexpr double SheetShare = 1.2;           // our marks leave a rim of a fifth around the shape, for the glow
	constexpr float ScarSeconds = 9.f;
	constexpr double BlastSquare = 1.6;          // the square of a burst reaches this far past its radius, for what is thrown out
	constexpr float Forever = 1.0e6f;            // seconds; for what somebody else ends
	constexpr int32 HomeWeather = GloamCount<EGloamBiome>();     // the rows after the last biome in the table of weather
	constexpr int32 LightCount = 12;
	constexpr int32 SparksPerSet = 64;

	const FLinearColor Coral(1.f, 0.25f, 0.20f);
	constexpr float FloorGap = 3.f;              // floor marks float this far above the floor
	constexpr float FadeSeconds = 0.25f;         // how long a pool takes to appear and to go
	constexpr float Gravity = 980.f;

	// Higher ranks may take parts from lower ones when the pool is empty. A warning is never taken by anything but a warning.
	constexpr int32 RankScar = 0;
	constexpr int32 RankFlash = 1;
	constexpr int32 RankPool = 2;
	constexpr int32 RankWarning = 3;

	// Which particles belong to an element: many small ones, and a few of the second kind.
	EGloamMote FirstMote(EGloamElement Element) { return GloamElements::Primary(Element); }
	EGloamMote SecondMote(EGloamElement Element) { return GloamElements::Secondary(Element); }
	// Smoke, dust and what is left of a foe keep their own colour; what glows takes that of the element.
	FLinearColor MoteTint(EGloamMote Kind, EGloamElement Element)
	{
		const bool bOwn = Kind == EGloamMote::Smoke || Kind == EGloamMote::Dust || Kind == EGloamMote::Ash || Kind == EGloamMote::Coal || Kind == EGloamMote::Page;
		return bOwn ? FLinearColor::White : GloamElementColour(Element);
	}

	// How high the light over a dropped item stands.
	float LootHeight(EGloamRarity Rarity)
	{
		switch (Rarity)
		{
		case EGloamRarity::Etched:  return 190.f;
		case EGloamRarity::Gilded:  return 290.f;
		case EGloamRarity::Storied: return 430.f;
		case EGloamRarity::Matched: return 430.f;
		case EGloamRarity::Moonlit: return 360.f;
		case EGloamRarity::Abyssal: return 540.f;
		default:                    return 0.f;           // plain things only get a pale spot on the floor
		}
	}

	UMaterialInterface* LoadSkin(const TCHAR* Name)
	{
		const FString Package = FString::Printf(TEXT("/Game/Fx/%s"), Name);
		return FPackageName::DoesPackageExist(Package)
			? LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name), nullptr, LOAD_NoWarn | LOAD_Quiet) : nullptr;
	}

	// A flat square for a mark of this half length and half width, lying on the floor.
	FTransform Sheet(const FVector& Middle, double HalfLong, double HalfWide, double Yaw)
	{
		return FTransform(FRotator(0.0, Yaw, 0.0), Middle, FVector(HalfLong * SheetShare / 50.0, HalfWide * SheetShare / 50.0, 1.0));
	}

	FTransform Flat(const FVector& At, float Radius)
	{
		const double Scale = FMath::Max(Radius, 1.f) * 2.0 / 100.0;      // the shapes are 100 cm wide
		return FTransform(FQuat::Identity, At, FVector(Scale, Scale, 1.0));
	}

	// The beam shape stretched from one point to another.
	FTransform Along(const FVector& From, const FVector& To, float Width, float Height)
	{
		const FVector Way = To - From;
		const double Length = FMath::Max(Way.Size(), 1.0);
		return FTransform(FRotationMatrix::MakeFromX(Way.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector)).ToQuat(), (From + To) * 0.5,
			FVector(Length / 100.0, FMath::Max(Width, 0.5f) / 100.0, FMath::Max(Height, 0.5f) / 100.0));
	}

	FVector OnFloor(const FVector& At)
	{
		return FVector(At.X, At.Y, FloorGap);
	}
}

UGloamFx* UGloamFx::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamFx>() : nullptr;
}

TStatId UGloamFx::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamFx, STATGROUP_Tickables);
}

bool UGloamFx::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UGloamFx::Deinitialize()
{
	for (const TObjectPtr<UAudioComponent>& Layer : Layers)
	{
		if (IsValid(Layer)) { Layer->Stop(); }
	}
	Layers.Reset();
	SetRoom(INDEX_NONE);
	Forget();
	Super::Deinitialize();
}

void UGloamFx::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UWorld* World = GetWorld();
	if (World && !World->IsPaused())
	{
		Focus = FocusPoint();
	}
	TickSoundscape();
	if ((WeatherBiome != INDEX_NONE || bHome) && !PoolActor)
	{
		Prepare();
	}
	if (!PoolActor || !World || World->IsPaused())
	{
		return;
	}
	if (!IsValid(PoolActor))
	{
		Forget();                                // somebody destroyed it; the next effect makes a new one
		return;
	}
	const UGloamGuard* Guard = UGloamGuard::Get(this);       // trial: after a late dodge the warnings of slowed foes fill as slowly
	for (int32 Index = Effects.Num() - 1; Index >= 0; --Index)
	{
		FEffect& Effect = Effects[Index];
		const float LocalStep = Guard ? DeltaTime * Guard->MarkPace(Effect.Handle) : DeltaTime;
		const bool bWarning = Effect.Kind == EKind::WarnCircle || Effect.Kind == EKind::WarnLine;
		Effect.Age += bWarning ? GloamWarningClock::Step(Effect.WarningFrame, GFrameCounter, LocalStep) : LocalStep;
		if (Effects[Index].Age >= Effects[Index].Life)
		{
			EndEffect(Index);
		}
		else
		{
			KeepUp(Effects[Index]);
			Shed(Effects[Index], DeltaTime);
			Draw(Effects[Index]);
		}
	}
	TickSparks(DeltaTime);
	TickLights(DeltaTime);
	TickTrails(DeltaTime);
	Clock = FMath::Fmod(Clock + DeltaTime, 3600.f);
	if (Swarm)
	{
		const int32 Sky = bHome ? GloamFxLocal::HomeWeather : WeatherBiome;
		if (Sky != INDEX_NONE)
		{
			Swarm->SetWeather(Sky, bWeatherBoss && !bHome);      // does nothing while it is already so
		}
		Swarm->Tick(DeltaTime, Focus);
	}
	if (!bHome && WeatherBiome == GloamIndex(EGloamBiome::BoilerDeeps))
	{
		// Hot air stands over the boiler floors. It only bends the picture, so it hides nothing.
		NextShimmer -= DeltaTime;
		if (NextShimmer <= 0.f)
		{
			NextShimmer = FMath::FRandRange(0.8f, 1.6f);
			const FVector Aside = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(200.0, 1000.0);
			BendAir(Focus + Aside + FVector(0.0, 0.0, 120.0), FMath::FRandRange(170.f, 270.f), 4.f, 0.5f);
		}
	}
}

// Where the picture is seen from.
FVector UGloamFx::EyePoint() const
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	FVector Eye = Focus + FVector(-700.0, -700.0, 1200.0);
	if (Player)
	{
		FRotator Look;
		Player->GetPlayerViewPoint(Eye, Look);
	}
	return Eye;
}

FVector UGloamFx::FocusPoint() const
{
	const UWorld* World = GetWorld();
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player)
	{
		return Focus;
	}
	FVector Eye;
	FRotator Look;
	Player->GetPlayerViewPoint(Eye, Look);
	const FVector Way = Look.Vector();
	return Way.Z < -0.05 && Eye.Z > 0.0 ? FVector(Eye.X - Way.X * Eye.Z / Way.Z, Eye.Y - Way.Y * Eye.Z / Way.Z, 0.0) : FVector(Eye.X, Eye.Y, 0.0);
}

bool UGloamFx::IsNear(const FVector& At, double Reach) const
{
	return FVector::DistSquared2D(At, Focus) < FMath::Square(Reach) || !GetWorld() || !GetWorld()->GetFirstPlayerController();
}

// ---------------------------------------------------------------- Pool

bool UGloamFx::Prepare()
{
	UWorld* World = GetWorld();
	if (IsValid(PoolActor))
	{
		return true;
	}
	if (!World || World->bIsTearingDown || !FApp::CanEverRender())
	{
		return false;
	}
	Forget();
	UGloamAssets* Assets = UGloamAssets::Get(World);
	if (!Assets)
	{
		return false;
	}

	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PoolActor = World->SpawnActor<AActor>(Params);
	if (!PoolActor)
	{
		return false;
	}
	USceneComponent* Root = NewObject<USceneComponent>(PoolActor);
	Root->SetMobility(EComponentMobility::Movable);
	PoolActor->SetRootComponent(Root);
	Root->RegisterComponent();

	for (int32 Index = 0; Index < GloamFxLocal::LightCount; ++Index)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(PoolActor);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetupAttachment(Root);
		Light->SetCastShadows(false);
		Light->SetIntensityUnits(ELightUnits::Candelas);     // the same unit as the lantern and the wall lamps
		Light->SetVisibility(false);
		Light->RegisterComponent();
		Lights.Add(Light);
	}
	Flashes.SetNum(GloamFxLocal::LightCount);

	if (!bLookedForSkins)
	{
		bLookedForSkins = true;
		MarkBase = GloamFxLocal::LoadSkin(TEXT("M_FxMark"));
		RibbonBase = GloamFxLocal::LoadSkin(TEXT("M_FxBeam"));
		BlastBase = GloamFxLocal::LoadSkin(TEXT("M_FxBurst"));
		HazeBase = GloamFxLocal::LoadSkin(TEXT("M_FxHaze"));
	}
	Swarm = NewObject<UGloamMotes>(this);
	Swarm->Prepare(PoolActor);
	bRich = MarkBase && RibbonBase && BlastBase && Swarm->GetSheet();

	const FGloamMesh Shard = Assets->Find(TEXT("SM_FxShard"));
	UMaterialInterface* SparkBase = Assets->SparkMaterial();
	TArray<FTransform> Hidden;
	Hidden.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), GloamFxLocal::SparksPerSet);
	for (int32 Element = 0; Element < GloamCount<EGloamElement>(); ++Element)
	{
		UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(PoolActor);
		Set->SetMobility(EComponentMobility::Movable);
		Set->SetupAttachment(Root);
		Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Set->SetGenerateOverlapEvents(false);
		Set->SetCanEverAffectNavigation(false);
		Set->SetCastShadow(false);
		Set->SetStaticMesh(Shard.Mesh);
		if (SparkBase)
		{
			UMaterialInstanceDynamic* Skin = UMaterialInstanceDynamic::Create(SparkBase, this);
			UGloamAssets::Paint(Skin, GloamElementColour(static_cast<EGloamElement>(Element)), 4.f);
			Set->SetMaterial(0, Skin);
		}
		Set->RegisterComponent();
		Set->AddInstances(Hidden, false, false, false);
		SparkSets.Add(Set);
	}
	SparkList.SetNum(GloamCount<EGloamElement>() * GloamFxLocal::SparksPerSet);
	NextSpark.Init(0, GloamCount<EGloamElement>());
	LiveSparks.Init(0, GloamCount<EGloamElement>());
	return true;
}

void UGloamFx::Forget()
{
	Parts.Reset();
	PartSkins.Reset();
	PartShapes.Reset();
	PartFixes.Reset();
	PartUsed.Reset();
	Lights.Reset();
	Flashes.Reset();
	SparkSets.Reset();
	SparkList.Reset();
	NextSpark.Reset();
	LiveSparks.Reset();
	Effects.Reset();
	Trails.Reset();
	if (Swarm)
	{
		Swarm->Forget();
	}
	Swarm = nullptr;
	PoolActor = nullptr;
}

int32 UGloamFx::RankOf(EKind Kind)
{
	switch (Kind)
	{
	case EKind::WarnCircle: case EKind::WarnLine: case EKind::Lock:  return GloamFxLocal::RankWarning;
	case EKind::Pool: case EKind::Loot: case EKind::Chain:           return GloamFxLocal::RankPool;
	case EKind::Scar: case EKind::Haze:                              return GloamFxLocal::RankScar;
	default:                                                         return GloamFxLocal::RankFlash;
	}
}

bool UGloamFx::IsHeld(EKind Kind)
{
	return Kind == EKind::Pool || Kind == EKind::Loot || Kind == EKind::Lock || Kind == EKind::Chain;
}

float UGloamFx::HeldShare(const FEffect& Effect)
{
	return FMath::Clamp(FMath::Min(Effect.Age, Effect.Life - Effect.Age) / GloamFxLocal::FadeSeconds, 0.f, 1.f);
}

int32 UGloamFx::TakePart(EShape Shape, int32 Rank)
{
	static_assert(UE_ARRAY_COUNT(GloamFxLocal::PartLimits) == static_cast<int32>(EShape::Count), "one pool size per shape");
	int32 Made = 0;
	for (int32 Index = 0; Index < Parts.Num(); ++Index)
	{
		if (PartShapes[Index] == Shape)
		{
			++Made;
			if (!PartUsed[Index])
			{
				PartUsed[Index] = true;
				return Index;
			}
		}
	}

	if (Made < GloamFxLocal::PartLimits[static_cast<int32>(Shape)])
	{
		UGloamAssets* Assets = UGloamAssets::Get(GetWorld());
		static const FName Names[] = { TEXT("SM_FxShell"), TEXT("SM_FxRing"), TEXT("SM_FxDisc"), TEXT("SM_FxBeam") };
		const bool bOwnSkin = Shape >= EShape::Mark;
		FGloamMesh Found;
		if (bOwnSkin)
		{
			Found.Mesh = Swarm ? Swarm->GetSheet() : nullptr;
		}
		else if (Assets)
		{
			Found = Assets->Find(Names[static_cast<int32>(Shape)]);
		}
		if (!Found.Mesh)
		{
			return INDEX_NONE;
		}
		UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(PoolActor);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetupAttachment(PoolActor->GetRootComponent());
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetGenerateOverlapEvents(false);
		Part->SetCanEverAffectNavigation(false);
		Part->SetCastShadow(false);
		Part->bReceivesDecals = false;
		Part->SetStaticMesh(Found.Mesh);
		Part->bAffectDynamicIndirectLighting = !bOwnSkin;
		Part->bVisibleInRayTracing = !bOwnSkin;
		UMaterialInterface* Base = nullptr;
		switch (Shape)
		{
		case EShape::Mark:   Base = MarkBase; break;
		case EShape::Ribbon: Base = RibbonBase; break;
		case EShape::Blast:  Base = BlastBase; break;
		case EShape::Haze:   Base = HazeBase; break;
		default:             Base = Assets->Material(Shape == EShape::Disc ? EGloamMat::Veil : EGloamMat::Glow); break;
		}
		UMaterialInstanceDynamic* Skin = Base ? UMaterialInstanceDynamic::Create(Base, this) : nullptr;
		for (int32 Slot = 0; Skin && Slot < Part->GetNumMaterials(); ++Slot)
		{
			Part->SetMaterial(Slot, Skin);
		}
		Part->SetVisibility(false);
		Part->RegisterComponent();
		Parts.Add(Part);
		PartSkins.Add(Skin);
		PartShapes.Add(Shape);
		PartFixes.Add(Found.Fix);
		PartUsed.Add(true);
		return Parts.Num() - 1;
	}

	// The pool is empty: end the least important running effect that has such a part, the one closest to its end first.
	int32 Victim = INDEX_NONE;
	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		const FEffect& Effect = Effects[Index];
		const bool bHasShape = (Effect.Main != INDEX_NONE && PartShapes[Effect.Main] == Shape)
			|| (Effect.Rim != INDEX_NONE && PartShapes[Effect.Rim] == Shape);
		if (!bHasShape || RankOf(Effect.Kind) > Rank)
		{
			continue;
		}
		const bool bBetter = Victim == INDEX_NONE || RankOf(Effect.Kind) < RankOf(Effects[Victim].Kind)
			|| (RankOf(Effect.Kind) == RankOf(Effects[Victim].Kind) && Effect.Life - Effect.Age < Effects[Victim].Life - Effects[Victim].Age);
		if (bBetter)
		{
			Victim = Index;
		}
	}
	if (Victim == INDEX_NONE)
	{
		return INDEX_NONE;
	}
	EndEffect(Victim);
	return TakePart(Shape, Rank);                // now there is a free one
}

void UGloamFx::FreePart(int32& Part)
{
	if (Parts.IsValidIndex(Part))
	{
		PartUsed[Part] = false;
		if (IsValid(Parts[Part]))
		{
			Parts[Part]->SetVisibility(false);
		}
	}
	Part = INDEX_NONE;
}

void UGloamFx::PlacePart(int32 Part, const FTransform& Where, const FLinearColor& Colour, float Alpha, float Glow)
{
	if (!Parts.IsValidIndex(Part) || !IsValid(Parts[Part]))
	{
		return;
	}
	Parts[Part]->SetWorldTransform(PartFixes[Part] * Where);
	const float Shown = FMath::Clamp(Alpha, 0.f, 1.f);
	UGloamAssets::Paint(PartSkins[Part], FLinearColor(Colour.R, Colour.G, Colour.B, Shown), Glow * Shown);
	if (!Parts[Part]->IsVisible())
	{
		Parts[Part]->SetVisibility(true);
	}
}

// Where is the square the mark lies in. Long is the length of the shape in widths; for a sweep it is half its angle.
// Marks fade over empty space. Sweeps and warnings crossing the raised hatch
// need to stay legible even where the floor is more than 70 cm down a view ray.
void UGloamFx::PlaceMark(int32 Part, const FTransform& Where, const FEffect& Effect, float Shape, float Share, float Alpha, float Glow, float Long)
{
	static const FName TintName(TEXT("Tint"));
	static const FName ParamsName(TEXT("Params"));
	static const FName ExtraName(TEXT("Extra"));
	static const FName GlowName(TEXT("Glow"));
	static const FName NowName(TEXT("Now"));

	if (!Parts.IsValidIndex(Part) || !IsValid(Parts[Part]) || !PartSkins[Part])
	{
		return;
	}
	Parts[Part]->SetWorldTransform(Where);
	UMaterialInstanceDynamic* Skin = PartSkins[Part];
	Skin->SetVectorParameterValue(TintName, FLinearColor(Effect.Colour.R, Effect.Colour.G, Effect.Colour.B, FMath::Clamp(Alpha, 0.f, 1.f)));
	Skin->SetVectorParameterValue(ParamsName, FLinearColor(Shape, Share, Effect.Seed, static_cast<float>(GloamIndex(Effect.Element))));
	const bool bHatch = (Effect.Kind == EKind::WarnCircle || Effect.Kind == EKind::WarnLine) && Effect.Lift >= GloamWarningPlane::Hatch;
	Skin->SetVectorParameterValue(ExtraName, FLinearColor(Long, Long, 1.f, Effect.Kind == EKind::Arc || bHatch ? 1.f : 0.f));
	Skin->SetScalarParameterValue(GlowName, Glow);
	Skin->SetScalarParameterValue(NowName, Clock);
	if (!Parts[Part]->IsVisible())
	{
		// Scars lie under pools, pools under spells, and warnings lie on top of everything on the floor.
		Parts[Part]->SetTranslucentSortPriority(RankOf(Effect.Kind) * 4 - 12);
		Parts[Part]->SetVisibility(true);
	}
}

// A band from one end to the other that turns its face to the camera.
namespace GloamFxLocal
{
	// The ribbon material reserves pattern 4 for vertical loot beacons.
	// Ice uses the braided water pattern with its own frost tint.
	static constexpr float LootRibbon = 4.f;
	static constexpr float SpellRibbon(EGloamElement Element)
	{
		switch (Element)
		{
		case EGloamElement::Ember: return 1.f;
		case EGloamElement::Brine:
		case EGloamElement::Frost: return 2.f;
		case EGloamElement::Volt: return 3.f;
		default: return 0.f;
		}
	}
	static_assert(SpellRibbon(EGloamElement::Frost) != LootRibbon);
}
void UGloamFx::PlaceRibbon(int32 Part, const FEffect& Effect, float Look, float Share, float Width, float Alpha, float Glow)
{
	if (!Parts.IsValidIndex(Part) || !IsValid(Parts[Part]) || !PartSkins[Part])
	{
		return;
	}
	const FVector Eye = EyePoint();
	const FVector Middle = (Effect.From + Effect.To) * 0.5;
	const double Length = FMath::Max(FVector::Dist(Effect.From, Effect.To), 1.0);
	const FVector Way = (Effect.To - Effect.From).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FQuat Turn = FRotationMatrix::MakeFromXZ(Way, Eye - Middle).ToQuat();
	Parts[Part]->SetWorldTransform(FTransform(Turn, Middle, FVector(Length / 100.0, FMath::Max(Width, 1.f) / 100.0, 1.0)));
	UMaterialInstanceDynamic* Skin = PartSkins[Part];
	Skin->SetVectorParameterValue(TEXT("Tint"), FLinearColor(Effect.Colour.R, Effect.Colour.G, Effect.Colour.B, FMath::Clamp(Alpha, 0.f, 1.f)));
	Skin->SetVectorParameterValue(TEXT("Params"), FLinearColor(Look, Share, Effect.Seed, static_cast<float>(Length / FMath::Max(Width, 1.f))));
	Skin->SetScalarParameterValue(TEXT("Glow"), Glow);
	Skin->SetScalarParameterValue(TEXT("Now"), Clock);
	if (!Parts[Part]->IsVisible())
	{
		Parts[Part]->SetVisibility(true);
	}
}

UMaterialInstanceDynamic* UGloamFx::PlaceFacing(int32 Part, const FVector& Middle, float HalfSize)
{
	if (!Parts.IsValidIndex(Part) || !IsValid(Parts[Part]) || !PartSkins[Part])
	{
		return nullptr;
	}
	const FVector Toward = (EyePoint() - Middle).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	const FVector Right = FVector::CrossProduct(Toward, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);      // to the right on the screen
	Parts[Part]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXZ(Right, Toward).ToQuat(), Middle, FVector(FMath::Max(HalfSize, 1.f) / 50.0)));
	if (!Parts[Part]->IsVisible())
	{
		Parts[Part]->SetTranslucentSortPriority(-2);     // over spells on the floor, but a warning still shows through
		Parts[Part]->SetVisibility(true);
	}
	return PartSkins[Part];
}

int32 UGloamFx::FindEffect(int32 Handle) const
{
	return Handle > 0 ? Effects.IndexOfByPredicate([Handle](const FEffect& Effect) { return Effect.Handle == Handle; }) : INDEX_NONE;
}

void UGloamFx::EndEffect(int32 Index)
{
	if (UGloamSparks* Real = UGloamSparks::Get(this); Real && IsHeld(Effects[Index].Kind)) { Real->End(Effects[Index].Handle); }
	FreePart(Effects[Index].Main);
	FreePart(Effects[Index].Rim);
	Effects.RemoveAt(Index);
}

int32 UGloamFx::Begin(FEffect&& Effect, EShape Main, bool bRim, EShape RimShape)
{
	const int32 Rank = RankOf(Effect.Kind);
	Effect.Seed = FMath::FRand();
	Effect.Life = FMath::Max(Effect.Life, 0.02f);
	Effect.Main = TakePart(Main, Rank);
	if (bRim)
	{
		Effect.Rim = TakePart(RimShape, Rank);
	}
	if (Effect.Main == INDEX_NONE && Effect.Rim == INDEX_NONE)
	{
		return 0;
	}
	LiftStep = (LiftStep + 1) % 24;
	Effect.Lift = 0.12f * LiftStep;
	if (Effect.Kind == EKind::WarnCircle || Effect.Kind == EKind::WarnLine)
	{
		if (const AGloamGameMode* Mode = AGloamGameMode::Get(this))
		{
			const GloamWarningPlane::FMark Mark{ Effect.From, Effect.To, Effect.Radius, Effect.Kind == EKind::WarnLine };
			Effect.Lift += Mark.ExtraLift(Mode->GetFloorInfo());
		}
	}
	LastHandle = LastHandle < MAX_int32 ? LastHandle + 1 : 1;
	Effect.Handle = LastHandle;
	Effects.Add(MoveTemp(Effect));
	Draw(Effects.Last());
	return LastHandle;
}

void UGloamFx::KeepUp(FEffect& Effect) const
{
	if (Effect.Kind != EKind::Lock && Effect.Kind != EKind::Chain)
	{
		return;
	}
	const USceneComponent* First = Effect.OnFrom.Get();
	const USceneComponent* Second = Effect.Kind == EKind::Chain ? Effect.OnTo.Get() : First;
	if (!IsValid(First) || !IsValid(Second))
	{
		Effect.Life = FMath::Min(Effect.Life, Effect.Age + GloamFxLocal::FadeSeconds);       // an end is gone: fade where it was
		return;
	}
	if (Effect.Kind == EKind::Lock)
	{
		Effect.From = GloamFxLocal::OnFloor(First->GetComponentLocation());
	}
	else
	{
		Effect.From = First->GetComponentLocation();
		Effect.To = Second->GetComponentLocation();
	}
}

void UGloamFx::Shed(FEffect& Effect, float DeltaTime)
{
	const bool bBurning = Effect.Kind == EKind::Pool && Effect.Element == EGloamElement::Ember;
	if ((!bBurning && Effect.Kind != EKind::Chain) || !Swarm || !Swarm->IsReady() || !IsNear(Effect.From, 1800.0))
	{
		return;
	}
	Effect.Owed = FMath::Min(Effect.Owed + DeltaTime * (bBurning ? FMath::Clamp(Effect.Radius / 14.f, 3.f, 22.f) : 14.f * Effect.Strength), 3.f);
	while (Effect.Owed >= 1.f)
	{
		Effect.Owed -= 1.f;
		if (bBurning)
		{
			const FVector Spot = Effect.From + FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * (Effect.Radius * 0.85 * FMath::Sqrt(FMath::FRand())) + FVector(0.0, 0.0, 14.0);
			const EGloamMote Kind = FMath::FRand() < 0.16f ? EGloamMote::Smoke : EGloamMote::Ember;
			Motes(Kind, Spot, FVector::UpVector, 1, 90.f, 0.5f, Kind == EGloamMote::Smoke ? 0.7f : 0.8f, GloamFxLocal::MoteTint(Kind, Effect.Element));
		}
		else
		{
			const EGloamMote Kind = GloamFxLocal::FirstMote(Effect.Element);
			Motes(Kind, FMath::Lerp(Effect.From, Effect.To, FMath::FRandRange(0.0, 1.0)), FVector::UpVector, 1, 70.f, 1.f, 0.7f, GloamFxLocal::MoteTint(Kind, Effect.Element));
		}
	}
}

// ---------------------------------------------------------------- Shapes over time

void UGloamFx::Draw(FEffect& Effect)
{
	using namespace GloamFxLocal;

	const float Part = FMath::Clamp(Effect.Age / Effect.Life, 0.f, 1.f);
	const FVector Up(0.0, 0.0, Effect.Lift);
	auto Warning = [&]()
	{
		const GloamWarningPlane::FMark Mark{ Effect.From, Effect.To, Effect.Radius, Effect.Kind == EKind::WarnLine };
		return Mark.Raised(Effect.Lift >= GloamWarningPlane::Arrival ? EyePoint() : FVector::ZeroVector, Effect.Lift);
	};
	if (Effect.Kind == EKind::Haze)
	{
		if (UMaterialInstanceDynamic* Skin = PlaceFacing(Effect.Main, Effect.From + FVector(0.0, 0.0, 40.0 * Part), Effect.Radius))
		{
			const float Shown = FMath::Clamp(FMath::Min(Effect.Age / 0.15f, (Effect.Life - Effect.Age) / FMath::Max(0.4f * Effect.Life, 0.05f)), 0.f, 1.f);
			Skin->SetVectorParameterValue(TEXT("Params"), FLinearColor(Part, Effect.Seed, 0.045f * Effect.Strength * Shown, 0.f));
			Skin->SetScalarParameterValue(TEXT("Now"), Clock);
		}
		return;
	}
	if (bRich)
	{
		switch (Effect.Kind)
		{
		case EKind::Burst:
		{
			// Big ones are drawn a little fainter, or two of them would paint the picture white.
			const float Calm = FMath::Clamp(FMath::Sqrt(240.f / FMath::Max(Effect.Radius, 1.f)), 0.55f, 1.f);
			if (UMaterialInstanceDynamic* Skin = PlaceFacing(Effect.Main, Effect.From, static_cast<float>(Effect.Radius * BlastSquare)))
			{
				Skin->SetVectorParameterValue(TEXT("Tint"), FLinearColor(Effect.Colour.R, Effect.Colour.G, Effect.Colour.B, 1.f));
				Skin->SetVectorParameterValue(TEXT("Params"), FLinearColor(static_cast<float>(GloamIndex(Effect.Element)), Part, Effect.Seed, Effect.Radius));
				Skin->SetScalarParameterValue(TEXT("Glow"), FMath::Clamp(0.75f + 0.25f * Effect.Strength, 0.6f, 1.3f) * Calm);
				Skin->SetScalarParameterValue(TEXT("Now"), Clock);
			}
			const float Wave = FMath::InterpEaseOut(0.15f, 1.f, Part, 2.f);
			PlaceMark(Effect.Rim, Sheet(OnFloor(Effect.From) + Up, Effect.Radius * 1.35 * Wave, Effect.Radius * 1.35 * Wave, 0.0), Effect, 0.f, Part,
				(1.f - Part) * Calm, 0.9f * FMath::Min(Effect.Strength, 1.4f) * Calm, 1.f);
			break;
		}
		case EKind::Ring:
		{
			// Radius grows evenly, so the edge on screen matches the edge that hits.
			const double Reach = FMath::Max(Effect.Radius * Part, 4.f);
			const float Wide = FMath::Clamp(260.f / FMath::Max(Effect.Radius, 1.f), 0.28f, 1.f) * (Effect.Element == EGloamElement::Force ? 0.7f : 1.f);
			PlaceMark(Effect.Main, Sheet(Effect.From + Up, Reach, Reach, 0.0), Effect, 0.f, Part, FMath::Clamp((1.f - Part) / 0.3f, 0.f, 1.f) * FMath::Sqrt(Wide), 1.3f * Wide, 1.f);
			break;
		}
		case EKind::Beam:
			PlaceRibbon(Effect.Main, Effect, GloamFxLocal::SpellRibbon(Effect.Element), Part, FMath::Max(Effect.Radius * 5.f, 26.f), 1.f - Part * Part, 1.7f);
			break;
		case EKind::WarnCircle:
		case EKind::WarnLine:
		{
			const auto Mark = Warning();
			if (!Mark.bLine)
			{
				PlaceMark(Effect.Main, Sheet(Mark.From, Mark.Radius, Mark.Radius, 0.0), Effect, 1.f, Part, 1.f, 0.85f * GloamSky::WarnGlow(), 1.f);
				break;
			}
			const FVector Way = Mark.To - Mark.From;
			const double HalfLong = FMath::Max(Way.Size2D() * 0.5, 1.0);
			PlaceMark(Effect.Main, Sheet((Mark.From + Mark.To) * 0.5, HalfLong, Mark.Radius, Way.Rotation().Yaw), Effect, 2.f, Part, 1.f, 0.85f * GloamSky::WarnGlow(),
				static_cast<float>(HalfLong / FMath::Max(Mark.Radius, 1.f)));
			break;
		}
		case EKind::Pool:
		{
			PlaceMark(Effect.Main, Sheet(Effect.From + Up, Effect.Radius, Effect.Radius, 0.0), Effect, 3.f, Part, HeldShare(Effect), 0.7f, 1.f);
			break;
		}
		case EKind::Loot:
		{
			if (!IsNear(Effect.From, 4000.0))
			{
				return;                              // out of sight, and its look does not change
			}
			const float Shown = HeldShare(Effect);
			PlaceMark(Effect.Main, Sheet(Effect.From + Up, Effect.Radius, Effect.Radius, Effect.Seed * 360.0), Effect, 8.f, 0.f, Shown, 0.8f * Effect.Strength, 1.f);
			PlaceRibbon(Effect.Rim, Effect, GloamFxLocal::LootRibbon, 0.f, 90.f, Shown, Effect.Strength);
			break;
		}
		case EKind::Lock:
			PlaceMark(Effect.Main, Sheet(Effect.From + Up, Effect.Radius, Effect.Radius, 0.0), Effect, 7.f, 0.f, HeldShare(Effect), 0.9f, 1.f);
			break;
		case EKind::Chain:
		{
			// A ribbon fades over the last 4% at each end. This much longer, two that meet fade into each other without a gap or a bright spot.
			const FVector More = (Effect.To - Effect.From) * 0.0217;
			FEffect Longer = Effect;
			Longer.From -= More;
			Longer.To += More;
			PlaceRibbon(Effect.Main, Longer, GloamFxLocal::SpellRibbon(Effect.Element), 0.25f, 46.f, HeldShare(Effect) * 0.9f, 1.3f);
		}
			break;
		case EKind::Scar:
			PlaceMark(Effect.Main, Sheet(Effect.From + Up, Effect.Radius, Effect.Radius, Effect.Seed * 360.0), Effect, 4.f, Part, 1.f, 0.8f, 1.f);
			break;
		case EKind::Arc:
			PlaceMark(Effect.Main, Sheet(Effect.From, Effect.Radius, Effect.Radius, Effect.To.Rotation().Yaw), Effect, 5.f, Part,
				FMath::Clamp((1.f - Part) / 0.35f, 0.f, 1.f), 1.3f, FMath::DegreesToRadians(Effect.Degrees * 0.5f));
			break;
		default:
			break;
		}
		return;
	}

	// The simple look, while our own effect materials are missing.
	switch (Effect.Kind)
	{
	case EKind::Burst:
	{
		const float Grown = FMath::InterpEaseOut(0.25f, 1.f, Part, 3.f);
		const double Scale = Effect.Radius * Grown * 2.0 / 100.0;
		PlacePart(Effect.Main, FTransform(FQuat::Identity, Effect.From, FVector(Scale)), Effect.Colour, 1.f - Part, 2.2f * Effect.Strength);
		break;
	}
	case EKind::Ring:
	{
		// Radius grows evenly, so the edge on screen matches the edge that hits.
		const float Fade = FMath::Clamp((1.f - Part) / 0.3f, 0.f, 1.f);
		PlacePart(Effect.Main, Flat(Effect.From + Up, Effect.Radius * Part), Effect.Colour, Fade, 3.f);
		break;
	}
	case EKind::Beam:
	{
		const float Width = Effect.Radius * 2.f * (1.f - 0.85f * Part);
		PlacePart(Effect.Main, Along(Effect.From, Effect.To, Width, Width), Effect.Colour, 1.f - Part * Part, 5.f);
		break;
	}
	case EKind::WarnCircle:
	{
		// The rim shows the full reach from the start; the fill reaches it at the moment of the strike.
		const auto Mark = Warning();
		const float Beat = 0.75f + 0.25f * Part;
		PlacePart(Effect.Rim, Flat(Mark.From, Mark.Radius), Effect.Colour, 1.f, 2.5f * Beat * GloamSky::WarnGlow());
		PlacePart(Effect.Main, Flat(Mark.From, Mark.Radius * FMath::Max(Part, 0.03f)), Effect.Colour, 0.45f, 1.2f + Part);
		break;
	}
	case EKind::WarnLine:
	{
		const auto Mark = Warning();
		const float Width = Mark.Radius * 2.f;
		const FVector Tip = FMath::Lerp(Mark.From, Mark.To, static_cast<double>(FMath::Max(Part, 0.03f)));
		const FVector Bias(0., 0., 0.5);
		PlacePart(Effect.Rim, Along(Mark.From, Mark.To, Width, 1.f), Effect.Colour, 0.30f, 1.6f * GloamSky::WarnGlow());
		PlacePart(Effect.Main, Along(Mark.From + Bias, Tip + Bias, Width * 0.92f, 1.f), Effect.Colour, 0.60f, 2.f + Part);
		break;
	}
	case EKind::Pool:
	{
		const float Shown = HeldShare(Effect);
		const float Breath = 1.f + 0.03f * FMath::Sin(Effect.Age * 3.f);
		PlacePart(Effect.Main, Flat(Effect.From + Up, Effect.Radius), Effect.Colour, 0.40f * Shown, 1.2f);
		PlacePart(Effect.Rim, Flat(Effect.From + Up, Effect.Radius * Breath), Effect.Colour, Shown, 1.6f);
		break;
	}
	case EKind::Scar:
		PlacePart(Effect.Main, Flat(Effect.From + Up, Effect.Radius), FLinearColor(0.02f, 0.02f, 0.025f), 0.35f * (1.f - Part), 0.f);
		break;
	case EKind::Arc:
		PlacePart(Effect.Main, Flat(Effect.From, Effect.Radius * FMath::InterpEaseOut(0.5f, 1.f, Part, 2.f)), Effect.Colour, 0.8f * (1.f - Part), 2.f);
		break;
	case EKind::Loot:
		PlacePart(Effect.Main, Flat(Effect.From + Up, Effect.Radius * 0.5f), Effect.Colour, 0.35f * HeldShare(Effect), 1.2f);
		PlacePart(Effect.Rim, Along(Effect.From, Effect.To, 5.f, 5.f), Effect.Colour, 0.6f * HeldShare(Effect), 2.5f);
		break;
	case EKind::Lock:
		PlacePart(Effect.Main, Flat(Effect.From + Up, Effect.Radius), Effect.Colour, 0.9f * HeldShare(Effect), 1.4f);
		break;
	case EKind::Chain:
		PlacePart(Effect.Main, Along(Effect.From, Effect.To, 6.f, 6.f), Effect.Colour, HeldShare(Effect), 3.f);
		break;
	default:
		break;
	}
}

void UGloamFx::Burst(const FVector& At, float Radius, EGloamElement Element, float Strength)
{
	if (!Prepare())
	{
		return;
	}
	const float Force = FMath::Clamp(Strength, 0.1f, 3.f);
	const bool bLow = At.Z < 260.0;                  // a burst high in the air leaves nothing on the floor
	UGloamWaterSkin::Struck(GetWorld(), At, Radius, Element, Force);
	GloamSurfaces::Strike(this, At, Radius, Element, Force);
	Blast(At, Radius, Element, Force, bRich ? 0.34f + 0.08f * Force : 0.22f + 0.08f * Force);
	FlashLight(At + FVector(0.0, 0.0, 60.0), GloamElementColour(Element), FMath::Clamp(Radius * 3.f, 250.f, 1400.f), 30.f * Force, 0.30f);
	if (Element == EGloamElement::Ember && Force * Radius > 150.f)
	{
		BendAir(At, FMath::Min(Radius * 1.4f, 420.f), 0.6f, 0.9f);
	}

	const float Big = Force * FMath::Clamp(Radius / 140.f, 0.35f, 2.2f);
	const float Push = FMath::Clamp(Radius * 3.4f, 220.f, 1100.f);
	if (UGloamSparks* Real = UGloamSparks::Get(this); Real && Real->Burst(At, Radius, Element, Force))
	{
		return;                                      // real particles in place of the motes below
	}
	Sparks(At, FVector::UpVector, FMath::RoundToInt32(12.f * Big), Element);
	const EGloamMote Extra = GloamFxLocal::SecondMote(Element);
	Motes(Extra, At, FVector::UpVector, FMath::RoundToInt32(7.f * Big), Push * 0.45f, 0.9f, 0.7f + 0.3f * Big, GloamFxLocal::MoteTint(Extra, Element));
	if (bLow)
	{
		Motes(EGloamMote::Dust, GloamFxLocal::OnFloor(At) + FVector(0.0, 0.0, 10.0), FVector::UpVector, FMath::RoundToInt32(4.f * Big), Push * 0.5f, 1.f, 0.7f + 0.3f * Big);
	}
}

void UGloamFx::Blast(const FVector& At, float Radius, EGloamElement Element, float Strength, float Seconds)
{
	FEffect Effect;
	Effect.Kind = EKind::Burst;
	Effect.From = At;
	Effect.Radius = FMath::Max(Radius, 5.f);
	Effect.Strength = Strength;
	Effect.Life = Seconds;
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	Begin(MoveTemp(Effect), bRich ? EShape::Blast : EShape::Shell, bRich && At.Z < 260.0, EShape::Mark);
}

void UGloamFx::Ring(const FVector& At, float Radius, float Seconds, EGloamElement Element)
{
	if (!Prepare())
	{
		return;
	}
	FEffect Effect;
	Effect.Kind = EKind::Ring;
	Effect.From = GloamFxLocal::OnFloor(At);
	Effect.Radius = Radius;
	Effect.Life = Seconds;
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	Begin(MoveTemp(Effect), bRich ? EShape::Mark : EShape::Ring, false, EShape::Ring);
	FlashLight(At + FVector(0.0, 0.0, 80.0), GloamElementColour(Element), FMath::Clamp(Radius * 1.6f, 250.f, 1400.f), 20.f, FMath::Max(Seconds, 0.15f));
	UGloamWaterSkin::Struck(GetWorld(), At, Radius, Element, 0.55f);
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Ring(At, Radius, Seconds, Element); }

	// Spray that runs ahead of the edge.
	const int32 Jets = Swarm && Swarm->IsReady() ? FMath::Clamp(FMath::RoundToInt32(Radius / 22.f), 6, 24) : 0;
	const EGloamMote Kind = GloamFxLocal::FirstMote(Element);
	const float Speed = FMath::Clamp(Radius * 1.5f / FMath::Max(Seconds, 0.1f), 150.f, 1300.f);
	const float Shift = FMath::FRand() * 360.f;
	for (int32 Jet = 0; Jet < Jets; ++Jet)
	{
		const FVector Way = FRotator(0.0, Shift + 360.0 * Jet / Jets, 0.0).Vector();
		Motes(Kind, GloamFxLocal::OnFloor(At) + Way * 24.0 + FVector(0.0, 0.0, 14.0), Way + FVector(0.0, 0.0, 0.22), 2, Speed, 0.12f, 0.9f, GloamFxLocal::MoteTint(Kind, Element));
	}
}

void UGloamFx::Beam(const FVector& From, const FVector& To, float Width, float Seconds, EGloamElement Element)
{
	if (!Prepare())
	{
		return;
	}
	FEffect Effect;
	Effect.Kind = EKind::Beam;
	Effect.From = From;
	Effect.To = To;
	Effect.Radius = FMath::Max(Width, 1.f) * 0.5f;
	Effect.Life = Seconds;
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	Begin(MoveTemp(Effect), bRich ? EShape::Ribbon : EShape::Beam, false, EShape::Ring);
	FlashLight((From + To) * 0.5, GloamElementColour(Element), 600.f, 16.f, FMath::Max(Seconds, 0.12f));
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Beam(From, To, Width, Seconds, Element); }

	// Sparks fall off the line, most of them where it ends.
	const FVector Way = To - From;
	const int32 Knots = Swarm && Swarm->IsReady() ? FMath::Clamp(FMath::RoundToInt32(Way.Size() / 110.0), 1, 10) : 0;
	const EGloamMote Kind = Element == EGloamElement::Force ? EGloamMote::Glint : GloamFxLocal::FirstMote(Element);
	const FLinearColor Tint = GloamFxLocal::MoteTint(Kind, Element);
	for (int32 Knot = 0; Knot < Knots; ++Knot)
	{
		Motes(Kind, From + Way * FMath::FRand(), FVector::UpVector, 1, 170.f, 1.f, 0.7f, Tint);
	}
	if (Knots > 0)
	{
		Motes(Kind, To, -Way, 5, 320.f, 0.6f, 0.9f, Tint);
	}
}

void UGloamFx::Sparks(const FVector& At, const FVector& Direction, int32 Count, EGloamElement Element)
{
	if (Count <= 0 || !Prepare())
	{
		return;
	}
	if (UGloamSparks* Real = UGloamSparks::Get(this); Real && Real->Hit(At, Direction, Count, Element))
	{
		return;
	}
	if (!Swarm || !Swarm->IsReady())
	{
		SimpleSparks(At, Direction, Count, Element);
		return;
	}
	const EGloamMote Kind = GloamFxLocal::FirstMote(Element);
	Motes(Kind, At, Direction, FMath::RoundToInt32(Count * 1.5f), Kind == EGloamMote::Ember ? 420.f : 720.f, 0.6f, 1.f, GloamFxLocal::MoteTint(Kind, Element));
}

void UGloamFx::SimpleSparks(const FVector& At, const FVector& Direction, int32 Count, EGloamElement Element)
{
	const int32 Set = GloamIndex(Element);
	if (Count <= 0 || Set < 0 || Set >= GloamCount<EGloamElement>() || !Prepare())
	{
		return;
	}
	const FVector Way = Direction.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
	for (int32 Index = 0; Index < FMath::Min(Count, GloamFxLocal::SparksPerSet / 2); ++Index)
	{
		FSpark& Spark = SparkList[Set * GloamFxLocal::SparksPerSet + NextSpark[Set]];
		NextSpark[Set] = (NextSpark[Set] + 1) % GloamFxLocal::SparksPerSet;
		if (Spark.Left <= 0.f)
		{
			++LiveSparks[Set];
		}
		Spark.At = At;
		Spark.Speed = FMath::VRandCone(Way, 0.9f) * FMath::FRandRange(180.0, 620.0);
		Spark.Life = FMath::FRandRange(0.25f, 0.60f);
		Spark.Left = Spark.Life;
		Spark.Size = FMath::FRandRange(0.6f, 1.3f);
	}
}

void UGloamFx::TickSparks(float DeltaTime)
{
	TArray<FTransform> Placed;
	for (int32 Set = 0; Set < SparkSets.Num(); ++Set)
	{
		if (LiveSparks[Set] <= 0 || !IsValid(SparkSets[Set]))
		{
			continue;
		}
		Placed.Reset(GloamFxLocal::SparksPerSet);
		int32 Alive = 0;
		FVector Rest = PoolActor->GetActorLocation();
		for (int32 Index = 0; Index < GloamFxLocal::SparksPerSet; ++Index)
		{
			FSpark& Spark = SparkList[Set * GloamFxLocal::SparksPerSet + Index];
			if (Spark.Left > 0.f)
			{
				Spark.Left -= DeltaTime;
				Spark.Speed.Z -= GloamFxLocal::Gravity * DeltaTime;
				Spark.At += Spark.Speed * DeltaTime;
				if (Spark.At.Z < 2.0 && Spark.Speed.Z < 0.0)
				{
					Spark.At.Z = 2.0;
					Spark.Speed *= FVector(0.6, 0.6, -0.4);
				}
			}
			if (Spark.Left > 0.f)
			{
				++Alive;
				Rest = Spark.At;
				const double Size = Spark.Size * FMath::Sqrt(Spark.Left / Spark.Life);
				const double Stretch = FMath::Clamp(Spark.Speed.Size() / 300.0, 0.6, 2.2);
				Placed.Emplace(Spark.Speed.ToOrientationQuat(), Spark.At, FVector(Size * Stretch, Size, Size));
			}
			else
			{
				// Finished sparks hide at scale zero next to a live one. Removing them would renumber the others.
				Placed.Emplace(FQuat::Identity, Rest, FVector::ZeroVector);
			}
		}
		LiveSparks[Set] = Alive;
		SparkSets[Set]->BatchUpdateInstancesTransforms(0, Placed, true, false, true);
	}
}

void UGloamFx::FlashLight(const FVector& At, const FLinearColor& Colour, float Radius, float Peak, float Seconds)
{
	if (AGloamAtmosphere::SpellLight(this, At, Colour, Radius, Peak, Seconds)) { return; }     // Gloam.Look.AirSpells
	// The dimmest light gives way.
	int32 Best = INDEX_NONE;
	float BestLeft = TNumericLimits<float>::Max();
	for (int32 Index = 0; Index < Lights.Num(); ++Index)
	{
		const FFlash& Flash = Flashes[Index];
		const float Now = Flash.Left > 0.f ? Flash.Peak * Flash.Left / Flash.Life : 0.f;
		if (Now < BestLeft)
		{
			BestLeft = Now;
			Best = Index;
		}
	}
	if (Best == INDEX_NONE || BestLeft > Peak || !IsValid(Lights[Best]))
	{
		return;
	}
	Flashes[Best].Left = Flashes[Best].Life = FMath::Max(Seconds, 0.05f);
	Flashes[Best].Peak = Peak;
	Lights[Best]->SetWorldLocation(At);
	Lights[Best]->SetLightColor(Colour);
	Lights[Best]->SetAttenuationRadius(Radius);
	Lights[Best]->SetIntensity(Peak);
	Lights[Best]->SetVisibility(true);
}

void UGloamFx::TickLights(float DeltaTime)
{
	for (int32 Index = 0; Index < Lights.Num(); ++Index)
	{
		FFlash& Flash = Flashes[Index];
		if (Flash.Left <= 0.f || !IsValid(Lights[Index]))
		{
			continue;
		}
		Flash.Left -= DeltaTime;
		if (Flash.Left <= 0.f)
		{
			Lights[Index]->SetVisibility(false);
		}
		else
		{
			Lights[Index]->SetIntensity(Flash.Peak * FMath::Square(Flash.Left / Flash.Life));
		}
	}
}

// ---------------------------------------------------------------- Warnings and pools

int32 UGloamFx::WarnCircle(const FVector& At, float Radius, float Seconds)
{
	if (!Prepare())
	{
		return 0;
	}
	FEffect Effect;
	Effect.Kind = EKind::WarnCircle;
	Effect.WarningFrame = GFrameCounter;
	Effect.From = GloamFxLocal::OnFloor(At);
	Effect.Radius = Radius;
	Effect.Life = Seconds;
	Effect.Colour = GloamFxLocal::Coral;
	return bRich ? Begin(MoveTemp(Effect), EShape::Mark, false, EShape::Mark) : Begin(MoveTemp(Effect), EShape::Disc, true, EShape::Ring);
}

int32 UGloamFx::WarnLine(const FVector& From, const FVector& To, float Width, float Seconds)
{
	if (!Prepare())
	{
		return 0;
	}
	FEffect Effect;
	Effect.Kind = EKind::WarnLine;
	Effect.WarningFrame = GFrameCounter;
	Effect.From = GloamFxLocal::OnFloor(From);
	Effect.To = GloamFxLocal::OnFloor(To);
	Effect.Radius = Width * 0.5f;
	Effect.Life = Seconds;
	Effect.Colour = GloamFxLocal::Coral;
	return bRich ? Begin(MoveTemp(Effect), EShape::Mark, false, EShape::Mark) : Begin(MoveTemp(Effect), EShape::Beam, true, EShape::Beam);
}

void UGloamFx::EachWarning(TFunctionRef<void(const FVector& From, const FVector& To, float Half, bool bLine, float Age, float Left)> See) const
{
	for (const FEffect& Each : Effects)
	{
		const bool bLine = Each.Kind == EKind::WarnLine;
		if (bLine || Each.Kind == EKind::WarnCircle) { See(Each.From, Each.To, Each.Radius, bLine, Each.Age, FMath::Max(Each.Life - Each.Age, 0.f)); }
	}
}

void UGloamFx::SyncWarning(int32 Handle, float Remaining)
{
	const int32 Index = FindEffect(Handle);
	if (Index == INDEX_NONE) { return; }
	FEffect& Effect = Effects[Index];
	if (Effect.Kind != EKind::WarnCircle && Effect.Kind != EKind::WarnLine) { return; }
	GloamWarningClock::Follow(Effect.Life, Remaining, GFrameCounter, Effect.WarningFrame, Effect.Age);
	if (Remaining <= 0.f) { EndEffect(Index); }
}

void UGloamFx::SyncWindup(int32 Handle, float Elapsed)
{
	const int32 Index = FindEffect(Handle);
	if (Index == INDEX_NONE) { return; }
	FEffect& Effect = Effects[Index];
	if (Effect.Kind != EKind::WarnCircle && Effect.Kind != EKind::WarnLine) { return; }
	// A lane may lead into a charge. Keep its full individual duration
	// when control passes back to the effect after the windup.
	GloamWarningClock::Follow(Effect.Life, Effect.Life - Elapsed, GFrameCounter, Effect.WarningFrame, Effect.Age);
	if (Elapsed >= Effect.Life) { EndEffect(Index); }
}

void UGloamFx::CancelWarning(int32 Handle)
{
	const int32 Index = FindEffect(Handle);
	if (Index != INDEX_NONE)
	{
		EndEffect(Index);
	}
}

int32 UGloamFx::Pool(const FVector& At, float Radius, float Seconds, EGloamElement Element)
{
	if (!Prepare())
	{
		return 0;
	}
	GloamSurfaces::Lie(this, At, Radius, Seconds, Element);
	FEffect Effect;
	Effect.Kind = EKind::Pool;
	Effect.From = GloamFxLocal::OnFloor(At);
	Effect.Radius = Radius;
	Effect.Life = Seconds;
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	const int32 Made = bRich ? Begin(MoveTemp(Effect), EShape::Mark, false, EShape::Mark) : Begin(MoveTemp(Effect), EShape::Disc, true, EShape::Ring);
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Pool(Made, At, Radius, Element); }
	return Made;
}

void UGloamFx::MovePool(int32 Handle, const FVector& At)
{
	const int32 Index = FindEffect(Handle);
	if (Index != INDEX_NONE && (Effects[Index].Kind == EKind::Pool || Effects[Index].Kind == EKind::Loot))
	{
		const FVector High = Effects[Index].To - Effects[Index].From;        // of the light over an item
		Effects[Index].From = GloamFxLocal::OnFloor(At);
		Effects[Index].To = Effects[Index].From + High;
		if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Move(Handle, At); }
	}
}

void UGloamFx::EndPool(int32 Handle)
{
	const int32 Index = FindEffect(Handle);
	if (Index != INDEX_NONE && IsHeld(Effects[Index].Kind))
	{
		FEffect& Effect = Effects[Index];
		Effect.Life = FMath::Min(Effect.Life, Effect.Age + GloamFxLocal::FadeSeconds);     // fades instead of vanishing
		if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->End(Handle); }
	}
}

void UGloamFx::Scar(const FVector& At, float Radius, EGloamElement Element)
{
	if (Radius < 5.f || !IsNear(At, 6000.0) || !Prepare())
	{
		return;
	}
	if (UGloamView* View = UGloamView::Get(this); View && View->ScarFor(At, Radius, Element))
	{
		return;                                      // a real decal; the flat scar below is for when its material is missing
	}
	int32 Oldest = INDEX_NONE;
	int32 Count = 0;
	for (int32 Index = 0; Index < Effects.Num(); ++Index)
	{
		if (Effects[Index].Kind == EKind::Scar)
		{
			++Count;
			if (Oldest == INDEX_NONE || Effects[Index].Age > Effects[Oldest].Age) { Oldest = Index; }
		}
	}
	if (Count >= GloamFxLocal::MostScars)
	{
		EndEffect(Oldest);
	}
	FEffect Effect;
	Effect.Kind = EKind::Scar;
	Effect.From = GloamFxLocal::OnFloor(At) - FVector(0.0, 0.0, 1.0);
	Effect.Radius = Radius;
	Effect.Life = GloamFxLocal::ScarSeconds * FMath::FRandRange(0.85f, 1.15f);
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	Begin(MoveTemp(Effect), bRich ? EShape::Mark : EShape::Disc, false, EShape::Mark);
}

void UGloamFx::Arc(const FVector& At, const FVector& Facing, float Radius, float Degrees, float Seconds, EGloamElement Element)
{
	if (!Prepare())
	{
		return;
	}
	FEffect Effect;
	Effect.Kind = EKind::Arc;
	Effect.From = At.Z < 5.0 ? At + FVector(0.0, 0.0, 70.0) : At;      // somebody gave a point on the floor
	Effect.To = Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Effect.Radius = FMath::Max(Radius, 10.f);
	Effect.Degrees = FMath::Clamp(Degrees, 10.f, 355.f);
	Effect.Life = Seconds;
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	Begin(MoveTemp(Effect), bRich ? EShape::Mark : EShape::Ring, false, EShape::Mark);
	UGloamWaterSkin::Swept(GetWorld(), At, Facing, Radius, Degrees);
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Sweep(At, Facing, Radius, Degrees, Seconds, Element); }
}

// ---------------------------------------------------------------- Falls, finds and bonds

// What is left of a foe depends on what felled it. No sound here: whoever lets the foe fall knows which one fits.
void UGloamFx::FallOf(const FVector& At, float Size, EGloamElement Killer, bool bElite)
{
	if (!IsNear(At, 4000.0) || !Prepare())
	{
		return;
	}
	const float Body = FMath::Clamp(Size < 8.f ? Size * 45.f : Size, 15.f, 260.f);       // somebody may give a scale instead of centimetres
	const float Many = FMath::Clamp(Body / 45.f, 0.5f, 2.2f) * (bElite ? 1.5f : 1.f);
	const float Large = FMath::Clamp(Body / 50.f, 0.7f, 1.8f);
	const FVector Middle(At.X, At.Y, FMath::Max(At.Z, static_cast<double>(Body)));
	UGloamWaterSkin::Struck(GetWorld(), FVector(At.X, At.Y, 0.0), Body * 1.3f, EGloamElement::Force, 0.8f);
	const FVector Up = FVector::UpVector;
	const FLinearColor Colour = GloamElementColour(Killer);
	const auto Throw = [this, &Middle, &Up, Many](EGloamMote Kind, float Count, float Speed, float Spread, float Scale, const FLinearColor& Tint)
	{
		Motes(Kind, Middle, Up, FMath::Max(1, FMath::RoundToInt32(Count * Many)), Speed, Spread, Scale, Tint);
	};
	UGloamSparks* Real = UGloamSparks::Get(this);
	if (!Real || !Real->FallOf(Middle, Body, Killer, bElite))      // real particles in place of the motes
	switch (Killer)
	{
	case EGloamElement::Ember:
		Throw(EGloamMote::Ash, 20.f, 150.f, 0.9f, Large, FLinearColor::White);
		Throw(EGloamMote::Coal, 8.f, 380.f, 0.8f, Large, FLinearColor::White);
		Throw(EGloamMote::Ember, 14.f, 260.f, 0.8f, 1.f, Colour);
		Throw(EGloamMote::Smoke, 5.f, 80.f, 0.9f, 0.9f * Large, FLinearColor::White);
		break;
	case EGloamElement::Brine:
		Throw(EGloamMote::Frost, 16.f, 240.f, 0.9f, Large, FLinearColor::White);
		Throw(EGloamMote::Chip, 12.f, 430.f, 0.8f, Large, FLinearColor(0.55f, 0.80f, 0.95f));
		Throw(EGloamMote::Splash, 12.f, 420.f, 0.7f, 1.f, Colour);
		Throw(EGloamMote::Steam, 3.f, 70.f, 0.9f, 0.7f * Large, FLinearColor::White);
		break;
	case EGloamElement::Volt:
		Throw(EGloamMote::Spark, 26.f, 820.f, 0.9f, 1.f, Colour);
		Throw(EGloamMote::Glint, 10.f, 200.f, 1.f, 1.f, Colour);
		Throw(EGloamMote::Smoke, 2.f, 70.f, 0.8f, 0.7f * Large, FLinearColor::White);
		for (int32 Leap = 0; Leap < 3; ++Leap)
		{
			const FVector Way = FRotator(FMath::FRandRange(-25.0, 40.0), 120.0 * Leap + FMath::FRandRange(0.0, 90.0), 0.0).Vector();
			Beam(Middle, Middle + Way * Body * FMath::FRandRange(1.8, 3.0), 7.f, 0.16f + 0.05f * Leap, Killer);
		}
		break;
	case EGloamElement::Frost: case EGloamElement::Venom: case EGloamElement::Shade:
	case EGloamElement::Earth: case EGloamElement::Radiance: case EGloamElement::Wind:
		Throw(GloamElements::Primary(Killer),15.f,310.f,.92f,Large,Colour);
		Throw(GloamElements::Secondary(Killer),7.f,198.f,.73f,.88f*Large,Colour);
		break;
	default:
		Throw(EGloamMote::Dust, 8.f, 230.f, 1.f, 1.1f * Large, FLinearColor::White);
		Throw(EGloamMote::Chip, 14.f, 460.f, 0.9f, Large, FLinearColor::White);
		Throw(EGloamMote::Spark, 6.f, 520.f, 0.9f, 0.9f, Colour);
		break;
	}
	Scar(At, Body * 1.6f, Killer);
	FlashLight(Middle, Colour, FMath::Clamp(Body * 8.f, 280.f, 900.f), 12.f, 0.35f);
	if (!bElite)
	{
		return;
	}
	// An elite goes slowly and brightly.
	Blast(Middle, FMath::Min(Body * 3.4f, 460.f), Killer, 1.f, 0.95f);
	Ring(At, FMath::Min(Body * 5.f, 700.f), 0.75f, Killer);
	Throw(EGloamMote::Star, 14.f, 170.f, 0.6f, 1.3f, Colour);
	Throw(EGloamMote::Glint, 10.f, 330.f, 1.f, 1.2f, Colour);
	FlashLight(Middle + FVector(0.0, 0.0, 70.0), Colour, 1100.f, 42.f, 1.3f);
}

int32 UGloamFx::LootBeam(const FVector& At, EGloamRarity Rarity)
{
	if (GloamIndex(Rarity) >= GloamCount<EGloamRarity>() || !Prepare())
	{
		return 0;
	}
	const float High = GloamFxLocal::LootHeight(Rarity);
	FEffect Effect;
	Effect.Kind = EKind::Loot;
	Effect.From = GloamFxLocal::OnFloor(At);
	Effect.To = Effect.From + FVector(0.0, 0.0, FMath::Max(High, 10.f));
	Effect.Radius = High > 0.f ? 52.f + 0.09f * High : 40.f;
	Effect.Strength = High > 0.f ? 0.75f + 0.0007f * High : 0.45f;
	Effect.Life = GloamFxLocal::Forever;
	Effect.Colour = GloamRarityColour(Rarity);
	const int32 Made = Begin(MoveTemp(Effect), bRich ? EShape::Mark : EShape::Disc, High > 0.f, bRich ? EShape::Ribbon : EShape::Beam);
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Loot(Made, At, GloamRarityRank(Rarity), GloamRarityColour(Rarity)); }
	return Made;
}

int32 UGloamFx::LockMark(USceneComponent* On, float Radius)
{
	if (!IsValid(On) || !Prepare())
	{
		return 0;
	}
	FEffect Effect;
	Effect.Kind = EKind::Lock;
	Effect.OnFrom = On;
	Effect.From = GloamFxLocal::OnFloor(On->GetComponentLocation());
	Effect.Radius = FMath::Clamp(Radius, 20.f, 500.f);
	Effect.Life = GloamFxLocal::Forever;
	Effect.Colour = FLinearColor(0.80f, 0.95f, 0.88f);
	return Begin(MoveTemp(Effect), bRich ? EShape::Mark : EShape::Ring, false, EShape::Mark);
}

int32 UGloamFx::Chain(USceneComponent* From, USceneComponent* To, EGloamElement Element, float Sheds)
{
	if (!IsValid(From) || !IsValid(To) || !Prepare())
	{
		return 0;
	}
	FEffect Effect;
	Effect.Kind = EKind::Chain;
	Effect.OnFrom = From;
	Effect.OnTo = To;
	Effect.Strength = Sheds;
	Effect.From = From->GetComponentLocation();
	Effect.To = To->GetComponentLocation();
	Effect.Life = GloamFxLocal::Forever;
	Effect.Colour = GloamElementColour(Element);
	Effect.Element = Element;
	return Begin(MoveTemp(Effect), bRich ? EShape::Ribbon : EShape::Beam, false, EShape::Mark);
}

void UGloamFx::Haze(const FVector& At, float Radius, float Seconds)
{
	BendAir(At, Radius, Seconds, 1.f);
}

void UGloamFx::BendAir(const FVector& At, float Radius, float Seconds, float Strength)
{
	if (Radius < 5.f || !IsNear(At, 3000.0) || !Prepare() || !HazeBase)
	{
		return;                                      // there is no simple look for this one
	}
	FEffect Effect;
	Effect.Kind = EKind::Haze;
	Effect.From = FVector(At.X, At.Y, FMath::Max(At.Z, 40.0));
	Effect.Radius = FMath::Min(Radius, 700.f);
	Effect.Strength = Strength;
	Effect.Life = Seconds;
	Begin(MoveTemp(Effect), EShape::Haze, false, EShape::Mark);
}

// ---------------------------------------------------------------- Particles

void UGloamFx::Motes(EGloamMote Kind, const FVector& At, const FVector& Direction, int32 Count, float Speed, float Spread, float Scale, const FLinearColor& Tint)
{
	if (Count <= 0 || GloamIndex(Kind) >= GloamCount<EGloamMote>() || !IsNear(At, 5000.0) || !Prepare())
	{
		return;
	}
	UGloamWaterSkin::Rained(GetWorld(), Kind, At, Count, Speed);
	if (Swarm && Swarm->IsReady())
	{
		Swarm->Throw(Kind, At, Direction, GloamQuality::Motes(Count), Speed, Spread, Scale, Tint);
	}
	else if (Kind == EGloamMote::Spark || Kind == EGloamMote::Ember)
	{
		SimpleSparks(At, Direction, FMath::Max(1, Count / 2), EGloamElement::Ember);
	}
	else if (Kind == EGloamMote::Glint || Kind == EGloamMote::Star || Kind == EGloamMote::Chip)
	{
		SimpleSparks(At, Direction, FMath::Max(1, Count / 2), EGloamElement::Force);
	}
	else if (Kind == EGloamMote::Splash || Kind == EGloamMote::Bubble)
	{
		SimpleSparks(At, Direction, FMath::Max(1, Count / 2), EGloamElement::Brine);
	}
}

int32 UGloamFx::Trail(EGloamMote Kind, USceneComponent* Follow, float PerSecond, float Scale, const FLinearColor& Tint)
{
	if (!IsValid(Follow) || PerSecond <= 0.f || !Prepare())
	{
		return 0;
	}
	if (Trails.Num() >= GloamFxLocal::MostTrails)
	{
		if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->End(Trails[0].Handle); }
		Trails.RemoveAt(0);
	}
	LastHandle = LastHandle < MAX_int32 ? LastHandle + 1 : 1;
	FTrail& Made = Trails.AddDefaulted_GetRef();
	Made.Handle = LastHandle;
	Made.Kind = Kind;
	Made.Follow = Follow;
	Made.PerSecond = FMath::Min(PerSecond, 400.f);
	Made.Scale = Scale;
	Made.Tint = Tint;
	Made.Last = Follow->GetComponentLocation();
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->Trail(LastHandle, Kind, Follow, Scale, Tint); }
	return LastHandle;
}

void UGloamFx::EndTrail(int32 Handle)
{
	if (UGloamSparks* Real = UGloamSparks::Get(this)) { Real->End(Handle); }
	Trails.RemoveAll([Handle](const FTrail& Each) { return Each.Handle == Handle; });
}

void UGloamFx::TickTrails(float DeltaTime)
{
	for (int32 Index = Trails.Num() - 1; Index >= 0; --Index)
	{
		FTrail& Each = Trails[Index];
		const USceneComponent* Follow = Each.Follow.Get();
		if (!IsValid(Follow))
		{
			Trails.RemoveAt(Index);
			continue;
		}
		const FVector Here = Follow->GetComponentLocation();
		FVector Way = Each.Last - Here;
		if (Way.SizeSquared() > FMath::Square(600.0))
		{
			Way = FVector::ZeroVector;                                 // it was moved to another place, not flown there
		}
		Each.Owed += Each.PerSecond * DeltaTime;
		const int32 Count = FMath::Min(FMath::FloorToInt32(Each.Owed), 12);
		Each.Owed = FMath::Min(Each.Owed - Count, 1.f);
		for (int32 One = 0; One < Count; ++One)
		{
			// Spread along the way since the last frame, so a fast shot leaves a line and not dots.
			Motes(Each.Kind, Here + Way * FMath::FRand(), Way + FVector(0.0, 0.0, 0.2), 1, 45.f, 0.8f, Each.Scale, Each.Tint);
		}
		Each.Last = Here;
	}
}

void UGloamFx::SetWeather(EGloamBiome Biome, bool bBoss)
{
	if (GloamIndex(Biome) < GloamCount<EGloamBiome>())
	{
		WeatherBiome = GloamIndex(Biome);                             // the next tick puts it up
		bWeatherBoss = bBoss;
	}
}

// ---------------------------------------------------------------- Sound

float UGloamFx::EffectsVolume() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(GetWorld());
	return Game ? Game->GetOptions().MasterVolume * Game->GetOptions().EffectsVolume : 1.f;
}

float UGloamFx::AmbienceVolume() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(GetWorld());
	return Game ? Game->GetOptions().MasterVolume * Game->GetOptions().AmbienceVolume : 1.f;
}

void UGloamFx::Cue(EGloamCue Which, const FVector& At, float Pitch)
{
	UWorld* World = GetWorld();
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	const float Volume = EffectsVolume() * GloamSynth::Loudness(Which);
	if (!Bank || Volume <= 0.001f)
	{
		return;
	}
	if (USoundWavePCMBuffer* Wave = Bank->PickCue(Which))
	{
		// What plays notes stays in tune with the music. Pages stop the world, and a sound with a place would wait until they are shut.
		const float Bend = GloamSynth::IsTuned(Which) ? 0.004f : 0.03f;
		const float Tuned = FMath::Clamp(Pitch, 0.3f, 3.f) * FMath::FRandRange(1.f - Bend, 1.f + Bend);
		if (World->IsPaused()) { UGameplayStatics::PlaySound2D(World, Wave, Volume, Tuned, 0.f, Bank->LimitFor(Which)); return; }
		UGameplayStatics::PlaySoundAtLocation(World, Wave, At, Volume, Tuned, 0.f, Bank->GetFalloff(), Bank->LimitFor(Which));
	}
}

void UGloamFx::CueUi(EGloamCue Which)
{
	UWorld* World = GetWorld();
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	const float Volume = EffectsVolume() * GloamSynth::Loudness(Which);
	if (!Bank || Volume <= 0.001f)
	{
		return;
	}
	if (USoundWavePCMBuffer* Wave = Bank->PickCue(Which))
	{
		UGameplayStatics::PlaySound2D(World, Wave, Volume, GloamSynth::IsTuned(Which) ? 1.f : FMath::FRandRange(0.985f, 1.015f), 0.f, Bank->LimitFor(Which));
	}
}

void UGloamFx::Footstep(const FVector& At, EGloamSurface Ground, float Weight)
{
	if (!IsNear(At, 2600.0))
	{
		return;                                      // far steps would only push out the near ones
	}
	const float Heavy = FMath::Clamp(Weight, 0.f, 1.f);
	UGloamWaterSkin::Stepped(GetWorld(), At, Ground, Heavy);
	const EGloamSurface Surface = Underfoot(Ground);
	if (Surface == EGloamSurface::Water && Heavy > 0.15f)
	{
		Motes(EGloamMote::Splash, FVector(At.X, At.Y, At.Z + 4.0), FVector::UpVector, 2 + FMath::RoundToInt32(4.f * Heavy), 130.f + 140.f * Heavy, 0.55f, 0.6f + 0.4f * Heavy);
	}
	else if ((Surface == EGloamSurface::Ice || Surface == EGloamSurface::Snow) && Heavy > 0.35f)
	{
		Motes(EGloamMote::Frost, FVector(At.X, At.Y, At.Z + 4.0), FVector::UpVector, 1 + FMath::RoundToInt32(2.f * Heavy), 110.f, 0.8f, 0.5f);
	}
	else if (Surface == EGloamSurface::Paper && Heavy > 0.35f && FMath::FRand() < 0.3f)
	{
		Motes(EGloamMote::Page, FVector(At.X, At.Y, At.Z + 4.0), FVector::UpVector, 1, 120.f, 0.7f, 0.5f);
	}
	else if (Surface == EGloamSurface::Salt && Heavy > 0.35f)
	{
		Motes(EGloamMote::Dust, FVector(At.X, At.Y, At.Z + 4.0), FVector::UpVector, 1 + FMath::RoundToInt32(2.f * Heavy), 80.f, 0.8f, 0.7f, FLinearColor(0.80f, 0.78f, 0.74f));
	}
	UWorld* World = GetWorld();
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	const float Volume = EffectsVolume() * (0.09f + 0.46f * Heavy);
	if (!Bank || Volume <= 0.001f)
	{
		return;
	}
	if (USoundWavePCMBuffer* Wave = Bank->PickStep(Surface, Heavy > 0.55f))
	{
		const float Tuned = (1.12f - 0.24f * Heavy) * FMath::FRandRange(0.94f, 1.06f);
		UGameplayStatics::PlaySoundAtLocation(World, Wave, At, Volume * FMath::FRandRange(0.8f, 1.f), Tuned, 0.f, Bank->GetFalloff(), Bank->StepLimit());
	}
}

void UGloamFx::Voice(EGloamFoeKind Who, EGloamVoice What, const FVector& At)
{
	if (GloamIndex(Who) >= GloamCount<EGloamFoeKind>())
	{
		return;
	}
	const float Reach = GloamSynth::VoiceReach(Who);
	UWorld* World = GetWorld();
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	const float Volume = EffectsVolume() * GloamSynth::VoiceLoudness(Who, What);
	if (!Bank || Volume <= 0.001f || !IsNear(At, 3000.0 + 3000.0 * Reach))
	{
		return;
	}
	if (USoundWavePCMBuffer* Wave = Bank->PickVoice(Who, What))
	{
		const float Tuned = Reach > 0.9f ? FMath::FRandRange(0.97f, 1.02f) : FMath::FRandRange(0.93f, 1.07f);
		UGameplayStatics::PlaySoundAtLocation(World, Wave, At, Volume * FMath::FRandRange(0.85f, 1.f), Tuned, 0.f,
			Reach > 0.9f ? Bank->GetWideFalloff() : Bank->GetFalloff(), Bank->VoiceLimit(Who));
	}
}

// Speech without words, so no language is needed. The caller shows the caption.
void UGloamFx::Murmur(EGloamFolk Who, const FVector& At)
{
	UWorld* World = GetWorld();
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	const float Volume = EffectsVolume() * 0.42f;
	if (!Bank || Volume <= 0.001f || GloamIndex(Who) >= GloamCount<EGloamFolk>() || !IsNear(At, 2600.0))
	{
		return;
	}
	if (USoundWavePCMBuffer* Wave = Bank->PickMurmur(Who))
	{
		UGameplayStatics::PlaySoundAtLocation(World, Wave, At, Volume, FMath::FRandRange(0.97f, 1.03f), 0.f, Bank->GetFalloff(), Bank->MurmurLimit());
	}
}

// SetAmbience does this by itself on a floor that is the Mooring; the title screen ends it.
void UGloamFx::SetHome(bool bOn)
{
	bHome = bOn;
	if (!bOn && WeatherBiome == INDEX_NONE && Swarm)
	{
		Swarm->ClearWeather();
	}
}

int32 UGloamFx::SoundPlaceNow() const
{
	return bHome ? GloamSynth::HomePlace : SoundPlace;
}

void UGloamFx::SetSoundscape(EGloamBiome Biome, bool bBoss, float Danger)
{
	if (GloamIndex(Biome) < GloamCount<EGloamBiome>() && !bTitle)      // on the title screen SetAmbience has the say
	{
		SoundPlace = GloamIndex(Biome);
		bSoundBoss = bBoss;
		DangerWanted = FMath::Clamp(Danger, 0.f, 1.f);
		DangerSetAt = FPlatformTime::Seconds();
	}
}

void UGloamFx::SetMood(const FGloamMood& Wanted)
{
	const bool bOther = Wanted.Tune != Mood.Tune;
	Mood = Wanted;
	if (bOther) { PhraseDue = EGloamPhrase::Count; }
	if (UGloamSoundBank* Bank = Mood.Tune != 0 ? UGloamSoundBank::Get(GetWorld()) : nullptr) { Bank->WantPhrases(SoundPlaceNow(), Mood.Tune); }       // asks once for each floor
}

EGloamSurface UGloamFx::Underfoot(EGloamSurface Surface) const
{
	const bool bLies = Surface != EGloamSurface::Water && Surface != EGloamSurface::Ice && Surface != EGloamSurface::Flesh;
	return Mood.bSnow && bLies ? EGloamSurface::Snow : Surface;
}

void UGloamFx::Phrase(EGloamPhrase Which)
{
	const double Now = FPlatformTime::Seconds();
	// One at a time and never two in a row; what was found is worth more than that the hour has struck.
	if (Which >= EGloamPhrase::Count || Now - LastPhrase < (Which == EGloamPhrase::Find ? 6.0 : 14.0) || (PhraseDue == EGloamPhrase::Find && Which != EGloamPhrase::Find))
	{
		return;
	}
	PhraseDue = Which;
	PhraseUntil = Now + (Which == EGloamPhrase::Arrive ? 45.0 : 8.0);
}

void UGloamFx::TickPhrase(double Now)
{
	if (PhraseDue == EGloamPhrase::Count) { return; }
	UWorld* World = GetWorld();
	const bool bLoud = DangerNow > 0.45f || bSoundBoss;                 // a fight has a music of its own
	if (Now > PhraseUntil || bTitle || (bLoud && PhraseDue != EGloamPhrase::Find)) { PhraseDue = EGloamPhrase::Count; return; }
	const UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	USoundWavePCMBuffer* Wave = Bank ? Bank->PickPhrase(PhraseDue) : nullptr;
	if (!Wave || World->IsPaused()) { return; }
	const float Loud = AmbienceVolume();
	if (Loud > 0.001f) { UGameplayStatics::PlaySound2D(World, Wave, Loud * (PhraseDue == EGloamPhrase::Calm ? 0.80f : 0.95f), MoodPitch); }
	LastPhrase = Now;
	PhraseEnds = Now + 4.5;
	PhraseDue = EGloamPhrase::Count;
}

void UGloamFx::Shade(UAudioComponent& Layer) const
{
	Layer.SetPitchMultiplier(MoodPitch);
	Layer.SetLowPassFilterEnabled(MoodDull < 0.995f);
	Layer.SetLowPassFilterFrequency(400.f * FMath::Pow(45.f, MoodDull));                    // 400 to 18000 Hz
}

void UGloamFx::SetAmbience(int32 Floor, bool bBoss)
{
	if (Floor <= 0)
	{
		Mood = FGloamMood();
		PhraseDue = EGloamPhrase::Count;
		SoundPlace = GloamSynth::TitlePlace;
		bSoundBoss = false;
		DangerWanted = 0.f;
		WeatherBiome = INDEX_NONE;
		bHome = false;
		bTitle = true;
		if (Swarm) { Swarm->ClearWeather(); }
		return;
	}
	bTitle = false;
	const UWorld* World = GetWorld();
	const AGloamGameMode* Mode = World ? World->GetAuthGameMode<AGloamGameMode>() : nullptr;
	const EGloamBiome Biome = Mode ? Mode->GetFloorInfo().Biome : EGloamBiome::DrownedHalls;
	SetHome(Mode && Mode->GetFloorInfo().IsMooring());
	SetWeather(Biome, bBoss);
	SetSoundscape(Biome, bBoss, bBoss ? 0.8f : 0.f);
}

// The echo of the place: long and dark in the halls, short in the kelp, very long among the stars.
void UGloamFx::SetRoom(int32 Place)
{
	static const FName Tags[] = { TEXT("GloamRoomA"), TEXT("GloamRoomB") };
	const bool bSecond = Place % 2 != 0;
	UWorld* World = GetWorld();
	if (Room)
	{
		UGameplayStatics::DeactivateReverbEffect(World, Tags[0]);
		UGameplayStatics::DeactivateReverbEffect(World, Tags[1]);
		Room = nullptr;
	}
	if (Place < 0 || Place >= GloamSynth::MusicPlaces)
	{
		return;
	}
	// The biomes, the title screen, the Mooring. Paper swallows sound; ice throws it back; a town answers from its house fronts, soft walls do not.
	const float Decays[] = { 2.4f, 1.3f, 1.9f, 2.8f, 4.6f, 1.1f, 3.4f, 1.6f, 1.0f, 0.6f, 2.2f,
		1.6f, 3.7f, .83f, 2.95f, 4.15f, 1.34f, 2.35f, 1.92f, 1.11f, .74f,
		4.65f, 1.47f, 1.18f, 1.67f, 4.9f, 3.26f, 1.56f, 3.53f, 4.28f,
		1.41f, 3.83f, 1.25f, 2.14f, 4.25f, 3.76f,
		3.52f, 1.07f, 2.74f, 1.68f, 0.88f, 2.82f, 2.42f, 1.85f, 1.57f, 2.55f, 1.04f, 2.16f,
		3.84f, 1.12f, 2.07f, 1.26f, 3.45f, 0.72f, 4.16f, 1.72f, 1.33f, 1.47f, 1.19f, 2.23f,
		2.17f, 4.42f, 1.21f, 1.48f, 1.81f, 3.13f, 4.74f, 2.44f, 1.53f, 3.08f, 3.61f, 4.88f,
		3.0f, 0.9f };
	const float Dulls[] = { 0.45f, 0.35f, 0.40f, 0.70f, 0.60f, 0.30f, 0.80f, 0.72f, 0.18f, 0.60f, 0.28f,
		.38f, .71f, .23f, .67f, .72f, .48f, .27f, .6f, .22f, .32f,
		.52f, .36f, .21f, .45f, .78f, .84f, .28f, .63f, .69f,
		.31f, .73f, .58f, .39f, .79f, .36f,
		.39f, .27f, .76f, .45f, .18f, .67f, .31f, .21f, .53f, .61f, .24f, .49f,
		.83f, .63f, .42f, .32f, .74f, .22f, .48f, .56f, .37f, .41f, .52f, .29f,
		.35f, .69f, .23f, .31f, .59f, .82f, .68f, .38f, .28f, .56f, .76f, .42f,
		.45f, .4f };
	static_assert(UE_ARRAY_COUNT(Decays) == GloamSynth::MusicPlaces && UE_ARRAY_COUNT(Dulls) == GloamSynth::MusicPlaces, "one echo per place");
	Room = NewObject<UReverbEffect>(this);
	Room->Density = 1.f;
	Room->Diffusion = 0.92f;
	Room->Gain = 0.32f;
	Room->GainHF = Dulls[Place];
	Room->DecayTime = Decays[Place];
	Room->DecayHFRatio = Dulls[Place];
	Room->ReflectionsGain = 0.05f;
	Room->ReflectionsDelay = 0.012f;
	Room->LateGain = 1.1f;
	Room->LateDelay = 0.022f;
	UGameplayStatics::ActivateReverbEffect(World, Room, Tags[bSecond ? 1 : 0], 1.f, 0.7f, 1.5f);
}

void UGloamFx::TickSoundscape()
{
	constexpr int32 LayerCount = GloamCount<EGloamLayer>();
	const double Now = FPlatformTime::Seconds();
	const float Step = static_cast<float>(FMath::Clamp(Now - LastSoundTick, 0.0, 0.25));
	LastSoundTick = Now;
	UWorld* World = GetWorld();
	UGloamSoundBank* Bank = UGloamSoundBank::Get(World);
	if (!Bank || !World)
	{
		return;
	}
	Bank->Collect();                                 // also when no sound is asked for, so all are ready before the first floor
	const int32 Place = SoundPlaceNow();
	if (Place == INDEX_NONE)
	{
		return;
	}

	// When nobody tells us how dangerous it is, the game mode knows.
	if (bHome)
	{
		DangerWanted = 0.f;                          // nothing is hunted here
	}
	else if (Place != GloamSynth::TitlePlace && Now - DangerSetAt > 1.5)
	{
		const AGloamGameMode* Mode = World->GetAuthGameMode<AGloamGameMode>();
		DangerWanted = Mode ? FMath::Clamp(Mode->GetDanger(), 0.f, 1.f) : DangerWanted;
	}
	// The music rises in a second and calms down over ten.
	DangerNow = FMath::FInterpConstantTo(DangerNow, DangerWanted, Step, DangerWanted > DangerNow ? 0.8f : 0.1f);

	// Request once per floor, including descents that stay in the same region.
	// The title and the Mooring keep their original scores and have no floor key.
	const AGloamGameMode* ScoreMode = World->GetAuthGameMode<AGloamGameMode>();
	const FGloamFloorInfo* ScoreFloor = ScoreMode && Place < GloamSynth::TitlePlace && Place == GloamIndex(ScoreMode->GetFloorInfo().Biome)
		? &ScoreMode->GetFloorInfo() : nullptr;
	const int32 Floor = ScoreFloor ? ScoreFloor->Floor : 0;
	const int32 Seed = ScoreFloor ? ScoreFloor->Seed : 0;
	const uint64 Key = GloamScore::Key(Place, Floor, Seed);
	if (RequestedPlace != Place || RequestedMusicKey != Key)
	{
		if (RequestedPlace != Place)
		{
			SetRoom(Place);
			NextFar = Now + FMath::FRandRange(3.0, 8.0);
		}
		RequestedPlace = Place;
		RequestedMusicKey = Key;
		Bank->WantMusic(Place, Floor, Seed);
		if (Mood.Tune != 0) { Bank->WantPhrases(Place, Mood.Tune); }
		if (Place == GloamSynth::TitlePlace) { Bank->WantMusic(GloamSynth::HomePlace); }
	}

	// Let the previous performance continue through synthesis. Bring the new
	// layers in on a single game tick, all starting on their first downbeat.
	if ((PlayingPlace != Place || PlayingMusicKey != Key) && Bank->MusicReady(Place, Key))
	{
		for (const TObjectPtr<UAudioComponent>& Layer : Layers)
		{
			if (IsValid(Layer)) { Layer->FadeOut(2.5f, 0.f); }
		}
		Layers.Init(nullptr, LayerCount);
		LayerLevels.Init(0.f, LayerCount);
		PlayingPlace = Place;
		PlayingMusicKey = Key;
		PlayingFloor = Floor;
		PlayingBeats = 0;
		PlayingTempo = 0.f;
		if (Place < GloamSynth::TitlePlace)
		{
			const GloamScore::FPlan Plan = GloamScore::Write(Place, Floor, Seed);
			PlayingBeats = Plan.Beats;
			PlayingTempo = Plan.Tempo();
		}
	}
	const bool bCurrent = PlayingPlace == Place && PlayingMusicKey == Key;

	// It steps back while a great find rings, and behind a page that stops the world.
	GloamFxLocal::MusicBack = FMath::FInterpConstantTo(GloamFxLocal::MusicBack, GloamFindSounds::MusicShare() * (World->IsPaused() && !bTitle ? 0.70f : 1.f), Step, 1.6f);
	const float Loud = AmbienceVolume() * GloamFxLocal::MusicBack;
	const float Heat = FMath::SmoothStep(0.12f, 0.65f, FMath::Max(DangerNow, Mood.Least));
	// The mood of the floor comes over the music in a few seconds: nobody hears it turn.
	const float DullWanted = Mood.Dull <= 0.f ? 1.f : FMath::Clamp(FMath::Loge(FMath::Max(Mood.Dull, 400.f) / 400.f) / FMath::Loge(45.f), 0.f, 1.f);
	const float PitchBefore = MoodPitch;
	const float DullBefore = MoodDull;
	MoodPitch = FMath::FInterpConstantTo(MoodPitch, Mood.Pitch, Step, 0.03f);
	MoodDull = FMath::FInterpConstantTo(MoodDull, DullWanted, Step, 0.35f);
	const bool bShade = MoodPitch != PitchBefore || MoodDull != DullBefore;
	if (bCurrent) { TickPhrase(Now); }
	const float Back = Now < PhraseEnds ? 0.35f : 1.f;
	const GloamScore::FMix Mix = GloamScore::Balance(Heat, bSoundBoss);
	const bool bMenu = Place >= GloamSynth::TitlePlace;
	const float Wanted[LayerCount] =
	{
		(bMenu ? 0.80f : Mix.Bed) * Mood.Bed,                            // Bed
		(bHome ? 0.62f : Place == GloamSynth::TitlePlace ? 0.60f : Mix.Notes) * Mood.Notes * Back,      // Notes
		bMenu ? 0.f : Mix.Pulse,                            // Pulse
		bMenu ? 0.f : Mix.Boss,                      // Boss
	};
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		const float Level = FMath::Max(Wanted[Index] * Loud, 0.0001f);     // never quite zero, so all layers keep running
		if (!IsValid(Layers[Index]))
		{
			if (!bCurrent || (bMenu && Index >= GloamIndex(EGloamLayer::Pulse))) { continue; }
			USoundWavePCMBuffer* Wave = Bank->PickMusic(Place, static_cast<EGloamLayer>(Index));
			if (!Wave)
			{
				continue;                            // still being made; the next tick asks again
			}
			Layers[Index] = UGameplayStatics::CreateSound2D(World, Wave);
			if (Layers[Index])
			{
				Shade(*Layers[Index]);
				Layers[Index]->FadeIn(2.5f, Level);
				LayerLevels[Index] = Level;
			}
		}
		else if (!FMath::IsNearlyEqual(Level, LayerLevels[Index], FMath::Max(0.02f * LayerLevels[Index], 0.0005f)))
		{
			Layers[Index]->AdjustVolume(0.35f, Level);
			LayerLevels[Index] = Level;
		}
		if (bShade && IsValid(Layers[Index])) { Shade(*Layers[Index]); }
	}

	// Something far away, now and then. Fights drown it out anyway.
	if (Now > NextFar && Place != GloamSynth::TitlePlace && !World->IsPaused())
	{
		NextFar = Now + FMath::FRandRange(4.0, 14.0) / FMath::Clamp(Mood.FarPace, 0.3f, 3.f);
		const bool bWanted = Loud > 0.001f && DangerNow < 0.7f;
		// What the state and the weather of the floor add goes first, now and then; what the region has always had is behind it.
		USoundWavePCMBuffer* Wave = bWanted && FMath::FRand() < Mood.FarShare ? Bank->PickFar(FMath::FRand() < 0.5f ? Mood.FarA : Mood.FarB) : nullptr;
		if (bWanted && !Wave) { Wave = Bank->PickFar(Place); }
		if (Wave)
		{
			const FVector Side = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(1500.0, 3600.0);
			UGameplayStatics::PlaySoundAtLocation(World, Wave, Focus + Side + FVector(0.0, 0.0, 300.0), Loud * FMath::FRandRange(0.45f, 0.85f),
				FMath::FRandRange(0.88f, 1.10f), 0.f, Bank->GetWideFalloff());
		}
	}
}

FString UGloamFx::Report() const
{
	const UGloamSoundBank* Bank = UGloamSoundBank::Get(GetWorld());
	int32 Used = 0;
	int32 Playing = 0;
	for (const TObjectPtr<UAudioComponent>& Layer : Layers) { Playing += IsValid(Layer) && Layer->IsPlaying() ? 1 : 0; }
	for (const bool bUsed : PartUsed) { Used += bUsed ? 1 : 0; }
	const auto LevelOf = [this](EGloamLayer Layer)
	{
		const int32 Index = GloamIndex(Layer);
		return LayerLevels.IsValidIndex(Index) ? LayerLevels[Index] : 0.f;
	};
	return FString::Printf(TEXT("%s; %d effects, %d of %d parts, %d trails, up to %d particles; own materials %s; place %d, danger %.2f; score %d floor %d, %.1f bpm, %d beats, %d layers%s; boss %s, pulse %.4f, keeper %.4f; sound: %s"),
		*GetWorld()->GetMapName(), Effects.Num(), Used, Parts.Num(), Trails.Num(), Swarm ? Swarm->CountAlive() : 0, bRich ? TEXT("yes") : TEXT("no"),
		SoundPlaceNow(), DangerNow, PlayingPlace, PlayingFloor, PlayingTempo, PlayingBeats, Playing,
		PlayingPlace != RequestedPlace || PlayingMusicKey != RequestedMusicKey ? TEXT(" (preparing)") : TEXT(""),
		bSoundBoss ? TEXT("awake") : TEXT("quiet"), LevelOf(EGloamLayer::Pulse), LevelOf(EGloamLayer::Boss),
		Bank ? *Bank->Report() : TEXT("none"));
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamFxLocal
{
	// By number or by name, as listed in GloamTypes.h.
	template <typename TEnum>
	bool ReadEnum(const TArray<FString>& Args, int32 Place, TEnum& Out)
	{
		if (!Args.IsValidIndex(Place))
		{
			return false;
		}
		const int64 Value = Args[Place].IsNumeric() ? FCString::Atoi(*Args[Place]) : StaticEnum<TEnum>()->GetValueByNameString(Args[Place]);
		if (Value < 0 || Value >= GloamCount<TEnum>())
		{
			return false;
		}
		Out = static_cast<TEnum>(Value);
		return true;
	}

	FVector Spot(const UWorld* World, double Ahead, double Aside)
	{
		const APawn* Hero = World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr;
		const FVector Base = Hero ? Hero->GetActorLocation() : FVector::ZeroVector;
		// Ahead is up on the screen, aside is to the right: the camera looks along yaw 45 at most floors, so ask it.
		FVector Eye = FVector::ZeroVector;
		FRotator Look = FRotator::ZeroRotator;
		if (World->GetFirstPlayerController()) { World->GetFirstPlayerController()->GetPlayerViewPoint(Eye, Look); }
		const FRotator Flatly(0.0, Look.Yaw, 0.0);
		const FVector Out = Base + Flatly.RotateVector(FVector(Ahead, Aside, 0.0));
		return FVector(Out.X, Out.Y, 0.0);
	}

	struct FCommands
	{
		static void ThrowMotes(const TArray<FString>& Args, UWorld* World)
		{
			UGloamFx* Fx = UGloamFx::Get(World);
			if (!Fx) { return; }
			const int32 Count = Args.IsValidIndex(1) ? FCString::Atoi(*Args[1]) : 40;
			EGloamMote Kind = EGloamMote::Dust;
			if (ReadEnum(Args, 0, Kind))
			{
				Fx->Motes(Kind, Spot(World, 150.0, 0.0) + FVector(0.0, 0.0, 60.0), FVector::UpVector, Count, 350.f, 0.6f);
				return;
			}
			for (int32 Index = 0; Index < GloamCount<EGloamMote>(); ++Index)      // no name: all of them in rows
			{
				Fx->Motes(static_cast<EGloamMote>(Index), Spot(World, 380.0 - 210.0 * (Index / 5), -440.0 + 220.0 * (Index % 5)) + FVector(0.0, 0.0, 50.0), FVector::UpVector, 24, 300.f, 0.6f);
			}
		}

		static void Weather(const TArray<FString>& Args, UWorld* World)
		{
			EGloamBiome Biome = EGloamBiome::DrownedHalls;
			if (UGloamFx* Fx = UGloamFx::Get(World); Fx && ReadEnum(Args, 0, Biome)) { Fx->SetWeather(Biome, Args.IsValidIndex(1)); }
		}

		static void Show(const TArray<FString>& Args, UWorld* World)
		{
			UGloamFx* Fx = UGloamFx::Get(World);
			if (!Fx) { return; }
			for (int32 Index = 0; Index < GloamCount<EGloamElement>(); ++Index)
			{
				const EGloamElement Element = static_cast<EGloamElement>(Index);
				const double Aside = -540.0 + 360.0 * Index;
				Fx->Burst(Spot(World, 420.0, Aside) + FVector(0.0, 0.0, 60.0), 130.f, Element, 1.2f);
				Fx->Pool(Spot(World, 100.0, Aside), 130.f, 6.f, Element);
				Fx->Scar(Spot(World, -200.0, Aside), 130.f, Element);
				Fx->Ring(Spot(World, -200.0, Aside), 170.f, 0.8f, Element);
				Fx->Beam(Spot(World, 620.0, Aside - 150.0) + FVector(0.0, 0.0, 90.0), Spot(World, 620.0, Aside + 150.0) + FVector(0.0, 0.0, 90.0), 14.f, 1.2f, Element);
				Fx->Arc(Spot(World, 0.0, Aside) + FVector(0.0, 0.0, 75.0), FVector::ForwardVector, 150.f, 130.f, 0.5f, Element);
			}
			Fx->WarnCircle(Spot(World, -450.0, -300.0), 170.f, 2.5f);
			Fx->WarnLine(Spot(World, -450.0, 0.0), Spot(World, -450.0, 600.0), 110.f, 2.5f);
		}

		static void Sound(const TArray<FString>& Args, UWorld* World)
		{
			EGloamCue Which = EGloamCue::Hit;
			if (UGloamFx* Fx = UGloamFx::Get(World); Fx && ReadEnum(Args, 0, Which)) { Fx->CueUi(Which); }
		}

		static void Speak(const TArray<FString>& Args, UWorld* World)
		{
			EGloamFoeKind Who = EGloamFoeKind::Siltling;
			EGloamVoice What = EGloamVoice::Attack;
			ReadEnum(Args, 1, What);
			if (UGloamFx* Fx = UGloamFx::Get(World); Fx && ReadEnum(Args, 0, Who)) { Fx->Voice(Who, What, Spot(World, 100.0, 0.0)); }
		}

		static void Walk(const TArray<FString>& Args, UWorld* World)
		{
			EGloamSurface Surface = EGloamSurface::Stone;
			const float Weight = Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 0.4f;
			if (UGloamFx* Fx = UGloamFx::Get(World); Fx && ReadEnum(Args, 0, Surface)) { Fx->Footstep(Spot(World, 60.0, 0.0), Surface, Weight); }
		}

		static void Music(const TArray<FString>& Args, UWorld* World)
		{
			EGloamBiome Biome = EGloamBiome::DrownedHalls;
			const float Danger = Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 0.f;
			if (UGloamFx* Fx = UGloamFx::Get(World); Fx && ReadEnum(Args, 0, Biome)) { Fx->SetSoundscape(Biome, Args.IsValidIndex(2), Danger); }
		}

		static void Fall(const TArray<FString>& Args, UWorld* World)
		{
			UGloamFx* Fx = UGloamFx::Get(World);
			if (!Fx) { return; }
			const bool bElite = Args.Num() > 0 && Args.Last() == TEXT("elite");
			EGloamElement Killer = EGloamElement::Force;
			if (ReadEnum(Args, 0, Killer)) { Fx->FallOf(Spot(World, 220.0, 0.0), 45.f, Killer, bElite); return; }
			for (int32 Index = 0; Index < GloamCount<EGloamElement>(); ++Index)
			{
				Fx->FallOf(Spot(World, 220.0, -450.0 + 300.0 * Index), 45.f, static_cast<EGloamElement>(Index), bElite);
			}
		}

		// Things that stay until they are ended are kept here, so a second call takes them away again.
		static bool TakeAway(UGloamFx* Fx, TArray<int32>& Handles)
		{
			const bool bAny = Handles.Num() > 0;
			for (const int32 Handle : Handles) { Fx->EndPool(Handle); }
			Handles.Reset();
			return bAny;
		}

		static void Loot(const TArray<FString>& Args, UWorld* World)
		{
			static TArray<int32> Handles;
			UGloamFx* Fx = UGloamFx::Get(World);
			if (!Fx || TakeAway(Fx, Handles)) { return; }
			for (int32 Index = 0; Index < GloamCount<EGloamRarity>(); ++Index)
			{
				Handles.Add(Fx->LootBeam(Spot(World, 200.0, -400.0 + 200.0 * Index), static_cast<EGloamRarity>(Index)));
			}
		}

		static void Lock(const TArray<FString>& Args, UWorld* World)
		{
			static TArray<int32> Handles;
			UGloamFx* Fx = UGloamFx::Get(World);
			const APawn* Hero = World && World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr;
			if (!Fx || !Hero || TakeAway(Fx, Handles)) { return; }
			Handles.Add(Fx->LockMark(Hero->GetRootComponent(), Args.Num() > 0 ? FCString::Atof(*Args[0]) : 80.f));
		}

		static void Hot(const TArray<FString>& Args, UWorld* World)
		{
			if (UGloamFx* Fx = UGloamFx::Get(World))
			{
				Fx->Haze(Spot(World, 150.0, 0.0) + FVector(0.0, 0.0, 80.0), Args.IsValidIndex(0) ? FCString::Atof(*Args[0]) : 220.f, Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 5.f);
			}
		}

		static void Bond(const TArray<FString>& Args, UWorld* World)
		{
			static TArray<int32> Handles;
			UGloamFx* Fx = UGloamFx::Get(World);
			AActor* Hero = World && World->GetFirstPlayerController() ? World->GetFirstPlayerController()->GetPawn() : nullptr;
			if (!Fx || !Hero || TakeAway(Fx, Handles)) { return; }
			// To the nearest other pawn, so walking shows that both ends are followed.
			const APawn* Other = nullptr;
			for (TActorIterator<APawn> Each(World); Each; ++Each)
			{
				if (*Each != Hero && (!Other || FVector::DistSquared(Each->GetActorLocation(), Hero->GetActorLocation()) < FVector::DistSquared(Other->GetActorLocation(), Hero->GetActorLocation()))) { Other = *Each; }
			}
			EGloamElement Element = EGloamElement::Ember;
			ReadEnum(Args, 0, Element);
			if (Other) { Handles.Add(Fx->Chain(Hero->GetRootComponent(), Other->GetRootComponent(), Element)); }
			else { UE_LOG(LogGloam, Display, TEXT("Gloam.Chain: there is no other pawn on this floor")); }
		}

		static void Talk(const TArray<FString>& Args, UWorld* World)
		{
			EGloamFolk Who = EGloamFolk::Orla;
			ReadEnum(Args, 0, Who);
			if (UGloamFx* Fx = UGloamFx::Get(World)) { Fx->Murmur(Who, Spot(World, 100.0, 0.0)); }
		}

		static void Home(const TArray<FString>& Args, UWorld* World)
		{
			if (UGloamFx* Fx = UGloamFx::Get(World)) { Fx->SetHome(!Args.IsValidIndex(0) || FCString::Atoi(*Args[0]) != 0); }
		}

		static void Stats(const TArray<FString>& Args, UWorld* World)
		{
			if (const UGloamFx* Fx = UGloamFx::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Fx->Report()); }
		}
	};

	static FAutoConsoleCommandWithWorldAndArgs MotesCommand(TEXT("Gloam.Motes"), TEXT("Throws particles: <kind> [count]; without a kind all kinds in rows"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::ThrowMotes));
	static FAutoConsoleCommandWithWorldAndArgs WeatherCommand(TEXT("Gloam.Weather"), TEXT("Shows the weather of a biome: <biome> [boss]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Weather));
	static FAutoConsoleCommandWithWorldAndArgs ShowCommand(TEXT("Gloam.FxShow"), TEXT("Every shape in every element around the hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Show));
	static FAutoConsoleCommandWithWorldAndArgs SoundCommand(TEXT("Gloam.Sound"), TEXT("Plays a cue: <name>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Sound));
	static FAutoConsoleCommandWithWorldAndArgs VoiceCommand(TEXT("Gloam.Voice"), TEXT("Plays a creature voice: <foe> [Idle|Alert|Attack|Hurt|Fall]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Speak));
	static FAutoConsoleCommandWithWorldAndArgs StepCommand(TEXT("Gloam.Step"), TEXT("Plays a footstep: <surface> [weight 0..1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Walk));
	static FAutoConsoleCommandWithWorldAndArgs MusicCommand(TEXT("Gloam.Music"), TEXT("Music of a biome: <biome> [danger 0..1] [boss]. The danger holds for a moment, then the game decides again"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Music));
	static FAutoConsoleCommandWithWorldAndArgs FallCommand(TEXT("Gloam.FallOf"), TEXT("What is left of a foe: [element] [elite]; without an element all four"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Fall));
	static FAutoConsoleCommandWithWorldAndArgs LootCommand(TEXT("Gloam.LootBeam"), TEXT("The light over a drop, one per rarity; again to take them away"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Loot));
	static FAutoConsoleCommandWithWorldAndArgs LockCommand(TEXT("Gloam.LockMark"), TEXT("Puts the lock mark under the hero: [radius]; again to take it away"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Lock));
	static FAutoConsoleCommandWithWorldAndArgs HazeCommand(TEXT("Gloam.Haze"), TEXT("Hot air that bends the picture: [radius] [seconds]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Hot));
	static FAutoConsoleCommandWithWorldAndArgs ChainCommand(TEXT("Gloam.Chain"), TEXT("A burning line from the hero to the nearest pawn: [element]; again to take it away"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Bond));
	static FAutoConsoleCommandWithWorldAndArgs MurmurCommand(TEXT("Gloam.Murmur"), TEXT("Wordless speech: <Orla|Bram|Pell|Marrow|Tobit>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Talk));
	static FAutoConsoleCommandWithWorldAndArgs HomeCommand(TEXT("Gloam.HomeSound"), TEXT("Weather and music of the Mooring: [0 to end it]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Home));
	// Called by name, so that the game need not link the engine's mixer for a test.
	static void SwapSound(const TArray<FString>& Args, UWorld* World)
	{
		UClass* Library = FindObject<UClass>(nullptr, TEXT("/Script/AudioMixer.AudioMixerBlueprintLibrary"));
		UFunction* Swap = Library ? Library->FindFunctionByName(TEXT("SwapAudioOutputDevice")) : nullptr;
		if (!Swap || !World) { UE_LOG(LogGloam, Warning, TEXT("No sound output to change")); return; }
		struct { const UObject* World; FString Device; FScriptDelegate Done; } Asked{ World, Args.IsEmpty() ? FString() : Args[0], FScriptDelegate() };
		Asked.Done.BindUFunction(World->GetWorldSettings(), TEXT("ForceNetUpdate"));       // it does nothing here, but without someone to tell the engine does not even begin
		check(Swap->ParmsSize == sizeof(Asked));
		Library->GetDefaultObject()->ProcessEvent(Swap, &Asked);
		UE_LOG(LogGloam, Display, TEXT("Sound output asked for anew"));
	}
	static FAutoConsoleCommandWithWorldAndArgs SwapCommand(TEXT("Gloam.SoundSwap"), TEXT("What Windows does when a screen with speakers sleeps or wakes: the sound output starts anew: [id of the output, as the log names it]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SwapSound));
	static FAutoConsoleCommandWithWorldAndArgs StatsCommand(TEXT("Gloam.FxStats"), TEXT("Writes running effects, particles and sound memory to the log"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FCommands::Stats));
}
#endif
