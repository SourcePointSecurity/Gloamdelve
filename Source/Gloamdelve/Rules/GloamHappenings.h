// What has happened at home while the hero was below: one thing after each boss. Round six, G3.
// Forty-two rows (Tables/home_happenings.txt). Which can happen goes by who lives in the house; what was told is not told again
// for at least fifteen returns. About two in three ask for an answer, and each answer says what it costs and whom it pleases.
#pragma once

#include "GloamTypes.h"

namespace GloamHappenings
{
	inline constexpr int32 Apart = 15;                  // returns before one may come again
	inline constexpr int32 LetItBe = 9;                 // the third answer to every choice: nothing is paid and nothing comes of it, so nobody is ever stuck

	enum class EDoes : uint8 { Filings, Part, FoePart, Lens, Tonic, Like, Hurt, LikeAll, HurtAll };
	struct FDoes
	{
		EDoes What = EDoes::Filings;
		int32 Count = 0;                                // filings: hundredths of what a floor pays
		FName Who;
	};
	struct FAnswer
	{
		FText Words;
		TArray<FDoes> Does;
	};
	struct FRow
	{
		FName Id;                                       // never rename: saved
		TArray<FName> Who;                              // all of them have to live here
		int32 From = 1;                                 // bosses fallen
		FText Story;
		TArray<FAnswer> Answers;                        // one: it is told, and that is what one says to it. Two: a choice
	};
	const TArray<FRow>& Rows();                         // GloamHomeRows.cpp
	const FRow* Find(FName Id);

	bool MayHappen(const FGloamHeroSave& Hero, const FRow& Row);
	bool Deal(FGloamHeroSave& Hero);                    // after GloamHome::EndDescent. False: one still waits for its answer, or nothing can happen
	const FRow* Now(const FGloamHeroSave& Hero);        // the one that waits
	FText WhatItDoes(const FGloamHeroSave& Hero, const FAnswer& Answer);       // "-60 filings. Dov will like it"
	bool CanAnswer(const FGloamHeroSave& Hero, int32 Which);        // the hero has what it costs
	bool Answer(FGloamHeroSave& Hero, int32 Which);
	EGloamPart PartFor(const FGloamHeroSave& Hero, bool bOfFoe);    // which material is meant; dice from the descent
}
