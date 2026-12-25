// They notice things (6-F5): now and then one short line about the room, a habit of the hero, a scar, an answer he gave. Thirty for
// each of them. At most one in 90 seconds, never in a fight, and none a second time before all the others that had their moment
// were said.
//
// A subject is a name. A place and a scar last; what was done is fresh for a while and then nobody mentions it any more. Other parts
// report with UGloamCompanyKeeper::Notice. Pure; the keeper asks for a line and shows it.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"

namespace GloamNotice
{
	inline constexpr float Gap = 90.f;                      // seconds between two of them
	inline constexpr float FreshFor = 75.f;                 // seconds after something was done
	inline constexpr float SettleFor = 6.f;                 // after a fight
	inline constexpr float LookFor = 2.f;                   // seconds in a room before anybody has seen it

	const TArray<FName>& Subjects();                        // the thirty of before, then MoreSubjects
	const TArray<FName>& MoreSubjects();                    // each habit and scar, rooms, floors, answers: GloamNoticeMore.cpp, which a script writes
	const TArray<FText>& MoreLines(int32 Voice);            // 0 to 4 for the five, 5 for the raised animals
	const TArray<FText>& Lines(EGloamCompanion Who);        // as many, in the same order
	int32 FirstAlways();                                    // the nine that fit everywhere
	inline constexpr int32 Always = 9;
	FName OfPlace(EGloamBiome Biome);                       // None at the Mooring
	FName OfRoom(FName Middle);                             // of a room by the middle of its recipe. None: nothing to say about it
	FName OfHabit(FName Habit);
	FName OfScar(FName Scar);
	TArray<FName> OfFloor(const FGloamFloorInfo& Info);     // weather, omens, boss, journey: as it is now
	// What an answer was, from what it cost and brought. See GloamNoticeTalk.h for the answers of stories.
	struct FSaid
	{
		int32 Filings = 0;
		int32 Tonics = 0;
		int32 Health = 0;
		bool bFight = false;
		bool bTrade = false;                                // it needed a trade
		bool bGains = false;                                // things for the hero
		bool bKind = false;                                 // good for somebody else
		bool bLater = false;                                // something may come of it
	};
	FName OfAnswer(const FSaid& Said);

	// What can be talked about now, on this floor. Not saved: a new floor starts empty.
	struct FNow
	{
		TMap<FName, float> Fresh;                           // subject and seconds left. Below zero: lasts
		void Add(FName Subject, bool bLasts = false);
		void Step(float Seconds);
		// The room and the floor as they are now: lasts until the next call that does not name it any more.
		void Hold(const TArray<FName>& What);
		TArray<FName> Held;
	};
	// The line they say now, INDEX_NONE for none. Writes down that it was said. Place and deeds go before what fits everywhere.
	int32 Pick(FGloamHeroSave& Hero, EGloamCompanion Who, const FNow& Now, FRandomStream& Rng);
	void Repair(FGloamHeroSave& Hero);
}
