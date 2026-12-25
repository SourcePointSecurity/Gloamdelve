#include "GloamAnimals.h"

#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

namespace GloamAnimalsLocal
{
	constexpr float HoundRing = 370.f;
	constexpr float LeapLength = 420.f;
	constexpr float ClawRadius = 170.f;
	constexpr float CrabTurned = 0.3f;          // what is left of a blow from the front
	constexpr float BurstRadius = 200.f;
	constexpr float EelStays = 1.2f;            // seconds above the floor after a burst
	constexpr float MothRing = 230.f;
	constexpr float EmberRadius = 70.f;
	constexpr int32 SpikeSlots = 16;            // every fourth is left out: twelve spikes, four gaps
	constexpr float RayRing = 480.f;
	constexpr float InkRadius = 110.f;

	// How long each warning must be, Overwound or not: half a second to look up, then the way out at 500.
	// Way out of a circle: radius - 22 + 32 from its middle. Out of a rush: both bodies (an elite's) and the gap at which it bites.
	using GloamFair::Needs;
	constexpr float LeapWindup = 0.7f;
	constexpr float LeapLeast = Needs(GloamFair::OutOfRush(40.f * GloamFair::EliteGrowth, 18.f));     // 98: 0.70 s
	constexpr float ClawWindup = 0.9f;
	constexpr float ClawLeast = Needs(GloamFair::OutOfCircle(ClawRadius));                            // 180: 0.86 s
	constexpr float EelWindup = 0.95f;          // was 0.7, of which 0.42 are the walk alone
	constexpr float EelLeast = Needs(GloamFair::OutOfCircle(BurstRadius));                            // 210: 0.92 s
	constexpr float DiveWindup = 0.68f;
	constexpr float DiveLeast = Needs(GloamFair::OutOfRush(26.f * GloamFair::EliteGrowth, 16.f));     // 79: 0.66 s
	// The gaps of the urchin's ring are 45 degrees wide. At 118 from it a gap has room for a hero (32 + 13 to each side), and
	// from its side, 82 out and between two gaps, the way there is 83.
	constexpr float BristleWindup = 0.75f;
	constexpr float BristleLeast = Needs(84.f);                                                       // 0.67 s
	constexpr float GlideWindup = 0.75f;
	constexpr float GlideLeast = Needs(GloamFair::OutOfRush(56.f * GloamFair::EliteGrowth, 6.f));     // 105: 0.71 s
	static_assert(LeapWindup >= LeapLeast && ClawWindup >= ClawLeast && EelWindup >= EelLeast, "Too short a warning");
	static_assert(DiveWindup >= DiveLeast && BristleWindup >= BristleLeast && GlideWindup >= GlideLeast, "Too short a warning");
	const FLinearColor Silt(0.32f, 0.36f, 0.36f);
	const FLinearColor Ink(0.03f, 0.03f, 0.07f);

	// Around a point at a distance, never into a wall.
	FVector Circle(const AGloamFoe& Foe, const FVector& Centre, float Distance, float Ring, float& RoundWay)
	{
		const FVector Here = Foe.GetActorLocation();
		const FVector Out = (Here - Centre).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
		for (int32 Try = 0; Try < 2; ++Try)
		{
			const FVector Side(-Out.Y * RoundWay, Out.X * RoundWay, 0.0);
			const FVector Way = (Side + Out * FMath::Clamp((Ring - Distance) / 130.f, -1.2f, 1.2f)).GetSafeNormal2D();
			if (!Mode || Mode->IsWalkable(Here + Way * 130.0)) { return Way; }
			RoundWay = -RoundWay;
		}
		return -Out;                            // walled in on both sides: come closer
	}
}

// ---------------------------------------------------------------- Kelp Hound

AGloamKelpHound::AGloamKelpHound(const FObjectInitializer& Init) : Super(Init) { FarLimit = 300.f; }

void AGloamKelpHound::BuildBody()
{
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Walk, 190.f, Row.Speed);
	Puppet->Style.StepHeight = 17.f;
	Puppet->Style.LeanShare = 1.4f;
	Puppet->Style.Breath = 1.5f;
	Puppet->Style.Twist = 0.35f;
	Puppet->Style.HeadYaw = 70.f;
	Puppet->Style.JawOpen = 34.f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 62.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_KelpChest"), FTransform(FVector(16.f, 0.f, 1.f)));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_KelpMane"), FTransform(FVector(24.f, 0.f, 12.f)));
	Puppet->AddJoint(TEXT("Spine1"), TEXT("Body"), FVector(-8.f, 0.f, 2.f));
	Puppet->AddPiece(TEXT("Spine1"), TEXT("SM_KelpHaunch"), FTransform(FVector(-24.f, 0.f, -2.f)));
	Puppet->AddSpring(TEXT("Spine1"), FVector(-44.f, 0.f, 0.f), 170.f, 15.f, 5.f);

	Puppet->AddJoint(TEXT("Neck"), TEXT("Body"), FVector(38.f, 0.f, 9.f), FRotator(30.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Neck"), TEXT("SM_KelpNeck"), FTransform(FVector(11.f, 0.f, 0.f)));
	Puppet->AddJoint(TEXT("Head"), TEXT("Neck"), FVector(27.f, 0.f, 4.f), FRotator(-34.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_KelpHead"), FTransform(FVector(16.f, 0.f, 3.f)));
	Puppet->AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(6.f, 0.f, -6.f));
	Puppet->AddPiece(TEXT("Jaw"), TEXT("SM_KelpJaw"), FTransform(FVector(14.f, 0.f, -3.f)));

	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float Right = (i == 0 || i == 3) ? -1.f : 1.f;      // diagonal pairs trot together
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		Puppet->AddJoint(Leg, bFront ? TEXT("Body") : TEXT("Spine1"),
			bFront ? FVector(26.f, 12.f * Right, -4.f) : FVector(-28.f, 11.f * Right, -2.f), FRotator(bFront ? -22.f : 28.f, 0.f, 0.f));
		Puppet->AddPart(Leg, bFront ? TEXT("SM_KelpArm") : TEXT("SM_KelpThigh"), Right < 0.f);
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, bFront ? -30.f : -32.f), FRotator(bFront ? 28.f : -42.f, 0.f, 0.f));
		Puppet->AddPart(Knee, bFront ? TEXT("SM_KelpFore") : TEXT("SM_KelpShank"), Right < 0.f);
	}

	Puppet->AddJoint(TEXT("Tail1"), TEXT("Spine1"), FVector(-51.f, 0.f, 8.f), FRotator(24.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail1"), TEXT("SM_KelpTail"), FTransform(FVector(-15.f, 0.f, 0.f)));
	Puppet->AddJoint(TEXT("Tail2"), TEXT("Tail1"), FVector(-31.f, 0.f, 0.f), FRotator(-12.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail2"), TEXT("SM_KelpTail"), FTransform(FQuat::Identity, FVector(-13.f, 0.f, 0.f), FVector(0.85f)));
	Puppet->AddJoint(TEXT("Tail3"), TEXT("Tail2"), FVector(-26.f, 0.f, 0.f), FRotator(-14.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail3"), TEXT("SM_KelpTail"), FTransform(FQuat::Identity, FVector(-10.f, 0.f, 0.f), FVector(0.65f)));
}

bool AGloamKelpHound::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	using namespace GloamAnimalsLocal;
	if (!bClear || Distance > 640.f)
	{
		Out.bPath = true;
		return true;
	}
	Out.Way = Circle(*this, Target->GetActorLocation(), Distance, HoundRing, RoundWay);
	Out.Pace = 0.7f;
	// Give way to the one running ahead, so the pack closes the ring instead of queueing.
	const FVector Here = GetActorLocation();
	if (const AGloamGameMode* Mode = AGloamGameMode::Get(this))
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			const AGloamFoe* Other = Entry.Get();
			if (!Other || Other == this || !Other->IsUp() || Other->GetKind() != GetKind()) { continue; }
			const FVector To = Other->GetActorLocation() - Here;
			if (To.Size2D() < 260.0 && (To.GetSafeNormal2D() | Out.Way) > 0.4)
			{
				if (To.Size2D() < 150.0) { RoundWay = -RoundWay; }
				Out.Pace = 0.35f;
				break;
			}
		}
	}
	return true;
}

bool AGloamKelpHound::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > GloamAnimalsLocal::LeapLength + 20.f) { return false; }
	Out.Windup = Unhurried(GloamAnimalsLocal::LeapWindup, GloamAnimalsLocal::LeapLeast);
	Out.Strike = 0.4f;
	Out.Recover = 0.5f;
	Out.Cooldown = Dice.FRandRange(1.35f, 2.35f);
	Out.TurnRate = 720.f;
	Out.bToken = true;
	return true;
}

void AGloamKelpHound::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamAnimalsLocal;
	LeapWay = FacingTo(AimPoint);
	const FVector End = StopAtWall(Feet(), LeapWay, LeapLength);
	AimPoint = End;
	WarnLine(Feet() + LeapWay * 40.f, End, 74.f, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);

	// A second hound on the other side takes this as the signal.
	const AGloamWizard* Hero = GetHeroUp();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Hero || !Mode || Move.Id != 0) { return; }
	const FVector Middle = Hero->GetActorLocation();
	const FVector Mine = (GetActorLocation() - Middle).GetSafeNormal2D();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamKelpHound* Mate = Cast<AGloamKelpHound>(Entry.Get());
		if (!Mate || Mate == this || !Mate->IsUp() || !Mate->IsAwake()) { continue; }
		const FVector Out = Mate->GetActorLocation() - Middle;
		if (Out.Size2D() > 520.0 || (Out.GetSafeNormal2D() | Mine) > 0.35) { continue; }
		AGloamBrain* Brain = Mate->GetBrain();
		if (Brain && !Brain->IsAttacking() && Brain->GetMind() != EGloamMind::Recover)
		{
			Brain->Urge(0.25f);
			break;
		}
	}
}

void AGloamKelpHound::StrikeBegan(const FGloamFoeMove& Move)
{
	bLanded = false;
	Puppet->Play(EGloamPose::Strike, Move.Strike + 0.1f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, Feet() + FVector(0.0, 0.0, 8.0), FVector::UpVector - LeapWay, 9, 240.f, 0.6f, 1.f, GloamAnimalsLocal::Silt);
	}
}

void AGloamKelpHound::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	const float T = FMath::Clamp(Elapsed / FMath::Max(Move.Strike, 0.05f), 0.f, 1.f);
	Puppet->SetLift(FMath::Sin(T * UE_PI) * 62.f * SpeedFactor());
	Puppet->SetTurn(FRotator(FMath::Cos(T * UE_PI) * 24.f, 0.f, 0.f));
	if (bLanded) { return; }
	const float Speed = GloamAnimalsLocal::LeapLength / FMath::Max(Move.Strike, 0.05f);
	Glide(this, LeapWay * Speed * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	AGloamCreature* Victim = Quarry();
	if (Victim && GapTo(Victim) < 18.f && (LeapWay | FacingTo(Victim->GetActorLocation())) > 0.1f && SeesPoint(Victim->GetActorLocation()))
	{
		bLanded = true;
		StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 160.f));
	}
}

void AGloamKelpHound::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	Puppet->SetLift(0.f);
	Puppet->SetTurn(FRotator::ZeroRotator);
	if (!bCut) { RoundWay = -RoundWay; }
}

// ---------------------------------------------------------------- Lantern Crab

AGloamLanternCrab::AGloamLanternCrab(const FObjectInitializer& Init) : Super(Init) { FarLimit = 190.f; }

void AGloamLanternCrab::BuildBody()
{
	SideWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Crawl, 105.f, Row.Speed);
	Puppet->Style.StepHeight = 13.f;
	Puppet->Style.LeanShare = 0.5f;
	Puppet->Style.ArmRaise = 0.42f;
	Puppet->Style.Twist = 0.3f;
	Puppet->Style.JawOpen = 30.f;
	Puppet->Style.FootWeight = 0.15f;
	Puppet->Style.Loose = 0.3f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 44.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_CrabShell"), FTransform(FVector(0.f, 0.f, 6.f)));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_CrabLantern"), FTransform(FVector(-10.f, 0.f, 24.f)));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Eye = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
		Puppet->AddJoint(Eye, TEXT("Body"), FVector(40.f, 14.f * Right, 12.f), FRotator(-14.f, 0.f, -8.f * Right));
		Puppet->AddPart(Eye, TEXT("SM_CrabEye"), bLeft);
		Puppet->AddSpring(Eye, FVector(0.f, 0.f, 24.f), 190.f, 9.f, 4.f);

		// Arm out, claw folded back in front of the mouth.
		const FName Arm = bLeft ? TEXT("ArmL") : TEXT("ArmR");
		const FName Claw = bLeft ? TEXT("ClawL") : TEXT("ClawR");
		const FName Pincer = bLeft ? TEXT("PincerL") : TEXT("PincerR");
		Puppet->AddJoint(Arm, TEXT("Body"), FVector(34.f, 42.f * Right, 0.f), FRotator(4.f, 32.f * Right, 0.f));
		Puppet->AddPiece(Arm, TEXT("SM_CrabArm"), FTransform(FVector(18.f, 0.f, 0.f)), bLeft);
		Puppet->AddJoint(Claw, Arm, FVector(38.f, 0.f, 0.f), FRotator(-6.f, -62.f * Right, 0.f));
		Puppet->AddPiece(Claw, TEXT("SM_CrabClaw"), FTransform(FVector(30.f, 0.f, 0.f)), bLeft);
		Puppet->AddJoint(Pincer, Claw, FVector(27.f, 0.f, 10.f));
		Puppet->AddPiece(Pincer, TEXT("SM_CrabPincer"), FTransform(FVector(19.f, 0.f, 3.f)), bLeft);
	}
	// Three pairs. Odd and even legs take turns, and every pair is split between the two.
	for (int32 i = 0; i < 6; ++i)
	{
		const int32 Pair = i / 2;
		const float Right = ((i % 2 == 0) == (Pair % 2 == 0)) ? -1.f : 1.f;
		const float Fore = 1.f - Pair;
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(26.f * Fore - 6.f, 44.f * Right, -6.f), FRotator(0.f, -30.f * Fore * Right, -108.f * Right));
		Puppet->AddPart(Leg, TEXT("SM_CrabThigh"), Right < 0.f);
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -39.f), FRotator(0.f, 0.f, 92.f * Right));
		Puppet->AddPart(Knee, TEXT("SM_CrabShin"), Right < 0.f);
	}
}

void AGloamLanternCrab::AwakeTick(float DeltaTime)
{
	ClangRest = FMath::Max(ClangRest - DeltaTime, 0.f);
	SideLeft -= DeltaTime;
	if (SideLeft <= 0.f)
	{
		SideLeft = Dice.FRandRange(0.8f, 1.7f);
		SideWay = -SideWay;
	}
}

float AGloamLanternCrab::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Amount <= 0.f) { return Amount; }
	const FVector From = (Hit.Origin - GetActorLocation()).GetSafeNormal2D();
	if ((From | GetActorForwardVector()) < 0.35) { return Amount; }
	if (Hit.bStatus && ClangRest <= 0.f)
	{
		ClangRest = 0.2f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const FVector At = GetActorLocation() + From * 60.f;
			Fx->Motes(EGloamMote::Spark, At, From + FVector(0.0, 0.0, 0.4), 9, 360.f, 0.5f);
			Fx->Cue(EGloamCue::Hit, At, 1.6f);
		}
	}
	return Amount * GloamAnimalsLocal::CrabTurned;
}

bool AGloamLanternCrab::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bClear || Distance > 950.f)
	{
		Out.bPath = true;
		return true;
	}
	if (Distance < FarLimit * 0.8f) { return true; }     // close enough: stand and show the front
	const FVector To = FacingTo(Target->GetActorLocation());
	const FVector Side(-To.Y * SideWay, To.X * SideWay, 0.0);
	Out.Way = Side + To * (Distance > 420.f ? 0.9f : 0.5f);
	Out.bFaceTravel = false;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Mode->IsWalkable(GetActorLocation() + Out.Way.GetSafeNormal2D() * 140.0))
	{
		SideWay = -SideWay;
		Out.Way = To;
	}
	return true;
}

bool AGloamLanternCrab::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 250.f) { return false; }
	Out.Windup = Unhurried(GloamAnimalsLocal::ClawWindup, GloamAnimalsLocal::ClawLeast);
	Out.Strike = 0.3f;
	Out.Recover = 0.9f;
	Out.Cooldown = Dice.FRandRange(1.2f, 2.f);
	Out.TurnRate = 160.f;
	Out.bToken = true;
	return true;
}

void AGloamLanternCrab::WindupBegan(const FGloamFoeMove& Move)
{
	const float Reach = FMath::Clamp(static_cast<float>(FVector::Dist2D(Feet(), AimPoint)), 70.f, 160.f);
	AimPoint = Feet() + FacingTo(AimPoint) * Reach;
	WarnCircle(AimPoint, GloamAnimalsLocal::ClawRadius, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	Puppet->SetTurn(FRotator(12.f, 0.f, 0.f));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.05f); }
}

void AGloamLanternCrab::StrikeBegan(const FGloamFoeMove& Move)
{
	Puppet->SetTurn(FRotator::ZeroRotator);
	Puppet->Play(EGloamPose::Strike, Move.Strike + 0.2f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(AimPoint, GloamAnimalsLocal::ClawRadius, 0.22f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Chip, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 12, 330.f, 0.8f);
		Fx->Motes(EGloamMote::Dust, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 10, 180.f, 1.f, 1.3f);
		Fx->Cue(EGloamCue::FoeStrike, AimPoint, 1.1f);
	}
	StrikeCircle(AimPoint, GloamAnimalsLocal::ClawRadius, MakeHit(1.f, EGloamElement::Force, 320.f));
}

// ---------------------------------------------------------------- Gutter Eel

AGloamGutterEel::AGloamGutterEel(const FObjectInitializer& Init) : Super(Init) { FarLimit = 40.f; }

void AGloamGutterEel::BuildBody()
{
	Puppet->SetGait(EGloamGait::Crawl, 150.f, Row.Speed);
	Puppet->Style.Twist = 0.4f;
	Puppet->Style.JawOpen = 42.f;
	Puppet->Style.HeadYaw = 50.f;
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(24.f, 0.f, 21.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_EelBody"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(20.f, 0.f, 4.f), FRotator(10.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_EelHead"), FTransform(FVector(22.f, 0.f, 3.f)));
	Puppet->AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(6.f, 0.f, -5.f));
	Puppet->AddPiece(TEXT("Jaw"), TEXT("SM_EelJaw"), FTransform(FVector(19.f, 0.f, -4.f)));
	Puppet->AddJoint(TEXT("Frill"), TEXT("Head"), FVector(-2.f, 0.f, 6.f));
	Puppet->AddPart(TEXT("Frill"), TEXT("SM_EelFrill"));

	const FName Names[] = { TEXT("Spine1"), TEXT("Spine2"), TEXT("Spine3"), TEXT("Tail4") };
	const FName Shapes[] = { TEXT("SM_EelBody"), TEXT("SM_EelSlim"), TEXT("SM_EelSlim"), TEXT("SM_EelTail") };
	const float Sizes[] = { 0.95f, 1.f, 0.82f, 0.9f };
	const float Lengths[] = { 38.f, 38.f, 32.f, 52.f };
	FName Above = TEXT("Body");
	float Back = 20.f;
	for (int32 i = 0; i < 4; ++i)
	{
		Puppet->AddJoint(Names[i], Above, FVector(-Back, 0.f, i == 0 ? -1.f : -1.5f));
		Puppet->AddPiece(Names[i], Shapes[i], FTransform(FQuat::Identity, FVector(Lengths[i] * -0.5f, 0.f, 0.f), FVector(Sizes[i])));
		Puppet->AddSpring(Names[i], FVector(-Lengths[i], 0.f, 0.f), 95.f, 9.f, 21.f);
		Above = Names[i];
		Back = Lengths[i];
	}
	if (USceneComponent* Frill = Puppet->FindJoint(TEXT("Frill"))) { Frill->SetRelativeScale3D(FVector(1.f, 0.6f, 0.6f)); }
}

bool AGloamGutterEel::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!IsBuried())
	{
		// Out of its element it only wriggles.
		Out.Way = GetActorForwardVector();
		Out.Pace = 0.12f;
		return true;
	}
	if (!bClear || Distance > 500.f)
	{
		Out.bPath = true;
		return true;
	}
	Out.Way = FacingTo(Target->GetActorLocation());
	Out.Pace = Distance < 30.f ? 0.1f : 1.f;
	return true;
}

bool AGloamGutterEel::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!IsBuried() || !bClear || Distance > 120.f || DownFor < 1.1f) { return false; }
	Out.Windup = Unhurried(GloamAnimalsLocal::EelWindup, GloamAnimalsLocal::EelLeast);
	Out.Strike = 0.35f;
	Out.Recover = GloamAnimalsLocal::EelStays;
	Out.Cooldown = 0.3f;
	Out.bToken = true;
	return true;
}

void AGloamGutterEel::WindupBegan(const FGloamFoeMove& Move)
{
	AimPoint = Feet();
	WarnCircle(AimPoint, GloamAnimalsLocal::BurstRadius, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, AimPoint, 1.25f);
		Fx->Motes(EGloamMote::Bubble, AimPoint + FVector(0.0, 0.0, 4.0), FVector::UpVector, 18, 90.f, 1.f, 1.3f);
	}
}

void AGloamGutterEel::ComeUp()
{
	if (!IsBuried()) { return; }
	Bury(false);
	UpFor = 0.f;
	FlareNow = 1.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, Feet() + FVector(0.0, 0.0, 10.0), FVector::UpVector, 26, 420.f, 0.7f, 1.3f, GloamAnimalsLocal::Silt);
	}
}

void AGloamGutterEel::StrikeBegan(const FGloamFoeMove& Move)
{
	ComeUp();
	Puppet->Play(EGloamPose::Strike, Move.Strike + 0.2f);
	Puppet->SetTurn(FRotator(62.f, 0.f, 0.f));          // out of the floor head first
	Puppet->SetLift(70.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(AimPoint + FVector(0.0, 0.0, 50.0), GloamAnimalsLocal::BurstRadius, EGloamElement::Volt, 0.9f);
		Fx->Ring(AimPoint, GloamAnimalsLocal::BurstRadius, 0.25f, EGloamElement::Volt);
		Fx->Scar(AimPoint, 90.f, EGloamElement::Volt);
		Fx->Cue(EGloamCue::FoeStrike, AimPoint, 1.2f);
	}
	StrikeCircle(AimPoint, GloamAnimalsLocal::BurstRadius, MakeHit(1.f, EGloamElement::Volt, 300.f), false);
}

void AGloamGutterEel::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	Puppet->SetTurn(FRotator::ZeroRotator);
	Puppet->SetLift(0.f);
}

void AGloamGutterEel::AwakeTick(float DeltaTime)
{
	FlareNow = FMath::Max(FlareNow - DeltaTime * 0.9f, 0.f);
	if (USceneComponent* Frill = Puppet->FindJoint(TEXT("Frill")))
	{
		const float Open = 0.6f + 0.55f * FlareNow + 0.05f * FMath::Sin(UpFor * 7.f);
		Frill->SetRelativeScale3D(FVector(1.f, Open, Open));
	}
	const AGloamBrain* Brain = GetBrain();
	const AActor* Target = TargetActor();
	const double Far = Target ? FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) : 0.0;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!IsBuried())
	{
		UpFor += DeltaTime;
		DownFor = 0.f;
		const bool bFree = Brain && (Brain->GetMind() == EGloamMind::Chase || Brain->GetMind() == EGloamMind::Hold);
		if (UpFor > 0.45f && bFree && Target && Far < 2000.0 && !IsRootedNow())
		{
			Bury(true);
			if (Fx) { Fx->Motes(EGloamMote::Splash, Feet() + FVector(0.0, 0.0, 8.0), FVector::UpVector, 16, 260.f, 0.8f, 1.1f, GloamAnimalsLocal::Silt); }
		}
		return;
	}
	DownFor += DeltaTime;
	if (!Target || Far > 2400.0)
	{
		ComeUp();
		return;
	}
	RippleLeft -= DeltaTime;
	if (RippleLeft > 0.f || !Fx) { return; }
	RippleLeft = 0.16f;
	const FVector At = Feet() + FVector(0.0, 0.0, 5.0);
	Fx->Motes(EGloamMote::Splash, At, FVector::UpVector - GetActorForwardVector() * 0.6, 5, 120.f, 0.8f, 0.9f, GloamAnimalsLocal::Silt);
	if (FMath::RandBool()) { Fx->Ring(Feet(), 62.f, 0.5f, EGloamElement::Volt); }
}

void AGloamGutterEel::Fall(AActor* Causer)
{
	Puppet->SetTurn(FRotator::ZeroRotator);
	Super::Fall(Causer);
}

// ---------------------------------------------------------------- Cinder Moth

AGloamCinderMoth::AGloamCinderMoth(const FObjectInitializer& Init) : Super(Init) { FarLimit = 160.f; }

void AGloamCinderMoth::BuildBody()
{
	Flutter = Dice.FRandRange(0.f, 20.f);
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Float, 120.f, Row.Speed);
	Puppet->Style.FlapRate = 21.f;
	Puppet->Style.FlapWidth = 46.f;
	Puppet->Style.LeanShare = 1.8f;
	Puppet->Style.Loose = 0.5f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 72.f), FRotator(14.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_MothBody"));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Fore = bLeft ? TEXT("WingL") : TEXT("WingR");
		const FName Hind = bLeft ? TEXT("WingTipL") : TEXT("WingTipR");
		const FName Feeler = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
		Puppet->AddJoint(Fore, TEXT("Body"), FVector(5.f, 5.f * Right, 5.f));
		Puppet->AddPiece(Fore, TEXT("SM_MothWing"), FTransform(FVector(2.f, 25.f * Right, 0.f)), bLeft);
		Puppet->AddJoint(Hind, TEXT("Body"), FVector(-7.f, 5.f * Right, 3.f));
		Puppet->AddPiece(Hind, TEXT("SM_MothHindwing"), FTransform(FVector(-8.f, 16.f * Right, 0.f)), bLeft);
		Puppet->AddJoint(Feeler, TEXT("Body"), FVector(17.f, 3.f * Right, 5.f), FRotator(28.f, 24.f * Right, 0.f));
		Puppet->AddPiece(Feeler, TEXT("SM_MothFeeler"), FTransform(FVector(10.f, 0.f, 0.f)), bLeft);
		Puppet->AddSpring(Feeler, FVector(20.f, 0.f, 0.f), 160.f, 8.f, 9.f);
	}
}

bool AGloamCinderMoth::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	using namespace GloamAnimalsLocal;
	if (!bClear || Distance > 900.f)
	{
		Out.bPath = true;
		return true;
	}
	const FVector Round = Circle(*this, Target->GetActorLocation(), Distance, MothRing, RoundWay);
	const FVector Side(-Round.Y, Round.X, 0.0);
	Out.Way = Round + Side * (FMath::Sin(Flutter * 5.3f) * 0.9f + FMath::Sin(Flutter * 2.1f + 1.f) * 0.6f);
	Out.Pace = 0.75f + 0.25f * FMath::Sin(Flutter * 3.7f);
	return true;
}

bool AGloamCinderMoth::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 340.f) { return false; }
	Out.Windup = Unhurried(GloamAnimalsLocal::DiveWindup, GloamAnimalsLocal::DiveLeast);
	Out.Strike = 0.42f;
	Out.Recover = 0.35f;
	Out.Cooldown = Dice.FRandRange(1.15f, 2.75f);
	Out.TurnRate = 540.f;
	Out.bTrack = true;
	Out.bToken = true;
	return true;
}

void AGloamCinderMoth::WindupBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	Puppet->Rush(1.2f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Ember, GetActorLocation(), FVector::UpVector, 7, 120.f, 0.9f); }
}

void AGloamCinderMoth::StrikeBegan(const FGloamFoeMove& Move)
{
	DiveWay = FacingTo(AimPoint);
	bLanded = false;
	Puppet->Rush(-0.7f);                        // wings held back in the dive
	Puppet->Play(EGloamPose::Strike, Move.Strike);
	Puppet->SetTurn(FRotator(-28.f, 0.f, 0.f));
}

void AGloamCinderMoth::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	Glide(this, DiveWay * 880.f * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	if (bLanded) { return; }
	AGloamCreature* Victim = Quarry();
	if (Victim && GapTo(Victim) < 16.f && SeesPoint(Victim->GetActorLocation()))
	{
		bLanded = true;
		StrikeOne(Victim, MakeHit(1.f, EGloamElement::Ember, 40.f));
	}
}

void AGloamCinderMoth::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	Puppet->Rush(0.f);
	Puppet->SetTurn(FRotator::ZeroRotator);
}

void AGloamCinderMoth::AwakeTick(float DeltaTime)
{
	const float Before = Flutter;
	Flutter += DeltaTime;
	const AGloamBrain* Brain = GetBrain();
	const EGloamMind Now = Brain ? Brain->GetMind() : EGloamMind::Chase;
	float Lift = FMath::Sin(Flutter * 4.1f) * 15.f + FMath::Sin(Flutter * 9.3f) * 6.f;
	if (Now == EGloamMind::Windup) { Lift = 42.f; }
	if (Now == EGloamMind::Strike) { Lift = -14.f; }
	Puppet->SetLift(Lift);
	if (FMath::FloorToInt32(Before * 3.f) != FMath::FloorToInt32(Flutter * 3.f))
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Ember, GetActorLocation(), FVector::UpVector, 1, 40.f, 1.f, 0.8f); }
	}
}

void AGloamCinderMoth::FallShown()
{
	Super::FallShown();
	AGloamFoePatch::Lay(this, Feet(), GloamAnimalsLocal::EmberRadius, 2.f, MakeHit(0.4f, EGloamElement::Ember));
}

// ---------------------------------------------------------------- Glass Urchin

AGloamGlassUrchin::AGloamGlassUrchin(const FObjectInitializer& Init) : Super(Init) { FarLimit = 5000.f; }

void AGloamGlassUrchin::BuildBody()
{
	RingTurn = Dice.FRandRange(0.f, 90.f);
	Puppet->SetGait(EGloamGait::Rooted, 100.f, 100.f);
	Puppet->Style.Breath = 1.6f;
	Puppet->Style.Loose = 0.8f;                 // it shatters
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector::ZeroVector);
	Puppet->AddPart(TEXT("Body"), TEXT("SM_UrchinBody"));
	Puppet->AddJoint(TEXT("Spikes"), TEXT("Body"), FVector(0.f, 0.f, 2.f));
	Puppet->AddPart(TEXT("Spikes"), TEXT("SM_UrchinSpines"));
	Puppet->AddJoint(TEXT("Crown"), TEXT("Body"), FVector(0.f, 0.f, 26.f));
	Puppet->AddPart(TEXT("Crown"), TEXT("SM_UrchinCrown"));
}

bool AGloamGlassUrchin::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 1000.f) { return false; }
	Out.Windup = Unhurried(GloamAnimalsLocal::BristleWindup, GloamAnimalsLocal::BristleLeast);
	Out.Strike = 0.2f;
	Out.Recover = 0.3f;
	Out.Cooldown = 1.75f;                       // three seconds from ring to ring
	return true;
}

void AGloamGlassUrchin::WindupBegan(const FGloamFoeMove& Move)
{
	BristleGoal = 1.f;
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	WarnCircle(Feet(), 130.f, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.45f); }
}

void AGloamGlassUrchin::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamAnimalsLocal;
	BristleGoal = 0.f;
	Bristle = -0.8f;
	Puppet->Play(EGloamPose::Strike, 0.4f);
	for (int32 i = 0; i < SpikeSlots; ++i)
	{
		if (i % 4 == 0) { continue; }
		FGloamShotPlan Plan;
		Plan.Direction = FVector::ForwardVector.RotateAngleAxis(RingTurn + i * 360.f / SpikeSlots, FVector::UpVector);
		Plan.From = Feet() + Plan.Direction * 58.f;
		Plan.Speed = 390.f;
		Plan.Radius = 13.f;
		Plan.Seconds = 2.4f;
		Plan.Height = 55.f;
		Plan.Size = 1.25f;
		Plan.MeshName = TEXT("SM_UrchinSpike");
		Plan.Hit = MakeHit(1.f, EGloamElement::Force);
		AGloamFoeShot::Throw(this, Plan);
	}
	RingTurn = FMath::Fmod(RingTurn + 17.f, 360.f);     // the gaps turn from ring to ring; from now on its spines show the next ones
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 16, 300.f, 1.f, 1.f, FLinearColor(0.7f, 0.6f, 1.f));
		Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.5f);
	}
}

void AGloamGlassUrchin::MoveEnded(const FGloamFoeMove& Move, bool bCut) { BristleGoal = 0.f; }

void AGloamGlassUrchin::AwakeTick(float DeltaTime)
{
	Bristle = FMath::FInterpTo(Bristle, BristleGoal, DeltaTime, BristleGoal > 0.f ? 5.f : 2.2f);
	const float Shake = Bristle > 0.6f ? FMath::FRandRange(-0.02f, 0.02f) : 0.f;
	if (USceneComponent* Spikes = Puppet->FindJoint(TEXT("Spikes")))
	{
		Spikes->SetRelativeScale3D(FVector(1.f + 0.16f * Bristle + Shake, 1.f + 0.16f * Bristle - Shake, 1.f + 0.1f * Bristle));
		// It aims by turning, so the next gaps can be read from it.
		const float Yaw = FMath::FixedTurn(static_cast<float>(Spikes->GetRelativeRotation().Yaw),
			FRotator::NormalizeAxis(RingTurn - static_cast<float>(GetActorRotation().Yaw)), 40.f * DeltaTime);
		Spikes->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
	}
	if (USceneComponent* Crown = Puppet->FindJoint(TEXT("Crown")))
	{
		Crown->SetRelativeScale3D(FVector(1.f + 0.1f * Bristle, 1.f + 0.1f * Bristle, 1.f + 0.24f * Bristle + Shake));
	}
}

// ---------------------------------------------------------------- Ink Ray

AGloamInkRay::AGloamInkRay(const FObjectInitializer& Init) : Super(Init) { FarLimit = 420.f; }

void AGloamInkRay::BuildBody()
{
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	Puppet->SetGait(EGloamGait::Float, 260.f, Row.Speed);
	Puppet->Style.FlapRate = 3.1f;
	Puppet->Style.FlapWidth = 25.f;
	Puppet->Style.LeanShare = 2.2f;             // it banks like a bird
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 88.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_RayBody"));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Base = bLeft ? TEXT("WingL") : TEXT("WingR");
		const FName Tip = bLeft ? TEXT("WingTipL") : TEXT("WingTipR");
		const FName Horn = bLeft ? TEXT("FeelerL") : TEXT("FeelerR");
		Puppet->AddJoint(Base, TEXT("Body"), FVector(2.f, 13.f * Right, 0.f));
		Puppet->AddPiece(Base, TEXT("SM_RayWing"), FTransform(FVector(0.f, 28.f * Right, 0.f)), bLeft);
		Puppet->AddJoint(Tip, Base, FVector(-6.f, 54.f * Right, 0.f));
		Puppet->AddPiece(Tip, TEXT("SM_RayTip"), FTransform(FVector(-6.f, 20.f * Right, 0.f)), bLeft);
		Puppet->AddJoint(Horn, TEXT("Body"), FVector(50.f, 13.f * Right, -3.f), FRotator(-8.f, -4.f * Right, 0.f));
		Puppet->AddPiece(Horn, TEXT("SM_RayHorn"), FTransform(FVector(13.f, 0.f, 0.f)), bLeft);
	}
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Body"), FVector(-52.f, 0.f, 2.f));
	Puppet->AddPiece(TEXT("Tail1"), TEXT("SM_RayTail"), FTransform(FVector(-34.f, 0.f, 0.f)));
	Puppet->AddSpring(TEXT("Tail1"), FVector(-68.f, 0.f, 0.f), 50.f, 6.f, 9.f);
	Puppet->AddJoint(TEXT("Tail2"), TEXT("Tail1"), FVector(-68.f, 0.f, 0.f));
	Puppet->AddPiece(TEXT("Tail2"), TEXT("SM_RayTail"), FTransform(FQuat::Identity, FVector(-26.f, 0.f, 0.f), FVector(0.78f, 0.6f, 0.6f)));
	Puppet->AddSpring(TEXT("Tail2"), FVector(-56.f, 0.f, 0.f), 34.f, 5.f, 12.f);
}

bool AGloamInkRay::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bClear || Distance > 900.f)
	{
		Out.bPath = true;
		return true;
	}
	Out.Way = GloamAnimalsLocal::Circle(*this, Target->GetActorLocation(), Distance, GloamAnimalsLocal::RayRing, RoundWay);
	return true;
}

bool AGloamInkRay::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance < 200.f || Distance > 760.f) { return false; }
	Out.Windup = Unhurried(GloamAnimalsLocal::GlideWindup, GloamAnimalsLocal::GlideLeast);
	Out.Strike = 0.95f;
	Out.Recover = 0.3f;
	Out.Cooldown = Dice.FRandRange(2.2f, 3.4f);
	Out.TurnRate = 540.f;
	Out.bToken = true;
	return true;
}

void AGloamInkRay::WindupBegan(const FGloamFoeMove& Move)
{
	GlideWay = FacingTo(AimPoint);
	const float Wanted = static_cast<float>(FVector::Dist2D(Feet(), AimPoint)) + 360.f;
	const FVector End = StopAtWall(Feet(), GlideWay, Wanted);
	GlideLength = FMath::Max(static_cast<float>(FVector::Dist2D(Feet(), End)) - GetSimpleCollisionRadius(), 60.f);
	AimPoint = Feet() + GlideWay * GlideLength;
	WarnLine(Feet(), AimPoint, 120.f, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	Puppet->SetLift(26.f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.85f); }
}

void AGloamInkRay::StrikeBegan(const FGloamFoeMove& Move)
{
	bLanded = false;
	PoolsLeft = 3;
	Puppet->Play(EGloamPose::Strike, Move.Strike);
	Puppet->SetLift(-34.f);
	Puppet->Rush(1.f);
	// It passes over whoever stands there instead of stopping against them.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void AGloamInkRay::DropInk(const FVector& At)
{
	FGloamHit Hit = MakeHit(0.25f, EGloamElement::Brine);       // brine chills
	AGloamFoePatch::Lay(this, At, GloamAnimalsLocal::InkRadius, 3.5f, Hit, true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 14, 200.f, 0.9f, 1.3f, GloamAnimalsLocal::Ink);
	}
}

void AGloamInkRay::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	const float Whole = FMath::Max(Move.Strike, 0.1f);
	Glide(this, GlideWay * (GlideLength / Whole) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	const float T = Elapsed / Whole;
	if (PoolsLeft > 0 && T > 0.98f - PoolsLeft * 0.23f)
	{
		--PoolsLeft;
		DropInk(Feet());
	}
	AGloamCreature* Victim = Quarry();
	if (!bLanded && Victim && GapTo(Victim) < 6.f && SeesPoint(Victim->GetActorLocation()))
	{
		bLanded = true;
		StrikeOne(Victim, MakeHit(1.f, EGloamElement::Brine, 120.f));
	}
}

void AGloamInkRay::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	Puppet->SetLift(0.f);
	Puppet->Rush(0.f);
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	RoundWay = -RoundWay;
}

void AGloamInkRay::FallShown()
{
	Super::FallShown();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Smoke, GetActorLocation(), FVector::UpVector, 22, 120.f, 1.f, 2.f, GloamAnimalsLocal::Ink);
	}
}
