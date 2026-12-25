// Small particles and weather, drawn as instanced quads that the vertex shader moves. After a particle has been thrown
// the CPU never touches it again. Private to package 7: everyone else uses UGloamFx.
#pragma once

#include "GloamTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GloamMotes.generated.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;

// The engine would walk over every instance to find the bounds each time one changes. Ours are always "the whole floor".
UCLASS()
class UGloamMoteSet : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	virtual FBoxSphereBounds CalcBounds(const FTransform& BoundTransform) const override;
};

UCLASS()
class UGloamMotes : public UObject
{
	GENERATED_BODY()

public:
	UGloamMotes();

	// False while the materials are missing; the caller then draws its simple sparks instead.
	bool Prepare(AActor* InHolder);
	bool IsReady() const { return Holder != nullptr; }
	void Forget();

	UStaticMesh* GetSheet() const { return Sheet; }         // a flat square, 100 cm

	// A white tint keeps the colour of the kind; any other tint is the colour itself.
	// Spread 0 is a straight jet, 1 flies everywhere. Around is the size of the place they start in, cm.
	void Throw(EGloamMote Kind, const FVector& At, const FVector& Direction, int32 Count, float Speed, float Spread, float Scale,
		const FLinearColor& Tint, float Around = 6.f);
	void SetWeather(int32 Place, bool bBoss);               // a biome, or the number of biomes for the Mooring
	void ClearWeather();
	void Tick(float DeltaTime, const FVector& Focus);

	float Now() const { return Clock; }
	int32 CountAlive() const;                   // an upper bound, for the console

private:
	struct FRing
	{
		int32 Next = 0;                         // the ring: when it is full the oldest particle gives way
		int32 Room = 0;
		float LastEnd = -1.f;                   // when the last one is gone
	};

	void MakeKind(int32 Index);
	UGloamMoteSet* MakeSet(UMaterialInstanceDynamic* Skin, int32 Room, double Size);
	void Write(UGloamMoteSet& Set, int32 First, TConstArrayView<FTransform> Places, TConstArrayView<float> Numbers);

	UPROPERTY() TObjectPtr<AActor> Holder;
	UPROPERTY() TObjectPtr<UStaticMesh> Block;               // hard references, so these engine shapes are cooked with the game
	UPROPERTY() TObjectPtr<UStaticMesh> Sheet;
	UPROPERTY() TObjectPtr<UMaterialInterface> MoteBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> SmokeBase;
	UPROPERTY() TArray<TObjectPtr<UGloamMoteSet>> Sets;             // one per kind, made when first used
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Skins;
	UPROPERTY() TArray<TObjectPtr<UGloamMoteSet>> Sky;              // the layers of the weather
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> SkySkins;

	TArray<FRing> Rings;
	TArray<FTransform> PlaceBuffer;
	TArray<float> NumberBuffer;
	float Clock = 1.f;
	int32 WeatherNow = INDEX_NONE;
	bool bLooked = false;
};
