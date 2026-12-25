// How a companion keeps itself (6-F2): stays near, goes ahead, or keeps away. Chosen at a camp or on their page; whom to fight
// is still said with R3. Three rules hold for every manner: whoever stands in a warning leaves it as a hero would have to, nobody
// stands in a doorway the hero is coming to, and a new order shows in the next thought, a fifth of a second later.
//
// Pure: distances and directions on the floor plane. The floor is asked through two functions. Foes/GloamCompanionManners.cpp
// brings the real one, the console test a drawn one.
#pragma once

#include "Containers/ArrayView.h"
#include "CoreMinimal.h"
#include "Templates/Function.h"

enum class EGloamManner : uint8 { Near, Ahead, Away, Count };     // saved by name: GloamManner::IdOf

namespace GloamManner
{
	inline constexpr float ThinkEvery = 0.2f;               // seconds; round four's
	inline constexpr float AnswerIn = 0.4f;
	inline constexpr float BodyRoom = 42.f;                 // half a body and a little
	inline constexpr float LeaveSpeed = 560.f;              // out of a warning: under the slowest run of any of them
	inline constexpr float NoticeSeconds = 0.25f;           // before they start, so that nobody jumps before the mark is seen
	inline constexpr float DoorClear = 460.f;               // the hero this near to a doorway they stand in: they go on
	inline constexpr float DoorHalf = 355.f;                // walls this near on both sides make a doorway: a passage is one cell of 400 wide
	inline constexpr float PassAside = 75.f;                // at least this far beside the hero before it comes past
	inline constexpr float OffLine = 105.f;                 // from the middle of the hero's way: two bodies pass each other

	struct FNumbers
	{
		float Fore = -175.f;                                // of the hero's place, along the way the hero goes. Below zero: behind
		float Aside = 80.f;
		float Notice = 780.f;                               // foes this near to the hero are its business
		float Leash = 1000.f;                               // from the hero
		float Own = 1.0e6f;                                 // a foe nobody pointed out has to be this near to the companion itself
		float Stand = 0.85f;                                // of their reach, for those who throw
		float FromHero = 520.f;                             // those who throw come no further from the hero than this
		float Care = 0.5f;                                  // of every blow that still finds them
		float HurryAt = 420.f;                              // this far from its place it runs faster than it otherwise can
	};
	const FNumbers& Numbers(EGloamManner Manner);
	EGloamManner FromId(FName Id);                          // Near for None and for names of a later version
	FName IdOf(EGloamManner Manner);
	FText Name(EGloamManner Manner);                        // "Stays near"
	FText Does(EGloamManner Manner);
	// What the five answer to it, at most a short line. Who: 0 Wenna to 4 Old Nan, anything else: a raised animal.
	FText Answer(EGloamManner Manner, int32 Who);

	// Whether a body can stand there, and whether one can walk straight from one point to the other.
	using FMayStand = TFunctionRef<bool(const FVector& At)>;
	using FMayWalk = TFunctionRef<bool(const FVector& From, const FVector& To)>;

	// Where it wants to be while nothing happens. Way is where the hero walks or looks. Ends before the wall, never in a doorway.
	FVector Place(EGloamManner Manner, const FVector& Hero, const FVector& Way, const FVector& Speed, float Side, FMayStand MayStand, FMayWalk MayWalk);

	// The same, for one that stands Here: whoever goes ahead comes past the hero at his side and on its own side, never through him.
	FVector PlaceFrom(EGloamManner Manner, const FVector& Here, const FVector& Hero, const FVector& Way, const FVector& Speed, float Side, FMayStand MayStand, FMayWalk MayWalk);

	bool IsDoorway(const FVector& At, FMayStand MayStand);
	// Out of the doorway, off the line the hero comes along. False when it does not stand in one, when nobody comes, or when it runs
	// through it before him at least as fast as he does.
	bool ClearDoor(const FVector& Here, const FVector& OwnSpeed, const FVector& Hero, const FVector& HeroSpeed, FMayStand MayStand, FMayWalk MayWalk, FVector& OutGoal);

	// A warning on the floor: a circle, or a lane from From to To.
	struct FMark
	{
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float Half = 0.f;                                   // radius, or half the width
		bool bLane = false;
		float Age = 0.f;                                    // seconds it has been seen
		float Left = 0.f;                                   // seconds until it strikes
	};
	float Outside(const FMark& Mark, const FVector& At);    // how far outside, below zero inside
	bool IsWarned(TConstArrayView<FMark> Marks, const FVector& At, float Body);
	// The nearest place that no warning touches, on a way that can be walked. False: it stands well, or has not noticed yet.
	// When there is no such place it is the one that is furthest out.
	bool LeaveMarks(TConstArrayView<FMark> Marks, const FVector& Here, float Body, FMayStand MayStand, FMayWalk MayWalk, FVector& OutGoal);
}
