// Round five, 5-C2: the past of a floor, standing in its rooms. The clues, the lines one reads beside them, and the one small thing
// to find. The rules, the table and the plan are in World/GloamPasts.h; this actor goes with the floor.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "World/GloamPasts.h"
#include "GloamPastsBelow.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamPastsBelow : public AActor
{
	GENERATED_BODY()

public:
	AGloamPastsBelow();
	virtual void Tick(float DeltaTime) override;

	static void Arrive(AGloamGameMode& Mode);                   // while the floor is dressed
	static AGloamPastsBelow* Find(const UObject* WorldContext);
	bool IsDone() const { return bDone; }
	// A floor that is kept (World/GloamFloorHand): the marked foe stands there again, so no second one may come.
	bool IsMarked(const AGloamFoe& Foe) const { return Marked.Get() == &Foe; }
	void MarkAgain(AGloamFoe& Foe);
	uint32 KeepRead() const;                                    // one bit for each clue that was read: nobody hears the same line twice
	void RestoreRead(uint32 Bits);
	void Finish();                                              // for the console: as if everything had been found
	FString Report() const;

private:
	struct FPlace
	{
		FVector At = FVector::ZeroVector;
		TWeakObjectPtr<AGloamUsable> Handle;
		USceneComponent* Seat = nullptr;                        // kept by Parts
		UStaticMeshComponent* Body = nullptr;
		UPointLightComponent* Glow = nullptr;
		FGloamItem Item;                                        // rolled when the floor was made
		bool bUsed = false;
		float Sinks = -1.f;                                     // seconds since it was taken; negative: it stands
	};

	void Fill(AGloamGameMode& InMode);
	void FillScenes();
	void FillFinds();
	void AddPlace(const FVector& At, FRandomStream& Rng);
	FGloamItem RollItem(FRandomStream& Rng, int32 Steps) const;
	void PlaceMarked();
	void Mark(AGloamFoe& Foe);
	void ReadRooms(const FVector& Hero);
	void Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void MarkedFell(AGloamCreature* Who, AActor* Causer);
	void Shut(FPlace& Place, bool bGone);
	void Note(int32 Index);                                     // in the save: this one is taken
	void Restore();                                             // what the hero took before the game was closed
	void Give(const FVector& At, const FGloamItem& Item, int32 Amount);
	void Reveal(int32 Count, const FVector& At);
	void Say(const FText& Line) const;
	void Done(const FVector& At);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<UActorComponent>> Parts;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;

	GloamPasts::FPlan Plan;
	const GloamPasts::FRow* Row = nullptr;
	TArray<FPlace> Places;
	TArray<bool> Read;                                          // by scene
	TWeakObjectPtr<AGloamFoe> Marked;
	FGloamItem MarkedItem;
	int32 Lines = 0;                                            // said so far
	int32 Taken = 0;
	float Look = 0.f;
	float HintIn = -1.f;
	bool bMarkedDue = false;
	bool bDone = false;
};
