// Paired-skill crossroads. Two releases in the right order, within four
// seconds. The three clocks are independent. No state survives a floor change.
#pragma once
#include "GloamTypes.h"

namespace GloamLinks
{
	enum class EGift : uint8
	{
		Ward, Mend, Rally, Refill, Shock, Undertow, Bind, Chill,
		Expose, Weaken, Burst, Brand, Rescue, Harvest, Count
	};
	struct FLink
	{
		const TCHAR* Title;
		uint8 Start;
		uint8 End;
		EGift Gift;
	};
	constexpr int32 Count=3;
	constexpr float Window=4.f;
	constexpr float Rest=6.f;
	const FLink* Rule(EGloamHeroClass Class, int32 Index);
	FString Explain(EGloamHeroClass Class, const FLink& Rule);
	struct FSequence
	{
		double Began[Count]={-10.,-10.,-10.};
		double Ready[Count]={0.,0.,0.};
		uint8 Pending=0;
		void Released(EGloamHeroClass Class, uint8 Lit, EGloamSpell Spell, double Time);
		uint8 Take() { const uint8 Active=Pending; Pending=0; return Active; }
	};
}
