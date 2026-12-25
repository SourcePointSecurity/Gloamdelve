// What the shapes of round five leave behind for those who build the floor: which shape it is, and what lies where.
// Kept apart from GloamLayoutShapes5.h because FGloamLayout holds one of these. Plain data, no world.
#pragma once

#include "GloamTypes.h"

// Every shape a plain floor can have. A memory against repeats may write these into a save: new ones go to the end, none is ever renamed.
enum class EGloamShape5 : uint8
{
	None,
	Rings, Galleries, SiltCaves, Causeways, Hive,   // of the first rounds
	LongCut, Quarter,                               // of round four
	Streets,        // a broad street with houses wall to wall, cross streets, back lanes, a market square
	River,          // one long current that winds through the floor, 4 to 6 bridges and fords
	Spiral,         // one wide way that turns in to a great room, with three short cuts through its turns
	TwinHalls,      // two halves that mirror each other; one of them is wrecked
	Islands,        // 6 to 10 pieces of ground over the deep, joined by bridges
	GreatRoom,      // one hall of up to 20 x 20 cells with smaller rooms and ruins in it
	Count
};

enum class EGloamLine5 : uint8 { Rope, Raft };

// A straight free line over the deep between two rims. Nothing needs it: every floor is whole without. Whoever builds ropes and
// rafts finds places for them here.
struct FGloamLine5
{
	FIntPoint From = FIntPoint(-1, -1);     // open cells on both rims; all cells between them are closed
	FIntPoint To = FIntPoint(-1, -1);
	EGloamLine5 Kind = EGloamLine5::Rope;
};

struct FGloamShapeNotes
{
	EGloamShape5 First = EGloamShape5::None;    // the larger half, or the whole floor
	EGloamShape5 Second = EGloamShape5::None;   // None on a floor of one shape
	bool bRefused = false;                      // no sound plan came out of these dice: try again
	TArray<FIntPoint> Fords;                    // open cells in which the river runs over the floor
	TArray<FIntPoint> ShortCuts;                // cells dug through the turns of a Spiral
	TArray<FIntPoint> Joins;                    // cells dug between two shapes
	TArray<FGloamLine5> Lines;
	TArray<FIntPoint> Wrecked;                  // all open cells of the wrecked half of the Twin Halls

	bool IsPair() const { return Second != EGloamShape5::None; }
	bool Has(EGloamShape5 Shape) const { return Shape != EGloamShape5::None && (First == Shape || Second == Shape); }
	void Shift(const FIntPoint& By)
	{
		for (TArray<FIntPoint>* List : { &Fords, &ShortCuts, &Joins, &Wrecked }) { for (FIntPoint& C : *List) { C += By; } }
		for (FGloamLine5& Line : Lines) { Line.From += By; Line.To += By; }
	}
};

// D6: a corner cell of a room, or the outer corner of a bend, cut in half by a slanted wall. The cell stays open in the grid.
struct FGloamCut
{
	FIntPoint Cell = FIntPoint(-1, -1);
	FIntPoint Way = FIntPoint(1, 1);        // towards the corner that is walled off; both sides of the cell that way are rock
	bool bRound = false;                    // several in a row, so columns stand over the joints
};
