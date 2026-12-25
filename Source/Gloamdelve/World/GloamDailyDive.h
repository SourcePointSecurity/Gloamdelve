// Plays Today's Dive: lends the hero, forces the day's region, omen and twist on the floors, keeps the clock and counts, and
// brings the own hero back to the harbour with the result. The rules and the points: Rules/GloamDaily.h.
//
// The own hero lies written on the disk while the lent one plays (UGloamGameInstance::LendHero), so whatever happens in between,
// leaving, quitting or a crash, costs a dive and nothing else.
//
// The static functions are the hooks: one line each in the place where it matters, and they do nothing outside a dive.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamDaily.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GloamDailyDive.generated.h"

class AGloamFoe;
class AGloamGameMode;
struct FGloamBreakSpot;
struct FGloamDeed;
struct FGloamWork;

UCLASS()
class UGloamDailyDive : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGloamDailyDive* Get(const UObject* WorldContext);

	bool Begin(int32 Date, FString& OutWhyNot);                              // from the harbour only
	bool IsOn() const { return bOn; }
	const GloamDaily::FPlan& ThisPlan() const { return Now; }
	const GloamDaily::FRun& Tally() const { return Count; }
	FString HudLine() const;                                                 // "Today's Dive 3:41", or what is left on a day with a limit
	bool IsLate() const;

	void Step(float DeltaTime);                                              // both from UGloamBookWatch, in play only
	void Heard(const FGloamDeed& Deed);
	void Finish() { End(true); }                                             // for the console

	// The dive that has just ended, until the page has shown it.
	struct FResult
	{
		bool bFresh = false;
		bool bBest = false;
		bool bTimeUp = false;
		GloamDaily::FPlan Plan;
		GloamDaily::FRun Run;
		GloamDaily::FPoints Points;
	};
	const FResult& Result() const { return Last; }
	void ResultSeen() { Last.bFresh = false; }

	// ---- Hooks.
	static bool Has(const UObject* WorldContext, EGloamTwist Twist);
	static bool AtHatch(const UObject* WorldContext);                        // true: that was the last floor, and the dive is over
	static bool Leaving(const UObject* WorldContext);                        // true: somebody goes home, which ends it as well
	static void BlowTaken(const UObject* WorldContext);
	static float ReactionScale(const UObject* WorldContext);
	static int32 TonicLimit(const UObject* WorldContext);                    // -1: as always
	static void Mark(AGloamGameMode& Mode, FGloamFloorInfo& Info);           // the omens of the day
	static void ShapeFoes(AGloamGameMode& Mode);                             // after they are queued
	static TArray<FGloamWork> Works(AGloamGameMode& Mode, const TArray<FGloamWork>& Plan);
	static TArray<FGloamBreakSpot> Breaks(AGloamGameMode& Mode, const TArray<FGloamBreakSpot>& Plan);
	static void ThingBroke(AGloamGameMode& Mode, const FVector& At);
	static void AddMarks(const UObject* WorldContext, TArray<FVector>& Out);

private:
	struct FBeast
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		FVector At = FVector::ZeroVector;
		bool bPaid = false;
	};

	void End(bool bReached, bool bTimeUp = false);
	void Forget();
	void PlaceBeasts(AGloamGameMode& Mode);
	FRandomStream Dice(const FGloamFloorInfo& Info, uint32 Salt) const;

	bool bOn = false;
	bool bTonicDrunk = false;
	bool bTold = false;                                                      // the hint about the time
	float EndIn = -1.f;                                                      // seconds after a fall
	float OpenIn = -1.f;                                                     // seconds until the page shows the result
	float GlowRest = 0.f;
	GloamDaily::FPlan Now;
	GloamDaily::FRun Count;
	TArray<FBeast> Beasts;
	FResult Last;
};
