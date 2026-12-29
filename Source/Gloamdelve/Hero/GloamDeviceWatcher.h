// Watches raw input before the game or a menu gets it: which device is in use, and which keys were pressed in a menu.
#pragma once

#include "CoreMinimal.h"
#include "Framework/Application/IInputProcessor.h"
#include "InputCoreTypes.h"

namespace GloamStick
{
	// Radial dead zone. Returns a vector of length 0..1 that starts at zero on the edge of the dead zone.
	FVector2D Shape(const FVector2D& Raw, float DeadZone);

	// Turns a stick into a direction on the floor, so up on the stick is up on the screen. Keeps the length.
	FVector ToFloor(const FVector2D& Stick);
}

class FGloamDeviceWatcher : public IInputProcessor
{
public:
	TFunction<bool()> IsMenuOpen;
	static bool HasConnectedPad();

	bool IsPad() const { return bPad; }
	bool BeganInMenu(const FKey& Key) const { return MenuKeys.Contains(Key); }
	void ForgetKeys() { MenuKeys.Reset(); }

	// The decisions, without Slate, so they can be tested. Times are in seconds.
	void NotePad(double Now);
	void NoteDesk(double Now);                                  // a key or mouse button
	void NoteMouse(double Now, float Pixels);                   // movement
	void NoteDown(const FKey& Key, bool bInMenu);
	void NoteUp(const FKey& Key) { MenuKeys.Remove(Key); }

	virtual void Tick(const float DeltaTime, FSlateApplication& App, TSharedRef<ICursor> Cursor) override {}
	virtual bool HandleKeyDownEvent(FSlateApplication& App, const FKeyEvent& Event) override;
	virtual bool HandleKeyUpEvent(FSlateApplication& App, const FKeyEvent& Event) override;
	virtual bool HandleAnalogInputEvent(FSlateApplication& App, const FAnalogInputEvent& Event) override;
	virtual bool HandleMouseMoveEvent(FSlateApplication& App, const FPointerEvent& Event) override;
	virtual bool HandleMouseButtonDownEvent(FSlateApplication& App, const FPointerEvent& Event) override;
	virtual bool HandleMouseButtonUpEvent(FSlateApplication& App, const FPointerEvent& Event) override;
	virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& App, const FPointerEvent& Event) override;
	virtual const TCHAR* GetDebugName() const override { return TEXT("GloamDeviceWatcher"); }

private:
	bool bPad = true;
	double LastPad = -10.0;
	double TravelStart = -10.0;
	float Travel = 0.f;
	TSet<FKey> MenuKeys;
};
