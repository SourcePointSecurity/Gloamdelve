// Animals that live on a floor for themselves: they hunt, flee, graze, sleep and defend their nests, whether the hero looks or not.
// How they live is written in Foes/GloamWildRules (no engine in it; Core/Wild tests it). This part knows actors: it lays the ground
// for the rules, gives those near the hero their bodies to move with, and moves those far away as dots.
// A TRIAL behind Gloam.Trial.Wild; with that off all animals wait for the hero as before.
//
// An animal is "living" as long as the hero is none of its business. While it lives it does him no harm, shows no marks, takes no
// attack token and counts as no danger. When he comes too near or strikes, it stops living for itself and is a foe like all others
// until it has lost him.
#pragma once

#include "GloamFoe.h"
#include "Foes/GloamSides.h"
#include "Foes/GloamWildRules.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamWild.generated.h"

class AGloamGameMode;
class AGloamWildSigns;
struct FGloamFloorInfo;

enum class EGloamWildCall : uint8 { NotMine, Walk, Fight };     // Fight: the brain goes on by itself, against TargetOf

UCLASS()
class UGloamWild : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static constexpr int32 FirstFloor = 2;                      // the first floor teaches other things
	static constexpr float Near = 2500.f;                       // from here on it has a moving body; the camera sees 1900
	static constexpr float NoLongerNear = 3000.f;
	static constexpr float Always = 1300.f;                     // this near it gets one even when there are many
	static constexpr int32 MostBodies = 24;
	static constexpr int32 KeepsFree = 12;                      // of AGloamFoe::MostAwake, for foes that are after the hero
	static constexpr float BudgetShare = 0.24f;                 // of a floor's foes

	static UGloamWild* Get(const UObject* WorldContext);
	static bool IsOn();                                         // Gloam.Trial.Wild
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	// ---- What the game mode calls.
	// Two or three kinds that have something to do with each other, with their nests in neighbouring rooms. Takes their rooms out of
	// Homes and returns what they cost. Has its own dice, so that all others fall as before.
	static float Plan(AGloamGameMode& Mode, float Budget, TArray<TArray<FIntPoint>>& Homes, TArray<FGloamFoeSpawn>& Waiting);
	static void Join(AGloamFoe& Foe);                           // from SpawnAs. Ignores whoever is not of the wild
	static bool WillLive(const AGloamGameMode& Mode, const FGloamFoeSpawn& Spawn);         // Join will take it: nobody else gives it something to do
	static void LeaveFloor(const UObject* WorldContext);        // from ClearFloor

	// ---- What foes and brains ask. All of these are cheap: a foe that is not of the wild is answered by one comparison.
	static bool IsOfTheWild(const AGloamFoe& Foe) { return Foe.WildPlace >= 0; }
	static bool IsLiving(const AGloamFoe& Foe) { return Foe.bLiving; }
	static bool IsLivingActor(const AActor* Who);              // the same for a causer: his blow is no business of the hero's guard
	static EGloamWildCall Ask(const AGloamFoe& Foe, FGloamProwl& Out);
	static AActor* TargetOf(const AGloamFoe& Foe);              // for TargetActor, only while it lives; may be null
	static EGloamRegard RegardOf(const AGloamFoe& One, const AGloamFoe& Other);
	static void BlowBegan(const AGloamFoe& Foe);
	static void WasStruck(AGloamCreature& Victim, AActor* Causer);

	// ---- For others.
	static void Scare(const UObject* WorldContext, const FVector& At, float Radius);       // a bang, a blaze, volt in the water
	// A fish laid down for them (5-G6): meat, and a draw for all that love these things. How many have reason to come; 0: nothing was laid.
	static int32 Bait(const UObject* WorldContext, const FVector& At, uint32 Draws, float Meals);
	void SetWatch(GloamWildRules::EWatch Which) { bWatchGiven = true; Field.Watch = Which; }     // 5-F2; until then they follow a clock of their own
	void SetStorm(bool bOn) { Field.bStorm = bOn; }             // 5-F3: owls and moths stay at home
	const GloamWildRules::FField& Life() const { return Field; }
	int32 NumLiving() const;
	FVector ToWorld(double X, double Y) const { return FVector(Corner.X + X, Corner.Y + Y, 0.0); }
	// 5-A1, a floor that is kept: eight bytes for each animal. 0 for a foe that is none.
	static uint64 Keep(const AGloamFoe& Foe);
	static void Restore(AGloamFoe& Foe, uint64 Kept, const FVector& Nest);           // after it has been spawned again and has joined
	static FVector NestOf(const AGloamFoe& Foe);
	static void AfterHero(AGloamFoe& Foe);                      // it had been after him, and so had its kin
	// Of the whole floor: what lies beside the nests (X, Y, and what it is as a number), and the signs that were read, one bit each.
	static TArray<FVector> KeepLures(const UObject* WorldContext);
	static void RestoreLures(const UObject* WorldContext, const TArray<FVector>& Kept);           // before the first animal
	static uint64 KeepSigns(const UObject* WorldContext);
	static void RestoreSigns(const UObject* WorldContext, uint64 Kept);

	static bool SortOf(EGloamFoeKind Kind, GloamWildRules::ESort& Out);
	static EGloamFoeKind KindOf(GloamWildRules::ESort Sort);

	void BeginBrawl(int32 CountA, EGloamFoeKind A, int32 CountB, EGloamFoeKind B, float Seconds);     // the test of groundwork P5
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FBody
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		int32 Aim = INDEX_NONE;                                 // whom the body fights just now
		FVector LastAt = FVector::ZeroVector;
		float Idle = 0.f;                                       // for the brawl: seconds without a step or a blow
	};
	struct FLure { GloamWildRules::EDraw What = GloamWildRules::EDraw::Dark; FVector At = FVector::ZeroVector; };
	struct FBack { EGloamFoeKind Kind = EGloamFoeKind::Siltling; FVector At = FVector::ZeroVector; float In = 0.f; };
	struct FBrawl
	{
		bool bOn = false;
		float Lead = 0.f;                                       // the frame time before it begins
		float Left = 0.f;
		int32 CountA = 0, CountB = 0;
		EGloamFoeKind A = EGloamFoeKind::KelpHound, B = EGloamFoeKind::RustBoar;
		float WorstIdle = 0.f;
		int32 Felled = 0;
		double Before = 0.0, During = 0.0;
		int32 FramesBefore = 0, FramesDuring = 0;
		TArray<FBack> Back;
	};

	static bool Fits(const AGloamGameMode& Mode);              // animals may live on this floor
	void LayGround(const AGloamGameMode& Mode);
	void LaySpots(const AGloamGameMode& Mode);
	void Settle(AGloamGameMode& Mode);                          // the floor is ready: signs
	void Gather(const AGloamWizard* Hero);                      // from the bodies to the rules
	void Spread(AGloamGameMode& Mode, const AGloamWizard* Hero);        // and back
	void HearNews(AGloamGameMode& Mode, const AGloamWizard* Hero);
	void Embody(AGloamGameMode& Mode, int32 Index);
	void PutDown(int32 Index);
	void MoveDot(AGloamGameMode& Mode, int32 Index);
	void PickAim(int32 Index);
	void TickBrawl(AGloamGameMode& Mode, const AGloamWizard* Hero, float DeltaTime);
	void BeginLiving(int32 Index, bool bLives);
	void HandleFallen(AGloamCreature* Who, AActor* Causer);
	int32 PlaceOf(const AActor* Who) const;

	GloamWildRules::FField Field;
	FBody Bodies[GloamWildRules::MostAnimals];
	TArray<FLure> Lures;
	TWeakObjectPtr<AGloamWildSigns> Signs;
	uint64 SignsRead = 0;                                       // of a kept floor, until they are laid
	FVector2D Corner = FVector2D::ZeroVector;                   // of the grid, in the world
	bool bLaid = false;
	bool bSettled = false;
	bool bWatchGiven = false;
	int32 Awaited = INDEX_NONE;                                 // the place a young one is born into
	int32 Ticks = 0;
	float Owed = 0.f;
	float WatchClock = 0.f;
	double WorstStep = 0.0;                                     // milliseconds
	double SumSteps = 0.0;
	int32 NumSteps = 0;
	FBrawl Brawl;
};
