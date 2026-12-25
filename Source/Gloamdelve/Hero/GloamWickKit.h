// The Wickblade: tempo. Quick cuts, one skill after another, never in the same place for long.
#pragma once

#include "GloamKit.h"
#include "Hero/GloamKitActors.h"
#include "GloamWickKit.generated.h"

class AGloamDouble;
class UGloamBody;
class UGloamWickPath;
enum class EGloamAct : uint8;

// The skills used lately, for Flow and for Never the Same. Needs no world.
struct FGloamSkillRow
{
	static constexpr int32 Needed = 5;

	// True when this skill differs from the one before it. The row keeps the longest run without a repeat.
	bool Note(EGloamSpell Spell)
	{
		const bool bOther = Spell != Last;
		Last = Spell;
		if (bOther)
		{
			const int32 Before = Row.Find(Spell);
			if (Before != INDEX_NONE)
			{
				Row.RemoveAt(0, Before + 1);
			}
			Row.Add(Spell);
		}
		return bOther;
	}
	int32 Length() const { return Row.Num(); }
	bool IsFull() const { return Row.Num() >= Needed; }
	void Spend() { Row.Reset(); }                              // the last one is still known
	void Forget()
	{
		Row.Reset();
		Last = EGloamSpell::None;
	}

private:
	TArray<EGloamSpell, TInlineAllocator<8>> Row;
	EGloamSpell Last = EGloamSpell::None;
};

UCLASS()
class UGloamWickKit : public UGloamKit
{
	GENERATED_BODY()

public:
	virtual void Setup(UGloamSpellCaster* InCaster) override;
	virtual void Begin(EGloamSpell Spell, float& OutLead, float& OutWhole) override;
	virtual bool Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Interrupted(EGloamSpell Spell) override;
	virtual void Step(float DeltaTime, uint32 Held) override;
	virtual void Reset() override;
	virtual bool BlocksMove() const override { return StandLeft > 0.f || SlideLeft > 0.f || CutsLeft > 0 || PathHolds(); }
	virtual float MoveFactor() const override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) override;
	virtual void Struck(AGloamCreature* Victim, EGloamSpell Which) override;
	virtual void FoeFell(AGloamCreature* Who) override;
	virtual void Dodged(const FVector& From) override;
	virtual float DamageFactor(EGloamSpell Spell) const override { return CastScale; }
	virtual float WalkWhileCasting(EGloamSpell Spell) const override;
	virtual float BuildFactor() const override;
	virtual bool IsFree(EGloamSpell Spell) const override;                   // Never the Same: the caster takes nothing for this one

	// Every blow of this class passes here before it lands: Gutter Out, Heel Turn at rank 10, Bleeding Light. True: a sure crit.
	bool Sharpen(AGloamCreature* Victim, FGloamHit& Hit);
	void Bleed(AGloamCreature* Victim, float PerBeat, int32 Beats);
	void Caught(AGloamCreature* Victim, const FVector& Way, int32 Rank);     // the hook has hold of someone too large to move
	void HookHome(const FVector& Way, int32 Rank);                           // whatever was hooked has met the hero

	// The second calling. A borrowed skill of a Wickblade counts as one more skill: Flow for the change, and Never the Same.
	void LentOpens(EGloamSpell Spell);                                       // right before it goes off
	void LentCloses(EGloamSpell Spell, bool bDone);                          // and right after
	bool IsBleeding(const AGloamCreature* Who) const;

	bool IsUnseen() const { return NightLeft > 0.f; }
	FString Describe() const;                                                // for the console
	static float FlowFactor(float Flow) { return 1.f + 0.004f * FMath::Max(Flow, 0.f); }

private:
	friend class UGloamWickPath;                                // the skill paths, in GloamWickPaths.*
	UGloamWickPath* PathOf(EGloamSpell Spell) const;            // null when the skill is as before
	bool PathHolds() const;
	void NoteBlow(const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Spell) const;    // a blade cuts the air
	UPROPERTY() TArray<TObjectPtr<UGloamWickPath>> Paths;       // those that are open; each enters and leaves by itself
	FGloamHit LastHit;                                          // between Landed and Struck
	float LastDealt = 0.f;

	struct FBleed
	{
		TWeakObjectPtr<AGloamCreature> Who;
		float PerBeat = 0.f;
		float Beat = 0.5f;
		int32 Beats = 0;
		int32 Stacks = 1;
	};
	struct FMark                                                // Last Light
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FVector At = FVector::ZeroVector;
		FGloamHit Hit;
		float Left = 4.f;
		float Seconds = 4.f;
		float Health = 0.f;
		float Taken = 0.f;
		float Pulse = 0.f;
		float Spread = 0.f;
		int32 Trail = 0;
		bool bHeals = false;
	};
	struct FPose
	{
		EGloamAct Act = static_cast<EGloamAct>(0);
		float Whole = 0.f;
		float Strike = 0.45f;
		bool bWaits = false;
	};

	void Soon(float Seconds, TFunction<void()> Do);             // like the caster's Later, but safe when the kit is gone
	float Pace() const;                                         // cast speed
	void Pose(EGloamAct Act, float Lead, float Whole);          // damage lands Lead seconds in
	EGloamElement Shown(const FGloamHit& Hit) const;            // plain steel is drawn as ember: the knives are lit
	FVector BladeAim(float Reach) const;                        // towards the foe just jumped at, else the aim
	void JumpTo(const FVector& Spot, const FVector& Look);
	void Smoke(const FVector& At) const;
	void NoteSkill(EGloamSpell Spell, float Flow);
	bool bLentFree = false;                                     // the borrowed skill that goes off now is the free one

	void Swing(const FGloamSpellNumbers& Numbers, int32 Rank);
	void CutOnce(int32 Turn, float Reach, int32 Rank);
	bool Flicker(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Lamps(const FGloamSpellNumbers& Numbers, int32 Rank);
	void HeelTurn(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Gutter(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Hook(const FGloamSpellNumbers& Numbers, int32 Rank);
	bool Flurry(const FGloamSpellNumbers& Numbers, int32 Rank);
	bool MarkFoes(const FGloamSpellNumbers& Numbers, int32 Rank);

	void StepSlide(float DeltaTime);
	void StepFlurry(float DeltaTime);
	void EndFlurry();
	void StepNight(float DeltaTime);
	void EndNight();
	void StepBleeds(float DeltaTime);
	void StepMarks(float DeltaTime);
	void Burst(const FMark& Which);

	// Wick Cut
	int32 Combo = 0;                                            // the cut that comes next, 0..3
	int32 CutNow = 0;
	float ComboLeft = 0.f;
	float LungeLeft = 0.f;
	float LungeReach = 170.f;

	// Moving
	float StandLeft = 0.f;
	float SafeLeft = 0.f;                                       // cannot be hurt
	float SlideLeft = 0.f;                                      // the leap of Heel Turn
	float SlideSeconds = 0.22f;
	float SlideLength = 420.f;
	FVector SlideWay = FVector::ForwardVector;
	TWeakObjectPtr<AGloamCreature> Fresh;                       // the foe just jumped at: the next cuts are meant for it
	float FreshLeft = 0.f;
	int32 SpareSteps = 1;                                       // Warm Shadow
	float SpareClock = 0.f;
	float SharpLeft = 0.f;                                      // Heel Turn at rank 10

	// Gutter Out
	float NightLeft = 0.f;
	float NightBeat = 0.f;
	float NightGain = 1.f;
	float NightHitLeft = 0.f;
	int32 NightHits = 0;
	int32 NightRank = 0;
	int32 NightTrail = 0;
	TWeakObjectPtr<AGloamDouble> Snuff;                         // what the foes still look for

	// Thousand Wicks
	int32 CutsLeft = 0;
	int32 CutsMade = 0;
	int32 FlurryRank = 0;
	int32 Missed = 0;
	float CutBeat = 0.f;
	float CutEvery = 0.12f;
	float FlurryRange = 500.f;
	float FlurryBurst = 260.f;
	FGloamHit FlurryHit;
	FGloamHit FlurryLast;
	TWeakObjectPtr<AGloamCreature> CutLast;
	FPose Waiting;                                              // the move of a skill that was pressed during the cuts

	TArray<FBleed> Bleeds;
	TArray<FMark> Marks;

	// Flow and keystones
	FGloamSkillRow Row;
	bool bFreeNext = false;
	float CastScale = 1.f;                                      // above 1 only inside the free cast of Never the Same
	float FlowGiven = 0.f;                                      // by hits, in the current quarter of a second
	float FlowBeat = 0.f;
	float FreePulse = 0.f;
	TMap<TWeakObjectPtr<AGloamCreature>, float> Bled;           // Bleeding Light: until when
	float Clock = 0.f;
	float TidyLeft = 1.f;
};

// ---------------------------------------------------------------- What it leaves in the world

struct FGloamLampPlan
{
	FVector Goal = FVector::ZeroVector;
	float Radius = 160.f;
	float Seconds = 2.f;
	float Turn = 0.f;                       // where on the circle a lamp starts that follows the hero, degrees
	bool bReturns = false;
	bool bFollows = false;                  // Twin Wicks
	FGloamHit Hit;
};

UCLASS()
class AGloamWickLamp : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamWickLamp* Toss(UGloamSpellCaster* InCaster, const FGloamLampPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	enum class EStage : uint8 { Out, Spin, Home };
	void Whirl(const FVector& At);

	FGloamLampPlan Plan;
	EStage Stage = EStage::Out;
	FVector Start = FVector::ZeroVector;
	FVector Spot = FVector::ZeroVector;
	float Flight = 0.25f;
	float Time = 0.f;
	float Beat = 0.f;
	float Age = 0.f;
	TArray<TWeakObjectPtr<AGloamCreature>> Singed;              // on the way home, each once
};

struct FGloamHookPlan
{
	FVector Direction = FVector::ForwardVector;
	float Length = 1000.f;
	float HalfWidth = 60.f;
	int32 Rank = 1;
	bool bMain = true;                      // only the first of several may pull the hero
	FGloamHit Hit;
};

UCLASS()
class AGloamWickHook : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamWickHook* Throw(UGloamSpellCaster* InCaster, const FGloamHookPlan& InPlan);
	virtual void Tick(float DeltaTime) override;

private:
	enum class EStage : uint8 { Out, Reel, Taut, Home };
	void Take(AGloamCreature* Victim);

	FGloamHookPlan Plan;
	EStage Stage = EStage::Out;
	FVector Head = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	TWeakObjectPtr<AGloamCreature> Held;
	float Time = 0.f;
	float Age = 0.f;
};

struct FGloamDoublePlan
{
	float Seconds = 1.5f;
	bool bLures = false;
	bool bShown = true;                     // false: only a wisp of smoke, for Gutter Out
	TWeakObjectPtr<AGloamCreature> Prey;    // with a blow of its own
	float StrikeAfter = 0.35f;
	FGloamHit Hit;
};

// A copy of the hero that stands still: Afterimage, Flicker Step at rank 10, and what Gutter Out leaves behind.
UCLASS()
class AGloamDouble : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamDouble* Leave(UGloamSpellCaster* InCaster, const FVector& At, const FVector& Facing, const FGloamDoublePlan& InPlan);
	virtual void Tick(float DeltaTime) override;
	void Stay(float Seconds) { Plan.Seconds = Age + FMath::Max(Seconds, 0.f); }

private:
	void Call();
	void Repeat();

	UPROPERTY() TObjectPtr<UGloamBody> Figure;
	FGloamDoublePlan Plan;
	float Age = 0.f;
	float CallBeat = 0.f;
	bool bStruck = false;
	bool bPosed = false;
	bool bFading = false;
};
