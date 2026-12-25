// What a hero keeps about vows and the cord they are knotted in. Part of FGloamHeroSave ("Vows"), so it includes nothing of the game.
// Everything is kept by name. The rules are in Rules/GloamVows.h.
#pragma once

#include "CoreMinimal.h"
#include "GloamVowsSave.generated.h"

// One vow that holds now.
USTRUCT()
struct FGloamVowOath
{
	GENERATED_BODY()

	UPROPERTY() FName Vow;                  // a row of GloamVows::Vows; never rename: saved
	UPROPERTY() int32 Walked = 0;           // floors that count, since it was sworn
	UPROPERTY() TArray<FName> Heard;        // who stood by: people of the house and the companion who went along
	UPROPERTY() TArray<FName> Voice;        // One voice: the skills it speaks with, by the names of EGloamSpell
	UPROPERTY() TArray<FGuid> Coat;         // The old coat: what he wore when he swore, in order
};

// A word that was kept, and the thanks that still wait for him.
USTRUCT()
struct FGloamVowGift
{
	GENERATED_BODY()

	UPROPERTY() int32 Number = 0;           // of all vows he ever kept: its dice
	UPROPERTY() int32 Floor = 1;            // of the boss that ended it
};

USTRUCT()
struct FGloamVowsSave
{
	GENERATED_BODY()

	UPROPERTY() TArray<FGloamVowOath> Sworn;            // one, or two while Jory lives at the harbour
	UPROPERTY() int32 Deal = 0;                         // bosses since vows were first counted: the dice of the three cards
	UPROPERTY() int32 Taken = 0;                        // sworn since the last boss: a broken word is not followed by another at once
	UPROPERTY() TArray<FName> Cards;                    // what lies on the table; the same after loading
	UPROPERTY() TArray<FName> Lately;                   // sworn before, the newest last
	UPROPERTY() int32 Knots = 0;                        // in the cord, not yet used
	UPROPERTY() int32 Broken = 0;
	UPROPERTY() TMap<FName, int32> Kept;                // how often each of them was kept
	UPROPERTY() TArray<FGloamVowGift> Gifts;            // wait at the bell

	// The floor he is on. A floor that is left in the middle and loaded again goes on where it was.
	UPROPERTY() int32 FloorSeed = 0;
	UPROPERTY() float Seconds = 0.f;                    // on this floor
	UPROPERTY() TMap<FName, int32> Here;                // counted on this floor: "Dodge", "Sleeper", "Fell"

	static constexpr int32 MostSworn = 2;
	static constexpr int32 MostLately = 4;
	static constexpr int32 MostGifts = 6;
	void Repair();                                      // GloamVows.cpp
};
