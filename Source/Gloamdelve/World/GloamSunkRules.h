// Under water (round five, 5-D7): one set of rules for everything below the surface, as the drowned floors of round four were meant
// to have it: breath, bells of air, slower shots, wide shocks, pushes that go on, fire that needs two blows, steam that turns into
// bubbles. Whoever builds another place under water asks here and writes no second set.
//
// The first half is pure and is tested without a world. The second half answers for the floor that is loaded now; as long as no
// level of it lies under water every question costs one look at a flag. GloamSunkLevel does the rest.
#pragma once

#include "CoreMinimal.h"
#include "Containers/ArrayView.h"
#include "Templates/Function.h"

class AGloamCreature;
class AGloamFoe;
struct FGloamFloorInfo;
struct FGloamHeroSave;
struct FGloamLayout;
namespace GloamReactions { struct FRow; }

namespace GloamSunk
{
	// ---- The rules.
	inline constexpr float BreathSeconds = 60.f;            // the level is small. The Drowned Stair has the same
	inline constexpr float BreathPerFoe = 3.f;
	inline constexpr float FillSeconds = 2.2f;              // under a bell, from nothing to full
	inline constexpr float DrainShare = 0.04f;              // of his health, a second, with no breath left. Never faster
	inline constexpr float DrainBeat = 0.5f;
	inline constexpr float LowShare = 0.25f;                // from here on he is told
	inline constexpr float PaceLoss = 0.10f;
	inline constexpr float GlideMore = 0.5f;                // of a dodge on top
	inline constexpr float GlideSeconds = 0.2f;
	inline constexpr float PushMore = 1.4f;
	inline constexpr float ShotPace = 0.85f;                // for both sides
	inline constexpr float FallPace = 0.8f;                 // stars and whatever else comes from above
	inline constexpr float ShockGap = 600.f;                // between two bodies; the number of jumps stays
	inline constexpr float ScorchMemory = 4.f;              // the second blow of fire has to come within this
	inline constexpr float BubbleRadius = 220.f;            // steam lifts whoever stands in it
	inline constexpr float BubbleSeconds = 1.f;
	inline constexpr float BubbleRest = 6.f;                // the same foe is not lifted again before
	inline constexpr float BellReach = 170.f;
	inline constexpr float BellWithin = 2500.f;             // of every place on the level
	inline constexpr int32 BellSteps = 6;                   // the same in cells, on foot

	struct FBreath
	{
		float Most = BreathSeconds;
		float Left = BreathSeconds;
		float Beat = 0.f;

		void Fill(float InMost);                            // the head is above water
		void Give(float Seconds);
		float Share() const { return Most > 0.f ? FMath::Clamp(Left / Most, 0.f, 1.f) : 0.f; }
		float Step(float DeltaTime, bool bAir);             // returns the share of his health that goes now, mostly 0
		void Restore(float InMost, float InLeft);           // from a save: survives every number
	};
	float BreathOf(const FGloamHeroSave& Hero);             // seconds, with what the errands gave

	// Where the bells stand. Every open cell of the level has one within BellSteps on foot, without a locked door on the way; secrets and
	// side rooms count as open. Layout: with
	// its secrets opened. Locked: pairs of cells with a door between them that may be shut.
	struct FEdge { FIntPoint A; FIntPoint B; };
	TArray<FIntPoint> Bells(const FGloamLayout& Layout, int32 Level, TFunctionRef<bool(const FIntPoint&)> IsTaken, TConstArrayView<FEdge> Locked);
	// The largest number of steps from an open cell of the level to its nearest bell; MAX_int32 when one has none at all.
	int32 Furthest(const FGloamLayout& Layout, int32 Level, TConstArrayView<FIntPoint> Hung, TConstArrayView<FEdge> Locked);

	// ---- The floor that is loaded.
	bool IsOn();
	bool IsUnder(const FVector& At);
	bool IsSunk(const FIntPoint& Cell);
	inline float ShotShare(const FVector& At) { return IsOn() && IsUnder(At) ? ShotPace : 1.f; }
	inline float PushShare(const FVector& At) { return IsOn() && IsUnder(At) ? PushMore : 1.f; }
	inline float FallShare(const FVector& At) { return IsOn() && IsUnder(At) ? 1.f / FallPace : 1.f; }      // of the seconds a fall takes
	bool Smothers(const AGloamCreature& Who);               // this blow of fire does not scorch yet: it was the first
	GloamReactions::FRow Shock(const GloamReactions::FRow& Row, const FVector& At);
	bool Bubbles(AGloamFoe& Foe);                           // fire on a chilled foe. False above water
	void FoeFell(const FVector& At);                        // a foe the hero has touched
	void Give(float Seconds);                               // of breath, from a bladder and the like
	void AddLoud(const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<int32>& Rooms);     // nobody lights a fire down there
}
