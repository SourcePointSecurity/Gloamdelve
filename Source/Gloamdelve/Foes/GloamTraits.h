// Elite traits. One component on the foe holds all of its traits; section 3.1 of the design has the rules.
#pragma once

#include "GloamTypes.h"
#include "Foes/GloamFoeHand.h"
#include "Components/ActorComponent.h"
#include "GloamTraits.generated.h"

class AGloamCreature;
class AGloamFoe;
class UStaticMeshComponent;

UCLASS()
class UGloamTraits : public UActorComponent
{
	GENERATED_BODY()

public:
	UGloamTraits();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick) override;

	void Begin(AGloamFoe* InFoe, const TArray<EGloamTrait>& InTraits);
	bool Has(EGloamTrait Trait) const { return Traits.Contains(Trait); }

	float Filter(const FGloamHit& Hit, float Amount, const AActor* Causer);   // plates, mirrors; below zero: turned away
	void Dealt(float Amount);                           // siphoning
	void FoeFell();                                     // twins, bursts
	void LetGo();                                       // back to sleep or gone: end what ties it to others
	bool IsMirroring() const { return MirrorLeft > 0.f; }
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	float Pace() const;                                 // movement and attack speed

	static FLinearColor TraitColour(EGloamTrait Trait);

	// ---- Round four: the rules are in GloamTraits4.h, the code in GloamTraits4.cpp.
	static bool MaySuitBoss(EGloamTrait Trait);
	static void Mourn(const AGloamFoe& Fallen);          // whoever mourns nearby takes a flame
	void Struck(const FVector& From, const FVector& To, float Reach, bool bLine, const FGloamHit& Hit);     // Resounding: a blow has landed there
	int32 NumFlames() const { return Flames; }

private:
	struct FEcho
	{
		FGloamOwnMark Mark;
		FVector From = FVector::ZeroVector;
		FVector To = FVector::ZeroVector;
		float Reach = 0.f;
		bool bLine = false;
		FGloamHit Hit;
	};

	float FilterFour(const FGloamHit& Hit, float Amount, const AActor* Causer);
	void TickFour(float DeltaTime);
	void TickHome(float DeltaTime);
	void TickHollow();
	void TickMoon(float DeltaTime);
	void TickSnare(float DeltaTime, bool bHeld);
	void TickEcho(float DeltaTime);
	void TickFlames(float DeltaTime);
	void TickSwap(float DeltaTime, bool bHeld);
	void TickStones(float DeltaTime, bool bHeld);
	void EndFour(bool bForGood);                         // asleep, fallen or gone

	UPROPERTY() TObjectPtr<UStaticMeshComponent> HomeLamp;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> BackLight;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> FlameParts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> StoneParts;
	FGloamOwnMark Snares[3];
	FGloamOwnMark SwapMine;
	FGloamOwnMark SwapHis;
	TArray<FEcho> Echoes;
	FVector HomeAt = FVector::ZeroVector;
	float HomeAway = 0.f;
	int32 HomePool = 0;
	float MoonLeft = 2.f;
	float SnareLeft = 3.f;
	float SwapLeft = 4.f;
	float StoneAngle = 0.f;
	float StoneRest = 0.f;
	float StoneFall = 1.f;                               // 1 in the air, 0 on the floor
	float FlameTurn = 0.f;
	int32 Flames = 0;
	bool bHomeLit = false;
	bool bMoonUp = false;
	bool bEchoNow = false;                               // the second blow does not sound again
	bool bEchoOwed = false;
	bool bWasStriking = false;

	void AfterHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit);
	void ShowPlates();
	void Split();
	void TickKindled(float DeltaTime);
	void TickTide(float DeltaTime);
	void TickOverwound(float DeltaTime);
	void TickShroud(float DeltaTime);
	void TickMagnet(float DeltaTime);
	void TickBrood(float DeltaTime);
	void TickMirror(float DeltaTime);
	void TickChain(float DeltaTime);
	AGloamFoe* FindMate() const;
	void Burst();

	TWeakObjectPtr<AGloamFoe> Foe;
	TArray<EGloamTrait> Traits;

	FVector LastEmber = FVector::ZeroVector;
	float EmberLeft = 0.f;
	FVector RingAt = FVector::ZeroVector;
	float TideLeft = 3.f;
	int32 TideMark = 0;
	float RingLeft = 0.f;                               // above zero while a ring is announced
	float SparkRest = 0.f;
	float WindLeft = 8.f;
	float PlateRest = 0.f;                              // above zero while the plates are off
	int32 PlateHits = 0;
	float ShownLeft = 0.f;                              // the shroud stays off this long
	float PullClock = 4.f;
	float PullLeft = 0.f;
	float BroodLeft = 4.f;
	TArray<TWeakObjectPtr<AGloamFoe>> Brood;
	float CopyHealth = 0.f;
	float CopyDamage = 0.f;

	float MirrorClock = 3.f;                            // until it shines again
	float MirrorLeft = 0.f;                             // above zero while shots are thrown back
	float ThrowRest = 0.f;

	TWeakObjectPtr<AGloamFoe> Mate;                     // the other end of the line
	TWeakObjectPtr<AGloamFoe> OwnMate;      // the plain one it called for itself: it may tie itself to that one again
	int32 ChainHandle = 0;
	float ChainWarm = 0.f;                              // above zero: the line is there but does not burn yet
	float ChainRest = 0.f;                              // until it may burn the hero again
	float MateLook = 0.4f;
	int32 MatesHad = 0;
	bool bChainShown = false;
	FVector BurstAt = FVector::ZeroVector;
	int32 BurstWarning = 0;
	bool bBurstWarned = false;
};
