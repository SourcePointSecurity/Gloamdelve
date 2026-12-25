// The eight pages of round four. Each page lives in its own two files, Ui/Gloam<Screen>Page.h and .cpp, as a plain C++ class
// UGloam<Screen>Page : public FGloamPage (Ui/GloamWidgets.h; no UCLASS, no .generated.h). It draws itself in Draw(FGloamGui&),
// marks what can be chosen with G.Hot or G.Button, and never makes or destroys a widget.
//
// The .cpp of each page ends with its line from the list below:
//     TSharedPtr<FGloamPage> MakeGloamChartPage() { return MakeShared<UGloamChartPage>(); }
// MakeGloamPage (GloamWidgets.cpp) asks MakeGloamPage4, so nobody has to touch the host for a new page.
//
// FGloamPage is this page class. The saved page of the field book is called FGloamFieldPage (Rules/GloamFieldBook.h).
#pragma once

#include "GloamTypes.h"
#include "Templates/SharedPointer.h"

class FGloamPage;

TSharedPtr<FGloamPage> MakeGloamCallingPage();      // ui-hero
TSharedPtr<FGloamPage> MakeGloamChartPage();        // chart
TSharedPtr<FGloamPage> MakeGloamHarbourPage();      // harbour
TSharedPtr<FGloamPage> MakeGloamErrandPage();       // errands
TSharedPtr<FGloamPage> MakeGloamCraftPage();        // craft
TSharedPtr<FGloamPage> MakeGloamCompanionPage();    // companions
TSharedPtr<FGloamPage> MakeGloamFieldBookPage();    // field-book
TSharedPtr<FGloamPage> MakeGloamDailyPage();        // field-book
TSharedPtr<FGloamPage> MakeGloamCampPage();         // round six: Ui/GloamCampPage
TSharedPtr<FGloamPage> MakeGloamTalkPage();         // round six: the short talk
TSharedPtr<FGloamPage> MakeGloamPracticePage();     // round six: the practice raft
TSharedPtr<FGloamPage> MakeGloamCompanyPage();      // round six: trust, young ones, jobs
TSharedPtr<FGloamPage> MakeGloamHatchPage();        // round five, hatches
TSharedPtr<FGloamPage> MakeGloamSavesPage();        // round five: the save doctor
TSharedPtr<FGloamPage> MakeGloamFloorMapPage();     // round five: the map of the floor
TSharedPtr<FGloamPage> MakeGloamTravelBookPage();   // round five, 5-H2

TSharedPtr<FGloamPage> MakeGloamHomePage();         // round six: the house
TSharedPtr<FGloamPage> MakeGloamVowsPage();         // round six: the vows
TSharedPtr<FGloamPage> MakeGloamPage4(EGloamScreen Screen);     // GloamPages4.cpp; null for every other screen

namespace GloamPages4
{
	// A page that opens out of play comes up in this time, in seconds. It takes presses after FGloamPage::Guard, which is longer,
	// so nobody ever presses something that cannot be seen yet. Closing takes no time at all.
	inline constexpr float RiseTime = 0.09f;
	float Rise(double SecondsOpen);                             // 0..1, how much of the page is there

	// From the second calling on, L3 turns the hand and no longer opens the masteries. The button of the attributes then opens
	// whichever page has points to spend, the attributes first.
	bool IsPeekTaken(const FGloamHeroSave& Hero);
	EGloamScreen DoorFor(EGloamScreen Door, const FGloamHeroSave* Hero, int32 MasteryPoints);

	bool IsTab(EGloamScreen Screen);                            // one of the five tabs of the hero
	bool ReturnsTo(EGloamScreen From, EGloamScreen Screen);     // B goes back to From instead of closing
}
