// What the armoury of round eleven keeps in a hero and in an item. Everything is saved by name, never by number, and empty by default,
// so that heroes of older rounds load. This header knows nothing of GloamTypes.h, which includes it.
#pragma once

#include "CoreMinimal.h"
#include "GloamArmourySave.generated.h"

// One remark on an item: what kind it is, which row of a table, and a number. Kinds of the armoury: see GloamArmoury::Notes.
// A remark whose kind or row this version does not know stays where it is and does nothing.
USTRUCT()
struct FGloamItemNote
{
	GENERATED_BODY()

	UPROPERTY() FName Kind;
	UPROPERTY() FName Row;
	UPROPERTY() int32 Count = 0;
};

// One block in FGloamHeroSave.
USTRUCT()
struct FGloamArmourySave
{
	GENERATED_BODY()

	UPROPERTY() TMap<FName, int32> FamilyUse;       // points of mastery, by family
	UPROPERTY() TMap<FName, uint8> FamilyForks;     // two bits for each of the grades 5, 10, 15: 0 open, 1 the first, 2 the second
	UPROPERTY() TMap<FName, int32> FamilyLast;      // FloorVisits when a weapon of the family was last in hand: fair finds
	UPROPERTY() TArray<FName> KindsHeld;            // bases of weapons this hero has held
	UPROPERTY() TArray<FName> AwakeNames;           // named things that work, four at most
	UPROPERTY() TArray<FName> Rubbings;             // engravings that were found
	UPROPERTY() TMap<FName, int32> Pearls;          // loose ones: name and size, "Salt2"
	UPROPERTY() TMap<FName, int32> Whetstones;      // one stone for each family, and what it holds
	UPROPERTY() TMap<FName, FName> LookOver;        // by name of the slot: the look worn over what is really worn
	UPROPERTY() bool bWeightSeen = false;           // Bram has shown his page. Until then an old hero counts as middle
	UPROPERTY() bool bSecondOut = false;            // the two weapons have changed places
	UPROPERTY() bool bStarted = false;              // an old hero has been given the first grades
};
