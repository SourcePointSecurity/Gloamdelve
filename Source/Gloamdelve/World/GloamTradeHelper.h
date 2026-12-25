// What a trade sets to work for the hero until he leaves the floor: a gun that was turned round (Locks 5) and an old walker that runs
// again (Salvaging 5). Nothing hurts them and foes do not mind them; they do a share of the hero's own blow.
#pragma once

#include "World/GloamFloorExtras.h"
#include "GloamTradeHelper.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamTradeHelper : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamTradeHelper* Raise(AGloamGameMode& InMode, const FVector& At, bool bInWalks);
	virtual void Tick(float DeltaTime) override;

private:
	void Build();
	AGloamFoe* Pick() const;                               // the nearest that is awake, in reach and in sight
	void Shoot(AGloamFoe& Foe);
	void Stamp(const FVector& At);
	void Step(const AGloamWizard& Wizard, float DeltaTime);
	void Pose(float DeltaTime);

	UPROPERTY() TObjectPtr<USceneComponent> Trunk;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Limbs;  // two legs, two arms
	UPROPERTY() TObjectPtr<UPointLightComponent> Eye;
	TWeakObjectPtr<AGloamFoe> Prey;
	bool bWalks = false;
	float Rest = 1.f;
	float LookClock = 0.f;
	float Raising = 0.f;                                   // seconds until the stamp that was begun lands
	float Stride = 0.f;
	float StuckFor = 0.f;
	float Yaw = 0.f;
};
