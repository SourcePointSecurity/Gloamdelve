// Three powers that want the deep: how they think of a hero, who fights whom on a floor, who comes after him and who comes to help.
// 6-D1, 6-D2 and 6-D4. Rules and tables only, without the engine: Core/Powers compiles this file as it is and plays wars with it.
// What Unreal has to do with it stands in World/GloamPowers and Foes/GloamHunters.
//
// All dice come from the number of the hero or of the floor, so loading again never rolls again.
#pragma once

#include <cstdint>

namespace GloamPowerRules
{
	// Saved by WordOf, never as a number.
	enum class EPower : uint8_t { Office, Choir, Hands, Count };
	inline constexpr int NumPowers = static_cast<int>(EPower::Count);
	const char* WordOf(EPower Power);                   // "BrassOffice": the name in the save, never changed
	inline constexpr int Index(EPower Power) { return static_cast<int>(Power); }

	// The same stream on every machine.
	class FDice
	{
	public:
		explicit FDice(uint32_t Seed, uint32_t Salt = 0u);
		uint32_t Next();
		int Below(int Count);                           // 0 when Count is not above 0
		float Unit();                                   // 0 <= x < 1
	private:
		uint64_t State;
	};

	// ---------------------------------------------------------------- Standing

	inline constexpr int MostStanding = 100;
	inline constexpr int HelpGain = 10;                 // helping one ...
	inline constexpr int HelpCost = 7;                  // ... costs this with the other
	inline constexpr int MostOnAFloor = 15;             // up or down with one power, whatever happens there
	inline constexpr int PeaceBroken = 5;               // struck people who had let him pass

	enum class EMood : uint8_t { Hunted, Disliked, Stranger, Known, Trusted };
	EMood MoodOf(int Standing);                         // <= -60, <= -25, between, >= 25, >= 60
	inline constexpr int PriceOf(EMood Mood) { return Mood <= EMood::Disliked ? 2 : 1; }           // their traders

	struct FStanding
	{
		int Points[NumPowers] = {};
		int Today[NumPowers] = {};                      // what has changed on the floor he is on

		int Change(EPower Whom, int By);                // returns what it really was, after both limits
	};

	// How the world of a hero begins: one of three wars, and one of its two sides ahead.
	struct FStart
	{
		EPower A = EPower::Office;                      // the side that is ahead
		EPower B = EPower::Choir;
		EPower Third() const { return static_cast<EPower>(3 - Index(A) - Index(B)); }
	};
	FStart StartOf(uint32_t HeroSeed);

	// ---------------------------------------------------------------- Who fights

	enum class EBody : uint8_t { Usher, Tender, Bailiff, Warden, Diver, Cantor, Priest, Runner, HookMan, LampThief, Count };
	inline constexpr int NumBodies = static_cast<int>(EBody::Count);

	struct FBody
	{
		const char* Word;                               // of the kind of foe
		EPower Power;
		float Health, Hit, Speed, Radius, Cost;         // the rows of GloamTables; a test compares them
		int FromFloor;
	};
	const FBody& Body(EBody Which);

	inline constexpr int MostKindsInMuster = 4;
	struct FMuster
	{
		EPower Power;
		int FromFloor;
		int UntilFloor;                                 // 0: for ever
		struct FPart { EBody Which; int Count; } Parts[MostKindsInMuster];
	};
	int NumMusters();
	const FMuster& Muster(int Index);
	// Share of health a muster brings against that other one, so that both win about half of their wars. No single number for a
	// muster can do this: a barrel is worth much against five who stand together, and little against three. 1 when they never meet.
	float GritOf(int Index, int Against);
	int HeadsOf(const FMuster& Row);
	bool Fits(const FMuster& Row, int Floor);

	inline constexpr int WarFrom = 6;                   // the floor
	inline constexpr float WarShare = 0.25f;            // of the floors without a boss; the floor menu rolls it
	inline constexpr float MainWarShare = 0.7f;         // how often it is the war of this hero's world and not another one
	inline constexpr float AheadGrit = 1.05f;           // the side that is ahead brings the healthier people

	struct FWar
	{
		EPower Side[2] = { EPower::Office, EPower::Choir };
		int Which[2] = { -1, -1 };                      // musters
		float Grit[2] = { 1.f, 1.f };
		bool IsValid() const { return Which[0] >= 0 && Which[1] >= 0; }
	};
	FWar WarOf(uint32_t FloorSeed, const FStart& Start, int Floor);

	// What a blow of one side does to the other, as a share of what it does to the hero. Health grows faster than harm on the way
	// down, so this evens it out: a war takes as long on floor 60 as on floor 6. After WearyAfter seconds everybody tires, and
	// there is no war that does not end.
	inline constexpr float Bite = 0.55f;
	inline constexpr float WearyAfter = 29.f;
	inline constexpr float MostWarSeconds = 60.f;
	float HarmShare(int Floor, float Seconds);

	// Whom one of them goes for: the nearest, but not where many are already.
	struct FSpot { float X, Y; bool bUp; int On; };     // On: how many go for this one now
	int PickAim(float X, float Y, const FSpot* Enemies, int Count, int Now);
	inline constexpr float AimEvery = 1.2f;             // seconds between two looks
	inline constexpr float CrowdCosts = 170.f;          // cm for each who is there already

	// ---------------------------------------------------------------- What the hero had to do with it

	enum class EVerdict : uint8_t { Watched, HelpedFirst, HelpedSecond, StruckBoth };
	// Harm: what the hero took from each side, as a share of all the health it came with.
	EVerdict Judge(float HarmFirst, float HarmSecond);
	inline constexpr float CountsAsHelp = 0.2f;         // less than this nobody notices
	inline constexpr float Forgiven = 0.12f;            // and this much may hit the wrong side in the heat of it

	// ---------------------------------------------------------------- Peace

	inline constexpr float PeaceReach = 250.f;          // nearer than this they stop being polite
	inline constexpr float PeaceXp = 0.6f;              // of what they would have been worth, when he leaves the floor
	inline constexpr float PeaceSeen = 1400.f;          // counts as passed when he was this near once and saw them
	inline constexpr float PeaceCalls = 900.f;          // one that is struck tells those so near

	// ---------------------------------------------------------------- Hunters and helpers (D4)

	inline constexpr int FloorsOfDescent = 5;           // the fifth has the boss
	inline constexpr float HunterNever = 1500.f;        // near the arrival
	inline constexpr float HelpUnder = 0.35f;           // of the hero's health
	inline constexpr float HelpStays = 24.f;            // seconds
	int StepOf(int Floor);                              // 1 to 5
	int DescentOf(int Floor);                           // from 1

	// The floor of a descent on which a hunter waits: 2 to 4, so that there is one before it to say so and it is never the boss's.
	int HunterStep(uint32_t HeroSeed, int Descent);
	// The floor for a hunt that is told on this floor; 0: not now. A hero who made himself hated late still gets his word first.
	int HuntFloor(uint32_t HeroSeed, int ToldOn);

	struct FHunters { EBody Leader; EBody With; };
	FHunters HuntersOf(EPower Power, int Floor, uint32_t Seed);
	struct FPatrol { EBody Who[3]; };
	FPatrol PatrolOf(EPower Power, int Floor, uint32_t Seed);

	// What a hero does most, and what one takes along against him. The order is that of the traits in GloamHunters.cpp.
	enum class EWay : uint8_t { Thrown, Close, Around, Lasting, Holding, Count };
	enum class EAnswer : uint8_t { Mirrored, Shrouded, Overwound, Resounding, Volatile, Snaring, Twinned, Plated, Magnetic, Tidebound, Siphoning, Homebound, Count };
	struct FAnswers { EAnswer First, Second; };
	FAnswers AnswersTo(EWay Way, uint32_t Seed);

	// ---------------------------------------------------------------- Who holds the roads (D2)

	inline constexpr float HeldShare = 0.6f;            // of all floors from WarFrom on
	inline constexpr int PostsToTurn = 3;               // broken posts of one power after which a road is another's
	enum class EHolder : uint8_t { Office, Choir, Hands, Nobody };
	// Road: which one of the chart, any number that stays the same for it. The side that is ahead holds more.
	EHolder HolderOf(uint32_t HeroSeed, int Descent, int Road, const FStart& Start);
}
