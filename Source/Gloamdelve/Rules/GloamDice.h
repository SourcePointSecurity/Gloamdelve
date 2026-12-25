// Own dice for every system and for every thing that can drop something (P4).
//
// One floor number is one floor. Everything on it rolls with a stream of its own, made from the floor number, from who rolls and
// from the number of the thing: chest 3, foe 41, the bounty. So the order in which a hero does things changes nothing any more,
// a new system in a later round moves no dice of the older ones, and what a floor holds can be told before it is built.
//
// Existing code goes on using LootRng and EventRng of the game mode. Whoever begins something opens a turn (FTurn) for it: the two
// streams are put aside, belong to that one thing for as long as the turn lives, and come back as they were.
//
// Pure: no world, no actors.
#pragma once

#include "CoreMinimal.h"
#include "Math/RandomStream.h"

namespace GloamDice
{
	// Who rolls. The value goes into the dice: never change one, never give it to somebody else. New ones may stand anywhere.
	enum class EWho : uint32
	{
		// What a floor is, see World/GloamForecast.
		Style      = 0x53747900,
		Happens    = 0x48617000,    // whether there is an event at all
		EventOrder = 0x45764F00,
		Aside      = 0x41736900,    // room pieces that stay away from this floor
		Past       = 0x50617300,    // for Deal, once round five has them
		// Round five, Rules/GloamBelow and the parts of the floor.
		Sky        = 0x536B7900,
		Weather    = 0x57656100,
		Journey    = 0x4A6F7500,
		Machine    = 0x4D616300,
		Sunk       = 0x53756E00,
		Border     = 0x426F6400,
		Arena      = 0x41726500,
		Walker     = 0x57616C00,
		Shoal      = 0x53686F00,
		Pool       = 0x506F6F00,
		Fish       = 0x46697300,
		Street     = 0x53747200,    // the Inverted Town: streets, houses, lamps
		Breath     = 0x42726100,    // the Maw: wind, turns of the sleeper
		Crust      = 0x43727500,    // the Salt Stair: thin places, finds, ships
		Root       = 0x526F7400,    // the Rootwell: doors and sap
		// Things that give something.
		Foe        = 0x466F6500,
		Chest      = 0x43686500,
		Breakable  = 0x42726500,
		Bounty     = 0x426F7500,
		Shrine     = 0x53687200,
		Offer      = 0x4F666600,
		Event      = 0x45766500,
		Piece      = 0x50696500,    // set pieces and rooms of a region
		Errand     = 0x45727200,
		Nook       = 0x4E6F6F00,
		Elsewhere  = 0x456C7300,    // somebody who did not say whose turn it is
		// Parts of one find.
		Item       = 0x49746500,
		Lens       = 0x4C656E00,
		Loose      = 0x4C6F6F00,    // filings, motes, tonics
		Lot        = 0x4C6F7400,    // who of a floor keeps the one Storied thing
		Lean       = 0x4C656100,    // drops that see you
		Owed       = 0x4F776500,
		// Numbers that make numbers.
		Floors     = 0x466C6F00,
		Roads      = 0x526F6100,
		Born       = 0x426F7200,
		Looks      = 0x4C6F6B00     // where a thing lands, how it is turned: may differ, moves nothing
	};

	// Every bit of the value goes into every bit of the result, and no two values give the same one. Neighbouring seeds of an
	// FRandomStream give nearly the same first roll, so nothing may be made into a seed without this.
	uint32 Stir(uint32 Value);
	uint32 Unstir(uint32 Value);        // back again

	// Every floor number is one hand of a deck: eight numbers share a deck, and what is dealt from it (room pieces, see
	// GloamForecast::AsideOf) differs from hand to hand. The floors of one road are hands of one deck, so they need not fear each
	// other. The other dice of those numbers have nothing in common.
	inline constexpr int32 Hands = 8;
	int32 FloorNumber(uint32 Deck, int32 Hand);         // never 0: that means "none" to everybody who keeps one
	void DeckOf(int32 FloorSeed, uint32& OutDeck, int32& OutHand);

	// The seed of one thing. For a fixed floor and roller no two values of Which give the same number.
	int32 Number(int32 Seed, EWho Who, int32 Which = 0, int32 Part = 0);
	inline FRandomStream Stream(int32 Seed, EWho Who, int32 Which = 0, int32 Part = 0) { return FRandomStream(Number(Seed, Who, Which, Part)); }

	inline constexpr int32 PartsOfTurn = 0x40000000;     // turns use parts from here on, so that single streams of a thing never meet them

	// One of so many rows, dealt from the deck of a floor number: as likely as any other, but the floors of one road never get the same
	// one twice as long as there are at least Hands rows. For lists of which every floor has one, such as the pasts of round five.
	int32 Deal(int32 FloorSeed, EWho Who, int32 Rows);

	// Everything a floor has to remember about its dice while it is played. One for each game mode.
	class FCup
	{
	public:
		void Fill(int32 FloorSeed);                                     // a new floor
		int32 GetSeed() const { return Seed; }
		int32 Again(EWho Who, int32 Which);                             // 0, then 1, 2: for things that happen more than once in one place
		int32 NextBorn();                                               // the number of a foe that comes while the floor is played. Always below zero, so it never meets one of the queue
		bool InTurn() const { return Turns.Num() > 0; }
		const FRandomStream& Looks() const { return LooksDice; }

		// For a save in the middle of a floor (5-A1). Not while a turn is open.
		TArray<int32> Pack() const;
		bool Unpack(int32 FloorSeed, const TArray<int32>& From);        // false: does not fit, the floor starts with fresh counts

	private:
		friend class FTurn;
		struct FOpen { int32 Number = 0; int32 Born = 0; };
		struct FCount { uint32 Who = 0; int32 Which = 0; int32 Times = 0; };
		int32 Seed = 0;
		int32 BornOutside = 0;
		TArray<FOpen, TInlineAllocator<4>> Turns;
		TArray<FCount> Counts;                                          // a few dozen on a floor
		FRandomStream LooksDice;
	};

	// Whose turn it is, for as long as this object lives. Turns may lie inside each other.
	//     GloamDice::FTurn Turn(Cup, LootRng, EventRng, GloamDice::EWho::Chest, Number);
	class FTurn
	{
	public:
		FTurn(FCup& InCup, FRandomStream& InLoot, FRandomStream& InEvent, EWho Who, int32 Which, int32 Time = 0);
		// For the doors that others come in by, such as DropLoot and SpawnPack: does nothing when a turn is open already. Otherwise
		// the place and how often something happened there make the number, which is right as long as one thing happens in one place.
		FTurn(FCup& InCup, FRandomStream& InLoot, FRandomStream& InEvent, int32 Cell);
		~FTurn();
		FTurn(const FTurn&) = delete;
		FTurn& operator=(const FTurn&) = delete;

	private:
		void Open(EWho Who, int32 Which, int32 Time);
		FCup& Cup;
		FRandomStream& Loot;
		FRandomStream& Event;
		FRandomStream LootBefore;
		FRandomStream EventBefore;
		bool bOpened = false;
	};
}
