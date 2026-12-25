// Galleries inside a room (round five, 5-D2): 1.6 m high, two ramps, an edge to be pushed over. Pure rules and layout.
// The one question everybody asks is FloorAt. It answers zero as long as no floor has heights, which is always while
// Gloam.Trial.Heights is off. Nothing ever lies above another place to walk on, so one number for each point is enough.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

struct FGloamLayout;

struct FGloamGallery
{
	int32 Room = INDEX_NONE;
	FIntPoint Low = FIntPoint(0, 0);        // the raised cells and the ramps at both ends
	FIntPoint High = FIntPoint(0, 0);
	FIntPoint Wall = FIntPoint(1, 0);       // the side it leans on; it runs along the other axis
};

struct FGloamHeightPlan
{
	int32 Width = 0;
	int32 Height = 0;
	TArray<uint8> Steps;                    // for each cell, 1.6 m each. Of a ramp: its lower end
	TArray<uint8> Ramps;                    // 0 none, else 1 + the way up: 0 +X, 1 +Y, 2 -X, 3 -Y
	TArray<FGloamGallery> Galleries;

	bool IsFlat() const { return Galleries.Num() == 0; }
	bool InGrid(const FIntPoint& C) const { return C.X >= 0 && C.Y >= 0 && C.X < Width && C.Y < Height; }
	int32 StepsOf(const FIntPoint& C) const { return InGrid(C) ? Steps[C.Y * Width + C.X] : 0; }
	int32 RampOf(const FIntPoint& C) const { return InGrid(C) ? Ramps[C.Y * Width + C.X] - 1 : -1; }
	float At(const FVector& Point) const;   // cm above the floor plane, in the world
};

namespace GloamHeights
{
	inline constexpr float StepHigh = 160.f;
	inline constexpr float WalkOver = 30.f;         // a smaller difference is no edge
	inline constexpr float EdgeShare = 0.08f;       // of its health is what a foe loses that is pushed over an edge
	inline constexpr float EdgeStun = 0.7f;
	inline constexpr float HighReach = 1.15f;       // of shots and throws from a place that is a step higher
	inline constexpr int32 LeastFloor = 4;

	enum class EEdge : uint8 { Walk, Drop, Wall };

	// What lies between two cells that touch by a side, going from A to B.
	EEdge Between(const FGloamHeightPlan& Plan, const FIntPoint& A, const FIntPoint& B);
	inline bool CanGo(const FGloamHeightPlan& Plan, const FIntPoint& A, const FIntPoint& B) { return Between(Plan, A, B) != EEdge::Wall; }
	float ReachShare(float FromHigh, float ToHigh);

	// Gives large rooms a gallery along a far wall, where it hides nothing from the camera. Changes no cell of the layout.
	FGloamHeightPlan Make(const FGloamLayout& Layout);
	// Steps to one cell by everybody who may walk, take a ramp or drop. INDEX_NONE where there is no way.
	TArray<int32> FlowTo(const FGloamLayout& Layout, const FGloamHeightPlan& Plan, const FIntPoint& To);
	// Empty when everything can be reached from everywhere, otherwise what is wrong.
	FString Check(const FGloamLayout& Layout, const FGloamHeightPlan& Plan);

	bool IsOn();                                    // Gloam.Trial.Heights
	// The plan of the floor that is loaded now. Null for a flat one. The game mode sets it in MakeFloor and clears it in ClearFloor.
	void Use(const FGloamHeightPlan* Plan);
	const FGloamHeightPlan* Used();
	float FloorAt(const FVector& Point);            // how high is the floor here?
	inline FVector OnFloor(const FVector& Point, double Above = 0.0) { return FVector(Point.X, Point.Y, FloorAt(Point) + Above); }
}
