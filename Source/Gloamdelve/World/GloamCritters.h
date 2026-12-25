// Small harmless animals: rats, crabs, moths and minnows. All of one kind are instances of one mesh, only those near
// the hero move, and none of them has a body that anything could touch. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamCritters.generated.h"

class AGloamFloorBuilder;
class AGloamGameMode;
class UInstancedStaticMeshComponent;
class USceneComponent;

enum class EGloamCritter : uint8 { Rat, Crab, Moth, Fish, Count };

UCLASS(NotPlaceable, Transient)
class AGloamCritters : public AActor
{
	GENERATED_BODY()

public:
	AGloamCritters();
	virtual void Tick(float DeltaTime) override;

	void Fill(AGloamGameMode* InMode, const AGloamFloorBuilder& Builder);

private:
	struct FCritter
	{
		EGloamCritter Kind = EGloamCritter::Rat;
		int32 Index = 0;                        // in the sheet of its kind
		FVector Home = FVector::ZeroVector;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		float WantYaw = 0.f;
		float Pace = 0.f;
		float Mood = 0.f;                       // seconds until it changes its mind
		float Fear = 0.f;                       // seconds it keeps running
		float Phase = 0.f;
		bool bGone = false;
	};

	void Think(FCritter& One, const FVector& Hero);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;
	TArray<FTransform> Fixes;
	TArray<FCritter> List;
	float Clock = 0.f;
};
