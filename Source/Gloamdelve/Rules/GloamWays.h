// Round five: what a hero remembers of the ways down. One floor is written as its number and a few names, so that the plate at a
// hatch, the floor itself and the save all speak of the same thing. Saved inside FGloamHeroSave as "Ways".
//
// Names, never numbers of a list: a list may grow or change its order and an old hero still loads. A name nobody knows any more is
// kept in the save and simply does nothing.
#pragma once

#include "CoreMinimal.h"
#include "GloamWays.generated.h"

// One floor.
USTRUCT()
struct FGloamWayDown
{
	GENERATED_BODY()

	UPROPERTY() int32 Floor = 0;            // 0: none
	UPROPERTY() int32 Seed = 0;             // of its rooms, foes and loot
	UPROPERTY() int32 Visit = 0;            // FloorVisits of the last arrival, 0 while nobody has been there
	UPROPERTY() int32 Found = 0;            // what its past hides and the hero has taken, one bit each: nothing is found twice
	UPROPERTY() FName Shape;                // Rings, Galleries, ... see GloamHatches::ShapeOf
	UPROPERTY() FName Condition;            // of the region, see GloamConditions. None: it is as always
	UPROPERTY() FName Past;                 // see GloamPasts. None on boss floors
	UPROPERTY() FName Danger;               // Quiet, Rough or Cruel. None: there was one hatch only
	UPROPERTY() FName Gain;                 // what the plate promised besides

	bool IsValid() const { return Floor > 0 && Seed != 0; }
};

USTRUCT()
struct FGloamWaysSave
{
	GENERATED_BODY()

	UPROPERTY() FGloamWayDown Next;                 // the floor the hero is on or goes to
	UPROPERTY() TArray<FGloamWayDown> Walked;       // the last ones, the oldest first; with the one they are on
	UPROPERTY() TArray<int32> Faces;                // GloamWays::FaceOf of many more, the oldest first
	UPROPERTY() TArray<FName> Waiting;              // extras that found no place on the last floors, see GloamFloorMenu
	UPROPERTY() int32 Picked = 0;                   // hatches chosen on a plate, for the lists of deeds
	// The plates of the floor the hero is on, the exit first, chosen when he came to it. Kept, because choosing asks what he has
	// met lately, and that changes while he is there: a floor that is opened again must not have other plates.
	UPROPERTY() TArray<FGloamWayDown> Offered;
	UPROPERTY() int32 OfferedAt = 0;                // the number of that floor
	UPROPERTY() int32 PlatesRead = 0;               // one bit each: a plate that was read stays read
};

namespace GloamWays
{
	inline constexpr int32 MostWalked = 24;
	inline constexpr int32 MostFaces = 240;
	inline constexpr int32 MostWaiting = 12;
	inline constexpr int32 MostOffered = 3;

	// The same in every run of the game and on every machine, which GetTypeHash of a name is not. All dice that hang on a name use it.
	uint32 Hash(const FString& Word);
	uint32 Hash(FName Name);

	// The look of a floor as one number. Region is the name of the region.
	int32 FaceOf(const FString& Region, const FGloamWayDown& Way);

	void Remember(FGloamWaysSave& Ways, const FString& Region, const FGloamWayDown& Way);
	bool HasFace(const FGloamWaysSave& Ways, int32 Face);
	// Something is due and has to come soon: a row of GloamFloorMenu. False when it waits already.
	bool Ask(FGloamWaysSave& Ways, FName Extra);
	void Repair(FGloamWaysSave& Ways);              // shortens lists that are too long, drops broken entries
}
