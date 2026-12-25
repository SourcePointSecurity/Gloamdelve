// The sixteen skill paths of the Bellwarden, two for each skill. Their numbers are in Rules/GloamWardenPathRules.h.
//
// The caster and UGloamPathBook run them like every path. What only the kit knows (the pose, the walk, harm that comes in, foes
// that fall) reaches them through UGloamWardenKit, which asks the paths that have joined it: see UGloamWardenPath.
#pragma once

#include "GloamTypes.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathSkills.h"
#include "GloamPathsWarden.generated.h"

class AGloamCreature;
class UGloamWardenKit;
enum class EGloamAct : uint8;

UClass* GloamWardenPathClass(FName Id);                     // for UGloamPathBook::ClassFor; null for an unknown path

// Every blow on the floor passes here, the hero's and those of the foes, so that a Standing Bell hears it.
namespace GloamWardenBells
{
	void Blow(const UObject* Context, const FVector& From, const FVector& To, float HalfWidth);
}

UCLASS(Abstract)
class UGloamWardenPath : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	virtual void Step(float DeltaTime) override final;         // joins the kit, then Run
	virtual void Clear() override final;                       // then Drop
	virtual bool LetsBasic() const override { return false; }  // both hands are on the maul
	bool IsOpen() const { return bOpen; }

	// Asked by the kit.
	virtual void Wind(float& OutLead, float& OutWhole) {}      // press to blow, and until the next press; before cast speed. Also the pose
	virtual float WalkWinding() const { return 0.6f; }
	virtual float Haste() const { return 1.f; }                // times the walking speed
	virtual float Filter(FGloamHit& Hit, AActor* Causer, float Amount) { return Amount; }
	virtual bool TurnsShots() const { return false; }
	virtual void FoeFell(AGloamCreature* Who) {}

	static void Slow(AGloamCreature* Who, float Share, float DeltaTime);   // takes this share of its walk away

protected:
	virtual void Run(float DeltaTime) {}                       // every frame, inside the credit of the skill
	virtual void Drop() {}

	UGloamWardenKit* Kit() const;
	int32 Learned() const;                                     // ranks bought with points; those of gear make no path better
	int32 Beyond() const;
	float Pace() const;                                        // cast speed
	float Swiftness() const;                                   // 1, or less with a Swift lens
	float Area() const;
	float Long() const;
	bool RollsEcho() const;
	FGloamHit Blow(float Share, float Push = 0.f, bool bStagger = false) const;
	void Pose(EGloamAct Act, float Lead, float Whole) const;
	void EndPose(EGloamAct Act) const;
	void Feel(const FVector& Way, float Stop, float Kick, float Shake, float Rumble) const;
	void Soon(float Seconds, TFunction<void()> Do);            // dropped when the path is
	static bool IsSmall(const AGloamCreature* Who);
	// Everyone in a circle and in sight, nearest to the middle first. The first takes the hit, the others Rim of it.
	TArray<TWeakObjectPtr<AGloamCreature>> StrikeAll(const FVector& Centre, float Radius, const FGloamHit& Hit, bool bStaggersSmall, float Rim = 1.f);

private:
	bool bOpen = false;
};

// ---------------------------------------------------------------- Maul Swing

UCLASS()
class UGloamSlowIron : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsHeld() const override { return true; }
	virtual bool IsDone() const override { return bOver; }
	virtual void Hold(float DeltaTime) override;
	virtual void Released() override;
	virtual float Filter(FGloamHit& Hit, AActor* Causer, float Amount) override;

protected:
	virtual void Drop() override { bUp = false; }

private:
	float FullAfter() const;
	void Fall(float Raised, float Part);

	bool bUp = false;
	bool bOver = false;                                        // it waited long enough and goes by itself
	bool bShone = false;
	float RaisedFor = 0.f;
	float NextMote = 0.f;
};

UCLASS()
class UGloamMarchingBlows : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.7f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Fall(const FVector& Way, bool bLast, float Part);

	int32 Next = 0;
	int32 BlowsNow = 5;
	bool bLastNow = false;
	bool bLastFell = false;                                    // for the echo
	float Memory = 0.f;
	float StrideLeft = 0.f;
	FVector StrideSpeed = FVector::ZeroVector;
};

// ---------------------------------------------------------------- Anchor Toss

UCLASS()
class AGloamAnchorStuck : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Let(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, int32 InMost, int32 InLearned);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	bool Stands() const { return Stage < 2; }

	bool bWanted = false;                                      // the second press has come
	bool bTwice = false;                                       // Echo
	bool bKept = false;                                        // the button is still down since the throw

private:
	void Land();
	void Haul();
	void Loosen();

	TArray<TWeakObjectPtr<AGloamCreature>> Chained;
	TArray<int32> Links;
	float Radius = 300.f;
	float Seconds = 4.f;
	int32 Most = 5;
	int32 LearnedRank = 6;
	int32 Stage = 0;                                           // 0 falling, 1 it holds them, 2 on its way home
	float StageTime = 0.f;
};

UCLASS()
class UGloamDroppedAnchor : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	TArray<TWeakObjectPtr<AGloamAnchorStuck>> Standing;
	bool bSoon = false;                                        // pressed again before it had left the hand
};

UCLASS()
class AGloamAnchorOnChain : public AGloamKitThing                // only the look
{
	GENERATED_BODY()

public:
	void Show();
	void Follow(const FVector& Hand, const FVector& Head, const FVector& Along);
};

UCLASS()
class UGloamSwungAnchor : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override { return Left > 0.f; }
	virtual float Haste() const override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void NewTurn();

	TArray<TWeakObjectPtr<AGloamAnchorOnChain>> Irons;
	TArray<TArray<TWeakObjectPtr<AGloamCreature>>> Struck;     // for each anchor, in this turn
	int32 Anchors = 1;
	int32 Turns = 0;
	float Left = 0.f;
	float Age = 0.f;
	float Yaw = 0.f;
	float NextSmash = 0.f;
};

// ---------------------------------------------------------------- Bell Slam

UCLASS()
class AGloamReturningRing : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Start(UGloamSpellCaster* InCaster, float InWay, float InThick, int32 InLearned, float InAgainRadius);
	virtual void Tick(float DeltaTime) override;

private:
	static constexpr int32 Sides = 32;

	int32 SideOf(const FVector& Gap) const;

	TArray<float> Reach;                                       // to the wall, for each side
	TArray<TWeakObjectPtr<AGloamCreature>> Out;
	TArray<TWeakObjectPtr<AGloamCreature>> Back;
	FVector Middle = FVector::ZeroVector;
	float Farthest = 0.f;
	float Thick = 60.f;
	float AgainRadius = 0.f;                                   // 0: no second ring
	int32 LearnedRank = 6;
	float Age = 0.f;
	float NextSmash = 0.f;
	bool bTurned = false;
};

UCLASS()
class UGloamReturningToll : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

UCLASS()
class AGloamSetBell : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Set(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, int32 InLearned, bool bInLast, float InEcho);
	void Hear(const FVector& From, const FVector& To, float HalfWidth);
	void Leave() { bLast = false; Life = 0.f; }                // another one takes its place
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Ring(float Share, bool bFull);

	float Radius = 400.f;
	float Life = 9.f;
	float Age = 0.f;
	float Rest = 0.f;
	float Swing = 0.f;
	float Echo = 0.f;
	int32 Rings = 0;
	int32 LearnedRank = 6;
	bool bLast = false;
	bool bStruck = false;
	bool bRinging = false;                                     // its own ring does not ring it
};

UCLASS()
class UGloamStandingBell : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Drop() override;

private:
	TWeakObjectPtr<AGloamSetBell> Bell;
};

// ---------------------------------------------------------------- Breaker Charge

UCLASS()
class UGloamLongHaul : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsHeld() const override { return true; }
	virtual bool IsDone() const override { return bOver; }
	virtual float HoldCost(float DeltaTime) override;
	virtual void Hold(float DeltaTime) override;
	virtual void Released() override;

protected:
	virtual void Drop() override;

private:
	bool bRunning = false;
	bool bOver = false;
	bool bWall = false;
	float RunFor = 0.f;
	float NextAct = 0.f;
	float Width = 90.f;
	FVector Way = FVector::ForwardVector;
	FVector Spot = FVector::ZeroVector;
	TArray<TWeakObjectPtr<AGloamCreature>> Touched;
	TArray<TWeakObjectPtr<AGloamCreature>> Load;
};

UCLASS()
class UGloamShortSteps : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return bStepping || (Steps > 0 && Window > 0.f); }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	bool Go();
	void Arrive();

	int32 Steps = 0;                                           // that are left
	int32 Gifts = 0;
	float Window = 0.f;
	float Since = 0.f;                                         // the last step began
	bool bWanted = false;
	bool bStepping = false;
	FVector Way = FVector::ForwardVector;
	FVector Spot = FVector::ZeroVector;
	TArray<TWeakObjectPtr<AGloamCreature>> Struck;
};

// ---------------------------------------------------------------- Brass Guard

UCLASS()
class UGloamRingingAnswer : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 1.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual float Filter(FGloamHit& Hit, AActor* Causer, float Amount) override;
	virtual bool TurnsShots() const override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Answer();
	void Lower();

	float Window = 0.f;
	float Stopped = 0.f;
	bool bAnswered = false;
	mutable bool bMet = false;                                 // a blow or a shot has come
	TWeakObjectPtr<AGloamCreature> Striker;
	TWeakObjectPtr<AGloamGuardPlates> Plates;
};

UCLASS()
class UGloamCallToArms : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 1.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual float Filter(FGloamHit& Hit, AActor* Causer, float Amount) override;
	virtual bool TurnsShots() const override { return Left > 0.f; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Call();
	void Finish();

	float Left = 0.f;
	float NextCall = 0.f;
	float Stopped = 0.f;
	float PressureRest = 0.f;
	float BackRest = 0.f;
	TWeakObjectPtr<AGloamGuardPlates> Plates;
};

// ---------------------------------------------------------------- Riptide

UCLASS()
class UGloamRisingWater : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsHeld() const override { return true; }
	virtual float HoldCost(float DeltaTime) override;
	virtual void Hold(float DeltaTime) override;
	virtual void Released() override;

private:
	float TurnFor = 0.f;
	float NextBeat = 0.f;
	float NextAct = 0.f;
	int32 Beats = 0;
};

UCLASS()
class UGloamSkimming : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 1.f; }
	virtual float Haste() const override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsHeld() const override { return true; }
	virtual float HoldCost(float DeltaTime) override;
	virtual void Hold(float DeltaTime) override;
	virtual void Released() override;

protected:
	virtual void Drop() override { bOn = false; }

private:
	bool bOn = false;
	float NextBeat = 0.f;
	float NextAct = 0.f;
	int32 Beats = 0;
	FVector LastWet = FVector::ZeroVector;
};

// ---------------------------------------------------------------- Deep Toll

UCLASS()
class AGloamLivingBell : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Hang(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, int32 InLearned);
	void Mend(float Percent);                                  // everyone of the hero's side who is inside
	bool Covers(const FVector& At) const { return Life > 0.f && FVector::Dist2D(At, GetActorLocation()) <= Radius; }
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	float Radius = 420.f;
	float Life = 6.f;
	float Age = 0.f;
	float NextMend = 0.5f;
	int32 Beats = 0;
	int32 LearnedRank = 6;
	int32 Mark = 0;
};

UCLASS()
class UGloamForTheLiving : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.5f; }
	virtual float Haste() const override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual float Filter(FGloamHit& Hit, AActor* Causer, float Amount) override;

protected:
	virtual void Run(float DeltaTime) override { SaveRest = FMath::Max(SaveRest - DeltaTime, 0.f); }
	virtual void Drop() override;

private:
	bool IsInside() const;

	TWeakObjectPtr<AGloamLivingBell> Bell;
	float SaveRest = 0.f;                                      // not wiped by a new floor
};

UCLASS()
class UGloamForTheDead : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.5f; }
	virtual float Haste() const override;
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void FoeFell(AGloamCreature* Who) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Mark(AGloamCreature* Who);
	void Toll(const FVector& At);

	TArray<TWeakObjectPtr<AGloamCreature>> Marked;
	float Left = 0.f;
	float NextLook = 0.f;
	int32 Tolls = 0;
};

// ---------------------------------------------------------------- Fault Line

UCLASS()
class AGloamSeamRift : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Open(UGloamSpellCaster* InCaster, const TArray<FVector>& Ends, float InHalfWidth, float InSeconds);
	void Cut();                                                // the first blow, and that of an echo
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	// The foe's nearest crack: 0 in the middle of it, 1 at the edge. Above 1: it stands on none.
	float Across(const AGloamCreature* Who, FVector& OutNear) const;

	TArray<FVector> Tips;
	TArray<int32> Marks;
	TArray<TWeakObjectPtr<AGloamCreature>> Stumbled;
	float HalfWidth = 110.f;
	float Life = 6.f;
	float Beat = 0.5f;
};

UCLASS()
class UGloamOpenSeam : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

private:
	TWeakObjectPtr<AGloamSeamRift> Seam;
};

UCLASS()
class AGloamWallPair : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Rise(UGloamSpellCaster* InCaster, const FVector& InWay, float InLength, float InApart, float InThick, float InPart, int32 InLearned, float InBurn);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Between(float Half, TArray<AGloamCreature*>& Out) const;
	void Crush();

	FVector Way = FVector::ForwardVector;
	float Length = 900.f;
	float Apart = 520.f;
	float Thick = 1.f;
	float Part = 1.f;
	float Burn = 0.f;
	int32 LearnedRank = 6;
	float Age = 0.f;
	float Beat = 0.5f;
	bool bShut = false;
	TArray<int32> Marks;
};

UCLASS()
class UGloamClosingWalls : public UGloamWardenPath
{
	GENERATED_BODY()

public:
	virtual void Wind(float& OutLead, float& OutWhole) override;
	virtual float WalkWinding() const override { return 0.f; }
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

private:
	void Raise(const FVector& At, const FVector& Along, float Length, float Part);

	FVector LastAt = FVector::ZeroVector;
	FVector LastWay = FVector::ForwardVector;
	float LastLength = 900.f;
};
