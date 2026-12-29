// Rules shared by combat, the skill inspector and automation.
#pragma once
#include "GloamTypes.h"

namespace GloamElements
{
	enum class EEffect : uint8 { Impact, Slow, Bind, Stun, Scatter, Draw, Expose, Weaken, Poison, Burn, Surge, WetShock };
	struct FCombo
	{
		EGloamElement A, B;
		const TCHAR* Name;
		EEffect Effect;
		float Extra;
		float Duration;
	};
	constexpr float Window=3.25f;
	constexpr float Recovery=.85f;
	TConstArrayView<FCombo> All();
	const FCombo* Find(EGloamElement A, EGloamElement B);
	FString Trait(EGloamElement Element);
	FString ComboHint(EGloamElement First, EGloamElement Next);
	const TCHAR* EffectText(EEffect Kind);
	EGloamMote Primary(EGloamElement Element);
	EGloamMote Secondary(EGloamElement Element);

	// Each creature has one primer. A pulse has to actually deal damage before
	// it can consume a primer. Damage over time and secondary splashes never prime.
	struct FPrimer
	{
		EGloamElement Last=EGloamElement::Count;
		double Left=0.;
		double Wait=0.;
		void Step(float Dt);
		const FCombo* Preview(EGloamElement Incoming) const;
		void Commit(EGloamElement Incoming,bool Triggered);
	};
	// A stronger dose replaces the initial rate. Subsequent equal hits build up
	// to three layers. Frame hitches must leave the total damage unchanged.
	struct FDose
	{
		float Damage=0.f;
		double Left=0.;
		double UntilTick=0.;
		int32 Layers=0;
		bool Add(float Raw);
		float Step(float Dt);
	};
}
