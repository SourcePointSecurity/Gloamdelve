// The sixty-one lands beyond the old chart. Save and content IDs are always the real region.
// Only the systems which share a vocabulary (e.g. floor material kits or animal habitats)
// ask for its two older neighbours. A new land never stands in for an old one in the journal.
#pragma once

#include "GloamTypes.h"
#include "World/GloamLayoutNotes5.h"

namespace GloamAtlas
{
	inline constexpr int32 OldRegions = static_cast<int32>(EGloamBiome::AshQuay);
	inline constexpr int32 NewRegions = static_cast<int32>(EGloamBiome::Count) - OldRegions;
	inline constexpr FGloamBiomeMask All = FGloamBiomeMask::FirstN(GloamCount<EGloamBiome>());
	inline constexpr int32 SealsPerChest = 6;
	static_assert(OldRegions == 11 && NewRegions == 61 && GloamCount<EGloamBiome>() < 128, "Keep saved region IDs stable and habitat masks wide enough");

	struct FLand
	{
		EGloamBiome Biome;
		const TCHAR* Key;             // never localised, used for names of assets, saved faces and console tools
		EGloamBiome Stone;            // floors, pillars, ground materials
		EGloamBiome Guest;            // different wall courses, furniture and ecology
		EGloamShape5 First;
		EGloamShape5 Second;
		EGloamWeather Weather;
		FLinearColor Lamp;
		FLinearColor Glow;
		FLinearColor Mist;
		float Levels;                 // chance of stairs on an eligible ordinary floor
		float ThirdLevel;             // then a third floor plate from the deep-floor threshold
	};

	constexpr bool IsDeep(EGloamBiome Biome) { return Biome >= EGloamBiome::AshQuay && Biome < EGloamBiome::Count; }
	constexpr FGloamBiomeMask Seal(EGloamBiome Biome) { return Biome < EGloamBiome::Count ? FGloamBiomeMask::Bit(Biome) : FGloamBiomeMask(); }
	constexpr bool Cleared(FGloamBiomeMask Seals, EGloamBiome Biome) { return (Seals & Seal(Biome)) != 0u; }
	inline int32 ClearedCount(FGloamBiomeMask Seals) { Seals = Seals & All; return static_cast<int32>(FMath::CountBits64(Seals.Low) + FMath::CountBits64(Seals.High)); }
	const FLand* Find(EGloamBiome Biome);
	EGloamBiome Stone(EGloamBiome Biome);
	EGloamBiome Guest(EGloamBiome Biome);
	FGloamBiomeMask Mask(EGloamBiome Biome);   // own habitat and both neighbours, zero for Count
	FGloamBiomeMask Extend(FGloamBiomeMask Regions);    // add all descendant habitats to a mask of old ones
	bool Belongs(EGloamBiome Here, EGloamBiome From);
	FName Landmark(EGloamBiome Biome);
	FName Sconce(EGloamBiome Biome);
	EGloamMote Drift(EGloamBiome Biome);
}
