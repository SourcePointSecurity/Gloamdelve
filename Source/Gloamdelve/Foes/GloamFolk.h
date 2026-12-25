// Two people who did not leave when the water came. Section 3 of DESIGN_V2.md.
#pragma once

#include "GloamFoe.h"
#include "GloamFolk.generated.h"

class AGloamFoeShot;
class UStaticMeshComponent;

// A brass helmet full of water. Thrusts with a harpoon, throws it on a line, then has to walk and fetch it.
UCLASS()
class AGloamDrownedDiver : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamDrownedDiver(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void Fall(AActor* Causer) override;

private:
	void Arm(bool bOn);
	void HarpoonLanded(const FVector& At, bool bWall);
	void DrawRope(const FVector& To);
	FVector HandAt() const;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Stuck;    // the harpoon where it landed
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope;
	TWeakObjectPtr<AGloamFoeShot> Flying;
	FVector StuckAt = FVector::ZeroVector;
	FVector ThrustTo = FVector::ZeroVector;
	float LostFor = 0.f;                    // seconds without it; after a while it is hauled in by the rope
	bool bArmed = true;
	bool bStuck = false;
};

// Sings the fallen back onto their feet. The song can be broken.
UCLASS()
class AGloamTideCantor : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamTideCantor(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;

private:
	int32 RaisedUp();

	TArray<TWeakObjectPtr<AGloamFoe>> Risen;
	float SongLeft = 0.f;                   // above zero while it sings
	float SongBeat = 0.f;
	float SongRest = 0.f;
};
