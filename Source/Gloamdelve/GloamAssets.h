// Finds our meshes, materials and icons, and stands in engine shapes when one is missing.
// OWNER: package 9. What stands in the public section stays; members may be added.
#pragma once

#include "GloamTypes.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GloamAssets.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

struct FGloamMesh
{
	UStaticMesh* Mesh = nullptr;                // null when the list says shape None and the asset is missing
	FTransform Fix = FTransform::Identity;      // scale and offset that give a stand-in the listed size and pivot
	UMaterialInterface* Material = nullptr;     // set only for a stand-in
	bool bStandIn = false;
	bool bSolid = false;                        // the list says it blocks movement
};

// A tinted stand-in material. The engine refuses a dynamic instance as the parent of another one, so the shared
// stand-ins are constant instances made at run time; parts can then have dynamic instances of their own.
UCLASS(Transient)
class UGloamStandInMaterial : public UMaterialInstanceConstant
{
	GENERATED_BODY()

public:
	void Build(UMaterialInterface* Base, const FLinearColor& Colour);
};

UCLASS()
class UGloamAssets : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UGloamAssets();
	static UGloamAssets* Get(const UObject* WorldContext);

	// Names are those in GloamMeshList.inl and the lists it includes, for example "SM_FloorSlate".
	// For instances use: InstanceTransform = Find(Name).Fix * PlacementTransform.
	FGloamMesh Find(FName MeshName);

	// Sets mesh, material and relative transform, and turns off collision, overlaps and navigation.
	// Part must be attached to a joint, because Dress writes its relative transform.
	void Dress(UStaticMeshComponent* Part, FName MeshName);

	UMaterialInterface* Material(EGloamMat Mat);
	UMaterialInterface* FloorMaterial(EGloamMat Mat);        // as the floor wears it: laid over the world, worn and wet. Falls back to the plain one

	// Every material we make has: vector Tint, scalar Rough, Metal, Glow, Flash.
	// The stand-in material only has a vector "Color"; this helper sets whichever exists.
	static void Paint(UMaterialInstanceDynamic* Mid, const FLinearColor& Tint, float Glow);

	UTexture2D* Icon(FName IconName);           // null when missing: draw a labelled box instead

	// Thins out scenery that stands between the camera and the hero: 0 = solid, 1 = gone. Its shadow stays.
	// Only the "_W" materials know it (walls and props, not floors or moving things). For one instance of an
	// instanced mesh use custom data float 0 with the same meaning.
	static void SetGone(UPrimitiveComponent* Part, float Gone);

	// Lets go of everything found so far, so that the art of regions left behind can be collected. Find loads again what is needed.
	void Forget();

private:
	friend class UGloamFx;
	UMaterialInterface* SparkMaterial();        // glow for instanced meshes; the glow stand-in cannot be used on those

	// Hard references, so these engine assets are cooked with the game.
	UPROPERTY() TObjectPtr<UStaticMesh> BoxShape;
	UPROPERTY() TObjectPtr<UStaticMesh> BallShape;
	UPROPERTY() TObjectPtr<UStaticMesh> TubeShape;
	UPROPERTY() TObjectPtr<UStaticMesh> ConeShape;
	UPROPERTY() TObjectPtr<UMaterialInterface> LitBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> GlowBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> VeilBase;

	// Null values are kept too: they mean "looked for once, not there".
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Meshes;
	// Each local player's Slate brushes own their recently used icons. Keep
	// only weak links here so a tour of the whole roster can be collected.
	TMap<FName, TWeakObjectPtr<UTexture2D>> Icons;
	UPROPERTY() TMap<EGloamMat, TObjectPtr<UMaterialInterface>> OwnMaterials;
	UPROPERTY() TMap<EGloamMat, TObjectPtr<UMaterialInterface>> FloorMaterials;
	UPROPERTY() TMap<EGloamMat, TObjectPtr<UMaterialInterface>> StandIns;
	UPROPERTY() TObjectPtr<UMaterialInterface> LitGlow;
};
