// The eight rooms of the two regions from floor 36 on, each with something to use: carousel, clock tower, post tubes and tin
// orchestra in Bellglass Town, sleeping heart, nerve harp, swallowed ferry and dream pool in The Sleeper. The planning is pure, like
// GloamSetPieces, whose Dress hands these rooms over. The builder places what only stands there; one actor runs the rest.
#pragma once

#include "GloamTypes.h"
#include "GloamRegions.h"
#include "GameFramework/Actor.h"
#include "GloamRegionRooms.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UGloamBody;
class UMaterialInstanceDynamic;
class USceneComponent;
class UStaticMeshComponent;
enum class EGloamRoomSet : uint8;
struct FGloamSetPlan;
namespace GloamSetPieces { struct FScene; }

namespace GloamRegionRooms
{
	bool Owns(EGloamRoomSet Set);
	// Always true for a room of ours, also when there was no place for its thing.
	bool Dress(GloamSetPieces::FScene& Scene, int32 Room, FGloamSetPlan& Out);
}

UCLASS(NotPlaceable, Transient)
class AGloamRegionRooms : public AActor
{
	GENERATED_BODY()

public:
	AGloamRegionRooms();
	virtual void Tick(float DeltaTime) override;

	static void Arrive(AGloamGameMode* InMode, const FGloamSetPlan& Plan);      // a floor is being dressed: rails and rooms
	static AGloamRegionRooms* Find(const UObject* WorldContext);
	static int32 Smashed(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach);     // blows of the hero's side
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& Out);    // for the map

	bool FindWork(EGloamRegionWork Kind, FVector& Out) const;                   // for the console; Count: the first there is
	void UseFirst(AGloamWizard* Wizard);                                        // for the console: whatever is nearest
	FString Report() const;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	enum EState : uint8 { Ready, Starting, Running, Resting, Spent };

	// A foe that the carousel has struck, and when.
	struct FBeaten { TWeakObjectPtr<AGloamFoe> Foe; float Shy = 0.f; };

	struct FWork
	{
		FGloamRegionWork Plan;
		uint8 State = Ready;
		float Clock = 0.f;
		float Beat = 0.f;
		int32 Count = 0;                        // beats of this run
		float Sunk = 0.f;
		float Turn = 0.f;
		float Speed = 0.f;
		int32 Other = INDEX_NONE;               // the far end of a post tube
		bool bGhost = false;                    // the bandstand is see-through now
		USceneComponent* Seat = nullptr;        // these two are kept by Parts
		UStaticMeshComponent* Body = nullptr;
		TWeakObjectPtr<AGloamUsable> Handle;
		TArray<FBeaten> Beaten;
	};

	void Fill(AGloamGameMode* InMode, const TArray<FGloamRegionWork>& Plan);
	void MakeBody(FWork& One, FName Mesh);
	void MakeBlock(const FVector& At, const FVector& Size, float Yaw, bool bStep = false);
	AGloamUsable* MakeHandle(FWork& One, int32 Index, const FText& Verb);
	void Pulled(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Hide(FWork& One, float High, float Radius, float DeltaTime, const FVector& Hero);  // sinks out of the way of the camera
	void Hurt(const FVector& At, float Radius, float Share, float Push);                    // foes only
	int32 AwakeWithin(const FVector& At, float Radius) const;

	void TickCarousel(FWork& One, float DeltaTime);
	void TickClock(FWork& One, float DeltaTime, const FVector& Hero);
	void StrikeClock(FWork& One);
	void StartTravel(int32 From, AGloamWizard* Wizard);
	void TickTravel(float DeltaTime);
	void TickStage(FWork& One, float DeltaTime, const FVector& Hero);
	void Haste(bool bOn);
	void TickHeart(FWork& One, float DeltaTime);
	void StrokeHarp(FWork& One);
	void TickHarp(FWork& One, float DeltaTime, const FVector& Hero);
	void TickFerry(FWork& One, float DeltaTime);
	void LookIntoPool(FWork& One, AGloamWizard* Wizard);
	TArray<FVector> WayTo(const FIntPoint& From, const FIntPoint& To, int32 Most) const;     // middles of cells, the nearest first
	void ShowWay(const TArray<FVector>& Way, const FLinearColor& Colour);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ghost;
	TArray<FWork> Works;                        // fixed after Fill
	FRandomStream Dice;

	TArray<FVector> WayOut;                     // the clock tower has struck: from it towards the hatch
	bool bShowsExit = false;
	TArray<int32> Found;                        // hidden rooms the harp has told of, by their number in the builder
	TArray<FVector> WayToChest;
	FVector ChestAt = FVector::ZeroVector;
	bool bShowsChest = false;
	bool bHasted = false;
	float TravelLeft = 0.f;                     // the hero is in a tube
	int32 TravelTo = INDEX_NONE;
	TWeakObjectPtr<AGloamWizard> Traveller;
};

// What steps out of the dream pool: the hero, made of mist. Nothing can touch it. It fights with the skill the hero used last.
UCLASS(NotPlaceable, Transient)
class AGloamDreamTwin : public AActor
{
	GENERATED_BODY()

public:
	AGloamDreamTwin();
	virtual void Tick(float DeltaTime) override;

	static AGloamDreamTwin* StepOut(AGloamWizard* Hero, const FVector& At, EGloamSpell Skill);

private:
	void BuildBody(const AGloamWizard& Hero);
	void Strike(const AGloamWizard& Hero);
	void Walk(const FVector& Goal, float Stop, float DeltaTime);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<UGloamBody> Figure;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Wisp;       // in its place when there is no body to wear
	TWeakObjectPtr<AGloamWizard> Dreamer;
	TWeakObjectPtr<AGloamCreature> Prey;
	EGloamSpell Skill = EGloamSpell::None;
	bool bClose = false;                        // fights at arm's length
	float Age = 0.f;
	float LookLeft = 0.f;
	float Wait = 0.8f;
	float Landing = -1.f;                       // seconds until the blow in the air lands
	float MoteLeft = 0.f;
	bool bLeaving = false;
};
