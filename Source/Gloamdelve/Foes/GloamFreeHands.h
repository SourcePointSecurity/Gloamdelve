// Two more of the Free Hands, 6-D1: people who take what floats and sell it. Numbers come from GloamRules::Foe.
#pragma once

#include "GloamFoe.h"
#include "GloamFreeHands.generated.h"

class UStaticMeshComponent;

// Fishes things out of dark water for a living. Whoever stands far off is hauled in, whoever stands near gets the back of the hook.
UCLASS()
class AGloamHookMan : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamHookMan(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void DozedOff() override { HideRope(); }
	virtual void Fall(AActor* Causer) override;

private:
	void DrawRope(const FVector& To);
	void HideRope();
	FVector HandAt() const;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Claw;
	TWeakObjectPtr<AGloamCreature> Caught;
	FVector ThrownTo = FVector::ZeroVector;
};

// Quick, light, and gone. He runs through you and has some of your filings; fell him and they are yours again.
UCLASS()
class AGloamLampThief : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamLampThief(const FObjectInitializer& Init = FObjectInitializer::Get());
	int32 Pocket() const { return Taken; }                     // filings of the hero

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void Fall(AActor* Causer) override;
	virtual bool MayFlank() const override { return FleeLeft <= 0.f; }

private:
	void PickPocket();

	FVector RunWay = FVector::ForwardVector;
	float RunLeft = 0.f;
	float FleeLeft = 0.f;
	float GlintLeft = 0.f;
	float RoundWay = 1.f;
	int32 Taken = 0;
	bool bLanded = false;
};

namespace GloamFreeHands
{
	// What a thief takes at one go: a twenty-fifth of what the hero has, never more than these. So it hurts a little at any depth.
	int32 PocketOf(int32 Filings, int32 Floor);
}
