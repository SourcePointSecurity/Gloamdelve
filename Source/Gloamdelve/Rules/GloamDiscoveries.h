// Elemental discoveries belong to the existing life tally. No change to the save layout.
#pragma once
#include "Rules/GloamElements.h"

class UGloamHero;

namespace GloamDiscoveries
{
	using FPair = GloamElements::FCombo;
	inline constexpr int32 Interval = 5;
	FName Event(const FPair& Pair);
	const FPair* FromEvent(FName Id);
	// One pin per hero. Choosing a pair never earns a discovery.
	const FPair* Pinned(const FGloamHeroSave& Data, EGloamElement* First = nullptr);
	bool TogglePin(UGloamHero& Hero, EGloamElement First, EGloamElement Next);
	int32 Times(const FGloamHeroSave& Data, const FPair& Pair);
	int32 Total(const FGloamHeroSave& Data);
	bool Eligible(const FGloamFloorInfo& Info, bool bNoRewards);
	float Extra(const FPair& Pair, float Scale);
	FString Hint(EGloamElement First, EGloamElement Next, float Scale);
	struct FDiscovery
	{
		int32 Number = 0;        // Zero for a repeat or exhausted save capacity
		FGloamLens Gift;
		int32 Filings = 0;       // A full tray gets the grinding price instead
	};
	FDiscovery Record(UGloamHero& Hero, const FPair& Pair);
	FText Notice(const FPair& Pair, const FDiscovery& New);
}
