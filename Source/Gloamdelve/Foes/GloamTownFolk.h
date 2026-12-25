// Who lives in Bellglass Town: the Tin Warden, the Shutterback and the Wax Dancers. Docs/DESIGN_REGIONS.md has their rules.
// The numbers of a row come from GloamRules::Foe, the bodies from Docs/ART_V4B.md, with older parts as long as those are missing.
#pragma once

#include "GloamFoe.h"
#include "Foes/GloamFoeHand.h"
#include "GloamTownFolk.generated.h"

class USpotLightComponent;
class UStaticMeshComponent;

// The numbers of their attacks, where the tests can read them. A warning is the least that is left when a trait hurries the foe.
namespace GloamTownFolk
{
	inline constexpr float SeeReach = 900.f;            // how far the warden's lamp shows him anything
	inline constexpr float SeeHalf = 25.f;              // degrees to either side
	inline constexpr float WhistleReach = 1400.f;
	inline constexpr float WhistleWarning = 1.2f;
	inline constexpr int32 WhistleMost = 4;
	inline constexpr float BatonRadius = 150.f;
	inline constexpr float BatonAhead = 90.f;
	inline constexpr float BatonWarning = 0.95f;
	inline constexpr float BatonLeast = 0.88f;
	inline constexpr float DashLength = 700.f;
	inline constexpr float DashHalf = 60.f;
	inline constexpr float DashWarning = 0.8f;
	inline constexpr float DashLeast = 0.69f;

	inline constexpr float WelcomeReach = 320.f;        // a Shutterback opens for whoever comes this near
	inline constexpr float WelcomeWarning = 0.9f;
	inline constexpr float SlateRadius = 90.f;
	inline constexpr float SlateWarning = 0.85f;        // its own clock: nothing hurries it
	inline constexpr float SlateGap = 0.25f;
	inline constexpr float BiteLength = 380.f;
	inline constexpr float BiteGap = 4.f;               // the jaws reach this much further than the body
	inline constexpr float BiteWarning = 0.85f;
	inline constexpr float BiteLeast = 0.74f;
	inline constexpr float ShutSeconds = 2.5f;
	inline constexpr float ShutShare = 0.4f;            // of a blow from the front goes through the shutters

	inline constexpr float ThreadLeastWide = 300.f;
	inline constexpr float ThreadMost = 900.f;
	inline constexpr float ThreadHalf = 40.f;
	inline constexpr float ThreadWarning = 0.8f;
	inline constexpr float ThreadLeast = 0.64f;
	inline constexpr float ThreadBurns = 0.5f;
	inline constexpr float SpinRadius = 130.f;
	inline constexpr float SpinWarning = 0.9f;
	inline constexpr float SpinLeast = 0.83f;
	inline constexpr float SoftSeconds = 3.f;           // after ember
	inline constexpr float BowSeconds = 1.5f;

	bool InLamp(const FVector& Eye, const FVector& Facing, const FVector& Point);       // the warden's cone, without walls
	bool FromFront(const FVector& Body, const FVector& Facing, const FVector& Blow);    // which side of a Shutterback a blow comes from
	FVector Opposite(const FVector& Mate, const FVector& Hero, float Ring);             // where the second dancer has to stand so that the hero is between them
}

// A tall tin constable with a lamp for a face. He walks a fixed round, and what is outside his lamp he does not see.
UCLASS()
class AGloamTinWarden : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamTinWarden(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual bool IsUnaware() const override { return !bSeen; }
	void Alarm();                               // he has seen the hero, or somebody of his has

protected:
	virtual void BuildBody() override;
	virtual void WokeUp() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void FallShown() override;
	virtual bool MayFlank() const override { return bSeen; }

private:
	void PlanRound();
	void Whistle();

	UPROPERTY() TObjectPtr<USpotLightComponent> Lamp;
	TArray<FVector> Round;
	int32 Corner = 0;
	float StandLeft = 0.f;                      // at each corner he stops and looks
	float Noticed = 0.f;                        // seconds the hero has stood in the light
	float Blink = 0.f;
	FVector RunWay = FVector::ForwardVector;
	float RunLeft = 0.f;
	float WindLeft = 0.f;                       // he winds himself up after a dash
	float WindBeat = 0.f;
	bool bSeen = false;
	bool bWhistled = false;
	bool bLanded = false;
};

// Broad and friendly, with a little house on its back. Shut, it is a doorway with two eyes.
UCLASS()
class AGloamShutterback : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamShutterback(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual bool IsUnaware() const override { return bFolded; }
	virtual bool MayBeLocked() const override { return !bFolded && Super::MayBeLocked(); }

protected:
	virtual void BuildBody() override;
	virtual void WokeUp() override;
	virtual void DozedOff() override;
	virtual bool CanAct() const override { return !bFolded; }
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual float TurnSpeed() const override;
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	struct FSlate
	{
		FGloamOwnMark Mark;
		FVector At = FVector::ZeroVector;
		float WarnIn = 0.f;                     // until it is announced
		bool bThrown = false;
	};

	void Open();                                // good evening
	void ShowHouse(float DeltaTime);
	void TickSlates(float DeltaTime);
	void DropSlates();
	bool IsShut() const { return bFolded || bGuarding; }

	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Tiles;
	TArray<FSlate, TInlineAllocator<3>> Slates;
	FVector RunWay = FVector::ForwardVector;
	float RunLeft = 0.f;
	float Shown = 0.f;                          // 0 shut, 1 open
	float Struck = 0.f;                         // blows from the front that it still feels
	float ShutRest = 0.f;
	float SlateRest = 0.f;
	float BlinkLeft = 2.f;
	bool bFolded = true;                        // still a piece of the street
	bool bGreeted = false;
	bool bGuarding = false;
	bool bLanded = false;
};

// Always two, with a thread of light between them. Stand anywhere but between them.
UCLASS()
class AGloamWaxDancer : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamWaxDancer(const FObjectInitializer& Init = FObjectInitializer::Get());
	bool IsLead() const { return bLead; }
	bool IsSoft() const { return SoftLeft > 0.f; }
	AGloamWaxDancer* GetPartner() const { return Partner.Get(); }
	USceneComponent* GetPalm() const { return Palm; }

protected:
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return HoldLeft <= 0.f && BowLeft <= 0.f; }
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void DozedOff() override;
	virtual void Tick(float DeltaTime) override;
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual bool MayFlank() const override { return false; }

private:
	AGloamWaxDancer* FindFree() const;
	void Join(AGloamWaxDancer& Other);
	void PartnerFell();
	bool IsPairUp() const;                      // both stand, are awake and not busy
	void ShowThread(bool bOn);

	UPROPERTY() TObjectPtr<USceneComponent> Palm;
	UPROPERTY() TObjectPtr<USceneComponent> Skirt;
	UPROPERTY() TObjectPtr<USceneComponent> Flame;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Puddle;
	TWeakObjectPtr<AGloamWaxDancer> Partner;
	int32 Thread = 0;
	FVector ThreadFrom = FVector::ZeroVector;
	FVector ThreadTo = FVector::ZeroVector;
	float RoundWay = 1.f;
	float LookLeft = 0.f;
	float HoldLeft = 0.f;                       // stands still for the thread or while the other turns
	float BowLeft = 0.f;
	float SoftLeft = 0.f;
	float ThreadRest = 1.5f;
	float SkirtTurn = 0.f;
	float PuddleAge = -1.f;                     // seconds since it fell, while the wax spreads
	FVector PuddleSize = FVector::OneVector;
	int32 MoveNow = 0;                          // the attack it is in
	bool bLead = true;
	bool bHadPartner = false;
	bool bAlone = false;
	bool bLanded = false;
};
