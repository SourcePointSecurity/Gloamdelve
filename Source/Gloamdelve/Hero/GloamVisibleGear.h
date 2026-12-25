// The armour that can be seen: dresses a body (UGloamBody) with the pieces of Tools/blender/art4b_armour.py, after what its hero wears.
// Helmet -> head; Chest -> chest, shoulders, belt and back; Gloves -> bracers and hand plates; Boots -> shins and insteps; Amulet -> lantern.
// Which piece it is comes from the base of the item (light, middle or heavy) and from the item itself, so two coats of one kind look
// different and the same coat looks the same for ever; pieces of one set choose alike. The rarity gives the shape (three grades) and
// the metal and gems (Trim_ and Heart_ slots). Cloth takes the colour of the class.
// Use: UGloamVisibleGear::Wear(Body, Hero), for the hero in the world and for a living figure on a screen alike. Calling it again is cheap.
// It looks by itself every frame whether something else is worn. Console: Gloam.Look.VisibleGear 0 takes everything off.
#pragma once

#include "GloamTypes.h"
#include "Components/ActorComponent.h"
#include "GloamVisibleGear.generated.h"

class UGloamBody;
class UGloamHero;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

// The order is that of the fitting table in the .cpp.
UENUM()
enum class EGloamGearPlace : uint8
{
	Head, Shoulder, Chest, Glove, Hand, Boot, Foot, Belt, Back, Lantern, Count UMETA(Hidden)
};

USTRUCT()
struct FGloamGearPart
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Part;
	EGloamGearPlace Place = EGloamGearPlace::Count;
	bool bRight = false;
	FVector2D Lean = FVector2D::ZeroVector;         // of what swings, in radians: X towards the back, Y towards the left
	FVector2D LeanRate = FVector2D::ZeroVector;
};

UCLASS()
class UGloamVisibleGear : public UActorComponent
{
	GENERATED_BODY()

public:
	UGloamVisibleGear();

	// Dresses the body, or finds what already dresses it. Null when there is no body or no hero.
	static UGloamVisibleGear* Wear(UGloamBody* Figure, const UGloamHero* Who);

	// The names of the pieces that an item gives, without side and ending, for example "SM_GearHeadBellHelm_Fine". For lists and tests.
	static void PiecesOf(const FGloamItem& Item, EGloamSlot Slot, bool bBackIsTaken, TArray<FName>& Out);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;
	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	uint32 Look() const;                            // changes when anything changes that can be seen
	void Refresh();
	void Clear();
	void Add(FName Piece, EGloamGearPlace Place, bool bRight, EGloamRarity Rarity);
	void Dye(UStaticMeshComponent* Part, EGloamRarity Rarity);
	void Move(FGloamGearPart& Row, float DeltaTime);
	UStaticMesh* Shape(FName Piece);
	UMaterialInterface* Skin(const FString& Name);

	UPROPERTY() TArray<FGloamGearPart> Parts;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMesh>> Shapes;             // null values: looked for once, not there
	UPROPERTY() TMap<FName, TObjectPtr<UMaterialInterface>> Skins;
	TWeakObjectPtr<UGloamBody> Body;
	TWeakObjectPtr<const UGloamHero> Hero;
	uint32 Shown = 0;
};
