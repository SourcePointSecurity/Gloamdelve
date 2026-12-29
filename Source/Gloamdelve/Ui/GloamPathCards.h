// The two paths of a skill as cards: what each one changes, and its numbers beside the skill without a path.
// The skills page shows them; the display in play takes the icon and the fork from here. Private to Ui.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

class AGloamGameMode;
class AGloamWizard;
class UGloamHero;
struct FGloamPathInfo;

namespace GloamPathCards
{
	// One line of worth: what a path is worth against the skill without one, both at the same rank.
	struct FWorth
	{
		FString Name;                  // who stands there: "Eight all round you"
		float Share = 0.f;             // 0.25: a quarter more. -0.1: a tenth less
		FString Detail;               // explicit condition when a percent alone would be misleading
		FString Words() const;
	};
	TArray<FWorth> Worth(EGloamSpell Spell, int32 Path, int32 Rank);       // empty for a skill that does no harm
	FString ShareWords(float Share);                                       // "+25%", "the same"

	FName Icon(const FGloamPathInfo& Path);                                // T_Icon_Path_<id>
	// The icon, or until there is one the picture of the skill with the number of the path.
	void Picture(FGloamGui& G, const FGloamPathInfo& Path, const FSlateRect& R, float A = 1.f);
	void Fork(FGloamPainter& G, const FVector2f& Middle, float Size, const FLinearColor& Tone);    // a path can be chosen here

	bool AtBench(const AGloamWizard* Wizard);                              // a Tinker's Bench is within reach
	// Changing is free at the fire of the Mooring, all over it, and at every bench. The first choice is free anywhere.
	bool MayChange(const AGloamGameMode* Mode, const AGloamWizard* Wizard, EGloamScreen From);

	// Both cards. Their boxes have the ids FirstId + 1 and FirstId + 2.
	void Draw(FGloamGui& G, const UGloamHero& Who, EGloamSpell Spell, const FSlateRect& R, int32 FirstId, bool bMayChange);

	// Places of the texts on a card, for the page and for the test that nothing is ever cut.
	inline constexpr float CardWide = 488.f;
	inline constexpr float TextWide = CardWide - 48.f;
	inline constexpr float BlurbHigh = 150.f;
	inline constexpr float BlurbSize = 20.f;
}
