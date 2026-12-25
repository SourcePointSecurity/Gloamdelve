// The raised animal that is along (6-F3): its row among the companions, its words, and which one it is. EGloamCompanion::Young
// means whichever stands in FGloamCompany::YoungAlong; the five have fixed rows, this one's is written anew from the save.
// The body itself is AGloamCompanion like the others; its shapes, blows and skills are in Foes/GloamYoungBody.cpp.
#pragma once

#include "Foes/GloamCompanion.h"

namespace GloamYoungBody
{
	// Before somebody asks for the row: when it is chosen, has grown or was given another name. False when nobody has been chosen;
	// then the row is that of a hound nobody has named, never an empty one.
	bool Refresh(const FGloamHeroSave& Hero);
	bool Refresh(const UObject* WorldContext);
	const FGloamYoungOne& Along();                          // as of the last Refresh
	const FGloamCompanionRow& Row();
	float HalfHeight();                                     // of the capsule of whoever is along
	int32 SkillsOpen(const FGloamHeroSave& Hero);           // by growing: 1 to 3

	int32 LineCount(EGloamCompanionTalk When);
	FText Line(EGloamCompanionTalk When, int32 Pick);
}
