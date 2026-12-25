// The game as players get it writes no log. This small page beside the saves says when it was started, on what computer, what went
// wrong with a save, and whether it ended by itself. Nothing is ever sent anywhere.
#pragma once

#include "CoreMinimal.h"

namespace GloamLastRun
{
	enum class EEnd : uint8 { Never, Well, Cut };   // no page from before; it ended by itself; it did not

	EEnd Judge(const FString& Page);                // what a page says of its run
	void Begin();                                   // once, when the game starts. The page of a run that was cut off stays as LastRun_cut.txt
	EEnd Before();                                  // how the run before this one ended; for one question only: the second time it says Never
	void Note(const FString& Line);                 // one line with the time; from any thread
	void End();                                     // the game closes as it should

	bool IsTrial();                                 // started by a tour, a test or the check of a release: nobody plays
}
