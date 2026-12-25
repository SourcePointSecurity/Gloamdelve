// The Dream, boss of The Sleeper, and the shapes it hides among. Round four, second half.
#pragma once

#include "GloamBosses.h"
#include "GloamDream.generated.h"

class UGloamPuppet;
class UStaticMeshComponent;

// What the Sleeper dreams, in the shape of folds and sleeves. It keeps the room full of places the hero has been to, in the wrong
// order, and lets those come back as mist who live there.
// Every now and then there are several of it. Only one lies on the floor with a shadow: that one is the Dream. Whoever strikes it
// bares the small light behind its face. Whoever strikes a wrong one, or none in time, is struck.
// It dreams up a new room with every third, and is lost in it itself for a moment.
UCLASS()
class AGloamDream : public AGloamBoss
{
	GENERATED_BODY()

public:
	AGloamDream(const FObjectInitializer& Init = FObjectInitializer::Get());

	// The body, for the Dream and for those that only look like it. These throw no shadow.
	static void BuildFigure(UGloamPuppet& Doll, float Speed, bool bShadow);

	bool IsHiding() const { return Playing != EPlay::None; }
	bool IsBared() const { return BareLeft > 0.f; }
	// Also for the console.
	void BeginShadows();
	void Uncover() { bFound = Playing == EPlay::Choosing; }       // as if the right one had been struck
	void ChangeRoom();

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return Playing == EPlay::None && BareLeft <= 0.f; }
	virtual bool PickOwn(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void MarkLanded(const FGloamFuse& Fuse) override;
	virtual void FuseLanded(const FGloamFuse& Fuse) override;
	virtual bool MayTurn() const override { return Playing == EPlay::None && BareLeft <= 0.f && Super::MayTurn(); }
	virtual void StageBegan(int32 NewStage) override;
	virtual void Fall(AActor* Causer) override;
	virtual float TurnSpeed() const override { return 160.f; }

private:
	enum class EPlay : uint8 { None, Choosing, Striking };

	struct FThrow                           // of one of the things that circle it
	{
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float When = 0.f;                   // on ThrowClock
	};

	void EndShadows(bool bCaught);
	void StrikeFromAll();
	void WitherShades();
	void CallMist();
	void TickShadows(float DeltaTime);
	void TickThings(float DeltaTime);
	void TickRoom(float DeltaTime);
	void ShapeBody(float DeltaTime);
	void DressRoom();
	void PutAway();
	bool IsIdle() const;

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ThingParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> RoomParts;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShadowPart;
	TArray<FVector> ThingSizes;
	TArray<FVector> RoomSizes;
	TArray<FThrow> Throws;
	TArray<EGloamBiome> Remembered;         // the regions the hero has seen, out of order; the one it lives in comes last
	TArray<TWeakObjectPtr<AGloamFoe>> Shades;
	TArray<FVector> ShadeSpots;             // same places in the list; where one fell to a blow, something is left
	FVector Home = FVector::ZeroVector;     // the middle of its room
	FVector ShadowSize = FVector::OneVector;
	EPlay Playing = EPlay::None;
	EGloamBiome RoomNow = EGloamBiome::Maw;
	int32 RoomPlace = 0;
	float RoomShare = 0.f;                  // 0 folded away, 1 there
	float PlayLeft = 0.f;
	float PlayRest = 13.f;
	float BlowRest = 0.f;                   // until one of its own marks may hurt again
	float BareLeft = 0.f;
	float LostLeft = 0.f;                   // the room is new to it as well
	float ThrowClock = 0.f;
	float FaceTurn = 0.f;
	float Turning = 0.f;
	float Swell = 1.f;
	float BreathClock = -1.f;
	bool bFound = false;
	bool bRoomFolds = false;
	bool bRose = false;
};

// One of those that only look like it.
UCLASS()
class AGloamDreamShade : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamDreamShade(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void Setup(const FGloamFoeSpawn& InSpawn) override;
	void Wither() { Fall(nullptr); }

protected:
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return false; }
	virtual float TurnSpeed() const override { return 160.f; }      // as the Dream: turning must not tell them apart
	virtual void FallShown() override;
};
