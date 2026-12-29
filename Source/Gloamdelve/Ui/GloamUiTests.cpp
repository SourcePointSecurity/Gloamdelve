// What can be checked of the interface without drawing it.
#include "GloamTypes.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Framework/Application/SlateApplication.h"
#include "GloamRules.h"
#include "InputCoreTypes.h"
#include "Layout/Geometry.h"
#include "Misc/AutomationTest.h"
#include "Rendering/DrawElements.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamMenus.h"
#include "Ui/GloamUiHero.h"
#include "Ui/GloamWidgets.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiScreensTest, "Gloamdelve.Ui.EveryScreen",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamUiScreensTest::RunTest(const FString& Parameters)
{
	const UEnum* Names = StaticEnum<EGloamScreen>();
	for (int32 i = 0; i < GloamCount<EGloamScreen>(); ++i)
	{
		const EGloamScreen Which = static_cast<EGloamScreen>(i);
		const TSharedPtr<FGloamPage> Page = MakeGloamPage(Which);
		TestEqual(FString::Printf(TEXT("%s has a page"), *Names->GetNameStringByValue(i)), Page.IsValid(), Which != EGloamScreen::None);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiNavigationTest, "Gloamdelve.Ui.Navigation",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamUiNavigationTest::RunTest(const FString& Parameters)
{
	// Three boxes in a row, one under the middle.
	TArray<FGloamHot> Hots;
	auto Add = [&Hots](int32 Id, float X, float Y)
	{
		FGloamHot One;
		One.Id = Id;
		One.Box = GloamStyle::Box(X, Y, 80.f, 40.f);
		Hots.Add(One);
	};
	Add(1, 0.f, 0.f);
	Add(2, 100.f, 0.f);
	Add(3, 200.f, 0.f);
	Add(4, 100.f, 100.f);
	auto From = [&Hots](int32 Id, EGloamKey Way) { return GloamNav::Pick(Hots, Hots[Id - 1].Box, Id, Way); };
	TestEqual(TEXT("right"), From(1, EGloamKey::Right), 2);
	TestEqual(TEXT("left"), From(3, EGloamKey::Left), 2);
	TestEqual(TEXT("down"), From(2, EGloamKey::Down), 4);
	TestEqual(TEXT("up"), From(4, EGloamKey::Up), 2);
	TestEqual(TEXT("round the end"), From(3, EGloamKey::Right), 1);
	TestTrue(TEXT("L opens the lenses"), GloamNav::KeyFor(EKeys::L, false) == EGloamKey::Lenses);
	constexpr int32 Count = GloamCount<EGloamHeroClass>();
	TSet<int32> Visited;
	int32 Card = 0;
	for (int32 i = 0; i < Count; ++i)
	{
		Visited.Add(Card);
		const int32 Across = GloamMenus::RosterStep(Card, EGloamKey::Right);
		TestEqual(TEXT("Left reverses right"), GloamMenus::RosterStep(Across, EGloamKey::Left), Card);
		const int32 Down = GloamMenus::RosterStep(Card, EGloamKey::Down);
		if (Down == INDEX_NONE) { TestTrue(TEXT("Only last row exits down"), Card + GloamMenus::RosterColumns >= Count); }
		else { TestEqual(TEXT("Vertical movement stays in column"), GloamMenus::RosterStep(Down, EGloamKey::Up), Card); }
		Card = Across;
	}
	TestEqual(TEXT("Every hero is reachable by controller"), Visited.Num(), Count);
	TestEqual(TEXT("End of roster wraps back"), Card, 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiTextsFitTest, "Gloamdelve.Ui.TextsFit",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamUiTextsFitTest::RunTest(const FString& Parameters)
{
	// Every path, pair, skill and omen in the box it is shown in. Nothing may be cut, nothing may be smaller than can be read.
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		AddWarning(TEXT("Without Slate nothing can be measured."));
		return true;
	}
	const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
	FSlateWindowElementList Elements{ TSharedPtr<SWindow>() };
	const FGloamPainter Painter(Room, Elements, 0, EGloamFit::Menu);
	int32 Measured = 0;
	const TArray<FString> Bad = GloamUiHero::TooLong(Painter, Measured);
	for (const FString& One : Bad) { AddError(One); }
	TestTrue(TEXT("The tables were there to measure"), Measured > 300);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamUiLensCopyTest, "Gloamdelve.Ui.LensCopy",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamUiLensCopyTest::RunTest(const FString& Parameters)
{
	// The lens page tries lenses on a light copy of the hero. It must give the same numbers as the hero itself.
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		FGloamHeroSave Hero;
		Hero.HeroClass = static_cast<EGloamHeroClass>(i);
		Hero.Level = 30;
		for (const EGloamSpell Spell : GloamRules::Class(Hero.HeroClass).Spells)
		{
			if (Spell == EGloamSpell::None) { continue; }
			for (int32 k = 1; k < GloamCount<EGloamLens>(); ++k)
			{
				const EGloamLens Kind = static_cast<EGloamLens>(k);
				if (!GloamRules::LensFits(Kind, Spell)) { continue; }
				FGloamLens Lens;
				Lens.Kind = Kind;
				Lens.Quality = 3;
				Hero.SpellRanks.Add(Spell, 8);
				Hero.SetLenses.FindOrAdd(Spell).First = Lens;
				const FGloamSpellNumbers Own = GloamRules::Tuned(Hero, Spell, 8);
				const FGloamSpellNumbers Copy = GloamRules::Tuned(GloamHeroParts::LensesOnly(Hero), Spell, 8);
				const bool bSame = Own.Damage == Copy.Damage && Own.Mana == Copy.Mana && Own.Cooldown == Copy.Cooldown && Own.Range == Copy.Range
					&& Own.Radius == Copy.Radius && Own.Seconds == Copy.Seconds && Own.Count == Copy.Count;
				TestTrue(FString::Printf(TEXT("%s in %s"), *GloamRules::Lens(Kind).Name.ToString(), *GloamRules::Spell(Spell).Name.ToString()), bSame);
			}
		}
	}
	return true;
}

#endif
