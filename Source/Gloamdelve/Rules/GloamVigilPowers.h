#pragma once
#include "GloamRules.h"

namespace GloamVigilPowers
{
	void Add(TArray<GloamRulesInner::FPowerRow>& Rows);
	EGloamSpell Skill(EGloamPower Power);
	EGloamPower PowerFor(EGloamSpell Skill);
	void Shape(const FGloamHeroSave& Hero, EGloamSpell Which, FGloamSpellNumbers& Numbers);
}
