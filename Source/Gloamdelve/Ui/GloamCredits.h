// The page of credits, opened from the title. Only what is true stands here: what the game is made with, and whose it is.
#pragma once

#include "GloamTypes.h"

class FGloamGui;

namespace GloamCredits
{
	// Who made the game. EMPTY ON PURPOSE: whoever publishes it writes the line here, and it is then drawn under the name. Nothing is
	// drawn while it is empty.
	inline constexpr const TCHAR* MadeBy = TEXT("");

	struct FPart
	{
		const TCHAR* Title;
		const TCHAR* Text;
	};
	TArray<FPart> Parts();

	void Draw(FGloamGui& G, const FString& Version);
}
