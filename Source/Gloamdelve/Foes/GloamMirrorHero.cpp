#include "GloamMirrorHero.h"

#include "GloamBody.h"
#include "GloamBrain.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Rules/GloamHdProps.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

#define LOCTEXT_NAMESPACE "Gloam"

namespace GloamMirrorHeroLocal
{
	enum class EShape : uint8 { Shots, Line, AroundSelf, UnderHero, Rush, Swing, Rain };

	struct FMirrorMove
	{
		EShape Shape = EShape::Shots;
		EGloamElement Element = EGloamElement::Force;
		EGloamAct Act = EGloamAct::CastOne;
		float Windup = 0.6f;
		float Near = 0.f;                       // used from this distance
		float Far = 800.f;                      // up to this one
		float Size = 100.f;                     // radius of a circle, half width of a line, speed of a shot
		float Length = 0.f;                     // of a line or a rush
		float Share = 1.f;                      // of its damage, for each blow
		int32 Count = 1;
		float Cooldown = 4.f;
		const TCHAR* Mesh = nullptr;            // what flies; null: a dart
	};

	constexpr float MirrorHealth = 420.f;             // of a mirror on floor 1
	constexpr float MirrorDamage = 15.f;
	constexpr float MirrorSpeed = 430.f;
	constexpr float BodyRadius = 34.f;
	constexpr float BodyHalf = 90.f;
	constexpr float SwingAhead = 85.f;
	constexpr float DropGap = 0.16f;
	constexpr float StepSeconds = 0.26f;
	constexpr float StepSpeed = 900.f;

	// One row per class, in the order of EGloamHeroClass. The first move of each is its plain attack.
	constexpr FMirrorMove Moves[][4] =
	{
		// Wizard: darts, a lance of light, a ring of frost, a burning pool.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::CastOne, 0.5f, 0.f, 900.f, 640.f, 0.f, 0.6f, 3, 1.4f, nullptr },
			{ EShape::Line, EGloamElement::Volt, EGloamAct::CastBoth, 0.8f, 150.f, 850.f, 42.f, 850.f, 1.4f, 1, 5.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Brine, EGloamAct::Slam, 0.75f, 0.f, 260.f, 240.f, 0.f, 1.1f, 1, 5.f, nullptr },
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::CastUp, 0.8f, 200.f, 900.f, 170.f, 0.f, 1.f, 1, 6.f, nullptr },
		},
		// Bellwarden: maul, shoulder, bell, anchor.
		{
			{ EShape::Swing, EGloamElement::Force, EGloamAct::SwingA, 0.55f, 0.f, 190.f, 150.f, 0.f, 1.f, 1, 1.f, nullptr },
			{ EShape::Rush, EGloamElement::Force, EGloamAct::Dash, 0.75f, 260.f, 700.f, 0.f, 700.f, 1.2f, 1, 5.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Force, EGloamAct::Slam, 0.9f, 0.f, 280.f, 260.f, 0.f, 1.5f, 1, 6.f, nullptr },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Throw, 0.7f, 300.f, 800.f, 700.f, 0.f, 1.f, 1, 4.f, TEXT("SM_FxHook") },
		},
		// Harrier: an arrow, a volley, a rain of barbs, a snare.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Shoot, 0.6f, 0.f, 1000.f, 900.f, 0.f, 0.9f, 1, 1.2f, TEXT("SM_HeldArrow") },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Volley, 0.8f, 200.f, 800.f, 700.f, 0.f, 0.6f, 5, 4.5f, TEXT("SM_HeldArrow") },
			{ EShape::Rain, EGloamElement::Force, EGloamAct::CastUp, 0.85f, 250.f, 1000.f, 130.f, 0.f, 0.8f, 4, 7.f, nullptr },
			{ EShape::UnderHero, EGloamElement::Brine, EGloamAct::Place, 0.7f, 0.f, 500.f, 130.f, 0.f, 0.7f, 1, 6.f, nullptr },
		},
		// Wickblade: cut, knives, a step through the hero, the lamp on its chain.
		{
			{ EShape::Swing, EGloamElement::Force, EGloamAct::CutA, 0.5f, 0.f, 175.f, 125.f, 0.f, 0.8f, 1, 0.7f, nullptr },
			{ EShape::Shots, EGloamElement::Force, EGloamAct::KnifeFan, 0.5f, 220.f, 750.f, 700.f, 0.f, 0.55f, 3, 3.f, TEXT("SM_FxKnife") },
			{ EShape::Rush, EGloamElement::Ember, EGloamAct::Blink, 0.55f, 180.f, 620.f, 0.f, 620.f, 1.f, 1, 4.f, nullptr },
			{ EShape::AroundSelf, EGloamElement::Ember, EGloamAct::Spin, 0.7f, 0.f, 240.f, 220.f, 0.f, 1.2f, 1, 5.f, nullptr },
		},
		// Clockwright: rivets, a hammer, a coil's arc, a clockwork mouse.
		{
			{ EShape::Shots, EGloamElement::Force, EGloamAct::Shoot, 0.5f, 0.f, 850.f, 760.f, 0.f, 0.5f, 3, 1.4f, nullptr },
			{ EShape::Swing, EGloamElement::Force, EGloamAct::KeySwing, 0.6f, 0.f, 185.f, 145.f, 0.f, 1.2f, 1, 2.f, nullptr },
			{ EShape::Line, EGloamElement::Volt, EGloamAct::Crank, 0.8f, 150.f, 750.f, 46.f, 750.f, 1.3f, 1, 5.f, nullptr },
			{ EShape::UnderHero, EGloamElement::Ember, EGloamAct::Build, 0.85f, 200.f, 850.f, 180.f, 0.f, 1.2f, 1, 6.f, nullptr },
		},
	};
	static_assert(static_cast<int32>(UE_ARRAY_COUNT(Moves)) == GloamCount<EGloamHeroClass>(), "Give the new class its mirror");

	bool IsFair(const FMirrorMove& Move)
	{
		switch (Move.Shape)
		{
		case EShape::Shots:
			return Move.Windup >= 0.5f;         // three at most come close, and there is half a second to move off the line
		case EShape::Line:
			return GloamFair::Leaves(GloamFair::OutOfLine(Move.Size), Move.Windup);
		case EShape::Rush:
			return GloamFair::Leaves(GloamFair::OutOfRush(BodyRadius, 6.f), Move.Windup);
		default:
			return GloamFair::Leaves(GloamFair::OutOfCircle(Move.Size), Move.Windup) || (Move.Shape == EShape::AroundSelf
				&& GloamFair::Leaves(GloamFair::OutOfCircle(Move.Size) - BodyRadius - GloamFair::HeroRadius, Move.Windup));
		}
	}

	// Checked by a test: as a static_assert it stops the compiler with an internal error.
	bool AllFair()
	{
		for (const auto& Row : Moves)
		{
			for (const FMirrorMove& Move : Row)
			{
				if (!IsFair(Move)) { return false; }
			}
		}
		return true;
	}

	const FMirrorMove& MoveOf(EGloamHeroClass Class, int32 Id)
	{
		const int32 Row = FMath::Clamp(static_cast<int32>(Class), 0, GloamCount<EGloamHeroClass>() - 1);
		return Moves[Row][FMath::Clamp(Id, 0, 3)];
	}

	bool IsClose(EGloamHeroClass Class) { return Class == EGloamHeroClass::Bellwarden || Class == EGloamHeroClass::Wickblade; }

	const FLinearColor Silver(0.62f, 0.8f, 1.f);
}

EGloamHeroClass AGloamMirrorHero::NextClass = EGloamHeroClass::Count;

AGloamMirrorHero::AGloamMirrorHero(const FObjectInitializer& Init) : Super(Init) { FarLimit = 120.f; }

AGloamMirrorHero* AGloamMirrorHero::Conjure(const UObject* WorldContext, const FVector& At, float HealthShare, bool bHunting, EGloamHeroClass Class)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Mode || !AGloamWizard::Find(WorldContext)) { return nullptr; }
	FGloamFoeSpawn Order;
	Order.Kind = EGloamFoeKind::DrownedDiver;       // only for the tables; Setup puts its own numbers in their place
	Order.Floor = FMath::Max(Mode->GetFloorInfo().Floor, 1);
	Order.Location = At;
	Order.HealthScale = HealthShare;
	Order.bAwake = bHunting;
	Order.bNoRewards = true;
	NextClass = Class;
	SummonClass = AGloamMirrorHero::StaticClass();
	AGloamFoe* Made = Mode->SpawnFoe(Order);
	SummonClass = nullptr;
	NextClass = EGloamHeroClass::Count;
	return ::Cast<AGloamMirrorHero>(Made);
}

void AGloamMirrorHero::Setup(const FGloamFoeSpawn& InSpawn)
{
	using namespace GloamMirrorHeroLocal;
	Super::Setup(InSpawn);
	MarkRaised();                                   // glass leaves no grave
	Row.Speed = MirrorSpeed;
	Row.CapsuleRadius = BodyRadius;
	Row.CapsuleHalfHeight = BodyHalf;
	GetCapsuleComponent()->SetCapsuleSize(BodyRadius, BodyHalf);
	SetMaxHealth(MirrorHealth * GloamRules::FoeHealthScale(InSpawn.Floor) * InSpawn.HealthScale, true);
	BaseHit = MirrorDamage * GloamRules::FoeDamageScale(InSpawn.Floor) * InSpawn.DamageScale;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	Worn = NextClass != EGloamHeroClass::Count ? NextClass : (Hero ? Hero->HeroClass() : EGloamHeroClass::Wizard);
	const FText Whose = Hero && !Hero->Data().HeroName.IsEmpty() ? FText::FromString(Hero->Data().HeroName) : LOCTEXT("MirrorNobody", "nobody");
	FoeName = FText::Format(LOCTEXT("MirrorHero", "Mirror of {0}"), Whose);
	RoundWay = Dice.RandHelper(2) == 0 ? 1.f : -1.f;
	if (IsClose(Worn)) { return; }
	NearLimit = 300.f;
	FarLimit = 720.f;
}

FName AGloamMirrorHero::WeaponShape(EGloamSlot Slot) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FGloamItemBase* Base = nullptr;
	if (Hero && Hero->HeroClass() == Worn)
	{
		const FGloamItem& Item = Hero->Worn(Slot);
		if (Item.IsValid()) { Base = GloamRules::FindBase(Item.Base); }
		if (Base) { return GloamHdProps::Held(*Base, Item); }
	}
	if (!Base && Slot == EGloamSlot::Weapon) { Base = GloamRules::FindBase(GloamRules::Class(Worn).StartWeapon); }
	return Base ? Base->HeldMesh : FName();
}

void AGloamMirrorHero::BuildBody()
{
	EGloamStance Stance = EGloamStance::Staff;
	switch (Worn)
	{
	case EGloamHeroClass::Bellwarden:  Stance = EGloamStance::TwoHanded; break;
	case EGloamHeroClass::Harrier:     Stance = EGloamStance::Bow; break;
	case EGloamHeroClass::Wickblade:   Stance = EGloamStance::Knives; break;
	case EGloamHeroClass::Clockwright: Stance = EGloamStance::OneHanded; break;
	default: break;
	}
	const FName Shape = GloamRules::Class(Worn).BodyMesh;
	const FName Weapon = WeaponShape(EGloamSlot::Weapon);
	if ((!Shape.IsNone() && TryDress(Shape, Stance)) || TryDress(TEXT("SK_Wizard"), Stance))
	{
		Figure->Hold(true, Weapon);
		Figure->Hold(false, WeaponShape(EGloamSlot::Offhand));
	}
	else
	{
		GloamFoeTools::BuildPerson(*Puppet, Row.Speed);
		Puppet->AddJoint(TEXT("Weapon"), TEXT("ArmR"), FVector(8.f, 0.f, -76.f), FRotator(-60.f, 0.f, 0.f));
		if (!Weapon.IsNone()) { Puppet->AddPart(TEXT("Weapon"), Weapon); }
	}
	ShowGlow(GloamMirrorHeroLocal::Silver, 0.7f);   // so that nobody mistakes it for himself
}

bool AGloamMirrorHero::PickMove(float Distance, bool bClear, FGloamFoeMove& Out)
{
	using namespace GloamMirrorHeroLocal;
	if (!bClear || StepLeft > 0.f) { return false; }
	int32 Ready[MoveCount];
	int32 Count = 0;
	for (int32 i = 0; i < MoveCount; ++i)
	{
		const FMirrorMove& Each = MoveOf(Worn, i);
		if (Rest[i] <= 0.f && Distance >= Each.Near && Distance <= Each.Far) { Ready[Count++] = i; }
	}
	if (Count == 0) { return false; }
	int32 Pick = Ready[Dice.RandHelper(Count)];
	if (Count > 1 && Pick == LastMove) { Pick = Ready[Dice.RandHelper(Count)]; }
	const FMirrorMove& Move = MoveOf(Worn, Pick);
	Out.Id = Pick;
	Out.Windup = Move.Windup;
	Out.Strike = 0.25f;
	if (Move.Shape == EShape::Rush) { Out.Strike = Move.Act == EGloamAct::Blink ? 0.3f : 0.6f; }
	else if (Move.Shape == EShape::Rain) { Out.Strike = DropGap * DropCount + 0.05f; }
	Out.Recover = 0.45f;
	Out.Cooldown = Dice.FRandRange(0.35f, 0.9f);
	Out.TurnRate = Move.Shape == EShape::Shots && Move.Count > 1 ? 360.f : 0.f;
	Out.bTrack = Out.TurnRate > 0.f;
	return true;
}

bool AGloamMirrorHero::Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out)
{
	if (!bClear) { return false; }
	const bool bClose = GloamMirrorHeroLocal::IsClose(Worn);
	const float Ring = bClose ? 210.f : 520.f;
	if (Distance > Ring + 180.f) { return false; }
	Out.Way = GloamFoeTools::RoundAt(*this, Target->GetActorLocation(), Distance, Ring, RoundWay);
	Out.Pace = 0.6f;
	Out.bFaceTravel = false;
	return true;
}

void AGloamMirrorHero::WindupBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMirrorHeroLocal;
	const FMirrorMove& Plan = MoveOf(Worn, Move.Id);
	LastMove = Move.Id;
	if (Move.Id >= 0 && Move.Id < MoveCount) { Rest[Move.Id] = Plan.Cooldown; }
	const FVector Way = FacingTo(AimPoint);
	switch (Plan.Shape)
	{
	case EShape::Shots:
		if (Plan.Count == 1) { WarnLine(Feet() + Way * 40.f, StopAtWall(Feet(), Way, Plan.Far), 34.f, Move.Windup); }
		break;
	case EShape::Line:
		AimPoint = StopAtWall(Feet(), Way, Plan.Length);
		WarnLine(Feet() + Way * 30.f, AimPoint, Plan.Size * 2.f, Move.Windup);
		break;
	case EShape::AroundSelf:
		AimPoint = Feet();
		WarnCircle(AimPoint, Plan.Size, Move.Windup);
		break;
	case EShape::UnderHero:
		WarnCircle(AimPoint, Plan.Size, Move.Windup);
		break;
	case EShape::Rush:
	{
		RushWay = Way;
		const FVector End = StopAtWall(Feet(), RushWay, Plan.Length);
		RushLength = FMath::Max(static_cast<float>(FVector::Dist2D(Feet(), End)) - GetSimpleCollisionRadius(), 40.f);
		WarnLine(Feet(), Feet() + RushWay * (RushLength + GetSimpleCollisionRadius()), GetSimpleCollisionRadius() * 2.f, Move.Windup);
		break;
	}
	case EShape::Swing:
		AimPoint = Feet() + Way * SwingAhead;
		WarnCircle(AimPoint, Plan.Size, Move.Windup);
		break;
	case EShape::Rain:
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(this);
		const float Turn = Dice.FRandRange(0.f, 360.f);
		for (int32 i = 0; i < DropCount; ++i)
		{
			const FVector Wanted = i == 0 ? AimPoint : AimPoint + GloamFoeTools::Way(Turn + i * 120.f) * 300.f;
			Drops[i] = Mode ? Mode->ClampToFloor(AimPoint, Wanted) : Wanted;
			WarnCircle(Drops[i], Plan.Size, Move.Windup + i * DropGap);
		}
		DropsDone = 0;
		break;
	}
	}
	Perform(Plan.Act, Move, 0.4f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::FoeWindup, GetActorLocation(), 1.2f);
		Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 7, 170.f, 0.8f, 1.1f, Silver);
	}
}

void AGloamMirrorHero::StrikeBegan(const FGloamFoeMove& Move)
{
	using namespace GloamMirrorHeroLocal;
	const FMirrorMove& Plan = MoveOf(Worn, Move.Id);
	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector Way = FacingTo(AimPoint);
	Puppet->Play(EGloamPose::Strike, 0.4f);
	if (Fx) { Fx->Cue(EGloamCue::FoeStrike, GetActorLocation(), 1.1f); }
	switch (Plan.Shape)
	{
	case EShape::Shots:
		for (int32 i = 0; i < Plan.Count; ++i)
		{
			FGloamShotPlan Shot;
			Shot.Direction = Way.RotateAngleAxis((i - (Plan.Count - 1) * 0.5f) * 11.f, FVector::UpVector);
			Shot.From = Feet() + Shot.Direction * 55.f;
			Shot.Speed = Plan.Size;
			Shot.Radius = 15.f;
			Shot.Seconds = 1.6f;
			if (Plan.Mesh)
			{
				Shot.MeshName = Plan.Mesh;
				Shot.bPlainLook = false;
			}
			Shot.Hit = MakeHit(Plan.Share, Plan.Element, 60.f);
			AGloamFoeShot::Throw(this, Shot);
		}
		break;
	case EShape::Line:
		if (Fx) { Fx->Beam(Feet() + Way * 30.f + FVector(0.0, 0.0, 85.0), AimPoint + FVector(0.0, 0.0, 85.0), Plan.Size * 1.2f, 0.3f, Plan.Element); }
		StrikeLine(Feet(), AimPoint, Plan.Size, MakeHit(Plan.Share, Plan.Element, 120.f));
		break;
	case EShape::Rush:
		bLanded = false;
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		break;
	case EShape::Rain:
		break;                                  // falls in StrikeTick
	default:
		if (Fx)
		{
			Fx->Burst(AimPoint + FVector(0.0, 0.0, 30.0), Plan.Size, Plan.Element, 0.9f);
			Fx->Cue(EGloamCue::BlastSmall, AimPoint, 0.85f);
			Fx->Ring(AimPoint, Plan.Size, 0.25f, Plan.Element);
		}
		StrikeCircle(AimPoint, Plan.Size, MakeHit(Plan.Share, Plan.Element, 260.f));
		if (Plan.Shape == EShape::UnderHero && Plan.Element == EGloamElement::Ember)
		{
			AGloamFoePatch::Lay(this, AimPoint, Plan.Size * 0.6f, 2.5f, MakeHit(0.2f, Plan.Element));
		}
		break;
	}
}

void AGloamMirrorHero::StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime)
{
	using namespace GloamMirrorHeroLocal;
	const FMirrorMove& Plan = MoveOf(Worn, Move.Id);
	if (Plan.Shape == EShape::Rain)
	{
		while (DropsDone < DropCount && Elapsed >= DropsDone * DropGap)
		{
			const FVector At = Drops[DropsDone++];
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(At, Plan.Size, 0.2f, Plan.Element);
				Fx->Cue(EGloamCue::HitGlass, At);
				Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 10, 320.f, 0.6f, 1.f, Silver);
			}
			StrikeCircle(At, Plan.Size, MakeHit(Plan.Share, Plan.Element, 90.f));
			if (!IsUp()) { return; }
		}
		return;
	}
	if (Plan.Shape != EShape::Rush) { return; }
	Glide(this, RushWay * (RushLength / FMath::Max(Move.Strike, 0.1f)) * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
	AGloamCreature* Victim = Quarry();
	if (bLanded || !Victim || GapTo(Victim) > 6.f || !SeesPoint(Victim->GetActorLocation())) { return; }
	bLanded = true;
	StrikeOne(Victim, MakeHit(Plan.Share, Plan.Element, Worn == EGloamHeroClass::Bellwarden ? 520.f : 80.f));
}

void AGloamMirrorHero::MoveEnded(const FGloamFoeMove& Move, bool bCut)
{
	if (IsUp()) { GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
	DropsDone = DropCount;
	if (Dice.FRand() < 0.4f) { RoundWay = -RoundWay; }
}

// Now and then it does what its owner would do: it steps aside, and the blow goes past.
float AGloamMirrorHero::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	using namespace GloamMirrorHeroLocal;
	if (StepLeft > 0.f && Hit.bStatus) { return -1.f; }
	const AGloamBrain* Brain = GetBrain();
	const bool bFree = Brain && (Brain->GetMind() == EGloamMind::Chase || Brain->GetMind() == EGloamMind::Hold);
	if (!bFree || StepRest > 0.f || !Hit.bStatus || !Causer || Dice.FRand() > 0.5f) { return Super::FilterHit(Hit, Causer); }
	StepRest = Dice.FRandRange(4.f, 6.5f);
	StepLeft = StepSeconds;
	const FVector From = FacingTo(Causer->GetActorLocation());
	StepWay = FVector(-From.Y, From.X, 0.0) * RoundWay;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Mode->IsWalkable(GetActorLocation() + StepWay * 200.0)) { StepWay = -StepWay; }
	Act(EGloamAct::Roll, StepSeconds + 0.15f, 0.4f);
	Puppet->Play(EGloamPose::Dodge, StepSeconds + 0.1f);
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, GetActorLocation(), StepWay, 9, 320.f, 0.4f, 1.1f, Silver); Fx->Cue(EGloamCue::Slipstep, GetActorLocation(), 0.85f); }
	return -1.f;
}

void AGloamMirrorHero::AwakeTick(float DeltaTime)
{
	for (float& Each : Rest) { Each = FMath::Max(Each - DeltaTime, 0.f); }
	StepRest = FMath::Max(StepRest - DeltaTime, 0.f);
	if (StepLeft <= 0.f) { return; }
	StepLeft -= DeltaTime;
	Glide(this, StepWay * GloamMirrorHeroLocal::StepSpeed * SpeedFactor() * FMath::Min(DeltaTime, 0.05f), true);
}

void AGloamMirrorHero::FallShown()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	const FVector At = GetActorLocation();
	Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 40, 420.f, 1.f, 1.6f, GloamMirrorHeroLocal::Silver);
	Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 24, 360.f, 1.f, 1.2f, GloamMirrorHeroLocal::Silver);
	Fx->Cue(EGloamCue::SmashGlass, At, 0.8f);
}

#undef LOCTEXT_NAMESPACE

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamMirrorFairTest, "Gloamdelve.Foes.MirrorIsFair",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamMirrorFairTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Every move of a mirror can be walked out of at base speed"), GloamMirrorHeroLocal::AllFair());
	return true;
}

#endif