// The fifteen skills of the companions. Each begins by itself when it is of use, never just because its clock has run out;
// the console may force one. Nothing here wakes a sleeper: every blow goes through AGloamCompanion::Hurt.
#include "Foes/GloamCompanion.h"

#include "Foes/GloamBrain.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamCompanionThings.h"
#include "Foes/GloamFoeHand.h"
#include "Foes/GloamFoeShot.h"
#include "Foes/GloamTraits.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamKitActors.h"
#include "World/GloamGround.h"
#include "World/GloamPickup.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamCompanionSkillsLocal
{
	constexpr float ShieldAhead = 95.f;        // from the hero, towards the danger
	constexpr float ShotsFrom = 760.f;         // she looks this far for shots
	constexpr float OpenRadius = 250.f;
	constexpr float OpenStagger = 25.f;
	constexpr float TideEvery = 0.17f;
	constexpr float NightRadius = 400.f;
	constexpr float HerdSeconds = 1.5f;
	constexpr float HerdRadius = 430.f;
	constexpr float HerdPull = 260.f;          // cm/s
	constexpr float LampReach = 900.f;
	constexpr float LampEvery = 1.2f;

	AGloamBrain* BrainOf(const AGloamFoe& Foe) { return ::Cast<AGloamBrain>(Foe.GetController()); }

	bool IsSinger(const AGloamFoe& Foe)
	{
		const EGloamFoeKind Kind = Foe.GetKind();
		return Kind == EGloamFoeKind::WickPriest || Kind == EGloamFoeKind::ChimeTender || Kind == EGloamFoeKind::TideCantor;
	}

	bool SameBoon(const FGloamAffix& A, const FGloamAffix& B) { return A.Stat == B.Stat && A.Value == B.Value; }
}

// ---------------------------------------------------------------- When

bool AGloamCompanion::TrySkills()
{
	// The third first: it is the rarest, and what it does is worth more than the others.
	for (int32 Skill = 2; Skill >= 0; --Skill)
	{
		if (SkillReady(Skill) && Begin(Skill, false)) { return true; }
	}
	return false;
}

bool AGloamCompanion::Use(int32 Skill, bool bForce)
{
	if (Skill < 0 || Skill > 2 || !IsUp() || !IsAlong()) { return false; }
	if (!bForce && !SkillReady(Skill)) { return false; }
	return Begin(Skill, bForce);
}

bool AGloamCompanion::Begin(int32 Skill, bool bForce)
{
	const AGloamWizard* Me = Master();
	if (!Me || (!Me->IsUp() && !bForce)) { return false; }
	bool bBegan = false;
	switch (Who)
	{
	case EGloamCompanion::Wenna:   bBegan = Skill == 0 ? HoldTheDoor(bForce) : Skill == 1 ? NotToday(bForce) : OpenHouse(bForce); break;
	case EGloamCompanion::Isolt:   bBegan = Skill == 0 ? LineOut(bForce) : Skill == 1 ? WetWork(bForce) : HighTide(bForce); break;
	case EGloamCompanion::Corvin:  bBegan = Skill == 0 ? BorrowedLight(bForce) : Skill == 1 ? Unlinking(bForce) : GoodNight(bForce); break;
	case EGloamCompanion::Biscuit: bBegan = Skill == 0 ? FetchThings(bForce) : Skill == 1 ? Herd(bForce) : Howl(bForce); break;
	// Shell answers a blow and Lamp Out never ends: there is only the third to begin.
	case EGloamCompanion::OldNan:  bBegan = Skill == 2 && Snip(bForce); break;
	case EGloamCompanion::Young:   bBegan = YoungSkill(Skill, bForce); break;
	default: break;
	}
	if (bBegan) { Began(Skill); }
	return bBegan;
}

void AGloamCompanion::Began(int32 Skill)
{
	SkillClock[Skill] = FMath::Max(GloamCompanions::Row(Who).Skills[Skill].Every * Trained.Every[Skill], 0.5f);
	++SkillsUsed[Skill];
	SinceFight = bFetching ? SinceFight : 0.f;                  // to carry something is no fight
	bBlowOn = false;
}

void AGloamCompanion::StepSkills(float DeltaTime)
{
	StepHarpoons(DeltaTime);
	StepLamp(DeltaTime);
	StepYoung(DeltaTime);
	if (HowlLeft > 0.f)
	{
		HowlLeft -= DeltaTime;
		if (HowlLeft <= 0.f) { EndHowl(); }
	}
	if (RopeLeft > 0.f)
	{
		RopeLeft -= DeltaTime;
		if (RopeLeft <= 0.f)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->EndPool(RopeHandle); }
			RopeHandle = 0;
		}
	}
	if (DoorDelay >= 0.f)
	{
		DoorDelay -= DeltaTime;
		if (DoorDelay < 0.f)
		{
			const FVector Here = GloamKitLib::FeetOf(this);
			FGloamCompanionThrowPlan Plan;
			Plan.From = HandAt();
			Plan.Way = (DoorGoal - Here).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
			Plan.Speed = 1500.f;
			Plan.Range = FMath::Clamp(static_cast<float>(FVector::Dist2D(DoorGoal, Here)) - 40.f, 60.f, 900.f);
			Plan.Multiple = 1.5f;
			Plan.Push = 420.f;
			Plan.Mesh = GloamKitLib::MeshOr(this, TEXT("SM_WennaDoor"), TEXT("SM_BailiffDoor"));
			Plan.MeshTurn = FRotator(-80.f, 0.f, 0.f);           // flat on the air, like a tray
			Plan.Spin = 900.f;
			Plan.LandRadius = GloamCompanionSkillsLocal::OpenRadius;
			Plan.LandStagger = GloamCompanionSkillsLocal::OpenStagger;
			AGloamCompanionThrow::Throw(*this, Plan);
			GloamKitLib::Say(this, EGloamCue::MaulSwing, Plan.From, 0.8f);
			DoorAway = 1.3f;
			if (Figure) { Figure->Hold(false, NAME_None); }
			else if (USceneComponent* Door = Puppet ? Puppet->FindJoint(TEXT("Door")) : nullptr) { Door->SetVisibility(false, true); }
		}
	}
	if (DoorAway > 0.f)
	{
		DoorAway -= DeltaTime;
		if (DoorAway <= 0.f)
		{
			// She always has another one. Nobody has ever seen where from.
			if (Figure) { Figure->Hold(false, GloamKitLib::MeshOr(this, TEXT("SM_WennaDoor"), TEXT("SM_BailiffDoor"))); }
			else if (USceneComponent* Door = Puppet ? Puppet->FindJoint(TEXT("Door")) : nullptr) { Door->SetVisibility(true, true); }
		}
	}
}

// Everything that runs is over: it falls, or the floor goes.
void AGloamCompanion::EndSkills()
{
	ShieldLeft = 0.f;
	HerdLeft = 0.f;
	HarpoonsLeft = 0;
	WetShots = 0;
	bFetching = false;
	DoorDelay = -1.f;
	ShellOwed = 0.f;
	if (HowlLeft > 0.f) { EndHowl(); }
	if (RopeHandle != 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->EndPool(RopeHandle); }
		RopeHandle = 0;
		RopeLeft = 0.f;
	}
}

// ---------------------------------------------------------------- Wenna

bool AGloamCompanion::HoldTheDoor(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const AGloamWizard* Me = Master();
	const FVector Home = GloamKitLib::FeetOf(Me);
	if (DoorAway > 0.f || DoorDelay >= 0.f) { return false; }
	// Something is on its way to the hero.
	const AGloamFoeShot* Coming = nullptr;
	double Closest = FMath::Square(static_cast<double>(ShotsFrom));
	for (TActorIterator<AGloamFoeShot> It(GetWorld()); It; ++It)
	{
		if (!It->IsHostile() || It->ComesBack()) { continue; }
		const double Gap = FVector::DistSquared2D(It->GetActorLocation(), Home);
		if (Gap < Closest && Gap > FMath::Square(160.0))
		{
			Closest = Gap;
			Coming = *It;
		}
	}
	if (Coming) { ShieldWay = (Coming->GetActorLocation() - Home).GetSafeNormal2D(UE_SMALL_NUMBER, Me->GetAim()); }
	else if (bForce) { ShieldWay = Me->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector); }
	else { return false; }
	ShieldLeft = Trained.HoldSeconds;
	Play(EGloamAct::Guard, Trained.HoldSeconds, 0.1f);
	GloamKitLib::Say(this, EGloamCue::GuardUp, GetActorLocation(), 0.9f);
	return true;
}

void AGloamCompanion::StepShield(float DeltaTime)
{
	using namespace GloamCompanionSkillsLocal;
	ShieldLeft -= DeltaTime;
	const AGloamWizard* Me = Master();
	const FVector Home = GloamKitLib::FeetOf(Me);
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector DoorAt = Here + GetActorForwardVector().GetSafeNormal2D() * 30.0;
	UGloamFx* Fx = UGloamFx::Get(this);
	const AGloamFoeShot* Next = nullptr;
	double Closest = FMath::Square(static_cast<double>(ShotsFrom));
	for (TActorIterator<AGloamFoeShot> It(GetWorld()); It; ++It)
	{
		if (!It->IsHostile() || It->ComesBack()) { continue; }
		const FVector At = It->GetActorLocation();
		if (FVector::DistSquared2D(At, DoorAt) < FMath::Square(Trained.DoorWidth))
		{
			It->Snatch();
			if (Fx)
			{
				Fx->Sparks(At, ShieldWay, 6, EGloamElement::Force);
				Fx->Motes(EGloamMote::Splinter, At, ShieldWay, 5, 220.f, 0.7f);
				Fx->Cue(EGloamCue::GuardHit, At, FMath::FRandRange(0.95f, 1.1f));
			}
			continue;
		}
		const double Gap = FVector::DistSquared2D(At, Home);
		if (Gap < Closest)
		{
			Closest = Gap;
			Next = *It;
		}
	}
	// The door turns to the next one, not faster than somebody can carry a door round.
	if (Next)
	{
		const float Yaw = FMath::FixedTurn(static_cast<float>(ShieldWay.Rotation().Yaw), static_cast<float>((Next->GetActorLocation() - Home).Rotation().Yaw), 420.f * DeltaTime);
		ShieldWay = FRotator(0.f, Yaw, 0.f).Vector();
	}
	const FVector Goal = GloamKitLib::Footing(this, Home, Home + ShieldWay * ShieldAhead);
	const FVector Way = Goal - Here;
	const float Off = static_cast<float>(Way.Size2D());
	if (Off > 12.f)
	{
		GetCharacterMovement()->MaxWalkSpeed = FMath::Clamp(Off * 8.f, 120.f, 950.f) * SpeedFactor();
		AddMovementInput(Way.GetSafeNormal2D(), 1.f);
	}
	Turn(ShieldWay, DeltaTime * 2.f);
	StuckFor = 0.f;
	if (ShieldLeft <= 0.f && Figure) { Figure->StopAct(0.2f); }
}

bool AGloamCompanion::NotToday(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const FVector Here = GetActorLocation();
	AGloamFoe* Foe = Nearest(Here, 280.f, [this, bForce](const AGloamFoe& Each)
	{
		if (GloamKitLib::IsBoss(&Each) || RoomTo(&Each) > 130.f) { return false; }
		const AGloamBrain* Brain = BrainOf(Each);
		// What the large ones wind up is what hurts. The small fry may have its swing.
		return bForce || (Brain && Brain->GetMind() == EGloamMind::Windup && UGloamGuard::IsLarge(Each));
	});
	if (!Foe) { return false; }
	const FVector Way = (Foe->GetActorLocation() - Here).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	Play(EGloamAct::ShieldBash, 0.55f, 0.32f);
	BusyLeft = 0.45f;
	SetActorRotation(FRotator(0.f, static_cast<float>(Way.Rotation().Yaw), 0.f));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(GloamKitLib::FeetOf(this) + FVector(0.0, 0.0, 70.0), Way, 150.f, 140.f, 0.16f, EGloamElement::Force);
		Fx->Cue(EGloamCue::GuardHit, Here, 0.75f);
		Fx->Cue(EGloamCue::CombatHeavy, Here, 1.2f);
	}
	if (AGloamBrain* Brain = BrainOf(*Foe)) { Brain->Stun(Trained.NotTodayStun); }
	Hurt(Foe, Trained.NotTodayHarm, EGloamElement::Force, 360.f, true, 10.f);
	return true;
}

bool AGloamCompanion::OpenHouse(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const AGloamFoe* Foe = Prey.Get();
	if (ShieldLeft > 0.f || DoorAway > 0.f || !MayStrike(Foe)) { return false; }
	const FVector There = Foe->GetActorLocation();
	if (!Sees(There) || FVector::DistSquared2D(There, GetActorLocation()) > FMath::Square(900.0)) { return false; }
	if (!bForce && CountNear(There, OpenRadius) < 3 && !UGloamGuard::IsLarge(*Foe)) { return false; }
	DoorGoal = GloamKitLib::Flat(There);
	DoorDelay = 0.32f;
	BusyLeft = 0.6f;
	SetActorRotation(FRotator(0.f, static_cast<float>((There - GetActorLocation()).Rotation().Yaw), 0.f));
	Play(EGloamAct::Throw, 0.7f, 0.45f);
	return true;
}

// ---------------------------------------------------------------- Isolt

AGloamCompanionThrow* AGloamCompanion::ThrowHarpoon(const FVector& Way, float Multiple, bool bWet, bool bThroughAll)
{
	FGloamCompanionThrowPlan Plan;
	Plan.From = HandAt();
	Plan.Way = Way;
	Plan.Speed = bThroughAll ? 2500.f : 2100.f;
	Plan.Range = GloamCompanions::Row(Who).Reach + 160.f;
	Plan.Multiple = Multiple;
	Plan.Element = bWet ? EGloamElement::Brine : EGloamElement::Force;
	Plan.Push = bThroughAll ? 90.f : 50.f;
	Plan.bThroughAll = bThroughAll;
	Plan.bWet = bWet;
	Plan.bSticks = true;
	Plan.Mesh = GloamKitLib::MeshOr(this, TEXT("SM_IsoltHarpoon"), TEXT("SM_DiverHarpoon"));
	Plan.MeshTurn = FRotator(-90.f, 0.f, 0.f);                  // the point is at its upper end
	Plan.MeshScale = FVector(0.85f);
	Plan.Glow = bWet ? 1.6f : -1.f;
	GloamKitLib::Say(this, EGloamCue::KnifeThrow, Plan.From, bThroughAll ? 0.7f : 0.8f);
	return AGloamCompanionThrow::Throw(*this, Plan);
}

bool AGloamCompanion::LineOut(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const AGloamWizard* Me = Master();
	const FVector Home = Me->GetActorLocation();
	// Whoever is about to reach the hero.
	AGloamFoe* Foe = Nearest(Home, bForce ? 900.f : 420.f, [this](const AGloamFoe& Each)
	{
		return GloamKitLib::CanBeMoved(&Each) && !Each.IsRootedNow() && FVector::DistSquared2D(Each.GetActorLocation(), GetActorLocation()) < FMath::Square(900.0)
			&& Sees(Each.GetActorLocation());
	});
	if (!Foe) { return false; }
	const FVector There = Foe->GetActorLocation();
	SetActorRotation(FRotator(0.f, static_cast<float>((There - GetActorLocation()).Rotation().Yaw), 0.f));
	Play(EGloamAct::Throw, 0.6f, 0.2f);
	BusyLeft = 0.4f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (RopeHandle != 0) { Fx->EndPool(RopeHandle); }
		RopeHandle = Fx->Chain(GetRootComponent(), Foe->GetRootComponent(), EGloamElement::Force, 0.2f);
		RopeLeft = Trained.PinSeconds;
		Fx->Sparks(There, FVector::UpVector, 8, EGloamElement::Force);
		Fx->Cue(EGloamCue::HookThrow, HandAt(), 0.9f);
		Fx->Cue(EGloamCue::HarpoonHit, There);
	}
	AGloamFoe* Next = Trained.PinCount > 1 ? Nearest(There, 340.f, [Foe](const AGloamFoe& Each) { return &Each != Foe && GloamKitLib::CanBeMoved(&Each) && !Each.IsRootedNow(); }) : nullptr;
	Foe->Root(Trained.PinSeconds);
	Hurt(Foe, 0.45f, EGloamElement::Force);
	if (Next)
	{
		// The Anchor: the rope goes round a second one.
		Next->Root(Trained.PinSeconds);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Beam(There, Next->GetActorLocation(), 5.f, 0.5f, EGloamElement::Force); }
		Hurt(Next, 0.45f, EGloamElement::Force);
	}
	return true;
}

bool AGloamCompanion::WetWork(bool bForce)
{
	if (WetShots > 0 || (!bForce && !MayStrike(Prey.Get()))) { return false; }
	WetShots = 3;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, HandAt(), FVector::UpVector, 14, 200.f, 0.9f);
		Fx->Burst(HandAt(), 45.f, EGloamElement::Brine, 0.6f);
		Fx->Cue(EGloamCue::TetherCast, HandAt(), 1.2f);
	}
	return true;
}

bool AGloamCompanion::HighTide(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const AGloamFoe* Foe = Prey.Get();
	if (HarpoonsLeft > 0 || !MayStrike(Foe) || !Sees(Foe->GetActorLocation()) || RoomTo(Foe) > 850.f) { return false; }
	if (!bForce && CountNear(Foe->GetActorLocation(), 420.f) < 3 && !UGloamGuard::IsLarge(*Foe)) { return false; }
	HarpoonWay = (Foe->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	HarpoonsLeft = Trained.TideShots;
	HarpoonRest = 0.25f;
	BusyLeft = 0.25f + TideEvery * Trained.TideShots;
	SetActorRotation(FRotator(0.f, static_cast<float>(HarpoonWay.Rotation().Yaw), 0.f));
	GloamKitLib::Say(this, EGloamCue::BowVolley, GetActorLocation(), 0.7f);
	return true;
}

void AGloamCompanion::StepHarpoons(float DeltaTime)
{
	using namespace GloamCompanionSkillsLocal;
	if (HarpoonsLeft <= 0) { return; }
	HarpoonRest -= DeltaTime;
	if (HarpoonRest > 0.f) { return; }
	HarpoonRest = TideEvery;
	--HarpoonsLeft;
	if (const AGloamFoe* Foe = Prey.Get(); MayStrike(Foe))
	{
		HarpoonWay = (Foe->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, HarpoonWay);
	}
	// A narrow fan: the first goes left, the last goes right.
	const float Fan = (static_cast<float>(HarpoonsLeft) - (Trained.TideShots - 1) * 0.5f) * 3.f;
	const FVector Way = FRotator(0.f, Fan, 0.f).RotateVector(HarpoonWay);
	SetActorRotation(FRotator(0.f, static_cast<float>(Way.Rotation().Yaw), 0.f));
	Play(EGloamAct::Throw, 0.3f, 0.2f);
	ThrowHarpoon(Way, 0.8f, false, true);
}

// ---------------------------------------------------------------- Corvin

bool AGloamCompanion::BorrowedLight(bool bForce)
{
	AGloamWizard* Me = Master();
	if (!Me->IsUp() || (!bForce && Me->HealthFraction() >= Trained.LightBelow) || FVector::DistSquared2D(Me->GetActorLocation(), GetActorLocation()) > FMath::Square(1100.0)) { return false; }
	Me->Heal(Me->GetMaxHealth() * Trained.LightMend);
	Play(EGloamAct::CastUp, 0.7f, 0.3f);
	BusyLeft = 0.4f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(HandAt(), Me->GetActorLocation(), 7.f, 0.4f, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Ember, GloamKitLib::FeetOf(Me) + FVector(0.0, 0.0, 30.0), FVector::UpVector, 16, 150.f, 0.7f);
		Fx->Cue(EGloamCue::LampLit, Me->GetActorLocation(), 1.1f);
	}
	return true;
}

bool AGloamCompanion::Unlinking(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	AGloamFoe* Foe = Nearest(Master()->GetActorLocation(), 1100.f, [this, bForce](const AGloamFoe& Each)
	{
		if (!IsSinger(Each) || !Sees(Each.GetActorLocation())) { return false; }
		if (bForce || Each.KeepsOthers()) { return true; }
		const AGloamBrain* Brain = BrainOf(Each);
		return Brain && Brain->GetMind() == EGloamMind::Windup;
	});
	AGloamBrain* Brain = Foe ? BrainOf(*Foe) : nullptr;
	if (!Brain) { return false; }
	Play(EGloamAct::CastOne, 0.6f, 0.3f);
	BusyLeft = 0.4f;
	SetActorRotation(FRotator(0.f, static_cast<float>((Foe->GetActorLocation() - GetActorLocation()).Rotation().Yaw), 0.f));
	// A priest lets go of all his wicks when he staggers, and a song that is cut short does nothing.
	Brain->Stun(1.5f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(HandAt(), Foe->GetActorLocation(), 9.f, 0.35f, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Smoke, Foe->GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 12, 120.f, 0.6f);
		Fx->Cue(EGloamCue::GutterOut, Foe->GetActorLocation(), 1.2f);
	}
	return true;
}

bool AGloamCompanion::GoodNight(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const FVector Here = GetActorLocation();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const int32 Count = CountNear(Here, NightRadius);
	if (!Mode || (!bForce && Count < 4 && !(Count >= 2 && Master()->HealthFraction() < 0.35f))) { return false; }
	Play(EGloamAct::CastBoth, 0.8f, 0.35f);
	BusyLeft = 0.5f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Ring(GloamKitLib::Flat(Here), NightRadius, 0.45f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Smoke, GloamKitLib::Flat(Here) + FVector(0.0, 0.0, 40.0), FVector::UpVector, 30, 330.f, 1.f, 2.2f, FLinearColor(0.05f, 0.05f, 0.08f));
		Fx->Cue(EGloamCue::GutterOut, Here, 0.7f);
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!MayStrike(Foe) || FVector::DistSquared2D(Foe->GetActorLocation(), Here) > FMath::Square(NightRadius)) { continue; }
		// Whoever sees nothing breaks off, and what it does strike in the dark hardly ever lands. A boss only blinks.
		const bool bBoss = GloamKitLib::IsBoss(Foe);
		if (!bBoss) { if (AGloamBrain* Brain = BrainOf(*Foe)) { Brain->CutMove(); } }
		Foe->Weaken(bBoss ? 0.35f : 0.9f, Trained.NightSeconds);
		if (Fx) { Fx->Motes(EGloamMote::Smoke, Foe->GetActorLocation() + FVector(0.0, 0.0, 50.0), FVector::UpVector, 6, 60.f, 0.6f, 1.4f, FLinearColor(0.04f, 0.04f, 0.07f)); }
	}
	return true;
}

// ---------------------------------------------------------------- Biscuit

bool AGloamCompanion::FetchThings(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	if (bFetching || (!bForce && (Prey.IsValid() || SinceFight < 1.5f))) { return false; }
	const FVector Home = GloamKitLib::FeetOf(Master());
	double Closest = FMath::Square(static_cast<double>(Trained.FetchReach));
	bool bFound = false;
	for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It)
	{
		// Only what is picked up by walking over it. Gear is the hero's own choice.
		if (It->CanUse() || It->IsActorBeingDestroyed()) { continue; }
		const FVector At = GloamKitLib::Flat(It->GetActorLocation());
		const double Gap = FVector::DistSquared2D(At, Home);
		if (Gap > Closest || Gap < FMath::Square(220.0) || !GloamKitLib::OpenBetween(this, Home, At)) { continue; }
		Closest = Gap;
		FetchAt = At;
		bFound = true;
	}
	if (!bFound) { return false; }
	bFetching = true;
	FetchTime = 4.f;
	Say(EGloamVoice::Alert);
	return true;
}

void AGloamCompanion::StepFetch(float DeltaTime)
{
	FetchTime -= DeltaTime;
	const FVector Here = GloamKitLib::FeetOf(this);
	if (FVector::DistSquared2D(Here, FetchAt) < FMath::Square(95.0))
	{
		// He carries what lies there as far as he can throw it, which is all the way.
		if (GloamKitLib::DrawLoose(this, FetchAt, 280.f, GloamKitLib::FeetOf(Master())) > 0) { Say(EGloamVoice::Idle); }
		bFetching = false;
		(FetchSlot >= 0 ? SkillClock[FetchSlot] : MagpieRest) = 0.6f;      // straight on to the next one
		return;
	}
	if (FetchTime <= 0.f || StuckFor > 0.8f)
	{
		bFetching = false;
		StuckFor = 0.f;
		return;
	}
	Go(FetchAt, RunSpeed(), DeltaTime);
}

bool AGloamCompanion::Herd(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	const AGloamFoe* Foe = Prey.Get();
	if (!MayStrike(Foe) || !Sees(Foe->GetActorLocation())) { return false; }
	const FVector Middle = MiddleOfFoes(Foe->GetActorLocation(), HerdRadius);
	if (!bForce && CountNear(Middle, HerdRadius) < 4) { return false; }
	HerdAt = Middle;
	HerdLeft = HerdSeconds;
	const FVector Out = GloamKitLib::FeetOf(this) - Middle;
	HerdAngle = static_cast<float>(Out.Rotation().Yaw);
	Say(EGloamVoice::Alert);
	return true;
}

void AGloamCompanion::StepHerd(float DeltaTime)
{
	using namespace GloamCompanionSkillsLocal;
	HerdLeft -= DeltaTime;
	const FVector Here = GloamKitLib::FeetOf(this);
	HerdAngle += 360.f / HerdSeconds * DeltaTime * -Side;
	const FVector Goal = HerdAt + FRotator(0.f, HerdAngle, 0.f).Vector() * (HerdRadius * 0.75f);
	const FVector Way = (Goal - Here).GetSafeNormal2D();
	if (!Way.IsNearlyZero())
	{
		GetCharacterMovement()->MaxWalkSpeed = 1400.f * SpeedFactor();
		AddMovementInput(GloamKitLib::Steer(this, Here, Way, 90.f, Side < 0.f), 1.f);
		Turn(Way, DeltaTime * 2.f);
	}
	StuckFor = 0.f;
	Nearest(HerdAt, HerdRadius * 1.15f, [this, DeltaTime](const AGloamFoe& Each)
	{
		const FVector In = HerdAt - GloamKitLib::FeetOf(&Each);
		if (GloamKitLib::CanBeMoved(&Each) && In.SizeSquared2D() > FMath::Square(95.0))
		{
			GloamKitLib::Carry(const_cast<AGloamFoe*>(&Each), In.GetSafeNormal2D() * (HerdPull * DeltaTime));
		}
		return false;
	});
	if (HerdLeft > 0.f) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(HerdAt, 200.f, 0.3f, EGloamElement::Force); }
	Say(EGloamVoice::Alert);
}

bool AGloamCompanion::Howl(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamFoe* Foe = Prey.Get();
	if (!Hero || HowlLeft > 0.f) { return false; }
	if (!bForce && (!MayStrike(Foe) || (CountNear(Master()->GetActorLocation(), 700.f) < 3 && !UGloamGuard::IsLarge(*Foe)))) { return false; }
	HowlSpeed.Stat = EGloamStat::MoveSpeed;
	HowlSpeed.Value = 0.10f;
	// Damage lines add up before they multiply, so eight in a hundred more is a share of what the hero has now.
	HowlHarm.Stat = EGloamStat::SpellPower;
	HowlHarm.Value = 0.08f * FMath::Clamp(Hero->Sheet().ElementScale[GloamIndex(EGloamElement::Force)], 1.f, 50.f);
	HowlLeft = Trained.HowlSeconds;
	Hero->AddBoon(HowlSpeed);
	Hero->AddBoon(HowlHarm);
	BusyLeft = 0.7f;
	if (Puppet) { Puppet->Play(EGloamPose::Cast, 0.6f); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GloamKitLib::FeetOf(this), 420.f, 0.6f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Glint, Master()->GetActorLocation(), FVector::UpVector, 16, 170.f, 0.8f);
		Fx->Cue(EGloamCue::HoundBark, GetActorLocation(), 0.7f);
	}
	return true;
}

void AGloamCompanion::EndHowl()
{
	using namespace GloamCompanionSkillsLocal;
	HowlLeft = 0.f;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	// A new floor has cleared all boons already; then there is nothing to take back.
	for (const FGloamAffix* Each : { &HowlSpeed, &HowlHarm })
	{
		FGloamAffix Back = *Each;
		Back.Value = -Back.Value;
		int32 Given = 0;
		for (const FGloamAffix& Boon : Hero->Boons()) { Given += SameBoon(Boon, *Each) ? 1 : SameBoon(Boon, Back) ? -1 : 0; }
		if (Given > 0) { Hero->AddBoon(Back); }
	}
}

// ---------------------------------------------------------------- Old Nan

float AGloamCompanion::HarmShare(AGloamWizard& Me, const FGloamHit& Hit, float Amount)
{
	if (Who == EGloamCompanion::Young) { return YoungHarmShare(Me, Amount); }
	if (Who != EGloamCompanion::OldNan || !IsUp() || !IsAlong() || SkillLeft(0) > 0.f || Amount < Me.GetMaxHealth() * Trained.ShellFrom) { return 1.f; }
	if (FVector::DistSquared2D(Me.GetActorLocation(), GetActorLocation()) > FMath::Square(1000.0)) { return 1.f; }
	// She feels it in her next moment: a blow within a blow would turn both about.
	ShellOwed += Amount * 0.5f;
	HeroHeld += Amount * 0.5f;
	Began(0);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(Me.GetActorLocation(), GetActorLocation(), 8.f, 0.3f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Chip, Me.GetActorLocation(), FVector::UpVector, 10, 230.f, 0.9f);
		Fx->Cue(EGloamCue::GuardHit, Me.GetActorLocation(), 0.6f);
	}
	return 0.5f;
}

void AGloamCompanion::StepLamp(float DeltaTime)
{
	using namespace GloamCompanionSkillsLocal;
	const uint8 Shows = LampShows();
	if (Shows == 0) { return; }
	LampLeft -= DeltaTime;
	if (LampLeft > 0.f) { return; }
	LampLeft = LampEvery;
	UGloamFx* Fx = UGloamFx::Get(this);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Fx || !Mode || !Mode->IsFloorReady()) { return; }
	UGloamCompanionKeeper::Glimpse(*Mode, GetActorLocation(), LampReach, [Fx, Shows](const FVector& At, UGloamCompanionKeeper::EGlimpse What)
	{
		if ((Shows >> static_cast<uint8>(What) & 1) == 0) { return; }
		switch (What)
		{
		case UGloamCompanionKeeper::EGlimpse::Hidden:
			Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 90.0), FVector::UpVector, 12, 70.f, 1.f, 1.3f, FLinearColor(1.f, 0.82f, 0.45f));
			break;
		case UGloamCompanionKeeper::EGlimpse::Trap:
			Fx->Motes(EGloamMote::Spark, At + FVector(0.0, 0.0, 15.0), FVector::UpVector, 8, 90.f, 0.9f, 1.f, FLinearColor(1.f, 0.55f, 0.35f));
			break;
		case UGloamCompanionKeeper::EGlimpse::Buried:
			Fx->Ring(At, 90.f, 0.9f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 5, 80.f, 0.8f);
			break;
		}
	});
}

bool AGloamCompanion::Snip(bool bForce)
{
	using namespace GloamCompanionSkillsLocal;
	AGloamFoe* Foe = Prey.Get();
	if (!MayStrike(Foe) || RoomTo(Foe) > GloamCompanions::Row(Who).Reach + 30.f || !Sees(Foe->GetActorLocation())) { return false; }
	UGloamTraits* Traits = FGloamFoeHand::Traits(*Foe);
	const bool bPlated = Traits && Traits->Has(EGloamTrait::Plated);
	const bool bShield = Foe->GetKind() == EGloamFoeKind::ShieldBailiff;
	// Not on the last breath of something small.
	if (!bForce && !bPlated && !bShield && !UGloamGuard::IsLarge(*Foe) && Foe->HealthFraction() < 0.5f) { return false; }
	const FVector Way = (Foe->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	SetActorRotation(FRotator(0.f, static_cast<float>(Way.Rotation().Yaw), 0.f));
	BusyLeft = 0.6f;
	if (Puppet) { Puppet->Play(EGloamPose::Strike, 0.4f); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = Foe->GetActorLocation() - Way * GloamKitLib::RadiusOf(Foe);
		Fx->Arc(GloamKitLib::FeetOf(this) + FVector(0.0, 0.0, 60.0), Way, 150.f, 80.f, 0.16f, EGloamElement::Force);
		Fx->Sparks(At, Way, 14, EGloamElement::Force);
		Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 10, 260.f, 0.8f);
		Fx->Cue(EGloamCue::KnifeCross, At, 0.6f);
		if (bPlated || bShield) { Fx->Cue(EGloamCue::SmashWood, At, 0.7f); }
	}
	if (bPlated)
	{
		// Plates give in after a number of blows. Her claw counts for all of them.
		FGloamHit Bite;
		Bite.Amount = 1.f;
		Bite.Origin = GetActorLocation();
		for (int32 Count = 0; Count < 8; ++Count) { Traits->Filter(Bite, 1.f, this); }
	}
	if (AGloamBrain* Brain = bShield ? BrainOf(*Foe) : nullptr) { Brain->Stun(2.f); }      // his door goes down with him
	Hurt(Foe, Trained.SnipHarm, EGloamElement::Force, 120.f, true, 15.f);
	return true;
}
