// What the choices of a hero leave in his save: the crossing of the floor he is on, the echoes that wait, what he owes and what he
// has heard. Rules/GloamChoices.h is the only one who writes here. GloamTypes.h includes this file, so it knows no other of ours.
//
// Everything is kept by name. A name that nobody knows is left alone when it is only remembered, and dropped when it waits.
#pragma once

#include "CoreMinimal.h"
#include "GloamChoicesSave.generated.h"

// An echo on its way.
USTRUCT()
struct FGloamEchoWaiting
{
	GENERATED_BODY()

	UPROPERTY() FName Echo;
	UPROPERTY() FName From;                 // the crossing, talk or origin that planted it
	UPROPERTY() int32 Planted = 0;          // steps, see FGloamChoicesSave::Step
	UPROPERTY() int32 Due = 0;
};

// What this floor has for him. It belongs to the step and not to the visit: whoever falls and tries again finds the same
// crossing, and nothing at all once he has answered.
USTRUCT()
struct FGloamChoiceHere
{
	GENERATED_BODY()

	UPROPERTY() int32 Step = 0;
	UPROPERTY() FName Crossing;             // None: there is none on this floor
	UPROPERTY() FName Answer;
	UPROPERTY() FName Echo;
	UPROPERTY() FName EchoFrom;
	UPROPERTY() bool bEchoOver = false;
	UPROPERTY() bool bKnelt = false;        // somebody has gone down on his knees here already
	UPROPERTY() bool bCollector = false;    // the collector has been answered here
	UPROPERTY() bool bCalled = false;       // she has come to this floor: counted once, however often he falls
	UPROPERTY() bool bRumour = false;       // found
};

USTRUCT()
struct FGloamDebt
{
	GENERATED_BODY()

	UPROPERTY() int32 Borrowed = 0;
	UPROPERTY() int32 Owing = 0;            // 0: this place is empty
	UPROPERTY() int32 Due = 0;              // the last step on which it may be paid
	UPROPERTY() int32 Calls = 0;            // of the collector
	UPROPERTY() int32 WorkUntil = 0;        // a step; 0: he works off nothing
	UPROPERTY() int32 Work = 0;             // GloamStoryCore::EWork as a number: never moved
	UPROPERTY() int32 Need = 0;
	UPROPERTY() int32 Done = 0;
};

USTRUCT()
struct FGloamRumour
{
	GENERATED_BODY()

	UPROPERTY() FName Id;
	UPROPERTY() int32 Road = 0;             // EGloamRoad as a number: GloamTypes.h is not known here
	UPROPERTY() int32 Floor = 0;
	UPROPERTY() bool bTrue = true;
	UPROPERTY() bool bFound = false;
};

// For the life page: the last few answers.
USTRUCT()
struct FGloamChoiceMade
{
	GENERATED_BODY()

	UPROPERTY() FName Crossing;
	UPROPERTY() FName Answer;
	UPROPERTY() int32 Floor = 0;
};

USTRUCT()
struct FGloamChoicesSave
{
	GENERATED_BODY()

	UPROPERTY() int32 Step = 0;             // floors entered, a floor that is tried again counted once
	UPROPERTY() int32 Walk = 0;             // of them those without a boss
	UPROPERTY() int32 LastFloor = 0;        // the one of that step
	UPROPERTY() FGloamChoiceHere Here;
	UPROPERTY() TArray<FGloamEchoWaiting> Waiting;      // five at most
	UPROPERTY() bool bOriginEcho = false;               // the trouble of his origin has been planted
	UPROPERTY() bool bOriginGift = false;               // a debtor has the weapon that he owes for
	UPROPERTY() bool bOwed = false;                     // a floor without room for it (a journey) was to have a crossing: the next one has it
	UPROPERTY() TArray<FGloamDebt> Debts;
	UPROPERTY() int32 Repaid = 0;                       // debts, for the name he has with lenders
	UPROPERTY() int32 HeardFor = 0;                     // the stretch the rumours speak of
	UPROPERTY() TArray<FGloamRumour> Rumours;
	UPROPERTY() TArray<FName> HeardLately;              // twelve
	UPROPERTY() TArray<FGloamChoiceMade> Made;          // twelve, the newest last
	UPROPERTY() int32 Spared = 0;
};
