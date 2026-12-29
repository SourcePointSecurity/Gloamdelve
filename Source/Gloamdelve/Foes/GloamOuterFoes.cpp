#include "GloamOuterFoes.h"
#include "Foes/GloamSupportCalls.h"
#include "GloamAttackMotion.h"

#include "GloamBrain.h"
#include "GloamFoeMotion.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGateActors.h"
#include "GloamPuppet.h"


namespace GloamOuterFoes
{
	// The brain may ask several times before a token is available. Make a plan here
	// without touching the foe or its random stream. Commit at WindupBegan.
	FPlan Pick(EGloamFoeKind Kind, float Distance, bool bClear, bool bSecond, bool bCanRally)
	{
		if (!bClear) { return {}; }
		switch (Kind)
		{
		case EGloamFoeKind::AshGunner:
			if (Distance < 348.f || (bSecond && Distance < 762.f)) { return { Scatter, 0.95f, 0.35f, 1.65f, 16.f, 960.f, false }; }
			if (Distance <= 1150.f) { return { Mortar, 1.11f, 0.32f, 1.8f, 161.f, 1150.f, false }; }
			break;
		case EGloamFoeKind::ThornDrone:
			if (Distance < 205.f && bSecond) { return { Spines, 0.92f, 0.30f, 1.35f, 172.f, 0.f, true }; }
			if (Distance < 593.f) { return { Sting, 0.89f, 0.34f, 1.35f, 64.f, 621.f, true }; }
			break;
		case EGloamFoeKind::RimeOarsman:
			if (Distance < 224.f) { return { SweepOar, 1.04f, 0.39f, 1.45f, 189.f, 114.f, true }; }
			if (Distance < 619.f) { return { FreezeWake, 1.07f, 0.43f, 1.62f, 93.f, 680.f, false }; }
			break;
		case EGloamFoeKind::GiltDecoy:
			if (bCanRally && Distance < 825.f) { return { Rally, 1.05f, 0.54f, 1.28f, 228.f, 0.f, false }; }
			if (Distance < 815.f) { return { TossCoins, 0.92f, 0.35f, 1.46f, 16.f, 900.f, false }; }
			break;
		case EGloamFoeKind::WireMite:
			if (Distance < 192.f) { return { Discharge, 0.88f, 0.22f, 1.54f, 162.f, 0.f, true }; }
			if (Distance < 605.f) { return { ArcJump, 1.05f, 0.37f, 1.54f, 118.f, 610.f, true }; }
			break;
		case EGloamFoeKind::PaperKite:
			if (Distance < 248.f) { return { Fold, 0.92f, 0.30f, 1.40f, 177.f, 102.f, true }; }
			if (Distance < 898.f) { return { ReturnLeaf, 1.07f, 0.42f, 1.95f, 16.f, 960.f, false }; }
			break;
		case EGloamFoeKind::BoneLancer:
			if (Distance < 278.f) { return { Thrust, 0.87f, 0.24f, 1.22f, 58.f, 340.f, true }; }
			if (Distance < 851.f) { return { Joust, 1.12f, 0.47f, 1.54f, 92.f, 925.f, true }; }
			break;
		case EGloamFoeKind::TarLeech:
			if (Distance < 192.f) { return { Drain, 0.91f, 0.35f, 1.41f, 131.f, 89.f, true }; }
			if (Distance < 703.f) { return { PitchPool, 1.04f, 0.44f, 1.95f, 137.f, 708.f, false }; }
			break;
		default: return PickDeep(Kind, Distance, bSecond, bCanRally);
		}
		return {};
	}
}

bool AGloamOuterFoe::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	const auto Plan = GloamOuterFoes::Pick(GetKind(), Distance, bClear, bReverse, RallyIn <= 0.f);
	if (Plan.Id == GloamOuterFoes::Wait) { return false; }
	Committed = Plan;
	Out.Id = Plan.Id;
	Out.Windup = Unhurried(Plan.Warning, Plan.Warning);
	Out.Strike = Unhurried(Plan.Span, Plan.Span);
	Out.Recover = Plan.Id == GloamOuterFoes::Joust || Plan.Id == GloamOuterFoes::SawRoll
		|| Plan.Id == GloamOuterFoes::ShieldDrive || Plan.Id == GloamOuterFoes::BurstPlate ? 1.02f : 0.62f;
	if (const auto* Form = GloamOuterFoes::Pattern(Plan.Id); Form && GloamOuterFoes::IsSeaAttack(Plan.Id))
	{
		Out.Recover = GloamOuterFoes::RecoverySeconds(*Form);
	}
	Out.Cooldown = Plan.Rest;
	Out.TurnRate = 260.f;
	Out.bToken = Plan.bMelee;
	return true;
}

bool AGloamOuterFoe::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!Target || !bClear || Distance > FarLimit * 1.4f) { return false; }
	if (GetKind() == EGloamFoeKind::BoneLancer || GetKind() == EGloamFoeKind::RimeOarsman || GetKind() == EGloamFoeKind::TarLeech) { return false; }
	if (GetKind() == EGloamFoeKind::PearlGuard || GetKind() == EGloamFoeKind::Mossback || GetKind() == EGloamFoeKind::VineSaw) { return false; }
	// Shield bearers and crushers need the last few steps to bring their first attack in range.
	if (GloamOuterFoes::IsSeaFoe(GetKind()) && NearLimit < 60.f) { return false; }
	const AGloamBrain* Brain = GetBrain();
	const auto& Key = GloamFoeMotion::Keys[GloamIndex(GetKind())];
	const auto Step = GloamFoeMotion::Circle(Key, Brain && !Brain->IsReady(), bReverse);
	const float Ring = FMath::Lerp(NearLimit, FarLimit, Step.Range);
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, Ring, OrbitSign);
	Out.bFaceTravel = false;
	// An open foe is visibly slower for the duration of the counter window.
	Out.Pace = OpenFor > 0.f ? Step.Pace * 0.44f : Step.Pace;
	return true;
}

void AGloamOuterFoe::TelegraphFan(int32 Count, float Degrees, float Seconds)
{
	for (int32 I = 0; I < Count; ++I)
	{
		const FVector Dir = GloamFoeTools::Way(static_cast<float>(Aim.Rotation().Yaw) + Degrees * (I - (Count - 1) * 0.5f));
		WarnLine(Start, StopAtWall(Start, Dir, 980.f), 42.f, Seconds);
	}
}

void AGloamOuterFoe::ThrowFan(int32 Count, float Degrees, float Speed, EGloamElement Element, float Share, bool bReturn)
{
	for (int32 I = 0; I < Count; ++I)
	{
		FGloamShotPlan Plan;
		Plan.Direction = GloamFoeTools::Way(static_cast<float>(Aim.Rotation().Yaw) + Degrees * (I - (Count - 1) * 0.5f));
		Plan.From = Start + Plan.Direction * 35.;
		Plan.Speed = Speed;
		Plan.Radius = 16.f;
		Plan.Height = 82.f;
		Plan.ReturnAfter = bReturn ? 940.f / Speed : 0.f;
		Plan.Seconds = bReturn ? Plan.ReturnAfter * 2.f + 0.50f : 940.f / Speed;
		Plan.MeshName = bReturn ? TEXT("SM_FxShard") : TEXT("SM_FxDart");
		Plan.Hit = MakeHit(Share, Element, 110.f);
		Plan.bTrail = true;
		Plan.TrailOf = bReturn ? EGloamMote::Page : (Element == EGloamElement::Ember ? EGloamMote::Ember : EGloamMote::Glint);
		AGloamFoeShot::Throw(this, Plan);
	}
}

void AGloamOuterFoe::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamOuterFoes;
	Start = Feet();
	Aim = FacingTo(AimPoint);
	End = Start;
	bRunning = false;
	bReverse = !bReverse;
	if (Puppet) { Puppet->Play(EGloamPose::Windup, Move.Windup); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.94f); }
	// Look up the dimensions by selected move, independent of movement since the choice.
	if (const FPattern* Shape = Pattern(Move.Id))
	{
		WarnDeep(*Shape, Move.Windup);
		return;
	}
	const FPlan& Plan = Committed;
	switch (Move.Id)
	{
	case Scatter: TelegraphFan(3, 29.f, Move.Windup); break;
	case ReturnLeaf: TelegraphFan(3, 36.f, Move.Windup); break;
	case TossCoins: TelegraphFan(2, 21.f, Move.Windup); break;
	case Thrust: case Joust: case Sting: case FreezeWake:
		End = StopAtWall(Start, Aim, Plan.Range);
		WarnLine(Start, End, Plan.Radius * 2.f, Move.Windup);
		break;
	case Mortar: case ArcJump: case PitchPool:
		End = AimPoint;
		WarnCircle(End, Plan.Radius, Move.Windup);
		break;
	default:
		End = Start + Aim * Plan.Range;
		WarnCircle(End, Plan.Radius, Move.Windup);
		break;
	}
}

void AGloamOuterFoe::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamOuterFoes;
	if (Puppet) { Puppet->Play(EGloamPose::Strike, Move.Strike); }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.05f); }
	if (const FPattern* Shape = Pattern(Move.Id))
	{
		StrikeDeep(*Shape);
		return;
	}
	const float Size = Committed.Radius;
	EGloamElement Element = EGloamElement::Force;
	float Share = 1.f;
	float Push = 160.f;
	switch (Move.Id)
	{
	case Scatter: ThrowFan(3, 29.f, 526.f, EGloamElement::Ember, 0.56f, false); return;
	case ReturnLeaf: ThrowFan(3, 36.f, 488.f, EGloamElement::Force, 0.53f, true); return;
	case TossCoins: ThrowFan(2, 21.f, 544.f, EGloamElement::Force, 0.70f, false); return;
	case Mortar:
		Element = EGloamElement::Ember;
		Push = 320.f;
		if (Fx) { Fx->Cue(EGloamCue::BlastSmall, End); Fx->Haze(End, 110.f, 0.44f); }
		break;
	case Sting: case Thrust: case FreezeWake: case Joust:
		Element = Move.Id == Sting || Move.Id == FreezeWake ? EGloamElement::Brine : EGloamElement::Force;
		bRunning = Move.Id == Joust || Move.Id == Sting;
		Push = Move.Id == Joust ? 420.f : 190.f;
		Share = Move.Id == Joust ? 1.2f : 0.90f;
		if (Move.Id == Joust) { OpenFor = 2.f; }
		if (Fx)
		{
			Fx->Beam(Start + FVector(0., 0., 53.), End + FVector(0., 0., 53.), Size, 0.22f, Element);
			Fx->Cue(bRunning ? EGloamCue::ChargeRush : EGloamCue::HarpoonHit, Start);
		}
		StrikeLine(Start, End, Size, MakeHit(Share, Element, Push));
		return;
	case Spines:
		Element = EGloamElement::Brine;
		if (Fx) { Fx->Motes(EGloamMote::Spore, GetActorLocation(), FVector::UpVector, 16, 203.f, 1.5f); }
		break;
	case SweepOar:
		Element = EGloamElement::Brine;
		Push = 496.f;
		if (Fx) { Fx->Arc(Start, Aim, Size, 150.f, 0.32f, Element); }
		break;
	case Rally:
		Share = 0.72f;
		RallyIn = 10.f;
		CheerNearby(746.f, 0.05f, 0.20f, 4.f);
		if (Fx) { Fx->Cue(EGloamCue::TraderBell, Start); Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 18, 270.f, 1.3f); }
		break;
	case ArcJump: case Discharge:
		bRunning = Move.Id == ArcJump;
		Element = EGloamElement::Volt;
		if (Fx) { Fx->Cue(EGloamCue::CoilHum, End, 1.28f); }
		break;
	case Fold:
		Push = 355.f;
		if (Fx) { Fx->Motes(EGloamMote::Page, GetActorLocation(), Aim, 24, 255.f, 1.2f); }
		break;
	case Drain:
		Push = -198.f;
		Element = EGloamElement::Ember;
		break;
	case PitchPool:
		Element = EGloamElement::Ember;
		AGloamFoePatch::Lay(this, End, 108.f, 3.75f, MakeHit(0.17f, Element));
		Share = 0.80f;
		break;
	default: return;
	}
	if (Fx) { Fx->Ring(End, Size, 0.25f, Element); Fx->Sparks(End, FVector::UpVector, 8, Element); }
	const float Taken = StrikeCircle(End, Size, MakeHit(Share, Element, Push));
	if (Move.Id == Drain && Taken > 0.f && IsUp())
	{
		Heal(GetMaxHealth() * 0.14f);
		if (Fx) { Fx->Beam(End, GetActorLocation(), 18.f, 0.31f, Element); }
	}
}

void AGloamOuterFoe::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	const auto* Sea = GloamOuterFoes::IsSeaAttack(Move.Id) ? GloamOuterFoes::Pattern(Move.Id) : nullptr;
	const float U = FMath::Clamp(Elapsed / FMath::Max(Move.Strike, 0.01f), 0.f, 1.f);
	if (bRunning)
	{
		const FVector At = FMath::Lerp(Start, End, static_cast<double>(FMath::SmoothStep(0.f, 1.f, U)));
		bRunning = Glide(this, At - Feet(), false);
	}
	if (!Puppet) { return; }
	if (!Sea)
	{
		// A collision stops the actor. The pendulum, wings or blade still
		// follow through and settle over the remaining strike interval.
		const auto Pose = GloamAttackMotion::Sample(Move.Id, U, OrbitSign);
		Puppet->SetLift(Pose.Height);
		Puppet->SetTurn(FRotator(Pose.Pitch, Pose.Yaw, Pose.Roll));
		return;
	}
	using namespace GloamOuterFoes;
	const float Arc = FMath::Sin(U * UE_PI);
	float Height = 10.f, Pitch = -23.f * Arc, Roll = 0.f;
	const float Kick = FMath::Sin(U * 2.f * UE_PI);
	switch (Sea->Shape)
	{
	case EMark::Jump: Height = 134.f + 0.11f * Sea->Plan.Radius; Pitch = 39.f * Kick; break;
	case EMark::Rush: Roll = 24.f * Arc * OrbitSign; Pitch = -29.f * Arc; break;
	case EMark::Pinch: Pitch = -41.f * Kick; Roll = 9.f * Arc; break;
	case EMark::Fan: Height = 34.f; Pitch = 18.f * Kick; Roll = 21.f * Arc * OrbitSign; break;
	case EMark::Self: Height = 19.f; Pitch = 33.f * Kick; break;
	default: Height = 19.f; Pitch = -24.f * Kick; Roll = 14.f * Arc * OrbitSign; break;
	}
	switch (Sea->Follow)
	{
	case EFollow::Roll: Roll = 720.f * U * OrbitSign; Pitch = -12.f * Arc; break;
	case EFollow::Burrow: Height = -57.f; Pitch = -48.f * Kick; break;
	case EFollow::Sidestep: Height = 67.f; Roll = -41.f * Arc * OrbitSign; break;
	case EFollow::Withdraw: Height = 43.f; Pitch = 27.f * Kick; break;
	case EFollow::Mend: case EFollow::Haste: Height = 49.f; Pitch = 28.f * Arc; break;
	case EFollow::Siphon: Roll = 31.f * Kick * OrbitSign; break;
	default: break;
	}
	Puppet->SetLift(Arc * Height);
	Puppet->SetTurn(FRotator(Pitch, 0.f, Roll));
}

void AGloamOuterFoe::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	if (bCut) { RallyIn = GloamSupportCalls::AfterCut(GetKind(), Move.Id, RallyIn); }
	bRunning = false;
	OrbitSign *= -1.f;
	if (Puppet) { Puppet->SetLift(0.f); Puppet->SetTurn(FRotator::ZeroRotator); }
}

void AGloamOuterFoe::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	RallyIn = FMath::Max(0.f, RallyIn - DeltaTime);
	OpenFor = FMath::Max(0.f, OpenFor - DeltaTime);
}

float AGloamOuterFoe::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const float Amount = Super::FilterHit(Hit, Causer);
	const auto* Form = GloamOuterFoes::Pattern(Committed.Id);
	if ((GetKind() == EGloamFoeKind::RimeOarsman || GetKind() == EGloamFoeKind::PearlGuard
		|| GetKind() == EGloamFoeKind::OpalCrab || (Form && Form->Follow == GloamOuterFoes::EFollow::Brace)) && GetBrain() && GetBrain()->GetMind() == EGloamMind::Windup
		&& FVector::DotProduct(FacingTo(Hit.Origin), Aim) > 0.55)
	{
		return Amount * 0.60f;
	}
	return OpenFor > 0.f ? Amount * 1.36f : Amount;
}
