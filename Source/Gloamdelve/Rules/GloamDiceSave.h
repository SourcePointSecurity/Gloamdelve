// What the dice remember of a hero, as it stands in the save: the book against repeats (5-A2), the planned roads (8-A6) and
// what luck still owes (8-B7). Only the fields. The rules are in GloamSeen, World/GloamRoadPick and GloamFinds.
// GloamTypes.h includes this file, so it includes nothing of the game itself.
#pragma once

#include "CoreMinimal.h"
#include "GloamDiceSave.generated.h"

// One list of the book: shapes, events, room pieces and so on. Every row stands in it once, with the time it was met last.
// Rows are names, so a list can grow without end, and a row nobody knows any more does no harm.
USTRUCT()
struct FGloamSeenList
{
	GENERATED_BODY()

	UPROPERTY() FName List;                 // never rename: saved
	UPROPERTY() int32 Times = 0;            // how often something was written into this list
	UPROPERTY() TArray<FName> Rows;         // the one met last stands last
	UPROPERTY() TArray<int32> When;         // for each row: Times when it was written
};

// The book against repeats, one for each hero.
USTRUCT()
struct FGloamSeen
{
	GENERATED_BODY()

	UPROPERTY() TArray<FGloamSeenList> Lists;
};

// One road that lies on the chart, with the numbers of its floors. A number is 0 once its floor was entered.
USTRUCT()
struct FGloamRoadPlan
{
	GENERATED_BODY()

	UPROPERTY() int32 Stretch = 0;
	UPROPERTY() int32 Road = 0;             // EGloamRoad as a number: GloamTypes.h is not known here
	UPROPERTY() int32 Number = 0;           // the road number: all its floors follow from it
	UPROPERTY() TArray<int32> Floors;       // five, the last one has the boss
};

// What bad luck has piled up.
USTRUCT()
struct FGloamOwed
{
	GENERATED_BODY()

	UPROPERTY() int32 FloorsWithoutStoried = 0;
	UPROPERTY() int32 RoadsWithoutRed = 0;  // Abyssal; only roads past floor 25 count
	UPROPERTY() bool bRedOnRoad = false;    // one fell on the road the hero walks now
};
