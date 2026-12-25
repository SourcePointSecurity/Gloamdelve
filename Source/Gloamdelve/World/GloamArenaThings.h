// Round five, 5-B7: what a hall of a boss has standing in it besides the works of AGloamSetPieces. For now the buds of the Rootwell,
// each of which heals a scratch once, for whoever comes first (the state In Bud).
#pragma once

#include "World/GloamFloorExtras.h"
#include "GloamArenaThings.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamArenaBuds : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamArenaBuds();
	virtual void Tick(float DeltaTime) override;

	void Fill(AGloamGameMode& InMode, const TArray<FIntPoint>& Cells);
	uint32 Eaten() const;                               // a bit for each, for a floor that is kept
	void Eat(int32 Index, bool bQuiet);

private:
	struct FBud
	{
		FVector At = FVector::ZeroVector;
		UStaticMeshComponent* Body = nullptr;           // these two are kept by Parts
		UPointLightComponent* Light = nullptr;
		bool bEaten = false;
	};
	TArray<FBud> Buds;                                  // fixed after Fill
};
