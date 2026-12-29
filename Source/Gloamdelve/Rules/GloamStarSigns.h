// A find from the deep may carry a star sign in addition to its ordinary rolls.
// Two pieces with the same sign unlock the sign's second line, once per hero.
#pragma once
#include "GloamTypes.h"

namespace GloamStarSigns
{
	constexpr int32 Count = 12;
	constexpr int32 FirstFloor = 3;
	struct FSign
	{
		const TCHAR* Name;
		EGloamStat Attribute;
		EGloamStat Bonus;
		float Value;
	};

	const FSign& Sign(int32 Id);
	int32 Favored(int32 Floor);
	int32 Mark(const FGloamItem& Item, int32* Points = nullptr);
	FGloamAffix Base(int32 Id, int32 Points);
	FGloamAffix Pair(int32 Id);
	bool PairedAfter(const FGloamHeroSave& Hero, const FGloamItem& Candidate, EGloamSlot Replacing);
	void Apply(const FGloamHeroSave& Hero, FGloamSheet& Sheet);
	void Scatter(FGloamItem& Item, int32 Dice, int32 Floor, bool bBoss, bool bFirst, bool bRich);

	// A clean arena win can link two compatible finds from that boss's own drop.
	bool EarnedTwins(const FGloamFloorInfo& Info, bool bDrank, int32 ArenaNumber, int32 FallenNumber);
	int32 TwinStars(TArray<FGloamItem>& Items, EGloamHeroClass Who, int32 Floor, int32 Seed);
}
