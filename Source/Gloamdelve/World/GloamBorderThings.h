// Round five, 5-B6: what a region has left on the floor below it. One actor holds all borrowed pieces of a border and their lights;
// the lent hazard is a second AGloamHazards that thinks it is still at home.
#pragma once

#include "World/GloamBorders.h"
#include "World/GloamFloorExtras.h"
#include "GloamBorderThings.generated.h"

class UInstancedStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamBorderThings : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	void Fill(AGloamGameMode& InMode, const GloamBorders::FPlan& Plan);
	int32 NumPieces() const { return Pieces; }

private:
	int32 Pieces = 0;
};
