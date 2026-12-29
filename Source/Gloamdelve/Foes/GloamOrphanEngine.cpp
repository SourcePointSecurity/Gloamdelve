#include "GloamOrphanEngine.h"

#include "GloamBrain.h"
#include "GloamStrikeTravel.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace GloamOrphanEngineLocal
{
	using GloamFoeTools::Seated;
	enum EMove : int32 { Vents = 1, Coal, Stomp, Shunt };

	constexpr float LegYaw[4] = { -42.f, 42.f, 138.f, -138.f };
	constexpr float LegShare = 0.13f;           // of its health, before one breaks
	constexpr float LegStun = 2.5f;
	constexpr float CoreHurt = 1.45f;           // blows count this much more once it lies open
	constexpr float Paces[5] = { 0.f, 0.35f, 0.6f, 0.8f, 1.f };    // by the number of legs
	constexpr float Sags[5] = { 98.f, 74.f, 40.f, 16.f, 0.f };
	constexpr float BodyRadius = 170.f;         // GloamTables: its radius

	constexpr float LaneHalf = 70.f;
	constexpr float LaneLength = 1050.f;
	constexpr float LaneWarning = 1.1f;
	constexpr float LaneBlows = 1.1f;
	constexpr float LaneSecond = 1.5f;          // the second set begins to warn this much later
	constexpr int32 LumpsMost = 7;
	constexpr float LumpRadius = 150.f;
	constexpr float LumpFuse = 1.05f;
	constexpr float StompRadius = 215.f;
	constexpr float StompAhead = 190.f;
	constexpr float StompWarning = 0.97f;
	constexpr float ShuntWarning = 1.2f;
	constexpr float ShuntSpeed = 900.f;
	constexpr float ShuntFar = 760.f;

	using namespace GloamFair;
	static_assert(Leaves(OutOfLine(LaneHalf), LaneWarning), "Steam: 91 of 450");
	// Six lanes at most, 60 degrees apart. Beside the boiler their middles are 202 apart, so half of that is free ground.
	static_assert((BodyRadius + HeroRadius) * 0.5f > OutOfLine(LaneHalf), "Steam: between two lanes there is always a place");
	static_assert(LaneSecond >= LaneWarning, "Steam: the second set is marked only when the first has begun to blow, 1.1 s before it blows itself");
	static_assert(Leaves(OutOfCircle(LumpRadius), LumpFuse), "Coal: 160 of 425");
	static_assert(StompWarning >= Needs(OutOfCircle(StompRadius)), "Stomp: half a second to see it, then 225 to walk: 0.95, under every trait");
	static_assert(ShuntWarning >= Needs(OutOfRush(BodyRadius, 6.f)), "Shunt: 208 to walk: 0.92, under every trait");

	const FVector ThighSeat(3.1, 0.0, 11.7);
	const FVector ShinSeat(0.0, 0.0, 9.8);
}

AGloamOrphanEngine::AGloamOrphanEngine(const FObjectInitializer& Init) : Super(Init) { FarLimit = 420.f; }

void AGloamOrphanEngine::BuildBody()
{
	using namespace GloamOrphanEngineLocal;
	FullSpeed = Row.Speed;
	Puppet->SetGait(EGloamGait::Walk, 270.f, Row.Speed);
	Puppet->Style.StepHeight = 44.f;
	Puppet->Style.FootWeight = 1.f;
	Puppet->Style.LeanShare = 0.4f;
	Puppet->Style.Breath = 1.4f;
	Puppet->Style.Bend = 0.6f;
	Puppet->Style.Twist = 0.3f;
	Puppet->Style.Loose = 0.8f;
	Puppet->AddJoint(TEXT("Body"), NAME_None, FVector(0.f, 0.f, 216.f));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_EngineBoiler"), Seated(FVector::ZeroVector, FVector(-0.8f, 0.f, 9.f)));
	Puppet->AddPiece(TEXT("Body"), TEXT("SM_EngineStack"), Seated(FVector(-66.f, 0.f, 84.f), FVector(0.f, 0.7f, -0.5f)));
	Puppet->AddJoint(TEXT("Core"), TEXT("Body"), FVector(84.f, 0.f, 0.f));
	Puppet->AddPart(TEXT("Core"), TEXT("SM_EngineCore"));
	Puppet->AddJoint(TEXT("Door"), TEXT("Body"), FVector(120.f, -66.f, 0.f));
	Puppet->AddPiece(TEXT("Door"), TEXT("SM_EngineDoor"), Seated(FVector(0.f, 66.f, 0.f), FVector(9.8f, -2.9f, 0.f)));
	for (int32 i = 0; i < 4; ++i)
	{
		const FName Leg(*FString::Printf(TEXT("Leg%d"), i + 1));
		const FName Knee(*FString::Printf(TEXT("Knee%d"), i + 1));
		const FVector Out = GloamFoeTools::Way(LegYaw[i]);
		Puppet->AddJoint(Leg, TEXT("Body"), FVector(Out.X > 0.0 ? 76.0 : -76.0, Out.Y > 0.0 ? 78.0 : -78.0, -36.0), FRotator(60.f, LegYaw[i], 0.f));
		Puppet->AddPiece(Leg, TEXT("SM_EngineThigh"), Seated(FVector::ZeroVector, ThighSeat));
		Puppet->AddJoint(Knee, Leg, FVector(0.f, 0.f, -112.f), FRotator(-67.f, 0.f, 0.f));
		Puppet->AddPiece(Knee, TEXT("SM_EngineShin"), Seated(FVector::ZeroVector, ShinSeat));
	}
	Lumps.SetNum(LumpsMost);
	for (int32 i = 0; i < LumpsMost; ++i)
	{
		UStaticMeshComponent* Part = MakeLoose(TEXT("SM_EngineCoal"));
		Part->SetVisibility(false);
		CoalParts.Add(Part);
	}
}

int32 AGloamOrphanEngine::LegsLeft() const
{
	int32 Count = 0;
	for (const bool bGone : bLegGone) { Count += bGone ? 0 : 1; }
	return Count;
}

int32 AGloamOrphanEngine::VentCount() const { return 4 + FMath::Clamp(GetStage(), 0, 2); }

float AGloamOrphanEngine::TurnSpeed() const { return 25.f + 20.f * LegsLeft(); }

// A blow counts for the whole engine and also for the leg that stands nearest to where it came from.
float AGloamOrphanEngine::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	using namespace GloamOrphanEngineLocal;
	const float Amount = Super::FilterHit(Hit, Causer);
	if (Amount <= 0.f) { return Amount; }
	if (bOpen) { return Amount * CoreHurt; }
	const FVector From = GetActorTransform().InverseTransformVectorNoScale(Hit.Origin - Feet());
	const FVector Bearing = From.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	int32 Best = INDEX_NONE;
	double Nearest = -2.0;
	for (int32 i = 0; i < 4; ++i)
	{
		if (bLegGone[i]) { continue; }
		const double Near = Bearing | GloamFoeTools::Way(LegYaw[i]);
		if (Near > Nearest)
		{
			Nearest = Near;
			Best = i;
		}
	}
	if (Best != INDEX_NONE) { LegHurt[Best] += Amount; }    // whether it breaks is looked at in AwakeTick, outside of the blow
	return Amount;
}

void AGloamOrphanEngine::LayDown(FName MeshName, const FVector& At, float Yaw)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Place = Mode ? Mode->ClampToFloor(Feet(), At) : At;
	UStaticMeshComponent* Piece = MakeLoose(MeshName);
	Piece->SetWorldLocationAndRotation(FVector(Place.X, Place.Y, 30.0), FRotator(84.f, Yaw, 0.f));
}

void AGloamOrphanEngine::BreakLeg(int32 Index)
{
	using namespace GloamOrphanEngineLocal;
	bLegGone[Index] = true;
	const FName Leg(*FString::Printf(TEXT("Leg%d"), Index + 1));
	Puppet->LoseLeg(Index + 1);
	Puppet->AddPiece(Leg, TEXT("SM_EngineStump"), Seated(FVector::ZeroVector, FVector(0.0, 0.0, 11.7)));
	const FVector Out = GetActorTransform().TransformVectorNoScale(GloamFoeTools::Way(LegYaw[Index]));
	const float Yaw = static_cast<float>(Out.Rotation().Yaw);
	LayDown(TEXT("SM_EngineThigh"), Feet() + Out * 250.0, Yaw + 35.f);
	LayDown(TEXT("SM_EngineShin"), Feet() + Out * 330.0, Yaw - 50.f);

	const int32 Left = LegsLeft();
	Row.Speed = FullSpeed * Paces[Left];
	Puppet->SetSag(Sags[Left]);
	// It leans to where it is no longer held.
	FVector Lean = FVector::ZeroVector;
	for (int32 i = 0; i < 4; ++i)
	{
		if (bLegGone[i]) { Lean += GloamFoeTools::Way(LegYaw[i]); }
	}
	const float Far = Left == 0 ? 0.f : 7.f;
	Puppet->SetTurn(FRotator(static_cast<float>(-Lean.X) * Far, 0.f, static_cast<float>(Lean.Y) * Far));

	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = Feet() + Out * 170.0 + FVector(0.0, 0.0, 120.0);
		Fx->Motes(EGloamMote::Spark, At, Out + FVector::UpVector, 40, 520.f, 0.7f, 1.4f);
		Fx->Motes(EGloamMote::Steam, At, FVector::UpVector, 24, 260.f, 0.9f, 2.4f);
		Fx->Motes(EGloamMote::Chip, At, Out, 20, 460.f, 0.8f, 1.6f, FLinearColor(0.5f, 0.32f, 0.16f));
		Fx->Scar(Feet() + Out * 250.0, 150.f, EGloamElement::Force);
		Fx->Cue(EGloamCue::ChandelierFall, At, 1.15f);
	}
	if (AGloamWizard* Hero = GetHeroUp()) { Hero->Shake(0.6f); }
	ClearAir();
	Stagger(LegStun, true);
	if (Left > 0) { return; }

	// It sits down, and the door it was built behind falls open.
	bOpen = true;
	Stagger(LegStun + 1.5f, true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::DoorGrind, GetActorLocation(), 0.7f);
		Fx->Burst(GetActorLocation(), 320.f, EGloamElement::Ember, 1.2f);
	}
}

bool AGloamOrphanEngine::PickOwn(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamOrphanEngineLocal;
	if (Distance > 2200.f) { return false; }
	const int32 Legs = LegsLeft();
	TArray<int32> Options;
	Options.Add(Vents);
	Options.Add(Coal);
	if (Legs > 0 && bClear && Distance < 430.f) { Options.Add(Stomp); }
	if (Legs >= 3 && bClear && Distance > 340.f && Distance < 950.f) { Options.Add(Shunt); }

	OfferNew(Options, Distance, bClear);
	Out.Id = ChooseMove(Options);
	if (PickNew(Out)) { return true; }
	Out.Cooldown = 1.2f - 0.15f * GetStage();
	switch (Out.Id)
	{
	case Vents:
		Out.Windup = 0.5f;
		Out.Strike = LaneWarning + LaneBlows + (GetStage() >= 1 || bOpen ? LaneSecond : 0.f);
		Out.Recover = 0.6f;
		return true;
	case Coal:
		Out.Windup = 0.6f;
		Out.Strike = 1.2f;
		Out.Recover = 0.8f;
		return true;
	case Stomp:
		Out.Windup = Unhurried(StompWarning, Needs(OutOfCircle(StompRadius)));
		Out.Strike = 0.35f;
		Out.Recover = 0.8f;
		return true;
	case Shunt:
		Out.Windup = Unhurried(ShuntWarning, Needs(OutOfRush(BodyRadius, 6.f)));
		Out.Strike = ShuntFar / ShuntSpeed + 0.1f;
		Out.Recover = 1.2f;
		return true;
	default:
		return false;
	}
}

void AGloamOrphanEngine::WindupBegan(const FGloamFoeMove& Move)
{
	if (WindupNew(Move)) { return; }
	using namespace GloamOrphanEngineLocal;
	Puppet->Play(EGloamPose::Windup, Move.Windup);
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Ahead = FacingTo(AimPoint);
	switch (Move.Id)
	{
	case Vents:
		if (Fx) { Fx->Cue(EGloamCue::CoilHum, GetActorLocation(), 0.6f); }
		break;
	case Coal:
		if (Fx)
		{
			Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.55f);
			Fx->Motes(EGloamMote::Coal, GetActorLocation() + FVector(0.0, 0.0, 190.0), FVector::UpVector, 10, 260.f, 0.4f, 1.2f);
		}
		break;
	case Stomp:
		AimPoint = Feet() + Ahead * StompAhead;
		WarnCircle(AimPoint, StompRadius, Move.Windup);
		if (Fx) { Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.6f); }
		break;
	case Shunt:
	{
		ShuntWay = Ahead;
		const FVector End = StopAtWall(Feet(), ShuntWay, ShuntFar + BodyRadius);
		ShuntLength = FMath::Clamp(static_cast<float>(FVector::Dist2D(Feet(), End)) - BodyRadius, 60.f, ShuntFar);
		WarnLine(Feet(), Feet() + ShuntWay * (ShuntLength + BodyRadius), BodyRadius * 2.f, Move.Windup);
		if (Fx)
		{
			Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 0.5f);
			Fx->Motes(EGloamMote::Steam, GetActorLocation() - ShuntWay * 140.0, -ShuntWay, 20, 420.f, 0.4f, 2.f);
		}
		break;
	}
	default:
		break;
	}
}

// Lanes on all sides at even angles, one of them over the hero: the way out is always the same short step sideways.
void AGloamOrphanEngine::AddVents(float Turn, int32 Count, float Delay)
{
	using namespace GloamOrphanEngineLocal;
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector Along = GloamFoeTools::Way(Turn + i * 360.f / Count);
		FGloamFuse Lane;
		Lane.bLane = true;
		Lane.At = Feet() + Along * 60.0;
		Lane.To = StopAtWall(Feet(), Along, LaneLength);
		Lane.Radius = LaneHalf;
		Lane.Delay = Delay;
		Lane.Fuse = LaneWarning;
		Lane.Tag = Vents;
		Lane.bQuiet = i > 0;
		Fuses.Add(Lane);
	}
}

void AGloamOrphanEngine::ThrowCoal()
{
	using namespace GloamOrphanEngineLocal;
	const AGloamWizard* Hero = GetHeroUp();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FVector Middle = Hero ? FeetOf(Hero) : AimPoint;
	const int32 Count = FMath::Min(5 + GetStage(), LumpsMost);
	const float Turn = Dice.FRandRange(0.f, 360.f);
	const USceneComponent* Body = Puppet->FindJoint(TEXT("Body"));
	const FVector Mouth = Body ? Body->GetComponentTransform().TransformPosition(FVector(-66.0, 0.0, 190.0)) : GetActorLocation() + FVector(0.0, 0.0, 180.0);
	for (int32 i = 0; i < Count; ++i)
	{
		// One at the hero, the rest in a ring round that place, with room between them.
		FVector At = i == 0 ? Middle : Middle + GloamFoeTools::Way(Turn + i * 360.f / (Count - 1)) * Dice.FRandRange(390.f, 620.f);
		if (Mode) { At = Mode->ClampToFloor(Middle, At); }
		if (i > 0 && FVector::DistSquared2D(At, Middle) < FMath::Square(330.0)) { continue; }     // a wall there: it would close the way out
		FGloamFuse Lump;
		Lump.At = FVector(At.X, At.Y, 0.0);
		Lump.Radius = LumpRadius;
		Lump.Delay = i * 0.09f;
		Lump.Fuse = LumpFuse;
		Lump.Share = 0.85f;
		Lump.PatchSeconds = 2.6f;
		Lump.Tag = Coal;
		Lump.bQuiet = i > 0;
		Fuses.Add(Lump);
		if (!Lumps.IsValidIndex(i)) { continue; }
		FLump& Air = Lumps[i];
		Air.From = Mouth;
		Air.To = Lump.At;
		Air.Wait = Lump.Delay;
		Air.Time = 0.f;
		Air.Seconds = LumpFuse;
		Air.bFlying = true;
	}
}

void AGloamOrphanEngine::StrikeBegan(const FGloamFoeMove& Move)
{
	if (StrikeNew(Move)) { return; }
	using namespace GloamOrphanEngineLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	switch (Move.Id)
	{
	case Vents:
	{
		const AGloamWizard* Hero = GetHeroUp();
		const float ToHero = static_cast<float>(FacingTo(Hero ? FeetOf(Hero) : AimPoint).Rotation().Yaw);
		const int32 Count = VentCount();
		AddVents(ToHero, Count, 0.f);
		if (GetStage() >= 1 || bOpen) { AddVents(ToHero + 180.f / Count, Count, LaneSecond); }
		break;
	}
	case Coal:
		Puppet->Play(EGloamPose::Cast, 0.7f);
		ThrowCoal();
		if (Fx)
		{
			Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 0.55f);
			Fx->Motes(EGloamMote::Smoke, GetActorLocation() + FVector(0.0, 0.0, 200.0), FVector::UpVector, 16, 300.f, 0.4f, 2.4f, FLinearColor(0.1f, 0.1f, 0.1f));
		}
		break;
	case Stomp:
		Puppet->Play(EGloamPose::Strike, 0.5f);
		StrikeCircle(AimPoint, StompRadius, MakeHit(1.1f, EGloamElement::Force, 460.f), false);
		if (Fx)
		{
			Fx->Ring(AimPoint, StompRadius, 0.25f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Dust, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 26, 330.f, 0.95f, 1.9f);
			Fx->Motes(EGloamMote::Chip, AimPoint + FVector(0.0, 0.0, 8.0), FVector::UpVector, 14, 400.f, 0.8f, 1.4f);
			Fx->Scar(AimPoint, StompRadius * 0.6f, EGloamElement::Force);
			Fx->Cue(EGloamCue::EngineStomp, AimPoint, 0.8f);
		}
		if (AGloamWizard* Hero = GetHeroUp()) { Hero->Shake(0.35f); }
		break;
	case Shunt:
		bLanded = false;
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		if (Fx) { Fx->Cue(EGloamCue::ChargeRush, GetActorLocation(), 0.5f); }
		break;
	default:
		break;
	}
}

void AGloamOrphanEngine::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	if (StrikeTickNew(Move, Elapsed, DeltaTime)) { return; }
	using namespace GloamOrphanEngineLocal;
	if (Move.Id != Shunt) { return; }
	const float Whole = FMath::Max(Move.Strike, 0.1f);
	const float Speed = ShuntLength / Whole;
	float Budget = GloamStrikeTravel::FrameTime(Elapsed, DeltaTime, Move.Strike);
	AGloamWizard* Hero = GetHeroUp();
	bool bFree = true;
	while (Budget > 0.f && bFree)
	{
		bFree = Glide(this, ShuntWay * Speed * GloamStrikeTravel::TakeStep(Budget, Speed), false);
		if (!bLanded && Hero && GapTo(Hero) < 6.f)
		{
			bLanded = true;
			StrikeOne(Hero, MakeHit(1.2f, EGloamElement::Force, 700.f));
			const AGloamBrain* Mind = GetBrain();
			if (!IsUp() || (Mind && Mind->GetMind() != EGloamMind::Strike)) { return; }
		}
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && FMath::Fmod(Elapsed, 0.08f) < DeltaTime)
	{
		Fx->Motes(EGloamMote::Steam, GetActorLocation() - ShuntWay * 150.0, FVector::UpVector - ShuntWay, 7, 260.f, 0.7f, 2.2f);
		Fx->Motes(EGloamMote::Spark, Feet() + FVector(0.0, 0.0, 10.0), FVector::UpVector - ShuntWay, 7, 380.f, 0.6f);
	}
	if (bFree) { return; }
	if (Fx) { Fx->Cue(EGloamCue::EngineStomp, GetActorLocation(), 0.6f); }
	if (AGloamBrain* Brain = GetBrain()) { Brain->EndStrike(); }
}

void AGloamOrphanEngine::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	EndNew(Move, bCut);
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	if (bCut) { ClearAir(); }
}

// Everything that hangs in the air or is still marked goes.
void AGloamOrphanEngine::ClearAir()
{
	ClearFuses();
	Lanes.Reset();
	for (int32 i = 0; i < Lumps.Num(); ++i)
	{
		Lumps[i].bFlying = false;
		if (CoalParts.IsValidIndex(i) && CoalParts[i]) { CoalParts[i]->SetVisibility(false); }
	}
}

void AGloamOrphanEngine::FuseLanded(const FGloamFuse& Fuse)
{
	using namespace GloamOrphanEngineLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fuse.bLane)
	{
		FLane& Lane = Lanes.AddDefaulted_GetRef();
		Lane.From = Fuse.At;
		Lane.To = Fuse.To;
		Lane.Left = LaneBlows;
		LanePuff = 0.f;
		if (Fx && !Fuse.bQuiet) { Fx->Cue(EGloamCue::HazardHit, GetActorLocation(), 0.7f); }
		return;
	}
	if (Fx)
	{
		Fx->Burst(Fuse.At + FVector(0.0, 0.0, 30.0), Fuse.Radius, EGloamElement::Ember, 0.8f);
		Fx->Motes(EGloamMote::Coal, Fuse.At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 9, 380.f, 0.9f, 1.2f);
		Fx->Scar(Fuse.At, Fuse.Radius * 0.55f, EGloamElement::Ember);
		if (!Fuse.bQuiet) { Fx->Cue(EGloamCue::FoeStrike, Fuse.At, 0.9f); }
	}
	StrikeCircle(Fuse.At, Fuse.Radius, MakeHit(Fuse.Share, EGloamElement::Ember, 240.f), false);
	AGloamFoePatch::Lay(this, Fuse.At, 75.f, Fuse.PatchSeconds, MakeHit(0.2f, EGloamElement::Ember));
}

void AGloamOrphanEngine::TickLanes(float DeltaTime)
{
	using namespace GloamOrphanEngineLocal;
	LaneRest = FMath::Max(LaneRest - DeltaTime, 0.f);
	if (Lanes.Num() == 0) { return; }
	LanePuff -= DeltaTime;
	const bool bPuff = LanePuff <= 0.f;
	if (bPuff) { LanePuff = 0.09f; }
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Up(0.0, 0.0, 50.0);
	for (int32 i = Lanes.Num() - 1; i >= 0; --i)
	{
		FLane& Lane = Lanes[i];
		Lane.Left -= DeltaTime;
		if (Lane.Left <= 0.f)
		{
			Lanes.RemoveAt(i);
			continue;
		}
		if (bPuff && Fx)
		{
			const FVector Along = (Lane.To - Lane.From).GetSafeNormal2D();
			for (const float T : { 0.12f, 0.4f, 0.68f, 0.92f }) { Fx->Motes(EGloamMote::Steam, FMath::Lerp(Lane.From, Lane.To, T) + Up, Along, 2, 520.f, 0.22f, 2.6f); }
		}
	}
	if (LaneRest > 0.f || !bPuff) { return; }
	const FGloamHit Hit = MakeHit(0.7f, EGloamElement::Ember, 90.f);
	for (int32 i = 0; i < Lanes.Num(); ++i)     // by index: a blow can end the fight and clear them
	{
		const FLane Lane = Lanes[i];
		if (StrikeLine(Lane.From, Lane.To, LaneHalf, Hit) <= 0.f) { continue; }
		LaneRest = 0.6f;
		return;
	}
}

void AGloamOrphanEngine::TickCoal(float DeltaTime)
{
	for (int32 i = 0; i < Lumps.Num(); ++i)
	{
		FLump& Air = Lumps[i];
		UStaticMeshComponent* Part = CoalParts.IsValidIndex(i) ? CoalParts[i].Get() : nullptr;
		if (!Air.bFlying || !Part) { continue; }
		if (Air.Wait > 0.f)
		{
			Air.Wait -= DeltaTime;
			continue;
		}
		Air.Time += DeltaTime;
		const float T = Air.Time / FMath::Max(Air.Seconds, 0.1f);
		if (T >= 1.f)
		{
			Air.bFlying = false;
			Part->SetVisibility(false);
			continue;
		}
		const FVector At = FMath::Lerp(Air.From, Air.To, T) + FVector(0.0, 0.0, FMath::Sin(T * UE_PI) * 330.f);
		Part->SetWorldLocationAndRotation(At, FRotator(T * 640.f, i * 50.f, T * 410.f));
		if (!Part->IsVisible()) { Part->SetVisibility(true); }
	}
}

void AGloamOrphanEngine::ShapeBody(float DeltaTime)
{
	DoorOpen = FMath::FInterpTo(DoorOpen, bOpen ? 1.f : 0.f, DeltaTime, 3.5f);
	if (USceneComponent* Door = Puppet->FindJoint(TEXT("Door"))) { Door->SetRelativeRotation(FRotator(0.f, -112.f * DoorOpen, 0.f)); }
	if (USceneComponent* Core = Puppet->FindJoint(TEXT("Core")))
	{
		const float Beat = bOpen ? 1.f + 0.07f * static_cast<float>(FMath::Sin(GetWorld()->GetTimeSeconds() * 7.0)) : 0.9f;
		Core->SetRelativeScale3D(FVector(Beat));
		Core->SetRelativeLocation(FVector(84.f + 26.f * DoorOpen, 0.f, 0.f));
	}
	StackPuff -= DeltaTime;
	if (StackPuff > 0.f) { return; }
	StackPuff = 0.34f - 0.06f * GetStage();
	const USceneComponent* Body = Puppet->FindJoint(TEXT("Body"));
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx || !Body) { return; }
	const FTransform& Frame = Body->GetComponentTransform();
	Fx->Motes(EGloamMote::Smoke, Frame.TransformPosition(FVector(-66.0, 0.0, 195.0)), FVector::UpVector, 3, 150.f, 0.3f, 2.f, FLinearColor(0.14f, 0.13f, 0.12f));
	if (bOpen) { Fx->Motes(EGloamMote::Ember, Frame.TransformPosition(FVector(130.0, 0.0, 0.0)), Frame.TransformVectorNoScale(FVector::ForwardVector), 4, 200.f, 0.6f); }
}

void AGloamOrphanEngine::StageBegan(int32 NewStage)
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (int32 i = 0; i < 8; ++i) { Fx->Motes(EGloamMote::Steam, GetActorLocation(), GloamFoeTools::Way(i * 45.f), 6, 460.f, 0.3f, 2.4f); }
	}
}

void AGloamOrphanEngine::AwakeTick(float DeltaTime)
{
	Super::AwakeTick(DeltaTime);
	if (!IsUp()) { return; }
	ShapeBody(DeltaTime);
	if (IsEntering()) { return; }
	TickLanes(DeltaTime);
	if (!IsUp()) { return; }
	TickCoal(DeltaTime);
	// One leg at a time, and never the next one while it still reels from the last.
	const AGloamBrain* Brain = GetBrain();
	if (Brain && Brain->GetMind() == EGloamMind::Stagger) { return; }
	for (int32 i = 0; i < 4; ++i)
	{
		if (bLegGone[i] || LegHurt[i] < GetMaxHealth() * GloamOrphanEngineLocal::LegShare) { continue; }
		BreakLeg(i);
		return;
	}
}

void AGloamOrphanEngine::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	ClearAir();
	Puppet->SetSag(0.f);
	Puppet->SetTurn(FRotator::ZeroRotator);
	Super::Fall(Causer);
}
