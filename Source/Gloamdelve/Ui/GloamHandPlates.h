// The two hands of a hero with a second calling, as plates on the display: the hand that is up on X, Y and RB, the other one at half
// size above it, and the 0.12 seconds in which they change places. Also the word that Orla has for a hero of level 30.
// Private to Ui; UGloamHud keeps one of each.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

class AGloamWizard;
class UGloamHero;

struct FGloamHandTurn
{
	static constexpr float TurnTime = 0.12f;
	static constexpr float Large = 72.f;                       // a plate of the hand that is up
	static constexpr float Small = 36.f;                       // one of the other hand
	static constexpr int32 Places = 3;                         // X, Y and RB

	void Step(float DeltaTime, const UGloamHero& Hero, const AGloamWizard& Wizard);
	void Set(bool bSecondUp, bool bAtOnce);                    // Step does this; tests and the console too

	bool IsSecondShown() const { return bUp == (Age * 2.f >= TurnTime); }     // which hand the plates show: it changes when they stand on edge
	float Open() const;                                        // 0 on edge, 1 flat

	EGloamSpell Front(const UGloamHero& Hero, int32 Place) const;
	EGloamSpell Behind(const UGloamHero& Hero, int32 Place) const;
	FLinearColor Rim(const UGloamHero& Hero, bool bOfFront) const;     // the colour of the class whose hand it is

	// The hidden hand. Middle is the middle of the row.
	void DrawBehind(FGloamGui& G, const UGloamHero& Hero, const AGloamWizard& Wizard, const FVector2f& Middle) const;

	bool bUp = false;                                          // the second hand is up
	float Age = 10.f;                                          // since it turned
	float Grown[Places] = {};                                  // 1: this hidden skill waits for "again" and is shown large
	uint32 Demo = 0;                                           // console: these places wait, whatever the caster says
	FGuid HeroId;
};

namespace GloamHandPlates
{
	// The path of a skill in the corner of its plate, or a small fork when one can be chosen.
	void PathMark(FGloamGui& G, const UGloamHero& Hero, EGloamSpell Spell, const FSlateRect& Plate);
}

// Orla Quill tells a hero of level 30 about the second calling: once in play when nothing is going on, and once on every visit home.
struct FGloamCallingWord
{
	static constexpr float Quiet = 6.f;                        // seconds without a fight, or after coming home

	// True in the one moment at which it has to be said.
	bool Step(float DeltaTime, const FGloamHeroSave& Hero, bool bAtHome, bool bBusy);
	static FText Words(const FGloamHeroSave& Hero, bool bAtHome);

private:
	FGuid HeroId;
	float Wait = 0.f;
	bool bWasHome = false;
	bool bSaidOut = false;
	bool bSaidHome = false;
};
