// The Harrier's hound. It finds its own way, picks its own fights, and gets up again when it is felled.
#pragma once

#include "GloamCreature.h"
#include "GloamHound.generated.h"

class UGloamSpellCaster;
class USceneComponent;

UCLASS()
class AGloamHound : public AGloamCreature
{
	GENERATED_BODY()

public:
	AGloamHound(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	static AGloamHound* Whelp(UGloamSpellCaster* InCaster, int32 InNumber);     // appears beside the hero
	void Grow(bool bRefill);                                    // health from the hero's sheet
	void Send(AGloamCreature* Victim, const FVector& Ground, float Seconds, bool bScorch);   // Hound Call
	void Pounce(AGloamCreature* Victim);                        // Old Huntress: one strong bite at once, wherever it is
	void Notice(AGloamCreature* Victim);                        // the hero struck this one
	void Howl();                                                // head up, for a moment
	void Vanish();
	AGloamCreature* GetPrey() const { return Prey.Get(); }

	// Skill paths of Hound Call lead it for a while: its own mind rests then, and only what is asked for here happens.
	void Lead(float Seconds) { LedLeft = Seconds; }             // asked again each frame
	bool IsLed() const { return LedLeft > 0.f; }
	void LeadRun(const FVector& Way, float Speed, const FVector& Look, float DeltaTime);     // goes round what stands in the way
	void LeadBite(AGloamCreature* Victim, float Share, bool bScorch);                        // a bite of Hound Call at once, in shares of its damage
	void Rouse(AGloamCreature* Victim, float Seconds, bool bScorch);                         // as after a call, but without the leap
	void KeepUp(bool bOn) { bSteadfast = bOn; }                 // it can be hurt but not felled

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;

private:
	enum class EDoing : uint8 { Heel, Chase, Crouch, Leap, Rest };

	void BuildBody();
	void GetUp();
	void Think();                                               // picks the prey
	void Follow(float DeltaTime);
	void Hunt();
	void Spring(bool bFar);
	void StepLeap(float DeltaTime);
	void Bite(AGloamCreature* Victim, bool bLanding, float Share = 1.f);
	void Run(const FVector& Direction, float Speed);
	FVector Steer(const FVector& Direction) const;              // around walls and props that stand in the way
	bool ClearTo(const FVector& Point) const;
	void Fetch();                                               // back to the hero in a puff of dust, when it is lost
	void Turn(const FVector& Direction, float DeltaTime);
	void Animate(float DeltaTime);
	void Bark(float Pitch) const;
	float Quick() const { return RousedLeft > 0.f ? 1.5f : 1.f; }
	EGloamElement Fang() const;                                 // what a bite on the hero's orders carries

	TWeakObjectPtr<UGloamSpellCaster> SourceCaster;
	int32 Number = 0;                                           // the second one keeps to the other side
	TWeakObjectPtr<AGloamCreature> Prey;
	TWeakObjectPtr<AGloamCreature> Called;
	TWeakObjectPtr<AGloamCreature> Noticed;
	float NoticedLeft = 0.f;

	EDoing Doing = EDoing::Heel;
	float DoingTime = 0.f;
	float ThinkLeft = 0.f;
	float UnseenFor = 0.f;
	float StuckFor = 0.f;
	float SinceFight = 10.f;
	float DownLeft = 0.f;
	float RousedLeft = 0.f;
	float BarkLeft = 0.f;
	bool bScorches = false;
	bool bPounces = false;                                      // the next bite counts as ordered
	bool bGlowing = false;

	bool bFarLeap = false;                                      // the one the hero ordered
	float WantsLeap = 0.f;                                      // it still has to get into reach for that
	FVector LeapGoal = FVector::ZeroVector;
	FVector LeapFrom = FVector::ZeroVector;
	float CrouchSeconds = 0.2f;
	float LeapSeconds = 0.2f;

	// The body, moved by hand: the puppet only knows people and beetles.
	UPROPERTY() TObjectPtr<USceneComponent> Core;
	UPROPERTY() TObjectPtr<USceneComponent> Skull;
	UPROPERTY() TObjectPtr<USceneComponent> Tail;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Paws;       // front left, front right, back left, back right
	float Clock = 0.f;
	float Stride = 0.f;
	float IdleFor = 0.f;
	float HowlLeft = 0.f;
	float Kick = 0.f;                                           // recoil from a blow
	float Crouched = 0.f;                                       // these are blended, 0..1
	float Flying = 0.f;
	float Seated = 0.f;
	float Lying = 0.f;
	float HeadYaw = 0.f;
	float Snap = 0.f;

	float LedLeft = 0.f;                                        // a path leads it
	bool bSteadfast = false;
};
