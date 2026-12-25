// The six animals of the drowned halls. Section 3 of DESIGN_V2.md. Numbers come from GloamRules::Foe.
#pragma once

#include "GloamFoe.h"
#include "GloamAnimals.generated.h"

class USceneComponent;

// Runs in small packs. They circle, then two leap from different sides.
UCLASS()
class AGloamKelpHound : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamKelpHound(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;

private:
	FVector LeapWay = FVector::ForwardVector;
	float RoundWay = 1.f;
	bool bLanded = false;
};

// Carries its lamp on its back and turns most blows with its front.
UCLASS()
class AGloamLanternCrab : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamLanternCrab(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void AwakeTick(float DeltaTime) override;

private:
	float SideWay = 1.f;
	float SideLeft = 1.f;
	float ClangRest = 0.f;
};

// Swims under the floor as if it were water, and comes up under its prey.
UCLASS()
class AGloamGutterEel : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamGutterEel(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void Fall(AActor* Causer) override;

private:
	void ComeUp();

	float UpFor = 0.f;                      // seconds above the floor
	float DownFor = 0.f;
	float RippleLeft = 0.f;
	float FlareNow = 0.f;                   // the gill frill, 0 folded
};

// Flutters in swarms and dives. Its body is a coal, and what is left of it burns.
UCLASS()
class AGloamCinderMoth : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamCinderMoth(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FallShown() override;

private:
	FVector DiveWay = FVector::ForwardVector;
	float Flutter = 0.f;                    // its own clock, so a swarm is never in step
	float RoundWay = 1.f;
	bool bLanded = false;
};

// Sits where it grew. Every three seconds it lets go of twelve spikes; the gaps between them turn.
UCLASS()
class AGloamGlassUrchin : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamGlassUrchin(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;

private:
	float RingTurn = 0.f;                   // degrees
	float Bristle = 0.f;                    // 0 at rest, 1 about to shoot, below 0 just shot
	float BristleGoal = 0.f;
};

// Glides in wide circles, crosses over its prey in a straight line and leaves ink behind.
UCLASS()
class AGloamInkRay : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamInkRay(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void FallShown() override;

private:
	void DropInk(const FVector& At);

	FVector GlideWay = FVector::ForwardVector;
	float GlideLength = 600.f;
	float RoundWay = 1.f;
	int32 PoolsLeft = 0;
	bool bLanded = false;
};
