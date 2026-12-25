// Somebody who is on a floor and is neither a foe nor a companion: whoever stands at a crossing, brings an echo, comes to collect a
// debt or fights along for one floor. He has a body, a place and a manner; what he says and wants is known to World/GloamCrossings.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/Actor.h"
#include "GloamGuest.generated.h"

class AGloamFoe;
class AGloamGameMode;
class UCapsuleComponent;
class UGloamBody;
class UStaticMeshComponent;
enum class EGloamAct : uint8;

UENUM()
enum class EGloamGuestManner : uint8
{
	Stands,             // and turns to the hero when he is near
	Helps,              // walks with him and strikes what is awake, until the floor or his time ends
	Leaves              // runs from the hero and is gone
};

UCLASS(NotPlaceable, Transient)
class AGloamGuest : public AActor
{
	GENERATED_BODY()

public:
	AGloamGuest();
	virtual void Tick(float DeltaTime) override;
	virtual FVector GetVelocity() const override { return Going; }          // the legs of the body read this

	// Body: SK_ is a figure, SM_ a thing that stands there instead. A figure without its art becomes the trader's shape.
	void Wear(FName Body, EGloamAct Habit);
	void Speak(float Seconds);
	void Help(float Seconds);                                               // 0: as long as the floor
	void Leave();
	EGloamGuestManner GetManner() const { return Manner; }
	int32 GetStruck() const { return Struck; }

	// What one of his blows does on this floor: a share of a common foe's health, so that he is as useful on floor 60 as on 6.
	static float BlowOn(int32 Floor);

	static constexpr float Trunk0 = 34.f;                                   // the width of a person
	static constexpr float HalfTall = 90.f;

private:
	void TickStands(float DeltaTime);
	void TickHelps(float DeltaTime);
	void TickLeaves(float DeltaTime);
	bool StepTo(const AGloamGameMode& Mode, const FVector& Way, float Speed, float DeltaTime);      // false: something is in the way
	void Face(const FVector& Way, float DeltaTime);
	AGloamFoe* PickFoe(const AGloamGameMode& Mode, const FVector& Hero) const;

	UPROPERTY() TObjectPtr<UCapsuleComponent> Trunk;
	UPROPERTY() TObjectPtr<UGloamBody> Figure;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> StandIn;
	TWeakObjectPtr<AGloamFoe> Foe;
	EGloamGuestManner Manner = EGloamGuestManner::Stands;
	EGloamAct Habit;
	FVector Going = FVector::ZeroVector;
	float HomeYaw = 0.f;
	bool bHomeKnown = false;
	bool bThing = false;                                                    // does not turn
	bool bLooking = false;
	float ActClock = 0.f;
	float TalkLeft = 0.f;
	float Left = -1.f;                                                      // seconds he still helps; below 0: no end
	float Rest = 0.f;                                                       // until the next blow
	float BlowIn = -1.f;                                                    // the blow that has begun lands
	float LookLeft = 0.f;
	float Gone = 0.f;
	int32 Struck = 0;
};
