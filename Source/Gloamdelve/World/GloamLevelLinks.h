// The ways between the levels of a floor as things in the world, and whoever looks after them: takes the hero across, lets foes come
// after, sends to sleep what was left behind, and tells the map which level it shows. See GloamLevels.h for the plan itself.
// There is nothing here on a flat floor. Private to the world package.
#pragma once

#include "GloamLevels.h"
#include "GameFramework/Actor.h"
#include "GloamLevelLinks.generated.h"

class AGloamFoe;
class AGloamGameMode;
class AGloamLevelsKeeper;
class AGloamUsable;
class AGloamWizard;
class USceneComponent;
class USpotLightComponent;

// One stair, ladder, hole or lift: what stands at its two ends.
UCLASS(NotPlaceable, Transient)
class AGloamLevelLink : public AActor
{
	GENERATED_BODY()

public:
	AGloamLevelLink();
	virtual void Tick(float DeltaTime) override;

	void Fill(AGloamLevelsKeeper* InKeeper, AGloamGameMode* InMode, int32 InIndex, const FGloamLevelLink& InPlan);
	const FGloamLevelLink& GetPlan() const { return Plan; }

	FVector MouthAt(bool bTop) const;           // middle of the cell, on the floor
	FVector StandAt(bool bTop) const;           // where one arrives: a step into the room
	FRotator FaceAt(bool bTop, const FRotator& Else) const;     // looking into the room; Else below a hole
	AActor* LureAt(bool bTop) const;            // what foes run to who want to come after him
	bool IsOpenAt(bool bTop) const;             // a lift is at one end only, a hole has no way up
	void CarriedTo(bool bTop);                  // the lift went with somebody
	void Stir(bool bTop);                       // somebody arrives: dust, and a sound

private:
	void Raise(bool bTop);
	void Put(bool bTop, FName Mesh, const FVector& Off, const FRotator& Turn, const FVector& Scale, bool bMoves = false);
	void RopeLadder(bool bTop, double High);
	void Used(AGloamUsable* Thing, AGloamWizard* Wizard, bool bTop);
	void TickLift(float DeltaTime);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Decks;      // of a lift: what is only there when the lift is. Even: top, odd: foot
	UPROPERTY() TObjectPtr<USpotLightComponent> Shine;          // falls through a hole
	UPROPERTY() TObjectPtr<AGloamLevelsKeeper> Keeper;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	TWeakObjectPtr<AGloamUsable> Handles[2];                    // top, foot
	FGloamLevelLink Plan;
	int32 Index = INDEX_NONE;
	float Clock = 0.f;
	float DustLeft = 0.f;
	int32 ToldSeconds = -1;                                     // what the prompt of the empty end says now
	bool bLiftWasTop = true;
};

// What the map draws at the end of a link.
struct FGloamLinkMark
{
	FIntPoint Cell = FIntPoint(-1, -1);
	EGloamLink Kind = EGloamLink::Stair;
	bool bUp = false;                           // it leads up from here
	bool bOpen = true;                          // false: the lift is at the other end
};

UCLASS(NotPlaceable, Transient)
class AGloamLevelsKeeper : public AActor
{
	GENERATED_BODY()

public:
	AGloamLevelsKeeper();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static void Arrive(AGloamGameMode* InMode);                 // from DressFloor; makes nothing on a flat floor
	static AGloamLevelsKeeper* Find(const UObject* WorldContext);    // null on a flat floor; cheap

	bool Go(int32 Link, bool bFromTop, AGloamWizard* Wizard);   // false when it cannot be used now
	bool GoBy(int32 Link);                                      // from whichever end is on his level, wherever he stands
	bool IsGoing() const { return Going != EGoing::None; }
	int32 LevelAt(const FVector& At) const;
	int32 HeroLevel() const { return HeroOn; }
	int32 NumLevels() const;

	// Whatever moves over the floor and may fall: true when this point lies over a hole, with the place below it.
	static bool FallsDown(const UObject* WorldContext, const FVector& At, FVector& OutBelow);
	// Something far away is to be shown to the hero: when it is on another level, the mouth to take instead.
	static FVector Toward(const UObject* WorldContext, const FVector& Goal);

	// The map shows one level at a time.
	int32 ShownLevel() const { return Page == INDEX_NONE ? HeroOn : Page; }
	bool IsShown(const FIntPoint& Cell) const;
	void TurnPage(int32 By);
	void ShutMap() { Page = INDEX_NONE; }                       // the next time it opens on the hero's level again
	FText PageTitle() const;
	void AddMarks(TArray<FGloamLinkMark>& Out, bool bAll = false) const;     // of the level that is shown, only where the hero has been
	// False when a known place has no business on the page that is shown. On the hero's own page it moves to the way that leads there.
	static bool PlaceMark(const UObject* WorldContext, FVector& InOutAt);
	static FText LevelName(int32 Level, int32 Count);

	void Report() const;
	void TryFollowers(int32 Tries);                             // Gloam.Levels.Follow

private:
	enum class EGoing : uint8 { None, Leaving, Arriving };

	struct FComing
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		int32 Link = INDEX_NONE;
		bool bFromTop = true;
		bool bHunts = false;                                    // not beside the hero when he left: it was sent after him
		float Left = 0.f;
		float Grace = 1.2f;                                     // waits this long for a stagger or a blow to end
	};

	void Fill(AGloamGameMode* InMode);
	void Leave();
	void Come();
	void Note(int32 Link, bool bFromTop, const FVector& From);  // who comes after him
	void TickComing(float DeltaTime);
	bool Carry(AGloamFoe& Foe, int32 Link, bool bFromTop);
	void Sweep();                                               // twice a second: nobody is awake on a level without the hero
	bool Hunt(AGloamFoe& Foe, int32 Level, int32 Place);
	void Darken(bool bOn, float Seconds) const;
	void TickTry(float DeltaTime);

	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<AGloamLevelLink>> Links;
	TArray<FComing> Coming;
	TWeakObjectPtr<AGloamWizard> Traveller;
	EGoing Going = EGoing::None;
	int32 GoLink = INDEX_NONE;
	bool bGoFromTop = true;
	float GoLeft = 0.f;
	float GoRest = 0.f;                                         // after arriving, until the next link may be used
	float SweepLeft = 0.5f;
	int32 HeroOn = 0;
	int32 Page = INDEX_NONE;                                    // of the map; none: the hero's level
	bool bTold = false;

	// Counted for Gloam.Levels.Report.
	int32 Crossings = 0;
	int32 Planned = 0;
	int32 Followed = 0;
	int32 Hunted = 0;
	int32 Dozed = 0;

	// The trial of the followers.
	int32 TriesLeft = 0;
	int32 TriesDone = 0;
	int32 TryBad = 0;
	int32 TryStuck = 0;
	float TryClock = 0.f;
	int32 TryStage = 0;
	int32 TryWant = 0;
	TArray<TWeakObjectPtr<AGloamFoe>> TryFoes;
	TArray<FVector> TryFrom;
};
