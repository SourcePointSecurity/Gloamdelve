// Brings the companion to every floor, hears what happens and turns it into liking, lets the hero meet the five, and gives
// them their places at the Mooring. The rules are in Foes/GloamCompanionRules.cpp, the body in Foes/GloamCompanion.h.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "Rules/GloamDeeds.h"
#include "Subsystems/WorldSubsystem.h"
#include "Templates/Function.h"
#include "GloamCompanionKeeper.generated.h"

class AGloamCompanion;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;
class UStaticMeshComponent;
enum class EGloamCompanionLikes : uint8;
enum class EGloamCompanionTalk : uint8;

namespace GloamCompanionPlaces
{
	// Where they stand at the Mooring. The first two sit on the free seats by the fire.
	FTransform PlaceAt(EGloamCompanion Who);
	bool Sits(EGloamCompanion Who);
	FTransform HomeAt(EGloamCompanion Who);                 // the hut of each, on the deck
	FName HomeMesh(EGloamCompanion Who);
	float HomeRadius(EGloamCompanion Who);
	// Where somebody waits on a floor: a cell of a room, well away from the start and from what else the floor has. False when there is none.
	bool PickWaitingCell(const FGloamFloorInfo& Info, TFunctionRef<bool(const FIntPoint&)> Fits, FIntPoint& Out);
	EGloamCompanion WhoWaits(const FGloamHeroSave& Hero, const FGloamFloorInfo& Info, bool bWater);     // None: nobody
}

// The hut of one of them.
UCLASS(NotPlaceable, Transient)
class AGloamCompanionHome : public AActor
{
	GENERATED_BODY()

public:
	AGloamCompanionHome();
	void Dress(FName Mesh);

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Look;
};

UCLASS()
class UGloamCompanionKeeper : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	enum class EGlimpse : uint8 { Hidden, Trap, Buried };

	static UGloamCompanionKeeper* Get(const UObject* WorldContext);
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// What Old Nan's lamp shows: hidden ways that are still shut, traps, foes under the floor.
	static void Glimpse(const AGloamGameMode& Game, const FVector& At, float Reach, TFunctionRef<void(const FVector&, EGlimpse)> See);

	void StepAside() { bAside = true; }                     // into a side delve: the friend comes along, everything else belongs to the floor above

	// For the page. Both save and say something; false when it cannot be.
	bool Come(EGloamCompanion Who);
	bool Stay();
	bool MayChoose() const;                                 // only at the Mooring
	static EGloamCompanion& LookingAt();                    // the page opens with this one

	// Round six, for UGloamCompanyKeeper: one limit for a floor, one voice, one way to show that trust has moved.
	float& FloorSpent() { return Spent; }
	void Celebrate(EGloamCompanion Who, int32 OpenBefore, bool bGiftBefore, float Moved);
	bool Tell(EGloamCompanion Who, const FText& Line, bool bNow);        // false: nothing was said
	bool IsTalking() const { return TalkRest > 0.f; }
	void Vacate(EGloamCompanion Who);                       // it has left its place at the Mooring

	// For the console and the tours.
	bool MeetNow(EGloamCompanion Who);                      // stands beside the hero and waits to be spoken to
	bool TalkNow();                                         // speaks to whoever waits
	bool Give(EGloamCompanionLikes What);                   // as if it had just happened
	void SpeakNow(EGloamCompanionTalk When);
	bool StartFight(int32 Count, EGloamFoeKind Kind);
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	struct FTold
	{
		FGloamDeed Deed;
		int32 Standing = 0;                                 // elites that were left, for a floor that ends
	};

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void Judge(const FTold& Told);
	void Like(EGloamCompanionLikes What);
	bool Speak(EGloamCompanionTalk When, bool bNow);        // false: nothing was said
	void Arrive();
	void SettleHarbour(bool bJustNow);
	void PlaceOne(EGloamCompanion Who);
	void RefreshVerbs();
	void PlanMeeting();
	AGloamCompanion* Wait(EGloamCompanion Who, const FVector& At);
	void OnTalk(AGloamUsable* Thing, AGloamWizard* Wizard, EGloamCompanion Who);
	void OnHome(AGloamUsable* Thing, AGloamWizard* Wizard, EGloamCompanion Who);
	void OnStage(EGloamPlace Place, int32 Stage);
	void OnDown(AGloamCompanion& Friend, bool bDown);
	AGloamCompanion* BringAlong(EGloamCompanion Who);
	void Watch(AGloamCompanion* Friend);
	void TickLikes(float DeltaTime, const AGloamWizard& Me);
	void TickGift(float DeltaTime, AGloamWizard& Me);
	void TickFight(float DeltaTime);
	UGloamHero* Hero() const;
	AGloamGameMode* Mode() const;
	EGloamCompanion Beside() const;                         // who is with the hero now, a guest too

	FDelegateHandle Hearing;
	TArray<FTold> Waiting;                                  // a deed is judged in the next tick: it may be told from within a change of the hero
	TMap<EGloamCompanion, TWeakObjectPtr<AGloamCompanion>> Bodies;        // who stands at the Mooring
	TMap<EGloamCompanion, TWeakObjectPtr<AGloamUsable>> Talks;
	TWeakObjectPtr<AGloamCompanion> Waits;                  // on a floor
	TWeakObjectPtr<AGloamUsable> WaitsTalk;

	bool bArrives = false;
	bool bAside = false;
	float TalkRest = 0.f;
	int32 LastLine = INDEX_NONE;
	float FirstLine = 0.f;                                  // until the first word on a floor
	float QuietFor = 0.f;
	bool bLowSaid = false;

	// This floor.
	float Spent = 0.f;                                      // liking, both ways
	uint8 Judged[32] = {};                                  // by EGloamCompanionLikes
	int32 Tonics = 0;
	int32 Dodges = 0;
	int32 Smashed = 0;
	int32 Felled = 0;
	int32 Streak = 0;
	float StreakLeft = 0.f;
	int32 Priests = 0;
	bool bHarmed = false;
	float StoodFor = 0.f;
	bool bLeftDown = false;
	int32 SeenSinged = 0;
	int32 SeenJolted = 0;
	float PriestDelay = -1.f;                               // Corvin steps out of the smoke
	FVector PriestAt = FVector::ZeroVector;

	float GiftClock = 0.f;

	// The test fight.
	TArray<TPair<TWeakObjectPtr<AGloamFoe>, float>> Trial;
	float TrialFor = -1.f;
	double TrialHealth = 0.0;
	double TrialBefore = 0.0;
};
