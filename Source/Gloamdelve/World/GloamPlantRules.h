// Plants that do something, five of round five (5-G4): which of them grow on a floor, where, and what each does when somebody
// comes or strikes it. Plain C++ without the engine: Core/Wild tests it. World/GloamPlants.h shows them and does the harm.
//
// They work on foes as well as on the hero, so all of them are tools: a hero who knows them walks his hunters through them.
#pragma once

#include "Foes/GloamWildRules.h"

namespace GloamPlantRules
{
	inline constexpr int MostPlants = 20;
	inline constexpr int FewestPlants = 8;
	inline constexpr double Pace = 500.0;               // the hero on foot, cm/s: every mark can be left at this speed
	inline constexpr double React = 0.5;                // after half a second
	inline constexpr double MossStill = 0.8;            // seconds of standing until the moss hides him
	inline constexpr double FruitShare = 0.04;          // of the full health, once
	inline constexpr double KelpHero = 0.8;             // seconds held
	inline constexpr double KelpFoe = 2.0;
	inline constexpr double Drowse = 2.0;               // foes in the puffcap's cloud; the hero is slowed as long
	inline constexpr double Breath = 10.0;

	// Kept in saved floors by its number: new ones at the end.
	enum class EPlant : uint8_t { Puffcap, GrabKelp, LanternFruit, BellReed, OilGourd, GlassThistle, AirBladder, SleeperMoss, Count };
	inline constexpr int NumPlants = static_cast<int>(EPlant::Count);
	enum class ESoil : uint8_t { Any, Dry, Wet };
	enum class EStage : uint8_t { Ready, Marked, Open, Spent };
	enum class EBy : uint8_t { Step, Blow, Flame };     // Flame: a blow with fire in it

	struct FRow
	{
		EPlant Plant;
		const char* Name;
		const char* What;                   // one line for the first time it is met
		double Reach;                       // who comes this near sets it off; 0: only a blow does
		double Radius;                      // of what it does
		double Wait;                        // seconds between the first sign and the deed
		double Lasts;                       // seconds the deed goes on
		double Rest;                        // seconds until it can do it again; below zero: never
		bool bBlow;                         // a blow sets it off
		ESoil Soil;
		int MinFloor;
		FGloamBiomeMask Homes;                     // bits of EGloamBiome
	};
	const FRow& Row(EPlant Plant);

	struct FPlace { EPlant Plant = EPlant::Puffcap; double X = 0.0, Y = 0.0; };     // cm from the corner of the grid

	// What this floor is like. The conditions of 5-A set these; until then all of them are false.
	struct FWeather
	{
		bool bFlooded = false;              // more kelp and reeds, no oil
		bool bFrost = false;                // thistles, no puffcaps
		bool bDive = false;                 // D7: air is worth something. Without it no bladder grows
	};

	// Two or three kinds, 8 to 20 plants, in groups of two to four. Never in a passage, never near Keep (start, exit, chests).
	// RoomOf: one number for each cell, -1 in a passage. Same seed, same plants. Returns how many.
	int Lay(const GloamWildRules::FGround& Ground, const int* RoomOf, int Floor, FGloamBiomeMask Home, const FWeather& Weather, unsigned Seed,
		const FPlace* Keep, int NumKeep, FPlace* Out);
	int KindsFor(int Floor, FGloamBiomeMask Home, const FWeather& Weather, EPlant* Out);           // all that could grow here

	struct FPlant
	{
		EPlant Kind = EPlant::Puffcap;
		EStage Stage = EStage::Ready;
		double Left = 0.0;                  // seconds in this stage
	};
	enum class ENow : uint8_t { Nothing, Mark, Deed, Over, Back };       // what has just happened to a plant

	bool Touch(FPlant& Plant, EBy By);                  // true: it has been set off; its first sign is due now
	ENow Step(FPlant& Plant, double Seconds);           // Deed once, in the moment the wait is over

	// A floor that is kept: two bits for each plant are enough. 0 ready, 1 spent; whatever was going on is over.
	uint64_t Pack(const FPlant* Plants, int Num);
	void Unpack(FPlant* Plants, int Num, uint64_t Kept);
}
