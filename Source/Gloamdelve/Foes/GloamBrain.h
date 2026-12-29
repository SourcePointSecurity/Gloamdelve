// The mind of every foe: when to wake, how to reach the hero, and the timing of attacks.
// What an attack does lives in the foe itself (AGloamFoe::PickMove and the calls after it).
#pragma once

#include "GloamFoe.h"
#include "AIController.h"
#include "GloamBrain.generated.h"

enum class EGloamMind : uint8 { Dormant, Chase, Hold, Windup, Strike, Recover, Stagger };

UCLASS()
class AGloamBrain : public AAIController
{
	GENERATED_BODY()

public:
	AGloamBrain(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void Tick(float DeltaTime) override;

	EGloamMind GetMind() const { return Mind; }
	int32 CurrentMoveId() const { return Move.Id; }    // committed at BeginMove, before windup modifiers
	bool IsAttacking() const { return Mind == EGloamMind::Windup || Mind == EGloamMind::Strike; }
	void Stun(float Seconds);               // cuts the current attack
	void EndStrike() { if (Mind == EGloamMind::Strike) { StateSeconds = StateTime; } }     // the blow is over early
	void TimeOwnWarnings(TArray<int32>& Handles);          // actor times the marks, brain still owns cancellation
	void CutMove();                         // back to walking, without a stun
	void Halt();                            // the foe fell
	void SetAsleep(bool bOn);               // asleep it looks up a few times a second and does nothing else
	void Urge(float Seconds);               // attack as soon as it can, this many seconds from now
	bool IsReady() const { return RestLeft <= 0.f && (Mind == EGloamMind::Chase || Mind == EGloamMind::Hold); }

protected:
	virtual void OnPossess(APawn* InPawn) override;

private:
	friend class UGloamGuard;               // trial: reads how much of a wind-up is left
	enum class EWalk : uint8 { Still, Path, Steer };

	void Enter(EGloamMind Next, float Seconds);
	void LookOut(AGloamFoe& Foe);
	void Decide(AGloamFoe& Foe);
	void BeginMove(AGloamFoe& Foe, const FGloamFoeMove& Next);
	void WalkTo(AGloamFoe& Foe, AActor* Target, float Distance, bool bClear);
	void Stroll(AGloamFoe& Foe, const FGloamProwl& How);
	void StepAway(AGloamFoe& Foe, const FVector& From);
	void WalkRound(AGloamFoe& Foe, const FVector& Centre, float Distance);
	void StandStill(AGloamFoe& Foe);
	void WatchTravel(AGloamFoe& Foe);
	void FaceTravel(AGloamFoe& Foe, bool bTravel);
	void TurnTowards(AGloamFoe& Foe, const FVector& Point, float DegreesPerSecond, float DeltaTime);
	FVector Spread(const AGloamFoe& Foe) const;
	// Which way round the target is freer of others: above zero turns from X to Y. Never beyond -1..1.
	float Crowding(const AGloamFoe& Foe, const FVector& Centre) const;
	bool Flank(AGloamFoe& Foe, const FVector& There, float Distance);
	bool MayStart(const AGloamFoe& Foe) const;                  // nobody near has begun a blow just now
	void NoteStart(AGloamFoe& Foe);

	TWeakObjectPtr<AGloamFoe> Body;
	TWeakObjectPtr<AActor> PathGoal;
	FGloamFoeMove Move;
	EGloamMind Mind = EGloamMind::Dormant;
	EWalk Walk = EWalk::Still;
	FVector SteerWay = FVector::ZeroVector;
	FVector LastSpot = FVector::ZeroVector;
	float SteerPace = 1.f;
	float StateTime = 0.f;
	float StateSeconds = 0.f;
	int32 WindupMarks = 0;                 // subsequent marks start at the first strike, not the first windup
	float ThinkLeft = 0.f;
	float RestLeft = 0.f;                   // until the next attack may start
	float FlowLeft = 0.f;                   // while above zero, follow the floor grid instead of the navmesh
	float TravelClock = 0.f;
	float RoundWay = 1.f;
	float RoundRest = 0.f;                  // a wall turned it round: it does not turn back at once
	float FlankRest = 0.f;                  // got stuck on the way round: walks up by the path for a while
	bool bFlanking = false;
	bool bFacesTravel = true;
};
