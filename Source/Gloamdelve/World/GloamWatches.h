// 5-F2 and 5-H3: the hour below. Four watches of eight minutes go round, and with each the delve is another one:
//     Still   the foes sleep deeper
//     Rising  shallow water spreads over its banks, and sea animals come up with it
//     Dark    the lamps burn at sixty of a hundred, night animals come, and what foes leave behind is better
//     Ebb     the water is gone: secret walls give themselves away, and things lie in the mud that nobody saw before
// The harbour has the same hour, and one weather for each visit that the next floor under open sky most likely has too.
//
// The clock is FGloamHeroSave::Below.WatchClock (GloamBelow::Advance). The part of the floor that runs it is in GloamWatches.cpp; the
// water and the finds are GloamWatchesBelow, the harbour is GloamWatchesHarbour. Everybody else asks here, one line each; the
// answers are numbers that are ready, so ask as often as you like. A daily floor has no hour: every answer is then as before.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamFinds.h"
#include "Templates/Function.h"

class AGloamGameMode;
class FGloamGui;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
namespace GloamFolkLines { struct FMood; }

namespace GloamWatches
{
	inline constexpr float StillHears = 0.75f;          // of the distance at which a sleeping foe notices the hero
	inline constexpr float DarkLamps = 0.6f;
	inline constexpr float DarkLampsAtLeast = 0.85f;    // where the lamps are failing already
	inline constexpr float DarkLuck = 0.15f;
	inline constexpr float GuestShare = 0.12f;          // of a floor's foes, so many come with the Rising and with the Dark
	inline constexpr int32 MostGuests = 6;
	inline constexpr float GuestsFar = 2600.f;          // from the hero, cm: nobody comes out of nothing before his eyes
	inline constexpr float WarnBefore = 30.f;           // seconds before the bell
	inline constexpr int32 MostTideCells = 90;
	inline constexpr int32 MostBare = 3;                // things in the mud of one floor

	// ---- Asked by others.
	float WakeShare();                                  // by AGloamBrain::LookOut
	void NoteFind(const UObject* WorldContext, const FGloamItem& Item);       // from AGloamGameMode::GiveItem: the travel book has the best one
	// Lives as long as something is given: what a foe leaves in the Dark is better. Chests stay as their lids say, they were filled
	// before the bell.
	class FNight
	{
	public:
		FNight(GloamFinds::FLoad& InLoad, const GloamFinds::FGiver& Giver, const FGloamFloorInfo& Info);
		~FNight() { Load.Luck = Before; }
		FNight(const FNight&) = delete;
		FNight& operator=(const FNight&) = delete;
	private:
		GloamFinds::FLoad& Load;
		float Before;
	};

	// ---- What the hours do. Pure.
	float LampShare(EGloamWatch Watch, const FGloamFloorInfo& Info);
	float LuckOf(EGloamWatch Watch, GloamFinds::EGiver Kind);
	bool HasTide(EGloamWatch Watch);                    // the water stands high
	TArray<EGloamFoeKind> GuestsOf(EGloamWatch Watch, int32 Floor, EGloamBiome Biome);      // who may come; empty for Still and Ebb
	// Cells beside water that go under in the Rising, the nearest first. Wet by cell. The same number gives the same ones.
	TArray<FIntPoint> TideCells(const FGloamFloorInfo& Info, TConstArrayView<bool> Wet, int32 Seed);
	// Where something lies bare in the Ebb. In the wet first; May says whether one can stand there.
	TArray<FIntPoint> BareCells(const FGloamFloorInfo& Info, TConstArrayView<bool> Wet, int32 Seed, TFunctionRef<bool(const FIntPoint&)> May);

	// ---- Words.
	FText Does(EGloamWatch Watch, bool bHome);          // one line
	FText NextLine(const UObject* WorldContext);        // "The Dark Watch in 3 min"; empty when no clock runs. For the map
	FText Outside(EGloamWeather Weather, EGloamWatch Watch);        // what one sees from the rafts
	FText Advice(EGloamWeather Weather);                // what to take along
	// The sign of the hour in the display: from the right edge to the left, returns the new Y. With the map open it says more.
	float DrawSign(FGloamGui& G, const AGloamGameMode& Mode, float Edge, float Y, bool bMap);

	// ---- The harbour.
	struct FHomeLook
	{
		FLinearColor Mist;                              // light of the fog
		float Density = 0.016f;
		FLinearColor Fill;
		float FillShare = 1.f;                          // of what the harbour had by night
		FLinearColor Key;
		float KeyShare = 1.f;
		float Lamps = 1.f;
		float Bias = 0.f;                               // of the exposure
	};
	FHomeLook HomeLookOf(EGloamWatch Watch, EGloamWeather Weather);
	FHomeLook Between(const FHomeLook& A, const FHomeLook& B, float Share);
	EGloamSkyLight LightOf(EGloamWatch Watch);          // over the rafts, the same as GloamFloorParts::Harbour gives
	void SetHome(const FHomeLook* Look);                // null: the harbour is as it always was
	// From AGloamFloorBuilder, only at the harbour.
	void ToneHome(UExponentialHeightFogComponent& Fog, UPostProcessComponent& Post, UDirectionalLightComponent& Fill, UDirectionalLightComponent& Key);
	FVector2f HomeSuns();                               // shares of fill and key

	// Lines of the five people that depend on hour and weather, for GloamFolkLines (GloamWatchesTalk.cpp).
	using FWhen = bool (*)(const GloamFolkLines::FMood&);
	void TellLines(TFunctionRef<void(EGloamFolk, FText, FWhen)> Say);
}
