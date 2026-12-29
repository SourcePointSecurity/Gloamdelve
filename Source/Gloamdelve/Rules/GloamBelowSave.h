// Round five, second half: the words that weather, hours, water, machines and journeys share, and what a hero keeps of them.
// GloamTypes.h includes this file, so it includes nothing of the game but the save of the side delves, whose recipe of a floor
// the travel book uses as well. The rules are in Rules/GloamBelow, the parts of the floor in World/GloamFloorParts.
#pragma once

#include "CoreMinimal.h"
#include "World/GloamSideSave.h"
#include "Rules/GloamBiomeMask.h"
#include "GloamBelowSave.generated.h"

// All of these are saved or written into kept floors: never rename or move one, new ones go before Count.

// The four hours below, eight minutes each. The same order as GloamWildRules::EWatch.
UENUM()
enum class EGloamWatch : uint8 { Still, Rising, Dark, Ebb, Count };

UENUM()
enum class EGloamWeather : uint8 { None, Rain, Fog, Storm, Wind, HotSun, Snow, Count };

// What lights a floor. Roof: it lies under one, as every floor did.
UENUM()
enum class EGloamSkyLight : uint8 { Roof, Morning, Noon, Dusk, Moon, Count };

UENUM()
enum class EGloamWater : uint8 { Dry, Ankle, Knee, Deep, Count };

// The great machines of a floor (EGloamMachine is the engineer's own).
UENUM()
enum class EGloamMachineKind : uint8 { None, Sluice, Furnace, Fan, Count };

// How a floor is crossed. Barge and Falling bring a plan of their own.
UENUM()
enum class EGloamJourney : uint8 { Walk, Barge, Falling, Count };

// One floor in the travel book. Kinds are names: one that is gone is shown without.
USTRUCT()
struct FGloamTravelEntry
{
	GENERATED_BODY()

	UPROPERTY() FGloamFloorRecipe Recipe;               // floor, seed, region: enough for the Old Floor to build it again
	UPROPERTY() int32 Visit = 0;                        // FloorVisits of that time
	UPROPERTY() FName Past;                             // GloamPasts
	UPROPERTY() FName Condition;                        // GloamConditions
	UPROPERTY() FName Landmark;                         // GloamSightRules
	UPROPERTY() EGloamWeather Weather = EGloamWeather::None;
	UPROPERTY() EGloamSkyLight Light = EGloamSkyLight::Roof;
	UPROPERTY() float Seconds = 0.f;                    // spent there
	UPROPERTY() FString BestFind;                       // its name as it was read; empty: nothing worth a line
	UPROPERTY() int32 BestRarity = 0;                   // EGloamRarity as a number, for the colour
	UPROPERTY() bool bFavourite = false;
};

USTRUCT()
struct FGloamBelowSave
{
	GENERATED_BODY()

	// The first floor on which the Salt Stair and the Rootwell may come. 0: not settled yet, UGloamHero::Repair does it.
	UPROPERTY() int32 LandsFrom = 0;
	// First five-floor stretch on the expanded chart. Absent on old saves, resolved after their last promised road.
	UPROPERTY() int32 AtlasFrom = 0;
	// One byte per stretch, biome + 1, zero for unchosen. Keeps a visit stable even after the 40-road log rolls over.
	UPROPERTY() TArray<uint8> AtlasRoute;
	// One lifetime mark per region for defeating a boss there. A replay cannot repay the same milestone.
	UPROPERTY() uint32 AtlasSeals = 0;
	// Keep the first word under its old name and width. The second is absent on earlier saves.
	UPROPERTY() uint32 AtlasSealsHigh = 0;
	// Existing two-word saves keep their 36 stamps. Words for the outer islands start empty.
	UPROPERTY() uint64 AtlasSealsOuter = 0;
	FGloamBiomeMask Seals() const { return {AtlasSeals | (static_cast<uint64>(AtlasSealsHigh) << 32), AtlasSealsOuter}; }
	void SetSeals(FGloamBiomeMask Value)
	{
		AtlasSeals = static_cast<uint32>(Value.Low);
		AtlasSealsHigh = static_cast<uint32>(Value.Low >> 32);
		AtlasSealsOuter = Value.High;
	}
	UPROPERTY() float WatchClock = 0.f;                 // seconds into the four watches
	UPROPERTY() EGloamWeather HarbourWeather = EGloamWeather::None;     // of the last visit; the next floor under open sky most likely has it, and then it is spent
	UPROPERTY() TArray<FGloamTravelEntry> Travels;      // the newest last
	UPROPERTY() TMap<FName, int32> FishCaught;          // ever, for the book
	UPROPERTY() TMap<FName, int32> FishHeld;            // to be used as bait
	UPROPERTY() TMap<FName, float> FishBest;            // the heaviest, in kilograms
	// One mark of the hero's own on the map, of the visit it was set on.
	UPROPERTY() int32 MarkVisit = 0;
	UPROPERTY() FIntPoint MarkCell = FIntPoint(-1, -1);
	// The pool at the dock: how many of its three catches were taken, and after which floor (FloorVisits). See Rules/GloamFish.
	UPROPERTY() int32 HarbourFishedOn = 0;
	UPROPERTY() int32 HarbourFished = 0;

	static constexpr int32 MostTravels = 60;            // favourites stay beyond that
	static constexpr int32 MostFavourites = 5;
};
