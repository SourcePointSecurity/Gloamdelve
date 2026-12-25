// The habits of the thirty later weapons in the world: nets, throws, flames, walls. Which blow does what is decided by
// Rules/GloamFamilyHabits.cpp; this file only plays it. What they set going belongs to no skill, as everything of the forge hand.
#include "Hero/GloamForgeHand.h"

#include "Foes/GloamFoeHand.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Engine/World.h"

namespace GloamForgeHandRowsLocal
{
	constexpr float LiftHeight = 85.f;
	constexpr int32 MostBumped = 4;             // foes that one thrown body runs into
	constexpr float NetBeat = 0.05f;            // a cone that strikes the whole net is shared once, not once for each foe

	// A hit of nothing carries only its state.
	void GiveState(AGloamCreature* Foe, EGloamElement State, const FVector& From, AActor* Causer)
	{
		if (!IsValid(Foe) || !Foe->IsUp()) { return; }
		FGloamHit Only;
		Only.Element = State;
		Only.Origin = From;
		Foe->TakeHit(Only, Causer);
	}
}

// ---------------------------------------------------------------- Whom a blow strikes

TArray<AGloamCreature*> UGloamForgeHand::FoesInArc(const FVector& Feet, const FVector& Way, float Reach, float Degrees) const
{
	const FVector Middle = GloamKitLib::Flat(Feet);
	const FVector Ahead = Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	TArray<AGloamCreature*> Found;
	Caster->Gather(Middle, Reach, Found);
	Found.RemoveAll([this, &Middle, &Ahead, Degrees](const AGloamCreature* Each)
	{
		// As the kits measure it: to the edge of the body, and whoever stands on the hero's toes is always struck.
		const FVector Off = GloamKitLib::Flat(Each->GetActorLocation()) - Middle;
		const float Distance = static_cast<float>(Off.Size());
		const float Size = GloamKitLib::RadiusOf(Each);
		if (Distance > Size + 45.f)
		{
			const float Turn = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>((Off / Distance) | Ahead), -1.f, 1.f)));
			if (Turn - FMath::RadiansToDegrees(FMath::Atan2(Size, Distance)) > Degrees * 0.5f) { return true; }
		}
		return !Caster->CanSee(Middle, Each);
	});
	return Found;
}

TArray<AGloamCreature*> UGloamForgeHand::FoesAround(const FVector& At, float Reach, const AGloamCreature* But) const
{
	const FVector Middle = GloamKitLib::Flat(At);
	TArray<AGloamCreature*> Found;
	Caster->Gather(Middle, Reach, Found);
	Found.RemoveAll([this, &Middle, But](const AGloamCreature* Each) { return Each == But || !Caster->CanSee(Middle, Each); });
	return Found;
}

void UGloamForgeHand::StrikeAll(const TArray<AGloamCreature*>& Foes, const FGloamHit& Hit)
{
	const AGloamWizard* Me = Hero();
	Row.Meets(Foes.Num());
	for (AGloamCreature* Each : Foes)
	{
		if (!Me || !Me->IsUp()) { return; }
		if (!IsValid(Each) || !Each->IsUp()) { continue; }
		const FGloamRowTouch Touch = Row.Touch(SeenBy(*Each), Clock);
		FGloamHit Own = Hit;
		Own.bStagger |= Touch.bStagger;
		Own.StaggerExtra += Touch.StaggerExtra;
		GloamKitLib::Strike(Caster, Each, Own, Touch.Crit > 0.f && FMath::FRand() < Touch.Crit);
	}
}

// ---------------------------------------------------------------- What a habit sets going

void UGloamForgeHand::HabitDeed(AGloamCreature* Victim, const FGloamRowDeed& Deed)
{
	using namespace GloamForgeHandRowsLocal;
	using EWhat = FGloamRowDeed::EWhat;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const FVector Spot = GloamKitLib::FeetOf(Victim);
	const TWeakObjectPtr<AGloamCreature> Weak(Victim);
	switch (Deed.What)
	{
	case EWhat::Flame:
	{
		if (Fx) { Fx->Pool(Spot, Deed.Reach, Deed.Seconds, EGloamElement::Ember); }
		FGloamHit Burn = Listed(Deed.Share);
		Burn.Element = EGloamElement::Ember;
		Burn.bStatus = false;
		Burn.PushSpeed = 0.f;
		for (float At = 0.5f; At <= Deed.Seconds + 0.01f; At += 0.5f)
		{
			Soon(At, [this, Spot, Burn, Reach = Deed.Reach]() { Caster->StrikeCircle(Spot, Reach, Burn); });
		}
		break;
	}
	case EWhat::Lift:
		if (AGloamFoe* Foe = Cast<AGloamFoe>(Victim); Foe && Foe->IsUp() && GloamKitLib::CanBeMoved(Foe) && GloamKitLib::IsCommon(Foe))
		{
			FGloamFoeHand::Stagger(*Foe, Deed.Seconds, false);
			Foe->Root(Deed.Seconds);
			if (!Lifted.ContainsByPredicate([Foe](const FLifted& Each) { return Each.Who == Foe; }))
			{
				FLifted& Fresh = Lifted.AddDefaulted_GetRef();
				Fresh.Who = Foe;
				Fresh.Whole = FMath::Max(Deed.Seconds, 0.2f);
			}
			if (Fx) { Fx->Motes(EGloamMote::Splash, Spot, FVector::UpVector, 18, 620.f, 0.25f, 1.1f, GloamElementColour(EGloamElement::Brine)); }
		}
		break;
	case EWhat::Slow:
		GiveState(Victim, EGloamElement::Brine, Spot, Hero());
		if (Fx) { Fx->Scar(Spot, 90.f, EGloamElement::Force); }
		break;
	case EWhat::Bump:
		if (GloamKitLib::CanBeMoved(Victim) && GloamKitLib::IsCommon(Victim)) { Collide(Weak, Deed.Reach, Deed.Share); }
		break;
	case EWhat::Pin:
		Victim->Root(Deed.Seconds);
		GiveState(Victim, EGloamElement::Volt, Spot, Hero());
		if (IsValid(Victim)) { Infect(Victim, Deed.Reach); }
		break;
	case EWhat::Spread:
		Infect(Victim, Deed.Reach);
		break;
	case EWhat::Net:
		CatchInNet(Victim, Deed.Share, Deed.Seconds);
		break;
	case EWhat::Feed:
		if (Victim->IsScorched())
		{
			const float Raw = Listed(1.f).Amount;
			const FVector From = Victim->GetActorLocation();
			Soon(0.05f, [this, From, Raw]() { Caster->SpreadFire(From, Raw); });
		}
		break;
	default:
		break;
	}
}

// A body that was thrown or dragged, a moment later: whoever is in its way.
void UGloamForgeHand::Collide(TWeakObjectPtr<AGloamCreature> Thrown, float Reach, float Share)
{
	if (Clock - BumpedAt > 0.3f)
	{
		Bumped.Reset();
		BumpedAt = Clock;
	}
	const FGloamHit Plain = Listed(Share);
	Soon(0.14f, [this, Thrown, Reach, Plain]()
	{
		AGloamCreature* Body = Thrown.Get();
		if (!Body) { return; }
		const FVector At = Body->GetActorLocation();
		TArray<AGloamCreature*> Others = FoesAround(At, Reach, Body);
		if (Others.Num() == 0) { return; }
		if (Others.Num() > GloamForgeHandRowsLocal::MostBumped) { Others.SetNum(GloamForgeHandRowsLocal::MostBumped); }
		if (Body->IsUp()) { Others.Add(Body); }
		FGloamHit Own = Plain;
		Own.Origin = GloamKitLib::Flat(At);
		Own.PushSpeed = 0.f;
		Own.bStagger = true;
		bool bAny = false;
		for (AGloamCreature* Each : Others)
		{
			if (!IsValid(Each) || !Each->IsUp() || Bumped.Contains(Each->GetUniqueID())) { continue; }
			Bumped.Add(Each->GetUniqueID());
			Caster->Strike(Each, Own);
			bAny = true;
		}
		if (UGloamFx* Fx = bAny ? UGloamFx::Get(Caster) : nullptr)
		{
			Fx->Ring(GloamKitLib::Flat(At), Reach, 0.2f, Own.Element);
			Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 8, 260.f, 0.9f, 1.1f);
			Fx->Cue(EGloamCue::MaulHit, At, 0.9f);
		}
	});
}

void UGloamForgeHand::Infect(AGloamCreature* From, float Reach)
{
	const bool bBurns = From->IsScorched();
	const bool bWet = From->IsChilled();
	const bool bShocked = From->IsJolted();
	if (!bBurns && !bWet && !bShocked) { return; }
	const FVector At = From->GetActorLocation();
	const TWeakObjectPtr<AGloamCreature> Weak(From);
	const FGloamHit Plain = Listed(0.2f);
	Soon(0.05f, [this, At, Weak, Reach, bBurns, bWet, bShocked, Plain]()
	{
		UGloamFx* Fx = UGloamFx::Get(Caster);
		for (AGloamCreature* Each : FoesAround(At, Reach, Weak.Get()))
		{
			if (!IsValid(Each) || !Each->IsUp()) { continue; }
			if (Fx) { Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(Each->GetActorLocation()), 8.f, 0.2f, bShocked ? EGloamElement::Volt : bWet ? EGloamElement::Brine : EGloamElement::Ember); }
			if (bWet) { GloamForgeHandRowsLocal::GiveState(Each, EGloamElement::Brine, At, Hero()); }
			if (bShocked) { GloamForgeHandRowsLocal::GiveState(Each, EGloamElement::Volt, At, Hero()); }
			if (bBurns && IsValid(Each) && Each->IsUp())
			{
				// Fire is as hot as the hit that lit it, so this one has to weigh something.
				FGloamHit Burn = Plain;
				Burn.Element = EGloamElement::Ember;
				Burn.Origin = At;
				Burn.PushSpeed = 0.f;
				Caster->Strike(Each, Burn);
			}
		}
	});
}

// ---------------------------------------------------------------- The net

void UGloamForgeHand::CatchInNet(AGloamCreature* Foe, float Share, float Seconds)
{
	if (Clock - NetAt > 0.1f)
	{
		InNet.Reset();                                          // a new throw
		if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Cue(EGloamCue::SnareSnap, Foe->GetActorLocation(), 1.1f); }
	}
	NetAt = Clock;
	NetPart = Share;
	NetUntil = Clock + Seconds;
	InNet.AddUnique(Foe);
	Foe->Root(0.5f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Ring(GloamKitLib::FeetOf(Foe), GloamKitLib::RadiusOf(Foe) + 40.f, 0.4f, EGloamElement::Brine); }
}

void UGloamForgeHand::NetShare(const AGloamCreature* Struck, const FGloamHit& Hit)
{
	// Not the throw itself: it is still catching.
	if (Clock > NetUntil || Clock - NetAt < 0.1f || NetRest > 0.f || InNet.Num() < 2 || Hit.Amount <= 0.f
		|| !InNet.ContainsByPredicate([Struck](const TWeakObjectPtr<AGloamCreature>& Each) { return Each.Get() == Struck; }))
	{
		return;
	}
	NetRest = GloamForgeHandRowsLocal::NetBeat;
	FGloamHit Own = Hit;
	Own.Amount *= NetPart;
	Own.bCrit = Own.bStatus = Own.bStagger = false;
	Own.PushSpeed = Own.StaggerExtra = 0.f;
	const FVector From = UGloamSpellCaster::Raised(Struck->GetActorLocation());
	for (const TWeakObjectPtr<AGloamCreature>& Each : InNet)
	{
		if (!Each.IsValid() || Each.Get() == Struck || !Each->IsUp()) { continue; }
		Soon(0.04f, [this, Each, Own, From]()
		{
			AGloamCreature* Other = Each.Get();
			if (!Other || !Other->IsUp()) { return; }
			if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Beam(From, UGloamSpellCaster::Raised(Other->GetActorLocation()), 5.f, 0.12f, Own.Element); }
			Other->TakeHit(Own, Hero());
		});
	}
}

// ---------------------------------------------------------------- Walls

void UGloamForgeHand::RingBack(const FVector& Feet, float Reach, const FGloamHit& Hit, float Share)
{
	bool bWall = false;
	FVector Nearest = Feet;
	for (int32 Index = 0; Index < 8 && !bWall; ++Index)
	{
		const FVector End = Feet + FRotator(0.f, 45.f * Index, 0.f).Vector() * Reach;
		const FVector Stop = GloamKitLib::StopAtWall(Caster, Feet, End);
		bWall = FVector::DistSquared2D(Stop, End) > 400.0;
		Nearest = Stop;
	}
	if (!bWall) { return; }
	FGloamHit Own = Hit;
	Own.Amount *= Share;
	Own.bStagger = false;
	Own.PushSpeed = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Cue(EGloamCue::WispChime, Nearest, 0.85f); }
	Soon(0.2f, [this, Feet, Reach, Own]() { Ring(Feet, Reach, Own); });
}

void UGloamForgeHand::DressThrow(FGloamBarbPlan& Plan)
{
	const TWeakObjectPtr<UGloamForgeHand> Weak(this);
	if (Row.ComesBack())
	{
		// The sum of a throw holds both ways.
		Plan.bReturns = true;
		Plan.Hit.Amount *= 0.52f;
		Plan.FocusPerHit *= 0.5f;
		Plan.OnEnd = [Weak](const FVector& At)
		{
			UGloamForgeHand* Self = Weak.Get();
			const AGloamWizard* Me = Self ? Self->Hero() : nullptr;
			if (!Me || FVector::Dist2D(At, Me->GetActorLocation()) > 140.0) { return; }
			Self->Row.Caught();
			GloamKitLib::Say(Self, EGloamCue::KnifeCut, At, 1.45f);
			GloamKitLib::Buzz(Self, 0.1f, 0.03f);
		};
		return;
	}
	float More = 0.f;
	if (const int32 Left = Row.Bounces(More); Left > 0)
	{
		const FGloamBarbPlan Before = Plan;
		Plan.OnEnd = [Weak, Before, Left, More](const FVector& At)
		{
			if (UGloamForgeHand* Self = Weak.Get()) { Self->BounceOn(Before, At, Left, More); }
		};
	}
}

// Runs while the barb that ended still holds the credit of the basic attack, so the next one is a blow of it as well.
void UGloamForgeHand::BounceOn(const FGloamBarbPlan& Before, const FVector& At, int32 Left, float More)
{
	const UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	const AGloamWizard* Me = Hero();
	if (!World || !Me || !Me->IsUp() || Left <= 0) { return; }
	// Only a wall throws it back; at the end of its way it just falls.
	const FVector Way = (At - Before.From).GetSafeNormal2D(UE_SMALL_NUMBER, Before.Direction);
	FHitResult Wall;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamWheelWall), false, Me);
	if (!World->LineTraceSingleByChannel(Wall, At - Way * 30.0, At + Way * 40.0, ECC_Visibility, Params) || Wall.bStartPenetrating) { return; }
	const FVector Out = FMath::GetReflectionVector(Way, Wall.ImpactNormal.GetSafeNormal2D(UE_SMALL_NUMBER, -Way)).GetSafeNormal2D(UE_SMALL_NUMBER, -Way);
	FGloamBarbPlan Next = Before;
	Next.From = At + Out * 16.0;
	Next.From.Z = Before.From.Z;
	Next.Direction = Out;
	Next.Hit.Amount *= 1.f + More;
	Next.OnEnd = nullptr;
	const FGloamBarbPlan Same = Next;
	const TWeakObjectPtr<UGloamForgeHand> Weak(this);
	Next.OnEnd = [Weak, Same, Left, More](const FVector& End)
	{
		if (UGloamForgeHand* Self = Weak.Get()) { Self->BounceOn(Same, End, Left - 1, More); }
	};
	GloamKitLib::Say(this, EGloamCue::MaulHit, At, 1.6f);
	AGloamBarb::Shoot(Caster, Next);
}

// ---------------------------------------------------------------- Time

void UGloamForgeHand::StepHabits(float DeltaTime)
{
	NetRest -= DeltaTime;
	if (const AGloamWizard* Me = Hero())
	{
		const FVector Feet = Me->GetActorLocation();
		const float Gone = static_cast<float>(FVector::Dist2D(Feet, WalkedFrom));
		if (Gone < 150.f) { Row.Walked(Gone * 0.01f); }          // farther in one frame is a door, not a step
		WalkedFrom = Feet;
	}
	for (int32 Index = Lifted.Num() - 1; Index >= 0; --Index)
	{
		FLifted& Each = Lifted[Index];
		AGloamCreature* Foe = Each.Who.Get();
		if (!Foe)
		{
			Lifted.RemoveAt(Index);
			continue;
		}
		Each.Age += DeltaTime;
		const bool bDown = Each.Age >= Each.Whole || !Foe->IsUp();
		const float Goal = bDown ? 0.f : GloamForgeHandRowsLocal::LiftHeight * FMath::Sin(UE_PI * Each.Age / Each.Whole);
		if (UGloamBody* Figure = Foe->FindComponentByClass<UGloamBody>()) { Figure->AddRelativeLocation(FVector(0.0, 0.0, Goal - Each.Up)); }
		else if (UGloamPuppet* Doll = Foe->GetPuppet()) { Doll->SetLift(Goal); }
		Each.Up = Goal;
		if (bDown) { Lifted.RemoveAt(Index); }
	}
}

void UGloamForgeHand::DropHabits()
{
	for (FLifted& Each : Lifted) { Each.Age = Each.Whole; }     // the next step sets them down
	InNet.Reset();
	NetUntil = NetAt = BumpedAt = -100.f;
	NetRest = 0.f;
	Bumped.Reset();
}
