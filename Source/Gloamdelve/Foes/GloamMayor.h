// The Mayor of Tin, boss of Bellglass Town. Round four, second half.
#pragma once

#include "GloamBosses.h"
#include "GloamMayor.generated.h"

class UStaticMeshComponent;

// A clockwork mayor with a clock tower for a hat. The town fights for him: its tram, its clock, its carousel, its orchestra.
// His tin coat keeps blows off his works, and there are two ways to them. He has to be wound after every third machine, and enough
// blows at that time spring his doors. And his tram stops for nobody: whoever stands close to him when he calls it has it run
// through the Mayor.
// From two thirds on the trams run by themselves as well, in the last third he is overwound: faster, and his doors no longer shut.
UCLASS()
class AGloamMayor : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamMayor(const FObjectInitializer& Init = FObjectInitializer::Get());
	bool IsOpen() const { return OpenLeft > 0.f; }
	bool IsBeingWound() const { return WindLeft > 0.f; }

	// Also for the console.
	void ThrowOpen(float Seconds);                          // the weak moment
	void CallTram();                                        // one that comes between his attacks
	void WindUp();

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return WindLeft <= 0.f && TramBusy <= 0.f && OpenLeft <= 0.f; }
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void MarkLanded(const FGloamFuse& Fuse) override;
	virtual bool MayTurn() const override { return OpenLeft <= 0.f && WindLeft <= 0.f && Super::MayTurn(); }
	virtual void StageBegan(int32 NewStage) override;
	virtual void Fall(AActor* Causer) override;
	virtual float TurnSpeed() const override { return 150.f; }

private:
	struct FTram
	{
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float Time = 0.f;
		float Seconds = 0.3f;
		bool bRuns = false;
	};
	struct FLeap                            // of a carousel horse
	{
		FVector At = FVector::ZeroVector;
		float Time = -1.f;                  // below zero: not there
		float Way = 1.f;
	};
	struct FStep                            // of his march
	{
		FVector At = FVector::ZeroVector;
		float When = 0.f;
	};

	void NoteLure();
	void RunTram(const FGloamFuse& Fuse);
	void TurnClock(const FGloamFuse& Fuse);
	void LeapHorse(const FGloamFuse& Fuse);
	void TickMachines(float DeltaTime);
	void TickSelf(float DeltaTime);
	void ShapeBody(float DeltaTime);
	void PutAway();                         // every machine that stands in the square

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> TramParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ClockParts;     // hour, minute, tail of the minute
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> HorseParts;
	TArray<FTram> Trams;
	TArray<FLeap> Leaps;
	TArray<FStep> Steps;
	FVector MarchFrom = FVector::ZeroVector;
	FVector HorseSize = FVector::OneVector;
	float ClockLeft = 0.f;                  // until the hands in the square are taken away
	int32 NextHorse = 0;
	int32 Machines = 0;                     // that have run since he was wound
	float OpenLeft = 0.f;
	float OpenRest = 0.f;                   // until his own tram can catch him again
	float WindLeft = 0.f;
	float WindHurt = 0.f;                   // taken while he is being wound
	float WindBeat = 0.f;
	float TramRest = 6.f;
	float TramBusy = 0.f;
	float HopLeft = 0.f;
	float DoorShare = 0.f;                  // 0 shut, 1 wide open
	float LidShare = 0.f;
	float LidLeft = 0.f;                    // the crier is out
	float HandTurn = 0.f;
	float KeyTurn = 0.f;
	float Puff = 0.f;
	bool bLured = false;                    // the hero stood close when the tram was called
	bool bRunOver = false;
	bool bTailNext = false;
	bool bCried = false;
};
