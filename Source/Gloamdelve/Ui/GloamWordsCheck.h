// Lays pages out on a GloamWords::FSheet instead of on the screen and says what is wrong with them: words that are cut off, that run over
// their box or off the screen, a highlight that cannot leave its box, a page without a way back. Not in the shipped game.
// The test Gloamdelve.Words.Pages does it with a made up hero without a floor; Gloam.Words.Check in play, with the hero and place one is in.
#pragma once

#include "GloamTypes.h"

class UGloamHero;
class UGloamHost;

namespace GloamWordsCheck
{
	struct FReport
	{
		TArray<FString> Wrong;               // has to be mended
		TArray<FString> Doubtful;            // to be looked at: tiny letters, lines that touch, boxes only the page itself can lead to
		int32 Pages = 0;                     // pictures that were laid out
		int32 Lines = 0;                     // lines of text on them
	};

	// Every tab of a page, with the highlight on up to MostFocus boxes of each.
	void Look(UGloamHost& Host, EGloamScreen Which, const FString& Who, int32 MostFocus, FReport& Out);

	// The trader's made up stock, as Gloam.UiTrader shows it. In GloamHeroScreens.cpp.
	void ShowStock(const UGloamHero& Who, int32 Seed);
	void HideStock();
}
