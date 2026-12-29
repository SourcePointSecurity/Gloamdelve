// Crates, urns and whatever else breaks. One actor holds all of a floor: the things themselves, their flying lids and
// their bits are instances, so a whole store room can go at once. Crates also open with one press. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GloamFloorBuilder.h"
#include "GameFramework/Actor.h"
#include "GloamBreakables.generated.h"

class AGloamGameMode;
class AGloamWizard;
class FGloamFlowGrid;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;

enum class EGloamBit : uint8 { Wood, Pot, Glass, Stone, Metal, Count };

UCLASS(NotPlaceable, Transient)
class AGloamBreakables : public AActor
{
	GENERATED_BODY()

public:
	AGloamBreakables();
	virtual void Tick(float DeltaTime) override;

	void Fill(AGloamGameMode* InMode, FGloamFlowGrid* InFlow, const TArray<FGloamBreakSpot>& Spots, EGloamBiome InBiome);

	int32 SmashCircle(const FVector& At, float Radius);                         // returns how many broke
	int32 SmashLine(const FVector& From, const FVector& To, float HalfWidth);

	// Opening by hand. INDEX_NONE when no shut crate is within reach.
	int32 FindShut(const FVector& At, float Reach, double& OutFar) const;
	void Open(int32 Index);
	int32 NumLeft() const;                                                      // unbroken, with their loot still inside
	int32 NearestLeft(const FVector& At) const;
	int32 TideCrate() const;                                                  // INDEX_NONE if absent or spent
	FText CrateVerb(int32 Index) const;
	FVector SpotOf(int32 Index) const { return Things.IsValidIndex(Index) ? Things[Index].At : FVector::ZeroVector; }

	// Bits without a thing: walls that fall in, nests that burst.
	void Throw(EGloamBit What, const FVector& At, const FVector& Way, int32 Count, float Speed, float Scale = 1.f);

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	struct FThing
	{
		EGloamBreakable Kind = EGloamBreakable::Crate;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
		float Scale = 1.f;
		int32 Index = 0;                        // in the sheet of its kind
		TWeakObjectPtr<UBoxComponent> Block;
		bool bBroken = false;
		bool bEmpty = false;                    // opened by hand, so there is nothing left inside
	};
	struct FLid
	{
		FVector At = FVector::ZeroVector;
		FVector Speed = FVector::ZeroVector;
		FQuat Turn = FQuat::Identity;
		FVector Axis = FVector::RightVector;
		float Spin = 0.f;                       // radians per second
		float Scale = 1.f;
		float Age = -1.f;                       // below zero: still on its crate
	};
	struct FBit
	{
		FVector At = FVector::ZeroVector;
		FVector Speed = FVector::ZeroVector;
		FQuat Turn = FQuat::Identity;
		FVector Axis = FVector::RightVector;
		float Spin = 0.f;
		float Scale = 1.f;
		float Left = 0.f;                       // seconds; nothing is drawn at zero
	};
	struct FFlare
	{
		float Left = 0.f;
		float Life = 1.f;
		float Peak = 0.f;
	};

	UInstancedStaticMeshComponent* MakeSheet(FName Mesh, int32 Count, bool bShadow, FTransform& OutFix);
	int32 BreakAll(const TArray<int32>& Hit, const FVector& From);
	void Break(int32 Index, const FVector& Way, bool bLoud);
	void FlyLid(int32 LidIndex, const FVector& Way, float Lift);
	void Flare(const FVector& At, const FLinearColor& Colour, float Candela, float Seconds);
	bool Fall(FVector& At, FVector& Speed, float& Spin, float Rest, float DeltaTime) const;    // true once it lies still
	void TickLids(float DeltaTime);
	void TickBits(float DeltaTime);
	void TickGlow(float DeltaTime);
	void ReleaseSeal(const FVector& At, bool bOpened);
	EGloamBit NativeBit() const;

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;       // one for each EGloamBreakable, may be null
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> LidSheet;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> BitSheets;    // one for each EGloamBit
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> FlareLights;
	UPROPERTY() TObjectPtr<UPointLightComponent> CrateGlow;                     // sits on the nearest shut crate

	FGloamFlowGrid* Flow = nullptr;             // the game mode's; it outlives this actor
	TArray<FTransform> SheetFixes;
	TArray<FTransform> BitFixes;
	FTransform LidFix;
	TArray<FThing> Things;
	TArray<FLid> Lids;                          // one for each crate, in the order of the crate sheet
	TArray<FBit> Bits;                          // BitsPerSheet for each kind in turn
	TArray<int32> NextBit;
	TArray<int32> LiveBits;
	TArray<FFlare> Flares;
	EGloamBiome Biome = EGloamBiome::DrownedHalls;
	int32 GlowOn = INDEX_NONE;
	float GlowLook = 0.f;
	float GlintLeft = 0.f;
	float Clock = 0.f;
	bool bLidsMove = false;
};
