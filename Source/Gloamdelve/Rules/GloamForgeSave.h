// What the forge of round six keeps in a hero. What belongs to one piece stands in its remarks (FGloamItem::Notes), see GloamForge::Notes.
// By name, never by number, and empty by default, so that heroes of older rounds load. Knows nothing of GloamTypes.h, which includes it.
#pragma once

#include "CoreMinimal.h"
#include "GloamForgeSave.generated.h"

USTRUCT()
struct FGloamForgeSave
{
	GENERATED_BODY()

	UPROPERTY() TMap<FName, int32> Cores;           // the drawer: cores that are no part of the bag, by row of GloamForge::Cores
	UPROPERTY() TArray<FName> Stories;              // pieces with a story that this hero has held; none comes twice
	UPROPERTY() int32 StoryFloor = 0;               // FloorVisits when the last of them came, 0: none yet
	UPROPERTY() TArray<FName> Beaten;               // bosses that fell to this hero, by their page in the field book
	UPROPERTY() int32 FloorTold = 0;                // FloorVisits for which "each new floor" has happened, so that loading does not give it twice
	UPROPERTY() int32 Forged = 0;                   // so that two pieces from the same purse and bag are not the same
};
