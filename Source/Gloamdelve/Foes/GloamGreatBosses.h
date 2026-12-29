// The two bosses of version two. Section 3 of DESIGN_V2.md.
#pragma once

#include "GloamBosses.h"
#include "GloamGreatBosses.generated.h"

class ULightComponent;
class UPointLightComponent;
class UStaticMeshComponent;

// A giant who kept the lamps lit long after anyone needed them. His own hangs from a chain.
UCLASS()
class AGloamLampwright : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamLampwright(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) override;       // the second blow of the hammer
	virtual void StageBegan(int32 NewStage) override;
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FDarkened
	{
		TWeakObjectPtr<ULightComponent> Light;
		float Radius = 0.f;                 // above zero: it was only made small
	};

	FVector HandAt() const;
	void HammerDown(const FVector& At, float Share);
	void TickLamp(float DeltaTime);
	void DrawChain();
	void SwingTo(float Angle);
	void LeadLamp(const FGloamFoeMove& Move, float Elapsed);
	void PlantPosts();
	void TickPosts(float DeltaTime);
	void TakePosts();
	void TickDark(float DeltaTime);
	void PutOut();
	void LightUp();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lamp;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Links;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Posts;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> PostLights;
	UPROPERTY() TObjectPtr<UPointLightComponent> LampLight;

	FVector LampAt = FVector::ZeroVector;
	FVector LampSpeed = FVector::ZeroVector;
	FVector LampGoal = FVector::ZeroVector; // used while the lamp is thrown about
	bool bLampLed = false;                  // it follows LampGoal instead of hanging
	float SwingAngle = 0.f;                 // degrees, world
	float SwingWay = 1.f;
	float SwingRest = 0.f;
	int32 SwingTurns = 1;

	FVector PostAt[3];
	TArray<int32> PostWarnings;
	float PostRise = 0.f;                   // above zero: they warm up
	float PostLeft = 0.f;                   // above zero: they burn
	float PostRest = 0.f;
	float PostBeat = 0.f;

	TArray<FDarkened> Darkened;
	float DarkClock = 5.f;
	float DarkLeft = 0.f;
};

// A nautilus the size of a chapel, with the claws of the things she has eaten.
UCLASS()
class AGloamMotherNacre : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamMotherNacre(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return !bHiding; }
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) override;
	virtual bool MayTurn() const override { return !bHiding && !bCharging && Super::MayTurn(); }
	virtual void StageBegan(int32 NewStage) override { Hide(); }

private:
	void PlanCharge();
	void SyncChargeWarnings();
	void PearlLanded(const FVector& At);
	void Hide();
	void ComeOut(bool bBeaten);
	void ShapeBody(float DeltaTime);

	TArray<FVector> Track;                  // corners of the charge, the first where it starts
	int32 TrackAt = 1;
	TArray<int32> ChargeWarnings;            // one handle per leg, starting with the launch
	float ChargeRest = 0.f;
	float Rolled = 0.f;                     // degrees the shell has turned
	float Tuck = 0.f;                       // 0 out, 1 drawn into the shell
	float HideLeft = 0.f;
	bool bHiding = false;
	bool bCharging = false;
	bool bGuardsCame = false;
	TArray<TWeakObjectPtr<AGloamFoe>> Guards;
};
