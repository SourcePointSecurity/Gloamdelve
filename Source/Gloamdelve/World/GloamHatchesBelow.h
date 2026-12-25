// Round five, 5-C1: the two or three hatches of a floor, standing in the world. The first is the exit of the floor and belongs to the
// game mode; the others are placed here. Which plate hangs at which hatch is decided in World/GloamHatches.h, and
// Ui/GloamHatchPage shows it. What the plate of THIS floor promised for its last chest is paid here too.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "World/GloamHatches.h"
#include "GloamHatchesBelow.generated.h"

class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;

UCLASS(NotPlaceable, Transient)
class AGloamHatchesBelow : public AActor
{
	GENERATED_BODY()

public:
	AGloamHatchesBelow();
	virtual void Tick(float DeltaTime) override;

	static void Arrive(AGloamGameMode& Mode);                   // while the floor is dressed, after its chests stand
	static AGloamHatchesBelow* Find(const UObject* WorldContext);
	static bool Ask(AGloamGameMode& Mode);                      // at the exit: true when the page has opened

	// ---- For the page.
	int32 Num() const { return Doors.Num(); }                   // 0 where only one hatch lies
	int32 GetAt() const { return At; }                          // the hatch whose plate was opened
	bool IsRead(int32 Index) const { return Doors.IsValidIndex(Index) && Doors[Index].bRead; }
	const GloamHatches::FPlate& PlateOf(int32 Index) const { return Doors[Index].Plate; }
	FText WayTo(int32 Index) const;                             // from where the hero stands
	// Down there. Road: another one than the hero is on crosses to it first. Empty when it is done, else why not.
	FString Take(int32 Index, EGloamRoad Road);

	void ReadAll();                                             // for the console
	FString Report() const;

private:
	struct FDoor
	{
		TWeakObjectPtr<AGloamUsable> Hatch;
		FVector At = FVector::ZeroVector;
		GloamHatches::FPlate Plate;
		bool bRead = false;
	};

	void Fill(AGloamGameMode& InMode);
	void FillMarks();
	bool Open(int32 Index);
	void Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Pay(const FVector& From);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<UActorComponent>> Parts;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;

	TArray<FDoor> Doors;
	TWeakObjectPtr<AGloamUsable> LastChest;
	FName Owed;                                                 // the gain that is still to be paid; None: nothing
	int32 At = 0;
	float Look = 0.f;
	bool bTold = false;                                         // that there is another way down
};
