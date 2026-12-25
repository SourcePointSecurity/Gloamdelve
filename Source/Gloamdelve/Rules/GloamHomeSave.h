// What a hero's home remembers: who lives there, what they think, what has happened, what stands in the cabin. Round six, part G.
// Only the fields. The rules are in Rules/GloamHome, GloamHappenings, GloamCabin and GloamAshore.
// GloamTypes.h and Rules/GloamHarbour.h include this file, so it includes nothing of the game itself.
//
// Everything that is a list of the design is saved by name. A name nobody knows any more is kept and does nothing, so a hero may go
// back to an older build and come again. Numbers begin at their defaults, so older heroes load as heroes without a house.
#pragma once

#include "CoreMinimal.h"
#include "Misc/Guid.h"
#include "GloamHomeSave.generated.h"

USTRUCT()
struct FGloamHomePerson
{
	GENERATED_BODY()

	UPROPERTY() FName Id;                   // a row of Tables/home_people.txt; never rename: saved
	UPROPERTY() int32 Where = 0;            // GloamHome::EWhere as a number: 0 waits for a bed, 1 lives here, 2 gone and writes letters
	UPROPERTY() int32 Step = 0;             // -3 cold .. 3 fond
	UPROPERTY() int32 Due = 0;              // votes from the harbour that count when the next descent ends
	UPROPERTY() int32 Met = 0;              // the descent they were met in
	UPROPERTY() int32 Moved = 0;            // the descent in which Where changed last
	UPROPERTY() bool bWarned = false;       // the next descent decides whether they stay
	UPROPERTY() int32 Turned = 0;           // which way they went last: -1, 0, 1
	UPROPERTY() FName Why;                  // the word that did it
	UPROPERTY() TArray<FName> Learned;      // words the hero has seen them care about
	UPROPERTY() TArray<int32> Told;         // lines that were said, until all of them were
	UPROPERTY() int32 UsedOne = -1;         // the descent (or the visit) in which each service was used last
	UPROPERTY() int32 UsedTwo = -1;
};

USTRUCT()
struct FGloamHomeLetter
{
	GENERATED_BODY()

	UPROPERTY() FName From;
	UPROPERTY() int32 Line = 0;
	UPROPERTY() int32 At = 0;               // the descent it came after
	UPROPERTY() int32 Filings = 0;          // enclosed by somebody who left as a friend; 0 once it was taken out
	UPROPERTY() bool bRead = false;
};

USTRUCT()
struct FGloamHome
{
	GENERATED_BODY()

	// The house.
	UPROPERTY() TArray<FGloamHomePerson> People;        // everybody who was ever met, in that order
	UPROPERTY() int32 Descent = 0;                      // bosses felled since the house keeps count. Its own number, so that no other rule can move it
	UPROPERTY() TMap<FName, float> Tally;               // what was done since the last boss, by GloamHome's sources
	UPROPERTY() float Since = -1.f;                     // SecondsPlayed when this descent began; below zero: not known
	UPROPERTY() int32 Visit = 0;                        // the last MooringVisits that was looked after
	UPROPERTY() TArray<FGloamHomeLetter> Letters;       // the newest stands last, at most twenty

	// What single people keep for the hero.
	UPROPERTY() FName Dish;                             // Tam: until this descent ends
	UPROPERTY() int32 Owing = 0;                        // Sark
	UPROPERTY() int32 MoreTonics = 0;                   // handed out on the next floor
	UPROPERTY() TArray<FName> Promised;                 // by heroes ashore, for the next floor: "Ward", "Secret"
	UPROPERTY() int32 GiftTaken = 0;                    // Nim: the visit whose gift was taken
	UPROPERTY() FGuid LinesFor;                         // Mirelle: the thing whose two lines lie on the table, paid for
	UPROPERTY() int32 LinesAt = -1;

	// What has happened.
	UPROPERTY() FName Event;                            // waits for an answer
	UPROPERTY() TArray<FName> Past;                     // the last ones, the newest stands last

	// A room of one's own.
	UPROPERTY() TArray<FName> Things;                   // what the hero has, in the order it came
	UPROPERTY() TArray<FName> Standing;                 // what stands in the working places, at most three
	UPROPERTY() TArray<FName> Trophies;                 // on the wall: names of the bosses
	UPROPERTY() TMap<FName, FName> Picks;               // for the next descent, or the one the hero is in: thing and answer
	UPROPERTY() TArray<FName> Spent;                    // things whose answer has come true
	UPROPERTY() FName DrawnRoom;                        // Map table: the room it put on a floor, and the number of that floor:
	UPROPERTY() int32 DrawnFor = 0;                     // a floor that is opened again has to come out the same
	UPROPERTY() int32 PicksFor = 0;                     // the descent they were made for
	UPROPERTY() int32 Banked = 0;                       // Strongbox
	UPROPERTY() int32 Doubled = 0;                      // Tackle box: finds that still count double
};

// A hero who stays ashore. Lives in the harbour of all heroes, so in Harbour.sav.
USTRUCT()
struct FGloamAshore
{
	GENERATED_BODY()

	UPROPERTY() FGuid Id;                               // the hero, whose own file stays where it is
	UPROPERTY() FString HeroName;
	UPROPERTY() FName Class;                            // name of EGloamHeroClass, so that this file knows no enum
	UPROPERTY() int32 Level = 1;
	UPROPERTY() int32 Deepest = 1;
	UPROPERTY() FName Origin;                           // of round seven; None before that
	UPROPERTY() FName Habit;                            // one the hero chose to pass on; None: none was known
	UPROPERTY() TMap<FGuid, int32> Helped;              // which other hero was helped, and in which of his descents
};
