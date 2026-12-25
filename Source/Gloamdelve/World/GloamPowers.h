// Three powers at war, 6-D1. On one normal floor in four, from the sixth on, two of them fight each other when the hero arrives. He
// may help one, wait, or strike both. And people of a power that knows him let him pass.
//
// The rules, the musters and all numbers are in Foes/GloamPowerRules (no engine in it; Core/Powers plays the wars). How the powers
// think of the hero is in Rules/GloamStanding. This part knows actors: who stands on which side, whom each of them goes for, what
// the hero had to do with it, and what comes of it. Behind Gloam.Trial.Powers; with that off nobody has a side.
#pragma once

#include "GloamTypes.h"
#include "Foes/GloamDuty.h"
#include "Foes/GloamPowerRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamPowers.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
struct FGloamDeed;
namespace GloamFloorCodec { class FRow; class FReader; class FWriter; }

UCLASS()
class UGloamPowers : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	using EPower = GloamPowerRules::EPower;

	static UGloamPowers* Get(const UObject* WorldContext);
	static bool IsOn();                                         // Gloam.Trial.Powers
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- What the game mode calls.
	static void Begin(const AGloamGameMode& Mode);              // before the first foe is planned
	// Two musters in neighbouring rooms when this floor has a war. Takes the rooms out of Homes and returns what they cost.
	static float Plan(AGloamGameMode& Mode, float Budget, TArray<TArray<FIntPoint>>& Homes, TArray<FGloamFoeSpawn>& Waiting);
	static void Join(AGloamFoe& Foe);                           // from SpawnAs. Ignores whoever belongs to no power
	static void LeaveFloor(const UObject* WorldContext);        // from ClearFloor
	static void NameTrader(const AGloamGameMode& Mode, TArray<FGloamTraderOffer>& Offers);      // from RollOffers: whose barge it is

	// ---- A floor that is kept (World/GloamFloorHand): who fights for whom stands with each foe, the war itself in a list of its own.
	static void KeepFoe(const AGloamFoe& Foe, GloamFloorCodec::FWriter& Out);
	static void RaiseFoe(AGloamFoe& Foe, const GloamFloorCodec::FRow& Row);    // after its health and its harm are what they were
	void KeepWar(GloamFloorCodec::FWriter& Out) const;
	void RaiseWar(const GloamFloorCodec::FReader& In);
	uint32 MarkWar() const;

	// ---- What foes and blows ask. Cheap: whoever has no duty is answered by one comparison.
	static bool IsOwnActor(const AActor* Who);                  // a foe with business of its own: his blows are none at the hero
	static bool HasPapers(const FGloamHeroSave& Hero, EPower Power);           // somebody at home has made him one of theirs for this descent
	static float WarShare(const AGloamFoe& By);                 // what a blow between two powers is worth; 0: nobody has said
	static void WasStruck(AGloamCreature& Victim, AActor* Causer);
	static void Raised(const AGloamFoe& By, AGloamFoe& Back);   // a singer has called one of his own back: it fights where he fights

	// ---- For the HUD.
	struct FShown
	{
		EPower Side[2] = { EPower::Count, EPower::Count };
		float Health[2] = { 0.f, 0.f };                         // share of what they came with
		int32 Up[2] = { 0, 0 };
		float Age = 0.f;                                        // seconds since it began
		float Near = 0.f;                                       // 0..1, how much the hero has to do with it
	};
	bool ShowWar(FShown& Out) const;                            // false: no war, or far away
	EPower TraderOf() const { return Trader; }

	// ---- For tests, the console and later parts.
	bool IsWar() const { return Phase == EPhase::Fight; }
	bool ForceWar(EPower A, EPower B);                          // beside the hero, at once
	void ForceOnNextFloor() { bForced = true; }
	FString Report() const;
	TMulticastDelegate<void(EPower /*Helped*/, EPower /*Other*/)> OnHelped;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	enum class EPhase : uint8 { None, Waiting, Fight, Over };

	struct FFighter
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		int32 Side = 0;
		float Health = 0.f;                                     // that it came with
		float ByHero = 0.f;                                     // harm taken from him and his so far
		float Seen = 0.f;                                       // what its count of harm stood at, with what nobody dealt
		float Look = 0.f;                                       // until it looks for somebody else
		float Calm = 0.f;                                       // Angry: seconds since the hero last struck it
		bool bUp = true;
		bool bRaised = false;                                   // brought nothing along that could count
		FVector LastAt = FVector::ZeroVector;
		float Idle = 0.f;
	};
	struct FGuest                                               // somebody who lets the hero pass
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		EPower Power = EPower::Count;
		bool bPassed = false;
		bool bThankful = false;                                 // of a war: striking them costs no more than striking anybody
	};

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void HandleFallen(AGloamCreature* Who, AActor* Causer);
	void Enlist(AGloamFoe& Foe, int32 Side, bool bRaised);
	void BeginWar(AGloamGameMode& Mode);
	void TickWar(AGloamGameMode& Mode, const AGloamWizard& Hero, float DeltaTime);
	void EndWar(AGloamGameMode& Mode);
	void PickAim(int32 Index);
	void TickPeace(const AGloamGameMode& Mode, const AGloamWizard& Hero);
	void EndPeace(AGloamFoe& First, bool bByBlow);
	void PayPeace(const AGloamGameMode& Mode);
	void SetDuty(AGloamFoe& Foe, EGloamDuty Duty) const;
	void KeepAway(AGloamFoe& Foe, bool bAsUsual) const;
	FFighter* Find(const AActor* Who);

	GloamPowerRules::FWar War;
	EPhase Phase = EPhase::None;
	TArray<FFighter> Fighters;
	TArray<FGuest> Guests;
	FVector Heart[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector Middle = FVector::ZeroVector;
	EPower Trader = EPower::Count;
	bool bTraderTold = false;
	bool bPapersTold = false;
	bool bForced = false;
	float Clock = 0.f;                                          // since the floor was ready
	float WarClock = 0.f;                                       // since the first of them moved
	float Owed = 0.f;
	float WorstIdle = 0.f;
	FString Idler;                                 // who that was, for the log
	FDelegateHandle Listening;
	FString Last;                                               // how the last war went, for the console
};
