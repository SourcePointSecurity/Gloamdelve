// Round five, 5-H1: draws the map of a floor: ground, water, walls, what is shut, the signs, foes that are awake, and the hero. The small
// map, the one laid over the view and the page all draw with this. Filled shapes only: they go to the screen as one piece.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamFloorMapSheet.h"

class AGloamGameMode;
class AGloamWizard;
class FGloamGui;
struct FGloamMapSigns;

struct FGloamMapView
{
	FVector2f Middle = FVector2f::ZeroVector;       // on the screen
	FVector2f Focus = FVector2f::ZeroVector;        // the point, in cells, that lands on Middle
	float CellSize = 12.f;
	int32 Reach = GloamConst::MaxGrid * 2;          // how many cells are shown to each side of Focus
	float Strength = 1.f;
	float SignSize = 8.f;

	FVector2f Put(const FVector2f& Cells) const { return Middle + GloamFloorMap::Turn(Cells.X - Focus.X, Cells.Y - Focus.Y) * CellSize; }
	FVector2f Back(const FVector2f& Point) const { return GloamFloorMap::TurnBack((Point - Middle) / FMath::Max(0.01f, CellSize)) + Focus; }
	float FadeAt(float X, float Y) const;           // 1 inside, 0 beyond the reach
};

namespace GloamFloorMapPaint
{
	void Sign(FGloamGui& G, EGloamMapSign Which, const FVector2f& P, float Size, float A);
	void Ground(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet);
	void Bars(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet, const FGloamMapSigns& Signs);
	void Spots(FGloamGui& G, const FGloamMapView& View, const FGloamMapSigns& Signs);
	void Foes(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet, const AGloamGameMode& Mode);
	void Hero(FGloamGui& G, const FGloamMapView& View, const AGloamGameMode& Mode, const AGloamWizard& Wizard);       // nothing while another level is shown
	void All(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet, const FGloamMapSigns& Signs, const AGloamGameMode& Mode, const AGloamWizard& Wizard);
	// The key: what is on the map now, in rows no longer than Long. Returns the height used.
	float Key(FGloamGui& G, const FGloamMapSigns& Signs, EGloamEvent Event, float MiddleX, float Y, float Long);
}
