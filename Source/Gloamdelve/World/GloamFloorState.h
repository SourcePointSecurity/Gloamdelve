// Round five, 5-B5: what the state of a region does while one plays. The plan (World/GloamFloorPlan) says where water, silt, oil,
// curtains, currents, crystals and lamps are; this actor puts them there and runs them. One of them on each floor that is in a
// state, none on the others. It goes with the floor, like everything else that stands on it.
//
// The rest of the game asks through namespace GloamState, one line each. Without a state every one of them gives back 1, 0 or what
// it was given, after a single test.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "Rules/GloamConditions.h"
#include "World/GloamFloorPlan.h"
#include "GloamFloorState.generated.h"

class AGloamCreature;
class AGloamFloorState;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UBoxComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPostProcessComponent;
class USceneComponent;
struct FGloamHit;
struct FGloamWork;

namespace GloamState
{
	// ---- While a floor is made.
	void AddWorks(const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<FGloamWork>& Works);       // the lights that turn
	void Tone(const FGloamFloorInfo& Info, UExponentialHeightFogComponent& Fog, UPostProcessComponent& Post, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key);
	float LampShare(const FGloamFloorInfo& Info);
	FLinearColor LampColour(const FGloamFloorInfo& Info, const FLinearColor& Usual);
	void Arrive(AGloamGameMode& Mode);                              // after the helpers of the floor

	// ---- Asked by creatures.
	float Pace(const AGloamCreature& Who);                          // for AGloamCreature::SpeedFactor
	float BlowPace(const AGloamFoe& Foe);                           // for AGloamFoe::AttackPace
	float WarnShare(const AGloamFoe& Foe);                          // on every wind-up: longer while the hero is held back or carried off
	float Hurt(const AGloamCreature& Who, EGloamElement Element);   // on every hit
	float WakeShare(const AGloamFoe& Foe);                          // of the distance at which a sleeping foe notices the hero
	bool StandsStill(const AGloamFoe& Foe);                         // brass in a vault that has stopped: only a blow wakes it
	float CallReach(const FGloamFloorInfo& Info, float Usual);      // state and past together
	float StartShare(const UObject* WorldContext);                  // of the seconds until the hero runs; above 1 he slides
	float StopShare(const UObject* WorldContext);

	// ---- Asked by hazards and by the Sleeper.
	float HazardClock(const UObject* WorldContext);                 // how fast they rest. 0: never again
	float HazardWarn(const UObject* WorldContext);                  // 1 or longer, on floors where one wades
	float BreathEvery(const UObject* WorldContext);

	// ---- Told.
	void BlowLanded(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach, const FGloamHit& Hit);
	int32 Smashed(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach);         // silt and curtains, blows of the hero's side only
}

UCLASS(NotPlaceable, Transient)
class AGloamFloorState : public AActor
{
	GENERATED_BODY()

public:
	AGloamFloorState();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AGloamFloorState* Find(const UObject* WorldContext);     // null on a floor that is as always
	const GloamConditions::FRow* GetRow() const { return Row; }
	bool IsHall() const { return bHall; }                           // of a boss: nothing slows, slides or carries anybody
	float PaceAt(const AGloamCreature& Who) const;
	bool PullAt(const FVector& At, FVector& Out) const;
	bool InLamplight(const FVector& At) const;
	int32 HasSpread() const { return Spreads; }                     // cells of the plan's Spread that leaks have reached: for the map
	int32 Blow(const FVector& From, const FVector& To, float Reach);
	void Heard(const FVector& From, const FVector& To, float Reach, EGloamElement Element);
	bool IsOurs() const { return bOurs; }                           // the blow that lands now is one of this actor's own
	void SetOff();                                                  // for the console: everything near goes off
	// A floor that is kept (World/GloamFloorHand): what has been dug and cut open, what has burnt, how long lamps still burn and how
	// far the water has come. The places come from the seed again.
	struct FKept
	{
		TArray<uint8> Marks;                                        // silt, curtains, patches in this order: 1 is gone
		TArray<float> Lamps;                                        // seconds left
		int32 Spreads = 0;
		float ValveRest = 0.f;
	};
	FKept Keep() const;
	void Restore(const FKept& Kept);
	FString Report() const;

private:
	friend void GloamState::Arrive(AGloamGameMode& Mode);

	enum EStage : uint8 { Lying, Warned, Burning, Gone };

	struct FSheet
	{
		UInstancedStaticMeshComponent* Set = nullptr;               // kept by Parts
		FTransform Fix;
	};
	struct FRowOf                                                   // an instance in one of the sheets
	{
		int32 Sheet = INDEX_NONE;
		int32 Index = INDEX_NONE;
	};
	struct FPatch
	{
		FVector At = FVector::ZeroVector;
		float Clock = 0.f;
		float Beat = 0.f;
		uint8 Stage = Lying;
		int32 Pool = 0;
		FRowOf Row;
		FTransform Lies;
	};
	struct FBar
	{
		FVector From = FVector::ZeroVector;                         // from wall to wall, on the floor
		FVector To = FVector::ZeroVector;
		FGloamBar Plan;
		TArray<FRowOf> Rows;
		TArray<FTransform> Lie;
		TArray<UBoxComponent*> Blocks;                              // kept by Parts
		int32 Struck = 0;
		double Last = -1.0;
		bool bOpen = false;
	};
	struct FCrystal
	{
		FVector At = FVector::ZeroVector;
		float Clock = 0.f;                                          // below zero: its turn comes
		uint8 Stage = Lying;                                        // Burning is not used here
	};
	struct FLamp
	{
		FVector At = FVector::ZeroVector;
		UPointLightComponent* Light = nullptr;                      // kept by Parts
		TWeakObjectPtr<AGloamUsable> Handle;
		float Left = 0.f;                                           // seconds; negative: for good
	};
	struct FFlame                                                   // of the ring around the fallen star
	{
		FVector At = FVector::ZeroVector;
		float Clock = 0.f;
		float Beat = 0.f;
		uint8 Stage = Lying;
	};
	struct FFalling                                                 // books or steam, on their way
	{
		FVector At = FVector::ZeroVector;
		float Left = 0.f;
	};
	struct FWalker
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		FVector A = FVector::ZeroVector;
		FVector B = FVector::ZeroVector;
		float Rest = 0.f;
		float Stuck = 0.f;
		bool bBack = false;
	};

	void Fill(AGloamGameMode& InMode);
	int32 SheetOf(FName Mesh, EGloamMat Skin = EGloamMat::Count, const FLinearColor* Tint = nullptr);
	FRowOf Add(int32 Sheet, const FTransform& Where);
	void Show(const FRowOf& Which, const FTransform& Where);
	FVector AtWall(const FIntPoint& Cell, double Off, float& OutYaw) const;     // towards the wall it leans on, seen by the camera
	UPointLightComponent* AddLight(const FVector& At, const FLinearColor& Colour, float Candela, float Radius);
	void AddBlock(const FVector& At, const FVector& Half, TArray<UBoxComponent*>* Out = nullptr);

	void FillPatches(const FGloamFloorInfo& Info);
	void FillSilt(const FGloamFloorInfo& Info);
	void FillCurtains(const FGloamFloorInfo& Info);
	void FillCurrents(const FGloamFloorInfo& Info);
	void FillCrystals(const FGloamFloorInfo& Info);
	void FillLamps(const FGloamFloorInfo& Info);
	void FillStar(const FGloamFloorInfo& Info);
	void FillValves(const FGloamFloorInfo& Info);
	void PickWalkers();

	void TickPatches(float DeltaTime, const FVector& Hero);
	void TickCurrents(float DeltaTime, const FVector& Hero);
	void TickCrystals(float DeltaTime, const FVector& Hero);
	void TickLamps(float DeltaTime);
	void TickStar(float DeltaTime, const FVector& Hero);
	void TickFalling(float DeltaTime, const FVector& Hero);
	void TickSpread(float DeltaTime);
	void TickWalkers(float DeltaTime, const FVector& Hero);

	void Light(FPatch& Patch);
	void Sing(int32 First);
	void Open(FBar& Bar, bool bSilt, bool bQuiet = false);
	void Spread(int32 Cells, TArray<FIntPoint>& OutFresh);
	void Struck(const FVector& At, float Reach, float HeroShare, float FoeShare, EGloamElement Element, float Push, bool bStatus);
	void Flare(const FVector& At, const FLinearColor& Colour, float Candela);
	void ValveUsed(AGloamUsable* Thing, AGloamWizard* Wizard);
	void LampUsed(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);

public:
	bool IsPeace() const { return Peace > 0.f; }                    // a valve has been opened

private:
	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;             // shared: it jumps to whatever went off last
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Glows;     // of the crystals next to the hero

	const GloamConditions::FRow* Row = nullptr;                     // of a table that never changes
	FGloamFloorPlan Plan;
	TArray<FSheet> Sheets;
	TArray<FName> SheetNames;                                       // in step with Sheets
	TArray<FPatch> Patches;
	TArray<FBar> Silt;
	TArray<FBar> Curtains;
	TMap<int32, FIntPoint> Pulls;                                   // by cell
	TArray<int32> PullCells;                                        // the keys of it, for the dice
	TArray<FCrystal> Crystals;
	TArray<FLamp> Lamps;
	TArray<FFlame> Flames;
	TArray<FFalling> Falling;
	TArray<TWeakObjectPtr<AGloamUsable>> Valves;
	TArray<FWalker> Walkers;
	FRandomStream Dice;
	float Peace = 0.f;
	float ValveRest = 0.f;
	float NextFall = 0.f;
	float NextSpread = 0.f;
	float NextMote = 0.f;
	float NextGlow = 0.f;
	float FlashLeft = 0.f;
	float FlashFull = 0.f;
	int32 Spreads = 0;
	bool bHall = false;
	bool bPicked = false;                                           // the walkers have been chosen
	bool bOurs = false;
};
