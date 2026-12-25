// The six animals of the harbour that have a page in the field book, and the lamps that goals have earned. The two cats belong
// to the Mooring and only get a hand to be petted with; gull, crab, rat and moth walk rounds of their own on the deck.
// Following means: staying near while the animal walks its round. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "Rules/GloamFieldBook.h"
#include "GloamBookAnimals.generated.h"

class AGloamGameMode;
class AGloamMooring;
class AGloamUsable;
class AGloamWizard;
class USceneComponent;

UCLASS(NotPlaceable, Transient)
class AGloamBookAnimals : public AActor
{
	GENERATED_BODY()

public:
	AGloamBookAnimals();
	virtual void Tick(float DeltaTime) override;

	static void Open(AGloamGameMode* Mode, AGloamMooring* Mooring);          // one line in AGloamGameMode::OpenMooring
	bool PlaceOf(GloamFieldBook::EAnimal Which, FVector& Out) const;         // for the console
	void PetNow(GloamFieldBook::EAnimal Which);

private:
	struct FPet
	{
		GloamFieldBook::EAnimal Which = GloamFieldBook::EAnimal::CatOne;
		FVector At = FVector::ZeroVector;
		FVector Goal = FVector::ZeroVector;
		float Yaw = 0.f;
		float Rest = 1.f;                                   // seconds until it goes on
		float Step = 0.f;
		float Walked = 0.f;                                 // cm with the hero beside it
		float Pleased = 0.f;                                // seconds in which it has had enough
		bool bMet = false;
		bool bFollowed = false;                             // on this visit
		TWeakObjectPtr<USceneComponent> Joint;
		TWeakObjectPtr<AGloamUsable> Hand;
	};

	void Fill(AGloamGameMode* InMode, AGloamMooring* InMooring);
	void AddPet(GloamFieldBook::EAnimal Which, const FVector& At, USceneComponent* Joint);
	void AddLamps();
	void Pet(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Walk(FPet& One, float DeltaTime);
	bool FindSpot(const FVector& Near, double Least, double Most, FVector& Out) const;

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	TArray<FPet> Pets;
	TArray<FVector> Busy;                                   // where somebody else wants the press: no animal takes it there
	FRandomStream Dice;                                     // which way they go: nothing that is ever rolled for a hero
	int32 LastLine = INDEX_NONE;
};
