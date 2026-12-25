// Which sound belongs to a find, by its rarity, and to a blow, by what it lands on; and the small rules around them: of everything that
// falls at once only the best is heard, and the music steps back while a great find rings.
#pragma once

#include "GloamTypes.h"

namespace GloamFindSounds
{
	inline constexpr float Together = 0.55f;                   // seconds: longer than the flight of AGloamPickup, so whatever is in the air belongs together

	EGloamCue LandCue(EGloamRarity Rarity);                    // it comes to rest on the floor
	EGloamCue TakeCue(EGloamRarity Rarity);                    // the hand takes it, or a bench has made it
	float TakePitch(EGloamRarity Rarity);
	EGloamCue BlowCue(EGloamFoeKind Who);                      // brass and tin ring as they always did

	// Of one throw: only the best is heard with its chime, and only the first of several that are equally good. No engine in it, for the test.
	struct FThrow
	{
		double Last = -100.0;
		int32 Best = -1;
		bool bRung = false;

		void Add(double Now, int32 Rank);
		bool Rings(int32 Rank);                                // true once for each throw
	};

	void Thrown(const UObject* WorldContext, EGloamRarity Rarity);
	void Landed(const UObject* WorldContext, const FVector& At, EGloamRarity Rarity);
	void Taken(const UObject* WorldContext, const FVector& At, EGloamRarity Rarity);
	void PutDown();                                            // the hero lays something down himself, right now: no chime for that

	float MusicShare();                                        // 1, or less while a great find rings
}
