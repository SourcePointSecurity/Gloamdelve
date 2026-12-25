// The falling floor (round five, 5-D9): ten seconds to look round, then the course breaks away behind the hero, row by row, until
// only the platform with the hatch is left. Its plan and clock are in World/GloamFallingPlan. This actor lets the tiles, rims and
// lamps of the floor builder fall, and does what belongs to it: whoever stands there falls, whoever is the hero is put ahead.
// The part of the floor that owns it is in the .cpp.
#pragma once

#include "World/GloamFallingPlan.h"
#include "World/GloamFloorExtras.h"
#include "GloamFallingFloor.generated.h"

class AGloamCreature;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
namespace GloamFloorCodec { class FReader; class FWriter; }

UCLASS(NotPlaceable, Transient)
class AGloamFallingFloor : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamFallingFloor();

	static AGloamFallingFloor* Find(const UObject* WorldContext) { return GloamFindOne<AGloamFallingFloor>(WorldContext); }

	void Lay(AGloamGameMode& InMode, const GloamFallingPlan::FPlan& InPlan);        // behind the cover, when the builder has finished
	void Begin();                                                                   // the hero stands there
	void Step(float DeltaTime);                                                     // from the part, never while the hero is down

	void Write(GloamFloorCodec::FWriter& Out) const;
	void Read(const GloamFloorCodec::FReader& In);
	uint32 Mark() const;

	FText Line() const;
	float Bar() const;
	void AddMarks(TArray<FVector>& Out) const;

	// ---- For the console.
	void SkipTo(float Seconds) { Time = FMath::Max(Time, Seconds); }
	void BringNear(float Seconds);                                                  // the edge is this far behind him now
	bool PutAt(int32 Way, bool bRound);                                             // before one of the forks, or beside its prize
	FString Report() const;

private:
	struct FBit { int32 Set = 0; int32 Index = 0; FTransform At; };                 // one instance of the builder's
	struct FFall
	{
		FIntPoint Cell = FIntPoint(-1, -1);
		FVector At = FVector::ZeroVector;
		float Falls = 0.f;
		int32 First = 0;                                                            // in Bits
		int32 Count = 0;
		float Turn = 0.f;                                                           // which way it tips over
	};
	struct FLamp { TWeakObjectPtr<UPointLightComponent> Light; int32 Fall = 0; };
	struct FHeap { FVector At = FVector::ZeroVector; USceneComponent* Seat = nullptr; UPointLightComponent* Light = nullptr; bool bSpent = false; };

	void Gather();                                                                  // whose instance lies on which cell
	int32 FallAt(const FVector& At) const;                                          // place in Falls of what stands or leans there, or INDEX_NONE
	bool IsGone(const FVector& At) const;
	float Edge() const { return GloamFallingPlan::EdgeAt(Time, Pace); }
	float Lead(const AGloamWizard& Hero) const;                                     // seconds until the ground under him goes; large where it stays
	void Move(const FFall& Fall, float Down, float Tip, float Jolt, bool bGone);
	void Show();                                                                    // everything that shakes or drops just now
	void Shut();                                                                    // what has just fallen is no floor any more
	void Sweep();                                                                   // foes, friends, loot and chests over the deep
	void Caught(AGloamWizard& Hero);
	void Spill(FHeap& Heap);
	FVector ByTheHatch();                                                           // the next free place for what was washed up

	GloamFallingPlan::FPlan Course;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Sheets;
	TArray<FBit> Bits;
	TArray<FFall> Falls;                                                            // in the order in which they fall
	TArray<int32> PlaceOf;                                                          // for each cell its place in Falls
	TArray<FLamp> Lamps;
	TArray<FHeap> Heaps;
	TArray<FIntPoint> Fresh;                                                        // fallen in this frame; keeps its memory

	float Time = 0.f;
	float Pace = GloamFallingPlan::UsualPace;
	int32 NextShake = 0;                                                            // all three are places in Falls, and only grow
	int32 NextFall = 0;
	int32 NextRest = 0;                                                             // the first that has not sunk out of sight yet
	int32 Times = 0;                                                                // that the hero was caught
	int32 Washed = 0;
	float ShowIn = 0.f;
	float SweepIn = 0.f;
	float SoundIn = 0.f;
	int32 WarnedOn = INDEX_NONE;                                                    // the hero's own cell, marked once
	bool bGoes = false;
	bool bStill = false;                                                            // all of it has fallen
	bool bSaid = false;
};
