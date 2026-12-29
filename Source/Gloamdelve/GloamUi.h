// All screens, the HUD, messages and damage numbers. Also owns pausing and input mode.
// OWNER: package 6. The public section keeps what it has; the owner may add to it.
#pragma once

#include "GloamTypes.h"
#include "Containers/Ticker.h"
#include "Styling/SlateBrush.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "GloamUi.generated.h"

class AGloamController;
class UGloamCover;
class UGloamHost;
class UGloamHud;
class UTexture2D;

// The brush is the player's strong reference to the texture. The other fields
// are local accounting for recently painted and still-visible pictures.
USTRUCT()
struct FGloamCachedIcon
{
	GENERATED_BODY()

	UPROPERTY() FSlateBrush Brush;
	uint64 Painted = 0;
	int64 Bytes = 0;
};

UCLASS()
class UGloamUi : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	static UGloamUi* Get(const UObject* WorldContext);         // null before the first player exists

	// One screen at a time. Title, HeroSelect, NewHero and Death do not pause; the rest do.
	void OpenScreen(EGloamScreen Screen);                      // None closes and returns to play
	void CloseScreen() { OpenScreen(EGloamScreen::None); }
	void ToggleScreen(EGloamScreen Screen);                    // used by the menu buttons
	EGloamScreen GetScreen() const { return Current; }
	bool IsPlayBlocked() const { return Current != EGloamScreen::None || bLoading; }

	void ShowHud(bool bShow);
	void ToggleMap();                                          // the page of the map; first takes away the one that lies over the play view
	void SetLoading(bool bOn, const FText& Line = FText());    // black cover with one line of text

	void Toast(const FText& Line, const FLinearColor& Colour = FLinearColor::White);  // small, stacks
	void ToastLater(const FText& Line, const FLinearColor& Colour = FLinearColor::White);  // a lesson or news that can wait until nobody attacks
	void Banner(const FText& Title, const FText& Under);       // floor name, boss name, level up
	void Number(const FVector& At, float Amount, bool bCrit, EGloamElement Element, bool bOnHero, const TCHAR* Reaction = nullptr);
	UGloamHud* GetHud() const;                                 // package 6 and its console commands; may be null

	// ---- Version three.
	void ShowMap(bool bShow);                                  // for Peek: the map for as long as the button is held. ToggleMap is separate
	// What somebody says, low in the middle; a new one replaces the old, an empty line ends it. In a fight it waits until nobody attacks,
	// except for a line that belongs to the fight itself (bNow).
	void Caption(const FText& Speaker, const FText& Line, bool bNow = false);

private:
	EGloamScreen Current = EGloamScreen::None;
	bool bLoading = false;

	// Package 6 only, below this line.
	friend class FGloamGui;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	bool Step(float DeltaTime);                                // real time, every frame, also while paused
	bool EnsureWidgets();                                      // makes the three layers for the current controller
	void ApplyMode();                                          // pause, input mode, focus and cursor for Current
	void KeepFocus();
	void DeviceChanged(bool bPad);
	const FSlateBrush* IconBrush(FName IconName);              // null when the picture is missing

	UPROPERTY() TObjectPtr<UGloamHud> Hud;
	UPROPERTY() TObjectPtr<UGloamHost> Host;
	UPROPERTY() TObjectPtr<UGloamCover> CoverLayer;
	UPROPERTY() TMap<FName, FGloamCachedIcon> IconBrushes;
	int64 IconBytes = 0;
	TWeakObjectPtr<AGloamController> BoundTo;
	FDelegateHandle DeviceHandle;
	FTSTicker::FDelegateHandle TickHandle;
	bool bWantHud = true;
	bool bPending = false;                                     // OpenScreen was called before a player existed
};
