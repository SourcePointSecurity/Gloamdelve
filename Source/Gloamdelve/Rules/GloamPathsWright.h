// The two paths of each of the Clockwright's eight skills: numbers, rows and arithmetic. Docs/DESIGN_V4.md, 1.7 and 7.1.
// What happens in the world is in Hero/GloamPathSkillsWright.*, and it reads its numbers from here.
//
// D is one hit of the skill at its rank, W is weapon damage, k is how many learned ranks lie above 6 (0 to 14).
// "Now" functions take k. Where a number is not the one of the design, the design's stands behind it: those were changed because
// the sums over ten seconds left the band of 7.1 with them (5% to 30% better in the good case, not under half in the bad one).
#pragma once

#include "Rules/GloamPaths.h"

namespace GloamPathsWright
{
	inline constexpr int32 MostGrowth = 14;
	constexpr float Grown(float Base, float Each, int32 K) { return Base + Each * static_cast<float>(K); }

	// ---- Rivet Shot. Signal Rivet
	inline constexpr float SignalShare = 0.65f;
	inline constexpr float SignalSeconds = 3.f;
	inline constexpr float SignalReach = 150.f;
	constexpr float SignalHarm(int32 K) { return Grown(0.22f, 0.004f, K); }
	inline constexpr float PassReach = 600.f;                   // rank 10: how far the mark leaps when its foe falls
	// Hot Handful
	inline constexpr int32 HandfulRivets = 8;                   // rank 5 is always there
	inline constexpr float HandfulDegrees = 30.f;
	inline constexpr float HandfulRange = 0.4f;                 // of the old range: 520
	constexpr float HandfulShare(int32 K) { return Grown(0.185f, 0.0015f, K); }      // design 0.20 + 0.003k
	inline constexpr int32 HandfulTension = 4;                  // at most, for one handful
	inline constexpr float HandfulWind = 1.25f;
	inline constexpr float HandfulWindSeconds = 2.f;
	inline constexpr int32 HandfulPushAt = 5;
	inline constexpr float HandfulPush = 260.f;

	// ---- Spitter Turret. Shoulder Turret
	constexpr float ShoulderShare(int32 K) { return Grown(1.9f, 0.005f, K); }        // design 2.6 + 0.03k
	inline constexpr float ShoulderEvery = 0.4f;
	inline constexpr float ShoulderBurst = 2.f;
	inline constexpr float ShoulderSize = 240.f;
	// Mortar
	constexpr float MortarShare(int32 K) { return Grown(4.2f, 0.01f, K); }           // design 5.0 + 0.06k
	inline constexpr int32 MortarMost = 2;
	inline constexpr float MortarEvery = 1.9f;
	inline constexpr float MortarFlight = 0.9f;
	inline constexpr float MortarRange = 1300.f / 900.f;        // of the old range
	inline constexpr float MortarNear = 320.f;
	inline constexpr float MortarSize = 170.f;
	inline constexpr float MortarFire = 0.2f;                   // of D, each half second; the design names no number
	inline constexpr float MortarFireSeconds = 2.f;
	inline constexpr int32 MortarLast = 3;

	// ---- Clockwork Mice. Gnawers
	constexpr float GnawShare(int32 K) { return Grown(0.13f, 0.002f, K); }           // design 0.10 + 0.001k
	inline constexpr float GnawEvery = 0.5f;
	inline constexpr float GnawSeconds = 6.f / 8.f;             // of the old time
	inline constexpr float GnawSlow = 0.08f;                    // each
	inline constexpr float GnawSlowMost = 0.32f;
	inline constexpr float GnawBurst = 1.8f;                    // design 0.8
	// Parade
	constexpr float ParadeShare(int32 K) { return Grown(1.15f, 0.013f, K); }
	inline constexpr float ParadeSeconds = 18.f / 8.f;          // of the old time
	inline constexpr float ParadeRing = 160.f;
	inline constexpr float ParadeNotice = 330.f;
	inline constexpr float ParadeSize = 170.f / 160.f;          // of the old burst
	inline constexpr int32 ParadeMost = 9;
	inline constexpr float ParadeTension = 4.f;

	// ---- Coil Post. Live Belt
	constexpr float BeltShare(int32 K) { return Grown(0.72f, 0.005f, K); }           // design 0.55 + 0.007k
	inline constexpr float BeltEvery = 0.5f;
	inline constexpr float BeltWidth = 50.f / 60.f;             // of the old half width
	inline constexpr float BeltReach = 750.f / 800.f;
	inline constexpr float BeltCut = 0.10f;
	constexpr int32 BeltLines(int32 K) { return K >= 6 ? 3 : 2; }
	// Storm Jar
	inline constexpr float JarFirst = 0.8f;
	constexpr float JarSecond(int32 K) { return Grown(1.5f, 0.003f, K); }            // design 1.3 + 0.015k
	inline constexpr float JarFull = 7.f;                       // seconds
	inline constexpr float JarSize = 330.f;
	inline constexpr float JarAgain = 0.15f;                    // rank 10: the second time. The design gives it in full, which is twice the old skill
	inline constexpr float JarHears = 115.f;                    // a Volt blow this close to a post fills it
	inline constexpr float JarHearsEvery = 0.25f;
	constexpr float JarShare(float Stood, int32 K) { return JarFirst + JarSecond(K) * Stood; }

	// ---- Overwind. One Great Turn
	inline constexpr float TurnRate = 3.f;
	inline constexpr float TurnSeconds = 6.f;                   // design 5
	inline constexpr float TurnEach = 0.12f;
	constexpr float TurnBang(int32 K) { return Grown(6.f, 0.1f, K); }                // in W. Design 3.0 + 0.05k
	inline constexpr float TurnSize = 260.f;
	inline constexpr float TurnAgain = 6.f;
	inline constexpr float TurnReach = 1500.f;                  // to the machine that is meant
	// Wind the Maker
	inline constexpr float MakerSeconds = 7.f;                  // design 6
	inline constexpr float MakerEach = 0.12f;
	inline constexpr float MakerCast = 1.3f;
	inline constexpr float MakerWalk = 1.15f;
	inline constexpr float MakerHarm = 0.148f;                  // for each resting machine. Design 0.07
	inline constexpr int32 MakerMost = 6;
	inline constexpr float WakeRate = 1.12f;                    // design 1.6
	inline constexpr float WakeSeconds = 4.f;

	// ---- Walking Engine. Standing Guard
	inline constexpr float GuardShare = 1.1f;                   // design 1.0
	inline constexpr float GuardCut = 0.35f;
	inline constexpr float GuardReach = 500.f;
	inline constexpr float GuardLook = 450.f;                   // foes this near it turn to it
	constexpr float GuardHealth(int32 K) { return Grown(1.f, 0.01f, K); }
	inline constexpr float TwinHealth = 0.65f;
	// Wound to Run
	constexpr float RunShare(int32 K) { return Grown(1.6f, 0.02f, K); }              // design 1.5 + 0.02k
	inline constexpr float RunBlow = 0.8f;
	inline constexpr float RunEvery = 2.5f;
	inline constexpr float RunLength = 1000.f;
	inline constexpr float RunSpeed = 1100.f;
	inline constexpr float RunWidth = 80.f;
	inline constexpr float RunTension = 6.f;

	// ---- Magnet Crank. Turned Pole
	inline constexpr float PoleSize = 330.f / 450.f;            // of the old radius
	inline constexpr float PoleSeconds = 4.f;
	inline constexpr float PoleEach = 0.08f;
	inline constexpr float PolePush = 260.f;                    // cm a second
	inline constexpr float PoleShots = 0.45f;
	inline constexpr float PoleWall = 0.7f;
	inline constexpr float PoleOpen = 0.35f;                    // away from a wall. The design has nothing here, which left the bad case empty
	inline constexpr float PoleEvery = 0.5f;
	inline constexpr float PoleLast = 2.f;
	// Heart of Iron
	inline constexpr float HeartSeconds = 5.f;
	inline constexpr float HeartEach = 0.1f;
	inline constexpr float HeartHarm = 0.15f;
	inline constexpr float HeartShare = 0.45f;                  // design 0.5
	inline constexpr float HeartNear = 0.25f;                   // to those who are dragged against it. New
	inline constexpr float HeartTouch = 150.f;
	inline constexpr float HeartEvery = 0.5f;
	inline constexpr float HeartPull = 380.f / 450.f;           // of the old radius
	inline constexpr float HeartLast = 1.65f;                   // rank 10: when it lets go. New

	// ---- Great Orrery. Fixed Sky
	inline constexpr float SkySize = 600.f / 520.f;
	inline constexpr float SkySeconds = 10.f;
	inline constexpr float SkyEach = 0.18f;                     // design 0.2
	inline constexpr float SkyShare = 0.55f;                    // design 0.75 + 0.008k
	inline constexpr float SkyRate = 1.15f;                     // design 1.22
	inline constexpr float SkyFall = 2.f;
	inline constexpr int32 SkyFalls = 4;
	inline constexpr float SkyFallSize = 200.f;
	// Thrown Planets
	inline constexpr float ThrownShare = 0.44f;                 // of a pass, while they circle. Design 0.75
	constexpr float ThrowShare(int32 K) { return Grown(1.03f, 0.015f, K); }          // design 2.4 + 0.03k
	inline constexpr float ThrowSize = 230.f;
	inline constexpr float ThrowFall = 0.4f;
	inline constexpr float ThrowEvery = 0.35f;
	inline constexpr float ThrowRange = 1000.f;
	inline constexpr float ThrowLast = 2.3f;                    // rank 10

	// ---- Rows and sums
	void AddRows(TArray<FGloamPathInfo>& Rows);

	// A path beside the skill without one, in the same ten seconds (Great Orrery: one whole cast), in multiples of W.
	struct FBout
	{
		float Old = 0.f;
		float Now = 0.f;
		float Share() const { return Old > 0.f ? Now / Old - 1.f : 0.f; }
	};
	// The good and the bad case of a path. Rank is the learned one, without gear. Pure arithmetic: no crits, statuses or walking.
	FBout Bout(EGloamSpell Spell, int32 Path, int32 Rank, bool bGood);
	const TCHAR* CaseOf(EGloamSpell Spell, int32 Path, bool bGood);      // in words, for the log
	const TArray<EGloamSpell>& Skills();
}
