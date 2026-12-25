// What a hero keeps about trades, camps, the kitchen and trails. Part of FGloamHeroSave ("Trades"), so it includes nothing of the
// game. Everything is kept by name: a trade, a dish or a beast may be added, and one that is gone is carried along untouched.
#pragma once

#include "CoreMinimal.h"
#include "GloamTradesSave.generated.h"

USTRUCT()
struct FGloamTradesSave
{
	GENERATED_BODY()

	// ---- The six trades. Rules/GloamTrades.h
	UPROPERTY() TMap<FName, int32> Learned;             // in quarters of a point, so that "a quarter faster" needs no fractions
	UPROPERTY() TArray<FName> Own;                      // at most two: they learn twice as fast and go on to grade 5
	UPROPERTY() bool bQuick = false;                    // an origin without trades of its own: all of them a quarter faster
	UPROPERTY() FName Birth;                            // the origin whose trades and dishes he has been given; None: not yet

	// The places of the floor with this number. Written down once, so that a grade reached on the way does not deal them again.
	UPROPERTY() int32 PlaceSeed = 0;
	UPROPERTY() TArray<FName> Places;
	UPROPERTY() int32 Worked = 0;                       // one bit for each of them that is spent
	UPROPERTY() TArray<FName> Lately;                   // kinds of the floors before, the newest last
	UPROPERTY() int32 AsideSeed = 0;                    // the floor on which Aside was counted
	UPROPERTY() TMap<FName, int32> Aside;               // points learned beside the places, at most two for each trade and floor

	// ---- The camp. Rules/GloamCampRules.h
	UPROPERTY() int32 CampStretch = 0;                  // the descent that has had its fire
	UPROPERTY() int32 CampSeed = 0;                     // the floor of that fire: who comes back to it finds it as he left it
	UPROPERTY() TArray<FName> CampActs;                 // what was done there
	UPROPERTY() FName Night;                            // who came, None: nobody
	UPROPERTY() bool bNightDone = false;
	UPROPERTY() TArray<FName> Nights;                   // the last visitors, the newest last
	UPROPERTY() int32 WatchedFloor = 0;                 // looked at from the last fire
	UPROPERTY() int32 Friends = 0;                      // people who owe him a visit
	UPROPERTY() int32 ShelfSeed = 0;                    // the floor whose dry shelf he has emptied

	// ---- The kitchen. Rules/GloamKitchen.h
	UPROPERTY() TMap<FName, int32> Larder;
	UPROPERTY() TArray<FName> Dishes;                   // recipes he knows, dishes and brews
	UPROPERTY() TArray<FName> Failed;                   // pairs that gave nothing
	UPROPERTY() FName Dish;                             // eaten; until the next camp or the harbour
	UPROPERTY() int32 DishSpent = 0;                    // of a dish that works a few times only
	UPROPERTY() TArray<FName> Flasks;                   // brews in place of tonics, the next one first

	// ---- Trails and rare beasts. Rules/GloamTrails.h
	UPROPERTY() int32 TrailSeed = 0;                    // the floor on which these three were counted
	UPROPERTY() int32 TrailStep = 0;
	UPROPERTY() int32 TrailWrong = 0;
	UPROPERTY() bool bTrailDone = false;
	UPROPERTY() TMap<FName, int32> Beasts;              // bit 0 seen, 1 hunted, 2 calmed, 3 a young one taken
	UPROPERTY() TMap<FName, int32> Hides;               // for the forge (6-E2), by beast
	UPROPERTY() TArray<FName> LastBeasts;               // the newest last

	static constexpr int32 MostOwn = 2;
	static constexpr int32 MostPlaces = 4;
	static constexpr int32 MostLately = 24;
	static constexpr int32 MostNights = 6;
	static constexpr int32 MostFlasks = 3;
	static constexpr int32 MostOfAKind = 20;            // in the larder
	static constexpr int32 MostFailed = 260;            // more than there are pairs
	void Repair();                                      // GloamTrades.cpp
};
