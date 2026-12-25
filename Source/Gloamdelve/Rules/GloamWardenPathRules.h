// The sixteen skill paths of the Bellwarden: their numbers and the arithmetic that holds them in the band of Docs/DESIGN_V4.md, 7.1.
// What happens in the world is in Hero/GloamPathsWarden.*, and it reads every number from here. So a number is changed here only.
//
// D is the damage of one hit of the old skill at the same rank, lenses and gear included. W is weapon damage.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamPaths.h"

// A share of D that grows a little with every rank that was learned beyond the sixth.
struct FGloamWardenShare
{
	float First = 0.f;
	float Step = 0.f;
	constexpr float At(int32 Beyond) const { return First + Step * Beyond; }
};

namespace GloamWardenWays
{
	namespace SlowIron
	{
		inline constexpr float Lead = 0.10f;            // press to the raised maul
		inline constexpr float Fall = 0.12f;            // letting go to the blow
		inline constexpr float Gather = 1.0f;           // seconds to full
		inline constexpr float Waits = 1.5f;            // then it falls by itself
		inline constexpr float Tap = 0.8f;
		inline constexpr float TapRadius = 170.f;
		inline constexpr FGloamWardenShare Full{ 3.4f, 0.012f };
		inline constexpr float Radius = 260.f;
		inline constexpr float Rim = 0.48f;             // what all but the middle one take
		inline constexpr float Again = 0.35f;           // rank 10
		inline constexpr float Cut = 0.35f;
		inline constexpr float Pressure = 6.f;
		inline constexpr float PressureMost = 24.f;
	}
	namespace Marching
	{
		inline constexpr int32 Blows = 5;
		inline constexpr float Slow = 0.44f;            // the first blow, from press to press
		inline constexpr float Quick = 0.34f;           // and the fifth
		inline constexpr float Stride = 150.f;
		inline constexpr float StrideSeconds = 0.11f;
		inline constexpr float Degrees = 90.f;
		inline constexpr float Each = 0.76f;
		inline constexpr FGloamWardenShare Last{ 1.5f, 0.02f };
		inline constexpr float LastRadius = 220.f;
		inline constexpr float Again = 0.25f;
		inline constexpr float Push = 220.f;
		inline constexpr float Pressure = 4.f;
		inline constexpr float PressureMost = 12.f;
	}
	namespace DroppedAnchor
	{
		inline constexpr float Falls = 0.2f;
		inline constexpr float Radius = 300.f;
		inline constexpr float Seconds = 4.f;
		inline constexpr int32 Chains = 5;
		inline constexpr float Landing = 0.155f;
		inline constexpr FGloamWardenShare Haul{ 0.885f, 0.001f };
		inline constexpr float More = 0.49f;            // of the haul, for the second and the third foe on the chains; all share it
		inline constexpr float Roots = 1.5f;
		inline constexpr float Slows = 0.25f;           // bosses
	}
	namespace SwungAnchor
	{
		inline constexpr float Seconds = 2.2f;
		inline constexpr float Turn = 0.55f;
		inline constexpr float Inner = 250.f;
		inline constexpr float Outer = 430.f;
		inline constexpr FGloamWardenShare Each{ 0.53f, 0.002f };
		inline constexpr float Keep = 0.58f;            // what is left of its swing after each body, until the turn is over
		inline constexpr float Many = 1.06f;            // two and more anchors together, against one
		inline constexpr float Walk = 0.8f;
		inline constexpr float Throw = 500.f;
	}
	namespace ReturningToll
	{
		inline constexpr float Way = 650.f;
		inline constexpr float Speed = 700.f;
		inline constexpr float Thick = 60.f;
		inline constexpr float Out = 0.36f;
		inline constexpr FGloamWardenShare Back{ 0.55f, 0.003f };
		inline constexpr float Again = 0.6f;            // rank 10, when it is home
		inline constexpr float AgainRadius = 430.f;
		inline constexpr float Push = 300.f;
		inline constexpr float Pull = 200.f;
	}
	namespace StandingBell
	{
		inline constexpr float Seconds = 9.f;
		inline constexpr float Radius = 400.f;
		inline constexpr float Set = 0.45f;
		inline constexpr FGloamWardenShare Ring{ 0.155f, 0.002f };
		inline constexpr float Rest = 0.55f;
		inline constexpr int32 Most = 12;
		inline constexpr float Last = 1.0f;             // rank 10
	}
	namespace LongHaul
	{
		inline constexpr float Seconds = 2.2f;
		inline constexpr float Speed = 950.f;
		inline constexpr float Turns = 100.f;           // degrees per second
		inline constexpr float Pressure = 14.f;         // per second
		inline constexpr int32 Carries = 6;
		inline constexpr float Touch = 0.45f;
		inline constexpr FGloamWardenShare Wall{ 1.0f, 0.015f };
		inline constexpr float Burst = 1.1f;            // rank 10
		inline constexpr float BurstRadius = 300.f;
	}
	namespace ShortSteps
	{
		inline constexpr int32 Steps = 3;
		inline constexpr int32 Gifts = 2;               // at most, for kills
		inline constexpr float Length = 380.f;
		inline constexpr float Seconds = 0.2f;
		inline constexpr float Window = 3.f;
		inline constexpr FGloamWardenShare Each{ 0.38f, 0.004f };
		inline constexpr float Burst = 1.1f;
		inline constexpr float BurstRadius = 300.f;
	}
	namespace RingingAnswer
	{
		inline constexpr float Window = 0.45f;
		inline constexpr float Cost = 10.f;
		inline constexpr float Hit = 5.f;               // cooldown after an answer
		inline constexpr float Miss = 9.f;
		inline constexpr FGloamWardenShare Answer{ 3.2f, 0.05f };
		inline constexpr float Rim = 0.32f;             // what all but the striker take
		inline constexpr float Radius = 280.f;
	}
	namespace CallToArms
	{
		inline constexpr FGloamWardenShare Seconds{ 4.f, 0.08f };
		inline constexpr float Radius = 700.f;
		inline constexpr float Cut = 0.52f;
		inline constexpr float Pressure = 7.5f;
		inline constexpr float PressureEvery = 0.33f;
		inline constexpr float Back = 0.5f;
		inline constexpr float Most = 5.f;              // in W
		inline constexpr float BurstRadius = 340.f;
	}
	namespace RisingWater
	{
		inline constexpr float Walk = 0.25f;
		inline constexpr float Inner = 230.f;
		inline constexpr float Outer = 430.f;
		inline constexpr float Rises = 3.f;
		inline constexpr FGloamWardenShare Beat{ 0.78f, 0.005f };
		inline constexpr float Pull = 340.f;
	}
	namespace Skimming
	{
		inline constexpr float Walk = 1.5f;
		inline constexpr float Radius = 160.f;
		inline constexpr float Pressure = 10.f;         // per second
		inline constexpr FGloamWardenShare Beat{ 0.77f, 0.004f };
		inline constexpr float Track = 80.f;            // half its width
		inline constexpr float TrackSeconds = 4.f;
		inline constexpr float Throw = 0.5f;            // rank 10
		inline constexpr float ThrowLength = 500.f;
	}
	namespace ForTheLiving
	{
		inline constexpr float Radius = 420.f;
		inline constexpr float Seconds = 6.f;
		inline constexpr FGloamWardenShare Mends{ 1.55f, 0.01f };      // percent of health a second
		inline constexpr float EachFoe = 0.5f;          // percent more a second for each foe that hears it
		inline constexpr int32 FoesMost = 6;
		inline constexpr float Cut = 0.20f;
		inline constexpr float Pressure = 20.f;
		inline constexpr float Haste = 1.25f;
		inline constexpr float Echo = 5.f;              // percent
		inline constexpr float SavesEvery = 60.f;
	}
	namespace ForTheDead
	{
		inline constexpr float First = 0.75f;
		inline constexpr float Seconds = 6.f;
		inline constexpr FGloamWardenShare Toll{ 0.75f, 0.004f };
		inline constexpr float Radius = 320.f;
		inline constexpr int32 Most = 12;
		inline constexpr float Weakens = 0.3f;
		inline constexpr float Haste = 1.25f;
		inline constexpr float Fells = 0.15f;           // rank 10
	}
	namespace OpenSeam
	{
		inline constexpr float Cut = 0.63f;
		inline constexpr float Tick = 0.078f;           // each half second; twice as much at the rim
		inline constexpr FGloamWardenShare Seconds{ 6.f, 0.10f };
		inline constexpr float Slows = 0.5f;
		inline constexpr float RimFrom = 0.6f;          // share of the half width
	}
	namespace ClosingWalls
	{
		inline constexpr float Length = 0.75f;          // of the old crack: 900
		inline constexpr float Apart = 520.f;
		inline constexpr float Closes = 0.7f;
		inline constexpr FGloamWardenShare Crush{ 0.92f, 0.004f };
		inline constexpr float EachMore = 0.15f;        // for the first two others
		inline constexpr float Second = 0.65f;          // rank 10
		inline constexpr float SecondAfter = 0.8f;
		inline constexpr float Burn = 0.5f;             // W, each half second
	}

	int32 Beyond(int32 Learned);                        // 0 at rank 6, 14 at most
	void AddRows(TArray<FGloamPathInfo>& Rows);         // for the table in GloamPaths.cpp

	float IronShare(int32 Learned, float Raised);       // Slow Iron: 0 a tap, 1 full
	float BlowSeconds(int32 Blow);                      // Marching Blows: 0 is the first
	float HaulEach(int32 Learned, int32 Chained);       // Dropped Anchor: what each foe on the chains takes
	float SwingShare(int32 Learned, int32 Anchors, int32 Before);      // Swung Anchor: Before bodies were struck in this turn
	// Returning Toll: how far out the ring is after so many seconds towards a side with a wall at Reach. Below zero: it is home.
	float RingAt(float Seconds, float Reach);

	// The four cases of the design, 7.2. Real is reckoned as a loose pack of five.
	enum class ECase : uint8 { One, Ring, Line, Real, Count };
	// One use of the path against one use of the old skill in the same time, both at this rank. 1: worth the same.
	// Harm that is stopped and health that is mended count as well, three percent of health for one blow of Deep Toll or Brass Guard.
	float Worth(EGloamSpell Spell, int32 Path, int32 Rank, ECase Case);
}
