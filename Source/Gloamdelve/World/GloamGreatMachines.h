// Floors with a before and an after, round five, F1. One great machine stands on them: the sluice moves the water, the furnace melts and
// burns, the fan blows the fog away and the rafts with it. Pulling its handle changes a quarter to 40 percent of the rooms, from the
// machine outwards, and pulling it again changes them back.
//
// Plan is pure: the same floor always gets the same. With all cells shut that are shut in either state the floor still hangs together
// (FGloamGround), so no pull can take the way to a hatch, and none can be taken in the middle of a change. What lies behind a shut way on
// purpose are dead ends: one with a good chest that opens only after the change, now and then one that is open only before it.
#pragma once

#include "GloamTypes.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamWaters.h"
#include "GloamGreatMachines.generated.h"

class AGloamFoe;
class AGloamWizard;
struct FGloamPieceWork;
struct FGloamLayout;
namespace GloamRecipes { struct FWish; }

// A dead end and the cells that shut it.
struct FGloamMachineGroup
{
	TArray<int32> Mouth;                    // cells that are no way in one of the two states
	TArray<int32> Behind;
	bool bAfter = false;                    // shut after the change; else shut before it
};

struct FGloamGreatMachinePlan
{
	EGloamMachineKind Kind = EGloamMachineKind::None;       // None: this floor can hold no machine
	int32 Room = INDEX_NONE;
	FIntPoint Cell = FIntPoint(-1, -1);
	bool bPiece = false;                    // the room can hold the piece of the recipes; else we build a body of our own
	bool bHot = false;                      // the furnace of a hot region: slag instead of ice
	TArray<int32> Changed;                  // rooms
	FGloamLies Lies;                        // First: before, Other: after
	TArray<FGloamMachineGroup> Groups;
	FIntPoint Chest = FIntPoint(-1, -1);    // the good one: only after the change
	FIntPoint Small = FIntPoint(-1, -1);    // a small one: only before it
	TArray<int32> Order;                    // cells that change, the nearest to the machine first
	TArray<float> Far;                      // cm from the machine, one for each of Order

	bool IsValid() const { return Kind != EGloamMachineKind::None; }
};

namespace GloamGreatMachines
{
	inline constexpr float LeastShare = 0.25f;          // of the rooms
	inline constexpr float MostShare = 0.40f;
	inline constexpr int32 MostShut = 64;               // cells with a wall of their own
	inline constexpr float WaveSpeed = 600.f;           // cm a second
	inline constexpr float WaveMost = 20.f;             // seconds: on a very wide floor it runs faster
	inline constexpr float Rest = 15.f;                 // seconds until it can be used again, as its piece
	inline constexpr int32 MostAtOnce = 6;              // cells in one picture

	FName PieceOf(EGloamMachineKind Kind);
	bool IsHot(EGloamBiome Biome);
	FGloamGreatMachinePlan Plan(const FGloamLayout& Layout, EGloamMachineKind Kind, EGloamBiome Biome, int32 Seed, int32 SunkLevel = INDEX_NONE);
	float SpeedFor(float Furthest);
	const FGloamGreatMachinePlan& Now();                     // of this floor; Kind None without one
	void Wish(const AGloamGameMode& Mode, GloamRecipes::FWish& Wish);       // the game mode, before the rooms are dealt: the piece goes where the plan says
}

UCLASS(NotPlaceable, Transient)
class AGloamGreatMachine : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamGreatMachine* Find(const UObject* WorldContext);
	static AGloamGreatMachine* Arrive(AGloamGameMode& InMode);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	bool Pull();                                        // turns the floor over. False: the machine still rests
	void SetState(bool bAfter, int32 InTimes, bool bInSeen);      // a kept floor, before anybody stands on it
	bool IsAfter() const { return bOn; }
	bool IsRunning() const { return Next < GloamGreatMachines::Now().Order.Num(); }
	bool IsSeen() const { return bSeen; }
	int32 GetTimes() const { return Times; }
	float GetShare() const;                             // of the wave
	FText GetLine() const;
	FVector GetHandle() const { return HandleAt; }
	void Try(int32 Count) { TriesLeft = Count; TryLeft = 0.f; bTrySound = true; }     // the console: so many pulls, and after each the ways are measured
	FString Check() const;                              // empty, or which hatch cannot be reached now

private:
	void Used(AGloamGameMode* Where, const FGloamPieceWork& Work, AGloamWizard* Wizard);
	void UsedOwn(AGloamUsable* Thing, AGloamWizard* Wizard);
	void Start();
	void TickWave(float DeltaTime);
	void TickHeld(float DeltaTime);
	void TickTry(float DeltaTime);
	bool IsHeroIn(const FGloamMachineGroup& Group, bool bMouthToo) const;
	int32 GroupOf(int32 Index) const;
	EGloamLie Goal(int32 Index) const;
	void Stir(int32 Index);                             // foes in this cell and beside it feel the change
	void Finish();

	UPROPERTY() TObjectPtr<AGloamUsable> Handle;        // only when the piece is not there
	FDelegateHandle Hears;
	FVector HandleAt = FVector::ZeroVector;
	TArray<bool> Held;                                  // by group: its way stays open as long as the hero needs it
	bool bOn = false;
	bool bSeen = false;
	int32 Times = 0;
	int32 Next = MAX_int32;                             // in Order: this one turns next
	float Front = 0.f;                                  // cm
	float Speed = GloamGreatMachines::WaveSpeed;
	float RestLeft = 0.f;
	float NextLook = 0.f;
	float NextSound = 0.f;
	int32 TriesLeft = 0;
	float TryLeft = 0.f;
	bool bTrySound = true;
};
