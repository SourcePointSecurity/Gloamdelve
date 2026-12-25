// The two paths of each of the Clockwright's eight skills. Numbers, names and sums are in Rules/GloamPathsWright.*, what the
// machines ask in between is in Hero/GloamWrightWorks.h.
//
// (Not called after the file in Rules: two .cpp files of one name in a module stop the build.)
//
// Everything that a path builds stands in the kit's own list, so that limits, Overwind, Common Centre and the console count it.
// A machine keeps the plain hit of its skill in its plan and takes its share when it strikes. That is why One Great Turn can
// make another one of any kind from nothing but its plan.
#pragma once

#include "Hero/GloamMachine.h"
#include "Hero/GloamPathSkills.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamPathSkillsWright.generated.h"

class AGloamFoe;
class AGloamFoeShot;
class UGloamWrightKit;
struct FGloamWrightWorks;

// What all of them share.
UCLASS(Abstract)
class UGloamWrightPath : public UGloamPathSkill
{
	GENERATED_BODY()

public:
	static UClass* ClassOf(FName Id);                          // null for the paths of other classes
	static int32 GrowthOf(const UObject* Context, EGloamSpell Spell);      // learned ranks above six, without gear: k of the design

protected:
	// The parts of the kit that are private. A friend is not a friend of those who come after it, so they are all here.
	UGloamWrightKit* Kit() const;
	FGloamWrightWorks* Works() const;
	FGloamHit MachineHit(float Share = 1.f) const;
	void Add(AActor* Thing, EGloamMachine Kind) const;
	bool SpendTight() const;
	void RivetHit(AGloamCreature* Victim, const FVector& At, int32 Rank) const;
	TArray<AActor*> Working() const;                            // every machine that works, oldest first
	void MakeNewest(AActor* Thing) const;
	static bool IsWorking(const AActor* Thing);
	static void FoldThing(AActor* Thing);
	static void MendThing(AActor* Thing, float AtLeast);        // mends it, and gives it this many seconds at least
	static void GiveTime(AGloamMachine* Thing, float Seconds);
	AActor* MakeAnother(const AActor* Like, const FVector& At, float Seconds) const;
	static void Lead(AGloamEngine* Boiler, AGloamCreature* Prey);
	static void Halt(AGloamEngine* Boiler, bool bHeld);         // stands still and does nothing by itself

	int32 K() const { return GrowthOf(Caster, Row.Spell); }
	const FGloamLensEffect& Lens() const;
	FGloamMachinePlan PlanOf(EGloamMachine Kind, const FGloamSpellNumbers& Numbers, int32 Rank) const;
	void Stand(UClass* Kind, FGloamMachinePlan Plan, int32 Count, float Apart) const;     // in front of the hero, side by side
	template <typename T> TArray<T*> Those() const;             // machines of one class, oldest first
};

// ---------------------------------------------------------------- Rivet Shot

UCLASS()
class UGloamSignalRivet : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	void Mark(AGloamCreature* Foe, float Seconds);
	void Strike(AGloamCreature* Victim, const FVector& At, int32 Rank);

	TWeakObjectPtr<AGloamCreature> Marked;
	FVector LastAt = FVector::ZeroVector;
	float Left = 0.f;
	int32 Look = 0;
};

UCLASS()
class UGloamHotHandful : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

// ---------------------------------------------------------------- Spitter Turret

// Something thrown in a high arc. It strikes nobody on its way; Land does what it does where it comes down.
UCLASS()
class AGloamWrightShell : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static void Lob(UGloamSpellCaster* InCaster, const FVector& From, const FVector& To, float Seconds, float Height, FName Mesh, float Size,
		EGloamElement Element, TFunction<void(const FVector& /*At*/)> InLand);
	virtual void Tick(float DeltaTime) override;

private:
	TFunction<void(const FVector&)> Land;
	FVector Start = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	float Time = 0.f;
	float Whole = 1.f;
	float High = 300.f;
	bool bDown = false;
};

UCLASS()
class AGloamShoulderTurret : public AGloamMachine
{
	GENERATED_BODY()

public:
	bool bSteered = true;                                       // the player aims; else it looks for itself. Kept by the path

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override;

private:
	AGloamCreature* Pick() const;
	void Shoot(const FVector& Way);

	float ShotLeft = 0.1f;
	float Recoil = 0.f;
	int32 Shots = 0;
};

UCLASS()
class UGloamShoulderTurretPath : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
};

UCLASS()
class AGloamMortar : public AGloamMachine
{
	GENERATED_BODY()

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override;

private:
	AGloamCreature* Pick() const;
	void Fire(const FVector& To);

	float ShotLeft = 0.2f;
	float Recoil = 0.f;
};

UCLASS()
class UGloamMortarPath : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

// ---------------------------------------------------------------- Clockwork Mice

UCLASS()
class AGloamGnawer : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamGnawer* Let(UGloamSpellCaster* InCaster, const FGloamMousePlan& InPlan, bool bInBursts);
	virtual void Tick(float DeltaTime) override;
	AGloamCreature* Bitten() const { return bHangs ? Prey.Get() : nullptr; }

private:
	void Look();
	void Bite();
	void Burst();

	FGloamMousePlan Plan;
	TWeakObjectPtr<AGloamCreature> Prey;
	FVector Heading = FVector::ForwardVector;
	float Age = 0.f;
	float LookLeft = 0.f;
	float Beat = 0.f;
	int32 Bites = 0;
	bool bHangs = false;
	bool bBursts = false;
};

UCLASS()
class UGloamGnawersPath : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;                // slows whom they hang on
	virtual void Clear() override { Mice.Reset(); }

private:
	TArray<TWeakObjectPtr<AGloamGnawer>> Mice;
};

// A mouse that waits. When it runs, an ordinary mouse takes its place.
UCLASS()
class AGloamWaitingMouse : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamWaitingMouse* Sit(UGloamSpellCaster* InCaster, const FVector& At, const FVector& Facing, float Seconds, bool bInReturns);
	virtual void Tick(float DeltaTime) override;
	bool Waits() const { return !bHome && !IsActorBeingDestroyed(); }

private:
	float Age = 0.f;
	float Stays = 18.f;
	bool bReturns = false;
	bool bHome = false;
};

UCLASS()
class UGloamParadePath : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	TArray<TWeakObjectPtr<AGloamWaitingMouse>> Waiting;         // oldest first
	TMap<TWeakObjectPtr<AGloamCreature>, int32> Sent;           // mice under way to each foe, so that one small foe does not draw all
	float LookLeft = 0.f;
	float ForgetLeft = 0.f;
};

// ---------------------------------------------------------------- Coil Post

UCLASS()
class AGloamBeltPost : public AGloamMachine
{
	GENERATED_BODY()

public:
	void Flare() { Flash = 1.f; }
	const FGloamMachinePlan& GetPlan() const { return Plan; }

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;

private:
	float Flash = 0.f;
};

UCLASS()
class UGloamLiveBelt : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	struct FLine
	{
		TWeakObjectPtr<AGloamBeltPost> Post;
		int32 Look = 0;
	};
	void Beat();
	void Weave();

	TArray<FLine> Lines;
	float BeatLeft = 0.f;
	float WeaveLeft = 0.f;
};

UCLASS()
class AGloamJarPost : public AGloamMachine
{
	GENERATED_BODY()

public:
	void Fill(float Seconds) { Stood += Seconds; }
	bool IsFull() const;
	float Full() const;                                         // seconds until it holds no more
	bool LetGo();                                               // true: it was the last time, and it folds up
	void GoTwice() { bTwice = true; }                           // Echo

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override { LetGo(); }

private:
	float Stood = 0.f;
	int32 Bursts = 0;
	bool bTwice = false;
	bool bShone = false;
};

UCLASS()
class UGloamStormJar : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	void LetAllGo();

	float SinceLaid = 10.f;
	float HearLeft = 0.f;
	bool bKept = false;                                         // the button is still down since the last press
};

// ---------------------------------------------------------------- Overwind

UCLASS()
class UGloamGreatTurn : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override { return Left > 0.f; }
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	AActor* Meant() const;
	void Bang();

	TWeakObjectPtr<AActor> Wound;
	FVector LastAt = FVector::ZeroVector;
	float Left = 0.f;
	float Puff = 0.f;
};

UCLASS()
class UGloamWindTheMaker : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool IsBusy() const override { return Left > 0.f; }
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	void Wake(bool bQuick);

	float Left = 0.f;
	float Puff = 0.f;
};

// ---------------------------------------------------------------- Walking Engine

UCLASS()
class UGloamStandingGuard : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	TArray<TWeakObjectPtr<AGloamEngine>> Mine;
	float ThinkLeft = 0.f;
};

UCLASS()
class UGloamWoundToRun : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	struct FRun
	{
		TWeakObjectPtr<AGloamEngine> Boiler;
		FVector Way = FVector::ForwardVector;
		float Flown = 0.f;
		float Length = 0.f;                                     // 0: it stands or fights
		TArray<TWeakObjectPtr<AGloamCreature>> Struck;
		TArray<TWeakObjectPtr<AGloamCreature>> Carried;
	};
	void Go();
	bool StepRun(FRun& Run, float DeltaTime);                   // false once it is over

	TArray<FRun> Runs;
	float Rest = 0.f;
	bool bSoon = false;
};

// ---------------------------------------------------------------- Magnet Crank

UCLASS()
class AGloamTurnedPole : public AGloamMachine
{
	GENERATED_BODY()

public:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override;

private:
	void SlowShots();
	void FreeShots();

	TMap<TWeakObjectPtr<AGloamFoeShot>, float> Shots;           // and when each came in
	TSet<TWeakObjectPtr<AGloamCreature>> Pressed;
	float Beat = 0.4f;
	float Turn = 0.f;
};

UCLASS()
class UGloamTurnedPolePath : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
};

UCLASS()
class AGloamIronHeart : public AGloamMachine
{
	GENERATED_BODY()

public:
	void Sit(AGloamCreature* InHost) { Host = InHost; }
	AGloamCreature* GetHost() const { return IsWorking() ? Host.Get() : nullptr; }

protected:
	virtual void Build() override;
	virtual void Work(float DeltaTime, float Rate) override;
	virtual void Farewell() override;

private:
	TWeakObjectPtr<AGloamCreature> Host;
	float Beat = 0.3f;
	bool bJumped = false;
};

UCLASS()
class UGloamHeartOfIron : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;
};

// ---------------------------------------------------------------- Great Orrery

UCLASS()
class AGloamPathSky : public AGloamKitThing
{
	GENERATED_BODY()

public:
	static AGloamPathSky* Raise(UGloamSpellCaster* InCaster, const FGloamPlanetPlan& InPlan, float InShare, bool bInFixed);
	virtual void Tick(float DeltaTime) override;
	int32 Take(FVector& OutAt);                                 // one planet leaves its ring: how many were there before. 0: none is left
	int32 Has() const;
	float Radius() const { return Plan.Radius; }
	void End();

private:
	struct FBall
	{
		float Ring = 200.f;
		float Angle = 0.f;
		float Speed = 200.f;
		FVector At = FVector::ZeroVector;
		TMap<TWeakObjectPtr<AGloamCreature>, float> Rest;
		bool bGone = false;
	};
	void Fall();

	FGloamPlanetPlan Plan;
	TArray<FBall> Balls;
	float Share = 1.f;
	float Age = 0.f;
	float CueLeft = 0.f;
	bool bFixed = false;
};

UCLASS()
class UGloamFixedSky : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	TWeakObjectPtr<AGloamPathSky> Sky;
	bool bShared = false;                                       // the kit has been told of it
};

UCLASS()
class UGloamThrownPlanets : public UGloamWrightPath
{
	GENERATED_BODY()

public:
	virtual bool GoOff(const FGloamSpellNumbers& Numbers, int32 Rank) override;
	virtual bool Press() override;
	virtual bool IsBusy() const override { return Sky.IsValid() && Sky->Has() > 0; }
	virtual void Step(float DeltaTime) override;
	virtual void Clear() override;

private:
	void Throw();

	TWeakObjectPtr<AGloamPathSky> Sky;
	float Rest = 0.f;
	int32 Wanted = 0;                                           // presses that came too early are remembered
	bool bKept = false;
};
