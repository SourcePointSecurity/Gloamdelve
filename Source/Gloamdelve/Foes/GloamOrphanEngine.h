// The Orphan Engine, a boss of version three. Section 7.1 of DESIGN_V3.md.
#pragma once

#include "GloamBosses.h"
#include "GloamOrphanEngine.generated.h"

class UStaticMeshComponent;

// A boiler that was built to walk and never told to stop. Its legs break one by one; then it sits down and opens.
UCLASS()
class AGloamOrphanEngine : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamOrphanEngine(const FObjectInitializer& Init = FObjectInitializer::Get());
	int32 LegsLeft() const;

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
	virtual void StageBegan(int32 NewStage) override;
	virtual void Fall(AActor* Causer) override;
	virtual float TurnSpeed() const override;

private:
	struct FLane                            // steam that is blowing right now
	{
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float Left = 0.f;
	};
	struct FLump                            // coal in the air; one per piece in CoalParts
	{
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float Wait = 0.f;
		float Time = 0.f;
		float Seconds = 1.f;
		bool bFlying = false;
	};

	void BreakLeg(int32 Index);
	void LayDown(FName MeshName, const FVector& At, float Yaw);
	void AddVents(float Turn, int32 Count, float Delay);
	void ThrowCoal();
	void TickLanes(float DeltaTime);
	void TickCoal(float DeltaTime);
	void ClearAir();
	void ShapeBody(float DeltaTime);
	int32 VentCount() const;

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> CoalParts;
	TArray<FLump> Lumps;
	TArray<FLane> Lanes;
	float LegHurt[4] = {};
	bool bLegGone[4] = {};
	float FullSpeed = 200.f;
	float LaneRest = 0.f;                   // until steam may scald again
	float LanePuff = 0.f;
	float StackPuff = 0.f;
	float DoorOpen = 0.f;                   // 0 shut, 1 open
	float VentTurn = 0.f;
	FVector ShuntWay = FVector::ForwardVector;
	float ShuntLength = 700.f;
	bool bLanded = false;
	bool bOpen = false;                     // all legs gone: the core can be reached
};
