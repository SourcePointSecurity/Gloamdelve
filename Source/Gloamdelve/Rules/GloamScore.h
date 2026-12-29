// A score is a small value shared by all four render jobs. No actors, sound objects or
// random state are consulted while writing or playing the parts.
#pragma once

#include "Rules/GloamVoices.h"

namespace GloamScore
{
	struct FPlan
	{
		int32 Region = 0;
		int32 Floor = 0;
		uint32 Pattern = 0;
		int32 Beats = 4;
		int32 FramesPerBeat = 18000;
		int32 Harmony[4] = {};
		int32 Subject[5] = {};
		float Swing = 0.5f;
		bool bReverse = false;
		bool bTrade = false;

		int32 FramesPerBar() const { return FramesPerBeat * Beats; }
		float Tempo() const { return 60.f * GloamSynth::MusicRate / FramesPerBeat; }
	};

	struct FMix
	{
		float Bed;
		float Notes;
		float Pulse;
		float Boss;
	};

	// Title and Mooring keep their existing performances across floor changes.
	constexpr uint64 Key(int32 Place, int32 Floor, int32 Seed)
	{
		return Place >= GloamSynth::TitlePlace ? 0ull : (static_cast<uint64>(static_cast<uint32>(Floor)) << 32) | static_cast<uint32>(Seed);
	}
	FPlan Write(int32 Region, int32 Floor, int32 Seed);
	int32 Bars(EGloamLayer Layer);
	float Hz(int32 Region, int32 Step);
	FMix Balance(float Heat, bool bBoss);
	TArray<int16> Render(const FPlan& Plan, EGloamLayer Layer);
}
