// 5-H2: what the travel book knows. Every floor a hero stands on gets one entry in FGloamHeroSave::Below.Travels, the newest last: its
// recipe, its past, state, landmark and weather, how long he stayed, and the best thing he found there. Sixty are kept, and up to
// five favourites beyond that; the Old Floor asks for those first.
//
// Pure: no world, no actors. The floor's side of it is in World/GloamWatches.cpp, the page in Ui/GloamTravelBookPage.
#pragma once

#include "GloamTypes.h"

namespace GloamTravels
{
	// The entry of the visit that is under way; null when it has none (a daily floor, the harbour).
	FGloamTravelEntry* Of(FGloamBelowSave& Save, int32 Visit);
	const FGloamTravelEntry* Of(const FGloamBelowSave& Save, int32 Visit);

	// The hero stands on a new floor. False when nothing changes: the floor has its entry already, or it could never be built again.
	bool Begin(FGloamBelowSave& Save, const FGloamTravelEntry& Entry);
	// Something was found on it. True when it is the best so far.
	bool IsBetter(const FGloamTravelEntry& Entry, const FGloamItem& Item);
	bool Found(FGloamBelowSave& Save, int32 Visit, const FGloamItem& Item);

	enum class EMark : uint8 { Set, Taken, Full, Nothing };
	int32 NumFavourites(const FGloamBelowSave& Save);
	EMark Mark(FGloamBelowSave& Save, int32 Index);             // sets the mark, or takes it away again

	// A favourite for the Old Floor: any of them, thrown from the number of the floor above. False when there is none that could be it.
	bool PickOld(const FGloamHeroSave& Hero, int32 Seed, FGloamFloorRecipe& Out);

	// ---- Words.
	FText Title(const FGloamTravelEntry& Entry);                // "The Unlucky Feast", or the region when it has no past
	FText Place(const FGloamTravelEntry& Entry);                // "Boiler Deeps, gone cold"
	FText Sky(const FGloamTravelEntry& Entry);                  // "Rain at dusk"; "Under a roof"
	FString Stay(float Seconds);                                // "6 min", "under a minute"
	EGloamRarity Rarity(const FGloamTravelEntry& Entry);
	EGloamBiome Biome(const FGloamTravelEntry& Entry);          // of an unknown number the first one
}
