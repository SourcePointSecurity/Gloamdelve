// Hired hands, 6-F6. Somebody who knelt comes along for a fee until the next boss has fallen. He walks beside the companion, has half
// a companion's strength, no gear and no trust. When he falls he is gone for good, and his power hears of it.
// Rules on the save alone. The body in the world is World/GloamHireKeeper.
#pragma once

#include "GloamTypes.h"

namespace GloamHire
{
	inline constexpr int32 Most = 2;                        // Dunn and Dunn send two for one fee
	inline constexpr int32 FeeAtOne = 90;                   // filings on floor one; grows like the prices of the crossings
	inline constexpr int32 FallCosts = 8;                   // standing with his power
	inline constexpr int32 Names = 8;                       // of each power
	// A hand is measured by the floor he is on and not by the row of his kind, so that he is worth the same at floor 7 and at floor 70.
	inline constexpr float BlowsToFell = 12.f;              // so many of his for a common foe
	inline constexpr float BlowsToFall = 12.f;              // so many of a common foe's for him

	FName WordOf(EGloamFoeKind Kind);                       // None: nobody of this kind works for anybody
	EGloamFoeKind KindOf(FName Word);                       // Count for a name nobody knows
	EGloamFoeKind WorksAs(EGloamFoeKind Kind);              // a Bomb Runner puts the bomb down and takes a hook
	EGloamFoeKind MateOf(EGloamFoeKind Kind);               // whom the Dunns send with him

	int32 Fee(int32 Floor);
	bool HasRoom(const FGloamHeroSave& Hero);               // nobody works for him now
	bool MayWalk(const FGloamHeroSave& Hero);               // false: he has sworn to go down alone (6-A6). Who is on his pay waits at the harbor
	// Pays, and writes him down: one, or two. False, and nothing has happened, when there is no room, no money or no such kind.
	bool Take(FGloamHeroSave& Hero, EGloamFoeKind Kind, int32 Floor, int32 Seed, int32 Comes = 1);
	bool Fell(FGloamHeroSave& Hero, int32 Index, FGloamHiredHand* OutWho = nullptr);
	int32 Part(FGloamHeroSave& Hero);                       // the boss has fallen: how many go home
	void Repair(FGloamHeroSave& Hero);

	float HealthShare(EGloamFoeKind Kind, int32 Floor);     // for FGloamFoeSpawn
	float DamageShare(EGloamFoeKind Kind, int32 Floor);

	FText NameOf(const FGloamHiredHand& Who);
	FText Greeting(EGloamFoeKind Kind);
	FText Farewell(EGloamFoeKind Kind);
	FText LastWords(EGloamFoeKind Kind);                    // what his power says when he has fallen
}
