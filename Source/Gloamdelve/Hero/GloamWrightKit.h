// The Clockwright: patience. Machines do the fighting, the hero decides where.
#pragma once

#include "GloamKit.h"
#include "Hero/GloamMachine.h"
#include "Hero/GloamWrightWorks.h"
#include "GloamWrightKit.generated.h"

UCLASS()
class UGloamWrightKit : public UGloamKit
{
	GENERATED_BODY()

public:
	virtual void Setup(UGloamSpellCaster* InCaster) override;
	virtual void Begin(EGloamSpell Spell, float& OutLead, float& OutWhole) override;
	virtual bool Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime, uint32 Held) override;
	virtual void Reset() override;
	virtual void SheetChanged() override;
	virtual float WalkWhileCasting(EGloamSpell Spell) const override;
	virtual float BuildFactor() const override;
	virtual int32 CountMachines() const override;

	// Skill paths (trial of round four). These are in GloamPathSkillsWright.cpp; without a path open they change nothing.
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual float MoveFactor() const override;
	virtual float DamageFactor(EGloamSpell Spell) const override;
	virtual float HarmFactor(const AGloamCreature* Victim, EGloamSpell Which) const override;
	virtual void Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt) override;
	FGloamWrightWorks Works;

	static constexpr int32 MostMachines = 6;
	static constexpr int32 MostWithBench = 9;                   // Master's Bench
	static constexpr int32 MostLent = 4;                        // as a second calling; three more with the bench here too
	int32 MachineLimit() const;
	static float CommonCentreFactor(int32 Standing) { return 1.f + 0.04f * FMath::Max(Standing, 0); }

	// The machines call these.
	bool IsOverwound() const { return OverLeft > 0.f; }
	AGloamCreature* Favourite(const FVector& From, float Range) const;       // what the hero hit last, if it can be reached
	AGloamCreature* PreyFor(const FVector& From, float Range) const;         // the favourite, else the nearest that is awake
	void Hurt(AGloamCreature* Victim, const FGloamHit& Hit);                 // a blow of a machine; a kill gives Tension
	void HurtRound(const FVector& At, float Radius, const FGloamHit& Hit);
	void NoteKill(const AGloamCreature* Victim);                             // for blows that go another way: gives Tension if it fell
	bool StaysAgain() const;                                                 // Second Shift

	// The second calling (Hero/GloamSecondHand.*). These are in GloamSecondHand.cpp.
	void SendAt(AGloamCreature* Foe, float Seconds, const AActor* Thing = nullptr);     // that machine, or all of them, take this foe first
	AGloamCreature* SentAt(const AActor* Thing, const FVector& From, float Range) const;
	void Working(TArray<AActor*>& Out) const;                                // what stands or walks now, oldest first; without mice
	static void MendThing(AActor* Thing, float Share);                       // health and time
	TArray<AActor*> Hammered(const FVector& Feet, const FVector& Way, float Reach, float Degrees, float Share);     // mends what a swing meets. In GloamForgeHand.cpp
	void DropMouse(const FVector& At);                                       // Spare Parts
	void FoldAll();                                                          // for the console
	FString Describe() const;                                                // for the console

private:
	friend class UGloamWrightPath;                              // builds, winds and folds as the kit does
	struct FSlot
	{
		TWeakObjectPtr<AActor> Thing;
		EGloamMachine Kind = EGloamMachine::Turret;
	};
	struct FLink
	{
		TWeakObjectPtr<AGloamCoil> From;
		TWeakObjectPtr<AGloamCoil> To;
		int32 Look = 0;                                         // handle of the chain that is drawn
	};
	struct FStray                                               // the weak arc of a post that no other post is joined to
	{
		TWeakObjectPtr<AGloamCoil> From;
		TWeakObjectPtr<AActor> To;                              // another machine, or the hero
		int32 Look = 0;
	};

	static bool IsWorking(const AActor* Thing);
	static void FoldThing(AActor* Thing);
	static void WindThing(AActor* Thing, float Seconds);
	void Soon(float Seconds, TFunction<void()> Do);
	void Add(AActor* Thing, EGloamMachine Kind);                // folds the oldest when there are too many
	FGloamHit MachineHit(EGloamSpell Spell, float Share = 1.f) const;        // with the companion bonus
	bool SpendTight();                                          // Tight Spring: true once when the gauge is full
	FVector PlaceFor(int32 Index, int32 Count, float Apart) const;           // in front of the hero, side by side
	template <typename T> void Stand(FGloamMachinePlan Plan, int32 Count, float Apart);

	void Rivet(const FGloamSpellNumbers& Numbers, int32 Rank);
	void RivetHit(AGloamCreature* Victim, const FVector& At, int32 Rank);
	void Turrets(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Mice(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Posts(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Overwind(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Engines(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Magnet(const FGloamSpellNumbers& Numbers, int32 Rank);
	void Orrery(const FGloamSpellNumbers& Numbers, int32 Rank);

	void StepWeb(float DeltaTime);                              // the arcs between posts
	void TidyWeb();                                             // ends the arcs of what has folded up, at once
	void WeaveWeb();
	void WeaveStrays(const TArray<AGloamCoil*, TInlineAllocator<12>>& Standing);
	void WeaveTraps(const TArray<AGloamCoil*, TInlineAllocator<12>>& Standing);        // Trap Wright: snares and nets are posts too
	void TidyTraps(bool bAll);
	void BeatTraps(TArray<AGloamCreature*>& Victims, float HalfWidth, EGloamElement Element);
	bool HasTrapArc(const AGloamCoil* Post) const { return TrapArcs.ContainsByPredicate([Post](const FStray& Each) { return Each.From.Get() == Post; }); }
	void ClearWeb();
	void BeatWeb();
	void EndOverwind();

	TArray<FSlot> Machines;                                     // oldest first
	TArray<FLink> Web;
	TArray<FStray> Strays;
	TArray<FStray> TrapArcs;
	struct FOrder
	{
		TWeakObjectPtr<const AActor> Thing;                     // null: all of them
		TWeakObjectPtr<AGloamCreature> Foe;
		double Until = 0.0;
		bool bAll = false;
	};
	TArray<FOrder> Orders;                                      // a handful; the newest counts
	float WebBeat = 0.f;
	float WeaveLeft = 0.f;

	TWeakObjectPtr<AGloamCreature> Liked;                       // the last foe that a rivet hit
	float LikedLeft = 0.f;
	TMap<TWeakObjectPtr<AGloamCreature>, int32> Stuck;          // rivets in each foe
	int32 RivetHits = 0;
	int32 NextWound = 0;

	float OverLeft = 0.f;
	float OverBeat = 0.f;
	float OverRadius = 0.f;                                     // rank 10: size of the bursts at the end
	FGloamHit OverHit;
	float TidyLeft = 1.f;
	TWeakObjectPtr<AGloamPlanets> Sky;
};
