#pragma once

#include "GloamTypes.h"

namespace GloamRules
{
	// A nonzero Damage field can mean ward health or the strength of the next
	// attack. Only an actual damaging skill can be offered as an elemental hit.
	bool DealsHarm(EGloamSpell Skill);

	// A fitted element takes precedence over milestone and combo changes.
	EGloamElement HitElement(EGloamSpell Skill, int32 Rank, EGloamElement Lens, bool bThird = false);
}
