// The plants of a floor that do something: puffcaps, grab-kelp, lantern fruit, bell reeds, oil gourds, glass thistles, air bladders,
// sleeper moss. What they do and where they grow is written in World/GloamPlantRules (Core/Wild tests it); this shows it and does it
// to whoever is there, hero and foe alike. Animals that live for themselves know the plants and walk past them.
// A TRIAL behind Gloam.Trial.Plants. One actor for all, instances of a mesh for each kind.
#pragma once

#include "GameFramework/Actor.h"
#include "World/GloamPlantRules.h"
#include "GloamPlants.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UInstancedStaticMeshComponent;
class USceneComponent;
struct FGloamHit;
enum class EGloamElement : uint8;

DECLARE_MULTICAST_DELEGATE_OneParam(FGloamBreathFound, float /*Seconds*/);

UCLASS(NotPlaceable, Transient)
class AGloamPlants : public AActor
{
	GENERATED_BODY()

public:
	AGloamPlants();
	virtual void Tick(float DeltaTime) override;

	static AGloamPlants* Grow(AGloamGameMode& Mode);            // from DressFloor; null on floors without any
	static AGloamPlants* Find(const UObject* WorldContext);
	static void BlowLanded(const UObject* WorldContext, const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit, bool bOfHero);
	static bool Hides(const AGloamWizard& Hero);                // he stands still in sleeper moss: whoever sleeps does not wake up from him

	FGloamBreathFound OnBreath;                                 // D7 listens to it; until there is something to breathe for, no bladder grows
	uint64 Keep() const;                                        // for a floor that is kept; the places come from the seed again
	void Restore(uint64 Kept);
	FString Report() const;
	void Show(GloamPlantRules::EPlant Kind, const FVector& At); // for the console: one more

private:
	struct FGrown
	{
		GloamPlantRules::FPlant Life;
		FVector At = FVector::ZeroVector;
		int32 Index = 0;                                        // in the sheet of its kind
		float Yaw = 0.f;
		float Size = 1.f;
		float Shown = -1.f;                                     // the size that is on the screen
		int32 Mark = 0;                                         // a warning that is running
		bool bBurns = false;                                    // an oil gourd's patch
		float Beat = 0.f;
		TArray<TWeakObjectPtr<AGloamCreature>, TInlineAllocator<6>> Caught;        // by this one cloud
	};

	void Plant(GloamPlantRules::EPlant Kind, const FVector& At, uint32 Seed);
	void Look(AGloamWizard* Hero);                              // ten times a second: who has come near
	void SetOff(FGrown& One, GloamPlantRules::EBy By, bool bByHero);
	void Deed(FGrown& One, AGloamWizard* Hero);
	void Going(FGrown& One, AGloamWizard* Hero, float DeltaTime);                       // while it lasts
	void Ignite(FGrown& One);
	void Hurt(const FVector& At, float Radius, float Share, EGloamElement Element, float Push, bool bStatus);
	void Draw(FGrown& One, float DeltaTime);
	void Tell(GloamPlantRules::EPlant Kind) const;

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;
	TArray<FTransform> Fixes;
	TArray<FGrown> List;
	TWeakObjectPtr<AGloamGameMode> Mode;
	float LookIn = 0.f;
	float StillFor = 0.f;                                       // of the hero
	bool bInMoss = false;
	bool bRungByHero = false;
};
