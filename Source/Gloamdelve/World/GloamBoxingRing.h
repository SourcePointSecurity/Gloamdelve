// A bout with Bo on the deck. He stands in the middle, every blow is drawn on the boards before it lands, and now and then he drops
// his guard: then a press beside him counts. Nobody loses health. Rules: Rules/GloamBoxing. Round six, G1.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/GloamBoxing.h"
#include "GloamBoxingRing.generated.h"

class AGloamErrandThing;
class AGloamGameMode;
class AGloamHomeFigure;
class AGloamUsable;
class AGloamWizard;

UCLASS(NotPlaceable, Transient)
class AGloamBoxingRing : public AActor
{
	GENERATED_BODY()

public:
	AGloamBoxingRing();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	FSimpleDelegate OnOver;                                 // the deck is as it was; this actor is about to go
	void Begin(AGloamGameMode& InMode, AGloamHomeFigure& InBo, bool bInHard, int32 Seed);

private:
	enum class EStep : uint8 { Gong, Shows, Rests, Over };

	void Show(const AGloamWizard& Hero);
	void Land(AGloamWizard& Hero);
	void OnPress(AGloamUsable* Thing, AGloamWizard* Wizard);
	void End(bool bLeft);
	void ClearMark();

	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	TWeakObjectPtr<AGloamHomeFigure> Bo;
	TWeakObjectPtr<AGloamUsable> Guard;
	TArray<TWeakObjectPtr<AGloamErrandThing>> Posts;
	TArray<GloamBoxing::FBlow> Plan;
	GloamBoxing::FScore Score;
	FVector Middle = FVector::ZeroVector;
	FVector Mark = FVector::ZeroVector;                     // where the hero stood when the blow was shown
	EStep Step = EStep::Gong;
	float Clock = 3.f;
	float Outside = 0.f;
	int32 At = 0;
	int32 Warning = 0;
	int32 Need = 1;                                         // openings to be used, of the whole bout
	bool bHard = false;
	bool bUsed = false;
};
