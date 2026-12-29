#pragma once
#include "GloamRules.h"

namespace GloamCrests
{
	// Two new ranks every ten levels, from 60 through 150. Keep rank 20 as the cap for old path-specific growth.
	inline int32 Limit(int32 Level) { return GloamConst::MaxRank + FMath::Clamp((Level / 10) - 5,0,10) * 2; }
	inline bool Open(const FGloamHeroSave& Hero, EGloamSpell Spell)
	{
		return Spell > EGloamSpell::None && Spell < EGloamSpell::Count && Hero.SpellRanks.FindRef(Spell) >= 20 &&
			GloamRules::Spell(Spell).HeroClass == Hero.HeroClass;
	}
	inline bool Cycle(FGloamHeroSave& Hero, EGloamSpell Spell)
	{
		if (!Open(Hero,Spell)) { return false; }
		int32& Choice = Hero.Crests.FindOrAdd(Spell);
		Choice = Choice >= 1 && Choice < 3 ? Choice + 1 : 1;
		return true;
	}
	inline FString Description(const FGloamHeroSave& Hero, EGloamSpell Spell)
	{
		if (!Open(Hero,Spell)) { return TEXT("Choose a crest at 20 learned ranks"); }
		switch (Hero.Crests.FindRef(Spell))
		{
		case 1: return TEXT("Surge   +16% power or faster recovery for utility");
		case 2: return TEXT("Reach   +18% reach and radius, 6% faster recovery");
		case 3: return TEXT("Flow   20% better gauge use, 8% faster recovery");
		default: return TEXT("Choose a crest");
		}
	}
	inline void Apply(const FGloamHeroSave& Hero, EGloamSpell Spell, FGloamSpellNumbers& N)
	{
		if (Hero.Crests.IsEmpty() || !Open(Hero,Spell)) { return; }
		switch (Hero.Crests.FindRef(Spell))
		{
		case 1:
			if (N.Damage > 0.f) { N.Damage *= 1.16f; }
			else { N.Cooldown *= .86f; }
			break;
		case 2:
			N.Range *= 1.18f;
			N.Radius *= 1.18f;
			N.Cooldown *= .94f;
			break;
		case 3:
			N.Mana *= N.Mana > 0.f ? .8f : 1.2f;
			N.Cooldown *= .92f;
			break;
		}
	}
}
