// Things brought home: one bag of parts for each hero, filled below, spent at the harbour and at Bram's bench.
// Everything here is a plain function on the save. World/GloamPartsBelow drops them, Ui/GloamPartsLine tells of them.
// Docs/DESIGN_V4.md 6.2.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

namespace GloamParts
{
	inline constexpr int32 Most = 999;              // of each, in the bag

	enum class EGroup : uint8 { None, Region, Foe, Boss };

	// Names and looks. None and unknown values give an empty text and no icon.
	FText Name(EGloamPart Part);
	FText Where(EGloamPart Part);                   // "Chests, secrets and broken things of ..."
	FName Icon(EGloamPart Part);                    // T_Icon_Part_<enum name>
	FName Mesh(EGloamPart Part);                    // SM_Part_<enum name>, may be missing
	FName StandIn(EGloamPart Part);                 // an older mesh that lies there until the part has its own
	FLinearColor Colour(EGloamPart Part);
	EGroup GroupOf(EGloamPart Part);

	// Who carries what.
	EGloamPart OfRegion(EGloamBiome Biome);
	EGloamPart OfFoe(EGloamFoeKind Kind);           // None for bosses
	EGloamPart OfBoss(EGloamFoeKind Kind);          // None for everyone else
	EGloamBiome BiomeOf(EGloamPart Part);           // the other way round; Count when it is not a region's part

	// The bag. Pay takes all or nothing.
	int32 Have(const FGloamHeroSave& Hero, EGloamPart Part);
	void Add(FGloamHeroSave& Hero, EGloamPart Part, int32 Count);
	bool CanPay(const FGloamHeroSave& Hero, const TMap<EGloamPart, int32>& Price);
	bool Pay(FGloamHeroSave& Hero, const TMap<EGloamPart, int32>& Price);
	int32 Kinds(const FGloamHeroSave& Hero, EGroup Group);       // how many different ones are in the bag
	void Repair(FGloamHeroSave& Hero);

	// What a floor gives. The region's part is counted out when the floor is made, so a floor never gives more than its share.
	inline constexpr float FromPlain = 0.06f;       // chance of a foe's part
	inline constexpr float FromElite = 0.50f;
	int32 RegionShare(int32 FloorSeed, int32 Floor, bool bBossFloor);   // 2 to 4 on a floor and more further down; see the .cpp for why
	int32 FromFoe(FRandomStream& Rng, bool bElite, bool bLeader, float Share);   // how many of its own part it leaves. Share: 2 on the Hunting Ground
}
