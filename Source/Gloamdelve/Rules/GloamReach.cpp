#include "Rules/GloamReach.h"

namespace GloamReach
{
	TConstArrayView<FCrew> Crews()
	{
		static const FCrew Data[] = {
#include "Rules/GloamReachCrews.inl"
		};
		static_assert(UE_ARRAY_COUNT(Data) == Total);
		return MakeArrayView(Data);
	}
	TConstArrayView<FTechnique> Techniques()
	{
		static const FTechnique Data[] = {
#include "Rules/GloamReachTechniques.inl"
		};
		static_assert(UE_ARRAY_COUNT(Data) == Total * Width);
		return MakeArrayView(Data);
	}
	const FCrew& Crew(EGloamHeroClass Hero)
	{
		check(Is(Hero));
		const FCrew& Result = Crews()[Index(Hero)];
		check(Result.Hero == Hero);
		return Result;
	}
	const FTechnique& Technique(EGloamSpell Spell)
	{
		check(Is(Spell));
		const FTechnique& Result = Techniques()[Index(Spell)];
		check(Result.Spell == Spell);
		return Result;
	}
	void Promote(EGloamSpell Spell, int32 Rank, FGloamSpellNumbers& N)
	{
		if (Rank < 5 || !Is(Spell)) { return; }
		const int32 Slot = Seat(Spell);
		if (Slot == 0) { N.Mana *= 1.25f; }
		else if (Slot == 4) { N.Seconds *= 1.25f; }
		else if (N.Count > 0) { ++N.Count; }
		else if (N.Radius > 0.f) { N.Radius *= 1.25f; }
		else { N.Range *= 1.25f; }
		if (Rank >= 10 && (Slot == 1 || Slot == 2 || Slot == 5))
		{
			N.Mana *= .75f;
			N.Damage *= 1.12f;
		}
	}
}
