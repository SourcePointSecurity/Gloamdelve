// Every text in the box it stands in, with the longest names and the largest numbers.
#include "GloamTypes.h"

#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "Layout/Geometry.h"
#include "Misc/AutomationTest.h"
#include "Rendering/DrawElements.h"
#include "Rules/GloamCraft.h"
#include "Ui/GloamWidgets.h"
#include "Ui/GloamWords.h"
#include "Ui/GloamWordsCheck.h"

namespace GloamWordsTestLocal
{
	bool MayMeasure() { return FSlateApplication::IsInitialized() && FSlateApplication::Get().GetRenderer() != nullptr; }

	// The one with the longest name out of many.
	FGloamItem Longest(FRandomStream& Rng, EGloamRarity Rarity, EGloamSlot Slot, EGloamHeroClass Who)
	{
		FGloamItem Best;
		for (int32 i = 0; i < 60; ++i)
		{
			FGloamItem One = GloamRules::RollItem(Rng, 980, Rarity, Slot, Who);
			if (One.IsValid() && (!Best.IsValid() || One.Name.Len() > Best.Name.Len())) { Best = MoveTemp(One); }
		}
		return Best;
	}

	// Far down, rich, with everything on and the satchel full.
	void Deep(FGloamHeroSave& Hero, FRandomStream& Rng)
	{
		Hero.Level = 240;
		Hero.Filings = 987600;
		Hero.CurrentFloor = 984;
		Hero.DeepestFloor = 984;
		Hero.AttributePoints = 128;
		Hero.SpellPoints = 128;
		Hero.MasteryPoints = 128;
		Hero.Kills = 1234567;
		Hero.Deaths = 1888;
		Hero.BossesFelled = 1288;
		Hero.BountiesDone = 1288;
		Hero.ContractsDone = 1288;
		Hero.SecondsPlayed = 3600.f * 888.f + 58.f * 60.f;
		Hero.OpenTide = 10;
		Hero.Tide = 10;
		constexpr EGloamRarity Rarities[] = { EGloamRarity::Storied, EGloamRarity::Matched, EGloamRarity::Gilded, EGloamRarity::Etched };
		for (int32 i = 1; i < GloamCount<EGloamSlot>(); ++i)
		{
			const EGloamSlot Slot = static_cast<EGloamSlot>(i);
			FGloamItem One = Longest(Rng, Rarities[i % 3], Slot, Hero.HeroClass);
			if (!One.IsValid()) { continue; }
			One.Step = GloamCraft::MayImprove(One) ? static_cast<int32>(GloamCraft::TopStep) - i % 2 : 0;
			Hero.Worn.Add(Slot, MoveTemp(One));
		}
		for (int32 i = 0; i + 2 < Hero.Pack.Num(); ++i)
		{
			// The last ones are for other classes.
			Hero.Pack[i] = Longest(Rng, Rarities[i % 4], EGloamSlot::None, i % 7 == 6 ? EGloamHeroClass::Count : Hero.HeroClass);
			Hero.Pack[i].bLocked = i % 5 == 0;
		}
		for (int32 i = 0; i < GloamCount<EGloamPart>(); ++i) { Hero.Parts.Add(static_cast<EGloamPart>(i), i % 3 == 0 ? 48000 : 1); }
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWordsPagesTest, "Gloamdelve.Words.Pages",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWordsPagesTest::RunTest(const FString& Parameters)
{
	using namespace GloamWordsTestLocal;
	if (!MayMeasure() || !GEngine)
	{
		AddWarning(TEXT("Without Slate nothing can be measured."));
		return true;
	}
	// A world with nothing in it, so that the pages find a hero. There is no floor and no player: what only shows there is for Gloam.Words.Check.
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, TEXT("GloamWords"), nullptr, true, ERHIFeatureLevel::Num, nullptr, true);
	UGloamGameInstance* Game = NewObject<UGloamGameInstance>(GEngine);
	if (!TestNotNull(TEXT("world"), World) || !TestNotNull(TEXT("game"), Game)) { return false; }
	World->SetGameInstance(Game);
	UGloamHost* Host = NewObject<UGloamHost>(World);

	GloamWordsCheck::FReport Report;
	const int32 Classes = GloamCount<EGloamHeroClass>();
	for (int32 Round = 0; Round <= Classes; ++Round)
	{
		// First a new hero with empty pages, then one of each class who has everything.
		const EGloamHeroClass Class = static_cast<EGloamHeroClass>(Round % Classes);
		if (!TestTrue(TEXT("hero"), Game->CreateHero(TEXT("Wwilhelmina Mmmm"), true, Class))) { break; }
		UGloamHero* Hero = Game->GetHero();
		FRandomStream Rng(4711 + Round);
		if (Round > 0) { Hero->Change([&Rng](FGloamHeroSave& Data) { Deep(Data, Rng); return true; }); }
		if (Round > 0) { GloamWordsCheck::ShowStock(*Hero, Round); }
		TestTrue(TEXT("the page finds the hero"), UGloamGameInstance::HeroOf(Host) == Hero);
		const FString Who = Round == 0 ? FString(TEXT("new hero")) : GloamClassText::Word(Class);
		for (int32 i = 1; i < GloamCount<EGloamScreen>(); ++i)
		{
			const EGloamScreen Which = static_cast<EGloamScreen>(i);
			// These need a stage, a fire or somebody to talk to. The title and the saves would read the real saves of this computer.
			const bool bNeedsMore = Which == EGloamScreen::Companion || Which == EGloamScreen::Camp || Which == EGloamScreen::Talk || Which == EGloamScreen::Practice
				|| Which == EGloamScreen::Title || Which == EGloamScreen::HeroSelect || Which == EGloamScreen::Saves;
			if (!bNeedsMore) { GloamWordsCheck::Look(*Host, Which, Who, Round == 1 ? 60 : 12, Report); }
		}
	}
	GloamWordsCheck::HideStock();
	Game->ReleaseHero();
	World->SetGameInstance(nullptr);
	AddExpectedMessagePlain(TEXT("called without InitWorld"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, -1);        // it never began on purpose
	World->DestroyWorld(false);

	for (const FString& One : Report.Wrong) { AddError(One); }
	for (const FString& One : Report.Doubtful) { AddInfo(One); }
	AddInfo(FString::Printf(TEXT("%d pictures with %d lines"), Report.Pages, Report.Lines));
	TestTrue(TEXT("The pages were there to measure"), Report.Pages > 200 && Report.Lines > 5000);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWordsRulesTest, "Gloamdelve.Words.Rules",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWordsRulesTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("one filing"), GloamWords::Filings(1), FString(TEXT("1 filing")));
	TestEqual(TEXT("no filings"), GloamWords::Filings(0), FString(TEXT("0 filings")));
	TestEqual(TEXT("a thousand and more"), GloamWords::Filings(1284), FString(TEXT("1,284 filings")));
	TestEqual(TEXT("enough"), GloamWords::Cost(200000, 330), FString(TEXT("330")));
	TestEqual(TEXT("too little"), GloamWords::Cost(12, 330), FString(TEXT("330 (you have 12)")));
	TestEqual(TEXT("evening"), GloamWords::Date(FDateTime(2026, 12, 24, 21, 5)), FString(TEXT("Dec 24, 2026 at 9:05 PM")));
	TestEqual(TEXT("midnight"), GloamWords::Date(FDateTime(2026, 1, 2, 0, 0)), FString(TEXT("Jan 2, 2026 at 12:00 AM")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamWordsPainterTest, "Gloamdelve.Words.Painter",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamWordsPainterTest::RunTest(const FString& Parameters)
{
	// The check itself: it must find what is wrong, and leave alone what is right.
	using GloamStyle::Box;
	if (!GloamWordsTestLocal::MayMeasure())
	{
		AddWarning(TEXT("Without Slate nothing can be measured."));
		return true;
	}
	const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
	FSlateWindowElementList Elements{ TSharedPtr<SWindow>() };
	const FString Long = TEXT("Borrowed skills cost 40% more Focus and do 10% less damage.");
	const auto Lay = [&](TFunctionRef<void(FGloamPainter&)> Draw)
	{
		GloamWords::FSheet Sheet;
		{
			const GloamWords::FWatch Watch(Sheet);
			FGloamPainter Painter(Room, Elements, 0, EGloamFit::Menu);
			Draw(Painter);
			Painter.Finish();
		}
		return Sheet;
	};
	const FLinearColor White = FLinearColor::White;
	GloamWords::FSheet Sheet = Lay([&](FGloamPainter& P) { P.Fit(Box(100.f, 100.f, 60.f, 28.f), Long, 18.f, White); });
	TestEqual(TEXT("a line that cannot fit is reported"), Sheet.Cut.Num(), 1);
	Sheet = Lay([&](FGloamPainter& P) { P.Fit(Box(100.f, 100.f, 900.f, 28.f), Long, 18.f, White); });
	TestEqual(TEXT("a line with room is not"), GloamWords::Faults(Sheet).Num() + Sheet.Small.Num(), 0);
	Sheet = Lay([&](FGloamPainter& P) { P.Fit(Box(100.f, 100.f, 330.f, 60.f), Long, 18.f, White); });
	TestEqual(TEXT("with height enough it takes two rows"), Sheet.Lines.Num(), 2);
	TestEqual(TEXT("and loses nothing"), GloamWords::Faults(Sheet).Num(), 0);
	Sheet = Lay([&](FGloamPainter& P) { P.Plate(Box(100.f, 100.f, 200.f, 60.f), White, White); P.Text(110.f, 110.f, Long, 18.f, White); });
	TestEqual(TEXT("a line over the edge of its plate"), GloamWords::Faults(Sheet).Num(), 1);
	Sheet = Lay([&](FGloamPainter& P) { P.Text(1800.f, 110.f, Long, 18.f, White); });
	TestEqual(TEXT("a line off the screen"), GloamWords::Faults(Sheet).Num(), 1);
	Sheet = Lay([&](FGloamPainter& P) { P.Text(100.f, 110.f, Long, 18.f, White); P.Text(140.f, 114.f, Long, 18.f, White); });
	TestEqual(TEXT("two lines on each other"), GloamWords::Touching(Sheet).Num(), 1);
	return true;
}

#endif
