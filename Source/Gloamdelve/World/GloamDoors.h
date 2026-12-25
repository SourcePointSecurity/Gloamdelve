// The doors of a floor (5-E3), the lock and the bolt of its wing, and the key to it (5-C4). What stands where is planned in
// GloamWings; here it moves. One actor for the whole floor: it ticks only for the doors near the hero.
//
// Plain doors never touch the grid or the navmesh: whoever walks against one stands before it and presses. Locks and bolts do
// both, so nobody plans a way through them. They all block sight, because their blocks belong to the walls.
#pragma once

#include "GloamFloorExtras.h"
#include "GloamDoors.generated.h"

UCLASS(NotPlaceable, Transient)
class AGloamDoors : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamDoors* Find(const UObject* WorldContext);
	static void Arrive(AGloamGameMode& InMode, FGloamExtras&& InPlan, int32 InWish);
	virtual void Tick(float DeltaTime) override;

	const FGloamExtras& GetPlan() const { return Plan; }
	void Dress();                                            // once the floor stands
	void ShutPlain(bool bShut);                              // in the grid, for a moment: see FGloamExtrasHand::ShutPlain
	int32 Struck(const FVector& From, const FVector& To, float Reach);
	bool ShutBetween(const FVector& A, const FVector& B) const;
	bool IsLockedBetween(const FVector& A, const FVector& B) const;         // the same, of locks and bolts only
	void AddMarks(TArray<FVector>& Out) const;               // the key, once the lock has been tried
	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);
	bool PlaceOf(EGloamDoorUse Use, double Before, FVector& Out) const;     // so far in front of it, on the side it is locked from; for the console
	void GiveKey();
	int32 Mark() const;                                      // another number once the key is found or a lock or bolt has opened: worth a save

	static bool IsSmall(const AGloamFoe& Foe);               // held for four seconds, thrown by a door that bursts open

private:
	enum class EState : uint8 { Shut, Open, Broken };       // saved, never moved
	struct FLeaf
	{
		USceneComponent* Seat = nullptr;                     // Parts keeps them
		FVector Rest = FVector::ZeroVector;
		float Yaw = 0.f;
		float Swing = 0.f;                                   // degrees when open
	};
	struct FDoor
	{
		EGloamDoorUse Use = EGloamDoorUse::Plain;
		EState State = EState::Shut;
		FVector At = FVector::ZeroVector;                    // on the line of the wall
		FVector Way = FVector::ForwardVector;                // from the room outwards
		float Half = 200.f;                                  // half its width
		float Share = 0.f;                                   // 0 shut, 1 open
		float Side = 1.f;                                    // leaves swing away from whoever came
		float Nosed = 0.f;                                   // seconds until it is looked at again whether an animal wants through
		float Press = 0.f;                                   // of foes against it; 1 and it gives
		float Harm = 0.f;                                    // of the hero's blows
		float Struck = 0.f;                                  // seconds until the next blow counts
		float Barred = 0.f;                                  // shut by the hero: it does not open to him again at once
		bool bSaid = false;
		TArray<FLeaf> Leaves;
		UBoxComponent* Block = nullptr;
		TWeakObjectPtr<AGloamUsable> Handle;
	};

	void Build(int32 Index);
	void SetState(int32 Index, EState State, bool bQuiet, float Side = 1.f);
	void Burst(FDoor& Door, const FVector& From);
	void TickDoor(int32 Index, float DeltaTime, AGloamWizard* Wizard, bool bDodges);
	void PlaceKey(bool bAgain);
	void KeyBearerFell(AGloamCreature* Who, AActor* Causer);
	void OnKey(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnFarKey(AGloamUsable* Thing, AGloamWizard* Wizard);   // lever and bell
	void OnShut(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnBolt(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OpenLock();
	static double Along(const FDoor& Door, const FVector& At) { return (At - Door.At) | Door.Way; }
	static double Aside(const FDoor& Door, const FVector& At) { return FMath::Abs((At - Door.At) | FVector(-Door.Way.Y, Door.Way.X, 0.0)); }

	FGloamExtras Plan;
	int32 Wish = 0;
	TArray<FDoor> Doors;
	TWeakObjectPtr<AGloamUsable> KeyThing;
	TWeakObjectPtr<AGloamFoe> Bearer;
	UPROPERTY() TObjectPtr<USceneComponent> KeySeat;
	bool bDressed = false;
	bool bHasKey = false;
	bool bTried = false;                                    // the lock: from now on the map shows the key
	bool bWantsBearer = false;                              // the elite comes when the floor is ready
	float ChestClock = 0.f;
};
