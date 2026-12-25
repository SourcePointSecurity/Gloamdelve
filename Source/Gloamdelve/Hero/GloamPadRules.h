// When the game stops by itself, and how it goes on again. Plain rules without Unreal, tested in Ahead/Core/FloorSave.
// The part that listens to Windows and moves the clock is GloamPadGuard.h.
#pragma once

#include <cstdint>

namespace GloamPadRules
{
	constexpr float RiseTime = 1.5f;             // seconds of real time from the first moving picture to full speed
	constexpr float SlowStart = 0.12f;           // not 0: standing still would look like a fault
	constexpr float FirstPressTime = 0.8f;       // after that the first press counts like any other
	constexpr double SleepGap = 20.0;            // seconds that passed on the wall and not in the game

	enum class EEvent : uint8_t { PadLost, WindowLeft, Woke };
	enum class EWhy : uint8_t { None, Pad, Window, Sleep };

	// The clock that stands still while the computer sleeps against the one that goes on.
	inline bool IsSleep(double WallSeconds, double AwakeSeconds) { return WallSeconds - AwakeSeconds > SleepGap; }

	class FGuard
	{
	public:
		// True: stop the game now. bPlaying: a floor or the harbour is there and no menu holds it already.
		bool Told(EEvent What, bool bPlaying, bool bPadInUse)
		{
			if (!bPlaying || bStands || (What == EEvent::PadLost && !bPadInUse)) { return false; }
			bStands = true;
			Risen = RiseTime;                    // whatever was still slow is over, the pause holds everything now
			Reason = What == EEvent::PadLost ? EWhy::Pad : What == EEvent::WindowLeft ? EWhy::Window : EWhy::Sleep;
			return true;
		}

		void Stood() { bStands = true; Risen = RiseTime; Reason = EWhy::None; }       // the player opened the pause himself
		void WentOn() { bStands = false; Risen = 0.f; Reason = EWhy::None; }
		void Forget() { bStands = false; Risen = RiseTime; Reason = EWhy::None; }     // another floor, or the title page

		void Step(float RealSeconds)
		{
			if (!bStands && Risen < RiseTime) { Risen = Risen + RealSeconds < RiseTime ? Risen + RealSeconds : RiseTime; }
		}

		// Factor on the time of the world. Slow at first, then ever faster, so that the last bit is hardly felt.
		float Speed() const
		{
			if (bStands || Risen >= RiseTime) { return 1.f; }
			const float Share = Risen / RiseTime;
			return SlowStart + (1.f - SlowStart) * Share * Share * (3.f - 2.f * Share);
		}

		bool IsRising() const { return !bStands && Risen < RiseTime; }
		bool Stands() const { return bStands; }
		EWhy Why() const { return Reason; }

	private:
		float Risen = RiseTime;
		bool bStands = false;
		EWhy Reason = EWhy::None;
	};

	// The first press after a pause never casts: a thumb that lands on the pad again must not spend a gauge.
	// Each button is one bit. Only skills ask with bSkill true; walking, the dodge and the pause button always go through.
	class FFirstPress
	{
	public:
		void Paused(uint32_t Down) { Held |= Down; }
		void WentOn(uint32_t Down)
		{
			Held |= Down;
			Eaten = 0;
			Left = FirstPressTime;
		}
		void Step(float RealSeconds) { Left = Left > RealSeconds ? Left - RealSeconds : 0.f; }

		void Released(uint32_t Button)
		{
			Held &= ~Button;
			if (Eaten & Button) { Eaten = 0; Left = 0.f; }                // that was the first one, the next counts
		}

		bool May(uint32_t Button, bool bSkill)
		{
			if (!bSkill) { return true; }
			if (Held & Button) { return false; }
			if (Left <= 0.f && Eaten == 0) { return true; }
			Eaten |= Button;
			return false;
		}

	private:
		uint32_t Held = 0;                       // down since the pause or before
		uint32_t Eaten = 0;
		float Left = 0.f;
	};
}
