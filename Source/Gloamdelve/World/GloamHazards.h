// The dangerous spots of a floor: each biome has one kind. They hurt everybody and always warn first.
// One actor holds them all. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamHazards.generated.h"

class AGloamCreature;
class AGloamGameMode;
class AGloamWizard;
class FGloamFlowGrid;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

enum class EGloamHazard : uint8 { Coil, Snare, Vent, Shards, Rift, InkHand, Ice };

UCLASS(NotPlaceable, Transient)
class AGloamHazards : public AActor
{
	GENERATED_BODY()

public:
	AGloamHazards();
	virtual void Tick(float DeltaTime) override;

	// Same floor and seed on a visit or a reload. The two regional hazards take turns.
	static EGloamHazard KindFor(EGloamBiome Biome, const FGloamFloorInfo& Info);
	void Fill(AGloamGameMode* InMode, FGloamFlowGrid& Flow, const TArray<FVector>& Spots, EGloamBiome Biome);
	void Disturb(const FVector& At, float Radius);          // something died or broke here: shards near it go off
	FVector NearestTo(const FVector& At) const;             // for the console; At itself when there are none
	bool StopNear(const FVector& At, float Radius);         // for good. Not one that is going off already; false when there was none

	// Round five, where two regions grow into each other (World/GloamBorders).
	TSet<FIntPoint> Home;                                   // the only cells in which the rift opens; empty: the whole floor
	TWeakObjectPtr<AGloamHazards> Beside;                   // hazards of the other region: they hear whatever these hear

private:
	friend struct FGloamBookHand;

	struct FHazard
	{
		FVector At = FVector::ZeroVector;
		float Clock = 0.f;                      // seconds in this state
		float Rest = 0.f;                       // how long this state lasts
		int32 Warning = 0;
		uint8 State = 0;                        // 0 waiting, 1 warning, 2 resting, 3 gone
	};

	void TickOne(int32 Index, float DeltaTime, const AGloamWizard* Hero);
	void TickRift(float DeltaTime, const AGloamWizard* Hero);
	void Strike(FHazard& One);
	void HurtAll(const FVector& At, float Radius, float Share, EGloamElement Element, float Push, TArray<AGloamCreature*>* OutStruck = nullptr);
	bool IsTrodden(const FVector& At, float Radius) const;
	void Show(int32 Index, float Height);       // scales the instance; 0 hides it
	float WarnSeconds() const;
	void BendAir(float DeltaTime, const AGloamWizard* Hero);   // over the vents near the hero
	UInstancedStaticMeshComponent* MakeSheet(FName Mesh, FTransform& OutFix);
	void HangIcicle(int32 Index, float Top);    // height of its upper end; below zero hides it

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Sheet;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Icicles;   // over the ice, one for each patch
	UPROPERTY() TObjectPtr<USceneComponent> RiftSeat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> RiftBody;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;     // shared: it jumps to whatever went off last

	EGloamHazard Kind = EGloamHazard::Coil;
	FTransform SheetFix;
	FTransform IcicleFix;
	TArray<FHazard> List;
	float FlashLeft = 0.f;
	float LookLeft = 0.f;
	float HazeClock = 0.f;                  // until the air over the vents bends again
	// The Star Vault's rift has no place of its own.
	FVector StoodAt = FVector::ZeroVector;
	float StoodFor = 0.f;
	float RiftClock = -1.f;                     // below zero: shut
	float RiftRest = 0.f;
	FVector RiftAt = FVector::ZeroVector;
	bool bRiftStruck = false;
};
