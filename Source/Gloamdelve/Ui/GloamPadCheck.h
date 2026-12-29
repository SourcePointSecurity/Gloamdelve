// Live controller check from Options. No calibration or save values are changed here.
#pragma once

#include "GloamTypes.h"
#include "InputCoreTypes.h"

class FGloamGui;
class UGloamHero;

class FGloamPadCheck
{
public:
	void Open();
	bool IsOpen() const { return bActive; }
	void Close();
	bool Input(const FKey& Key, bool bDown);
	bool Analog(const FKey& Key, float Value);
	void Tick(float Seconds);
	void Draw(FGloamGui& G, const FGloamOptions& Options, const FGloamHeroSave* Hero) const;
	static void DrawBindings(FGloamGui& G, const UGloamHero& Hero, bool bSecond);
	int32 Count() const { return FMath::CountBits(Seen); }

private:
	FVector2f Move = FVector2f::ZeroVector;
	FVector2f Aim = FVector2f::ZeroVector;
	uint32 Seen = 0;
	uint32 Held = 0;
	float LT = 0.f;
	float RT = 0.f;
	float LeftPeak = 0.f;
	float RightPeak = 0.f;
	uint8 MoveSectors = 0;
	uint8 AimSectors = 0;
#if WITH_DEV_AUTOMATION_TESTS
	friend class FGloamLiveCheckTest;
#endif
	float LeaveHeld = 0.f;
	float NextPoll = 0.f;
	bool bConnected = false;
	bool bActive = false;
};
