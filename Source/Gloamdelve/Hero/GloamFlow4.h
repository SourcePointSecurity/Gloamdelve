// Smooth play, round four. What makes the game answer the hand without a wait, and what finds out when it does not.
//   Presses: a dodge, a skill, a tonic or a hand on a chest that comes a little too early is kept and comes at the first moment it can.
//   Sticks:  letting go keeps the way the hero looks, and a spring that swings past the middle is not taken for a turn.
//   Aim:     the help fades out at its edge instead of letting go with a jolt, and gives way when the stick turns away.
//   Camera:  UGloamBoom4 follows the same path at even and at uneven frame times.
//   Rumble:  short patterns that can be told apart: no, ready again, taken, a drink, low health, a new level.
//   Floors:  what play has loaded in the middle of a fight once is loaded behind the cover from then on (Saved/Gloam/FirstUses.txt).
//   Meter:   Gloam.Feel.Report writes button-to-act times, the longest frames and what was loaded in them.
// Everything but the meter is switched back to the way before it with Gloam.Feel.Smooth 0. Nothing here changes damage, costs or rests.
#pragma once

#include "GloamTypes.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamFlow4.generated.h"

class AActor;
class AGloamCreature;
class AGloamWizard;
class USkeletalMesh;

// What the hand does. Blow: from the press of a skill to the moment it goes off.
enum class EGloamHand : uint8 { Dodge, Skill, Blow, Use, Tonic, Count };

// What the pad says without a word.
enum class EGloamTell : uint8 { Refused, Ready, Took, Drink, LowHealth, Level, Count };

// ---------------------------------------------------------------- Rules, without a world

namespace GloamFlow4Rules
{
	// ---- Presses, seconds
	inline constexpr float UseSeconds = 0.3f;           // A, pressed a step before the chest
	inline constexpr float TonicSeconds = 0.35f;        // the next bottle while the last one still works
	inline constexpr float DodgeStretch = 0.15f;        // on top of the usual memory, when the rest of the dodge ends within it

	// ---- Aim help
	inline constexpr float AimEdge = 9.f;               // degrees past the full help, over which it fades to nothing
	inline constexpr float AimSpring = 0.03f;           // seconds: help that comes or goes because the foe did
	inline constexpr float AimLeave = 90.f;             // degrees per second; a stick that turns away faster than this means it

	// ---- After a fall, seconds
	inline constexpr float FallLeast = 0.55f;           // the fall is seen at least this long before a button opens the choice

	// How long a press of the dodge is kept when the dodge rests for this long yet. 0: it could not come soon, forget it.
	float KeepDodge(float RestLeft);
	// A gauge that is short by so little that it fills while the press is kept.
	bool NearlyPaid(float Have, float Cost, float PerSecond, float Most);
	// Finer steps while the stick is only tipped; full tilt stays full.
	FVector2D Ease(const FVector2D& Tilt);
	// Share of the aim help at this many degrees past the edge of the body: 1 inside Full, then softly down to 0 over Fade.
	float AimPull(float Past, float Full, float Fade);
	// Where a follower stands after DeltaTime, when what it follows went evenly from GoalWas to GoalNow. Exact, so one long frame
	// gives the same place as many short ones.
	FVector Follow(const FVector& At, const FVector& GoalWas, const FVector& GoalNow, float Speed, float DeltaTime, float Furthest);
}

// A press that is kept until it can be answered.
struct FGloamKeptPress
{
	bool Wants(bool bNow, float Keep, float DeltaTime)
	{
		Left = bNow ? Keep : FMath::Max(Left - DeltaTime, 0.f);
		return bNow || Left > 0.f;
	}
	void Forget() { Left = 0.f; }

private:
	float Left = 0.f;
};

// One stick. Raw values in, raw values out: before the dead zone.
struct FGloamStickCalm
{
	FVector2D Step(const FVector2D& Raw, float DeltaTime);

private:
	FVector2D Last = FVector2D::ZeroVector;
	FVector2D Way = FVector2D::ZeroVector;              // where it was held before it was let go
	float SinceOut = 10.f;                              // seconds since it was far out
};

// Bends the stick's aim towards a foe.
struct FGloamAimBend
{
	// Gap: from the hero to the foe, zero for none. Whom tells one foe from another. bNow: a blow is on its way, so no softness.
	FVector Step(const FVector& Raw, const FVector& Gap, float Radius, uint32 Whom, float Full, float Help, bool bNow, float DeltaTime);

private:
	FVector RawWas = FVector::ZeroVector;
	FVector AimWas = FVector::ZeroVector;
	uint32 Held = 0;
	float Pull = 0.f;
	float PullRate = 0.f;
	float Rest = 0.f;                                   // degrees left of a change from one foe to another
	float RestRate = 0.f;
	float Leaving = 0.f;                                // 0..1: the stick turns away from the foe
};

// One thing that play loaded in the middle of a floor.
struct FGloamFirstUse
{
	int32 Class = 0;                                    // of the hero, by number: they never move
	int32 Biome = 0;
	FString Package;
	bool operator==(const FGloamFirstUse& Other) const { return Class == Other.Class && Biome == Other.Biome && Package == Other.Package; }
};

namespace GloamFlow4Rules
{
	bool ReadUse(const FString& Line, FGloamFirstUse& Out);                 // false for a line that makes no sense
	FString WriteUse(const FGloamFirstUse& Use);
	// What to have ready for this class in this region. What two regions asked for is wanted in all of them.
	TArray<FString> UsesFor(const TArray<FGloamFirstUse>& All, int32 Class, int32 Biome, int32 Most);
}

// ---------------------------------------------------------------- The arm of the camera

UCLASS()
class UGloamBoom4 : public USpringArmComponent
{
	GENERATED_BODY()

protected:
	virtual void UpdateDesiredArmLocation(bool bDoTrace, bool bDoLocationLag, bool bDoRotationLag, float DeltaTime) override;

private:
	FVector Following = FVector::ZeroVector;
	FVector WantedWas = FVector::ZeroVector;
	bool bStarted = false;
};

// ---------------------------------------------------------------- In the world

UCLASS()
class UGloamFlow4 : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamFlow4* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Press(EGloamHand What);
	void Act(EGloamHand What);
	void Begun();
	void Refuse(EGloamHand What);
	void DodgeMissed() { bWaitsForDodge = true; }       // the pad says when it is there again
	bool Tell(EGloamTell What);                         // false: no pad, or the player wants no rumble

	bool HoldArt(int32 Floor, bool bHome);
	bool WarmUp();
	void Ready(TArray<UObject*>& Out) const { if (Warm.IsValid() && Warm->HasLoadCompleted()) { Warm->GetLoadedAssets(Out); } }      // for World/GloamArrival

	void Gather(const FVector& Centre, float Radius, TArray<AGloamCreature*>& Out) const;

	void Report() const;
	void ResetMeter();
	void ListUses() const;
	void ForgetUses();
	void Stutter(float Milliseconds, float Seconds);

	FGloamAimBend Bend;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FTimes
	{
		static constexpr int32 Room = 64;
		float Ring[Room] = {};                          // seconds, the newest ones
		int32 Presses = 0;
		int32 Answers = 0;
		int32 Later = 0;                                // answered in a later frame than the press
		int32 Refused = 0;
		int32 Lost = 0;                                 // neither answered nor refused
		float Worst = 0.f;
		double Since = 0.0;                             // the press that waits, 0 for none
		uint64 Frame = 0;
	};
	struct FNote
	{
		uint64 Frame = 0;
		FString Package;
	};
	struct FSlow
	{
		float Seconds = 0.f;
		float At = 0.f;                                 // seconds of play since the meter began
		int32 Floor = 0;
		float Clean = 0.f;                              // of it: memory being cleaned up
		FString Loads;
	};
	struct FPulse
	{
		float Wait = 0.f;
		float Thump = 0.f;
		float Buzz = 0.f;
		float Seconds = 0.f;
	};

	void ActorCame(AActor* Who);
	void LoadSeen(const FString& Package);
	void CleanBegins();
	void CleanEnds();
	void MeasureFrame(int32 Floor);
	void WatchHero(const AGloamWizard& Hero);
	void PlayPulses(float DeltaTime);
	void BeginWarm(const FGloamFloorInfo& Info);
	bool ThrowSome();                                   // true when every effect has been made once
	void ReadUses();
	void SaveUses();

	UPROPERTY(Transient) TArray<TObjectPtr<UObject>> Held;          // art that must live through the clean-up between two floors
	UPROPERTY(Transient) TObjectPtr<USkeletalMesh> HeroShape;
	TSharedPtr<FStreamableHandle> Warm;                 // keeps what it loaded until the next floor
	TArray<FName> WarmMeshes;
	TArray<TWeakObjectPtr<AGloamCreature>> Roster;
	FDelegateHandle SpawnHandle;

	// Floors.
	bool bWarmWanted = false;
	uint64 WarmFrom = 0;                                // the frame from which it may begin
	double WarmWaits = 0.0;
	int32 LastFloor = 0;
	int32 SameFloor = 0;                                // how often in a row the art was kept
	bool bLastHome = false;
	int32 ThrowNext = 0;
	bool bWasReady = false;
	double LoadBegan = 0.0;
	double FellAt = 0.0;
	double ChoseAt = 0.0;
	float LastLoad = 0.f;
	float LastRestart = 0.f;
	int32 Loads = 0;

	// First uses.
	TArray<FGloamFirstUse> Uses;
	bool bUsesRead = false;
	bool bUsesNew = false;
	int32 HeroClassNow = 0;
	int32 BiomeNow = 0;

	// Meter.
	FTimes Times[static_cast<int32>(EGloamHand::Count)];
	static constexpr int32 NoteRoom = 32;
	FNote Notes[NoteRoom];
	int32 NextNote = 0;
	TArray<FSlow> Slow;
	static constexpr int32 Bars = 120;                  // one for each millisecond, the last one for all beyond
	int32 FrameBars[Bars] = {};
	int32 Frames = 0;
	double FrameSum = 0.0;
	float FrameWorst = 0.f;
	uint64 LastTick = 0;
	double CleanSince = 0.0;
	float CleanSeconds = 0.f;
	uint64 CleanFrame = 0;
	float CleanPutOff = 0.f;                            // seconds a clean-up has been kept waiting by a fight
	float RosterClock = 0.f;

	// Rumble.
	static constexpr int32 PulseRoom = 6;
	FPulse Pulses[PulseRoom];
	float TellRest[static_cast<int32>(EGloamTell::Count)] = {};
	bool bWaitsForDodge = false;
	bool bLowTold = false;

	// For the console.
	float StutterLeft = 0.f;
	float StutterBy = 0.f;
};

// ---------------------------------------------------------------- What the rest of the game calls, one line in each place

namespace GloamFlow4
{
	bool IsOn();                                        // Gloam.Feel.Smooth

	void Pressed(const UObject* Context, EGloamHand What);
	void Acted(const UObject* Context, EGloamHand What);
	void Refused(const UObject* Context, EGloamHand What);
	bool Tell(const UObject* Context, EGloamTell What);

	// Seconds to keep this press of the dodge; 0 when it could not come soon.
	float DodgePressed(const UObject* Context, float RestLeft);
	bool NearlyPaid(float Have, float Cost, float PerSecond, float Most);

	// Full: the foe inside the full help, or null. Edge: the same, or one a little further off the stick.
	FVector BendAim(const AGloamWizard& Hero, const FVector& Raw, const AActor* Full, const AActor* Edge, float Degrees, float Help, bool bNow, float DeltaTime);

	// All standing foes near a place. False: there is no list, look for them yourself.
	bool Gather(const UWorld* World, const FVector& Centre, float Radius, TArray<AGloamCreature*>& Out);

	// A press ends the pause after a fall early.
	bool FallSkipped(const UObject* Context, float Since);

	// Loading. HoldArt: before the clean-up between two floors; true when the same floor comes again and its art stays.
	bool HoldArt(const UObject* Context, int32 Floor, bool bHome);
	double LoadSlice(double Usual);                     // seconds of building in one frame behind the cover
	bool WarmUp(const UObject* Context);                // the last step before the hero comes; true when all is ready
}
