// Account-wide reward for showing every boss token in the museum.
#pragma once

#include "Components/StaticMeshComponent.h"
#include "GloamGateCrown.generated.h"

class AGloamWizard;
class UGloamHarbour;

UCLASS()
class UGloamGateCrown : public UStaticMeshComponent
{
	GENERATED_BODY()

public:
	UGloamGateCrown();
	static void Bind(AGloamWizard& Wearer);

private:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
	void Changed();
	void Pose(float Seconds);
	TWeakObjectPtr<UGloamHarbour> Harbour;
	FDelegateHandle Listener;
	float Phase = 0.f;
	bool bWorn = false;
};
