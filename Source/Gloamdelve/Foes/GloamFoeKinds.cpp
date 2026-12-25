#include "GloamFoeKinds.h"

#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Foes/GloamSides.h"
#include "Rules/GloamErrands.h"
#include "World/GloamErrandsBelow.h"
#include "Components/SceneComponent.h"

namespace GloamFoeKindsLocal
{
	constexpr float SlamRadius = 180.f;
	constexpr float ChimeRadius = 700.f;
	constexpr float ChimeHurtRadius = 220.f;
	constexpr float ChimeKeeps = 520.f;         // so near she stays to whoever needs her: well inside ChimeRadius
	constexpr float ChimeLooks = 1800.f;
	constexpr float BurstRadius = 260.f;
	constexpr float BeamReach = 1300.f;
	constexpr float BeamHalfWidth = 40.f;
	constexpr float BossBurstShare = 0.03f;     // of a boss's health, for each Swellcap that bursts beside it

	// How long each warning must be, Overwound or not: half a second to look up, then the way out at 500.
	// Way out of a circle: radius - 22 + 32 from its middle, less the two bodies where the circle lies round the foe itself.
	// Way out of a rush: both bodies and the gap at which it bites, with the body of an elite.
	using GloamFair::Needs;
	constexpr float LungeWindup = 0.7f;
	constexpr float LungeLeast = Needs(GloamFair::OutOfRush(30.f * GloamFair::EliteGrowth, 24.f));          // 92: 0.68 s
	constexpr float SlamWindup = 0.9f;
	constexpr float SlamLeast = Needs(GloamFair::OutOfCircle(SlamRadius));                                  // 190: 0.88 s
	constexpr float SpitWindup = 0.65f;
	constexpr float SpitLeast = Needs(18.f + GloamFair::HeroRadius);                                        // 50: 0.60 s, the flight not counted
	constexpr float ChimeWindup = 0.85f;
	constexpr float ChimeLeast = Needs(GloamFair::OutOfCircle(ChimeHurtRadius) - 36.f - GloamFair::HeroRadius);   // 162: 0.82 s
	constexpr float SwellWindup = 0.95f;
	constexpr float SwellLeast = Needs(GloamFair::OutOfCircle(BurstRadius) - 42.f - GloamFair::HeroRadius); // 196: 0.89 s
	constexpr float BeamWindup = 1.f;
	constexpr float BeamLeast = Needs(GloamFair::OutOfLine(BeamHalfWidth));                                 // 61: 0.62 s
	static_assert(LungeWindup >= LungeLeast && SlamWindup >= SlamLeast && SpitWindup >= SpitLeast, "Too short a warning");
	static_assert(ChimeWindup >= ChimeLeast && SwellWindup >= SwellLeast && BeamWindup / GloamFair::Hurry >= BeamLeast, "Too short a warning");
}

// ---------------------------------------------------------------- Siltling

AGloamSiltling::AGloamSiltling(const FObjectInitializer& Init) : Super(Init) { FarLimit = 130.f; }

void AGloamSiltling::BuildBody()
{
	Puppet->SetGait(EGloamGait::Crawl, 95.f, Row.Speed);
	Puppet->Style.StepHeight = 9.f;
	Puppet->Style.LeanShare = 1.3f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 38.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_SiltlingBody"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(30.f, 0.f, -3.f));
	Puppet->AddPiece(TEXT("Head"), TEXT("SM_SiltlingJaw"), FTransform(FVector(8.f, 0.f, 0.f)));
	const FName Legs[] = { TEXT("Leg1"), TEXT("Leg2"), TEXT("Leg3"), TEXT("Leg4") };
	const FName Knees[] = { TEXT("Knee1"), TEXT("Knee2"), TEXT("Knee3"), TEXT("Knee4") };
	for (int32 i = 0; i < 4; ++i)
	{
		const float Front = i < 2 ? 1.f : -1.f;
		const float Right = (i == 0 || i == 3) ? -1.f : 1.f;      // diagonal pairs step together
		// Negative roll leans a hanging leg towards +Y. The thigh goes out and a little down, the shin stands.
		Puppet->AddJoint(Legs[i], TEXT("Body"), FVector(20.f * Front, 17.f * Right, 0.f), FRotator(0.f, -34.f * Front * Right, -72.f * Right));
		Puppet->AddPart(Legs[i], TEXT("SM_SiltlingThigh"), Right < 0.f);
		Puppet->AddJoint(Knees[i], Legs[i], FVector(0.f, 0.f, -22.f), FRotator(0.f, 0.f, 62.f * Right));
		Puppet->AddPart(Knees[i], TEXT("SM_SiltlingShin"), Right < 0.f);
	}
}

bool AGloamSiltling::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 240.f) { return false; }
	Out.Windup = Unhurried(GloamFoeKindsLocal::LungeWindup, GloamFoeKindsLocal::LungeLeast);
	Out.Strike = 0.28f;
	Out.Recover = 0.5f;
	Out.Cooldown = Dice.FRandRange(0.6f, 1.2f);     // it crouches longer than it did, so it rests less: as many lunges as before
	Out.TurnRate = 420.f;
	Out.bTrack = true;
	Out.bToken = true;
	return true;
}

void AGloamSiltling::WindupBegan(const FGloamFoeMove& Move) { Puppet->Play(EGloamPose::Windup, Move.Windup); }

void AGloamSiltling::StrikeBegan(const FGloamFoeMove& Move)
{
	LungeWay = FacingTo(AimPoint);
	bLanded = false;
	Puppet->Play(EGloamPose::Strike, Move.Strike + 0.15f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splash, Feet() + FVector(0.0, 0.0, 6.0), -LungeWay + FVector(0.0, 0.0, 0.6), 7, 200.f, 0.6f, 0.8f, FLinearColor(0.3f, 0.26f, 0.2f));
	}
}

void AGloamSiltling::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (bLanded) { return; }
	Glide(this, LungeWay * 860.f * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	AGloamCreature* Victim = Quarry();
	if (Victim && GapTo(Victim) < 24.f && (LungeWay | FacingTo(Victim->GetActorLocation())) > 0.2f && SeesPoint(Victim->GetActorLocation()))
	{
		bLanded = true;
		StrikeOne(Victim, MakeHit(1.f, EGloamElement::Force, 90.f));
	}
}

// ---------------------------------------------------------------- Brass Usher

AGloamBrassUsher::AGloamBrassUsher(const FObjectInitializer& Init) : Super(Init) { FarLimit = 150.f; }

void AGloamBrassUsher::BuildBody()
{
	if (TryDress(TEXT("SK_Usher"), EGloamStance::TwoHanded))
	{
		Figure->Hold(true, TEXT("SM_UsherMaul"));
		return;
	}
	Puppet->SetGait(EGloamGait::Walk, 150.f, Row.Speed);
	Puppet->Style.FootWeight = 0.4f;
	Puppet->Style.Loose = 0.55f;                // brass plates come apart
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 78.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_UsherBody"));
	for (const float Side : { -1.f, 1.f })
	{
		const FName Leg = Side < 0.f ? TEXT("LegL") : TEXT("LegR");
		const FName Knee = Side < 0.f ? TEXT("KneeL") : TEXT("KneeR");
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(0.f, 17.f * Side, 7.f), FRotator(11.f, 0.f, 0.f));
		Puppet->AddPart(Leg, TEXT("SM_UsherThigh"), Side < 0.f);
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -43.f), FRotator(-20.f, 0.f, 0.f));
		Puppet->AddPart(Knee, TEXT("SM_UsherShin"), Side < 0.f);
	}
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(3.f, 0.f, 78.f));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_UsherHead"));
	Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -45.f, 72.f));
	Puppet->AddPart(TEXT("ArmL"), TEXT("SM_UsherArm"), true);
	Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 45.f, 72.f));
	Puppet->AddPart(TEXT("ArmR"), TEXT("SM_UsherArm"));
	// The maul lies forward from the hand, so a raised arm lifts it over the head.
	Puppet->AddJoint(TEXT("Maul"), TEXT("ArmR"), FVector(38.f, 0.f, -74.f), FRotator(-82.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Maul"), TEXT("SM_UsherMaul"));
}

bool AGloamBrassUsher::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 260.f) { return false; }
	Out.Windup = Unhurried(GloamFoeKindsLocal::SlamWindup, GloamFoeKindsLocal::SlamLeast);
	Out.Strike = 0.3f;
	Out.Recover = 0.9f;
	Out.Cooldown = Dice.FRandRange(0.9f, 1.6f);
	Out.TurnRate = 240.f;
	Out.bToken = true;
	return true;
}

void AGloamBrassUsher::WindupBegan(const FGloamFoeMove& Move)
{
	const float Reach = FMath::Clamp(static_cast<float>(FVector::Dist2D(Feet(), AimPoint)), 70.f, 170.f);
	AimPoint = Feet() + FacingTo(AimPoint) * Reach;
	WarnCircle(AimPoint, GloamFoeKindsLocal::SlamRadius, Move.Windup);
	Perform(EGloamAct::Slam, Move, 0.6f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation()); }
}

void AGloamBrassUsher::StrikeBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Strike, Move.Strike + 0.2f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(AimPoint, GloamFoeKindsLocal::SlamRadius, 0.25f, EGloamElement::Force);
		Fx->Sparks(AimPoint, FVector::UpVector, 8, EGloamElement::Ember);
		Fx->Motes(EGloamMote::Dust, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 18, 260.f, 0.95f, 1.5f);
		Fx->Motes(EGloamMote::Chip, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 8, 330.f, 0.7f);
		Fx->Scar(AimPoint, GloamFoeKindsLocal::SlamRadius * 0.55f, EGloamElement::Force);
		Fx->Cue(EGloamCue::FoeStrike, AimPoint);
	}
	StrikeCircle(AimPoint, GloamFoeKindsLocal::SlamRadius, MakeHit(1.f, EGloamElement::Force, 420.f));
}

// ---------------------------------------------------------------- Wick Angler

AGloamWickAngler::AGloamWickAngler(const FObjectInitializer& Init) : Super(Init)
{
	NearLimit = 520.f;
	FarLimit = 780.f;
}

void AGloamWickAngler::BuildBody()
{
	Puppet->SetGait(EGloamGait::Float, 200.f, Row.Speed);
	Puppet->Style.LeanShare = 1.4f;
	Puppet->Style.FlapRate = 4.2f;
	Puppet->Style.FlapWidth = 24.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 82.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_AnglerBody"));
	// The lure hangs from a whip of bone and is always a moment late.
	Puppet->AddJoint(TEXT("FeelerLure"), TEXT("Body"), FVector(24.f, 0.f, 30.f));
	Puppet->AddPiece(TEXT("FeelerLure"), TEXT("SM_AnglerLure"), FTransform(FVector(28.f, 0.f, 16.f)));
	Puppet->AddSpring(TEXT("FeelerLure"), FVector(52.f, 0.f, 6.f), 70.f, 5.f, 6.f);
	for (const float Side : { -1.f, 1.f })
	{
		const FName Wing = Side < 0.f ? TEXT("WingL") : TEXT("WingR");
		Puppet->AddJoint(Wing, TEXT("Body"), FVector(-4.f, 29.f * Side, -4.f));
		Puppet->AddPiece(Wing, TEXT("SM_AnglerFin"), FTransform(FVector(0.f, 19.f * Side, 0.f)), Side < 0.f);
	}
	Puppet->AddJoint(TEXT("Tail"), TEXT("Body"), FVector(-46.f, 0.f, 4.f));
	Puppet->AddPiece(TEXT("Tail"), TEXT("SM_AnglerTail"), FTransform(FVector(-34.f, 0.f, 0.f)));
	Puppet->AddSpring(TEXT("Tail"), FVector(-60.f, 0.f, 0.f), 75.f, 6.f, 17.f);
}

bool AGloamWickAngler::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 1000.f) { return false; }
	Out.Windup = Unhurried(GloamFoeKindsLocal::SpitWindup, GloamFoeKindsLocal::SpitLeast);
	Out.Strike = 0.15f;
	Out.Recover = 0.5f;
	Out.Cooldown = Dice.FRandRange(1.5f, 2.3f);
	Out.TurnRate = 360.f;
	Out.bTrack = true;
	return true;
}

void AGloamWickAngler::WindupBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Sparks(Feet() + GetActorForwardVector() * 70.f + FVector(0.f, 0.f, 120.f), FVector::UpVector, 4, EGloamElement::Ember);
	}
}

void AGloamWickAngler::StrikeBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Cast, 0.35f);
	FGloamShotPlan Plan;
	Plan.Direction = FacingTo(AimPoint);
	Plan.From = Feet() + Plan.Direction * 60.f;
	Plan.Speed = 520.f;
	Plan.Radius = 18.f;
	Plan.Seconds = 3.f;
	Plan.Hit = MakeHit(1.f, EGloamElement::Ember);
	AGloamFoeShot::Throw(this, Plan);
}

// ---------------------------------------------------------------- Chime Tender

AGloamChimeTender::AGloamChimeTender(const FObjectInitializer& Init) : Super(Init)
{
	NearLimit = 760.f;                          // it always wants more room than the hero gives it
	FarLimit = 1050.f;
}

void AGloamChimeTender::BuildBody()
{
	if (TryDress(TEXT("SK_Chime"), EGloamStance::Unarmed))
	{
		Figure->Hold(true, TEXT("SM_ChimeBell"));
		return;
	}
	Puppet->SetGait(EGloamGait::Walk, 130.f, Row.Speed);
	Puppet->Style.Loose = 0.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 6.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_ChimeRobe"));
	Puppet->AddJoint(TEXT("Head"), TEXT("Body"), FVector(2.f, 0.f, 116.f));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_ChimeHead"));
	Puppet->AddJoint(TEXT("ArmL"), TEXT("Body"), FVector(0.f, -24.f, 104.f), FRotator(20.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("ArmL"), TEXT("SM_ChimeArm"), true);
	Puppet->AddJoint(TEXT("ArmR"), TEXT("Body"), FVector(0.f, 24.f, 104.f), FRotator(72.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("ArmR"), TEXT("SM_ChimeArm"));
	// The bell swings from the hand by its own weight.
	Puppet->AddJoint(TEXT("HangBell"), TEXT("ArmR"), FVector(0.f, 0.f, -62.f), FRotator(-72.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("HangBell"), TEXT("SM_ChimeBell"));
	Puppet->AddSpring(TEXT("HangBell"), FVector(0.f, 0.f, -50.f), 48.f, 2.6f, 3.f);
}

bool AGloamChimeTender::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	const bool bHeroClose = bClear && Distance < GloamFoeKindsLocal::ChimeHurtRadius;
	if (!bHeroClose && CheerNearby(GloamFoeKindsLocal::ChimeRadius, 0.f, 0.f, 0.f) == 0) { return false; }
	Out.Windup = Unhurried(GloamFoeKindsLocal::ChimeWindup, GloamFoeKindsLocal::ChimeLeast);
	Out.Strike = 0.2f;
	Out.Recover = 0.4f;
	Out.Cooldown = 4.55f;                       // six seconds from ring to ring
	return true;
}

const AGloamFoe* AGloamChimeTender::Neediest() const
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamFoe* Best = nullptr;
	float Least = UE_BIG_NUMBER;
	if (!Mode) { return nullptr; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Other = Entry.Get();
		if (!Other || Other == this || !Other->IsUp() || !Other->IsAwake() || Other->IsBuried() || Other->IsBoss() || GloamSides::AreEnemies(*this, *Other)) { continue; }
		const float Gap = static_cast<float>(FVector::Dist2D(GetActorLocation(), Other->GetActorLocation()));
		// Between two who are hurt alike she goes to the nearer one.
		const float Score = Other->GetHealth() / FMath::Max(Other->GetMaxHealth(), 1.f) + Gap / GloamFoeKindsLocal::ChimeLooks;
		if (Gap < GloamFoeKindsLocal::ChimeLooks && Score < Least) { Least = Score; Best = Other; }
	}
	return Best;
}

// Between two rings she never just stands there: she goes where her bell reaches whoever needs it most, and paces behind them.
bool AGloamChimeTender::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	using namespace GloamFoeKindsLocal;
	const bool bAtWar = GetDuty() == EGloamDuty::War;
	if (!Target || !bClear || Distance > FarLimit) { return false; }        // walks up as everybody does
	const FVector Enemy = Target->GetActorLocation();
	Out.bFaceTravel = false;
	if (Distance < NearLimit)
	{
		// Away from the hero as every shy one. In a war nobody waits in a corner: round it, and out of it.
		if (!bAtWar) { return false; }
		Out.Way = GloamFoeTools::RoundAt(*this, Enemy, Distance, NearLimit + 100.f, RoundWay);
		return true;
	}
	const FVector Here = GetActorLocation();
	const FVector Away = (Here - Enemy).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	if (const AGloamFoe* Friend = Neediest())
	{
		const FVector Over = Friend->GetActorLocation() - Here;
		if (Over.SizeSquared2D() > FMath::Square(ChimeKeeps))
		{
			FVector Way = Over.GetSafeNormal2D();
			const double In = Way | Away;
			if (Distance < NearLimit + 120.f && In < 0.0) { Way = (Way - Away * In).GetSafeNormal2D(); }          // round the enemy, not into him
			const AGloamGameMode* Mode = AGloamGameMode::Get(this);
			if (!Way.IsNearlyZero() && (!Mode || Mode->IsWalkable(Here + Way * 130.0)))
			{
				Out.Way = Way;
				Out.Pace = 0.85f;
				return true;
			}
			RoundWay = (Over | FVector(-Away.Y, Away.X, 0.0)) >= 0.0 ? 1.f : -1.f;
		}
	}
	Out.Way = GloamFoeTools::RoundAt(*this, Enemy, Distance, FMath::Clamp(Distance, NearLimit + 60.f, FMath::Max(FarLimit - 60.f, NearLimit + 60.f)), RoundWay);
	Out.Pace = bAtWar ? 0.5f : 0.35f;
	return true;
}

void AGloamChimeTender::WindupBegan(const FGloamFoeMove& Move)
{
	Perform(EGloamAct::CastUp, Move, 0.5f);
	WarnCircle(Feet(), GloamFoeKindsLocal::ChimeHurtRadius, Move.Windup);     // the ring mends far around, but only this much of it hurts
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.3f); }
}

void AGloamChimeTender::StrikeBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Strike, 0.4f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet(), GloamFoeKindsLocal::ChimeRadius, 0.6f, EGloamElement::Force);
		Fx->Cue(EGloamCue::Bell, GetActorLocation());
	}
	CheerNearby(GloamFoeKindsLocal::ChimeRadius, 0.12f, 0.25f, 4.f);
	StrikeCircle(Feet(), GloamFoeKindsLocal::ChimeHurtRadius, MakeHit(1.f, EGloamElement::Force, 260.f));
}

// ---------------------------------------------------------------- Swellcap

AGloamSwellcap::AGloamSwellcap(const FObjectInitializer& Init) : Super(Init) { FarLimit = 90.f; }

void AGloamSwellcap::BuildBody()
{
	Puppet->SetGait(EGloamGait::Hop, 170.f, Row.Speed);
	Puppet->Style.Breath = 2.2f;                // it is mostly air
	Puppet->Style.Loose = 0.3f;
	Puppet->AddJoint(TEXT("LegL"), NAME_None, FVector(2.f, -14.f, 17.f));
	Puppet->AddPart(TEXT("LegL"), TEXT("SM_SwellcapFoot"), true);
	Puppet->AddJoint(TEXT("LegR"), NAME_None, FVector(2.f, 14.f, 17.f));
	Puppet->AddPart(TEXT("LegR"), TEXT("SM_SwellcapFoot"));
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 12.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_SwellcapStem"));
	// The cap is heavy and soft: it nods after every hop.
	Puppet->AddJoint(TEXT("HangCap"), TEXT("Body"), FVector(0.f, 0.f, 42.f));
	Puppet->AddPart(TEXT("HangCap"), TEXT("SM_SwellcapCap"));
	Puppet->AddSpring(TEXT("HangCap"), FVector(0.f, 0.f, 46.f), 110.f, 5.f, 3.f);
}

bool AGloamSwellcap::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > 150.f) { return false; }
	Out.Windup = Unhurried(GloamFoeKindsLocal::SwellWindup, GloamFoeKindsLocal::SwellLeast);
	Out.Strike = 0.1f;
	Out.Recover = 0.5f;
	Out.Cooldown = 0.5f;
	return true;
}

void AGloamSwellcap::WindupBegan(const FGloamFoeMove& Move)
{
	AimPoint = Feet();
	SwellSeconds = Move.Windup;
	WarnCircle(AimPoint, GloamFoeKindsLocal::BurstRadius, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.15f); }
}

void AGloamSwellcap::MoveEnded(const FGloamFoeMove& Move, bool bCut) { SwellSeconds = 0.f; }

void AGloamSwellcap::AwakeTick(float DeltaTime)
{
	const float Before = Swell;
	Swell = SwellSeconds > 0.f ? FMath::Min(Swell + DeltaTime / SwellSeconds, 1.f) : FMath::Max(Swell - DeltaTime * 3.f, 0.f);
	if (Swell == Before) { return; }
	if (USceneComponent* Trunk = Puppet->FindJoint(TEXT("Body")))
	{
		const float Shake = FMath::Sin(Swell * 40.f) * 0.05f * Swell;
		Trunk->SetRelativeScale3D(FVector(1.f + 0.6f * Swell + Shake, 1.f + 0.6f * Swell - Shake, 1.f + 0.25f * Swell));
	}
}

void AGloamSwellcap::StrikeBegan(const FGloamFoeMove& Move)
{
	const FVector At = Feet();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(At + FVector(0.f, 0.f, 50.f), GloamFoeKindsLocal::BurstRadius, EGloamElement::Brine, 1.f);
		Fx->Cue(EGloamCue::FoeStrike, At, 0.8f);
	}
	StrikeCircle(At, GloamFoeKindsLocal::BurstRadius, MakeHit(1.f, EGloamElement::Brine, 380.f));

	// Fall first, so the second blow cannot find this foe again.
	FGloamHit Half = MakeHit(0.5f, EGloamElement::Brine, 260.f);
	Half.Origin = At;
	Fall(this);
	const TArray<AGloamCreature*> Struck = HitCircle(GetWorld(), At, GloamFoeKindsLocal::BurstRadius, Half, EGloamTeam::Foe, this);
	for (AGloamCreature* Creature : Struck)
	{
		const AGloamFoe* Other = Cast<AGloamFoe>(Creature);
		if (!Other || !Other->IsBoss() || !Other->IsUp()) { continue; }
		FGloamHit Extra;
		Extra.Amount = Other->GetMaxHealth() * GloamFoeKindsLocal::BossBurstShare;
		Extra.Element = EGloamElement::Brine;
		Extra.Origin = At;
		Creature->TakeHit(Extra, this);
	}
}

// ---------------------------------------------------------------- Glass Heron

AGloamGlassHeron::AGloamGlassHeron(const FObjectInitializer& Init) : Super(Init)
{
	NearLimit = 480.f;
	FarLimit = 1000.f;
}

void AGloamGlassHeron::BuildBody()
{
	Puppet->SetGait(EGloamGait::Walk, 190.f, Row.Speed);
	Puppet->Style.StepHeight = 24.f;            // wading birds lift their feet high
	Puppet->Style.FootWeight = 0.2f;
	Puppet->Style.Loose = 0.5f;
	Puppet->Style.HeadYaw = 45.f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 124.f));
	Puppet->AddPart(TEXT("Body"), TEXT("SM_HeronBody"));
	for (const float Side : { -1.f, 1.f })
	{
		const FName Leg = Side < 0.f ? TEXT("LegL") : TEXT("LegR");
		const FName Knee = Side < 0.f ? TEXT("KneeL") : TEXT("KneeR");
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(-4.f, 13.f * Side, -19.f), FRotator(-15.f, 0.f, 0.f));
		Puppet->AddPart(Leg, TEXT("SM_HeronThigh"), Side < 0.f);
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -52.f), FRotator(29.f, 0.f, 0.f));      // it bends backwards
		Puppet->AddPart(Knee, TEXT("SM_HeronShin"), Side < 0.f);
		const FName Wing = Side < 0.f ? TEXT("FinL") : TEXT("FinR");
		Puppet->AddJoint(Wing, TEXT("Body"), FVector(18.f, 27.f * Side, 10.f));
		Puppet->AddPiece(Wing, TEXT("SM_HeronWing"), FTransform(FVector(-26.f, 2.f * Side, -6.f)), Side < 0.f);
		Puppet->AddSpring(Wing, FVector(-50.f, 0.f, -8.f), 130.f, 8.f, 2.f);
	}
	Puppet->AddJoint(TEXT("FinNeck"), TEXT("Body"), FVector(34.f, 0.f, 10.f), FRotator(-16.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("FinNeck"), TEXT("SM_HeronNeck"));
	Puppet->AddSpring(TEXT("FinNeck"), FVector(0.f, 0.f, 82.f), 220.f, 17.f, 1.f);
	Puppet->AddJoint(TEXT("Head"), TEXT("FinNeck"), FVector(14.f, 0.f, 82.f), FRotator(12.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Head"), TEXT("SM_HeronHead"));
}

bool AGloamGlassHeron::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	if (!bClear || Distance > GloamFoeKindsLocal::BeamReach - 100.f) { return false; }
	const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
	Out.Windup = GloamFoeKindsLocal::BeamWindup + (Life ? GloamErrands::HeronWait(Life->Data()) : 0.f);
	Out.Strike = 0.35f;
	Out.Recover = 0.7f;
	Out.Cooldown = Dice.FRandRange(2.2f, 3.2f);
	Out.TurnRate = 540.f;
	return true;
}

void AGloamGlassHeron::WindupBegan(const FGloamFoeMove& Move)
{
	const FVector Way = FacingTo(AimPoint);
	BeamFrom = Feet() + Way * 40.f;
	BeamTo = StopAtWall(BeamFrom, Way, GloamFoeKindsLocal::BeamReach);
	AimPoint = BeamTo;
	WarnLine(BeamFrom, BeamTo, GloamFoeKindsLocal::BeamHalfWidth * 2.f, Move.Windup);
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.2f); }
}

void AGloamGlassHeron::StrikeBegan(const FGloamFoeMove& Move)
{
	Puppet->Play(EGloamPose::Strike, Move.Strike);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Up(0.f, 0.f, 70.f);
		Fx->Beam(BeamFrom + Up, BeamTo + Up, GloamFoeKindsLocal::BeamHalfWidth, 0.3f, EGloamElement::Volt);
		Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.25f);
	}
	StrikeLine(BeamFrom, BeamTo, GloamFoeKindsLocal::BeamHalfWidth, MakeHit(1.f, EGloamElement::Volt));
	if (UGloamErrands* Errands = UGloamErrands::Get(this)) { Errands->HeronShot(*this); }        // one that has shot is of no use to Pell
}
