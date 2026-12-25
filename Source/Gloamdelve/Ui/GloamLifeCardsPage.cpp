// The cards that a life lays on the table: where a hero comes from, a habit that has grown on him, a memory, or what a fall has left.
// Two to four, always the same after loading, and one may always say no. What stays for good is held, not pressed.
#include "Ui/GloamLifePages.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "Hero/GloamLifeHand.h"
#include "Rules/GloamAshorePass.h"
#include "Rules/GloamHarbour.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamStyle.h"
#include "Ui/GloamWidgets.h"

namespace GloamLifeCardsPageLocal
{
	using namespace GloamStyle;
	using GloamLifePages::EAsk;

	constexpr int32 CardBase = 1;
	constexpr int32 NoId = 10;
	constexpr float HoldSeconds = 0.5f;

	class FCardsPage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			// What was counted since the last save belongs to him too: the habits look at it.
			if (UGloamLifeHand* Hand = UGloamLifeHand::Get(Host)) { Hand->Flush(); }
			Read();
		}
		virtual int32 FirstFocus() const override { return Cards.Num() > 0 ? CardBase : NoId; }
		virtual bool KeepsPlace() const override { return false; }
		virtual float Guard() const override { return 0.35f; }         // it may open right after a fall, or by itself

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (Id == NoId) { SayNo(); return; }
			if (Cards.IsValidIndex(Id - CardBase)) { Choose(Cards[Id - CardBase]); }
		}

		virtual void Press(EGloamKey Key) override { if (Key == EGloamKey::Act) { SayNo(); } }

		virtual void Back() override
		{
			UGloamUi* Screens = Ui();
			if (!Screens) { return; }
			Screens->OpenScreen(From == EGloamScreen::Death || From == EGloamScreen::Life ? From : EGloamScreen::None);
		}

		virtual void Draw(FGloamGui& G) override
		{
			GloamHeroParts::Dark(G);
			const UGloamHero* Who = Hero();
			if (!Who || Asks == EAsk::None)
			{
				G.Heading(96.f, 60.f, TEXT("Nothing is asked of you now"), 34.f);
				G.Para(96.f, 150.f, 1200.f, TEXT("Cards lie here when your life has a question for you: at the fire of the Mooring in the beginning, for a habit at levels 5, 15, 25 and 35, after a fall for a scar, and further down for a memory. Until then, go down and play as you like: the habits come from that."), 23.f, GloamStyle::Ink);
				G.Prompts({ { EGloamKey::Back, TEXT("Back") } }, 96.f);
				return;
			}
			G.Heading(96.f, 44.f, Head(), 38.f);
			G.Rule(102.f, 116.f, 760.f);
			G.ParaIn(FSlateRect(96.f, 132.f, 1824.f, 200.f), Under(Who->Data()), 22.f, Ink);
			const float Wide = Cards.Num() > 3 ? 430.f : 556.f;                // a fourth one when Bettany lives at the harbour
			const float Gap = Cards.Num() > 3 ? 24.f : 30.f;
			const float Start = 960.f - (Cards.Num() * Wide + (Cards.Num() - 1) * Gap) * 0.5f;
			for (int32 Index = 0; Index < Cards.Num(); ++Index) { DrawCard(G, Who->Data(), Index, Box(Start + Index * (Wide + Gap), 222.f, Wide, 620.f)); }
			G.Button(NoId, Box(710.f, 872.f, 500.f, 84.f), NoWord(), MayRefuse(Who->Data()), NoUnder(Who->Data()));
			TArray<FGloamPrompt> Row;
			if (G.Focus != NoId) { Row.Add({ EGloamKey::Accept, IsForGood() ? TEXT("Hold to take it") : TEXT("Take it"), IsForGood() ? HoldSeconds : 0.f, false }); }
			if (MayRefuse(Who->Data())) { Row.Add({ EGloamKey::Act, NoWord() }); }
			Row.Add({ EGloamKey::Back, TEXT("Not now") });
			G.Prompts(Row, 96.f);
		}

	private:
		bool IsForGood() const { return Asks == EAsk::Origin || Asks == EAsk::Scar || Asks == EAsk::Memory; }
		bool AtHome() const { const AGloamGameMode* Delve = Mode(); return Delve && Delve->IsAtMooring(); }
		const TArray<FGloamAshore>* Ashore() const { const UGloamHarbour* Port = UGloamHarbour::Get(Host); return Port ? &Port->Data().Ashore : nullptr; }

		void Read()
		{
			Cards.Reset();
			Asks = EAsk::None;
			UGloamHero* Who = Hero();
			const UGloamGameInstance* Owner = Game();
			if (!Who || !Owner || Owner->IsLent()) { return; }
			Asks = GloamLifePages::Next(Who->Data(), AtHome());
			// Dealing writes the cards into the hero, so that they are the same when he comes back. It changes no figure: no new sheet.
			Who->Change([this](FGloamHeroSave& Data)
			{
				switch (Asks)
				{
				case EAsk::Scar:   Cards = Data.Life.Fall.Scars; break;
				case EAsk::Origin:
					Cards = GloamLife::OriginCards(Data);
					if (Ashore() && GloamAshore::PassOrigin(*Ashore(), Data, [](FName Id) { const FGloamLifeRow* Row = GloamLife::Origin(Id); return Row && GloamLife::IsThere(Row->Needs); })) { Cards = Data.Life.Origins.Cards; }
					break;
				case EAsk::Habit:
					Cards = GloamLife::HabitCards(Data);
					if (Ashore() && GloamAshore::PassHabit(*Ashore(), Data, [](FName Id) { const GloamLife::FHabit* Row = GloamLife::Habit(Id); return Row && GloamLife::IsThere(Row->Needs); })) { Cards = Data.Life.HabitCards.Cards; }
					break;
				case EAsk::Memory: Cards = GloamLife::MemoryCards(Data); break;
				default: break;
				}
				return false;
			});
		}

		FString Head() const
		{
			switch (Asks)
			{
			case EAsk::Scar:   return TEXT("What the fall left");
			case EAsk::Origin: return TEXT("Where do you come from?");
			case EAsk::Habit:  return TEXT("A habit has grown on you");
			default:           return TEXT("Something comes back to you");
			}
		}

		FString Under(const FGloamHeroSave& Data) const
		{
			switch (Asks)
			{
			case EAsk::Scar:
				return FString::Printf(TEXT("%s has cost you a tenth of your level. Keep a scar, and it comes back to you. You carry %d of %d."),
					Data.Life.Fall.From.IsEmpty() ? TEXT("The dark") : *Data.Life.Fall.From, Data.Life.Scars.Num(), GloamLife::MostScars);
			case EAsk::Origin: return TEXT("Somebody at the fire asks, and will not ask twice. It helps you, it costs you, and it finds you again further down.");
			case EAsk::Habit:  return TEXT("These have come from how you played of late. Each one gives something and takes something. You may change it here later, for filings.");
			default:           return TEXT("Only for a moment. Which of them do you hold on to?");
			}
		}

		bool MayRefuse(const FGloamHeroSave& Data) const { return Asks == EAsk::Habit || Asks == EAsk::Scar || (Asks == EAsk::Origin && GloamLife::MayAskAgain(Data)); }

		FString NoWord() const
		{
			switch (Asks)
			{
			case EAsk::Scar:   return TEXT("Let the tenth go");
			case EAsk::Origin: return TEXT("None of these is true");
			case EAsk::Habit:  return TEXT("None of them");
			default:           return TEXT("Choose one");
			}
		}

		FString NoUnder(const FGloamHeroSave& Data) const
		{
			switch (Asks)
			{
			case EAsk::Scar:   return TEXT("no scar, and it stays lost");
			case EAsk::Origin: return GloamLife::MayAskAgain(Data) ? TEXT("three others, once") : TEXT("you have said that already");
			case EAsk::Habit:  return TEXT("everything stays as it is");
			default:           return FString();
			}
		}

		void Done()
		{
			if (UGloamGameInstance* Owner = Game()) { Owner->SaveHero(false); }
			Read();
			if (Asks == EAsk::None) { Back(); return; }
			SetFocus(CardBase);
		}

		void Choose(FName Id)
		{
			UGloamHero* Who = Hero();
			const EAsk Was = Asks;
			const bool bDone = Who && Who->Change([Was, Id](FGloamHeroSave& Data)
			{
				switch (Was)
				{
				case EAsk::Scar:   return GloamLife::TakeScar(Data, Id);
				case EAsk::Origin: return GloamLife::ChooseOrigin(Data, Id);
				case EAsk::Habit:  return GloamLife::ChooseHabit(Data, Id);
				case EAsk::Memory: return GloamLife::ChooseMemory(Data, Id);
				default:           return false;
				}
			});
			if (!bDone) { Deny(); return; }
			Cue(Was == EAsk::Scar ? EGloamCue::GuardHit : EGloamCue::MasteryGained);
			if (const FGloamLifeRow* Row = GloamLife::Find(Id)) { Say(Row->Name.ToString(), Amber); }
			Done();
		}

		void SayNo()
		{
			UGloamHero* Who = Hero();
			if (!Who || !MayRefuse(Who->Data())) { Deny(); return; }
			const EAsk Was = Asks;
			Who->Change([Was](FGloamHeroSave& Data)
			{
				switch (Was)
				{
				case EAsk::Scar:   GloamLife::LetGo(Data); return true;
				case EAsk::Origin: return GloamLife::AskAgain(Data);
				case EAsk::Habit:  return GloamLife::ChooseHabit(Data, FName());
				default:           return false;
				}
			});
			Cue(EGloamCue::UiMove);
			Done();
		}

		void DrawCard(FGloamGui& G, const FGloamHeroSave& Data, int32 Index, const FSlateRect& R)
		{
			const FGloamLifeRow* Row = GloamLife::Find(Cards[Index]);
			if (!Row) { return; }
			const int32 Id = CardBase + Index;
			G.Hot(Id, R, IsForGood() ? HoldSeconds : 0.f);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, bLit ? Amber : Brass, 26.f, CutAll, bLit ? 3.f : 2.f);
			const float X = R.Left + 36.f;
			const float Right = R.Right - 36.f;
			const float Mid = (R.Left + R.Right) * 0.5f;
			GloamLifePages::Picture(G, *Row, FSlateRect(Mid - 84.f, R.Top + 34.f, Mid + 84.f, R.Top + 202.f));
			G.Fit(FSlateRect(X, R.Top + 218.f, Right, R.Top + 268.f), Row->Name.ToString(), 32.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
			// Why this habit is here: the player should see that somebody has watched him.
			const GloamLife::FHabit* Habit = Asks == EAsk::Habit ? GloamLife::Habit(Row->Id) : nullptr;
			if (Habit) { G.Fit(FSlateRect(X, R.Top + 268.f, Right, R.Top + 300.f), GloamLife::Fits(Data, *Habit) ? Habit->Cue.Why.ToString() : FString(TEXT("Something quite new")), 18.f, InkDim, EGloamAlign::Centre); }
			// Two trades for a whole life: nobody should have to choose them blind.
			if (Asks == EAsk::Origin)
			{
				const FString Trades = GloamLifePages::TradesLine(Row->Id);
				G.Fit(FSlateRect(X, R.Top + 268.f, Right, R.Top + 300.f), Trades.IsEmpty() ? FString(TEXT("Learns every trade a quarter faster")) : TEXT("Knows about ") + Trades, 18.f, InkDim, EGloamAlign::Centre);
				// The signs of its trades, left and right of the picture.
				int32 Side = 0;
				for (const FName Each : GloamLife::TradesOf(Row->Id))
				{
					const FName Sign(*(TEXT("T_Icon_Trade_") + Each.ToString()));
					if (Side < 2 && G.HasPicture(Sign))
					{
						const float At = Side++ == 0 ? X + 38.f : Right - 38.f;
						G.Picture(Sign, FString(), FSlateRect(At - 38.f, R.Top + 80.f, At + 38.f, R.Top + 156.f), FLinearColor::White);
					}
				}
			}
			const FGloamAshore* Giver = Ashore() && (Asks == EAsk::Origin || Asks == EAsk::Habit) ? GloamAshore::PassedBy(*Ashore(), Data, Row->Id) : nullptr;
			if (Giver) { G.Fit(FSlateRect(X, R.Top + 7.f, Right, R.Top + 31.f), FString::Printf(TEXT("As %s, who lives ashore"), *Giver->HeroName), 17.f, Teal, EGloamAlign::Centre); }
			G.Rect(FSlateRect(X, R.Top + 312.f, Right, R.Top + 314.f), BrassDim);
			G.ParaIn(FSlateRect(X, R.Top + 328.f, Right, R.Top + 438.f), Row->Gift.ToString(), 23.f, Teal);
			if (!Row->Price.IsEmpty()) { G.ParaIn(FSlateRect(X, R.Top + 446.f, Right, R.Top + 546.f), Row->Price.ToString(), 22.f, Worse); }
			const FText Later = GloamLife::Tells(*Row);
			if (!Later.IsEmpty()) { G.ParaIn(FSlateRect(X, R.Top + 550.f, Right, R.Bottom - 18.f), Later.ToString(), 17.f, InkDim); }
			if (bLit)
			{
				G.FocusFrame(R, 28.f);
				if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 28.f, R.Bottom - 10.f, FMath::Lerp(R.Left + 28.f, R.Right - 28.f, G.HoldDone), R.Bottom - 4.f), Amber); }
			}
		}

		EAsk Asks = EAsk::None;
		TArray<FName> Cards;
	};
}

TSharedPtr<FGloamPage> MakeGloamLifeCardsPage() { return MakeShared<GloamLifeCardsPageLocal::FCardsPage>(); }
