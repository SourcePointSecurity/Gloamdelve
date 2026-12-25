// Side delves in the world (5-C3). UGloamSideDelves lives as long as the game and knows the way in and out: the floor above is
// written down by the floor keeper (5-A1), the side delve is made in its place, and on the way back the floor stands again as it
// was. AGloamSideRules runs the one strange rule of the kind; AGloamSideDoor is what leads there. Plans: GloamSidePlans.h.
//
// A side delve is spent the moment one goes in. Whoever leaves the game inside stands before a shut door afterwards.
#pragma once

#include "GloamFloorExtras.h"
#include "GloamFlowGrid.h"
#include "GloamSidePlans.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GloamSideDelves.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class UGloamSideDelves : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGloamSideDelves* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// While a floor is made. FGloamExtrasHand calls these.
	const FGloamSidePlan* Begins(int32 Floor);              // null: it is an ordinary one
	const FGloamFloorInfo& Above() const { return AboveInfo; }
	const FGloamSidePlan& GetPlan() const { return SidePlan; }
	bool IsBuilding() const;                                // the floor that stands or goes up is ours
	void Dress(AGloamGameMode& Mode);
	void QueueFoes(AGloamGameMode& Mode);
	void ShapeWish(FGloamExtraWish& Wish);                  // Gloam.Extras, once
	void Force(const FGloamExtraWish& Wish) { Forced = Wish; bForced = true; }

	// For the Old Floor.
	void Making(const FGloamFloorRecipe& Recipe) { Recent = Recipe; }
	void Made(AGloamGameMode& Mode, bool bAgain);
	void NoteChest(const FIntPoint& Cell) { ChestLeft = Cell; }

	// The way in and out. Both only ask: it happens between two frames.
	EGloamSideKind KindFor(const AGloamGameMode& Mode) const;
	bool IsSpent() const;                                   // on this visit of the floor
	void Enter(EGloamSideKind Kind, bool bTrial = false);   // bTrial: the console; then it goes on with a new floor if this one cannot be kept
	bool Leave(bool bFell);

private:
	enum class EStep : uint8 { None, GoIn, GoingIn, Inside, GoOut, GoingOut };
	bool Tick(float DeltaTime);
	void GoIn(AGloamGameMode& Mode, AGloamWizard& Wizard);
	void Carry(const AGloamWizard& Wizard);
	bool FindOld(const FGloamHeroSave& Hero, int32 Seed, FGloamFloorRecipe& Out) const;

	EStep Step = EStep::None;
	EGloamSideKind Wanted = EGloamSideKind::Count;
	bool bTrialRun = false;
	bool bHeroFell = false;
	bool bCarries = false;                                  // health and tonics still have to be handed over
	float Wait = 0.f;
	float HealthShare = 1.f;
	float GaugeShare = 1.f;
	int32 TonicsLeft = 0;
	FGuid Who;                                              // it belongs to this hero and to nobody else
	FGloamFloorInfo AboveInfo;
	FGloamSidePlan SidePlan;
	TArray<uint8> KeptFloor;                                // the one above, as the keeper wrote it
	FGloamFloorRecipe Recent;
	FIntPoint ChestLeft = FIntPoint(-1, -1);
	FGloamExtraWish Forced;
	bool bForced = false;
	FTSTicker::FDelegateHandle Ticker;
};

// The small door, the well or the boat on the floor above.
UCLASS(NotPlaceable, Transient)
class AGloamSideDoor : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamSideDoor* Find(const UObject* WorldContext);
	static void Arrive(AGloamGameMode& InMode, const FGloamExtras& Extras);
	virtual void Tick(float DeltaTime) override;
	FVector GetPlace() const { return Place; }

private:
	void OnEnter(AGloamUsable* Thing, AGloamWizard* Wizard);

	EGloamSideKind Kind = EGloamSideKind::Count;
	FVector Place = FVector::ZeroVector;
	bool bToldRule = false;
};

UCLASS(NotPlaceable, Transient)
class AGloamSideRules : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamSideRules* Find(const UObject* WorldContext);
	void Begin(AGloamGameMode& InMode, const FGloamSidePlan& InPlan);
	virtual void Tick(float DeltaTime) override;

	FText Line() const;                                     // for the objective
	float Bar() const;                                      // 0..1; below zero: none
	void AddMarks(TArray<FVector>& Out) const;
	int32 Struck(const FVector& From, const FVector& To, float Reach);
	const FGloamSidePlan& GetPlan() const { return Plan; }

private:
	// One marked thing. What State, Clock and Extra mean stands at the function of its kind.
	struct FSpot
	{
		EGloamSideMark What = EGloamSideMark::Foe;
		FIntPoint Cell = FIntPoint(-1, -1);
		FVector At = FVector::ZeroVector;
		int32 Group = 0;
		int32 State = 0;
		float Clock = 0.f;
		float Extra = 0.f;
		USceneComponent* Seat = nullptr;                    // Parts keeps the components
		UPointLightComponent* Light = nullptr;
		TArray<UBoxComponent*> Blocks;
		TWeakObjectPtr<AGloamUsable> Thing;
		TWeakObjectPtr<AGloamFoe> Beast;
	};
	struct FBarrier
	{
		FIntPoint A = FIntPoint(-1, -1);
		FIntPoint B = FIntPoint(-1, -1);
		int32 Phase = 0;
		FVector At = FVector::ZeroVector;
		FVector Way = FVector::ForwardVector;
		bool bShut = true;
		float Share = 0.f;                                  // 0 shut, 1 sunk
		USceneComponent* Seat = nullptr;
		UBoxComponent* Block = nullptr;
	};
	struct FBeam                                            // over the deck of the barge
	{
		double Aside = 0.0;
		float Left = 0.f;                                   // seconds until it is there
		double Along = 0.0;
		bool bHit = false;
		USceneComponent* Seat = nullptr;
	};
	struct FDrift                                           // what goes by beside it
	{
		double Along = 0.0;
		double Aside = 0.0;
		float Speed = 0.f;
		bool bCargo = false;
		USceneComponent* Seat = nullptr;
	};

	// Building.
	void BuildSpot(FSpot& Spot, int32 Index);
	void BuildBarriers();
	void SetBarrier(FBarrier& Barrier, bool bShut, bool bQuiet = false);
	void TickBarriers(float DeltaTime, const FVector& Here);
	void PushOut(const FBarrier& Barrier);                  // nobody stays inside a leaf
	UInstancedStaticMeshComponent* MakeSet(FName Mesh, int32 Room);
	void MakeWayOut(const FVector& At, bool bAtPrize);

	// Everybody.
	void OnPrize(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnWayOut(AGloamUsable* Thing, AGloamWizard* Wizard);
	void OnSpot(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void PrizeTaken();
	void Drain(AGloamWizard& Wizard, float Share, EGloamElement Element);         // of all his health; no armour helps
	void Strike(AGloamCreature& Who, float Share, EGloamElement Element, const FVector& From, float Push);
	TArray<AGloamFoe*> Up() const;                          // a list of their own: a blow may add or take away foes
	const FSpot* NearSpot(EGloamSideMark What, const FVector& At, float Reach, int32 State = INDEX_NONE) const;
	FVector Feet(const AActor& Who) const;
	float Budget(float Share) const;

	// The kinds.
	void TickCellar(float DeltaTime, AGloamWizard& Wizard);
	void TickCut(float DeltaTime, AGloamWizard& Wizard);
	void TickLamp(float DeltaTime, AGloamWizard& Wizard);
	void TickCounting(float DeltaTime, AGloamWizard& Wizard);
	void TickStair(float DeltaTime, AGloamWizard& Wizard);
	void TickUpside(float DeltaTime, AGloamWizard& Wizard);
	void TickOld(float DeltaTime, AGloamWizard& Wizard);
	void TickMarket(float DeltaTime, AGloamWizard& Wizard);
	void TickWard(float DeltaTime, AGloamWizard& Wizard);
	void TickSluice(float DeltaTime, AGloamWizard& Wizard);
	void TickNave(float DeltaTime, AGloamWizard& Wizard);
	void TickStamping(float DeltaTime, AGloamWizard& Wizard);

	void BeginRide();
	void BeginArm(EGloamCutArm Arm, AGloamWizard& Wizard);
	FVector OnDeck(double Along, double Aside) const { return DeckMiddle + DeckWay * Along + DeckRight * Aside; }
	void SetLamp(bool bCarry, int32 Hook);
	void OpenChest(FSpot& Spot);
	void PayOut();
	void OpenCage(FSpot& Spot, bool bAlone);
	void BeastFell(AGloamCreature* Who, AActor* Causer);
	void AddNoise(float Amount, const AGloamWizard& Wizard);
	void OrderWater();
	void SetPane(int32 Index, uint8 State);
	void Slam(FSpot& Press);

	FGloamSidePlan Plan;
	TArray<FSpot> Spots;
	TArray<FBarrier> Barriers;
	EGloamRarity PrizeGrade = EGloamRarity::Gilded;
	bool bStarted = false;
	bool bPrizeTaken = false;
	float Clock = 0.f;
	float Beat = 0.f;                                       // time to the next drain or look round
	float MoteClock = 0.f;
	float AskLeft = 0.f;                                    // the way out has asked once

	float Gauge = 1.f;                                      // warmth, breath or noise, 0..1
	bool bLowSaid = false;

	// Ferryman's Cut.
	FVector DeckMiddle = FVector::ZeroVector;
	FVector DeckWay = FVector::ForwardVector;
	FVector DeckRight = FVector::RightVector;
	float Ride = -1.f;                                      // seconds under way; below zero: not yet, or landed
	bool bLanded = false;
	int32 Forks = 0;                                        // taken so far
	int32 Signs = 0;
	EGloamCutArm ArmNow = EGloamCutArm::Count;
	float ArmClock = 0.f;
	int32 ArmBeats = 0;
	TArray<FBeam> Beams;
	TArray<FDrift> Drifts;

	bool bCarried = false;                                  // the lamp
	int32 HungOn = INDEX_NONE;
	TArray<EGloamRarity> Purse;                             // Counting House
	bool bPaid = false;
	bool bInDodge = false;                                  // Drowned Stair, Quiet Ward: as of the last frame
	FVector KickWay = FVector::ZeroVector;
	int32 PhaseNow = 0;                                     // Upside Hall
	int32 Strokes = 0;
	bool bDuel = false;                                     // Beast Market
	bool bMyBlow = false;
	bool bStriking = false;                                 // Quiet Ward
	bool bAllUp = false;
	float Lifted = -1.f;                                    // Sluice: seconds since the prize
	bool bBolt = false;
	TArray<float> WaterTimes;
	TArray<int32> WaterOrder;
	int32 WaterDone = 0;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> WaterSet;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> PaneSet;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> HoleSet;
	FTransform PaneFix;
	FTransform HoleFix;
	TArray<uint8> PaneState;                                // 0 whole, 1 cracks, 2 broken
	TArray<float> PaneClock;
	TMap<FIntPoint, int32> PaneOf;
	FVector FirmPlace = FVector::ZeroVector;                // the last place on stone
	FGloamFlowGrid::FMark GridBefore;
};
