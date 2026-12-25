// Water that lies on the open floor of a delve, round five, F4: ankle-deep it wets and does not slow, knee-deep it slows everybody who is
// not large, and too deep it is no way at all for whoever cannot swim or fly. Here too stands everything else that a great machine
// (GloamGreatMachines.h) lays on a cell or takes off it: ice, slag, still fog, rafts.
//
// FGloamGround and FGloamLies are pure and decide where something may lie. The one rule above all: with every cell shut that is ever shut
// in any state, what is left still hangs together. So a way to every hatch stays, whatever the machine does, and in the middle of a change too.
//
// AGloamWaters is what one sees and runs into. It keeps the flow grid, the paths, the pace, the wetness and Info.Below.Water in step.
#pragma once

#include "GloamTypes.h"
#include "World/GloamFloorExtras.h"
#include "GloamWaters.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UTexture2D;
struct FGloamLayout;
struct FGloamRoom;

// What lies on a cell. Not saved: a floor makes it again from its number and from the state of its machine.
enum class EGloamLie : uint8
{
	Dry, Ankle, Knee, Deep,
	Ice,            // a wall of it: no way
	Frozen,         // a pond one can walk on
	Clinker,        // cold slag, piled up: no way
	Crust,          // a skin of slag over the heat, and it carries
	Molten,         // the same without the skin: no way
	Fog,            // one can walk through, not stand in it
	Raft,           // lies still over deep water and carries
	Count
};

// What lies on a floor in its two states. Without a machine both are the same.
struct FGloamLies
{
	int32 Width = 0;
	TArray<EGloamLie> First;                // by cell; empty: nothing lies anywhere
	TArray<EGloamLie> Other;
	TArray<uint8> Shut;                     // by cell, 1: no way there in one of the two states
	TArray<uint8> Behind;                   // by cell, 1: cannot be reached while the way to it is shut
	TArray<int32> Out;                      // by cell that is shut or behind: the nearest cell that is always open
	TArray<uint8> Runs;                     // by cell, 1 to 4: the way the current runs, as GloamWaters::Ways. Empty: no current

	bool IsEmpty() const { return First.Num() == 0; }
	void Begin(const FGloamLayout& Layout);
	bool Has(int32 Index) const { return First.IsValidIndex(Index) && Other.IsValidIndex(Index) && (First[Index] != EGloamLie::Dry || Other[Index] != EGloamLie::Dry); }
	bool IsShut(int32 Index) const { return Shut.IsValidIndex(Index) && Shut[Index] != 0; }
	bool IsBehind(int32 Index) const { return Behind.IsValidIndex(Index) && Behind[Index] != 0; }
};

// Decides which cells of a plan may be shut. Every answer is measured by walking the whole plan.
class FGloamGround
{
public:
	explicit FGloamGround(const FGloamLayout& InLayout);

	bool IsSound() const { return bSound; }                                     // the plan hangs together to begin with
	bool IsNeeded(const FIntPoint& Cell) const;                                 // hatch, chest, shrine, stairs and the like: stays as it is
	bool IsShut(const FIntPoint& Cell) const;
	bool IsBehind(const FIntPoint& Cell) const;
	bool IsFirm(const FIntPoint& Cell) const;                                   // open in every state, and always to be reached
	void Keep(const FIntPoint& Cell, int32 Reach);

	// Shuts these cells. False, and nothing has changed: something would be cut off by it, or one of them is needed.
	bool Shut(const TArray<FIntPoint>& Cells);
	// Shuts them so that just a dead end lies behind them: Out gets its cells. False when nothing would, or too much, or something needed.
	bool ShutOff(const TArray<FIntPoint>& Cells, int32 Most, TArray<FIntPoint>& Out);

	void Write(FGloamLies& Lies) const;                                         // Shut, Behind and Out

private:
	int32 Walk();                                                               // fills Seen, returns how many cells it reached
	int32 At(const FIntPoint& Cell) const { return Cell.Y * Width + Cell.X; }

	const FGloamLayout& Layout;
	int32 Width = 0;
	int32 Wanted = 0;
	bool bSound = false;
	TArray<uint8> State;                                                        // bits: open, needed, shut, behind
	TArray<uint8> Seen;
	TArray<int32> Queue;
	TArray<int32> From;                                                         // one cell for each level
};

namespace GloamWaters
{
	inline constexpr float PondShare = 0.35f;           // of the floors without a machine: a pond to walk round
	inline constexpr int32 PondsFrom = 3;
	inline constexpr float ShutWarn = 1.5f;             // seconds from the first sign until a cell is no way any more
	inline constexpr float CarrySpeed = 260.f;          // cm a second: how fast deep water carries somebody to the edge
	inline constexpr float CarryMost = 3.f;             // seconds; then he stands there
	inline constexpr float FogSparing = 1.f;            // seconds in still fog that cost nothing
	inline constexpr float FogEvery = 1.f;
	inline constexpr float FogShare = 0.04f;            // of full health, each time
	inline constexpr float FlowEvery = 0.25f;           // the paths of the foes are never older than this after a change
	extern const FIntPoint Ways[4];

	// ---- Plain rules.
	EGloamWater WaterOf(EGloamLie Lie);
	bool IsShut(EGloamLie Lie);                         // no way for whoever walks
	bool IsWet(EGloamLie Lie);
	int32 DepthOf(EGloamLie Lie);                       // 0 dry, 1 ankle, 2 knee, 3 too deep; a raft lies over deep water
	float HeightOf(EGloamLie Lie);                      // of the surface over the floor, cm; 0 without water
	const TCHAR* NameOf(EGloamLie Lie);
	bool Swims(EGloamFoeKind Kind);
	bool Flies(EGloamFoeKind Kind);

	// The shore map of M_GloamLiveWater: red says how far it is to the shore, one half on it, 1 when 200 cm or more out in the water. Shares: how
	// wet each cell is, 0 to 1, and below zero where no floor is, so that water goes on to the foot of a wall. Rounds corners, wanders a little.
	inline constexpr int32 ShoreDots = 4;               // to one side of a cell
	void PaintShore(int32 Width, int32 Height, const TArray<float>& Shares, int32 Seed, TArray<FColor>& Out);

	// A few cells that hang together, away from the doors, all free to be shut. Fewer than two: none.
	TArray<FIntPoint> Blob(const FGloamLayout& Layout, const FGloamGround& Ground, FRandomStream& Dice, const FGloamRoom& Room, int32 Size);
	bool TouchesPassage(const FGloamLayout& Layout, const FIntPoint& Cell);
	bool NearHazard(const FGloamLayout& Layout, const FIntPoint& Cell);

	// The river pulls along its fords: writes Runs, and says whether there is any such cell.
	bool RunFords(const FGloamLayout& Layout, EGloamBiome Biome, int32 Seed, FGloamLies& Lies);
	// The ponds and the currents of a floor without a machine. SunkLevel: leave this level alone. Pure.
	FGloamLies Ponds(const FGloamLayout& Layout, EGloamBiome Biome, int32 Floor, int32 Seed, int32 SunkLevel, bool bForced);
	// A cell on each piece that is cut off when everything is shut at once. For FGloamFlowGrid::SetRoots while furniture is placed.
	TArray<FIntPoint> Islands(const FGloamLayout& Layout, const FGloamLies& Lies, const TArray<FIntPoint>& Blocked);
	// The plan with everything closed that is ever shut: doors, locks, rest rooms and side delves are planned on this one, so that none of
	// them counts on a way the machine may take away.
	FGloamLayout Firm(const FGloamLayout& Layout, const FGloamLies& Lies);
	FGloamLayout Firm(const FGloamLayout& Layout);      // of the floor that is being made

	// ---- The floor that is being made or played. Everything is empty on a floor without any of this.
	const FGloamLies& Now();
	void Take(AGloamGameMode& Mode, FGloamLies&& Lies, const TArray<FIntPoint>& Blocked);   // in Shape, instead of the ponds. Blocked: what will stand there
	bool IsOurs(int32 Index);                           // the builder leaves this cell dry: we lay what lies there
	void AskForPond();                                  // the console: the next floor gets one

	// ---- Asked while it is played, all cheap.
	float Pace(const AGloamCreature& Who);              // for AGloamCreature::SpeedFactor
	float WarnShare(const AGloamFoe& Foe);              // on every wind-up: longer while the hero wades or is carried
	bool IsHelpless(const AGloamFoe& Foe);              // a walker in deep water: it does not strike
	bool SwimsTo(const AGloamFoe& Foe, const FVector& To);     // it can go straight there, through deep water that would stop the others
	bool IsWetAt(const UObject* WorldContext, const FVector& At);
}

UCLASS(NotPlaceable, Transient)
class AGloamWaters : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamWaters();
	static AGloamWaters* Find(const UObject* WorldContext);
	static AGloamWaters* Arrive(AGloamGameMode& InMode);        // in Dress. Null when nothing lies anywhere
	virtual void Tick(float DeltaTime) override;

	void Settle();                                          // the hero is about to stand there: everything is as it is, at once
	void Lay(int32 Index, EGloamLie Lie, bool bShown);      // this lies here from now on. It takes ShutWarn seconds until a way is shut
	EGloamLie LieOf(int32 Index) const;
	EGloamLie LieAt(const FVector& Spot) const;
	bool IsClosed(int32 Index) const;                       // the grid has taken it out
	bool IsStill() const;                                   // nothing is on its way any more
	void SetRunning(float Seconds) { RunLeft = Seconds; }   // the currents of a machine run for so long
	bool PullAt(const FVector& Spot, FVector& Way) const;
	bool IsCaught(const AGloamCreature& Who) const;         // in water that is no way for it
	FString Report() const;

private:
	struct FSpot
	{
		int32 Index = 0;
		FIntPoint Cell = FIntPoint(-1, -1);
		EGloamLie Now = EGloamLie::Dry;
		EGloamLie Was = EGloamLie::Dry;
		float Shift = 1.f;                                  // 0: still as it was, 1: all of it is as it is now
		float Warn = 0.f;                                   // seconds until the way is shut
		bool bClosing = false;
		bool bClosed = false;                               // in the grid
		bool bWalled = false;                               // and nobody can walk in
		uint32 Inside = 0;                                  // the last tick in which somebody touched it
		UBoxComponent* Wall = nullptr;                      // kept by Parts
	};
	struct FLayer
	{
		EGloamLie Lie = EGloamLie::Dry;
		UInstancedStaticMeshComponent* Set = nullptr;       // kept by Parts
		FTransform Fix = FTransform::Identity;
		FVector Scale = FVector::OneVector;
		float Lift = 0.f;
		bool bSheet = true;                                 // comes up from below; else it grows
		bool bDirty = false;
	};
	struct FCaught
	{
		TWeakObjectPtr<AGloamCreature> Who;
		float For = 0.f;
		uint32 Seen = 0;
	};

	void Build();
	void AddLayer(EGloamLie Lie, UStaticMesh* Mesh, UMaterialInterface* Skin, const FLinearColor& Colour, float Glow, const FTransform& Fix, const FVector& Scale, bool bSheet);
	float ShareOf(const FSpot& Spot, EGloamLie Lie) const;
	float LevelOf(int32 Number) const;                      // height of the water now
	bool BuildShores(const bool (&bUsed)[static_cast<int32>(EGloamLie::Count)]);        // false: the look of water is off, or it is missing
	void PaintShores();
	void Show(int32 Number);
	void ShowSkirts(int32 Number);
	void Flush();
	void SetWall(FSpot& Spot, bool bOn);
	void Close(FSpot& Spot);
	void Open(FSpot& Spot);
	void TickSpots(float DeltaTime);
	void TickBodies(float DeltaTime);
	void TickCurrents(float DeltaTime);
	void TickFog(float DeltaTime);
	void TickFlotsam(float DeltaTime);
	void Carry(AGloamCreature& Body, const FSpot& Spot, float DeltaTime);
	bool PutAshore(AGloamCreature& Body, int32 Index);
	bool Crosses(const AGloamCreature& Body) const;
	void Learn();                                           // swimmers do not run into the walls that stop the others
	int32 NumberAt(const FVector& Spot) const;              // of the spot, or INDEX_NONE

	UPROPERTY() TObjectPtr<UStaticMesh> Sheet;
	// Living water, one for each depth from ankle to deep: a sheet over its cells and one beyond, and a map that says where its shore runs.
	UPROPERTY() TArray<TObjectPtr<UTexture2D>> ShoreMaps;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ShoreSkins;
	TArray<uint8> LaidWet;                                   // by cell, 1: water the builder has laid
	float NextShore = 0.f;
	bool bShoreDirty = false;
	TArray<FSpot> Spots;
	TArray<int32> Numbers;                                  // by cell
	TArray<FLayer> Sets;
	FLayer Skirts;                                          // the slope from knee-deep water down to what lies beside it
	TArray<int32> Moving;                                   // numbers of spots on their way
	TArray<FCaught> Caught;
	uint32 Turn = 1;                                        // counts ticks
	float Clock = 0.f;
	float NextFlow = 0.f;
	float NextLearn = 0.f;
	float NextFlotsam = 0.f;
	float NextMote = 0.f;
	float RunLeft = 0.f;
	float FogFor = 0.f;
	float FogBeat = 0.f;
	int32 ShownNow = 0;                                     // rings and splashes of this tick
	bool bFlowDirty = false;
	bool bSettled = false;
	bool bAnyShut = false;
	bool bAnyFog = false;
	bool bAnyRuns = false;
};
