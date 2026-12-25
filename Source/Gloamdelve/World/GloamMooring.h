// The Mooring: rafts, lamps, an old bell, and everybody who lives there. Plan is pure, so the tests can walk over it.
// Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GloamSetPieces.h"
#include "GameFramework/Actor.h"
#include "GloamMooring.generated.h"

class AGloamMooringPerson;
class AGloamUsable;
class AGloamWizard;
class UStaticMeshComponent;

struct FGloamFolkPlace
{
	EGloamFolk Who = EGloamFolk::Orla;
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f;
};

namespace GloamMooring
{
	const FIntPoint BoatCell(1, 2);                         // no rail here: the boat lies alongside
	constexpr int32 BoatSide = 2;                           // -X

	void Plan(const FGloamFloorInfo& Facts, FGloamSetPlan& Out);
	TArray<FGloamFolkPlace> Folk();
	TArray<FTransform> Seats();                             // by the fire, the best view first
	FVector BellAt();
	FVector StashAt();
}

// Runs the harbour: talk, screens, cats, gulls, fish, the fire. There is nothing here that could hurt anybody.
UCLASS(NotPlaceable, Transient)
class AGloamMooring : public AActor
{
	GENERATED_BODY()

public:
	AGloamMooring();
	virtual void Tick(float DeltaTime) override;

	void Fill(AGloamGameMode* InMode, bool bFirstVisit);
	void Greet(EGloamFolk Who);                             // makes somebody say a line
	void GreetAll(float Seconds);                           // each in turn, for the console

private:
	friend class AGloamBookAnimals;                         // pets the cats
	friend class AGloamHarbourRafts;                        // lets people speak, startles the gulls and names the cats
	struct FCat
	{
		FVector At = FVector::ZeroVector;
		FVector Goal = FVector::ZeroVector;
		float Yaw = 0.f;
		float Rest = 0.f;
		float Step = 0.f;
	};
	struct FGull
	{
		double Wide = 2000.0;
		double High = 700.0;
		double Angle = 0.0;
		double Turn = 0.2;                                  // radians a second
	};

	void OnFolk(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnFellow(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void OnBell(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnFire(AGloamUsable* Thing, AGloamWizard* Wizard);        // the page of the second calling
	void OnStash(AGloamUsable* Thing, AGloamWizard* Wizard);
	void Say(AGloamMooringPerson* Person, const FText& Line);
	void Open(EGloamScreen Screen);
	AGloamMooringPerson* PersonOf(EGloamFolk Who) const;
	UStaticMeshComponent* Animal(FName Mesh, USceneComponent*& OutJoint);
	void TickAnimals(float DeltaTime, const AGloamWizard* Hero);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<USceneComponent> Fire;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<AGloamMooringPerson>> People;       // the five, in the order of Folk()
	UPROPERTY() TArray<TObjectPtr<AGloamMooringPerson>> Fellows;      // the other heroes
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> CatJoints;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> GullJoints;
	UPROPERTY() TObjectPtr<USceneComponent> FishJoint;
	TWeakObjectPtr<AGloamUsable> Chest;
	TArray<FCat> Cats;
	TArray<FGull> Gulls;
	TArray<bool> Greeted;
	FVector FishFrom = FVector::ZeroVector;
	FVector FishTo = FVector::ZeroVector;
	float FishAge = -3.f;                                   // below zero: seconds until the next jump
	float TalkClock = 0.f;                                  // seconds until somebody else may speak up
	float WelcomeClock = 0.f;
	int32 WelcomeStep = INDEX_NONE;
	float ParadeEvery = 0.f;
	float ParadeClock = 0.f;
	int32 ParadeAt = INDEX_NONE;
	float GullClock = 9.f;
	float HazeClock = 0.f;                                  // until the air over the fire bends again
	bool bChestOpen = false;
};
