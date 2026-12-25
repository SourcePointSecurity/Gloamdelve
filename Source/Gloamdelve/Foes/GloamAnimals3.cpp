#include "GloamAnimals3.h"

#include "GloamAssets.h"
#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GloamAnimals3Local
{
	using GloamFoeTools::Seated;

	constexpr float JellyRing = 330.f;
	constexpr float ThreadRadius = 60.f;
	constexpr float StingRadius = 230.f;
	constexpr float StingWarning = 0.95f;           // half a second to see it, then 158 to walk: 0.82

	constexpr float ChargeSpeed = 1100.f;
	constexpr float ChargeLength = 1000.f;
	constexpr float PawSeconds = 0.8f;
	constexpr float WallStun = 1.5f;
	constexpr float BoarHalf = 58.f;            // GloamTables: its radius

	constexpr float SchoolReach = 900.f;
	constexpr float DartLength = 520.f;
	constexpr float DartWarning = 0.7f;
	constexpr float MirrorShare = 0.5f;         // what is left of a blow in the colour they wear

	constexpr float OwlHigh = 460.f;
	constexpr float SwoopFar = 900.f;
	constexpr float SwoopWarning = 0.9f;
	constexpr float SwoopHalf = 44.f;

	// Half a second to see the mark, then the walk. All of these can wear Overwound, and it never takes the warning below this.
	constexpr float StingLeast = GloamFair::Needs(GloamFair::OutOfCircle(StingRadius) - 50.f - GloamFair::HeroRadius);
	constexpr float PawLeast = GloamFair::Needs(GloamFair::OutOfRush(BoarHalf, 6.f));
	constexpr float DartLeast = GloamFair::Needs(GloamFair::OutOfRush(22.f + 38.f, 6.f));
	constexpr float SwoopLeast = GloamFair::Needs(GloamFair::OutOfRush(SwoopHalf, 6.f));
	static_assert(StingWarning >= StingLeast, "Sting: 158 to walk: 0.82; nobody stands inside the jelly");
	static_assert(PawSeconds >= PawLeast, "Charge: 96 to walk: 0.69");
	static_assert(DartWarning >= DartLeast, "Darting school: 98 to walk: 0.70, and it needs time to arrive");
	static_assert(SwoopWarning >= SwoopLeast, "Swoop: 82 to walk: 0.66");
}

// ---------------------------------------------------------------- Bell Jelly

AGloamBellJelly::AGloamBellJelly(const FObjectInitializer& Init) : Super(Init) { FarLimit = 340.f; }

void AGloamBellJelly::BuildBody()
{
	using namespace GloamAnimals3Local;
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	PulseClock = Dice.FRandRange(0.f, 6.f);
	Puppet->SetGait(EGloamGait::Float, 200.f, Row.Speed);
	Puppet->Style.LeanShare = 1.8f;
	Puppet->Style.Twist = 0.f;
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 118.f));
	// The bell has its own joint, so that this class can make it beat.
	Puppet->AddJoint(TEXT("Bell"), TEXT("Body"), FVector::ZeroVector);
	Puppet->AddPiece(TEXT("Bell"), TEXT("SM_JellyBell"), Seated(FVector::ZeroVector, FVector(0.f, 0.f, 3.2f)));
	for (int32 i = 0; i < 4; ++i)
	{
		const FName Arm(*FString::Printf(TEXT("HangArm%d"), i + 1));
		const FVector Out = GloamFoeTools::Way(45.f + 90.f * i);
		Puppet->AddJoint(Arm, TEXT("Body"), FVector(Out.X * 11.0, Out.Y * 11.0, -4.0), FRotator(6.f * static_cast<float>(Out.X), 45.f + 90.f * i, 0.f));
		Puppet->AddPiece(Arm, TEXT("SM_JellyArm"), Seated(FVector::ZeroVector, FVector(-0.1f, 0.7f, 0.3f)));
		Puppet->AddSpring(Arm, FVector(0.f, 0.f, -60.f), 40.f, 5.f, 5.f);
	}
	for (int32 i = 0; i < 8; ++i)
	{
		const FName Thread(*FString::Printf(TEXT("Hang%d"), i + 1));
		const FVector Out = GloamFoeTools::Way(45.f * i);
		Puppet->AddJoint(Thread, TEXT("Body"), FVector(Out.X * 43.0, Out.Y * 43.0, -14.0), FRotator(0.f, 45.f * i, 0.f));
		Puppet->AddPiece(Thread, TEXT("SM_JellyThread"), Seated(FVector::ZeroVector, FVector(0.1f)));
		Puppet->AddSpring(Thread, FVector(0.f, 0.f, -80.f), 24.f, 3.4f, 7.f);
	}
}

bool AGloamBellJelly::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	using namespace GloamAnimals3Local;
	Out.bFaceTravel = false;
	if (DriftLeft > 0.f)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const FVector Off = -FacingTo(Target->GetActorLocation());
		Out.Way = !Mode || Mode->IsWalkable(GetActorLocation() + Off * 130.0) ? Off : GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 500.f, RoundWay);
		return true;
	}
	if (!bClear || Distance > 800.f)
	{
		Out.bPath = true;
		return true;
	}
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, JellyRing, RoundWay);
	Out.Pace = 0.75f;
	return true;
}

bool AGloamBellJelly::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamAnimals3Local;
	if (DriftLeft > 0.f || !bClear) { return false; }
	if (Distance > (bAngry ? 420.f : 190.f)) { return false; }
	Out.Windup = Unhurried(StingWarning, StingLeast);
	Out.Strike = 0.3f;
	Out.Recover = 0.8f;
	Out.Cooldown = Dice.FRandRange(1.8f, 2.8f);
	return true;
}

void AGloamBellJelly::WindupBegan(const FGloamFoeMove& Move)
{
	bAngry = false;
	AimPoint = Feet();
	WarnCircle(AimPoint, GloamAnimals3Local::StingRadius, Move.Windup);
	Swell = 0.01f;
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.4f); }
}

void AGloamBellJelly::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamAnimals3Local;
	Swell = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(AimPoint, StingRadius, 0.28f, EGloamElement::Volt);
		for (int32 i = 0; i < 6; ++i)
		{
			Fx->Motes(EGloamMote::Spark, AimPoint + GloamFoeTools::Way(i * 60.f) * 90.f + FVector(0.0, 0.0, 30.0), GloamFoeTools::Way(i * 60.f), 5, 420.f, 0.3f);
		}
		Fx->Cue(EGloamCue::FoeStrike, AimPoint, 1.4f);
	}
	StrikeCircle(AimPoint, StingRadius, MakeHit(1.f, EGloamElement::Volt, 260.f));
}

void AGloamBellJelly::HurtShown(const FGloamHit& Hit, float Amount)
{
	Super::HurtShown(Hit, Amount);
	const AGloamBrain* Brain = GetBrain();
	if (!Hit.bStatus || (Brain && Brain->IsAttacking())) { return; }     // burning does not count as being struck
	DriftLeft = FMath::Max(DriftLeft, 0.9f);
	bAngry = true;
}

void AGloamBellJelly::AwakeTick(float DeltaTime)
{
	using namespace GloamAnimals3Local;
	DriftLeft = FMath::Max(DriftLeft - DeltaTime, 0.f);
	PulseClock += DeltaTime * (DriftLeft > 0.f ? 9.f : 3.2f);
	const AGloamBrain* Brain = GetBrain();
	const bool bStings = Brain && Brain->GetMind() == EGloamMind::Windup;
	Swell = bStings ? FMath::Min(Swell + DeltaTime * 1.5f, 1.f) : FMath::Max(Swell - DeltaTime * 4.f, 0.f);
	if (USceneComponent* Bell = Puppet->FindJoint(TEXT("Bell")))
	{
		const float Beat = FMath::Sin(PulseClock) * 0.07f;
		Bell->SetRelativeScale3D(FVector(1.f + Beat + 0.28f * Swell, 1.f + Beat + 0.28f * Swell, 1.f - Beat * 1.5f - 0.22f * Swell));
	}
	ThreadLeft -= DeltaTime;
	if (ThreadLeft > 0.f) { return; }
	ThreadLeft = 1.15f;
	const AGloamWizard* Hero = GetHeroUp();
	if (!Hero || FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) > FMath::Square(1000.0)) { return; }
	AGloamFoePatch::Lay(this, Feet(), ThreadRadius, 2.6f, MakeHit(0.3f, EGloamElement::Volt), true);
}

// ---------------------------------------------------------------- Rust Boar

AGloamRustBoar::AGloamRustBoar(const FObjectInitializer& Init) : Super(Init) { FarLimit = 520.f; }

void AGloamRustBoar::BuildBody()
{
	using namespace GloamAnimals3Local;
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Walk, 175.f, Row.Speed);
	Puppet->Style.StepHeight = 15.f;
	Puppet->Style.FootWeight = 0.45f;
	Puppet->Style.Breath = 1.8f;
	Puppet->Style.Twist = 0.2f;
	Puppet->Style.HeadYaw = 40.f;
	Puppet->Style.JawOpen = 18.f;
	Puppet->Style.Loose = 0.05f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 74.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_BoarChest"), Seated(FVector(14.f, 0.f, 2.f), FVector(-17.3f, 0.7f, 3.5f)));
	Puppet->AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-14.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Spine1"), TEXT("SM_BoarHaunch"), Seated(FVector(-26.f, 0.f, -3.f), FVector(-3.7f, -2.6f, -2.7f)));
	Puppet->AddSpring(TEXT("Spine1"), FVector(-60.f, 0.f, 0.f), 220.f, 18.f, 2.f);
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(54.f, 0.f, -2.f), FRotator(-10.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_BoarHead"), Seated(FVector(24.f, 0.f, 0.f), FVector(-9.4f, 0.f, -1.6f)));
	Puppet->AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(18.f, 0.f, -14.f), FRotator(-8.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Jaw"), TEXT("SM_BoarJaw"), Seated(FVector(16.f, 0.f, -4.f), FVector(-6.1f, 0.f, -4.f)));
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float Right = (i == 0 || i == 3) ? -1.f : 1.f;      // diagonal pairs trot together
		const bool bLeft = Right < 0.f;
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		Puppet->AddJoint(Leg, bFront ? TEXT("Body") : TEXT("Spine1"),
			bFront ? FVector(32.f, 22.f * Right, -10.f) : FVector(-34.f, 20.f * Right, -8.f), FRotator(bFront ? -18.f : 26.f, 0.f, 0.f));
		Puppet->AddPiece(Leg, bFront ? TEXT("SM_BoarArm") : TEXT("SM_BoarThigh"),
			Seated(FVector::ZeroVector, bFront ? FVector(-5.2f, 0.f, 5.f) : FVector(-2.8f, -0.7f, 4.7f), bLeft), bLeft);
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, bFront ? -31.f : -34.f), FRotator(bFront ? 24.f : -40.f, 0.f, 0.f));
		Puppet->AddPiece(Knee, bFront ? TEXT("SM_BoarFore") : TEXT("SM_BoarShank"),
			Seated(FVector::ZeroVector, bFront ? FVector(0.5f, 0.f, 0.2f) : FVector(0.1f, 0.f, 1.7f), bLeft), bLeft);
	}
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-66.f, 0.f, 8.f), FRotator(40.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail1"), TEXT("SM_BoarTail"), Seated(FVector(-15.f, 0.f, 0.f), FVector(-2.9f, 0.f, 0.2f)));
}

bool AGloamRustBoar::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bClear || Distance > 850.f)
	{
		Out.bPath = true;
		return true;
	}
	// Keeps a run-up between itself and the hero.
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 560.f, RoundWay);
	Out.Pace = 0.55f;
	return true;
}

bool AGloamRustBoar::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamAnimals3Local;
	if (!bClear || Distance > 860.f) { return false; }
	Out.Windup = Unhurried(PawSeconds, PawLeast);
	Out.Strike = ChargeLength / ChargeSpeed;
	Out.Recover = 0.8f;
	Out.Cooldown = Dice.FRandRange(1.6f, 2.6f);
	Out.bToken = true;
	return true;
}

void AGloamRustBoar::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamAnimals3Local;
	RunWay = FacingTo(AimPoint);
	SetActorRotation(FRotator(0.f, static_cast<float>(RunWay.Rotation().Yaw), 0.f));
	WarnLine(Feet(), StopAtWall(Feet(), RunWay, ChargeLength), BoarHalf * 2.f, Move.Windup);
	PawLeft = Move.Windup;
	PawBeat = 0.f;
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.7f); }
}

void AGloamRustBoar::StrikeBegan(const FGloamFoeMove& Move)
{
	bLanded = false;
	PawLeft = 0.f;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Puppet->SetTurn(FRotator(-9.f, 0.f, 0.f));      // head down
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::ChargeRush, GetActorLocation(), 0.8f); }
}

void AGloamRustBoar::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamAnimals3Local;
	const float Stride = ChargeLength / FMath::Max(Move.Strike, 0.1f) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f);
	const FVector Nose = Feet() + RunWay * (GetSimpleCollisionRadius() + 25.f);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	const int32 Broke = Mode ? Mode->SmashCircle(Nose, 55.f, this) : 0;
	const bool bFree = Glide(this, RunWay * Stride, false);
	if (Fx && FMath::Fmod(Elapsed, 0.09f) < DeltaTime)
	{
		Fx->Motes(EGloamMote::Dust, Feet() + FVector(0.0, 0.0, 8.0), FVector::UpVector - RunWay, 6, 240.f, 0.7f, 1.4f);
	}
	AGloamCreature* Victim = Quarry();
	if (!bLanded && Victim && GapTo(Victim) < 6.f && SeesPoint(Victim->GetActorLocation()))
	{
		bLanded = true;
		StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 640.f));
	}
	if (bFree || Broke > 0) { return; }
	// A wall. It rings in its head for a while.
	if (Fx)
	{
		Fx->Motes(EGloamMote::Chip, Nose + FVector(0.0, 0.0, 60.0), FVector::UpVector - RunWay, 16, 380.f, 0.7f, 1.2f);
		Fx->Motes(EGloamMote::Dust, Nose + FVector(0.0, 0.0, 50.0), -RunWay, 16, 260.f, 0.9f, 1.8f);
		Fx->Cue(EGloamCue::MaulHit, Nose, 0.8f);
	}
	Puppet->Flinch(-RunWay, 1.f);
	Stagger(WallStun, true);
}

void AGloamRustBoar::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	PawLeft = 0.f;
	Puppet->SetTurn(FRotator::ZeroRotator);
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	RoundWay = -RoundWay;
}

void AGloamRustBoar::AwakeTick(float DeltaTime)
{
	if (PawLeft <= 0.f) { return; }
	PawLeft -= DeltaTime;
	PawBeat -= DeltaTime;
	if (PawBeat > 0.f) { return; }
	PawBeat = 0.24f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, Feet() + RunWay * 30.f + FVector(0.0, 0.0, 6.0), -RunWay + FVector::UpVector * 0.6, 7, 280.f, 0.4f, 1.3f);
		Fx->Footstep(Feet() + RunWay * 30.f, EGloamSurface::Stone, 0.7f);
	}
}

// ---------------------------------------------------------------- Mirror Eelets

AGloamMirrorEelet::AGloamMirrorEelet(const FObjectInitializer& Init) : Super(Init) { FarLimit = 380.f; }

void AGloamMirrorEelet::BuildBody()
{
	using namespace GloamAnimals3Local;
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Float, 120.f, Row.Speed);
	Puppet->Style.LeanShare = 1.6f;
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 44.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_EeletBody"), Seated(FVector::ZeroVector, FVector(0.f, 0.f, 1.9f)));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(12.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_EeletHead"), Seated(FVector(13.f, 0.f, 0.f), FVector(0.3f, 0.f, 2.2f)));
	Puppet->AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-12.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Spine1"), TEXT("SM_EeletBody"), Seated(FVector(-12.f, 0.f, 0.f), FVector(0.f, 0.f, 1.9f), false, 0.86f));
	Puppet->AddSpring(TEXT("Spine1"), FVector(-24.f, 0.f, 0.f), 120.f, 9.f, 20.f);
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-24.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail1"), TEXT("SM_EeletTail"), Seated(FVector(-16.f, 0.f, 0.f), FVector(-4.f, 0.f, 0.f)));
	Puppet->AddSpring(TEXT("Tail1"), FVector(-36.f, 0.f, 0.f), 90.f, 7.f, 28.f);
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Fin = bLeft ? TEXT("FinL") : TEXT("FinR");
		Puppet->AddJoint(Fin, TEXT("Body"), FVector(8.f, 4.f * Right, -1.f), FRotator(0.f, 0.f, 12.f * Right));
		Puppet->AddPiece(Fin, TEXT("SM_EeletFin"), Seated(FVector(0.f, 9.f * Right, 0.f), FVector(-0.9f, -0.3f, 0.f), bLeft), bLeft);
	}
}

void AGloamMirrorEelet::School(TArray<AGloamMirrorEelet*, TInlineAllocator<12>>& Out)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode)
	{
		Out.Add(this);
		return;
	}
	const FVector Here = GetActorLocation();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamMirrorEelet* Mate = Cast<AGloamMirrorEelet>(Entry.Get());
		if (!Mate || !Mate->IsUp() || !Mate->IsAwake()) { continue; }
		if (FVector::DistSquared2D(Here, Mate->GetActorLocation()) < FMath::Square(GloamAnimals3Local::SchoolReach)) { Out.Add(Mate); }
	}
	if (Out.Num() == 0) { Out.Add(this); }
}

bool AGloamMirrorEelet::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	TArray<AGloamMirrorEelet*, TInlineAllocator<12>> Mates;
	School(Mates);
	const int32 Place = Mates.IndexOfByKey(this);
	if (Place > 0)
	{
		// Two by two behind the first, a little out of line, all looking the same way.
		const AGloamMirrorEelet* First = Mates[0];
		const FVector Ahead = First->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FVector Side(-Ahead.Y, Ahead.X, 0.0);
		const int32 Line = (Place + 1) / 2;
		const float Aside = (Place % 2 == 0 ? 1.f : -1.f) * (38.f + 6.f * (Line % 2));
		const FVector Spot = First->GetActorLocation() - Ahead * (62.0 * Line) + Side * Aside;
		const FVector To = Spot - GetActorLocation();
		if (!SeesPoint(Spot))
		{
			Out.bPath = true;
			return true;
		}
		Out.Way = To.GetSafeNormal2D();
		Out.Pace = FMath::Clamp(static_cast<float>(To.Size2D()) / 110.f, 0.15f, 1.f);
		if (To.Size2D() < 45.0) { Out.Way = (Ahead * 0.8 + Out.Way * 0.4).GetSafeNormal2D(); Out.Pace = 0.7f; }
		return true;
	}
	if (!bClear || Distance > 800.f)
	{
		Out.bPath = true;
		return true;
	}
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 370.f, RoundWay);
	Out.Pace = 0.72f;                           // so the others keep up
	return true;
}

bool AGloamMirrorEelet::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamAnimals3Local;
	if (CalledLeft <= 0.f)
	{
		if (!bClear || Distance > DartLength) { return false; }
		TArray<AGloamMirrorEelet*, TInlineAllocator<12>> Mates;
		School(Mates);
		if (Mates[0] != this) { return false; }
	}
	Out.Windup = Unhurried(DartWarning, DartLeast);
	Out.Strike = 0.45f;
	Out.Recover = 0.35f;
	Out.Cooldown = Dice.FRandRange(2.2f, 3.2f);
	return true;
}

void AGloamMirrorEelet::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamAnimals3Local;
	if (CalledLeft <= 0.f)
	{
		// The first one turns, and the turn runs through the others one after the other.
		DartWay = FacingTo(AimPoint);
		TArray<AGloamMirrorEelet*, TInlineAllocator<12>> Mates;
		School(Mates);
		float Later = 0.f;
		for (AGloamMirrorEelet* Mate : Mates)
		{
			if (Mate == this) { continue; }
			AGloamBrain* Brain = Mate->GetBrain();
			if (!Brain || (Brain->GetMind() != EGloamMind::Chase && Brain->GetMind() != EGloamMind::Hold)) { continue; }
			Later += 0.07f;
			Mate->CalledLeft = Later + 0.5f;
			Mate->DartWay = DartWay;
			Brain->Urge(Later);
		}
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.6f); }
	}
	CalledLeft = 0.f;
	AimPoint = StopAtWall(Feet(), DartWay, DartLength);
	SetActorRotation(FRotator(0.f, static_cast<float>(DartWay.Rotation().Yaw), 0.f));
	WarnLine(Feet(), AimPoint, 58.f, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
}

void AGloamMirrorEelet::StrikeBegan(const FGloamFoeMove& Move)
{
	bLanded = false;
	Puppet->Play(EGloamPose::Strike, Move.Strike);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void AGloamMirrorEelet::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamAnimals3Local;
	Glide(this, DartWay * (DartLength / FMath::Max(Move.Strike, 0.1f)) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	AGloamCreature* Victim = Quarry();
	if (bLanded || BiteRest > 0.f || !Victim || GapTo(Victim) > 6.f || !SeesPoint(Victim->GetActorLocation())) { return; }
	bLanded = true;
	StrikeOne(Victim, MakeHit(1.f, bMirrors ? Mirrors : EGloamElement::Force, 60.f));
	TArray<AGloamMirrorEelet*, TInlineAllocator<12>> Mates;
	School(Mates);
	for (AGloamMirrorEelet* Mate : Mates) { Mate->BiteRest = 0.12f; }
}

void AGloamMirrorEelet::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	RoundWay = -RoundWay;
}

float AGloamMirrorEelet::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Amount <= 0.f) { return Amount; }
	const bool bKnown = bMirrors && Hit.Element == Mirrors;
	if (Hit.bStatus && !bKnown)
	{
		TArray<AGloamMirrorEelet*, TInlineAllocator<12>> Mates;
		School(Mates);
		for (AGloamMirrorEelet* Mate : Mates)
		{
			if (Mate->TurnLeft > 0.f) { continue; }
			Mate->Wanted = Hit.Element;
			Mate->TurnLeft = 0.6f;              // long enough to finish what one began
		}
	}
	if (!bKnown) { return Amount; }
	if (Hit.bStatus)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 4, 200.f, 0.9f, 1.f, GloamElementColour(Mirrors)); }
	}
	return Amount * GloamAnimals3Local::MirrorShare;
}

void AGloamMirrorEelet::AwakeTick(float DeltaTime)
{
	BiteRest = FMath::Max(BiteRest - DeltaTime, 0.f);
	CalledLeft = FMath::Max(CalledLeft - DeltaTime, 0.f);
	if (TurnLeft <= 0.f) { return; }
	TurnLeft -= DeltaTime;
	if (TurnLeft > 0.f) { return; }
	TurnLeft = 0.f;
	Mirrors = Wanted;
	bMirrors = true;
	if (!IsElite()) { ShowGlow(GloamElementColour(Mirrors), 1.1f); }
}

// ---------------------------------------------------------------- Star Owl

AGloamStarOwl::AGloamStarOwl(const FObjectInitializer& Init) : Super(Init) { FarLimit = 400.f; }

void AGloamStarOwl::BuildBody()
{
	using namespace GloamAnimals3Local;
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Float, 260.f, Row.Speed);
	Puppet->Style.FlapRate = 4.2f;
	Puppet->Style.FlapWidth = 26.f;
	Puppet->Style.LeanShare = 1.8f;
	Puppet->Style.HeadYaw = 90.f;
	Puppet->Style.HeadPitch = 60.f;
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 120.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_OwlBody"), Seated(FVector::ZeroVector, FVector(-5.3f, 0.f, 0.6f)));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(26.f, 0.f, 12.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_OwlHead"), Seated(FVector(8.f, 0.f, 4.f), FVector(0.5f, 0.f, 4.6f)));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Wing = bLeft ? TEXT("WingL") : TEXT("WingR");
		const FName Tip = bLeft ? TEXT("WingTipL") : TEXT("WingTipR");
		const FName Foot = bLeft ? TEXT("ClawL") : TEXT("ClawR");
		Puppet->AddJoint(Wing, TEXT("Body"), FVector(8.f, 13.f * Right, 9.f), FRotator(0.f, 0.f, -10.f * Right));
		Puppet->AddPiece(Wing, TEXT("SM_OwlWing"), Seated(FVector(0.f, 45.f * Right, 0.f), FVector(-4.5f, 1.8f, 0.7f), bLeft), bLeft);
		Puppet->AddJoint(Tip, Wing, FVector(2.f, 88.f * Right, 0.f), FRotator(0.f, 0.f, -8.f * Right));
		Puppet->AddPiece(Tip, TEXT("SM_OwlTip"), Seated(FVector(-2.f, 40.f * Right, 0.f), FVector(-7.2f, 0.f, 0.3f), bLeft), bLeft);
		Puppet->AddJoint(Foot, TEXT("Body"), FVector(4.f, 9.f * Right, -15.f), FRotator(-24.f, 0.f, 0.f));
		Puppet->AddPiece(Foot, TEXT("SM_OwlFoot"), Seated(FVector::ZeroVector, FVector(3.f, 0.f, 1.6f), bLeft), bLeft);
	}
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Body"), FVector(-26.f, 0.f, 4.f), FRotator(-6.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail1"), TEXT("SM_OwlTail"), Seated(FVector(-22.f, 0.f, 0.f), FVector(0.9f, 0.f, 0.2f)));
	Puppet->SetLift(-46.f);                     // asleep it sits on the floor

	Shade = NewObject<UStaticMeshComponent>(this);
	Shade->SetupAttachment(GetRootComponent());
	Shade->SetUsingAbsoluteLocation(true);
	Shade->SetUsingAbsoluteRotation(true);
	Shade->SetUsingAbsoluteScale(true);
	Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shade->SetGenerateOverlapEvents(false);
	Shade->SetCanEverAffectNavigation(false);
	Shade->SetCastShadow(false);
	Shade->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Shade, TEXT("SM_FxDisc")); }
	if (Shade->GetStaticMesh() && Shade->GetMaterial(0))
	{
		UGloamAssets::Paint(Shade->CreateDynamicMaterialInstance(0), FLinearColor(0.f, 0.f, 0.01f, 0.62f), 0.f);
	}
	Shade->SetVisibility(false);
}

void AGloamStarOwl::WokeUp()
{
	Super::WokeUp();
	LowLeft = 0.f;
	Climb();
}

void AGloamStarOwl::DozedOff()
{
	ComeDown(0.f);
	Puppet->SetLift(-46.f);
}

void AGloamStarOwl::Climb()
{
	if (IsBuried() || !IsUp()) { return; }
	Bury(true);                                 // out of reach for everybody; only this one stays visible
	Puppet->SetShown(true);
	Puppet->SetLift(GloamAnimals3Local::OwlHigh);
	UpFor = 0.f;
	if (Shade) { Shade->SetVisibility(true); }
	DrawShade();
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Feather, GetActorLocation(), FVector::UpVector, 5, 120.f, 0.9f); }
}

void AGloamStarOwl::ComeDown(float Seconds)
{
	Bury(false);
	Puppet->SetLift(-10.f);
	LowLeft = Seconds;
	if (Shade) { Shade->SetVisibility(false); }
}

void AGloamStarOwl::DrawShade()
{
	if (!Shade || !IsBuried()) { return; }
	// Large and soft from high up, smaller and darker the lower it comes.
	const float High = FMath::Clamp(Puppet->GetLift() / GloamAnimals3Local::OwlHigh, 0.f, 1.f);
	const float Wide = 1.5f + 0.7f * High;
	Shade->SetWorldTransform(FTransform(FRotator(0.f, static_cast<float>(GetActorRotation().Yaw), 0.f), Feet() + FVector(0.0, 0.0, 3.0), FVector(Wide * 0.55f, Wide, 0.4f)));
}

bool AGloamStarOwl::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!IsBuried())
	{
		// Low down it only wants to get away and up again.
		Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 420.f, RoundWay);
		Out.Pace = 0.4f;
		return true;
	}
	if (!bClear || Distance > 800.f)
	{
		Out.bPath = true;
		return true;
	}
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 390.f, RoundWay);
	Out.Pace = 0.8f;
	return true;
}

bool AGloamStarOwl::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!IsBuried() || UpFor < 1.3f || !bClear || Distance < 160.f || Distance > 620.f) { return false; }
	Out.Windup = Unhurried(GloamAnimals3Local::SwoopWarning, GloamAnimals3Local::SwoopLeast);
	Out.Strike = 0.75f;
	Out.Recover = 0.2f;
	Out.Cooldown = 0.4f;
	Out.bToken = true;
	return true;
}

void AGloamStarOwl::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamAnimals3Local;
	SwoopWay = FacingTo(AimPoint);
	const FVector End = StopAtWall(Feet(), SwoopWay, SwoopFar);
	SwoopLength = FMath::Max(static_cast<float>(FVector::Dist2D(Feet(), End)) - GetSimpleCollisionRadius(), 80.f);
	SetActorRotation(FRotator(0.f, static_cast<float>(SwoopWay.Rotation().Yaw), 0.f));
	WarnLine(Feet(), Feet() + SwoopWay * SwoopLength, SwoopHalf * 2.f, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	Puppet->SetLift(OwlHigh * 0.72f);
	Puppet->SetTurn(FRotator(-18.f, 0.f, 0.f));
	// No sound at all: its shadow and the mark are the warning.
}

void AGloamStarOwl::StrikeBegan(const FGloamFoeMove& Move)
{
	bLanded = false;
	Puppet->Play(EGloamPose::Strike, Move.Strike);
	Puppet->SetLift(-20.f);
	Puppet->SetTurn(FRotator(-30.f, 0.f, 0.f));
	Bury(false);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	if (Shade) { Shade->SetVisibility(false); }
}

void AGloamStarOwl::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	const float Whole = FMath::Max(Move.Strike, 0.1f);
	Glide(this, SwoopWay * (SwoopLength / Whole) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	if (Elapsed > Whole * 0.75f)
	{
		Puppet->SetLift(30.f);
		Puppet->SetTurn(FRotator(20.f, 0.f, 0.f));
	}
	AGloamCreature* Victim = Quarry();
	if (bLanded || !Victim || GapTo(Victim) > 6.f || !SeesPoint(Victim->GetActorLocation())) { return; }
	bLanded = true;
	StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 220.f));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Feather, Victim->GetActorLocation(), FVector::UpVector + SwoopWay, 9, 240.f, 0.8f); }
}

void AGloamStarOwl::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	Puppet->SetTurn(FRotator::ZeroRotator);
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	ComeDown(Dice.FRandRange(1.7f, 2.3f));      // the time to strike back
	RoundWay = -RoundWay;
}

void AGloamStarOwl::AwakeTick(float DeltaTime)
{
	const AActor* Target = TargetActor();
	const double Far = Target ? FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) : UE_BIG_NUMBER;
	if (IsBuried())
	{
		UpFor += DeltaTime;
		DrawShade();
		const AGloamBrain* Brain = GetBrain();
		if (Brain && Brain->IsAttacking()) { return; }
		// It does not hang over a hero for ever, and comes down when there is nobody to hunt.
		if (UpFor > 9.f || Far > 2400.0) { ComeDown(2.f); }
		return;
	}
	const AGloamBrain* Brain = GetBrain();
	const bool bFree = Brain && (Brain->GetMind() == EGloamMind::Chase || Brain->GetMind() == EGloamMind::Hold);
	if (!bFree) { return; }
	LowLeft -= DeltaTime;
	if (LowLeft <= 0.f && Far < 1600.0 && !IsRootedNow()) { Climb(); }
}

void AGloamStarOwl::Fall(AActor* Causer)
{
	if (Shade) { Shade->SetVisibility(false); }
	Puppet->SetTurn(FRotator::ZeroRotator);
	Super::Fall(Causer);
}
