#include "Ui/GloamLenderTalk.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamStories.h"
#include "Ui/GloamTalkPage.h"
#include "Ui/GloamWords.h"
#include "World/GloamCrossings.h"

namespace GloamLenderLocal
{
	enum class EWhat : uint8 { PayBack, OnCredit, Loan };
	struct FLine { EWhat What = EWhat::Loan; int32 Amount = 0; };

	// What is missing for a thing, when that is a sum somebody would lend.
	int32 MissingFor(const FGloamHeroSave& Hero, int32 Price)
	{
		const int32 Missing = Price - Hero.Filings;
		return Missing > 0 && Missing <= GloamStoryCore::MostLoan ? Missing : 0;
	}
}

FString GloamLender::Prompt(const FGloamHeroSave& Hero, int32 Price)
{
	if (GloamChoices::NextToPay(Hero) != INDEX_NONE) { return TEXT("Your debt"); }
	if (!GloamChoices::MayBorrow(Hero)) { return FString(); }
	return GloamLenderLocal::MissingFor(Hero, Price) > 0 ? TEXT("Take it on credit") : TEXT("Borrow filings");
}

bool GloamLender::Open(const UObject* WorldContext, int32 Offer, int32 Price)
{
	using namespace GloamLenderLocal;
	const UGloamHero* Who = UGloamGameInstance::HeroOf(WorldContext);
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	if (!Who || !Mode || !Game || Game->IsLent()) { return false; }          // the hero of the daily floor is not his to pawn
	const FGloamHeroSave& Hero = Who->Data();
	const int32 Debt = GloamChoices::NextToPay(Hero);
	const bool bMay = GloamChoices::MayBorrow(Hero);
	if (Debt == INDEX_NONE && !bMay) { return false; }
	const bool bHome = Mode->IsAtMooring();
	const GloamStoryCore::FStory* Story = GloamStories::Book().Find(GloamStoryCore::EKind::Talk, bHome ? "LenderHome" : "LenderDown");
	if (!Story) { return false; }

	FGloamTalk Talk;
	Talk.Speaker = GloamStories::Text(Story->Speaker);
	Talk.Picture = bHome ? TEXT("T_Talk_Marrow") : TEXT("T_Talk_TraderFolk");
	Talk.Title = TEXT("On credit");
	if (bMay) { for (const std::string& Line : Story->Says) { Talk.Lines.Add(GloamStories::Text(Line)); } }
	for (const FGloamDebt& One : Hero.Choices.Debts) { if (One.Owing > 0 && Talk.Lines.Num() < GloamTalk::MostLines) { Talk.Lines.Add(GloamChoices::DebtLine(Hero, One).ToString()); } }

	TArray<FLine> Rows;
	if (Debt != INDEX_NONE)
	{
		const int32 Owing = Hero.Choices.Debts[Debt].Owing;
		Talk.Answers.Add({ TEXT("Pay it back, all of it"), FString::Printf(TEXT("%s"), *GloamWords::Filings(Owing)), TEXT("You are quits"),
			Hero.Filings < Owing ? FString::Printf(TEXT("You have %s"), *GloamWords::Filings(Hero.Filings)) : FString() });
		Rows.Add({ EWhat::PayBack, Owing });
	}
	if (bMay)
	{
		if (const int32 Missing = Offer == INDEX_NONE ? 0 : MissingFor(Hero, Price); Missing > 0 && Who->FreeCells() > 0)
		{
			Talk.Answers.Add({ TEXT("Take this one now, and owe the rest"), FString::Printf(TEXT("%s now, %s later"), *GloamStyle::Short(Hero.Filings), *GloamStyle::Short(GloamStoryCore::Owed(Missing))),
				FString::Printf(TEXT("Within %d floors, or somebody comes for it"), GloamStoryCore::DebtSteps), FString() });
			Rows.Add({ EWhat::OnCredit, Missing });
		}
		const std::vector<int> Loans = GloamStoryCore::Loans(FMath::Max(Mode->GetFloorInfo().Floor, Hero.Choices.LastFloor));
		// From the smallest on, as long as there is room in the box.
		for (const int One : Loans)
		{
			if (Talk.Answers.Num() >= GloamTalk::MostAnswers) { break; }
			Talk.Answers.Add({ FString::Printf(TEXT("Borrow %s"), *GloamWords::Filings(One)), FString::Printf(TEXT("%s later"), *GloamStyle::Short(GloamStoryCore::Owed(One))),
				FString::Printf(TEXT("Within %d floors, or somebody comes for it"), GloamStoryCore::DebtSteps), FString() });
			Rows.Add({ EWhat::Loan, One });
		}
	}
	Talk.Leave = TEXT("Never mind");

	const TWeakObjectPtr<const UObject> Where = WorldContext;
	Talk.Chosen = [Where, Rows, Offer](int32 Which) -> FString
	{
		UGloamHero* Payer = UGloamGameInstance::HeroOf(Where.Get());
		AGloamGameMode* Delve = AGloamGameMode::Get(Where.Get());
		if (!Payer || !Delve || !Rows.IsValidIndex(Which)) { return FString(); }
		const FLine Row = Rows[Which];
		const FGloamHeroSave& Data = Payer->Data();
		if (Row.What == EWhat::PayBack)
		{
			if (!Payer->Change([](FGloamHeroSave& Save) { return GloamChoices::Repay(Save, GloamChoices::NextToPay(Save)); })) { return FString(); }
		}
		else if (!Payer->Change([&Row](FGloamHeroSave& Save) { return GloamChoices::Borrow(Save, Row.Amount, true); })) { return FString(); }
		if (Row.What == EWhat::OnCredit && !Delve->BuyOffer(Offer))
		{
			// The thing is gone or there is no room for it: then nobody has borrowed anything.
			Payer->Change([&Row](FGloamHeroSave& Save) { Save.Filings -= Row.Amount; Save.Choices.Debts.Pop(); return true; });
			return FString();
		}
		if (UGloamGameInstance* Now = UGloamGameInstance::Get(Where.Get())) { Now->SaveHero(false); }
		if (Row.What == EWhat::PayBack) { return TEXT("\"Pleasure,\" and a line is drawn through your name. A straight one."); }
		return FString::Printf(TEXT("Your name goes into the book. You owe %s now."), *GloamWords::Filings(GloamChoices::Owing(Data)));
	};
	Talk.After = [Where, Rows](int32 Which)
	{
		if (!Rows.IsValidIndex(Which) || Rows[Which].What != EWhat::PayBack) { return; }
		const AGloamWizard* Wizard = AGloamWizard::Find(Where.Get());
		if (UGloamCrossings* Choices = UGloamCrossings::Get(Where.Get()); Choices && Wizard) { Choices->StoryPiece(false, Wizard->GetActorLocation()); }
	};
	return GloamTalk::Open(WorldContext, MoveTemp(Talk));
}
