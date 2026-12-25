// The three dummies of the practice raft (round six, G5). They are real foes, so everything of the hero finds, strikes, chills and
// staggers them as it does below, but they give nothing, leave no grave and never end a floor. World/GloamPractice places them.
//   Sack     one of a crowd. It falls, and the raft puts up a new one after a moment: what works on a fall works here too.
//   Hulk     large and rooted, with the stagger bar of large foes. At zero it is whole again at once.
//   Swinger  strikes back with three announced blows, each easy to leave. Also whole again at zero.
#pragma once

#include "GloamFoe.h"
#include "Rules/GloamPracticeCore.h"
#include "GloamDummy.generated.h"

UCLASS(Abstract)
class AGloamDummy : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamDummy(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void Setup(const FGloamFoeSpawn& InSpawn) override;
	virtual void BeginPlay() override;

	GloamPracticeCore::EDummy WhichOne() const { return Part; }
	static EGloamFoeKind KindFor(GloamPracticeCore::EDummy Which);      // whose size, health and harm it borrows
	void SetState(GloamPracticeCore::EState Wanted) { State = Wanted; }
	void SetIdle(bool bOn) { bIdle = bOn; }                             // the swinger lets its arm hang

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual bool CanAct() const override { return Part == GloamPracticeCore::EDummy::Striker && !bIdle; }
	virtual bool MayFlank() const override { return false; }
	virtual void AwakeTick(float DeltaTime) override;

	GloamPracticeCore::EDummy Part = GloamPracticeCore::EDummy::Crowd;

private:
	void WasHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit);

	GloamPracticeCore::EState State = GloamPracticeCore::EState::Plain;
	FVector Home = FVector::ZeroVector;
	float HealthBefore = 0.f;                                           // of the blow that is landing
	float StateRest = 0.f;
	float SinceHurt = 100.f;
	bool bIdle = false;
};

UCLASS(NotPlaceable, Transient)
class AGloamDummySack : public AGloamDummy
{
	GENERATED_BODY()

public:
	AGloamDummySack(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
};

UCLASS(NotPlaceable, Transient)
class AGloamDummyHulk : public AGloamDummy
{
	GENERATED_BODY()

public:
	AGloamDummyHulk(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
};

UCLASS(NotPlaceable, Transient)
class AGloamDummySwinger : public AGloamDummy
{
	GENERATED_BODY()

public:
	AGloamDummySwinger(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;

private:
	enum : int32 { Slam, Thrust, Round, MoveCount };
	int32 LastMove = Round;
	FVector From = FVector::ZeroVector;                                 // of the thrust, fixed with its warning
};
