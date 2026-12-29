// The second calling: from level 30 a hero borrows three skills of another class. Docs/DESIGN_V4.md, part 3.
// Pure rules on the save. Whoever changes a hero calls them through UGloamHero::Change.
//
// What a pair does to the numbers of a borrowed skill (its cost, its damage, what it gives to the gauge) is put in by
// GloamRules::Tuned, which every cast, every tooltip and every sheet asks. NOBODY MULTIPLIES IT IN A SECOND TIME.
#pragma once

#include "GloamTypes.h"
#include "Containers/ArrayView.h"

namespace GloamCalling
{
	inline constexpr int32 FirstLevel = 30;
	inline constexpr int32 TopBorrowed = 15;             // points can take a borrowed skill this far
	inline constexpr int32 Places = 3;                   // X, Y and RB
	inline constexpr float GiveShare = 0.7f;             // of what a borrowed skill gives to the gauge of the hero

	struct FPair
	{
		EGloamHeroClass First = EGloamHeroClass::Count;
		EGloamHeroClass Second = EGloamHeroClass::Count;
		FText Name;                                      // "Lamplit Bell"
		FText Knot;                                      // the one rule that only this pair has, in words
		float Gauge = 1.f;                               // on the cost of the borrowed skills
		float Damage = 1.f;                              // and on their damage
	};

	// ---- The table
	const TArray<FPair>& Pairs();                                                  // every ordered pair of different classes
	const FPair& Pair(EGloamHeroClass First, EGloamHeroClass Second);              // an empty row, which changes nothing, when there is no such pair
	const FPair& Of(const FGloamHeroSave& Hero);                                   // the pair this hero is; the empty row without a second calling
	bool HasKnot(const FGloamHeroSave& Hero, EGloamHeroClass First, EGloamHeroClass Second);
	FName Icon(EGloamHeroClass First, EGloamHeroClass Second);                     // T_Icon_Calling_<First><Second>
	TConstArrayView<EGloamSpell> Lends(EGloamHeroClass Which);                     // the seven skills that class can lend: all but its basic attack
	bool IsGreat(EGloamSpell Spell);                                               // learned at level 11 or later: only one of the three may be

	// ---- What a hero may do
	bool MayChoose(const FGloamHeroSave& Hero);                                    // is at level 30 or above
	int32 Cost(const FGloamHeroSave& Hero);                                        // filings for a change; 0 for the first choice
	int32 PriceOf(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three);     // the same, but 0 when only the order changes
	int32 PointsBack(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three);  // spell points that such a change gives back
	FText WhyNot(const FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three);      // empty when Choose will do it
	// Three: the skills on X, Y and RB in this order. Takes the filings, gives back the points of skills that leave, sends their
	// lenses to the tray and keeps their paths in mind. False, with nothing changed, when WhyNot has something to say.
	bool Choose(FGloamHeroSave& Hero, EGloamHeroClass Which, const TArray<EGloamSpell>& Three);
	bool SetSecond(FGloamHeroSave& Hero, int32 Place, EGloamSpell Spell);          // one of the three to another button; they trade places. Always free

	// ---- Whose skill it is
	bool IsOwn(const FGloamHeroSave& Hero, EGloamSpell Spell);                     // of the first class, the basic attack too
	bool IsBorrowed(const FGloamHeroSave& Hero, EGloamSpell Spell);                // one of the three
	bool Knows(const FGloamHeroSave& Hero, EGloamSpell Spell);                     // either: points and lenses may go into it
	int32 TopRank(const FGloamHeroSave& Hero, EGloamSpell Spell);                  // 20 to 40, 15 for a borrowed one, 0 for a stranger
	// Cost, damage and gift of a borrowed skill; does nothing to all others. Only GloamRules::Tuned calls it.
	void Shape(const FGloamHeroSave& Hero, EGloamSpell Spell, FGloamSpellNumbers& Numbers, FGloamLensEffect& Effect);

	// ---- Points
	int32 SpellPointsFor(const FGloamHeroSave& Hero);                              // all that this hero was ever given: one a level, two from level 30 on
	int32 PayPoints(FGloamHeroSave& Hero);                                         // pays the second point of every level that still lacks it; returns how many

	void Repair(FGloamHeroSave& Hero);                                             // after the class and the level, before the ranks
}
