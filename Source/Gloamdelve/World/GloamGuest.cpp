#include "World/GloamGuest.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamFindSounds.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"

namespace GloamGuestLocal
{
	constexpr float LookReach = 900.f;
	constexpr float TurnReach = 520.f;
	constexpr float WalkSpeed = 330.f;
	constexpr float RunSpeed = 470.f;
	constexpr float NearHero = 230.f;           // where a helper likes to walk
	constexpr float FarFromHero = 1900.f;       // further than this he comes round the next corner
	constexpr float FightReach = 1000.f;        // of the hero: he does not go hunting by himself
	constexpr float BlowReach = 90.f;           // between the two of them
	constexpr float BlowSeconds = 0.7f;
	constexpr float BlowLands = 0.32f;
	constexpr float BlowRest = 1.5f;
	constexpr float BlowShare = 0.55f;          // of the health of a Siltling: about a fifth of what a hero does
	constexpr float LeaveSeconds = 2.6f;
}

AGloamGuest::AGloamGuest()
{
	Habit = EGloamAct::None;
	PrimaryActorTick.bCanEverTick = true;
	Trunk = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Trunk"));
	Trunk->InitCapsuleSize(Trunk0, HalfTall);
	Trunk->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Trunk->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Trunk->SetGenerateOverlapEvents(false);
	Trunk->SetCanEverAffectNavigation(false);
	SetRootComponent(Trunk);
	Figure = CreateDefaultSubobject<UGloamBody>(TEXT("Figure"));
	Figure->SetupAttachment(Trunk);
	StandIn = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StandIn"));
	StandIn->SetupAttachment(Trunk);
	StandIn->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StandIn->SetVisibility(false);
}

float AGloamGuest::BlowOn(int32 Floor)
{
	return GloamRules::Foe(EGloamFoeKind::Siltling).Health * GloamRules::FoeHealthScale(Floor) * GloamGuestLocal::BlowShare;
}

void AGloamGuest::Wear(FName Body, EGloamAct InHabit)
{
	Habit = InHabit;
	const FString Word = Body.ToString();
	bThing = Word.StartsWith(TEXT("SM_")) && Word != TEXT("SM_TraderFolk");
	if (Word.StartsWith(TEXT("SK_")))
	{
		const EGloamStance Stance = Word == TEXT("SK_Harrier") ? EGloamStance::Bow : Word == TEXT("SK_Wickblade") ? EGloamStance::Knives
			: Word == TEXT("SK_Bellwarden") ? EGloamStance::TwoHanded : Word == TEXT("SK_Bailiff") || Word == TEXT("SK_MadamTally") ? EGloamStance::Shield : EGloamStance::Unarmed;
		if (Figure->Dress(Body, Stance)) { return; }
	}
	// Dress of a part writes its transform relative to the capsule, whose middle is above the floor.
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(StandIn, bThing || Word == TEXT("SM_TraderFolk") ? Body : FName(TEXT("SM_TraderFolk"))); }
	StandIn->AddRelativeLocation(FVector(0.0, 0.0, -HalfTall));
	StandIn->SetVisibility(true);
}

void AGloamGuest::Speak(float Seconds)
{
	TalkLeft = Seconds;
	if (Figure->IsDressed() && Habit != EGloamAct::Kneel) { Figure->Act(EGloamAct::Talk, Seconds, 0.5f); }
	if (bThing) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Murmur(EGloamFolk::Marrow, GetActorLocation() + FVector(0.0, 0.0, 60.0)); }
}

void AGloamGuest::Help(float Seconds)
{
	Manner = EGloamGuestManner::Helps;
	Left = Seconds > 0.f ? Seconds : -1.f;
	Rest = 0.6f;
	Habit = EGloamAct::Fidget;
	Figure->StopAct();
	Trunk->SetCollisionEnabled(ECollisionEnabled::NoCollision);            // he never stands in the hero's way
}

void AGloamGuest::Leave()
{
	if (Manner == EGloamGuestManner::Leaves) { return; }
	Manner = EGloamGuestManner::Leaves;
	Gone = 0.f;
	Figure->StopAct();
	Figure->LookAt(nullptr);
	Trunk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AGloamGuest::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bHomeKnown) { bHomeKnown = true; HomeYaw = static_cast<float>(GetActorRotation().Yaw); }
	TalkLeft = FMath::Max(0.f, TalkLeft - DeltaTime);
	Going = FVector::ZeroVector;
	switch (Manner)
	{
	case EGloamGuestManner::Helps:  TickHelps(DeltaTime); break;
	case EGloamGuestManner::Leaves: TickLeaves(DeltaTime); break;
	default:                        TickStands(DeltaTime); break;
	}
}

void AGloamGuest::Face(const FVector& Way, float DeltaTime)
{
	if (Way.IsNearlyZero()) { return; }
	const float Now = static_cast<float>(GetActorRotation().Yaw);
	const float Off = FMath::FindDeltaAngleDegrees(Now, static_cast<float>(Way.Rotation().Yaw));
	if (FMath::Abs(Off) > 3.f) { SetActorRotation(FRotator(0.f, Now + FMath::Clamp(Off, -400.f * DeltaTime, 400.f * DeltaTime), 0.f)); }
	if (Figure->IsDressed()) { Figure->SetAim(GetActorForwardVector()); }
}

bool AGloamGuest::StepTo(const AGloamGameMode& Mode, const FVector& Way, float Speed, float DeltaTime)
{
	const FVector Here(GetActorLocation().X, GetActorLocation().Y, 0.0);
	const FVector Wanted = Here + Way.GetSafeNormal2D() * Speed * DeltaTime;
	const FVector There = Mode.ClampToFloor(Here, Wanted);
	const double Went = FVector::Dist2D(Here, There);
	if (Went < 0.2 * Speed * DeltaTime) { return false; }
	SetActorLocation(FVector(There.X, There.Y, HalfTall), false, nullptr, ETeleportType::TeleportPhysics);
	Going = (There - Here) / FMath::Max(DeltaTime, 0.001f);
	return true;
}

// ---------------------------------------------------------------- Standing

void AGloamGuest::TickStands(float DeltaTime)
{
	using namespace GloamGuestLocal;
	if (bThing) { return; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const double Far = Hero ? FVector::Dist2D(Hero->GetActorLocation(), GetActorLocation()) : 1.0e6;
	if (const bool bLook = Far < LookReach; bLook != bLooking)
	{
		bLooking = bLook;
		if (Figure->IsDressed()) { Figure->LookAt(bLook ? Hero : nullptr); }
	}
	if (Habit != EGloamAct::Kneel)
	{
		const FVector Way = Far < TurnReach && Far > 60.0 ? (Hero->GetActorLocation() - GetActorLocation()).GetSafeNormal2D() : FRotator(0.f, HomeYaw, 0.f).Vector();
		Face(Way, DeltaTime * 0.4f);
	}
	ActClock -= DeltaTime;
	if (ActClock <= 0.f && TalkLeft <= 0.f && Figure->IsDressed() && Habit != EGloamAct::None)
	{
		const float Long = Habit == EGloamAct::Kneel ? 4.f : 2.6f;
		Figure->Act(Habit, Long, 0.5f);
		ActClock = Habit == EGloamAct::Kneel || Habit == EGloamAct::Guard ? Long - 0.3f : Long + 2.5f;
	}
}

// ---------------------------------------------------------------- Helping

AGloamFoe* AGloamGuest::PickFoe(const AGloamGameMode& Mode, const FVector& Hero) const
{
	AGloamFoe* Best = nullptr;
	double BestFar = FMath::Square(static_cast<double>(GloamGuestLocal::FightReach));
	for (const TWeakObjectPtr<AGloamFoe>& One : Mode.GetFoes())
	{
		AGloamFoe* Each = One.Get();
		if (!Each || !Each->IsUp() || !Each->IsAwake() || Each->IsBuried() || Each->IsUnaware() || !Each->MayBeLocked()) { continue; }
		if (FVector::DistSquared2D(Each->GetActorLocation(), Hero) > FMath::Square(static_cast<double>(GloamGuestLocal::FightReach))) { continue; }
		const double Far = FVector::DistSquared2D(Each->GetActorLocation(), GetActorLocation());
		if (Far < BestFar) { Best = Each; BestFar = Far; }
	}
	return Best;
}

void AGloamGuest::TickHelps(float DeltaTime)
{
	using namespace GloamGuestLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	if (Left >= 0.f)
	{
		Left -= DeltaTime;
		if (Left <= 0.f) { Leave(); return; }
	}
	const FVector Here(GetActorLocation().X, GetActorLocation().Y, 0.0);
	const FVector There(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
	if (FVector::DistSquared2D(Here, There) > FMath::Square(static_cast<double>(FarFromHero)))
	{
		const FVector Beside = Mode->ClampToFloor(There, There - Hero->GetActorForwardVector().GetSafeNormal2D() * NearHero);
		SetActorLocation(FVector(Beside.X, Beside.Y, HalfTall), false, nullptr, ETeleportType::TeleportPhysics);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Smoke, Beside + FVector(0.0, 0.0, 60.0), FVector::UpVector, 14, 80.f, 0.7f); }
		return;
	}

	Rest -= DeltaTime;
	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f || !Foe.IsValid() || !Foe->IsUp())
	{
		LookLeft = 0.35f;
		Foe = PickFoe(*Mode, There);
	}
	if (BlowIn > 0.f)
	{
		BlowIn -= DeltaTime;
		if (BlowIn > 0.f) { return; }
		AGloamFoe* Now = Foe.Get();
		if (Now && Now->IsUp() && FVector::Dist2D(Now->GetActorLocation(), Here) < BlowReach * 1.7f + Now->GetSimpleCollisionRadius() + Trunk0)
		{
			FGloamHit Hit;
			Hit.Amount = BlowOn(Mode->GetFloorInfo().Floor);
			Hit.Origin = Here;
			Hit.PushSpeed = 180.f;
			Hit.bStatus = false;
			Now->TakeHit(Hit, this);
			++Struck;
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(GloamFindSounds::BlowCue(Now->GetKind()), Now->GetActorLocation(), 0.92f); }
		}
		return;
	}
	if (AGloamFoe* Now = Foe.Get())
	{
		const FVector Way = (Now->GetActorLocation() - Here).GetSafeNormal2D();
		Face(Way, DeltaTime);
		if (FVector::Dist2D(Now->GetActorLocation(), Here) > BlowReach + Now->GetSimpleCollisionRadius() + Trunk0)
		{
			// A wall between them: the hero's way is always known, and the foe is near the hero.
			if (!StepTo(*Mode, Way, RunSpeed, DeltaTime)) { StepTo(*Mode, Mode->FlowToHero(Here), RunSpeed, DeltaTime); }
		}
		else if (Rest <= 0.f)
		{
			Rest = BlowRest;
			BlowIn = BlowLands;
			if (Figure->IsDressed()) { Figure->Act(Struck % 2 == 0 ? EGloamAct::SwingA : EGloamAct::SwingB, BlowSeconds, BlowLands / BlowSeconds); }
		}
		return;
	}
	const double Far = FVector::Dist2D(Here, There);
	if (Far > NearHero * 1.4f)
	{
		const FVector Flow = Mode->FlowToHero(Here);
		const FVector Way = Far < 600.0 || Flow.IsNearlyZero() ? (There - Here) : Flow;
		if (!StepTo(*Mode, Way, Far > 600.0 ? RunSpeed : WalkSpeed, DeltaTime)) { StepTo(*Mode, Flow, WalkSpeed, DeltaTime); }
		Face(Going, DeltaTime);
	}
}

// ---------------------------------------------------------------- Going

void AGloamGuest::TickLeaves(float DeltaTime)
{
	using namespace GloamGuestLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const float Before = Gone;
	Gone += DeltaTime;
	if (Before < LeaveSeconds * 0.55f && Gone >= LeaveSeconds * 0.55f)
	{
		if (Figure->IsDressed()) { Figure->Dissolve(LeaveSeconds * 0.45f); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Smoke, GetActorLocation(), FVector::UpVector, 16, 90.f, 0.8f); }
	}
	if (Gone >= LeaveSeconds || !Mode || bThing) { Destroy(); return; }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const FVector Away = Hero ? (GetActorLocation() - Hero->GetActorLocation()).GetSafeNormal2D() : GetActorForwardVector();
	// The freest of a few ways, so that nobody runs into a wall and stays there.
	const FVector Here(GetActorLocation().X, GetActorLocation().Y, 0.0);
	FVector Best = Away;
	double BestLong = -1.0;
	for (const double Turn : { 0.0, 40.0, -40.0, 80.0, -80.0 })
	{
		const FVector Way = Away.RotateAngleAxis(Turn, FVector::UpVector);
		const double Long = FVector::Dist2D(Here, Mode->ClampToFloor(Here, Here + Way * 500.0)) - FMath::Abs(Turn);
		if (Long > BestLong) { Best = Way; BestLong = Long; }
	}
	StepTo(*Mode, Best, RunSpeed, DeltaTime);
	Face(Going, DeltaTime);
}
