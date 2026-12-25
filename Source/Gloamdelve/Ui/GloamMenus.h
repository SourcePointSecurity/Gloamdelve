// Title, hero select, new hero, pause, options and death. The pages themselves are private to the .cpp;
// open them with UGloamUi::OpenScreen.
#pragma once

#include "GloamTypes.h"

class FGloamGui;

namespace GloamMenus
{
	// The turning instrument behind the title and the hero pages.
	void Backdrop(FGloamGui& G, const FVector2f& Middle, float Strength);
	// A name from our own list. Never longer than MaxName letters.
	FString RollName();
	inline constexpr int32 MaxName = 16;
	// The large picture of a class. The small one is GloamClassText::IconName.
	FName PortraitName(EGloamHeroClass Which);
}
