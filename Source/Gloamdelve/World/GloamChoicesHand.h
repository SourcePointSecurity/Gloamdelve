// What an answer, an echo or a rumour does to the world. A friend of the game mode, of the creatures and of the foes: the only place
// of the choices that reaches inside them. What the words mean stands beside each of them in the .cpp; the words are those of
// GloamStoryCore::EDo.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "Rules/GloamStoryCore.h"

class AGloamCreature;
class AGloamErrandThing;
class AGloamFoe;
class AGloamGameMode;
class AGloamGuest;
class AGloamUsable;
class UGloamCrossings;
enum class EGloamAct : uint8;

struct FGloamChoicesHand
{
	// ---- Doing
	// At: where it happens. Returns a few words for the player, empty when it is seen anyway.
	static FString Do(AGloamGameMode& Mode, UGloamCrossings& Mine, const GloamStoryCore::FDo& What, const FVector& At, FRandomStream& Rng);
	static void PayBody(AGloamGameMode& Mode, int32 Tonics, int32 HealthPercent);       // never fells
	static AGloamFoe* Elite(AGloamGameMode& Mode, const FString& Name, const FVector& At, FRandomStream& Rng, float Health = 1.25f, EGloamFoeKind Kind = EGloamFoeKind::Count);
	static int32 Fight(AGloamGameMode& Mode, const std::string& Who, int32 Count, const FVector& At, bool bAwake, FRandomStream& Rng);

	// ---- Places
	static bool FindPlace(AGloamGameMode& Mode, FRandomStream& Rng, float Margin, TArray<FVector>& Taken, FVector& OutAt);
	static bool NearStart(AGloamGameMode& Mode, float Margin, FVector& OutAt);          // beside where he arrives, for a letter
	static bool Free(AGloamGameMode& Mode, const FVector& Wanted, float Margin, FVector& OutAt);
	static AGloamUsable* Listener(AGloamGameMode& Mode, const FVector& At);             // something to press A at, without a body
	static AGloamErrandThing* Lay(AGloamGameMode& Mode, FName Mesh, float Largest, const FVector& At, float Turn = 0.f);
	static AGloamGuest* Stand(AGloamGameMode& Mode, FName Body, const std::string& Act, const FVector& At, bool bBlocks);
	static void Unblock(AGloamGameMode& Mode, const FVector& At);
	static EGloamAct ActOf(const std::string& Word);
	static bool WasSeen(const AGloamGameMode& Mode, const FVector& At);

	// ---- Marks
	static void Secrets(const AGloamGameMode& Mode, TArray<FVector>& Out);              // walls that are still shut
	static void Chests(const AGloamGameMode& Mode, TArray<FVector>& Out);
	static FVector Hatch(const AGloamGameMode& Mode);
	static int32 AwakeNear(const AGloamGameMode& Mode, float Reach);

	// ---- Foes
	static void Name(AGloamFoe& Foe, const FText& Called);
	static void SetHealth(AGloamFoe& Foe, float Health);                                // without a blow, never to nothing
	static void Spare(AGloamFoe& Foe, float LeastShare);                                // no fire burns on, and one more blow does not end it
	static void Quiet(AGloamGameMode& Mode, AGloamFoe& Foe);                            // it gives back its place in the fight
	static void Stock(AGloamGameMode& Mode, int32 PricePercent);                        // goods for the trader's page
	static void DropFrom(AGloamGameMode& Mode, const FVector& At, int32 Count, EGloamRarity Least);
};
