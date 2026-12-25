#include "Ui/GloamPages4.h"

#include "Rules/GloamCalling.h"
#include "Ui/GloamLifePages.h"
#include "Ui/GloamForgePage.h"
#include "Ui/GloamWidgets.h"

TSharedPtr<FGloamPage> MakeGloamPage4(EGloamScreen Screen)
{
	switch (Screen)
	{
	case EGloamScreen::Calling:   return MakeGloamCallingPage();
	case EGloamScreen::Chart:     return MakeGloamChartPage();
	case EGloamScreen::Harbour:   return MakeGloamHarbourPage();
	case EGloamScreen::Errand:    return MakeGloamErrandPage();
	case EGloamScreen::Craft:     return GloamForgePages::TakesIt() ? MakeGloamForgePage() : MakeGloamCraftPage();
	case EGloamScreen::Companion: return MakeGloamCompanionPage();
	case EGloamScreen::FieldBook: return MakeGloamFieldBookPage();
	case EGloamScreen::Daily:     return MakeGloamDailyPage();
	case EGloamScreen::Camp:      return MakeGloamCampPage();
	case EGloamScreen::Talk:      return MakeGloamTalkPage();
	case EGloamScreen::Practice:  return MakeGloamPracticePage();
	case EGloamScreen::Life:      return MakeGloamLifePage();
	case EGloamScreen::LifeCards: return MakeGloamLifeCardsPage();
	case EGloamScreen::Builds:    return MakeGloamBuildsPage();
	case EGloamScreen::Vows:      return MakeGloamVowsPage();
	case EGloamScreen::Home:      return MakeGloamHomePage();
	case EGloamScreen::Company:   return MakeGloamCompanyPage();
	case EGloamScreen::Hatch:     return MakeGloamHatchPage();
	case EGloamScreen::Saves:     return MakeGloamSavesPage();
	case EGloamScreen::FloorMap:  return MakeGloamFloorMapPage();
	case EGloamScreen::TravelBook: return MakeGloamTravelBookPage();
	default:                      return nullptr;
	}
}

float GloamPages4::Rise(double SecondsOpen)
{
	// Starts a third of the way up: the first picture already shows where everything is.
	const float Share = FMath::Clamp(static_cast<float>(SecondsOpen) / RiseTime, 0.f, 1.f);
	return 0.35f + 0.65f * (1.f - FMath::Square(1.f - Share));
}

bool GloamPages4::IsPeekTaken(const FGloamHeroSave& Hero)
{
	return GloamCalling::MayChoose(Hero) && Hero.Calling != EGloamHeroClass::Count;
}

EGloamScreen GloamPages4::DoorFor(EGloamScreen Door, const FGloamHeroSave* Hero, int32 MasteryPoints)
{
	return Door == EGloamScreen::Attributes && Hero && IsPeekTaken(*Hero) && Hero->AttributePoints <= 0 && MasteryPoints > 0 ? EGloamScreen::Masteries : Door;
}

bool GloamPages4::IsTab(EGloamScreen Screen)
{
	return Screen == EGloamScreen::Satchel || Screen == EGloamScreen::Spells || Screen == EGloamScreen::Lenses
		|| Screen == EGloamScreen::Attributes || Screen == EGloamScreen::Masteries;
}

bool GloamPages4::ReturnsTo(EGloamScreen From, EGloamScreen Screen)
{
	switch (From)
	{
	case EGloamScreen::Title:
	case EGloamScreen::Pause:   return true;
	case EGloamScreen::Bell:    return Screen != EGloamScreen::Bell;
	case EGloamScreen::Trader:  return Screen == EGloamScreen::Talk;                        // borrowing
	case EGloamScreen::Practice: return true;                 // every door of the page leads back to it
	case EGloamScreen::Bench:   return IsTab(Screen) || Screen == EGloamScreen::Craft;     // paths are changed there, gear is made there
	case EGloamScreen::Attributes: return Screen == EGloamScreen::Life;                    // its other side
	case EGloamScreen::Life:    return Screen == EGloamScreen::LifeCards || Screen == EGloamScreen::Builds;
	case EGloamScreen::Death:   return Screen == EGloamScreen::LifeCards;
	case EGloamScreen::Camp:    return Screen == EGloamScreen::Bench || Screen == EGloamScreen::Craft || Screen == EGloamScreen::Builds || IsTab(Screen);
	case EGloamScreen::Harbour: return Screen == EGloamScreen::FieldBook || Screen == EGloamScreen::Companion;
	case EGloamScreen::Companion: return Screen == EGloamScreen::Company;
	default:                    return false;
	}
}
