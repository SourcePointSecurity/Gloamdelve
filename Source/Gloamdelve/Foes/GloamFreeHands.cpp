#include "Foes/GloamFreeHands.h"

#include "GloamBody.h"
#include "GloamFoeHand.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/StaticMeshComponent.h"
#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamFreeHands"

namespace GloamFreeHandsLocal
{
	enum EHookMove { Sweep = 1, Haul };
	using namespace GloamFair;

	constexpr float SweepRadius = 114.f;
	constexpr float SweepAhead = 78.f;
	constexpr float SweepWarning = 0.78f;
	constexpr float HaulNear = 320.f;
	constexpr float HaulFar = 760.f;
	constexpr float HaulHalf = 26.f;
	constexpr float HaulWarning = 0.95f;
	constexpr float HaulPull = 780.f;           // cm/s: brings him about half of the way, never into the next blow
	constexpr float HaulSeconds = 0.22f;        // the hook flies out and back
	static_assert(SweepWarning >= Needs(OutOfCircle(SweepRadius)), "Hook Man, sweep: 124 to walk, 0.75 of 0.78 s");
	static_assert(HaulWarning / Hurry >= Needs(OutOfLine(HaulHalf)), "Hook Man, haul: 47 beside the line, 0.59 of 0.70 s");

	constexpr float DashLength = 480.f;
	constexpr float DashHalf = 50.f;
	constexpr float DashWarning = 0.72f;
	constexpr float DashSeconds = 0.42f;
	constexpr float ThiefWide = 32.f;           // as it stands in GloamRules::Foe
	constexpr float FleeSeconds = 4.f;
	static_assert(DashWarning >= Needs(OutOfLine(DashHalf)), "Lamp Thief, dash: 71 beside the line, 0.64 of 0.72 s");
	static_assert(ThiefWide * EliteGrowth + HeroRadius <= OutOfLine(DashHalf), "Lamp Thief, dash: his body stays inside the mark");

	const FLinearColor LampGold(1.f, 0.78f, 0.36f);
}

int32 GloamFreeHands::PocketOf(int32 Filings, int32 Floor) { return FMath::Clamp(FMath::Min(Filings / 25, 12 + 6 * FMath::Max(Floor, 1)), 0, FMath::Max(Filings, 0)); }

// ---------------------------------------------------------------- Hook Man

AGloamHookMan::AGloamHookMan(const FObjectInitializer& Init) : Super(Init) { FarLimit = 150.f; }

void AGloamHookMan::BuildBody()
{
	if (TryDress(TEXT("SK_HookMan"), EGloamStance::TwoHanded) || TryDress(TEXT("SK_Runner"), EGloamStance::TwoHanded) || TryDress(TEXT("SK_Diver"), EGloamStance::TwoHanded))
	{
		Figure->Hold(true, TEXT("SM_HeldAnchorHook"));
	}
	else
	{
		GloamFoeTools::BuildPerson(*Puppet, Row.Speed);
		Puppet->AddJoint(TEXT("Hook"), TEXT("ArmR"), FVector(8.f, 0.f, -76.f), FRotator(-112.f, 0.f, 0.f));
		Puppet->AddPart(TEXT("Hook"), TEXT("SM_HeldAnchorHook"));
	}
	Rope = GloamFolk4::Loose(*this, TEXT("SM_DiverRope"));
	Claw = GloamFolk4::Loose(*this, TEXT("SM_FxHook"));
}

FVector AGloamHookMan::HandAt() const
{
	const USceneComponent* Point = Figure ? Figure->HandPoint(true) : (Puppet ? Puppet->FindJoint(TEXT("Hook")) : nullptr);
	return Point ? Point->GetComponentLocation() : GetActorLocation();
}

void AGloamHookMan::DrawRope(const FVector& To)
{
	const FVector From = HandAt();
	const double Length = FVector::Dist(From, To);
	if (!Rope || !Claw || Length < 5.0)
	{
		HideRope();
		return;
	}
	const FQuat Way = (To - From).ToOrientationQuat();
	Rope->SetWorldTransform(FTransform(Way, (From + To) * 0.5, FVector(Length / 100.0, 1.0, 1.0)));       // it is a metre long
	Rope->SetVisibility(true);
	Claw->SetWorldLocationAndRotation(To, Way);
	Claw->SetVisibility(true);
}

void AGloamHookMan::HideRope()
{
	if (Rope) { Rope->SetVisibility(false); }
	if (Claw) { Claw->SetVisibility(false); }
}

bool AGloamHookMan::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamFreeHandsLocal;
	if (!bClear) { return false; }
	if (Distance < SweepAhead + SweepRadius - 22.f)
	{
		Out.Id = Sweep;
		Out.Windup = Unhurried(SweepWarning, Needs(OutOfCircle(SweepRadius)));
		Out.Strike = 0.2f;
		Out.Recover = 0.7f;
		Out.Cooldown = Dice.FRandRange(1.f, 1.7f);
		Out.TurnRate = 300.f;
		Out.bToken = true;
		return true;
	}
	// Only now and then: he would rather walk up than stand and fish.
	if (Distance > HaulNear && Distance < HaulFar && Dice.FRand() < 0.35f)
	{
		Out.Id = Haul;
		Out.Windup = Unhurried(HaulWarning, Needs(OutOfLine(HaulHalf)));
		Out.Strike = HaulSeconds * 2.f;
		Out.Recover = 0.6f;
		Out.Cooldown = Dice.FRandRange(1.8f, 2.8f);
		Out.TurnRate = 540.f;
		return true;
	}
	return false;
}

void AGloamHookMan::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFreeHandsLocal;
	const FVector Way = FacingTo(AimPoint);
	Caught.Reset();
	if (Move.Id == Haul)
	{
		ThrownTo = StopAtWall(Feet(), Way, HaulFar);
		AimPoint = ThrownTo;
		WarnLine(Feet() + Way * 30.f, ThrownTo, HaulHalf * 2.f, Move.Windup);
		Perform(EGloamAct::Throw, Move, 0.45f);
	}
	else
	{
		AimPoint = StopAtWall(Feet(), Way, SweepAhead);
		WarnCircle(AimPoint, SweepRadius, Move.Windup);
		Perform(EGloamAct::HeavySwing, Move, 0.45f);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.85f); }
}

void AGloamHookMan::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFreeHandsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Puppet) { Puppet->Play(EGloamPose::Strike, Move.Strike + 0.2f); }
	if (Move.Id == Sweep)
	{
		if (Fx)
		{
			Fx->Arc(GetActorLocation(), FacingTo(AimPoint), SweepAhead + SweepRadius, 150.f, 0.2f, EGloamElement::Force);
			Fx->Cue(EGloamCue::FoeStrike, AimPoint, 0.9f);
		}
		StrikeCircle(AimPoint, SweepRadius, MakeHit(1.f, EGloamElement::Force, 300.f));
		return;
	}
	if (Fx) { Fx->Cue(EGloamCue::HookThrow, GetActorLocation(), 0.9f); }
	// Everything the line touches feels it, but only what he was after hangs on the hook.
	AGloamCreature* Meant = Quarry();
	const float Before = Meant ? Meant->GetHealth() : 0.f;
	FGloamHit Hit = MakeHit(0.6f, EGloamElement::Force);
	StrikeLine(Feet(), ThrownTo, HaulHalf, Hit);
	if (Meant && Meant->IsUp() && Meant->GetHealth() < Before)
	{
		Caught = Meant;
		// A pull and no harm. Origin is the hand: the push goes away from there, and a push below zero comes back.
		FGloamHit Pull;
		Pull.bStatus = false;
		Pull.PushSpeed = -HaulPull * FMath::Clamp((static_cast<float>(FVector::Dist2D(Feet(), FeetOf(Meant))) - 190.f) / (HaulFar - 190.f), 0.f, 1.f);
		Pull.Origin = Feet();
		if (Pull.PushSpeed < -60.f) { Meant->TakeHit(Pull, this); }
		if (Fx) { Fx->Cue(EGloamCue::AnchorHit, Meant->GetActorLocation(), 1.2f); }
	}
}

void AGloamHookMan::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamFreeHandsLocal;
	if (Move.Id != Haul) { return; }
	if (const AGloamCreature* Who = Caught.Get(); Who && Who->IsUp())
	{
		DrawRope(Who->GetActorLocation());
		return;
	}
	const float Share = FMath::Max(Move.Strike, 0.1f) * 0.5f;
	const float Out = 1.f - FMath::Abs(Elapsed / Share - 1.f);
	DrawRope(FMath::Lerp(HandAt(), ThrownTo + FVector(0.0, 0.0, 80.0), static_cast<double>(FMath::Clamp(Out, 0.f, 1.f))));
}

void AGloamHookMan::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	HideRope();
	Caught.Reset();
}

void AGloamHookMan::Fall(AActor* Causer)
{
	HideRope();
	Super::Fall(Causer);
}

// ---------------------------------------------------------------- Lamp Thief

AGloamLampThief::AGloamLampThief(const FObjectInitializer& Init) : Super(Init) { FarLimit = 300.f; }

void AGloamLampThief::BuildBody()
{
	RoundWay = Dice.FRand() < 0.5f ? -1.f : 1.f;
	if (TryDress(TEXT("SK_LampThief"), EGloamStance::Knives, 0.92f) || TryDress(TEXT("SK_Runner"), EGloamStance::Knives, 0.88f) || TryDress(TEXT("SK_Diver"), EGloamStance::Knives, 0.88f))
	{
		Figure->Hold(false, TEXT("SM_WizLantern"));
	}
	else
	{
		GloamFoeTools::BuildPerson(*Puppet, Row.Speed);
		Puppet->AddJoint(TEXT("Loot"), TEXT("ArmL"), FVector(6.f, 0.f, -74.f));
		Puppet->AddPart(TEXT("Loot"), TEXT("SM_WizLantern"));
	}
	ShowGlow(GloamFreeHandsLocal::LampGold, 0.35f);             // somebody else's light
}

bool AGloamLampThief::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamFreeHandsLocal;
	if (!bClear || FleeLeft > 0.f || Distance > DashLength - 90.f) { return false; }
	Out.Windup = Unhurried(DashWarning, Needs(OutOfLine(DashHalf)));
	Out.Strike = DashSeconds;
	Out.Recover = 0.75f;
	Out.Cooldown = Dice.FRandRange(1.1f, 1.9f);
	Out.TurnRate = 720.f;
	Out.bToken = true;
	return true;
}

bool AGloamLampThief::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!Target) { return false; }
	if (FleeLeft > 0.f)
	{
		// Away with it, and round the corner where straight on is a wall.
		if (Distance > 1000.f) { return true; }
		Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 1000.f, RoundWay);
		return true;
	}
	if (!bClear || Distance > 620.f) { return false; }
	// He circles until it is his turn. That is all the patience he has.
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, 340.f, RoundWay);
	Out.Pace = 0.8f;
	Out.bFaceTravel = false;
	return true;
}

void AGloamLampThief::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamFreeHandsLocal;
	RunWay = FacingTo(AimPoint);
	const FVector End = StopAtWall(Feet(), RunWay, DashLength);
	RunLeft = FMath::Max(static_cast<float>(FVector::Dist2D(End, Feet())) - GetSimpleCollisionRadius(), 0.f);
	AimPoint = End;
	bLanded = false;
	WarnLine(Feet(), End, DashHalf * 2.f, Move.Windup);
	Perform(EGloamAct::Dash, Move, 0.4f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.4f); }
}

void AGloamLampThief::StrikeBegan(const FGloamFoeMove& Move)
{
	if (Puppet) { Puppet->Play(EGloamPose::Strike, Move.Strike); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Flicker, GetActorLocation(), 0.9f); }
}

void AGloamLampThief::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamFreeHandsLocal;
	if (RunLeft <= 0.f) { return; }
	const FVector From = Feet();
	const float Step = FMath::Min(DashLength / FMath::Max(Move.Strike, 0.1f) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), RunLeft);
	const bool bFree = Glide(this, RunWay * Step, false);
	RunLeft = bFree ? RunLeft - Step : 0.f;
	AGloamCreature* Victim = Quarry();
	if (bLanded || !Victim) { return; }
	// He touches whom he passes, so the whole step counts and not only where it ends.
	const FVector Nearest = FMath::ClosestPointOnSegment(FeetOf(Victim), From, Feet() + RunWay * 20.f);
	if (FVector::DistSquared2D(FeetOf(Victim), Nearest) > FMath::Square(OutOfLine(DashHalf)) || !SeesPoint(Victim->GetActorLocation())) { return; }
	bLanded = true;
	const float Harm = StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 120.f));
	if (Harm > 0.f && Victim->IsA<AGloamWizard>()) { PickPocket(); }      // whoever turned the blow keeps his purse
}

void AGloamLampThief::MoveEnded(const FGloamFoeMove& Move, bool bCut) { RunLeft = 0.f; }

void AGloamLampThief::PickPocket()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const int32 Now = Hero && Taken == 0 ? GloamFreeHands::PocketOf(Hero->Data().Filings, Spawn.Floor) : 0;      // one purse for each thief
	if (Now <= 0 || !Hero->SpendFilings(Now)) { return; }
	Taken = Now;
	FleeLeft = GloamFreeHandsLocal::FleeSeconds;
	ShowGlow(GloamFreeHandsLocal::LampGold, 1.1f);
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("Took", "The thief has {0} of your filings. Fell him and they are yours again"), Now), GloamFreeHandsLocal::LampGold); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Filings, GetActorLocation(), 0.8f); }
}

void AGloamLampThief::AwakeTick(float DeltaTime)
{
	FleeLeft = FMath::Max(FleeLeft - DeltaTime, 0.f);
	if (Taken <= 0) { return; }
	GlintLeft -= DeltaTime;
	if (GlintLeft > 0.f) { return; }
	GlintLeft = 0.12f;                          // he loses a glint now and then: that is how one finds him
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 1, 90.f, 0.7f, 1.f, GloamFreeHandsLocal::LampGold); }
}

void AGloamLampThief::Fall(AActor* Causer)
{
	const bool bBefore = !IsUp();
	Super::Fall(Causer);
	if (bBefore || Taken <= 0) { return; }
	const int32 Back = Taken;
	Taken = 0;
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->AddFilings(Back); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("Back", "Your {0} filings are back"), GloamRules::ShortNumber(Back)), GloamFreeHandsLocal::LampGold); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Filings, GetActorLocation()); }
}

#undef LOCTEXT_NAMESPACE
