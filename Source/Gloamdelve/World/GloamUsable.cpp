#include "GloamUsable.h"
#include "World/GloamWaystations.h"

#include "GloamAssets.h"
#include "GloamTell.h"
#include "GloamWizard.h"
#include "Rules/GloamFast.h"
#include "Rules/GloamHdProps.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/Scene.h"

#define LOCTEXT_NAMESPACE "GloamUsable"

namespace GloamUsableLocal
{
	struct FShape
	{
		FName Mesh;
		FVector Size = FVector::ZeroVector;     // blocking box; zero means it can be walked through
		float LightHeight = 120.f;
	};

	FShape ShapeOf(EGloamUsable Kind)
	{
		if (const auto* Tool = GloamWaystations::Find(Kind)) { return { Tool->Mesh, FVector::ZeroVector, 135.f }; }
		switch (Kind)
		{
		case EGloamUsable::Hatch:         return { TEXT("SM_DescentHatch"), FVector::ZeroVector, 130.f };
		case EGloamUsable::SeaChest:      return { TEXT("SM_SeaChest"), FVector(80.f, 120.f, 83.f), 120.f };
		case EGloamUsable::UnwoundClock:  return { TEXT("SM_UnwoundClock"), FVector(100.f, 160.f, 300.f), 220.f };
		case EGloamUsable::SealedCabinet: return { TEXT("SM_SealedCabinet"), FVector(90.f, 140.f, 230.f), 180.f };
		case EGloamUsable::VigilLamp:     return { TEXT("SM_VigilLamp"), FVector(90.f, 90.f, 200.f), 230.f };
		case EGloamUsable::TinkersBench:  return { TEXT("SM_TinkersBench"), FVector(110.f, 220.f, 120.f), 190.f };
		case EGloamUsable::MurkyFont:     return { TEXT("SM_MurkyFont"), FVector(150.f, 150.f, 110.f), 160.f };
		case EGloamUsable::Shrine:        return { TEXT("SM_Shrine"), FVector(120.f, 120.f, 210.f), 190.f };
		case EGloamUsable::TraderBarge:   return { TEXT("SM_TraderBarge"), FVector(170.f, 310.f, 200.f), 230.f };
		case EGloamUsable::BeastNest:     return { TEXT("SM_BeastNest"), FVector(190.f, 190.f, 130.f), 150.f };
		case EGloamUsable::WispLantern:   return { TEXT("SM_WispLantern"), FVector::ZeroVector, 0.f };
		case EGloamUsable::VaultLever:    return { TEXT("SM_BrokenDial"), FVector(130.f, 130.f, 60.f), 150.f };
		case EGloamUsable::Lever:         return { TEXT("SM_Lever"), FVector(46.f, 46.f, 120.f), 130.f };
		case EGloamUsable::Valve:         return { TEXT("SM_Lever"), FVector(46.f, 60.f, 120.f), 130.f };
		case EGloamUsable::Fountain:      return { TEXT("SM_Fountain"), FVector(320.f, 320.f, 240.f), 190.f };
		case EGloamUsable::Organ:         return { TEXT("SM_OrganPipes"), FVector(90.f, 340.f, 340.f), 160.f };
		case EGloamUsable::Globe:         return { TEXT("SM_GlobeStand"), FVector(170.f, 170.f, 240.f), 190.f };
		case EGloamUsable::ChoirBell:     return { TEXT("SM_ChoirBell"), FVector(110.f, 110.f, 260.f), 200.f };
		case EGloamUsable::SmugglerCart:  return { TEXT("SM_SmugglerCart"), FVector::ZeroVector, 190.f };       // it moves, so it must not block
		case EGloamUsable::TallMirror:    return { TEXT("SM_TallMirror"), FVector(40.f, 170.f, 280.f), 170.f };
		case EGloamUsable::ChartMark:     return { TEXT("SM_ChartMark"), FVector(70.f, 70.f, 150.f), 170.f };
		case EGloamUsable::HomeBell:      return { TEXT("SM_ChoirBell"), FVector(110.f, 110.f, 260.f), 200.f };
		case EGloamUsable::MooringBell:   return { TEXT("SM_Moor_Bell"), FVector(270.f, 270.f, 360.f), 240.f };
		case EGloamUsable::Stash:         return { TEXT("SM_Moor_StashChest"), FVector(110.f, 180.f, 100.f), 140.f };
		default:                          return { NAME_None, FVector::ZeroVector, 60.f };
		}
	}

	FText VerbOf(EGloamUsable Kind)
	{
		if (const auto* Tool = GloamWaystations::Find(Kind)) { return Tool->Verb; }
		switch (Kind)
		{
		case EGloamUsable::Hatch:         return LOCTEXT("VerbHatch", "Descend");
		case EGloamUsable::SeaChest:      return LOCTEXT("VerbChest", "Open the chest");
		case EGloamUsable::UnwoundClock:  return LOCTEXT("VerbClock", "Wind the clock");
		case EGloamUsable::SealedCabinet: return LOCTEXT("VerbCabinet", "Break the seal");
		case EGloamUsable::VigilLamp:     return LOCTEXT("VerbLamp", "Light the lamp");
		case EGloamUsable::TinkersBench:  return LOCTEXT("VerbBench", "Work at the bench");
		case EGloamUsable::MurkyFont:     return LOCTEXT("VerbFont", "Drink");
		case EGloamUsable::Shrine:        return LOCTEXT("VerbShrine", "Touch the shrine");
		case EGloamUsable::TraderBarge:   return LOCTEXT("VerbTrader", "Trade");
		case EGloamUsable::BeastNest:     return LOCTEXT("VerbNest", "Strike the nest");
		case EGloamUsable::VaultLever:    return LOCTEXT("VerbLever", "Pull the lever");
		case EGloamUsable::Lever:         return LOCTEXT("VerbPull", "Pull the lever");
		case EGloamUsable::Valve:         return LOCTEXT("VerbValve", "Open the valve");
		case EGloamUsable::Fountain:      return LOCTEXT("VerbFountain", "Drink");
		case EGloamUsable::Organ:         return LOCTEXT("VerbOrgan", "Play one chord");
		case EGloamUsable::Globe:         return LOCTEXT("VerbGlobe", "Turn the globe");
		case EGloamUsable::ChoirBell:     return LOCTEXT("VerbChoir", "Ring the bell");
		case EGloamUsable::SmugglerCart:  return LOCTEXT("VerbCart", "Take the job");
		case EGloamUsable::TallMirror:    return LOCTEXT("VerbMirror", "Look closer");
		case EGloamUsable::ChartMark:     return LOCTEXT("VerbMark", "Copy the mark");
		case EGloamUsable::HomeBell:      return LOCTEXT("VerbHome", "Go to the Mooring");
		case EGloamUsable::MooringBell:   return LOCTEXT("VerbBell", "Ride the bell down");
		case EGloamUsable::Stash:         return LOCTEXT("VerbStash", "Open the stash");
		case EGloamUsable::Folk:          return LOCTEXT("VerbTalk", "Talk");
		default:                          return LOCTEXT("VerbTake", "Take");
		}
	}
}

AGloamUsable::AGloamUsable()
{
	PrimaryActorTick.bCanEverTick = true;

	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	BodySeat = CreateDefaultSubobject<USceneComponent>(TEXT("BodySeat"));
	BodySeat->SetupAttachment(Base);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(BodySeat);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
	Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
	Hinge->SetupAttachment(Base);
	HingeSeat = CreateDefaultSubobject<USceneComponent>(TEXT("HingeSeat"));
	HingeSeat->SetupAttachment(Hinge);
	Extra = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Extra"));
	Extra->SetupAttachment(HingeSeat);
	Extra->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Extra->SetCanEverAffectNavigation(false);

	Block = CreateDefaultSubobject<UBoxComponent>(TEXT("Block"));
	Block->SetupAttachment(Base);
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Block->SetCanEverAffectNavigation(false);
	Block->SetGenerateOverlapEvents(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Base);
	Glow->SetMobility(EComponentMobility::Movable);
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(0.f);
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);
}

void AGloamUsable::Configure(EGloamUsable InKind)
{
	Kind = InKind;
	Verb = GloamUsableLocal::VerbOf(Kind);
	const GloamUsableLocal::FShape Shape = GloamUsableLocal::ShapeOf(Kind);
	if (!Shape.Mesh.IsNone()) { DressBody(Shape.Mesh); }
	Glow->SetRelativeLocation(FVector(0.f, 0.f, Shape.LightHeight));

	if (!Shape.Size.IsZero())
	{
		Block->SetBoxExtent(Shape.Size * 0.5, false);
		Block->SetRelativeLocation(FVector(0.0, 0.0, Shape.Size.Z * 0.5));
		Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Block->SetCanEverAffectNavigation(true);
		// Never wider than a body can really get, or the grid would call a reachable place closed.
		BlockRadius = FMath::Min(FVector2D(Shape.Size.X, Shape.Size.Y).Size() * 0.5, FMath::Min(Shape.Size.X, Shape.Size.Y) * 0.5 + 30.0);
		Reach = 130.f + BlockRadius;
	}

	if (Kind == EGloamUsable::Hatch) { Reach = 260.f; }
	else if (Kind == EGloamUsable::SeaChest) { DressExtra(TEXT("SM_SeaChestLid"), FVector(-40.f, 0.f, 55.f), FVector(40.f, 0.f, 0.f)); }
	else if (Kind == EGloamUsable::UnwoundClock) { DressExtra(TEXT("SM_HeldBrassRod"), FVector(54.f, 0.f, 215.f), FVector(0.f, 0.f, 32.f)); }
	else if (Kind == EGloamUsable::VaultLever) { DressExtra(TEXT("SM_HeldBrassRod"), FVector(0.f, 0.f, 50.f), FVector(0.f, 0.f, 40.f), FRotator::ZeroRotator, FVector(1.3f)); }
	else if (Kind == EGloamUsable::Lever) { DressExtra(TEXT("SM_LeverArm"), FVector(0.f, 0.f, 78.f), FVector::ZeroVector); }
	else if (Kind == EGloamUsable::Valve) { DressExtra(TEXT("SM_ValveWheel"), FVector(34.f, 0.f, 96.f), FVector::ZeroVector); }
	else if (Kind == EGloamUsable::SmugglerCart) { Reach = 260.f; }
	else if (Kind == EGloamUsable::Folk) { Reach = 250.f; }
	else if (Kind == EGloamUsable::TraderBarge)
	{
		// The trader stands beside the barge, on the side of the camera.
		DressExtra(TEXT("SM_TraderFolk"), FVector(125.f, 60.f, 0.f), FVector::ZeroVector);
	}
}

void AGloamUsable::DressChest(const FString& Grade)
{
	DressBody(GloamHdProps::Graded(TEXT("SM_SeaChest"), Grade));
	DressExtra(GloamHdProps::Graded(TEXT("SM_SeaChestLid"), Grade), FVector(-40.f, 0.f, 55.f), FVector(40.f, 0.f, 0.f));
}

void AGloamUsable::DressBody(FName MeshName)
{
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, MeshName); }
}

void AGloamUsable::DressExtra(FName MeshName, const FVector& HingeAt, const FVector& SeatOffset, const FRotator& SeatTurn, const FVector& SeatScale)
{
	Hinge->SetRelativeLocation(HingeAt);
	HingeSeat->SetRelativeTransform(FTransform(SeatTurn, SeatOffset, SeatScale));
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Extra, MeshName); }
}

void AGloamUsable::Use(AGloamWizard* Wizard)
{
	if (!CanUse()) { return; }
	GloamTell::Used(*this, Kind);
	OnUsed.ExecuteIfBound(this, Wizard);
}

void AGloamUsable::SetLight(const FLinearColor& Colour, float Candela, float Radius)
{
	Glow->SetVisibility(Candela > 0.f);
	Glow->SetLightColor(Colour);
	Glow->SetIntensity(Candela);
	Glow->SetAttenuationRadius(Radius);
}

void AGloamUsable::OpenLid()
{
	bLidOpen = true;
	SetActorTickEnabled(true);
}

void AGloamUsable::ShutLid()
{
	bLidOpen = false;
	SetActorTickEnabled(true);
}

void AGloamUsable::Unblock()
{
	Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Block->SetCanEverAffectNavigation(false);
	BlockRadius = 0.f;
}

void AGloamUsable::SetHand(float Fraction)
{
	// The face looks along +X, so clockwise for someone in front of it is a positive roll.
	Hinge->SetRelativeRotation(FRotator(0.f, 0.f, 360.f * Fraction));
}

bool AGloamUsable::IsStill() const
{
	if (ShudderLeft > 0.f) { return false; }
	switch (Kind)
	{
	case EGloamUsable::Lever:      return LidAngle == (bLidOpen ? 62.f : 0.f);
	case EGloamUsable::Valve:      return LidAngle == (bLidOpen ? 540.f : 0.f);
	case EGloamUsable::VaultLever: return !bLidOpen || LidAngle >= 55.f;
	default:                       return !bLidOpen || LidAngle >= 105.f;
	}
}

void AGloamUsable::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (ShudderLeft > 0.f)
	{
		ShudderLeft = FMath::Max(0.f, ShudderLeft - DeltaTime);
		const float Swing = FMath::Min(ShudderLeft * 20.f, 5.f);
		BodySeat->SetRelativeRotation(FRotator(Swing * FMath::Sin(ShudderLeft * 60.f), 0.f, Swing * FMath::Cos(ShudderLeft * 47.f)));
	}
	if (Kind == EGloamUsable::Lever || Kind == EGloamUsable::Valve)
	{
		const float Goal = bLidOpen ? (Kind == EGloamUsable::Lever ? 62.f : 540.f) : 0.f;
		if (LidAngle != Goal)
		{
			LidAngle = FMath::FInterpConstantTo(LidAngle, Goal, DeltaTime, Kind == EGloamUsable::Lever ? 210.f : 420.f);
			Hinge->SetRelativeRotation(Kind == EGloamUsable::Lever ? FRotator(-LidAngle, 0.f, 0.f) : FRotator(0.f, 0.f, LidAngle));
		}
	}
	else if (bLidOpen && Kind == EGloamUsable::VaultLever)
	{
		LidAngle = FMath::Min(55.f, LidAngle + 160.f * DeltaTime);
		Hinge->SetRelativeRotation(FRotator(-LidAngle, 0.f, 0.f));
	}
	else if (bLidOpen && LidAngle < 105.f)
	{
		LidAngle = FMath::Min(105.f, LidAngle + 260.f * DeltaTime);
		Hinge->SetRelativeRotation(FRotator(LidAngle, 0.f, 0.f));
	}
	// Only the plain ones: loot and the things of errands have a tick of their own that goes on. OpenLid, ShutLid and Shudder wake it.
	if (GetClass() == AGloamUsable::StaticClass() && IsStill() && GloamFast::Sleep())
	{
		SetActorTickEnabled(false);
		GloamFast::Note(GloamFast::ECount::FellAsleep);
	}
}

#undef LOCTEXT_NAMESPACE
