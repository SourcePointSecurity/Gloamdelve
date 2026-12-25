// Round five: the floor menu. Every extra that takes a player's time (a side delve, a machine, a locked wing, later a trail, a
// riddle, a champion's post and so on) is asked for here and nowhere else, so that an ordinary floor never has more than three.
//
// A part of the game that is finished says so once with Open(its name). Until then its row costs no place and changes no floor.
// The share of a row is how often it should lie on an ordinary floor. What was due and found no place waits for the next one.
#pragma once

#include "CoreMinimal.h"

namespace GloamFloorMenu
{
	inline constexpr int32 MostExtras = 3;
	inline constexpr float PlainShare = 0.2f;           // one floor in five has nothing made on it, by the dice

	// Who goes first when more ask than there is room for. ROADMAP_2.md, part 4.
	enum class ERank : uint8 { Undertaking, Door, Trail, Riddle, Rule, Chain, World };

	struct FRow
	{
		FName Id;
		FText Name;                                     // for the plate and the list of the console
		float Share = 0.f;                              // 0: it is never rolled, somebody asks for it when it is due
		int32 FromFloor = 1;
		ERank Rank = ERank::World;
		int32 Round = 5;                                // that builds it
	};

	const TArray<FRow>& Rows();
	const FRow* Find(FName Id);

	void Open(FName Id);                                // the part behind this row is in the game
	void Shut(FName Id);                                // for the tests and a trial that is switched off
	bool IsOpen(FName Id);

	struct FMenu
	{
		TArray<FName> Extras;                           // in the order in which they were given their place
		TArray<FName> Waiting;                          // due, and no room: ask with them again on the next floor
		bool bPlain = false;                            // the dice kept this floor empty; what was due came all the same

		bool Has(FName Id) const { return Extras.Contains(Id); }
	};

	// Pure: the same floor, number and list always give the same menu. A floor with a boss has no extras; what is due waits.
	// Due: what has to come now (the step of an undertaking), and what waited. The dice of a row hang on its name and the number
	// of the floor only, so that a new row in a later round does not change what the old ones do.
	FMenu Deal(int32 Floor, int32 Seed, const TArray<FName>& Due);
}
