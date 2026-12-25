#include "World/GloamHomeCat.h"

#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "World/GloamHomeBelow.h"
#include "World/GloamPickup.h"

#define LOCTEXT_NAMESPACE "GloamHomeCat"

namespace GloamHomeCatLocal
{
	constexpr float Pace = 560.f;                       // it keeps up with everybody, whenever it wants to
	constexpr double Behind = 190.0;
	constexpr double LostAt = 1700.0;
	constexpr double Nose = 900.0;                      // from the hero to a wall
	constexpr double HeroGone = 1300.0;                 // then it comes after him, wall or no wall
	constexpr double FetchReach = 1100.0;
	constexpr int32 MostAtOnce = 6;
}

AGloamHomeCat::AGloamHomeCat()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Base);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
}

AGloamHomeCat* AGloamHomeCat::Come(UWorld* World, const FVector& At, bool bFetches)
{
	if (!World) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const AGloamGameMode* Mode = AGloamGameMode::Get(World);
	const FVector Side = Mode ? Mode->ClampToFloor(FVector(At.X, At.Y, 0.0), FVector(At.X - 110.0, At.Y + 90.0, 0.0)) : At;
	AGloamHomeCat* Cat = World->SpawnActor<AGloamHomeCat>(AGloamHomeCat::StaticClass(), FVector(Side.X, Side.Y, 0.0), FRotator::ZeroRotator, Params);
	if (!Cat) { return nullptr; }
	Cat->bFetching = bFetches;
	if (UGloamAssets* Assets = UGloamAssets::Get(World)) { Assets->Dress(Cat->Body, TEXT("SM_CritterCat")); }
	return Cat;
}

void AGloamHomeCat::Think(const AGloamGameMode& Mode, const AGloamWizard& Hero)
{
	using namespace GloamHomeCatLocal;
	const FVector Him = Hero.GetActorLocation();
	bool bAny = false;
	double Nearest = Nose;
	for (const FGloamHomeHand::FWall& One : FGloamHomeHand::Walls(Mode))
	{
		const double Far = FVector::Dist2D(One.At, Him);
		if (Far >= Nearest) { continue; }
		// From the hero straight to the place before the wall, or it waits until there is such a line: it does not walk through walls.
		const FVector There = One.At + One.Outward * 130.0;
		const FVector From(Him.X, Him.Y, 0.0);
		const FVector Reached = Mode.ClampToFloor(From, FVector(There.X, There.Y, 0.0));
		if (FVector::DistSquared2D(Reached, There) > FMath::Square(60.0)) { continue; }
		Nearest = Far;
		bAny = true;
		Sit = FVector(Reached.X, Reached.Y, 0.0);
		Wall = One.At;
	}
	if (bAny && !bShows)
	{
		bTold = false;
		Way.Reset();
		Way.Add(FVector(Him.X, Him.Y, 0.0));           // over the hero's own place, from which the line is open
	}
	bShows = bAny || (bShows && FVector::Dist2D(Sit, Him) < HeroGone && FGloamHomeHand::Walls(Mode).ContainsByPredicate([this](const FGloamHomeHand::FWall& One) { return FVector::DistSquared2D(One.At, Wall) < 100.0; }));
}

void AGloamHomeCat::Fetch(const AGloamWizard& Hero)
{
	using namespace GloamHomeCatLocal;
	int32 Some = 0;
	for (TActorIterator<AGloamPickup> It(GetWorld()); It && Some < MostAtOnce; ++It)
	{
		AGloamPickup* Each = *It;
		if (!IsValid(Each) || Each->GetItem().IsValid()) { continue; }
		const double Far = FVector::Dist2D(Each->GetActorLocation(), Hero.GetActorLocation());
		if (Far < 160.0 || Far > FetchReach) { continue; }
		Each->PullTo(Hero.GetActorLocation());
		++Some;
	}
}

void AGloamHomeCat::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamHomeCatLocal;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
	if ((ThinkIn -= DeltaTime) <= 0.f) { ThinkIn = 0.5f; Think(*Mode, *Hero); }
	if (bFetching && Hero->IsUp() && (FetchIn -= DeltaTime) <= 0.f) { FetchIn = 1.5f; Fetch(*Hero); }

	const FVector Him(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
	FVector Now(GetActorLocation().X, GetActorLocation().Y, 0.0);
	const FVector Before = Now;
	if (!bShows && FVector::DistSquared2D(Now, Him) > FMath::Square(LostAt))
	{
		// A cat is where it wants to be, and nobody has ever seen it get there.
		Now = Mode->ClampToFloor(Him, Him + FVector(-140.0, 100.0, 0.0));
		Now.Z = 0.0;
		Way.Reset();
	}
	else
	{
		if (!bShows)
		{
			if (Way.Num() == 0 || FVector::DistSquared2D(Way.Last(), Him) > FMath::Square(60.0)) { Way.Add(Him); }
			if (FVector::DistSquared2D(Now, Him) < FMath::Square(Behind)) { Way.Reset(); }
		}
		float Left = Pace * DeltaTime;
		while (Left > 0.f)
		{
			if (Way.Num() == 0 && !bShows) { break; }
			const FVector Goal = Way.Num() > 0 ? Way[0] : Sit;
			const double Far = FVector::Dist2D(Now, Goal);
			if (Far > Left) { Now += (Goal - Now).GetSafeNormal2D() * Left; break; }
			Now = Goal;
			Left -= static_cast<float>(Far);
			if (Way.Num() == 0) { break; }
			Way.RemoveAt(0);
		}
	}

	const FVector Went = Now - Before;
	const bool bWalks = Went.SizeSquared2D() > 0.05;
	double Hop = 0.0;
	if (bWalks)
	{
		Step += DeltaTime * 16.f;
		Hop = FMath::Abs(FMath::Sin(Step)) * 3.0;
	}
	const bool bSits = bShows && !bWalks && Way.Num() == 0;
	const FVector Look = bWalks ? Went : (bSits ? Wall - Now : Him - Now);
	if (Look.SizeSquared2D() > 0.05) { Yaw += FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, static_cast<float>(Look.Rotation().Yaw)), -420.f * DeltaTime, 420.f * DeltaTime); }
	if (bSits != bSatBefore)
	{
		bSatBefore = bSits;
		if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, bSits ? FName(TEXT("SM_CritterCatSit")) : FName(TEXT("SM_CritterCat"))); }
	}
	SetActorLocationAndRotation(Now + FVector(0.0, 0.0, Hop), FRotator(0.f, Yaw, 0.f));
	if (bSits && !bTold)
	{
		bTold = true;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Star, Now + FVector(0.0, 0.0, 50.0), FVector::UpVector, 10, 120.f, 0.7f, 0.9f, FLinearColor(1.f, 0.8f, 0.45f));
			Fx->Cue(EGloamCue::WispChime, Now);
		}
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("Sits", "The cat sits down and looks at the wall"), FLinearColor(1.f, 0.8f, 0.45f)); }
	}
}

#undef LOCTEXT_NAMESPACE
