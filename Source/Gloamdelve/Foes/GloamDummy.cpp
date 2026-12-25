#include "Foes/GloamDummy.h"

#include "GloamFx.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "World/GloamBookWatch.h"
#include "World/GloamGround.h"
#include "World/GloamPractice.h"

#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "GloamDummy"

namespace GloamDummyLocal
{
	constexpr float StateEvery = 0.5f;              // how often a wet or cold one is made so again
	constexpr float StateHolds = 1.4f;
	constexpr float SlideHome = 170.f;              // cm/s, once nobody has pushed it for a moment
	constexpr float HomeAfter = 1.2f;
	constexpr double AtHome = 24.0;
}

// ---------------------------------------------------------------- All three

AGloamDummy::AGloamDummy(const FObjectInitializer& Init) : Super(Init) { FarLimit = 100000.f; }

EGloamFoeKind AGloamDummy::KindFor(GloamPracticeCore::EDummy Which)
{
	switch (Which)
	{
	case GloamPracticeCore::EDummy::Large:   return EGloamFoeKind::RustBoar;       // 130 health on floor 1, so it has a stagger bar
	case GloamPracticeCore::EDummy::Striker: return EGloamFoeKind::BrassUsher;
	default:                                 return EGloamFoeKind::Swellcap;
	}
}

void AGloamDummy::Setup(const FGloamFoeSpawn& InSpawn)
{
	Super::Setup(InSpawn);
	Home = Spawn.Location;
	if (Part == GloamPracticeCore::EDummy::Crowd)
	{
		FoeName = LOCTEXT("SackName", "Silt Sack");
		return;
	}
	Row.Speed = 0.f;                                // rooted: nothing pushes it off its place
	GetCharacterMovement()->MaxWalkSpeed = 0.f;
	FoeName = Part == GloamPracticeCore::EDummy::Large ? LOCTEXT("HulkName", "The Old Bollard") : LOCTEXT("SwingerName", "The Swinging Arm");
}

void AGloamDummy::BeginPlay()
{
	Super::BeginPlay();
	OnHurt.AddUObject(this, &AGloamDummy::WasHurt);
}

float AGloamDummy::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	// A full page of the field book helps against one kind only. Here it would make every number a little too good.
	const float OfBook = GloamBook::DamageTo(this, GetKind());
	const AGloamCreature* By = Cast<AGloamCreature>(Causer);
	if (OfBook > 0.f && By && By->GetTeam() == EGloamTeam::Hero) { Hit.Amount /= OfBook; }
	HealthBefore = Health;
	return Super::FilterHit(Hit, Causer);
}

// Called while the blow lands, before anybody looks whether it was the last one: that is where the two rooted ones are made whole.
void AGloamDummy::WasHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit)
{
	SinceHurt = 0.f;
	const bool bEnds = Health <= 0.f;
	const bool bStays = Part != GloamPracticeCore::EDummy::Crowd;
	UGloamPractice::DummyHurt(*this, Amount, bEnds && !bStays ? FMath::Max(Amount - HealthBefore, 0.f) : 0.f, Hit, bEnds);
	if (bEnds && bStays) { Health = MaxHealth; }
}

void AGloamDummy::AwakeTick(float DeltaTime)
{
	SinceHurt += DeltaTime;
	if (Part == GloamPracticeCore::EDummy::Crowd && SinceHurt > GloamDummyLocal::HomeAfter)
	{
		const FVector Way = (Home - GetActorLocation()) * FVector(1.0, 1.0, 0.0);
		const double Far = Way.Size();
		if (Far > GloamDummyLocal::AtHome) { Glide(this, Way * (FMath::Min(static_cast<double>(GloamDummyLocal::SlideHome * SpeedFactor() * DeltaTime), Far) / Far), true); }
	}
	StateRest -= DeltaTime;
	if (StateRest > 0.f) { return; }
	StateRest = GloamDummyLocal::StateEvery;
	if (State == GloamPracticeCore::EState::Wet)
	{
		if (UGloamWetGround* Ground = UGloamWetGround::Get(this)) { Ground->MakeWet(*this, GloamDummyLocal::StateHolds, true); }
	}
	else if (State == GloamPracticeCore::EState::Cold)
	{
		ChillLeft = FMath::Max(ChillLeft, GloamDummyLocal::StateHolds);        // cold and dry: a blow of brine would make it wet as well
		ShowGlow(FLinearColor(0.45f, 0.75f, 1.f), 0.45f);
	}
}

// ---------------------------------------------------------------- The sack

AGloamDummySack::AGloamDummySack(const FObjectInitializer& Init) : Super(Init) { Part = GloamPracticeCore::EDummy::Crowd; }

void AGloamDummySack::BuildBody()
{
	Puppet->SetGait(EGloamGait::Rooted, 100.f, 100.f);
	Puppet->Style.Breath = 0.4f;
	Puppet->Style.Loose = 0.5f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector::ZeroVector);
	Puppet->AddPart(TEXT("Body"), TEXT("SM_Practice_Sack"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 84.f));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_Practice_SackHead"));
}

// ---------------------------------------------------------------- The bollard

AGloamDummyHulk::AGloamDummyHulk(const FObjectInitializer& Init) : Super(Init) { Part = GloamPracticeCore::EDummy::Large; }

void AGloamDummyHulk::BuildBody()
{
	Puppet->SetGait(EGloamGait::Rooted, 100.f, 100.f);
	Puppet->Style.Breath = 0.2f;
	Puppet->Style.Loose = 0.2f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector::ZeroVector);
	Puppet->AddPart(TEXT("Body"), TEXT("SM_Practice_Bollard"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 150.f));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_Practice_BollardCap"));
}

// ---------------------------------------------------------------- The arm

AGloamDummySwinger::AGloamDummySwinger(const FObjectInitializer& Init) : Super(Init) { Part = GloamPracticeCore::EDummy::Striker; }

void AGloamDummySwinger::BuildBody()
{
	Puppet->SetGait(EGloamGait::Rooted, 100.f, 100.f);
	Puppet->Style.Breath = 0.3f;
	Puppet->Style.Loose = 0.3f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector::ZeroVector);
	Puppet->AddPart(TEXT("Body"), TEXT("SM_Practice_Post"));
	Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 34.f, 138.f));
	Puppet->AddPart(TEXT("ArmR"), TEXT("SM_Practice_Arm"));
	Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -34.f, 138.f));
	Puppet->AddPart(TEXT("ArmL"), TEXT("SM_Practice_Arm"), true);
}

// In turn, so that every one of them can be learned: a slam where the hero stands, a thrust along a line, a sweep all round.
bool AGloamDummySwinger::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamPracticeCore;
	if (!bClear || Distance > StrikeFar) { return false; }
	Out.Id = (LastMove + 1) % MoveCount;
	if (Out.Id == Thrust && Distance > ThrustLong) { Out.Id = Slam; }
	if (Out.Id == Round && Distance > RingRadius + 60.f) { Out.Id = Slam; }
	Out.Windup = Unhurried(StrikeWarn, StrikeWarn);
	Out.Strike = 0.25f;
	Out.Recover = 0.6f;
	Out.Cooldown = 1.4f;
	Out.TurnRate = Out.Id == Thrust ? 0.f : 200.f;
	LastMove = Out.Id;
	return true;
}

void AGloamDummySwinger::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamPracticeCore;
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	switch (Move.Id)
	{
	case Thrust:
		From = Feet();
		AimPoint = From + FacingTo(AimPoint) * ThrustLong;
		WarnLine(From, AimPoint, ThrustHalf * 2.f, Move.Windup);
		break;
	case Round:
		WarnCircle(Feet(), RingRadius, Move.Windup);
		break;
	default:
		WarnCircle(AimPoint, SlamRadius, Move.Windup);
		break;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation()); }
}

void AGloamDummySwinger::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamPracticeCore;
	Puppet->Play(EGloamPose::Strike, Move.Strike + 0.2f);
	const FVector At = Move.Id == Round ? Feet() : AimPoint;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx) { Fx->Cue(EGloamCue::FoeStrike, At); }
	if (Move.Id == Thrust)
	{
		if (Fx) { Fx->Motes(EGloamMote::Splinter, (From + AimPoint) * 0.5 + FVector(0.0, 0.0, 60.0), (AimPoint - From).GetSafeNormal2D(), 12, 420.f, 0.4f); }
		StrikeLine(From, AimPoint, ThrustHalf, MakeHit(0.9f, EGloamElement::Force, 300.f));
		return;
	}
	const float Radius = Move.Id == Round ? RingRadius : SlamRadius;
	if (Fx)
	{
		Fx->Ring(At, Radius, 0.25f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 240.f, 0.95f, 1.4f);
	}
	StrikeCircle(At, Radius, MakeHit(1.f, EGloamElement::Force, 350.f));
}

#undef LOCTEXT_NAMESPACE
