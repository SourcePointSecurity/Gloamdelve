// What a hero keeps about side delves and rest rooms. Part of FGloamHeroSave ("Sides"), so it includes nothing of the game.
// Kinds are kept by name and never by number: a kind may be added, and one that is gone is skipped.
#pragma once

#include "CoreMinimal.h"
#include "GloamSideSave.generated.h"

// Enough to build an earlier floor once more. Style and region are the numbers of EGloamFloorStyle and EGloamBiome, which never move.
USTRUCT()
struct FGloamFloorRecipe
{
	GENERATED_BODY()

	UPROPERTY() int32 Floor = 0;
	UPROPERTY() int32 Seed = 0;
	UPROPERTY() int32 Style = 0;
	UPROPERTY() int32 Biome = 0;
	UPROPERTY() int32 Boss = 0;                 // EGloamFoeKind; the shape of an arena asks for it
	UPROPERTY() int64 SeenSets = 0;             // what GloamLayouts::Make was given
	UPROPERTY() FIntPoint LeftChest = FIntPoint(-1, -1);    // a chest nobody opened: it is still there

	bool IsValid() const { return Floor > 0 && Seed != 0; }
};

USTRUCT()
struct FGloamSideSave
{
	GENERATED_BODY()

	UPROPERTY() TArray<FName> LastKinds;                // the newest last, at most four
	UPROPERTY() TArray<FGloamFloorRecipe> Past;         // the newest last, at most sixty
	UPROPERTY() TArray<FName> Done;                     // kinds brought to their prize at least once: the book lists them
	UPROPERTY() FName RestGift;                         // chosen at the fire of this very floor
	UPROPERTY() int32 RestVisit = 0;                    // FloorVisits of that floor: on any other the gift is over
	UPROPERTY() int32 SideVisit = 0;                    // FloorVisits of the floor whose side delve is spent: it is, as soon as he goes in

	static constexpr int32 MostKinds = 4;
	static constexpr int32 MostPast = 60;
	void Repair();                                      // GloamSidePlans.cpp
	void NoteKind(FName Id);
	void NoteFloor(const FGloamFloorRecipe& Recipe);
};
