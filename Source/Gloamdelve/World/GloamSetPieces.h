// Rooms that are built around one idea, and the things in them that work: levers, valves, barrels, chandeliers, a lift.
// The planning is pure, so the tests can prove that no set piece ever cuts a floor in two. The builder places what is planned,
// and one actor runs the working parts. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GloamLayout.h"
#include "GloamRegions.h"
#include "GameFramework/Actor.h"
#include "GloamSetPieces.generated.h"

class AGloamCreature;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class FGloamFlowGrid;
class UBoxComponent;
class USceneComponent;
class USpotLightComponent;
class UStaticMeshComponent;

enum class EGloamWork : uint8
{
	OilBarrel,      // burns when struck
	RollBarrel,     // rolls away from the blow
	BookTower,      // falls away from the blow
	InkVat,         // spills
	IceBlock,       // breaks; something may be inside
	Chandelier,     // hangs over At and falls when its lever is pulled
	VoltCoil,       // stands in water; a blow sends volt through all of it
	Vent,           // steam, while its valve is open
	Lift,
	TurnLight,
	TiltRaft,
	ArenaSpot,      // goes off in the later parts of a boss fight
	// From here on: used with a press.
	Lever, Valve, Fountain, Organ, Globe,
	Count
};

struct FGloamWork
{
	EGloamWork Kind = EGloamWork::OilBarrel;
	FVector At = FVector::ZeroVector;       // on the floor
	float Yaw = 0.f;
	int32 Group = INDEX_NONE;               // a lever or valve moves everything of its group
	float Reach = 0.f;                      // how far the water or the light goes
};

struct FGloamSetThing
{
	FName Mesh;
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f;
	FVector Scale = FVector::OneVector;
	FVector Size = FVector::ZeroVector;     // already scaled; the blocking box when bSolid
	bool bSolid = true;
	bool bHangs = false;                    // over the heads: never sinks
};

struct FGloamSetGlow
{
	FVector At = FVector::ZeroVector;
	float Candela = 10.f;
	float Radius = 600.f;
};

struct FGloamSetPlan
{
	TArray<FGloamSetThing> Things;
	TArray<FGloamWork> Works;
	TArray<FGloamSetGlow> Glows;
	TArray<FGloamRegionWork> Region;        // of the rooms of Bellglass Town and The Sleeper, see GloamRegionRooms
	TArray<FGloamRail> Rails;               // of the night trams
	int32 Groups = 0;
};

namespace GloamSetPieces
{
	// Everything a room is dressed by. Plan has the shut rooms open; Grid does not know them yet.
	struct FScene
	{
		const FGloamLayout& Plan;
		const FGloamFloorInfo& Facts;
		EGloamBiome Biome;
		FRandomStream& Dice;
		FGloamFlowGrid& Grid;
		TSet<FIntPoint>& Taken;
		TSet<FIntPoint>& KeepOpen;            // nothing solid here, nor reaching into it; things for the hand add the ground before them
	};

	bool IsWet(EGloamRoomSet Set);
	// Takes the ground for something solid. False, and nothing changed, when it would stand in a kept place or cut the floor.
	bool Claim(FScene& Scene, const FVector& Size, const FVector& At, float Yaw);
	// False when the room's set is none of version three.
	bool Dress(FScene& Scene, int32 Room, FGloamSetPlan& Out);
	void DressArena(FScene& Scene, EGloamFoeKind Boss, FGloamSetPlan& Out);
	bool IsUsed(EGloamWork Kind);           // with a press
	const TCHAR* WorkName(EGloamWork Kind);
}

UCLASS(NotPlaceable, Transient)
class AGloamSetPieces : public AActor
{
	GENERATED_BODY()

public:
	AGloamSetPieces();
	virtual void Tick(float DeltaTime) override;

	void Fill(AGloamGameMode* InMode, const TArray<FGloamWork>& Plan);
	int32 Smash(const FVector& A, const FVector& B, float Reach, const AActor* Causer);    // blows of the hero's side; returns how many it set off
	void SetStage(int32 Wanted);            // the boss has turned: 1 at two thirds of its health, 2 at one third
	void Quiet();                           // the boss is down: nothing in the arena goes off any more
	int32 NumWorks() const { return Works.Num(); }
	bool FindNear(const FVector& At, FVector& Out, EGloamWork& OutKind) const;     // for the console
	bool FindFire(const FVector& At, float Within, FVector& Out) const;            // the nearest oil barrel that still stands: packs of foes use them
	void SetOffAll();                       // for the console

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	friend struct FGloamBookHand;

	struct FWork
	{
		FGloamWork Plan;
		uint8 State = 0;                    // 0 waiting, 1 warned, 2 running, 3 spent
		float Clock = 0.f;
		float Beat = 0.f;
		float Speed = 0.f;
		float Lift = 0.f;                   // hanging things rise when they would hide the hero
		FVector Way = FVector::ForwardVector;
		FVector Now = FVector::ZeroVector;
		int32 Pool = 0;
		USceneComponent* Seat = nullptr;    // these three are kept by Parts
		UStaticMeshComponent* Body = nullptr;
		UBoxComponent* Block = nullptr;
		TWeakObjectPtr<AGloamUsable> Handle;
		TArray<TWeakObjectPtr<AGloamCreature>, TInlineAllocator<4>> Struck;
	};

	void Make(FWork& One);
	void Pulled(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index);
	void Trigger(int32 Index, float More = 0.f);                   // More: seconds of warning on top, when it is not the hero who lets go
	void Hit(int32 Index, const FVector& Way, float More = 0.f);
	void Free(FWork& One);                  // nothing stands there any more
	void Hide(FWork& One);
	void Hurt(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push, FWork* Once = nullptr);
	void TickOne(int32 Index, float DeltaTime, const AGloamWizard* Hero);
	void TickBarrel(FWork& One, float DeltaTime);
	void TickLift(FWork& One, float DeltaTime);
	void TickLight(FWork& One, float DeltaTime, const AGloamWizard* Hero);
	void TickArena(float DeltaTime, const AGloamWizard* Hero);
	void ArenaStrike(FWork& One);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TObjectPtr<USpotLightComponent> Beam;       // of the turning light nearest to the hero
	TArray<FWork> Works;                    // fixed after Fill
	FRandomStream Dice;
	EGloamFoeKind Boss = EGloamFoeKind::Count;
	int32 Stage = 0;
	float ArenaClock = 0.f;
	float HazeClock = 0.f;                  // until the air over open vents bends again
	int32 Telling = INDEX_NONE;             // the work whose blows Hurt is dealing out, see GloamTell.h
	bool bQuiet = false;
};
