#include "Foes/GloamCompanionThings.h"

#include "Foes/GloamCompanion.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "World/GloamGround.h"

#include "Components/SceneComponent.h"

AGloamCompanionThrow::AGloamCompanionThrow()
{
	PrimaryActorTick.bCanEverTick = true;
}

AGloamCompanionThrow* AGloamCompanionThrow::Throw(AGloamCompanion& By, const FGloamCompanionThrowPlan& InPlan)
{
	const FVector Along = InPlan.Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	AGloamCompanionThrow* Thing = GloamKitLib::Spawn<AGloamCompanionThrow>(By.GetWorld(), InPlan.From, Along.Rotation());
	if (!Thing) { return nullptr; }
	Thing->Plan = InPlan;
	Thing->Plan.Way = Along;
	Thing->Thrower = &By;
	if (USceneComponent* Joint = Thing->AddBody(InPlan.Mesh, GloamElementColour(InPlan.Element), InPlan.Glow, InPlan.MeshScale))
	{
		Joint->SetRelativeRotation(InPlan.MeshTurn);
	}
	return Thing;
}

bool AGloamCompanionThrow::StrikeAlong(const FVector& A, const FVector& B)
{
	AGloamCompanion* By = Thrower.Get();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!By || !Mode) { return true; }
	const FVector From(A.X, A.Y, 0.0);
	const FVector To(B.X, B.Y, 0.0);
	// A blow may fell somebody and the list may grow with what splits off, so the length is read again each time.
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
	for (int32 Index = 0; Index < Foes.Num(); ++Index)
	{
		AGloamFoe* Foe = Foes[Index].Get();
		if (!AGloamCompanion::MayStrike(Foe) || Struck.Contains(Foe)) { continue; }
		const FVector There = GloamKitLib::FeetOf(Foe);
		if (FMath::PointDistToSegmentSquared(There, From, To) > FMath::Square(GloamKitLib::RadiusOf(Foe) + Plan.Width)) { continue; }
		Struck.Add(Foe);
		if (Plan.bWet)
		{
			if (UGloamWetGround* Ground = UGloamWetGround::Get(this)) { Ground->MakeWet(*Foe, GloamReactions::WetSeconds, true); }
		}
		By->Hurt(Foe, Plan.Multiple, Plan.Element, Plan.Push);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Sparks(GetActorLocation(), Plan.Way, 5, Plan.Element); }
		if (!Plan.bThroughAll) { return true; }
	}
	return false;
}

void AGloamCompanionThrow::End(bool bAtWall)
{
	if (bEnded) { return; }
	bEnded = true;
	RestLeft = Plan.bSticks && bAtWall ? 0.6f : 0.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	AGloamCompanion* By = Thrower.Get();
	const FVector Floor = GloamKitLib::Flat(GetActorLocation());
	if (Plan.LandRadius > 0.f)
	{
		RestLeft = 0.45f;
		SetActorLocation(FVector(Floor.X, Floor.Y, 14.0));
		if (Fx)
		{
			Fx->Ring(Floor, Plan.LandRadius, 0.25f, Plan.Element);
			Fx->Motes(EGloamMote::Splinter, Floor + FVector(0.0, 0.0, 20.0), FVector::UpVector, 16, 320.f, 0.9f, 1.2f);
			Fx->Motes(EGloamMote::Dust, Floor + FVector(0.0, 0.0, 10.0), FVector::UpVector, 18, 300.f, 1.f, 1.6f);
			Fx->Cue(EGloamCue::DoorGrind, Floor, 1.5f);
			Fx->Cue(EGloamCue::CombatHeavy, Floor, 0.9f);
		}
		if (By) { By->HurtRound(Floor, Plan.LandRadius, Plan.Multiple, Plan.Element, Plan.Push, false, Plan.LandStagger); }
	}
	else if (Fx && bAtWall) { Fx->Sparks(GetActorLocation(), -Plan.Way, 4, Plan.Element); }
	if (RestLeft <= 0.f) { Destroy(); }
}

void AGloamCompanionThrow::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	if (bEnded)
	{
		RestLeft -= DeltaTime;
		if (RestLeft <= 0.f) { Destroy(); }
		return;
	}
	if (!Thrower.IsValid() || Age > 4.f)
	{
		Destroy();
		return;
	}
	const FVector Here = GetActorLocation();
	const float Step = FMath::Min(Plan.Speed * FMath::Min(DeltaTime, 0.05f), Plan.Range - Flown);
	const FVector Next = Here + Plan.Way * Step;
	if (!GloamKitLib::OpenBetween(this, Here, Next + Plan.Way * 12.0))
	{
		End(true);
		return;
	}
	SetActorLocation(Next);
	if (Plan.Spin != 0.f) { AddActorWorldRotation(FRotator(0.f, Plan.Spin * DeltaTime, 0.f)); }
	Flown += Step;
	// What lands strikes once, where it lands.
	if (Plan.LandRadius <= 0.f && StrikeAlong(Here, Next))
	{
		End(false);
		return;
	}
	if (Flown >= Plan.Range - 1.f) { End(false); }
}
