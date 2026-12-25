// The second calling in play (Docs/DESIGN_V4.md, 3.2 to 3.6): which hand is up, the tool of light, and the twenty knots.
// Which skills are borrowed and what they cost is decided in Rules/GloamCalling.h. The kit that lends them is run by the caster.
#pragma once

#include "GloamTypes.h"
#include "Components/ActorComponent.h"
#include "GloamSecondHand.generated.h"

class AGloamCreature;
class AGloamWizard;
class UGloamHarrierKit;
class UGloamSpellCaster;
class UGloamWardenKit;
class UGloamWickKit;
class UGloamWrightKit;
class USceneComponent;
class UStaticMeshComponent;
struct FGloamBarbPlan;

// Rules without a world, so that the tests can hold them.
namespace GloamSecondHandRules
{
	inline constexpr float ShortPress = 0.25f;             // L3 let go before this turns the hand, held longer it shows the map
	inline constexpr float HoundAfter = 6.f;               // a borrowed hound stays this long after Hound Call has ended
	inline constexpr float RememberFor = 8.f;              // a foe is known as struck by a borrowed skill for this long
	inline constexpr float PulledFor = 4.f;                // Burning Anchor
	inline constexpr float QuickFor = 1.5f;                // Quiet Lantern
	inline constexpr float QuickRate = 1.4f;
	inline constexpr float FillShare = 1.6f;               // Lamplit Bell without a path
	inline constexpr int32 FillCount = 3;                  // and with one: seals or moths
	inline constexpr float FlowShare = 0.6f;               // "60 Flow" with any gauge
	inline constexpr float NearShot = 250.f;               // Deck Hunter
	inline constexpr float WardReach = 300.f;              // Orrery Keeper
	inline constexpr float MendReach = 400.f;              // Ironmonger
	inline constexpr float MendShare = 0.15f;
	inline constexpr float CopyShare = 0.2f;               // Sky Mender
	inline constexpr int32 CrowdOf = 3;                    // Tide Bell
	inline constexpr float CrowdGift = 10.f;
	inline constexpr float StaggerMore = 20.f;             // Pier Warden

	enum class EPeek : uint8 { None, Turn, Open, Close };

	// L3 from level 30 on: a short press is one thing, a long one another.
	struct FPeekClock
	{
		EPeek Step(bool bPressed, bool bHeld, float DeltaTime);
		bool Hurry();                                      // a skill button goes down before L3 is let go: it was meant as a turn. True: turn now
		void Forget() { bWaits = false; bOpen = false; For = 0.f; }

	private:
		float For = 0.f;
		bool bWaits = false;
		bool bOpen = false;
	};

	bool Answers(FName PathId);                            // the path has one second press that waits for its button
	int32 MachineLimit(bool bSecond, bool bBench);         // Clockwright: 6, or 4 when lent; three more with the Master's Bench
	bool IsFull(float Gauge, float Most, float Share);     // "60 Flow" asked of whatever gauge there is
	bool Reaches(const FVector& From, const FVector& Way, float Reach, float Degrees, const FVector& Spot, float Size);    // a sweep meets a thing

	struct FTool
	{
		EGloamSpell Spell = EGloamSpell::None;
		const TCHAR* Mesh = nullptr;
		bool bRight = true;
		FVector Shift = FVector::ZeroVector;               // where the fist holds it, as in the list of held things in GloamBody.cpp
	};
	const FTool* ToolOf(EGloamSpell Spell);                // null: nothing is held for it
}

UCLASS()
class UGloamSecondHand : public UActorComponent
{
	GENERATED_BODY()

public:
	UGloamSecondHand();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;     // only while a tool of light is out
	static UGloamSecondHand* Get(const AGloamWizard* Who);
	static UGloamSecondHand* Of(const UGloamSpellCaster* Caster);

	// ---- For the interface. Button: 0 to 4 are X, Y, RB, LB, LT. Place: 0 to 2 are X, Y, RB.
	bool IsUp() const { return bUp; }                      // the borrowed skills are on X, Y and RB
	void Turn();                                           // waits until a held skill has ended
	FSimpleMulticastDelegate OnTurned;
	EGloamSpell Shown(int32 Button) const;                 // what that button casts now
	EGloamSpell Hidden(int32 Place) const;                 // what it casts in the other hand; None without a second calling
	bool WaitsForAgain(int32 Place) const;                 // the hidden skill there waits for its second press, and the button does that first
	bool IsReady() const { return Second != EGloamHeroClass::Count; }      // there is a second hand to turn to
	bool IsBorrowed(EGloamSpell Spell) const;

	// ---- The wizard and the caster call these.
	void HeroChanged();                                    // after SetHeroClass; also makes the second kit
	void Reset();
	void Step(float DeltaTime);
	uint32 Sift(uint32 Held);                              // without the buttons that were down when the hand turned or that answered an "again"
	EGloamSpell OnBit(int32 Bit) const;                    // None: the own skill
	bool PressAgain(int32 Bit);                            // true: the press belonged to the hidden hand
	float RateOf(EGloamSpell Spell) const;                 // on the cast speed: Quiet Lantern
	float LoadOf(EGloamSpell Spell) const;                 // on the damage: Lamplit Bell without a path
	void Began(EGloamSpell Spell);                         // the wind-up has started
	void Opens(EGloamSpell Spell);                         // right before the blow
	void Closes(EGloamSpell Spell, bool bDone, float Paid);        // and right after it
	bool Sharpen(AGloamCreature& Victim, FGloamHit& Hit, EGloamSpell Which);           // before a blow lands; true: a sure crit
	void Struck(AGloamCreature& Victim, const FGloamHit& Hit, EGloamSpell Which);      // it has landed

	// ---- The kits and what they left in the world call these. Each does nothing unless its pair is the hero's.
	static bool Fletch(UGloamSpellCaster* Caster, const FGloamBarbPlan& Plan, FGloamBarbPlan& OutChanged);     // true: shoot the changed one
	static int32 TakeFill(const UGloamSpellCaster* Caster, int32 Usual);           // seals or moths that come now
	static void MaulMet(const UGloamSpellCaster* Caster, const FVector& From, const FVector& Way, float Reach, float Degrees);
	static void CutAir(const UGloamSpellCaster* Caster, const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Which);
	static void Bitten(const UGloamSpellCaster* Caster, AGloamCreature* Victim);
	static void MachineEnded(const UGloamSpellCaster* Caster, const FVector& At);
	static float AfterWard(const UGloamSpellCaster* Caster, const AActor& Machine, FGloamHit& Hit, float Amount);
	static int32 HoundsThatCount(const UGloamSpellCaster* Caster);
	static bool TrapsCount(const UGloamSpellCaster* Caster);
	static float WalkShare(const UGloamSpellCaster* Caster);       // what the borrowed skills make of the speed

	FString Describe() const;                              // for the console

private:
	struct FKnown                                          // a foe that a borrowed skill has struck, or that the hero has pulled
	{
		TWeakObjectPtr<AGloamCreature> Who;
		float LentUntil = -1.f;
		float PulledUntil = -1.f;
		bool bPaid = false;                                // Snare and Star: once for each hold
	};

	bool Has(EGloamHeroClass A, EGloamHeroClass B) const { return First == A && Second == B; }
	AGloamWizard* Me() const;
	UGloamSpellCaster* Mine() const;
	UGloamWrightKit* Wright() const;
	bool Waits() const;                                    // a held skill runs or is about to
	bool HasPath(EGloamSpell Spell) const;
	bool IsHeldByLent(const AGloamCreature& Who) const;
	FKnown& Know(AGloamCreature& Who);
	const FKnown* Knows(const AGloamCreature& Who) const;
	void TurnNow(bool bByItself);
	void Sign(const FVector& At, EGloamElement Element, float Size = 90.f);         // a knot has worked: one small sign
	void ShowTool(EGloamSpell Spell, float Seconds);

	void HideTool();
	void CopyBySky(EGloamSpell Spell);
	void MendAll();

	EGloamHeroClass First = EGloamHeroClass::Wizard;
	EGloamHeroClass Second = EGloamHeroClass::Count;       // Count: no second hand
	bool bUp = false;
	bool bWish = false;                                    // turn as soon as the held skill has ended
	bool bBack = false;                                    // the option: one borrowed skill has gone off
	uint32 Swallowed = 0;

	float Clock = 0.f;
	float SignRest = 0.f;
	int32 Worked = 0;                                      // how often a knot has done something, for the console

	TArray<FKnown> Known;
	bool bFilled = false;                                  // Lamplit Bell
	float QuickLeft = 0.f;                                 // Quiet Lantern
	EGloamSpell PaidFor = EGloamSpell::None;               // Snare and Star: the last own spell and what it cost
	float PaidCost = 0.f;
	float Owed = 0.f;                                      // the half that comes back, a frame after the cost was taken
	bool bGoingOff = false;                                // between Opens and Closes of an own spell: its cost is not known yet
	bool bHalfDue = false;
	bool bLoud = false;                                    // Loud Shadow: the gauge was full enough when the borrowed skill went off
	EGloamSpell Three[3] = {};                             // the borrowed skills as they were, to notice another choice
	TArray<TWeakObjectPtr<AGloamCreature>> Crowd[3];       // Tide Bell: whom the last cast of each borrowed skill has struck
	bool bCrowdPaid[3] = { false, false, false };
	bool bDodgePaid = false;                               // Deck Hunter: once for each borrowed cast
	EGloamElement NextElement = EGloamElement::Count;      // Storm Fletcher
	float NextLeft = 0.f;
	float SureLeft = 0.f;                                  // Night Poacher
	float CutRest = 0.f;                                   // Clock Cutter

	UPROPERTY() TObjectPtr<USceneComponent> ToolJoint;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Tool;
	FName ToolMesh;
	float ToolAge = 0.f;
	float ToolSeconds = 0.f;
	bool bToolRight = true;
	bool bOwnHidden = false;                               // the own weapon is out of sight while the tool is there
};
