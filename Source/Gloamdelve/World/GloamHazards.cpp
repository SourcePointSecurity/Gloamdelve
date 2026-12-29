#include "GloamHazards.h"
#include "Rules/GloamAtlas.h"

#include "Rules/GloamConditions.h"
#include "GloamAssets.h"
#include "GloamBookWatch.h"
#include "GloamCreature.h"
#include "GloamDebris.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRegionHazards.h"
#include "GloamRootwell.h"
#include "GloamSaltStairLand.h"
#include "GloamFloorState.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Scene.h"
#include "Engine/StaticMesh.h"

namespace GloamHazardsLocal
{
	enum EState : uint8 { Waiting, Warning, Resting, Gone };

	constexpr float Awake = 2400.f;             // further from the hero than this nothing happens
	constexpr float CoilEvery = 4.f;
	constexpr float CoilReach = 260.f;
	constexpr float SnareReach = 80.f;
	constexpr float SnareRoot = 1.f;
	constexpr float SnareRest = 7.f;
	constexpr float VentEvery = 5.f;
	constexpr float VentReach = 150.f;
	constexpr float ShardReach = 210.f;
	constexpr float HandReach = 105.f;          // it feels a step this near
	constexpr float HandHurt = 140.f;
	constexpr float HandRoot = 1.1f;
	constexpr float HandRest = 6.f;
	constexpr float HandLow = 0.05f;            // what shows of it while it waits: a stain
	constexpr float IceEvery = 5.5f;
	constexpr float IceReach = 135.f;
	constexpr float IceFall = 0.24f;            // seconds the icicle is in the air, at the end of the warning
	constexpr float IceTop = 660.f;
	constexpr float IceLong = 200.f;
	constexpr float RiftReach = 150.f;
	constexpr float RiftStill = 1.2f;
	constexpr float RiftWarn = 0.9f;
	constexpr float RiftOpen = 1.4f;
	constexpr float RiftEvery = 6.f;

	float WarnReach(EGloamHazard Kind)
	{
		switch (Kind)
		{
		case EGloamHazard::Coil:    return CoilReach;
		case EGloamHazard::InkHand: return HandHurt;
		case EGloamHazard::Ice:     return IceReach;
		default:                    return VentReach;
		}
	}

	const TCHAR* MeshOf(EGloamHazard Kind)
	{
		switch (Kind)
		{
		case EGloamHazard::Snare:  return TEXT("SM_HazardSnare");
		case EGloamHazard::Vent:   return TEXT("SM_HazardVent");
		case EGloamHazard::Shards: return TEXT("SM_HazardShards");
		case EGloamHazard::Rift:   return TEXT("SM_HazardRift");
		case EGloamHazard::InkHand: return TEXT("SM_HazardInkHand");
		case EGloamHazard::Ice:    return TEXT("SM_HazardIce");
		default:                   return TEXT("SM_HazardCoil");
		}
	}
}

AGloamHazards::AGloamHazards()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	RiftSeat = CreateDefaultSubobject<USceneComponent>(TEXT("RiftSeat"));
	RiftSeat->SetupAttachment(Base);
	RiftBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RiftBody"));
	RiftBody->SetupAttachment(RiftSeat);
	RiftBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RiftBody->SetCanEverAffectNavigation(false);
	RiftBody->SetVisibility(false);
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Base);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(800.f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

EGloamHazard AGloamHazards::KindFor(EGloamBiome Biome, const FGloamFloorInfo& Info)
{
	using H = EGloamHazard;
	using B = EGloamBiome;
	// Neither kind blocks a cell. Coils still belong exclusively to the Halls, where navigation reserves space for them.
	// A returning party sees the same trap plan. The middle floors can switch early or late on the way to the second hazard.
	const int32 Position = FMath::Max(0, Info.Floor - 1) % GloamConst::BossEvery;
	const bool bOther = Position >= GloamConst::BossEvery - 2 || (Position > 0 && (HashCombine(static_cast<uint32>(Info.Seed), 0xC3C2AA91u) & 1u) != 0u);
	if (GloamAtlas::IsDeep(Biome) && Biome == Info.Biome)
	{
		// A pressure valve must always have a functioning vent to shut off.
		const GloamConditions::FRow* Row = GloamConditions::Find(Info.Way.Condition);
		if (Row && Row->Rule == GloamConditions::ERule::Overpressure) { return H::Vent; }
	}
	switch (Biome)
	{
	case B::AshQuay:       return bOther ? H::InkHand : H::Vent;
	case B::PearlCourt:    return bOther ? H::Rift : H::Shards;
	case B::BlackOrchard:  return bOther ? H::InkHand : H::Snare;
	case B::WhiteFerry:    return bOther ? H::Shards : H::Ice;
	case B::BrassAbbey:    return bOther ? H::Vent : H::Rift;
	case B::MoonMarket:    return bOther ? H::Shards : H::InkHand;
	case B::CoralGrave:    return bOther ? H::Snare : H::Shards;
	case B::StormLoom:     return bOther ? H::Ice : H::Vent;
	case B::PaleLibrary:   return bOther ? H::Ice : H::InkHand;
	case B::Hive:          return bOther ? H::Vent : H::Snare;
	case B::StarPrison:    return bOther ? H::Shards : H::Rift;
	case B::EmberMill:     return bOther ? H::InkHand : H::Vent;
	case B::LanternFen:    return bOther ? H::InkHand : H::Snare;
	case B::BoneFlats:     return bOther ? H::Vent : H::Shards;
	case B::EchoWells:     return bOther ? H::Snare : H::Rift;
	case B::NeedleSea:     return bOther ? H::Shards : H::Ice;
	case B::TarWharf:      return bOther ? H::Vent : H::InkHand;
	case B::TideClock:     return bOther ? H::Ice : H::Rift;
	case B::LastLight:     return bOther ? H::Rift : H::Shards;
	case B::SableDelta:    return bOther ? H::Snare : H::InkHand;
	case B::OpalMine:      return bOther ? H::Vent : H::Shards;
	case B::CrowsNest:     return bOther ? H::InkHand : H::Rift;
	case B::VerdantEngine: return bOther ? H::Vent : H::Snare;
	case B::RimeTemple:    return bOther ? H::InkHand : H::Ice;
	case B::SunkenThrone:  return bOther ? H::Shards : H::Rift;
	case B::WhaleRoad:     return bOther ? H::Shards : H::Rift;
	case B::CopperMarsh:   return bOther ? H::Vent : H::Snare;
	case B::MirrorDock:    return bOther ? H::Ice : H::Shards;
	case B::KilnBay:       return bOther ? H::Shards : H::Vent;
	case B::PoppyBanks:    return bOther ? H::InkHand : H::Snare;
	case B::CompassCourt:  return bOther ? H::Vent : H::Rift;
	case B::MothBelfry:    return bOther ? H::Rift : H::Shards;
	case B::CandleDrift:   return bOther ? H::InkHand : H::Vent;
	case B::JettyNine:     return bOther ? H::Snare : H::Vent;
	case B::EelRun:        return bOther ? H::Ice : H::Rift;
	case B::LilySteps:     return bOther ? H::Ice : H::Snare;
	case B::Sundial:       return bOther ? H::Vent : H::Shards;
	case B::MarbleBaths:   return bOther ? H::Vent : H::Ice;
	case B::GullRookery:   return bOther ? H::Shards : H::Snare;
	case B::Fumarole:      return bOther ? H::Rift : H::Vent;
	case B::SpindleWood:   return bOther ? H::Rift : H::Snare;
	case B::RubyFissure:   return bOther ? H::Vent : H::Shards;
	case B::PaperFleet:    return bOther ? H::Shards : H::InkHand;
	case B::Cistern:       return bOther ? H::Snare : H::Ice;
	case B::CoralKilns:    return bOther ? H::Vent : H::Shards;
	case B::ReefHunt:      return bOther ? H::InkHand : H::Snare;
	case B::WindFarm:      return bOther ? H::Snare : H::Rift;
	case B::UrchinBed:     return bOther ? H::Snare : H::Shards;
	case B::AmberWake:     return bOther ? H::Vent : H::Snare;
	case B::ChalkMaze:     return bOther ? H::Shards : H::InkHand;
	case B::MoonPool:      return bOther ? H::Ice : H::Rift;
	case B::PumiceReach:   return bOther ? H::Ice : H::Vent;
	case B::DyeWorks:      return bOther ? H::Snare : H::InkHand;
	case B::SwordGarden:   return bOther ? H::Snare : H::Shards;
	case B::Icebreaker:    return bOther ? H::Shards : H::Ice;
	case B::ConchHall:     return bOther ? H::InkHand : H::Rift;
	case B::SharkTeeth:    return bOther ? H::Shards : H::Snare;
	case B::OysterBanks:   return bOther ? H::Ice : H::Snare;
	case B::ThunderHead:   return bOther ? H::Vent : H::Rift;
	case B::GlassComet:    return bOther ? H::Rift : H::Shards;
	case B::WorldAnchor:   return bOther ? H::InkHand : H::Rift;
	case B::KelpGardens:
	case B::Rootwell:     return H::Snare;
	case B::BoilerDeeps:  return H::Vent;
	case B::GlassReef:
	case B::Salt:         return H::Shards;
	case B::StarVault:    return H::Rift;
	case B::InkArchive:   return H::InkHand;
	case B::FrostedPumps: return H::Ice;
	default:              return H::Coil;
	}
}

void AGloamHazards::Fill(AGloamGameMode* InMode, FGloamFlowGrid& Flow, const TArray<FVector>& Spots, EGloamBiome Biome)
{
	Mode = InMode;
	if (AGloamRootwell::Take(InMode, Spots, Biome)) { return; }        // root loops and tap roots
	if (AGloamSaltStair::Take(InMode, Spots, Biome)) { return; }        // booms on masts
	if (AGloamRegionHazards::Take(InMode, Spots, Biome)) { return; }
	Kind = KindFor(Biome, InMode->GetFloorInfo());
	UGloamAssets* Assets = UGloamAssets::Get(this);
	if (!Assets) { return; }
	if (Kind == EGloamHazard::Rift) { Assets->Dress(RiftBody, GloamHazardsLocal::MeshOf(Kind)); return; }

	if (!Sheet) { Sheet = MakeSheet(GloamHazardsLocal::MeshOf(Kind), SheetFix); }
	if (!Icicles && Kind == EGloamHazard::Ice) { Icicles = MakeSheet(TEXT("SM_HazardIcicle"), IcicleFix); }
	for (const FVector& Spot : Spots)
	{
		FHazard& One = List.AddDefaulted_GetRef();
		One.At = Spot;
		// Out of step with each other, so that a way through can always be timed.
		One.Rest = FMath::FRandRange(1.f, GloamHazardsLocal::VentEvery);
		if (Sheet) { Sheet->AddInstances({ SheetFix * FTransform(FRotator(0.f, List.Num() * 137.f, 0.f), Spot) }, false, true, false); }
		if (Kind == EGloamHazard::InkHand) { Show(List.Num() - 1, GloamHazardsLocal::HandLow); }
		if (Icicles)
		{
			Icicles->AddInstances({ IcicleFix * FTransform(FRotator::ZeroRotator, Spot) }, false, true, false);
			HangIcicle(List.Num() - 1, GloamHazardsLocal::IceTop);
		}
		if (Kind == EGloamHazard::Coil)
		{
			UBoxComponent* Block = NewObject<UBoxComponent>(this);
			Block->SetupAttachment(Base);
			Block->SetRelativeLocation(Spot + FVector(0.0, 0.0, 75.0));
			Block->SetBoxExtent(FVector(44.0, 44.0, 75.0), false);
			Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
			Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Block->SetGenerateOverlapEvents(false);
			Block->SetCanEverAffectNavigation(true);
			Block->RegisterComponent();
			Flow.AddDisc(Spot, 50.f);
		}
	}
}

UInstancedStaticMeshComponent* AGloamHazards::MakeSheet(FName Mesh, FTransform& OutFix)
{
	UGloamAssets* Assets = UGloamAssets::Get(this);
	const FGloamMesh Found = Assets ? Assets->Find(Mesh) : FGloamMesh();
	OutFix = Found.Fix;
	if (!Found.Mesh) { return nullptr; }
	UInstancedStaticMeshComponent* Made = NewObject<UInstancedStaticMeshComponent>(this);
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

void AGloamHazards::HangIcicle(int32 Index, float Top)
{
	if (!Icicles || !List.IsValidIndex(Index)) { return; }
	const FTransform Where(FRotator(0.f, Index * 71.f, 0.f), List[Index].At + FVector(0.0, 0.0, FMath::Max(0.f, Top)), Top < 0.f ? FVector::ZeroVector : FVector::OneVector);
	Icicles->UpdateInstanceTransform(Index, IcicleFix * Where, true, false, true);
}

FVector AGloamHazards::NearestTo(const FVector& At) const
{
	FVector Best = At;
	const AGloamRegionHazards* Others = AGloamRegionHazards::Find(this);
	if (Others && Others->FindNear(EGloamRegionHazard::Count, At, Best)) { return Best; }
	double BestFar = TNumericLimits<double>::Max();
	for (const FHazard& One : List)
	{
		const double Far = FVector::DistSquared2D(One.At, At);
		if (Far < BestFar) { BestFar = Far; Best = One.At; }
	}
	return Best;
}

float AGloamHazards::WarnSeconds() const
{
	const float Longer = GloamState::HazardWarn(this);      // whoever wades needs more time to get out
	switch (Kind)
	{
	case EGloamHazard::Snare:  return 0.35f * Longer;
	case EGloamHazard::Shards: return 0.55f * Longer;
	case EGloamHazard::Coil:   return 0.9f * Longer;
	case EGloamHazard::InkHand: return 0.6f * Longer;
	default:                   return Longer;
	}
}

void AGloamHazards::Show(int32 Index, float Height)
{
	if (!Sheet) { return; }
	const FVector Scale = Height > 0.f ? FVector(1.0, 1.0, Height) : FVector::ZeroVector;
	Sheet->UpdateInstanceTransform(Index, SheetFix * FTransform(FRotator(0.f, (Index + 1) * 137.f, 0.f), List[Index].At, Scale), true, false, true);
}

bool AGloamHazards::IsTrodden(const FVector& At, float Radius) const
{
	for (const TWeakObjectPtr<AGloamCreature>& Friend : AGloamCreature::HeroSide(GetWorld()))
	{
		const AGloamCreature* Body = Friend.Get();
		if (Body && Body->IsUp() && FVector::DistSquared2D(Body->GetActorLocation(), At) < FMath::Square(Radius)) { return true; }
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBuried() && !Foe->IsBoss() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Radius)) { return true; }
	}
	return false;
}

// Foes have far more health than the hero deals with, so the same blow counts for more on them.
void AGloamHazards::HurtAll(const FVector& At, float Radius, float Share, EGloamElement Element, float Push, TArray<AGloamCreature*>* OutStruck)
{
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	FGloamHit Hit;
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.Amount = 9.f * Share * GloamRules::FoeDamageScale(Floor);
	TArray<AGloamCreature*> Struck = AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Hero, nullptr);
	Hit.Amount = 22.f * Share * GloamRules::FoeHealthScale(Floor) * GloamBook::PlaceStrength(this, Kind);
	Hit.bStagger = true;
	const TArray<AGloamCreature*> Foes = AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Foe, nullptr);
	GloamBook::HazardStruck(this, Kind, Foes.Num());
	Struck.Append(Foes);
	if (OutStruck) { *OutStruck = MoveTemp(Struck); }
}

bool AGloamHazards::StopNear(const FVector& At, float Radius)
{
	bool bAny = false;
	for (FHazard& One : List)
	{
		const bool bRests = One.State == GloamHazardsLocal::Waiting || One.State == GloamHazardsLocal::Resting;
		if (!bRests || FVector::DistSquared2D(One.At, At) > FMath::Square(Radius)) { continue; }
		One.State = GloamHazardsLocal::Gone;
		bAny = true;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Spark, One.At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 8, 120.f, 0.7f, 0.7f); }
	}
	return bAny;
}

void AGloamHazards::Disturb(const FVector& At, float Radius)
{
	if (AGloamHazards* Others = Beside.Get()) { Others->Disturb(At, Radius); }
	if (Kind != EGloamHazard::Shards) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	for (FHazard& One : List)
	{
		if (One.State != GloamHazardsLocal::Waiting || FVector::DistSquared2D(One.At, At) > FMath::Square(Radius)) { continue; }
		// Never at once: the short fuse is the warning, and it keeps a chain of them from running in one frame.
		One.State = GloamHazardsLocal::Warning;
		One.Clock = 0.f;
		if (Fx)
		{
			One.Warning = Fx->WarnCircle(One.At, GloamHazardsLocal::ShardReach, WarnSeconds());
			Fx->Cue(EGloamCue::HazardWarn, One.At, 1.3f);
		}
	}
}

void AGloamHazards::Strike(FHazard& One)
{
	using namespace GloamHazardsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector At = One.At;                  // One may move in memory while things break
	const EGloamHazard What = Kind;
	FLinearColor Shine = FLinearColor::White;
	switch (What)
	{
	case EGloamHazard::Coil:
	{
		One.State = Waiting;
		One.Clock = 0.f;
		One.Rest = CoilEvery - WarnSeconds();
		const FVector Tip = At + FVector(0.0, 0.0, 152.0);
		TArray<AGloamCreature*> Struck;
		HurtAll(At, CoilReach, 1.3f, EGloamElement::Volt, 0.f, &Struck);
		Shine = GloamElementColour(EGloamElement::Volt);
		if (Fx)
		{
			int32 Arcs = 0;
			for (const AGloamCreature* Body : Struck)
			{
				if (IsValid(Body) && Arcs++ < 4) { Fx->Beam(Tip, Body->GetActorLocation(), 9.f, 0.22f, EGloamElement::Volt); }
			}
			// Without a victim it earths itself, so that the reach can still be seen.
			for (int32 Index = Arcs; Index < 3; ++Index)
			{
				const FVector Way = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
				Fx->Beam(Tip, At + Way * FMath::FRandRange(120.f, CoilReach - 20.f) + FVector(0.0, 0.0, 6.0), 6.f, 0.18f, EGloamElement::Volt);
			}
			Fx->Motes(EGloamMote::Spark, Tip, FVector::UpVector, 18, 340.f, 0.9f, 1.f, Shine);
			Fx->Cue(EGloamCue::HazardHit, At, 1.2f);
		}
		break;
	}
	case EGloamHazard::Vent:
		One.State = Waiting;
		One.Clock = 0.f;
		One.Rest = VentEvery - WarnSeconds();
		HurtAll(At, VentReach, 1.5f, EGloamElement::Ember, 260.f);
		Shine = GloamElementColour(EGloamElement::Ember);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 46, 780.f, 0.16f, 2.2f);
			Fx->Motes(EGloamMote::Ember, At + FVector(0.0, 0.0, 14.0), FVector::UpVector, 30, 620.f, 0.3f);
			Fx->Cue(EGloamCue::HazardHit, At, 0.8f);
		}
		break;
	case EGloamHazard::Snare:
	{
		One.State = Resting;
		One.Clock = 0.f;
		One.Rest = SnareRest;
		TArray<AGloamCreature*> Struck;
		HurtAll(At, SnareReach + 25.f, 0.45f, EGloamElement::Brine, 0.f, &Struck);
		for (AGloamCreature* Body : Struck) { if (IsValid(Body) && Body->IsUp()) { Body->Root(SnareRoot); } }
		Shine = FLinearColor(0.1f, 0.9f, 0.4f);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Leaf, At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 18, 230.f, 0.7f, 1.2f, FLinearColor(0.12f, 0.5f, 0.3f));
			Fx->Cue(EGloamCue::SnareSnap, At, 0.8f);
		}
		break;
	}
	case EGloamHazard::InkHand:
	{
		One.State = Resting;
		One.Clock = 0.f;
		One.Rest = HandRest;
		TArray<AGloamCreature*> Struck;
		HurtAll(At, HandHurt, 0.9f, EGloamElement::Force, 0.f, &Struck);
		for (AGloamCreature* Body : Struck) { if (IsValid(Body) && Body->IsUp()) { Body->Root(HandRoot); } }
		Shine = FLinearColor(0.45f, 0.25f, 0.9f);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 10.0), FVector::UpVector, 34, 460.f, 0.4f, 1.5f, FLinearColor(0.03f, 0.02f, 0.07f));
			Fx->Motes(EGloamMote::Page, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 8, 260.f, 0.8f, 1.1f);
			Fx->Cue(EGloamCue::HazardHit, At, 0.7f);
		}
		break;
	}
	case EGloamHazard::Ice:
		One.State = Resting;
		One.Clock = 0.f;
		One.Rest = IceEvery * FMath::FRandRange(0.8f, 1.2f);
		HurtAll(At, IceReach, 1.4f, EGloamElement::Brine, 120.f);         // brine chills by itself
		Shine = FLinearColor(0.55f, 0.85f, 1.f);
		if (Fx)
		{
			Fx->Motes(EGloamMote::Frost, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 26, 380.f, 0.9f, 1.4f);
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 20, 460.f, 0.8f, 1.2f, FLinearColor(0.75f, 0.92f, 1.f));
			Fx->Cue(EGloamCue::IceCrack, At);
		}
		break;
	case EGloamHazard::Shards:
		One.State = Gone;
		HurtAll(At, ShardReach, 1.6f, EGloamElement::Force, 420.f);
		Shine = FLinearColor(0.7f, 0.5f, 1.f);
		if (Fx)
		{
			Fx->Burst(At + FVector(0.0, 0.0, 40.0), ShardReach, EGloamElement::Volt, 0.7f);
			Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 40, 620.f, 0.9f, 1.4f, Shine);
			Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 24, 480.f, 0.9f, 1.3f, FLinearColor(0.8f, 0.7f, 1.f));
			Fx->Cue(EGloamCue::SmashGlass, At, 0.75f);
		}
		break;
	default:
		break;
	}
	Flash->SetRelativeLocation(At + FVector(0.0, 0.0, 130.0));
	Flash->SetLightColor(Shine);
	Flash->SetVisibility(true);
	FlashLeft = 0.3f;
	if (What == EGloamHazard::Shards) { Disturb(At, 420.f); }
}

void AGloamHazards::TickOne(int32 Index, float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamHazardsLocal;
	FHazard& One = List[Index];
	if (One.State == Gone) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (One.State == Waiting && FVector::DistSquared2D(One.At, Hero->GetActorLocation()) > FMath::Square(Awake)) { return; }
	One.Clock += One.State == Waiting ? DeltaTime * GloamState::HazardClock(this) : DeltaTime;      // only the rest is shorter, never the warning

	if (One.State == Waiting)
	{
		bool bStart = false;
		if (Kind == EGloamHazard::Coil || Kind == EGloamHazard::Vent || Kind == EGloamHazard::Ice) { bStart = One.Clock >= One.Rest; }
		else if (Kind == EGloamHazard::Snare) { bStart = LookLeft <= 0.f && IsTrodden(One.At, SnareReach); }
		else if (Kind == EGloamHazard::InkHand) { bStart = LookLeft <= 0.f && IsTrodden(One.At, HandReach); }
		if (!bStart) { return; }
		One.State = Warning;
		One.Clock = 0.f;
		if (!Fx) { return; }
		const bool bNear = FVector::DistSquared2D(One.At, Hero->GetActorLocation()) < FMath::Square(1300.0);
		if (Kind != EGloamHazard::Snare) { One.Warning = Fx->WarnCircle(One.At, WarnReach(Kind), WarnSeconds()); }
		if (Kind == EGloamHazard::InkHand) { Fx->Motes(EGloamMote::Bubble, One.At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 110.f, 0.8f, 1.2f, FLinearColor(0.06f, 0.04f, 0.12f)); }
		if (Kind == EGloamHazard::Ice) { Fx->Motes(EGloamMote::Frost, One.At + FVector(0.0, 0.0, IceTop - IceLong), FVector::DownVector, 8, 160.f, 0.3f); }
		if (Kind == EGloamHazard::Vent) { Fx->Motes(EGloamMote::Steam, One.At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 10, 150.f, 0.25f, 1.1f); }
		if (Kind == EGloamHazard::Coil) { Fx->Motes(EGloamMote::Spark, One.At + FVector(0.0, 0.0, 150.0), FVector::UpVector, 6, 120.f, 0.9f, 0.7f, GloamElementColour(EGloamElement::Volt)); }
		if (bNear) { Fx->Cue(EGloamCue::HazardWarn, One.At); }
	}
	else if (One.State == Warning)
	{
		if (Kind == EGloamHazard::Ice)
		{
			// It shivers, then it comes down.
			const float Left = WarnSeconds() - One.Clock;
			const float Fallen = FMath::Square(FMath::Clamp(1.f - Left / IceFall, 0.f, 1.f));
			HangIcicle(Index, FMath::Lerp(IceTop, IceLong, Fallen) + (Fallen > 0.f ? 0.f : FMath::Sin(One.Clock * 70.f) * 5.f));
		}
		if (One.Clock < WarnSeconds()) { return; }
		Strike(One);
		if (Kind == EGloamHazard::Ice)
		{
			GloamDebris::Shatter(this, TEXT("SM_HazardIcicle"), FTransform(FRotator(0.f, Index * 71.f, 0.f), One.At + FVector(0.0, 0.0, IceLong)), FVector::UpVector, 0.8f);
			HangIcicle(Index, -1.f);
		}
		if (Kind == EGloamHazard::InkHand) { Show(Index, 1.f); }
		if (Kind == EGloamHazard::Shards) { Show(Index, 0.f); }
		if (Kind == EGloamHazard::Snare) { Show(Index, 3.2f); }         // the fronds close upward
	}
	else if (One.State == Resting)
	{
		if (Kind == EGloamHazard::Snare && One.Clock - DeltaTime < SnareRoot && One.Clock >= SnareRoot) { Show(Index, 0.35f); }
		if (Kind == EGloamHazard::InkHand)
		{
			// Holds on, then goes down again. A tick at a time, but only for this one second.
			const float Age = One.Clock - HandRoot;
			if (Age > 0.f && Age - DeltaTime < 0.6f) { Show(Index, FMath::Lerp(1.f, HandLow, FMath::Clamp(Age / 0.6f, 0.f, 1.f))); }
			if (One.Clock >= One.Rest) { One.State = Waiting; One.Clock = 0.f; }
			return;
		}
		if (Kind == EGloamHazard::Ice)
		{
			if (One.Clock >= One.Rest) { One.State = Waiting; One.Clock = 0.f; One.Rest = 1.2f; HangIcicle(Index, IceTop); }
			return;
		}
		if (One.Clock >= One.Rest) { One.State = Waiting; One.Clock = 0.f; Show(Index, 1.f); }
	}
}

void AGloamHazards::TickRift(float DeltaTime, const AGloamWizard* Hero)
{
	using namespace GloamHazardsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	RiftRest = FMath::Max(0.f, RiftRest - DeltaTime * GloamState::HazardClock(this));
	if (RiftClock >= 0.f)
	{
		RiftClock += DeltaTime;
		if (!bRiftStruck && RiftClock >= RiftWarn)
		{
			bRiftStruck = true;
			RiftBody->SetVisibility(true);
			HurtAll(RiftAt, RiftReach, 1.7f, EGloamElement::Force, -240.f);
			Flash->SetRelativeLocation(RiftAt + FVector(0.0, 0.0, 90.0));
			Flash->SetLightColor(FLinearColor(0.4f, 0.6f, 1.f));
			Flash->SetVisibility(true);
			FlashLeft = 0.4f;
			if (Fx)
			{
				Fx->Motes(EGloamMote::Star, RiftAt + FVector(0.0, 0.0, 10.0), FVector::UpVector, 40, 420.f, 0.5f, 1.3f);
				Fx->Cue(EGloamCue::HazardHit, RiftAt, 0.6f);
			}
		}
		if (bRiftStruck)
		{
			const float Age = RiftClock - RiftWarn;
			const float Size = FMath::Clamp(FMath::Min(Age / 0.12f, (RiftOpen - Age) / 0.3f), 0.01f, 1.f) * RiftReach / 100.f;
			RiftSeat->SetRelativeTransform(FTransform(FRotator(0.f, Age * 90.f, 0.f), RiftAt + FVector(0.0, 0.0, 1.0), FVector(Size, Size, 1.0)));
			if (Age >= RiftOpen)
			{
				RiftBody->SetVisibility(false);
				RiftClock = -1.f;
				RiftRest = RiftEvery;
			}
		}
		return;
	}

	// Only in a fight. Reading a tooltip or opening a crate must not be punished.
	const UGloamUi* Ui = UGloamUi::Get(this);
	const FVector Here(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const bool bSafe = !Hero->IsUp() || RiftRest > 0.f || Mode->GetDanger() < 0.05f || (Ui && Ui->GetScreen() != EGloamScreen::None)
		|| FVector::DistSquared2D(Here, Info.CellToWorld(Info.Start)) < FMath::Square(800.0) || (Home.Num() > 0 && !Home.Contains(Info.WorldToCell(Here)));
	if (bSafe || FVector::DistSquared2D(Here, StoodAt) > FMath::Square(45.0)) { StoodAt = Here; StoodFor = 0.f; return; }
	StoodFor += DeltaTime;
	if (StoodFor < RiftStill) { return; }
	StoodFor = 0.f;
	RiftAt = Here;
	RiftClock = 0.f;
	bRiftStruck = false;
	if (Fx)
	{
		Fx->WarnCircle(RiftAt, RiftReach, RiftWarn);
		Fx->Cue(EGloamCue::HazardWarn, RiftAt, 0.7f);
	}
}

void AGloamHazards::BendAir(float DeltaTime, const AGloamWizard* Hero)
{
	HazeClock -= DeltaTime;
	if (Kind != EGloamHazard::Vent || HazeClock > 0.f) { return; }
	HazeClock = 2.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	for (const FHazard& One : List)
	{
		if (FVector::DistSquared2D(One.At, Hero->GetActorLocation()) < FMath::Square(1500.0)) { Fx->Haze(One.At + FVector(0.0, 0.0, 80.0), 160.f, 3.f); }
	}
}

void AGloamHazards::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (FlashLeft > 0.f)
	{
		FlashLeft -= DeltaTime;
		Flash->SetIntensity(90.f * FMath::Clamp(FlashLeft / 0.3f, 0.f, 1.f));
		if (FlashLeft <= 0.f) { Flash->SetVisibility(false); }
	}
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	LookLeft -= DeltaTime;
	for (int32 Index = 0; Index < List.Num(); ++Index) { TickOne(Index, DeltaTime, Hero); }
	if (LookLeft <= 0.f) { LookLeft = 0.08f; }
	if (Kind == EGloamHazard::Rift) { TickRift(DeltaTime, Hero); }
	BendAir(DeltaTime, Hero);
}
