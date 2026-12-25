// The rules of floors under open sky (5-D3) and of the six weathers (5-F3): how each light and each weather is, what they do to fire,
// water, sight and shots, where the edge of a floor lies open, where its rail is broken, and what lightning looks for.
// Pure: no world, no actors, nothing remembered. World/GloamSky puts it to work. Round seven adds its roofed weathers to the same table.
#pragma once

#include "GloamTypes.h"

struct FGloamLayout;

namespace GloamSkyRules
{
	// ---- What a light looks like. Absolute numbers: under open sky the suns are not a share of what the region has under its roof.
	struct FLight
	{
		FLinearColor Key;
		float KeyLux;
		float Pitch;                    // how high it stands: the length of every shadow
		float Yaw;                      // always from the camera's side or across, never out of a far wall
		FLinearColor Fill;
		float FillLux;
		FLinearColor Mist;
		float Bias;                     // on the exposure
	};
	const FLight& Light(EGloamSkyLight Which);          // Roof gives the one of noon; ask IsOpenSky first

	struct FWeather
	{
		float Lux;                      // of the key that is left
		float Grey;                     // 0 the colour of the hour, 1 no colour at all
		float Mist;                     // on top of the density of the fog
		bool bWet;                      // everybody outside is wet
		float FireShare;                // of the time that fire on the floor burns
		float FireMore;                 // seconds on top
		float PuddleShare;              // of the time that a puddle stays
		float Sight;                    // cm, for both sides; 0: as far as ever
		float Wind;                     // cm a second
	};
	const FWeather& Weather(EGloamWeather Which);
	float Stay(EGloamWeather Which, EGloamElement Element, float Seconds);          // of anything that lies on the floor for a while

	// ---- Turning.
	inline constexpr float TurnTold = 20.f;             // seconds before it turns it is said
	inline constexpr float TurnTakes = 6.f;             // seconds in which light and air change over

	// ---- Wind.
	inline constexpr float SlowShot = 420.f;            // and slower: the wind has it wholly
	inline constexpr float FastShot = 1100.f;           // and faster: not at all
	FVector Carry(const FVector& Wind, float Speed);    // cm a second, what the wind adds to a shot
	FVector Drift(const FVector& Wind, EGloamElement Element);      // the same for what lies: fire and gas move, water and volt do not
	float Gust(float Clock);                            // 0.7 to 1.2, slow

	// ---- Lightning.
	inline constexpr float StrikeEvery = 12.f;
	inline constexpr float StrikeWarn = 1.2f;
	inline constexpr float StrikeReach = 170.f;
	inline constexpr float StrikeFrom = 1100.f;         // so far around the hero it looks
	inline constexpr float StrikeHero = 1.6f;           // shares of what every hazard does
	inline constexpr float StrikeFoe = 3.f;
	struct FTall { FVector At = FVector::ZeroVector; float High = 0.f; };
	int32 Highest(TConstArrayView<FTall> All, const FVector& Around, float Reach);          // the nearest of equals; INDEX_NONE: nobody there

	// ---- Who comes out at which hour and in which weather. A weight, 1 for most.
	float FoeTaste(EGloamSkyLight Hour, EGloamWeather Sky, EGloamFoeKind Kind);

	// ---- The edge. Only the first level lies under the sky; the others are below ground.
	inline constexpr float EdgeShare = 0.72f;           // of the stretches along the outside; the rest stays wall
	inline constexpr float PushOver = 170.f;            // cm a second towards a gap, and it goes over
	inline constexpr float SeaDepth = 960.f;            // what lies below the edge, cm down
	inline constexpr uint8 SideBit[4] = { 1, 2, 4, 8 };         // +X, +Y, -X, -Y, the order of the builder
	extern const FIntPoint Ways[4];
	// Cells that become open air. Changes nothing itself. The same layout and number give the same cells in the same order.
	TArray<FIntPoint> Edges(const FGloamLayout& Layout, int32 Seed);
	// For open cells: the sides on which the rail is broken away. Edges are marked in Layout by then.
	TMap<FIntPoint, uint8> Gaps(const FGloamLayout& Layout, const TSet<FIntPoint>& EdgeCells, int32 Seed);
	// Cells in which a mast may stand, the best first. It is taller than anything that walks, and shows the wind.
	TArray<FIntPoint> Masts(const FGloamLayout& Layout, int32 Seed);
	inline constexpr float MastHigh = 420.f;
	bool GoesOver(float CapsuleRadius, float Speed, bool bSpecial);         // bSpecial: elite, boss, bound to something

	FText RuleOf(EGloamWeather Which);                  // one line, what it does
}
