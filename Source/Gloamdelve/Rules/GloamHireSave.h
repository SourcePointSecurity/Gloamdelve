// Who walks with a hero for a fee (6-F6). Rules/GloamHire.h is the only one who writes here. GloamTypes.h includes this file, so
// it knows no other of ours. Everything is kept by name.
#pragma once

#include "CoreMinimal.h"
#include "GloamHireSave.generated.h"

USTRUCT()
struct FGloamHiredHand
{
	GENERATED_BODY()

	UPROPERTY() FName Kind;                 // "HookMan": see GloamHire::WordOf
	UPROPERTY() int32 Called = 0;           // which of the names of his power he has
	UPROPERTY() int32 From = 0;             // the floor he was hired on
};

USTRUCT()
struct FGloamHireSave
{
	GENERATED_BODY()

	UPROPERTY() TArray<FGloamHiredHand> Here;      // two at most
	UPROPERTY() int32 Hired = 0;            // ever
	UPROPERTY() int32 Lost = 0;             // fell for good
};
