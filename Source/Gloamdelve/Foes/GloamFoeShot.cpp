#include "GloamFoeShot.h"

#include "GloamAssets.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Foes/GloamWild.h"
#include "Rules/GloamErrands.h"
#include "World/GloamGround.h"
#include "World/GloamSky.h"
#include "World/GloamSunkRules.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace GloamFoeShotLocal
{
	constexpr float WallHeight = 75.f;          // over the 60 cm rim of the well; every other wall blocks at full height
	constexpr float BeatEvery = 0.5f;
	const FLinearColor Coral(1.f, 0.25f, 0.2f); // all danger is coral

	// With a boss ends all it has thrown and laid, at once: its body lies there for seconds, and the fight is won. What a small
	// foe has laid stays, some of them leave a pool on purpose when they fall.
	bool IsOver(const AGloamFoe* By) { return !By || (By->IsBoss() && !By->IsUp()); }
}

AGloamFoeShot::AGloamFoeShot()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Middle")));
	Look = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Look"));
	Look->SetupAttachment(GetRootComponent());
	Look->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Look->SetGenerateOverlapEvents(false);
	Look->SetCanEverAffectNavigation(false);
	Look->SetCastShadow(false);
}

AGloamFoeShot* AGloamFoeShot::Throw(AGloamFoe* By, const FGloamShotPlan& InPlan)
{
	UWorld* World = By ? By->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	const FVector Way = InPlan.Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FTransform Where(Way.ToOrientationQuat(), FVector(InPlan.From.X, InPlan.From.Y, InPlan.Height),
		FVector(InPlan.Size));
	AGloamFoeShot* Shot = World->SpawnActorDeferred<AGloamFoeShot>(StaticClass(), Where, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Shot) { return nullptr; }
	Shot->Plan = InPlan;
	Shot->Flight = Way * InPlan.Speed;
	Shot->Thrower = By;
	Shot->HitCauser = By;
	Shot->FinishSpawning(Where);
	return Shot;
}

void AGloamFoeShot::BeginPlay()
{
	Super::BeginPlay();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Look, Plan.MeshName); }
	if (!Plan.Turn.IsZero()) { Look->SetRelativeRotation(Plan.Turn.Quaternion() * Look->GetRelativeRotation().Quaternion()); }
	if (Plan.bTrail)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Trail(Plan.TrailOf, GetRootComponent(), 26.f, 0.9f); }     // ends with this actor
	}
	if (!Plan.bPlainLook && Look->GetStaticMesh() && Look->GetMaterial(0)) { Skin = Look->CreateDynamicMaterialInstance(0); }
	Colour(GloamFoeShotLocal::Coral);
}

void AGloamFoeShot::Colour(const FLinearColor& Tint)
{
	if (Skin) { UGloamAssets::Paint(Skin, Tint, 4.f); }
}

void AGloamFoeShot::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bDone) { return; }
	Age += DeltaTime;
	// The thrower's actor is gone a while after it fell, or at once when the floor is cleared.
	const bool bOver = !bTurned && GloamFoeShotLocal::IsOver(Thrower.Get());
	if (Age > Plan.Seconds || bOver)
	{
		Finish(bOver && Thrower.IsValid());         // what a fallen boss threw goes out in sparks
		return;
	}

	if (Plan.ReturnAfter > 0.f)
	{
		if (!bGoingHome && Age >= Plan.ReturnAfter) { TurnHome(); }
		if (bGoingHome)
		{
			const FVector Home = Thrower.IsValid() ? Thrower->GetActorLocation() : GetActorLocation();
			const FVector Left(Home.X - GetActorLocation().X, Home.Y - GetActorLocation().Y, 0.f);
			if (Left.Size() < 110.f)
			{
				Finish(false);
				return;
			}
			Flight = Left.GetSafeNormal() * Plan.Speed;
		}
	}

	if (Plan.Slows > 0.f) { Flight *= FMath::Max(1.f - Plan.Slows * DeltaTime, 0.f); }
	UWorld* World = GetWorld();
	const FVector From = GetActorLocation();
	FVector To = From + Flight * (FMath::Min(DeltaTime, 0.1f) * GloamSunk::ShotShare(From));
	if (!bGoingHome) { To += GloamSky::Carry(Flight) * FMath::Min(DeltaTime, 0.1f); }        // the wind has slow ones

	FHitResult Wall;
	bool bWall = false;
	if (!bGoingHome)
	{
		const FVector Low(0.f, 0.f, GloamFoeShotLocal::WallHeight - Plan.Height);
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamShotWall), false);
		bWall = World->LineTraceSingleByObjectType(Wall, From + Low, To + Low, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
		if (bWall) { To = FMath::Lerp(From, To, static_cast<double>(Wall.Time)); }
	}

	TArray<FHitResult> Hits;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamShotTouch), false);
	World->SweepMultiByObjectType(Hits, From, To, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeSphere(Plan.Radius), Params);
	for (const FHitResult& Result : Hits)
	{
		AGloamCreature* Victim = Cast<AGloamCreature>(Result.GetActor());
		if (!Victim || !Victim->IsUp() || !GloamSides::IsStruck(*Victim, GloamSides::Against(ShotTeam), HitCauser.Get()) || Struck.Contains(Victim)) { continue; }
		const EGloamTeam Before = ShotTeam;
		SetActorLocation(To);
		Touch(Victim);
		if (bDone || ShotTeam != Before) { return; }
	}

	SetActorLocationAndRotation(To, Flight.ToOrientationQuat());
	if (Plan.bRolls)
	{
		const double Round = FVector::Dist2D(From, To) / FMath::Max(Plan.Radius * Plan.Size, 5.f);
		Look->SetRelativeRotation(FQuat(FVector::RightVector, Round) * Look->GetRelativeRotation().Quaternion());
	}
	if (bWall)
	{
		if (Plan.ReturnAfter > 0.f) { TurnHome(); }
		else { Finish(true, true); }
	}
}

void AGloamFoeShot::Touch(AGloamCreature* Victim)
{
	if (!bTurned && Victim->TurnsShots())
	{
		SendBack(Victim);
		return;
	}
	Struck.Add(Victim);
	FGloamHit Hit = Plan.Hit;
	Hit.Origin = GetActorLocation() - Flight.GetSafeNormal() * 100.f;
	if (!bTurned && Victim == AGloamWizard::Find(this))
	{
		if (const UGloamHero* Life = UGloamGameInstance::HeroOf(this)) { Hit.Amount *= GloamErrands::ShotScale(Life->Data()); }      // a shutter from Bram
	}
	const float Taken = Victim->TakeHit(Hit, HitCauser.Get());
	if (!bTurned)
	{
		if (AGloamFoe* Foe = Thrower.Get()) { Foe->NoteDealt(Taken); }
	}
	if (Plan.ReturnAfter <= 0.f || bTurned) { Finish(true); }
}

void AGloamFoeShot::SendBack(AGloamCreature* Turner)
{
	bTurned = true;
	bGoingHome = false;
	Plan.ReturnAfter = 0.f;
	Plan.Seconds = 2.5f;
	Age = 0.f;
	Struck.Reset();
	ShotTeam = Turner->GetTeam();
	HitCauser = Turner;

	FVector Way = -Flight.GetSafeNormal();
	const AGloamFoe* Foe = Thrower.Get();
	if (Foe && Foe->IsUp())
	{
		Way = (Foe->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, Way);
	}
	Flight = Way * Plan.Speed * 1.6f;
	Colour(GloamElementColour(EGloamElement::Force));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Sparks(GetActorLocation(), Way, 6, EGloamElement::Force); }
}

AGloamFoe* AGloamFoeShot::GetThrower() const { return Thrower.Get(); }

void AGloamFoeShot::Stray(float Degrees)
{
	if (!bDone && !bGoingHome) { Flight = FRotator(0.f, Degrees, 0.f).RotateVector(Flight); }
}

void AGloamFoeShot::Snatch()
{
	Plan.Landed = nullptr;
	Finish(false);
}

void AGloamFoeShot::TurnHome()
{
	if (bGoingHome) { return; }
	bGoingHome = true;
	Struck.Reset();                             // it may strike once more on the way back
	Plan.Seconds = FMath::Max(Plan.Seconds, Age + 4.f);
}

void AGloamFoeShot::Finish(bool bSparks, bool bWall)
{
	if (bDone) { return; }
	bDone = true;
	if (bSparks)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Sparks(GetActorLocation(), -Flight.GetSafeNormal(), 5, Plan.Hit.Element); }
	}
	const AGloamFoe* Foe = Thrower.Get();
	if (Plan.Landed && Foe && Foe->IsUp()) { Plan.Landed(GetActorLocation(), bWall); }
	Destroy();
}

// ---------------------------------------------------------------- Patches

AGloamFoePatch::AGloamFoePatch()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Middle")));
}

AGloamFoePatch* AGloamFoePatch::Lay(AGloamFoe* By, const FVector& At, float Radius, float Seconds, const FGloamHit& HitPerBeat,
	bool bKeepStatus)
{
	UWorld* World = By ? By->GetWorld() : nullptr;
	if (!World || UGloamWild::IsLiving(*By)) { return nullptr; }         // its patches would hurt nobody but the hero
	const FTransform Where(FVector(At.X, At.Y, 0.f));
	AGloamFoePatch* Patch = World->SpawnActorDeferred<AGloamFoePatch>(StaticClass(), Where, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Patch) { return nullptr; }
	Patch->Layer = By;
	Patch->PatchRadius = Radius;
	Patch->SecondsLeft = GloamSky::Stay(HitPerBeat.Element, Seconds);
	Patch->BeatHit = HitPerBeat;
	Patch->BeatHit.bStatus = bKeepStatus && HitPerBeat.bStatus;
	Patch->BeatHit.PushSpeed = 0.f;
	Patch->BeatHit.bStagger = false;
	Patch->FinishSpawning(Where);
	return Patch;
}

void AGloamFoePatch::BeginPlay()
{
	Super::BeginPlay();
	UGloamWetGround::PuddleLaid(this, PatchRadius, BeatHit.Element, false);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		PoolHandle = Fx->Pool(GetActorLocation(), PatchRadius, SecondsLeft, BeatHit.Element);
		bPoolShown = true;
	}
}

void AGloamFoePatch::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bPoolShown)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->EndPool(PoolHandle); }
		bPoolShown = false;
	}
	Super::EndPlay(Reason);
}

void AGloamFoePatch::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SecondsLeft -= DeltaTime;
	if (SecondsLeft <= 0.f || GloamFoeShotLocal::IsOver(Layer.Get()))
	{
		Destroy();
		return;
	}
	if (GloamSky::Drift(*this, BeatHit.Element, DeltaTime) && bPoolShown)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->MovePool(PoolHandle, GetActorLocation()); }
	}
	BeatLeft -= DeltaTime;
	if (BeatLeft > 0.f) { return; }

	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero || !Hero->IsUp() || FVector::DistSquared2D(Hero->GetActorLocation(), GetActorLocation()) > FMath::Square(PatchRadius))
	{
		BeatLeft = 0.05f;                       // look again soon, so stepping in is felt at once
		return;
	}
	BeatLeft = GloamFoeShotLocal::BeatEvery;
	BeatHit.Origin = GetActorLocation();
	const float Taken = Hero->TakeHit(BeatHit, Layer.Get());
	if (Layer.IsValid()) { Layer->NoteDealt(Taken); }
}
