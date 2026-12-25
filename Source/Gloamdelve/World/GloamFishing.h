// Fishing below and at the dock (5-G6). A still pool on one floor in four that has water: press A, push the left stick towards the place
// and let it go, feel the bite in the hands, hold RT to pull and let go when the line hums. What bites is in Rules/GloamFish.
//
// While the hero fishes his own buttons rest (AGloamWizard::SetInputEnabled); this file reads the pad itself. He gets them back at
// once when somebody comes, when he is hurt, when he has had enough, and when the floor goes. The part of the floor is in the .cpp.
#pragma once

#include "Rules/GloamFish.h"
#include "World/GloamFloorExtras.h"
#include "GloamFishing.generated.h"

class AGloamController;

namespace GloamFishing
{
	// What the hero should do now, while he fishes. At the harbour the game mode asks for it, below the part of the floor does.
	FText Line(const UObject* WorldContext);

	// A held fish as bait for the animals of the floor. Empty when that is possible here, else why not.
	FText WhyNoBait(const UObject* WorldContext, FName Fish);
	bool LayBait(const UObject* WorldContext, FName Fish);

	void HandInLeaf();                                          // of the travel book, Ui/GloamFishPage.cpp
}

UCLASS(NotPlaceable, Transient)
class AGloamFishingHole : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	// Middle: of the water. Shore: where the hero stands; at a pool he may stand anywhere round it.
	static AGloamFishingHole* Arrive(AGloamGameMode& InMode, const FVector& InMiddle, const FVector& InShore, bool bInHarbour);
	static AGloamFishingHole* Find(const UObject* WorldContext);

	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	void SetDone(int32 Catches);                                // what a kept floor knows
	int32 GetDone() const { return Done; }
	int32 NumLeft() const;
	bool IsFishing() const { return State != EState::Idle; }
	FVector GetShore() const { return Shore; }
	FVector GetMiddle() const { return Middle; }
	const FText& GetWords() const { return Words; }
	float GetBar() const;
	GloamFish::FPlace GetPlace() const;

	void Begin(AGloamWizard* Wizard);
	void GiveUp() { Stop(FText()); }
	void SetOdd(GloamFish::EOdd What) { NextOdd = What; }       // the console: the next catch is this
	static bool& PlaysAlone();                                  // the console: nobody needs to hold the pad

private:
	enum class EState : uint8 { Idle, Aim, Wait, Bite, Reel, Show, Leave };
	struct FHands
	{
		FVector2D Stick = FVector2D::ZeroVector;                // on the floor plane, 0..1 long
		bool bCast = false;                                     // just pressed
		bool bPull = false;                                     // held
		bool bPullNow = false;                                  // just pressed
		bool bLeave = false;
		bool bAny = false;
	};

	void Build();
	void OnUsed(AGloamUsable* Thing, AGloamWizard* Wizard);
	FHands ReadHands(const AGloamController& Pad) const;
	FHands PlayAlone() const;
	void Go(EState Next);
	void Stop(const FText& Why);
	void GiveBack();                                            // the buttons
	void RefreshHandle();

	void TickAim(const FHands& Hands, float DeltaTime);
	void TickWait(const FHands& Hands, float DeltaTime);
	void TickReel(const FHands& Hands, float DeltaTime);
	void TickShow(float DeltaTime);
	void TickRod(float DeltaTime);
	void TickEel(float DeltaTime);
	void TickQuiet(float DeltaTime);                            // bubbles where something moves

	void ThrowOut();
	void Lost(const FText& Why, EGloamCue Sound);
	void Landed();
	void GiveFish();
	void GiveOdd();
	FVector OnWater(const FVector2D& Share) const;              // -1..1 of the pool
	void Shake(float Strength, float Seconds) const;

	FVector Middle = FVector::ZeroVector;
	FVector Shore = FVector::ZeroVector;
	float Wide = 105.f;                                         // cm from the middle that a cast reaches
	bool bHarbour = false;
	int32 Done = 0;

	EState State = EState::Idle;
	TWeakObjectPtr<AGloamWizard> Fisher;
	TWeakObjectPtr<AGloamUsable> Handle;
	GloamFish::FCatch Catch;
	GloamFish::FLine Cord;
	GloamFish::EOdd NextOdd = GloamFish::EOdd::None;
	FText Words;
	FVector2D Mark = FVector2D::ZeroVector;                     // where the cast goes, or went
	FVector2D Pushed = FVector2D::ZeroVector;                   // where the stick was held last
	float HeldFor = 0.f;
	float Clock = 0.f;                                          // seconds in this state
	float BiteAt = 0.f;
	float Beat = 0.f;                                           // to the next hum
	float QuietBeat = 0.f;
	float Checked = 0.f;
	float EelIn = 0.f;
	FVector EelAt = FVector::ZeroVector;
	float LastHealth = 0.f;
	int32 NibblesDone = 0;
	int32 Losses = 0;                                           // of this very fish: it grows tired
	float Dip = 0.f;                                            // of the float, 0..1
	bool bLetGo = true;                                         // whatever is held now was meant for something else
	bool bStill = false;                                        // the stick that walked him here has come to rest since

	UPROPERTY() TObjectPtr<USceneComponent> FloatSeat;
	UPROPERTY() TObjectPtr<USceneComponent> RodSeat;
	UPROPERTY() TObjectPtr<USceneComponent> TipSeat;
	UPROPERTY() TObjectPtr<USceneComponent> CordSeat;           // the line one sees
	UPROPERTY() TObjectPtr<USceneComponent> CaughtSeat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> CaughtBody;
	UPROPERTY() TObjectPtr<USceneComponent> PrizeSeat;          // something odd
	UPROPERTY() TObjectPtr<UPointLightComponent> Glow;
};

// The wall beside the museum: one of each kind that any hero of this harbour brought home. It stands once the museum has its first stage.
UCLASS(NotPlaceable, Transient)
class AGloamFishWall : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static void Arrive(AGloamGameMode& InMode);
	virtual void Tick(float DeltaTime) override;

private:
	void Build();
	void Refresh();
	void OnUsed(AGloamUsable* Thing, AGloamWizard* Wizard);

	TWeakObjectPtr<AGloamUsable> Handle;
	TArray<FName> Hung;
	float Checked = 0.f;
	int32 Waiting = -1;
	bool bBuilt = false;
};

// A fish on the ground, for as long as it smells.
UCLASS(NotPlaceable, Transient)
class AGloamBait : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static void Arrive(AGloamGameMode& InMode, const FVector& InAt, const GloamFish::FKind& Kind);
	virtual void Tick(float DeltaTime) override;

private:
	FVector Place = FVector::ZeroVector;
	float Left = 0.f;
	float Beat = 0.f;
};
