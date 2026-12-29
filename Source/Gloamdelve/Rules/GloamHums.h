// Round five: what a floor sounds like while nothing happens. Its region, its state, the weather, the hour, water and machines each
// have a hum, a loop that runs softly; and they all have a say in the music, which goes a little lower, duller or sparser.
// Which of them are heard and how loud is decided here, from plain facts: no world, no engine objects. World/GloamSoundscape
// reads the facts of the floor and plays it, Rules/GloamCues5.cpp makes the samples.
//
// Nothing of this is saved. Others use World/GloamSoundscape.h.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamConditions.h"

enum class EGloamFar : uint8;                           // GloamVoices.h: the distant noises

// Loops. The first six are the weathers, in the order of EGloamWeather after None.
enum class EGloamHum : uint8
{
	Rain, Fog, Storm, Wind, Heat, Snow,
	Night, Lap, Stream, Deep,                           // the dark hour, still water, running water, and with the head under it
	Sluice, Furnace, Fan,                               // the great machines, in the order of EGloamMachineKind after None
	Street, Heart, Grit, Growth,                        // Bellglass Town, the Sleeper, the Salt Stair, the Rootwell
	Crackle, Frost, Drips, Hiss, Glass, Leaves, Blossom, Clockwork,       // states of the regions
	Draught, Barge, Rumble,                             // out of an open hatch; a barge under way; a floor that breaks away
	Count
};

// Short tunes, about four seconds. Every floor has its own five, thrown from its number and played on the instrument of its region.
enum class EGloamPhrase : uint8
{
	Arrive,                                             // the floor begins
	Calm,                                               // a hard fight is over
	Hour,                                               // another watch
	Turn,                                               // the floor itself has changed: a machine, the weather
	Find,                                               // a hidden room and the like
	Count
};

// What the floor does to the music.
struct FGloamMood
{
	float Pitch = 1.f;                                  // of all layers together, so they stay in tune with each other
	float Dull = 0.f;                                   // Hz above which it is muffled; 0: not at all
	float Bed = 1.f;                                    // factors on the layers
	float Notes = 1.f;
	float Least = 0.f;                                  // the music never sounds calmer than this danger, 0..1
	float FarPace = 1.f;                                // how often something is heard far away
	float FarShare = 0.f;                               // how many of these are one of the two below
	EGloamFar FarA = static_cast<EGloamFar>(255);
	EGloamFar FarB = static_cast<EGloamFar>(255);
	bool bSnow = false;                                 // it lies underfoot
	int32 Tune = 0;                                     // the number the short tunes are thrown from; 0: none

	bool operator==(const FGloamMood& Other) const
	{
		return Pitch == Other.Pitch && Dull == Other.Dull && Bed == Other.Bed && Notes == Other.Notes && Least == Other.Least
			&& FarPace == Other.FarPace && FarShare == Other.FarShare && FarA == Other.FarA && FarB == Other.FarB && bSnow == Other.bSnow && Tune == Other.Tune;
	}
};

namespace GloamHums
{
	inline constexpr int32 Num = static_cast<int32>(EGloamHum::Count);
	inline constexpr int32 MostInAir = 5;               // loops without a place that run at once
	inline constexpr float LowestPitch = 0.84f;         // three half tones down, two up
	inline constexpr float HighestPitch = 1.13f;

	struct FAsk
	{
		int32 Place = 0;                                // GloamSynth: a region, or HomePlace
		GloamConditions::ERule Rule = GloamConditions::ERule::Count;      // Count: as always
		EGloamWeather Weather = EGloamWeather::None;
		EGloamSkyLight Light = EGloamSkyLight::Roof;
		EGloamWatch Watch = EGloamWatch::Still;
		EGloamJourney Journey = EGloamJourney::Walk;
		bool bUnder = false;                            // the hero's head is under water
		bool bBelow = false;                            // he is on a lower level: the sky is over the one above
		bool bHome = false;
		bool bBoss = false;                             // a boss is awake: only what one has to hear
		int32 Seed = 0;

		bool operator==(const FAsk& Other) const
		{
			return Place == Other.Place && Rule == Other.Rule && Weather == Other.Weather && Light == Other.Light && Watch == Other.Watch
				&& Journey == Other.Journey && bUnder == Other.bUnder && bBelow == Other.bBelow && bHome == Other.bHome && bBoss == Other.bBoss && Seed == Other.Seed;
		}
	};

	struct FMix
	{
		float Level[Num] = {};                          // 0..1; never more than MostInAir of them above zero
		float& Of(EGloamHum Which) { return Level[static_cast<int32>(Which)]; }
		float Of(EGloamHum Which) const { return Level[static_cast<int32>(Which)]; }
	};

	void Mix(const FAsk& Ask, FMix& Out);
	FGloamMood MoodOf(const FAsk& Ask);

	EGloamHum OfWeather(EGloamWeather Weather);         // Count: none
	EGloamHum OfMachine(EGloamMachineKind Kind);
	EGloamHum OfRegion(EGloamBiome Biome);              // the main room sound, separate from weather and music
	EGloamHum OfWater(EGloamWater Water, bool bRuns);

	const TCHAR* Name(EGloamHum Which);                 // for the console
	EGloamHum Find(const FString& Word);                // Count: nobody
	const TCHAR* Name(EGloamPhrase Which);
	EGloamPhrase FindPhrase(const FString& Word);

	// ---- The tune of a floor: four to six steps of the scale, and how long each is held, in beats.
	struct FTune
	{
		static constexpr int32 Most = 6;
		int32 Num = 0;
		int32 Step[Most] = {};                          // as in the music: five to an octave
		float Beats[Most] = {};
	};
	FTune TuneOf(int32 Seed);
	bool IsSame(const FTune& A, const FTune& B);

	// ---- When a fight is over. Danger is what the music gets, 0..1.
	struct FCalm
	{
		float Worst = 0.f;                              // since it was calm last
		float Fought = 0.f;                             // seconds
		float Rest = 0.f;                               // until the tune may come again
		bool Step(float Danger, float DeltaTime);       // true once, when a hard fight has ended
	};
	inline constexpr float CalmAfter = 8.f;             // seconds of fighting that are worth a tune
	inline constexpr float CalmRest = 100.f;
}
