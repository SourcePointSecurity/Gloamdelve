// How a companion keeps itself (6-F2): the order it was given, warnings on the floor, doorways. The rules are in Rules/GloamManner.h
// and know no world; here they get the floor and the marks that lie on it.
#include "Foes/GloamCompanion.h"

#include "Foes/GloamYoungBody.h"
#include "GloamBody.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamWizard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellCaster.h"

#include "GameFramework/CharacterMovementComponent.h"

namespace GloamCompanionMannersLocal
{
	constexpr float ShoulderRoom = 44.f;       // a body stands where the floor is free this far around it
	constexpr float MarksWithin = 700.f;       // marks further off than this are nobody's business yet
	constexpr float DropIt = 0.7f;             // seconds before a blow lands in which it lets go of whatever it does
	constexpr float StepAlong = 45.f;          // cm between two looks along a way
}

void AGloamCompanion::SetManner(EGloamManner InManner)
{
	Manner = InManner < EGloamManner::Count ? InManner : EGloamManner::Near;
	Keeps = GloamManner::Numbers(Manner);
	ThinkLeft = 0.f;                                            // it shows in the next frame, not in the next thought
	// Whoever is called back lets go of what it hunts, but not of what the hero holds.
	if (!bMarked) { Prey.Reset(); }
	bFetching = false;
}

void AGloamCompanion::ReadBond(const FGloamHeroSave& Hero)
{
	Trained = GloamTrust::Tuned(Hero, Who);
	if (Who == EGloamCompanion::Young)
	{
		if (const FGloamYoungOne* Now = GloamYoung::Find(Hero, Young.Id)) { Young = *Now; }
		if (Young.Id == Hero.Company.YoungAlong) { GloamYoungBody::Refresh(Hero); }
		YoungPower = GloamYoung::Power(Young);
		static const FName Magpie(TEXT("Magpie"));
		// The ones that fetch already go further for it.
		if (GloamYoung::Has(Young, Magpie)) { Trained.FetchReach = 1900.f; }
	}
	if (!IsAlong()) { return; }
	const EGloamManner Wanted = GloamManner::FromId(GloamTrust::Bond(Hero, Who).Manner);
	if (Wanted != Manner) { SetManner(Wanted); }
}

bool AGloamCompanion::MayStandAt(const FVector& At) const
{
	using namespace GloamCompanionMannersLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	return Mode && Mode->IsWalkable(At) && Mode->IsWalkable(At + FVector(ShoulderRoom, 0.0, 0.0)) && Mode->IsWalkable(At - FVector(ShoulderRoom, 0.0, 0.0))
		&& Mode->IsWalkable(At + FVector(0.0, ShoulderRoom, 0.0)) && Mode->IsWalkable(At - FVector(0.0, ShoulderRoom, 0.0));
}

bool AGloamCompanion::MayWalkTo(const FVector& From, const FVector& To) const
{
	// Looked up in the grid of the floor: a ray for each of these questions would cost more than the whole mind.
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return false; }
	const FVector Way(To.X - From.X, To.Y - From.Y, 0.0);
	const int32 Steps = FMath::Max(FMath::CeilToInt32(Way.Size2D() / GloamCompanionMannersLocal::StepAlong), 1);
	for (int32 Index = 1; Index <= Steps; ++Index) { if (!Mode->IsWalkable(From + Way * (static_cast<double>(Index) / Steps))) { return false; } }
	return true;
}

bool AGloamCompanion::FightIsOver() const
{
	const AGloamWizard* Me = Master();
	const UGloamSpellCaster* Caster = Me ? Me->GetCaster() : nullptr;
	return Caster && Me->IsUp() && !Caster->InFight();
}

void AGloamCompanion::ThinkManners()
{
	using namespace GloamCompanionMannersLocal;
	const AGloamWizard* Me = Master();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	Warnings.Reset();
	if (!Me || !Mode || !Mode->IsFloorReady()) { return; }
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const auto Stand = [this](const FVector& At) { return MayStandAt(At); };
	const auto Walk = [this](const FVector& From, const FVector& To) { return MayWalkTo(From, To); };

	if (const UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->EachWarning([this, &Here](const FVector& From, const FVector& To, float Half, bool bLine, float Age, float Left)
		{
			GloamManner::FMark Mark;
			Mark.From = From;
			Mark.To = To;
			Mark.Half = Half;
			Mark.bLane = bLine;
			Mark.Age = Age;
			Mark.Left = Left;
			if (Left > 0.f && GloamManner::Outside(Mark, Here) < MarksWithin) { Warnings.Add(Mark); }
		});
	}
	FVector Goal = Here;
	if (GloamManner::LeaveMarks(Warnings, Here, GloamManner::BodyRoom, Stand, Walk, Goal))
	{
		LeaveGoal = Goal;
		LeaveFor = GloamManner::ThinkEvery * 2.f;               // thought over again before that is over
		bLeavesMark = true;
		for (const GloamManner::FMark& Each : Warnings)
		{
			if (Each.Left > DropIt || GloamManner::Outside(Each, Here) >= GloamManner::BodyRoom) { continue; }
			BusyLeft = 0.f;                                     // no blow is worth that one
			bBlowOn = false;
			break;
		}
	}
	else
	{
		if (bLeavesMark) { LeaveFor = 0.f; }
		bLeavesMark = false;
		// The door may be held in a door. Everybody else makes room when the hero comes.
		if (ShieldLeft <= 0.f && LeaveFor <= 0.f && GloamManner::ClearDoor(Here, GetVelocity(), Home, Me->GetVelocity(), Stand, Walk, Goal))
		{
			LeaveGoal = Goal;
			LeaveFor = 0.9f;
		}
	}

	const FVector Speed = Me->GetVelocity();
	if (Speed.SizeSquared2D() > FMath::Square(60.0)) { WalkWay = Speed.GetSafeNormal2D(); }
	else if (WalkWay.IsNearlyZero()) { WalkWay = Me->GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector); }
	PlaceOff = GloamManner::PlaceFrom(Manner, Here, Home, WalkWay, FVector(Speed.X, Speed.Y, 0.0), Side, Stand, Walk) - Home;
	PlaceOff.Z = 0.0;
}

bool AGloamCompanion::StepManners(float DeltaTime)
{
	if (LeaveFor <= 0.f) { return false; }
	LeaveFor -= DeltaTime;
	if (BusyLeft > 0.f || bBlowOn || RushLeft > 0.f) { return false; }          // the blow under way is brought to its end
	// What runs meanwhile runs out all the same.
	if (ShieldLeft > 0.f)
	{
		ShieldLeft = FMath::Max(ShieldLeft - DeltaTime, 0.f);
		if (ShieldLeft <= 0.f && Figure) { Figure->StopAct(0.2f); }
	}
	HerdLeft = FMath::Max(HerdLeft - DeltaTime, 0.f);
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Way = LeaveGoal - Here;
	if (Way.SizeSquared2D() < FMath::Square(16.0))
	{
		LeaveFor = 0.f;
		return bLeavesMark;                                     // out of the way: on with what it was at. Beside a mark it waits
	}
	const FVector Straight = Way.GetSafeNormal2D();
	GetCharacterMovement()->MaxWalkSpeed = FMath::Max(RunSpeed(), GloamManner::LeaveSpeed) * SpeedFactor();
	AddMovementInput(GloamKitLib::Steer(this, Here, Straight, 60.f, Side < 0.f), 1.f);
	Turn(Straight, DeltaTime * 1.5f);
	StuckFor = 0.f;
	return true;
}

bool AGloamCompanion::HoldsBack(const FVector& From, const FVector& Way) const
{
	if (Warnings.Num() == 0 || GloamManner::IsWarned(Warnings, From, GloamManner::BodyRoom)) { return false; }
	return GloamManner::IsWarned(Warnings, From + Way * 70.0, GloamManner::BodyRoom);
}

void AGloamCompanion::LeaveInDust()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Feet = GloamKitLib::FeetOf(this);
		Fx->Motes(EGloamMote::Dust, Feet + FVector(0.0, 0.0, 30.0), FVector::UpVector, 26, 190.f, 1.f, 1.6f, FLinearColor(0.42f, 0.38f, 0.32f));
		Fx->Motes(EGloamMote::Smoke, Feet + FVector(0.0, 0.0, 60.0), FVector::UpVector, 12, 90.f, 0.8f, 1.6f, FLinearColor(0.20f, 0.20f, 0.22f));
		Fx->Cue(EGloamCue::GutterOut, Feet, 0.8f);
	}
	Destroy();
}
