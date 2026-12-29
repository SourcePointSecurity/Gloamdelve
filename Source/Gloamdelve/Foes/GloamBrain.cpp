#include "GloamBrain.h"
#include "GloamWarningClock.h"
#include "GloamFx.h"
#include "GloamPackTrial.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamGameMode.h"
#include "World/GloamBookWatch.h"
#include "World/GloamPlants.h"
#include "World/GloamMeetings.h"
#include "World/GloamRoomGround.h"
#include "World/GloamFloorState.h"
#include "World/GloamCityStreets.h"
#include "World/GloamWatches.h"
#include "World/GloamWaters.h"
#include "GloamPuppet.h"
#include "GloamFoeMotion.h"
#include "GloamWizard.h"
#include "Foes/GloamPack.h"
#include "Foes/GloamFoeTools.h"
#include "Hero/GloamForgeHand.h"
#include "Foes/GloamWild.h"
#include "Hero/GloamWickPaths.h"
#include "Hero/GloamLifeHand.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Navigation/CrowdFollowingComponent.h"
#include "Navigation/PathFollowingComponent.h"

namespace GloamPackTrial
{
#if !UE_BUILD_SHIPPING
	TAutoConsoleVariable<bool> LogMoves(TEXT("Gloam.PackTrace"), false,
		TEXT("Report real warning, strike and recovery transitions for the regular enemy trial."));

	void Report(const AGloamFoe& Foe, const FGloamFoeMove& Move, const TCHAR* Event, int32 Marks)
	{
		if (!LogMoves.GetValueOnGameThread() || Foe.IsBoss() || !Foe.GetSpawn().bNoRewards) { return; }
		const UWorld* World = Foe.GetWorld();
		const auto Kind = StaticEnum<EGloamFoeKind>()->GetNameStringByValue(GloamIndex(Foe.GetKind()));
		UE_LOG(LogGloam, Display, TEXT("PACK MOVE %s %u %d %d %s %.4f %.4f %.4f %.4f %.4f %d"),
			*Kind, static_cast<uint32>(Foe.GetUniqueID()), Foe.GetSpawn().Floor, Move.Id, Event, World ? World->GetTimeSeconds() : 0.,
			Move.Windup, Move.Strike, Move.Recover, Move.Cooldown, Marks);
	}
#endif
}

namespace GloamBrainLocal
{
	constexpr float ThinkEvery = 0.15f;
	constexpr float WakeReach = 1100.f;
	constexpr float StuckTravel = 30.f;         // less than this in one second of chasing counts as stuck
	constexpr float FlowSeconds = 2.5f;
	constexpr float SleepLook = 0.3f;           // seconds between looks of a sleeper
	constexpr float BreatheReach = 1900.f;      // sleepers nearer than this breathe; the camera sees no further
	constexpr float FlankReach = 760.f;         // nearer than this they spread out around the target
	constexpr float CrowdReach = 900.f;

	// Blows of neighbours start one after the other, so that each can be seen. Elites take turns even more clearly.
	constexpr float StartReach = 700.f;
	constexpr float StartGap = 0.24f;
	constexpr float EliteGap = 0.55f;
	constexpr float PackReach = 1000.f;
	constexpr float AimLock = 0.2f;             // the last of a wind-up in which nobody follows the hero any more: 100 cm of walking

	struct FStart
	{
		TWeakObjectPtr<const UWorld> World;
		TWeakObjectPtr<const AGloamFoe> Who;
		FVector At = FVector::ZeroVector;
		double When = -100.0;
		bool bElite = false;
	};
	FStart Starts[8];                           // the last few, written round and round
	int32 NextStart = 0;

#if !UE_BUILD_SHIPPING
	TAutoConsoleVariable<bool> NoNavmesh(TEXT("Gloam.NoNavmesh"), false,
		TEXT("1: foes ignore the navmesh and follow the floor grid, to test the fallback"));
	bool NavmeshOff() { return NoNavmesh.GetValueOnGameThread(); }
	TAutoConsoleVariable<bool> PeaceSwitch(TEXT("Gloam.Peace"), false, TEXT("1: foes stand and look, and start no attack"));
	bool AtPeace() { return PeaceSwitch.GetValueOnGameThread(); }
#else
	bool NavmeshOff() { return false; }
	bool AtPeace() { return false; }
#endif
}

AGloamBrain::AGloamBrain(const FObjectInitializer& Init)
	: Super(Init.SetDefaultSubobjectClass<UCrowdFollowingComponent>(TEXT("PathFollowingComponent")))
{
	PrimaryActorTick.bCanEverTick = true;
}

void AGloamBrain::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	Body = Cast<AGloamFoe>(InPawn);
	ThinkLeft = FMath::FRandRange(0.f, GloamBrainLocal::ThinkEvery);
	RoundWay = FMath::RandBool() ? 1.f : -1.f;
	Enter(EGloamMind::Dormant, 0.f);
}

void AGloamBrain::SetAsleep(bool bOn)
{
	SetActorTickInterval(bOn ? GloamBrainLocal::SleepLook : 0.f);
	if (bOn)
	{
		StopMovement();
		Walk = EWalk::Still;
		Enter(EGloamMind::Dormant, 0.f);
	}
	UPathFollowingComponent* Follower = GetPathFollowingComponent();
	if (!Follower) { return; }
	// The crowd has room for 128. Sleepers must not fill it, or those awake would find no place in it.
	if (UCrowdFollowingComponent* Crowd = Cast<UCrowdFollowingComponent>(Follower))
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			Crowd->SetCrowdSimulationState(bOn ? ECrowdSimulationState::Disabled : ECrowdSimulationState::Enabled);
		}
	}
	Follower->SetComponentTickEnabled(!bOn);
}

void AGloamBrain::Urge(float Seconds)
{
	if (Mind != EGloamMind::Chase && Mind != EGloamMind::Hold) { return; }
	RestLeft = 0.f;
	ThinkLeft = FMath::Max(Seconds, 0.f);
}

void AGloamBrain::Enter(EGloamMind Next, float Seconds)
{
	Mind = Next;
	StateTime = 0.f;
	StateSeconds = Seconds;
}

void AGloamBrain::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamFoe* Foe = Body.Get();
	if (!Foe || !Foe->IsUp() || !Foe->HasActorBegunPlay()) { return; }

	ThinkLeft -= DeltaTime;
	const bool bThink = ThinkLeft <= 0.f;
	if (bThink) { ThinkLeft = GloamBrainLocal::ThinkEvery; }

	if (!Foe->IsAwake())
	{
		if (Mind != EGloamMind::Dormant) { Enter(EGloamMind::Dormant, 0.f); }
		if (bThink) { LookOut(*Foe); }
		return;
	}
	if (Mind == EGloamMind::Dormant)
	{
		LastSpot = Foe->GetActorLocation();
		RestLeft = FMath::FRandRange(0.1f, 0.5f);   // so a pack does not strike as one
		Enter(EGloamMind::Chase, 0.f);
	}

	if (Foe->IsEntering())
	{
		// Boss on its mark: it looks at the hero and does nothing yet.
		if (Walk != EWalk::Still) { StandStill(*Foe); }
		if (const AActor* Target = Foe->TargetActor()) { TurnTowards(*Foe, Target->GetActorLocation(), 120.f, DeltaTime); }
		return;
	}

	RestLeft -= DeltaTime;
	FlowLeft -= DeltaTime;
	RoundRest -= DeltaTime;
	FlankRest -= DeltaTime;
	StateTime += DeltaTime;

	switch (Mind)
	{
	case EGloamMind::Chase:
	case EGloamMind::Hold:
		if (bThink) { Decide(*Foe); }
		if (IsAttacking()) { break; }
		if (Walk == EWalk::Steer) { Foe->AddMovementInput(SteerWay, SteerPace); }
		if (Walk == EWalk::Path || (Walk == EWalk::Steer && bFacesTravel))
		{
			TravelClock += DeltaTime;
			if (TravelClock >= 1.f) { WatchTravel(*Foe); }
		}
		else { TravelClock = 0.f; LastSpot = Foe->GetActorLocation(); }
		if (!bFacesTravel)
		{
			if (const AActor* Target = Foe->TargetActor())
			{
				TurnTowards(*Foe, Target->GetActorLocation(), Foe->TurnSpeed(), DeltaTime);
			}
		}
		break;

	case EGloamMind::Windup:
		if (Foe->Warnings.Num())
		{
			if (UGloamFx* Fx = UGloamFx::Get(Foe))
			{
				for (const int32 Mark : Foe->Warnings) { Fx->SyncWindup(Mark, FMath::Min(StateTime, StateSeconds)); }
			}
		}
		if (Move.bTrack && StateTime < StateSeconds - GloamBrainLocal::AimLock)
		{
			if (const AActor* Target = Foe->TargetActor()) { Foe->AimPoint = Foe->FeetOf(Target); }
		}
		if (Move.TurnRate > 0.f) { TurnTowards(*Foe, Foe->AimPoint, Move.TurnRate, DeltaTime); }
		if (StateTime >= StateSeconds)
		{
			GloamPackTrial::Report(*Foe, Move, TEXT("strike"), Foe->Warnings.Num());
			WindupMarks = Foe->Warnings.Num();      // later drops still follow the attack clock
			Enter(EGloamMind::Strike, Move.Strike);
			Foe->StrikeBegan(Move);
		}
		break;

	case EGloamMind::Strike:
		if (WindupMarks != INDEX_NONE && Foe->Warnings.Num())
		{
			if (UGloamFx* Fx = UGloamFx::Get(Foe))
			{
				// A pull is announced at windup. A second voice or the
				// burning wheel first appears when the strike begins.
				for (int32 I = 0; I < Foe->Warnings.Num(); ++I)
				{
					Fx->SyncWindup(Foe->Warnings[I], GloamWarningClock::StrikeAge(I, WindupMarks, Move.Windup, StateTime));
				}
			}
		}
		Foe->StrikeTick(Move, StateTime, DeltaTime);
		if (Mind == EGloamMind::Strike && Foe->IsUp() && StateTime >= StateSeconds)
		{
			Foe->CancelWarnings();               // a shortened charge leaves no unused indicators
			Enter(EGloamMind::Recover, Move.Recover);
			GloamPackTrial::Report(*Foe, Move, TEXT("recover"), 0);
			Foe->MoveEnded(Move, false);
		}
		break;

	case EGloamMind::Recover:
		if (StateTime >= StateSeconds)
		{
			Foe->DropToken();
			RestLeft = Move.Cooldown;
			Enter(EGloamMind::Chase, 0.f);
		}
		break;

	case EGloamMind::Stagger:
		if (StateTime >= StateSeconds) { Enter(EGloamMind::Chase, 0.f); }
		break;

	default:
		break;
	}
}

void AGloamBrain::LookOut(AGloamFoe& Foe)
{
	const AGloamWizard* Hero = Foe.GetHeroUp();
	if (!Hero) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const float Reach = GloamBrainLocal::WakeReach * (Mode ? FMath::Max(Mode->GetWakeScale(), 0.1f) : 1.f) * GloamState::WakeShare(Foe) * GloamCityFoes::WakeShare(Foe) * UGloamMeetings::WakeShare(Foe) * AGloamRoomGround::StepShare(this) * GloamWatches::WakeShare();
	const double Far = FVector::DistSquared2D(Foe.GetActorLocation(), Hero->GetActorLocation());
	if (Foe.bEager || (Far < FMath::Square(Reach * UGloamForgeHand::Heard(Hero)) && !GloamState::StandsStill(Foe) && !Foe.KeepsToItself() && Foe.SeesPoint(Hero->GetActorLocation()) && !GloamWickWorld::Hides(*Hero) && !AGloamPlants::Hides(*Hero) && !UGloamPacks::Holds(Foe, Far)))
	{
		Foe.Wake();
		if (Foe.IsAwake()) { return; }
	}
	const bool bNear = Far < FMath::Square(GloamBrainLocal::BreatheReach);
	if (Foe.Figure) { Foe.Figure->SetComponentTickEnabled(bNear); }
	else if (Foe.GetPuppet()) { Foe.GetPuppet()->SetComponentTickEnabled(bNear); }
}

void AGloamBrain::Decide(AGloamFoe& Foe)
{
	FGloamProwl Own;                                           // before the search for a target: an animal at peace has none
	if (Foe.CanAct() && !GloamBrainLocal::AtPeace() && UGloamWild::Ask(Foe, Own) == EGloamWildCall::Walk)
	{
		Mind = EGloamMind::Chase;
		Stroll(Foe, Own);
		return;
	}
	AActor* Target = Foe.TargetActor();
	if (!Target && Foe.GetDuty() == EGloamDuty::Helper && Foe.CanAct() && Foe.GetHeroUp())
	{
		// Nobody left to strike: he stays with the one he came for.
		AGloamWizard* Friend = Foe.GetHeroUp();
		const float Gap = static_cast<float>(FVector::Dist2D(Foe.GetActorLocation(), Friend->GetActorLocation()));
		Mind = EGloamMind::Chase;
		if (Gap > 330.f) { WalkTo(Foe, Friend, Gap, Foe.SeesPoint(Friend->GetActorLocation())); }
		else { StandStill(Foe); }
		return;
	}
	if (!Target || !Foe.CanAct() || GloamBrainLocal::AtPeace())
	{
		StandStill(Foe);
		return;
	}

	if (GloamCityFoes::KeepsOut(Foe, *Target, Own))            // it cannot bear light, and its prey stands under a street lamp
	{
		Mind = EGloamMind::Chase;
		Stroll(Foe, Own);
		return;
	}

	const FVector There = Target->GetActorLocation();
	const float Distance = static_cast<float>(FVector::Dist2D(Foe.GetActorLocation(), There));
	const bool bClear = Foe.SeesPoint(There);
	FGloamPackOrder Order;                          // stays empty for a foe without a group
	UGloamPacks::Ask(Foe, *Target, Distance, bClear, Order);

	if (RestLeft <= 0.f && !Order.bHoldFire && !GloamWaters::IsHelpless(Foe))       // who is out of his depth does not strike
	{
		FGloamFoeMove Next;
		if (Foe.PickMove(Distance, bClear, Next))
		{
			if (MayStart(Foe) && (!Next.bToken || Foe.TakeToken()))
			{
				BeginMove(Foe, Next);
				return;
			}
			FGloamProwl Wait;
			if (Foe.Prowl(Target, Distance, bClear, Wait) && !Wait.bPath)
			{
				Stroll(Foe, Wait);
				return;
			}
			// Others are at the hero already: wait in a loose ring instead of pushing in.
			Mind = EGloamMind::Hold;
			if (Foe.IsRooted()) { StandStill(Foe); }
			else { WalkRound(Foe, There, Distance); }
			return;
		}
	}

	Mind = EGloamMind::Chase;
	if (Order.bMove)
	{
		if (Order.Goal) { WalkTo(Foe, Order.Goal, Distance, bClear); }
		else { Stroll(Foe, Order.Walk); }
		return;
	}
	FGloamProwl Next;
	if (Foe.IsRooted()) { StandStill(Foe); }
	else if (Foe.Prowl(Target, Distance, bClear, Next))
	{
		if (Next.bPath) { WalkTo(Foe, Target, Distance, bClear); }
		else { Stroll(Foe, Next); }
	}
	else if (Distance < Foe.NearLimit) { StepAway(Foe, There); }
	else if (Distance > Foe.FarLimit || !bClear)
	{
		if (bClear && Flank(Foe, There, Distance)) { return; }
		bFlanking = false;
		WalkTo(Foe, Target, Distance, bClear);
	}
	else if (RestLeft > 0.24f && Foe.GetKind() < EGloamFoeKind::KilnCaptain && !Foe.IsBoss()
		&& Foe.NearLimit > 0.f && !Order.bHoldFire && Foe.GetDuty() != EGloamDuty::War && !GloamWaters::IsHelpless(Foe))
	{
		// Only within the original range band, and only if neither the pack
		// nor a custom prowl has spoken. Give ranged locals a short recovery
		// step. A stationary volley no longer leads straight into the next.
		const auto& Key = GloamFoeMotion::Keys[GloamIndex(Foe.GetKind())];
		const auto Step = GloamFoeMotion::Circle(Key, true, false);
		Next = FGloamProwl();
		Next.Way = GloamFoeTools::RoundAt(Foe, There, Distance, FMath::Lerp(Foe.NearLimit, Foe.FarLimit, Step.Range), RoundWay);
		Next.Pace = Step.Pace * 0.73f;
		Next.bFaceTravel = false;
		Stroll(Foe, Next);
	}
	else if (Foe.GetDuty() == EGloamDuty::War && Foe.NearLimit > 0.f)
	{
		// In a war nobody stands about, also those who strike from afar: they pace between two blows.
		Next = FGloamProwl();
		Next.Way = GloamFoeTools::RoundAt(Foe, There, Distance, (Foe.NearLimit + Foe.FarLimit) * 0.5f, RoundWay);
		Next.Pace = 0.45f;
		Next.bFaceTravel = false;
		Stroll(Foe, Next);
	}
	else { StandStill(Foe); }
}

void AGloamBrain::BeginMove(AGloamFoe& Foe, const FGloamFoeMove& Next)
{
	Move = Next;
	const float Pace = FMath::Max(Foe.AttackPace(), 0.1f);
	Move.Windup /= Pace;
	Move.Strike /= Pace;
	Move.Recover /= Pace;
	Move.Cooldown /= Pace;
	// Out of the shroud it must be seen for a whole second before it strikes.
	if (Foe.bGlass) { Move.Windup = FMath::Max(Move.Windup, 1.f); }
	if (const AActor* Target = Foe.TargetActor()) { Foe.AimPoint = Foe.FeetOf(Target); }
	StandStill(Foe);
	NoteStart(Foe);
	Move.Windup += GloamBook::WarnsLonger(&Foe, Foe.GetKind());      // whoever has read up on it sees it coming
	Move.Windup += GloamLifeWorld::SongWait(Foe);
	Move.Windup *= GloamState::WarnShare(Foe);                       // whoever wades is given the time for it
	Move.Windup *= GloamWaters::WarnShare(Foe);
	Enter(EGloamMind::Windup, Move.Windup);
	Foe.Say(EGloamVoice::Attack);
	Foe.WindupBegan(Move);
	GloamPackTrial::Report(Foe, Move, TEXT("warn"), Foe.Warnings.Num());
}

void AGloamBrain::TimeOwnWarnings(TArray<int32>& Handles)
{
	Handles.Reset();
	AGloamFoe* Foe = Body.Get();
	if (!Foe || Mind != EGloamMind::Strike) { return; }
	WindupMarks = INDEX_NONE;
	Handles = Foe->Warnings;
}

void AGloamBrain::CutMove()
{
	AGloamFoe* Foe = Body.Get();
	if (!Foe) { return; }
	const bool bWasAttacking = IsAttacking();
	Enter(EGloamMind::Chase, 0.f);
	RestLeft = FMath::Max(RestLeft, 0.4f);
	if (bWasAttacking)
	{
		Foe->CancelWarnings();
		GloamPackTrial::Report(*Foe, Move, TEXT("cut"), 0);
		Foe->MoveEnded(Move, true);
		Foe->StopActing();
	}
	Foe->DropToken();
	StandStill(*Foe);
}

void AGloamBrain::Stun(float Seconds)
{
	const float Left = Mind == EGloamMind::Stagger ? StateSeconds - StateTime : 0.f;
	CutMove();
	Enter(EGloamMind::Stagger, FMath::Max(Seconds, Left));
}

void AGloamBrain::Halt()
{
	if (IsAttacking())
	{
		if (AGloamFoe* Foe = Body.Get())
		{
			GloamPackTrial::Report(*Foe, Move, TEXT("cut"), 0);
			Foe->MoveEnded(Move, true);
		}
	}
	Enter(EGloamMind::Dormant, 0.f);
	Walk = EWalk::Still;
	StopMovement();
}

// ---------------------------------------------------------------- Walking

void AGloamBrain::FaceTravel(AGloamFoe& Foe, bool bTravel)
{
	if (bFacesTravel == bTravel) { return; }
	bFacesTravel = bTravel;
	Foe.GetCharacterMovement()->bOrientRotationToMovement = bTravel;
}

void AGloamBrain::StandStill(AGloamFoe& Foe)
{
	if (Walk == EWalk::Path || GetMoveStatus() != EPathFollowingStatus::Idle) { StopMovement(); }
	Walk = EWalk::Still;
	PathGoal.Reset();
	FaceTravel(Foe, false);
}

void AGloamBrain::WalkTo(AGloamFoe& Foe, AActor* Target, float Distance, bool bClear)
{
	FaceTravel(Foe, true);
	const bool bSwims = GloamWaters::SwimsTo(Foe, Target->GetActorLocation());      // the paths go round deep water
	if (GloamBrainLocal::NavmeshOff() || bSwims) { FlowLeft = 1.f; }

	if (FlowLeft <= 0.f)
	{
		if (Walk == EWalk::Path && PathGoal.Get() == Target && GetMoveStatus() == EPathFollowingStatus::Moving) { return; }
		const EPathFollowingRequestResult::Type Answer = MoveToActor(Target, 5.f, true, true, true);
		if (Answer != EPathFollowingRequestResult::Failed)
		{
			if (Walk != EWalk::Path)
			{
				TravelClock = 0.f;
				LastSpot = Foe.GetActorLocation();
			}
			Walk = EWalk::Path;
			PathGoal = Target;
			return;
		}
		FlowLeft = 1.f;                             // no navmesh here: use the floor grid, then ask again
	}

	if (Walk == EWalk::Path) { StopMovement(); }
	PathGoal.Reset();

	const FVector Here = Foe.GetActorLocation();
	const FVector Straight = (Target->GetActorLocation() - Here).GetSafeNormal2D();
	FVector Way = FVector::ZeroVector;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bHunting = Cast<AGloamWizard>(Target) != nullptr;     // the grid only knows the way to the hero
	if (Mode && bHunting && !(bClear && Distance < 900.f)) { Way = Mode->FlowToHero(Here); }
	if (Way.IsNearlyZero() || bSwims) { Way = Straight; }
	SteerWay = (Way.GetSafeNormal2D() + Spread(Foe)).GetSafeNormal2D();
	SteerPace = 1.f;
	Walk = EWalk::Steer;
}

FVector AGloamBrain::Spread(const AGloamFoe& Foe) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return FVector::ZeroVector; }
	FVector Sum = FVector::ZeroVector;
	const FVector Here = Foe.GetActorLocation();
	const float Mine = Foe.GetSimpleCollisionRadius();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Other = Entry.Get();
		if (!Other || Other == &Foe || !Other->IsUp()) { continue; }
		const FVector Away = Here - Other->GetActorLocation();
		const float Room = Mine + Other->GetSimpleCollisionRadius() + 45.f;
		const float Gap = static_cast<float>(Away.Size2D());
		if (Gap < Room && Gap > 1.f) { Sum += Away.GetSafeNormal2D() * (1.f - Gap / Room); }
	}
	return Sum.GetClampedToMaxSize(0.9f);
}

float AGloamBrain::Crowding(const AGloamFoe& Foe, const FVector& Centre) const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Mine = (Foe.GetActorLocation() - Centre).GetSafeNormal2D();
	if (!Mode || Mine.IsZero()) { return 0.f; }
	float Sum = 0.f;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Other = Entry.Get();
		if (!Other || Other == &Foe || !Other->IsUp() || !Other->IsAwake() || Other->IsBuried()) { continue; }
		const FVector Out = Other->GetActorLocation() - Centre;
		if (Out.SizeSquared2D() > FMath::Square(GloamBrainLocal::CrowdReach)) { continue; }
		const FVector Theirs = Out.GetSafeNormal2D();
		const float Same = static_cast<float>(Mine | Theirs);
		if (Same < 0.4f) { continue; }          // on another side of the target altogether
		double Turn = Mine.X * Theirs.Y - Mine.Y * Theirs.X;
		// Straight behind one another: any rule will do, as long as both follow it.
		if (FMath::Abs(Turn) < 0.03) { Turn = Other->GetUniqueID() > Foe.GetUniqueID() ? 1.0 : -1.0; }
		Sum += (Turn > 0.0 ? -1.f : 1.f) * (Same - 0.4f) / 0.6f;
	}
	return FMath::Clamp(Sum, -1.f, 1.f);
}

// Walks up at a slant towards the side where nobody stands yet, so a group closes round the hero.
bool AGloamBrain::Flank(AGloamFoe& Foe, const FVector& There, float Distance)
{
	if (Distance > GloamBrainLocal::FlankReach || FlankRest > 0.f || Foe.IsBoss() || !Foe.MayFlank()) { return false; }
	const float Crowd = Crowding(Foe, There);
	if (FMath::Abs(Crowd) < (bFlanking ? 0.12f : 0.3f)) { return false; }
	const FVector Here = Foe.GetActorLocation();
	const FVector In = (There - Here).GetSafeNormal2D();
	const FVector Side(In.Y, -In.X, 0.0);           // out is -in, and round is out turned from X to Y
	const FVector Way = (In * 0.75 + Side * Crowd + Spread(Foe)).GetSafeNormal2D();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Way.IsZero() || (Mode && !Mode->IsWalkable(Here + Way * 150.0)) || !Foe.SeesPoint(Here + Way * 150.0)) { return false; }
	if (Walk == EWalk::Path) { StopMovement(); }
	PathGoal.Reset();
	FaceTravel(Foe, true);
	SteerWay = Way;
	SteerPace = 1.f;
	Walk = EWalk::Steer;
	bFlanking = true;
	return true;
}

bool AGloamBrain::MayStart(const AGloamFoe& Foe) const
{
	const UWorld* World = GetWorld();
	if (!World || Foe.IsBoss() || Foe.StrikesTogether() || Foe.KeepsToItself()) { return true; }
	const double Now = World->GetTimeSeconds();
	for (const GloamBrainLocal::FStart& Start : GloamBrainLocal::Starts)
	{
		if (Start.World.Get() != World || Start.Who.Get() == &Foe || Now < Start.When) { continue; }
		const double Gap = Start.bElite && Foe.IsElite() ? GloamBrainLocal::EliteGap : GloamBrainLocal::StartGap;
		if (Now - Start.When < Gap && FVector::DistSquared2D(Start.At, Foe.GetActorLocation()) < FMath::Square(GloamBrainLocal::StartReach)) { return false; }
	}
	return true;
}

void AGloamBrain::NoteStart(AGloamFoe& Foe)
{
	if (UGloamWild::IsLiving(Foe)) { UGloamWild::BlowBegan(Foe); return; }
	if (Foe.KeepsToItself()) { return; }                        // a blow that is not for the hero makes nobody wait
	const UWorld* World = GetWorld();
	if (!World || Foe.IsBoss()) { return; }
	GloamBrainLocal::FStart& Start = GloamBrainLocal::Starts[GloamBrainLocal::NextStart];
	GloamBrainLocal::NextStart = (GloamBrainLocal::NextStart + 1) % static_cast<int32>(UE_ARRAY_COUNT(GloamBrainLocal::Starts));
	Start.World = World;
	Start.Who = &Foe;
	Start.At = Foe.GetActorLocation();
	Start.When = World->GetTimeSeconds();
	Start.bElite = Foe.IsElite();
	if (!Start.bElite) { return; }

	// Champions work as one: while the first swings, the next gets ready, and then the third.
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	float Turn = 0.7f;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Other = Entry.Get();
		if (!Other || Other == &Foe || !Other->IsUp() || !Other->IsAwake() || !Other->IsElite()) { continue; }
		if (FVector::DistSquared2D(Start.At, Other->GetActorLocation()) > FMath::Square(GloamBrainLocal::PackReach)) { continue; }
		AGloamBrain* Mate = Other->GetBrain();
		// Only one that is nearly rested, or three of them would never stop striking.
		if (!Mate || Mate->RestLeft > 1.f || (Mate->Mind != EGloamMind::Chase && Mate->Mind != EGloamMind::Hold)) { continue; }
		Mate->RestLeft = Turn;
		Turn += 0.6f;
	}
}

void AGloamBrain::Stroll(AGloamFoe& Foe, const FGloamProwl& How)
{
	if (How.Way.IsNearlyZero())
	{
		StandStill(Foe);
		return;
	}
	if (Walk == EWalk::Path) { StopMovement(); }
	PathGoal.Reset();
	FaceTravel(Foe, How.bFaceTravel);
	SteerWay = (How.Way.GetSafeNormal2D() + Spread(Foe) * 0.6f).GetSafeNormal2D();
	SteerPace = How.Pace;
	Walk = EWalk::Steer;
}

void AGloamBrain::StepAway(AGloamFoe& Foe, const FVector& From)
{
	if (Walk == EWalk::Path) { StopMovement(); }
	PathGoal.Reset();
	FaceTravel(Foe, false);
	Walk = EWalk::Still;

	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Here = Foe.Feet();
	FVector Back = (Here - From).GetSafeNormal2D();
	if (Back.IsZero()) { Back = -Foe.GetActorForwardVector(); }
	static const float Angles[] = { 0.f, 35.f, -35.f, 70.f, -70.f, 100.f, -100.f };
	for (const float Angle : Angles)
	{
		const FVector Way = Back.RotateAngleAxis(Angle * RoundWay, FVector::UpVector);
		const FVector Spot = Here + Way * 220.f;
		if ((!Mode || Mode->IsWalkable(Spot)) && Foe.SeesPoint(Spot))
		{
			SteerWay = (Way + Spread(Foe) * 0.5f).GetSafeNormal2D();
			SteerPace = 1.f;
			Walk = EWalk::Steer;
			return;
		}
	}
	// Cornered: stand and fight.
}

void AGloamBrain::WalkRound(AGloamFoe& Foe, const FVector& Centre, float Distance)
{
	if (Walk == EWalk::Path) { StopMovement(); }
	PathGoal.Reset();
	FaceTravel(Foe, false);

	// Towards the side where fewer stand. With room on both sides it only sways and watches.
	const float Crowd = Crowding(Foe, Centre);
	const bool bRoom = FMath::Abs(Crowd) < 0.15f;
	if (!bRoom && RoundRest <= 0.f) { RoundWay = Crowd > 0.f ? 1.f : -1.f; }
	const FVector Out = (Foe.GetActorLocation() - Centre).GetSafeNormal2D();
	const FVector Side(-Out.Y * RoundWay, Out.X * RoundWay, 0.f);
	const float Ring = Foe.FarLimit + 80.f;       // inside PickMove reach, so a freed token is used at once
	const FVector Way = Side + Out * FMath::Clamp((Ring - Distance) / 80.f, -1.f, 1.f) + Spread(Foe);
	SteerWay = Way.GetSafeNormal2D();
	SteerPace = bRoom ? 0.3f : 0.6f;
	Walk = EWalk::Steer;
	if (!Foe.SeesPoint(Foe.GetActorLocation() + SteerWay * 120.f))
	{
		RoundWay = -RoundWay;
		RoundRest = 1.2f;
	}
}

void AGloamBrain::WatchTravel(AGloamFoe& Foe)
{
	TravelClock = 0.f;
	const FVector Here = Foe.GetActorLocation();
	const bool bStuck = FVector::DistSquared2D(Here, LastSpot) < FMath::Square(GloamBrainLocal::StuckTravel);
	LastSpot = Here;
	if (!bStuck) { return; }
	// Whichever way of walking failed, use the other one for a while.
	if (Walk == EWalk::Path)
	{
		StopMovement();
		Walk = EWalk::Still;
		FlowLeft = GloamBrainLocal::FlowSeconds;
	}
	else
	{
		FlowLeft = 0.f;
		RoundWay = -RoundWay;
		RoundRest = 1.2f;
		FlankRest = 2.f;
	}
}

void AGloamBrain::TurnTowards(AGloamFoe& Foe, const FVector& Point, float DegreesPerSecond, float DeltaTime)
{
	const FRotator Now = Foe.GetActorRotation();
	const float Wanted = static_cast<float>(Foe.FacingTo(Point).Rotation().Yaw);
	const float Yaw = FMath::FixedTurn(static_cast<float>(Now.Yaw), Wanted, DegreesPerSecond * DeltaTime);
	Foe.SetActorRotation(FRotator(0.f, Yaw, 0.f));
}
