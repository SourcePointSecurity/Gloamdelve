// The air of a floor: how it moves and how far one sees in it. Several parts have a word in it (the weather, the Salt Stair, the breath
// of the Sleeper, the great fan), and many ask (shots, gas, fire on the floor, foes that look for the hero). Each part sets its own
// share and takes it back itself; when a floor is left everything is still and clear again.
//
// Both answers are plain numbers that are ready: ask as often as you like. Docs/SEAMS_V5.md says who asks.
#pragma once

#include "CoreMinimal.h"

namespace GloamAir
{
	enum class EFrom : uint8 { Weather, Salt, Sleeper, Fan, Count };

	inline constexpr float MostWind = 400.f;            // cm a second: slower than a hero, so nobody is carried off against his will

	void Blow(EFrom Who, const FVector& Push);          // level, cm a second. Zero: this one is still
	FVector Wind();                                     // of all together, never more than MostWind
	void Veil(EFrom Who, float Sight);                  // cm. Zero: this one hides nothing
	float Sight();                                      // the shortest of them; 0: as far as ever
	float SightOf(float Usual);                         // how far somebody sees who usually sees so far
	void Clear();
}
