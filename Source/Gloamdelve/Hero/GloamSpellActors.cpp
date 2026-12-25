#include "Hero/GloamSpellActors.h"

#include "Hero/GloamSpellCaster.h"
#include "GloamAssets.h"
#include "GloamController.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "World/GloamGround.h"
#include "World/GloamSky.h"
#include "World/GloamSunkRules.h"

#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

namespace GloamSpellActorsLocal
{
	const FLinearColor DullBrass(0.55f, 0.38f, 0.14f);

	float RadiusOf(const AGloamCreature* Foe)
	{
		return Foe->GetCapsuleComponent() ? Foe->GetCapsuleComponent()->GetScaledCapsuleRadius() : 30.f;
	}

	FVector Flat(const FVector& At)
	{
		return FVector(At.X, At.Y, 0.0);
	}

	FVector HeroFeet(const UGloamSpellCaster* Caster)
	{
		const AActor* Hero = Caster->GetOwner();
		return Hero ? Flat(Hero->GetActorLocation()) : FVector::ZeroVector;
	}

	// Crates and urns. Safe before a floor is ready.
	AGloamGameMode* SmashMode(const UObject* Context)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(Context);
		return Mode && Mode->IsFloorReady() ? Mode : nullptr;
	}
}

AGloamSpellThing::AGloamSpellThing()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	SetCanBeDamaged(false);
}

UStaticMeshComponent* AGloamSpellThing::AddBody(FName MeshName, const FLinearColor& Colour, float Glow, float Scale,
	USceneComponent*& OutJoint)
{
	OutJoint = NewObject<USceneComponent>(this);
	OutJoint->SetupAttachment(GetRootComponent());
	OutJoint->SetRelativeScale3D(FVector(Scale));
	OutJoint->RegisterComponent();
	AddInstanceComponent(OutJoint);

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(OutJoint);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->SetCastShadow(false);
	Part->RegisterComponent();
	AddInstanceComponent(Part);
	if (UGloamAssets* Assets = UGloamAssets::Get(this))
	{
		Assets->Dress(Part, MeshName);
	}
	UGloamSpellCaster::Tint(Part, Colour, Glow);
	return Part;
}

UPointLightComponent* AGloamSpellThing::AddGlow(USceneComponent* Holder, const FLinearColor& Colour, float Candela, float Radius)
{
	UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
	Lamp->SetupAttachment(Holder ? Holder : GetRootComponent());
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(Candela);
	Lamp->SetLightColor(Colour, false);
	Lamp->SetAttenuationRadius(Radius);
	Lamp->SetCastShadows(false);
	Lamp->RegisterComponent();
	AddInstanceComponent(Lamp);
	return Lamp;
}

void AGloamSpellThing::AddTrail(EGloamMote Kind, USceneComponent* Follow, float PerSecond, float Scale, const FLinearColor& Colour)
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Trails.Add(Fx->Trail(Kind, Follow, PerSecond, Scale, Colour));
	}
}

void AGloamSpellThing::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Trails.Num() > 0 ? UGloamFx::Get(this) : nullptr)
	{
		for (const int32 Handle : Trails)
		{
			Fx->EndTrail(Handle);
		}
	}
	Trails.Reset();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Dart

AGloamDart::AGloamDart()
{
	InitialLifeSpan = 5.f;
}

void AGloamDart::Launch(UGloamSpellCaster* InCaster, const FGloamDartPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	Plan.Direction = Plan.Direction.GetSafeNormal2D();
	const FLinearColor Colour = GloamElementColour(Plan.Hit.Element);
	USceneComponent* Holder = nullptr;
	AddBody(Plan.Mesh, Colour, 6.f, Plan.MeshScale * (Plan.BurstRadius > 0.f ? 1.5f : 1.f), Holder);
	Joint = Holder;
	if (!Plan.HandAt.IsZero())
	{
		// It is seen to leave the staff, and joins its true path within a few steps.
		HandGap = (Plan.HandAt - GetActorLocation()).GetClampedToMaxSize(140.0);
		Joint->SetWorldLocation(GetActorLocation() + HandGap);
	}
	if (Plan.bGlows)
	{
		AddGlow(Joint, Colour, Plan.BurstRadius > 0.f ? 14.f : 7.f, 380.f);
	}
	if (Plan.bTrail)
	{
		AddTrail(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Joint, Plan.BurstRadius > 0.f ? 90.f : 48.f, 0.6f, Colour);
	}
}

void AGloamDart::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source || Plan.Direction.IsNearlyZero())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);

	const FVector From = GetActorLocation();
	const float Stride = FMath::Min(Plan.Speed * GloamSunk::ShotShare(From) * DeltaTime, Plan.Range - Flown);
	FVector To = From + Plan.Direction * Stride + GloamSky::Carry(Plan.Direction * Plan.Speed) * FMath::Min(DeltaTime, 0.1f);       // the wind has slow ones
	bool bEnd = Flown + Stride >= Plan.Range - 0.1f;

	FHitResult Wall;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamDart), false, Source->GetOwner());
	Params.AddIgnoredActor(this);
	if (GetWorld()->SweepSingleByChannel(Wall, From, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(8.f), Params))
	{
		To = Wall.bStartPenetrating ? From : FVector(Wall.Location);
		bEnd = true;
	}

	if (AGloamGameMode* Mode = GloamSpellActorsLocal::SmashMode(this))
	{
		Mode->SmashLine(From, To + Plan.Direction * (bEnd ? 35.0 : 0.0), Plan.Width + 6.f, Source->GetOwner());
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}

	TArray<AGloamCreature*> Found;
	Source->Gather((From + To) * 0.5, Stride * 0.5f + Plan.Width, Found);
	const FVector Start = GloamSpellActorsLocal::Flat(From);
	const FVector Finish = GloamSpellActorsLocal::Flat(To);
	Found.RemoveAll([this, &Start, &Finish](const AGloamCreature* Each)
	{
		const FVector Spot = GloamSpellActorsLocal::Flat(Each->GetActorLocation());
		return Struck.Contains(Each)
			|| FMath::PointDistToSegment(Spot, Start, Finish) > Plan.Width + GloamSpellActorsLocal::RadiusOf(Each);
	});
	Found.Sort([&Start](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Start) < FVector::DistSquared2D(B.GetActorLocation(), Start);
	});

	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		Struck.Add(Each);
		const FVector Near = UGloamSpellCaster::Raised(
			FMath::ClosestPointOnSegment(GloamSpellActorsLocal::Flat(Each->GetActorLocation()), Start, Finish));
		FGloamHit Hit = Plan.Hit;
		Hit.Origin = From;
		Source->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;                                            // the hit ended the fight and cleared the field
		}
		if (Plan.ManaPerFoe > 0.f)
		{
			Source->GainMana(Plan.ManaPerFoe);
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(Near, -Plan.Direction, 5, Plan.Hit.Element);
		}
		Pop(Near, Each);
		if (Plan.Pierce-- <= 0)
		{
			To = Near;
			bEnd = true;
			break;
		}
	}
	if (IsActorBeingDestroyed())
	{
		return;
	}

	SetActorLocation(To);
	Flown += Stride;
	if (Joint && !HandGap.IsNearlyZero(1.0))
	{
		HandGap *= FMath::Exp(-DeltaTime * 16.f);
		Joint->SetWorldLocation(To + HandGap);
	}
	if (bEnd)
	{
		Pop(To, nullptr);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(To, -Plan.Direction, 3, Plan.Hit.Element);
			Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), To, -Plan.Direction + FVector(0.0, 0.0, 0.4), 7, 210.f, 0.7f, 0.7f,
				GloamElementColour(Plan.Hit.Element));
		}
		Destroy();
	}
}

void AGloamDart::Pop(const FVector& At, const AGloamCreature* Skip)
{
	UGloamSpellCaster* Source = GetCaster();
	if (bPopped || Plan.BurstRadius <= 0.f || !Source)
	{
		return;
	}
	bPopped = true;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(At, Plan.BurstRadius, Plan.Hit.Element, 0.8f);
		Fx->Cue(EGloamCue::BlastSmall, At, 1.15f);
		Fx->Scar(At, Plan.BurstRadius * 0.6f, Plan.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), At, FVector::UpVector, 18, 420.f, 0.9f, 1.f, GloamElementColour(Plan.Hit.Element));
	}
	Source->StrikeCircle(At, Plan.BurstRadius, Plan.Hit, Skip);
}

// ---------------------------------------------------------------- Ground

void AGloamGround::Lay(UGloamSpellCaster* InCaster, const FGloamGroundPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	TimeLeft = GloamSky::Stay(Plan.Element, Plan.Seconds);
	NextTick = 0.05f;
	Mark();
	UGloamWetGround::PuddleLaid(this, Plan.Radius, Plan.Element, true);
	if (UGloamFx* Fx = Plan.bFollow ? nullptr : UGloamFx::Get(this))
	{
		Fx->Scar(GetActorLocation(), Plan.Radius * 0.9f, Plan.Element);        // stays a while after the pool is gone
	}
}

void AGloamGround::Mark()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx)
	{
		return;
	}
	if (bMarked)
	{
		Fx->EndPool(MarkHandle);
	}
	MarkHandle = Fx->Pool(GetActorLocation(), Plan.Radius, TimeLeft, Plan.Element);
	bMarked = true;
}

void AGloamGround::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);
	if (Plan.bFollow)
	{
		SetActorLocation(GloamSpellActorsLocal::HeroFeet(Source));
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->MovePool(MarkHandle, GetActorLocation());
		}
	}
	else if (GloamSky::Drift(*this, Plan.Element, DeltaTime) && bMarked)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->MovePool(MarkHandle, GetActorLocation()); }
	}

	// Bubbles and splashes in water, flames and smoke in fire, more of them in a larger place.
	NextMote -= DeltaTime;
	if (NextMote <= 0.f)
	{
		NextMote = FMath::Clamp(24.f / FMath::Max(Plan.Radius, 60.f), 0.04f, 0.2f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector At = GetActorLocation()
				+ FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * Plan.Radius * FMath::Sqrt(FMath::FRand()) * 0.95f;
			const FLinearColor Colour = GloamElementColour(Plan.Element);
			switch (Plan.Element)
			{
			case EGloamElement::Ember:
				Fx->Motes(EGloamMote::Ember, At, FVector::UpVector, 4, 190.f, 0.35f, 1.f);
				if (FMath::FRand() < 0.3f)
				{
					Fx->Motes(EGloamMote::Smoke, At, FVector::UpVector, 1, 110.f, 0.3f, 1.4f, FLinearColor(0.12f, 0.11f, 0.11f));
				}
				break;
			case EGloamElement::Brine:
				Fx->Motes(FMath::FRand() < 0.65f ? EGloamMote::Bubble : EGloamMote::Splash, At, FVector::UpVector, 3, 90.f, 0.4f, 0.8f, Colour);
				break;
			default:
				Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Element), At, FVector::UpVector, 3, 140.f, 0.6f, 0.8f, Colour);
				break;
			}
		}
	}

	// Foes that were inside at the last tick and have fallen since, whatever felled them.
	if (Plan.MaxExtra > 0.f)
	{
		bool bLonger = false;
		for (int32 Index = Inside.Num() - 1; Index >= 0; --Index)
		{
			const AGloamCreature* Each = Inside[Index].Get();
			if (Each && Each->IsUp())
			{
				continue;
			}
			Inside.RemoveAtSwap(Index);
			if (Extra < Plan.MaxExtra)
			{
				Extra += 1.f;
				TimeLeft += 1.f;
				bLonger = true;
			}
		}
		if (bLonger)
		{
			Mark();
		}
	}

	NextTick -= DeltaTime;
	if (NextTick <= 0.f)
	{
		NextTick += 0.5f;
		FGloamHit Hit;
		Hit.Amount = Plan.TickDamage;
		Hit.Element = Plan.Element;
		Hit.bStatus = Plan.bStatus;
		const TArray<AGloamCreature*> Found = Source->StrikeCircle(GetActorLocation(), Plan.Radius, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
		Inside.Reset();
		for (AGloamCreature* Each : Found)
		{
			Inside.Add(Each);
		}
	}

	TimeLeft -= DeltaTime;
	if (TimeLeft <= 0.f)
	{
		Destroy();
	}
}

void AGloamGround::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bMarked)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->EndPool(MarkHandle);
		}
		bMarked = false;
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Lodestar

void AGloamStar::Call(UGloamSpellCaster* InCaster, const FGloamStarPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	Target = GloamSpellActorsLocal::Flat(GetActorLocation());
	Plan.Delay *= GloamSunk::FallShare(Target);         // before the ring that tells it is drawn

	USceneComponent* Made = nullptr;
	AddBody(TEXT("SM_FxLodestar"), GloamSpellActorsLocal::DullBrass, 1.5f, FMath::Max(Plan.Scale, 0.3f) * 1.3f, Made);
	Joint = Made;
	Joint->SetRelativeLocation(FVector(420.0, 420.0, 1500.0));  // from the top of the screen
	const FLinearColor Colour = GloamElementColour(Plan.Hit.Element);
	Glow = AddGlow(Joint, Colour, 20.f * Plan.Scale, 1100.f);
	AddTrail(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Joint, 120.f * Plan.Scale, 1.4f, Colour);
	AddTrail(EGloamMote::Smoke, Joint, 26.f * Plan.Scale, 1.8f, FLinearColor(0.16f, 0.13f, 0.12f));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Target, Plan.Radius, Plan.Delay, Plan.Hit.Element);
	}
}

void AGloamStar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetCaster())
	{
		Destroy();
		return;
	}
	Time += DeltaTime;
	const float Part = Plan.Delay > 0.f ? FMath::Clamp(Time / Plan.Delay, 0.f, 1.f) : 1.f;
	if (Joint)
	{
		Joint->SetRelativeLocation(FMath::Lerp(FVector(420.0, 420.0, 1500.0), FVector(0.0, 0.0, 60.0), Part * Part));
		Joint->AddLocalRotation(FRotator(0.f, 260.f * DeltaTime, 90.f * DeltaTime));
	}
	if (Glow)
	{
		Glow->SetIntensity((20.f + 90.f * Part * Part) * Plan.Scale);           // the floor brightens before it lands
	}
	if (Part >= 1.f)
	{
		Land();
	}
}

void AGloamStar::Land()
{
	UGloamSpellCaster* Source = GetCaster();
	const FGloamCredit Credit(Source, this);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Target), Plan.Radius, Plan.Hit.Element, 1.6f * Plan.Scale);
		Fx->Sparks(UGloamSpellCaster::Raised(Target), FVector::UpVector, 16, Plan.Hit.Element);
		Fx->Ring(Target, Plan.Radius * 1.25f, 0.45f, Plan.Hit.Element);
		Fx->Scar(Target, Plan.Radius * 0.85f, Plan.Hit.Element);
		const FVector Low = Target + FVector(0.0, 0.0, 20.0);
		const int32 Amount = FMath::CeilToInt32(40.f * Plan.Scale);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Low, FVector::UpVector, Amount * 2, 900.f, 0.75f, 1.4f,
			GloamElementColour(Plan.Hit.Element));
		Fx->Motes(EGloamMote::Chip, Low, FVector::UpVector, Amount, 760.f, 0.65f, 1.3f, FLinearColor(0.30f, 0.31f, 0.33f));
		Fx->Motes(EGloamMote::Smoke, Low, FVector::UpVector, Amount / 3, 240.f, 0.8f, 2.4f, FLinearColor(0.16f, 0.14f, 0.13f));
		Fx->Motes(EGloamMote::Dust, Low, FVector::UpVector, Amount / 2, 420.f, 1.f, 1.9f, FLinearColor(0.40f, 0.36f, 0.31f));
		Fx->Cue(EGloamCue::LodestarLand, Target, Plan.Scale < 1.f ? 1.25f : 1.f);
	}
	if (AGloamWizard* Hero = Source->GetWizard())
	{
		Hero->Shake(0.6f * Plan.Scale);
	}
	if (AGloamController* Pad = AGloamController::Find(this))
	{
		Pad->Rumble(0.8f * Plan.Scale, 0.2f);
	}

	if (Plan.BurnDamage > 0.f)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AGloamGround* Fire = GetWorld()->SpawnActor<AGloamGround>(AGloamGround::StaticClass(), Target, FRotator::ZeroRotator, Params))
		{
			FGloamGroundPlan Burn;
			Burn.Element = Plan.Hit.Element;
			Burn.Radius = Plan.Radius;
			Burn.Seconds = Plan.BurnSeconds;
			Burn.TickDamage = Plan.BurnDamage;
			Burn.bStatus = false;                              // the landing already scorched them harder
			Fire->Lay(Source, Burn);
			Source->Remember(Fire);
		}
	}
	Source->StrikeCircle(Target, Plan.Radius, Plan.Hit, nullptr, Plan.CritInside);
	Destroy();
}

// ---------------------------------------------------------------- Little Orrery

void AGloamOrrery::Assemble(UGloamSpellCaster* InCaster, const FGloamOrreryPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	Plan.Bodies = FMath::Clamp(Plan.Bodies, 1, 8);
	for (int32 Index = 0; Index < Plan.Bodies; ++Index)
	{
		USceneComponent* Joint = nullptr;
		AddBody(TEXT("SM_FxOrreryBall"), GloamSpellActorsLocal::DullBrass, 0.8f, 1.f, Joint);
		Joints.Add(Joint);
		AddTrail(EGloamMote::Glint, Joint, 22.f, 0.6f, FLinearColor(1.f, 0.74f, 0.34f));
		if (Index == 0)
		{
			AddGlow(Joint, FLinearColor(1.f, 0.74f, 0.34f), 10.f, 420.f);       // one that goes round lights the ring well enough
		}
	}
}

FVector AGloamOrrery::BodyAt(int32 Index, float Reach) const
{
	const float Angle = Turn + 360.f * Index / Plan.Bodies;
	return UGloamSpellCaster::Raised(GetActorLocation() + FRotator(0.f, Angle, 0.f).Vector() * Reach);
}

void AGloamOrrery::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);
	Time += DeltaTime;
	Turn = FMath::Fmod(Turn + 230.f * DeltaTime, 360.f);
	SetActorLocation(GloamSpellActorsLocal::HeroFeet(Source));
	const float Reach = Plan.Orbit * FMath::Min(Time / 0.25f, 1.f);
	for (int32 Index = 0; Index < Joints.Num(); ++Index)
	{
		if (Joints[Index])
		{
			Joints[Index]->SetWorldLocation(BodyAt(Index, Reach));
			Joints[Index]->AddLocalRotation(FRotator(0.f, 140.f * DeltaTime, 0.f));
		}
	}

	constexpr float BodyRadius = 26.f;
	NextSmash -= DeltaTime;
	if (NextSmash <= 0.f)
	{
		NextSmash = 0.12f;
		if (AGloamGameMode* Mode = GloamSpellActorsLocal::SmashMode(this))
		{
			for (int32 Index = 0; Index < Plan.Bodies; ++Index)
			{
				Mode->SmashCircle(BodyAt(Index, Reach), BodyRadius + 6.f, Source->GetOwner());
			}
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}
	TArray<AGloamCreature*> Found;
	Source->Gather(GetActorLocation(), Reach + BodyRadius, Found);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each))
		{
			continue;
		}
		const float* Last = LastTouch.Find(Each);
		if (Last && Time - *Last < 0.6f)
		{
			continue;
		}
		for (int32 Index = 0; Index < Plan.Bodies; ++Index)
		{
			const FVector At = BodyAt(Index, Reach);
			if (FVector::Dist2D(At, Each->GetActorLocation()) > BodyRadius + GloamSpellActorsLocal::RadiusOf(Each)
				|| !Source->CanSee(GetActorLocation(), Each))
			{
				continue;
			}
			LastTouch.Add(Each, Time);
			FGloamHit Hit = Plan.Hit;
			Hit.Origin = GetActorLocation();
			Source->Strike(Each, Hit);
			if (IsActorBeingDestroyed())
			{
				return;
			}
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Sparks(At, FVector::UpVector, 4, Plan.Hit.Element);
			}
			break;
		}
	}

	if (Plan.DartDamage > 0.f)
	{
		// The bodies take turns, so that each fires once every 1.5 s.
		const float Pause = 1.5f / Plan.Bodies;
		DartClock += DeltaTime;
		if (DartClock >= Pause)
		{
			DartClock = FMath::Min(DartClock - Pause, Pause);
			const FVector At = BodyAt(NextGun, Reach);
			NextGun = (NextGun + 1) % Plan.Bodies;
			TArray<AGloamCreature*> Near;
			Source->Gather(At, 900.f, Near);
			Near.Sort([&At](const AGloamCreature& A, const AGloamCreature& B)
			{
				return FVector::DistSquared2D(A.GetActorLocation(), At) < FVector::DistSquared2D(B.GetActorLocation(), At);
			});
			for (const AGloamCreature* Each : Near)
			{
				// A body can reach past a wall for a moment, so the hero must see the foe as well.
				if (Source->CanSee(At, Each) && Source->CanSee(GetActorLocation(), Each))
				{
					FGloamDartPlan Dart;
					Dart.From = At;
					Dart.Direction = (Each->GetActorLocation() - At).GetSafeNormal2D();
					Dart.Range = 1000.f;
					Dart.MeshScale = 0.8f;
					Dart.Hit.Amount = Plan.DartDamage;
					Dart.Hit.Element = Plan.Hit.Element;
					Source->LaunchDart(Dart);
					break;
				}
			}
		}
	}

	if (Time >= Plan.Seconds)
	{
		if (Plan.FlyOut > 0.f)
		{
			for (int32 Index = 0; Index < Plan.Bodies; ++Index)
			{
				const FVector At = BodyAt(Index, Reach);
				FGloamDartPlan Dart;
				Dart.From = At;
				Dart.Direction = (At - GetActorLocation()).GetSafeNormal2D();
				Dart.Speed = 1100.f;
				Dart.Range = 800.f;
				Dart.Width = BodyRadius;
				Dart.Pierce = 1000;
				Dart.Mesh = TEXT("SM_FxOrreryBall");
				Dart.Hit.Amount = Plan.FlyOut;
				Dart.Hit.Element = Plan.Hit.Element;
				Source->LaunchDart(Dart);
			}
		}
		Destroy();
	}
}

// ---------------------------------------------------------------- Echo Step

AGloamEchoLantern::AGloamEchoLantern()
{
	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetRelativeLocation(FVector(0.0, 0.0, 90.0));
	Glow->SetIntensityUnits(ELightUnits::Candelas);
	Glow->SetIntensity(18.f);
	Glow->SetLightColor(FLinearColor(1.f, 0.58f, 0.22f), false);
	Glow->SetAttenuationRadius(500.f);
	Glow->SetCastShadows(false);
}

void AGloamEchoLantern::Light(UGloamSpellCaster* InCaster, float InDamage)
{
	Caster = InCaster;
	Damage = InDamage;

	USceneComponent* Joint = nullptr;
	AddBody(TEXT("SM_WizLantern"), FLinearColor(1.f, 0.58f, 0.22f), 5.f, 1.6f, Joint);
	Joint->SetRelativeLocation(FVector(0.0, 0.0, 95.0));        // its pivot is at the top
	AddTrail(EGloamMote::Ember, Joint, 30.f, 0.8f, FLinearColor(1.f, 0.58f, 0.22f));

	TArray<AGloamCreature*> Found;
	InCaster->Gather(GetActorLocation(), 900.f, Found);
	for (AGloamCreature* Each : Found)
	{
		AGloamFoe* Foe = Cast<AGloamFoe>(Each);
		if (Foe && Foe->IsAwake())
		{
			Foe->DrawTo(this, TimeLeft);
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::LampLit, GetActorLocation());
	}
}

void AGloamEchoLantern::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source)
	{
		Destroy();
		return;
	}
	TimeLeft -= DeltaTime;
	NextPulse -= DeltaTime;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (TimeLeft > 0.f)
	{
		if (NextPulse <= 0.f && Fx)
		{
			NextPulse = 0.5f;
			Fx->Ring(GetActorLocation(), 260.f, 0.45f, EGloamElement::Ember);
		}
		return;
	}

	if (Fx)
	{
		Fx->Burst(UGloamSpellCaster::Raised(GetActorLocation()), 260.f, EGloamElement::Ember, 1.1f);
		Fx->Cue(EGloamCue::MouseBurst, GetActorLocation(), 0.8f);
		Fx->Scar(GetActorLocation(), 180.f, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Ember, GetActorLocation(), FVector::UpVector, 34, 620.f, 0.8f, 1.2f);
	}
	FGloamHit Hit;
	Hit.Amount = Damage;
	Hit.Element = EGloamElement::Ember;
	Source->StrikeCircle(GetActorLocation(), 260.f, Hit);
	Destroy();
}
