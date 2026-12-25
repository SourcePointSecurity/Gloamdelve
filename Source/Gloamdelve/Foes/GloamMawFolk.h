// Who lives in the Sleeper: Cling Lampreys, Pearl Diggers and Dreamcalves. Docs/DESIGN_REGIONS.md has their rules.
// The numbers of a row come from GloamRules::Foe, the bodies from Docs/ART_V4B.md, with older parts as long as those are missing.
#pragma once

#include "GloamFoe.h"
#include "Foes/GloamFoeHand.h"
#include "GloamMawFolk.generated.h"

class UStaticMeshComponent;

// The numbers of their attacks, where the tests can read them.
namespace GloamMawFolk
{
	inline constexpr float LeapRadius = 80.f;
	inline constexpr float LeapCrouch = 0.45f;
	inline constexpr float LeapFlight = 0.35f;
	inline constexpr float LeapLeast = 0.71f;           // crouch and flight together
	inline constexpr float LeapReach = 430.f;
	inline constexpr float BackSeconds = 1.2f;          // on its back after a miss
	inline constexpr float ClingSeconds = 4.f;
	inline constexpr float ClingBite = 0.25f;           // of its blow, once a second

	inline constexpr float LobRadius = 130.f;
	inline constexpr float LobSwing = 0.45f;
	inline constexpr float LobFlight = 0.55f;           // its own clock
	inline constexpr float LobLeast = 0.83f;
	inline constexpr float DiveSeconds = 0.4f;
	inline constexpr float HumpSpeed = 420.f;           // slower than anybody walks
	inline constexpr float HumpSeconds = 2.5f;
	inline constexpr float RiseRadius = 150.f;
	inline constexpr float RiseWarning = 0.95f;         // its own clock
	inline constexpr float NacreShare = 0.2f;
	inline constexpr float NacreSeconds = 8.f;
	inline constexpr float StoneRolls = 600.f;

	inline constexpr float RushLength = 520.f;
	inline constexpr float RushGap = 4.f;
	inline constexpr float RushWarning = 0.9f;
	inline constexpr float RushLeast = 0.75f;
	inline constexpr float SighRadius = 200.f;
	inline constexpr float SighWarning = 1.1f;
	inline constexpr float SighLeast = 1.0f;
	inline constexpr float SighSlow = 0.4f;
	inline constexpr float SighSlowSeconds = 2.f;
	inline constexpr float EchoHealth = 0.25f;
	inline constexpr int32 Echoes = 3;                  // with the true one

	EGloamRarity OneBetter(EGloamRarity Rarity);        // by worth, never one of a set
	FGloamItem Pearl(int32 FloorSeed, int32 Floor);     // the same floor always gives the same one
	float ShellTakes(float& Shell, float Amount, bool bVolt);    // what is left of the blow; Shell becomes what is left of the shell
}

// A shell of mother of pearl that a digger has given to somebody.
namespace GloamNacre
{
	void Give(AGloamFoe& Foe, float Amount, float Seconds);
	bool Has(const AGloamFoe& Foe);
	float Weigh(AGloamFoe& Foe, const FGloamHit& Hit, float Amount);     // AGloamFoe::FilterHit asks; nearly always there is none
	void Forget(AGloamFoe& Foe);
}

// Leaps at the hero and stays there. A dodge throws all of them off.
UCLASS()
class AGloamClingLamprey : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamClingLamprey(const FObjectInitializer& Init = FObjectInitializer::Get());
	bool IsClinging() const { return ClingLeft > 0.f; }

protected:
	virtual void BuildBody() override;
	virtual bool CanAct() const override { return ClingLeft <= 0.f && BackLeft <= 0.f; }
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void DozedOff() override;
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void TakeHold(AGloamWizard& Hero);
	void LetLoose(bool bOnBack);
	void LieOnBack(float Seconds);
	void ShowMouth(float Wide);

	FGloamOwnMark Mark;
	FVector LeapFrom = FVector::ZeroVector;
	float Flown = 0.f;
	float RoundWay = 1.f;
	float ClingLeft = 0.f;
	float ClingBeat = 0.f;
	float ClingTurn = 0.f;                      // which side of the hero it hangs on
	float BackLeft = 0.f;
};

// Swallowed long ago and still digging. Throws stomach stones, dives, and coats its fellows in nacre.
UCLASS()
class AGloamPearlDigger : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamPearlDigger(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void Fall(AActor* Causer) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual bool MayFlank() const override { return false; }

private:
	AGloamFoe* FindPatient() const;
	void ComeUp();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Stone;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Hump;
	TWeakObjectPtr<AGloamFoe> Patient;
	FGloamOwnMark LobMark;
	FGloamOwnMark RiseMark;
	FVector StoneFrom = FVector::ZeroVector;
	FVector StoneTo = FVector::ZeroVector;
	float LobTotal = 1.f;
	float Follow = 0.f;                         // seconds the hump has moved
	float DiveRest = 4.f;
	float NacreRest = 2.f;
	float HumpBeat = 0.f;
	bool bStoneFlies = false;
	bool bUnder = false;
};

// Lies where the digger's throw left it. A blow of the hero sends it rolling, and it does not ask whose foot it rolls over.
UCLASS(NotPlaceable, Transient)
class AGloamStomachStone : public AActor
{
	GENERATED_BODY()

public:
	AGloamStomachStone();
	virtual void Tick(float DeltaTime) override;
	static AGloamStomachStone* Leave(AGloamFoe& By, const FVector& At);
	static int32 Blow(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach, AActor* Causer);  // returns how many it moved
	static int32 Count(const UObject* WorldContext);

protected:
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Break();

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Look;
	TWeakObjectPtr<AActor> Pusher;
	TArray<TWeakObjectPtr<AGloamFoe>> Struck;
	FVector Way = FVector::ForwardVector;
	float RollLeft = 0.f;
	float Age = 0.f;
	float Turned = 0.f;
	int32 Floor = 1;
};

// Walks in its sleep and harms nobody. Struck, it wakes as three, and only one of the three is there.
UCLASS()
class AGloamDreamcalf : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamDreamcalf(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual bool IsUnaware() const override { return bDreaming; }
	virtual bool MayBeLocked() const override { return !bDreaming && Super::MayBeLocked(); }
	bool IsDreaming() const { return bDreaming; }
	bool IsTrue() const { return !bEcho; }               // the one with a shadow
	void Startle();                                      // for the console: as if somebody had struck it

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
	virtual void Fall(AActor* Causer) override;
	virtual void FallShown() override;
	virtual bool MayFlank() const override { return !bDreaming; }

private:
	void BecomeEcho(AGloamDreamcalf& Of);
	void ShowAwake();
	void Vanish();
	void DreamOn(float DeltaTime);
	void LeavePearl();
	bool IsRoomClear() const;
	bool MayRush() const;                       // one of the three at a time

	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shade;
	TWeakObjectPtr<AGloamDreamcalf> Truth;      // of an echo: the one that casts the shadow
	TArray<TWeakObjectPtr<AGloamDreamcalf>> Copies;
	FVector Home = FVector::ZeroVector;
	FVector Stroll = FVector::ZeroVector;
	FVector RunWay = FVector::ForwardVector;
	float RunLeft = 0.f;
	float StrollLeft = 0.f;
	float RoundWay = 1.f;
	float ClearFor = 0.f;
	float LieLeft = 0.f;
	float LookLeft = 1.f;
	float SighRest = 3.f;
	float MistLeft = 0.f;
	bool bDreaming = true;
	bool bEcho = false;
	bool bWantsUp = false;                      // struck: it wakes on the next tick, when the blow is over
	bool bLying = false;
	bool bGaveGift = false;
	bool bLanded = false;
};
