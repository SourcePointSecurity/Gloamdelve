#include "Hero/GloamMachine.h"

#include "Hero/GloamCrossHand.h"

#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWrightKit.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "World/GloamBookWatch.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamMachineLocal
{
	const FLinearColor Brass(0.72f, 0.48f, 0.18f);
	const FLinearColor SteamTint(0.80f, 0.80f, 0.78f);
	const FLinearColor DustTint(0.42f, 0.38f, 0.32f);

	constexpr float FoldSeconds = 0.28f;
	constexpr float WoundSteam = 0.7f;          // seconds between puffs of a machine that runs fast

	// Turret
	constexpr float ShotEvery = 0.5f;
	constexpr float ShotSpeed = 1900.f;
	constexpr float TurretScale = 0.85f;
	constexpr float LastShot = 2.f / 0.5f;      // the burst against an ordinary shot

	// Magnet
	constexpr float MagnetEvery = 0.5f;
	constexpr float Slam = 3.f / 1.2f;
	constexpr float LooseReach = 1100.f;

	// Mice
	constexpr float MouseSpeed = 660.f;
	constexpr float EmberShare = 0.15f;         // of the burst, each half second

	// Engine
	constexpr float HealthShare = 0.8f;         // of the hero's
	constexpr float EngineScale = 0.68f;
	constexpr float CoreHeight = 76.f;
	constexpr float WalkSpeed = 470.f;
	constexpr float HurrySpeed = 690.f;         // the hero walks at 510
	constexpr float HuntReach = 750.f;          // measured from the hero
	constexpr float LostAt = 1700.f;
	constexpr float BlowReach = 125.f;
	constexpr float BlowLead = 0.26f;
	constexpr float BlowWhole = 0.58f;
	constexpr float StompLead = 0.40f;
	constexpr float StompWhole = 0.80f;

	// Planets
	constexpr float Rings[3] = { 0.38f, 0.69f, 1.f };           // of the widest one
	constexpr float Turns[3] = { 235.f, -175.f, 130.f };        // degrees per second
	constexpr float PlanetTouch = 46.f;
	constexpr float PlanetRest = 0.45f;         // seconds before the same planet strikes the same foe again
	constexpr float FallSeconds = 0.38f;
	constexpr float FallApart = 0.13f;

	void Puff(const UObject* Context, const FVector& At, int32 Count)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Context))
		{
			Fx->Motes(EGloamMote::Steam, At, FVector::UpVector, Count, 170.f, 0.5f, 0.7f, SteamTint);
		}
	}

	UGloamWrightKit* KitOf(const UGloamSpellCaster* From)
	{
		return From ? From->FindKit<UGloamWrightKit>() : nullptr;      // machines can be borrowed
	}
}

// ---------------------------------------------------------------- What stands

UGloamWrightKit* AGloamMachine::Kit() const
{
	return GloamMachineLocal::KitOf(Source());
}

void AGloamMachine::Set(UGloamSpellCaster* InCaster, const FGloamMachinePlan& InPlan)
{
	SourceCaster = InCaster;
	Plan = InPlan;
	Spring.Left = InPlan.Seconds;
	const FVector Look = InPlan.Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	SetActorLocationAndRotation(GloamKitLib::Flat(InPlan.At), FRotator(0.0, Look.Rotation().Yaw, 0.0));
	Build();
	SetActorScale3D(FVector(0.2));
	const FVector Feet = GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet, 80.f, 0.25f, InPlan.Hit.Element);
		Fx->Motes(EGloamMote::Dust, Feet, FVector::UpVector, 10, 190.f, 1.f, 1.2f, GloamMachineLocal::DustTint);
		Fx->Motes(EGloamMote::Spark, Feet + FVector(0.0, 0.0, 40.0), FVector::UpVector, 8, 320.f, 0.8f, 0.8f, GloamMachineLocal::Brass);
	}
	GloamKitLib::Say(this, EGloamCue::MachineBuild, Feet, FMath::FRandRange(0.94f, 1.06f));
	if (InCaster)
	{
		InCaster->Remember(this);
	}
}

void AGloamMachine::Wind(float Seconds)
{
	Spring.Wind(Seconds);
	WoundPulse = 0.f;
	GloamBook::Wound(*this);
}

void AGloamMachine::Mend()
{
	Spring.Left = FMath::Max(Spring.Left, Plan.Seconds);
}

void AGloamMachine::MendShare(float Share)
{
	Spring.Left = FMath::Max(Spring.Left, FMath::Min(Spring.Left + Share * Plan.Seconds, Plan.Seconds));
}

void AGloamMachine::Fold()
{
	if (bFolding)
	{
		return;
	}
	bFolding = true;
	FoldAge = 0.f;
	GloamKitLib::Say(this, EGloamCue::MachineFold, GetActorLocation(), FMath::FRandRange(0.94f, 1.06f));
	GloamMachineLocal::Puff(this, GetActorLocation() + FVector(0.0, 0.0, 40.0), 10);
}

void AGloamMachine::Tick(float DeltaTime)
{
	using namespace GloamMachineLocal;
	Super::Tick(DeltaTime);
	UGloamWrightKit* Own = Kit();
	if (!Own)
	{
		Destroy();
		return;
	}
	if (bFolding)
	{
		// Flat and wide, then nothing: it folds into its own base.
		FoldAge += DeltaTime;
		const float Share = FMath::Clamp(FoldAge / FoldSeconds, 0.f, 1.f);
		if (Share >= 1.f)
		{
			Destroy();
			return;
		}
		SetActorScale3D(FVector(1.f - 0.5f * Share * Share, 1.f - 0.5f * Share * Share, FMath::Max(1.f - Share, 0.04f)));
		return;
	}
	const FGloamCredit Credit(Source(), this);
	const bool bRises = Age < 0.3f;
	Age += DeltaTime;
	if (bRises)
	{
		const float Share = Risen();
		const float Over = 1.f + 0.22f * FMath::Sin(Share * UE_PI);
		SetActorScale3D(FVector(FMath::Lerp(0.5f, 1.f, Share), FMath::Lerp(0.5f, 1.f, Share), FMath::Max(Share * Over, 0.05f)));
	}
	const bool bOver = Own->IsOverwound();
	if (bOver || Spring.Wound > 0.f)
	{
		WoundPulse -= DeltaTime;
		if (WoundPulse <= 0.f)
		{
			WoundPulse = WoundSteam;
			Puff(this, GetActorLocation() + FVector(0.0, 0.0, 70.0), bOver ? 3 : 2);
		}
	}
	const float Pace = FMath::Min(Spring.Rate(bOver) * Own->Works.PaceOf(this), FGloamWrightWorks::MostRate);
	if (Pace <= 0.f)
	{
		return;                                                 // it rests for its maker, and its time stands still
	}
	const bool bRuns = Spring.Step(DeltaTime);
	Work(DeltaTime, Pace);
	if (IsActorBeingDestroyed() || bFolding || bRuns)
	{
		return;                                                 // or a blow of it ended the fight and cleared the field
	}
	if (Own->StaysAgain())
	{
		Spring.Left = Plan.Seconds;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(GetActorLocation(), 110.f, 0.35f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 12, 170.f, 1.f, 1.f, Brass);
		}
		GloamKitLib::Say(this, EGloamCue::MachineBuild, GetActorLocation(), 1.25f);
		return;
	}
	Farewell();
	if (!IsActorBeingDestroyed())
	{
		Fold();
		UGloamSecondHand::MachineEnded(Source(), GetActorLocation());      // last: it may end the fight
	}
}

// ---------------------------------------------------------------- Turret

void AGloamTurret::Build()
{
	using namespace GloamMachineLocal;
	AddBody(TEXT("SM_MachTurretBase"), Brass, -1.f, FVector(TurretScale));
	USceneComponent* Head = AddBody(TEXT("SM_MachTurretHead"), Brass, -1.f, FVector(TurretScale));
	Head->SetRelativeLocation(FVector(0.0, 0.0, 70.0));
	Yaw = static_cast<float>(GetActorRotation().Yaw);
}

AGloamCreature* AGloamTurret::Pick() const
{
	const UGloamWrightKit* Own = Kit();
	const float Reach = Plan.Range * UGloamCrossHand::TurretReach(Source());
	if (AGloamCreature* Told = Own ? Own->SentAt(this, GloamKitLib::FeetOf(this), Reach) : nullptr)
	{
		return Told;                                            // a knot of the second calling
	}
	return Own ? Own->PreyFor(GloamKitLib::FeetOf(this), Reach) : nullptr;
}

void AGloamTurret::Work(float DeltaTime, float Rate)
{
	using namespace GloamMachineLocal;
	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f)
	{
		LookLeft = 0.2f;
		Prey = Pick();
	}
	ShotLeft -= DeltaTime * Rate;
	Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaTime, 13.f);
	const AGloamCreature* Victim = Prey.Get();
	bool bAligned = false;
	if (Victim && Victim->IsUp())
	{
		const float Goal = static_cast<float>((GloamKitLib::FeetOf(Victim) - GloamKitLib::FeetOf(this)).Rotation().Yaw);
		Yaw = FMath::FixedTurn(Yaw, Goal, 620.f * Rate * DeltaTime);
		bAligned = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Goal)) < 8.f;
	}
	else
	{
		Yaw += FMath::Sin(Age * 0.9f) * 24.f * DeltaTime;       // looks about
	}
	if (BodyJoints.Num() > 1 && BodyJoints[1])
	{
		BodyJoints[1]->SetRelativeLocation(FRotator(0.f, Yaw - static_cast<float>(GetActorRotation().Yaw), 0.f).RotateVector(FVector(-9.f * Recoil, 0.f, 0.f))
			+ FVector(0.0, 0.0, 70.0));
		BodyJoints[1]->SetWorldRotation(FRotator(6.f * Recoil, Yaw, 0.f));
	}
	if (ShotLeft > 0.f)
	{
		return;
	}
	if (!bAligned || Risen() < 1.f)
	{
		ShotLeft = 0.f;                                         // loaded: shoots as soon as it can
		return;
	}
	ShotLeft += ShotEvery;
	Shoot(Victim);
}

void AGloamTurret::Shoot(const AGloamCreature* Victim)
{
	using namespace GloamMachineLocal;
	UGloamSpellCaster* From = Source();
	const FVector Feet = GloamKitLib::FeetOf(this);
	const FVector There = GloamKitLib::FeetOf(Victim);
	const float Flight = static_cast<float>(FVector::Dist2D(There, Feet)) / ShotSpeed;
	const FVector Way = (There + GloamKitLib::Flat(Victim->GetVelocity()) * Flight - Feet).GetSafeNormal2D(UE_SMALL_NUMBER, FRotator(0.f, Yaw, 0.f).Vector());
	const FVector Side(-Way.Y, Way.X, 0.0);

	FGloamBarbPlan Shot;
	Shot.Direction = Way;
	Shot.Speed = ShotSpeed;
	Shot.Range = FMath::Max(Plan.Range, static_cast<float>(FVector::Dist2D(There, Feet))) + 80.f;      // a marked foe may stand further away
	Shot.Size = 0.7f;
	Shot.Colour = Brass;
	Shot.Hit = Plan.Hit;
	Shot.Hit.PushSpeed = 35.f;
	const TWeakObjectPtr<UGloamWrightKit> Weak(Kit());
	Shot.OnHit = [Weak](AGloamCreature* Struck, const FVector& At)
	{
		if (UGloamWrightKit* Own = Weak.Get())
		{
			Own->NoteKill(Struck);
		}
	};
	const int32 Barrels = Plan.Rank >= 5 ? 2 : 1;
	for (int32 Index = 0; Index < Barrels; ++Index)
	{
		Shot.From = Feet + Way * 34.f + Side * (Barrels > 1 ? (Index == 0 ? -12.f : 12.f) : 0.f);
		AGloamBarb::Shoot(From, Shot);
	}
	Recoil = 1.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Spark, Feet + Way * 46.f + FVector(0.0, 0.0, 74.0), Way, 4 + 2 * Barrels, 420.f, 0.3f, 0.7f, GloamElementColour(EGloamElement::Ember));
	}
	GloamKitLib::Say(this, EGloamCue::TurretShot, Feet, FMath::FRandRange(0.92f, 1.08f));
}

void AGloamTurret::Farewell()
{
	using namespace GloamMachineLocal;
	UGloamSpellCaster* From = Source();
	UGloamWrightKit* Own = Kit();
	const FVector Feet = GloamKitLib::FeetOf(this);
	if (!From || !Own)
	{
		return;
	}
	if (From->HasPower(EGloamPower::SpareParts))
	{
		Own->DropMouse(Feet);
	}
	if (Plan.Rank < 10)
	{
		return;
	}
	const float Size = Plan.Radius > 0.f ? Plan.Radius : 240.f;
	FGloamHit Blow = Plan.Hit;
	Blow.Amount *= LastShot;
	Blow.PushSpeed = 300.f;
	const TWeakObjectPtr<UGloamWrightKit> Weak(Own);
	const auto GoOff = [Weak, Size, Blow](const FVector& At)
	{
		UGloamWrightKit* Hand = Weak.Get();
		if (!Hand)
		{
			return;
		}
		const FVector Spot = GloamKitLib::Flat(At);
		if (UGloamFx* Fx = UGloamFx::Get(Hand))
		{
			Fx->Burst(UGloamSpellCaster::Raised(Spot), Size, EGloamElement::Ember, 1.3f);
			Fx->Ring(Spot, Size, 0.2f, Blow.Element);
			Fx->Scar(Spot, Size * 0.5f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(Spot), FVector::UpVector, 18, 520.f, 1.f, 1.f);
		}
		GloamKitLib::Say(Hand, EGloamCue::MouseBurst, Spot, 0.75f);
		Hand->HurtRound(Spot, Size, Blow);
	};
	const AGloamCreature* Victim = Prey.IsValid() && Prey->IsUp() ? Prey.Get() : Pick();
	if (!Victim)
	{
		GoOff(Feet);                                            // nobody left to shoot at
		return;
	}
	const FVector Gap = GloamKitLib::FeetOf(Victim) - Feet;
	FGloamBarbPlan Shell;
	Shell.From = Feet;
	Shell.Direction = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	Shell.Speed = 1300.f;
	Shell.Range = FMath::Max(static_cast<float>(Gap.Size2D()), 60.f);
	Shell.Mesh = TEXT("SM_FxShell");
	Shell.MeshScale = FVector(0.5);
	Shell.Glow = 4.f;
	Shell.Colour = GloamElementColour(EGloamElement::Ember);
	Shell.bTrail = true;
	Shell.Hit = Plan.Hit;
	Shell.OnEnd = GoOff;
	AGloamBarb::Shoot(From, Shell);
	GloamKitLib::Say(this, EGloamCue::TurretShot, Feet, 0.6f);
}

// ---------------------------------------------------------------- Coil Post

void AGloamCoil::Build()
{
	AddBody(TEXT("SM_MachCoilPost"), GloamMachineLocal::Brass, -1.f, FVector(0.9));
	Point = AddBody(TEXT("SM_FxOrreryBall"), GloamElementColour(Plan.Hit.Element), 5.f, FVector(0.42));
	Point->SetRelativeLocation(FVector(0.0, 0.0, 152.0));
}

float AGloamCoil::RateNow() const
{
	const UGloamWrightKit* Own = Kit();
	return Own ? FMath::Min(Spring.Rate(Own->IsOverwound()) * Own->Works.PaceOf(this), FGloamWrightWorks::MostRate) : Spring.Rate(false);
}

void AGloamCoil::Flare()
{
	Flash = 1.f;
}

void AGloamCoil::Work(float DeltaTime, float Rate)
{
	Flash = FMath::FInterpTo(Flash, 0.f, DeltaTime, 7.f);
	if (Point)
	{
		Point->SetRelativeScale3D(FVector(0.42f + 0.05f * FMath::Sin(Age * 9.f * Rate) + 0.3f * Flash));
	}
}

// ---------------------------------------------------------------- Magnet

void AGloamMagnet::Build()
{
	AddBody(TEXT("SM_MachMagnet"), GloamMachineLocal::Brass, -1.f, FVector(1.0));
}

void AGloamMagnet::Work(float DeltaTime, float Rate)
{
	using namespace GloamMachineLocal;
	UGloamWrightKit* Own = Kit();
	const FVector Here = GloamKitLib::FeetOf(this);
	Turn += (260.f + 420.f * FMath::Clamp(Age / FMath::Max(Plan.Seconds, 0.1f), 0.f, 1.f)) * Rate * DeltaTime;       // faster and faster
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		BodyJoints[0]->SetRelativeRotation(FRotator(0.f, FMath::Fmod(Turn, 360.f), 2.5f * FMath::Sin(Age * 31.f)));
	}
	Beat -= DeltaTime * Rate;
	if (Beat > 0.f || !Own)
	{
		return;
	}
	Beat += MagnetEvery;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Here, Plan.Radius, 0.4f, Plan.Hit.Element);
		for (int32 Index = 0; Index < 10; ++Index)
		{
			// Filings that fly in from the edge.
			const FVector Out = FRotator(0.f, 36.f * Index + Age * 50.f, 0.f).Vector();
			Fx->Motes(EGloamMote::Chip, Here + Out * Plan.Radius * 0.85f + FVector(0.0, 0.0, 35.0), -Out, 2, Plan.Radius * 1.7f, 0.1f, 0.8f);
		}
	}
	GloamKitLib::Say(this, EGloamCue::MagnetPull, Here, FMath::FRandRange(0.95f, 1.06f));
	if (Plan.Rank >= 5)
	{
		if (const AGloamWizard* Me = Wielder())
		{
			GloamKitLib::DrawLoose(this, Here, LooseReach, GloamKitLib::FeetOf(Me));
		}
	}
	FGloamHit Drag = Plan.Hit;
	Drag.PushSpeed = -2600.f;                                   // TakeHit cuts this to what is needed to arrive
	Own->HurtRound(Here, Plan.Radius, Drag);
}

void AGloamMagnet::Farewell()
{
	UGloamWrightKit* Own = Kit();
	if (Plan.Rank < 10 || !Own)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	const float Size = Plan.Radius * 0.65f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Here), Size, Plan.Hit.Element, 1.6f);
		Fx->Ring(Here, Size, 0.16f, Plan.Hit.Element);
		Fx->Scar(Here, Size * 0.7f, Plan.Hit.Element);
		Fx->Motes(EGloamMote::Chip, Here, FVector::UpVector, 30, 620.f, 0.8f, 1.2f);
	}
	GloamKitLib::Say(this, EGloamCue::CombatHeavy, Here, 0.85f);
	GloamKitLib::Buzz(this, 0.6f, 0.15f);
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.35f);
	}
	FGloamHit Blow = Plan.Hit;
	Blow.Amount *= GloamMachineLocal::Slam;
	Blow.bStagger = true;
	Own->HurtRound(Here, Size, Blow);
}

// ---------------------------------------------------------------- Mice

UGloamWrightKit* AGloamMouse::Kit() const
{
	return GloamMachineLocal::KitOf(Source());
}

AGloamMouse* AGloamMouse::Let(UGloamSpellCaster* InCaster, const FGloamMousePlan& InPlan)
{
	const FVector Way = InPlan.Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	AGloamMouse* Mouse = InCaster ? GloamKitLib::Spawn<AGloamMouse>(InCaster->GetWorld(), GloamKitLib::Flat(InPlan.At), Way.Rotation()) : nullptr;
	if (!Mouse)
	{
		return nullptr;
	}
	Mouse->SourceCaster = InCaster;
	Mouse->Plan = InPlan;
	Mouse->Heading = Way;
	Mouse->Wanted = Way;
	Mouse->LookLeft = 0.12f + 0.03f * InPlan.Number;            // runs straight on at first
	USceneComponent* Body = Mouse->AddBody(TEXT("SM_MachMouse"), GloamMachineLocal::Brass, -1.f, FVector(1.15));
	if (UGloamFx* Fx = UGloamFx::Get(Mouse))
	{
		Fx->Trail(UGloamSpellCaster::MoteOf(InPlan.Hit.Element), Body, 14.f, 0.6f, GloamElementColour(InPlan.Hit.Element));
	}
	InCaster->Remember(Mouse);
	return Mouse;
}

void AGloamMouse::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Mark != 0 ? UGloamFx::Get(this) : nullptr)
	{
		Fx->EndPool(Mark);
	}
	Mark = 0;
	Super::EndPlay(Reason);
}

void AGloamMouse::Look()
{
	const UGloamSpellCaster* From = Source();
	const FVector Here = GloamKitLib::FeetOf(this);
	const AGloamCreature* Known = Prey.Get();
	if (!Known || !Known->IsUp())
	{
		Prey.Reset();
		TArray<AGloamCreature*> Found;
		From->Gather(Here, Plan.Range, Found);
		Found.RemoveAll([From, &Here](const AGloamCreature* Each) { return !From->CanSee(Here, Each); });
		Found.Sort([&Here](const AGloamCreature& A, const AGloamCreature& B)
		{
			return FVector::DistSquared2D(A.GetActorLocation(), Here) < FVector::DistSquared2D(B.GetActorLocation(), Here);
		});
		if (Found.Num() > 0)
		{
			Prey = Found[Plan.Number % Found.Num()];
			Known = Prey.Get();
		}
	}
	FVector Goal;
	if (Known)
	{
		Goal = GloamKitLib::FeetOf(Known);
	}
	else
	{
		// Nobody there yet: runs circles round the hero.
		Goal = GloamKitLib::FeetOf(Wielder()) + FRotator(0.f, Age * 150.f + Plan.Number * 72.f, 0.f).Vector() * 190.0;
	}
	const FVector Way = (Goal - Here).GetSafeNormal2D(UE_SMALL_NUMBER, Heading);
	Wanted = GloamKitLib::Steer(this, Here, Way, 60.f, Plan.Number % 2 == 1);
}

void AGloamMouse::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const UGloamWrightKit* Own = Kit();
	if (!Own || !Wielder())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source(), this);
	Age += DeltaTime;
	if (bBurst)
	{
		StepEmbers(DeltaTime);
		return;
	}
	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f)
	{
		LookLeft = 0.12f;
		Look();
	}
	const float Pace = Own->IsOverwound() ? 1.f + FGloamSpring::OverGain : 1.f;
	const FVector Here = GloamKitLib::FeetOf(this);
	const float Yaw = FMath::FixedTurn(static_cast<float>(Heading.Rotation().Yaw), static_cast<float>(Wanted.Rotation().Yaw), 760.f * Pace * DeltaTime);
	Heading = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector Next = GloamKitLib::Footing(this, Here, Here + Heading * (GloamMachineLocal::MouseSpeed * Pace * DeltaTime));
	SetActorLocationAndRotation(Next, FRotator(0.f, Yaw, 0.f));
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		const float Hop = FMath::Abs(FMath::Sin((Age + Plan.Number * 0.13f) * 17.f * Pace));
		BodyJoints[0]->SetRelativeLocationAndRotation(FVector(0.f, 0.f, 9.f * Hop), FRotator(8.f * (Hop - 0.5f), 0.f, 5.f * FMath::Sin(Age * 23.f)));
	}
	const AGloamCreature* Victim = Prey.Get();
	const bool bThere = Victim && Victim->IsUp()
		&& FVector::Dist2D(Next, Victim->GetActorLocation()) < GloamKitLib::RadiusOf(Victim) + 36.f;
	if (bThere || Age >= Plan.Seconds)
	{
		Burst();
	}
}

void AGloamMouse::Burst()
{
	bBurst = true;
	const FVector Here = GloamKitLib::FeetOf(this);
	SetActorHiddenInGame(true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Here + FVector(0.0, 0.0, 40.0), Plan.Radius, Plan.Hit.Element, 1.1f);
		Fx->Ring(Here, Plan.Radius, 0.16f, Plan.Hit.Element);
		Fx->Motes(EGloamMote::Splinter, Here + FVector(0.0, 0.0, 30.0), FVector::UpVector, 10, 480.f, 0.9f, 0.8f, GloamMachineLocal::Brass);
		Fx->Scar(Here, Plan.Radius * 0.45f, Plan.Hit.Element);
		if (Plan.EmberSeconds > 0.f)
		{
			Mark = Fx->Pool(Here, Plan.Radius * 0.75f, Plan.EmberSeconds, Plan.Hit.Element);
		}
	}
	GloamKitLib::Say(this, EGloamCue::MouseBurst, Here, FMath::FRandRange(0.92f, 1.1f));
	GloamKitLib::Buzz(this, 0.25f, 0.07f);
	EmbersLeft = Plan.EmberSeconds;
	FGloamHit Blow = Plan.Hit;
	Blow.PushSpeed = 220.f;
	if (UGloamWrightKit* Own = Kit())
	{
		Own->HurtRound(Here, Plan.Radius, Blow);
	}
	if (EmbersLeft <= 0.f && !IsActorBeingDestroyed())
	{
		Destroy();
	}
}

void AGloamMouse::StepEmbers(float DeltaTime)
{
	EmbersLeft -= DeltaTime;
	Beat -= DeltaTime;
	if (EmbersLeft <= 0.f)
	{
		Destroy();
		return;
	}
	if (Beat > 0.f)
	{
		return;
	}
	Beat += 0.5f;
	const FVector Here = GloamKitLib::FeetOf(this);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Here, FVector::UpVector, 5, 130.f, 0.8f, 0.9f);
	}
	FGloamHit Glow = Plan.Hit;
	Glow.Amount *= GloamMachineLocal::EmberShare;
	Glow.bStatus = false;
	if (UGloamWrightKit* Own = Kit())
	{
		Own->HurtRound(Here, Plan.Radius * 0.75f, Glow);        // last: it may end the fight
	}
}

// ---------------------------------------------------------------- Walking Engine

AGloamEngine::AGloamEngine(const FObjectInitializer& Init)
	: Super(Init)
{
	Team = EGloamTeam::Hero;
	AutoPossessAI = EAutoPossessAI::Disabled;                   // it needs no controller, see bRunPhysicsWithNoController

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCapsuleSize(34.f, 52.f);
	// Never in the way of the hero, a shot or the aim.
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	UCharacterMovementComponent* Walk = GetCharacterMovement();
	Walk->bRunPhysicsWithNoController = true;
	Walk->bOrientRotationToMovement = false;
	Walk->bUseControllerDesiredRotation = false;
	Walk->bEnablePhysicsInteraction = false;
	Walk->bCanWalkOffLedges = false;
	Walk->MaxWalkSpeed = GloamMachineLocal::WalkSpeed;
	Walk->MaxAcceleration = 2600.f;
	Walk->BrakingDecelerationWalking = 2200.f;
}

UGloamWrightKit* AGloamEngine::Kit() const
{
	return GloamMachineLocal::KitOf(SourceCaster.Get());
}

void AGloamEngine::BeginPlay()
{
	Super::BeginPlay();
	BuildBody();
}

void AGloamEngine::BuildBody()
{
	using namespace GloamMachineLocal;
	if (!Puppet)
	{
		return;
	}
	// Names that mean nothing to the puppet: it leaves the joints to us and still flashes and tints the parts.
	const FVector Size(EngineScale);
	Core = Puppet->AddJoint(TEXT("BoilerCore"), NAME_None, FVector(0.0, 0.0, CoreHeight));
	Puppet->AddPiece(TEXT("BoilerCore"), TEXT("SM_MachEngineBody"), FTransform(FQuat::Identity, FVector::ZeroVector, Size));
	static const FName Names[4] = { TEXT("BoilerPegA"), TEXT("BoilerPegB"), TEXT("BoilerFistA"), TEXT("BoilerFistB") };
	static const FVector Places[4] = { FVector(0.0, -15.0, -28.0), FVector(0.0, 15.0, -28.0), FVector(8.0, -34.0, 14.0), FVector(8.0, 34.0, 14.0) };
	Limbs.Reset();
	for (int32 Index = 0; Index < 4; ++Index)
	{
		Limbs.Add(Puppet->AddJoint(Names[Index], TEXT("BoilerCore"), Places[Index]));
		Puppet->AddPiece(Names[Index], Index < 2 ? TEXT("SM_MachEngineLeg") : TEXT("SM_MachEngineArm"),
			FTransform(FQuat::Identity, FVector::ZeroVector, Size), Index % 2 == 1);
	}
}

AGloamEngine* AGloamEngine::Start(UGloamSpellCaster* InCaster, const FGloamEnginePlan& InPlan)
{
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return nullptr;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	AGloamEngine* Boiler = GloamKitLib::Spawn<AGloamEngine>(InCaster->GetWorld(), Feet + FVector(0.0, 0.0, 54.0),
		FRotator(0.0, Me->GetActorRotation().Yaw, 0.0));
	if (!Boiler)
	{
		return nullptr;
	}
	Boiler->SourceCaster = InCaster;
	Boiler->Plan = InPlan;
	Boiler->Spring.Left = InPlan.Seconds;
	Boiler->Spring.bEndless = InPlan.bEndless;
	Boiler->Grow(true);
	Boiler->Fetch();
	Boiler->Doing = EDoing::Rest;                               // half a second to raise steam
	Boiler->DoingTime = -0.2f;
	GloamKitLib::Say(Boiler, EGloamCue::MachineBuild, Boiler->GetActorLocation(), 0.8f);
	InCaster->Remember(Boiler);
	return Boiler;
}

void AGloamEngine::Grow(bool bRefill)
{
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	const float Goal = Sheet.MaxHealth * (Plan.HealthShare > 0.f ? Plan.HealthShare : GloamMachineLocal::HealthShare) * Sheet.CompanionScale;
	if (!bFallen && (bRefill || !FMath::IsNearlyEqual(Goal, MaxHealth)))
	{
		SetMaxHealth(Goal, bRefill);
	}
}

void AGloamEngine::Mend()
{
	if (!IsWorking())
	{
		return;
	}
	Heal(MaxHealth);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 14, 170.f, 1.f, 1.f, GloamMachineLocal::Brass);
	}
}

void AGloamEngine::MendShare(float Share)
{
	if (IsWorking())
	{
		Heal(MaxHealth * Share);
		Spring.Left = FMath::Max(Spring.Left, FMath::Min(Spring.Left + Share * Plan.Seconds, Plan.Seconds));
	}
}

void AGloamEngine::Fold()
{
	if (!IsWorking())
	{
		return;
	}
	bFolding = true;
	FoldAge = 0.f;
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GloamKitLib::Say(this, EGloamCue::MachineFold, GetActorLocation(), 0.8f);
	GloamMachineLocal::Puff(this, GetActorLocation(), 16);
}

float AGloamEngine::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	if (bFolding)
	{
		return 0.f;
	}
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const int32 Floor = Mode ? FMath::Max(Mode->GetFloorInfo().Floor, 1) : 1;
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(this);
	const float Final = UGloamSecondHand::AfterWard(SourceCaster.Get(), *this, Hit,
		Hit.Amount * (1.f - FMath::Clamp(Sheet.DamageCut, 0.f, 0.5f)) * (1.f - GloamRules::ArmourCut(Sheet.Armour, Floor)));
	Hit.PushSpeed *= 0.4f;                                      // it is heavy
	if (Hit.bStatus && Final > 0.f)
	{
		// The rest of TakeHit would sound as if the hero had been hurt. The look of the blow is done here instead.
		Hit.bStatus = false;
		Kick = 1.f;
		if (Puppet)
		{
			Puppet->Flash();
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector Away = (GetActorLocation() - Hit.Origin).GetSafeNormal2D();
			Fx->Motes(EGloamMote::Spark, GetActorLocation(), Away, 5, 300.f, 0.6f, 0.8f, GloamMachineLocal::Brass);
			Fx->Motes(EGloamMote::Chip, GetActorLocation(), Away, 3, 220.f, 0.6f, 0.7f);
		}
		GloamKitLib::Say(this, EGloamCue::GuardHit, GetActorLocation(), FMath::FRandRange(1.2f, 1.4f));
	}
	return Final;
}

void AGloamEngine::Fall(AActor* Causer)
{
	if (bFallen)
	{
		return;
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	const UGloamWrightKit* Own = Kit();
	if (Own && Own->StaysAgain())
	{
		SetMaxHealth(MaxHealth, true);
		Spring.Left = Plan.Seconds;
		if (Fx)
		{
			Fx->Ring(GloamKitLib::FeetOf(this), 130.f, 0.35f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 16, 190.f, 1.f, 1.f, GloamMachineLocal::Brass);
		}
		GloamKitLib::Say(this, EGloamCue::MachineBuild, GetActorLocation(), 1.1f);
		return;
	}
	Super::Fall(Causer);
	if (Puppet)
	{
		Puppet->Collapse(0.8f);
	}
	if (Fx)
	{
		Fx->Burst(GetActorLocation(), 120.f, EGloamElement::Force, 0.7f);
		Fx->Motes(EGloamMote::Chip, GetActorLocation(), FVector::UpVector, 14, 380.f, 0.9f, 1.1f);
	}
	GloamMachineLocal::Puff(this, GetActorLocation(), 24);
	GloamKitLib::Say(this, EGloamCue::MachineFold, GetActorLocation(), 0.6f);
	SetLifeSpan(1.2f);
	UGloamSecondHand::MachineEnded(SourceCaster.Get(), GetActorLocation());
}

void AGloamEngine::Think()
{
	using namespace GloamMachineLocal;
	const UGloamWrightKit* Own = Kit();
	const AGloamWizard* Me = SourceCaster.IsValid() ? SourceCaster->GetWizard() : nullptr;
	if (!Own || !Me || Plan.bLed)
	{
		return;
	}
	const FVector Home = GloamKitLib::FeetOf(Me);
	if (AGloamCreature* Told = Own->SentAt(this, Home, HuntReach * 1.3f))
	{
		Prey = Told;
		return;
	}
	if (AGloamCreature* Liked = Own->Favourite(Home, HuntReach * 1.3f))
	{
		Prey = Liked;
		return;
	}
	const AGloamCreature* Known = Prey.Get();
	if (!Known || !Known->IsUp() || FVector::Dist2D(Known->GetActorLocation(), Home) > HuntReach * 1.3f)
	{
		Prey = Own->PreyFor(Home, HuntReach);
	}
}

void AGloamEngine::Turn(const FVector& Way, float DeltaTime)
{
	if (!Way.IsNearlyZero())
	{
		SetActorRotation(FRotator(0.f, FMath::FixedTurn(static_cast<float>(GetActorRotation().Yaw), static_cast<float>(Way.Rotation().Yaw), 480.f * DeltaTime), 0.f));
	}
}

void AGloamEngine::Go(const FVector& Way, float Speed)
{
	const UGloamWrightKit* Own = Kit();
	GetCharacterMovement()->MaxWalkSpeed = Speed * SpeedFactor() * (Own && Own->IsOverwound() ? 1.25f : 1.f);
	AddMovementInput(Way, 1.f);
}

void AGloamEngine::Fetch()
{
	const AGloamWizard* Me = SourceCaster.IsValid() ? SourceCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return;
	}
	const float Side = Plan.Number % 2 == 0 ? 1.f : -1.f;
	const FVector Home = GloamKitLib::FeetOf(Me);
	const FVector Place = GloamKitLib::Footing(this, Home, Home + Me->GetActorForwardVector() * 30.f + Me->GetActorRightVector() * (110.f * Side));
	SetActorLocation(FVector(Place.X, Place.Y, Me->GetActorLocation().Z - Me->GetSimpleCollisionHalfHeight() + 54.0), false, nullptr,
		ETeleportType::TeleportPhysics);
	StuckFor = 0.f;
	GloamMachineLocal::Puff(this, Place + FVector(0.0, 0.0, 40.0), 14);
}

void AGloamEngine::Follow()
{
	using namespace GloamMachineLocal;
	const AGloamWizard* Me = SourceCaster->GetWizard();
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const float DeltaTime = GetWorld()->GetDeltaSeconds();
	FVector Way;
	float Off = 0.f;
	if (GloamKitLib::OpenBetween(this, Here, Home))
	{
		const FVector Ahead = Me->GetActorForwardVector().GetSafeNormal2D();
		const float Side = Plan.Number % 2 == 0 ? 1.f : -1.f;
		const FVector Goal = Home - Ahead * 90.f + FVector(-Ahead.Y, Ahead.X, 0.0) * (120.f * Side);
		Off = static_cast<float>(FVector::Dist(Goal, Here));
		if (Off < 70.f || (Off < 190.f && GetVelocity().Size2D() < 20.0 && Me->GetVelocity().Size2D() < 30.0))
		{
			Turn(Ahead, DeltaTime * 0.4f);
			StuckFor = 0.f;
			return;
		}
		Way = (Goal - Here).GetSafeNormal2D();
	}
	else
	{
		// Round the corner: the same grid that leads the foes to the hero.
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		Way = Mode && Mode->IsFloorReady() ? Mode->FlowToHero(Here) : FVector::ZeroVector;
		if (Way.IsNearlyZero())
		{
			Way = (Home - Here).GetSafeNormal2D();
		}
		Off = 1000.f;
	}
	Way = GloamKitLib::Steer(this, Here, Way, 100.f, Plan.Number % 2 == 1);
	Go(Way, FMath::Clamp(Off * 2.6f, 160.f, HurrySpeed));
	Turn(Way, DeltaTime);
	StuckFor = FVector::Dist2D(Here, Home) > 350.0 && GetVelocity().Size2D() < 40.0 ? StuckFor + DeltaTime : 0.f;
}

void AGloamEngine::Hunt()
{
	using namespace GloamMachineLocal;
	const AGloamCreature* Victim = Prey.Get();
	if (!Victim)
	{
		return;
	}
	const float DeltaTime = GetWorld()->GetDeltaSeconds();
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Gap = GloamKitLib::FeetOf(Victim) - Here;
	const FVector Way = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	const bool bClear = GloamKitLib::OpenBetween(this, Here, Here + Gap);
	if (bClear && static_cast<float>(Gap.Size()) - GloamKitLib::RadiusOf(Victim) < BlowReach * 0.6f)
	{
		Doing = Plan.StompRadius > 0.f && Blows % 3 == 2 ? EDoing::Stomp : EDoing::Blow;
		DoingTime = 0.f;
		bStruck = false;
		++Blows;
		StuckFor = 0.f;
		if (Doing == EDoing::Stomp)
		{
			Puff(this, GetActorLocation(), 8);
		}
		return;
	}
	FVector Path = Way;
	if (!bClear)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const FVector Flow = Mode && Mode->IsFloorReady() ? Mode->FlowToHero(Here) : FVector::ZeroVector;
		Path = Flow.IsNearlyZero() ? Way : Flow;                // what it hunts is near the hero
	}
	Path = GloamKitLib::Steer(this, Here, Path, 100.f, Plan.Number % 2 == 1);
	Go(Path, WalkSpeed);
	Turn(Path, DeltaTime);
	StuckFor = GetVelocity().Size2D() < 40.0 && !IsRootedNow() ? StuckFor + DeltaTime : 0.f;
}

void AGloamEngine::Strike()
{
	using namespace GloamMachineLocal;
	UGloamSpellCaster* From = SourceCaster.Get();
	UGloamWrightKit* Own = Kit();
	if (!From || !Own)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Way = GetActorForwardVector().GetSafeNormal2D();
	UGloamFx* Fx = UGloamFx::Get(this);
	FGloamHit Hit = Plan.Hit;
	Hit.Amount *= DealtScale();
	if (Doing == EDoing::Stomp)
	{
		if (Fx)
		{
			Fx->Ring(Here, Plan.StompRadius, 0.18f, Hit.Element);
			Fx->Motes(EGloamMote::Dust, Here, FVector::UpVector, 24, 380.f, 0.95f, 1.6f, DustTint);
			Fx->Motes(EGloamMote::Chip, Here, FVector::UpVector, 12, 420.f, 0.8f);
			Fx->Scar(Here, Plan.StompRadius * 0.45f, Hit.Element);
		}
		GloamKitLib::Say(this, EGloamCue::EngineStomp, Here, FMath::FRandRange(0.94f, 1.04f));
		if (AGloamWizard* Me = From->GetWizard())
		{
			Me->Shake(0.16f);
		}
		Hit.PushSpeed = 260.f;
		Hit.bStagger = true;
		Own->HurtRound(Here, Plan.StompRadius, Hit);            // last: it may end the fight, and this engine with it
		return;
	}
	if (Fx)
	{
		Fx->Arc(Here + FVector(0.0, 0.0, 62.0), Way, BlowReach, 100.f, 0.14f, Hit.Element);
		Fx->Motes(EGloamMote::Steam, Here + Way * 70.f + FVector(0.0, 0.0, 60.0), Way, 5, 260.f, 0.4f, 0.8f, SteamTint);
	}
	GloamKitLib::Say(this, EGloamCue::MaulHit, Here, FMath::FRandRange(1.25f, 1.4f));
	Hit.PushSpeed = 150.f;
	for (const AGloamCreature* Each : GloamKitLib::StrikeArc(From, Here, Way, BlowReach, 100.f, Hit))
	{
		Own->NoteKill(Each);
	}
}

void AGloamEngine::Tick(float DeltaTime)
{
	using namespace GloamMachineLocal;
	Super::Tick(DeltaTime);                                     // statuses, pushes and burning, which may fell it
	const AGloamWizard* Me = SourceCaster.IsValid() ? SourceCaster->GetWizard() : nullptr;
	const UGloamWrightKit* Own = Kit();
	if (!Me || !Own)
	{
		Destroy();
		return;
	}
	if (bFallen)
	{
		return;                                                 // the puppet lets the parts drop; SetLifeSpan clears them away
	}
	if (bFolding)
	{
		FoldAge += DeltaTime;
		const float Share = FMath::Clamp(FoldAge / FoldSeconds, 0.f, 1.f);
		if (Share >= 1.f)
		{
			Destroy();
		}
		else if (Core)
		{
			Core->SetRelativeScale3D(FVector(1.f - 0.6f * Share));
			Core->SetRelativeLocation(FVector(0.f, 0.f, CoreHeight * (1.f - 0.7f * Share)));
		}
		return;
	}
	const FGloamCredit Credit(SourceCaster.Get(), this);
	const float Slice = FMath::Min(DeltaTime, 0.1f);
	const float Pace = FMath::Min(Spring.Rate(Own->IsOverwound()) * Own->Works.PaceOf(this), FGloamWrightWorks::MostRate);
	Clock += Slice;
	if (Pace <= 0.f)
	{
		Animate(Slice);                                         // it rests for its maker, and its time stands still
		return;
	}
	DoingTime += Slice * (Doing == EDoing::Walk ? 1.f : Pace);
	SteamLeft -= Slice * Pace;
	if (SteamLeft <= 0.f)
	{
		SteamLeft = 1.2f;
		Puff(this, GetActorLocation() + FVector(0.0, 0.0, 50.0), 3);
	}
	ThinkLeft -= Slice;
	if (ThinkLeft <= 0.f)
	{
		ThinkLeft = 0.25f;
		Think();
	}
	const AGloamCreature* Victim = Prey.Get();
	const bool bHunts = Victim && Victim->IsUp();

	switch (Doing)
	{
	case EDoing::Walk:
		if (bHunts)
		{
			Hunt();
		}
		else
		{
			Follow();
		}
		break;
	case EDoing::Blow:
	case EDoing::Stomp:
	{
		const bool bStomp = Doing == EDoing::Stomp;
		if (!bStruck && bHunts)
		{
			Turn(GloamKitLib::FeetOf(Victim) - GloamKitLib::FeetOf(this), Slice);
		}
		if (!bStruck && DoingTime >= (bStomp ? StompLead : BlowLead))
		{
			bStruck = true;
			Strike();
			if (IsActorBeingDestroyed() || bFallen)
			{
				return;
			}
		}
		if (DoingTime >= (bStomp ? StompWhole : BlowWhole))
		{
			Doing = EDoing::Rest;
			DoingTime = 0.f;
		}
		break;
	}
	case EDoing::Rest:
		if (DoingTime >= 0.25f)
		{
			Doing = EDoing::Walk;
			DoingTime = 0.f;
		}
		break;
	}

	if (FVector::Dist2D(GetActorLocation(), Me->GetActorLocation()) > LostAt || StuckFor > 1.5f)
	{
		Prey.Reset();
		Doing = EDoing::Walk;
		Fetch();
	}
	Animate(Slice);
	if (!Spring.Step(Slice))
	{
		if (Own->StaysAgain())
		{
			Spring.Left = Plan.Seconds;
			GloamKitLib::Say(this, EGloamCue::MachineBuild, GetActorLocation(), 1.1f);
			Puff(this, GetActorLocation(), 14);
		}
		else
		{
			Fold();
			UGloamSecondHand::MachineEnded(SourceCaster.Get(), GetActorLocation());
		}
	}
}

void AGloamEngine::Animate(float DeltaTime)
{
	using namespace GloamMachineLocal;
	if (!Core || Limbs.Num() < 4)
	{
		return;
	}
	const float Speed = static_cast<float>(GetVelocity().Size2D());
	const float Move = FMath::Clamp(Speed / 150.f, 0.f, 1.f);
	Kick = FMath::FInterpTo(Kick, 0.f, DeltaTime, 8.f);
	Stride = FMath::Fmod(Stride + Speed * DeltaTime / 34.f, UE_TWO_PI);
	const float Wave = FMath::Sin(Stride);
	const bool bLeft = Wave > 0.f;
	if (Move > 0.4f && bLeft != bLeftDown)
	{
		bLeftDown = bLeft;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const AGloamGameMode* Mode = AGloamGameMode::Get(this);
			const FVector Feet = GloamKitLib::FeetOf(this);
			Fx->Footstep(Feet, Mode ? Mode->SurfaceAt(Feet) : EGloamSurface::Stone, 0.7f);
		}
	}

	// A blow: the right fist goes back and then through; a stomp lifts the whole boiler first.
	float FistRight = 0.f;
	float FistLeft = 0.f;
	float Lift = 0.f;
	float Twist = 0.f;
	if (Doing == EDoing::Blow)
	{
		const float Back = FMath::Clamp(DoingTime / BlowLead, 0.f, 1.f);
		const float Out = FMath::Clamp((DoingTime - BlowLead) / (BlowWhole - BlowLead), 0.f, 1.f);
		const float Swing = DoingTime < BlowLead ? -65.f * FMath::Sin(Back * UE_HALF_PI) : FMath::Lerp(115.f, 0.f, Out * Out);
		(Blows % 2 == 0 ? FistRight : FistLeft) = Swing;
		Twist = (Blows % 2 == 0 ? -1.f : 1.f) * Swing * 0.16f;
	}
	else if (Doing == EDoing::Stomp)
	{
		const float Up = FMath::Clamp(DoingTime / StompLead, 0.f, 1.f);
		Lift = DoingTime < StompLead ? 34.f * FMath::Sin(Up * UE_PI * 0.62f) : 0.f;
		if (DoingTime >= StompLead)
		{
			Lift = -12.f * (1.f - FMath::Clamp((DoingTime - StompLead) / 0.25f, 0.f, 1.f));
		}
		FistRight = FistLeft = DoingTime < StompLead ? 95.f * Up : 20.f;
	}
	const float Shiver = FMath::Sin(Clock * 38.f) * 0.7f;       // the boiler is never quite still
	const float Bob = FMath::Abs(Wave) * 5.f * Move;
	Core->SetRelativeLocationAndRotation(FVector(0.f, 0.f, CoreHeight + Bob + Lift + Shiver),
		FRotator(-5.f * Move + 10.f * Kick, Twist, 5.f * Wave * Move));
	const float Leg = 32.f * Wave * Move;
	Limbs[0]->SetRelativeRotation(FRotator(Leg, 0.f, 0.f));
	Limbs[1]->SetRelativeRotation(FRotator(-Leg, 0.f, 0.f));
	Limbs[2]->SetRelativeRotation(FRotator(FistLeft - Leg * 0.6f, 0.f, 6.f));
	Limbs[3]->SetRelativeRotation(FRotator(FistRight + Leg * 0.6f, 0.f, -6.f));
}

// ---------------------------------------------------------------- Great Orrery

UGloamWrightKit* AGloamPlanets::Kit() const
{
	return GloamMachineLocal::KitOf(Source());
}

AGloamPlanets* AGloamPlanets::Raise(UGloamSpellCaster* InCaster, const FGloamPlanetPlan& InPlan)
{
	using namespace GloamMachineLocal;
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	AGloamPlanets* Sky = Me ? GloamKitLib::Spawn<AGloamPlanets>(InCaster->GetWorld(), GloamKitLib::FeetOf(Me)) : nullptr;
	if (!Sky)
	{
		return nullptr;
	}
	Sky->SourceCaster = InCaster;
	Sky->Plan = InPlan;
	Sky->Plan.Count = FMath::Clamp(InPlan.Count, 1, 12);
	UGloamFx* Fx = UGloamFx::Get(Sky);
	const FLinearColor Colour = GloamElementColour(InPlan.Hit.Element);
	for (int32 Index = 0; Index < Sky->Plan.Count; ++Index)
	{
		const int32 Ring = 2 - Index % 3;                       // the widest one first
		FPlanet& One = Sky->Planets.AddDefaulted_GetRef();
		One.Ring = InPlan.Radius * Rings[Ring];
		One.Speed = Turns[Ring];
		One.Angle = Index * 137.f;                              // never two side by side
		One.At = GloamKitLib::FeetOf(Me);
		USceneComponent* Body = Sky->AddBody(TEXT("SM_MachPlanet"), Brass, -1.f, FVector(0.75f + 0.2f * Ring));
		if (Fx)
		{
			Fx->Trail(UGloamSpellCaster::MoteOf(InPlan.Hit.Element), Body, 34.f, 0.8f, Colour);
		}
	}
	if (Fx)
	{
		for (const float Share : Rings)
		{
			Fx->Ring(GloamKitLib::FeetOf(Me), InPlan.Radius * Share, 0.5f, InPlan.Hit.Element);
		}
	}
	InCaster->Remember(Sky);
	return Sky;
}

void AGloamPlanets::End()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const FPlanet& Each : Planets)
		{
			Fx->Motes(EGloamMote::Glint, Each.At + FVector(0.0, 0.0, 95.0), FVector::UpVector, 5, 120.f, 1.f, 0.9f, GloamMachineLocal::Brass);
		}
	}
	Destroy();
}

void AGloamPlanets::Drop()
{
	FallAge = 0.f;
	Fallen = 0;
	UGloamSpellCaster* From = Source();
	const FVector Home = GloamKitLib::FeetOf(Wielder());
	Near.Reset();
	From->Gather(Home, Plan.Radius + 150.f, Near);
	Near.RemoveAll([From, &Home](const AGloamCreature* Each) { return !From->CanSee(Home, Each); });
	Near.Sort([&Home](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Home) < FVector::DistSquared2D(B.GetActorLocation(), Home);
	});
	Marks.Reset();
	for (int32 Index = 0; Index < Plan.Falls; ++Index)
	{
		// One on each foe, and the rest around the hero.
		const FVector Out = FRotator(0.f, 90.f * Index + 45.f, 0.f).Vector() * (Plan.Radius * 0.55);
		Marks.Add(Near.IsValidIndex(Index) ? GloamKitLib::FeetOf(Near[Index]) : GloamKitLib::Footing(this, Home, Home + Out));
	}
	Near.Reset();
	GloamKitLib::Say(this, EGloamCue::LodestarCall, Home, 1.2f);
}

void AGloamPlanets::StepFalls(float DeltaTime)
{
	using namespace GloamMachineLocal;
	FallAge += DeltaTime;
	for (int32 Index = 0; Index < FMath::Max(Marks.Num(), Planets.Num()); ++Index)
	{
		const float Share = FMath::Clamp((FallAge - Index * FallApart) / FallSeconds, 0.f, 1.f);
		if (BodyJoints.IsValidIndex(Index) && BodyJoints[Index] && Planets.IsValidIndex(Index))
		{
			if (!Marks.IsValidIndex(Index) || Share >= 1.f)
			{
				BodyJoints[Index]->SetVisibility(false, true);
			}
			else
			{
				const FVector High = Planets[Index].At + FVector(0.0, 0.0, 95.0);
				FVector At = FMath::Lerp(High, Marks[Index] + FVector(0.0, 0.0, 20.0), static_cast<double>(Share));
				At.Z += FMath::Sin(Share * UE_PI) * 230.f;
				BodyJoints[Index]->SetWorldLocation(At);
			}
		}
	}
	while (Fallen < Marks.Num() && FallAge >= Fallen * FallApart + FallSeconds)
	{
		const FVector Spot = Marks[Fallen++];
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Burst(UGloamSpellCaster::Raised(Spot), Plan.FallRadius, Plan.Hit.Element, 1.6f);
			Fx->Ring(Spot, Plan.FallRadius, 0.18f, Plan.Hit.Element);
			Fx->Scar(Spot, Plan.FallRadius * 0.6f, Plan.Hit.Element);
			Fx->Motes(EGloamMote::Chip, Spot, FVector::UpVector, 18, 560.f, 0.9f, 1.2f, Brass);
		}
		GloamKitLib::Say(this, EGloamCue::LodestarLand, Spot, 1.15f + 0.06f * Fallen);
		GloamKitLib::Buzz(this, 0.45f, 0.1f);
		if (AGloamWizard* Me = Wielder())
		{
			Me->Shake(0.25f);
		}
		FGloamHit Blow = Plan.Hit;
		Blow.Amount = Plan.FallAmount;
		Blow.PushSpeed = 320.f;
		if (UGloamWrightKit* Own = Kit())
		{
			Own->HurtRound(Spot, Plan.FallRadius, Blow);
		}
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
	if (Fallen >= Marks.Num())
	{
		Destroy();
	}
}

void AGloamPlanets::Tick(float DeltaTime)
{
	using namespace GloamMachineLocal;
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	UGloamWrightKit* Own = Kit();
	if (!From || !Me || !Own)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	if (FallAge >= 0.f)
	{
		StepFalls(DeltaTime);
		return;
	}
	Age += DeltaTime;
	CueLeft -= DeltaTime;
	if (Age >= Plan.Seconds)
	{
		if (Plan.FallAmount > 0.f)
		{
			Drop();
		}
		else
		{
			End();
		}
		return;
	}
	const float Pace = Own->IsOverwound() ? 1.f + FGloamSpring::OverGain : 1.f;
	const float Grown = FMath::InterpEaseOut(0.15f, 1.f, FMath::Clamp(Age / 0.5f, 0.f, 1.f), 2.f);
	const FVector Home = GloamKitLib::FeetOf(Me);
	SetActorLocation(Home);
	Near.Reset();
	From->Gather(Home, Plan.Radius + PlanetTouch + 20.f, Near);
	for (int32 Index = 0; Index < Planets.Num(); ++Index)
	{
		FPlanet& One = Planets[Index];
		One.Angle = FMath::Fmod(One.Angle + One.Speed * Pace * DeltaTime, 360.f);
		const FVector Before = One.At;
		One.At = Home + FRotator(0.f, One.Angle, 0.f).Vector() * (One.Ring * Grown);
		if (BodyJoints.IsValidIndex(Index) && BodyJoints[Index])
		{
			BodyJoints[Index]->SetWorldLocationAndRotation(One.At + FVector(0.0, 0.0, 95.0 + 14.0 * FMath::Sin(Age * 2.3f + Index)),
				FRotator(0.f, FMath::Fmod(Age * 210.f, 360.f), 20.f));
		}
		const FVector At = One.At;
		for (AGloamCreature* Each : Near)
		{
			if (!IsValid(Each) || !Each->IsUp())
			{
				continue;
			}
			const FVector Spot = GloamKitLib::Flat(Each->GetActorLocation());
			if (FMath::PointDistToSegment(Spot, Before, At) > PlanetTouch + GloamKitLib::RadiusOf(Each) || !From->CanSee(Home, Each))
			{
				continue;
			}
			float& Until = One.Rest.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Each));
			if (Until > Age)
			{
				continue;
			}
			Until = Age + PlanetRest / Pace;
			FGloamHit Hit = Plan.Hit;
			Hit.Origin = Home;
			Hit.PushSpeed = 60.f;
			if (Plan.bScorches)
			{
				Hit.Element = EGloamElement::Ember;             // Pocket Sun
			}
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Sparks(At + FVector(0.0, 0.0, 95.0), (Spot - Before).GetSafeNormal2D(), 7, Hit.Element);
			}
			if (CueLeft <= 0.f)
			{
				CueLeft = 0.09f;
				GloamKitLib::Say(this, EGloamCue::OrreryPass, At, FMath::FRandRange(0.9f, 1.12f));
			}
			Own->Hurt(Each, Hit);
			if (IsActorBeingDestroyed())
			{
				return;                                         // the hit ended the fight, and Planets is about to go
			}
		}
	}
	Near.Reset();
}
