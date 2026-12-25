#include "Hero/GloamKitActors.h"

#include "Hero/GloamCrossHand.h"

#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWickKit.h"
#include "GloamAssets.h"
#include "GloamController.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "World/GloamGround.h"
#include "World/GloamPickup.h"
#include "World/GloamSunkRules.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "EngineUtils.h"

// ---------------------------------------------------------------- Shared tools

namespace GloamKitActorsLocal
{
	const FLinearColor Steel(0.62f, 0.68f, 0.70f);
	const FLinearColor Iron(0.20f, 0.24f, 0.26f);
	const FLinearColor BrassTint(0.72f, 0.48f, 0.18f);
	const FLinearColor Stone(0.10f, 0.09f, 0.09f);
	const FLinearColor SmokeTint(0.34f, 0.33f, 0.36f);
	constexpr float BarbHeight = 85.f;
}

FVector GloamKitLib::Flat(const FVector& At)
{
	return FVector(At.X, At.Y, 0.0);
}

FVector GloamKitLib::FeetOf(const AActor* Actor)
{
	return Actor ? Flat(Actor->GetActorLocation()) : FVector::ZeroVector;
}

float GloamKitLib::RadiusOf(const AGloamCreature* Who)
{
	return Who && Who->GetCapsuleComponent() ? Who->GetCapsuleComponent()->GetScaledCapsuleRadius() : 30.f;
}

void GloamKitLib::Say(const UObject* Context, EGloamCue Cue, const FVector& At, float Pitch)
{
	if (UGloamFx* Fx = UGloamFx::Get(Context))
	{
		Fx->Cue(Cue, At, Pitch);
	}
}

void GloamKitLib::Buzz(const UObject* Context, float Strength, float Seconds)
{
	if (AGloamController* Pad = AGloamController::Find(Context))
	{
		Pad->Rumble(Strength, Seconds);
	}
}

const FGloamSheet& GloamKitLib::SheetOf(const UObject* Context)
{
	static const FGloamSheet Blank;
	const UGloamHero* Me = UGloamGameInstance::HeroOf(Context);
	return Me ? Me->Sheet() : Blank;
}

bool GloamKitLib::HasStone(const UObject* Context, EGloamKeystone Which)
{
	// The caster knows the ones switched on from the console as well.
	const AGloamWizard* Me = AGloamWizard::Find(Context);
	const UGloamSpellCaster* From = Me ? Me->GetCaster() : nullptr;
	return From ? From->HasStone(Which) : SheetOf(Context).Has(Which);
}

bool GloamKitLib::OnPad(const UObject* Context)
{
	const AGloamController* Pad = AGloamController::Find(Context);
	return !Pad || Pad->IsUsingPad();
}

float GloamKitLib::AimHelp(const UObject* Context)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(Context);
	return Game ? FMath::Clamp(Game->GetOptions().AimAssist, 0.f, 1.f) : 1.f;
}

bool GloamKitLib::IsBoss(const AGloamCreature* Who)
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	return Foe && Foe->IsBoss();
}

bool GloamKitLib::IsCommon(const AGloamCreature* Who)
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	return Foe && !Foe->IsBoss() && !Foe->IsElite();
}

bool GloamKitLib::CanBeMoved(const AGloamCreature* Who)
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	return Foe && !Foe->IsBoss() && GloamRules::Foe(Foe->GetKind()).Speed > 0.f;
}

FName GloamKitLib::MeshOr(const UObject* Context, FName Wanted, FName Fallback)
{
	UGloamAssets* Assets = UGloamAssets::Get(Context);
	return Assets && Assets->Find(Wanted).Mesh ? Wanted : Fallback;
}

FVector GloamKitLib::StopAtWall(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To)
{
	const UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	FHitResult Wall;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamKitWall), false, Caster ? Caster->GetOwner() : nullptr);
	if (World && World->LineTraceSingleByChannel(Wall, UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(To),
		ECC_Visibility, Params) && !Wall.bStartPenetrating)
	{
		return Flat(Wall.ImpactPoint);
	}
	return Flat(To);
}

int32 GloamKitLib::SmashAround(const UGloamSpellCaster* Caster, const FVector& At, float Radius)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
	return Mode ? Mode->SmashCircle(Flat(At), Radius, Caster->GetOwner()) : 0;
}

int32 GloamKitLib::SmashAlong(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To, float HalfWidth)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
	return Mode ? Mode->SmashLine(Flat(From), Flat(To), HalfWidth, Caster->GetOwner()) : 0;
}

TArray<AGloamCreature*> GloamKitLib::StrikeArc(UGloamSpellCaster* Caster, const FVector& Centre, const FVector& Direction,
	float Radius, float Degrees, const FGloamHit& Hit)
{
	TArray<AGloamCreature*> Struck;
	if (!Caster)
	{
		return Struck;
	}
	const FVector Middle = Flat(Centre);
	const FVector Way = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	SmashAround(Caster, Middle + Way * Radius * 0.55f, Radius * 0.55f);

	Caster->Gather(Middle, Radius, Struck);
	Struck.RemoveAll([Caster, &Middle, &Way, Degrees](const AGloamCreature* Each)
	{
		// Measured to the edge of the body, and a foe that stands on the hero's toes is always struck.
		const FVector Gap = Flat(Each->GetActorLocation()) - Middle;
		const float Distance = static_cast<float>(Gap.Size());
		const float Body = RadiusOf(Each);
		if (Distance > Body + 45.f)
		{
			const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>((Gap / Distance) | Way), -1.f, 1.f)));
			if (Off - FMath::RadiansToDegrees(FMath::Atan2(Body, Distance)) > Degrees * 0.5f)
			{
				return true;
			}
		}
		return !Caster->CanSee(Middle, Each);
	});
	FGloamHit Own = Hit;
	Own.Origin = Middle;
	for (AGloamCreature* Each : Struck)
	{
		if (IsValid(Each))
		{
			Strike(Caster, Each, Own);
		}
	}
	return Struck;
}

float GloamKitLib::Strike(UGloamSpellCaster* Caster, AGloamCreature* Victim, const FGloamHit& Hit, bool bForceCrit)
{
	if (!Caster || !IsValid(Victim) || !Victim->IsUp())
	{
		return 0.f;
	}
	FGloamHit Own = Hit;
	if (UGloamWickKit* Wick = Cast<UGloamWickKit>(Caster->GetKit()))
	{
		bForceCrit |= Wick->Sharpen(Victim, Own);
	}
	return Caster->Strike(Victim, Own, bForceCrit);
}

TArray<AGloamCreature*> GloamKitLib::StrikeRound(UGloamSpellCaster* Caster, const FVector& Centre, float Radius, const FGloamHit& Hit)
{
	if (!Caster)
	{
		return TArray<AGloamCreature*>();
	}
	if (!Cast<UGloamWickKit>(Caster->GetKit()))
	{
		return Caster->StrikeCircle(Flat(Centre), Radius, Hit);     // breaks things as well
	}
	// The Wickblade's blows are sharpened one by one.
	const FVector Middle = Flat(Centre);
	SmashAround(Caster, Middle, Radius);
	TArray<AGloamCreature*> Struck;
	Caster->Gather(Middle, Radius, Struck);
	Struck.RemoveAll([Caster, &Middle](const AGloamCreature* Each) { return !Caster->CanSee(Middle, Each); });
	FGloamHit Own = Hit;
	Own.Origin = Middle;
	for (AGloamCreature* Each : Struck)
	{
		if (IsValid(Each))
		{
			Strike(Caster, Each, Own);
		}
	}
	return Struck;
}

TArray<AGloamCreature*> GloamKitLib::FoesOnLine(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To, float HalfWidth)
{
	TArray<AGloamCreature*> Found;
	if (!Caster)
	{
		return Found;
	}
	const FVector Start = Flat(From);
	const FVector Finish = Flat(To);
	Caster->Gather((Start + Finish) * 0.5, static_cast<float>(FVector::Dist(Start, Finish)) * 0.5f + HalfWidth, Found);
	Found.RemoveAll([Caster, &Start, &Finish, HalfWidth](const AGloamCreature* Each)
	{
		const FVector Spot = Flat(Each->GetActorLocation());
		const FVector Near = FMath::ClosestPointOnSegment(Spot, Start, Finish);
		return FVector::Dist(Spot, Near) > HalfWidth + RadiusOf(Each) || !Caster->CanSee(Near, Each);
	});
	Found.Sort([&Start](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Start) < FVector::DistSquared2D(B.GetActorLocation(), Start);
	});
	return Found;
}

AGloamCreature* GloamKitLib::BestFoe(const UGloamSpellCaster* Caster, const FVector& From, const FVector& Direction, float Range, float MaxDegrees)
{
	if (!Caster)
	{
		return nullptr;
	}
	TArray<AGloamCreature*> Found;
	Caster->Gather(From, Range, Found);
	AGloamCreature* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AGloamCreature* Each : Found)
	{
		const FVector Gap = Flat(Each->GetActorLocation()) - Flat(From);
		const float Distance = static_cast<float>(Gap.Size());
		const float Off = Distance < 5.f ? 0.f
			: FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(static_cast<float>((Gap / Distance) | Direction), -1.f, 1.f)));
		if (Off > MaxDegrees)
		{
			continue;
		}
		const float Score = Off / 90.f + Distance / FMath::Max(Range, 1.f);
		if (Score < BestScore && Caster->CanSee(From, Each))
		{
			BestScore = Score;
			Best = Each;
		}
	}
	return Best;
}

bool GloamKitLib::Carry(AGloamCreature* Who, const FVector& Delta)
{
	UWorld* World = Who ? Who->GetWorld() : nullptr;
	if (!World || Delta.IsNearlyZero())
	{
		return false;
	}
	// Bodies in a crowd touch each other, so only the walls are asked.
	const FVector From = Who->GetActorLocation();
	const FVector To = From + FVector(Delta.X, Delta.Y, 0.0);
	FHitResult Wall;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamKitCarry), false, Who);
	if (World->SweepSingleByObjectType(Wall, UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(To), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(FMath::Min(RadiusOf(Who), 60.f)), Params)
		&& !Wall.bStartPenetrating)
	{
		return false;
	}
	const AGloamGameMode* Mode = AGloamGameMode::Get(Who);
	if (Mode && Mode->IsFloorReady() && Mode->IsWalkable(From) && !Mode->IsWalkable(To))
	{
		return false;
	}
	Who->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	return true;
}

FVector GloamKitLib::MeleeAim(const UGloamSpellCaster* Caster, float Reach)
{
	const AGloamWizard* Me = Caster ? Caster->GetWizard() : nullptr;
	if (!Me)
	{
		return FVector::ForwardVector;
	}
	const FVector Aim = Me->GetAim();
	const FVector Feet = FeetOf(Me);
	const AGloamCreature* Close = Cast<AGloamCreature>(Me->GetLocked());
	if (!Close || !Close->IsUp() || FVector::Dist2D(Close->GetActorLocation(), Feet) - RadiusOf(Close) > Reach + 90.f)
	{
		const float Help = AimHelp(Caster);
		if (!OnPad(Caster) || Help <= 0.f)
		{
			return Aim;
		}
		// A foe at the hero's elbow is meant even when the stick points past it.
		Close = BestFoe(Caster, Feet, Aim, Reach + 90.f, 100.f * Help);
	}
	const FVector Way = Close ? (FeetOf(Close) - Feet).GetSafeNormal2D() : FVector::ZeroVector;
	return Way.IsNearlyZero() ? Aim : Way;
}

FVector GloamKitLib::ShotAim(const UGloamSpellCaster* Caster, float Speed)
{
	const AGloamWizard* Me = Caster ? Caster->GetWizard() : nullptr;
	if (!Me)
	{
		return FVector::ForwardVector;
	}
	const FVector Aim = Me->GetAim();
	const float Help = AimHelp(Caster);
	const AActor* Target = Me->GetLocked() ? Me->GetLocked() : Me->GetAimTarget();
	if (!Target || Help <= 0.f || !OnPad(Caster))
	{
		return Aim;
	}
	// The stick points at a foe. The shot goes to where that foe will be.
	const FVector Feet = FeetOf(Me);
	const FVector There = FeetOf(Target);
	const float Flight = static_cast<float>(FVector::Dist(There, Feet)) / FMath::Max(Speed, 1.f);
	const FVector Way = (There + Flat(Target->GetVelocity()) * (Flight * Help) - Feet).GetSafeNormal2D();
	return (Way | Aim) > 0.9 ? Way : Aim;
}

AGloamCreature* GloamKitLib::Quarry(const UGloamSpellCaster* Caster, float Range, float MaxDegrees)
{
	const AGloamWizard* Me = Caster ? Caster->GetWizard() : nullptr;
	if (!Me)
	{
		return nullptr;
	}
	const FVector Feet = FeetOf(Me);
	for (AActor* Named : { Me->GetLocked(), Me->GetAimTarget() })
	{
		AGloamCreature* Each = Cast<AGloamCreature>(Named);
		if (Each && Each->IsUp() && GloamSides::IsFoe(Each) && FVector::Dist2D(Each->GetActorLocation(), Feet) < Range + RadiusOf(Each)
			&& Caster->CanSee(Feet, Each))
		{
			return Each;
		}
	}
	return BestFoe(Caster, Feet, Me->GetAim(), Range, MaxDegrees);
}

FVector GloamKitLib::Footing(const UObject* Context, const FVector& From, const FVector& Wanted)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(Context);
	if (Mode && Mode->IsFloorReady() && Mode->IsWalkable(From))
	{
		return Flat(Mode->ClampToFloor(Flat(From), Flat(Wanted)));
	}
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	FHitResult Wall;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamKitFooting), false);
	if (World && World->SweepSingleByObjectType(Wall, UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Wanted), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionShape::MakeSphere(32.f), Params) && !Wall.bStartPenetrating)
	{
		return Flat(Wall.Location);
	}
	return Flat(Wanted);
}

bool GloamKitLib::OpenBetween(const UObject* Context, const FVector& From, const FVector& To)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}
	FHitResult Wall;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamKitOpen), false);
	return !World->LineTraceSingleByObjectType(Wall, UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(To),
		FCollisionObjectQueryParams(ECC_WorldStatic), Params) || Wall.bStartPenetrating;
}

bool GloamKitLib::PlaceBeside(const UGloamSpellCaster* Caster, const AGloamCreature* Foe, const FVector& Way, FVector& OutSpot)
{
	static const float Turns[] = { 0.f, 30.f, -30.f, 60.f, -60.f, 95.f, -95.f, 135.f, -135.f, 180.f };
	if (!Caster || !Foe)
	{
		return false;
	}
	const FVector Heart = FeetOf(Foe);
	const FVector Side = Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const float Room = RadiusOf(Foe) + 34.f + 14.f;             // the hero's own half width and a hand's breadth
	const AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
	TArray<AGloamCreature*> Near;
	// First only places where nobody else stands, then any that the floor allows.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		for (const float Turn : Turns)
		{
			const FVector Wanted = Heart + FRotator(0.f, Turn, 0.f).RotateVector(Side) * Room;
			if ((Mode && Mode->IsFloorReady() && !Mode->IsWalkable(Wanted)) || !OpenBetween(Caster, Heart, Wanted))
			{
				continue;
			}
			const FVector Stand = Footing(Caster, Heart, Wanted);
			if (FVector::Dist2D(Stand, Wanted) > 22.0)
			{
				continue;
			}
			if (Pass == 0)
			{
				Near.Reset();
				Caster->Gather(Stand, 28.f, Near);
				Near.RemoveSingleSwap(const_cast<AGloamCreature*>(Foe));
				if (Near.Num() > 0)
				{
					continue;
				}
			}
			OutSpot = Stand;
			return true;
		}
	}
	return false;
}

FVector GloamKitLib::Steer(const UObject* Context, const FVector& From, const FVector& Way, float Ahead, bool bMirror)
{
	// Feels ahead, then to both sides, and takes the first way that is free.
	static const float Tries[7] = { 0.f, 35.f, -35.f, 70.f, -70.f, 105.f, -105.f };
	const AGloamGameMode* Mode = AGloamGameMode::Get(Context);
	const bool bMap = Mode && Mode->IsFloorReady();
	for (const float Angle : Tries)
	{
		const FVector Try = FRotator(0.f, bMirror ? -Angle : Angle, 0.f).RotateVector(Way);
		const FVector There = From + Try * Ahead;
		if ((!bMap || Mode->IsWalkable(There)) && OpenBetween(Context, From, There))
		{
			return Try;
		}
	}
	return Way;
}

void GloamKitLib::LookTo(AGloamWizard* Me, const FVector& Way)
{
	if (Me && !Way.IsNearlyZero())
	{
		Me->SetActorRotation(FRotator(0.0, Way.Rotation().Yaw, 0.0));
		Me->FaceFor(Way, 0.4f);
	}
}

FVector GloamKitLib::Muzzle(const UGloamSpellCaster* Caster, const FVector& Way)
{
	const FVector Feet = FeetOf(Caster ? Caster->GetWizard() : nullptr);
	const FVector Tip = Feet + Way * 48.f;
	// Pressed against a wall, a bolt must not start on its far side.
	return FVector::Dist2D(StopAtWall(Caster, Feet, Tip), Tip) < 2.0 ? Tip : Feet;
}

int32 GloamKitLib::DrawLoose(const UObject* Context, const FVector& From, float Reach, const FVector& To)
{
	UWorld* World = Context ? Context->GetWorld() : nullptr;
	int32 Moved = 0;
	if (World)
	{
		for (TActorIterator<AGloamPickup> It(World); It; ++It)
		{
			if (FVector::Dist2D(It->GetActorLocation(), From) < Reach)
			{
				It->PullTo(To);
				++Moved;
			}
		}
	}
	return Moved;
}

bool GloamKitLib::InTriangle(const FVector& Point, const FVector& A, const FVector& B, const FVector& C)
{
	const auto Side = [&Point](const FVector& From, const FVector& To)
	{
		return (To.X - From.X) * (Point.Y - From.Y) - (To.Y - From.Y) * (Point.X - From.X);
	};
	const double First = Side(A, B);
	const double Second = Side(B, C);
	const double Third = Side(C, A);
	const bool bLeft = First >= 0.0 && Second >= 0.0 && Third >= 0.0;
	const bool bRight = First <= 0.0 && Second <= 0.0 && Third <= 0.0;
	return bLeft || bRight;
}

const FGloamLensEffect& GloamKitLib::LensOf(const UGloamSpellCaster* Caster, EGloamSpell Spell)
{
	static const FGloamLensEffect Clear;
	return Caster ? Caster->LensOn(Spell) : Clear;
}

float GloamKitLib::AreaOf(const UGloamSpellCaster* Caster, EGloamSpell Spell)
{
	return FMath::Clamp(LensOf(Caster, Spell).AreaScale, 0.25f, 4.f);
}

float GloamKitLib::ArcOf(const UGloamSpellCaster* Caster, EGloamSpell Spell, float Degrees)
{
	return FMath::Min(Degrees * AreaOf(Caster, Spell), 360.f);
}

FGloamSpellNumbers GloamKitLib::NumbersOf(const UObject* Context, EGloamSpell Spell)
{
	const UGloamHero* Me = UGloamGameInstance::HeroOf(Context);
	return Me ? GloamRules::Tuned(Me->Data(), Spell, FMath::Max(Me->RankOf(Spell), 1)) : GloamRules::SpellNumbers(Spell, 1);
}

// ---------------------------------------------------------------- Root

AGloamKitThing::AGloamKitThing()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	SetCanBeDamaged(false);
}

USceneComponent* AGloamKitThing::AddBody(FName MeshName, const FLinearColor& Colour, float Glow, const FVector& Scale)
{
	USceneComponent* Joint = NewObject<USceneComponent>(this);
	Joint->SetupAttachment(GetRootComponent());
	Joint->SetRelativeScale3D(Scale);
	Joint->RegisterComponent();
	AddInstanceComponent(Joint);

	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(Joint);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCanEverAffectNavigation(false);
	Part->SetCastShadow(false);
	Part->RegisterComponent();
	AddInstanceComponent(Part);
	if (UGloamAssets* Assets = UGloamAssets::Get(this))
	{
		Assets->Dress(Part, MeshName);
	}
	if (Glow >= 0.f)
	{
		UGloamSpellCaster::Tint(Part, Colour, Glow);
	}
	BodyJoints.Add(Joint);
	return Joint;
}

AGloamWizard* AGloamKitThing::Wielder() const
{
	const UGloamSpellCaster* From = Source();
	return From ? From->GetWizard() : nullptr;
}

void AGloamKitThing::LayChain(int32 First, const FVector& From, const FVector& To, float Sag)
{
	const int32 Links = BodyJoints.Num() - First;
	if (Links <= 0)
	{
		return;
	}
	const FVector Along = To - From;
	const FQuat Lay = Along.ToOrientationQuat();
	for (int32 Index = 0; Index < Links; ++Index)
	{
		if (USceneComponent* Link = BodyJoints[First + Index])
		{
			const float Part = (Index + 0.5f) / Links;
			const FVector Spot = From + Along * Part - FVector(0.0, 0.0, FMath::Sin(Part * UE_PI) * Sag);
			Link->SetWorldLocationAndRotation(Spot, Lay * FQuat(FVector::ForwardVector, (Index % 2) * UE_HALF_PI));
		}
	}
}

// ---------------------------------------------------------------- Bolts

AGloamBarb::AGloamBarb()
{
	InitialLifeSpan = 5.f;
}

AGloamBarb* AGloamBarb::Shoot(UGloamSpellCaster* InCaster, const FGloamBarbPlan& InPlan, AGloamCreature* Skip)
{
	if (!InCaster)
	{
		return nullptr;
	}
	FGloamBarbPlan Changed;
	if (UGloamSecondHand::Fletch(InCaster, InPlan, Changed))    // a knot of the second calling: it does not come here again with it
	{
		return Shoot(InCaster, Changed, Skip);
	}
	const FVector Way = InPlan.Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector At(InPlan.From.X, InPlan.From.Y, GloamKitActorsLocal::BarbHeight);
	AGloamBarb* Bolt = GloamKitLib::Spawn<AGloamBarb>(InCaster->GetWorld(), At, Way.Rotation());
	if (!Bolt)
	{
		return nullptr;
	}
	Bolt->SourceCaster = InCaster;
	Bolt->Plan = InPlan;
	Bolt->Plan.Direction = Way;
	if (Skip)
	{
		Bolt->Hurt.Add(Skip);
	}
	const bool bLoud = InPlan.bSureCrit || InPlan.bFromFoe || InPlan.Size > 1.2f;
	// Plain iron keeps its own colour. A lens or a strong shot shows in the element of the hit.
	const bool bCharged = bLoud || InPlan.Hit.Element != EGloamElement::Force;
	const EGloamElement Shown = InPlan.Hit.Element != EGloamElement::Force ? InPlan.Hit.Element : EGloamElement::Ember;
	const FLinearColor Colour = bCharged ? GloamElementColour(Shown) : InPlan.Colour;
	const float Glow = InPlan.Mesh.IsNone() && bCharged ? 6.f : InPlan.Glow;
	USceneComponent* Shaft = Bolt->AddBody(InPlan.Mesh.IsNone() ? FName(TEXT("SM_FxShard")) : InPlan.Mesh, Colour, Glow, InPlan.MeshScale * InPlan.Size);
	if (bCharged || InPlan.bTrail)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Bolt))
		{
			Fx->Trail(bCharged ? UGloamSpellCaster::MoteOf(Shown) : EGloamMote::Glint, Shaft, bLoud ? 60.f : 34.f, 0.8f, bCharged ? Colour : FLinearColor::White);
		}
	}
	InCaster->Remember(Bolt);
	return Bolt;
}

void AGloamBarb::Split(const FVector& At, AGloamCreature* Struck)
{
	if (bSplitDone || Plan.SplitShare <= 0.f || !Source())
	{
		return;
	}
	bSplitDone = true;
	for (int32 Index = -1; Index <= 1; ++Index)
	{
		FGloamBarbPlan Child = Plan;
		Child.From = At;
		Child.Direction = FRotator(0.f, Index * 32.f, 0.f).RotateVector(Plan.Direction);
		Child.Range = 520.f;
		Child.Pierce = 0;
		Child.Size = Plan.Size * 0.7f;
		Child.Hit.Amount *= Plan.SplitShare;
		Child.SplitShare = 0.f;
		Child.FocusPerHit = 0.f;
		Child.bSureCrit = false;
		Child.bReturns = false;
		Child.OnHit = nullptr;
		Child.OnEnd = nullptr;
		Child.Scale = nullptr;
		AGloamBarb::Shoot(Source(), Child, Struck);
	}
}

void AGloamBarb::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	if (!From || !Me)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);

	Age += DeltaTime;
	const FVector Here = GetActorLocation();
	float Stride = Plan.Speed * GloamSunk::ShotShare(Here) * DeltaTime;
	bool bEnd = false;
	if (bHoming)
	{
		// Back to the hero, over everything that stands in between.
		const FVector Gap = GloamKitLib::FeetOf(Me) - GloamKitLib::Flat(Here);
		const float Distance = static_cast<float>(Gap.Size());
		Plan.Direction = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, Plan.Direction);
		bEnd = Distance <= Stride + 45.f;
		Stride = FMath::Min(Stride, Distance);
	}
	else
	{
		Stride = FMath::Min(Stride, Plan.Range - Flown);
		bEnd = Flown + Stride >= Plan.Range - 0.1f;
	}
	FVector To = Here + Plan.Direction * Stride;

	bool bWall = false;
	if (!bHoming)
	{
		FHitResult Wall;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamBarb), false, From->GetOwner());
		Params.AddIgnoredActor(this);
		if (GetWorld()->SweepSingleByChannel(Wall, Here, To, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(6.f), Params))
		{
			To = Wall.bStartPenetrating ? Here : FVector(Wall.Location);
			bWall = true;
			bEnd = true;
		}
	}

	TArray<AGloamCreature*> Found;
	From->Gather((Here + To) * 0.5, Stride * 0.5f + Plan.Width, Found);
	const FVector Start = GloamKitLib::Flat(Here);
	const FVector Finish = GloamKitLib::Flat(To);
	const float Width = Plan.Width;
	Found.RemoveAll([this, &Start, &Finish, Width](const AGloamCreature* Each)
	{
		return Hurt.Contains(Each) || FMath::PointDistToSegment(GloamKitLib::Flat(Each->GetActorLocation()), Start, Finish)
			> Width + GloamKitLib::RadiusOf(Each);
	});
	Found.Sort([&Start](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Start) < FVector::DistSquared2D(B.GetActorLocation(), Start);
	});

	UGloamFx* Fx = UGloamFx::Get(this);
	bool bSpent = false;
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		Hurt.Add(Each);
		FVector Near = FMath::ClosestPointOnSegment(GloamKitLib::Flat(Each->GetActorLocation()), Start, Finish);
		Near.Z = Here.Z;
		FGloamHit Hit = Plan.Hit;
		Hit.Origin = Start - Plan.Direction * 40.f;
		Hit.Amount *= Plan.Scale ? Plan.Scale(Each) : 1.f;
		GloamKitLib::Strike(From, Each, Hit, Plan.bSureCrit);
		if (IsActorBeingDestroyed())
		{
			return;                                            // the hit ended the fight and cleared the field
		}
		if (Plan.OnHit)
		{
			Plan.OnHit(Each, Near);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
		if (Plan.FocusPerHit > 0.f)
		{
			From->GainMana(Plan.FocusPerHit);
		}
		if (Fx)
		{
			Fx->Sparks(Near, -Plan.Direction, 4, Plan.Hit.Element);
			Fx->Motes(EGloamMote::Splinter, Near, -Plan.Direction, 4, 260.f, 0.6f, 0.7f);
		}
		Split(Near, Each);
		if (bHoming)
		{
			continue;                                          // nothing stops it on the way home
		}
		if (Plan.Pierce-- <= 0)
		{
			To = Near;
			bEnd = true;
			bSpent = true;
			break;
		}
	}
	if (IsActorBeingDestroyed())
	{
		return;
	}

	SetActorLocationAndRotation(To, Plan.Direction.Rotation());
	if (Plan.Roll != 0.f && BodyJoints.Num() > 0 && BodyJoints[0])
	{
		BodyJoints[0]->SetRelativeRotation(FRotator(0.f, FMath::Fmod(Age * Plan.Roll, 360.f), 0.f));
	}
	Flown += Stride;
	if (!bEnd)
	{
		return;
	}
	if (bWall)
	{
		GloamKitLib::SmashAround(From, To, 34.f);
	}
	if (Plan.bReturns && !bHoming)
	{
		bHoming = true;
		Hurt.Reset();
		return;
	}
	if (Fx && (bWall || bSpent))
	{
		Fx->Motes(bWall ? EGloamMote::Chip : EGloamMote::Splinter, To, -Plan.Direction, 5, 220.f, 0.7f, 0.7f);
	}
	if (Plan.OnEnd)
	{
		const TFunction<void(const FVector&)> Last = MoveTemp(Plan.OnEnd);
		Plan.OnEnd = nullptr;
		Last(To);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
	Destroy();
}

// ---------------------------------------------------------------- Harpoon

void AGloamHarpoon::Show(UGloamSpellCaster* InCaster, const FVector& From, const FVector& To, AGloamCreature* Pinned, float Seconds,
	EGloamElement InLook)
{
	if (!InCaster)
	{
		return;
	}
	const FVector Along = (To - From).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	AGloamHarpoon* Spear = GloamKitLib::Spawn<AGloamHarpoon>(InCaster->GetWorld(), FVector(From.X, From.Y, 80.0), Along.Rotation());
	if (!Spear)
	{
		return;
	}
	Spear->SourceCaster = InCaster;
	Spear->Start = FVector(From.X, From.Y, 80.0);
	Spear->Tip = FVector(To.X, To.Y, 80.0);
	Spear->Way = Along;
	Spear->Held = Pinned;
	Spear->Stays = Pinned ? FMath::Max(Seconds, 0.3f) : 0.45f;
	Spear->Look = InLook;
	Spear->AddBody(TEXT("SM_FxShard"), GloamElementColour(InLook), 5.f, FVector(8.0, 1.6, 1.6));
	Spear->AddBody(TEXT("SM_FxShard"), GloamKitActorsLocal::Iron, 0.4f, FVector(0.05, 0.5, 0.5));   // the cable, stretched below
	InCaster->Remember(Spear);
}

void AGloamHarpoon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	const AGloamCreature* Victim = Held.Get();
	const bool bLetGo = Age > Stays || !Wielder() || (Held.IsStale() || (Victim && !Victim->IsUp()));
	if (bLetGo || BodyJoints.Num() < 2 || !BodyJoints[0] || !BodyJoints[1])
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(Tip, FVector::UpVector, 4, Look);
		}
		Destroy();
		return;
	}
	const FVector Point = Victim ? FVector(Victim->GetActorLocation().X, Victim->GetActorLocation().Y, 80.0) : Tip;
	Tip = Point;
	// It trembles while it holds. The cable runs to the floor behind, not to the hero, who is free to run.
	const float Shiver = Victim ? FMath::Sin(Age * 70.f) * 2.5f * FMath::Clamp(1.f - Age, 0.f, 1.f) : 0.f;
	BodyJoints[0]->SetWorldLocationAndRotation(Point - Way * 62.f + FVector(0.0, 0.0, 22.0),
		(Way.Rotation() + FRotator(-16.f + Shiver, Shiver, 0.f)));
	const FVector Tail = Point - Way * 135.f + FVector(0.0, 0.0, 42.0);
	const FVector Ground = Point - Way * FMath::Min(420.f, static_cast<float>(FVector::Dist(Start, Point))) + FVector(0.0, 0.0, 6.0 - 80.0);
	const FVector Rope = Ground - Tail;
	const double Length = FMath::Max(Rope.Size(), 1.0);
	BodyJoints[1]->SetWorldLocationAndRotation((Ground + Tail) * 0.5, Rope.Rotation());
	BodyJoints[1]->SetWorldScale3D(FVector(Length / 20.0, 0.45, 0.45));
}

// ---------------------------------------------------------------- Snare

void AGloamSnare::Set(UGloamSpellCaster* InCaster, const FGloamSnarePlan& InPlan)
{
	SourceCaster = InCaster;
	Plan = InPlan;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		AddBody(TEXT("SM_FxShard"), GloamKitActorsLocal::Steel, 0.8f, FVector(2.8, 1.8, 1.2));
	}
	AddBody(TEXT("SM_FxShell"), GloamElementColour(Plan.Hit.Element), 5.f, FVector(0.16));     // the bait light in the middle
}

void AGloamSnare::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const EGloamElement Look = Plan.Hit.Element;
	Age += DeltaTime;
	StageTime += DeltaTime;
	Pulse -= DeltaTime;
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	UGloamFx* Fx = UGloamFx::Get(this);

	// Teeth lie flat while it waits, and stand up when it shuts.
	const float Opening = FMath::Clamp(Age / 0.25f, 0.f, 1.f);
	const float Shut = Stage == 2 ? FMath::Clamp(StageTime / 0.07f, 0.f, 1.f) : 0.f;
	const float Fade = Stage == 2 ? 1.f - FMath::Clamp((StageTime - 0.6f) / 0.5f, 0.f, 1.f) : 1.f;
	const float Ring = Plan.Radius * (Stage == 2 ? FMath::Lerp(0.55f, 0.32f, Shut) : 0.55f * Opening);
	for (int32 Index = 0; Index < BodyJoints.Num(); ++Index)
	{
		if (!BodyJoints[Index])
		{
			continue;
		}
		if (Index == BodyJoints.Num() - 1)
		{
			const float Beat = 0.16f + 0.05f * FMath::Sin(Age * 6.f);
			BodyJoints[Index]->SetRelativeLocation(FVector(0.0, 0.0, 16.0));
			BodyJoints[Index]->SetRelativeScale3D(FVector(FMath::Max(Beat * Fade, 0.001f)));
			continue;
		}
		const float Yaw = Index * 45.f + (Stage == 1 ? StageTime * 500.f : 0.f);
		const FVector Out = FRotator(0.f, Yaw, 0.f).Vector();
		BodyJoints[Index]->SetRelativeLocationAndRotation(Out * Ring + FVector(0.0, 0.0, 10.0 + 34.0 * Shut),
			FRotator(8.f + 100.f * Shut, Yaw, 0.f));
		BodyJoints[Index]->SetRelativeScale3D(FVector(2.8, 1.8, 1.2) * FMath::Max(Fade * (1.f + Shut * 0.9f), 0.001f));
	}

	if (Stage == 0)
	{
		if (Pulse <= 0.f && Fx)
		{
			Pulse = 1.1f;
			Fx->Ring(At, Plan.Radius, 0.5f, Look);   // shows how far it reaches
		}
		if (Age > Plan.Seconds)
		{
			if (Fx)
			{
				Fx->Motes(EGloamMote::Chip, At + FVector(0.0, 0.0, 15.0), FVector::UpVector, 6, 160.f, 0.7f, 0.7f);
			}
			Destroy();
			return;
		}
		if (Age < 0.3f)
		{
			return;
		}
		TArray<AGloamCreature*> Near;
		From->Gather(At, Plan.Radius * 0.6f, Near);
		if (Near.Num() == 0)
		{
			return;
		}
		if (Plan.PullRadius > 0.f)
		{
			// Everything around is reeled in first; the jaws wait for it.
			Stage = 1;
			StageTime = 0.f;
			TArray<AGloamCreature*> Around;
			From->Gather(At, Plan.PullRadius, Around);
			for (AGloamCreature* Each : Around)
			{
				if (!IsValid(Each) || !From->CanSee(At, Each))
				{
					continue;
				}
				FGloamHit Tug;
				Tug.Element = EGloamElement::Force;
				Tug.Origin = At;
				Tug.PushSpeed = -2600.f;
				if (Fx)
				{
					Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(Each->GetActorLocation()), 5.f, 0.25f, Look);
				}
				Each->TakeHit(Tug, From->GetOwner());
			}
			GloamKitLib::Say(this, EGloamCue::AnchorHit, At, 1.4f);
			return;
		}
		Snap();
		return;
	}
	if (Stage == 1)
	{
		if (StageTime >= 0.34f)
		{
			Snap();
		}
		return;
	}
	if (StageTime > 1.1f)
	{
		Destroy();
	}
}

void AGloamSnare::Snap()
{
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		return;
	}
	Stage = 2;
	StageTime = 0.f;
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(UGloamSpellCaster::Raised(At), Plan.Radius, Plan.Hit.Element, 0.9f);
		Fx->Ring(At, Plan.Radius, 0.14f, Plan.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 22, 420.f, 0.7f);
		Fx->Scar(At, Plan.Radius * 0.7f, Plan.Hit.Element);
	}
	GloamKitLib::Say(this, EGloamCue::SnareSnap, At);
	Plan.Hit.Amount *= UGloamCrossHand::SnareShare(From, Age);  // it shuts only once
	const TArray<AGloamCreature*> Struck = GloamKitLib::StrikeRound(From, At, Plan.Radius, Plan.Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	for (AGloamCreature* Each : Struck)
	{
		if (IsValid(Each) && Each->IsUp())
		{
			Each->Root(Plan.RootSeconds);
			if (Plan.WeakenShare > 0.f)
			{
				Each->Weaken(Plan.WeakenShare, 4.f);
			}
		}
	}
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.12f);
	}
	GloamKitLib::Buzz(this, 0.25f, 0.08f);
}

// ---------------------------------------------------------------- Smoke

void AGloamSmoke::Puff(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, float InScorch, EGloamElement InLook)
{
	SourceCaster = InCaster;
	Reach = InRadius;
	TimeLeft = InSeconds;
	Scorch = InScorch;
	Look = InLook;
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Mark = Fx->Pool(At, Reach, TimeLeft, Look);
		bMarked = true;
		Fx->Ring(At, Reach, 0.3f, Look);
		Fx->Motes(EGloamMote::Smoke, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 60, Reach * 1.2f, 1.f, 2.4f, GloamKitActorsLocal::SmokeTint);
		Fx->Motes(EGloamMote::Spark, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 14, 420.f, 0.9f);
	}
}

bool AGloamSmoke::Covers(const FVector& At) const
{
	return TimeLeft > 0.f && FVector::Dist2D(GetActorLocation(), At) <= Reach;
}

void AGloamSmoke::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	TimeLeft -= DeltaTime;
	if (!From || TimeLeft <= 0.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	const FVector At = GloamKitLib::Flat(GetActorLocation());

	Billow -= DeltaTime;
	if (Billow <= 0.f)
	{
		// Thickest at the rim, so the hero inside stays easy to see.
		Billow = 0.09f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Reach * FMath::Sqrt(FMath::FRandRange(0.35f, 1.f)));
				Fx->Motes(EGloamMote::Smoke, At + Out + FVector(0.0, 0.0, 25.0), FVector::UpVector, 3, 70.f, 0.8f, 2.2f, GloamKitActorsLocal::SmokeTint);
			}
			if (Scorch > 0.f)
			{
				const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Reach * FMath::FRand());
				Fx->Motes(UGloamSpellCaster::MoteOf(Look), At + Out + FVector(0.0, 0.0, 15.0), FVector::UpVector, 2, 140.f, 0.5f);
			}
		}
	}

	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat = 0.25f;
		TArray<AGloamCreature*> Inside;
		From->Gather(At, Reach, Inside);
		for (AGloamCreature* Each : Inside)
		{
			Each->Weaken(0.4f, 0.4f);
			if (AGloamFoe* Foe = Cast<AGloamFoe>(Each))
			{
				if (Foe->IsAwake())
				{
					Foe->DrawTo(this, 0.45f);                  // it strikes at the smoke; bosses see through it
				}
			}
		}
	}

	ScorchBeat -= DeltaTime;
	if (Scorch > 0.f && ScorchBeat <= 0.f)
	{
		ScorchBeat = 0.5f;
		FGloamHit Hit;
		Hit.Amount = Scorch;
		Hit.Element = Look;
		From->StrikeCircle(At, Reach, Hit);
	}
}

void AGloamSmoke::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bMarked)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->EndPool(Mark);
		}
		bMarked = false;
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Gulls

void AGloamGullFlock::Release(UGloamSpellCaster* InCaster, const FGloamFlockPlan& InPlan)
{
	SourceCaster = InCaster;
	Plan = InPlan;
	TimeLeft = Plan.Seconds;
	const FVector Home = GloamKitLib::Flat(GetActorLocation());
	const FName Look = GloamKitLib::MeshOr(this, TEXT("SM_Gull"), TEXT("SM_HeronWing"));
	const bool bCharged = Plan.Hit.Element != EGloamElement::Force;      // Storm Gulls, or a lens: then they glow
	const FLinearColor Tint = GloamElementColour(Plan.Hit.Element);
	Birds.Reserve(Plan.Birds);
	for (int32 Index = 0; Index < Plan.Birds; ++Index)
	{
		FGloamGull& Bird = Birds.AddDefaulted_GetRef();
		Bird.Joint = AddBody(Look, Tint, bCharged ? 1.6f : -1.f, FVector(0.9));
		const FVector Out = FRotator(0.f, Index * 360.f / FMath::Max(Plan.Birds, 1), 0.f).Vector();
		Bird.At = Home + Out * 40.f + FVector(0.0, 0.0, 120.0);
		Bird.Speed = Out * 520.f + FVector(0.0, 0.0, 480.0);
		Bird.Rest = 0.35f + Index * 0.09f;                     // one after another, not as one block
		Bird.Phase = Index * 1.7f;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Feather, Home + FVector(0.0, 0.0, 120.0), FVector::UpVector, 24, 340.f, 1.f);
	}
}

void AGloamGullFlock::FindPrey(FGloamGull& Bird, const FVector& Home) const
{
	const UGloamSpellCaster* From = Source();
	if (!From)
	{
		return;
	}
	TArray<AGloamCreature*> Found;
	From->Gather(Home, Plan.Reach, Found);
	AGloamCreature* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AGloamCreature* Each : Found)
	{
		// Awake foes first; each bird has its own taste, so the flock spreads out.
		const AGloamFoe* Foe = Cast<AGloamFoe>(Each);
		const float Score = static_cast<float>(FVector::Dist2D(Each->GetActorLocation(), Bird.At)) * FMath::FRandRange(0.5f, 1.5f)
			+ (Foe && !Foe->IsAwake() ? 2000.f : 0.f);
		if (Score < BestScore && From->CanSee(Home, Each))
		{
			BestScore = Score;
			Best = Each;
		}
	}
	Bird.Prey = Best;
	Bird.Chase = 0.f;
}

void AGloamGullFlock::Peck(const FVector& From, AGloamCreature* Victim)
{
	UGloamSpellCaster* Hand = Source();
	if (!Hand || !IsValid(Victim))
	{
		return;
	}
	const FVector At = Victim->GetActorLocation();
	FGloamHit Hit = Plan.Hit;
	Hit.Origin = From;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Sparks(At, FVector::UpVector, 4, Hit.Element);
		Fx->Motes(EGloamMote::Feather, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 2, 160.f, 0.9f, 0.8f);
	}
	int32 Kills = 0;
	Hand->Strike(Victim, Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	Kills += IsValid(Victim) && Victim->IsUp() ? 0 : 1;

	if (Plan.bStorm)
	{
		TArray<AGloamCreature*> Near;
		Hand->Gather(At, 420.f, Near);
		AGloamCreature* Next = nullptr;
		double Closest = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Near)
		{
			const double Gap = FVector::DistSquared2D(Each->GetActorLocation(), At);
			if (Each != Victim && Gap < Closest && Hand->CanSee(At, Each))
			{
				Closest = Gap;
				Next = Each;
			}
		}
		if (Next)
		{
			if (Fx)
			{
				Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(Next->GetActorLocation()), 9.f, 0.16f, Hit.Element);
			}
			Hit.Origin = At;
			Hit.Amount *= Hand->PowerShare(EGloamPower::StormGulls);
			Hand->Strike(Next, Hit);
			if (IsActorBeingDestroyed())
			{
				return;
			}
			Kills += IsValid(Next) && Next->IsUp() ? 0 : 1;
		}
	}
	if (Plan.bLonger)
	{
		TimeLeft += static_cast<float>(Kills);
	}
}

void AGloamGullFlock::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamWizard* Me = Wielder();
	Age += DeltaTime;
	TimeLeft -= DeltaTime;
	if (!Me || TimeLeft <= -0.9f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source(), this);
	const float Step = FMath::Min(DeltaTime, 0.05f);
	const FVector Home = GloamKitLib::FeetOf(Me);
	const bool bLeaving = TimeLeft <= 0.f;
	CryLeft -= DeltaTime;
	if (CryLeft <= 0.f && !bLeaving)
	{
		CryLeft = FMath::FRandRange(1.1f, 2.4f);
		GloamKitLib::Say(this, EGloamCue::GullCry, Home, FMath::FRandRange(0.9f, 1.15f));
	}

	for (int32 Index = 0; Index < Birds.Num(); ++Index)
	{
		FGloamGull& Bird = Birds[Index];
		Bird.Rest -= Step;
		AGloamCreature* Prey = Bird.Prey.Get();
		if (Prey && (!Prey->IsUp() || Bird.Chase > 1.6f || bLeaving))
		{
			Prey = nullptr;
			Bird.Prey.Reset();
			Bird.Rest = FMath::Max(Bird.Rest, 0.2f);
		}
		if (!Prey && Bird.Rest <= 0.f && !bLeaving)
		{
			FindPrey(Bird, Home);
			Prey = Bird.Prey.Get();
			if (!Prey)
			{
				Bird.Rest = 0.35f;
			}
		}

		FVector Goal;
		float Pace = 560.f;
		float Grip = 4.f;
		if (bLeaving)
		{
			Goal = Bird.At + FVector(Bird.Speed.X, Bird.Speed.Y, 0.0).GetSafeNormal() * 300.f + FVector(0.0, 0.0, 420.0);
			Pace = 900.f;
		}
		else if (Prey)
		{
			Bird.Chase += Step;
			Goal = Prey->GetActorLocation() + FVector(0.0, 0.0, 25.0);
			Pace = 1250.f;
			Grip = 9.f;
		}
		else
		{
			// Wide loose circles above the hero, every other bird the other way round.
			const float Turn = Age * (Index % 2 == 0 ? 1.5f : -1.2f) + Bird.Phase;
			const float Reach = 190.f + 60.f * FMath::Sin(Age * 0.8f + Bird.Phase);
			Goal = Home + FVector(FMath::Cos(Turn) * Reach, FMath::Sin(Turn) * Reach, 235.0 + 35.0 * FMath::Sin(Age * 1.3f + Bird.Phase));
		}
		const FVector Want = (Goal - Bird.At).GetSafeNormal() * FMath::Min(Pace, static_cast<float>((Goal - Bird.At).Size()) * 6.f + 120.f);
		const FVector Before = Bird.Speed;
		Bird.Speed = FMath::Lerp(Bird.Speed, Want, 1.0 - FMath::Exp(-static_cast<double>(Step * Grip)));
		const FVector Old = Bird.At;
		Bird.At += Bird.Speed * Step;
		Bird.At.Z = FMath::Max(Bird.At.Z, 30.0);

		const float Bend = static_cast<float>(FVector::CrossProduct(Before.GetSafeNormal2D(), Bird.Speed.GetSafeNormal2D()).Z) / FMath::Max(Step, 0.001f);
		Bird.Roll = FMath::FInterpTo(Bird.Roll, FMath::Clamp(Bend * 14.f, -65.f, 65.f), Step, 6.f);
		if (Bird.Joint)
		{
			// One mesh, so the wing beat is a quick squeeze in width with a nod of the body.
			const float Flap = FMath::Sin(Age * (Prey ? 30.f : 17.f) + Bird.Phase);
			FRotator Facing = Bird.Speed.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector).Rotation();
			Facing.Pitch = FMath::Clamp(Facing.Pitch, -60.0, 60.0);
			Facing.Roll = Bird.Roll + Flap * 5.f;
			BodyJoints[Index]->SetWorldLocationAndRotation(Bird.At + FVector(0.0, 0.0, Flap * -4.0), Facing);
			const float Size = 0.9f * FMath::Clamp(Age * 4.f, 0.05f, 1.f) * FMath::Clamp((TimeLeft + 0.9f) * 2.f, 0.02f, 1.f);
			BodyJoints[Index]->SetWorldScale3D(FVector(Size, Size * (0.86f + 0.16f * Flap), Size * (1.f + 0.3f * FMath::Abs(Flap))));
		}

		if (Prey)
		{
			const FVector Near = FMath::ClosestPointOnSegment(Prey->GetActorLocation(), Old, Bird.At);
			if (FVector::Dist2D(Near, Prey->GetActorLocation()) < GloamKitLib::RadiusOf(Prey) + 34.f
				&& FMath::Abs(Near.Z - Prey->GetActorLocation().Z) < 130.0)
			{
				Bird.Prey.Reset();
				Bird.Rest = FMath::FRandRange(0.55f, 0.95f);
				Bird.Speed = FVector(Bird.Speed.X * 0.5, Bird.Speed.Y * 0.5, 620.0);   // up and away again
				Peck(Old, Prey);
				if (IsActorBeingDestroyed())
				{
					return;
				}
			}
		}
	}
}

// ---------------------------------------------------------------- Barb Rain

void AGloamBarbRain::Pour(UGloamSpellCaster* InCaster, const FGloamRainPlan& InPlan)
{
	SourceCaster = InCaster;
	Plan = InPlan;
	TimeLeft = Plan.Seconds;
	Beat = 0.05f;
	constexpr int32 Barbs = 26;
	Falling.SetNum(Barbs);
	for (int32 Index = 0; Index < Barbs; ++Index)
	{
		AddBody(TEXT("SM_FxShard"), GloamElementColour(Plan.Hit.Element), 5.f, FVector(4.2, 0.8, 0.8));
		DropAgain(Index, FMath::FRandRange(200.f, 1100.f));
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Mark = Fx->Pool(GloamKitLib::Flat(GetActorLocation()), Plan.Radius, TimeLeft, Plan.Hit.Element);
		bMarked = true;
	}
	UGloamWetGround::PuddleLaid(this, Plan.Radius, Plan.Hit.Element, true);
}

void AGloamBarbRain::DropAgain(int32 Index, float Head)
{
	const FVector Out = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * (Plan.Radius * FMath::Sqrt(FMath::FRand()));
	Falling[Index].Spot = Out;
	Falling[Index].Height = Head;
}

void AGloamBarbRain::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	TimeLeft -= DeltaTime;
	if (!From || TimeLeft <= 0.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	UGloamFx* Fx = UGloamFx::Get(this);
	FVector At = GloamKitLib::Flat(GetActorLocation());

	if (Plan.bFollows)
	{
		TArray<AGloamCreature*> Near;
		From->Gather(At, 900.f, Near);
		const AGloamCreature* Best = nullptr;
		double Closest = TNumericLimits<double>::Max();
		for (const AGloamCreature* Each : Near)
		{
			const double Gap = FVector::DistSquared2D(Each->GetActorLocation(), At);
			if (Gap < Closest)
			{
				Closest = Gap;
				Best = Each;
			}
		}
		if (Best)
		{
			const FVector Way = GloamKitLib::Flat(Best->GetActorLocation()) - At;
			At += Way.GetClampedToMaxSize(330.f * DeltaTime);
			SetActorLocation(At);
			if (Fx && bMarked)
			{
				Fx->MovePool(Mark, At);
			}
		}
	}

	// The barbs come in from the upper right of the screen, all at the same slant.
	const FVector Slant = FVector(0.32, 0.32, 1.0);
	const FRotator Point = (-Slant).Rotation();
	int32 Landed = 0;
	for (int32 Index = 0; Index < Falling.Num() && Index < BodyJoints.Num(); ++Index)
	{
		FFalling& Each = Falling[Index];
		Each.Height -= 2600.f * DeltaTime;
		if (Each.Height <= 0.f)
		{
			if (Fx && Landed < 3)
			{
				++Landed;
				const FVector Spot = At + Each.Spot + FVector(0.0, 0.0, 8.0);
				Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Spot, FVector::UpVector, 3, 240.f, 0.7f, 0.9f);
				Fx->Motes(EGloamMote::Dust, Spot, FVector::UpVector, 1, 90.f, 0.8f);
			}
			DropAgain(Index, FMath::FRandRange(650.f, 1000.f));
		}
		if (BodyJoints[Index])
		{
			BodyJoints[Index]->SetRelativeLocationAndRotation(Each.Spot + Slant * Each.Height, Point);
			BodyJoints[Index]->SetVisibility(Each.Height < 950.f, true);
		}
	}

	CueLeft -= DeltaTime;
	if (CueLeft <= 0.f)
	{
		CueLeft = 0.6f;
		GloamKitLib::Say(this, EGloamCue::BarbRain, At, FMath::FRandRange(0.92f, 1.08f));
	}
	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat += Plan.Every;
		const TArray<AGloamCreature*> Struck = GloamKitLib::StrikeRound(From, At, Plan.Radius, Plan.Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
		if (Plan.bSlows)
		{
			FGloamHit Cold;                                     // no harm, only the chill
			Cold.Element = EGloamElement::Brine;
			for (AGloamCreature* Each : Struck)
			{
				if (IsValid(Each) && Each->IsUp())
				{
					Cold.Origin = At;
					Each->TakeHit(Cold, From->GetOwner());
				}
			}
		}
		if (AGloamWizard* Me = Wielder())
		{
			Me->Shake(0.07f);
		}
	}
}

void AGloamBarbRain::EndPlay(const EEndPlayReason::Type Reason)
{
	if (bMarked)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->EndPool(Mark);
		}
		bMarked = false;
	}
	Super::EndPlay(Reason);
}

// ---------------------------------------------------------------- Anchor

AGloamAnchor* AGloamAnchor::Throw(UGloamSpellCaster* InCaster, const FGloamAnchorPlan& InPlan)
{
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	if (!Me)
	{
		return nullptr;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	AGloamAnchor* Hookd = GloamKitLib::Spawn<AGloamAnchor>(InCaster->GetWorld(), Feet);
	if (!Hookd)
	{
		return nullptr;
	}
	Hookd->SourceCaster = InCaster;
	Hookd->Plan = InPlan;
	Hookd->Plan.Direction = InPlan.Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Hookd->Head = Feet;
	Hookd->Goal = GloamKitLib::StopAtWall(InCaster, Feet, Feet + Hookd->Plan.Direction * InPlan.Length);
	Hookd->AddBody(GloamKitLib::MeshOr(InCaster, TEXT("SM_HeldAnchorHook"), TEXT("SM_FxLodestar")), GloamKitActorsLocal::Iron, -1.f, FVector(0.85));
	for (int32 Index = 0; Index < 16; ++Index)
	{
		Hookd->AddBody(TEXT("SM_FxShard"), GloamKitActorsLocal::BrassTint, 0.5f, FVector(1.5, 1.7, 0.7));
	}
	InCaster->Remember(Hookd);
	return Hookd;
}

void AGloamAnchor::Hook(AGloamCreature* Victim)
{
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	if (!From || !Me || !IsValid(Victim))
	{
		return;
	}
	Hooked.Add(Victim);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Gap = GloamKitLib::Flat(Victim->GetActorLocation()) - Feet;
	FGloamHit Hit = Plan.Hit;
	Hit.Origin = Feet + Gap.GetSafeNormal() * 60.f;            // it stops in front of the hero, not on top
	Hit.PushSpeed = -7000.f;                                   // TakeHit cuts this to what is needed to arrive
	const FVector At = UGloamSpellCaster::Raised(Victim->GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Sparks(At, FVector::UpVector, 7, Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), At, -Gap.GetSafeNormal(), 10, 380.f, 0.6f);
	}
	GloamKitLib::Say(this, EGloamCue::AnchorHit, At, FMath::FRandRange(0.94f, 1.05f));
	GloamKitLib::Buzz(this, 0.4f, 0.08f);
	From->Strike(Victim, Hit);
	if (!IsActorBeingDestroyed() && IsValid(Victim) && Victim->IsUp() && Plan.RootSeconds > 0.f)
	{
		Victim->Root(Plan.RootSeconds);
	}
}

AGloamCreature* AGloamAnchor::NextHop() const
{
	const UGloamSpellCaster* From = Source();
	if (!From || Plan.Hops <= 0 || Hooked.Num() == 0)
	{
		return nullptr;
	}
	TArray<AGloamCreature*> Near;
	From->Gather(Head, 550.f, Near);
	AGloamCreature* Best = nullptr;
	double Closest = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Near)
	{
		const double Gap = FVector::DistSquared2D(Each->GetActorLocation(), Head);
		if (Gap < Closest && !Hooked.Contains(Each) && From->CanSee(Head, Each))
		{
			Closest = Gap;
			Best = Each;
		}
	}
	return Best;
}

void AGloamAnchor::DrawChain()
{
	const AGloamWizard* Me = Wielder();
	if (!Me || BodyJoints.Num() < 2)
	{
		return;
	}
	const FVector Hand = Me->HandAt(true);
	const FVector Iron = Head + FVector(0.0, 0.0, 70.0);
	const FVector Along = Iron - Hand;
	if (BodyJoints[0])
	{
		// The shank of the anchor stands along its Z, so it is laid down along the flight.
		const FVector Nose = Along.GetSafeNormal(UE_SMALL_NUMBER, Plan.Direction);
		BodyJoints[0]->SetWorldLocationAndRotation(Iron, FRotationMatrix::MakeFromZX(-Nose, FVector::UpVector).ToQuat()
			* FQuat(FVector::UpVector, ChainAge * 9.f));
	}
	const int32 Links = BodyJoints.Num() - 1;
	const FQuat Lay = Along.ToOrientationQuat();
	const float Sag = Stage == 2 ? 6.f : 26.f;
	for (int32 Index = 0; Index < Links; ++Index)
	{
		if (USceneComponent* Link = BodyJoints[Index + 1])
		{
			const float Part = (Index + 0.5f) / Links;
			const FVector Spot = Hand + Along * Part - FVector(0.0, 0.0, FMath::Sin(Part * UE_PI) * Sag);
			Link->SetWorldLocationAndRotation(Spot, Lay * FQuat(FVector::ForwardVector, (Index % 2) * UE_HALF_PI));
		}
	}
}

void AGloamAnchor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	Age += DeltaTime;
	ChainAge += DeltaTime;
	if (!From || !Me || Age > 3.f)
	{
		Destroy();
		return;
	}

	const FGloamCredit Credit(From, this);
	FVector Target = Goal;
	if (Stage == 1)
	{
		if (const AGloamCreature* Next = Hopping.Get())
		{
			Goal = GloamKitLib::Flat(Next->GetActorLocation());
		}
		Target = Goal;
	}
	else if (Stage == 2)
	{
		Target = GloamKitLib::FeetOf(Me);
	}

	const FVector Old = Head;
	const FVector Gap = Target - Head;
	const float Stride = Plan.Speed * (Stage == 2 ? 0.8f : 1.f) * DeltaTime;
	const bool bThere = Gap.Size() <= Stride;
	Head = bThere ? Target : Head + Gap.GetSafeNormal() * Stride;
	DrawChain();

	if (Stage == 0)
	{
		GloamKitLib::SmashAlong(From, Old, Head, Plan.HalfWidth);
		const TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(From, Old, Head, Plan.HalfWidth);
		for (AGloamCreature* Each : Found)
		{
			if (IsValid(Each) && Each->IsUp() && !Hooked.Contains(Each))
			{
				Hook(Each);
				if (IsActorBeingDestroyed())
				{
					return;
				}
			}
		}
	}
	else if (Stage == 1 && bThere)
	{
		AGloamCreature* Next = Hopping.Get();
		Hopping.Reset();
		if (Next && Next->IsUp())
		{
			Hook(Next);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}

	if (!bThere)
	{
		return;
	}
	if (Stage == 2)
	{
		Destroy();
		return;
	}
	if (Stage == 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(Head), -Plan.Direction, 8, 260.f, 0.7f);
		}
	}
	if (AGloamCreature* Next = NextHop())
	{
		--Plan.Hops;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Beam(UGloamSpellCaster::Raised(Head), UGloamSpellCaster::Raised(Next->GetActorLocation()), 10.f, 0.2f, Plan.Hit.Element);
		}
		Hopping = Next;
		Stage = 1;
		Age = FMath::Min(Age, 1.5f);
		return;
	}
	Stage = 2;
}

// ---------------------------------------------------------------- Fault Line

void AGloamFault::Open(UGloamSpellCaster* InCaster, const FGloamFaultPlan& InPlan)
{
	SourceCaster = InCaster;
	Plan = InPlan;
	for (FGloamCrack& Each : Plan.Cracks)
	{
		Each.Direction = Each.Direction.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FVector End = GloamKitLib::StopAtWall(InCaster, Each.From, Each.From + Each.Direction * Each.Length);
		Each.Length = static_cast<float>(FVector::Dist2D(Each.From, End));
		Each.Next = 60.f;
	}
}

void AGloamFault::Erupt(const FVector& At, const FVector& Along)
{
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		return;
	}
	++Eruptions;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Low = At + FVector(0.0, 0.0, 15.0);
		Fx->Burst(Low, Plan.HalfWidth, Plan.Hit.Element, 0.7f);
		Fx->Motes(EGloamMote::Chip, Low, FVector::UpVector, 9, 560.f, 0.5f, 1.4f);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Low, FVector::UpVector, 10, 420.f, 0.6f);
		Fx->Motes(EGloamMote::Dust, Low, FVector::UpVector, 5, 150.f, 0.9f, 1.6f);
		Fx->Scar(At, Plan.HalfWidth, Plan.Hit.Element);
	}
	if (Eruptions % 3 == 1)
	{
		GloamKitLib::Say(this, EGloamCue::FaultLine, At, FMath::FRandRange(0.95f, 1.12f));
	}
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.28f);
	}
	GloamKitLib::Buzz(this, 0.45f, 0.08f);

	// Two slabs that rear up beside the crack and sink back.
	const FVector Side(-Along.Y, Along.X, 0.0);
	for (int32 Index = -1; Index <= 1; Index += 2)
	{
		FStone& Slab = Stones.AddDefaulted_GetRef();
		Slab.Joint = BodyJoints.Num();
		Slab.At = At + Side * (Index * Plan.HalfWidth * FMath::FRandRange(0.35f, 0.6f)) + Along * FMath::FRandRange(-40.f, 40.f);
		Slab.Born = Age;
		USceneComponent* Rock = AddBody(TEXT("SM_BitStone"), GloamKitActorsLocal::Stone, -1.f, FVector(FMath::FRandRange(2.2f, 3.6f)));
		Rock->SetWorldLocationAndRotation(Slab.At - FVector(0.0, 0.0, 60.0),
			FRotator(FMath::FRandRange(20.f, 55.f), Side.Rotation().Yaw + (Index > 0 ? 0.0 : 180.0) + FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-20.f, 20.f)));
	}

	GloamKitLib::SmashAround(From, At, Plan.HalfWidth);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	TArray<AGloamCreature*> Found;
	From->Gather(At, Plan.HalfWidth, Found);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp() || Hurt.Contains(Each) || !From->CanSee(At, Each))
		{
			continue;
		}
		Hurt.Add(Each);
		FGloamHit Hit = Plan.Hit;
		Hit.Origin = At;
		From->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

void AGloamFault::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		Destroy();
		return;
	}
	Age += DeltaTime;
	const FGloamCredit Credit(From, this);

	if (bOpen)
	{
		bool bRunning = false;
		for (int32 Index = 0; Index < Plan.Cracks.Num(); ++Index)
		{
			FGloamCrack& Each = Plan.Cracks[Index];
			const float Reach = (Age - Each.Delay) * Plan.Speed;
			while (Each.Next <= Each.Length && Each.Next <= Reach)
			{
				const FVector Along = Each.Direction;
				const FVector At = Each.From + Along * Each.Next;
				Each.Next += 150.f;
				Erupt(At, Along);
				if (IsActorBeingDestroyed())
				{
					return;
				}
			}
			bRunning |= Each.Next <= Each.Length;
		}
		if (!bRunning)
		{
			bOpen = false;
			BurnLeft = Plan.BurnDamage > 0.f ? Plan.BurnSeconds : 0.f;
			if (UGloamFx* Fx = BurnLeft > 0.f ? UGloamFx::Get(this) : nullptr)
			{
				for (const FGloamCrack& Each : Plan.Cracks)
				{
					for (float Along = 90.f; Along <= Each.Length; Along += 210.f)
					{
						Fx->Pool(Each.From + Each.Direction * Along, Plan.HalfWidth, BurnLeft, Plan.Hit.Element);
					}
				}
			}
		}
	}
	else if (BurnLeft > 0.f)
	{
		BurnLeft -= DeltaTime;
		BurnBeat -= DeltaTime;
		if (BurnBeat <= 0.f)
		{
			BurnBeat += 0.5f;
			TArray<AGloamCreature*> Burning;
			for (const FGloamCrack& Each : Plan.Cracks)
			{
				for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(From, Each.From, Each.From + Each.Direction * Each.Length, Plan.HalfWidth))
				{
					Burning.AddUnique(Foe);
				}
				if (UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Each.From + Each.Direction * FMath::FRandRange(0.f, Each.Length),
						FVector::UpVector, 5, 200.f, 0.5f);
				}
			}
			FGloamHit Burn;
			Burn.Amount = Plan.BurnDamage;
			Burn.Element = Plan.Hit.Element;
			for (AGloamCreature* Foe : Burning)
			{
				if (!IsValid(Foe))
				{
					continue;
				}
				Burn.Origin = Foe->GetActorLocation();
				From->Strike(Foe, Burn);
				if (IsActorBeingDestroyed())
				{
					return;
				}
			}
		}
	}

	bool bStanding = false;
	for (const FStone& Slab : Stones)
	{
		const float Life = Age - Slab.Born;
		const float Up = FMath::Clamp(Life / 0.09f, 0.f, 1.f) * (1.f - FMath::SmoothStep(0.5f, 1.1f, Life));
		bStanding |= Life < 1.1f;
		if (BodyJoints.IsValidIndex(Slab.Joint) && BodyJoints[Slab.Joint])
		{
			BodyJoints[Slab.Joint]->SetWorldLocation(Slab.At + FVector(0.0, 0.0, FMath::Lerp(-60.f, 26.f, Up)));
		}
	}
	if (!bOpen && BurnLeft <= 0.f && !bStanding)
	{
		Destroy();
	}
}

// ---------------------------------------------------------------- Brass Guard

void AGloamGuardPlates::Raise(UGloamSpellCaster* InCaster)
{
	SourceCaster = InCaster;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		AddBody(TEXT("SM_FxShard"), GloamKitActorsLocal::BrassTint, 0.9f, FVector(0.3, 7.0, 11.0));
	}
}

void AGloamGuardPlates::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamWizard* Me = Wielder();
	Age += DeltaTime;
	Pulse = FMath::Max(Pulse - DeltaTime * 5.f, 0.f);
	Shown = FMath::Clamp(Shown + DeltaTime * (bDropping ? -5.f : 8.f), 0.f, 1.f);
	if (!Me || (bDropping && Shown <= 0.f))
	{
		Destroy();
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float Reach = FMath::Lerp(170.f, 82.f, Shown) + Pulse * 16.f;
	for (int32 Index = 0; Index < BodyJoints.Num(); ++Index)
	{
		if (USceneComponent* Plate = BodyJoints[Index])
		{
			const float Yaw = Index * 60.f + Age * 70.f;
			const FRotator Turn(12.f, Yaw, 0.f);
			Plate->SetWorldLocationAndRotation(Feet + FRotator(0.f, Yaw, 0.f).Vector() * Reach + FVector(0.0, 0.0, 66.0), Turn);
			Plate->SetWorldScale3D(FVector(0.3, 7.0, 11.0) * FMath::Max(Shown, 0.01f));
		}
	}
}
