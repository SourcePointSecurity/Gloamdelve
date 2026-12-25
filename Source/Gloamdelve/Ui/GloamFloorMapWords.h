// Round five, 5-H1: what the page of the map says about the thing under its cursor, and the lines of its head: sky, weather and hour.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamFloorMapSigns.h"

class AGloamGameMode;

struct FGloamMapCard
{
	FString Title;
	FString Under;                                  // one short line below it, may be empty
	FLinearColor Colour = FLinearColor::White;
	EGloamMapSign Sign = EGloamMapSign::Count;      // Count: plain ground
	TArray<FString> Lines;
};

namespace GloamFloorMapWords
{
	FGloamMapCard OfSpot(AGloamGameMode& Mode, const FGloamMapSpot& Spot);
	FGloamMapCard OfCell(const FGloamMapSheet& Sheet, const FIntPoint& Cell);
	FString FloorLine(const FGloamFloorInfo& Info);                                     // "Boiler Deeps, gone cold: The Unlucky Feast"
	FString SkyLine(const FGloamFloorInfo& Info);                                       // "Moonlight, rain. In 3 min: fog"; empty below a roof
	FString WatchLine(const FGloamFloorInfo& Info, float Clock);                        // "The Still Watch. In 5 min: The Rising Watch"; empty where no hour is kept
	FString Walk(int32 Cells);                                                          // "about 120 m to walk"; empty for none
}
