// What all bosses share, the two bosses of the first version, and the vines one of them grows.
#pragma once

#include "GloamFoe.h"
#include "GloamBossMoods.h"
#include "GloamBosses.generated.h"

class AGloamBoss;
class UStaticMeshComponent;

// A boss passed two thirds (stage 1) or one third (stage 2) of its health. For the arena and the screens.
DECLARE_MULTICAST_DELEGATE_TwoParams(FGloamBossStage, AGloamBoss* /*Who*/, int32 /*Stage*/);

// Shared by all eight. It makes an entrance when it wakes, and changes at two thirds and at one third of its health.
UCLASS(Abstract)
class AGloamBoss : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamBoss(const FObjectInitializer& Init = FObjectInitializer::Get());

	static constexpr float EntranceSeconds = 2.2f;          // it stands, roars and does nothing; at most 2.5 by design
	virtual bool IsEntering() const override { return EntranceLeft > 0.f; }
	float EntranceShare() const { return EntranceLeft > 0.f ? 1.f - EntranceLeft / EntranceSeconds : 1.f; }   // for the camera
	void SkipEntrance();                                    // A on the pad, E or space on the keys, or a blow
	void ReplayEntrance();                                  // for the console and for pictures: once more from the start
	int32 GetStage() const { return Stage; }                // 0, 1 below 66%, 2 below 33%
	void ForceStage(int32 Wanted);                          // for the console: takes the health down to it
	FGloamBossStage OnStage;

	// ---- Round four: what is different in this fight. Written in GloamBossMoods.cpp.
	EGloamBossMood GetMood() const { return Fight.Mood; }
	FText MoodLine() const;                                 // for the line under its name; empty while it sleeps
	void SetMood(EGloamBossMood Wanted);                    // for the console
	void ForceMove(int32 Move) { ForcedMove = Move; }       // for the console: its next attack
	FString ReportFight() const;

protected:
	virtual void WokeUp() override;
	virtual void HurtShown(const FGloamHit& Hit, float Amount) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual bool MayTurn() const;                           // false: the next stage waits
	virtual void StageBegan(int32 NewStage) {}
	virtual void Roar();                                    // at the entrance and at each change
	virtual void Fall(AActor* Causer) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) {}
	virtual void MarkLanded(const FGloamFuse& Fuse) {}      // a mark of GloamBossMoods is about to strike: what else moves with it

	void ClearFuses();

	// Every boss names the attacks it could begin now; the order of this fight says which one it is.
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) { return false; }
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override final;     // PickOwn, and the pace of the mood
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	int32 ChooseMove(const TArray<int32>& Options);         // never the same twice running when there is a choice
	// The attacks of GloamBossMoods. Each boss calls these first; true means that the attack is one of them and needs nothing more.
	void OfferNew(TArray<int32>& Options, float Distance, bool bClear) const;
	bool PickNew(FGloamFoeMove& Out) const;
	bool WindupNew(const FGloamFoeMove& Move);              // must be called for every attack: it also moves the order on
	bool StrikeNew(const FGloamFoeMove& Move);
	bool StrikeTickNew(const FGloamFoeMove& Move, float Elapsed, float DeltaTime);
	void EndNew(const FGloamFoeMove& Move, bool bCut);
	int32 CountMinions();
	void AddMinion(AGloamFoe* Minion);
	void FillHeight(float Tall);                            // a skinned body is scaled to this height
	UStaticMeshComponent* MakeLoose(FName MeshName);        // a part that this class places in the world itself
	bool FitMark(FGloamFuse& Mark, const FVector& Near) const;      // cuts it to the room; false when nothing is left of it

	TArray<FGloamFuse> Fuses;
	TArray<TWeakObjectPtr<AGloamFoe>> Minions;
	int32 LastMove = 0;
	float NewAngle = 0.f;                                   // degrees: where the thing that is thrown or swung points
	float NewWay = 1.f;

private:
	struct FLight                                           // of the wandering ones
	{
		FVector At = FVector::ZeroVector;
		FVector Goal = FVector::ZeroVector;
		float Warm = 0.f;                                   // above zero: it does not burn yet
		int32 Pool = 0;
	};

	void TickEntrance(float DeltaTime);

	void DrawFight();
	void BeginMood();
	void TickMood(float DeltaTime);
	void TickCalls(float DeltaTime);
	void TickLights(float DeltaTime);
	void EndLights();
	void NoteFuses();
	void AfterLanding(const FGloamFuse& Fuse);
	bool LandNew(const FGloamFuse& Fuse);
	void PourBegins(const FGloamFuse& Fuse);                // water or oil that waits for another mark. In GloamBossScores.cpp
	void PourFloor(const FGloamFuse& Fuse);
	bool IsBare() const;
	float TurnsAt(int32 WhichStage) const;                  // share of its health
	void TurnRays(TArray<FGloamFuse>& Marks) const;
	void PlaceScore(int32 Move, const FVector& HeroAt);
	void ThrowVoices(float Angle);
	void ThrowClinker();
	int32 BallCount() const;
	FVector BallAt(int32 Index, float Elapsed) const;
	void TickBalls(float Elapsed, float DeltaTime);
	void HideBalls();
	void TouchDown();
	UStaticMeshComponent* MakeBall(const FLinearColor& Colour, float Glow, double Size);

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> LightParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BallParts;
	FGloamBossPlan Fight;
	FRandomStream Score;                                    // for everything that belongs to the mood and the new attacks
	TArray<FLight> Lights;
	TArray<TWeakObjectPtr<AGloamFoe>> Called;
	FVector VaultFrom = FVector::ZeroVector;
	FVector VaultTo = FVector::ZeroVector;
	int32 RoundAt = 0;                                      // place in the order
	int32 PickedAt = 0;                                     // where it stands once the chosen attack has begun
	int32 ForcedMove = 0;
	int32 PairStep = 0;
	int32 NewShots = 0;
	float NewClock = 0.f;
	float NewRest = 0.f;                                    // until a new attack may hurt again
	float MoodClock = 0.f;
	float CallRest = 5.f;
	float LightHurt = 0.f;
	float TrailRest = 0.f;
	bool bPlatesOpen = false;
	bool bAloft = false;

	int32 Stage = 0;
	float EntranceLeft = 0.f;
	bool bRoared = false;
	bool bEntered = false;                                  // only the first waking counts
};

// A walking brass instrument on three legs, with two turning rings around an amber eye.
UCLASS()
class AGloamOldMeridian : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamOldMeridian(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) override;

private:
	void SweepTo(float Angle, bool bDraw);
	void ShowArms(bool bShow);
	void TickEye(float DeltaTime);
	void TickRings(float DeltaTime);
	void TickSummons(float DeltaTime);

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ArmParts;
	int32 ArmCount = 2;
	float ArmAngle = 0.f;                   // degrees, of the first beam
	float ArmWay = 1.f;
	float ArmRest = 0.f;                    // until a beam may hurt again
	bool bArmsTurned = false;               // the sweep has stopped and goes back
	float EyeClock = 25.f;
	float EyeLeft = 0.f;                    // above zero while the eye is open
	float EyeSize = 1.f;
	float Tilt = 0.f;                       // 0 level, 1 tilted
	float SummonLeft = 1.5f;
};

// A rooted growth that fills the middle of the arena.
UCLASS()
class AGloamUnderbloom : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamUnderbloom(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return !bClosed; }
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) override;
	virtual bool MayTurn() const override { return !bClosed && Super::MayTurn(); }
	virtual void StageBegan(int32 NewStage) override { CloseUp(); }

private:
	struct FRow { FVector From; FVector To; };

	void PlanRows();
	void AddRows(const FVector& Along);
	void CloseUp();
	void OpenUp(bool bBeaten);
	void WitherVines();
	int32 VinesUp() const;

	TArray<FRow> Rows;
	TArray<TWeakObjectPtr<AGloamFoe>> Vines;
	float ClosedLeft = 0.f;
	float Fold = 0.f;                       // 0 open, 1 closed, for the crown
	bool bClosed = false;
	bool bVinesGrew = false;
};

// A vine the Underbloom hides behind. It only stands there to be cut down.
UCLASS()
class AGloamBloomVine : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamBloomVine(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void Setup(const FGloamFoeSpawn& InSpawn) override;
	void Wither() { Fall(nullptr); }

protected:
	virtual void BuildBody() override;
	virtual void AwakeTick(float DeltaTime) override;

private:
	float Growth = 0.f;
};
