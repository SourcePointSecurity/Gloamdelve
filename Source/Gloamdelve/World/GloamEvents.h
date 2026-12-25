// The one event a floor may have: its objects, its rules and its rewards. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GloamLayout.h"
#include "UObject/Object.h"
#include "GloamEvents.generated.h"

class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;

enum class EGloamEventState : uint8 { Idle, Running, Won, Lost };

UCLASS(Transient)
class UGloamFloorEvent : public UObject
{
	GENERATED_BODY()

public:
	void Begin(AGloamGameMode* InMode, EGloamEvent InKind, const FGloamLayout& Layout);   // places the objects
	void Tick(float DeltaTime);
	void Stop();                                            // the floor is being cleared or the hero fell
	void FoeFell(AGloamFoe* Foe);
	bool HasNest(FVector& OutAt) const;                     // a beast nest that still stands
	void HitNest();
	void GetMarks(TArray<FVector>& OutAt) const;            // for the map: what the event wants to be found

	EGloamEvent GetKind() const { return Kind; }
	EGloamEventState GetState() const { return State; }
	FText GetObjective() const;                             // empty when there is nothing to say
	float GetProgress() const;                              // negative without a bar

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	void OnUsed(AGloamUsable* Thing, AGloamWizard* Wizard);
	void WindClock(AGloamUsable* Thing);
	void SendWave();
	void BreakSeal(AGloamUsable* Cabinet);
	void LightLamp(AGloamUsable* Lamp);
	void DrinkFont(AGloamUsable* Font);
	void WakeNest();
	void TickNest();
	void PlotLantern(const FGloamLayout& Layout);
	void TickLantern(float DeltaTime);
	void TickIdle();
	void OpenVault(AGloamUsable* Lever);
	// Version three, from the sixth floor on.
	void HangChoir(const FGloamLayout& Layout);
	void RingChoir(AGloamUsable* Bell);
	void TickChoir(float DeltaTime);
	void LoadCart(AGloamUsable* Cart);
	void TickCart(float DeltaTime);
	void LookIn(AGloamUsable* Mirror);
	void CopyMark(AGloamUsable* Mark);
	void Win(const FText& Line);
	void Lose(const FText& Line);

	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<AGloamUsable>> Things;
	EGloamEvent Kind = EGloamEvent::None;
	EGloamEventState State = EGloamEventState::Idle;
	float Clock = 0.f;                                      // seconds since it started
	float NextWave = 0.f;
	float AwayFor = 0.f;
	bool bWarnedAway = false;
	int32 LampsLit = 0;
	TArray<TWeakObjectPtr<AGloamFoe>> Guards;               // the two elites of the cabinet
	int32 GuardsDown = 0;
	int32 NestLeft = 9;                                     // blows it still takes
	float NestRest = 0.f;                                   // one swing counts once
	TArray<FVector> Path;                                   // the stray lantern's way to its chest
	int32 PathAt = 0;
	int32 LanternTrail = 0;
	TArray<float> Voices;                                   // seconds each bell of the choir still sounds
	int32 WavesSent = 0;
	float CartHealth = 1.f;                                 // share that is left
	float CartHurtShown = 0.f;
	int32 MarksFound = 0;
	TWeakObjectPtr<AGloamFoe> Other;                        // the hero from the mirror
	bool bOtherMade = false;
	FVector VaultDoor = FVector::ZeroVector;
	bool bKeeperMade = false;
	bool bGreeted = false;
};
