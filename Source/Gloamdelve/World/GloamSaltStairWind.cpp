// The wind over the Salt Stair, the vanes that show it and the booms it swings.
#include "GloamSaltStairLand.h"

#include "Gloamdelve.h"
#include "GloamAir.h"
#include "GloamCreature.h"
#include "GloamFloorState.h"
#include "GloamFlowGrid.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamSaltStairWind"

namespace GloamSaltStairWindLocal
{
	constexpr double BoomHears = 2400.0;                // cm: a gust swings what is nearer to the hero than this
	constexpr float ArmHigh = 78.f;
	const FLinearColor Dust(0.95f, 0.93f, 0.88f);
	const FLinearColor Sand(1.f, 0.82f, 0.56f);
}

void AGloamSaltStair::BuildWind()
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Index = 0; Index < LandPlan.Vanes.Num(); ++Index)
	{
		const FIntPoint Wall = LandPlan.VaneWalls.IsValidIndex(Index) ? LandPlan.VaneWalls[Index] : FIntPoint::ZeroValue;
		const FVector At = Info.CellToWorld(LandPlan.Vanes[Index]) + FVector(Wall.X, Wall.Y, 0.0) * 120.0;
		Put(TEXT("SM_Salt_WindVane"), At, 0.f);
		MakeBlock(At + FVector(0.0, 0.0, 100.0), FVector(50.0, 50.0, 200.0), 0.f, true);
		USceneComponent* Head = MakeSeat(nullptr, At + FVector(0.0, 0.0, 212.0), 0.f);
		MakeBody(Head, TEXT("SM_Salt_WindVaneHead"));
		VaneHeads.Add(Head);
	}
	Force = GloamSaltStair::WindIn(Info.Way.Condition);
	if (bHall) { Force.Steady *= GloamSaltStair::HallShare; Force.Gust *= GloamSaltStair::HallShare; }
	NextGust = Air.FRandRange(GloamSaltStair::GustFirst, GloamSaltStair::GustLast);
	VaneYaw = static_cast<float>(WindWay().Rotation().Yaw);
	for (FBoom& One : Booms) { One.Yaw = VaneYaw; PlaceArm(One); }
	SetVeil();
}

// Dust hides everybody from everybody. Before a boss, and while the air stands still, one sees as far as ever.
void AGloamSaltStair::SetVeil() const { GloamAir::Veil(GloamAir::EFrom::Salt, bDust && !bHall && Calm <= 0.f ? GloamConditions::DustSight : 0.f); }

void AGloamSaltStair::HoldBreath(float Seconds)
{
	Calm = FMath::Max(Calm, Seconds);
	Sky = Lull;                                         // a boom that already creaks still comes: it has been announced
	SetVeil();
}

void AGloamSaltStair::GustNow()
{
	if (Calm > 0.f) { Calm = 0.f; SetVeil(); }
	Sky = Lull;
	NextGust = 0.f;
}

void AGloamSaltStair::TickWind(float DeltaTime, const FVector& Hero)
{
	using namespace GloamSaltStair;
	using namespace GloamSaltStairWindLocal;
	const FVector Way = WindWay();
	UGloamFx* Fx = GetFx();
	if (Calm > 0.f)
	{
		if ((Calm -= DeltaTime) <= 0.f)
		{
			Calm = 0.f;
			NextGust = FMath::Max(NextGust, 3.f);
			SetVeil();
			Tell(LOCTEXT("Again", "The wind gets up again"), Dust);
		}
	}
	else if (Sky == Lull)
	{
		if ((NextGust -= DeltaTime) <= 0.f)
		{
			Sky = Rising;
			AirClock = GustWarn;
			// Where only masts are lent, the gust is heard near them and nowhere else.
			const bool bHeard = Force.Gust > 0.f || Booms.ContainsByPredicate([&Hero](const FBoom& One) { return FVector::DistSquared2D(One.At, Hero) < FMath::Square(BoomHears); });
			if (Fx && bHeard) { Fx->Cue(EGloamCue::WindGust, Hero - Way * 600.0); }
		}
	}
	else if ((AirClock -= DeltaTime) <= 0.f)
	{
		if (Sky == Rising)
		{
			Sky = Gust;
			AirClock = GustSeconds;
			const float Share = FMath::Clamp(GloamState::HazardClock(this), 0.f, 1.f);
			const float Seconds = BoomWarn * HazardWarn();
			for (FBoom& One : Booms)
			{
				if (One.Stage != Hangs || FVector::DistSquared2D(One.At, Hero) > FMath::Square(BoomHears) || (One.Owed += Share) < 1.f) { continue; }
				One.Owed -= 1.f;
				One.Stage = Creaks;
				One.Clock = Seconds;
				if (Fx) { Fx->WarnCircle(One.At, BoomReach, Seconds); Fx->Cue(EGloamCue::HazardWarn, One.At, 0.75f); }
			}
		}
		else
		{
			Sky = Lull;
			NextGust = Air.FRandRange(GustFirst, GustLast);
		}
	}

	const float Wanted = Calm > 0.f ? 0.f : Sky == Gust ? Force.Gust : Force.Steady;
	Now = FMath::VInterpTo(Now, Way * Wanted, DeltaTime, 2.2f);
	GloamAir::Blow(GloamAir::EFrom::Salt, Now);

	// Salt that flies along the ground shows which way, long before anybody looks at a vane.
	if ((NextDust -= DeltaTime) <= 0.f && Fx)
	{
		NextDust = Sky == Lull ? 0.9f : 0.22f;
		if (Now.SizeSquared() > FMath::Square(30.0))
		{
			const FVector Across(-Way.Y, Way.X, 0.0);
			const FVector From = Hero - Way * FMath::FRandRange(150.0, 750.0) + Across * FMath::FRandRange(-650.0, 650.0) + FVector(0.0, 0.0, 25.0);
			Fx->Motes(EGloamMote::Dust, From, Way, Sky == Lull ? 5 : 9, static_cast<float>(Now.Size()) * 1.8f, 0.15f, Sky == Gust ? 1.3f : 0.8f, bDust ? Sand : Dust);
		}
	}

	const float Yaw = static_cast<float>(Way.Rotation().Yaw);
	VaneYaw = FMath::UnwindDegrees(VaneYaw + FMath::UnwindDegrees(Yaw - VaneYaw) * FMath::Min(1.f, DeltaTime * 2.5f));
	const float Shiver = static_cast<float>(Now.Size()) * 0.03f * FMath::Sin(static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds(), 600.0)) * 9.f);
	for (USceneComponent* Head : VaneHeads) { if (Head) { Head->SetRelativeRotation(FRotator(0.f, VaneYaw + Shiver, 0.f)); } }
}

// ---------------------------------------------------------------- Booms

void AGloamSaltStair::AddBoom(const FVector& At)
{
	using namespace GloamSaltStairWindLocal;
	const FVector Foot = FVector(At.X, At.Y, 0.0);
	for (const FBoom& Other : Booms) { if (FVector::DistSquared2D(Other.At, Foot) < FMath::Square(100.0)) { return; } }
	FBoom& One = Booms.AddDefaulted_GetRef();
	One.At = Foot;
	Put(TEXT("SM_HazardBoom"), Foot, 45.f * Booms.Num());
	MakeBlock(Foot + FVector(0.0, 0.0, 150.0), FVector(60.0, 60.0, 300.0), 0.f, true);
	FGloamExtrasHand::Flow(*Mode).AddDisc(Foot, 45.f);
	One.Arm = MakeSeat(nullptr, Foot + FVector(0.0, 0.0, ArmHigh), 0.f);
	MakeBody(One.Arm, TEXT("SM_HazardBoomArm"));
	One.Yaw = static_cast<float>(WindWay().Rotation().Yaw);
	PlaceArm(One);
}

void AGloamSaltStair::PlaceArm(FBoom& One) { if (One.Arm) { One.Arm->SetRelativeRotation(FRotator(0.f, One.Yaw, 0.f)); } }

void AGloamSaltStair::TickBooms(float DeltaTime, const FVector& Hero)
{
	using namespace GloamSaltStair;
	const float WindYaw = static_cast<float>(WindWay().Rotation().Yaw);
	for (FBoom& One : Booms)
	{
		if (One.Stage == Hangs)
		{
			if (FVector::DistSquared2D(One.At, Hero) > FMath::Square(3000.0)) { continue; }
			if (FVector::DistSquared2D(One.At, Hero) < FMath::Square(900.0)) { NoteSeen(EPlace::Boom); }
			const float Off = FMath::UnwindDegrees(WindYaw - One.Yaw);
			if (FMath::Abs(Off) > 0.5f) { One.Yaw = FMath::UnwindDegrees(One.Yaw + Off * FMath::Min(1.f, DeltaTime * 0.8f)); PlaceArm(One); }
			continue;
		}
		if (One.Stage == Creaks)
		{
			One.Clock -= DeltaTime;
			// It draws back against the wind.
			One.Yaw -= 18.f * DeltaTime;
			PlaceArm(One);
			if (One.Clock > 0.f) { continue; }
			One.Stage = Swings;
			One.Clock = 0.f;
			One.From = One.Yaw;
			One.Foes = 0;
			// Whoever left in time is not struck by its end. Whoever stands inside meets it when it comes round.
			TArray<AGloamCreature*, TInlineAllocator<48>> Near;
			Everyone(One.At, BoomReach - GloamFair::CircleEdge, Near);
			One.Inside.Reset();
			for (AGloamCreature* Body : Near) { One.Inside.Add(Body); }
			if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::BoomSwing, One.At); }
			continue;
		}
		One.Clock += DeltaTime;
		const float Swept = FMath::Min(360.f, 360.f * One.Clock / BoomSwing);
		for (int32 Index = One.Inside.Num() - 1; Index >= 0; --Index)
		{
			AGloamCreature* Body = One.Inside[Index].Get();
			if (!Body || !Body->IsUp()) { One.Inside.RemoveAtSwap(Index); continue; }
			const FVector Off = Body->GetActorLocation() - One.At;
			if (Swept < 360.f && FRotator::ClampAxis(static_cast<float>(Off.Rotation().Yaw) - One.From) > Swept) { continue; }
			One.Inside.RemoveAtSwap(Index);
			if (Off.Size2D() < BoomReach - GloamFair::CircleEdge + Body->GetSimpleCollisionRadius()) 
			{
				One.Foes += Body->GetTeam() == EGloamTeam::Foe ? 1 : 0;
				Strike(*Body, One.At, BoomHero, BoomFoe * BookShare(EPlace::Boom), EGloamElement::Force, BoomPush);
			}
		}
		One.Yaw = One.From + Swept;
		if (Swept >= 360.f)
		{
			One.Yaw = FMath::UnwindDegrees(One.Yaw);
			One.Stage = Hangs;
			One.Inside.Reset();
			NoteStruck(EPlace::Boom, One.Foes);
			if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Dust, One.At, FVector::UpVector, 16, 220.f, 1.f, 1.1f, GloamSaltStairWindLocal::Dust); }
		}
		PlaceArm(One);
	}
}

#undef LOCTEXT_NAMESPACE
