// Unattended play tests. -GloamTour=<text file> plays a list of steps with a virtual pad, takes pictures and logs facts.
// Never created in shipping builds or without the switch.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamTour.generated.h"

class AGloamWizard;

UCLASS()
class UGloamTour : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override;

	// A picture of the tour costs a long frame of its own, which no player ever sees. The meters leave it out.
	static bool JustShot();

private:
	// Steps, one per line; # starts a comment:
	//   ready [limit]        wait for a floor             wait <seconds>
	//   tap <key> [seconds]  press and let go             down <key> / up <key>
	//   axis <key> <value>   hold a stick or trigger      calm: let go of everything
	//   hunt <seconds>       walk to foes and fight       exit <seconds>: walk to the hatch
	//   shot <name>          picture with the interface   report: log facts and frame times
	//   anything else        console command
	void Begin(const FString& Line);
	void Finish(int32 Code);
	void Button(FName Key, bool bDown);
	void SendAxes();
	void Calm();
	void Report();
	void Hunt(float DeltaTime);
	void WalkTo(const AGloamWizard& Wizard, const FVector& Goal);
	void Stick(const TCHAR* Side, const FVector& Direction);

	TArray<FString> Steps;
	int32 Next = 0;
	FString Mode;                    // the step that is still running
	float Left = 0.f;                // seconds until it ends
	FName Tapped;
	TMap<FName, float> Axes;
	TSet<FName> Buttons;
	float SpellClock = 0.f;
	int32 Frames = 0;
	double FrameSum = 0.0;
	double FrameWorst = 0.0;
	bool bRunning = false;
};
