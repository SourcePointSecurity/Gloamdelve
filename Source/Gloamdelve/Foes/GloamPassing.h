// What only passes through a floor (round five): the steps of the Long Walker (5-G3) and the way of a shoal (5-G5). Where, when and
// how fast, all of it out of the number of the floor. Pure: no world, no actors. The bodies are in Foes/GloamLongWalker and
// Foes/GloamShoals.
#pragma once

#include "GloamTypes.h"
#include "Templates/Function.h"

// Three legs as high as masts. One foot comes down every four seconds, and what is under it breaks. It sees nobody.
namespace GloamWalkerRules
{
	inline constexpr int32 Legs = 3;
	inline constexpr int32 Crossings = 2;               // of one floor, each on a way of its own
	inline constexpr float StepEvery = 4.f;             // seconds
	inline constexpr float Warning = 1.6f;              // the shadow shows this long before
	inline constexpr float Radius = 300.f;
	inline constexpr float HeroShare = 0.6f;            // of the health of the hero and of who goes with him
	inline constexpr float EliteShare = 0.35f;          // small foes die, bosses do not notice
	inline constexpr float Stride = 900.f;              // cm its body goes in one step; each foot three times as far
	inline constexpr float Spread = 420.f;              // of the feet round the body
	inline constexpr float High = 1900.f;               // the knees are above every camera
	inline constexpr float Calls = 8.f;                 // seconds before the first step one hears it
	inline constexpr float KeepsOff = 720.f;            // from the start and the hatches: nobody is trodden on while he arrives

	struct FCrossing
	{
		float Begin = 0.f;                              // seconds after the hero's arrival: the first foot comes down
		TArray<FVector> Feet;                           // where each step lands, in order; leg = number % Legs
		FVector Heading = FVector::ForwardVector;
		int32 Cellar = INDEX_NONE;                      // the step that breaks a hidden cellar open
		FIntPoint CellarAt = FIntPoint(-1, -1);
		float End() const { return Begin + StepEvery * Feet.Num(); }
	};
	// Rooms: the middles of its rooms. Where a cellar may be is asked of the caller, who knows what stands there.
	TArray<FCrossing> Make(const FGloamFloorInfo& Info, const TArray<FIntPoint>& Rooms, TFunctionRef<bool(const FVector&)> IsFree);
	FString Check(const FGloamFloorInfo& Info, const TArray<FCrossing>& All);       // empty when all is as promised
}

// Forty small animals that run from something. They hurt nobody.
namespace GloamShoalRules
{
	inline constexpr int32 Count = 40;
	inline constexpr float Sound = 10.f;                // seconds one hears them before
	inline constexpr float Runs = 40.f;                 // seconds from the first animal to the last one in the hole
	inline constexpr float Tail = 8.f;                  // seconds between the first and the last
	inline constexpr int32 WantedCells = 36;            // the way they like best
	inline constexpr float HunterBehind = 900.f;        // cm after the last of them
	inline constexpr float HunterSees = 1100.f;         // whoever stands this near to its way is met
	inline constexpr float HoleReach = 420.f;           // who comes this near to the hole has found it
	inline constexpr float HoleStays = 20.f;            // seconds after the last one: then it is stopped up

	struct FRun
	{
		float Begin = 0.f;                              // seconds after the hero's arrival: the first sound
		TArray<FVector> Way;                            // the middles of the cells, from where they come to their hole
		float Length = 0.f;
		float Speed = 0.f;                              // cm a second
		bool IsValid() const { return Way.Num() > 3; }
		float FirstAt() const { return Begin + Sound; }
		float InHole() const { return FirstAt() + (Speed > 0.f ? Length / Speed : 0.f); }     // the first one is
		float LastIn() const { return InHole() + Tail; }
		float ShutAt() const { return LastIn() + HoleStays; }
	};
	FRun Make(const FGloamFloorInfo& Info);
	FVector At(const FRun& Run, float Along, FVector& OutWay);          // on the way, clamped to it; OutWay is of length one
	FString Check(const FGloamFloorInfo& Info, const FRun& Run);
}
