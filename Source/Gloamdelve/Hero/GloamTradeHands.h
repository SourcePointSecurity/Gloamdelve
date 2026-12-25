// The hero's hands in round six: holding A at a trade or feeling for a lock (6-B1, 6-B2), and what he has eaten and drunk (6-B6).
// It hears the pad from AGloamController::RoutePlay and draws nothing; Ui/GloamTradeDial shows it.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamLockFeel.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamTradeHands.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UGloamHero;
struct FGloamDeed;
struct FGloamIntent;

UCLASS()
class UGloamTradeHands : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamTradeHands* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- The pad. Once a frame, before the wizard gets the intent; takes the right stick away from it while a lock is worked.
	static void Steer(AGloamWizard& Wizard, FGloamIntent& Intent, const FVector2D& Stick, bool bHeld, float DeltaTime);

	// ---- Work. One at a time.
	enum class EEnd : uint8 { Done, Lost };             // Lost: three misses. Who only walks away has begun nothing
	struct FWork
	{
		FText Name;
		FVector At = FVector::ZeroVector;
		float Seconds = 1.f;                            // to be held
		bool bLock = false;
		GloamLockFeel::FLock Lock;
		int32 SecondTries = 0;
		TFunction<void(EEnd)> Then;
	};
	bool Begin(AGloamWizard& Wizard, FWork&& What);     // false, and he is told why: a foe is too near
	void Stop(bool bTell);
	bool IsWorking() const { return bWorks; }
	const FWork& GetWork() const { return Work; }
	const GloamLockFeel::FPick& GetPick() const { return Pick; }
	float Share() const { return Work.bLock || Work.Seconds <= 0.f ? 0.f : FMath::Clamp(Held / Work.Seconds, 0.f, 1.f); }

	// ---- Eaten and drunk.
	static int32 Drink(AGloamWizard& Wizard);           // 1: a flask was drunk; 0: a tonic may follow; -1: not now
	static void Suffer(AGloamWizard& Wizard, FGloamHit& Hit, AActor* Causer, float& Amount);        // from FilterHit, after everything else
	static float WakeShare(const UObject* WorldContext);        // from how far sleepers hear
	void Eaten();                                       // a new dish: what works at once
	void Pour(AGloamWizard& Wizard, FName Brew);        // what it does, without taking one

	// ---- Beasts that leave him in peace until he hurts them.
	void Calm(AGloamFoe& Foe, float Seconds);           // 0 or less: for good
	bool IsCalm(const AGloamFoe& Foe) const;
	void Rouse(AGloamFoe& Foe);                         // the peace is over
	void SetQuiet(bool bOn) { bQuietBell = bOn; }       // the bell of the night watch has no tongue

private:
	void StepWork(AGloamWizard& Wizard, FGloamIntent& Intent, const FVector2D& Stick, bool bHeld, float DeltaTime);
	void End(EEnd How);
	void Hum(const AGloamWizard& Wizard, float Strength) const;
	void Knock(const AGloamWizard& Wizard, bool bGood) const;

	bool Ate(FName Dish) const;
	void FloorBegan(AGloamGameMode& Mode, AGloamWizard& Wizard);
	void GiveBoons(UGloamHero& Hero);
	void TickDish(float DeltaTime, AGloamGameMode& Mode, AGloamWizard& Wizard);
	void TickCalm(float DeltaTime);
	void Watch(AGloamGameMode& Mode);                   // listens to foes it does not know yet
	void OnDeed(const UWorld* Where, const FGloamDeed& Deed);
	void OnFoeHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit);
	void OnFoeFell(AGloamCreature* Who, AActor* Causer);
	void Burst(const FVector& At, float Reach, float Part, EGloamElement Element);

	FWork Work;
	GloamLockFeel::FPick Pick;
	bool bWorks = false;
	bool bHeldBefore = false;
	float Held = 0.f;
	float LetGoFor = 0.f;
	float WalkedFor = 0.f;
	float HealthThen = 0.f;
	double SteeredAt = 0.0;

	struct FAnswer                                      // given in the next tick, never inside another blow
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FVector At = FVector::ZeroVector;
		float Reach = 0.f;                              // 0: only Who
		float Share = 0.f;
		EGloamElement Element = EGloamElement::Force;
	};
	TArray<FAnswer> Answers;
	struct FCalm { TWeakObjectPtr<AGloamFoe> Foe; float Left = 0.f; bool bForGood = false; float Health = 0.f; };
	TArray<FCalm> Calmed;
	TSet<TWeakObjectPtr<AGloamCreature>> Watched;       // both blows and falls
	TSet<TWeakObjectPtr<AGloamCreature>> Peppered;
	FDelegateHandle DeedHandle;
	bool bAnswering = false;                            // our own blows count for nothing
	bool bFloorKnown = false;
	bool bQuietBell = false;
	bool bBooned = false;                               // a plain meal has given its line on this floor
	bool bHungry = false;                                  // the slower step of a ship's cook without a meal is on the sheet
	bool bFirstFell = false;                            // in this fight
	int32 Blows = 0;
	float QuietFor = 0.f;                               // seconds without a foe awake
	float StoodFor = 0.f;
	float LookClock = 0.f;
	float RinsedLeft = 0.f;
};
