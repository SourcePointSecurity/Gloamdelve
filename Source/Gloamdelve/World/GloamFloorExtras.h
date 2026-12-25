// Round five: where doors, wings, rest rooms and side delves touch the game mode. FGloamExtrasHand is the one friend; the game
// mode calls the first half of it, our own actors the second. AGloamExtraThing holds what those actors have in common.
#pragma once

#include "GloamTypes.h"
#include "GloamWings.h"
#include "GameFramework/Actor.h"
#include "EngineUtils.h"
#include "GloamFloorExtras.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class FGloamFlowGrid;
class UBoxComponent;
class UGloamFx;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;
struct FGloamSetPlan;
struct FGloamSidePlan;
enum class EGloamPickup : uint8;
enum class EGloamUsable : uint8;
namespace GloamFloorCodec { class FReader; class FWriter; }
namespace GloamDice { enum class EWho : uint32; class FTurn; }

struct FGloamExtrasHand
{
	// ---- Making a floor, in this order. The first and the fourth say true when they did the work themselves.
	static bool MakeSide(AGloamGameMode& Mode);                              // the floor to be made is a side delve
	static void Plan(AGloamGameMode& Mode);                                  // an ordinary floor: what it gets on top
	static void Keep(AGloamGameMode& Mode);                                  // no furniture where our things stand
	static bool DressSide(AGloamGameMode& Mode);
	static void Dress(AGloamGameMode& Mode);
	static bool QueueSide(AGloamGameMode& Mode);
	static bool IsQuiet(const AGloamGameMode& Mode, int32 Room);             // a rest room: nobody lives there
	static TArray<int32> MiddleRooms(const AGloamGameMode& Mode);            // of the busy ones: only something in the middle, no water, no sight
	static TArray<int32> BusyRooms(const AGloamGameMode& Mode);              // with a room piece, something at work, or the great sight
	// Shuts the plain doors in the grid as well, only while UGloamMeetings::Arrange plans its ways: who walks in his sleep opens none.
	static void ShutPlain(AGloamGameMode& Mode, bool bShut);

	// ---- While it is played.
	static bool IsInside(const UObject* WorldContext);                       // of a side delve
	static bool Fell(AGloamGameMode& Mode, AGloamWizard* Wizard);            // the hero fell in there: nothing is lost but the prize
	static FText Line(const UObject* WorldContext);
	static float Bar(const UObject* WorldContext);                           // below zero: none
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& Out);
	static int32 Struck(AGloamGameMode& Mode, const FVector& From, const FVector& To, float Reach);
	static bool IsMuffled(const UObject* WorldContext, const FVector& A, const FVector& B);    // a shut door between them

	// Rooms in which nobody would sit down by a fire. Asks for the recipes of r5-rooms; without them there are none.
	template <typename TMode> static TArray<int32> LoudRooms(const TMode& Mode, int32& OutSight);
	template <typename TMode> static uint64 AsideOf(const TMode& Mode, int32 Seed, EGloamBiome Biome);      // room pieces that Make was told to leave out
	template <typename TMode> static void FillCup(TMode& Mode, int32 Seed);      // r5-dice: what falls in a side delve has numbers of its own
	template <typename TMode> static void Quieten(TMode& Mode, int32 Room);      // the one with the fire: dry, whole, and nothing at work in it

	// ---- For the kept floor (5-A1).
	static void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out);
	static void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In);

	// ---- For our own actors.
	static FGloamFlowGrid& Flow(AGloamGameMode& Mode);
	static FGloamLayout& Layout(AGloamGameMode& Mode);
	static FGloamFloorInfo& Info(AGloamGameMode& Mode);
	static AGloamUsable* Place(AGloamGameMode& Mode, EGloamUsable What, const FVector& At);
	static void PlaceChest(AGloamGameMode& Mode, const FVector& At, int32 Count, EGloamRarity AtLeast);
	static void DropLoot(AGloamGameMode& Mode, const FVector& At, int32 Count, float Luck, EGloamRarity AtLeast);
	static void DropExact(AGloamGameMode& Mode, const FVector& At, EGloamRarity Rarity);       // one thing of just this rarity
	static void DropLoose(AGloamGameMode& Mode, EGloamPickup What, int32 Amount, const FVector& At);
	static bool Gate(AGloamGameMode& Mode, const FIntPoint& A, const FIntPoint& B, bool bShut);     // the grid only; Flowed afterwards
	static void KeepClear(AGloamGameMode& Mode, const FIntPoint& Cell);       // no furniture there; in Keep, before the walls are built
	static void Flowed(AGloamGameMode& Mode);
	static int32 Queue(AGloamGameMode& Mode, FRandomStream& Rng, const FVector& At, float Budget, float Health = 1.f);          // while loading
	static int32 Rise(AGloamGameMode& Mode, const TArray<FVector>& At, float Budget, bool bAwake, int32 Most, float Health = 1.f, bool bNoRewards = false);
	static AGloamFoe* Elite(AGloamGameMode& Mode, const FVector& At, bool bAwake, bool bNoRewards = false, bool bAnimal = false);
	static bool Dodges(const AGloamWizard& Wizard);        // or runs in a rush
	static bool InDodge(const AGloamWizard& Wizard);       // only the dodge
	static void SetLights(AGloamGameMode& Mode, float Scale);                // for the whole floor
	static void SetHearing(AGloamGameMode& Mode, float Scale);               // of sleeping foes
	static void ShowCells(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells);               // on the map
	static bool IsReopening(const AGloamGameMode& Mode);                     // the floor is one that was kept
	static int32 KeptInt(const AGloamGameMode& Mode, const char* List, const char* Key);       // the first row of this list in it; 0 when it has none
	static void TakeCells(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells);                // no furniture there. In Keep
	static void HouseRooms(AGloamGameMode& Mode, const TArray<int32>& Rooms);                  // the city moves in: no recipe and no set piece of their own. In Keep
	static void SetHealth(AGloamWizard& Wizard, float Share);
	static void SetTank(AGloamWizard& Wizard, float ManaShare, int32 Tonics);
	static float ManaShare(const AGloamWizard& Wizard);
	static bool IsStriking(const AGloamWizard& Wizard);                      // a skill is under way
	static GloamDice::FTurn TurnOf(AGloamGameMode& Mode, GloamDice::EWho Who, int32 Which);      // loot and foes of one thing: keep it as long as they roll. World/GloamFallTools.cpp
	static bool HoldFloor(AGloamGameMode& Mode, TArray<uint8>& Out);         // the floor as it stands, for the way back. False: it cannot be kept
	static void GiveBack(AGloamGameMode& Mode, const TArray<uint8>& Floor);
	static void Load(AGloamGameMode& Mode, int32 Floor);
	// Waterways (5-D7, 5-D8). The cells no furniture stands on; null without a builder. Then the hatch of a floor that is not over by
	// walking to it, and dice of a journey's own: whatever rolls inside Do has the same numbers for the same Which.
	static TSet<FIntPoint>* Taken(AGloamGameMode& Mode);
	static void LeaveOpen(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells);        // nothing solid there, no inner wall beside them. In Keep. World/GloamSaltStairLand.cpp
	static int32 SightRoom(const AGloamGameMode& Mode);                      // of the great sight; INDEX_NONE without one
	static const FGloamSetPlan* SetPlan(const AGloamGameMode& Mode);         // what the rooms were given; in Dress
	static void ShutHatch(AGloamGameMode& Mode);
	static void OpenHatch(AGloamGameMode& Mode, bool bQuiet);
	static void InTurn(AGloamGameMode& Mode, int32 Which, TFunctionRef<void()> Do);
	static void ForceSeed(AGloamGameMode& Mode, int32 Seed);                 // for the console; 0: the dice again
	static bool HasOther(const AGloamGameMode& Mode, const AGloamWizard& Wizard, const AGloamUsable* Than);        // something else is in reach
	static bool HasLoot(const AGloamGameMode& Mode);                         // something still lies on the ground
	static FIntPoint LeftChest(const AGloamGameMode& Mode);                  // the cell of a chest nobody has opened yet
	static void Remember(AGloamGameMode& Mode, int32 Seed, EGloamFloorStyle Style, EGloamBiome Biome, EGloamFoeKind Boss);        // for the Old Floor
};

// The one actor of a class that a floor has. The last answer is kept, so it may be asked every frame.
template <typename T>
T* GloamFindOne(const UObject* WorldContext)
{
	static TWeakObjectPtr<T> Kept;
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	if (T* Last = Kept.Get(); Last && Last->GetWorld() == World && !Last->IsActorBeingDestroyed()) { return Last; }
	for (TActorIterator<T> It(World); It; ++It)
	{
		if (!It->IsActorBeingDestroyed()) { Kept = *It; return *It; }
	}
	return nullptr;
}

// An actor that stands on a floor, is made of a few parts and goes with it.
UCLASS(Abstract, NotPlaceable, Transient)
class AGloamExtraThing : public AActor
{
	GENERATED_BODY()

public:
	AGloamExtraThing();

protected:
	USceneComponent* MakeSeat(USceneComponent* Under, const FVector& At, float Yaw, const FVector& Scale = FVector::OneVector);
	UStaticMeshComponent* MakeBody(USceneComponent* Seat, FName Mesh);
	UStaticMeshComponent* Put(FName Mesh, const FVector& At, float Yaw, const FVector& Scale = FVector::OneVector);     // a seat of its own
	UBoxComponent* MakeBlock(const FVector& Middle, const FVector& Size, float Yaw, bool bPaths);
	static void SetBlock(UBoxComponent* Block, bool bOn);                     // paths follow when the block was made for them
	UPointLightComponent* MakeLight(USceneComponent* Under, const FVector& At, const FLinearColor& Colour, float Candela, float Radius);
	AGloamUsable* MakeHandle(const FVector& At, const FText& Verb, float Reach);
	void Tint(UStaticMeshComponent* Body, const FLinearColor& Colour, float Glow);

	AGloamWizard* GetHero() const;                                            // null when there is none or he is down
	UGloamFx* GetFx() const;
	void Tell(const FText& Words) const;
	void Tell(const FText& Words, const FLinearColor& Colour) const;
	static float SinkFor(const FVector& At, const FVector& Hero, float High, float Radius);   // cm a tall thing has to go down so that the camera sees him

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
};
