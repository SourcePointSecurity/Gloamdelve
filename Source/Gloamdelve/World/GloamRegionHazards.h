// The four hazards of the two regions from floor 36 on: the night tram and the leak of Bellglass Town, the gulp and the sour spring
// of The Sleeper. One actor holds them all. The numbers stand in GloamRegions.h; every one of them hurts foes as well.
#pragma once

#include "GloamTypes.h"
#include "GloamRegions.h"
#include "GameFramework/Actor.h"
#include "GloamRegionHazards.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

UCLASS(NotPlaceable, Transient)
class AGloamRegionHazards : public AActor
{
	GENERATED_BODY()

public:
	AGloamRegionHazards();
	virtual void Tick(float DeltaTime) override;

	// AGloamHazards::Fill asks first. False: this region has none of ours. May be called again, for the hazards of a vault.
	static bool Take(AGloamGameMode* InMode, const TArray<FVector>& Spots, EGloamBiome Biome);
	static void LayRails(AGloamGameMode* InMode, const TArray<FGloamRail>& Rails);
	static AGloamRegionHazards* Find(const UObject* WorldContext);

	bool FindNear(EGloamRegionHazard Kind, const FVector& At, FVector& Out) const;     // for the console
	void SetOff(const FVector& At);         // for the console: whatever is near begins its warning now
	FString Report() const;

private:
	enum EState : uint8 { Waiting, Warning, Acting, Resting };

	struct FSpot
	{
		EGloamRegionHazard Kind = EGloamRegionHazard::Leak;
		FVector At = FVector::ZeroVector;
		float Clock = 0.f;                  // seconds in this state
		float Rest = 0.f;
		float Beat = 0.f;
		uint8 State = Waiting;
		int32 Row = INDEX_NONE;             // its instance in the sheet of its kind
		int32 Warned = 0;
		int32 Snaps = 0;
		USceneComponent* Pool = nullptr;    // sour springs only; kept by Parts
	};

	struct FTram
	{
		FVector From = FVector::ZeroVector; // the ends of its run, half a tram beyond the middle of the outer cells
		FVector To = FVector::ZeroVector;
		FVector Way = FVector::ForwardVector;
		float Length = 0.f;
		float Clock = 0.f;
		float Rest = 0.f;
		float Ran = 0.f;                    // cm of this run
		float Sheds = 0.f;
		uint8 State = Waiting;
		bool bBack = false;                 // it comes from the other end
		USceneComponent* Seat = nullptr;    // these are kept by Parts
		UPointLightComponent* Lamp = nullptr;
		TArray<TWeakObjectPtr<AGloamCreature>, TInlineAllocator<16>> Struck;
	};

	// A small foe that a gulp has swallowed, and its way back.
	struct FSwallowed
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float Clock = 0.f;
		bool bFlying = false;
	};

	static AGloamRegionHazards* FindOrMake(AGloamGameMode* InMode);
	void AddSpot(EGloamRegionHazard Kind, const FVector& At);
	void AddRail(const FGloamRail& Rail);
	UInstancedStaticMeshComponent* Sheet(TObjectPtr<UInstancedStaticMeshComponent>& Made, FName Mesh, FTransform& OutFix);
	void Everyone(const FVector& At, float Reach, TArray<AGloamCreature*, TInlineAllocator<48>>& Out) const;    // both sides, standing
	bool IsFelt(const FVector& At, float Reach) const;
	void Blow(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push, bool bStatus, TArray<AGloamCreature*>* OutStruck = nullptr);
	void Light(const FVector& At, const FLinearColor& Colour, float Candela);

	void TickTram(FTram& One, float DeltaTime, const FVector& Hero);
	void PlaceTram(FTram& One);
	void TickLeak(FSpot& One, float DeltaTime);
	void ShowJet(const FSpot& One, float Share);
	void TickGulp(FSpot& One, float DeltaTime);
	void ShowGulp(const FSpot& One, float Height);
	void Snap(FSpot& One);
	void Swallow(AGloamFoe& Foe, const FVector& At);
	void TickSwallowed(float DeltaTime);
	void SetDown(FSwallowed& One);
	void TickSour(FSpot& One, float DeltaTime);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rings;    // of the leaks
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Jets;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Gulps;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Springs;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Tracks;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SourSkin;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;             // shared: it jumps to whatever went off last

	FTransform RingFix;
	FTransform JetFix;
	FTransform GulpFix;
	FTransform SpringFix;
	FTransform TrackFix;
	TArray<FSpot> Spots;
	TArray<FTram> Trams;
	TArray<FSwallowed> Inside;
	FRandomStream Dice;
	float FlashLeft = 0.f;
	float FlashFull = 0.f;
};
