// The hero's own reflection, for the Mirror Duel (section 7.2 of DESIGN_V3.md). Not a kind of its own: it is never rolled.
#pragma once

#include "GloamFoe.h"
#include "GloamMirrorHero.generated.h"

// Wears the hero's body, holds the hero's weapon and has four moves shaped like that class's skills.
UCLASS()
class AGloamMirrorHero : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamMirrorHero(const FObjectInitializer& Init = FObjectInitializer::Get());

	// Makes one. Class Count means the hero's own, as when the game mode spawns this class directly. Null without a hero.
	// It gives no loot by itself: whoever staged the duel rewards it, for example from its OnFallen.
	static AGloamMirrorHero* Conjure(const UObject* WorldContext, const FVector& At, float HealthShare = 1.f, bool bHunting = true,
		EGloamHeroClass Class = EGloamHeroClass::Count);

	virtual void Setup(const FGloamFoeSpawn& InSpawn) override;
	EGloamHeroClass Reflects() const { return Worn; }

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;
	virtual void FallShown() override;

private:
	static constexpr int32 MoveCount = 4;
	static constexpr int32 DropCount = 4;
	static EGloamHeroClass NextClass;       // read by Setup, set only while Conjure spawns; Count: the hero's own

	FName WeaponShape(EGloamSlot Slot) const;

	EGloamHeroClass Worn = EGloamHeroClass::Wizard;
	float Rest[MoveCount] = {};             // each move rests by itself, as the hero's skills do
	int32 LastMove = INDEX_NONE;
	FVector Drops[DropCount];               // where the rain falls
	TArray<int32> RainWarnings;
	int32 DropsDone = 0;
	FVector RushWay = FVector::ForwardVector;
	float RushLength = 0.f;
	bool bLanded = false;
	float RoundWay = 1.f;
	float StepLeft = 0.f;                   // above zero: it steps aside, and blows pass it
	float StepRest = 2.f;
	FVector StepWay = FVector::ZeroVector;
};
