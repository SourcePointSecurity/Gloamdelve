#include "Hero/GloamDeviceWatcher.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/InputDeviceRegistry.h"

#include "GloamTypes.h"
#include "HAL/PlatformTime.h"
#include "Input/Events.h"

namespace GloamWatcherLocal
{
	constexpr float PadThreshold = 0.35f;     // above the drift of a worn stick
	constexpr double PadQuiet = 0.35;         // the pad must rest this long before the desk can take over
	constexpr double TravelWindow = 0.3;
	constexpr float TravelNeeded = 14.f;      // pixels inside the window; a bumped desk moves less

	// XInput also reports sticks as buttons at a low threshold. Those are left to the analog check.
	bool IsStickButton(const FKey& Key)
	{
		return Key == EKeys::Gamepad_LeftStick_Up || Key == EKeys::Gamepad_LeftStick_Down
			|| Key == EKeys::Gamepad_LeftStick_Left || Key == EKeys::Gamepad_LeftStick_Right
			|| Key == EKeys::Gamepad_RightStick_Up || Key == EKeys::Gamepad_RightStick_Down
			|| Key == EKeys::Gamepad_RightStick_Left || Key == EKeys::Gamepad_RightStick_Right;
	}
}

bool FGloamDeviceWatcher::HasConnectedPad()
{
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsGamepadAttached()) { return true; }
	// The offscreen Windows platform window cannot answer Slate's attachment query.
	// Only accept a connected hardware device, never a synthetic menu button.
	TArray<FInputDeviceId> Devices;
	if (!IPlatformInputDeviceMapper::Get().GetAllConnectedInputDevices(Devices)) { return false; }
	const UInputDeviceSubsystem* Input = UInputDeviceSubsystem::Get();
	for (FInputDeviceId Device : Devices)
	{
		if (Input && Input->GetInputDeviceHardwareIdentifier(Device).PrimaryDeviceType == EHardwareDevicePrimaryType::Gamepad) { return true; }
		const auto Registered = FInputDeviceRegistry::FindDescriptor(Device);
		if (Registered && Registered->InputDeviceName == TEXT("XInputInterface") &&
			Registered->HardwareDeviceIdentifier == TEXT("XInputController")) { return true; }
	}
	return false;
}

FVector2D GloamStick::Shape(const FVector2D& Raw, float DeadZone)
{
	constexpr float Full = 0.92f;             // older pads do not reach 1.0 in the corners
	const float Edge = FMath::Clamp(DeadZone, 0.f, 0.8f);
	const float Length = static_cast<float>(Raw.Size());
	if (Length <= Edge || Length <= UE_KINDA_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}
	return Raw / Length * FMath::Min((Length - Edge) / (Full - Edge), 1.f);
}

FVector GloamStick::ToFloor(const FVector2D& Stick)
{
	return FRotator(0.f, GloamConst::CameraYaw, 0.f).RotateVector(FVector(Stick.Y, Stick.X, 0.f));
}

void FGloamDeviceWatcher::NotePad(double Now)
{
	LastPad = Now;
	Travel = 0.f;
	bPad = true;
}

void FGloamDeviceWatcher::NoteDesk(double Now)
{
	if (Now - LastPad >= GloamWatcherLocal::PadQuiet)
	{
		bPad = false;
	}
}

void FGloamDeviceWatcher::NoteMouse(double Now, float Pixels)
{
	if (!bPad || Now - LastPad < GloamWatcherLocal::PadQuiet)
	{
		return;
	}
	if (Now - TravelStart > GloamWatcherLocal::TravelWindow)
	{
		TravelStart = Now;
		Travel = 0.f;
	}
	Travel += Pixels;
	if (Travel >= GloamWatcherLocal::TravelNeeded)
	{
		bPad = false;
		Travel = 0.f;
	}
}

void FGloamDeviceWatcher::NoteDown(const FKey& Key, bool bInMenu)
{
	if (bInMenu)
	{
		MenuKeys.Add(Key);
	}
	else
	{
		MenuKeys.Remove(Key);
	}
}

bool FGloamDeviceWatcher::HandleKeyDownEvent(FSlateApplication& App, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (Event.IsRepeat() || GloamWatcherLocal::IsStickButton(Key))
	{
		return false;
	}
	if (Key.IsGamepadKey())
	{
		NotePad(FPlatformTime::Seconds());
	}
	else
	{
		NoteDesk(FPlatformTime::Seconds());
	}
	NoteDown(Key, IsMenuOpen && IsMenuOpen());
	return false;
}

bool FGloamDeviceWatcher::HandleKeyUpEvent(FSlateApplication& App, const FKeyEvent& Event)
{
	NoteUp(Event.GetKey());
	return false;
}

bool FGloamDeviceWatcher::HandleAnalogInputEvent(FSlateApplication& App, const FAnalogInputEvent& Event)
{
	if (Event.GetKey().IsGamepadKey() && FMath::Abs(Event.GetAnalogValue()) > GloamWatcherLocal::PadThreshold)
	{
		NotePad(FPlatformTime::Seconds());
	}
	return false;
}

bool FGloamDeviceWatcher::HandleMouseMoveEvent(FSlateApplication& App, const FPointerEvent& Event)
{
	const FVector2f& Delta = static_cast<const FVector2f&>(Event.GetCursorDelta());
	NoteMouse(FPlatformTime::Seconds(), Delta.Size());
	return false;
}

bool FGloamDeviceWatcher::HandleMouseButtonDownEvent(FSlateApplication& App, const FPointerEvent& Event)
{
	NoteDesk(FPlatformTime::Seconds());
	NoteDown(Event.GetEffectingButton(), IsMenuOpen && IsMenuOpen());
	return false;
}

bool FGloamDeviceWatcher::HandleMouseButtonUpEvent(FSlateApplication& App, const FPointerEvent& Event)
{
	NoteUp(Event.GetEffectingButton());
	return false;
}

bool FGloamDeviceWatcher::HandleMouseButtonDoubleClickEvent(FSlateApplication& App, const FPointerEvent& Event)
{
	return HandleMouseButtonDownEvent(App, Event);
}
