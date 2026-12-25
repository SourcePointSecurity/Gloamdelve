#include "GloamLockFeel.h"

#include "Math/RandomStream.h"

float GloamLockFeel::Between(float A, float B)
{
	const float Way = FMath::Fmod(FMath::Abs(A - B), 360.f);
	return Way > 180.f ? 360.f - Way : Way;
}

float GloamLockFeel::HumAt(float Away, int32 Catch)
{
	const float Half = Width[FMath::Clamp(Catch, 0, MostCatches - 1)] * 0.5f;
	if (Away <= Half) { return 1.f; }                   // a full, even hum: here it is
	if (Away >= Near) { return 0.f; }
	const float Share = 1.f - (Away - Half) / (Near - Half);
	return 0.12f + 0.58f * Share * Share;               // the step to the full hum is what the hand notices
}

GloamLockFeel::FLock GloamLockFeel::Make(int32 Seed, int32 Kind, int32 Grade)
{
	FLock Out;
	const int32 Full = Kind >= 3 ? 4 : Kind >= 1 ? 3 : 2;
	Out.Catches = FMath::Clamp(Full - FMath::Max(0, Grade - Kind), 1, MostCatches);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x10C5u)));
	float Last = 0.f;
	for (int32 Index = 0; Index < MostCatches; ++Index)
	{
		// Always all four, so that a grade learned on the way does not move them. Never close to the one before.
		const float Way = Rng.FRandRange(Least[Index], Most[Index]);
		Last = FMath::Fmod(Last + (Rng.FRand() < 0.5f ? Way : 360.f - Way), 360.f);
		Out.Places[Index] = Last;
	}
	return Out;
}

void GloamLockFeel::FPick::Begin(const FLock& InLock)
{
	*this = FPick();
	What = InLock;
	bRuns = true;
}

GloamLockFeel::ESaid GloamLockFeel::FPick::Judge(float At, bool bHad)
{
	bFound = false;
	NumPast = 0;
	bPoints = false;
	HumNow = 0.f;
	if (Between(At, What.Places[SetNow]) <= Width[SetNow] * 0.5f + (bHad ? Grip : 0.f))
	{
		if (++SetNow < What.Catches) { return ESaid::Set; }
		bRuns = false;
		return ESaid::Open;
	}
	if (++MissNow < MostMisses) { return ESaid::Miss; }
	bRuns = false;
	return ESaid::Lost;
}

GloamLockFeel::ESaid GloamLockFeel::FPick::Step(const FVector2D& Stick, bool bHeld, float DeltaTime)
{
	if (!bRuns) { return ESaid::Nothing; }
	const float Tilt = static_cast<float>(Stick.Size());
	const bool bNow = bHeld && Tilt >= Tilted;
	if (!bNow)
	{
		if (!bPoints) { return ESaid::Nothing; }
		// The stick passes a few wrong places while it springs back: what counts is where the hand was a moment earlier.
		float At = Dial;
		bool bHad = bFound;
		for (int32 Index = 0; Index < NumPast; ++Index) { At = Past[Index].At; bHad = Past[Index].bFound; if (Past[Index].Age >= Slack) { break; } }
		// A stick that has only been touched is no answer.
		if (Past[NumPast - 1].Age < 0.12f) { NumPast = 0; bPoints = bFound = false; HumNow = 0.f; return ESaid::Nothing; }
		return Judge(At, bHad);
	}
	float Now = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Stick.X), static_cast<float>(Stick.Y)));
	if (Now < 0.f) { Now += 360.f; }
	if (bPoints && DeltaTime > 0.f) { Speed += (Between(Now, Dial) / DeltaTime - Speed) * FMath::Min(1.f, DeltaTime * 14.f); }
	else { Speed = 0.f; }
	Dial = Now;
	bPoints = true;
	for (int32 Index = 0; Index < NumPast; ++Index) { Past[Index].Age += DeltaTime; }
	if (NumPast == 0 || Past[0].Age >= 0.012f)          // whatever the frame rate, the list reaches back far enough
	{
		if (NumPast == 16) { NumPast = 15; }
		for (int32 Index = NumPast; Index > 0; --Index) { Past[Index] = Past[Index - 1]; }
		Past[0].Age = 0.f;
		++NumPast;
	}
	Past[0].At = Dial;
	const float Away = Between(Dial, What.Places[SetNow]);
	if (Away <= Width[SetNow] * 0.5f) { bFound |= Speed <= TooFast; }
	else if (Away > Width[SetNow] * 0.5f + Grip) { bFound = false; }
	Past[0].bFound = bFound;
	const float Wanted = Speed > TooFast ? 0.f : bFound ? 1.f : HumAt(Away, SetNow);
	HumNow += (Wanted - HumNow) * FMath::Min(1.f, DeltaTime * 30.f);
	return ESaid::Nothing;
}
