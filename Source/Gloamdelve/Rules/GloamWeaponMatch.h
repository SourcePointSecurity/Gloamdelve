#pragma once

#include "Rules/GloamArmoury.h"

// An attack carries its weapon to impact. Later equipment changes must
// neither turn a dart into a blade nor confer a bonus on a skill.
namespace GloamWeaponMatch
{
	inline EGloamHurt Profile(FName Base)
	{
		const auto* Kind = GloamArmoury::Kind(Base);
		return Kind ? Kind->Hurt : EGloamHurt::Count;
	}

	inline const TCHAR* Name(EGloamHurt Hurt)
	{
		switch (Hurt)
		{
		case EGloamHurt::Edge:   return TEXT("Edge");
		case EGloamHurt::Weight: return TEXT("Weight");
		case EGloamHurt::Point:  return TEXT("Point");
		default:                 return TEXT("");
		}
	}

	inline const TCHAR* Name(EGloamHide Hide)
	{
		switch (Hide)
		{
		case EGloamHide::Soft:    return TEXT("Soft");
		case EGloamHide::Hard:    return TEXT("Hard");
		case EGloamHide::Wrapped: return TEXT("Wrapped");
		default:                  return TEXT("");
		}
	}

	inline FString Guide(EGloamHurt Hurt)
	{
		if (Hurt == EGloamHurt::Count) { return {}; }
		EGloamHide Strong = EGloamHide::None, Weak = EGloamHide::None;
		int32 Best = 0, Worst = 0;
		for (EGloamHide Hide : { EGloamHide::Hard, EGloamHide::Soft, EGloamHide::Wrapped })
		{
			const int32 Bonus = FMath::RoundToInt(100.f * (GloamArmoury::HurtFactor(Hurt, Hide) - 1.f));
			if (Bonus > Best) { Best = Bonus; Strong = Hide; }
			if (Bonus < Worst) { Worst = Bonus; Weak = Hide; }
		}
		return FString::Printf(TEXT("%s    %s %+d%%    %s %+d%%"), Name(Hurt), Name(Strong), Best, Name(Weak), Worst);
	}

	// bStatus is false on tick damage. Gear echoes, secondary explosions,
	// unrelated skills and speculative damage attribution are neutral.
	inline float Scale(const FGloamHit& Hit, bool bBasic, bool bKnown, int32 Depth, EGloamHide Hide)
	{
		return Hit.BasicHurt != EGloamHurt::Count && Hit.bStatus && bBasic && bKnown && Depth == 0
			? GloamArmoury::HurtFactor(Hit.BasicHurt, Hide) : 1.f;
	}
}
