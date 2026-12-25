// What tides and omens do to a floor: shares for foes, boons for the hero, the dark that bites, and which boss waits next.
// The numbers of a tide come from GloamRules; this only puts them together. Private to package 5.
#pragma once

#include "GloamTypes.h"

class AGloamGameMode;
class AGloamWizard;
class UGloamHero;

namespace GloamOmens
{
	// What SpawnFoe multiplies into every foe, besides what the floor's event does.
	float FoeHealth(const FGloamFloorInfo& Info);
	float FoeDamage(const FGloamFloorInfo& Info);
	float FoeSpeed(const FGloamFloorInfo& Info);        // for package 4: walking pace
	float FoeBudget(const FGloamFloorInfo& Info);       // how many come
	float XpShare(const FGloamFloorInfo& Info);
	int32 MoreTraits(const FGloamFloorInfo& Info);      // on every elite
	int32 MoreItems(const FGloamFloorInfo& Info);       // from every elite
	float RoomLight(const FGloamFloorInfo& Info);       // 1 normally

	// The hero's side of an omen, as boons. They end with the floor by themselves.
	void AddBoons(UGloamHero& Hero, const FGloamFloorInfo& Info);

	// The same hero meets the same boss on the same floor every time, so that Old Tobit can know. Never the same twice running.
	// By the seed alone it is the order of a hero without a chart. From floor 36 on the roads decide the regions, so ask with the hero.
	EGloamFoeKind BossOf(int32 Floor, int32 HeroSeed);
	EGloamFoeKind BossOf(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road = EGloamRoad::None);      // Road: as if it were taken for this stretch
	int32 NextBossFloor(int32 Floor);                   // this one, when it is a boss floor

	// Each floor has its own favourites among the foes that live there: from a fifth to three times as many of a kind as usual.
	// So two floors of one biome do not feel like the same mixture again.
	float FoeTaste(int32 Seed, EGloamFoeKind Kind);

	// HungryDark: whoever stands still for three seconds in a fight or out of it is bitten.
	struct FHunger
	{
		FVector StoodAt = FVector::ZeroVector;
		float StoodFor = 0.f;
		void Tick(AGloamGameMode& Mode, AGloamWizard& Wizard, float DeltaTime);
	};
}
