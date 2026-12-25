// The walk of a foe. As the engine's, but the floor under it is remembered for a moment (Foes/GloamFloorMemory.h says why that is
// right on our floors). The engine sweeps a capsule down in every frame for each of up to forty foes.
#pragma once

#include "Foes/GloamFloorMemory.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GloamFoeWalk.generated.h"

UCLASS()
class UGloamFoeWalk : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	virtual void FindFloor(const FVector& CapsuleLocation, FFindFloorResult& OutFloorResult, bool bCanUseCachedLocation,
		const FHitResult* DownwardSweepResult = NULL) const override;

private:
	// The engine's function is const and keeps its own notes through a const_cast; ours are mutable.
	mutable FGloamFloorMemory Memory;
	mutable FFindFloorResult Known;                 // holds its floor weakly, so nothing is kept alive
};
