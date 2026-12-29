// Side delves: a small door, a well or a boat leads to four to eight rooms with one strange rule and one prize, and back again to
// the same spot. Here stand the table of the kinds and their plans: which kind a floor gets, its rooms, and where everything
// belongs that its rule needs. Pure: no world, no actors. Round five, 5-C3; the rules themselves run in GloamSideDelves.
#pragma once

#include "GloamLayout.h"
#include "GloamSideSave.h"

// The order is free: a kind is saved and asked for by the name in its row.
enum class EGloamSideKind : uint8
{
	ColdCellar,         // warmth runs out, fires give it back, each only once
	FerrymansCut,       // a barge that stands while the world goes by; which half of the deck one stands on picks the arm
	LampCell,           // one lamp to carry: weak foes in its light, strong ones outside
	CountingHouse,      // every chest doubles the guard of the next; keep all if you walk out
	DrownedStair,       // breath, air bells, slower feet and a longer dodge
	UpsideHall,         // every 25 seconds the open ways and the shut ones change places
	OldFloor,           // a floor of long ago, overgrown, with the chest that was left
	BeastMarket,        // three cages: fight one beast, or let two fight each other
	QuietWard,          // everybody sleeps; what one does makes noise
	Sluice,             // fetch the prize, then be faster than the water
	GlassNave,          // panes that hold for one breath
	StampingHall,       // foes in armour that no blow opens, and presses that do
	Count
};

enum class EGloamSideMark : uint8
{
	Foe,                // the middle of a group. Group: the wave or the wing it belongs to
	Prize,
	Fire,               // Cold Cellar
	Lamp,               // Lamp Cell: where the lamp stands at first
	Hook,               // Lamp Cell: hung here it lights the whole room
	Chest,              // Counting House, by Group from 0; elsewhere small extra ones with Group -1
	AirBell,            // Drowned Stair
	Cage,               // Beast Market, Group 0 to 2
	PairLever,          // Beast Market: opens two cages at once
	Sleeper,            // Quiet Ward: a bed with somebody in it
	Purse,              // Quiet Ward: on a bed's edge
	BoltLever,          // Sluice: opens the short way, from the far side
	Press,              // Stamping Hall
	PressLever,         // Stamping Hall: all presses of the room at once. Group: the room
	Wheel,              // Ferryman's Cut: starts the ride
	Board,              // Ferryman's Cut: where foes climb on board
	Count
};

struct FGloamSideMark
{
	EGloamSideMark What = EGloamSideMark::Foe;
	FIntPoint Cell = FIntPoint(-1, -1);
	int32 Group = 0;
};

// Something shut between two cells. Phase: Upside Hall shuts those of the phase that is on. Others are gates: 0 is shut at first.
struct FGloamSideGate
{
	FIntPoint A = FIntPoint(-1, -1);
	FIntPoint B = FIntPoint(-1, -1);
	int32 Phase = 0;
};

// One arm of the canal, as the sign says it.
enum class EGloamCutArm : uint8 { Calm, Boarders, Beams, Cargo, Brute, Count };

struct FGloamSideRow
{
	EGloamSideKind Kind;
	const TCHAR* Id;                        // saved, never rename
	const TCHAR* Name;
	const TCHAR* Rule;                      // one line on the way in
	const TCHAR* Door;                      // Door, Well or Boat: what leads there
	int32 MinFloor;
	float Weight;
	FGloamBiomeMask Home;                            // regions where it is met three times as often, one bit per EGloamBiome
	float FoeShare;                         // of a floor's budget
	float LeastMinutes;
	float MostMinutes;
};

struct FGloamSidePlan
{
	EGloamSideKind Kind = EGloamSideKind::Count;
	int32 Seed = 0;
	FGloamLayout Layout;                    // Start: the way back; Exit: the prize
	TArray<FGloamSideMark> Marks;
	TArray<FGloamSideGate> Gates;
	TArray<FIntPoint> Panes;                // Glass Nave
	TArray<FIntPoint> Deck;                 // Ferryman's Cut, 4 x 9
	FIntPoint DeckAlong = FIntPoint(1, 0);  // the way the barge goes
	TArray<EGloamCutArm> Arms;              // two for each fork: left and right as seen from the wheel
	int32 Tries = 0;
	bool IsValid() const { return Kind != EGloamSideKind::Count; }
	const FGloamSideMark* Find(EGloamSideMark What, int32 Group = INDEX_NONE) const
	{
		return Marks.FindByPredicate([What, Group](const FGloamSideMark& Mark) { return Mark.What == What && (Group == INDEX_NONE || Mark.Group == Group); });
	}
	int32 CountOf(EGloamSideMark What) const { int32 Sum = 0; for (const FGloamSideMark& Mark : Marks) { Sum += Mark.What == What ? 1 : 0; } return Sum; }
};

namespace GloamSidePlans
{
	inline constexpr int32 FromFloor = 4;
	inline constexpr int32 LeastRooms = 4;
	inline constexpr int32 MostRooms = 8;
	inline constexpr int32 AbyssalFrom = 25;
	inline constexpr float AbyssalShare = 0.06f;

	// Numbers the plans promise something about. The actor uses the same ones.
	inline constexpr float WarmSeconds = 90.f;          // from 100 to 0
	inline constexpr int32 FireApart = 20;              // cells from one fire to the next at most
	inline constexpr float BreathSeconds = 60.f;
	inline constexpr int32 BellApart = 18;
	inline constexpr float SwapSeconds = 25.f;
	inline constexpr float WaterSpeed = 330.f;          // of the flood in the Sluice, cm/s along the ways
	inline constexpr float WaterDelay = 7.f;            // after the prize is lifted
	inline constexpr int32 PaneRun = 6;                 // panes in a row at most
	inline constexpr float PressRadius = 250.f;
	inline constexpr float PressWarn = 1.2f;            // half a second to see it, the rest to leave at 500 cm/s

	const TArray<FGloamSideRow>& Rows();
	const FGloamSideRow& Row(EGloamSideKind Kind);
	const FGloamSideRow* FindRow(FName Id);

	// Never one of the last four. bHasPast: there is an earlier floor for the Old Floor to be.
	EGloamSideKind Pick(int32 Seed, int32 Floor, EGloamBiome Biome, const TArray<FName>& Last, bool bHasPast);

	// The same seed always gives the same plan. Never fails: after 60 tries of its own it goes through seeds all share.
	FGloamSidePlan Make(EGloamSideKind Kind, int32 Seed, int32 Floor, EGloamBiome Biome, const FGloamFloorRecipe* Old = nullptr);

	// At least Gilded; rolled from the seed, so that loading again does not roll again.
	EGloamRarity PrizeRarity(int32 Seed, int32 Floor, float Luck);

	// Counting House: share of a floor's budget that guards the chest with this number, and what lies in it at least.
	float GuardOf(int32 Chest);
	EGloamRarity ChestOf(int32 Chest, int32 Floor);

	// Sluice: seconds after the prize is lifted until the water stands in each cell; 1e9 where it never comes.
	TArray<float> WaterAt(const FGloamSidePlan& Plan, bool bBoltOpen);

	// Upside Hall: the fewest changes of the walls until the prize can be reached. INDEX_NONE: never.
	int32 LeastSwaps(const FGloamSidePlan& Plan);

	// Empty when the plan keeps every promise, otherwise the first broken one.
	FString Check(const FGloamSidePlan& Plan);
	bool IsSolid(EGloamSideMark What);                  // stands in the way
	const TCHAR* MarkName(EGloamSideMark What);
	const TCHAR* ArmName(EGloamCutArm Arm);
}
