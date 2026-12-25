#include "GloamTradeHelper.h"

#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace GloamTradeHelperLocal
{
	constexpr float GunReach = 1150.f;
	constexpr float GunEvery = 0.9f;
	constexpr float GunShare = 0.45f;                   // of the hero's weapon damage
	constexpr float StampReach = 240.f;
	constexpr float StampEvery = 2.2f;
	constexpr float StampShare = 1.1f;
	constexpr float StampRaise = 0.45f;
	constexpr float WalkSpeed = 380.f;
	constexpr double Leash = 1300.0;                    // further than this from the hero it comes back
	const FVector Size(0.62, 0.62, 0.62);
}

AGloamTradeHelper* AGloamTradeHelper::Raise(AGloamGameMode& InMode, const FVector& At, bool bInWalks)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamTradeHelper* Me = InMode.GetWorld()->SpawnActor<AGloamTradeHelper>(AGloamTradeHelper::StaticClass(), FTransform(At), Params);
	if (!Me) { return nullptr; }
	Me->Mode = &InMode;
	Me->bWalks = bInWalks;
	Me->Build();
	return Me;
}

void AGloamTradeHelper::Build()
{
	using namespace GloamTradeHelperLocal;
	if (!bWalks)
	{
		// Over the foot that stands there already.
		Trunk = MakeSeat(nullptr, FVector(0.0, 0.0, 78.0), 0.f, FVector(1.35));
		MakeBody(Trunk, TEXT("SM_MachTurretHead"));
		Eye = MakeLight(nullptr, FVector(0.0, 0.0, 130.0), FLinearColor(0.3f, 1.f, 0.75f), 12.f, 420.f);
		return;
	}
	Trunk = MakeSeat(nullptr, FVector(0.0, 0.0, 95.0), 0.f, Size);
	MakeBody(Trunk, TEXT("SM_MachEngineBody"));
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const double Side = Index % 2 == 0 ? -1.0 : 1.0;
		USceneComponent* Limb = MakeSeat(Trunk, FVector(0.0, Side * (Index < 2 ? 34.0 : 72.0), Index < 2 ? -10.0 : 62.0), 0.f);
		MakeBody(Limb, Index < 2 ? FName(TEXT("SM_MachEngineLeg")) : FName(TEXT("SM_MachEngineArm")));
		Limbs.Add(Limb);
	}
	Eye = MakeLight(Trunk, FVector(60.0, 0.0, 60.0), FLinearColor(1.f, 0.6f, 0.25f), 14.f, 520.f);
}

AGloamFoe* AGloamTradeHelper::Pick() const
{
	using namespace GloamTradeHelperLocal;
	const FVector Here = GetActorLocation();
	const AGloamWizard* Wizard = GetHero();
	AGloamFoe* Best = nullptr;
	double Least = FMath::Square(bWalks ? 1500.0 : double(GunReach));
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || Foe->IsEntering()) { continue; }
		const FVector There = Foe->GetActorLocation();
		if (bWalks && Wizard && FVector::DistSquared2D(There, Wizard->GetActorLocation()) > FMath::Square(Leash)) { continue; }
		const double Far = FVector::DistSquared2D(There, Here);
		if (Far >= Least || FVector::DistSquared2D(Mode->ClampToFloor(Here, There), There) > FMath::Square(130.0)) { continue; }     // a wall between
		Least = Far;
		Best = Foe;
	}
	return Best;
}

void AGloamTradeHelper::Shoot(AGloamFoe& Foe)
{
	using namespace GloamTradeHelperLocal;
	AGloamWizard* Wizard = GetHero();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Wizard || !Hero) { return; }
	FGloamHit Hit;
	Hit.Amount = Hero->Sheet().WeaponDamage * GunShare;
	Hit.Origin = GetActorLocation();
	Hit.PushSpeed = 120.f;
	const FVector From = GetActorLocation() + FVector(0.0, 0.0, 100.0);
	const FVector To = Foe.GetActorLocation();
	AGloamCreature::HitLine(GetWorld(), FVector(From.X, From.Y, To.Z), To, 26.f, Hit, EGloamTeam::Foe, Wizard);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Beam(From, To, 7.f, 0.09f, EGloamElement::Volt);
		Fx->Cue(EGloamCue::TurretShot, From, 0.85f);
	}
}

void AGloamTradeHelper::Stamp(const FVector& At)
{
	using namespace GloamTradeHelperLocal;
	AGloamWizard* Wizard = GetHero();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Wizard || !Hero) { return; }
	FGloamHit Hit;
	Hit.Amount = Hero->Sheet().WeaponDamage * StampShare;
	Hit.Origin = At;
	Hit.PushSpeed = 420.f;
	Hit.bStagger = true;
	AGloamCreature::HitCircle(GetWorld(), At, StampReach, Hit, EGloamTeam::Foe, Wizard);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Ring(At, StampReach, 0.28f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 22, 260.f, 1.f, 1.8f);
		Fx->Cue(EGloamCue::EngineStomp, At, 1.15f);
	}
}

void AGloamTradeHelper::Step(const AGloamWizard& Wizard, float DeltaTime)
{
	using namespace GloamTradeHelperLocal;
	const FVector Here = GetActorLocation();
	const FVector Home = Wizard.GetActorLocation();
	const AGloamFoe* Foe = Prey.Get();
	const FVector Goal = Foe ? Foe->GetActorLocation() : Home;
	const double Near = Foe ? 150.0 + Foe->GetSimpleCollisionRadius() : 330.0;
	const FVector Gap = FVector(Goal.X - Here.X, Goal.Y - Here.Y, 0.0);
	const double Far = Gap.Size2D();
	if (Far <= Near) { StuckFor = 0.f; return; }
	const FVector Way = Gap / Far;
	const FVector Wanted = Here + Way * FMath::Min(double(WalkSpeed * DeltaTime), Far - Near);
	const FVector There = Mode->ClampToFloor(Here, Wanted);
	const double Went = FVector::Dist2D(There, Here);
	Stride += static_cast<float>(Went);
	Yaw = FMath::FixedTurn(Yaw, static_cast<float>(Way.Rotation().Yaw), 300.f * DeltaTime);
	SetActorLocation(FVector(There.X, There.Y, 0.0));
	// It knows no way round a corner. When it is lost it comes out of its own steam beside the hero.
	StuckFor = Went < WalkSpeed * DeltaTime * 0.3 || FVector::DistSquared2D(Here, Home) > FMath::Square(Leash * 1.3) ? StuckFor + DeltaTime : 0.f;
	if (StuckFor < 1.2f) { return; }
	StuckFor = 0.f;
	FVector Spot;
	if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Home - Wizard.GetActorForwardVector() * 190.0, 60.f, Spot)) { return; }
	if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Steam, Here, FVector::UpVector, 16, 180.f, 1.f, 2.f); Fx->Motes(EGloamMote::Steam, Spot, FVector::UpVector, 16, 180.f, 1.f, 2.f); }
	SetActorLocation(FVector(Spot.X, Spot.Y, 0.0));
}

void AGloamTradeHelper::Pose(float DeltaTime)
{
	using namespace GloamTradeHelperLocal;
	if (!Trunk) { return; }
	const float Swing = FMath::Sin(Stride / 46.f);
	const float Lift = Raising > 0.f ? FMath::Sin((1.f - Raising / StampRaise) * UE_PI) : 0.f;
	Trunk->SetRelativeLocationAndRotation(FVector(0.0, 0.0, 95.0 + 5.0 * FMath::Abs(Swing) + 34.0 * Lift), FRotator(-9.f * Lift, Yaw, 2.5f * Swing));
	for (int32 Index = 0; Index < Limbs.Num(); ++Index)
	{
		if (!Limbs[Index]) { continue; }
		const float Side = Index % 2 == 0 ? 1.f : -1.f;
		Limbs[Index]->SetRelativeRotation(FRotator(Index < 2 ? 24.f * Swing * Side : -14.f * Swing * Side - 60.f * Lift, 0.f, 0.f));
	}
}

void AGloamTradeHelper::Tick(float DeltaTime)
{
	using namespace GloamTradeHelperLocal;
	Super::Tick(DeltaTime);
	const AGloamWizard* Wizard = GetHero();
	if (!Mode || !Mode->IsFloorReady() || !Wizard) { return; }
	LookClock -= DeltaTime;
	if (LookClock <= 0.f || (Prey.IsValid() && !Prey->IsUp())) { LookClock = 0.35f; Prey = Pick(); }
	Rest = FMath::Max(0.f, Rest - DeltaTime);
	AGloamFoe* Foe = Prey.Get();
	if (!bWalks)
	{
		if (Foe && Trunk)
		{
			Yaw = FMath::FixedTurn(Yaw, static_cast<float>((Foe->GetActorLocation() - GetActorLocation()).Rotation().Yaw), 260.f * DeltaTime);
			Trunk->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
			if (Rest <= 0.f) { Rest = GunEvery; Shoot(*Foe); }
		}
		return;
	}
	if (Raising > 0.f)
	{
		Raising -= DeltaTime;
		if (Raising <= 0.f) { Stamp(GetActorLocation()); }
	}
	else
	{
		Step(*Wizard, DeltaTime);
		if (Foe && Rest <= 0.f && FVector::DistSquared2D(Foe->GetActorLocation(), GetActorLocation()) < FMath::Square(double(StampReach) - 20.0 + Foe->GetSimpleCollisionRadius()))
		{
			Rest = StampEvery;
			Raising = StampRaise;
		}
	}
	Pose(DeltaTime);
}
