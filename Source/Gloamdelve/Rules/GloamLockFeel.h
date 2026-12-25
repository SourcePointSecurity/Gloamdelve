// Locks one feels in the hands (6-B2). Hold A, turn the right stick slowly round the dial: the left motor hums stronger the nearer
// the place is, and a light on the dial narrows with it. Let go there, and the catch is set. Two to four catches; three misses,
// and the lock jams or its alarm wakes one group. Nothing is hidden: hum and light say the same, so it works without rumble too.
//
// Pure rules. Hero/GloamTradeHands feeds them, Ui/GloamTradeDial draws them.
#pragma once

#include "CoreMinimal.h"

namespace GloamLockFeel
{
	inline constexpr int32 MostCatches = 4;
	inline constexpr int32 MostMisses = 3;
	inline constexpr float Width[MostCatches] = { 23.f, 20.f, 17.f, 15.f };     // degrees in which a catch sets: each one is a little finer than the last
	inline constexpr float Grip = 6.f;                  // to each side: a catch that was found holds on so much longer, so that a late thumb still has it
	inline constexpr float Near = 100.f;                // to each side: from here on something is felt
	inline constexpr float Least[MostCatches] = { 40.f, 34.f, 28.f, 24.f };     // from one catch to the next, to either side: they lie closer
	inline constexpr float Most[MostCatches] = { 85.f, 68.f, 54.f, 44.f };      // together towards the end. Always less than Near, so that the
	                                                    // hand feels at once whether it turns the right way, and four of them take no ten seconds
	inline constexpr float TooFast = 260.f;             // degrees per second: above this the hand feels nothing
	inline constexpr float Tilted = 0.6f;               // of the stick: from here on it points somewhere
	inline constexpr float Slack = 0.07f;               // seconds: where the hand was before the stick sprang back

	struct FLock
	{
		int32 Catches = 2;
		float Places[MostCatches] = {};                 // degrees, 0 to 360, clockwise as the stick turns
	};
	// Kind: grade the lock asks for. Grade: the hero's. Every grade above takes one catch away, never the last. Seed: of floor and place.
	FLock Make(int32 Seed, int32 Kind, int32 Grade);

	enum class ESaid : uint8 { Nothing, Set, Open, Miss, Lost };

	class FPick
	{
	public:
		void Begin(const FLock& InLock);
		bool IsRunning() const { return bRuns; }
		// Stick: as it is held, up is 0 degrees. bHeld: the button. Lets go: the stick springs back, or the button is let go while it points.
		ESaid Step(const FVector2D& Stick, bool bHeld, float DeltaTime);

		float Angle() const { return Dial; }            // where the hand is
		bool IsTurned() const { return bPoints; }
		float Hum() const { return HumNow; }            // 0 to 1, for the motor and the light
		int32 Done() const { return SetNow; }
		int32 Misses() const { return MissNow; }
		const FLock& Lock() const { return What; }
		void Stop() { bRuns = false; }

	private:
		ESaid Judge(float At, bool bHad);                // bHad: the catch held on to the hand there

		FLock What;
		float Dial = 0.f;
		float HumNow = 0.f;
		float Speed = 0.f;                              // of the dial, smoothed
		struct FPast { float Age = 0.f; float At = 0.f; bool bFound = false; };
		FPast Past[16];                                 // the last places, the newest first
		int32 NumPast = 0;
		int32 SetNow = 0;
		int32 MissNow = 0;
		bool bRuns = false;
		bool bPoints = false;
		bool bFound = false;                            // the hand is in the catch, and it holds on
	};

	float Between(float A, float B);                    // the shorter way round, 0 to 180
	float HumAt(float Away, int32 Catch);               // Away: degrees from the place
}
