// The hero's own room: three rafts beyond the rail, a hut on them, the three things that work, and the trophies on the wall. One looks
// at it from the deck and opens it at the rail, as with the garden and the dock. Rules: Rules/GloamCabin. Round six, G4.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamOwnRoom.generated.h"

class AGloamErrandThing;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UPointLightComponent;
class UStaticMeshComponent;

namespace GloamOwnRoom
{
	FVector DoorAt();                                       // inside the rail
	FTransform HutAt();
	FVector ThingAt(int32 Place);
	FTransform RackAt();                                    // the stand of the trophies, beside the hut
	FTransform TrophyAt(int32 Index);
	FName TrophyMesh(FName Trophy);                         // SM_Trophy_<name>, or a piece of the boss until it is made
}

UCLASS(NotPlaceable, Transient)
class AGloamOwnRoom : public AActor
{
	GENERATED_BODY()

public:
	AGloamOwnRoom();
	static AGloamOwnRoom* Open(AGloamGameMode* Mode);       // null as long as the hero has no cabin
	void Refresh();                                         // what stands and hangs there now

private:
	void OnDoor(AGloamUsable* Thing, AGloamWizard* Wizard);
	UStaticMeshComponent* Lay(FName Mesh, const FTransform& At);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<UPointLightComponent> Lamp;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	TWeakObjectPtr<AGloamUsable> Door;
	TArray<TWeakObjectPtr<AGloamErrandThing>> Shown;        // things and trophies
	TArray<FName> ShownNames;                               // what they were made for
};
