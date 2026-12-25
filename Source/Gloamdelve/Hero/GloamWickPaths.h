// The sixteen skill paths of the Wickblade. Names, numbers and arithmetic are in Rules/GloamPathsWick.*, the old skills in
// Hero/GloamWickKit.*. (Not called GloamPathsWick: the build allows no two .cpp files of one name in a module.)
//
// How a path and the kit work together:
// - A cast still goes through UGloamWickKit::Cast, so Flow, Never the Same and echoes are as before; where the kit would do the old
//   skill it calls Go of the path instead.
// - The kit tells every open path what is swung and what is struck.
// - Things in the world have no mind of their own. They are props, and the path moves them in Run, inside an FGloamCredit.
// - A blow can end the fight and with it everything made. After each one the lists have to be asked again.
#pragma once

#include "GloamTypes.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathSkills.h"
#include "Rules/GloamPathsWick.h"
#include "GloamWickPaths.generated.h"

class AGloamFoe;
class UGloamBody;
class UGloamWickKit;
enum class EGloamAct : uint8;

// The two places outside the kit that ask.
namespace GloamWickWorld
{
	bool Hides(const AGloamWizard& Who);                       // Long Dark: whoever sleeps does not wake up from him
	// A blow of a foe at the hero's side. Changed Places: it hurts the dazed one as well.
	void FoeStruck(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit, const AActor* Causer);
}

// Meshes that a path moves about: knives, lamps, hooks and cords.
UCLASS()
class AGloamWickProp : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamWickProp* Make(UGloamSpellCaster* InCaster, const FVector& At);
	int32 Add(FName Mesh, const FLinearColor& Colour = FLinearColor::White, float Glow = -1.f, const FVector& Scale = FVector::OneVector);
	int32 AddCord(int32 Links);                                // returns the first
	void Put(int32 Index, const FVector& At, const FQuat& Turn = FQuat::Identity);
	void Show(int32 Index, bool bOn);
	void LayCord(int32 First, int32 Links, const FVector& From, const FVector& To, float Sag);
	USceneComponent* Part(int32 Index) const { return BodyJoints.IsValidIndex(Index) ? BodyJoints[Index].Get() : nullptr; }
};

// Second Shadow: a dark copy of the hero.
UCLASS()
class AGloamWickShadow : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamWickShadow* Rise(UGloamSpellCaster* InCaster, const FVector& At, const FVector& Facing);
	void Cut(const FVector& At, const FVector& Look, EGloamAct Act, float Seconds);
	void Leave();                                              // fades, then it is gone

private:
	UPROPERTY() TObjectPtr<UGloamBody> Figure;
};

UCLASS(Abstract)
class UGloamWickPath : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	static UClass* ClassFor(FName Id);                         // null when it is no path of the Wickblade

	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

	// The kit asks and tells.
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) { return false; }      // instead of the old skill
	virtual void Swung(const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Which) {}   // a blade cuts the air. Strike nobody in here
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt) {}            // nor in here
	virtual void FoeFell(AGloamCreature* Who) {}
	virtual void Dodged() {}
	virtual float HarmShare() const { return 1.f; }            // of what strikes the hero
	virtual float Pace() const { return 1.f; }
	virtual bool HoldsHero() const { return false; }

	float Gift = 1.f;                                          // damage of the cast that made what is there now: Never the Same

protected:
	virtual void Run(float DeltaTime) {}                       // every frame while the path is open, inside the credit of its skill
	virtual void Drop() {}                                     // remove everything made

	UGloamWickKit* Kit() const;
	FGloamWickWay Tune() const;                                // the numbers at the rank of now
	const FGloamLensEffect& Lens() const;
	float Long() const;                                        // what a Long lens makes of lengths and times that are not in the row
	float Wide() const;                                        // Broad
	bool HasLens() const;                                      // one that changes the element
	FGloamHit Blade(float Share) const;                        // in D. Inside Go
	FGloamHit Due(float Share) const;                          // the same later on, with the gift of the cast
	float Strike(AGloamCreature* Victim, const FGloamHit& Hit) const;
	bool IsKeptDown() const;                                   // the button of this skill
	bool InFlow() const;                                       // rank 10 of Wick Cut
	bool Lives() const;                                        // the hero does

	TArray<AGloamCreature*> Within(const FVector& Middle, const FVector& Way, float Reach, float Degrees) const;    // in an arc, in sight, nearest first
	AGloamCreature* Next(const FVector& At, float Reach, TFunctionRef<bool(const AGloamCreature*)> bSkip) const;    // the nearest in sight
	void Round(const FVector& At, float Radius, const FGloamHit& Main, float Others, AGloamCreature* First = nullptr) const;   // whole for the first, a share for the rest
	void Chill(const FVector& At, float Reach) const;
	void Flash(const FVector& At, float Radius, EGloamElement Element, float Strength) const;   // the look of a burst
	void ShowCut(int32 Turn, const FVector& Way, float Reach, float Degrees, EGloamElement Light, bool bCross) const;
	EGloamElement Shown(const FGloamHit& Hit) const;

	// Doors into the kit.
	int32 NextCut() const;                                     // 0..3, and moves the combo on
	void CrossNext() const;                                    // the next cut is the crossed one
	void NoLunge() const;
	FVector BladeWay(float Reach) const;
	bool OldStep(const FGloamSpellNumbers& Numbers, int32 Rank) const;
	void OldHook(const FGloamSpellNumbers& Numbers, int32 Rank) const;
	void Night(const FGloamSpellNumbers& Numbers, int32 Rank) const;
	bool NightSpent() const;                                   // the one sure blow is gone
	void EndNight() const;
	void Jump(const FVector& Spot, const FVector& Look) const;
	void Puff(const FVector& At) const;
	void Safe(float Seconds) const;
	void Sharp(float Seconds) const;
	void Meant(AGloamCreature* Who) const;                     // the next cuts are meant for him
	void Leap(const FVector& Way, float Length) const;         // the slide of Heel Turn
	bool SpareStep(float Cooldown) const;                      // Warm Shadow
	void FreeStep() const;                                     // Flicker Step is ready again
	void Bleed(AGloamCreature* Victim) const;                  // as the knives of Heel Turn do
	void NoteSwing(const FVector& From, const FVector& Way, float Reach, float Degrees) const;
	void Act(EGloamAct What, float Seconds, float Lands = 0.45f) const;

	// Parts of the hero that only friends may touch.
	FVector StickNow() const;
	bool CutPressed();                                         // the button of the basic attack went down since the last call
	void StopRush() const;

private:
	void Join();
	bool bCutDown = false;
};

// ---------------------------------------------------------------- Wick Cut

UCLASS()
class UGloamCrossedWicks : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Cut(int32 Turn, float Reach, int32 Rank, float Share, bool bLoud);

	TWeakObjectPtr<AGloamCreature> Deep;                       // the one foe
	int32 Bites = 0;
	float Kept = 0.f;
	float Glimmer = 0.f;
};

UCLASS()
class UGloamLongWick : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	TWeakObjectPtr<AGloamWickProp> Knives;
	FVector Swing = FVector::ForwardVector;
	float Reach = 320.f;
	float Half = 25.f;                                         // degrees to each side
	float Time = 1.f;                                          // 0..1 of the way out and back; 1: at rest
	int32 Turn = 0;
};

// ---------------------------------------------------------------- Flicker Step

UCLASS()
class UGloamTheWayBack : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return bOpen; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Return();

	TWeakObjectPtr<AGloamWickProp> Light;
	FVector Spot = FVector::ZeroVector;
	bool bOpen = false;
	bool bSoon = false;                                        // pressed too early
	bool bKept = false;                                        // the button has not been let go since
	float Age = 0.f;
	float Ends = 3.f;
	float Pulse = 0.f;
};

UCLASS()
class UGloamChangedPlaces : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void FoeFell(AGloamCreature* Who) override;
	void FoeStruck(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit, const AActor* Causer);

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FDazed
	{
		TWeakObjectPtr<AGloamCreature> Who;
		float Left = 1.f;
		float Beat = 0.f;
	};
	struct FFriendly                                           // a blow of a friend of his, which lands in the next frame
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FVector From = FVector::ZeroVector;
		float Amount = 0.f;
		EGloamElement Element = EGloamElement::Force;
	};
	TArray<FDazed> Dazed;
	TArray<FFriendly> Blows;
};

// ---------------------------------------------------------------- Lamp Toss

struct FGloamKickLamp
{
	enum class EStage : uint8 { Thrown, Lies, Flies, Home };

	TWeakObjectPtr<AGloamWickProp> Body;
	EStage Stage = EStage::Thrown;
	FVector At = FVector::ZeroVector;
	FVector From = FVector::ZeroVector;
	FVector To = FVector::ZeroVector;
	float Time = 0.f;                                          // in this stage
	float Left = 6.f;
	float Rest = 0.f;                                          // before it can be struck again
	float Pulse = 0.f;
	float Turn = 0.f;                                          // its place beside the hero, for Twin Wicks
	int32 Kicks = 0;
	bool bCameBack = false;
	bool bTwice = false;                                       // the next burst comes twice: Echo
};

UCLASS()
class UGloamKickedLamp : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Swung(const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Which) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Burst(const FVector& At, float Share);

	TArray<FGloamKickLamp> Lamps;
};

struct FGloamHungLamp
{
	TWeakObjectPtr<AGloamWickProp> Body;
	FVector At = FVector::ZeroVector;
	FVector From = FVector::ZeroVector;
	float Age = 0.f;
	float Ends = 4.5f;
	float Rest = 0.f;
	float Turn = 0.f;
	float Flare = 0.f;
	int32 Pool = 0;
	bool bTwice = false;
	bool bUnder = false;                                       // the hero is
};

UCLASS()
class UGloamHungLampPath : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FTongue
	{
		FVector From = FVector::ZeroVector;
		TWeakObjectPtr<AGloamCreature> Not;                    // who was struck
		float Wait = 0.f;
		float Share = 1.f;
	};
	void Lick(const FTongue& Flame);

	TArray<FGloamHungLamp> Lamps;
	TArray<FTongue> Tongues;
};

// ---------------------------------------------------------------- Heel Turn

UCLASS()
class UGloamKnivesHome : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return Knives.Num() > 0; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	enum class EStage : uint8 { Out, Stuck, Home };
	struct FKnife
	{
		int32 Part = 0;
		EStage Stage = EStage::Out;
		FVector At = FVector::ZeroVector;
		FVector Way = FVector::ForwardVector;
		float Room = 900.f;                                    // cm to fly
		TArray<TWeakObjectPtr<AGloamCreature>, TInlineAllocator<4>> Hurt;
	};
	void Call();

	TWeakObjectPtr<AGloamWickProp> Body;
	TArray<FKnife> Knives;
	bool bSoon = false;
	bool bKept = false;
	bool bCalled = false;
	float Age = 0.f;
	float Ends = 4.f;
	float Pulse = 0.f;
};

UCLASS()
class UGloamOverTheShoulder : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Dodged() override { bLeaping = false; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	bool bLeaping = false;
	FVector Last = FVector::ZeroVector;
	float Width = 200.f;
	int32 KnivesLeft = 0;                                      // foes that may still get some
	int32 More = 0;                                            // knives for each: Split, The Fourth Knife
	TWeakObjectPtr<AGloamCreature> Prey;
	TArray<TWeakObjectPtr<AGloamCreature>> Cut;
};

// ---------------------------------------------------------------- Gutter Out

UCLASS()
class UGloamLongDark : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt) override;
	virtual float Pace() const override;
	bool IsDark() const { return bDark; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Darken(float Seconds, int32 Rank);

	bool bDark = false;
	bool bSecond = false;                                      // the darkness after a kill is still to come
	bool bBroken = false;                                      // the first blow has landed
	bool bFelled = false;
	float Left = 0.f;
};

UCLASS()
class UGloamSecondShadow : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit, float Dealt) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FCopy
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FGloamHit Hit;
		float Wait = 0.12f;
	};
	void Lure() const;

	TWeakObjectPtr<AGloamWickShadow> Shadow;
	TArray<FCopy> Copies;
	uint64 LastFrame = 0;                                      // one foe of each blow
	float Left = 0.f;
	float Beat = 0.f;
	bool bOtherHand = false;
};

// ---------------------------------------------------------------- Hook and Pull

UCLASS()
class UGloamSwingLine : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override { return Stage != EStage::None; }
	virtual void Dodged() override { Drop(); }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	enum class EStage : uint8 { None, Out, Flies };
	void Land(bool bEarly);
	void Draw() const;

	TWeakObjectPtr<AGloamWickProp> Iron;
	TWeakObjectPtr<AGloamCreature> Held;
	EStage Stage = EStage::None;
	FVector Head = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	float Time = 0.f;
	int32 Spare = 1;                                           // uses that do not start the cooldown
	float SpareClock = 0.f;
};

UCLASS()
class UGloamTwoHooks : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FTied
	{
		TWeakObjectPtr<AGloamCreature> Who;
		float Health = 0.f;
		float Owed = 0.f;                                      // of the harm to the others
	};
	static constexpr int32 Links = 9;                          // of each chain
	void Tie(AGloamCreature* First);
	void Pull() const;
	void Crash();
	void Untie();

	TWeakObjectPtr<AGloamWickProp> Iron;
	TArray<FTied> Tied;
	bool bOut = false;
	FVector Head = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	FVector Meet = FVector::ZeroVector;
	float HalfWidth = 60.f;
	int32 Foes = 2;
	float CrashIn = 0.f;                                       // above 0: they fly together
	int32 Crashes = 0;
	float Left = 0.f;
	float Beat = 0.f;
};

// ---------------------------------------------------------------- Thousand Wicks

UCLASS()
class UGloamOneLongLine : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override { return bRuns; }
	virtual void Dodged() override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Finish();

	bool bRuns = false;
	bool bEnds = false;
	float Left = 0.f;
	FVector Heading = FVector::ForwardVector;
	FVector Drawn = FVector::ZeroVector;                       // the line has been drawn up to here
	TArray<FVector> Walked;
};

UCLASS()
class UGloamAllForOne : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsHeld() const override { return true; }
	virtual bool IsDone() const override { return !bDances; }
	virtual bool LetsBasic() const override { return false; }  // both hands are busy
	virtual float HoldCost(float DeltaTime) override;
	virtual void Released() override;
	virtual void Dodged() override;
	virtual float HarmShare() const override;
	virtual bool HoldsHero() const override { return bDances; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	void Cut();
	void LastCut();

	TWeakObjectPtr<AGloamCreature> Prey;
	bool bDances = false;
	bool bLast = false;                                        // the last cut is due
	bool bEmpty = false;                                       // no Flow was left
	bool bFree = false;                                        // Never the Same
	float Time = 0.f;
	float Beat = 0.f;
	int32 Cuts = 0;
};

// ---------------------------------------------------------------- Last Light

UCLASS()
class UGloamShortFuse : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FThrow                                              // what the lights of one cast share
	{
		int32 Hands = 0;
		bool bHeals = false;
	};
	struct FLight
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FVector At = FVector::ZeroVector;
		float Left = 1.6f;
		float Pulse = 0.f;
		int32 Stack = 1;
		int32 Trail = 0;
		TSharedPtr<FThrow> By;
	};
	bool Has(const AGloamCreature* Who) const;
	void Light(AGloamCreature* Who, const FVector& From, float Seconds, const TSharedPtr<FThrow>& By);
	void HandOn(const FVector& At, const TSharedPtr<FThrow>& By);
	void Burst(const FLight& Which);

	TArray<FLight> Lights;
};

UCLASS()
class UGloamSlowCandle : public UGloamWickPath
{
	GENERATED_BODY()

public:
	virtual bool Go(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return Candles.Num() > 0; }

protected:
	virtual void Run(float DeltaTime) override;
	virtual void Drop() override;

private:
	struct FCandle
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FVector At = FVector::ZeroVector;
		float Health = 0.f;
		float Gathered = 0.f;
		float Pulse = 0.f;
		int32 Trail = 0;
		bool bFull = false;
		bool bWild = false;                                    // nobody was left to sit on
	};
	float ShareOf(const FCandle& Each) const;                  // in D
	void Settle(FCandle& Each, AGloamCreature* Who, const FVector& From) const;
	void BlowOut();
	void Burst(const FCandle& Which, float Part);

	TArray<FCandle> Candles;
	bool bSoon = false;
	bool bKept = false;
	bool bTwice = false;
	bool bHeals = false;
	float Age = 0.f;
	float Ends = 8.f;
};
