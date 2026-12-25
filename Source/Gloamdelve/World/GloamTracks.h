// A trail on the floor and the rare beast at its end (6-B3). At each mark two signs lie side by side, and the habit of the beast
// says which one is right. At the end it may be hunted for its hide, or calmed by whoever comes slowly and stands beside it.
// Rules/GloamTrails has the beasts and the trail.
#pragma once

#include "World/GloamFloorExtras.h"
#include "Rules/GloamTrails.h"
#include "GloamTracks.generated.h"

class UGloamHero;
struct FGloamHit;

UCLASS(NotPlaceable, Transient)
class AGloamTracks : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	static AGloamTracks* Find(const UObject* WorldContext);
	static void Ask(const AGloamGameMode& InMode, UGloamHero& Hero, int32 Floor);     // before anybody reads the floor menu
	static void Plan(AGloamGameMode& InMode);              // before the furniture
	static void Arrive(AGloamGameMode& InMode);
	virtual void Tick(float DeltaTime) override;
	void AddMarks(TArray<FVector>& Out) const;

	bool Describe(const AGloamWizard& Wizard, FText& OutName, FText& OutGives, FText& OutNeeds, FLinearColor& OutColour) const;
	float CalmShare() const;                               // 0: nobody stands beside it
	void Choose(bool bRight);                              // also for the console
	FVector Here() const;                                  // the mark he looks for, or the beast
	static void Want(FName Beast);                         // the console: the next floor has a trail of this one. None: of any

private:
	void Build();
	void ShowStep();
	void Clear();
	void OnSign(AGloamUsable* Thing, AGloamWizard* Wizard, bool bRight);
	void RaiseBeast();
	void OnBeastFell(AGloamCreature* Who, AActor* Causer);
	void Calmed();
	FVector MarkAt(int32 Index) const;

	GloamTrails::FTrail Trail;
	const GloamTrails::FBeast* Beast = nullptr;
	TWeakObjectPtr<AGloamFoe> Body;
	TArray<TWeakObjectPtr<AGloamUsable>> Signs;
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Shown;
	float StoodFor = 0.f;
	float Fright = 0.f;
	float GoneIn = -1.f;                                   // seconds until the calmed one is gone
	float MoteClock = 0.f;
	bool bStarted = false;
	bool bOver = false;
};
