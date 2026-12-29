// The twenty-four room pieces of round five at work: one actor runs all of a floor, as AGloamSetPieces and AGloamRegionRooms do for theirs.
// Where they stand and their numbers come from GloamPieceRules, which room gets which from GloamRecipes.
#pragma once

#include "GloamPieceRules.h"
#include "GameFramework/Actor.h"
#include "GloamRoomPieces.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class USceneComponent;
class USpotLightComponent;
class UStaticMeshComponent;
enum class EGloamSpell : uint16;
struct FGloamDeed;

// What a save has to remember of a piece. Only those that somebody has touched are in the list. Number is that of the plan, which is
// the same each time the floor is made from its seed. Id guards against a table that has changed since: then the piece begins anew.
struct FGloamPieceState
{
	int32 Number = 0;
	FName Id;
	uint8 Used = 0;
	uint8 Bits = 0;         // by piece: candles that burn, figures that are gone, the chest that was given
};

// The machines (SluiceGate, Furnace, GreatFan) belong to the changes of a whole floor, the ways (WindingStair, LadderWell, Hole) to floors
// with levels. Those parts listen here. A way does nothing without a listener and says so.
DECLARE_MULTICAST_DELEGATE_ThreeParams(FGloamPieceUsed, AGloamGameMode* /*Mode*/, const FGloamPieceWork&, AGloamWizard* /*Hero*/);

UCLASS(NotPlaceable, Transient)
class AGloamRoomPieces : public AActor
{
	GENERATED_BODY()

public:
	AGloamRoomPieces();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static FGloamPieceUsed& OnMachine();
	static FGloamPieceUsed& OnWay();

	static void Arrive(AGloamGameMode* InMode, const TArray<FGloamPieceWork>& Plan);        // a floor is being dressed
	static AGloamRoomPieces* Find(const UObject* WorldContext);
	static int32 Smashed(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach);     // blows of the hero's side
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& Out);                // for the map: what has not been used yet and was seen

	void Keep(TArray<FGloamPieceState>& Out) const;
	void Restore(const TArray<FGloamPieceState>& From);     // right after Arrive
	int32 NumSpent() const;                                 // those that will do nothing any more

	bool FindNear(const FVector& At, FName Id, FVector& Out) const;     // for the console; no name: the nearest
	void UseNear(AGloamWizard* Wizard);                                 // for the console
	FString Report() const;

private:
	struct FPart
	{
		USceneComponent* Seat = nullptr;            // both are kept by Parts
		UStaticMeshComponent* Body = nullptr;
		FVector Home = FVector::ZeroVector;
	};

	struct FPiece
	{
		FGloamPieceWork Plan;
		const FGloamPieceRow* Row = nullptr;
		FGloamPieceClock Clock;
		float Beat = 0.f;
		float Value = 0.f;                          // by piece: height of the water, share of the way, how far the pans have tipped
		float Sunk = 0.f;
		uint8 Bits = 0;
		int32 Side = 0;                             // of the scale, the crane, the figures that are flesh
		bool bAsked = false;                        // struck from inside a blow: it starts in the next tick
		bool bBy = false;                           // it is open, or something hangs on it now
		bool bSeen = false;
		FVector Now = FVector::ZeroVector;
		FVector Way = FVector::ForwardVector;
		FPart Main;
		TArray<FPart> More;
		TArray<UBoxComponent*> Blocks;
		TArray<TWeakObjectPtr<AGloamUsable>> Handles;
		TArray<TWeakObjectPtr<AGloamCreature>> Struck;      // of this blow
		TArray<TWeakObjectPtr<AGloamFoe>> Beasts;           // out of the cages
		UInstancedStaticMeshComponent* Water = nullptr;
	};

	struct FLater { float Left = 0.f; TFunction<void()> Do; };

	// Making.
	void Fill(AGloamGameMode* InMode, const TArray<FGloamPieceWork>& Plan);
	void Make(int32 Index);
	FPart MakePart(FName Mesh, const FVector& At, float Yaw, const FVector& Scale = FVector::OneVector);
	UBoxComponent* MakeBlock(FPiece& One, const FVector& At, const FVector& Size, float Yaw, bool bOn = true);
	void SwitchBlock(UBoxComponent* Block, bool bOn);
	AGloamUsable* MakeHandle(FPiece& One, int32 Index, int32 Which, const FVector& At, const FText& Verb, float Candela);
	void ClearGround(const FVector& At, const FVector& Size, float Yaw);     // the path grid forgets the thing that stood here
	void Free(FPiece& One);
	void Break(FPart& Part, const FVector& Way, float Strength);
	void Rest(FPiece& One);                                                 // what a used-up piece looks like
	void SetReady(FPiece& One, bool bReady);

	// Being used.
	void Pulled(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Code);
	bool Start(FPiece& One);
	void DeedDone(const UWorld* World, const FGloamDeed& Deed);

	// Striking.
	FVector Heart(const FPiece& One) const;                                 // where its blow lands
	void Warn(FPiece& One);
	void Strike(FPiece& One);
	void Run(FPiece& One, float DeltaTime);                                 // while it acts
	void Ended(FPiece& One);
	void Back(FPiece& One);
	// Everybody within Half of the line, once each until Struck is emptied. Way zero: pushed away from From.
	void Blow(FPiece& One, const FVector& From, const FVector& To, float Half, const FVector& Way, float Scale = 1.f);
	void Carry(const FVector& From, const FVector& To, float Half, const FVector& Speed, float Drag, float DeltaTime);  // moved along, and held back by Drag of their own way
	void ForAll(TFunctionRef<void(AGloamCreature&, bool /*bFoe*/)> Do) const;

	// Those with a life of their own.
	void TickIdle(FPiece& One, int32 Index, float DeltaTime, const AGloamWizard& Hero);
	void TickScale(FPiece& One);
	void TickFlower(FPiece& One);
	void TickWax(FPiece& One, int32 Index, const AGloamWizard& Hero);
	void TickBeasts(FPiece& One, float DeltaTime);
	void TickWater(FPiece& One, float DeltaTime);
	void TickHeap(FPiece& One, float DeltaTime);
	void StepOut(int32 Index, int32 Figure, bool bStaggered);
	void MeltAll(int32 Index);
	void LightCandle(int32 Index, int32 Which, AGloamWizard& Hero);
	void OpenWall(FPiece& One);
	void PickFlower(FPiece& One, AGloamWizard& Hero);
	void ShutBridge(FPiece& One, bool bShut);
	void Fly(FPiece& One, int32 Index, AGloamWizard& Hero);
	void TickFlight(float DeltaTime);
	void Land(bool bEnding);
	void Hide(FPiece& One, float DeltaTime, const FVector& Hero);
	EGloamFoeKind Local() const;                                            // a plain kind that lives on this floor

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TObjectPtr<USpotLightComponent> Shaft;                      // of the broken skylight nearest to the hero
	TArray<FPiece> Pieces;                                                  // fixed after Fill
	TArray<FLater> Queue;
	FRandomStream Dice;
	FDelegateHandle DeedHandle;
	float FloorClock = 0.f;
	float EchoRest = 0.f;
	TWeakObjectPtr<AGloamWizard> Flyer;
	float FlightLeft = 0.f;
	int32 FlightOf = INDEX_NONE;
};
