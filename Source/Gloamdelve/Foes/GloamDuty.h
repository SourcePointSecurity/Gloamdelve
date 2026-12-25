// What one of the people of the three powers is busy with. Set by World/GloamPowers and Foes/GloamHunters only; never saved.
#pragma once

#include "CoreMinimal.h"

enum class EGloamDuty : uint8
{
	None,               // after the hero, as every foe
	War,                // fights the other power
	Peace,              // lets the hero pass
	Helper,             // on the hero's side for a while
	Angry,              // was in a war until the hero struck him; goes back to it when he is left alone
	Hunter              // was sent after the hero
};

namespace GloamDuty
{
	// The hero is none of their business: they do him no harm, show him no marks and take no attack token.
	constexpr bool IsOwn(EGloamDuty Duty) { return Duty == EGloamDuty::War || Duty == EGloamDuty::Peace || Duty == EGloamDuty::Helper; }
}
