// The book against repeats (5-A2): what a hero has met lately, and which floor number would repeat the least of it.
//
// The book never bends the dice of a floor. It is asked before a floor is made: some numbers are drawn, somebody tells what each
// of them would hold (World/GloamForecast), and the one that repeats least is taken. So a number gives the same floor to everybody.
//
// A new list in a later round needs one row in Rules() and one line in GloamForecast. Nothing else, and nothing in the save.
#pragma once

#include "CoreMinimal.h"
#include "Rules/GloamDiceSave.h"
#include "Templates/Function.h"

namespace GloamSeen
{
	inline constexpr int32 Tries = 64;                  // floor numbers that are looked at for one floor
	inline constexpr int32 LongAgo = 30;                // what was not met this many times counts as new again
	inline constexpr int32 MostRows = 512;              // of one list in a save; a guard against a broken file, not a limit

	// One thing a floor holds. The list may name a place behind a dot, "Condition.GlassReef": then every place has a memory of its own.
	struct FFact
	{
		FName List;
		FName Row;
		bool bFixed = false;                            // every number has it here (the bench on the first floor of a stretch), so no reason to prefer one

		FFact() = default;
		FFact(FName InList, FName InRow, bool bInFixed = false) : List(InList), Row(InRow), bFixed(bInFixed) {}
		bool operator==(const FFact& Other) const { return List == Other.List && Row == Other.Row; }
	};
	using FFacts = TArray<FFact, TInlineAllocator<32>>;

	// What is asked of a list.
	struct FRule
	{
		const TCHAR* List = TEXT("");                   // without a place. Never rename: saved
		int32 Not = 0;                                  // should be none of the last so many
		int32 Near = 0;                                 // and as few as possible of the last so many
		float Weight = 1.f;                             // of one repeat for Near. The last time counts Near times as much as the oldest
	};
	TConstArrayView<FRule> Rules();
	const FRule* RuleOf(FName List);                    // null: nobody minds repeats there. Still written down

	// How a floor number stands against the book.
	struct FScore
	{
		float Worst = 0.f;                              // 0: nothing repeats that should not. Up to 1: as soon as can be
		float Sum = 0.f;
		float Soft = 0.f;
		int32 Fresh = 0;                                // things never met, or long ago

		bool IsClean() const { return Worst <= 0.f; }
		bool operator<(const FScore& Other) const;      // better. Fresh does not count here, only for roads
	};

	int32 Ago(const FGloamSeen& Book, FName List, FName Row);      // 1: the last time something was written there. 0: never
	FScore Look(const FGloamSeen& Book, const FFacts& Facts);
	void Note(FGloamSeen& Book, const FFacts& Facts);              // the hero has met this. Once for each floor
	void Forget(FGloamSeen& Book, FName List);
	void Repair(FGloamSeen& Book);                                 // after loading. Keeps lists and rows nobody knows

	// The number of try Index. From says for which floor: see World/GloamRoadPick.
	int32 Candidate(int32 From, int32 Index);
	using FReader = TFunctionRef<void(int32 /*Seed*/, FFacts& /*Out*/)>;
	// The one that repeats least; among equals the first.
	int32 Pick(const FGloamSeen& Book, int32 From, FReader Read, FScore* OutScore = nullptr, int32 HowMany = Tries);
	// Several that lie beside each other, such as the plates of a hatch (5-C1): each also keeps away from those before it.
	TArray<int32> PickSome(const FGloamSeen& Book, int32 From, FReader Read, int32 Plates, int32 HowMany = Tries);

	FString Describe(const FGloamSeen& Book);           // for the console: the newest rows of each list
}
