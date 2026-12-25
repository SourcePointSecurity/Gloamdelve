// Round five, 5-H1: what stands on the map of one level: hatches with their plates, ways up and down, shut doors, chests, machines, side
// delves, the landmark, the hero's own mark. Gathered twice a second for the small map and once for the page; the lists keep their room.
//
// Found things show only where the hero has been. Hunted ones, whatever asks him to come, show from the start: on the page of his own
// level at the way that leads there.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamFloorMapSheet.h"
#include "World/GloamLevelLinks.h"

class AGloamGameMode;
class AGloamUsable;

struct FGloamMapSpot
{
	FVector2f At = FVector2f::ZeroVector;           // in cells, as it is drawn
	EGloamMapSign Sign = EGloamMapSign::Place;
	int32 Which = INDEX_NONE;                       // the number of the hatch, as AGloamHatchesBelow counts
	bool bPale = false;                             // there, but not to be used now
	bool bHunted = false;                           // shows before its cell was seen, at the rim of the small map when far away
	bool bAway = false;                             // it is on another level: this is the way to it
	TWeakObjectPtr<AGloamUsable> Thing;             // for its own words
};

enum class EGloamMapBar : uint8 { Door, Gate, Silt };

// Something shut between two cells.
struct FGloamMapBar
{
	FIntPoint A = FIntPoint(-1, -1);
	FIntPoint B = FIntPoint(-1, -1);
	EGloamMapBar Kind = EGloamMapBar::Door;
};

struct FGloamMapSigns
{
	TArray<FGloamMapSpot> Spots;                    // by rank, the highest last
	TArray<FGloamMapBar> Bars;

	void Forget();
	// The level is the one AGloamLevelsKeeper shows; the sheet has to belong to it.
	void Gather(AGloamGameMode& Mode, const FGloamMapSheet& Sheet);
	int32 CountOf(EGloamMapSign Sign) const;
	// What the picture has to hold, in turned cells: all that has been seen, and whatever asks for him beyond it.
	void Span(const FGloamMapSheet& Sheet, FVector2f& OutLow, FVector2f& OutHigh) const;

private:
	struct FNamed { FVector At; int32 Spot; };      // where a thing really is, so that nothing is marked twice
	FGloamMapSpot& Put(EGloamMapSign Sign, const FVector2f& At);
	void Hunt(AGloamGameMode& Mode, const FGloamFloorInfo& Info, EGloamMapSign Sign, const FVector& At);
	int32 NamedNear(const FVector& At, double Reach) const;

	TArray<FNamed> Named;
	TArray<FVector> Points;
	TArray<FGloamLinkMark> Ways;
};

namespace GloamFloorMap
{
	// For the level the map shows now. Not const: the plan of the floor is asked through FGloamExtrasHand.
	FGloamMapAsk AskOf(AGloamGameMode& Mode);
	bool Renew(AGloamGameMode& Mode, FGloamMapSheet& Sheet);

	// The sign under this point (turned cells), or none. Of two that lie on each other the higher one.
	int32 PickSign(const TArray<FGloamMapSpot>& Spots, const FVector2f& At, float Reach);
	// The one after Now on a walk over all signs, the nearest to From first; none after the last.
	int32 NextSign(const TArray<FGloamMapSpot>& Spots, int32 Now, const FVector2f& From);
}
