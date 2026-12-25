// A floor that is half explored, behind the hero in the hero's own file.
//
//     our head (mark, length, check sum) | what the engine writes for UGloamSave | the floor (GloamFloorCodec)
//
// Why not a file of its own: hero and floor must always be of the same moment. With two files a power cut between them would
// give things twice or not at all. So one write carries both, the _bak beside it holds an older pair, and every dated copy is
// a pair as well. The engine stops reading behind its own object, so a game that knows nothing of floors reads the hero as it
// always did, and a floor that is spoilt or too new can never keep a hero from loading.
#pragma once

#include "CoreMinimal.h"
#include "Rules/GloamFloorCodec.h"
#include "UObject/Class.h"

struct FGloamItem;
struct FGloamLens;

namespace GloamFloorSave
{
	// The number of the recipe that makes a floor out of its seed. Raise it with every change that makes the same seed give other
	// rooms, other furniture or other things to use. A floor of another number is not opened: the hero gets a new one of the same
	// depth and keeps what lay on the ground. The fingerprints catch a forgotten number, but only after the plan has been made.
	inline constexpr uint32 WorldNumber = 7;             // 2: round five, its shapes, levels and hatches. 3: doors, wings, rest rooms,
	                                                 // side delves, recipes of rooms with their pieces, great sights, animals and plants.
	                                                 // 4: the Salt Stair, the Rootwell, and all that stands in FGloamBelowFacts
	                                                 // 5: levels have the shapes of the plate, machines keep a way to what they shut off,
	                                                 // nothing left over in the room of a great sight
	                                                 // 6: round six, a rest room and places for the trades on every floor, powers, crossings, other finds
	                                                 // 7: with round six, clues of the past may lie in a wing, more than statues beside a shaft, plates of the Rootwell

	inline constexpr int32 MostTries = 2;            // so often a floor may be opened without being saved again; then it is given up

	// For the title page and the hero list.
	struct FGlance
	{
		bool bWaits = false;
		int32 Floor = 0;
		int32 Seen = 0;                          // of a hundred
		FText Words() const;                     // "Floor 23, half explored"; empty when none waits
	};
	FGlance Glance(const TArray<uint8>& File);                                 // the bytes of a hero's file
	FGlance GlanceAt(const FGuid& HeroId);                                     // reads the file; for menus, not for play

	// The floor out of a hero's file. Empty when there is none, or none this game can read.
	std::vector<uint8> Take(const TArray<uint8>& File, const FGuid& HeroId);
	// Puts a floor behind the hero, in place of one that is there. File is what GloamSaveLocal::Pack made. False: File is as it was.
	bool Attach(TArray<uint8>& File, const std::vector<uint8>& Floor);

	void Sign(GloamFloorCodec::FHead& Head, const FGuid& HeroId);
	bool IsOf(const GloamFloorCodec::FHead& Head, const FGuid& HeroId);

	// Items and lenses with all their fields by name, the way the hero's own things are written. Fields that a later round adds
	// need nothing here.
	void WriteItem(const FGloamItem& Item, TArray<uint8>& Out);
	bool ReadItem(const GloamFloorCodec::FRow& Row, const char* Key, FGloamItem& Out);     // repaired; false when it cannot be kept
	void WriteLens(const FGloamLens& Lens, TArray<uint8>& Out);
	bool ReadLens(const GloamFloorCodec::FRow& Row, const char* Key, FGloamLens& Out);

	// The word of an enum value. Looked up once for each enum, because a floor names hundreds.
	std::vector<std::string> WordsOf(const UEnum* Enum);
	template <typename TEnum>
	const char* Word(TEnum Value)
	{
		static const std::vector<std::string> All = WordsOf(StaticEnum<TEnum>());
		const size_t Index = static_cast<size_t>(Value);
		return Index < All.size() ? All[Index].c_str() : "";
	}
	template <typename TEnum>
	bool Value(const char* Text, TEnum& Out)
	{
		static const std::vector<std::string> All = WordsOf(StaticEnum<TEnum>());
		for (size_t Index = 0; Index < All.size() && *Text; ++Index)
		{
			if (All[Index] == Text) { Out = static_cast<TEnum>(Index); return true; }
		}
		return false;                            // a word of a later game: whoever asks leaves that thing out
	}
}
