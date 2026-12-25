// Round six, trades, camps, kitchen and trails: the one friend that reaches into the game mode, the hero and his foes, and what the
// actors of these parts have in common. FGloamExtrasHand (r5-side) gives the rest.
#pragma once

#include "GloamTypes.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UGloamHero;
struct FGloamLayout;
struct FGloamTradesSave;

struct FGloamTradesHand
{
	// ---- The floor.
	static void Lens(AGloamGameMode& Mode, const FVector& At, float Luck);
	static bool OpenSecret(AGloamGameMode& Mode, int32 Index);              // of Layout.Secrets. False: it is open already
	static bool IsSecretOpen(const AGloamGameMode& Mode, int32 Index);
	static int32 Pack(AGloamGameMode& Mode, const FVector& Around, float Nearest, float Furthest, float Budget, bool bAnimals);     // awake, gives rewards
	static AGloamFoe* Beast(AGloamGameMode& Mode, const FGloamFoeSpawn& Spawn);
	static FRandomStream& Dice(AGloamGameMode& Mode);                       // of the things that drop
	static void Bring(AGloamGameMode& Mode, const FVector& To, float Reach);        // loose things fly to him
	static void KeepFree(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells);     // no furniture there
	static bool HasPlace(const AGloamGameMode& Mode);                       // the floor is one that has trades at all: no harbour, no lent hero, no side delve

	// ---- Foes.
	static TArray<AGloamFoe*> SleepersIn(const AGloamGameMode& Mode, const TSet<FIntPoint>& Cells);
	static TArray<int32> CountRooms(const AGloamGameMode& Mode);            // sleepers and guards in each room
	static int32 Shift(AGloamGameMode& Mode, const TArray<AGloamFoe*>& Who, int32 ToRoom, int32 Seed);        // they stand in that room from now on
	static AGloamFoe* NearestSleeper(const AGloamGameMode& Mode, const FVector& At, float Reach, bool bElite);
	static int32 WakeGroup(AGloamGameMode& Mode, const FVector& At, float Reach);   // the nearest group. How many
	static bool IsAnimal(EGloamFoeKind Kind);
	static void Interrupt(AGloamFoe& Foe, float Seconds);
	static void Cleanse(AGloamCreature& Who, bool bFire, bool bCold, bool bVolt);    // the states only, never the harm

	// ---- The hero.
	static void Gauge(AGloamWizard& Wizard, float Amount);
	static void DodgeBack(AGloamWizard& Wizard);
	static void Safe(AGloamWizard& Wizard, float Seconds);
	static void Mend(AGloamWizard& Wizard, float Share, float Seconds);     // of his health; takes the place of a tonic at work
	static bool IsDrinking(const AGloamWizard& Wizard);
	static bool TakeTonic(AGloamWizard& Wizard, int32 Count);               // all or none
	static bool IsDodging(const AGloamWizard& Wizard);
	static FVector Toward(const AGloamWizard& Wizard);                      // where stick or cursor point, on the floor

	// ---- Marks of a life (6-A), as long as that part is not joined: no.
	static bool Gift(const UGloamHero& Hero, const TCHAR* Name);
	static void Born(UGloamHero& Hero);                                     // the trades and dishes of his origin, once
	static void Barred(const AGloamGameMode& Mode, TSet<FIntPoint>& Out);   // cells that round five has given to somebody else
	static const FGloamTradesSave& Of(const UGloamHero& Hero);
	static int32 Learn(AGloamGameMode& Mode, FName Trade, int32 Points, bool bAside);       // tells him about a new grade
	static bool PayParts(UGloamHero& Hero, EGloamBiome Biome, int32 Count);
	static void GiveParts(UGloamHero& Hero, EGloamBiome Biome, int32 Count);
};
