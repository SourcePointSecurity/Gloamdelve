#include "Foes/GloamTownFolk.h"

#include "GloamAssets.h"
#include "GloamBrain.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Foes/GloamPack.h"
#include "Hero/GloamWickPaths.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace GloamTownFolkLocal
{
	enum EWardenMove { Whistling = 1, Baton, Dash };
	enum EHouseMove { Welcome = 1, Throwing, Bite, Shutting };
	enum EDanceMove { Threading = 1, Spinning };

	constexpr float RoundWide = 420.f;          // of the warden's round
	constexpr float NoticeSeconds = 0.25f;      // walking through the edge of the light goes unseen
	constexpr float DashSeconds = 0.46f;
	constexpr float WindSeconds = 1.4f;
	constexpr float BatonReach = GloamTownFolk::BatonAhead + GloamTownFolk::BatonRadius - 40.f;
	constexpr float BiteSeconds = 0.3f;
	constexpr float WardenWide = 40.f;          // the bodies as they stand in GloamRules::Foe
	constexpr float HouseWide = 58.f;
	constexpr float DanceRing = 330.f;
	constexpr float DanceReach = 860.f;
	constexpr float SlateBeside = 135.f;
	constexpr float ShutAfter = 4.f;            // blows from the front

	using namespace GloamFair;
	using namespace GloamTownFolk;
	static_assert(BatonLeast >= Needs(OutOfCircle(BatonRadius)), "Tin Warden, baton: 160 to walk, 0.82 of 0.88 s");
	static_assert(DashLeast >= Needs(OutOfLine(DashHalf)), "Tin Warden, dash: 81 beside the line, 0.66 of 0.69 s");
	static_assert(WardenWide * EliteGrowth + HeroRadius <= OutOfLine(DashHalf), "Tin Warden, dash: his body stays inside the mark");
	static_assert(SlateWarning >= Needs(OutOfCircle(SlateRadius)), "Shutterback, slates: 100 to walk, 0.70 of 0.85 s");
	static_assert(BiteLeast >= Needs(OutOfRush(HouseWide * EliteGrowth, BiteGap)), "Shutterback, bite: 106 beside the line, 0.72 of 0.74 s");
	static_assert(ThreadLeast >= Needs(OutOfLine(ThreadHalf)), "Wax Dancers, thread: 61 to walk, 0.62 of 0.64 s");
	static_assert(SpinLeast >= Needs(OutOfCircle(SpinRadius)), "Wax Dancers, pirouette: 140 to walk, 0.78 of 0.83 s");
	static_assert(BatonWarning >= BatonLeast && DashWarning >= DashLeast && BiteWarning >= BiteLeast && ThreadWarning >= ThreadLeast && SpinWarning >= SpinLeast, "the usual warning is never shorter than the least one");

	FTransform Put(float X, float Y, float Z, float Scale = 1.f) { return FTransform(FQuat::Identity, FVector(X, Y, Z), FVector(Scale)); }

	TCHAR RollLook(FRandomStream& Dice) { return static_cast<TCHAR>(TEXT('A') + Dice.RandHelper(3)); }
}

bool GloamTownFolk::InLamp(const FVector& Eye, const FVector& Facing, const FVector& Point)
{
	const FVector Gap(Point.X - Eye.X, Point.Y - Eye.Y, 0.0);
	const double Far = Gap.Size();
	if (Far > SeeReach) { return false; }
	if (Far < 60.0) { return true; }                    // he has walked into him
	return (Gap / Far | Facing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector)) >= FMath::Cos(FMath::DegreesToRadians(SeeHalf));
}

bool GloamTownFolk::FromFront(const FVector& Body, const FVector& Facing, const FVector& Blow)
{
	const FVector Gap(Blow.X - Body.X, Blow.Y - Body.Y, 0.0);
	return (Gap | FVector(Facing.X, Facing.Y, 0.0)) >= 0.0;
}

FVector GloamTownFolk::Opposite(const FVector& Mate, const FVector& Hero, float Ring)
{
	const FVector Across = FVector(Hero.X - Mate.X, Hero.Y - Mate.Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	return FVector(Hero.X, Hero.Y, 0.0) + Across * Ring;
}

// ---------------------------------------------------------------- Tin Warden

AGloamTinWarden::AGloamTinWarden(const FObjectInitializer& Init) : Super(Init) { FarLimit = 150.f; }

void AGloamTinWarden::BuildBody()
{
	using namespace GloamTownFolkLocal;
	using namespace GloamFolk4;
	const TCHAR Head = RollLook(Dice);
	const TCHAR Coat = RollLook(Dice);
	const TCHAR Stick = RollLook(Dice);
	Puppet->SetGait(EGloamGait::Walk, 150.f, Row.Speed);
	Puppet->Style.StepHeight = 17.f;
	Puppet->Style.FootWeight = 0.35f;
	Puppet->Style.Breath = 0.5f;
	Puppet->Style.ArmRaise = 0.75f;
	Puppet->Style.Loose = 0.7f;
	Puppet->Style.HeadYaw = 75.f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 92.f));
	Piece(*Puppet, TEXT("Body"), Look(TEXT("SM_WardenTorso"), Coat), false, TEXT("SM_UsherBody"), Put(0.f, 0.f, -14.f, 0.9f));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(2.f, 0.f, 62.f));
	Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_WardenHead"), Head), false, TEXT("SM_UsherHead"), Put(0.f, 0.f, 0.f, 0.9f));
	Piece(*Puppet, TEXT("Head"), TEXT("SM_WardenLens"), false, TEXT("SM_WarmMote"), Put(17.f, 0.f, 20.f, 0.8f));
	USceneComponent* Eye = Puppet->AddJoint(TEXT("Lamp"), TEXT("Head"), FVector(22.f, 0.f, 17.f));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Arm = bLeft ? TEXT("ArmL") : TEXT("ArmR");
		const FName Leg = bLeft ? TEXT("LegL") : TEXT("LegR");
		const FName Knee = bLeft ? TEXT("KneeL") : TEXT("KneeR");
		const FName Foot = bLeft ? TEXT("FootL") : TEXT("FootR");
		const FName Tail = bLeft ? TEXT("HangTailL") : TEXT("HangTailR");
		Puppet->AddJoint(Arm, TEXT("Body"), FVector(0.f, 26.f * Right, 47.f), FRotator(5.f, 0.f, -7.f * Right));
		Piece(*Puppet, Arm, Look(TEXT("SM_WardenArm"), Coat), bLeft, TEXT("SM_UsherArm"), Put(0.f, 0.f, 0.f, 0.85f));
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(0.f, 10.5f * Right, -6.f), FRotator(8.f, 0.f, 0.f));
		Piece(*Puppet, Leg, TEXT("SM_WardenThigh"), bLeft, TEXT("SM_UsherThigh"));
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -41.f), FRotator(-16.f, 0.f, 0.f));
		Piece(*Puppet, Knee, TEXT("SM_WardenShin"), bLeft, TEXT("SM_UsherShin"));
		if (HasArt(this, TEXT("SM_WardenBoot")))        // the old shin has its shoe on
		{
			Puppet->AddJoint(Foot, Knee, FVector(0.f, 0.f, -37.f), FRotator(8.f, 0.f, 0.f));
			Puppet->AddPart(Foot, TEXT("SM_WardenBoot"), bLeft);
		}
		Puppet->AddJoint(Tail, TEXT("Body"), FVector(-12.f, 8.f * Right, -8.f));
		Puppet->AddPart(Tail, Look(TEXT("SM_WardenTail"), Coat), bLeft);
	}
	Puppet->AddJoint(TEXT("Baton"), TEXT("ArmR"), FVector(10.f, 0.f, -63.f), FRotator(18.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Baton"), Look(TEXT("SM_WardenBaton"), Stick), false, TEXT("SM_BailiffClub"), FTransform(FRotator(-90.f, 0.f, 0.f), FVector(26.f, 0.f, 0.f), FVector(0.8f)));
	Puppet->AddJoint(TEXT("HangWhistle"), TEXT("Body"), FVector(18.f, -9.f, 36.f));
	Puppet->AddPart(TEXT("HangWhistle"), TEXT("SM_WardenWhistle"));
	Puppet->AddSpring(TEXT("HangWhistle"), FVector(0.f, 0.f, -20.f), 90.f, 5.f, 4.f);
	Puppet->AddJoint(TEXT("SpinKey"), TEXT("Body"), FVector(-18.f, 0.f, 26.f), FRotator(82.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("SpinKey"), TEXT("SM_WardenKey"));

	if (!Eye) { return; }
	Lamp = NewObject<USpotLightComponent>(this);
	Lamp->SetupAttachment(Eye);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetRelativeRotation(FRotator(-15.f, 0.f, 0.f));       // it meets the floor from two steps ahead to the end of his sight
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(140.f);
	Lamp->SetLightColor(FLinearColor(1.f, 0.78f, 0.42f));
	Lamp->SetAttenuationRadius(SeeReach * 1.25f);
	Lamp->SetInnerConeAngle(SeeHalf * 0.8f);
	Lamp->SetOuterConeAngle(SeeHalf);
	Lamp->SetCastShadows(false);
	Lamp->SetMaxDrawDistance(4200.f);
	Lamp->RegisterComponent();
	AddInstanceComponent(Lamp);
}

void AGloamTinWarden::PlanRound()
{
	Round.Reset();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Home = Feet();
	const float Turn = Dice.FRandRange(0.f, 90.f);
	const float Which = Dice.FRand() < 0.5f ? 1.f : -1.f;
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector Goal = Home + GloamFoeTools::Way(Turn + 90.f * i * Which) * GloamTownFolkLocal::RoundWide;
		const FVector End = Mode ? Mode->ClampToFloor(Home, Goal) : Goal;
		if (FVector::Dist2D(End, Home) > 130.0) { Round.Add(End); }
	}
	Corner = 0;
}

void AGloamTinWarden::WokeUp()
{
	if (Spawn.bAwake || bSeen)
	{
		Super::WokeUp();
		bSeen = false;
		Alarm();
		return;
	}
	// He begins his round. Nobody is called: he knows of nothing yet.
	FGloamFoeHand::WakeQuietly(*this, Dice.FRandRange(4.f, 9.f));
	PlanRound();
}

void AGloamTinWarden::Alarm()
{
	if (bSeen || bFallen) { return; }
	bSeen = true;
	Say(EGloamVoice::Alert);
	if (Lamp) { Lamp->SetLightColor(FLinearColor(1.f, 0.38f, 0.16f)); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::LockOn, GetActorLocation(), 0.7f);
		Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0.0, 0.0, 110.0), FVector::UpVector, 14, 240.f, 0.5f, 1.4f, FLinearColor(1.f, 0.4f, 0.2f));
	}
	if (AGloamBrain* Brain = GetBrain()) { Brain->Urge(0.1f); }
}

void AGloamTinWarden::AwakeTick(float DeltaTime)
{
	using namespace GloamTownFolkLocal;
	Blink += DeltaTime;
	if (WindLeft > 0.f)
	{
		// Run down, he winds himself up again, tooth by tooth.
		WindLeft -= DeltaTime;
		WindBeat -= DeltaTime;
		if (WindBeat <= 0.f)
		{
			WindBeat = 0.22f;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Cue(EGloamCue::Lever, GetActorLocation(), 1.5f);
				Fx->Motes(EGloamMote::Spark, GetActorLocation() - GetActorForwardVector() * 24.0 + FVector(0.0, 0.0, 25.0), -GetActorForwardVector(), 4, 160.f, 0.7f, 0.8f);
			}
		}
	}
	if (Lamp)
	{
		const float Level = WindLeft > 0.f ? 25.f + 20.f * FMath::Sin(Blink * 22.f) : (bSeen ? 170.f : 140.f + 60.f * FMath::Clamp(Noticed / NoticeSeconds, 0.f, 1.f));
		Lamp->SetIntensity(FMath::Max(Level, 0.f));
	}
	if (bSeen) { return; }

	Puppet->ClearLook();                                // his face goes where he goes
	StandLeft = FMath::Max(StandLeft - DeltaTime, 0.f);
	const AGloamWizard* Hero = GetHeroUp();
	const bool bInLight = Hero && InLamp(GetActorLocation(), GetActorForwardVector(), Hero->GetActorLocation())
		&& SeesPoint(Hero->GetActorLocation()) && !GloamWickWorld::Hides(*Hero);
	Noticed = bInLight ? Noticed + DeltaTime : FMath::Max(Noticed - DeltaTime, 0.f);
	if (Noticed >= NoticeSeconds || UGloamPacks::IsRoused(*this)) { Alarm(); }
}

bool AGloamTinWarden::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (bSeen) { return false; }
	// Four corners, a short stop at each. Zero stands still.
	Out.Pace = 0.45f;
	Out.bFaceTravel = true;
	if (Round.Num() == 0 || StandLeft > 0.f)
	{
		Out.Way = FVector::ZeroVector;
		return true;
	}
	const FVector Gap = Round[Corner % Round.Num()] - Feet();
	const FVector Way = Gap.GetSafeNormal2D();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Gap.SizeSquared2D() < FMath::Square(60.0) || (Mode && !Mode->IsWalkable(GetActorLocation() + Way * 70.0)))
	{
		Corner = (Corner + 1) % Round.Num();
		StandLeft = 1.1f;
		Out.Way = FVector::ZeroVector;
		return true;
	}
	Out.Way = Way;
	return true;
}

bool AGloamTinWarden::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamTownFolkLocal;
	if (!bSeen) { return false; }
	if (!bWhistled)
	{
		Out.Id = Whistling;
		Out.Windup = Unhurried(WhistleWarning, WhistleWarning);     // the time to stop him is never shorter
		Out.Strike = 0.15f;
		Out.Recover = 0.4f;
		Out.Cooldown = 0.6f;
		return true;
	}
	if (!bClear) { return false; }
	if (Distance < BatonReach)
	{
		Out.Id = Baton;
		Out.Windup = Unhurried(BatonWarning, BatonLeast);
		Out.Strike = 0.2f;
		Out.Recover = 0.8f;
		Out.Cooldown = Dice.FRandRange(1.f, 1.8f);
		Out.TurnRate = 60.f;
		Out.bToken = true;
		return true;
	}
	if (Distance < DashLength - 60.f)
	{
		Out.Id = Dash;
		Out.Windup = Unhurried(DashWarning, DashLeast);
		Out.Strike = DashSeconds;
		Out.Recover = WindSeconds;
		Out.Cooldown = Dice.FRandRange(1.6f, 2.6f);
		Out.TurnRate = 720.f;
		Out.bToken = true;
		return true;
	}
	return false;
}

void AGloamTinWarden::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Ahead = FacingTo(AimPoint);
	bLanded = false;
	switch (Move.Id)
	{
	case Whistling:
		bWhistled = true;                               // once in his life, whether he gets to blow it or not
		Perform(EGloamAct::Shout, Move, 0.3f);
		if (Fx)
		{
			Fx->Cue(EGloamCue::GuardUp, GetActorLocation(), 1.6f);
			Fx->Ring(Feet(), 260.f, Move.Windup, EGloamElement::Force);
			Fx->Motes(EGloamMote::Glint, GetActorLocation() + Ahead * 24.0 + FVector(0.0, 0.0, 75.0), FVector::UpVector, 16, 120.f, 0.6f, 1.2f, FLinearColor(1.f, 0.85f, 0.4f));
		}
		break;
	case Baton:
		AimPoint = StopAtWall(Feet(), Ahead, BatonAhead);
		WarnCircle(AimPoint, BatonRadius, Move.Windup);
		Perform(EGloamAct::Slam, Move, 0.4f);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.9f); }
		break;
	default:
	{
		RunWay = Ahead;
		const FVector End = StopAtWall(Feet(), RunWay, DashLength);
		RunLeft = FMath::Max(static_cast<float>(FVector::Dist2D(End, Feet())) - GetSimpleCollisionRadius(), 0.f);
		AimPoint = End;
		WarnLine(Feet(), End, DashHalf * 2.f, Move.Windup);
		Perform(EGloamAct::Dash, Move, 0.4f);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.3f); }
		break;
	}
	}
}

void AGloamTinWarden::Whistle()
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Ring(Feet(), 700.f, 0.6f, EGloamElement::Force);
		Fx->Cue(EGloamCue::WispChime, GetActorLocation(), 1.9f);
		Fx->Cue(EGloamCue::OmenToll, GetActorLocation(), 1.8f);
	}
	if (!Mode) { return; }
	// The nearest first, and no more than four: he whistles for a patrol, not for the town.
	TArray<TPair<double, AGloamFoe*>> Near;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp() || Other->IsBoss() || !Other->MayBeLocked() || (Other->IsAwake() && !Other->IsUnaware())) { continue; }     // a doorway hears nothing
		const double Far = FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation());
		if (Far < FMath::Square(static_cast<double>(GloamTownFolk::WhistleReach))) { Near.Emplace(Far, Other); }
	}
	Near.Sort([](const TPair<double, AGloamFoe*>& A, const TPair<double, AGloamFoe*>& B) { return A.Key < B.Key; });
	for (int32 i = 0; i < Near.Num() && i < GloamTownFolk::WhistleMost; ++i)
	{
		AGloamFoe* Other = Near[i].Value;
		Other->Wake();
		if (AGloamTinWarden* Fellow = ::Cast<AGloamTinWarden>(Other)) { Fellow->Alarm(); }
		if (Fx) { Fx->Motes(EGloamMote::Glint, Other->GetActorLocation() + FVector(0.0, 0.0, Other->GetSimpleCollisionHalfHeight() + 20.0), FVector::UpVector, 10, 170.f, 0.4f, 1.3f, FLinearColor(1.f, 0.8f, 0.35f)); }
	}
}

void AGloamTinWarden::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	Puppet->Play(EGloamPose::Strike, FMath::Max(Move.Strike, 0.4f));
	if (Move.Id == Whistling)
	{
		Whistle();
		return;
	}
	if (Move.Id == Baton)
	{
		if (Fx)
		{
			Fx->Ring(AimPoint, BatonRadius, 0.22f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Dust, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 12, 240.f, 0.9f, 1.4f);
			Fx->Cue(EGloamCue::FoeStrike, AimPoint, 0.9f);
		}
		StrikeCircle(AimPoint, BatonRadius, MakeHit(1.f, EGloamElement::Force, 380.f));
		return;
	}
	if (Fx) { Fx->Cue(EGloamCue::ChargeRush, GetActorLocation(), 1.3f); }
}

void AGloamTinWarden::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamTownFolkLocal;
	if (Move.Id != Dash || RunLeft <= 0.f) { return; }
	const float Step = FMath::Min(DashLength / FMath::Max(Move.Strike, 0.1f) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), RunLeft);
	const bool bFree = Glide(this, RunWay * Step, false);
	RunLeft = bFree ? RunLeft - Step : 0.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && FMath::Fmod(Elapsed, 0.07f) < DeltaTime) { Fx->Motes(EGloamMote::Spark, Feet() + FVector(0.0, 0.0, 10.0), -RunWay, 6, 260.f, 0.6f); }
	AGloamCreature* Victim = Quarry();
	if (!bLanded && Victim && FVector::DistSquared2D(Victim->GetActorLocation(), GetActorLocation()) < FMath::Square(GloamFair::OutOfLine(DashHalf)) && SeesPoint(Victim->GetActorLocation()))
	{
		bLanded = true;
		StrikeOne(Victim, MakeHit(1.1f, EGloamElement::Volt, 420.f));
	}
}

void AGloamTinWarden::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	RunLeft = 0.f;
	if (Move.Id == GloamTownFolkLocal::Whistling && bCut)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Denied, GetActorLocation(), 1.2f); }     // a croak instead of a whistle
	}
	if (Move.Id == GloamTownFolkLocal::Dash && !bCut) { WindLeft = Move.Recover; }
}

float AGloamTinWarden::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Hit.bStatus || Amount > 0.f) { Alarm(); }
	return Amount;
}

void AGloamTinWarden::FallShown()
{
	Super::FallShown();
	if (Lamp) { Lamp->SetVisibility(false); }
}

// ---------------------------------------------------------------- Shutterback

AGloamShutterback::AGloamShutterback(const FObjectInitializer& Init) : Super(Init) { FarLimit = 240.f; }

void AGloamShutterback::BuildBody()
{
	using namespace GloamTownFolkLocal;
	using namespace GloamFolk4;
	const TCHAR V = RollLook(Dice);
	const bool bNew = HasArt(this, Look(TEXT("SM_ShutterHouse"), V));
	Puppet->SetGait(EGloamGait::Walk, 130.f, Row.Speed);
	Puppet->Style.StepHeight = 12.f;
	Puppet->Style.FootWeight = 0.8f;
	Puppet->Style.Breath = 1.6f;
	Puppet->Style.Twist = 0.2f;
	Puppet->Style.HeadYaw = 35.f;
	Puppet->Style.JawOpen = 34.f;
	Puppet->Style.Loose = 0.05f;

	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 62.f));
	Piece(*Puppet, TEXT("Body"), TEXT("SM_ShutterBody"), false, TEXT("SM_BoarChest"), Put(0.f, 0.f, -4.f, 0.95f));
	Puppet->AddJoint(TEXT("House"), TEXT("Body"), FVector(-6.f, 0.f, -36.f));
	Piece(*Puppet, TEXT("House"), Look(TEXT("SM_ShutterHouse"), V), false, TEXT("SM_Town_Big"), FTransform(FRotator(0.f, 0.f, 0.f), FVector(-6.f, 0.f, 26.f), FVector(0.42f, 0.5f, 0.46f)));
	for (const float Right : { -1.f, 1.f })
	{
		const bool bLeft = Right < 0.f;
		const FName Leaf = bLeft ? TEXT("ShutterL") : TEXT("ShutterR");
		Puppet->AddJoint(Leaf, TEXT("House"), FVector(56.f, 31.f * Right, 5.f));
		Piece(*Puppet, Leaf, Look(TEXT("SM_ShutterLeaf"), V), bLeft, TEXT("SM_BailiffDoor"), FTransform(FQuat::Identity, FVector(0.f, -15.f, 34.f), FVector(0.6f, 0.38f, 0.55f)));
	}
	Puppet->AddJoint(TEXT("Peep"), TEXT("House"), FVector(V == TEXT('B') ? 63.f : 56.f, 0.f, 37.f));
	if (bNew) { Puppet->AddPart(TEXT("Peep"), TEXT("SM_ShutterPeep")); }
	else
	{
		for (const float Right : { -1.f, 1.f }) { Puppet->AddPiece(TEXT("Peep"), TEXT("SM_WarmMote"), Put(8.f, 11.f * Right, 0.f, 0.35f)); }
	}
	Puppet->AddJoint(TEXT("BackDoor"), TEXT("House"), FVector(-56.f, 19.f, 7.f), FRotator(0.f, -48.f, 0.f));
	Piece(*Puppet, TEXT("BackDoor"), Look(TEXT("SM_ShutterBackDoor"), V), false, TEXT("SM_BailiffDoor"), FTransform(FQuat::Identity, FVector(0.f, -19.f, 34.f), FVector(0.6f, 0.46f, 0.55f)));

	Puppet->AddJoint(TEXT("Neck"), TEXT("Body"), FVector(36.f, 0.f, -4.f));
	Puppet->AddJoint(TEXT("Head"), TEXT("Neck"), FVector::ZeroVector);
	Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_ShutterHead"), V), false, TEXT("SM_BoarHead"), Put(20.f, 0.f, 0.f, 0.7f));
	if (bNew) { Puppet->AddPart(TEXT("Head"), TEXT("SM_ShutterEyes")); }
	Puppet->AddJoint(TEXT("Jaw"), TEXT("Head"), FVector(4.f, 0.f, -9.f));
	Piece(*Puppet, TEXT("Jaw"), TEXT("SM_ShutterJaw"), false, TEXT("SM_BoarJaw"), Put(18.f, 0.f, -3.f, 0.75f));
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFront = i < 2;
		const float Right = (i == 0 || i == 3) ? -1.f : 1.f;       // diagonal pairs trot together
		const bool bLeft = Right < 0.f;
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		Puppet->AddJoint(Leg, TEXT("Body"), bFront ? FVector(30.f, 36.f * Right, -14.f) : FVector(-36.f, 36.f * Right, -12.f), FRotator(bFront ? -14.f : 26.f, 0.f, 0.f));
		Piece(*Puppet, Leg, bFront ? TEXT("SM_ShutterArm") : TEXT("SM_ShutterThigh"), bLeft, bFront ? TEXT("SM_BoarArm") : TEXT("SM_BoarThigh"), Put(0.f, 0.f, 3.f, 0.85f));
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, bFront ? -26.f : -28.f), FRotator(bFront ? 24.f : -40.f, 0.f, 0.f));
		Piece(*Puppet, Knee, bFront ? TEXT("SM_ShutterFore") : TEXT("SM_ShutterShank"), bLeft, bFront ? TEXT("SM_BoarFore") : TEXT("SM_BoarShank"), Put(0.f, 0.f, 0.f, 0.85f));
	}
	Puppet->AddJoint(TEXT("Tail1"), TEXT("Body"), FVector(-54.f, 0.f, -4.f), FRotator(12.f, 0.f, 0.f));
	Piece(*Puppet, TEXT("Tail1"), TEXT("SM_ShutterTail"), false, TEXT("SM_BoarTail"), Put(-15.f, 0.f, 0.f));

	for (int32 i = 0; i < 3; ++i) { Tiles.Add(Loose(*this, Look(TEXT("SM_ShutterSlate"), V), TEXT("SM_ShutterSlate_A"))); }
	Slates.SetNum(3);
	Shown = 0.f;
	ShowHouse(0.f);
}

// One number moves the whole house: the leaves, the neck and how deep it sits.
void AGloamShutterback::ShowHouse(float DeltaTime)
{
	Shown = FMath::Clamp(Shown + (IsShut() ? -1.f : 1.f) * DeltaTime / 0.15f, 0.f, 1.f);
	const double Beat = GetWorld() ? FMath::Fmod(GetWorld()->GetTimeSeconds(), 600.0) : 0.0;
	for (const float Right : { -1.f, 1.f })
	{
		if (USceneComponent* Leaf = Puppet->FindJoint(Right < 0.f ? TEXT("ShutterL") : TEXT("ShutterR"))) { Leaf->SetRelativeRotation(FRotator(0.f, 128.f * Right * Shown, 0.f)); }
	}
	if (USceneComponent* Door = Puppet->FindJoint(TEXT("BackDoor"))) { Door->SetRelativeRotation(FRotator(0.0, -52.0 + 22.0 * FMath::Sin(Beat * 2.6), 0.0)); }
	if (USceneComponent* Neck = Puppet->FindJoint(TEXT("Neck")))
	{
		Neck->SetRelativeLocation(FVector(FMath::Lerp(-8.f, 36.f, Shown), 0.f, -4.f));
		Neck->SetRelativeScale3D(FVector(FMath::Max(Shown, 0.02f)));        // a head behind shutters would look through them
	}
	if (USceneComponent* Peep = Puppet->FindJoint(TEXT("Peep")))
	{
		const bool bOpenEyes = Shown < 0.3f && BlinkLeft > 0.1f;
		Peep->SetVisibility(bOpenEyes, true);
	}
	Puppet->SetSag(FMath::Lerp(26.f, 0.f, Shown));
}

void AGloamShutterback::WokeUp()
{
	if (Spawn.bAwake || !bFolded)
	{
		Super::WokeUp();
		if (bFolded) { Open(); }
		return;
	}
	FGloamFoeHand::WakeQuietly(*this, 1.0e6f);          // a doorway says nothing
}

void AGloamShutterback::DozedOff()
{
	DropSlates();
	bFolded = true;
	bGreeted = false;
	bGuarding = false;
	ShowHouse(1.f);
}

void AGloamShutterback::Open()
{
	if (!bFolded || bFallen) { return; }
	bFolded = false;
	FGloamFoeHand::NextIdle(*this, 5.f);
	Say(EGloamVoice::Alert);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::SmashWood, GetActorLocation(), 1.3f);
		Fx->Cue(EGloamCue::TraderBell, GetActorLocation(), 0.8f);        // the bell over the door
		Fx->Motes(EGloamMote::Dust, GetActorLocation() + GetActorForwardVector() * 60.0, GetActorForwardVector() + FVector(0.0, 0.0, 0.4), 18, 260.f, 0.6f, 1.6f);
	}
	if (AGloamBrain* Brain = GetBrain()) { Brain->Urge(0.f); }
}

float AGloamShutterback::TurnSpeed() const { return bFolded ? 0.f : 150.f * FMath::Max(TravelPace(), 0.4f); }

void AGloamShutterback::AwakeTick(float DeltaTime)
{
	Struck = FMath::Max(Struck - DeltaTime * 0.8f, 0.f);
	ShutRest = FMath::Max(ShutRest - DeltaTime, 0.f);
	SlateRest = FMath::Max(SlateRest - DeltaTime, 0.f);
	BlinkLeft -= DeltaTime;
	if (BlinkLeft <= 0.f) { BlinkLeft = Dice.FRandRange(1.6f, 4.5f); }
	if (bFolded)
	{
		Puppet->ClearLook();
		const AGloamWizard* Hero = GetHeroUp();
		if ((Hero && FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) < FMath::Square(static_cast<double>(GloamTownFolk::WelcomeReach)) && SeesPoint(Hero->GetActorLocation()))
			|| UGloamPacks::IsRoused(*this)) { Open(); }
	}
	ShowHouse(DeltaTime);
	TickSlates(DeltaTime);
}

bool AGloamShutterback::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamTownFolkLocal;
	if (!bGreeted)
	{
		// Good evening. No harm in it, only the time to step back.
		Out.Id = Welcome;
		Out.Windup = Unhurried(WelcomeWarning, WelcomeWarning);
		Out.Strike = 0.1f;
		Out.Recover = 0.2f;
		Out.Cooldown = 0.3f;
		return true;
	}
	if (Struck >= ShutAfter && ShutRest <= 0.f)
	{
		Out.Id = Shutting;
		Out.Windup = 0.12f;
		Out.Strike = ShutSeconds;
		Out.Recover = 0.25f;
		Out.Cooldown = 0.4f;
		return true;
	}
	if (!bClear) { return false; }
	if (Distance < BiteLength + 10.f && (Distance < 260.f || SlateRest > 0.f || Dice.FRand() < 0.5f))
	{
		Out.Id = Bite;
		Out.Windup = Unhurried(BiteWarning, BiteLeast);
		Out.Strike = BiteSeconds;
		Out.Recover = 0.95f;
		Out.Cooldown = Dice.FRandRange(1.1f, 1.9f);
		Out.TurnRate = 420.f;
		Out.bToken = true;
		return true;
	}
	if (Distance < 950.f && Distance > 200.f && SlateRest <= 0.f)
	{
		Out.Id = Throwing;
		Out.Windup = 0.55f;
		Out.Strike = SlateGap * 2.f;
		Out.Recover = 0.5f;
		Out.Cooldown = Dice.FRandRange(1.f, 1.7f);
		Out.TurnRate = 200.f;
		return true;
	}
	return false;
}

void AGloamShutterback::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	bLanded = false;
	RunLeft = 0.f;
	switch (Move.Id)
	{
	case Welcome:
		bGreeted = true;
		Puppet->Play(EGloamPose::Windup, Move.Windup);
		break;
	case Shutting:
		if (Fx) { Fx->Cue(EGloamCue::DoorGrind, GetActorLocation(), 1.6f); }
		break;
	case Throwing:
		SlateRest = Dice.FRandRange(5.f, 7.f);
		for (int32 i = 0; i < Slates.Num(); ++i)
		{
			if (Slates[i].Mark.IsOn()) { continue; }
			Slates[i].bThrown = false;
			Slates[i].WarnIn = 0.001f + SlateGap * i;
		}
		Puppet->Play(EGloamPose::Cast, Move.Windup + Move.Strike);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.85f); }
		break;
	default:
	{
		RunWay = FacingTo(AimPoint);
		const float Wide = GetSimpleCollisionRadius() + BiteGap + GloamFair::LineEdge;
		const FVector End = StopAtWall(Feet(), RunWay, BiteLength);
		RunLeft = FMath::Max(static_cast<float>(FVector::Dist2D(End, Feet())) - GetSimpleCollisionRadius(), 0.f);
		AimPoint = Feet() + RunWay * BiteLength;
		WarnLine(Feet(), End, Wide * 2.f, Move.Windup);
		Perform(EGloamAct::Dash, Move, 0.4f);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.6f); }
		break;
	}
	}
}

void AGloamShutterback::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Move.Id == Shutting)
	{
		bGuarding = true;
		Struck = 0.f;
		ShutRest = 8.f;
		if (Fx) { Fx->Cue(EGloamCue::GuardUp, GetActorLocation(), 0.7f); }
	}
	else if (Move.Id == Bite)
	{
		Puppet->Play(EGloamPose::Strike, 0.4f);
		if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.6f); }
	}
}

void AGloamShutterback::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamTownFolkLocal;
	if (Move.Id != Bite) { return; }
	if (RunLeft > 0.f)
	{
		const float Step = FMath::Min(BiteLength / FMath::Max(Move.Strike, 0.1f) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), RunLeft);
		RunLeft = Glide(this, RunWay * Step, false) ? RunLeft - Step : 0.f;
	}
	AGloamCreature* Victim = Quarry();
	if (bLanded || !Victim || GapTo(Victim) > BiteGap || !SeesPoint(Victim->GetActorLocation())) { return; }
	// What stands behind it is safe: it bites with the front.
	if ((FacingTo(Victim->GetActorLocation()) | RunWay) < 0.0) { return; }
	bLanded = true;
	StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 460.f));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::SmashWood, GetActorLocation(), 0.7f); }
}

void AGloamShutterback::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	RunLeft = 0.f;
	bGuarding = false;
	if (!bCut) { return; }
	// A blow that staggers it stops the slates it has not announced yet.
	for (FSlate& One : Slates)
	{
		if (!One.bThrown) { One.WarnIn = 0.f; }
	}
}

void AGloamShutterback::TickSlates(float DeltaTime)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Roof = GetActorLocation() + FVector(0.0, 0.0, GetSimpleCollisionHalfHeight() + 30.0);
	for (int32 i = 0; i < Slates.Num(); ++i)
	{
		FSlate& One = Slates[i];
		UStaticMeshComponent* Tile = Tiles.IsValidIndex(i) ? Tiles[i] : nullptr;
		if (One.WarnIn > 0.f)
		{
			One.WarnIn -= DeltaTime;
			if (One.WarnIn > 0.f) { continue; }
			One.WarnIn = 0.f;
			const AActor* Target = TargetActor();
			if (!Target) { continue; }
			// The first where you stand, the others to your left and right: forwards and back is the way out.
			const FVector Way = FacingTo(Target->GetActorLocation());
			const FVector Side = FVector(-Way.Y, Way.X, 0.0) * (i == 0 ? 0.0 : (i == 1 ? SlateBeside : -SlateBeside));
			const AGloamGameMode* Mode = AGloamGameMode::Get(this);
			const FVector There = FeetOf(Target);
			One.At = Mode ? Mode->ClampToFloor(There, There + Side) : There + Side;
			One.bThrown = true;
			One.Mark.Circle(*this, One.At, SlateRadius, SlateWarning);
			if (Tile) { Tile->SetVisibility(true); }
			if (Fx) { Fx->Cue(EGloamCue::KnifeThrow, Roof, 0.6f); }
		}
		if (!One.Mark.IsOn()) { continue; }
		const bool bLands = One.Mark.Step(DeltaTime, this);
		if (!bLands)
		{
			const float Share = 1.f - One.Mark.Left / SlateWarning;
			if (Tile) { Tile->SetWorldLocationAndRotation(GloamFolk4::OnCurve(Roof, One.At + FVector(0.0, 0.0, 6.0), Share, 260.f), FRotator(Share * 40.f, Share * 1400.f, 12.f)); }
			continue;
		}
		if (Tile) { Tile->SetVisibility(false); }
		if (Fx)
		{
			Fx->Motes(EGloamMote::Chip, One.At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 330.f, 0.8f, 1.2f, FLinearColor(0.4f, 0.42f, 0.48f));
			Fx->Ring(One.At, SlateRadius, 0.2f, EGloamElement::Force);
			Fx->Cue(EGloamCue::SmashPot, One.At, 1.2f);
		}
		StrikeCircle(One.At, SlateRadius, MakeHit(0.6f, EGloamElement::Force, 160.f), false);     // from above: a low wall does not help
	}
}

void AGloamShutterback::DropSlates()
{
	for (int32 i = 0; i < Slates.Num(); ++i)
	{
		Slates[i].Mark.Cancel(this);
		Slates[i].WarnIn = 0.f;
		if (Tiles.IsValidIndex(i) && Tiles[i]) { Tiles[i]->SetVisibility(false); }
	}
}

float AGloamShutterback::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const bool bBlow = Hit.bStatus;                     // burning has no direction
	const FVector From = Causer && FVector::DistSquared2D(Hit.Origin, GetActorLocation()) < 1.0 ? Causer->GetActorLocation() : Hit.Origin;
	const bool bFront = bBlow && GloamTownFolk::FromFront(GetActorLocation(), GetActorForwardVector(), From);
	const bool bShutNow = IsShut();
	if (bFront && bShutNow)
	{
		Hit.bStagger = false;
		Hit.PushSpeed = 0.f;
	}
	float Amount = Super::FilterHit(Hit, Causer);
	if (Amount < 0.f) { return Amount; }
	if (bBlow) { Open(); }
	if (bFront) { Struck += 1.f; }
	if (!bFront || !bShutNow) { return Amount; }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splinter, GetActorLocation() + GetActorForwardVector() * GetSimpleCollisionRadius(), GetActorForwardVector(), 5, 220.f, 0.6f);
		Fx->Cue(EGloamCue::GuardHit, GetActorLocation(), 0.7f);
	}
	return Amount * GloamTownFolk::ShutShare;
}

void AGloamShutterback::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	DropSlates();
	bFolded = false;
	Super::Fall(Causer);
}

void AGloamShutterback::EndPlay(const EEndPlayReason::Type Reason)
{
	DropSlates();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Wax Dancers

AGloamWaxDancer::AGloamWaxDancer(const FObjectInitializer& Init) : Super(Init) { FarLimit = 140.f; }

// The nearest one that dances alone.
AGloamWaxDancer* AGloamWaxDancer::FindFree() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return nullptr; }
	AGloamWaxDancer* Best = nullptr;
	double BestFar = FMath::Square(900.0);
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Any = Entry.Get();
		if (!Any || Any == this || !Any->IsUp() || Any->GetKind() != EGloamFoeKind::WaxDancer) { continue; }
		AGloamWaxDancer* Other = ::Cast<AGloamWaxDancer>(Any);
		if (!Other || Other->bHadPartner) { continue; }
		const double Far = FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation());
		if (Far < BestFar)
		{
			BestFar = Far;
			Best = Other;
		}
	}
	return Best;
}

void AGloamWaxDancer::Join(AGloamWaxDancer& Other)
{
	Partner = &Other;
	Other.Partner = this;
	bHadPartner = Other.bHadPartner = true;
	bAlone = Other.bAlone = false;
	bLead = !Other.bLead;
	ThreadRest = Other.ThreadRest = Dice.FRandRange(1.2f, 2.4f);
}

void AGloamWaxDancer::BuildBody()
{
	using namespace GloamTownFolkLocal;
	using namespace GloamFolk4;
	// He or she: whoever comes second is the other half of the one that already waits here.
	AGloamWaxDancer* Waiting = FindFree();
	if (Waiting) { Join(*Waiting); }
	const TCHAR V = RollLook(Dice);
	RoundWay = Dice.FRand() < 0.5f ? 1.f : -1.f;
	Puppet->Style.ArmRaise = 0.45f;

	if (bLead)
	{
		Puppet->SetGait(EGloamGait::Walk, 165.f, Row.Speed);
		Puppet->Style.StepHeight = 20.f;
		Puppet->Style.Breath = 1.2f;
		Puppet->Style.Bend = 0.8f;
		Puppet->Style.LeanShare = 1.6f;
		Puppet->Style.Loose = 0.25f;
		Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 94.f));
		Piece(*Puppet, TEXT("Body"), Look(TEXT("SM_WaxLeadBody"), V), false, TEXT("SM_DiverBody"), Put(0.f, 0.f, -8.f, 0.8f));
		Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 54.f));
		Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_WaxLeadHead"), V), false, TEXT("SM_ChimeHead"), Put(0.f, 0.f, 0.f, 0.85f));
		const FVector Wick = V == TEXT('A') ? FVector(-2.f, 0.f, 41.f) : (V == TEXT('B') ? FVector(-1.f, 0.f, 50.f) : FVector(0.f, 0.f, 38.f));
		Flame = Puppet->AddJoint(TEXT("Flame"), TEXT("Head"), Wick);
		Piece(*Puppet, TEXT("Flame"), TEXT("SM_WaxFlame"), false, TEXT("SM_WarmMote"), FTransform(FQuat::Identity, FVector(0.f, 0.f, 4.f), FVector(0.35f, 0.35f, 0.7f)));
		Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -20.f, 43.f), FRotator(-34.f, 0.f, 14.f));
		Piece(*Puppet, TEXT("ArmL"), Look(TEXT("SM_WaxLeadArm"), V), true, TEXT("SM_ChimeArm"));
		Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 20.f, 43.f), FRotator(18.f, 0.f, -72.f));
		Piece(*Puppet, TEXT("ArmR"), Look(TEXT("SM_WaxLeadArm"), V), false, TEXT("SM_ChimeArm"));
		Palm = Puppet->AddJoint(TEXT("PalmR"), TEXT("ArmR"), FVector(10.f, 0.f, -54.f));
		for (const float Right : { -1.f, 1.f })
		{
			const bool bLeft = Right < 0.f;
			const FName Leg = bLeft ? TEXT("LegL") : TEXT("LegR");
			const FName Knee = bLeft ? TEXT("KneeL") : TEXT("KneeR");
			const FName Tail = bLeft ? TEXT("HangTailL") : TEXT("HangTailR");
			Puppet->AddJoint(Leg, TEXT("Body"), FVector(0.f, 9.f * Right, -5.f), FRotator(7.f, 0.f, 0.f));
			Piece(*Puppet, Leg, TEXT("SM_WaxLeadThigh"), bLeft, TEXT("SM_UsherThigh"), Put(0.f, 0.f, 0.f, 0.8f));
			Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -43.f), FRotator(-13.f, 0.f, 0.f));
			Piece(*Puppet, Knee, TEXT("SM_WaxLeadShin"), bLeft, TEXT("SM_UsherShin"), Put(0.f, 0.f, 0.f, 0.8f));
			Puppet->AddJoint(Tail, TEXT("Body"), FVector(-10.f, 6.f * Right, -4.f), FRotator(-6.f, 0.f, 0.f));
			Puppet->AddPart(Tail, Look(TEXT("SM_WaxLeadTail"), V), bLeft);
		}
	}
	else
	{
		Puppet->SetGait(EGloamGait::Float, 200.f, Row.Speed);
		Puppet->Style.Breath = 0.8f;
		Puppet->Style.Bend = 0.7f;
		Puppet->Style.LeanShare = 1.5f;
		Puppet->Style.Loose = 0.15f;
		Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 104.f));
		Piece(*Puppet, TEXT("Body"), Look(TEXT("SM_WaxPartnerBody"), V), false, TEXT("SM_DiverBody"), Put(0.f, 0.f, -10.f, 0.72f));
		Skirt = Puppet->AddJoint(TEXT("Skirt"), TEXT("Body"), FVector::ZeroVector);
		Piece(*Puppet, TEXT("Skirt"), Look(TEXT("SM_WaxPartnerSkirt"), V), false, TEXT("SM_ChimeRobe"), FTransform(FQuat::Identity, FVector(0.f, 0.f, -94.f), FVector(1.05f, 1.05f, 0.95f)));
		Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(0.f, 0.f, 45.f));
		Piece(*Puppet, TEXT("Head"), Look(TEXT("SM_WaxPartnerHead"), V), false, TEXT("SM_ChimeHead"), Put(0.f, 0.f, 0.f, 0.8f));
		const FVector Wick = V == TEXT('A') ? FVector(-4.f, 0.f, 45.f) : (V == TEXT('B') ? FVector(-1.f, 0.f, 41.f) : FVector(-3.f, 0.f, 40.f));
		Flame = Puppet->AddJoint(TEXT("Flame"), TEXT("Head"), Wick);
		Piece(*Puppet, TEXT("Flame"), TEXT("SM_WaxFlame"), false, TEXT("SM_WarmMote"), FTransform(FQuat::Identity, FVector(0.f, 0.f, 4.f), FVector(0.35f, 0.35f, 0.7f)));
		if (V == TEXT('A') && HasArt(this, TEXT("SM_WaxFlame")))
		{
			for (const float Right : { -1.f, 1.f }) { Puppet->AddPiece(TEXT("Head"), TEXT("SM_WaxFlame"), Put(-6.f, 8.f * Right, 38.f, 0.7f)); }
		}
		Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -16.f, 37.f), FRotator(18.f, 0.f, 74.f));
		Piece(*Puppet, TEXT("ArmL"), TEXT("SM_WaxPartnerArm"), true, TEXT("SM_ChimeArm"));
		Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 16.f, 37.f), FRotator(42.f, 0.f, -34.f));
		Piece(*Puppet, TEXT("ArmR"), TEXT("SM_WaxPartnerArm"), false, TEXT("SM_ChimeArm"));
		Palm = Puppet->AddJoint(TEXT("PalmL"), TEXT("ArmL"), FVector(10.f, 0.f, -54.f));
	}
	Puddle = Loose(*this, TEXT("SM_WaxPuddle"));
}

bool AGloamWaxDancer::IsPairUp() const
{
	const AGloamWaxDancer* Other = Partner.Get();
	return Other && Other->IsUp() && Other->IsAwake() && !Other->IsSoft() && !IsSoft() && Other->BowLeft <= 0.f && !FGloamFoeHand::IsBusy(*Other);
}

void AGloamWaxDancer::ShowThread(bool bOn)
{
	if (bOn == (Thread != 0)) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!bOn)
	{
		if (Fx) { Fx->EndPool(Thread); }
		Thread = 0;
		return;
	}
	const AGloamWaxDancer* Other = Partner.Get();
	if (Fx && Other && Palm && Other->GetPalm()) { Thread = Fx->Chain(Palm, Other->GetPalm(), EGloamElement::Force, 0.25f); }
}

bool AGloamWaxDancer::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	using namespace GloamTownFolkLocal;
	if (!bClear || Distance > DanceReach || !Target || bAlone) { return false; }
	const AGloamWaxDancer* Other = Partner.Get();
	const FVector Hero = Target->GetActorLocation();
	if (!Other || !Other->IsUp() || !Other->IsAwake()) { return false; }
	Out.bFaceTravel = false;
	if (bLead)
	{
		Out.Way = GloamFoeTools::RoundAt(*this, Hero, Distance, DanceRing, RoundWay);
		Out.Pace = 0.5f;
		return true;
	}
	// She keeps to the far side of the hero, whatever he does. So he is always between them unless he works at it.
	float Left = 0.f;
	const FVector Wanted = Opposite(Other->GetActorLocation(), Hero, DanceRing) - Hero;
	Out.Way = GloamPackRules::WayRound(GetActorLocation(), Hero, Wanted, DanceRing, Left);
	Out.Pace = Left > 200.f ? 1.f : 0.6f;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Out.Way.IsNearlyZero() && !Mode->IsWalkable(GetActorLocation() + Out.Way * 120.0)) { Out.Way = GloamFoeTools::RoundAt(*this, Hero, Distance, DanceRing, RoundWay); }
	return true;
}

bool AGloamWaxDancer::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamTownFolkLocal;
	if (!bClear) { return false; }
	AGloamWaxDancer* Other = Partner.Get();
	const bool bOtherFree = !Other || !Other->IsUp() || !FGloamFoeHand::IsBusy(*Other);
	if (Distance < SpinRadius + 25.f && bOtherFree)
	{
		Out.Id = Spinning;
		Out.Windup = Unhurried(SpinWarning, SpinLeast);
		Out.Strike = 0.35f;
		Out.Recover = 0.75f;
		Out.Cooldown = Dice.FRandRange(1.4f, 2.4f);
		Out.bToken = true;
		return true;
	}
	if (!bLead || bAlone || ThreadRest > 0.f || !IsPairUp()) { return false; }
	const AActor* Target = TargetActor();
	const double Wide = FVector::Dist2D(GetActorLocation(), Other->GetActorLocation());
	if (!Target || Wide < ThreadLeastWide || Wide > ThreadMost || !SeesPoint(Other->GetActorLocation())) { return false; }
	const FVector There = FeetOf(Target);
	if (FVector::DistSquared2D(FMath::ClosestPointOnSegment(There, Feet(), FeetOf(Other)), There) > FMath::Square(260.0)) { return false; }
	Out.Id = Threading;
	Out.Windup = Unhurried(ThreadWarning, ThreadLeast);
	Out.Strike = ThreadBurns;
	Out.Recover = 0.6f;
	Out.Cooldown = 0.8f;
	return true;
}

void AGloamWaxDancer::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	AGloamWaxDancer* Other = Partner.Get();
	bLanded = false;
	MoveNow = Move.Id;
	if (Move.Id == Spinning)
	{
		AimPoint = Feet();
		WarnCircle(AimPoint, SpinRadius, Move.Windup);
		Perform(EGloamAct::Spin, Move, 0.4f);
		if (Other && Other->IsUp()) { Other->HoldLeft = FMath::Max(Other->HoldLeft, Move.Windup * 0.7f); }     // the other one looks on
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.4f); }
		return;
	}
	if (!Other) { return; }
	ThreadRest = Dice.FRandRange(3.4f, 5.2f);
	ThreadFrom = Feet();
	ThreadTo = FeetOf(Other);
	Other->HoldLeft = Move.Windup + Move.Strike + 0.1f;
	WarnLine(ThreadFrom, ThreadTo, ThreadHalf * 2.f, Move.Windup);
	Puppet->Play(EGloamPose::Cast, Move.Windup + Move.Strike);
	if (Other->GetPuppet()) { Other->GetPuppet()->Play(EGloamPose::Cast, Move.Windup + Move.Strike); }
	if (Fx)
	{
		Fx->Cue(EGloamCue::CoilHum, GetActorLocation(), 1.5f);
		Fx->Motes(EGloamMote::Ember, Palm ? Palm->GetComponentLocation() : GetActorLocation(), FVector::UpVector, 10, 120.f, 0.7f);
		Fx->Motes(EGloamMote::Ember, Other->GetPalm() ? Other->GetPalm()->GetComponentLocation() : Other->GetActorLocation(), FVector::UpVector, 10, 120.f, 0.7f);
	}
}

void AGloamWaxDancer::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamTownFolkLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Move.Id == Spinning)
	{
		Puppet->Play(EGloamPose::Strike, 0.4f);
		if (Fx)
		{
			Fx->Ring(AimPoint, SpinRadius, 0.25f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Ember, GetActorLocation(), GetActorForwardVector(), 18, 300.f, 1.f);
			Fx->Cue(EGloamCue::LampSpin, GetActorLocation(), 1.1f);
		}
		StrikeCircle(AimPoint, SpinRadius, MakeHit(0.9f, EGloamElement::Ember, 260.f));
		return;
	}
	if (Fx)
	{
		const FVector Up(0.0, 0.0, 70.0);
		Fx->Beam(ThreadFrom + Up, ThreadTo + Up, ThreadHalf, Move.Strike, EGloamElement::Ember);
		Fx->Cue(EGloamCue::LanceCast, (ThreadFrom + ThreadTo) * 0.5, 1.4f);
	}
	bLanded = StrikeLine(ThreadFrom, ThreadTo, ThreadHalf, MakeHit(1.f, EGloamElement::Ember)) > 0.f;
}

void AGloamWaxDancer::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamTownFolkLocal;
	if (Move.Id != Threading || bLanded || Elapsed < DeltaTime * 1.5f) { return; }
	// It goes on burning for half a second. Whoever walks into it is hurt once.
	AGloamCreature* Victim = Quarry();
	if (!Victim) { return; }
	const FVector There = FeetOf(Victim);
	const FVector Nearest = FMath::ClosestPointOnSegment(There, ThreadFrom, ThreadTo);
	if (FVector::DistSquared2D(Nearest, There) > FMath::Square(ThreadHalf - GloamFair::LineEdge + GloamFair::HeroRadius)) { return; }
	FGloamHit Hit = MakeHit(1.f, EGloamElement::Ember);
	Hit.Origin = Nearest;
	bLanded = StrikeOne(Victim, Hit) > 0.f;
}

void AGloamWaxDancer::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	MoveNow = 0;
	if (Move.Id != GloamTownFolkLocal::Threading || !bCut) { return; }
	if (AGloamWaxDancer* Other = Partner.Get()) { Other->HoldLeft = 0.f; }
}

void AGloamWaxDancer::AwakeTick(float DeltaTime)
{
	using namespace GloamTownFolkLocal;
	HoldLeft = FMath::Max(HoldLeft - DeltaTime, 0.f);
	ThreadRest = FMath::Max(ThreadRest - DeltaTime, 0.f);
	const bool bBowed = BowLeft > 0.f;
	BowLeft = FMath::Max(BowLeft - DeltaTime, 0.f);
	const bool bWasSoft = SoftLeft > 0.f;
	SoftLeft = FMath::Max(SoftLeft - DeltaTime, 0.f);
	if (SoftLeft > 0.f) { GetCharacterMovement()->MaxWalkSpeed *= 0.7f; }      // Tick has just set it afresh
	if (BowLeft > 0.f) { Puppet->SetTurn(FRotator(-34.f, 0.f, 0.f)); }
	else if (SoftLeft > 0.f) { Puppet->SetTurn(FRotator(-9.f, 0.f, 7.f)); }
	else if (bBowed || bWasSoft) { Puppet->SetTurn(FRotator::ZeroRotator); }

	const AGloamBrain* Brain = GetBrain();
	const bool bTurning = Brain && Brain->IsAttacking();
	if (Skirt)
	{
		SkirtTurn = FMath::Fmod(SkirtTurn + DeltaTime * (bTurning ? 900.f : 90.f), 360.f);
		Skirt->SetRelativeRotation(FRotator(0.f, SkirtTurn, 0.f));
	}
	if (Flame)
	{
		const float Beat = GetWorld() ? static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 600.0)) : 0.f;
		Flame->SetRelativeScale3D(FVector(1.f, 1.f, 1.f + 0.18f * FMath::Sin(Beat * 17.f) + 0.1f * FMath::Sin(Beat * 29.f)));
	}

	AGloamWaxDancer* Other = Partner.Get();
	if (!bHadPartner)
	{
		LookLeft += DeltaTime;
		if (LookLeft < 0.6f) { return; }
		LookLeft = 0.f;
		if (AGloamWaxDancer* Found = FindFree()) { Join(*Found); }
		else
		{
			// Nobody dances alone from the start: the other one steps out of the shadow behind.
			const FVector Side = GetActorRightVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::RightVector);
			AGloamFoe* Called = Summon(EGloamFoeKind::WaxDancer, Feet() + Side * 170.0);       // it finds this one while it is built
			if (!Called)
			{
				bHadPartner = true;
				bAlone = true;
			}
		}
		return;
	}
	if (!bAlone && !Other) { PartnerFell(); }               // removed without a fall
	if (!bLead || bAlone || !Other) { ShowThread(false); return; }
	const bool bSoft = IsSoft() || Other->IsSoft();
	const bool bNear = FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation()) < FMath::Square(1200.0);
	ShowThread(Other->IsUp() && Other->IsAwake() && !bSoft && bNear);
	if (MoveNow != Threading) { return; }
	const AGloamBrain* Theirs = FGloamFoeHand::Brain(*Other);
	// One end was struck hard, melts or lies on the floor: no thread.
	if (!Other->IsUp() || bSoft || (Theirs && Theirs->GetMind() == EGloamMind::Stagger)) { GetBrain()->CutMove(); }
}

float AGloamWaxDancer::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const bool bWasSoft = SoftLeft > 0.f;
	const EGloamElement Element = Hit.Element;
	float Amount = Super::FilterHit(Hit, Causer);
	if (Amount <= 0.f) { return Amount; }
	if (Element == EGloamElement::Ember)
	{
		if (!bWasSoft)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Splash, GetActorLocation() + FVector(0.0, 0.0, 30.0), FVector::DownVector, 14, 140.f, 0.7f, 1.2f, FLinearColor(0.95f, 0.88f, 0.7f));
				Fx->Cue(EGloamCue::SmokePuff, GetActorLocation(), 1.4f);
			}
		}
		SoftLeft = GloamTownFolk::SoftSeconds;
	}
	return bWasSoft ? Amount * 1.3f : Amount;
}

void AGloamWaxDancer::PartnerFell()
{
	if (bAlone || bFallen) { return; }
	bAlone = true;
	if (MoveNow == GloamTownFolkLocal::Threading && GetBrain()) { GetBrain()->CutMove(); }
	Partner.Reset();
	ShowThread(false);
	HoldLeft = 0.f;
	if (!IsAwake()) { return; }
	// He bows to the one who lies there. It is a fair moment to strike, and he knows it.
	BowLeft = GloamTownFolk::BowSeconds;
	if (AGloamBrain* Brain = GetBrain()) { Brain->CutMove(); }
	Hasten(0.2f, 3600.f);
	Say(EGloamVoice::Hurt);
}

void AGloamWaxDancer::DozedOff() { ShowThread(false); }

void AGloamWaxDancer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (PuddleAge < 0.f || !Puddle) { return; }
	PuddleAge += DeltaTime;
	const float Wide = FMath::Lerp(0.2f, 1.f, FMath::Min(PuddleAge / 0.8f, 1.f));
	Puddle->SetWorldScale3D(PuddleSize * Wide);
	if (PuddleAge >= 0.8f) { PuddleAge = -1.f; }
}

void AGloamWaxDancer::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	ShowThread(false);
	AGloamWaxDancer* Other = Partner.Get();
	Super::Fall(Causer);
	if (Other && Other->IsUp()) { Other->PartnerFell(); }
	if (!Puddle) { return; }
	PuddleSize = Puddle->GetComponentScale();
	Puddle->SetWorldLocationAndRotation(Feet() + FVector(0.0, 0.0, 1.5), FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f));
	Puddle->SetWorldScale3D(PuddleSize * 0.2);
	Puddle->SetVisibility(true);
	PuddleAge = 0.f;
}

void AGloamWaxDancer::EndPlay(const EEndPlayReason::Type Reason)
{
	ShowThread(false);
	Super::EndPlay(Reason);
}
