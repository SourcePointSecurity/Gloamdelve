// 5-D6, slanted walls: which corner cells of a finished floor are cut in half, and the sums for whoever builds and walks them.
// Pure, no world. The cells stay open in the grid, so no promise of a floor changes. Private to the world package.
#pragma once

#include "GloamLayout.h"
#include "GloamLayoutNotes5.h"

namespace GloamCuts
{
	inline constexpr double LeastWay = 250.0;       // cm between a slanted wall and the next wall across from it
	inline constexpr float MostShare = 0.4f;        // of the corners of one room

	// Gloam.Trial.Slants. Off until the builder of the floor has the lines that place them.
	bool IsOn();
	// Own dice, made from the floor's number: whether this is asked or not changes nothing else.
	TArray<FGloamCut> Plan(const FGloamLayout& Layout);
	// Empty when all cuts keep the rules, otherwise the first broken one.
	FString Check(const FGloamLayout& Layout, const TArray<FGloamCut>& Cuts);
	// The narrowest place between one slanted wall and any other wall, in cm. Walls that touch it do not count.
	double Narrowest(const FGloamLayout& Layout, const TArray<FGloamCut>& Cuts, int32 Index);
	// Corner cells of one room: two sides beside each other are rock, the other two open.
	int32 CornersOf(const FGloamLayout& Layout, int32 Room);

	// One byte for each cell of the floor: 0, or a slant. For everything that asks often.
	TArray<uint8> ByCell(const FGloamLayout& Layout, const TArray<FGloamCut>& Cuts);
	uint8 SlantOf(const FIntPoint& Way);            // 1 to 4
	FIntPoint WayOf(uint8 Slant);
	// The wall piece on this side of the cell gives way to the slanted one.
	bool Replaces(uint8 Slant, const FIntPoint& Side);
	// Off is measured from the middle of the cell, in cm. How far it is on the open side of the slanted wall; negative behind it.
	double Before(uint8 Slant, const FVector2D& Off);
	// The nearest place on the open side that leaves Margin to the slanted wall. Unchanged when there is no slant or room enough.
	FVector2D Inset(uint8 Slant, const FVector2D& Off, double Margin);

	// Where the wall piece stands, from the middle of the cell. It is a common wall of 400 cm, made longer.
	struct FSeat
	{
		FVector2D Off = FVector2D::ZeroVector;
		float Yaw = 0.f;                            // its face looks into the room, as AGloamFloorBuilder turns all walls
		float Longer = 1.f;
		bool bTall = false;                         // only where it cannot hide the floor from the camera
	};
	FSeat SeatOf(uint8 Slant, double WallOut);
}
