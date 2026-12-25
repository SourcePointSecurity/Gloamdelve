// Fills the field book and counts the goals while the game runs. Hears the deeds (Rules/GloamDeeds.h), looks around ten times a
// second, and writes once a second, so that a crowd that falls in one blow is one change of the harbour and of the hero.
// The rules are in Rules/GloamFieldBook. A lent hero (the daily floor) writes nothing here.
//
// Namespace GloamBook is what other parts call, one line each: the bonuses of full pages, and the few things that goals want to
// know and no deed tells.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamFieldBook.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamBookWatch.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamUsable;
class AGloamWizard;
class UGloamHero;
struct FGloamDeed;
struct FGloamWork;
enum class EGloamHazard : uint8;
enum class EGloamWork : uint8;

namespace GloamBook
{
	// ---- What full pages give. 1 and 0 without a book.
	float DamageTo(const UObject* WorldContext, EGloamFoeKind Kind);         // factor; from AGloamFoe::FilterHit
	float WarnsLonger(const UObject* WorldContext, EGloamFoeKind Kind);      // seconds; from AGloamBrain::BeginMove
	float PlaceStrength(const UObject* WorldContext, FName Id);              // factor
	float PlaceStrength(const UObject* WorldContext, EGloamWork Kind);
	float PlaceStrength(const UObject* WorldContext, EGloamHazard Kind);
	FName PlaceOf(EGloamWork Kind);                                          // None for what has no page
	FName PlaceOf(EGloamHazard Kind);

	// ---- What no deed tells.
	void SkillBegan(const UObject* WorldContext, EGloamSpell Spell);
	void Struck(const UObject* WorldContext, const AGloamCreature* Victim, EGloamSpell By, uint64 Blow, const FVector& Middle);     // after the harm
	void Carried(const UObject* WorldContext, int32 Foes);                   // a charge has ended in a wall with so many in front of it
	void ShieldTook(const UObject* WorldContext);                            // one blow
	void BellRang(const UObject* WorldContext, int32 Times);                 // the same bell
	void HoundTook(const UObject* WorldContext);                             // one blow
	void Nailed(const UObject* WorldContext, const FVector& At, const FVector& Way, float HoldSeconds);
	void Wound(const AActor& Machine);
	void HazardStruck(const UObject* WorldContext, EGloamHazard Kind, int32 Foes);
	void Flush(const UObject* WorldContext);                                 // before the hero or the floor goes
}

// What the book and the daily floor need of the game mode's inside, and nothing else. A friend of AGloamGameMode.
struct FGloamBookHand
{
	static AGloamUsable* Place(AGloamGameMode& Mode, const FVector& At);     // somebody without a body to talk to
	static bool FindFree(const AGloamGameMode& Mode, const FVector& Wanted, float Margin, FVector& Out);
	static void Stand(AGloamGameMode& Mode, const FVector& At, float Radius);          // something stands there from now on
	static void Near(AGloamGameMode& Mode, const FVector& At, TArray<FName, TInlineAllocator<8>>& Out);       // places within sight

	// ---- World/GloamDailyDive.cpp
	static bool IsIdle(const AGloamGameMode& Mode);                          // no floor is loading
	static void BeginFloors(AGloamGameMode& Mode, int32 Floor, EGloamBiome Region);
	static void EndFloors(AGloamGameMode& Mode, int32 HomeFloor, bool bLoad);
	static void NoDeathPage(AGloamGameMode& Mode);
	static void DropTonic(AGloamGameMode& Mode, const FVector& At);
	static bool IsFree(const AGloamGameMode& Mode, const FVector& At, float Margin);
	static bool IsHatchOpen(const AGloamGameMode& Mode);
	static void MakeLeaders(AGloamGameMode& Mode, FRandomStream& Rng);
	static bool BeastFor(AGloamGameMode& Mode, FRandomStream& Rng, FGloamFoeSpawn& Out);
	static void AddBarrels(AGloamGameMode& Mode, FRandomStream& Rng, TArray<FGloamWork>& Works);
};

UCLASS()
class UGloamBookWatch : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamBookWatch* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void NotePage(FName Id, int32 Count, int32 Second = 0);                  // written within a second
	void AddGoal(FName Goal, int32 By = 1);
	void ReachGoal(FName Goal, int32 Value);                                 // the best so far, for goals that ask for a long time or a high number
	void Flush();
	void Dye();                                                              // paints the hero's clothes in the dye that is worn

	void SkillBegan(EGloamSpell Spell);
	void Struck(const AGloamCreature& Victim, EGloamSpell By, uint64 Blow, const FVector& Middle);
	void Nailed(const FVector& At, const FVector& Way, float HoldSeconds);
	void Wound(const AActor& Machine);
	void ShieldTook();

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	struct FTouch
	{
		TWeakObjectPtr<const AGloamCreature> Whom;
		EGloamSpell By = EGloamSpell::None;
		double When = -100.0;
	};
	struct FNail
	{
		FVector At = FVector::ZeroVector;
		FVector Way = FVector::ForwardVector;
		double Until = -1.0;
	};
	struct FWinds
	{
		TWeakObjectPtr<const AActor> Machine;
		int32 Times = 0;
		double Last = -100.0;
	};
	// One fight: from the first foe that is awake until none has been for a moment.
	struct FFight
	{
		bool bOn = false;
		float Quiet = 0.f;
		int32 Felled = 0;
		double Nearest = 1.0e6;
		bool bOwnShot = false;
	};

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void FoeFell(const FGloamDeed& Deed);
	void Look(float Seconds);                                                // ten times a second
	void EndFight();
	void NewHero(UGloamHero& Hero);
	void Say(const FText& Line, const FLinearColor& Colour);
	void SayDone(const TArray<FName>& Done);
	UGloamHero* OwnHero() const;                                             // null without one and while a hero is lent

	FDelegateHandle Ear;
	TWeakObjectPtr<UGloamHero> Known;
	TMap<FName, FIntPoint> PagesDue;
	TMap<FName, int32> GoalsDue;
	TMap<FName, int32> GoalsReached;
	TArray<TPair<FText, FLinearColor>> Lines;                                // waiting to be shown
	TSet<FName> Seen;                                                        // pages that are open already
	TSet<int32> BrokenPacks;                                                 // groups that have lost somebody before their leader
	float LineRest = 0.f;
	float FlushRest = 0.f;
	float LookRest = 0.f;
	float SeeRest = 0.f;
	float StateRest = 0.f;

	// Goals.
	TArray<FTouch> Touches;                                                  // the last sixteen, in a ring
	int32 NextTouch = 0;
	TArray<TWeakObjectPtr<const AGloamCreature>> InBlow;                     // whom the blow of this moment has struck
	uint64 BlowNow = 0;
	FNail Nails[4];
	FWinds Winds[12];
	double SkillAt[static_cast<int32>(EGloamSpell::Count)] = {};
	FFight Fight;
	FVector HeldAt = FVector::ZeroVector;
	float HeldFor = 0.f;
	float FlowFor = 0.f;
	int32 LastLights = 0;
	double LastLightAt = -100.0;
	bool bWoke = false;                                                      // somebody on this floor has seen the hero
	int32 FloorFoes = 0;
	int32 FloorNow = 0;
	bool bTouchedLate = false;                                               // struck in the last third of the boss
	TWeakObjectPtr<AActor> Dyed;                                             // whose clothes, and in which dye
	int32 DyeShown = 0;
};
