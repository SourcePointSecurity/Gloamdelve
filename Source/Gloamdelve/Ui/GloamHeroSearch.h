// A temporary view of the roster. Choosing a row never creates a save.
#pragma once
#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

struct FGloamHeroSearch
{
	static constexpr int32 RowBase = 500;
	static constexpr int32 FilterBase = 600;
	static constexpr int32 FilterPrev = 700;
	static constexpr int32 FilterNext = 701;
	static constexpr int32 Preview = 702;
	static constexpr int32 Choose = 703;
	static constexpr int32 PerPage = 7;
	bool bOpen = false;
	int32 Original = 0;
	int32 Group = 0;
	int32 Index = 0;
	TArray<EGloamHeroClass> List;

	bool Open(int32 Selected);
	bool SetGroup(int32 Value, int32 Keep = INDEX_NONE);
	void Move(int32 Step);
	void Page(int32 By);
	void Random();
	void Trace(const TCHAR* What) const;
	int32 Focus() const { return RowBase + Index; }
	int32 Selected() const { return List.IsValidIndex(Index) ? static_cast<int32>(List[Index]) : Original; }
	void Draw(FGloamGui& G, const TCHAR* Style, const TCHAR* Gauge) const;
};
