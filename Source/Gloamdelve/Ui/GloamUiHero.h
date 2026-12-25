// What the console, the tests and the pages of a hero share: which text has too little room, and what a tour wants to see next.
// Private to Ui.
#pragma once

#include "GloamTypes.h"

class FGloamPainter;

namespace GloamUiHero
{
	// Every text of a table that is shown in a box of fixed size, measured against that box. One line for each that would be cut or
	// become too small to read from a couch; empty when all is well.
	TArray<FString> TooLong(const FGloamPainter& Painter, int32& OutMeasured);

	bool& CardsNext();                         // the next skills page opens with the two paths of its skill
}
