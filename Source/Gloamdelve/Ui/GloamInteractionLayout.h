// Fixed lower HUD anchors. The prompt and the reward cue must not chase
// individual warning marks around the screen while the hero is moving.
#pragma once
#include "CoreMinimal.h"

namespace GloamInteractionLayout
{
	inline constexpr float PromptAboveBase = 101.f;
	inline constexpr float HalfHeight = 22.f;
	inline constexpr float XpAboveBase = 50.f;
	inline constexpr float XpHalfHeight = 21.f;
	inline constexpr float BadgeSize = 17.f;
	inline constexpr float VerbSize = 21.f;

	constexpr float PartsAboveBase(bool bShowingPrompt) { return bShowingPrompt ? 164.f : 112.f; }

	inline float TextRoom(float Wide, float BadgeWidth)
	{
		// Preserve the full 560-unit label at 1080p and reserve space
		// for both side panels, including wide keyboard bindings.
		return FMath::Clamp(Wide - 744.f - BadgeWidth - 54.f, 1.f, 560.f);
	}
}
