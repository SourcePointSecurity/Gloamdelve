#include "Ui/GloamUiHero.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Hero/GloamSecondHand.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamBuildPanel.h"
#include "Ui/GloamCallingPage.h"
#include "Ui/GloamHandPlates.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHud.h"
#include "Ui/GloamPathCards.h"
#include "Ui/GloamStyle.h"

TArray<FString> GloamUiHero::TooLong(const FGloamPainter& Painter, int32& OutMeasured)
{
	constexpr float Readable = 14.f;           // design pixels: below this nobody reads it from a couch
	TArray<FString> Bad;
	OutMeasured = 0;
	auto Para = [&](const FString& Where, const FText& Words, float Wide, float High, float Size)
	{
		++OutMeasured;
		const float Now = Painter.SizeIn(FVector2f(Wide, High), Words.ToString(), Size, EGloamFace::Body, Readable);
		if (Now < Readable) { Bad.Add(FString::Printf(TEXT("%s: '%s' does not fit into %.0f x %.0f"), *Where, *Words.ToString(), Wide, High)); }
	};
	auto Line = [&](const FString& Where, const FText& Words, float Wide, float Smallest)
	{
		++OutMeasured;
		const float Long = Painter.Measure(Words.ToString(), Smallest, EGloamFace::Bold).X;
		if (Long > Wide) { Bad.Add(FString::Printf(TEXT("%s: '%s' is %.0f wide at size %.0f, there is room for %.0f"), *Where, *Words.ToString(), Long, Smallest, Wide)); }
	};

	for (const FGloamPathInfo& Row : GloamPaths::All())
	{
		const FString Where = TEXT("Path ") + Row.Id.ToString();
		Line(Where, Row.Name, GloamPathCards::TextWide, 20.f);
		Para(Where, Row.Blurb, GloamPathCards::TextWide, GloamPathCards::BlurbHigh, GloamPathCards::BlurbSize);
	}
	for (const GloamCalling::FPair& Row : GloamCalling::Pairs())
	{
		const FString Where = TEXT("Pair ") + Row.Name.ToString();
		Line(Where, Row.Name, UGloamCallingPage::KnotWide - 122.f, 20.f);
		Para(Where, Row.Knot, UGloamCallingPage::KnotWide, UGloamCallingPage::KnotHigh, 20.f);
		Para(Where + TEXT(" on the panel of the build"), Row.Knot, 476.f, 88.f, 18.f);
	}
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		for (const EGloamSpell Spell : GloamRules::Class(static_cast<EGloamHeroClass>(i)).Spells)
		{
			if (Spell == EGloamSpell::None) { continue; }
			const FGloamSpellInfo& Row = GloamRules::Spell(Spell);
			const FString Where = TEXT("Skill ") + Row.Name.ToString();
			Line(Where, Row.Name, 300.f, 18.f);
			Para(Where, Row.Blurb, 996.f, 98.f, 20.f);
			Para(Where + TEXT(" by the fire"), Row.Blurb, UGloamCallingPage::KnotWide, UGloamCallingPage::BlurbHigh, 18.f);
			Para(Where + TEXT(" at rank 5"), Row.RankFive, 856.f, 60.f, 18.f);
			Para(Where + TEXT(" at rank 10"), Row.RankTen, 856.f, 60.f, 18.f);
		}
	}
	for (int32 i = 1; i < GloamCount<EGloamOmen>(); ++i)
	{
		const EGloamOmen Omen = static_cast<EGloamOmen>(i);
		Para(TEXT("Omen ") + GloamRules::OmenName(Omen).ToString(), GloamRules::OmenBlurb(Omen), 482.f, 60.f, 18.f);
	}
	return Bad;
}

bool& GloamUiHero::CardsNext()
{
	static bool bNext = false;
	return bNext;
}

namespace GloamUiHeroLocal
{
	UGloamHero* HeroFor(UWorld* World, const TCHAR* Command)
	{
		UGloamHero* Hero = World ? UGloamGameInstance::HeroOf(World) : nullptr;
		if (!Hero) { UE_LOG(LogGloam, Warning, TEXT("%s: no hero is selected."), Command); }
		return Hero;
	}

	// Gloam.UiHero.Paths [row]: the skills page with the two cards open.
	void Paths(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = HeroFor(World, TEXT("Gloam.UiHero.Paths"));
		UGloamUi* Ui = UGloamUi::Get(World);
		if (!Hero || !Ui) { return; }
		if (Args.Num() > 0) { GloamHeroParts::SkillRow() = FMath::Clamp(FCString::Atoi(*Args[0]), 1, GloamHeroParts::SkillRows(Hero)); }
		if (!GloamPaths::IsOpen(Hero->Data(), GloamHeroParts::SkillInRow(Hero, GloamHeroParts::SkillRow())))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.UiHero.Paths: the learned rank has to be %d. Gloam.Learn 8 helps, but it changes the saved hero."), GloamPaths::FirstRank);
			return;
		}
		// The page that is open keeps its own row, so it is closed first.
		Ui->OpenScreen(EGloamScreen::None);
		if (Args.Num() > 0) { GloamHeroParts::SkillRow() = FMath::Clamp(FCString::Atoi(*Args[0]), 1, GloamHeroParts::SkillRows(Hero)); }
		GloamUiHero::CardsNext() = true;
		Ui->OpenScreen(EGloamScreen::Spells);
	}

	void Turn(UWorld* World)
	{
		UGloamSecondHand* Hand = UGloamSecondHand::Get(AGloamWizard::Find(World));
		if (!Hand || !Hand->IsReady()) { UE_LOG(LogGloam, Warning, TEXT("Gloam.UiHero.Turn: there is no second hand. Gloam.Calling.Choose gives one.")); return; }
		Hand->Turn();
	}

	void Again(UWorld* World)
	{
		const UGloamUi* Ui = UGloamUi::Get(World);
		if (UGloamHud* Hud = Ui ? Ui->GetHud() : nullptr) { Hud->Demo(TEXT("Again")); }
	}

	void Build(UWorld* World)
	{
		if (const UGloamHero* Hero = HeroFor(World, TEXT("Gloam.UiHero.Build"))) { UE_LOG(LogGloam, Display, TEXT("BUILD\n%s"), *FGloamBuild::Make(*Hero).Lines()); }
	}

	void Hint(UWorld* World)
	{
		const UGloamHero* Hero = HeroFor(World, TEXT("Gloam.UiHero.Hint"));
		UGloamUi* Ui = UGloamUi::Get(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (Hero && Ui) { Ui->Caption(GloamRules::FolkName(EGloamFolk::Orla), FGloamCallingWord::Words(Hero->Data(), Mode && Mode->IsAtMooring()), true); }
	}

	// What each path is worth beside the old skill, as the cards say it.
	void Worth(const TArray<FString>& Args, UWorld* World)
	{
		const int32 Rank = Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 10;
		for (const FGloamPathInfo& Row : GloamPaths::All())
		{
			FString Words;
			for (const GloamPathCards::FWorth& One : GloamPathCards::Worth(Row.Spell, Row.Path, Rank))
			{
				Words += FString::Printf(TEXT("  [%s] %s"), *One.Name, *GloamPathCards::ShareWords(One.Share));
			}
			UE_LOG(LogGloam, Display, TEXT("%s, %s:%s"), *GloamRules::Spell(Row.Spell).Name.ToString(), *Row.Name.ToString(), *Words);
		}
	}

	void Fits(UWorld* World)
	{
		if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer()) { UE_LOG(LogGloam, Warning, TEXT("Gloam.UiHero.Fits: nothing can be measured without fonts.")); return; }
		const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
		FSlateWindowElementList Elements{ TSharedPtr<SWindow>() };
		const FGloamPainter Painter(Room, Elements, 0, EGloamFit::Menu);
		int32 Measured = 0;
		const TArray<FString> Bad = GloamUiHero::TooLong(Painter, Measured);
		for (const FString& One : Bad) { UE_LOG(LogGloam, Warning, TEXT("%s"), *One); }
		UE_LOG(LogGloam, Display, TEXT("Gloam.UiHero.Fits: %d texts measured, %d too long."), Measured, Bad.Num());
	}

	FAutoConsoleCommandWithWorldAndArgs PathsEntry(TEXT("Gloam.UiHero.Paths"), TEXT("Gloam.UiHero.Paths [row]: opens the skills page with the two paths of a skill as cards. Rows 9 to 11 are borrowed skills."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Paths));
	FAutoConsoleCommandWithWorld TurnEntry(TEXT("Gloam.UiHero.Turn"), TEXT("Turns the hand, as a short press of L3 does."), FConsoleCommandWithWorldDelegate::CreateStatic(&Turn));
	FAutoConsoleCommandWithWorld AgainEntry(TEXT("Gloam.UiHero.Again"), TEXT("Shows one hidden plate more as if it waited for its second press; after all three none."), FConsoleCommandWithWorldDelegate::CreateStatic(&Again));
	FAutoConsoleCommandWithWorld BuildEntry(TEXT("Gloam.UiHero.Build"), TEXT("Writes the build of the hero to the log, as the pause menu shows it."), FConsoleCommandWithWorldDelegate::CreateStatic(&Build));
	FAutoConsoleCommandWithWorld HintEntry(TEXT("Gloam.UiHero.Hint"), TEXT("Orla speaks of the second calling."), FConsoleCommandWithWorldDelegate::CreateStatic(&Hint));
	FAutoConsoleCommandWithWorldAndArgs WorthEntry(TEXT("Gloam.UiHero.Worth"), TEXT("Gloam.UiHero.Worth [rank]: writes to the log what the cards say about every path."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Worth));
	FAutoConsoleCommandWithWorld FitsEntry(TEXT("Gloam.UiHero.Fits"), TEXT("Measures every text of a table that stands in a box of fixed size."), FConsoleCommandWithWorldDelegate::CreateStatic(&Fits));
}
