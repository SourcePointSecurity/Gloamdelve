// How the animals of a floor live while nobody looks: whom they hunt, whom they flee, what draws them, when they sleep.
// Plain C++ without the engine, so that Core/Wild can run a hundred floors in a console program and Paper/wild can be held
// against it line by line. GloamWild.h is the part that knows actors.
//
// One field holds all animals of a floor and steps four times a second. Animals near the hero have a body in the world (bReal):
// the field tells it where to go and whom to strike, the body moves and strikes by itself. All others are dots that this field
// moves and lets fight. Places are cm from the corner of the grid; the grid is the floor's.
#pragma once

#include <cstdint>
#include "Rules/GloamBiomeMask.h"

namespace GloamWildRules
{
	inline constexpr int MostWide = 72;
	inline constexpr int MostAnimals = 80;
	inline constexpr int MostSpots = 48;
	inline constexpr int MostRemains = 16;
	inline constexpr int MostNews = 64;
	inline constexpr int TrailLong = 24;
	inline constexpr int MostThinking = 24;             // of all of them in one step
	inline constexpr int MostPaths = 6;                 // searched in one step
	inline constexpr double Beat = 0.25;                // seconds of one step
	inline constexpr double Cell = 400.0;
	inline constexpr double Softer = 0.5;               // they strike one another at half strength
	inline constexpr double HeroShare = 1.0 / 3.0;      // of the harm: from here on the whole prize is his

	enum class ESort : uint8_t { KelpHound, LanternCrab, GutterEel, CinderMoth, InkRay, BellJelly, RustBoar, MirrorEelet, StarOwl, GlassHeron, Siltling, Count };
	inline constexpr int NumSorts = static_cast<int>(ESort::Count);
	enum class EDraw : uint8_t { Blood, Flame, Dark, Water, Shine, Grain, Ink, Quiet, Count };
	enum class EDoing : uint8_t { Roam, Sleep, Graze, Eat, Stalk, Hunt, Harry, Flee, Home, Warn, Defend, Hero, Count };
	enum class EWatch : uint8_t { Still, Rising, Dark, Ebb, Count };
	enum class EMood : uint8_t { Attack, Threaten, Shy };   // towards the hero
	enum class ENews : uint8_t { Met, Struck, Fell, Call, Warned, OnHero, Born };

	constexpr uint32_t Bit(ESort What) { return 1u << static_cast<int>(What); }
	constexpr uint32_t Bit(EDraw What) { return 1u << static_cast<int>(What); }
	constexpr uint32_t Bit(EWatch What) { return 1u << static_cast<int>(What); }

	struct FRow
	{
		ESort Sort;
		const char* Name;
		double Health, Blow, Speed;             // as in Rules/GloamTables.cpp; a test holds them together
		double Every;                           // seconds between two blows
		double Reach;                           // between the two middles, cm
		double Sight;
		double Flight;                          // whoever it fears may come this near
		double Courage;                         // strength it wants on its side before it starts, or stands, a fight
		uint32_t Hunts;
		uint32_t PackHunts;                     // only from four of them on, and never head on
		uint32_t WetHunts;                      // only while they stand in water or at its edge
		uint32_t Fears;
		uint32_t Draws;
		uint32_t Shuns;                         // draws of others that it keeps away from
		uint32_t Awake;                         // watches in which it is at its liveliest
		double Place;                           // it defends this much ground around its nest; 0: none
		double Hunger;                          // seconds from full to starving
		double SpotFeeds;                       // how far a draw can still its hunger: 0 wholly, 0.3 only so far
		bool bMeat;                             // eats what has fallen
		bool bDrifts;                           // hunts nothing on purpose, but stings what comes to it
		bool bHerd;                             // keeps together on its walks
		EMood Mood;
		double HeroNear;                        // the hero may come this near before it minds
		int MinFloor;
		double Cost;                            // of a floor's foe budget
		FGloamBiomeMask Homes;                         // bits of EGloamBiome
	};
	const FRow& Row(ESort Sort);

	// Would one hunt the other, in whichever direction? Same kind: never.
	bool AreFoes(ESort A, ESort B);
	bool MayHunt(ESort Hunter, ESort Prey, int Kin);

	struct FDice                                // xorshift: the same in C++ and in Python
	{
		uint32_t State = 1;
		void Seed(uint32_t Value);
		uint32_t Next();
		double Unit();                          // 0 up to but not 1
		int Below(int Count);
	};

	struct FGround
	{
		int Wide = 0, High = 0;
		uint8_t Open[MostWide * MostWide] = {};
		uint8_t Wet[MostWide * MostWide] = {};

		bool In(int X, int Y) const { return X >= 0 && Y >= 0 && X < Wide && Y < High; }
		bool IsOpen(int X, int Y) const { return In(X, Y) && Open[Y * Wide + X] != 0; }
		bool OpenAt(double X, double Y) const;
		bool WetAt(double X, double Y) const;
		bool NearWet(double X, double Y) const;
		int CellAt(double X, double Y) const;   // -1 outside
		bool Sees(double Ax, double Ay, double Bx, double By) const;
	};

	struct FSpot { double X = 0.0, Y = 0.0; EDraw What = EDraw::Dark; double Left = 1.0; };
	struct FRemains { double X = 0.0, Y = 0.0; double Food = 0.0; };
	struct FNews { ENews What = ENews::Call; int A = -1, B = -1; };

	struct FAnimal
	{
		ESort Sort = ESort::Siltling;
		bool bUp = false;
		bool bReal = false;                     // a body in the world moves and strikes for it
		bool bNear = false;                     // thinks four times a second instead of once
		double X = 0.0, Y = 0.0;
		double HomeX = 0.0, HomeY = 0.0;
		double Health = 1.0;                    // share
		double Food = 0.3, Rest = 0.3, Safety = 0.0;       // needs, 0 none to 1 dire
		EDoing Doing = EDoing::Roam;
		double DoingFor = 0.0;
		int Target = -1;                        // whom it hunts, flees or warns
		double LostFor = 0.0;                   // seconds without having seen the target
		int HurtBy = -1;
		double HurtAgo = 1000.0;
		double HuntRest = 0.0;                  // gave up a hunt: does not begin the next at once
		double BlowLeft = 0.0;
		double CallLeft = 30.0;
		bool bGoal = false;
		double GoalX = 0.0, GoalY = 0.0;
		double Pause = 0.0;
		double Pace = 0.0;                      // share of its speed; 0 stands
		double WayX = 0.0, WayY = 0.0;          // unit vector, or zero
		double StillFor = 0.0;                  // seconds without a step; asleep, or with its enemy within reach, does not count
		double WorstStill = 0.0;
		double StuckFor = 0.0;
		double Aside = 0.0;                     // walks past something it got stuck on
		double LastX = 0.0, LastY = 0.0;
		double BackIn = 0.0;                    // since it fell; below zero its place is free for a young one
		uint64_t NoWay = 0;                     // spots that no way leads to
		FDice Dice;
		int Trail[TrailLong] = {};
		int TrailNum = 0, TrailAt = 0, TrailGoal = -1;
		double TrailAge = 0.0;
	};

	struct FHero
	{
		bool bThere = false;                    // false: fallen, hidden or not on this floor
		double X = 0.0, Y = 0.0;
	};

	// What a saved floor keeps of one animal: eight bytes.
	struct FPacked { uint8_t CellX = 0, CellY = 0, Health = 255, Food = 0, Rest = 0, Safety = 0, Doing = 0, Flags = 0; };

	class FField
	{
	public:
		FGround Ground;
		FHero Hero;
		EWatch Watch = EWatch::Still;
		bool bStorm = false;                    // owls and moths stay at home
		double Haze = 0.0;                      // nobody sees farther through fog; 0: clear
		bool bReplace = false;                  // for the brawl: whoever fell is back at its nest after 20 s
		bool bRestless = false;                 // the same: nobody grows tired or full
		int Num = 0;
		FAnimal A[MostAnimals];
		int NumSpots = 0;
		FSpot Spots[MostSpots];
		FRemains Remains[MostRemains];
		int NumNews = 0;
		FNews News[MostNews];                   // of the last step
		int Meetings = 0;                       // two kinds that are foes saw each other and one of them minded
		int Falls = 0;
		int Births = 0;
		int Thoughts = 0, Paths = 0;            // in the last step
		int MostThoughts = 0;

		void Clear();
		int Add(ESort Sort, double X, double Y, uint32_t Seed);     // -1 when it is full
		void AddSpot(EDraw What, double X, double Y);
		void Step();                            // always Beat seconds
		void Harm(int Victim, double Share, int By);        // By -1: the hero, a trap, whatever else
		void HitBy(int Victim, int By);         // the two halves of Harm, for bodies: the world counts their health itself
		void Fallen(int Victim, int By);
		void Scare(double X, double Y, double Radius);      // a bang, volt in the water, a blaze
		void TurnOnHero(int Index, bool bTellKin);
		void HeroLost(int Index);               // back to its own life
		FPacked Pack(int Index) const;
		void Unpack(int Index, const FPacked& From);
		double PowerOf(int Index) const;

	private:
		struct FView
		{
			int Threat = -1; double ThreatGap = 1e9;
			int Prey = -1; double PreyGap = 1e9;
			int Intruder = -1; double IntruderGap = 1e9;
			int Kin = 1;
			double KinPower = 0.0;
		};
		void Look(int Index, FView& Out) const;
		double PowerAround(int Index, double Reach) const;
		int KinAround(int Index, double Reach) const;
		void Raise(int Index);
		void GrowUp();
		int KinLeft(ESort Sort) const;
		void Think(int Index);
		bool ThinkOfHero(int Index);
		bool Dares(int Index, const FView& View) const;
		void ThinkOfFood(int Index, const FView& View);
		void Begin(int Index, EDoing What, int Target);
		void GoTo(int Index, double X, double Y, double Pace);
		void FleeFrom(int Index, double X, double Y);
		void RoamOn(int Index, int Reach);
		void Steer(int Index);
		void Walk(int Index);
		void Strike(int Index);
		bool FindTrail(int Index, int Goal);
		void Tell(ENews What, int One, int Other);
		void NoteMeeting(int One, int Other);
		bool IsShunned(ESort Sort, double X, double Y) const;
		int FindSpot(FAnimal& Me, uint32_t Wanted, double Reach) const;
		int FindRemains(const FAnimal& Me, double Reach) const;

		int Ticks = 0;
		double Clock = 0.0;
		double YoungIn = 0.0;
		double LastMet[NumSorts][NumSorts] = {};
		int16_t Steps[MostWide * MostWide] = {};       // to the goal of the trail that is searched just now
		int Queue[MostWide * MostWide] = {};
	};

	// The harm that a foe has taken, by who dealt it: decides what its fall is worth.
	struct FHarm
	{
		float Hero = 0.f;                       // the hero, his friends, and whatever nobody dealt: fire, traps, falling lamps
		float Foes = 0.f;
	};
	enum class EPrize : uint8_t { Whole, Half };        // Half: half the experience and nothing to pick up
	EPrize PrizeOf(const FHarm& Harm);

	// ---------------------------------------------------------------- Who shares a floor

	struct FWeb { ESort A; int AMin, AMax; ESort B; int BMin, BMax; };     // two kinds that have something to do with each other
	int NumWebs();
	const FWeb& Web(int Index);
	bool WebFits(int Index, int Floor, FGloamBiomeMask Home);                      // Home: the bit of the floor's region
	EDraw LureOf(int Index);                // lies within three metres of the nest of the first kind and brings the second one there
	EDraw TableOf(int Index);               // what the first kind lives on, to be laid beside the nest of the second; Count: it only hunts
	int PickWeb(int Floor, FGloamBiomeMask Home, uint32_t Without, FDice& Dice);   // -1: none lives here yet. Without: webs that were taken already

	// ---------------------------------------------------------------- Signs

	inline constexpr int SignsEach = 3;
	inline constexpr int MostSigns = 14;
	struct FSign { ESort Sort = ESort::Siltling; int Which = 0; int CellX = 0, CellY = 0; int RoomsAway = 0; int Nest = 0; };
	struct FNest { ESort Sort = ESort::Siltling; int CellX = 0, CellY = 0; int Heads = 1; };
	const char* SignText(ESort Sort, int Which);        // plain English, for the field book and the hand's label
	// RoomOf: one number for each cell, -1 in a passage. The rarest kind always gets all three. Returns how many were laid.
	int LaySigns(const FGround& Ground, const int* RoomOf, const FNest* Nests, int NumNests, uint32_t Seed, FSign* Out);
	// How many rooms one enters on the way from a cell to every other; -1 where no way leads. Out holds Wide x High numbers.
	void RoomsFrom(const FGround& Ground, const int* RoomOf, int FromCell, int* Out);
}
