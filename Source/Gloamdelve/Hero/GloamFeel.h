// How the hero feels in the hand: every number that has to do with it, and the small rules that need no world.
// Change a number here, build, play. Nothing else has to be touched.
#pragma once

#include "GloamTypes.h"

namespace GloamFeel
{
	// ---- Presses, seconds
	inline constexpr float PressSeconds = 0.25f;        // a press that cannot be answered yet is kept this long
	inline constexpr float LookSeconds = 0.5f;          // the aim stays after the right stick is let go: time to reach a face button

	// ---- Casting, seconds before cast speed
	inline constexpr float StrikeBefore = 0.02f;        // this close to the blow a dodge waits, so that the blow is not lost
	inline constexpr float StrikeAfter = 0.03f;         // and this long after it, so that it is seen
	inline constexpr float CastWalk = 0.7f;             // share of full speed during a wind-up
	inline constexpr float ShotWalk = 0.9f;             // the same for the Wizard's quick basic shot
	inline constexpr float WalkDown = 0.05f;            // seconds to slow down for a cast
	inline constexpr float WalkUp = 0.03f;              // seconds back to full speed

	// ---- Legs, seconds; true at any walking speed
	inline constexpr float StartSeconds = 0.09f;        // standing to full speed
	inline constexpr float StopFriction = 8.f;          // per second; with the next one: full speed to standing in 0.11 s
	inline constexpr float StopPull = 5.8f;             // times full speed, per second
	inline constexpr float TurnGrip = 30.f;             // per second; nine tenths of a turn of the path in 0.08 s
	inline constexpr float FaceWalk = 0.042f;           // the body's own turn: spring time, nearly there after twice this
	inline constexpr float FaceCast = 0.034f;
	inline constexpr float FaceDodge = 0.03f;

	// ---- Dodge
	inline constexpr float DodgeLength = 480.f;         // cm
	inline constexpr float DodgeSeconds = 0.22f;
	inline constexpr float DodgeSafe = 0.25f;           // cannot be hurt

	// ---- Weight
	inline constexpr float StopHeavy = 0.03f;           // seconds the picture of the hero and the victim holds: a crit or a heavy blow
	inline constexpr float StopGreat = 0.06f;           // an elite or a boss falls
	inline constexpr float StopEvery = 0.15f;           // one blow, never more often than this; all whom it strikes hold together
	inline constexpr float StopReach = 700.f;           // cm; further away only the victim holds still
	inline constexpr float HeavyPush = 400.f;           // cm/s; a blow that throws this hard is a heavy one
	inline constexpr float KickLength = 26.f;           // cm the camera is thrown along a blow of full strength
	inline constexpr float KickPeak = 0.05f;            // seconds until it is furthest out
	inline constexpr float KickEvery = 0.1f;            // seconds
	inline constexpr float RumbleEvery = 0.08f;         // seconds

	// ---- Camera
	inline constexpr float ArmLength = 1800.f;          // cm; at 1650 a foe five metres ahead already stood near the upper edge of the screen
	inline constexpr float LeadHome = 160.f;            // cm away from the camera in the harbour, where everybody works on the far side
	inline constexpr float LeadAim = 240.f;             // cm towards the aim (pad)
	inline constexpr float LeadWalk = 0.12f;            // cm for each cm/s of walking, on top
	inline constexpr float LeadWalkMouse = 0.2f;        // with the mouse only walking leads
	inline constexpr float LeadSpring = 0.5f;           // seconds
	inline constexpr float PullBack = 0.12f;            // share of the arm, in a crowd or at a boss
	inline constexpr float PullSpring = 1.1f;           // seconds
	inline constexpr int32 CrowdOn = 11;                // foes awake: "more than ten"
	inline constexpr int32 CrowdOff = 8;                // and back again, with a gap so that it does not swing in and out
	inline constexpr float CrowdReach = 1700.f;         // cm

	// ---- The entrance of a boss
	inline constexpr float ShowUntil = 0.8f;            // share of the entrance after which the camera comes home again
	inline constexpr float ShowPart = 0.92f;            // of the way from the hero to the boss
	inline constexpr float ShowMost = 2200.f;           // cm; in a wide arena the boss matters more than the hero, whom nothing can hurt meanwhile
	inline constexpr float ShowBack = 0.30f;            // share of the arm, so that all of a large one fits in
	inline constexpr float ShowSpring = 0.3f;           // seconds

	// ---- FaceFor
	inline constexpr float FaceElsewhere = 0.87f;       // cosine: a stick further off than this aims somewhere else
	inline constexpr float FaceMouse = 60.f;            // pixels the cursor may drift before it counts as aiming

	// ---- Gauges that start empty, per second
	inline constexpr float PressureDrain = 5.f;         // once the fight has been over for four seconds
	inline constexpr float PressureWhenHurt = 4.f;      // a blow
	inline constexpr float FlowDrain = 8.f;
	inline constexpr float FlowHolds = 3.f;             // seconds without a hit before it drains

	// ---- Lenses and sets
	inline constexpr float EchoAfter = 0.3f;            // seconds
	inline constexpr float WardSeconds = 4.f;
	inline constexpr float ShatterReach = 200.f;        // cm
	inline constexpr int32 ShatterDeep = 2;             // a burst may set off one more round of bursts, and there it ends
	inline constexpr int32 ShatterMost = 6;             // bursts on their way at once
	inline constexpr float GatherTick = 0.4f;           // share of a Gather lens in each beat of something that beats twice a second
	inline constexpr float NightSeconds = 3.f;
	inline constexpr float NightScale = 1.25f;
	inline constexpr float KelpShare = 1.f / 3.f;

	// A spring that is just stiff enough never to swing past. Seconds: about two thirds of the way after this long.
	template <typename T>
	void Settle(T& Value, T& Rate, const T& Goal, float DeltaTime, float Seconds)
	{
		const float Stiff = 2.f / FMath::Max(Seconds, 0.001f);
		const float Fade = FMath::Exp(-Stiff * DeltaTime);
		const T Off = Value - Goal;
		const T Both = (Rate + Off * Stiff) * DeltaTime;
		Value = Goal + (Off + Both) * Fade;
		Rate = (Rate - Both * Stiff) * Fade;
	}

	// How hard a blow is felt, 0..1, from the share of the victim's health it took.
	inline float WeightOf(float Share, bool bCrit, bool bHeavy, bool bGreat)
	{
		return FMath::Clamp(FMath::Clamp(Share, 0.f, 1.f) * 0.35f + (bCrit ? 0.2f : 0.f) + (bHeavy ? 0.25f : 0.f) + (bGreat ? 0.4f : 0.f), 0.f, 1.f);
	}

	// Whether the camera stands back.
	inline bool StandsBack(bool bDoes, int32 FoesNear, bool bBoss)
	{
		return bBoss || FoesNear >= (bDoes ? CrowdOff : CrowdOn);
	}
}

// Who holds still at a blow. The limit counts blows and not victims, and the hero holds once for each blow.
struct FGloamStopGate
{
	// True: the victim may hold still. bOutHero: the hero does as well.
	bool Ask(uint64 Blow, float Hold, bool bHeroNear, bool& bOutHero)
	{
		bOutHero = false;
		const bool bSame = bAny && Blow == Last;
		if (!bSame && Rest > 0.f && Hold <= Longest)
		{
			return false;                   // a longer one may still follow a shorter one
		}
		if (!bSame)
		{
			bAny = true;
			Last = Blow;
			Rest = GloamFeel::StopEvery;
			Longest = 0.f;
			HeroHeld = 0.f;
		}
		Longest = FMath::Max(Longest, Hold);
		if (bHeroNear && Hold > HeroHeld)
		{
			HeroHeld = Hold;
			bOutHero = true;
		}
		return true;
	}
	void Age(float DeltaTime) { Rest = FMath::Max(Rest - DeltaTime, 0.f); }

private:
	uint64 Last = 0;
	float Rest = 0.f;                       // seconds until another blow may stop anything
	float Longest = 0.f;
	float HeroHeld = 0.f;
	bool bAny = false;
};

// Dodge and skills share one memory: the newest press wins.
struct FGloamPressMemory
{
	void NoteDodge(float Seconds = GloamFeel::PressSeconds)
	{
		bDodge = true;
		Skill = EGloamSpell::None;
		Left = Seconds;
	}
	void NoteSkill(EGloamSpell Which, float Seconds = GloamFeel::PressSeconds)
	{
		bDodge = false;
		Skill = Which;
		Left = Seconds;
	}
	void Forget()
	{
		bDodge = false;
		Skill = EGloamSpell::None;
		Left = 0.f;
	}
	void Age(float DeltaTime)
	{
		if (Left > 0.f && (Left -= DeltaTime) <= 0.f)
		{
			Forget();
		}
	}
	bool WantsDodge() const { return bDodge; }
	EGloamSpell WantsSkill() const { return Skill; }

private:
	EGloamSpell Skill = EGloamSpell::None;
	float Left = 0.f;
	bool bDodge = false;
};

enum class EGloamCastPart : uint8 { Idle, WindUp, Strike, Recovery };
enum class EGloamWish : uint8 { Dodge, OtherSkill, SameSkill, Walk };

// The clock of one cast: a wind-up, the blow, and a recovery that nearly everything may cut short.
struct FGloamCastClock
{
	float Time = 0.f;
	float Lead = 0.f;                       // press to blow
	float End = 0.f;                        // when the same skill may start again
	float StruckAt = -1.f;                  // below zero until the blow
	bool bRunning = false;

	void Start(float InLead, float InEnd)
	{
		Time = 0.f;
		Lead = FMath::Max(InLead, 0.f);
		End = FMath::Max(InEnd, Lead);
		StruckAt = -1.f;
		bRunning = true;
	}
	void Stop() { bRunning = false; }
	bool HasStruck() const { return StruckAt >= 0.f; }
	bool IsDue() const { return bRunning && !HasStruck() && Time >= Lead; }

	EGloamCastPart Part() const
	{
		if (!bRunning)
		{
			return EGloamCastPart::Idle;
		}
		if (!HasStruck())
		{
			return Lead - Time <= GloamFeel::StrikeBefore ? EGloamCastPart::Strike : EGloamCastPart::WindUp;
		}
		return Time < StruckAt + GloamFeel::StrikeAfter ? EGloamCastPart::Strike : EGloamCastPart::Recovery;
	}

	// A dodge ends everything but the blow itself. Other skills and walking end the recovery. A skill waits for its own end.
	bool Allows(EGloamWish Wish) const
	{
		const EGloamCastPart Now = Part();
		switch (Wish)
		{
		case EGloamWish::Dodge:     return Now != EGloamCastPart::Strike;
		case EGloamWish::SameSkill: return Now == EGloamCastPart::Idle;
		default:                    return Now == EGloamCastPart::Idle || Now == EGloamCastPart::Recovery;
		}
	}

	// Seconds until another skill may start, so that a press in a slow wind-up is kept long enough.
	float UntilOpen() const
	{
		if (!bRunning)
		{
			return 0.f;
		}
		return FMath::Max((HasStruck() ? StruckAt : Lead) + GloamFeel::StrikeAfter - Time, 0.f);
	}
};
