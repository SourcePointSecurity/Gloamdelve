// The two things of the watches that stand on a floor: the water that comes over its banks with the Rising and goes with the Ebb,
// and what lies bare while it is gone. One actor on each floor that is walked, none in the hall of a boss or on a journey.
// Private to World/GloamWatches.
#pragma once

#include "World/GloamFloorExtras.h"
#include "GloamWatchesBelow.generated.h"

class AGloamFloorBuilder;
class UInstancedStaticMeshComponent;
class UStaticMesh;

UCLASS(NotPlaceable, Transient)
class AGloamWatchThings : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamWatchThings();
	virtual void Tick(float DeltaTime) override;

	static AGloamWatchThings* Arrive(AGloamGameMode& InMode, AGloamFloorBuilder* InBuilder);
	static AGloamWatchThings* Find(const UObject* WorldContext);

	void SetHour(EGloamWatch Watch, bool bAtOnce);
	void AddMarks(TArray<FVector>& Out) const;                  // while the water is gone

	// For a floor that is kept: the places again, because the water around them may have changed since.
	int32 NumBare() const { return Bare.Num(); }
	FIntPoint BareCell(int32 Index) const { return Bare[Index].Cell; }
	bool IsTaken(int32 Index) const { return Bare[Index].bTaken; }
	void SetBare(const TArray<FIntPoint>& Cells, uint32 Taken);
	uint32 TakenBits() const;
	int32 NumTide() const { return Tide.Num(); }
	float GetLevel() const { return Level; }

private:
	struct FBare
	{
		FIntPoint Cell = FIntPoint(-1, -1);
		FVector At = FVector::ZeroVector;
		USceneComponent* Seat = nullptr;                        // kept by Parts
		TWeakObjectPtr<AGloamUsable> Handle;
		bool bTaken = false;
	};
	struct FCrack                                               // before a secret wall that still stands
	{
		int32 Nook = INDEX_NONE;
		FVector At = FVector::ZeroVector;
		UPointLightComponent* Light = nullptr;                  // kept by Parts
	};

	void Fill();
	void PutBare(int32 Index);
	void ShowBare(bool bOn, bool bQuiet);
	void PlaceSheet();
	void Dug(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);

	UPROPERTY() TObjectPtr<AGloamFloorBuilder> Builder;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Sheet;
	UPROPERTY() TObjectPtr<UStaticMesh> Square;

	TArray<FIntPoint> Tide;
	TArray<FBare> Bare;
	TArray<FCrack> Cracks;
	float Level = 0.f;                                          // 0 gone, 1 high
	float Goal = 0.f;
	float Beat = 0.f;
	bool bWet = false;                                          // the ground knows of it
	bool bBare = false;
};
