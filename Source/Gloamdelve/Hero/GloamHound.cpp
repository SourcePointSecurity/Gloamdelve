#include "Hero/GloamHound.h"

#include "Hero/GloamCrossHand.h"

#include "Hero/GloamKitActors.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "World/GloamBookWatch.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"

#include "Components/CapsuleComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamHoundLocal
{
	constexpr float HealthShare = 0.6f;        // of the hero's
	constexpr float BiteShare = 0.5f;          // of weapon damage
	constexpr float DownSeconds = 8.f;
	constexpr float RunSpeed = 720.f;          // the hero runs at 555, so it can always catch up
	constexpr float NoticeRange = 700.f;       // foes this near to the hero are its business
	constexpr float Leash = 1500.f;
	constexpr float LostAt = 1800.f;
	constexpr float BiteReach = 150.f;         // from the side of its prey: here it crouches to spring
	constexpr float FarReach = 1200.f;
	constexpr float FarSpeed = 1900.f;
	constexpr float CoreHeight = 66.f;
	constexpr float LegLength = 54.f;
	const FVector Hips[4] = { FVector(34.0, -11.0, -11.0), FVector(34.0, 11.0, -11.0), FVector(-37.0, -11.0, -10.0), FVector(-37.0, 11.0, -10.0) };
	const FLinearColor DustTint(0.42f, 0.38f, 0.32f);
}

AGloamHound::AGloamHound(const FObjectInitializer& Init)
	: Super(Init)
{
	Team = EGloamTeam::Hero;
	AutoPossessAI = EAutoPossessAI::Disabled;                   // it needs no controller, see bRunPhysicsWithNoController

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCapsuleSize(30.f, 44.f);
	// It must never block the hero, a shot or the aim. It keeps its distance to others by itself.
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->bRunPhysicsWithNoController = true;
	Walk->bOrientRotationToMovement = false;
	Walk->bUseControllerDesiredRotation = false;
	Walk->bEnablePhysicsInteraction = false;
	Walk->bCanWalkOffLedges = false;
	Walk->MaxWalkSpeed = GloamHoundLocal::RunSpeed;
	Walk->MaxAcceleration = 3600.f;
	Walk->BrakingDecelerationWalking = 2600.f;
}

void AGloamHound::BeginPlay()
{
	Super::BeginPlay();
	BuildBody();
}

AGloamHound* AGloamHound::Whelp(UGloamSpellCaster* InCaster, int32 InNumber)
{
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return nullptr;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	AGloamHound* Pup = GloamKitLib::Spawn<AGloamHound>(InCaster->GetWorld(), Feet + FVector(0.0, 0.0, 46.0),
		FRotator(0.0, Me->GetActorRotation().Yaw, 0.0));
	if (Pup)
	{
		Pup->SourceCaster = InCaster;
		Pup->Number = InNumber;
		Pup->Grow(true);
		Pup->Fetch();
		Pup->Bark(1.f);
	}
	return Pup;
}

void AGloamHound::BuildBody()
{
	if (!Puppet)
	{
		return;
	}
	using namespace GloamHoundLocal;
	// These names mean nothing to the puppet, so it leaves the joints to us and still flashes and tints the parts.
	Core = Puppet->AddJoint(TEXT("PackCore"), NAME_None, FVector(0.0, 0.0, CoreHeight));
	Puppet->AddPart(TEXT("PackCore"), TEXT("SM_HoundBody"));
	Skull = Puppet->AddJoint(TEXT("PackSkull"), TEXT("PackCore"), FVector(44.0, 0.0, 13.0));
	Puppet->AddPiece(TEXT("PackSkull"), TEXT("SM_HoundHead"), FTransform(FVector(21.0, 0.0, 9.0)));
	Tail = Puppet->AddJoint(TEXT("PackBrush"), TEXT("PackCore"), FVector(-48.0, 0.0, 12.0));
	Puppet->AddPiece(TEXT("PackBrush"), TEXT("SM_HoundTail"), FTransform(FVector(-24.0, 0.0, 0.0)));
	static const FName PawNames[4] = { TEXT("PackPawA"), TEXT("PackPawB"), TEXT("PackPawC"), TEXT("PackPawD") };
	Paws.Reset();
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Paws.Add(Puppet->AddJoint(PawNames[Index], TEXT("PackCore"), Hips[Index]));
		Puppet->AddPart(PawNames[Index], Index < 2 ? TEXT("SM_HoundLegF") : TEXT("SM_HoundLegB"), Index % 2 == 1);
	}
}

void AGloamHound::Grow(bool bRefill)
{
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	const float Wanted = Sheet.MaxHealth * GloamHoundLocal::HealthShare * Sheet.CompanionScale;
	if (bRefill || !FMath::IsNearlyEqual(Wanted, MaxHealth))
	{
		SetMaxHealth(Wanted, bRefill && !bFallen);
		if (bFallen)
		{
			Health = 0.f;
		}
	}
}

void AGloamHound::Bark(float Pitch) const
{
	GloamKitLib::Say(this, EGloamCue::HoundBark, GetActorLocation(), Pitch * (Number == 0 ? 1.f : 1.12f) * FMath::FRandRange(0.95f, 1.05f));
}

void AGloamHound::Howl()
{
	if (!bFallen)
	{
		HowlLeft = 0.8f;
	}
}

void AGloamHound::Vanish()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, GetActorLocation(), FVector::UpVector, 10, 160.f, 1.f, 1.4f, GloamHoundLocal::DustTint);
	}
	Destroy();
}

// ---------------------------------------------------------------- Harm

float AGloamHound::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const int32 Floor = Mode ? FMath::Max(Mode->GetFloorInfo().Floor, 1) : 1;
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	const float Final = Hit.Amount * (1.f - FMath::Clamp(Sheet.DamageCut, 0.f, 0.5f)) * (1.f - GloamRules::ArmourCut(Sheet.Armour, Floor));
	SinceFight = 0.f;
	if (Hit.bStatus && Final > 0.f)
	{
		GloamBook::HoundTook(this);
		// The rest of TakeHit would sound as if the hero had been hurt. The look of the blow is done here instead.
		Hit.bStatus = false;
		Kick = 1.f;
		if (Puppet)
		{
			Puppet->Flash();
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Blood, GetActorLocation(), (GetActorLocation() - Hit.Origin).GetSafeNormal2D(), 4, 200.f, 0.6f, 0.8f);
		}
		if (BarkLeft <= 0.f)
		{
			BarkLeft = 1.f;
			Bark(1.35f);
		}
	}
	return bSteadfast ? FMath::Min(Final, FMath::Max(Health - 1.f, 0.f)) : Final;
}

void AGloamHound::Fall(AActor* Causer)
{
	if (bFallen)
	{
		return;
	}
	Super::Fall(Causer);
	if (Puppet)
	{
		Puppet->Play(EGloamPose::None, 0.1f);                   // it lies down by its own means and does not come apart
	}
	Doing = EDoing::Heel;
	DownLeft = GloamHoundLocal::DownSeconds;
	RousedLeft = 0.f;
	LedLeft = 0.f;
	WantsLeap = 0.f;
	bPounces = false;
	Prey.Reset();
	Called.Reset();
	Bark(0.62f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, GloamKitLib::FeetOf(this), FVector::UpVector, 12, 170.f, 1.f, 1.4f, GloamHoundLocal::DustTint);
	}
}

void AGloamHound::GetUp()
{
	bFallen = false;
	SetMaxHealth(MaxHealth, true);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Doing = EDoing::Rest;                                       // half a second to find its feet
	DoingTime = -0.3f;
	StuckFor = 0.f;
	Bark(1.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GloamKitLib::FeetOf(this), 110.f, 0.4f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 12, 160.f, 1.f);
	}
}

// ---------------------------------------------------------------- Mind

void AGloamHound::Notice(AGloamCreature* Victim)
{
	Noticed = Victim;
	NoticedLeft = 4.f;
}

EGloamElement AGloamHound::Fang() const
{
	const UGloamSpellCaster* From = SourceCaster.Get();
	const EGloamElement Ground = From ? From->LensOn(EGloamSpell::HoundCall).Element : EGloamElement::Count;
	if (Ground != EGloamElement::Count)
	{
		return Ground;                                          // a lens is stronger than the ember of rank 5
	}
	return bScorches ? EGloamElement::Ember : EGloamElement::Force;
}

void AGloamHound::Pounce(AGloamCreature* Victim)
{
	if (bFallen || !IsValid(Victim) || !Victim->IsUp())
	{
		return;
	}
	bPounces = true;
	const UGloamSpellCaster* From = SourceCaster.Get();
	bScorches = From && From->RankOf(EGloamSpell::HoundCall) >= 5;
	Notice(Victim);
	if (Doing == EDoing::Leap || Doing == EDoing::Crouch)
	{
		return;                                                 // already on its way to a bite: that one counts
	}
	Prey = Victim;
	UnseenFor = 0.f;
	HowlLeft = 0.f;
	Spring(true);
}

void AGloamHound::Send(AGloamCreature* Victim, const FVector& Ground, float Seconds, bool bScorch)
{
	if (bFallen)
	{
		return;
	}
	Called = Victim;
	Prey = Victim;
	LeapGoal = GloamKitLib::Flat(Ground);
	RousedLeft = Seconds;
	bScorches = bScorch;
	UnseenFor = 0.f;
	Spring(true);
}

void AGloamHound::LeadRun(const FVector& Way, float Speed, const FVector& Look, float DeltaTime)
{
	if (!bFallen && !Way.IsNearlyZero())
	{
		Run(Steer(Way.GetSafeNormal2D()), Speed);
	}
	Turn(Look, DeltaTime * 2.f);
}

void AGloamHound::LeadBite(AGloamCreature* Victim, float Share, bool bScorch)
{
	if (!bFallen && IsValid(Victim) && Victim->IsUp())
	{
		bScorches = bScorch;
		bPounces = true;                                        // so it counts as a bite of the skill
		Bite(Victim, true, Share);
	}
}

void AGloamHound::Rouse(AGloamCreature* Victim, float Seconds, bool bScorch)
{
	if (bFallen)
	{
		return;
	}
	LedLeft = 0.f;
	Called = Victim;
	Prey = Victim;
	RousedLeft = FMath::Max(RousedLeft, Seconds);
	bScorches = bScorch;
	UnseenFor = 0.f;
	Doing = EDoing::Rest;
	DoingTime = 0.f;
}

void AGloamHound::Think()
{
	using namespace GloamHoundLocal;
	const UGloamSpellCaster* From = SourceCaster.Get();
	const AGloamWizard* Me = From ? From->GetWizard() : nullptr;
	if (!Me)
	{
		return;
	}
	const FVector Home = Me->GetActorLocation();
	auto Worth = [&Home](const AGloamCreature* Each, float Range)
	{
		return Each && Each->IsUp() && FVector::Dist2D(Each->GetActorLocation(), Home) < Range;
	};
	if (Worth(Called.Get(), Leash))
	{
		Prey = Called;
		return;
	}
	Called.Reset();
	if (NoticedLeft > 0.f && Worth(Noticed.Get(), Leash))
	{
		Prey = Noticed;
		return;
	}
	if (Worth(Prey.Get(), Leash * 0.8f) && UnseenFor < 1.5f)
	{
		return;
	}
	Prey.Reset();
	UnseenFor = 0.f;
	TArray<AGloamCreature*> Near;
	From->Gather(Home, NoticeRange, Near);
	double Closest = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Near)
	{
		const AGloamFoe* Foe = Cast<AGloamFoe>(Each);
		if (Foe && (!Foe->IsAwake() || Foe->IsUnaware()))
		{
			continue;                                           // it does not start fights that the hero may want to avoid
		}
		// Two hounds measure from two places, so they seldom pick the same one.
		const double Gap = FVector::DistSquared2D(Each->GetActorLocation(), GetActorLocation());
		if (Gap < Closest && ClearTo(Each->GetActorLocation()))
		{
			Closest = Gap;
			Prey = Each;
		}
	}
	if (Prey.IsValid() && BarkLeft <= 0.f)
	{
		BarkLeft = 2.5f;
		Bark(1.f);
	}
}

bool AGloamHound::ClearTo(const FVector& Point) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	const FVector From(GetActorLocation().X, GetActorLocation().Y, 60.0);
	const FVector To(Point.X, Point.Y, 60.0);
	FHitResult Block;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamHoundSight), false, this);
	return !World->LineTraceSingleByObjectType(Block, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params)
		|| Block.bStartPenetrating;
}

FVector AGloamHound::Steer(const FVector& Direction) const
{
	// Feels ahead, then to both sides, and takes the first way that is free.
	static const float Tries[7] = { 0.f, 35.f, -35.f, 70.f, -70.f, 105.f, -105.f };
	const FVector Here = GetActorLocation();
	const float Mirror = Number == 0 ? 1.f : -1.f;
	for (const float Angle : Tries)
	{
		const FVector Way = FRotator(0.f, Angle * Mirror, 0.f).RotateVector(Direction);
		if (ClearTo(Here + Way * 110.f))
		{
			return Way;
		}
	}
	return Direction;
}

void AGloamHound::Run(const FVector& Direction, float Speed)
{
	GetCharacterMovement()->MaxWalkSpeed = Speed * SpeedFactor();
	AddMovementInput(Direction, 1.f);
}

void AGloamHound::Fetch()
{
	const AGloamWizard* Me = SourceCaster.IsValid() ? SourceCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return;
	}
	const float Side = Number == 0 ? 1.f : -1.f;
	const FVector Home = GloamKitLib::FeetOf(Me);
	FVector Place = Home - Me->GetActorForwardVector() * 60.f + Me->GetActorRightVector() * (90.f * Side);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && Mode->IsFloorReady())
	{
		Place = Mode->ClampToFloor(Home, Place);
	}
	SetActorLocation(FVector(Place.X, Place.Y, Me->GetActorLocation().Z - Me->GetSimpleCollisionHalfHeight() + 46.0), false, nullptr,
		ETeleportType::TeleportPhysics);
	StuckFor = 0.f;
	UnseenFor = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, Place + FVector(0.0, 0.0, 30.0), FVector::UpVector, 10, 160.f, 1.f, 1.4f, GloamHoundLocal::DustTint);
	}
}

void AGloamHound::Follow(float DeltaTime)
{
	using namespace GloamHoundLocal;
	const AGloamWizard* Me = SourceCaster->GetWizard();
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const float Side = Number == 0 ? 1.f : -1.f;
	const float Distance = static_cast<float>(FVector::Dist(Here, Home));

	if (ClearTo(Home))
	{
		// Half a step behind and to the side. While the hero runs, it looks ahead a little so as not to trail.
		const FVector Speed = Me->GetVelocity();
		const FVector Ahead = Speed.Size2D() > 60.0 ? Speed.GetSafeNormal2D() : Me->GetActorForwardVector().GetSafeNormal2D();
		const FVector Goal = Home - Ahead * 70.f + FVector(-Ahead.Y, Ahead.X, 0.0) * (115.f * Side) + FVector(Speed.X, Speed.Y, 0.0) * 0.18f;
		const FVector Gap = Goal - Here;
		const float Off = static_cast<float>(Gap.Size());
		if (Off > (IdleFor > 0.4f ? 130.f : 35.f))
		{
			const FVector Way = Steer(Gap.GetSafeNormal2D());
			Run(Way, FMath::Clamp(Off * 3.4f, 170.f, RunSpeed + (Off > 450.f ? 180.f : 0.f)));
			Turn(Way, DeltaTime);
		}
		else if (Speed.Size2D() < 30.0)
		{
			Turn(Me->GetActorForwardVector(), DeltaTime * 0.25f);
		}
	}
	else
	{
		// Round the corner: the same grid that leads the foes to the hero.
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		FVector Way = Mode && Mode->IsFloorReady() ? Mode->FlowToHero(Here) : FVector::ZeroVector;
		if (Way.IsNearlyZero())
		{
			Way = (Home - Here).GetSafeNormal2D();
		}
		Way = Steer(Way);
		Run(Way, RunSpeed + 180.f);
		Turn(Way, DeltaTime);
	}
	StuckFor = Distance > 350.f && GetVelocity().Size2D() < 60.0 ? StuckFor + DeltaTime : 0.f;
}

void AGloamHound::Hunt()
{
	using namespace GloamHoundLocal;
	const AGloamCreature* Victim = Prey.Get();
	if (!Victim)
	{
		return;
	}
	const FVector Gap = GloamKitLib::FeetOf(Victim) - GloamKitLib::FeetOf(this);
	const float Room = static_cast<float>(Gap.Size()) - GloamKitLib::RadiusOf(Victim);
	const FVector Way = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	const float DeltaTime = GetWorld()->GetDeltaSeconds();
	const bool bClear = ClearTo(Victim->GetActorLocation());
	UnseenFor = bClear ? 0.f : UnseenFor + DeltaTime;
	if (bClear && (WantsLeap > 0.f ? Room < FarReach * 0.6f : Room < BiteReach))
	{
		Turn(Way, DeltaTime * 2.f);
		Spring(WantsLeap > 0.f);
		return;
	}
	// Comes in on a slight curve, each hound on its own side.
	const float Curve = FMath::Clamp(Room / 700.f, 0.f, 1.f) * (Number == 0 ? 16.f : -16.f);
	FVector Path = FRotator(0.f, Curve, 0.f).RotateVector(Way);
	if (!bClear)
	{
		// The grid leads to the hero, and what it hunts is near the hero.
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const FVector Flow = Mode && Mode->IsFloorReady() ? Mode->FlowToHero(GetActorLocation()) : FVector::ZeroVector;
		Path = Flow.IsNearlyZero() ? Path : Flow;
	}
	Path = Steer(Path);
	Run(Path, RunSpeed * Quick());
	Turn(Path, DeltaTime);
	StuckFor = GetVelocity().Size2D() < 60.0 && !IsRootedNow() ? StuckFor + DeltaTime : 0.f;
}

void AGloamHound::Spring(bool bFar)
{
	using namespace GloamHoundLocal;
	const AGloamCreature* Victim = Prey.Get();
	const FVector Goal = Victim ? GloamKitLib::FeetOf(Victim) : LeapGoal;
	const float Distance = static_cast<float>(FVector::Dist2D(Goal, GetActorLocation()));
	if (bFar && Victim && (!ClearTo(Goal) || Distance > FarReach))
	{
		WantsLeap = 3.f;                                        // gets there on foot first
		Doing = EDoing::Chase;
		return;
	}
	WantsLeap = 0.f;
	bFarLeap = bFar;
	LeapGoal = Goal;
	CrouchSeconds = (bFar ? 0.12f : 0.22f) / Quick();
	LeapSeconds = bFar ? FMath::Clamp(Distance / FarSpeed, 0.16f, 0.65f) : 0.18f / Quick();
	Doing = EDoing::Crouch;
	DoingTime = 0.f;
}

void AGloamHound::StepLeap(float DeltaTime)
{
	AGloamCreature* Victim = Prey.Get();
	if (Victim && Victim->IsUp())
	{
		LeapGoal = GloamKitLib::FeetOf(Victim);
	}
	// Lands just in front of its prey, never on top of it.
	const FVector Gap = LeapGoal - LeapFrom;
	const float Short = Victim ? GloamKitLib::RadiusOf(Victim) + 38.f : 0.f;
	const FVector Landing = LeapFrom + Gap.GetSafeNormal2D() * FMath::Max(static_cast<float>(Gap.Size2D()) - Short, 0.f);
	const float Before = FMath::Clamp((DoingTime - DeltaTime) / LeapSeconds, 0.f, 1.f);
	const float Now = FMath::Clamp(DoingTime / LeapSeconds, 0.f, 1.f);
	if (Before < 1.f)
	{
		const FVector Here = GloamKitLib::FeetOf(this);
		const FVector Part = (Landing - Here) * ((Now - Before) / (1.f - Before));
		AddActorWorldOffset(FVector(Part.X, Part.Y, 0.0), true);
	}
	Turn(Gap, DeltaTime * 3.f);
	if (Now < 1.f)
	{
		return;
	}
	Doing = EDoing::Rest;
	DoingTime = 0.f;
	if (bFarLeap)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector Feet = GloamKitLib::FeetOf(this);
			Fx->Ring(Feet, 150.f, 0.18f, Fang());
			Fx->Motes(EGloamMote::Dust, Feet, FVector::UpVector, 16, 300.f, 0.9f, 1.5f, GloamHoundLocal::DustTint);
		}
	}
	if (Victim && Victim->IsUp()
		&& FVector::Dist2D(Victim->GetActorLocation(), GetActorLocation()) - GloamKitLib::RadiusOf(Victim) < 95.f)
	{
		Bite(Victim, bFarLeap);
	}
}

void AGloamHound::Bite(AGloamCreature* Victim, bool bLanding, float Share)
{
	UGloamSpellCaster* From = SourceCaster.Get();
	if (!From || !IsValid(Victim))
	{
		return;
	}
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	const bool bOrdered = RousedLeft > 0.f || bPounces;
	bPounces = false;
	// What it does by itself belongs to no skill, so no lens works on it.
	const FGloamCredit Credit(From, bOrdered ? EGloamSpell::HoundCall : EGloamSpell::None);
	FGloamHit Hit;
	if (bOrdered)
	{
		Hit = From->HitOf(EGloamSpell::HoundCall);
		Hit.Element = Fang();
	}
	else
	{
		Hit.Amount = From->PowerDamage(GloamHoundLocal::BiteShare, EGloamElement::Force);
	}
	Hit.Amount *= Sheet.CompanionScale * DealtScale() * Share * (Number > 0 ? From->PowerShare(EGloamPower::TwinHounds) : 1.f);
	Hit.bCrit = FMath::FRand() < Sheet.CritChance;
	if (Hit.bCrit)
	{
		Hit.Amount *= 1.f + Sheet.CritDamage;
	}
	Hit.Origin = GetActorLocation();
	Hit.bStagger = bLanding;
	Hit.PushSpeed = bLanding ? 260.f : 60.f;

	Snap = 1.f;
	SinceFight = 0.f;
	const FVector Mouth = GetActorLocation() + GetActorForwardVector() * 70.0 + FVector(0.0, 0.0, 25.0);
	GloamKitLib::Say(this, EGloamCue::HoundBite, Mouth, (bLanding ? 0.85f : 1.f) * FMath::FRandRange(0.93f, 1.08f));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(Mouth, GetActorForwardVector(), 60.f, 130.f, 0.12f, Hit.Element);
		Fx->Sparks(Mouth, GetActorForwardVector(), bLanding ? 8 : 4, Hit.Element);
	}
	if (bLanding)
	{
		if (AGloamWizard* Me = From->GetWizard())
		{
			Me->Shake(0.12f);
		}
		GloamKitLib::Buzz(this, 0.3f, 0.08f);
	}
	// Whether the prey turns on the hound for a moment is decided by the foe itself.
	From->NoteFight();
	const float Leech = bOrdered ? From->LensOn(EGloamSpell::HoundCall).Leech : 0.f;
	const float Before = Victim->GetHealth();
	const TWeakObjectPtr<AGloamWizard> Me(From->GetWizard());
	UGloamSecondHand::Bitten(From, Victim);
	const float Dealt = Victim->TakeHit(Hit, this);             // last: it may end the fight, and this hound with it
	if (Leech > 0.f && Dealt > 0.f && Me.IsValid() && Me->IsUp())
	{
		Me->Heal(FMath::Min(Dealt, Before) * Leech);
	}
	if (Dealt > 0.f && SourceCaster.IsValid()) { UGloamCrossHand::HoundBit(SourceCaster.Get(), Victim); }
}

// ---------------------------------------------------------------- Each frame

void AGloamHound::Turn(const FVector& Direction, float DeltaTime)
{
	if (Direction.IsNearlyZero())
	{
		return;
	}
	const float Yaw = FMath::FixedTurn(static_cast<float>(GetActorRotation().Yaw), static_cast<float>(Direction.Rotation().Yaw), 720.f * DeltaTime);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
}

void AGloamHound::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);                                     // statuses, pushes and burning, which may fell it
	const AGloamWizard* Me = SourceCaster.IsValid() ? SourceCaster->GetWizard() : nullptr;
	if (!Me)
	{
		Destroy();
		return;
	}
	const float Step = FMath::Min(DeltaTime, 0.1f);
	Clock += Step;
	DoingTime += Step;
	SinceFight += Step;
	BarkLeft -= Step;
	NoticedLeft -= Step;
	WantsLeap -= Step;
	HowlLeft = FMath::Max(HowlLeft - Step, 0.f);
	RousedLeft = FMath::Max(RousedLeft - Step, 0.f);

	if (bFallen)
	{
		DownLeft -= Step;
		if (DownLeft <= 0.f)
		{
			GetUp();
		}
		Animate(Step);
		return;
	}

	const bool bGlow = RousedLeft > 0.f;
	if (bGlow != bGlowing && Puppet)
	{
		bGlowing = bGlow;
		Puppet->SetGlow(GloamElementColour(Fang()), bGlow ? 0.7f : 0.f);
	}
	if (SinceFight > 4.f)
	{
		Heal(MaxHealth * 0.06f * Step);
	}

	if (LedLeft > 0.f)
	{
		LedLeft -= Step;
		Doing = EDoing::Heel;
		WantsLeap = 0.f;
		StuckFor = 0.f;
		Animate(Step);
		return;
	}
	ThinkLeft -= Step;
	if (ThinkLeft <= 0.f)
	{
		ThinkLeft = 0.2f;
		Think();
	}
	const AGloamCreature* Victim = Prey.Get();
	const bool bHunts = Victim && Victim->IsUp();

	switch (Doing)
	{
	case EDoing::Heel:
	case EDoing::Chase:
		if (HowlLeft > 0.45f)
		{
			break;                                              // stands still for the howl
		}
		Doing = bHunts ? EDoing::Chase : EDoing::Heel;
		if (bHunts)
		{
			Hunt();
		}
		else
		{
			Follow(Step);
		}
		break;
	case EDoing::Crouch:
		if (Victim)
		{
			LeapGoal = GloamKitLib::FeetOf(Victim);
		}
		Turn(LeapGoal - GloamKitLib::FeetOf(this), Step * 1.5f);
		if (DoingTime >= CrouchSeconds)
		{
			Doing = EDoing::Leap;
			DoingTime = 0.f;
			LeapFrom = GloamKitLib::FeetOf(this);
			GetCharacterMovement()->StopMovementImmediately();
			if (bFarLeap)
			{
				Bark(0.9f);
			}
		}
		break;
	case EDoing::Leap:
		StepLeap(Step);
		if (IsActorBeingDestroyed() || bFallen)
		{
			return;
		}
		break;
	case EDoing::Rest:
		if (DoingTime >= 0.35f / Quick())
		{
			Doing = bHunts ? EDoing::Chase : EDoing::Heel;
			DoingTime = 0.f;
		}
		else if (bHunts && DoingTime > 0.08f)
		{
			// Circles a little between two bites.
			const FVector Gap = GloamKitLib::FeetOf(Victim) - GloamKitLib::FeetOf(this);
			const FVector Way = FRotator(0.f, Number == 0 ? 100.f : -100.f, 0.f).RotateVector(Gap.GetSafeNormal2D());
			if (ClearTo(GetActorLocation() + Way * 80.f))
			{
				Run(Way, 260.f * Quick());
			}
			Turn(Gap, Step);
		}
		break;
	}

	if (FVector::Dist2D(GetActorLocation(), Me->GetActorLocation()) > GloamHoundLocal::LostAt || StuckFor > 1.5f)
	{
		Prey.Reset();
		Called.Reset();
		WantsLeap = 0.f;
		Doing = EDoing::Heel;
		Fetch();
	}
	Animate(Step);
}

void AGloamHound::Animate(float DeltaTime)
{
	using namespace GloamHoundLocal;
	if (!Core || !Skull || !Tail || Paws.Num() < 4)
	{
		return;
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const bool bStill = !bFallen && Doing == EDoing::Heel && Speed < 25.f;
	IdleFor = bStill ? IdleFor + DeltaTime : 0.f;
	const bool bAirborne = !bFallen && Doing == EDoing::Leap;
	Crouched = FMath::FInterpTo(Crouched, !bFallen && Doing == EDoing::Crouch ? 1.f : 0.f, DeltaTime, 22.f);
	Flying = FMath::FInterpTo(Flying, bAirborne ? 1.f : 0.f, DeltaTime, 26.f);
	Seated = FMath::FInterpTo(Seated, IdleFor > 3.f && HowlLeft <= 0.f ? 1.f : 0.f, DeltaTime, 5.f);
	Lying = FMath::FInterpTo(Lying, bFallen && DownLeft > 0.35f ? 1.f : 0.f, DeltaTime, bFallen ? 9.f : 6.f);
	Kick = FMath::FInterpTo(Kick, 0.f, DeltaTime, 9.f);
	Snap = FMath::FInterpTo(Snap, 0.f, DeltaTime, 12.f);

	// Trot: opposite legs together. Gallop: front pair, then back pair, and the back bends with them.
	const float Move = FMath::Clamp(Speed / 130.f, 0.f, 1.f) * (1.f - Flying) * (1.f - Lying);
	const float Gallop = FMath::SmoothStep(330.f, 560.f, Speed);
	Stride += Speed * DeltaTime / FMath::Lerp(26.f, 44.f, Gallop);
	Stride = FMath::Fmod(Stride, UE_TWO_PI);
	const float Swing = FMath::Lerp(22.f, 44.f, Gallop) * Move;
	const float Breath = FMath::Sin(Clock * (SinceFight < 3.f ? 9.f : 2.6f));

	const float Arch = bAirborne ? FMath::Sin(FMath::Clamp(DoingTime / LeapSeconds, 0.f, 1.f) * UE_PI) : 0.f;
	const float Rise = Arch * (bFarLeap ? 95.f : 34.f);
	const float Rear = bAirborne ? FMath::Lerp(18.f, -16.f, FMath::Clamp(DoingTime / LeapSeconds, 0.f, 1.f)) : 0.f;
	float Pitch = FMath::Sin(Stride) * 7.f * Gallop * Move + Rear * Flying + 27.f * Seated - 7.f * Crouched + Kick * 9.f;
	Pitch *= 1.f - Lying;
	const float Bob = FMath::Abs(FMath::Sin(Stride)) * FMath::Lerp(3.f, 9.f, Gallop) * Move;
	float Height = CoreHeight + Bob + Breath * 0.8f - 17.f * Crouched - 13.f * Seated + Rise;
	Height = FMath::Lerp(Height, 21.f + Breath * 0.8f, Lying);
	const float LyingRoll = 84.f * Lying * (Number == 0 ? 1.f : -1.f);
	Core->SetRelativeLocationAndRotation(FVector(-10.f * Seated - 6.f * Crouched, 0.f, Height), FRotator(Pitch, 0.f, LyingRoll));

	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (!Paws[Index])
		{
			continue;
		}
		const bool bFront = Index < 2;
		const bool bRight = Index % 2 == 1;
		const float TrotPhase = Stride + (bFront == bRight ? UE_PI : 0.f);
		const float RunPhase = Stride + (bFront ? 0.f : UE_PI * 0.85f) + (bRight ? 0.45f : 0.f);
		const float Wave = FMath::Lerp(FMath::Sin(TrotPhase), FMath::Sin(RunPhase), Gallop);
		const float Tuck = FMath::Max(FMath::Lerp(FMath::Cos(TrotPhase), FMath::Cos(RunPhase), Gallop), 0.f) * Move;
		float Angle = Wave * Swing;
		Angle += (bFront ? 34.f : -26.f) * Crouched;
		Angle += (bFront ? 68.f : -58.f) * Flying;
		Angle += (bFront ? -4.f : 62.f) * Seated;
		// Standing legs are upright however the back is tilted.
		Angle -= Pitch * (1.f - Flying);
		Angle = FMath::Lerp(Angle, (bFront ? 24.f : -20.f) + (bRight ? 12.f : 0.f), Lying);

		// Longer or shorter, so that the paw reaches the floor and does not sink into it.
		const float Tilt = FMath::DegreesToRadians(Pitch);
		const float HipHeight = Height + static_cast<float>(Hips[Index].X) * FMath::Sin(Tilt) + static_cast<float>(Hips[Index].Z) * FMath::Cos(Tilt);
		const float Lean = FMath::Cos(FMath::DegreesToRadians(Angle + Pitch));
		const float Reach = FMath::Clamp(HipHeight / (LegLength * FMath::Max(Lean, 0.3f)), 0.55f, 1.12f);
		const float Length = FMath::Lerp(Reach * (1.f - 0.22f * Tuck), 0.95f, FMath::Max(Flying, Lying));
		Paws[Index]->SetRelativeRotation(FRotator(Angle, 0.f, 0.f));
		Paws[Index]->SetRelativeScale3D(FVector(1.0, 1.0, Length));
	}

	// The head looks at the prey, or at the hero.
	const AActor* Seen = Prey.Get();
	if (!Seen && SourceCaster.IsValid())
	{
		Seen = SourceCaster->GetWizard();
	}
	float WantYaw = 0.f;
	if (Seen && !bFallen)
	{
		const FVector Way = GetActorTransform().InverseTransformVectorNoScale(Seen->GetActorLocation() - GetActorLocation());
		WantYaw = FMath::Clamp(static_cast<float>(Way.Rotation().Yaw), -55.f, 55.f);
		WantYaw = FMath::Abs(static_cast<float>(Way.Rotation().Yaw)) > 130.f ? 0.f : WantYaw;
	}
	HeadYaw = FMath::FInterpTo(HeadYaw, WantYaw, DeltaTime, 7.f);
	const float HowlUp = FMath::Clamp(HowlLeft * 5.f, 0.f, 1.f);
	const float Nod = -Pitch * 0.75f + 54.f * HowlUp - 10.f * Crouched - 26.f * Snap + 18.f * Kick + FMath::Sin(Stride + 0.8f) * 6.f * Move + Breath * 1.2f;
	Skull->SetRelativeRotation(FRotator(FMath::Lerp(Nod, -14.f, Lying), HeadYaw * (1.f - Flying), 0.f));
	Skull->SetRelativeLocation(FVector(44.f + 9.f * Snap, 0.f, 13.f - 9.f * Crouched));

	// Wags when it sits by the hero, streams out behind when it runs.
	const float Wag = FMath::Sin(Clock * (bStill ? 10.f : 6.f)) * (bStill ? 26.f : 9.f) * (1.f - Lying) * (1.f - Crouched);
	const float Droop = FMath::Lerp(-24.f, 6.f, Gallop) + 26.f * Flying + 14.f * Crouched - 20.f * Seated;
	Tail->SetRelativeRotation(FRotator(-FMath::Lerp(Droop, -6.f, Lying) - Pitch * 0.4f, Wag, 0.f));
}
