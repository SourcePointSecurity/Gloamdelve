// The hints of the first half hour in the running game: looks for the moment, notices that the thing was done, and draws one line above
// the prompt. The rules are in Rules/GloamLessons.h. Heroes that are not kept (tours, the daily floor, the practice raft) get none.
// Console: Gloam.Lessons forget|on|off|show <name>|report
#pragma once

#include "CoreMinimal.h"

class AGloamGameMode;
class FGloamGui;
class UObject;

namespace GloamTeach
{
	void Tick(AGloamGameMode& Mode, float DeltaTime);       // by the game mode while a floor or the harbor is played
	void Draw(FGloamGui& G, const UObject* WorldContext);   // by the display
	bool IsTelling(const UObject* WorldContext);            // a hint is on the screen or about to be: others keep back what can wait
	// The first hero of a new player has walked this floor and never seen the harbor: the hatch leads there first.
	bool GoesHomeFirst(const AGloamGameMode& Mode);
}
