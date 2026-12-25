// The game stops by itself when the pad drops out, when another window comes to the front, and when the computer has slept.
// Going on, the picture runs up to speed over a second and a half, and the first press casts nothing.
// The decisions are in GloamPadRules.h, without Unreal, and tested in Ahead/Core/FloorSave.
//
// Nothing has to call it except the controller, which passes what it is about to send to the wizard through Filter.
#pragma once

#include "Containers/Ticker.h"
#include "Hero/GloamPadRules.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GloamPadGuard.generated.h"

struct FGloamIntent;

UCLASS()
class UGloamPadGuard : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGloamPadGuard* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static void Filter(const UObject* WorldContext, FGloamIntent& Intent);       // takes the skills out that must not be cast yet
	static FText Words(const UObject* WorldContext);                             // for the pause page: why the game stands. Empty when the player did it

	void Pretend(GloamPadRules::EEvent What) { Tell(What); }                     // for the console

private:
	bool Tick(float DeltaTime);
	bool Tell(GloamPadRules::EEvent What);
	void PadChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId Device);
	void SetSpeed(UWorld* World, float Wanted);

	GloamPadRules::FGuard Guard;
	GloamPadRules::FFirstPress First;
	uint32 LastDown = 0;                         // skill buttons, as the controller last had them
	FTSTicker::FDelegateHandle Ticker;
	FDelegateHandle PadHandle;
	TWeakObjectPtr<UWorld> Slowed;               // whose time is ours just now
	float Given = 1.f;                           // our share in its time
	double LastWall = 0.0;
	double LastAwake = 0.0;
	bool bWasActive = false;                     // the window has been in front since the last stop
	bool bPauseSeen = false;                     // the pause page was open since the game last ran
	bool bPadLost = false;                       // told between two frames
};
