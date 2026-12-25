#include "Ui/GloamWordsCheck.h"

#if !UE_BUILD_SHIPPING

#include "Framework/Application/SlateApplication.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "Gloamdelve.h"
#include "HAL/IConsoleManager.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Ui/GloamErrandPage.h"
#include "GloamUi.h"
#include "Ui/GloamWidgets.h"
#include "Ui/GloamWords.h"

namespace GloamWordsCheckLocal
{
	struct FPicture
	{
		GloamWords::FSheet Sheet;
		TArray<FGloamHot> Hots;
	};

	// One picture of a page, as UGloamHost::NativePaint makes it, but only written down.
	void Lay(UGloamHost& Host, FGloamPage& Page, bool bPad, FPicture& Out)
	{
		const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
		FSlateWindowElementList Elements{ TSharedPtr<SWindow>() };
		Out.Sheet.Clear();
		const GloamWords::FWatch Watch(Out.Sheet);
		FGloamGui G(Room, Elements, 0, EGloamFit::Menu);
		G.Ui = UGloamUi::Get(&Host);
		G.Focus = Host.GetFocusId();
		G.bPad = bPad;
		G.Time = 1.0;
		if (const UGloamHero* Who = UGloamGameInstance::HeroOf(&Host)) { G.Reader = Who->HeroClass(); }
		Page.Draw(G);
		UGloamErrandPage::DrawTabs(Page, G);
		Out.Hots = G.Hots;
		G.Finish();
	}

	void Turn(UGloamHost& Host, FGloamPage& Page, int32 Id)
	{
		if (Id == 0) { return; }
		Host.SetFocusId(Id, true, true);
		Page.Focused(Id, true);
	}

	const FGloamHot* Find(const TArray<FGloamHot>& Hots, int32 Id) { return Hots.FindByPredicate([Id](const FGloamHot& One) { return One.Id == Id; }); }

	// These have no way back on purpose: the title is the first page, and a fallen hero has to choose.
	bool MayTrap(EGloamScreen Which) { return Which == EGloamScreen::Title || Which == EGloamScreen::Death; }
}

void GloamWordsCheck::Look(UGloamHost& Host, EGloamScreen Which, const FString& Who, int32 MostFocus, FReport& Out)
{
	using namespace GloamWordsCheckLocal;
	const TSharedPtr<FGloamPage> Page = MakeGloamPage(Which);
	if (!Page) { return; }
	Page->Host = &Host;
	Page->Screen = Which;
	Page->From = EGloamScreen::None;
	Page->Opened();
	const FString Name = StaticEnum<EGloamScreen>()->GetNameStringByValue(static_cast<int64>(Which));

	TSet<FString> Tabs;                      // the tabs seen, by all their words: the right shoulder goes round in a circle
	for (int32 Tab = 0; Tab < 12; ++Tab)
	{
		const FString Where = FString::Printf(TEXT("%s, %s, tab %d: "), *Who, *Name, Tab + 1);
		Turn(Host, *Page, Page->FirstFocus());
		FPicture First;
		Lay(Host, *Page, true, First);
		FString All;
		for (const GloamWords::FLine& One : First.Sheet.Lines) { All += One.Shown + TEXT("|"); }
		bool bKnown = false;
		Tabs.Add(All, &bKnown);
		if (bKnown) { break; }

		const auto Note = [&](const FPicture& Now)
		{
			++Out.Pages;
			Out.Lines += Now.Sheet.Lines.Num();
			for (const FString& One : GloamWords::Faults(Now.Sheet)) { Out.Wrong.AddUnique(Where + One); }
			for (const FString& One : GloamWords::Touching(Now.Sheet)) { Out.Doubtful.AddUnique(Where + One); }
			for (const FString& One : Now.Sheet.Small) { Out.Doubtful.AddUnique(Where + One); }
		};
		Note(First);

		// With the mouse the button row can be clicked, so its boxes tell whether there is a way back.
		FPicture Mouse;
		Lay(Host, *Page, false, Mouse);
		Note(Mouse);
		if (!MayTrap(Which) && !Find(Mouse.Hots, GloamHotId::PromptBase + static_cast<int32>(EGloamKey::Back)) && !Find(Mouse.Hots, GloamHotId::PromptBase + static_cast<int32>(EGloamKey::Start)))
		{
			Out.Wrong.AddUnique(Where + TEXT("no button leads back"));
		}

		// The highlight on one box after the other.
		TArray<int32> Ids;
		for (const FGloamHot& One : First.Hots) { if (!One.bPointerOnly && One.Id < GloamHotId::PromptBase) { Ids.AddUnique(One.Id); } }
		if (Ids.Num() > 0 && !Find(First.Hots, Host.GetFocusId())) { Out.Wrong.AddUnique(Where + FString::Printf(TEXT("the highlight begins on box %d, which is not there"), Host.GetFocusId())); }
		TSet<int32> LedTo;
		const int32 Every = FMath::Max(1, FMath::DivideAndRoundUp(Ids.Num(), FMath::Max(1, MostFocus)));
		for (int32 i = 0; i < Ids.Num(); ++i)
		{
			const FGloamHot* Here = Find(First.Hots, Ids[i]);
			int32 Ways = 0;
			for (const EGloamKey Way : { EGloamKey::Up, EGloamKey::Down, EGloamKey::Left, EGloamKey::Right })
			{
				const int32 Next = GloamNav::Pick(First.Hots, Here->Box, Ids[i], Way);
				if (Next != 0 && Next != Ids[i]) { ++Ways; LedTo.Add(Next); }
			}
			if (Ways == 0 && Ids.Num() > 1) { Out.Doubtful.AddUnique(Where + FString::Printf(TEXT("no direction leads away from box %d"), Ids[i])); }
			if (i % Every != 0) { continue; }
			Turn(Host, *Page, Ids[i]);
			FPicture Now;
			Lay(Host, *Page, true, Now);
			Note(Now);
		}
		for (const int32 Id : Ids) { if (Ids.Num() > 1 && Id != Page->FirstFocus() && !LedTo.Contains(Id)) { Out.Doubtful.AddUnique(Where + FString::Printf(TEXT("only the page itself can lead to box %d"), Id)); } }

		Page->Press(Which == EGloamScreen::Pause ? EGloamKey::Act : EGloamKey::Next);      // the pause page keeps the build behind X
	}
	Page->Closing();
}

namespace GloamWordsCheckLocal
{
	// The pages that are only for looking. Opened as they are in play, but the pages that begin something when they open are left out.
	void Command(const TArray<FString>& Args, UWorld* World)
	{
		UGloamUi* Screens = UGloamUi::Get(World);
		const UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!World || !Screens || !Who || !FSlateApplication::IsInitialized()) { UE_LOG(LogGloam, Warning, TEXT("Gloam.Words.Check: start a delve first")); return; }
		UGloamHost* Host = NewObject<UGloamHost>(World);
		GloamWordsCheck::FReport Report;
		for (int32 i = 1; i < GloamCount<EGloamScreen>(); ++i)
		{
			const EGloamScreen Which = static_cast<EGloamScreen>(i);
			if (Args.Num() > 0 ? StaticEnum<EGloamScreen>()->GetNameStringByValue(i) != Args[0] : Which == EGloamScreen::Talk || Which == EGloamScreen::Camp) { continue; }
			GloamWordsCheck::Look(*Host, Which, Who->Data().HeroName, 60, Report);
		}
		for (const FString& One : Report.Doubtful) { UE_LOG(LogGloam, Display, TEXT("WORDS, to look at: %s"), *One); }
		for (const FString& One : Report.Wrong) { UE_LOG(LogGloam, Warning, TEXT("WORDS: %s"), *One); }
		UE_LOG(LogGloam, Display, TEXT("WORDS: %d pictures with %d lines, %d wrong, %d to look at"), Report.Pages, Report.Lines, Report.Wrong.Num(), Report.Doubtful.Num());
	}

	FAutoConsoleCommandWithWorldAndArgs Entry(TEXT("Gloam.Words.Check"),
		TEXT("Gloam.Words.Check [screen]: lays out every page for this hero and writes to the log what is cut off or runs over its box. Use a hero that may be thrown away."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Command));
}

#endif
