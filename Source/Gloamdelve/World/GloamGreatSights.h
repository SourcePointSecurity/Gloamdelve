// The great sight of a floor at work: the thing itself, its light, its mark on the map and its name. Which and where: GloamSightRules.
#pragma once

#include "GloamSightRules.h"
#include "GameFramework/Actor.h"
#include "GloamGreatSights.generated.h"

class AGloamGameMode;
class UBoxComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamGreatSight : public AActor
{
	GENERATED_BODY()

public:
	AGloamGreatSight();
	virtual void Tick(float DeltaTime) override;

	static void Arrive(AGloamGameMode* InMode, const FGloamSightWork& Work);
	static AGloamGreatSight* Find(const UObject* WorldContext);
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& Out);        // it stands on the map from the beginning
	static FText NameOf(FName Id);                                                  // "the Hanging Ship"; empty for none
	// For the banner of a floor: "Drowned Halls, below the Hanging Ship". The region's name alone when there is no sight.
	static FText FloorName(const UObject* WorldContext, const FText& Region);

	const FGloamSightWork& GetWork() const { return Work; }

private:
	void Fill(const FGloamSightWork& InWork, const FGloamSightRow& InRow);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<USceneComponent> Seat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY() TObjectPtr<UBoxComponent> Block;
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
	FGloamSightWork Work;
	const FGloamSightRow* Row = nullptr;
	float Moved = 0.f;                      // down into the floor, or up when it hangs
	float Clock = 0.f;
	float Beat = 0.f;
	bool bNamed = false;
};
