// A level of an ordinary floor that lies under water (round five, 5-D7): the bells of air, the colour of the water and the light in
// it. What the water does to everybody stands in GloamSunkRules.h.
#pragma once

#include "World/GloamFloorExtras.h"
#include "World/GloamSunkRules.h"
#include "GloamSunkLevel.generated.h"

class UPostProcessComponent;

// The bells, the light and the colour of the water.
UCLASS(NotPlaceable, Transient)
class AGloamSunkWater : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamSunkWater();
	void Fill(AGloamGameMode& InMode, const TArray<FIntPoint>& Cells);
	virtual void Tick(float DeltaTime) override;
	void Surface(bool bUnder);                              // the hero goes under, or comes up
	int32 BellAt(const FVector& At) const;                  // INDEX_NONE: no air here
	void AddMarks(TArray<FVector>& Out) const { Out.Append(Bells); }
	const TArray<FVector>& GetBells() const { return Bells; }

private:
	TArray<FVector> Bells;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Veil;
	UPROPERTY() TObjectPtr<UPointLightComponent> Shimmer;   // what is left of the light from above, and it never stands still
	float Depth = 0.f;                                      // 0 above, 1 below: the colour comes and goes softly
	bool bBelow = false;
	float Clock = 0.f;
	float NextBubble = 0.f;
	float NextBell = 0.f;
};

#if !UE_BUILD_SHIPPING
namespace GloamSunkConsole                                  // World/GloamWaterwaysCommands.cpp
{
	void SetBreath(float Seconds);
	FString Report();
}
#endif
