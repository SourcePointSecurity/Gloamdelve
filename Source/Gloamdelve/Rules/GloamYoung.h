// Animals to raise (6-F3): eight kinds from foes of the deep, brought home as an egg or a young one, named, and taken along.
// They grow twice, after 10 and after 30 floors beside the hero, and each time they learn something. Each has two of sixteen
// traits and one of twelve colours. Two grown ones of a kind have a young one with one trait from each; one time in ten one of
// the two is new. Nothing has to be fed by the clock, and no time passes but floors.
//
// Whoever is along is EGloamCompanion::Young; which one that is stands in the save, and so does everything it is.
// Pure: rules and tables. The body is in Foes/GloamYoungBody.cpp.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

namespace GloamYoung
{
	inline constexpr int32 HalfGrownAt = 10;                // floors beside the hero
	inline constexpr int32 GrownAt = 30;
	inline constexpr int32 EggFloors = 2;                   // any floors
	inline constexpr int32 BroodFloors = 3;
	inline constexpr int32 BroodRest = 10;
	inline constexpr float FindChance = 0.125f;             // of a floor without a boss: about one in two descents
	inline constexpr float NewTrait = 0.10f;
	inline constexpr float NewTraitLoved = 0.20f;           // when one of the parents trusts the hero fully

	// What a skill does. Six are round four's own; the others work with the numbers of their row.
	enum class EDo : uint8
	{
		Fetch, Herd, Howl, Shell, Lamp, Snip,
		Round,                                              // a ring around itself, or around its foe when it strikes from afar
		Rush,                                               // a run through everything on the way
		Mend,                                               // for the hero under half
		Cheer,                                              // a boon for the hero
		Lure,                                               // foes turn to it, and it takes half the harm meanwhile
		Bolts                                               // jumps to so many foes
	};
	struct FSkill
	{
		FText Name;
		FText Blurb;
		float Every = 12.f;
		EDo Do = EDo::Round;
		float Harm = 0.f;                                   // multiples of weapon damage, for each foe
		float Reach = 200.f;
		float Seconds = 0.f;                                // of the root, the weakness, the boon
		float Share = 0.f;                                  // how weak, how much is mended, how strong the boon
		float Speed = 0.f;                                  // of the boon: how much faster the hero walks
		int32 Count = 0;                                    // Bolts
		EGloamElement Element = EGloamElement::Force;
		bool bRoots = false;
		bool bWets = false;
		bool bStaggers = false;
	};

	struct FKind
	{
		FName Id;                                           // never rename: saved
		EGloamFoeKind Foe = EGloamFoeKind::KelpHound;       // whose shape and voice it has
		FText Name;                                         // "kelp hound"
		FText Story;
		FGloamBiomeMask Homes = 0;                                   // bits of EGloamBiome where one is found
		float Health = 0.9f;                                // grown; shares of the hero's
		float Blow = 0.35f;
		float Every = 0.9f;
		float Reach = 100.f;
		EGloamElement Element = EGloamElement::Force;
		bool bThrows = false;                               // strikes from afar
		float Run = 700.f;
		float BodyRadius = 28.f;                            // of its capsule, grown
		float BodyHalf = 38.f;                              // half its height, grown
		FSkill Skills[3];                                   // from the start, half grown, grown
	};
	struct FTrait
	{
		FName Id;
		FText Name;
		FText Does;
	};
	struct FColour
	{
		FName Id;
		FText Name;
		FLinearColor Tint;
		float Glow = 0.2f;
	};
	const TArray<FKind>& Kinds();
	const TArray<FTrait>& Traits();
	const TArray<FColour>& Colours();
	const TArray<FString>& NameList();                      // to choose from with the pad
	const FKind* Kind(FName Id);
	const FTrait* Trait(FName Id);
	const FColour* Colour(FName Id);
	bool GoTogether(FName TraitA, FName TraitB);            // one element is enough for one animal

	// ---- The kennel.
	int32 Places(int32 KennelStage);                        // 0, 4, 6, 8
	const FGloamYoungOne* Find(const FGloamHeroSave& Hero, int32 Id);
	FGloamYoungOne* Find(FGloamHeroSave& Hero, int32 Id);
	const FGloamYoungOne* Along(const FGloamHeroSave& Hero);                    // whom Young means now, null for nobody
	bool Has(const FGloamYoungOne& One, FName TraitId);
	int32 StageOf(const FGloamYoungOne& One);               // 0 egg, 1 young, 2 half grown, 3 grown
	float SizeOf(const FGloamYoungOne& One);                // 0.6, 0.8, 1
	int32 FloorsToNext(const FGloamYoungOne& One);          // 0: nothing more to come
	float TrustOf(const FGloamHeroSave& Hero, const FGloamYoungOne& One);
	FText StageName(int32 Stage);
	FText Describe(const FGloamYoungOne& One);              // "half-grown tide owl, moonwhite"

	// ---- What a floor has. The same floor number always has the same.
	bool FloorHasOne(int32 FloorSeed, int32 Floor, bool bBossFloor);
	FGloamYoungOne Roll(FRandomStream& Rng, EGloamBiome Biome, bool bEgg);      // without an Id
	FGloamYoungOne OfFloor(int32 FloorSeed, EGloamBiome Biome);
	int32 Take(FGloamHeroSave& Hero, const FGloamYoungOne& One, int32 KennelStage);   // its Id; 0 when there is no place
	bool Rename(FGloamHeroSave& Hero, int32 Id, const FString& Name);
	bool LetGo(FGloamHeroSave& Hero, int32 Id);             // for good. Never the one that is along or at work

	// ---- Along. The number changes who EGloamCompanion::Young is; then GloamCompanions::Come brings it.
	bool MayCome(const FGloamHeroSave& Hero, int32 Id);
	bool Choose(FGloamHeroSave& Hero, int32 Id);
	struct FGrown
	{
		int32 Id = 0;
		int32 Stage = 1;                                    // that it has reached now
	};
	void FloorDone(FGloamHeroSave& Hero, TArray<FGrown>& OutGrown);

	// ---- Young of their own. What comes is rolled and saved when it is begun.
	bool MayPair(const FGloamHeroSave& Hero, int32 A, int32 B, int32 KennelStage, FText* OutWhy = nullptr);
	int32 Pair(FGloamHeroSave& Hero, int32 A, int32 B, int32 KennelStage);      // Id of the egg, 0 when it cannot be
	FGloamYoungOne Child(FRandomStream& Rng, const FGloamYoungOne& A, const FGloamYoungOne& B, float NewShare);

	// ---- In a fight. Traits and growth as factors on the kind's numbers.
	struct FPower
	{
		float Health = 0.9f;
		float Blow = 0.35f;
		float Every = 0.9f;
		float Harm = 1.f;                                   // of the harm that finds it
		EGloamElement Element = EGloamElement::Force;
	};
	FPower Power(const FGloamYoungOne& One);
	void Repair(FGloamHeroSave& Hero);
}
