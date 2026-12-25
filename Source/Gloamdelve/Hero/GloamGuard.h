// TRIAL (plan 3.5), console switch Gloam.Trial.Guard, off by default. Two answers to foes that fight better:
//   A late dodge. A dodge in the last 0.18 s before a blow would have landed slows foes and what they threw to 40% for 0.7 s
//   (never the hero), and the next blow of the hero does 60% more.
//   A stagger bar for large foes, under their health. Heavy blows fill it, it drains slowly, and when it is full they stand
//   open for 2.5 s and take 35% more.
// While the switch is off UGloamGuard::Get gives null and every function of the namespace GloamGuard does nothing.
#pragma once

#include "CoreMinimal.h"
#include "GloamTypes.h"
#include "Layout/SlateRect.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamGuard.generated.h"

class AActor;
class AGloamCreature;
class AGloamFoe;
class AGloamWizard;
class FGloamGui;

// ---------------------------------------------------------------- Rules, without a world

namespace GloamGuardRules
{
	inline constexpr float LateDodge = 0.18f;           // seconds between the press and the blow
	inline constexpr float SlowPace = 0.4f;
	inline constexpr float SlowSeconds = 0.7f;
	inline constexpr float AnswerMore = 0.6f;
	inline constexpr float AnswerHolds = 3.f;           // seconds in which the next blow has to begin
	inline constexpr float SwingSeconds = 0.2f;         // all that one skill strikes within this counts as one blow

	inline constexpr float OpenSeconds = 2.5f;
	inline constexpr float OpenMore = 0.35f;
	inline constexpr float CloseSeconds = 4.f;          // after that the bar takes nothing for a while
	inline constexpr float CalmSeconds = 2.f;           // without a heavy blow, before it drains
	inline constexpr float DrainPerSecond = 0.05f;
	inline constexpr float LargeHealth = 90.f;          // health at floor 1 from which a common foe is a large one
	inline constexpr float HeroBody = 32.f;

	bool Covers(const FVector& Spot, const FVector& From, const FVector& To, float HalfWidth);   // a circle when From is To
	float WeightOf(float Multiple, bool bHeavy, bool bCrit);     // share of a common foe's bar. Multiple: of a plain blow of the weapon
	float Toughness(bool bElite, bool bBoss);
}

// Where the hero stood when a dodge began, and whether a blow has landed there since.
struct FGloamLateDodge
{
	FVector Spot = FVector::ZeroVector;
	float Since = 100.f;
	bool bSpent = true;
	float Extra = 0.f;                                  // seconds more, from a mark

	void Begin(const FVector& At) { Spot = At; Since = 0.f; bSpent = false; }
	void Step(float DeltaTime) { Since += DeltaTime; }
	bool IsOpen() const { return !bSpent && Since <= GloamGuardRules::LateDodge + Extra; }
	bool Take();                                        // true once for each dodge
};

// The heavier blow after a late dodge. It belongs to a skill that goes off after it, not to a shot that was in the air already.
struct FGloamAnswer
{
	float Left = 0.f;
	float SwingLeft = 0.f;
	bool bUnderWay = false;
	EGloamSpell With = EGloamSpell::None;

	void Ready();
	void Began(EGloamSpell Spell);
	float Factor(EGloamSpell Spell, bool bLoud);        // of the damage; uses the answer up. Loud: a blow and not the beat of a pool
	void Step(float DeltaTime);
};

struct FGloamStaggerBar
{
	float Fill = 0.f;                                   // 0..1
	float OpenLeft = 0.f;
	float RestLeft = 0.f;
	float Calm = 0.f;

	bool Add(float Weight, float Tough);                // true: full just now
	void Step(float DeltaTime);
	bool IsOpen() const { return OpenLeft > 0.f; }
	float Taken() const { return IsOpen() ? 1.f + GloamGuardRules::OpenMore : 1.f; }
};

// ---------------------------------------------------------------- In the world

UCLASS()
class UGloamGuard : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamGuard* Get(const UObject* WorldContext);      // null while the switch is off
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	void DodgeBegan(const FVector& From);
	void BlowLanded(const FVector& From, const FVector& To, float HalfWidth, bool bNeedSight);
	void BlowPassed();                                         // it reached the hero while nothing could hurt him
	void SkillWentOff(EGloamSpell Spell);
	float AnswerFor(EGloamSpell Spell, const FGloamHit& Hit, const AGloamCreature& Victim);

	float Weigh(AGloamFoe& Foe, const FGloamHit& Hit, float Amount);    // fills the bar; returns the damage that is done
	void DoorStruck(AGloamFoe& Holder, const FGloamHit& Hit);
	const FGloamStaggerBar* BarOf(const AGloamFoe& Foe) const;          // null for foes that have none
	static bool IsLarge(const AGloamFoe& Foe);

	void KeepMark(int32 Handle);                               // a warning of a foe: it runs as slowly as its foe does
	float MarkPace(int32 Handle) const;

	// For the console and the tours.
	void DodgeForMe(int32 Times) { Dodges = Times; }
	void FillBars(float Share);
	void Reward();

private:
	void WatchBodies();
	void Credit();
	void SlowAll();
	void FreeAll();
	void StepBars(float DeltaTime);
	void DodgeLate(AGloamWizard& Hero);
	void Fill(AGloamFoe& Foe, float Weight);
	float MultipleOf(const FGloamHit& Hit) const;

	FGloamLateDodge Late;
	FGloamAnswer Answer;
	TMap<TWeakObjectPtr<AGloamFoe>, FGloamStaggerBar> Bars;
	TMap<TWeakObjectPtr<AActor>, FVector> Places;              // of what may run into the place the hero left
	TArray<TWeakObjectPtr<AActor>> Slowed;
	TArray<int32> Marks;                                       // the last few warnings that belong to foes
	float SlowLeft = 0.f;
	float ShineLeft = 0.f;
	float StarsLeft = 0.f;
	int32 Dodges = 0;
	bool bHintShown = false;
};

// What the rest of the game calls, one line in each place.
namespace GloamGuard
{
	bool IsOn();
	void DodgeBegan(const AGloamWizard& Hero, const FVector& From);
	void BlowPassed(const AGloamWizard& Hero);
	void BlowLanded(const UObject* WorldContext, const FVector& From, const FVector& To, float HalfWidth, bool bNeedSight);
	int32 OwnMark(const AGloamFoe& Foe, int32 Handle);         // gives the handle back
	float DrawBar(FGloamGui& G, const FSlateRect& Health, const AGloamFoe& Foe);        // returns the height it took below the health bar
}
