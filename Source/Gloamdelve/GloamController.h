// Input actions, mappings and device detection. Turns input into calls on the wizard, the game mode and the UI.
// OWNER: package 2. Public section is frozen; the owner may add private members.
#pragma once

#include "GloamTypes.h"
#include "GameFramework/PlayerController.h"
#include "Hero/GloamFlow4.h"
#include "Hero/GloamSecondHand.h"
#include "GloamController.generated.h"

class FGloamDeviceWatcher;
class UInputAction;
class UInputMappingContext;

UCLASS()
class AGloamController : public APlayerController
{
	GENERATED_BODY()

public:
	AGloamController();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;

	static AGloamController* Find(const UObject* WorldContext);

	bool IsUsingPad() const { return bUsingPad; }
	TMulticastDelegate<void(bool /*bPad*/)> OnDeviceChanged;

	// Short badge text for a prompt, for example "A" or "Space".
	static FText ButtonLabel(EGloamInput Input, bool bPad);
	static FKey PadButton(EGloamInput Input);

	void Rumble(float Strength, float Seconds);                // respects the option and does nothing on keyboard

protected:
	virtual void PlayerTick(float DeltaTime) override;
	virtual void OnPossess(APawn* NewPawn) override;
	virtual void OnUnPossess() override;

private:
	void AppActiveChanged(const bool bActive);
	void ApplyDevice(bool bPad, bool bForce);
	void RoutePlay();                                          // sends this frame's input to the wizard
	bool RouteMenus();                                         // true when a screen was opened
	bool Pressed(EGloamInput Input) const { return (PressedBits & (1u << GloamIndex(Input))) != 0; }
	bool Held(EGloamInput Input) const { return (HeldBits & (1u << GloamIndex(Input))) != 0; }
	void EndPeek();                                            // takes the map away again that Peek showed
	bool IsLeftOver(EGloamInput Input) const;                  // its key went down inside a menu and is still down

	bool bUsingPad = true;

	UPROPERTY() TArray<TObjectPtr<UInputAction>> Actions;      // one per EGloamInput
	UPROPERTY() TObjectPtr<UInputAction> MoveStickAction;
	UPROPERTY() TObjectPtr<UInputAction> MoveKeysAction;
	UPROPERTY() TObjectPtr<UInputAction> AimStickAction;
	UPROPERTY() TObjectPtr<UInputMappingContext> PlayContext;

	TSharedPtr<FGloamDeviceWatcher> Watcher;
	FDelegateHandle AppActiveHandle;

	// Filled by the action callbacks each frame, then cleared.
	uint32 PressedBits = 0;
	uint32 HeldBits = 0;
	FVector2D MoveStick = FVector2D::ZeroVector;
	FVector2D MoveKeys = FVector2D::ZeroVector;
	FVector2D AimStick = FVector2D::ZeroVector;
	bool bWasBlocked = true;
	bool bFlushWanted = false;
	bool bPeeking = false;
	GloamSecondHandRules::FPeekClock PeekClock;                // with a second calling: a short press turns the hand

	// See Hero/GloamFlow4.h.
	FGloamStickCalm CalmMove;
	FGloamStickCalm CalmAim;
	FGloamKeptPress KeptUse;
	FGloamKeptPress KeptTonic;
};
