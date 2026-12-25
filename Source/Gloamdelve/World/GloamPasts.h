// Round five, 5-C2: a past for every floor. Something happened here, and one can read it in the rooms: tables laid for a wedding,
// all the glasses full of water. A past gives the floor its name, four to six rooms with clues, a leaning of the foes and of the
// loot, and one small thing to find. Nothing of it goes on from floor to floor.
//
// Here stand the table and the plan. World/GloamPastsBelow puts it into the world.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

struct FGloamLayout;

namespace GloamPasts
{
	inline constexpr int32 Many = 16;
	inline constexpr int32 LeastClues = 4;
	inline constexpr int32 MostClues = 6;
	inline constexpr int32 MostLines = 3;               // to read on one floor: two clues and the hint
	inline constexpr float FoeShare = 3.f;              // of the two kinds that belong to it
	inline constexpr float LootShare = 0.35f;           // of what is dropped comes from the two slots of the past
	inline constexpr int32 Fresh = 8;                   // floors in which no past comes again

	enum class EWay : uint8 { Single, Row, Pair, Ring, Heap, Wall };
	// How it is found. Pair: the second gives something better. Choose: of several only one, the others are gone. Marked: a foe has it.
	enum class EFind : uint8 { Gather, Pair, Wind, Choose, Buy, Dig, Marked };
	enum class EGive : uint8 { Item, Filings, Parts, Lens, Tonic, Secrets };
	enum class EManner : uint8 { None, Pairs, OneByOne, Gathered, Marked };

	struct FClue
	{
		EWay Way = EWay::Single;
		FName Middle;
		FName Around;                                   // may be None
		int32 Count = 0;
		FText Say;                                      // empty for most
	};

	struct FFind
	{
		EFind Kind = EFind::Gather;
		FName Mesh;
		int32 Count = 1;
		FText Verb;
		EGive Give = EGive::Item;
		int32 Amount = 1;                               // of an item: steps of rarity above what the floor gives
		FText Hint;
		FText Done;
	};

	struct FRow
	{
		FName Id;                                       // saved
		FText Name;                                     // "A Wedding", for lists
		TArray<FText> Words;                            // "Unlucky"
		TArray<FText> Nouns;                            // "Feast"
		TArray<EGloamFoeKind> Foes;                     // the best first
		EManner Manner = EManner::None;
		TArray<EGloamSlot> Loot;
		TArray<FClue> Clues;                            // five or six, the two with a line first
		FFind Find;
	};

	const TArray<FRow>& Rows();
	const FRow* Find(FName Id);
	FName Pick(int32 Floor, int32 Seed);                // None on boss floors. Pure
	FText FloorName(FName Past, int32 Seed);            // "The Unlucky Feast"; empty without a past
	TArray<EGloamFoeKind, TInlineAllocator<2>> Leans(FName Past, EGloamBiome Biome, int32 Floor);     // at most two that live here
	float FoeTaste(FName Past, EGloamBiome Biome, int32 Floor, EGloamFoeKind Kind);
	EGloamSlot LootSlot(FName Past, FRandomStream& Rng);                 // None: any
	int32 PackSize(FName Past, int32 Usual, int32 Least);                // Pairs: two or four; Gathered: more, in fewer places
	float WakeReach(FName Past, float Usual);                            // OneByOne: a waking foe hardly calls the others
	int32 PriceOf(int32 Floor);                                          // of what is to be paid for

	// ---- The plan.
	struct FProp
	{
		FName Mesh;
		FVector At = FVector::ZeroVector;
		float Yaw = 0.f;
	};
	struct FScene
	{
		int32 Room = INDEX_NONE;
		int32 Clue = INDEX_NONE;                        // of the row
		FIntPoint Cell = FIntPoint(-1, -1);
		TArray<FProp> Props;
	};
	struct FPlan
	{
		FName Past;
		TArray<FScene> Scenes;
		TArray<FIntPoint> Finds;                        // where the things to use stand; empty for a marked foe
		bool IsEmpty() const { return Past.IsNone(); }
	};

	// Pure. Rooms are never the first, the last or the one of an event; Kept cells stay free. Fewer scenes when the floor is small.
	// Origin gives the world place of a cell.
	FPlan PlanFor(const FGloamLayout& Layout, const FGloamFloorInfo& Info, FName Past, const TArray<FIntPoint>& Kept);
	TArray<FProp> Arrange(const FClue& Clue, const FVector& At, const FVector& WallWay, FRandomStream& Rng);
}
