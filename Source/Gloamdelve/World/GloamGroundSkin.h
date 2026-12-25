// One ground for a whole floor: stone, mud, growth and water that flow into each other instead of tiles that end in straight edges.
// A TRIAL (plan 1.1) behind Gloam.Trial.Ground, off by default. It changes nothing but looks: the tiles, what blocks, what is
// wet and what footsteps sound like stay the same. Nothing is saved.
//
// How: the tiles stay, so Nanite, shadows and the light cache keep working, but they wear materials of the master M_GloamGround
// (Tools/ue_ground.py). Those read a small picture of the floor that is painted here, four dots to a tile:
//   R soil, G growth, B water, A distance to the walls. In R, G and B the border lies at one half.
// The material then lets each layer fill the joints first and the high stones last, so no border is a line.
#pragma once

#include "GloamTypes.h"
#include "UObject/Object.h"
#include "GloamGroundSkin.generated.h"

class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UTexture2D;
struct FGloamLayout;

namespace GloamGroundSkins
{
	inline constexpr int32 Dots = 4;            // to one side of a tile, so each is a metre wide
	inline constexpr float Reach = 200.f;       // cm on both sides of a border that the picture can tell
	inline constexpr float ShoreWander = 55.f;  // cm the seen edge of water may lie from the edge that counts
	inline constexpr float SoilWander = 150.f;

	bool IsOn();                                // Gloam.Trial.Ground

	// What makes this floor's ground differ from the next one's in the same region.
	struct FTemper
	{
		float Soil = 0.f;                       // more or less of it, in parts of the picture's range
		float Growth = 0.f;
		float Lean = 0.f;                       // how much gathers along the walls
		float Clump = 1.f;                      // size of the patches
		FLinearColor SoilShift = FLinearColor::White;
		FLinearColor GrowShift = FLinearColor::White;
		FVector2f Drift[7] = {};                // where each noise begins
		FVector2f Shift = FVector2f::ZeroVector;    // cm, moves all surfaces, so that no two floors have the same stones
	};
	FTemper Roll(int32 Seed);

	// The floor as the painter sees it. All masks are by cell, row by row.
	struct FSheet
	{
		int32 Width = 0;
		int32 Height = 0;
		bool bLaidSoil = true;                  // Soil says where it lies. False: the region has none of its own, so noise decides
		TArray<uint8> Open;
		TArray<uint8> Wall;                     // closed, and not a chasm
		TArray<uint8> Path;
		TArray<uint8> Soil;
		TArray<uint8> Water;
	};
	void Paint(const FSheet& Sheet, const FTemper& Temper, TArray<FColor>& Out);    // Width x Dots by Height x Dots

	const TCHAR* SetOf(EGloamBiome Biome);      // "Halls", "Kelp" and so on, as in the names of the materials
	bool LaysSoil(EGloamBiome Biome);           // the second floor tile is soil, not something built
	bool IsTile(FName Mesh);
	FName TileFor(EGloamBiome Biome, FName Tile, const FIntPoint& Cell);     // stone in place of a tile of soil
}

UCLASS(Transient)
class UGloamGroundSkin : public UObject
{
	GENERATED_BODY()

public:
	// Tiles: what the floor was laid with, by cell; none where it is closed. False when the materials are missing.
	bool Begin(const FGloamLayout& Plan, EGloamBiome InBiome, int32 Seed, const TMap<FIntPoint, FName>& Tiles, const TArray<bool>& Wet);
	void Dress(UPrimitiveComponent& Part);      // changes the materials of one set of tiles
	void SetEdgeDark(float Share);              // 0 none, 1 black at the walls
	void Follow(const FVector& Feet, bool bInWater);    // rings on the water, every frame
	void Clear();

	bool IsUsed() const { return Map != nullptr; }
	FString Report() const;

private:
	UMaterialInstanceDynamic* SkinFor(const FString& Slot);

	UPROPERTY() TObjectPtr<UTexture2D> Map;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> Skins;    // by slot; null when there is none
	GloamGroundSkins::FTemper Temper;
	EGloamBiome Biome = EGloamBiome::DrownedHalls;
	FVector2f Span = FVector2f(1.f, 1.f);       // cm
	FVector LastRing = FVector::ZeroVector;
	int32 NextRing = 0;
	float EdgeDark = 0.12f;
	float PaintMs = 0.f;
};
