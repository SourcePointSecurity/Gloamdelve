#include "GloamFolk3.h"

#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "Foes/GloamWarningClock.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"
#if !UE_BUILD_SHIPPING
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#endif

namespace GloamFolk3Local
{
	constexpr float CoverReach = 420.f;         // so far behind the door it still covers somebody
	constexpr float CoverHalf = 75.f;
	constexpr int32 JarsMost = 12;
	constexpr float JarSeconds = 4.f;
	constexpr float BashRadius = 125.f;
	constexpr float BashAhead = 75.f;
	constexpr float BashWarning = 0.8f;             // half a second to see it, then 135 to walk: 0.77

	constexpr float WickReach = 900.f;
	constexpr float WickTears = 1250.f;
	constexpr float WickOut = 6.f;              // seconds without wicks after he was staggered

	constexpr float BurstRadius = 260.f;
	constexpr float BurstFuse = 1.05f;          // does not run faster under any trait
	constexpr float LeastFuse = 0.6f;          // left after a push, so the new mark can be walked out of from its edge
	constexpr float FoeShare = 3.f;             // what the barrel does to its own side

	constexpr float BashLeast = GloamFair::Needs(GloamFair::OutOfCircle(BashRadius));
	static_assert(BashWarning >= BashLeast, "Bash: 135 to walk: 0.77, under every trait");
	static_assert(BurstFuse >= GloamFair::Needs(GloamFair::OutOfCircle(BurstRadius)), "Barrel: 270 to walk: 1.04");
	// A runner is only pushed away from the hero, who then stands at least 90 from the middle of the new mark.
	static_assert(GloamFair::Leaves(GloamFair::OutOfCircle(BurstRadius) - 90.f, LeastFuse), "Pushed barrel: 180 of 200");
}

// ---------------------------------------------------------------- Shield Bailiff

AGloamShieldBailiff::AGloamShieldBailiff(const FObjectInitializer& Init) : Super(Init) { FarLimit = 135.f; }

void AGloamShieldBailiff::BuildBody()
{
	if (TryDress(TEXT("SK_Bailiff"), EGloamStance::Shield) || TryDress(TEXT("SK_Diver"), EGloamStance::Shield))
	{
		Figure->Hold(false, TEXT("SM_BailiffDoor"));
		Figure->Hold(true, TEXT("SM_BailiffClub"));
		return;
	}
	GloamFoeTools::BuildPerson(*Puppet, Row.Speed);
	Puppet->AddJoint(TEXT("Door"), TEXT("Body"), FVector(52.f, -12.f, 14.f));
	Puppet->AddPart(TEXT("Door"), TEXT("SM_BailiffDoor"));
	Puppet->AddJoint(TEXT("Club"), TEXT("ArmR"), FVector(8.f, 0.f, -74.f), FRotator(-70.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Club"), TEXT("SM_BailiffClub"));
}

bool AGloamShieldBailiff::DoorUp() const
{
	const AGloamBrain* Brain = GetBrain();
	return IsUp() && IsAwake() && Brain && Brain->GetMind() != EGloamMind::Stagger && Brain->GetMind() != EGloamMind::Recover;
}

AGloamShieldBailiff* AGloamShieldBailiff::Between(const AGloamFoe& Meant, const FVector& From)
{
	using namespace GloamFolk3Local;
	const AGloamGameMode* Mode = Meant.IsBoss() ? nullptr : AGloamGameMode::Get(&Meant);
	if (!Mode) { return nullptr; }
	const FVector There = Meant.GetActorLocation();
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Any = Entry.Get();
		if (!Any || Any->GetKind() != EGloamFoeKind::ShieldBailiff) { continue; }
		AGloamShieldBailiff* Door = Cast<AGloamShieldBailiff>(Any);
		if (!Door || !Door->DoorUp()) { continue; }
		const FVector Here = Door->GetActorLocation();
		const FVector Ahead = Door->GetActorForwardVector().GetSafeNormal2D();
		if ((Ahead | (From - Here).GetSafeNormal2D()) < 0.5) { continue; }      // it covers sixty degrees to either side
		if (Door == &Meant) { return Door; }
		const FVector Way = (From - There).GetSafeNormal2D();
		const FVector To = Here - There;
		const double Along = To | Way;
		if (Along < 20.0 || Along > CoverReach || FVector::DistSquared2D(From, There) < FMath::Square(Along)) { continue; }
		if (FMath::Abs(To.X * Way.Y - To.Y * Way.X) < CoverHalf) { return Door; }
	}
	return nullptr;
}

void AGloamShieldBailiff::Clang(const FVector& From)
{
	using namespace GloamFolk3Local;
	Rouse(true);
	JarClock = JarSeconds;
	++Jars;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && ClangRest <= 0.f)
	{
		ClangRest = 0.12f;
		const FVector Out = FacingTo(From);
		const FVector At = GetActorLocation() + Out * 55.0;
		Fx->Sparks(At, Out, 5, EGloamElement::Force);
		Fx->Motes(EGloamMote::Splinter, At, Out, 4, 220.f, 0.6f);
		Fx->Cue(EGloamCue::GuardHit, At, 0.8f);
	}
	if (Jars < JarsMost) { return; }
	// Even a door gives in when it is hammered on.
	Jars = 0;
	Stagger(1.2f);
	if (Fx) { Fx->Cue(EGloamCue::SmashWood, GetActorLocation(), 0.8f); }
}

float AGloamShieldBailiff::TurnSpeed() const { return 95.f * FMath::Max(TravelPace(), 0.4f); }

bool AGloamShieldBailiff::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bClear || Distance > 900.f || Distance <= FarLimit) { return false; }
	// Always behind the door: he walks where he looks, and he looks slowly.
	Out.Way = FacingTo(Target->GetActorLocation());
	Out.Pace = 0.85f;
	Out.bFaceTravel = false;
	return true;
}

bool AGloamShieldBailiff::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	const AActor* Target = TargetActor();
	if (!bClear || Distance > 175.f || !Target) { return false; }
	if ((GetActorForwardVector() | FacingTo(Target->GetActorLocation())) < 0.7) { return false; }    // get behind him and he has to turn first
	Out.Windup = Unhurried(GloamFolk3Local::BashWarning, GloamFolk3Local::BashLeast);
	Out.Strike = 0.25f;
	Out.Recover = 0.9f;                         // the door is out of the way
	Out.Cooldown = Dice.FRandRange(1.f, 1.7f);
	Out.bToken = true;
	return true;
}

void AGloamShieldBailiff::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFolk3Local;
	AimPoint = Feet() + GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector) * BashAhead;
	WarnCircle(AimPoint, BashRadius, Move.Windup);
	Perform(EGloamAct::ShieldBash, Move, 0.5f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.8f); }
}

void AGloamShieldBailiff::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFolk3Local;
	Puppet->Play(EGloamPose::Strike, 0.45f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(AimPoint, BashRadius, 0.22f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 12, 240.f, 0.9f, 1.4f);
		Fx->Cue(EGloamCue::FoeStrike, AimPoint, 0.75f);
	}
	Glide(this, FacingTo(AimPoint) * 28.f, true);
	StrikeCircle(AimPoint, BashRadius, MakeHit(1.f, EGloamElement::Force, 520.f));
}

void AGloamShieldBailiff::AwakeTick(float DeltaTime)
{
	ClangRest = FMath::Max(ClangRest - DeltaTime, 0.f);
	if (JarClock <= 0.f) { return; }
	JarClock -= DeltaTime;
	if (JarClock <= 0.f) { Jars = 0; }
}

// ---------------------------------------------------------------- Wick Priest

AGloamWickPriest::AGloamWickPriest(const FObjectInitializer& Init) : Super(Init)
{
	NearLimit = 520.f;
	FarLimit = 850.f;
}

void AGloamWickPriest::BuildBody()
{
	if (TryDress(TEXT("SK_Priest"), EGloamStance::Staff) || TryDress(TEXT("SK_Cantor"), EGloamStance::Staff))
	{
		Figure->Hold(true, TEXT("SM_PriestCrook"));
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
	Puppet->AddJoint(TEXT("Crook"), TEXT("ArmR"), FVector(0.f, 0.f, -62.f), FRotator(-58.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Crook"), TEXT("SM_PriestCrook"));
}

bool AGloamWickPriest::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 1000.f) { return false; }
	Out.Windup = 0.75f;
	Out.Strike = 0.2f;
	Out.Recover = 0.6f;
	Out.Cooldown = Dice.FRandRange(2.2f, 3.4f);
	Out.TurnRate = 240.f;
	Out.bTrack = true;
	return true;
}

void AGloamWickPriest::WindupBegan(const FGloamFoeMove& Move)
{
	Perform(EGloamAct::CastOne, Move, 0.45f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.15f);
		Fx->Motes(EGloamMote::Ember, GetActorLocation() + FVector(0.0, 0.0, 80.0), FVector::UpVector, 6, 90.f, 0.5f);
	}
}

// Three slow flames, the middle one the slowest: step aside and there is a gap to stand in.
void AGloamWickPriest::StrikeBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Cast, 0.45f);
	const FVector Way = FacingTo(AimPoint);
	for (const float Angle : { -13.f, 0.f, 13.f })
	{
		FGloamShotPlan Plan;
		Plan.Direction = Way.RotateAngleAxis(Angle, FVector::UpVector);
		Plan.From = Feet() + Plan.Direction * 55.f;
		Plan.Speed = Angle == 0.f ? 300.f : 380.f;
		Plan.Radius = 19.f;
		Plan.Seconds = 3.f;
		Plan.Size = 1.2f;
		Plan.bTrail = true;
		Plan.TrailOf = EGloamMote::Ember;
		Plan.Hit = MakeHit(0.8f, EGloamElement::Ember);
		AGloamFoeShot::Throw(this, Plan);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.25f); }
}

void AGloamWickPriest::Tie()
{
	using namespace GloamFolk3Local;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	AGloamFoe* Best = nullptr;
	double BestFar = FMath::Square(static_cast<double>(WickReach));
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp() || !Other->IsAwake() || Other->IsBoss() || Other->IsBuried() || Other->IsKept()) { continue; }
		if (Other->GetKind() == EGloamFoeKind::WickPriest || Other->GetKind() == EGloamFoeKind::BombRunner || GloamSides::AreEnemies(*this, *Other)) { continue; }
		double Far = FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation());
		if (Far > FMath::Square(static_cast<double>(WickReach)) || !SeesPoint(Other->GetActorLocation())) { continue; }
		if (Other->IsElite()) { Far *= 0.25; }  // the strong are worth more to him
		if (Far < BestFar)
		{
			BestFar = Far;
			Best = Other;
		}
	}
	if (!Best) { return; }
	FWick& Wick = Wicks.AddDefaulted_GetRef();
	Wick.Who = Best;
	Best->SetKeeper(this);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// Pale, not burning red: the line of the Chained hurts, this one does not.
		Wick.Handle = Fx->Chain(GetRootComponent(), Best->GetRootComponent(), EGloamElement::Force);
		Fx->Motes(EGloamMote::Ember, Best->GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 12, 180.f, 0.8f);
		Fx->Cue(EGloamCue::Bell, GetActorLocation(), 1.5f);
	}
	Act(EGloamAct::CastUp, 0.8f, 0.4f);
}

void AGloamWickPriest::Cut(int32 Index)
{
	if (!Wicks.IsValidIndex(Index)) { return; }
	const FWick Wick = Wicks[Index];
	Wicks.RemoveAt(Index);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && Wick.Handle != 0) { Fx->EndPool(Wick.Handle); }
	AGloamFoe* Who = Wick.Who.Get();
	if (!Who) { return; }
	Who->SetKeeper(nullptr);
	if (Fx && Who->IsUp()) { Fx->Motes(EGloamMote::Smoke, Who->GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 8, 120.f, 0.7f); }
}

void AGloamWickPriest::LetGo()
{
	while (Wicks.Num() > 0) { Cut(Wicks.Num() - 1); }
}

void AGloamWickPriest::AwakeTick(float DeltaTime)
{
	using namespace GloamFolk3Local;
	BrokenLeft = FMath::Max(BrokenLeft - DeltaTime, 0.f);
	const AGloamBrain* Brain = GetBrain();
	if (Brain && Brain->GetMind() == EGloamMind::Stagger)
	{
		if (Wicks.Num() > 0)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Hit, GetActorLocation(), 0.6f); }
		}
		LetGo();
		BrokenLeft = WickOut;
		return;
	}
	for (int32 i = Wicks.Num() - 1; i >= 0; --i)
	{
		const AGloamFoe* Who = Wicks[i].Who.Get();
		if (!Who || !Who->IsUp() || !Who->IsAwake() || FVector::DistSquared2D(GetActorLocation(), Who->GetActorLocation()) > FMath::Square(WickTears)) { Cut(i); }
	}
	TieLeft -= DeltaTime;
	if (TieLeft > 0.f || BrokenLeft > 0.f) { return; }
	TieLeft = 0.6f;
	if (Wicks.Num() < 2) { Tie(); }
}

void AGloamWickPriest::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	LetGo();
	Super::Fall(Causer);
}

void AGloamWickPriest::EndPlay(const EEndPlayReason::Type Reason)
{
	LetGo();
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Bomb Runner

AGloamBombRunner::AGloamBombRunner(const FObjectInitializer& Init) : Super(Init) { FarLimit = 110.f; }

void AGloamBombRunner::BuildBody()
{
	if (TryDress(TEXT("SK_Runner"), EGloamStance::Barrel) || TryDress(TEXT("SK_Diver"), EGloamStance::Barrel))
	{
		Figure->Hold(true, TEXT("SM_RunnerBarrel"));
	}
	else
	{
		GloamFoeTools::BuildPerson(*Puppet, Row.Speed);
		Puppet->AddJoint(TEXT("Barrel"), TEXT("Body"), FVector(44.f, 0.f, 34.f));
		Puppet->AddPart(TEXT("Barrel"), TEXT("SM_RunnerBarrel"));
	}
	Dropped = NewObject<UStaticMeshComponent>(this);
	Dropped->SetupAttachment(GetRootComponent());
	Dropped->SetUsingAbsoluteLocation(true);
	Dropped->SetUsingAbsoluteRotation(true);
	Dropped->SetUsingAbsoluteScale(true);
	Dropped->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Dropped->SetGenerateOverlapEvents(false);
	Dropped->SetCanEverAffectNavigation(false);
	Dropped->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Dropped, TEXT("SM_RunnerBarrel")); }
	Dropped->SetVisibility(false);
}

bool AGloamBombRunner::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (bLit || !bClear || Distance > 150.f) { return false; }
	Out.Windup = GloamFolk3Local::BurstFuse + 0.6f;     // he stands over it; the fuse has its own clock
	Out.Strike = 0.1f;
	Out.Recover = 0.1f;
	return true;
}

void AGloamBombRunner::WindupBegan(const FGloamFoeMove& Move)
{
	Perform(EGloamAct::Kneel, Move, 0.2f);
	Light(GloamFolk3Local::BurstFuse);
}

void AGloamBombRunner::Light(float Seconds)
{
	bLit = true;
	FuseLeft = Seconds;
	LitFrame = GFrameCounter;
	Granted = 0.f;
	Mark();
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::HazardWarn, GetActorLocation(), 1.1f); }
}

void AGloamBombRunner::Mark()
{
	MarkAt = Feet();
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	if (bWarned) { Fx->CancelWarning(Warning); }
	bWarned = false;
	if (KeepsToItself()) { return; }            // it does the hero nothing
	Warning = GloamGuard::OwnMark(*this, Fx->WarnCircle(MarkAt, GloamFolk3Local::BurstRadius, FMath::Max(FuseLeft, 0.05f)));
	bWarned = true;
}

void AGloamBombRunner::PutOut()
{
	if (bWarned)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CancelWarning(Warning); }
	}
	bWarned = false;
	bLit = false;
	FuseLeft = 0.f;
}

void AGloamBombRunner::AwakeTick(float DeltaTime)
{
	using namespace GloamFolk3Local;
	SparkLeft -= DeltaTime;
	if (SparkLeft <= 0.f)
	{
		SparkLeft = bLit ? 0.05f : 0.16f;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Spark, GetActorLocation() + GetActorForwardVector() * 40.0 + FVector(0.0, 0.0, 40.0), FVector::UpVector, bLit ? 4 : 1, 170.f, 0.7f, 0.8f); }
	}
	if (!bLit) { return; }
#if !UE_BUILD_SHIPPING
	// Sample before consuming this actor tick. During the isolated barrel
	// trial there is only one such mark. No instrumentation in shipping.
	if (GetSpawn().bNoRewards)
	{
		const auto* Trace = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.PackTrace"));
		if (Trace && Trace->GetInt() != 0)
		{
			float MarkLeft = -1.f;
			if (const UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->EachWarning([&](const FVector& From, const FVector&, float Half, bool bLine, float, float Left)
				{
					if (!bLine && FMath::IsNearlyEqual(Half, BurstRadius) && FVector::DistSquared2D(MarkAt, From) < 1.)
					{
						MarkLeft = Left;
					}
				});
			}
			UE_LOG(LogGloam, Display, TEXT("PACK FUSE %u %.4f %.5f %.5f %.5f %.2f"),
				static_cast<uint32>(GetUniqueID()), GetWorld()->GetTimeSeconds(), FuseLeft, MarkLeft, DeltaTime, CustomTimeDilation);
		}
	}
#endif
	const bool bPushed = FVector::DistSquared2D(Feet(), MarkAt) > FMath::Square(30.0);
	if (GloamWarningClock::AdvanceBarrel(LitFrame, GFrameCounter, DeltaTime, bPushed, LeastFuse, FuseLeft, Granted))
	{
		Burst();
	}
	else if (bPushed) { Mark(); }
	else if (bWarned)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->SyncWarning(Warning, FuseLeft); }
	}
}

void AGloamBombRunner::Burst()
{
	using namespace GloamFolk3Local;
	if (bSpent) { return; }
	const FVector At = bFallen ? DroppedAt : Feet();
	bSpent = true;
	bLit = false;
	// A guard slow can end between actor and subsystem ticks. Regardless
	// of their order there must never be a live circle after detonation.
	if (bWarned)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CancelWarning(Warning); }
		bWarned = false;
	}
	if (Dropped) { Dropped->SetVisibility(false); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 40.0), BurstRadius, EGloamElement::Ember, 1.6f);
		Fx->Motes(EGloamMote::Splinter, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 26, 620.f, 0.9f, 1.3f);
		Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 50.0), FVector::UpVector, 16, 220.f, 1.f, 2.4f, FLinearColor(0.12f, 0.11f, 0.1f));
		Fx->Scar(At, BurstRadius * 0.75f, EGloamElement::Ember);
		Fx->Cue(EGloamCue::EliteBurst, At, 0.9f);
	}
	if (AGloamWizard* Hero = GetHeroUp())
	{
		if (FVector::DistSquared2D(Hero->GetActorLocation(), At) < FMath::Square(1200.0)) { Hero->Shake(0.4f); }
	}
	FGloamHit Hit = MakeHit(1.f, EGloamElement::Ember, 520.f);
	if (!bFallen) { Fall(this); }               // before the blow, so that it does not count itself
	StrikeCircle(At, BurstRadius, Hit);
	Hit.Amount *= FoeShare;
	Hit.Origin = At;
	Hit.bStagger = true;
	// In a war he throws at the others only: he knows where his friends stand. Hero as the mark means here: whoever is his enemy.
	HitCircle(GetWorld(), At, BurstRadius, Hit, KeepsToItself() ? EGloamTeam::Hero : EGloamTeam::Foe, this);
}

void AGloamBombRunner::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	const bool bAlready = bSpent;
	const FVector At = Feet();
	PutOut();
	Super::Fall(Causer);
	if (bAlready) { return; }
	// What he carried lies there now, and it is lit.
	DroppedAt = At;
	if (Figure) { Figure->Hold(true, NAME_None); }
	else if (Puppet) { Puppet->SwapPart(TEXT("Barrel"), NAME_None); }
	if (Dropped)
	{
		Dropped->SetWorldLocationAndRotation(At + FVector(0.0, 0.0, 24.0), FRotator(90.f, FMath::FRandRange(0.f, 360.f), 0.f));
		Dropped->SetVisibility(true);
	}
	FuseLeft = GloamFolk3Local::BurstFuse;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (!KeepsToItself())
		{
			Warning = Fx->WarnCircle(At, GloamFolk3Local::BurstRadius, FuseLeft);
			bWarned = true;
		}
		Fx->Cue(EGloamCue::HazardWarn, At, 1.1f);
		Fx->Motes(EGloamMote::Spark, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 14, 240.f, 0.6f);
	}
	FTimerHandle Fuse;
	GetWorldTimerManager().SetTimer(Fuse, this, &AGloamBombRunner::BarrelBursts, GloamFolk3Local::BurstFuse, false);
}

void AGloamBombRunner::BarrelBursts() { Burst(); }

void AGloamBombRunner::EndPlay(const EEndPlayReason::Type Reason)
{
	PutOut();
	Super::EndPlay(Reason);
}
