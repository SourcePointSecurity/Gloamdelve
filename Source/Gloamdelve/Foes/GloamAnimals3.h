// The four animals of version three. Section 7.1 of DESIGN_V3.md. Numbers come from GloamRules::Foe.
#pragma once

#include "GloamFoe.h"
#include "GloamAnimals3.generated.h"

class UStaticMeshComponent;

// Drifts round its prey and leaves live threads behind. A blow sends it off, and then it stings in a ring.
UCLASS()
class AGloamBellJelly : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamBellJelly(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void HurtShown(const FGloamHit& Hit, float Amount) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual bool MayFlank() const override { return false; }

private:
	float RoundWay = 1.f;
	float DriftLeft = 0.f;                  // above zero: it lets itself be carried away
	float ThreadLeft = 0.6f;                // until the next thread is left behind
	float PulseClock = 0.f;
	float Swell = 0.f;                      // 0..1, before the sting
	bool bAngry = false;
};

// Paws the ground and runs through whatever stands there. A wall is the only thing that stops it.
UCLASS()
class AGloamRustBoar : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamRustBoar(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual bool MayFlank() const override { return false; }

private:
	FVector RunWay = FVector::ForwardVector;
	float RoundWay = 1.f;
	float PawLeft = 0.f;                    // above zero: it paws the ground
	float PawBeat = 0.f;
	bool bLanded = false;
};

// Many small mirrors that move as one. The school takes on whatever struck it last.
UCLASS()
class AGloamMirrorEelet : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamMirrorEelet(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual bool StrikesTogether() const override { return true; }
	virtual bool MayFlank() const override { return false; }

private:
	void School(TArray<AGloamMirrorEelet*, TInlineAllocator<12>>& Out);  // itself included, the leader first

	FVector DartWay = FVector::ForwardVector;
	float RoundWay = 1.f;
	float BiteRest = 0.f;                   // after one of them has bitten, the others only brush past
	float TurnLeft = 0.f;                   // until the new colour has gone through the school
	EGloamElement Wanted = EGloamElement::Force;
	EGloamElement Mirrors = EGloamElement::Force;
	bool bMirrors = false;
	float CalledLeft = 0.f;                 // above zero: the leader has begun, and this one follows
	bool bLanded = false;
};

// Circles where no blade reaches, without a sound. Its shadow says where it is.
UCLASS()
class AGloamStarOwl : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamStarOwl(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void WokeUp() override;
	virtual void DozedOff() override;
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void Fall(AActor* Causer) override;
	virtual bool MayFlank() const override { return false; }

private:
	void Climb();
	void ComeDown(float Seconds);
	void DrawShade();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shade;    // its shadow on the floor, darker than the real one
	FVector SwoopWay = FVector::ForwardVector;
	float SwoopLength = 600.f;
	float RoundWay = 1.f;
	float UpFor = 0.f;                      // seconds in the air
	float LowLeft = 0.f;                    // seconds until it climbs again
	bool bLanded = false;
};
