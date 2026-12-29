// The opening title settles into the name over the health bar. The banner
// queue still controls sequencing, skipping and the no-mood subtitle.
#pragma once
#include "CoreMinimal.h"

namespace GloamBossTitle
{
	inline float HalfRoom(float Wide)
	{
		return FMath::Min(380.f, Wide * .5f - 430.f);
	}

	inline bool AtBar(float Wide, bool bEntrance, bool bSameBoss, bool bNamed)
	{
		// If the two side panels leave no room for a bar, retain the banner.
		return bEntrance && bSameBoss && bNamed && HalfRoom(Wide) >= 20.f;
	}

	// The floor's opening card can share the top lane with the mission
	// sidebar. The boss and active omen cards always take priority.
	constexpr float OpeningTop = 18.f;
	constexpr float OpeningHeight = 176.f;
	constexpr float OpeningLock = OpeningTop + OpeningHeight + 12.f;
	inline bool AbovePlay(float Wide, bool bEntrance, bool bBoss, bool bOmen)
	{
		return Wide >= 1440.f && !bEntrance && !bBoss && !bOmen;
	}

	inline float OpeningHalf(float Wide)
	{
		return FMath::Min(430.f, Wide * .5f - 430.f);
	}

	inline float Emphasis(float EntranceShare)
	{
		const float Left = FMath::Clamp((1.f - EntranceShare) * 4.f, 0.f, 1.f);
		return Left * Left * (3.f - 2.f * Left);
	}
}
