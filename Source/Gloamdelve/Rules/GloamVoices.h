// The instrument every sound of the game is played on, and the larger families of sounds: creature voices, footsteps,
// distant noises and music. Pure sample making: no engine objects, safe on any thread, and the same input always gives
// the same samples. Private to package 7.
//
// Code between the <synth> marks is also turned into C# by a test script that measures every sound in numbers, so it
// keeps to plain functions, flat tables and simple statements.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamHums.h"

// Distant noises. Each biome picks some of these.
enum class EGloamFar : uint8
{
	MetalGroan, WhaleCall, CaveDrips, StoneFall, FarBell, BubbleRun, WoodCreak, SteamSigh, GlassChime, ChainRattle, DeepBoom, StarHum, FarCry,
	WaterLap, RopeCreak, GullFar, PageFall, InkGurgle, IceGroan, WindHowl, PumpThud,
	Thunder, NightCall, GrainRun, RootGroan, TramBell, HullKnock, SlowBreath, Count
};

// Music is made of loops of different lengths that run side by side, so the whole seldom repeats.
enum class EGloamLayer : uint8 { Bed, Notes, Pulse, Boss, Count };

// <synth>
// Overtones as pairs of ratio and gain: a free bar, a struck plate, a bell, a hollow pipe, wood, and one plain tone.
namespace GloamTones
{
	inline constexpr float Glass[] = { 1.f, 1.f, 2.76f, 0.45f, 5.40f, 0.18f, 8.93f, 0.05f };
	inline constexpr float Brass[] = { 1.f, 1.f, 1.48f, 0.55f, 2.31f, 0.40f, 3.44f, 0.25f, 4.90f, 0.12f };
	inline constexpr float Bell[] = { 0.5f, 0.40f, 1.f, 1.f, 1.19f, 0.55f, 1.50f, 0.25f, 2.f, 0.45f, 2.74f, 0.18f };
	inline constexpr float Hollow[] = { 1.f, 1.f, 3.01f, 0.18f };
	inline constexpr float Wood[] = { 1.f, 1.f, 2.57f, 0.50f, 4.10f, 0.28f, 6.20f, 0.12f };
	inline constexpr float Tick[] = { 1.f, 1.f, 1.71f, 0.4f };
	inline constexpr float Pure[] = { 1.f, 1.f };
}

struct FGloamTrack
{
	TArray<float> Samples;
	int32 Rate = 48000;
	uint32 Dice = 1u;
	float Tune = 1.f;                    // multiplies every pitch, so one recipe gives several variants
	float Loose = 0.f;                   // how far each stroke may stray from the recipe, 0..1
	bool bWrap = false;                  // what runs over the end goes on at the beginning; for loops

	void Start(float Seconds, int32 InRate, int32 Seed)
	{
		Rate = InRate;
		Dice = static_cast<uint32>(Seed) * 747796405u + 2891336453u;
		Samples.SetNumZeroed(FMath::CeilToInt32(Seconds * Rate));
	}

	int32 Num() const { return Samples.Num(); }

	// 0..1
	float Roll()
	{
		Dice = Dice * 1664525u + 1013904223u;
		return static_cast<float>(Dice >> 8) / 16777216.f;
	}
	float Random(float Low, float High) { return Low + (High - Low) * Roll(); }
	float Stray(float Share) { return 1.f + (Roll() * 2.f - 1.f) * Share * Loose; }

	void Put(int32 Index, float Value)
	{
		if (Index < Samples.Num()) { Samples[Index] += Value; }
		else if (bWrap) { Samples[Index % Samples.Num()] += Value; }
	}

	// How many samples of a stroke fit.
	int32 Fit(int32 First, float Seconds) const
	{
		const int32 Count = FMath::RoundToInt32(Seconds * Rate);
		return bWrap ? Count : FMath::Max(0, FMath::Min(Count, Samples.Num() - First));
	}
	int32 At(float StartAt) const { return FMath::Max(0, FMath::RoundToInt32(StartAt * Rate)); }

	// Rises over Attack and closes over the last 10 ms, so nothing starts or ends with a click.
	float Edge(float T, float Seconds, float Attack) const
	{
		const float In = FMath::Clamp(T / FMath::Max(Attack, 0.0012f), 0.f, 1.f);
		return In * In * (3.f - 2.f * In) * FMath::Clamp((Seconds - T) / 0.01f, 0.f, 1.f);
	}

	// A struck body that glides from one pitch to another. Partials holds pairs of ratio and gain. Fall is how fast it dies away.
	void Tone(TConstArrayView<float> Partials, float StartAt, float Seconds, float FromHz, float ToHz, float Gain, float Attack, float Fall)
	{
		const int32 First = At(StartAt);
		const int32 Count = Fit(First, Seconds);
		const float Bend = Tune * Stray(0.012f);
		const float Loud = Gain * Stray(0.22f);
		const float Die = Fall * Stray(0.25f);
		for (int32 Pair = 0; Pair + 1 < Partials.Num(); Pair += 2)
		{
			const float Ratio = Partials[Pair];
			if (FMath::Max(FromHz, ToHz) * Ratio * Bend > FMath::Min(Rate * 0.42f, 11000.f)) { continue; }
			const float Fade = FMath::Exp(-Die * (0.4f + 0.6f * Ratio) / Rate);          // high overtones die sooner
			const float Slide = FMath::Pow(ToHz / FromHz, 1.f / FMath::Max(Count, 1));
			float Step = UE_TWO_PI * FromHz * Ratio * Bend / Rate;
			float Level = Partials[Pair + 1] * Loud;
			float Phase = 0.f;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				if (Level < 0.0003f) { break; }                      // nobody hears the rest
				Put(First + Index, FMath::Sin(Phase) * Level * Edge(static_cast<float>(Index) / Rate, Seconds, Attack));
				Phase += Step;
				if (Phase > UE_TWO_PI) { Phase -= UE_TWO_PI; }
				Step *= Slide;
				Level *= Fade;
			}
		}
	}

	// Noise through a moving low pass and a fixed high pass.
	void Hiss(float StartAt, float Seconds, float FromHz, float ToHz, float HighPassHz, float Gain, float Attack, float Fall)
	{
		const int32 First = At(StartAt);
		const int32 Count = Fit(First, Seconds);
		const float FloorShare = 1.f - FMath::Exp(-UE_TWO_PI * HighPassHz / Rate);
		const float Loud = Gain * Stray(0.25f);
		const float Bend = Tune * Stray(0.15f);
		const float Slide = FMath::Pow(ToHz / FromHz, 32.f / FMath::Max(Count, 1));
		const float Fade = FMath::Exp(-Fall * Stray(0.25f) / Rate);
		float Hz = FromHz * Bend;
		float Share = 0.f;
		float Low = 0.f;
		float Low2 = 0.f;
		float Under = 0.f;
		float Level = Loud;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Index % 32 == 0)
			{
				Share = 1.f - FMath::Exp(-UE_TWO_PI * FMath::Min(Hz, 9000.f) / Rate);
				Hz *= Slide;
			}
			Low += (Roll() * 2.f - 1.f - Low) * Share;
			Low2 += (Low - Low2) * Share;
			Under += (Low2 - Under) * FloorShare;
			Put(First + Index, (Low2 - Under) * Level * Edge(static_cast<float>(Index) / Rate, Seconds, Attack));
			Level *= Fade;
		}
	}

	// Noise through a ringing band: wind, whooshes, breath, scrapes. Q 1 is wide, 20 nearly sings.
	void Band(float StartAt, float Seconds, float FromHz, float ToHz, float Q, float Gain, float Attack, float Fall)
	{
		const int32 First = At(StartAt);
		const int32 Count = Fit(First, Seconds);
		const float Loud = Gain * Stray(0.25f) * FMath::Sqrt(Q) * 0.8f;
		const float Slide = FMath::Pow(ToHz / FromHz, 32.f / FMath::Max(Count, 1));
		const float Fade = FMath::Exp(-Fall * Stray(0.25f) / Rate);
		float Hz = FromHz * Tune * Stray(0.12f);
		float G = 0.f;
		float K = 1.f / Q;
		float A = 1.f;
		float S1 = 0.f;
		float S2 = 0.f;
		float Level = Loud;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			if (Index % 32 == 0)
			{
				G = FMath::Tan(UE_PI * FMath::Min(Hz, Rate * 0.40f) / Rate);
				A = 1.f / (1.f + G * (G + K));
				Hz *= Slide;
			}
			const float In = Roll() * 2.f - 1.f;
			const float V1 = A * (S1 + G * (In - S2));
			const float V2 = S2 + G * V1;
			S1 = 2.f * V1 - S1;
			S2 = 2.f * V2 - S2;
			Put(First + Index, V1 * K * Level * Edge(static_cast<float>(Index) / Rate, Seconds, Attack));
			Level *= Fade;
		}
	}

	// The body of a blow: a low tone that drops quickly to its pitch.
	void Thump(float StartAt, float Hz, float Gain, float Fall)
	{
		const float Seconds = FMath::Min(5.f / Fall, 1.6f);
		const int32 First = At(StartAt);
		const int32 Count = Fit(First, Seconds);
		const float Bend = Tune * Stray(0.05f);
		const float Loud = Gain * Stray(0.2f);
		float Phase = 0.f;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float T = static_cast<float>(Index) / Rate;
			Phase += UE_TWO_PI * Hz * Bend * (1.f + 1.8f * FMath::Exp(-T * 38.f)) / Rate;
			if (Phase > UE_TWO_PI) { Phase -= UE_TWO_PI; }
			Put(First + Index, FMath::Sin(Phase) * Loud * FMath::Exp(-Fall * T) * Edge(T, Seconds, 0.002f));
		}
	}

	// A drop of water: a short tone that jumps upward.
	void Drop(float StartAt, float Hz, float Gain)
	{
		Tone(GloamTones::Pure, StartAt, 0.10f, Hz, Hz * 1.9f, Gain, 0.004f, 26.f);
	}

	// Many small ticks that thin out: gravel, sparks, splinters, falling glass.
	void Grains(float StartAt, float Seconds, int32 HowMany, float LowHz, float HighHz, float Gain, float Ring)
	{
		for (int32 Grain = 0; Grain < HowMany; ++Grain)
		{
			const float Part = Roll();
			const float Hz = LowHz * FMath::Pow(HighHz / LowHz, Roll());
			const float Long = FMath::Min(4.f / Ring, 0.35f);
			Tone(GloamTones::Tick, StartAt + Seconds * Part * Part, Long, Hz, Hz * 0.94f, Gain * Random(0.25f, 1.f) * (1.f - 0.6f * Part), 0.0012f, Ring);
		}
	}

	// A throat: a buzzing or breathy source through three resonances that open and close.
	void Throat(float StartAt, float Seconds, float HzA, float HzB, float HzC, float Rough, float RoughHz, float Breath, float Form1, float Form2, float Form3, float Open, float Gain)
	{
		const int32 First = At(StartAt);
		const int32 Count = Fit(First, Seconds);
		const float Bend = Tune * Stray(0.05f);
		const float Loud = Gain * Stray(0.15f);
		float Phase = 0.f;
		float RoughPhase = 0.f;
		float Wander = 0.f;
		float Aim = 0.f;
		float Smooth = 0.f;
		float G1 = 0.f;
		float G2 = 0.f;
		float G3 = 0.f;
		float A1 = 1.f;
		float A2 = 1.f;
		float A3 = 1.f;
		float P1 = 0.f;
		float P2 = 0.f;
		float Q1 = 0.f;
		float Q2 = 0.f;
		float R1 = 0.f;
		float R2 = 0.f;
		const float K = 0.20f;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const float T = static_cast<float>(Index) / Rate;
			const float Part = T / Seconds;
			if (Index % 32 == 0)
			{
				const float Mouth = 1.f + (Open - 1.f) * FMath::Sin(UE_PI * FMath::Min(Part, 1.f));
				G1 = FMath::Tan(UE_PI * FMath::Min(Form1 * Mouth * Bend, Rate * 0.40f) / Rate);
				G2 = FMath::Tan(UE_PI * FMath::Min(Form2 * Mouth * Bend, Rate * 0.40f) / Rate);
				G3 = FMath::Tan(UE_PI * FMath::Min(Form3 * Bend, Rate * 0.40f) / Rate);
				A1 = 1.f / (1.f + G1 * (G1 + K));
				A2 = 1.f / (1.f + G2 * (G2 + K));
				A3 = 1.f / (1.f + G3 * (G3 + K));
			}
			if (Index % 512 == 0) { Aim = Roll() * 2.f - 1.f; }
			Wander += (Aim - Wander) * 0.004f;
			const float Leg = Part < 0.35f ? Part / 0.35f : (Part - 0.35f) / 0.65f;
			const float Ease = Leg * Leg * (3.f - 2.f * Leg);
			const float Hz = (Part < 0.35f ? HzA + (HzB - HzA) * Ease : HzB + (HzC - HzB) * Ease) * Bend * (1.f + 0.05f * Wander);
			const float Step = Hz / Rate;
			Phase += Step;
			if (Phase >= 1.f) { Phase -= 1.f; }
			// A saw wave with its corner rounded off, or it would whistle.
			float Saw = 2.f * Phase - 1.f;
			if (Phase < Step) { const float X = Phase / Step; Saw -= X + X - X * X - 1.f; }
			else if (Phase > 1.f - Step) { const float X = (Phase - 1.f) / Step; Saw -= X * X + X + X + 1.f; }
			RoughPhase += RoughHz * (1.f + 0.3f * Wander) / Rate;
			if (RoughPhase >= 1.f) { RoughPhase -= 1.f; }
			const float Gate = 1.f - Rough * (0.5f + 0.5f * FMath::Cos(UE_TWO_PI * RoughPhase));
			const float In = (Saw * (1.f - 0.7f * Breath) + (Roll() * 2.f - 1.f) * Breath * 1.4f) * Gate;
			const float V1 = A1 * (P1 + G1 * (In - P2));
			P2 = P2 + 2.f * G1 * V1;
			P1 = 2.f * V1 - P1;
			const float V2 = A2 * (Q1 + G2 * (In - Q2));
			Q2 = Q2 + 2.f * G2 * V2;
			Q1 = 2.f * V2 - Q1;
			const float V3 = A3 * (R1 + G3 * (In - R2));
			R2 = R2 + 2.f * G3 * V3;
			R1 = 2.f * V3 - R1;
			Smooth += (In - Smooth) * 0.06f;
			const float Rise = FMath::Clamp(T / FMath::Min(0.04f, Seconds * 0.2f), 0.f, 1.f);
			const float Close = FMath::Clamp((Seconds - T) / (Seconds * 0.45f), 0.f, 1.f);
			Put(First + Index, (V1 * K * 2.2f + V2 * K * 1.4f + V3 * K * 0.6f + Smooth * 0.35f) * Loud * Rise * Close * Close * (3.f - 2.f * Close));
		}
	}

	// A soft held note for music, with slow movement inside. Bright is the share of overtones.
	void Pad(float StartAt, float Seconds, float Hz, float Gain, float RiseSeconds, float FadeSeconds, float Bright, float Sway)
	{
		const int32 First = At(StartAt);
		const int32 Count = Fit(First, Seconds);
		const float Shift = Roll() * UE_TWO_PI;
		for (int32 Partial = 1; Partial <= 5; ++Partial)
		{
			const float Step = UE_TWO_PI * Hz * Partial / Rate;
			const float Swell = UE_TWO_PI * Sway * (0.6f + 0.23f * Partial) / Rate;
			const float Loud = Gain * (Partial == 1 ? 1.f : FMath::Pow(Bright, static_cast<float>(Partial - 1)) / Partial);
			float Phase = Roll() * UE_TWO_PI;
			float Slow = Shift + Partial * 1.7f;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float T = static_cast<float>(Index) / Rate;
				const float Shape = FMath::Clamp(T / RiseSeconds, 0.f, 1.f) * FMath::Clamp((Seconds - T) / FadeSeconds, 0.f, 1.f);
				Put(First + Index, FMath::Sin(Phase) * Loud * Shape * (0.72f + 0.28f * FMath::Sin(Slow)));
				Phase += Step;
				if (Phase > UE_TWO_PI) { Phase -= UE_TWO_PI; }
				Slow += Swell;
				if (Slow > UE_TWO_PI) { Slow -= UE_TWO_PI; }
			}
		}
	}

	// One simple echo.
	void Echo(float DelaySeconds, float Keep)
	{
		const int32 Delay = FMath::Max(1, FMath::RoundToInt32(DelaySeconds * Rate));
		for (int32 Index = Delay; Index < Samples.Num(); ++Index) { Samples[Index] += Samples[Index - Delay] * Keep; }
	}

	// A room made of four damped delay lines and two scattering ones. Size is the longest line in seconds, Keep how much
	// comes back each time, Dull how fast the walls swallow the treble. A loop is run through twice, so its tail wraps too.
	void Space(float Size, float Keep, float Dull, float Wet)
	{
		const int32 Total = Samples.Num();
		TArray<float> Room;
		Room.SetNumZeroed(Total);
		const int32 Passes = bWrap ? 2 : 1;
		for (int32 Line = 0; Line < 4; ++Line)
		{
			const int32 Delay = FMath::Max(8, FMath::RoundToInt32(Size * Rate * (1.f - 0.137f * Line - 0.021f * Line * Line)));
			TArray<float> Ring;
			Ring.SetNumZeroed(Delay);
			int32 Spot = 0;
			float Soft = 0.f;
			for (int32 Index = 0; Index < Total * Passes; ++Index)
			{
				const int32 Here = Index % Total;
				const float Back = Ring[Spot];
				Soft += (Back - Soft) * (1.f - Dull);
				Ring[Spot] = Samples[Here] + Soft * Keep;
				Spot = Spot + 1 < Delay ? Spot + 1 : 0;
				if (Index >= Total * (Passes - 1)) { Room[Here] += Back * 0.25f; }
			}
		}
		for (int32 Line = 0; Line < 2; ++Line)
		{
			const int32 Delay = FMath::Max(8, FMath::RoundToInt32((Line == 0 ? 0.0117f : 0.0041f) * Rate));
			TArray<float> Ring;
			Ring.SetNumZeroed(Delay);
			int32 Spot = 0;
			for (int32 Index = 0; Index < Total * Passes; ++Index)
			{
				const int32 Here = Index % Total;
				const float Back = Ring[Spot];
				const float In = Room[Here] + Back * 0.6f;
				Ring[Spot] = In;
				Spot = Spot + 1 < Delay ? Spot + 1 : 0;
				if (Index >= Total * (Passes - 1)) { Room[Here] = Back - In * 0.6f; }
			}
		}
		for (int32 Index = 0; Index < Total; ++Index) { Samples[Index] += Room[Index] * Wet; }
	}

	// Takes the top off. Used on everything that could be shrill.
	void Tame(float Hz)
	{
		const float Share = 1.f - FMath::Exp(-UE_TWO_PI * Hz / Rate);
		float Low = 0.f;
		if (bWrap) { for (int32 Index = Samples.Num() - Rate / 4; Index < Samples.Num(); ++Index) { Low += (Samples[Index] - Low) * Share; } }
		for (int32 Index = 0; Index < Samples.Num(); ++Index)
		{
			Low += (Samples[Index] - Low) * Share;
			Samples[Index] = Low;
		}
	}

	// Takes the bottom off: a small horn has none.
	void Thin(float Hz)
	{
		const float Share = 1.f - FMath::Exp(-UE_TWO_PI * Hz / Rate);
		float Low = 0.f;
		if (bWrap) { for (int32 Index = Samples.Num() - Rate / 4; Index < Samples.Num(); ++Index) { Low += (Samples[Index] - Low) * Share; } }
		for (int32 Index = 0; Index < Samples.Num(); ++Index)
		{
			Low += (Samples[Index] - Low) * Share;
			Samples[Index] -= Low;
		}
	}

	// A record that does not turn quite evenly. Depth is how far it strays in seconds, Cycles how often in the whole track;
	// a whole number keeps a loop without a seam.
	void Wow(float Depth, int32 Cycles)
	{
		const int32 Total = Samples.Num();
		TArray<float> Old;
		Old.SetNumZeroed(Total);
		for (int32 Index = 0; Index < Total; ++Index) { Old[Index] = Samples[Index]; }
		for (int32 Index = 0; Index < Total; ++Index)
		{
			const float Turn = UE_TWO_PI * (static_cast<float>(Index) / Total) * Cycles;
			const float Off = Depth * Rate * (1.f + FMath::Sin(Turn));                 // never negative
			const int32 Whole = static_cast<int32>(Off);
			const float Rest = Off - Whole;
			const int32 A = (Index + Whole) % Total;
			const int32 B = (Index + Whole + 1) % Total;
			Samples[Index] = Old[A] * (1.f - Rest) + Old[B] * Rest;
		}
	}

	// Cuts the silence at the end.
	void Trim()
	{
		float Loudest = 0.f;
		for (int32 Index = 0; Index < Samples.Num(); ++Index) { Loudest = FMath::Max(Loudest, FMath::Abs(Samples[Index])); }
		int32 Last = Samples.Num() - 1;
		while (Last > Rate / 20 && FMath::Abs(Samples[Last]) < Loudest * 0.0025f) { --Last; }
		Samples.SetNum(Last + 1);
	}

	// Thickens by gentle overload.
	void Drive(float Amount)
	{
		float Loudest = 0.0001f;
		for (int32 Index = 0; Index < Samples.Num(); ++Index) { Loudest = FMath::Max(Loudest, FMath::Abs(Samples[Index])); }
		for (int32 Index = 0; Index < Samples.Num(); ++Index)
		{
			const float X = Samples[Index] / Loudest * Amount;
			Samples[Index] = X / (1.f + FMath::Abs(X));
		}
	}

	// Removes any steady offset and rumble below hearing, then sets the level: the loudest tenth of a second reaches Rms
	// unless the highest point would pass Peak first. So a click and a drone feel equally loud.
	TArray<int16> Finish(float Peak, float Rms)
	{
		const int32 Total = Samples.Num();
		const float Share = 1.f - FMath::Exp(-UE_TWO_PI * 26.f / Rate);
		float Under = 0.f;
		if (bWrap) { for (int32 Index = Total - FMath::Min(Total, Rate); Index < Total; ++Index) { Under += (Samples[Index] - Under) * Share; } }
		for (int32 Index = 0; Index < Total; ++Index)
		{
			Under += (Samples[Index] - Under) * Share;
			Samples[Index] -= Under;
		}
		const int32 Tail = bWrap ? 0 : FMath::Min(Rate / 60, Total);
		for (int32 Index = 0; Index < Tail; ++Index) { Samples[Total - 1 - Index] *= static_cast<float>(Index) / Tail; }

		float Loudest = 0.00001f;
		float Fullest = 0.0000001f;
		float Sum = 0.f;
		const int32 Window = Rate / 10;
		for (int32 Index = 0; Index < Total; ++Index)
		{
			const float Value = Samples[Index];
			Loudest = FMath::Max(Loudest, FMath::Abs(Value));
			Sum += Value * Value;
			if ((Index + 1) % Window == 0 || Index + 1 == Total)
			{
				Fullest = FMath::Max(Fullest, Sum / Window);
				Sum = 0.f;
			}
		}
		const float Scale = FMath::Min(Peak / Loudest, Rms / FMath::Sqrt(Fullest));
		TArray<int16> Out;
		Out.SetNumZeroed(Total);
		for (int32 Index = 0; Index < Total; ++Index)
		{
			Out[Index] = static_cast<int16>(FMath::RoundToInt32(FMath::Clamp(Samples[Index] * Scale, -0.98f, 0.98f) * 32000.f));
		}
		return Out;
	}
};
// </synth>

namespace GloamSynth
{
	inline constexpr int32 VoiceRate = 32000;
	inline constexpr int32 MusicRate = 24000;
	inline constexpr int32 FarRate = 16000;                // distance leaves nothing above 4000 Hz
	inline constexpr int32 VoiceVariants = 4;
	inline constexpr int32 StepVariants = 6;               // light and heavy steps have this many each
	inline constexpr int32 FarVariants = 3;
	inline constexpr int32 FarPerBiome = 6;
	inline constexpr int32 MurmurVariants = 6;

	// Places with a sound of their own: the biomes, then the title screen, then the Mooring.
	inline constexpr int32 TitlePlace = GloamCount<EGloamBiome>();
	inline constexpr int32 HomePlace = TitlePlace + 1;
	inline constexpr int32 MusicPlaces = HomePlace + 1;

	TArray<int16> BakeVoice(EGloamFoeKind Who, EGloamVoice What, int32 Variant);
	TArray<int16> BakeStep(EGloamSurface Surface, bool bHeavy, int32 Variant);
	TArray<int16> BakeFar(EGloamFar Which, int32 Variant);
	TArray<int16> BakeMusic(int32 Place, EGloamLayer Layer);   // two channels
	TArray<int16> BakeMurmur(EGloamFolk Who, int32 Variant);   // somebody of the Mooring talks; the tune of speech, no words

	EGloamFar FarFor(int32 Place, int32 Index);

	// Round five. The loops of GloamHums.h and the cues that came with them are made in GloamCues5.cpp.
	inline constexpr float PhraseSeconds = 6.f;
	TArray<int16> BakeHum(EGloamHum Which);                // one channel, or two when IsWide
	int32 HumRate(EGloamHum Which);
	bool IsWide(EGloamHum Which);                          // fills both ears; these have no place in the world
	float HumLoudness(EGloamHum Which);                    // relative play volume, 0..1
	TArray<int16> BakePhrase(int32 Place, EGloamPhrase Which, int32 Seed);     // one channel at MusicRate
	struct FLaterCue
	{
		float Loud = 0.64f;
		int32 Rate = VoiceRate;
		int32 Variants = 2;
		float Seconds = 3.2f;                              // at most
		bool bGrand = false;                               // with the echo of a large room
		bool bTuned = false;
	};
	const FLaterCue* LaterCue(EGloamCue Which);            // null: a cue of the rounds before
	void PlayLater(FGloamTrack& Track, EGloamCue Which);
	void PlayNewest(FGloamTrack& Track, EGloamCue Which);  // version 1.0, GloamCues7.cpp
	bool IsTuned(EGloamCue Which);                         // it plays notes of a scale: whoever plays it must not bend it
	float VoiceLoudness(EGloamFoeKind Who, EGloamVoice What);
	float VoiceReach(EGloamFoeKind Who);                   // 0 small, 1 huge: big throats carry further and are never pitched up much
}
