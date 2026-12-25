// What a floor is besides its plan: sky and weather, the hour, machine, sunk level, journey, border, hall of the boss. One place
// decides it from the number of the floor, so that things which cannot live together never meet, plates can tell it before the floor is
// built, and loading again changes nothing. How it looks and plays belongs to the parts (World/GloamFloorParts).
//
// A part that is finished opens itself here. Until then its fact stays at the default. Pure: no world, no actors.
#pragma once

#include "GloamTypes.h"

namespace GloamBelow
{
	enum class EPart : uint8 { Sky, Weather, Watches, Harbour, Machine, Sunk, Barge, Falling, Border, Arena, Walker, Shoal, Fishing, Count };

	struct FRow
	{
		const TCHAR* Id;                                // for the console
		float Share;                                    // of the floors that may have it
		int32 FromFloor;
	};
	const FRow& Row(EPart Part);

	void Open(EPart Part);                              // the part behind it is in the game
	void Shut(EPart Part);                              // for tests, and a part that is switched off
	bool IsOpen(EPart Part);

	struct FAsk
	{
		int32 Floor = 1;
		int32 Seed = 0;
		EGloamBiome Biome = EGloamBiome::DrownedHalls;
		EGloamBiome Before = EGloamBiome::Count;        // the region of the floor above; Count: unknown or none
		EGloamWeather Harbour = EGloamWeather::None;    // unspent weather of the harbour
		EGloamWatch Watch = EGloamWatch::Still;
		int32 Levels = 1;
		bool bMachine = false;                          // the floor menu gave the machine a place
		bool bNeedsPlan = false;                        // an errand or the console wants something of this very plan: no journey
	};
	// For the hero as he stands. Levels, bMachine and bNeedsPlan are for the caller.
	FAsk AskOf(const FGloamHeroSave& Hero, int32 Floor, int32 Seed, EGloamBiome Biome);
	FGloamBelowFacts Of(const FAsk& Ask);

	// ---- Regions.
	bool MayBeOpen(EGloamBiome Biome);                  // open sky at all
	bool IsAlwaysOpen(EGloamBiome Biome);               // the Salt Stair
	float WeatherShare(EGloamBiome Biome, EGloamWeather Weather);      // weight, 0: never there

	// ---- The hour. A watch lasts eight minutes of play.
	inline constexpr float WatchSeconds = 480.f;
	inline constexpr float DaySeconds = WatchSeconds * 4.f;
	EGloamWatch WatchAt(float Clock);
	EGloamWatch NextWatch(EGloamWatch Watch);
	float WatchLeft(float Clock);                       // seconds until the next one
	float Advance(float Clock, float Seconds);          // never leaves the day, whatever comes in

	// ---- Water.
	inline constexpr float KneePace = 0.88f;            // for the hero and foes that are not large
	inline constexpr float SwimPace = 0.5f;             // of a walker who was caught by deep water
	inline constexpr float Current = 120.f;             // cm a second
	float Pace(EGloamWater Water, bool bLarge);
	bool IsWet(EGloamWater Water);                      // makes whoever stands in it wet
	bool IsShut(EGloamWater Water, bool bSwims);        // no way through

	// ---- The weather outside the harbour: one for each visit.
	EGloamWeather HarbourWeather(int32 HeroSeed, int32 Visit);

	// ---- The save.
	void Repair(FGloamHeroSave& Hero);                  // from UGloamHero::Repair, after the chart
	void TrimTravels(FGloamBelowSave& Save);            // the oldest go first, favourites stay

	FText Name(EGloamWatch Watch);
	FText Name(EGloamWeather Weather);
	FText Name(EGloamSkyLight Light);
}
