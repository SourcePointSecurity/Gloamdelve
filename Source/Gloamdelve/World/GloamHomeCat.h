// One of Quince's cats, on its way with the hero. It sits down before a wall that hides a room, and later brings what lies loose.
// Nothing can hurt it and nothing notices it. Round six, G1.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GloamHomeCat.generated.h"

class AGloamGameMode;
class AGloamWizard;
class UStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamHomeCat : public AActor
{
	GENERATED_BODY()

public:
	AGloamHomeCat();
	virtual void Tick(float DeltaTime) override;

	static AGloamHomeCat* Come(UWorld* World, const FVector& At, bool bFetches);
	bool IsShowing() const { return bShows; }

private:
	void Think(const AGloamGameMode& Mode, const AGloamWizard& Hero);
	void Fetch(const AGloamWizard& Hero);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	TArray<FVector> Way;                        // the line the hero has walked, oldest first: there is always a way on it
	FVector Sit = FVector::ZeroVector;          // before the wall
	FVector Wall = FVector::ZeroVector;
	float ThinkIn = 0.5f;
	float FetchIn = 2.f;
	float Step = 0.f;
	float Yaw = 0.f;
	bool bShows = false;
	bool bSatBefore = false;                    // wears the mesh that sits
	bool bTold = false;
	bool bFetching = false;
};
