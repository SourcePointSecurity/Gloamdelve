// The six common foes: their bodies and their attacks. Numbers come from GloamRules::Foe.
#pragma once

#include "GloamFoe.h"
#include "GloamFoeKinds.generated.h"

// Four-legged silt crawler. Swarms and lunges.
UCLASS()
class AGloamSiltling : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamSiltling(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) override;

private:
	FVector LungeWay = FVector::ForwardVector;
	bool bLanded = false;
};

// Drowned brass attendant with a maul.
UCLASS()
class AGloamBrassUsher : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamBrassUsher(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
};

// Floating fish with a lit lure. Keeps its distance and spits.
UCLASS()
class AGloamWickAngler : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamWickAngler(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
};

// Robed bell carrier. Mends and hurries the others, and keeps away.
UCLASS()
class AGloamChimeTender : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamChimeTender(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;

private:
	const AGloamFoe* Neediest() const;      // the one of hers who has lost most
	float RoundWay = 1.f;
};

// Walking growth. Runs in, swells and bursts; the burst hurts its neighbours too.
UCLASS()
class AGloamSwellcap : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamSwellcap(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) override;
	virtual void AwakeTick(float DeltaTime) override;

private:
	float SwellSeconds = 0.f;               // above zero while swelling
	float Swell = 0.f;                      // 0..1
};

// Brass wading bird with a lens for a head. Announces a line, then burns along it.
UCLASS()
class AGloamGlassHeron : public AGloamFoe
{
	GENERATED_BODY()

public:
	AGloamGlassHeron(const FObjectInitializer& Init = FObjectInitializer::Get());

protected:
	virtual void BuildBody() override;
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) override;
	virtual void WindupBegan(const FGloamFoeMove& Move) override;
	virtual void StrikeBegan(const FGloamFoeMove& Move) override;

private:
	FVector BeamFrom = FVector::ZeroVector;
	FVector BeamTo = FVector::ZeroVector;
};
