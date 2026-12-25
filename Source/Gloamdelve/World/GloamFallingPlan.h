// The falling floor (round five, 5-D9): its course and its clock. The course is a chain of platforms over the deep, joined by ways.
// Four of the ways fork: the straight one is quicker, and the loot lies on the one that goes round. Pure: no world, no actors.
//
// Every cell has a number, its place in the fall: the steps the whole course has, less the steps from the cell to the hatch. So from
// any cell there is a neighbour that falls one step later, all the way to the hatch, and whoever walks on is never caught: the edge
// comes at four fifths of his pace. Standing still, fighting and going round are what costs the lead.
#pragma once

#include "World/GloamLayout.h"

namespace GloamFallingPlan
{
	inline constexpr int32 Forks = 4;
	inline constexpr int32 Ways = 6;                    // between two platforms: the forks and two others
	inline constexpr int32 Span = 14;                   // cells from the middle of a platform to the middle of the next
	inline constexpr float Grace = 10.f;                // seconds to look round
	inline constexpr float Shake = 1.5f;                // a cell shakes this long before it falls
	inline constexpr float PaceShare = 0.8f;            // of the hero's own pace
	inline constexpr float LeastPace = 380.f;           // cm a second, whatever slows or speeds him at the start
	inline constexpr float MostPace = 560.f;
	inline constexpr float UsualPace = 520.f;
	inline constexpr float CaughtShare = 0.2f;          // of his health
	inline constexpr float Ahead = 8.f;                 // cells before the edge: there he is put when it has caught him
	inline constexpr float Never = 100000.f;            // the last platform

	enum class EWay : uint8 { Fork, Bridge, Hall, Slalom, Holes };
	enum class EPrize : uint8 { Chest, Heap, Guarded };
	struct FPad
	{
		FIntPoint Cell = FIntPoint(-1, -1);             // where the prize lies, away from the lane
		FIntPoint Heart = FIntPoint(-1, -1);            // of the place beside the lane, always free
		EPrize Prize = EPrize::Chest;
	};
	struct FPlan
	{
		FGloamLayout Layout;
		TArray<float> Falls;                            // for each cell; below zero: there is no floor
		TArray<FPad> Pads;                              // one for each fork
		TArray<FIntPoint> Knots;                        // the platforms in order: the first is where he starts, the last has the hatch
		TArray<EWay> Kinds;                             // the ways between them
		float Last = 0.f;                               // the greatest number that ever falls
		bool bPlain = false;                            // no course was found by the dice, so it is the fixed one

		bool IsValid() const { return Falls.Num() > 0; }
		float FallOf(const FIntPoint& Cell) const { return Layout.InGrid(Cell) && IsValid() ? Falls[Cell.Y * Layout.Width + Cell.X] : -1.f; }
	};

	// The same numbers always give the same course.
	FPlan Make(int32 Seed, int32 Floor);
	FString Check(const FPlan& Plan);                   // empty when it keeps every promise, else the first broken one

	// The clock. Edge: cells with a smaller number are gone.
	float Rate(float HeroPace);                         // cells a second
	float EdgeAt(float Seconds, float HeroPace);        // below zero while he may look round
	float SecondsFor(const FPlan& Plan, float HeroPace);         // from his arrival until the last cell has fallen
	FIntPoint PutAhead(const FPlan& Plan, float Edge, const FIntPoint& From);        // near the edge and before it; the last platform when there is nothing else
}
