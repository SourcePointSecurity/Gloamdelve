// What the three powers know of a hero, as it stands in the save (6-D1 to 6-D4). Only the fields; the rules are in GloamStanding.
// GloamTypes.h includes this file, so it includes nothing of the game itself. Everything is kept by name, never by number, and
// a name that nobody knows is left alone: a later version may know it again.
#pragma once

#include "CoreMinimal.h"
#include "GloamPowerSave.generated.h"

// Somebody is on his way. Written down when it is said, so that loading again sends the same one.
USTRUCT()
struct FGloamHuntSave
{
	GENERATED_BODY()

	UPROPERTY() FName Power;                // None: nobody
	UPROPERTY() int32 Floor = 0;
	UPROPERTY() FName Leader;               // kinds of foe
	UPROPERTY() FName With;
	UPROPERTY() TArray<FName> Traits;
	UPROPERTY() int32 Name = 0;             // which name of the list of that power
	UPROPERTY() bool bCame = false;
};

// A task that a power has given, or three that it offers. What stands here was dealt once and stays.
USTRUCT()
struct FGloamDutySave
{
	GENERATED_BODY()

	UPROPERTY() FName Power;                // None: no task
	UPROPERTY() FName Deed;
	UPROPERTY() FName Against;              // the power it is done to
	UPROPERTY() FName Target;               // a kind of foe; None where the deed needs none
	UPROPERTY() FName Twist;
	UPROPERTY() FName Piece;                // of the pay
	UPROPERTY() int32 Filings = 0;
	UPROPERTY() int32 Need = 1;
	UPROPERTY() int32 Done = 0;
	UPROPERTY() int32 Until = 0;            // the last floor on which it can be done
	UPROPERTY() bool bLie = false;
	UPROPERTY() bool bBroken = false;       // the twist was not kept
};

USTRUCT()
struct FGloamPowersSave
{
	GENERATED_BODY()

	UPROPERTY() TMap<FName, int32> Standing;       // -100..100 with each
	UPROPERTY() TMap<FName, int32> Today;          // what has changed on one floor ...
	UPROPERTY() int32 TodayOf = -1;                // ... this one: FloorVisits of the hero
	UPROPERTY() FName Origin;                      // whose first standing has been counted already

	UPROPERTY() FGloamHuntSave Hunt;
	UPROPERTY() int32 HuntedIn = 0;                // the last descent with a hunter
	UPROPERTY() int32 HelpedIn = 0;                // the last descent with help
	UPROPERTY() TMap<FName, int32> Ways;           // how the hero fights, in blows; halved now and then, so what he did long ago fades
	UPROPERTY() FName Pursuer;                     // who has this road: hunter, follower, rival. Whoever is drawn first keeps it
	UPROPERTY() int32 PursuedIn = 0;               // the descent of that

	UPROPERTY() TArray<FGloamDutySave> Offers;     // three letters, see World/GloamCommissions.h
	UPROPERTY() int32 OffersOf = 0;                // the descent they were dealt for
	UPROPERTY() FGloamDutySave Duty;
	UPROPERTY() TArray<FName> Pieces;              // earned from the powers so far
	UPROPERTY() int32 DutiesDone = 0;
};
