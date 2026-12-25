#include "GloamFolk.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFoeShot.h"
#include "World/GloamPowers.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace GloamFolkLocal
{
	enum EDiverMove : int32 { Thrust = 1, Hurl, Shove };
	enum ECantorMove : int32 { Song = 1, Notes };

	constexpr float ThrustReach = 260.f;
	constexpr float ThrustHalfWidth = 38.f;
	constexpr float CastNear = 350.f;
	constexpr float CastFar = 900.f;
	constexpr float CastSpeed = 1350.f;
	constexpr float ShoveRadius = 115.f;
	constexpr float HaulAfter = 9.f;

	constexpr float SongReach = 900.f;
	constexpr float SongSeconds = 1.6f;
	constexpr int32 MostRisen = 3;

	// How long each warning must be, Overwound or not: half a second to look up, then the way out at 500.
	using GloamFair::Needs;
	constexpr float ThrustWindup = 0.7f;
	constexpr float ThrustLeast = Needs(GloamFair::OutOfLine(ThrustHalfWidth));          // 38 - 11 + 32 = 59: 0.62 s
	constexpr float HurlWindup = 0.95f;
	constexpr float HurlLeast = Needs(18.f + GloamFair::HeroRadius);                     // 50: 0.60 s, the flight not counted
	// The mark lies 60 in front of him and his body bars the way back: whoever touches him stands 12 beyond its middle.
	constexpr float ShoveWindup = 0.75f;
	constexpr float ShoveLeast = Needs(GloamFair::OutOfCircle(ShoveRadius) - 12.f);      // 113: 0.73 s
	// Two notes 18 degrees apart. At 200 there is no room between them, and the way past both is 81, but they fly there for 0.3 s.
	constexpr float NotesWindup = 0.75f;
	constexpr float NotesLeast = Needs(75.f);                                            // 0.65 s
	static_assert(ThrustWindup >= ThrustLeast && HurlWindup / GloamFair::Hurry >= HurlLeast, "Too short a warning");
	static_assert(ShoveWindup >= ShoveLeast && NotesWindup >= NotesLeast, "Too short a warning");
	const FLinearColor Song1(0.25f, 0.85f, 0.75f);
}

// ---------------------------------------------------------------- Drowned Diver

AGloamDrownedDiver::AGloamDrownedDiver(const FObjectInitializer& Init) : Super(Init) { FarLimit = 210.f; }

void AGloamDrownedDiver::BuildBody()
{
	if (!TryDress(TEXT("SK_Diver"), EGloamStance::Staff))
	{
		Puppet->SetGait(EGloamGait::Walk, 145.f, Row.Speed);
		Puppet->Style.FootWeight = 0.35f;           // lead soles
		Puppet->Style.Breath = 1.7f;
		Puppet->Style.ArmRaise = 0.7f;
		Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 78.f));
		Puppet->AddPart(TEXT("Body"), TEXT("SM_DiverBody"));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Leg = bLeft ? TEXT("LegL") : TEXT("LegR");
			const FName Knee = bLeft ? TEXT("KneeL") : TEXT("KneeR");
			const FName Hand = bLeft ? TEXT("ArmL") : TEXT("ArmR");
			Puppet->AddJoint(Leg, TEXT("Body"), FVector(0.f, 16.f * Right, 7.f), FRotator(11.f, 0.f, 0.f));
			Puppet->AddPart(Leg, TEXT("SM_UsherThigh"), bLeft);
			Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -43.f), FRotator(-20.f, 0.f, 0.f));
			Puppet->AddPart(Knee, TEXT("SM_UsherShin"), bLeft);
			Puppet->AddJoint(Hand, TEXT("Body"), FVector(0.f, 37.f * Right, 64.f), FRotator(bLeft ? 14.f : 26.f, 0.f, 0.f));
			Puppet->AddPart(Hand, TEXT("SM_UsherArm"), bLeft);
		}
		Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(3.f, 0.f, 70.f));
		Puppet->AddPart(TEXT("Head"), TEXT("SM_DiverHelm"));
		// It lies level in the hand, tip forward.
		Puppet->AddJoint(TEXT("Harpoon"), TEXT("ArmR"), FVector(8.f, 0.f, -76.f), FRotator(-112.f, 0.f, 0.f));
	}

	auto MakeLoose = [this](FName MeshName)
	{
		UStaticMeshComponent* Thing = NewObject<UStaticMeshComponent>(this);
		Thing->SetupAttachment(GetRootComponent());
		Thing->SetUsingAbsoluteLocation(true);
		Thing->SetUsingAbsoluteRotation(true);
		Thing->SetUsingAbsoluteScale(true);
		Thing->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Thing->SetGenerateOverlapEvents(false);
		Thing->SetCanEverAffectNavigation(false);
		Thing->RegisterComponent();
		if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Thing, MeshName); }
		Thing->SetVisibility(false);
		return Thing;
	};
	Stuck = MakeLoose(TEXT("SM_DiverHarpoon"));
	Rope = MakeLoose(TEXT("SM_DiverRope"));
	Arm(true);
}

void AGloamDrownedDiver::Arm(bool bOn)
{
	bArmed = bOn;
	const FName Shape = bOn ? FName(TEXT("SM_DiverHarpoon")) : FName(NAME_None);
	if (Figure) { Figure->Hold(true, Shape); }
	else if (Puppet) { Puppet->SwapPart(TEXT("Harpoon"), Shape); }
	if (!bOn) { return; }
	bStuck = false;
	LostFor = 0.f;
	if (Stuck) { Stuck->SetVisibility(false); }
	if (Rope) { Rope->SetVisibility(false); }
}

FVector AGloamDrownedDiver::HandAt() const
{
	const USceneComponent* Point = Figure ? Figure->HandPoint(true) : (Puppet ? Puppet->FindJoint(TEXT("Harpoon")) : nullptr);
	return Point ? Point->GetComponentLocation() : GetActorLocation();
}

void AGloamDrownedDiver::DrawRope(const FVector& To)
{
	if (!Rope) { return; }
	const FVector From = HandAt();
	const double Length = FVector::Dist(From, To);
	if (Length < 5.0)
	{
		Rope->SetVisibility(false);
		return;
	}
	Rope->SetVisibility(true);
	Rope->SetWorldTransform(FTransform((To - From).ToOrientationQuat(), (From + To) * 0.5, FVector(Length / 100.0, 1.0, 1.0)));
}

bool AGloamDrownedDiver::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamFolkLocal;
	if (!bClear) { return false; }
	if (!bArmed)
	{
		if (Distance > 140.f) { return false; }
		Out.Id = Shove;
		Out.Windup = Unhurried(ShoveWindup, ShoveLeast);
		Out.Strike = 0.2f;
		Out.Recover = 0.5f;
		Out.Cooldown = 0.8f;
		Out.TurnRate = 300.f;
		Out.bToken = true;
		return true;
	}
	if (Distance < ThrustReach + 10.f)
	{
		Out.Id = Thrust;
		Out.Windup = Unhurried(ThrustWindup, ThrustLeast);
		Out.Strike = 0.25f;
		Out.Recover = 0.65f;
		Out.Cooldown = Dice.FRandRange(0.8f, 1.5f);
		Out.TurnRate = 540.f;
		Out.bToken = true;
		return true;
	}
	if (Distance > CastNear && Distance < CastFar)
	{
		Out.Id = Hurl;
		Out.Windup = HurlWindup;
		Out.Strike = 0.2f;
		Out.Recover = 0.5f;
		Out.Cooldown = 0.4f;
		Out.TurnRate = 540.f;
		return true;
	}
	return false;
}

bool AGloamDrownedDiver::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (bArmed) { return false; }
	if (!bStuck) { return true; }               // it is still flying: watch it
	Out.Way = FacingTo(StuckAt);
	Out.Pace = 1.f;
	return true;
}

void AGloamDrownedDiver::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFolkLocal;
	const FVector Way = FacingTo(AimPoint);
	switch (Move.Id)
	{
	case Thrust:
		ThrustTo = StopAtWall(Feet(), Way, ThrustReach);
		AimPoint = ThrustTo;
		WarnLine(Feet() + Way * 30.f, ThrustTo, ThrustHalfWidth * 2.f, Move.Windup);
		Perform(EGloamAct::Thrust, Move, 0.45f);
		break;
	case Hurl:
		ThrustTo = StopAtWall(Feet(), Way, CastFar);
		AimPoint = ThrustTo;
		WarnLine(Feet() + Way * 30.f, ThrustTo, 44.f, Move.Windup);
		Perform(EGloamAct::Throw, Move, 0.45f);
		break;
	default:
		AimPoint = Feet() + Way * 60.f;
		WarnCircle(AimPoint, ShoveRadius, Move.Windup);
		Perform(EGloamAct::SwingB, Move, 0.35f);
		break;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.95f);
		Fx->Motes(EGloamMote::Bubble, GetActorLocation() + FVector(0.0, 0.0, 70.0), FVector::UpVector, 6, 80.f, 0.8f);
	}
}

void AGloamDrownedDiver::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Way = FacingTo(AimPoint);
	if (Puppet) { Puppet->Play(EGloamPose::Strike, Move.Strike + 0.2f); }
	if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.05f); }
	switch (Move.Id)
	{
	case Thrust:
		Glide(this, Way * 26.f * SpeedFactor(), true);
		StrikeLine(Feet(), ThrustTo, ThrustHalfWidth, MakeHit(1.f, EGloamElement::Force, 180.f));
		if (Fx) { Fx->Motes(EGloamMote::Splash, Feet() + Way * 170.f + FVector(0.0, 0.0, 85.0), Way, 9, 420.f, 0.15f, 0.8f); }
		break;
	case Hurl:
	{
		Arm(false);
		LostFor = 0.f;
		FGloamShotPlan Plan;
		Plan.Direction = Way;
		Plan.From = Feet() + Way * 60.f;
		Plan.Speed = CastSpeed;
		Plan.Radius = 18.f;
		Plan.Seconds = (CastFar - 60.f) / CastSpeed;
		Plan.Height = 88.f;
		Plan.MeshName = TEXT("SM_DiverHarpoon");
		Plan.Turn = FRotator(-90.f, 0.f, 0.f);      // the mesh stands upright, tip on top
		Plan.bPlainLook = true;
		Plan.bTrail = true;
		Plan.Hit = MakeHit(1.f, EGloamElement::Force, 240.f);
		TWeakObjectPtr<AGloamDrownedDiver> Me(this);
		Plan.Landed = [Me](const FVector& At, bool bWall)
		{
			if (Me.IsValid()) { Me->HarpoonLanded(At, bWall); }
		};
		Flying = AGloamFoeShot::Throw(this, Plan);
		if (!Flying.IsValid()) { Arm(true); }
		break;
	}
	default:
		if (Fx) { Fx->Ring(AimPoint, ShoveRadius, 0.2f, EGloamElement::Force); }
		StrikeCircle(AimPoint, ShoveRadius, MakeHit(0.5f, EGloamElement::Force, 380.f));
		break;
	}
}

void AGloamDrownedDiver::HarpoonLanded(const FVector& At, bool bWall)
{
	const FVector Way = (At - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Place(At.X, At.Y, 0.0);
	StuckAt = Mode ? Mode->ClampToFloor(Feet(), Place) : Place;
	bStuck = true;
	Flying.Reset();
	if (Stuck)
	{
		// In a wall it stays level; else it leans in the floor, tip down.
		const FRotator Lean(bWall ? -90.f : -142.f, static_cast<float>(Way.Rotation().Yaw), 0.f);
		const FVector Middle = bWall ? At - Way * 70.f : StuckAt - Way * 48.f + FVector(0.0, 0.0, 66.0);
		Stuck->SetWorldLocationAndRotation(Middle, Lean);
		Stuck->SetVisibility(true);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Chip, bWall ? At : StuckAt + FVector(0.0, 0.0, 6.0), FVector::UpVector - Way, 8, 240.f, 0.6f);
		Fx->Cue(EGloamCue::Hit, At, 0.7f);
	}
}

void AGloamDrownedDiver::AwakeTick(float DeltaTime)
{
	if (bArmed) { return; }
	LostFor += DeltaTime;
	if (Flying.IsValid()) { DrawRope(Flying->GetActorLocation() - Flying->GetActorForwardVector() * 90.0); }
	else if (bStuck && Stuck) { DrawRope(Stuck->GetComponentLocation() - Stuck->GetUpVector() * 90.0); }
	const bool bReached = bStuck && FVector::DistSquared2D(Feet(), StuckAt) < FMath::Square(GetSimpleCollisionRadius() + 55.f);
	if (bReached || LostFor > GloamFolkLocal::HaulAfter)
	{
		Act(EGloamAct::Use, 0.5f, 0.4f);
		Arm(true);
	}
}

void AGloamDrownedDiver::Fall(AActor* Causer)
{
	if (Rope) { Rope->SetVisibility(false); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// The helmet cracks and the sea runs out of it.
		Fx->Motes(EGloamMote::Splash, GetActorLocation() + FVector(0.0, 0.0, 70.0), GetActorForwardVector(), 24, 260.f, 0.5f, 1.2f);
	}
	Super::Fall(Causer);
}

// ---------------------------------------------------------------- Tide Cantor

AGloamTideCantor::AGloamTideCantor(const FObjectInitializer& Init) : Super(Init)
{
	NearLimit = 560.f;
	FarLimit = 880.f;
}

void AGloamTideCantor::BuildBody()
{
	if (TryDress(TEXT("SK_Cantor"), EGloamStance::Staff))
	{
		Figure->Hold(true, TEXT("SM_CantorReed"));
		return;
	}
	Puppet->SetGait(EGloamGait::Walk, 125.f, Row.Speed);
	Puppet->Style.Breath = 1.6f;
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 6.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_ChimeRobe"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(2.f, 0.f, 116.f));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_ChimeHead"));
	Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -24.f, 104.f), FRotator(24.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("ArmL"), TEXT("SM_ChimeArm"), true);
	Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 24.f, 104.f), FRotator(58.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("ArmR"), TEXT("SM_ChimeArm"));
	Puppet->AddJoint(TEXT("Reed"), TEXT("ArmR"), FVector(0.f, 0.f, -62.f), FRotator(-58.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Reed"), TEXT("SM_CantorReed"));
}

int32 AGloamTideCantor::RaisedUp()
{
	Risen.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Entry) { return !Entry.IsValid() || !Entry->IsUp(); });
	return Risen.Num();
}

bool AGloamTideCantor::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamFolkLocal;
	if (SongRest <= 0.f && RaisedUp() < MostRisen && CountGraves(this, Feet(), SongReach) > 0)
	{
		Out.Id = Song;
		Out.Windup = SongSeconds;
		Out.Strike = 0.35f;
		Out.Recover = 0.7f;
		Out.Cooldown = 1.5f;
		return true;
	}
	if (!bClear || Distance > 1000.f) { return false; }
	Out.Id = Notes;
	Out.Windup = Unhurried(NotesWindup, NotesLeast);
	Out.Strike = 0.2f;
	Out.Recover = 0.5f;
	Out.Cooldown = Dice.FRandRange(1.8f, 2.8f);
	Out.TurnRate = 300.f;
	Out.bTrack = true;
	return true;
}

void AGloamTideCantor::WindupBegan(const FGloamFoeMove& Move)
{
	if (Move.Id == GloamFolkLocal::Song)
	{
		SongLeft = Move.Windup;
		SongBeat = 0.f;
		Perform(EGloamAct::CastUp, Move, 0.6f);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, GetActorLocation(), 0.55f); }
		return;
	}
	Perform(EGloamAct::CastOne, Move, 0.45f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.35f); }
}

void AGloamTideCantor::AwakeTick(float DeltaTime)
{
	SongRest = FMath::Max(SongRest - DeltaTime, 0.f);
	if (SongLeft <= 0.f) { return; }
	SongLeft -= DeltaTime;
	SongBeat -= DeltaTime;
	if (SongBeat > 0.f) { return; }
	SongBeat = 0.27f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// Seen from across a room: it is the thing to stop.
		Fx->Ring(Feet(), 190.f, 0.5f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Star, GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 8, 150.f, 0.9f, 1.2f, GloamFolkLocal::Song1);
	}
}

void AGloamTideCantor::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	if (bCut && Move.Id == GloamFolkLocal::Song && SongLeft > 0.f)
	{
		SongRest = 4.f;                         // it has lost the tune
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Hit, GetActorLocation(), 0.5f); }
	}
	SongLeft = 0.f;
}

void AGloamTideCantor::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	SongLeft = 0.f;
	if (Puppet) { Puppet->Play(Move.Id == Song ? EGloamPose::Strike : EGloamPose::Cast, 0.45f); }
	if (Move.Id == Song)
	{
		SongRest = 5.f;
		if (Fx) { Fx->Ring(Feet(), SongReach, 0.7f, EGloamElement::Brine); }
		EGloamFoeKind Kind = EGloamFoeKind::Siltling;
		FVector At = FVector::ZeroVector;
		while (RaisedUp() < MostRisen && TakeGrave(this, Feet(), SongReach, Kind, At))
		{
			AGloamFoe* Back = Summon(Kind, At, 0.4f);
			if (!Back) { break; }
			Back->MarkRaised();
			UGloamPowers::Raised(*this, *Back);
			Risen.Add(Back);
			if (!Fx) { continue; }
			Fx->Beam(GetActorLocation() + FVector(0.0, 0.0, 60.0), At + FVector(0.0, 0.0, 30.0), 14.f, 0.4f, EGloamElement::Brine);
			Fx->Ring(At, 110.f, 0.45f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 16, 280.f, 0.6f, 1.1f, Song1);
		}
		return;
	}
	const FVector Way = FacingTo(AimPoint);
	for (const float Angle : { -9.f, 9.f })
	{
		FGloamShotPlan Plan;
		Plan.Direction = Way.RotateAngleAxis(Angle, FVector::UpVector);
		Plan.From = Feet() + Plan.Direction * 55.f;
		Plan.Speed = 310.f;
		Plan.Radius = 18.f;
		Plan.Seconds = 3.6f;
		Plan.Height = 95.f;
		Plan.Size = 1.3f;
		Plan.bTrail = true;
		Plan.Hit = MakeHit(1.f, EGloamElement::Brine);
		AGloamFoeShot::Throw(this, Plan);
	}
}
