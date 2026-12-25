// Round five, 5-B7: three halls for every boss, one of them for each floor. The first is the one of the earlier rounds and stays where
// it was (World/GloamLayout, World/GloamSetPieces); the other two of each stand here: their shape, what is in them, and what the
// state of the region does to a hall. Which hall it is comes from the number of the floor: Info.Below.Arena.
//
// What every hall promises, whatever its shape: the round floor in the middle on which the marks of the bosses were measured, the
// way from the gate to it, nothing solid on either, no place narrower than three cells, and nothing that slows or carries a hero.
#pragma once

#include "GloamTypes.h"

class AActor;
struct FGloamLayout;
struct FGloamSetPlan;
namespace GloamSetPieces { struct FScene; }

namespace GloamArenas
{
	inline constexpr int32 HallsEach = 3;
	inline constexpr float SpotWarn = 1.15f;            // of the marked places, see AGloamSetPieces::TickArena
	inline constexpr float SpotMost = 200.f;            // the widest of them
	inline constexpr float DropMore = 0.3f;             // seconds on top when the boss, and not the hero, lets a chandelier fall
	inline constexpr float FuseMore = 0.5f;             // the same for his barrels of oil
	inline constexpr int32 BudsInHall = 3;

	// Off: from the heart of the hall, X towards the gate. Reach: 5 or 6. For halls 1 and 2; hall 0 belongs to GloamLayouts.
	bool Holds(EGloamFoeKind Boss, int32 Hall, const FIntPoint& Off, int32 Reach);
	bool IsCore(const FIntPoint& Off, int32 Reach);     // the floor that every hall has
	FText Name(EGloamFoeKind Boss, int32 Hall);
	int32 HallOf(const FGloamFloorInfo& Info);          // 0 on floors that are none

	// The things of halls 1 and 2. False for hall 0: GloamSetPieces dresses that one itself.
	bool Dress(GloamSetPieces::FScene& Scene, EGloamFoeKind Boss, FGloamSetPlan& Out);

	// The state of the region holds in the hall as well: fills Layout.Ways after GloamFloorPlans::Shape has left it empty. Pure.
	void Lay(FGloamLayout& Layout, const FGloamFloorInfo& Info);
	// Empty when Lay kept its promises, else the first broken one. For the tests.
	FString CheckLaid(const FGloamLayout& Layout, const FGloamFloorInfo& Info);
	TArray<FIntPoint> Buds(const FGloamLayout& Layout, const FGloamFloorInfo& Info);       // In Bud: where they sit

	// How fast the clock between two marked places runs: 1 without a state, 0 while a valve holds its breath.
	float SpotPace(const AActor* Who);
}
