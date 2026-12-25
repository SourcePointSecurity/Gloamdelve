// What a floor number holds, told from the tables before anything is built: shape, event, omens, the commonest foe, room pieces.
// The floor itself is made by the same functions (AGloamGameMode::MakeFloor and GloamRoads call them), so a forecast is true.
//
// For the book against repeats (5-A2), the chart (8-A6), hatch plates (5-C1) and the variety meter. Reading one number costs about
// two microseconds. Pure: no world, no actors.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamSeen.h"
#include "Templates/Function.h"

struct FGloamLayout;
enum class EGloamRoomSet : uint8;

namespace GloamForecast
{
	// What is known of a floor besides its number.
	struct FAsk
	{
		int32 Floor = 1;
		EGloamBiome Biome = EGloamBiome::DrownedHalls;
		EGloamRoad Road = EGloamRoad::None;
		int32 Tide = 0;
		int32 RoadOmens = 0;                            // that the road brings besides those of the tide
		EGloamEvent Wanted = EGloamEvent::None;         // an errand waits for this one
	};
	// For the hero as he stands. Road: the one it lies on, chosen or only offered.
	FAsk Of(const FGloamHeroSave& Hero, int32 Floor, EGloamRoad Road, EGloamEvent Wanted = EGloamEvent::None);

	inline constexpr float EventChance = 0.65f;
	inline constexpr int32 NewEventsFrom = 6;           // floor of the first event of version three

	EGloamFloorStyle StyleOf(int32 Seed, int32 Floor);
	// With a layout: what really comes, because some events ask for a place. Without: what the tables say; the two differ on very few floors.
	EGloamEvent EventOf(int32 Seed, const FAsk& Ask, const FGloamLayout* Layout = nullptr);
	void AddRoadOmens(int32 Seed, int32 Wanted, TArray<EGloamOmen>& InOutOmens);
	TArray<EGloamOmen> OmensOf(int32 Seed, const FAsk& Ask);
	// The bounty. May: one bit for each EGloamBounty this floor has enough of (foes, elites, chests); before it is built nobody knows, so all.
	EGloamBounty BountyOf(int32 Seed, const FAsk& Ask, uint32 May = ~0u);
	EGloamFoeKind LeaderOf(int32 Seed, int32 Floor, EGloamBiome Biome);        // the one with the greatest share. Count on boss floors
	// Pieces of version three and later that keep away from this floor, three fifths of those that live in the region: one bit for each EGloamRoomSet, and bit 0:
	// they do not come at all. For GloamLayouts::Make.
	uint64 AsideOf(int32 Seed, EGloamBiome Biome);

	// Lists of later rounds put themselves in here once, at the start of the program: conditions, pasts, side delves. The list may
	// name a place, see GloamSeen::FFact. None as an answer: nothing of that kind on this floor.
	using FTable = TFunction<GloamSeen::FFact(int32 /*Seed*/, const FAsk&)>;
	void AddTable(FName Key, FTable Table);
	void RemoveTable(FName Key);

	void Read(int32 Seed, const FAsk& Ask, GloamSeen::FFacts& Out);
	// What really stands there, for the book: called once the floor is ready.
	void ReadMade(const FGloamFloorInfo& Info, const FGloamLayout& Layout, const FAsk& Ask, EGloamBounty Bounty, GloamSeen::FFacts& Out);

	// Names of the lists. Never rename: saved.
	inline const FName Shape(TEXT("Shape"));
	inline const FName Event(TEXT("Event"));
	inline const FName Omen(TEXT("Omen"));
	inline const FName Leader(TEXT("Leader"));
	inline const FName Room(TEXT("Room"));
	inline const FName Bounty(TEXT("Bounty"));

	// The shapes of a plain floor as rows of the list Shape: one, or two that share it (r5-shapes).
	void AddShapes(int32 Seed, EGloamFloorStyle Style, int32 Floor, EGloamBiome Biome, GloamSeen::FFacts& Out);

	// Rows by name. Asked for thousands of times, so the names are made once.
	FName ShapeRow(int32 Seed, EGloamFloorStyle Style, EGloamBiome Biome);
	FName EventRow(EGloamEvent Which);
	FName OmenRow(EGloamOmen Which);
	FName BountyRow(EGloamBounty Which);
	FName FoeRow(EGloamFoeKind Which);
	FName RoomRow(EGloamRoomSet Which);
	FName BiomeRow(EGloamBiome Which);
}
