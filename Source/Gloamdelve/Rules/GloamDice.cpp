#include "Rules/GloamDice.h"

uint32 GloamDice::Stir(uint32 Value)
{
	Value ^= Value >> 16;
	Value *= 0x85EBCA6Bu;
	Value ^= Value >> 13;
	Value *= 0xC2B2AE35u;
	Value ^= Value >> 16;
	return Value;
}

uint32 GloamDice::Unstir(uint32 Value)
{
	Value ^= Value >> 16;
	Value *= 0x7ED1B41Du;                          // undoes the second factor
	Value ^= Value >> 13 ^ Value >> 26;
	Value *= 0xA5CB9243u;                          // and the first
	Value ^= Value >> 16;
	return Value;
}

int32 GloamDice::FloorNumber(uint32 Deck, int32 Hand)
{
	const uint32 Card = Deck * static_cast<uint32>(Hands) + static_cast<uint32>(Hand) % static_cast<uint32>(Hands);
	return static_cast<int32>(Stir(Card != 0u ? Card : 0x9E3779B8u));
}

void GloamDice::DeckOf(int32 FloorSeed, uint32& OutDeck, int32& OutHand)
{
	const uint32 Card = Unstir(static_cast<uint32>(FloorSeed));
	OutDeck = Card / static_cast<uint32>(Hands);
	OutHand = static_cast<int32>(Card % static_cast<uint32>(Hands));
}

int32 GloamDice::Deal(int32 FloorSeed, EWho Who, int32 Rows)
{
	if (Rows <= 1) { return 0; }
	uint32 Deck = 0;
	int32 Hand = 0;
	DeckOf(FloorSeed, Deck, Hand);
	// The first cards of a shuffled deck, taken one after the other until it is the turn of this hand.
	TArray<int32, TInlineAllocator<64>> Cards;
	for (int32 Index = 0; Index < Rows; ++Index) { Cards.Add(Index); }
	FRandomStream Rng = Stream(static_cast<int32>(Deck), Who);
	const int32 Mine = Hand % Rows;
	for (int32 Index = 0; Index <= Mine; ++Index) { Cards.Swap(Index, Index + Rng.RandHelper(Rows - Index)); }
	return Cards[Mine];
}

int32 GloamDice::Number(int32 Seed, EWho Who, int32 Which, int32 Part)
{
	// One step for each thing that goes in. Each step can be turned back, so nothing falls together on the way.
	uint32 Mixed = Stir(static_cast<uint32>(Seed) + 0x9E3779B9u);
	Mixed = Stir(Mixed ^ static_cast<uint32>(Who));
	Mixed = Stir(Mixed + static_cast<uint32>(Which) * 0x9E3779B1u + 1u);
	Mixed = Stir(Mixed + static_cast<uint32>(Part) * 0x85EBCA77u + 2u);
	return static_cast<int32>(Mixed);
}

// ---------------------------------------------------------------- The cup

void GloamDice::FCup::Fill(int32 FloorSeed)
{
	Seed = FloorSeed;
	BornOutside = 0;
	Turns.Reset();
	Counts.Reset();
	LooksDice.Initialize(Number(FloorSeed, EWho::Looks));
}

int32 GloamDice::FCup::Again(EWho Who, int32 Which)
{
	for (FCount& One : Counts)
	{
		if (One.Who == static_cast<uint32>(Who) && One.Which == Which) { return One.Times++; }
	}
	FCount& Fresh = Counts.AddDefaulted_GetRef();
	Fresh.Who = static_cast<uint32>(Who);
	Fresh.Which = Which;
	Fresh.Times = 1;
	return 0;
}

int32 GloamDice::FCup::NextBorn()
{
	const int32 Born = Turns.Num() > 0 ? Number(Turns.Last().Number, EWho::Born, Turns.Last().Born++) : Number(Seed, EWho::Born, BornOutside++);
	return Born | MIN_int32;
}

TArray<int32> GloamDice::FCup::Pack() const
{
	TArray<int32> Out;
	Out.Reserve(1 + Counts.Num() * 3);
	Out.Add(BornOutside);
	for (const FCount& One : Counts)
	{
		Out.Add(static_cast<int32>(One.Who));
		Out.Add(One.Which);
		Out.Add(One.Times);
	}
	return Out;
}

bool GloamDice::FCup::Unpack(int32 FloorSeed, const TArray<int32>& From)
{
	Fill(FloorSeed);
	if (From.Num() % 3 != 1 || From[0] < 0) { return false; }
	for (int32 Index = 1; Index < From.Num(); Index += 3) { if (From[Index + 2] <= 0) { return false; } }
	BornOutside = From[0];
	for (int32 Index = 1; Index < From.Num(); Index += 3)
	{
		FCount& One = Counts.AddDefaulted_GetRef();
		One.Who = static_cast<uint32>(From[Index]);
		One.Which = From[Index + 1];
		One.Times = From[Index + 2];
	}
	return true;
}

// ---------------------------------------------------------------- Turns

GloamDice::FTurn::FTurn(FCup& InCup, FRandomStream& InLoot, FRandomStream& InEvent, EWho Who, int32 Which, int32 Time)
	: Cup(InCup), Loot(InLoot), Event(InEvent)
{
	Open(Who, Which, Time);
}

GloamDice::FTurn::FTurn(FCup& InCup, FRandomStream& InLoot, FRandomStream& InEvent, int32 Cell)
	: Cup(InCup), Loot(InLoot), Event(InEvent)
{
	if (!Cup.InTurn()) { Open(EWho::Elsewhere, Cell, Cup.Again(EWho::Elsewhere, Cell)); }
}

GloamDice::FTurn::~FTurn()
{
	if (!bOpened) { return; }
	if (Cup.Turns.Num() > 0) { Cup.Turns.Pop(); }        // none left when a new floor was filled in the meantime
	Loot = LootBefore;
	Event = EventBefore;
}

void GloamDice::FTurn::Open(EWho Who, int32 Which, int32 Time)
{
	bOpened = true;
	LootBefore = Loot;
	EventBefore = Event;
	FCup::FOpen& Mine = Cup.Turns.AddDefaulted_GetRef();
	Mine.Number = Number(Cup.Seed, Who, Which, PartsOfTurn + Time);
	Loot.Initialize(Number(Mine.Number, EWho::Item));
	Event.Initialize(Number(Mine.Number, EWho::Event));
}
