// A room of one's own: a cabin with three working places, ten things that can stand there, and the wall for the trophies.
// Round six, G4. Whatever stands in a working place gives one choice at the start of a descent and never a bonus that stays.
// The things are rows (Tables/home_things.txt). World: World/GloamOwnRoom, and World/GloamHomeBelow, which lets the choices come true.
#pragma once

#include "GloamTypes.h"

namespace GloamCabin
{
	inline constexpr int32 Places = 3;
	inline constexpr int32 TrophyCount = 96;
	inline constexpr int32 RackSize = 8;               // two rows of four, newest first in the room
	inline constexpr int32 FirstThings = 3;             // come with the cabin, and the cabin comes with the first boss
	inline constexpr float Bite = 0.12f;                // Whetstone
	inline constexpr float Deeper = 0.75f;              // Hourglass: of the distance at which foes wake
	inline constexpr float WardShare = 1.f / 3.f;       // Medicine shelf
	inline constexpr int32 DoubledFinds = 6;            // Tackle box

	struct FAnswer
	{
		FName Id;
		FText Words;
	};
	struct FThing
	{
		FName Id;                                       // never rename: saved
		FText Name;
		FName Mesh;
		FName StandIn;                                  // of round four, until the mesh is made
		FText Asks;
		TArray<FAnswer> Answers;
	};
	const TArray<FThing>& Things();                     // GloamHomeRows.cpp
	const FThing* Find(FName Id);

	bool HasCabin(const FGloamHeroSave& Hero);
	TArray<FName> OrderOf(int32 HeroSeed);              // the order in which the ten turn up for this hero
	int32 NextAt(const FGloamHeroSave& Hero);           // trophies on the wall that bring the next thing; 0: he has all
	bool Grow(FGloamHeroSave& Hero);                    // gives what is due by the bosses and the trophies. True: something came

	bool Stand(FGloamHeroSave& Hero, FName Thing, int32 Place);     // Place 0 to 2; whatever stood there goes against the wall
	bool PutAway(FGloamHeroSave& Hero, FName Thing);
	bool Stands(const FGloamHeroSave& Hero, FName Thing);

	// ---- Trophies. In place of the least of the items a boss leaves.
	FName TrophyOf(EGloamFoeKind Boss);                 // the boss by name; None for anybody else
	FText TrophyName(FName Trophy);
	bool MayTake(const FGloamHeroSave& Hero, FName Trophy);
	bool Hang(FGloamHeroSave& Hero, FName Trophy);

	// ---- Choices. They hold for the descent that comes next, and are made at the harbour. A new descent begins with none.
	bool MayPick(const FGloamHeroSave& Hero, FName Thing);          // it stands there, and nothing of it has come true yet
	bool Pick(FGloamHeroSave& Hero, FName Thing, FName Answer);     // None takes it back
	FName Picked(const FGloamHeroSave& Hero, FName Thing);          // and still to come; None
	int32 Unpicked(const FGloamHeroSave& Hero);         // things that wait for a choice, for the mark on the door
	bool Spend(FGloamHeroSave& Hero, FName Thing);      // it has come true
	FText AnswerText(const FGloamHeroSave& Hero, const FThing& Thing, const FAnswer& Answer);     // with what the dice of this descent say

	int32 FloorOf(FName Answer);                        // One to Four: the step inside the descent. 0: it names none
	FName RoomFor(const FGloamHeroSave& Hero, FName Answer);        // Map table: name of an EGloamRoomSet
	FText RoomName(FName Room);
	const TArray<FName>& Rooms();                       // that may be drawn
	EGloamPart Doubles(const FGloamHeroSave& Hero, EGloamPart Found);           // Tackle box: Found when this find counts twice, else None
	void NoteDouble(FGloamHeroSave& Hero);
	FGloamAffix BiteLine(const FGloamHeroSave& Hero);   // Whetstone, first floor. Value 0: none
	void EndDescent(FGloamHeroSave& Hero);              // after GloamHome::EndDescent: the strongbox pays, choices are over
}
