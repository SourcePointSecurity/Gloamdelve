// The little stage on which the page of the companions shows one of them alive: far below the floor, with its own lamps and
// its own eye. It works while the game stands still. The page makes it when it opens and takes it away when it closes.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamCompanionStage.generated.h"

class AGloamCompanion;
class UPointLightComponent;
class USceneCaptureComponent2D;
class UTextureRenderTarget2D;

UCLASS(NotPlaceable, Transient)
class AGloamCompanionStage : public AActor
{
	GENERATED_BODY()

public:
	static constexpr int32 PictureWide = 1152;
	static constexpr int32 PictureHigh = 1408;

	AGloamCompanionStage();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AGloamCompanionStage* Open(UWorld* World);           // null when there is no world to stand in
	void Show(EGloamCompanion Who, bool bKnown);                // somebody unknown stands in the dark
	void Step(float DeltaTime, float Yaw);                      // turns the figure and takes a picture now and then
	void Redress();                                             // after new gear or a change of the hero
	UTextureRenderTarget2D* Picture() const { return bSeen ? Target.Get() : nullptr; }     // null until the first picture is there

private:
	UPROPERTY() TObjectPtr<USceneCaptureComponent2D> Eye;
	UPROPERTY() TObjectPtr<UPointLightComponent> Key;
	UPROPERTY() TObjectPtr<UPointLightComponent> Rim;
	UPROPERTY() TObjectPtr<UTextureRenderTarget2D> Target;
	UPROPERTY() TObjectPtr<AGloamCompanion> Figure;

	EGloamCompanion Shown = EGloamCompanion::None;
	bool bLit = true;
	bool bSeen = false;
	float Clock = 0.f;
	float NextStream = 0.f;
};
