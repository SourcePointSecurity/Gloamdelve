// Commissions of the three powers, 6-D3: a deed, a target, a time and a twist, put together so that every one of them can be done.
// Rules and tables only, without the engine: Core/Powers/DutyTest.cpp compiles this file as it is.
// What a commission does in the world stands in World/GloamCommissions. Words are saved, numbers of rows never.
#pragma once

#include "Foes/GloamPowerRules.h"

namespace GloamDutyRules
{
	using GloamPowerRules::EBody;
	using GloamPowerRules::EPower;

	enum class EDeed : uint8_t { Thin, Stand, Marked, Open, Search, Smash, Silence, Carry, Count };
	enum class ETwist : uint8_t { Whole, NoFire, NoBrine, NoVolt, NoTonic, TellNobody, Soon, Near, Far, Alone, Upright, Steady, Count };
	inline constexpr int NumDeeds = static_cast<int>(EDeed::Count);
	inline constexpr int NumTwists = static_cast<int>(ETwist::Count);
	const char* WordOf(EDeed Deed);
	const char* WordOf(ETwist Twist);
	EDeed DeedOf(const char* Word);                     // Count for a word nobody knows
	ETwist TwistOf(const char* Word);

	// Two sorts of twist. A promise is kept from the first moment on, and is broken once. A manner decides which deeds count.
	bool IsPromise(ETwist Twist);
	bool Fits(EDeed Deed, ETwist Twist);
	bool IsFelling(EDeed Deed);                         // it has somebody who falls: only then near and far mean anything

	inline constexpr int NeedsStanding = 10;            // before they ask anybody
	inline constexpr int NumOffers = 3;
	inline constexpr int LastStep = 3;                  // floors of a descent on which they stand and wait
	inline constexpr int LieOneIn = 6;
	inline constexpr int HearsLies = 3;                 // grade of Listening
	inline constexpr int Gain = 8;                      // standing with the giver ...
	inline constexpr int Cost = 6;                      // ... and with the one it was done against
	inline constexpr int LateCost = 3;                  // took it and never came back
	inline constexpr int ClearGain = 6;                 // with the one a lie was told about, for the truth
	inline constexpr float WholeShare = 0.25f;          // one blow of a quarter of his health breaks that promise
	inline constexpr float NearReach = 350.f;
	inline constexpr float FarReach = 650.f;
	inline constexpr float SteadyShare = 0.5f;

	struct FDuty
	{
		EPower Giver = EPower::Count;
		EPower Against = EPower::Count;
		EDeed Deed = EDeed::Count;
		EBody Target = EBody::Count;                    // of Thin only
		ETwist Twist = ETwist::Count;
		int Need = 1;
		int Until = 0;                                  // the last floor on which it can be done
		int Filings = 0;
		int Piece = -1;                                 // 0..11, see PieceOf
		bool bLie = false;
	};

	// Three that differ in their deed. Banned: twists that this hero cannot keep, one bit each: a Wizard throws fire with every blow.
	// Has: pieces he has already, one bit each; he gets another one first.
	void Deal(uint32_t HeroSeed, int Floor, EPower Giver, uint32_t Banned, uint32_t Has, FDuty (&Out)[NumOffers]);
	// Who asks on this descent, among those that know him well enough. Points: standing by power. Count: nobody.
	EPower GiverOf(uint32_t HeroSeed, int Descent, const int (&Points)[GloamPowerRules::NumPowers]);

	// How many of these a hero meets on one floor, about: the need is a part of what the time holds.
	float MetOnAFloor(EBody Who);
	float MetOnAFloor(EDeed Deed, EPower Against);

	// ---------------------------------------------------------------- Things only they give: four each, twelve in all

	inline constexpr int PiecesEach = 4;
	inline constexpr int NumPieces = PiecesEach * GloamPowerRules::NumPowers;
	inline constexpr int PieceOf(EPower Power, int Which) { return GloamPowerRules::Index(Power) * PiecesEach + Which; }
}
