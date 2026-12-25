// A navmesh bounds volume whose box is set from code. One is spawned at the origin and kept for the whole session.
// Private to package 5.
#pragma once

#include "CoreMinimal.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "GloamNavBounds.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamNavBounds : public ANavMeshBoundsVolume
{
	GENERATED_BODY()

public:
	AGloamNavBounds(const FObjectInitializer& Init = FObjectInitializer::Get());

	void SetFloorBox(const FBox& InBox);     // an invalid box removes the navmesh of the floor
	virtual FBox GetComponentsBoundingBox(bool bNonColliding = false, bool bIncludeFromChildActors = false) const override;

private:
	// Small but valid: spawning registers the volume before SetFloorBox can be called.
	FBox FloorBox = FBox(FVector(-100.0), FVector(100.0));
};
