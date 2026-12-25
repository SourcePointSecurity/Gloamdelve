#include "GloamRegionHazards.h"

#include "GloamAssets.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGround.h"
#include "GloamFloorState.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GloamRegionHazardsLocal
{
	constexpr float Awake = 2600.f;             // further from the hero than this nothing happens
	constexpr float TramLong = 320.f;
	constexpr float JetHigh = 640.f;
	constexpr float JetFalls = 0.12f;
	constexpr float GulpIdle = 0.45f;           // how high the folds stand while it waits, and when it is wide open
	constexpr float GulpOpen = 1.25f;
	constexpr float GulpShut = 0.2f;
	constexpr float SwallowSeconds = 1.f;
	constexpr float SpitHigh = 260.f;
	constexpr int32 SnapsPerGift = 3;
	constexpr int32 MostGifts = 3;              // from one gulp, or somebody would stand beside it all evening
	const FLinearColor SourGreen(0.55f, 0.95f, 0.45f);
	const FLinearColor SeaBlue(0.35f, 0.8f, 1.f);
	const FLinearColor TramAmber(1.f, 0.66f, 0.3f);

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
}

AGloamRegionHazards::AGloamRegionHazards()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Base);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(750.f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

// ---------------------------------------------------------------- Setting up

AGloamRegionHazards* AGloamRegionHazards::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AGloamRegionHazards> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

AGloamRegionHazards* AGloamRegionHazards::FindOrMake(AGloamGameMode* InMode)
{
	if (!InMode || !InMode->GetWorld()) { return nullptr; }
	AGloamRegionHazards* Made = Find(InMode);
	if (Made) { return Made; }
	Made = InMode->GetWorld()->SpawnActor<AGloamRegionHazards>();
	if (Made)
	{
		Made->Mode = InMode;
		Made->Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(InMode->GetFloorInfo().Seed), 0x4AF1u)));
	}
	return Made;
}

bool AGloamRegionHazards::Take(AGloamGameMode* InMode, const TArray<FVector>& InSpots, EGloamBiome Biome)
{
	if (!GloamRegions::IsNew(Biome)) { return false; }
	if (InSpots.Num() == 0) { return true; }
	if (AGloamRegionHazards* Made = FindOrMake(InMode))
	{
		const int32 Seed = InMode->GetFloorInfo().Seed;
		for (const FVector& At : InSpots) { Made->AddSpot(GloamRegions::HazardAt(Biome, Seed, Made->Spots.Num()), At); }
	}
	return true;
}

void AGloamRegionHazards::LayRails(AGloamGameMode* InMode, const TArray<FGloamRail>& Rails)
{
	if (Rails.Num() == 0) { return; }
	if (AGloamRegionHazards* Made = FindOrMake(InMode)) { for (const FGloamRail& Rail : Rails) { Made->AddRail(Rail); } }
}

UInstancedStaticMeshComponent* AGloamRegionHazards::Sheet(TObjectPtr<UInstancedStaticMeshComponent>& Made, FName Mesh, FTransform& OutFix)
{
	if (Made) { return Made; }
	UGloamAssets* Assets = UGloamAssets::Get(this);
	const FGloamMesh Found = Assets ? Assets->Find(Mesh) : FGloamMesh();
	OutFix = Found.Fix;
	if (!Found.Mesh) { return nullptr; }
	Made = NewObject<UInstancedStaticMeshComponent>(this);
	Made->SetMobility(EComponentMobility::Movable);
	Made->SetupAttachment(Base);
	Made->SetStaticMesh(Found.Mesh);
	if (Found.Material) { Made->SetMaterial(0, Found.Material); }
	Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Made->SetGenerateOverlapEvents(false);
	Made->SetCanEverAffectNavigation(false);
	Made->RegisterComponent();
	return Made;
}

void AGloamRegionHazards::AddSpot(EGloamRegionHazard Kind, const FVector& At)
{
	using namespace GloamRegionHazardsLocal;
	FSpot& One = Spots.AddDefaulted_GetRef();
	One.Kind = Kind;
	One.At = Flat(At);
	const FRotator Turn(0.f, Dice.FRandRange(0.f, 360.f), 0.f);
	auto Add = [&One, &Turn](UInstancedStaticMeshComponent* To, const FTransform& Fix, const FVector& Scale)
	{
		if (!To) { return; }
		One.Row = To->GetInstanceCount();
		To->AddInstances({ Fix * FTransform(Turn, One.At, Scale) }, false, true, false);
	};
	switch (Kind)
	{
	case EGloamRegionHazard::Leak:
		One.Rest = Dice.FRandRange(2.f, GloamRegions::LeakLast);         // out of step with each other
		Add(Sheet(Jets, TEXT("SM_HazardLeakJet"), JetFix), JetFix, FVector::ZeroVector);
		Add(Sheet(Rings, TEXT("SM_HazardLeak"), RingFix), RingFix, FVector::OneVector);
		break;
	case EGloamRegionHazard::Gulp:
		Add(Sheet(Gulps, TEXT("SM_HazardGulp"), GulpFix), GulpFix, FVector(1.0, 1.0, GulpIdle));
		break;
	default:
	{
		One.Rest = Dice.FRandRange(1.f, GloamRegions::SourRests);
		Add(Sheet(Springs, TEXT("SM_HazardSour"), SpringFix), SpringFix, FVector::OneVector);
		// The pool is a flat disc that grows. Its green is ours alone: coral belongs to blows.
		UGloamAssets* Assets = UGloamAssets::Get(this);
		if (!Assets) { break; }
		USceneComponent* Seat = NewObject<USceneComponent>(this);
		Seat->SetMobility(EComponentMobility::Movable);
		Seat->SetupAttachment(Base);
		Seat->SetRelativeLocation(One.At + FVector(0.0, 0.0, 3.0));
		Seat->RegisterComponent();
		Seat->SetVisibility(false, true);
		Parts.Add(Seat);
		UStaticMeshComponent* Disc = NewObject<UStaticMeshComponent>(this);
		Disc->SetMobility(EComponentMobility::Movable);
		Disc->SetupAttachment(Seat);
		Disc->SetCastShadow(false);
		Disc->RegisterComponent();
		Assets->Dress(Disc, TEXT("SM_FxDisc"));
		if (!SourSkin)
		{
			if (UMaterialInterface* Veil = Assets->Material(EGloamMat::Veil)) { SourSkin = UMaterialInstanceDynamic::Create(Veil, this); }
			UGloamAssets::Paint(SourSkin, FLinearColor(SourGreen.R, SourGreen.G, SourGreen.B, 0.42f), 0.9f);
		}
		if (SourSkin) { Disc->SetMaterial(0, SourSkin); }
		Disc->SetVisibility(false);
		Parts.Add(Disc);
		One.Pool = Seat;
		break;
	}
	}
}

void AGloamRegionHazards::AddRail(const FGloamRail& Rail)
{
	using namespace GloamRegionHazardsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Step = Rail.Step();
	const FVector Way(Step.X, Step.Y, 0.0);
	if (Way.IsZero()) { return; }
	const float Yaw = Step.X != 0 ? 0.f : 90.f;
	if (UInstancedStaticMeshComponent* Track = Sheet(Tracks, TEXT("SM_HazardTramRail"), TrackFix))
	{
		TArray<FTransform> Laid;
		for (int32 Index = 0; Index < Rail.Num(); ++Index) { Laid.Add(TrackFix * FTransform(FRotator(0.f, Yaw, 0.f), Info.CellToWorld(Rail.First + Step * Index) + FVector(0.0, 0.0, 0.6))); }
		Track->AddInstances(Laid, false, true, false);
	}
	FTram& One = Trams.AddDefaulted_GetRef();
	One.Way = Way.GetSafeNormal2D();
	One.From = Info.CellToWorld(Rail.First) - One.Way * (GloamConst::CellSize * 0.5 - 20.0);
	One.To = Info.CellToWorld(Rail.Last) + One.Way * (GloamConst::CellSize * 0.5 - 20.0);
	One.Length = static_cast<float>(FVector::Dist2D(One.From, One.To));
	One.Rest = Dice.FRandRange(4.f, GloamRegions::TramFirst);
	One.bBack = Dice.FRand() < 0.5f;

	One.Seat = NewObject<USceneComponent>(this);
	One.Seat->SetMobility(EComponentMobility::Movable);
	One.Seat->SetupAttachment(Base);
	One.Seat->SetRelativeLocationAndRotation(One.From, FRotator(0.f, Yaw, 0.f));
	One.Seat->RegisterComponent();
	Parts.Add(One.Seat);
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetupAttachment(One.Seat);
	Body->RegisterComponent();
	Parts.Add(Body);
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, TEXT("SM_HazardTram")); }
	One.Lamp = NewObject<UPointLightComponent>(this);
	One.Lamp->SetMobility(EComponentMobility::Movable);
	One.Lamp->SetupAttachment(One.Seat);
	One.Lamp->SetRelativeLocation(FVector(0.0, 0.0, 150.0));
	One.Lamp->SetIntensityUnits(ELightUnits::Candelas);
	One.Lamp->SetIntensity(40.f);
	One.Lamp->SetLightColor(TramAmber);
	One.Lamp->SetAttenuationRadius(620.f);
	One.Lamp->SetCastShadows(false);
	One.Lamp->RegisterComponent();
	Parts.Add(One.Lamp);
	One.Seat->SetVisibility(false, true);
}

// ---------------------------------------------------------------- For the console

bool AGloamRegionHazards::FindNear(EGloamRegionHazard Kind, const FVector& At, FVector& Out) const
{
	double Best = TNumericLimits<double>::Max();
	auto Try = [&Best, &At, &Out](const FVector& Spot)
	{
		const double Far = FVector::DistSquared2D(Spot, At);
		if (Far < Best) { Best = Far; Out = Spot; }
	};
	if (Kind == EGloamRegionHazard::Tram) { for (const FTram& One : Trams) { Try((One.From + One.To) * 0.5); } }
	for (const FSpot& One : Spots) { if (One.Kind == Kind || Kind == EGloamRegionHazard::Count) { Try(One.At); } }
	return Best < TNumericLimits<double>::Max();
}

void AGloamRegionHazards::SetOff(const FVector& At)
{
	const FVector Here = GloamRegionHazardsLocal::Flat(At);
	for (FTram& One : Trams) { if (One.State == Waiting && FMath::PointDistToSegment(Here, One.From, One.To) < GloamRegionHazardsLocal::Awake) { One.Clock = One.Rest; } }
	for (FSpot& One : Spots) { if (One.State == Waiting && FVector::Dist2D(One.At, Here) < 900.0) { One.Rest = FMath::Max(One.Rest, 0.001f); One.Clock = One.Rest + 0.01f; } }
}

FString AGloamRegionHazards::Report() const
{
	int32 Count[static_cast<int32>(EGloamRegionHazard::Count)] = {};
	for (const FSpot& One : Spots) { ++Count[static_cast<int32>(One.Kind)]; }
	return FString::Printf(TEXT("%d trams, %d leaks, %d gulps, %d sour springs, %d swallowed"), Trams.Num(), Count[static_cast<int32>(EGloamRegionHazard::Leak)],
		Count[static_cast<int32>(EGloamRegionHazard::Gulp)], Count[static_cast<int32>(EGloamRegionHazard::Sour)], Inside.Num());
}

// ---------------------------------------------------------------- Shared

void AGloamRegionHazards::Everyone(const FVector& At, float Reach, TArray<AGloamCreature*, TInlineAllocator<48>>& Out) const
{
	for (const TWeakObjectPtr<AGloamCreature>& Friend : AGloamCreature::HeroSide(GetWorld()))
	{
		AGloamCreature* Body = Friend.Get();
		if (Body && Body->IsUp() && FVector::DistSquared2D(Body->GetActorLocation(), At) < FMath::Square(Reach + Body->GetSimpleCollisionRadius())) { Out.Add(Body); }
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsBuried() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Reach + Foe->GetSimpleCollisionRadius())) { Out.Add(Foe); }
	}
}

bool AGloamRegionHazards::IsFelt(const FVector& At, float Reach) const
{
	TArray<AGloamCreature*, TInlineAllocator<48>> Near;
	Everyone(At, Reach, Near);
	for (const AGloamCreature* Body : Near)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Body);
		if (!Foe || (Foe->IsAwake() && !Foe->IsBoss())) { return true; }        // whoever sleeps beside it does not set it off
	}
	return false;
}

// Foes have far more health than the hero deals with, so the same blow counts for more on them. The circle strikes a little inside its mark.
void AGloamRegionHazards::Blow(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push, bool bStatus, TArray<AGloamCreature*>* OutStruck)
{
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const float Reach = FMath::Max(Radius - GloamFair::CircleEdge, 20.f);
	FGloamHit Hit;
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.bStatus = bStatus;
	Hit.Amount = 9.f * HeroShare * GloamRules::FoeDamageScale(Floor);
	TArray<AGloamCreature*> Struck = AGloamCreature::HitCircle(GetWorld(), At, Reach, Hit, EGloamTeam::Hero, nullptr);
	Hit.Amount = 22.f * FoeShare * GloamRules::FoeHealthScale(Floor);
	Hit.bStagger = bStatus;
	Struck.Append(AGloamCreature::HitCircle(GetWorld(), At, Reach, Hit, EGloamTeam::Foe, nullptr));
	if (OutStruck) { *OutStruck = MoveTemp(Struck); }
}

void AGloamRegionHazards::Light(const FVector& At, const FLinearColor& Colour, float Candela)
{
	Flash->SetRelativeLocation(At + FVector(0.0, 0.0, 130.0));
	Flash->SetLightColor(Colour);
	FlashFull = Candela;
	FlashLeft = 0.35f;
	Flash->SetVisibility(true);
}

void AGloamRegionHazards::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaTime);
		Flash->SetIntensity(FlashFull * FMath::Square(FlashLeft / 0.35f));
		if (FlashLeft <= 0.f) { Flash->SetVisibility(false); }
	}
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Mode->IsFloorReady() || !Wizard) { return; }
	const FVector Hero = GloamRegionHazardsLocal::Flat(Wizard->GetActorLocation());
	for (FTram& One : Trams) { TickTram(One, DeltaTime, Hero); }
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		FSpot& One = Spots[Index];
		// One that has begun runs to its end, so that no mark stays behind.
		if (One.State == Waiting && FVector::DistSquared2D(One.At, Hero) > FMath::Square(GloamRegionHazardsLocal::Awake)) { continue; }
		One.Clock += One.State == Waiting ? DeltaTime * GloamState::HazardClock(this) : DeltaTime;
		switch (One.Kind)
		{
		case EGloamRegionHazard::Leak: TickLeak(One, DeltaTime); break;
		case EGloamRegionHazard::Gulp: TickGulp(One, DeltaTime); break;
		default:                       TickSour(One, DeltaTime); break;
		}
	}
	TickSwallowed(DeltaTime);
}

// ---------------------------------------------------------------- Night Tram

void AGloamRegionHazards::PlaceTram(FTram& One)
{
	using namespace GloamRegionHazardsLocal;
	if (!One.Seat) { return; }
	// It comes out of the dark at one end and goes into it at the other.
	const float Whole = FMath::Clamp(FMath::Min(One.Ran, One.Length - One.Ran) / (TramLong * 0.6f), 0.02f, 1.f);
	const FVector At = One.bBack ? One.To - One.Way * One.Ran : One.From + One.Way * One.Ran;
	const float Rock = FMath::Sin(One.Ran * 0.03f);
	One.Seat->SetRelativeLocation(At + FVector(0.0, 0.0, 4.0 + 1.5 * FMath::Abs(Rock)));
	One.Seat->SetRelativeRotation(FRotator(0.f, static_cast<float>(One.Way.Rotation().Yaw), Rock * 1.6f));
	One.Seat->SetRelativeScale3D(FVector(Whole, FMath::Lerp(0.6f, 1.f, Whole), FMath::Lerp(0.6f, 1.f, Whole)));
	if (One.Lamp) { One.Lamp->SetIntensity(40.f * Whole); }
}

void AGloamRegionHazards::TickTram(FTram& One, float DeltaTime, const FVector& Hero)
{
	using namespace GloamRegionHazardsLocal;
	if (One.State == Waiting && FMath::PointDistToSegment(Hero, One.From, One.To) > Awake) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	One.Clock += One.State == Waiting ? DeltaTime * GloamState::HazardClock(this) : DeltaTime;
	const FVector Begin = One.bBack ? One.To : One.From;
	const FVector Forward = One.bBack ? -One.Way : One.Way;
	switch (One.State)
	{
	case Waiting:
		if (One.Clock < One.Rest) { return; }
		One.State = Warning;
		One.Clock = 0.f;
		One.Sheds = 0.f;
		if (Fx)
		{
			Fx->WarnLine(One.From, One.To, GloamRegions::TramHalf * 2.f, GloamRegions::TramWarn);
			// The bell rings where the hero hears it and from the side it comes from.
			const FVector Heard = Hero - Forward * 300.0;
			Fx->Cue(EGloamCue::TraderBell, Heard, 1.35f);
			Fx->Cue(EGloamCue::HazardWarn, Heard, 0.9f);
		}
		break;
	case Warning:
		// The rails sing before it: glints run ahead along them.
		One.Sheds -= DeltaTime;
		if (Fx && One.Sheds <= 0.f)
		{
			One.Sheds = 0.12f;
			Fx->Motes(EGloamMote::Glint, Begin + Forward * (One.Length * FMath::Clamp(One.Clock / GloamRegions::TramWarn, 0.f, 1.f)) + FVector(0.0, 0.0, 8.0), Forward, 3, 420.f, 0.2f, 0.9f, TramAmber);
		}
		if (One.Clock < GloamRegions::TramWarn) { return; }
		One.State = Acting;
		One.Clock = 0.f;
		One.Ran = 0.f;
		One.Struck.Reset();
		PlaceTram(One);
		if (One.Seat) { One.Seat->SetVisibility(true, true); }
		if (Fx) { Fx->Cue(EGloamCue::BarrelRoll, Begin, 0.75f); Fx->Cue(EGloamCue::TraderBell, Begin, 1.1f); }
		break;
	case Acting:
	{
		const float Before = One.Ran;
		One.Ran = FMath::Min(One.Length, One.Ran + GloamRegions::TramSpeed * DeltaTime);
		PlaceTram(One);
		const FVector Nose = Begin + Forward * One.Ran;
		One.Sheds -= DeltaTime;
		if (Fx && One.Sheds <= 0.f)
		{
			One.Sheds = 0.05f;
			Fx->Motes(EGloamMote::Spark, Nose - Forward * 130.0 + FVector(0.0, 0.0, 8.0), -Forward, 5, 360.f, 0.5f, 0.8f, TramAmber);
			Fx->Motes(EGloamMote::Dust, Nose + FVector(0.0, 0.0, 10.0), -Forward, 2, 200.f, 0.9f, 1.2f);
		}
		// Whoever stands on the rails between where it was and where it is now.
		TArray<AGloamCreature*, TInlineAllocator<48>> Near;
		Everyone(Nose, 420.f, Near);
		const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
		const FVector Aside(-One.Way.Y, One.Way.X, 0.0);
		for (AGloamCreature* Body : Near)
		{
			if (One.Struck.Contains(Body)) { continue; }
			const FVector Off = Flat(Body->GetActorLocation()) - Begin;
			const double Along = Off | Forward;
			const double Beside = Off | Aside;
			const float Radius = Body->GetSimpleCollisionRadius();
			if (Along < Before - TramLong * 0.5 - Radius || Along > One.Ran + TramLong * 0.5 + Radius || FMath::Abs(Beside) > GloamRegions::TramHalf - GloamFair::LineEdge + Radius) { continue; }
			One.Struck.Add(Body);
			const bool bHero = Body->GetTeam() == EGloamTeam::Hero;
			const double Side = FMath::Abs(Beside) < 4.0 ? (Dice.FRand() < 0.5f ? -1.0 : 1.0) : FMath::Sign(Beside);
			FGloamHit Hit;
			Hit.Element = EGloamElement::Force;
			Hit.Amount = bHero ? 9.f * GloamRegions::TramHero * GloamRules::FoeDamageScale(Floor) : 22.f * GloamRegions::TramFoe * GloamRules::FoeHealthScale(Floor);
			Hit.bStagger = !bHero;
			Hit.PushSpeed = 980.f;
			Hit.Origin = Body->GetActorLocation() - Aside * Side * 80.0 - Forward * 40.0;
			const FVector Where = Body->GetActorLocation();
			Body->TakeHit(Hit, nullptr);
			if (Fx) { Fx->Cue(EGloamCue::HazardHit, Where, 0.8f); Fx->Burst(Where, 130.f, EGloamElement::Force, 0.7f); }
			Light(Flat(Where), TramAmber, 60.f);
		}
		if (One.Ran < One.Length) { return; }
		One.State = Waiting;
		One.Clock = 0.f;
		One.Rest = Dice.FRandRange(GloamRegions::TramFirst, GloamRegions::TramLast) - GloamRegions::TramWarn;
		One.bBack = Dice.FRand() < 0.5f;
		if (One.Seat) { One.Seat->SetVisibility(false, true); }
		break;
	}
	default:
		One.State = Waiting;
		break;
	}
}

// ---------------------------------------------------------------- Leak

void AGloamRegionHazards::ShowJet(const FSpot& One, float Share)
{
	using namespace GloamRegionHazardsLocal;
	if (!Jets || One.Row == INDEX_NONE) { return; }
	// It hangs from the top, so a shorter one begins higher up.
	const FVector Scale = Share > 0.f ? FVector(1.0, 1.0, Share) : FVector::ZeroVector;
	Jets->UpdateInstanceTransform(One.Row, JetFix * FTransform(FRotator::ZeroRotator, One.At + FVector(0.0, 0.0, JetHigh * (1.f - Share)), Scale), true, false, true);
}

void AGloamRegionHazards::TickLeak(FSpot& One, float DeltaTime)
{
	using namespace GloamRegionHazardsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (One.State)
	{
	case Waiting:
		if (One.Clock < One.Rest) { return; }
		One.State = Warning;
		One.Clock = One.Beat = 0.f;
		if (Fx)
		{
			One.Warned = Fx->WarnCircle(One.At, GloamRegions::LeakReach, GloamRegions::LeakWarn);
			Fx->Cue(EGloamCue::HazardWarn, One.At, 1.25f);
		}
		return;
	case Warning:
		One.Beat -= DeltaTime;
		if (Fx && One.Beat <= 0.f)
		{
			One.Beat = 0.14f;
			const FVector Drop = One.At + FVector(Dice.FRandRange(-70.f, 70.f), Dice.FRandRange(-70.f, 70.f), 420.0);
			Fx->Motes(EGloamMote::Splash, Drop, -FVector::UpVector, 2, 520.f, 0.05f, 1.f, SeaBlue);
			Fx->Motes(EGloamMote::Splash, FVector(Drop.X, Drop.Y, 6.0), FVector::UpVector, 2, 120.f, 0.7f, 0.7f, SeaBlue);
		}
		if (One.Clock < GloamRegions::LeakWarn) { ShowJet(One, FMath::Clamp((One.Clock - GloamRegions::LeakWarn + JetFalls) / JetFalls, 0.f, 1.f)); return; }
		One.State = Acting;
		One.Clock = One.Beat = 0.f;
		ShowJet(One, 1.f);
		{
			TArray<AGloamCreature*> Struck;
			Blow(One.At, GloamRegions::LeakReach, GloamRegions::LeakShare, GloamRegions::LeakShare, EGloamElement::Brine, 420.f, true, &Struck);
			if (UGloamWetGround* Ground = UGloamWetGround::Get(this))
			{
				for (AGloamCreature* Body : Struck) { if (AGloamFoe* Foe = IsValid(Body) && Body->IsUp() ? ::Cast<AGloamFoe>(Body) : nullptr) { Ground->MakeWet(*Foe, 6.f, true); } }
			}
			UGloamWetGround::PuddleLaidAt(this, One.At, GloamRegions::LeakReach, GloamRegions::PuddleSeconds, EGloamElement::Brine, false);
		}
		if (Fx)
		{
			Fx->Cue(EGloamCue::HazardHit, One.At, 1.05f);
			Fx->Cue(EGloamCue::RiptideSpin, One.At, 0.8f);
			Fx->Motes(EGloamMote::Splash, One.At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 46, 560.f, 0.8f, 1.6f, SeaBlue);
			Fx->Ring(One.At, GloamRegions::LeakReach * 1.4f, 0.45f, EGloamElement::Brine);
			Fx->Pool(One.At, GloamRegions::LeakReach, GloamRegions::PuddleSeconds, EGloamElement::Brine);
		}
		Light(One.At, SeaBlue, 55.f);
		return;
	case Acting:
		if (One.Clock < GloamRegions::LeakStands)
		{
			One.Beat -= DeltaTime;
			if (Fx && One.Beat <= 0.f) { One.Beat = 0.1f; Fx->Motes(EGloamMote::Splash, One.At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 9, 380.f, 0.9f, 1.3f, SeaBlue); }
			return;
		}
		ShowJet(One, 0.f);
		One.State = Waiting;
		One.Clock = 0.f;
		One.Rest = Dice.FRandRange(GloamRegions::LeakFirst, GloamRegions::LeakLast) - GloamRegions::LeakWarn;
		return;
	default:
		One.State = Waiting;
		return;
	}
}

// ---------------------------------------------------------------- Gulp

void AGloamRegionHazards::ShowGulp(const FSpot& One, float Height)
{
	if (!Gulps || One.Row == INDEX_NONE) { return; }
	const float Wide = FMath::Lerp(1.08f, 0.94f, FMath::Clamp(Height, 0.f, 1.f));          // it gapes when it is flat and purses when it is high
	Gulps->UpdateInstanceTransform(One.Row, GulpFix * FTransform(FRotator(0.f, One.Row * 77.f, 0.f), One.At, FVector(Wide, Wide, Height)), true, false, true);
}

void AGloamRegionHazards::TickGulp(FSpot& One, float DeltaTime)
{
	using namespace GloamRegionHazardsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (One.State)
	{
	case Waiting:
		// Ten looks a second are enough.
		One.Beat -= DeltaTime;
		if (One.Beat > 0.f || One.Clock < One.Rest) { return; }
		One.Beat = 0.1f;
		if (One.Rest <= 0.f && !IsFelt(One.At, GloamRegions::GulpFeels)) { return; }
		One.Rest = 0.f;
		One.State = Warning;
		One.Clock = One.Beat = 0.f;
		if (Fx)
		{
			One.Warned = Fx->WarnCircle(One.At, GloamRegions::GulpReach, GloamRegions::GulpWarn);
			Fx->Cue(EGloamCue::HazardWarn, One.At, 0.6f);
		}
		return;
	case Warning:
	{
		const float Part = FMath::Clamp(One.Clock / GloamRegions::GulpWarn, 0.f, 1.f);
		ShowGulp(One, FMath::Lerp(GulpIdle, GulpOpen, FMath::InterpEaseOut(0.f, 1.f, Part, 2.f)) + 0.04f * FMath::Sin(One.Clock * 22.f));
		TArray<AGloamCreature*, TInlineAllocator<48>> Near;
		Everyone(One.At, GloamRegions::GulpFeels, Near);
		for (AGloamCreature* Body : Near)
		{
			const AGloamFoe* Foe = ::Cast<AGloamFoe>(Body);
			if (Foe && Foe->IsBoss()) { continue; }
			const FVector Off = One.At - Flat(Body->GetActorLocation());
			const float Far = static_cast<float>(Off.Size2D());
			if (Far < 12.f) { continue; }
			Body->AddActorWorldOffset(Off.GetSafeNormal2D() * FMath::Min(GloamRegions::GulpPull * DeltaTime, Far - 10.f), true);
		}
		One.Beat -= DeltaTime;
		if (Fx && One.Beat <= 0.f)
		{
			One.Beat = 0.1f;
			const FVector Rim = FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector() * GloamRegions::GulpFeels;
			Fx->Motes(EGloamMote::Dust, One.At + Rim + FVector(0.0, 0.0, 12.0), -Rim.GetSafeNormal2D(), 4, 420.f, 0.15f, 1.2f, FLinearColor(0.8f, 0.5f, 0.45f));
		}
		if (One.Clock < GloamRegions::GulpWarn) { return; }
		Snap(One);
		return;
	}
	case Acting:
		// Shut tight, then slowly back to how it lies there.
		ShowGulp(One, One.Clock < 0.35f ? GulpShut : FMath::Lerp(GulpShut, GulpIdle, FMath::Clamp((One.Clock - 0.35f) / 1.2f, 0.f, 1.f)));
		if (One.Clock < 1.6f) { return; }
		One.State = Resting;
		return;
	default:
		if (One.Clock < GloamRegions::GulpRest) { return; }
		One.State = Waiting;
		One.Clock = One.Rest = One.Beat = 0.f;
		return;
	}
}

void AGloamRegionHazards::Snap(FSpot& One)
{
	using namespace GloamRegionHazardsLocal;
	const FVector At = One.At;
	One.State = Acting;
	One.Clock = 0.f;
	++One.Snaps;
	ShowGulp(One, GulpShut);
	UGloamFx* Fx = UGloamFx::Get(this);

	// The small ones first: they go down whole and are not hurt until they land.
	TArray<AGloamCreature*, TInlineAllocator<48>> Near;
	Everyone(At, GloamRegions::GulpReach - GloamFair::CircleEdge, Near);
	int32 Down = 0;
	for (AGloamCreature* Body : Near)
	{
		AGloamFoe* Foe = ::Cast<AGloamFoe>(Body);
		if (!Foe || Down >= 6 || Foe->IsBoss() || Foe->IsElite() || !GloamRegions::IsSmall(Foe->GetKind())) { continue; }
		Swallow(*Foe, At);
		++Down;
	}
	Blow(At, GloamRegions::GulpReach, GloamRegions::GulpShare, GloamRegions::GulpShare * GloamRegions::GulpFoe, EGloamElement::Force, 240.f, true);
	if (Fx)
	{
		Fx->Cue(EGloamCue::SnareSnap, At, 0.55f);
		Fx->Cue(EGloamCue::HazardHit, At, 0.65f);
		Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 24.0), FVector::UpVector, 24, 330.f, 0.7f, 1.3f, FLinearColor(0.85f, 0.45f, 0.5f));
		Fx->Ring(At, GloamRegions::GulpReach * 1.3f, 0.35f, EGloamElement::Force);
	}
	Light(At, FLinearColor(1.f, 0.55f, 0.45f), 45.f);

	if (One.Snaps % SnapsPerGift != 0 || One.Snaps / SnapsPerGift > MostGifts) { return; }
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	for (int32 Heap = 0; Heap < 3; ++Heap) { Mode->DropLoose(EGloamPickup::Filings, 1 + Floor / 6, At); }
	if (Dice.FRand() < 0.35f) { Mode->DropLoose(EGloamPickup::Tonic, 1, At); }
	if (Dice.FRand() < 0.06f) { Mode->DropLoot(At, 1, 0.f, EGloamRarity::Etched); }
	if (Fx) { Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 26, 380.f, 0.5f, 1.2f, FLinearColor(1.f, 0.8f, 0.4f)); }
}

void AGloamRegionHazards::Swallow(AGloamFoe& Foe, const FVector& At)
{
	using namespace GloamRegionHazardsLocal;
	for (const FSwallowed& Other : Inside) { if (Other.Foe.Get() == &Foe) { return; } }
	FSwallowed& One = Inside.AddDefaulted_GetRef();
	One.Foe = &Foe;
	One.From = At;
	Foe.Stagger(SwallowSeconds + GloamRegions::SpitWarn, false);
	Foe.Bury(true);                                         // nothing touches it down there
	Foe.SetActorHiddenInGame(true);
	if (UCharacterMovementComponent* Walk = Foe.GetCharacterMovement()) { Walk->StopMovementImmediately(); Walk->DisableMovement(); }
}

void AGloamRegionHazards::SetDown(FSwallowed& One)
{
	AGloamFoe* Foe = One.Foe.Get();
	if (!Foe) { return; }
	Foe->SetActorHiddenInGame(false);
	Foe->Bury(false);
	if (!Foe->IsUp()) { return; }
	if (UCharacterMovementComponent* Walk = Foe->GetCharacterMovement()) { Walk->SetMovementMode(MOVE_Walking); }
}

void AGloamRegionHazards::TickSwallowed(float DeltaTime)
{
	using namespace GloamRegionHazardsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = Inside.Num() - 1; Index >= 0; --Index)
	{
		FSwallowed& One = Inside[Index];
		AGloamFoe* Foe = One.Foe.Get();
		if (!Foe || !Foe->IsUp()) { SetDown(One); Inside.RemoveAt(Index); continue; }
		One.Clock += DeltaTime;
		const double High = Foe->GetSimpleCollisionHalfHeight() + 3.0;
		if (!One.bFlying)
		{
			if (One.Clock < SwallowSeconds) { continue; }
			// At whoever is nearest, of either side.
			TArray<AGloamCreature*, TInlineAllocator<48>> Near;
			Everyone(One.From, 750.f, Near);
			FVector Goal = One.From + FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector() * 320.0;
			double Best = TNumericLimits<double>::Max();
			for (const AGloamCreature* Body : Near)
			{
				const double Far = FVector::DistSquared2D(Body->GetActorLocation(), One.From);
				if (Body != Foe && Far < Best) { Best = Far; Goal = Flat(Body->GetActorLocation()); }
			}
			One.To = Flat(Mode->ClampToFloor(One.From, Goal));
			One.bFlying = true;
			One.Clock = 0.f;
			Foe->SetActorHiddenInGame(false);
			if (Fx)
			{
				Fx->WarnCircle(One.To, GloamRegions::SpitReach, GloamRegions::SpitWarn);
				Fx->Cue(EGloamCue::SmokePuff, One.From, 0.6f);
				Fx->Motes(EGloamMote::Splash, One.From + FVector(0.0, 0.0, 40.0), FVector::UpVector, 16, 420.f, 0.4f, 1.2f, FLinearColor(0.85f, 0.45f, 0.5f));
			}
			continue;
		}
		const float Part = FMath::Clamp(One.Clock / GloamRegions::SpitWarn, 0.f, 1.f);
		const FVector Here = FMath::Lerp(One.From, One.To, double(Part));
		Foe->SetActorLocation(FVector(Here.X, Here.Y, High + SpitHigh * 4.0 * Part * (1.0 - Part)), false, nullptr, ETeleportType::TeleportPhysics);
		if (Part < 1.f) { continue; }
		const FVector Landed = One.To;
		SetDown(One);
		Inside.RemoveAt(Index);                             // before the blow, which may end others and call back here
		Foe->Stagger(1.5f, false);
		Blow(Landed, GloamRegions::SpitReach, 0.6f, 1.2f, EGloamElement::Force, 260.f, true);
		if (Fx) { Fx->Cue(EGloamCue::SmashPot, Landed, 0.7f); Fx->Motes(EGloamMote::Dust, Landed + FVector(0.0, 0.0, 12.0), FVector::UpVector, 14, 240.f, 1.f, 1.3f); }
	}
}

// ---------------------------------------------------------------- Sour Spring

void AGloamRegionHazards::TickSour(FSpot& One, float DeltaTime)
{
	using namespace GloamRegionHazardsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (One.State == Waiting)
	{
		if (One.Clock < One.Rest) { return; }
		One.State = Acting;
		One.Clock = 0.f;
		One.Beat = GloamRegions::SourEvery;
		if (One.Pool) { One.Pool->SetVisibility(true, true); }
		if (Fx)
		{
			Fx->Cue(EGloamCue::Tonic, One.At, 0.5f);
			Fx->Motes(EGloamMote::Bubble, One.At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 14, 180.f, 0.6f, 1.2f, SourGreen);
		}
	}
	const float Size = GloamRegions::SourSize(One.Clock);
	if (Size <= 0.f)
	{
		One.State = Waiting;
		One.Clock = 0.f;
		One.Rest = GloamRegions::SourRests;
		if (One.Pool) { One.Pool->SetVisibility(false, true); }
		return;
	}
	if (One.Pool) { One.Pool->SetRelativeScale3D(FVector(Size / 50.0, Size / 50.0, 1.0)); }       // the disc is a metre wide
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f) { return; }
	One.Beat = GloamRegions::SourEvery;
	if (Fx)
	{
		const FVector Where = One.At + FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f).Vector() * (Size * FMath::Sqrt(Dice.FRand()));
		Fx->Motes(EGloamMote::Bubble, Where + FVector(0.0, 0.0, 6.0), FVector::UpVector, 4, 90.f, 0.5f, 1.1f, SourGreen);
		Fx->Motes(EGloamMote::Steam, Where + FVector(0.0, 0.0, 10.0), FVector::UpVector, 2, 70.f, 0.4f, 1.6f, FLinearColor(SourGreen.R, SourGreen.G, SourGreen.B, 0.4f));
	}
	TArray<AGloamCreature*> Struck;
	Blow(One.At, Size, GloamRegions::SourShare, GloamRegions::SourShare, EGloamElement::Force, 0.f, false, &Struck);
	UGloamRegionAir* Air = UGloamRegionAir::Get(this);
	for (AGloamCreature* Body : Struck) { if (Air && IsValid(Body) && Body->IsUp()) { Air->Sour(*Body, GloamRegions::SourSeconds); } }
}
