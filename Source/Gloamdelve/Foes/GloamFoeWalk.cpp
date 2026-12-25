#include "Foes/GloamFoeWalk.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Rules/GloamFast.h"

void UGloamFoeWalk::FindFloor(const FVector& CapsuleLocation, FFindFloorResult& OutFloorResult, bool bCanUseCachedLocation,
	const FHitResult* DownwardSweepResult) const
{
	const UWorld* World = GetWorld();
	const bool bUse = GloamFast::Walk() && World && UpdatedComponent;
	GloamFast::Note(GloamFast::ECount::FloorAsked);
	double Gap = 0.0;
	// A step up brings a look of its own, and after a leap or a push out of a wall the engine wants a real one.
	if (bUse && !DownwardSweepResult && !bForceNextFloorCheck && !bJustTeleported && IsMovingOnGround() && UpdatedComponent->IsQueryCollisionEnabled()
		&& Memory.Holds(CapsuleLocation.X, CapsuleLocation.Y, CapsuleLocation.Z, World->GetTimeSeconds(), Gap))
	{
		const UPrimitiveComponent* Ground = Known.HitResult.GetComponent();
		if (Ground && Ground->IsQueryCollisionEnabled())
		{
			const FVector Moved(CapsuleLocation.X - Known.HitResult.TraceStart.X, CapsuleLocation.Y - Known.HitResult.TraceStart.Y, 0.0);
			OutFloorResult = Known;
			OutFloorResult.FloorDist = static_cast<float>(Gap);
			OutFloorResult.HitResult.TraceStart += Moved;
			OutFloorResult.HitResult.TraceEnd += Moved;
			OutFloorResult.HitResult.Location += Moved;
			OutFloorResult.HitResult.ImpactPoint += Moved;
			GloamFast::Note(GloamFast::ECount::FloorSpared);
			return;
		}
	}

	Super::FindFloor(CapsuleLocation, OutFloorResult, bCanUseCachedLocation, DownwardSweepResult);

	// Only a plain look straight down is learnt from. bLineTrace is the engine's second try at a rim.
	if (bUse && !DownwardSweepResult && OutFloorResult.IsWalkableFloor() && !OutFloorResult.bLineTrace && !OutFloorResult.HitResult.bStartPenetrating)
	{
		const FHitResult& Hit = OutFloorResult.HitResult;
		Memory.Learn(CapsuleLocation.X, CapsuleLocation.Y, CapsuleLocation.Z, Hit.ImpactPoint.X, Hit.ImpactPoint.Y, Hit.ImpactPoint.Z,
			Hit.ImpactNormal.Z, OutFloorResult.FloorDist, World->GetTimeSeconds());
		if (Memory.bKept) { Known = OutFloorResult; }
	}
	else if (!DownwardSweepResult) { Memory.Forget(); }
}
