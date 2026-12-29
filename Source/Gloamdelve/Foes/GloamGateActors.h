// The further reaches use the shared boss stage, combat, attack deck, telegraph and mood
// machinery. Each actor has an articulated silhouette, assembled in GloamGateBodies.cpp.
#pragma once

#include "GloamBosses.h"
#include "GloamOuterFoes.h"
#include "GloamGateActors.generated.h"

UCLASS(Abstract)
class AGloamGateBoss : public AGloamBoss
{
	GENERATED_BODY()
public:
	bool IsOpenToCounter() const { return OpenFor > 0.f; }
	FText CombatRead() const;

protected:
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void MarkLanded(const FGloamFuse& Mark) override;
	virtual void StageBegan(int32 NewStage) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;

private:
	void CallGuard(const FVector& At, float Share, int32 Limit);
	void Uncover(float Seconds);
	float OpenFor = 0.f;
	float OrbitSign = 1.f;
	float TraceLeft = 0.f;
	bool bShowingSignature = false;
	float MotionSeconds = 0.f;
	float MotionHeight = 0.f;
	float MotionDelay = 0.f;
	FVector From = FVector::ZeroVector;
	FVector Landing = FVector::ZeroVector;
};

UCLASS()
class AGloamKilnCaptain : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamOrchardWidow : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamFerrymanOfRime : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamMoonBroker : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamOssuarySaint : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamWireMother : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamPageTurner : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamCombRegent : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamChainStar : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamMireBeacon : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamRibKing : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamWellSinger : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamShardHeron : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamTarAdmiral : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamEclipseTwin : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamLastAurora : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

// Eight smaller enemies, available in mixed packs before the hero reaches their home halls.
UCLASS(Abstract)
class AGloamOuterFoe : public AGloamFoe
{
	GENERATED_BODY()
protected:
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;

private:
	void ThrowFan(int32 Count, float Degrees, float Speed, EGloamElement Element, float Share, bool bReturn);
	void TelegraphFan(int32 Count, float Degrees, float Seconds);
	void WarnDeep(const GloamOuterFoes::FPattern& Pattern, float Seconds);
	void StrikeDeep(const GloamOuterFoes::FPattern& Pattern);
	FVector Marks[3] = {};
	int32 MarkCount = 0;
	GloamOuterFoes::FPlan Committed;
	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	FVector Aim = FVector::ForwardVector;
	float OrbitSign = 1.f;
	float OpenFor = 0.f;
	float RallyIn = 0.f;
	bool bReverse = false;
	bool bRunning = false;
};

UCLASS()
class AGloamAshGunner : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamThornDrone : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamRimeOarsman : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamGiltDecoy : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamWireMite : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamPaperKite : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamBoneLancer : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamTarLeech : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamSableMaw : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamFacetWarden : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamGaleRook : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamRootGovernor : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamCenserBear : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamTideEmpress : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamBellDiver : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamTangleHart : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamPistonDrake : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamGlassScorpion : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamMoonHarvester : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamBlackQuill : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamWhiteCrucible : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamSaltMatron : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamOrchidHydra : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamSapphireJudge : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamBronzeAbbot : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamFlourTitan : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamNightPorter : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamSpoolHound : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamRoyalDrone : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamFenOracle : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamIvoryCarver : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamKeeperOfDawn : public AGloamGateBoss
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamSiltSkater : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamOpalCrab : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamRiggingWasp : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamVineSaw : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamRimeAcolyte : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamPearlGuard : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamDepthCharge : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamMossback : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamCoalWorm : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamStarMoth : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamInkSnail : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};

UCLASS()
class AGloamChoirMask : public AGloamOuterFoe
{
	GENERATED_BODY()
protected:
	virtual void BuildBody() override;
};
