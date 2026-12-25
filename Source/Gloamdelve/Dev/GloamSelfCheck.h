// The game proves itself, also as players get it, where tours, console and log do not exist. Tools/check_release.py starts it.
// Nothing happens unless the game was started with -GloamCheck AND -userdir=<folder> AND that folder holds a file gloam_check.txt.
// All saves then live in that folder, so nobody's heroes are ever touched, and there is nothing in it that helps in play.
#pragma once

#include "CoreMinimal.h"

namespace GloamSelfCheck
{
	const TCHAR* const MarkFile = TEXT("gloam_check.txt");
	bool MayRun(const TCHAR* CommandLine, const FString& UserFolder);           // the three conditions
	void Begin();                                                               // from the first screen; does nothing for a player
}
