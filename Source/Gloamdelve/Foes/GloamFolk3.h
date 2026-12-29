// The three people of version three. Section 7.1 of DESIGN_V3.md. Numbers come from GloamRules::Foe.
#pragma once

#include "GloamFoe.h"
#include "GloamFolk3.generated.h"

class UStaticMeshComponent;

// Carries somebody's front door. Nothing thrown gets past it, and those behind it know that.
UCLASS()
class AGloamShieldBailiff : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamShieldBailiff(const FObjectInitializer& Init = FObjectInitializer::Get());

	// The bailiff whose door stands between this foe and whoever threw something at it, or null. May be the foe itself.
	static AGloamShieldBailiff* Between(const AGloamFoe& Meant, const FVector& From);
	void Clang(const FVector& From);        // something struck the door

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual float TurnSpeed() const override;
	virtual bool MayFlank() const override { return false; }

private:
	bool DoorUp() const;

	int32 Jars = 0;                         // blows the door has taken lately
	float JarClock = 0.f;                   // until it forgets them
	float ClangRest = 0.f;
};

// Ties up to two others to himself by a burning wick. While it holds, they hardly feel anything.
UCLASS()
class AGloamWickPriest : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamWickPriest(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual bool KeepsOthers() const override { return BrokenLeft <= 0.f; }

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void DozedOff() override { LetGo(); }
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FWick
	{
		TWeakObjectPtr<AGloamFoe> Who;
		int32 Handle = 0;
	};

	void Tie();
	void Cut(int32 Index);
	void LetGo();

	TArray<FWick, TInlineAllocator<2>> Wicks;
	float BrokenLeft = 0.f;                 // above zero: his wicks are out
	float TieLeft = 0.5f;
};

// Runs in with a lit barrel. It does not ask whose side it bursts on.
UCLASS()
class AGloamBombRunner : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamBombRunner(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void DozedOff() override { PutOut(); }
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual bool StrikesTogether() const override { return true; }
	virtual bool CanAct() const override { return !bLit; }     // knocked about with a lit barrel it stays where the mark is

private:
	void Light(float Seconds);
	void Mark();                            // the warning, where the barrel is now
	void PutOut();
	void Burst();
	void BarrelBursts();                    // the one that lies on the floor

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Dropped;
	FVector MarkAt = FVector::ZeroVector;
	FVector DroppedAt = FVector::ZeroVector;
	int32 Warning = 0;
	bool bWarned = false;
	bool bLit = false;
	bool bSpent = false;
	float FuseLeft = 0.f;
	uint64 LitFrame = 0;                   // the lighting frame belongs to the approach
	float Granted = 0.f;                    // seconds added because it was knocked about
	float SparkLeft = 0.f;
};
