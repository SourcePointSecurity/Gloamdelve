// A hero on one panel: who it is, both callings, the paths that were taken, the sets that are worn and the numbers that count.
// The pause menu shows it, and any other page may. Private to Ui.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

class UGloamHero;

struct FGloamBuild
{
	struct FPath
	{
		EGloamSpell Spell = EGloamSpell::None;
		int32 Path = 0;                        // 0: two are open and none is taken
		bool bLent = false;
	};
	struct FSet
	{
		FString Name;
		int32 Worn = 0;
		int32 Whole = 0;
	};
	struct FNumber
	{
		FString Word;
		FString Value;
	};

	FString Name;                              // "Orsel Tarn"
	FString Trade;                             // "Bellwarden, level 34"
	EGloamHeroClass First = EGloamHeroClass::Count;
	EGloamHeroClass Second = EGloamHeroClass::Count;
	FString Pair;                              // "Tide Bell"; without a second calling, when it can be had
	FString Knot;
	TArray<FPath> Paths;
	TArray<FSet> Sets;
	TArray<FNumber> Numbers;

	static FGloamBuild Make(const UGloamHero& Hero);
	FString Lines() const;                     // the same in plain words, for the log
	void Draw(FGloamGui& G, const FSlateRect& R) const;
};
