// What a hero's company adds to the save (6-F1 to F5): trust beyond a number, animals that grow, work for those who stay, and
// what has been said already. Only the fields. The rules are in GloamTrust, GloamYoung, GloamJobs and GloamNotice.
// GloamTypes.h includes this file, so it includes nothing of the game itself.
//
// Everybody is a name here: "Wenna" to "OldNan" as in EGloamCompanion, "Young" for the raised animal that is along. A name that
// nobody knows any more is kept and ignored. Trust itself is round four's FGloamCompanionState::Liking and has no second field.
#pragma once

#include "CoreMinimal.h"
#include "GloamCompanySave.generated.h"

// What stands between the hero and one of them.
USTRUCT()
struct FGloamBond
{
	GENERATED_BODY()

	UPROPERTY() FName Who;                  // never rename: saved
	UPROPERTY() float Best = 0.f;           // the most trust there ever was: what it opened stays open
	UPROPERTY() bool bWarned = false;       // they have said that they think of leaving
	UPROPERTY() bool bAway = false;         // they have left
	UPROPERTY() int32 AwayFloors = 0;       // floors since then
	UPROPERTY() float Amends = 0.f;         // what the hero did for them meanwhile
	UPROPERTY() bool bSecret = false;       // the hero has heard it
	UPROPERTY() int32 Wish = 0;             // how much of what follows from it is done
	UPROPERTY() bool bWishDone = false;
	UPROPERTY() int32 LeanA = 0;            // towards their first ending, and
	UPROPERTY() int32 LeanB = 0;            // towards their second
	UPROPERTY() FName Ending;               // None: still open
	UPROPERTY() FName Manner;               // None: stays near, as in round four
	UPROPERTY() TArray<FName> Said;         // remarks since the bag was full
	UPROPERTY() TArray<FName> Met;          // what remarks could be about since the last time everything had been said
};

// A raised animal.
USTRUCT()
struct FGloamYoungOne
{
	GENERATED_BODY()

	UPROPERTY() int32 Id = 0;               // counted up for each hero, never used twice
	UPROPERTY() FName Kind;
	UPROPERTY() FString Name;
	UPROPERTY() FName TraitA;
	UPROPERTY() FName TraitB;
	UPROPERTY() FName Colour;
	UPROPERTY() int32 EggFloors = 0;        // above zero: an egg, for so many floors more
	UPROPERTY() int32 Floors = 0;           // walked beside the hero
	UPROPERTY() float Trust = 0.f;          // of those that are not along. Whoever is along keeps it in Companions, like the others
	UPROPERTY() int32 Rest = 0;             // floors until it may have young again
};

USTRUCT()
struct FGloamJobOffer
{
	GENERATED_BODY()

	UPROPERTY() FName Row;
	UPROPERTY() int32 Floors = 2;
	UPROPERTY() int32 Seed = 0;
};

// Somebody at work, or back from it with something that the hero has not taken yet.
USTRUCT()
struct FGloamJobRun
{
	GENERATED_BODY()

	UPROPERTY() FName Row;
	UPROPERTY() FName Who;                  // a companion's name, or None for a raised animal
	UPROPERTY() int32 Young = 0;            // its Id
	UPROPERTY() int32 Floors = 2;           // left. 0: back
	UPROPERTY() int32 Seed = 0;             // of what they bring
	UPROPERTY() int32 Level = 1;            // the hero's deepest floor when they went
	UPROPERTY() FName End;                  // Good, More or Trouble: rolled when they went, told when they are back
	UPROPERTY() bool bTroubleMet = false;   // the hero has settled it, so that the other half can be had
	// One-based biome IDs chosen from the hero's seals at departure. Zero keeps jobs from older saves on their original rolls.
	UPROPERTY() uint8 RegionalCargo = 0;
	UPROPERTY() uint8 BiscuitCargo = 0;
};

USTRUCT()
struct FGloamCompany
{
	GENERATED_BODY()

	UPROPERTY() TArray<FGloamBond> Bonds;
	UPROPERTY() int32 FloorsDone = 0;       // since there is a company
	UPROPERTY() TArray<FGloamYoungOne> Young;
	UPROPERTY() int32 LastYoung = 0;        // the Id given last
	UPROPERTY() int32 YoungAlong = 0;       // whom EGloamCompanion::Young means. 0: nobody
	UPROPERTY() int32 NestSeed = 0;         // of the last floor whose nest the hero emptied: the same floor has no second one
	UPROPERTY() TArray<FGloamJobOffer> Offers;
	UPROPERTY() int32 OfferRound = 0;
	UPROPERTY() int32 OfferedAt = -1;       // FloorsDone when the offers were written
	UPROPERTY() TArray<FGloamJobRun> Jobs;
};
