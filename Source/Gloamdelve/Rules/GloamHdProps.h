// The detailed chests, weapons and things of rooms from Tools/blender/kit_hd_props.py, in place of the simple ones.
// Names: <old name>[_<Grade>]_HD for the quality levels high and ultra, _LT for small. Grades are the names of EGloamRarity, and
// Moonlit and Abyssal are there already for the day the enum has them.
// UGloamAssets::Find asks here first, so whoever dresses a part keeps using the old name, or the graded one from Graded().
// Console: Gloam.Look.HdProps 0 brings the simple pieces back, for everything that is dressed from then on.
// Console: Gloam.ShowChests [open] stands all seven chests round the hero, lids open or shut.
#pragma once

#include "GloamTypes.h"

class UStaticMesh;
class UStaticMeshComponent;

namespace GloamHdProps
{
	bool IsOn();

	// "Plain", "Etched", ... as the asset names spell them.
	FString GradeName(EGloamRarity Rarity);

	// SM_SeaChest and Abyssal give SM_SeaChest_Abyssal. The old name when there is no such piece, or the switch is off.
	FName Graded(FName Old, const FString& Grade);
	FName Graded(FName Old, EGloamRarity Rarity);

	// The old name of a graded one; any other name comes back as it is.
	FName Plain(FName Any);

	// The detailed mesh for an old or a graded name at the quality level of now. Null when there is none: then the old piece serves.
	UStaticMesh* Mesh(FName Any, TMap<FName, TObjectPtr<UStaticMesh>>& Cache);

	// What an item looks like in the hand. The bases of round four have two or three shapes each, and the item's own number says which:
	// two Harbour Crooks need not look alike. Plain up to Etched, Fine for Gilded and Moonlit, Wondrous above.
	FName Held(const FGloamItemBase& Base, const FGloamItem& Item);

	// SM_HeldTideCrook_Fine_HD gives SM_HeldTideCrook. Any other name comes back as it is.
	FName HeldKind(FName Any);

	// The metal and the stones of the shapes above take the colours of the rarity: slots Trim_ and Heart_. Leaves other meshes alone.
	void Gild(UStaticMeshComponent* Part, EGloamRarity Rarity);

	// The light over a closed chest: its grade's colour, and Usual for a plain one.
	FLinearColor ChestLight(const FString& Grade, const FLinearColor& Usual);
}
