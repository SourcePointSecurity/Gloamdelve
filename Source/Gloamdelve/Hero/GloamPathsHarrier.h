// The sixteen skill paths of the Harrier. The numbers, the names and the arithmetic are in Rules/GloamPathsHarrier.*; the old
// skills in Hero/GloamHarrierKit.*. The kit tells every open path what lands, what is struck and what strikes the hero.
#pragma once

#include "GloamTypes.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathSkills.h"
#include "Rules/GloamPathRowsHarrier.h"
#include "GloamPathsHarrier.generated.h"

class AGloamFoe;
class AGloamFoeShot;
class AGloamHound;
class UGloamHarrierKit;
class UGloamOnTheMark;
class UGloamWalkingRainPath;
class UGloamWallNail;

UCLASS(Abstract)
class UGloamHarrierPath : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	static UClass* ClassFor(FName Id);                         // null when it is no path of the Harrier

	// The kit asks and tells, for as long as the path is open.
	virtual float TakeBlow(FGloamHit& Hit, AActor* Causer) { return Hit.Amount; }          // on the hero; 0 stops it
	virtual void BlowLanded(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) {}
	virtual void BlowStruck(AGloamCreature* Victim, EGloamSpell Which) {}
	virtual float Pace() const { return 1.f; }

	virtual void Step(float DeltaTime) override;               // say Super first: it signs up with the kit
	virtual void Clear() override;

protected:
	UGloamHarrierKit* Kit() const;
	FGloamHarrierWay Plan() const;                             // at the rank of now
	const FGloamLensEffect& Lens() const;
	float Long() const;                                        // what a Long lens makes of ranges and times
	FGloamHit HitNow(float Share) const;                       // in D
	FGloamHit ShotHit(float Breath, bool& bOutBoosted);        // of a shot: uses up Cold Patience and the smoke. Breath: seconds that do not count for it
	AGloamHound* Pup() const;                                  // the first one on its feet
	void SendOthers(const AGloamHound* Not, AGloamCreature* Victim, float Seconds) const;   // Twin Hounds: the second one goes the old way
	void PackPounces(float HalfDegrees) const;                 // Old Huntress

	// Smoke, for the one path that carries it.
	void Veil(bool bOn) const;
	void LoadSmokeShot(float Bonus) const;
	float SinceShot() const;
};

// ---------------------------------------------------------------- Barb Shot

UCLASS()
class UGloamLongDraw : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return bDrawing; }
	virtual bool IsHeld() const override { return true; }
	virtual void Hold(float DeltaTime) override;
	virtual void Released() override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	float DrawSeconds() const;
	void BeginDraw(float Rest);
	void Loose(float Share, bool bAgain);

	bool bDrawing = false;
	bool bShown = false;                                       // that it is full
	float Drawn = 0.f;                                         // seconds; below zero while the hand goes back to the string
	float Pulse = 0.f;
	int32 FullShots = 0;                                       // every third is a crit at rank 10
};

UCLASS()
class UGloamRunningShots : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	void Found();                                              // a barb has struck
	void EndRow();
	bool IsFull() const;

	int32 HitsNow = 0;                                         // one after another
	int32 FullHits = 0;
	float SinceHit = 0.f;
	float StillFor = 0.f;
	float SinceGo = 0.f;
	float LeadThen = 0.f;
	bool bWaits = false;                                       // for the next shot
};

// ---------------------------------------------------------------- Fan Volley

UCLASS()
class UGloamAllRound : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;

private:
	void Volley();
};

UCLASS()
class UGloamThreadedVolley : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	void Bolt(bool bLast);

	int32 BoltsLeft = 0;
	float Clock = 0.f;
	bool bStrong = false;
	FGloamHit Each;
	TMap<TWeakObjectPtr<AGloamCreature>, int32> Bitten;
};

// ---------------------------------------------------------------- Reel Snare

UCLASS()
class AGloamTripwire : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Join(UGloamSpellCaster* InCaster, AGloamSnare* InFrom, AGloamSnare* InTo, const FGloamHit& InHit, float InWidth, float InRest, bool bInPulls);
	bool Joins(const AGloamSnare* Which) const { return FromEnd == Which || ToEnd == Which; }
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Tighten(bool bOn);

	TWeakObjectPtr<AGloamSnare> FromEnd;
	TWeakObjectPtr<AGloamSnare> ToEnd;
	FGloamHit Hit;
	float Width = 30.f;
	float Rest = 3.f;
	float RestLeft = 0.35f;
	bool bPulls = false;
	int32 Line = 0;
};

UCLASS()
class UGloamTripwirePath : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Clear() override;

private:
	void Lay(const FVector& Spot, const FGloamSpellNumbers& Numbers, int32 Rank);

	TArray<TWeakObjectPtr<AGloamSnare>> Laid;                  // oldest first
	TArray<TWeakObjectPtr<AGloamTripwire>> Wires;
};

struct FGloamNetPlan
{
	FVector To = FVector::ZeroVector;
	float Speed = 1500.f;
	float Radius = 210.f;
	float HoldSeconds = 1.7f;
	bool bThrowsOn = false;                 // rank 10: a foe that falls in it throws it to the next, once
	FGloamHit Hit;
};

UCLASS()
class AGloamThrownNet : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static void Throw(UGloamSpellCaster* InCaster, const FVector& From, const FGloamNetPlan& InPlan,
		const TArray<TWeakObjectPtr<AGloamCreature>>& Skip = TArray<TWeakObjectPtr<AGloamCreature>>());
	virtual void Tick(float DeltaTime) override;
	bool IsSpread() const { return bOpen; }

private:
	void Open();
	void Spread(float Size, float Height);

	FGloamNetPlan Net;
	bool bOpen = false;
	float Age = 0.f;
	TArray<TWeakObjectPtr<AGloamCreature>> Past;               // were in the net it was thrown on from: they are not in its way
	TArray<TWeakObjectPtr<AGloamCreature>> Caught;
	TArray<FVector> Places;                                    // of the caught, for when one is gone
};

UCLASS()
class UGloamThrownNetPath : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

// ---------------------------------------------------------------- Hound Call

UCLASS()
class UGloamFetch : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	enum class EErrand : uint8 { None, Runs, Holds };

	bool Go(AGloamCreature* Whom);
	void Done();

	TWeakObjectPtr<AGloamHound> Dog;
	TWeakObjectPtr<AGloamCreature> Prey;
	EErrand Errand = EErrand::None;
	float Time = 0.f;
	float HoldFor = 0.f;
	float StuckFor = 0.f;
	bool bDrags = false;
	bool bSecond = false;                                      // Echo: one more after this one
};

UCLASS()
class UGloamStayClose : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;
	virtual float TakeBlow(FGloamHit& Hit, AActor* Causer) override;

private:
	void Leave(bool bHowls);

	TWeakObjectPtr<AGloamHound> Dog;
	TArray<TWeakObjectPtr<AGloamCreature>> ToBite;
	float TimeLeft = 0.f;
	float BiteTime = 0.f;
	int32 Blows = 0;
	int32 Bites = 0;
	float Pulse = 0.f;
};

// ---------------------------------------------------------------- Smoke Lamp

// Where foes last saw the hero. They strike at it while the smoke hides him.
UCLASS()
class AGloamLastSeen : public AGloamKitThing
{
	GENERATED_BODY()
};

UCLASS()
class UGloamCarriedSmoke : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;
	virtual float TakeBlow(FGloamHit& Hit, AActor* Causer) override;
	virtual float Pace() const override { return TimeLeft > 0.f ? 1.25f : 1.f; }

private:
	void End();

	TWeakObjectPtr<AGloamLastSeen> Seen;
	float TimeLeft = 0.f;
	float Radius = 170.f;
	float Beat = 0.f;
	float BurnBeat = 0.f;
	float Billow = 0.f;
	bool bHidden = false;
	int32 Mark = 0;
};

struct FGloamBitterPlan
{
	float Radius = 300.f;
	float Seconds = 4.f;
	float Every = 1.f;
	float Weapon = 0.9f;
	float Burn = 0.f;
	EGloamElement Element = EGloamElement::Force;              // of the blows
	EGloamElement Look = EGloamElement::Ember;
};

UCLASS()
class AGloamBitterSmoke : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Break(UGloamSpellCaster* InCaster, const FGloamBitterPlan& InPlan);
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	FGloamBitterPlan Smoke;
	TMap<TWeakObjectPtr<AGloamCreature>, float> NextBlow;
	float TimeLeft = 4.f;
	float Beat = 0.f;
	float BurnBeat = 0.5f;
	float Billow = 0.f;
	int32 Mark = 0;
};

UCLASS()
class UGloamBitterSmokePath : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

// ---------------------------------------------------------------- Pinning Harpoon

UCLASS()
class UGloamLightningRod : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;
	virtual void BlowStruck(AGloamCreature* Victim, EGloamSpell Which) override;

private:
	struct FRod
	{
		TWeakObjectPtr<AGloamCreature> Foe;
		float TimeLeft = 0.f;
		float RestLeft = 0.f;
		float Pulse = 0.f;
	};
	TArray<FRod> Rods;
	bool bSparking = false;                                    // sparks set off no sparks
};

struct FGloamNailPlan
{
	FVector Direction = FVector::ForwardVector;
	float Speed = 2200.f;
	float Length = 550.f;
	float HoldSeconds = 2.8f;
	float Side = 0.27f;                     // shares of D
	float Third = 0.55f;
	bool bJolts = false;                    // rank 10
	FGloamHit Hit;                          // one D
};

UCLASS()
class AGloamNailFlight : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Carry(UGloamSpellCaster* InCaster, UGloamWallNail* InPath, const TArray<AGloamCreature*>& Whom, const FGloamNailPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void Nail(AGloamCreature* Who);

	struct FCarried
	{
		TWeakObjectPtr<AGloamCreature> Foe;
		float Left = 0.f;
	};
	FGloamNailPlan Nails;
	TWeakObjectPtr<UGloamWallNail> Path;
	TArray<FCarried> Load;
	TArray<TWeakObjectPtr<AGloamCreature>> Pushed;
};

UCLASS()
class UGloamWallNail : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;
	virtual void BlowLanded(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) override;
	void Hangs(AGloamCreature* Who, float Seconds);

private:
	TMap<TWeakObjectPtr<AGloamCreature>, float> Hung;          // seconds left; they take more
};

// ---------------------------------------------------------------- Gull Flock

struct FGloamGullsPlan
{
	bool bGuards = false;                   // Shore Watch; else On the Mark
	int32 Birds = 8;
	float Seconds = 10.f;
	float Reach = 1000.f;
	float Every = 0.7f;
	float Rest = 2.f;                       // after a stopped shot
	float Weaken = 0.f;
	float Stray = 0.f;                      // degrees
	bool bStorm = false;                    // Storm Gulls: every blow leaps on once
	FGloamHit Hit;
	FGloamHit Drop;                         // a stopped shot on its shooter; no damage: none
};

UCLASS()
class AGloamPathGulls : public AGloamKitThing
{
	GENERATED_BODY()

public:
	void Release(UGloamSpellCaster* InCaster, UGloamOnTheMark* InPath, const FGloamGullsPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	struct FBird
	{
		FVector At = FVector::ZeroVector;
		FVector Speed = FVector::ZeroVector;
		TWeakObjectPtr<AGloamCreature> Prey;
		TWeakObjectPtr<AGloamFoeShot> Shot;
		float Clock = 0.f;                  // until its next blow
		float Chase = 0.f;
		float Tired = 0.f;                  // until it may stop a shot again
		float Phase = 0.f;
	};

	void ChoosePrey(const FVector& Home);
	void WatchShots(const FVector& Home);
	void Fly(int32 Index, const FVector& Goal, float Pace, float Grip, float DeltaTime);
	void Peck(FBird& Bird, AGloamCreature* Victim);
	void Snatch(FBird& Bird, AGloamFoeShot* Shot);

	FGloamGullsPlan Flock;
	TArray<FBird> Birds;
	TWeakObjectPtr<UGloamOnTheMark> Path;
	TWeakObjectPtr<AGloamCreature> Marked;                     // On the Mark: all of them go for this one
	TArray<TWeakObjectPtr<AGloamFoeShot>> Astray;
	float TimeLeft = 10.f;
	float Age = 0.f;
	float Look = 0.f;
	float CryLeft = 0.6f;
};

UCLASS()
class UGloamOnTheMark : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;
	virtual float Pace() const override { return FastLeft > 0.f ? 1.25f : 1.f; }
	bool MarkFell();                                           // true: the flock stays a second longer

private:
	float FastLeft = 0.f;
};

UCLASS()
class UGloamShoreWatch : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

// ---------------------------------------------------------------- Barb Rain

// A cloud of falling barbs and the mark under it, for both paths.
UCLASS(Abstract)
class AGloamBarbCloud : public AGloamKitThing
{
	GENERATED_BODY()

public:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

protected:
	void MakeBarbs(int32 Count, float Radius, EGloamElement Look, float Scale);
	int32 DropBarbs(float Radius, float DeltaTime, float Again);    // how many reached the floor. Again: from how high they fall next, 0 for never

	TArray<FVector> Falling;                                   // X and Y: place in the circle. Z: height
	int32 Mark = 0;
};

UCLASS()
class AGloamWalkingRain : public AGloamBarbCloud
{
	GENERATED_BODY()

public:
	void Pour(UGloamSpellCaster* InCaster, UGloamWalkingRainPath* InPath, const FGloamHit& InHit, float InRadius, float InSeconds, float InEvery);
	void Longer(float Seconds) { TimeLeft += Seconds; }
	virtual void Tick(float DeltaTime) override;

private:
	TWeakObjectPtr<UGloamWalkingRainPath> Path;
	FGloamHit Hit;
	float Radius = 230.f;
	float TimeLeft = 4.5f;
	float Every = 0.3f;
	float Beat = 0.1f;
	float CueLeft = 0.f;
};

UCLASS()
class UGloamWalkingRainPath : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Clear() override;
	FVector Walk(const FVector& At, float DeltaTime) const;    // where the cloud goes in this frame

private:
	TWeakObjectPtr<AGloamWalkingRain> Cloud;
};

struct FGloamNailFieldPlan
{
	float Delay = 1.2f;
	float Radius = 300.f;
	float Seconds = 8.f;
	FGloamHit Fall;
	FGloamHit Prick;
	FGloamHit Rise;                         // no damage: they stay down
	float Gather = 0.f;
};

UCLASS()
class AGloamNailField : public AGloamBarbCloud
{
	GENERATED_BODY()

public:
	void Call(UGloamSpellCaster* InCaster, const FGloamNailFieldPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	void Land();
	void Prick();

	FGloamNailFieldPlan Field;
	TMap<TWeakObjectPtr<AGloamCreature>, FVector> Walkers;     // where each foe stood at the last beat
	float Age = 0.f;
	float Beat = 0.5f;
	float Pulse = 0.f;
	bool bDown = false;
	bool bDrawn = false;
};

UCLASS()
class UGloamNailFieldPath : public UGloamHarrierPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};
