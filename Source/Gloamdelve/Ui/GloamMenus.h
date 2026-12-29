// Title, hero select, new hero, pause, options and death. The pages themselves are private to the .cpp;
// open them with UGloamUi::OpenScreen.
#pragma once

#include "GloamTypes.h"

class FGloamGui;
enum class EGloamKey : uint8;

namespace GloamMenus
{
	// The turning instrument behind the title and the hero pages.
	void Backdrop(FGloamGui& G, const FVector2f& Middle, float Strength);
	// A name from our own list. Never longer than MaxName letters.
	FString RollName();
	inline constexpr int32 MaxName = 16;
	// The large picture of a class. The small one is GloamClassText::IconName.
	FName PortraitName(EGloamHeroClass Which);
	inline constexpr int32 RosterColumns = 5;
	inline constexpr int32 PerPage = 2 * RosterColumns;
	// Preserve the card position on a page turn, clamping the final partial page.
	int32 TurnRoster(int32 Index, int32 Count, EGloamKey Direction);
	EGloamKey ScrollRoster(float Amount, bool bPad, double& NextTurn);
	void RosterPager(FGloamGui& G, float X, float Y, int32 Index, int32 Count, bool bTyping);
	// Index into the class table, or INDEX_NONE when moving off the grid to Begin.
	int32 RosterStep(int32 Index, EGloamKey Direction);
}
