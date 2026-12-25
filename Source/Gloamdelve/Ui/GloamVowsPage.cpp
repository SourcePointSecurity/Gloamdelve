// Three promises lie on the table, the same ones until a boss has fallen. One is held for half a second: that is the oath. From then on the
// page shows what holds, how far it is, and who has heard it. Whoever has kept his word finds his thanks here before anything else.
#include "Ui/GloamVowsPage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamVows.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamLifePages.h"
#include "Ui/GloamStyle.h"
#include "Ui/GloamWidgets.h"

namespace GloamVowsPageLocal
{
	using namespace GloamStyle;

	constexpr int32 CardBase = 1;
	constexpr int32 HoldsBase = 20;
	constexpr int32 LensId = 30;
	constexpr int32 ItemId = 31;
	constexpr float HoldSeconds = 0.5f;

	enum class EView : uint8 { Nothing, Cards, Holds, Thanks };

	class FVowsPage : public FGloamPage
	{
	public:
		virtual void Opened() override { Read(); }
		virtual int32 FirstFocus() const override { return Shows == EView::Thanks ? LensId : Shows == EView::Holds ? HoldsBase : CardBase; }
		virtual bool KeepsPlace() const override { return false; }
		virtual float Guard() const override { return 0.35f; }

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (Id == LensId || Id == ItemId) { Take(Id == ItemId); }
			else if (Id >= HoldsBase && Id < HoldsBase + FGloamVowsSave::MostSworn) { AskBreak(Id - HoldsBase); }
			else if (Cards.IsValidIndex(Id - CardBase)) { Swear(Cards[Id - CardBase]); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key != EGloamKey::Mark) { return; }
			if (const EView To = Next(); To != Shows) { Turn(To); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			GloamHeroParts::Dark(G);
			const UGloamHero* Who = Hero();
			if (!Who || Shows == EView::Nothing)
			{
				G.Heading(96.f, 60.f, TEXT("Nobody takes your word here"), 34.f);
				G.Prompts({ { EGloamKey::Back, TEXT("Back") } }, 96.f);
				return;
			}
			const FGloamHeroSave& Data = Who->Data();
			G.Heading(96.f, 44.f, Head(Data), 38.f);
			G.Rule(102.f, 116.f, 760.f);
			G.ParaIn(FSlateRect(96.f, 132.f, 1824.f, 200.f), Under(Data), 22.f, Ink);
			if (Shows == EView::Cards)
			{
				const float Start = 960.f - (Cards.Num() * CardWide + (Cards.Num() - 1) * Gap) * 0.5f;
				for (int32 Index = 0; Index < Cards.Num(); ++Index) { DrawCard(G, Data, Index, Box(Start + Index * (CardWide + Gap), 222.f, CardWide, 620.f)); }
			}
			else if (Shows == EView::Holds) { DrawHolds(G, Data); }
			else { DrawThanks(G, *Who); }
			// A matched thing has much to say: there the two cards take the room of the cord, and only its line stays.
			if (Shows == EView::Thanks) { G.Fit(FSlateRect(96.f, 950.f, 1824.f, 984.f), CordWords(Data), 19.f, GloamVows::MayPayHabit(Data) ? Amber : InkDim, EGloamAlign::Centre); }
			else { DrawCord(G, Data, FSlateRect(96.f, 866.f, 1824.f, 976.f)); }

			TArray<FGloamPrompt> Row;
			if (Shows == EView::Cards && Cards.IsValidIndex(G.Focus - CardBase) && GloamVows::WhyNot(Data, Cards[G.Focus - CardBase]).IsEmpty()) { Row.Add({ EGloamKey::Accept, TEXT("Hold to swear it"), HoldSeconds, false }); }
			if (Shows == EView::Holds) { Row.Add({ EGloamKey::Accept, TEXT("Take your word back"), 0.f, false }); }
			if (Shows == EView::Thanks) { Row.Add({ EGloamKey::Accept, TEXT("Hold to take it"), HoldSeconds, false }); }
			if (const EView To = Next(); To != Shows) { Row.Add({ EGloamKey::Mark, To == EView::Thanks ? TEXT("Your thanks") : To == EView::Holds ? TEXT("What you have sworn") : Data.Vows.Sworn.Num() > 0 ? TEXT("Swear another") : TEXT("Give your word") }); }
			Row.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(Row, 96.f);
		}

	private:
		static constexpr float CardWide = 556.f;
		static constexpr float Gap = 30.f;

		bool AtHome() const { const AGloamGameMode* Delve = Mode(); return Delve && Delve->IsAtMooring(); }

		// Jory lends a second promise: then there is something to choose and something that holds at the same time. And thanks may wait
		// (the tray is full, the pack is full) without keeping anybody from his next word.
		bool Has(EView What) const
		{
			const UGloamHero* Who = Hero();
			if (!Who || Shows == EView::Nothing) { return false; }
			const FGloamVowsSave& Save = Who->Data().Vows;
			switch (What)
			{
			case EView::Thanks: return Save.Gifts.Num() > 0;
			case EView::Cards:  return Cards.Num() > 0 && (Save.Sworn.Num() == 0 || Save.Sworn.Num() < GloamVows::Most(Who->Data()));
			case EView::Holds:  return Save.Sworn.Num() > 0;
			default:            return false;
			}
		}

		EView Next() const
		{
			static constexpr EView Round[] = { EView::Thanks, EView::Cards, EView::Holds };
			int32 Here = 0;
			while (Here < 2 && Round[Here] != Shows) { ++Here; }
			for (int32 Step = 1; Step < 3; ++Step) { if (const EView To = Round[(Here + Step) % 3]; Has(To)) { return To; } }
			return Shows;
		}

		void Turn(EView To)
		{
			Shows = To;
			Cue(EGloamCue::UiMove);
			if (Host) { Host->Turned(FirstFocus()); }
		}

		void Read()
		{
			Cards.Reset();
			Shows = EView::Nothing;
			UGloamHero* Who = Hero();
			const UGloamGameInstance* Owner = Game();
			if (!Who || !Owner || Owner->IsLent() || !AtHome()) { return; }
			// Dealing writes the cards into the hero, so that they are the same when he comes back. It changes no figure: no new sheet.
			Who->Change([this](FGloamHeroSave& Data)
			{
				for (const FName& Each : GloamVows::Cards(Data)) { if (!GloamVows::Oath(Data, Each)) { Cards.Add(Each); } }
				return false;
			});
			const FGloamVowsSave& Save = Who->Data().Vows;
			Shows = Save.Gifts.Num() > 0 ? EView::Thanks : Save.Sworn.Num() > 0 ? EView::Holds : EView::Cards;
		}

		bool IsRefused(const FGloamHeroSave& Data) const { return Data.Vows.Sworn.Num() == 0 && Data.Vows.Taken >= GloamVows::Most(Data); }

		FString Head(const FGloamHeroSave& Data) const
		{
			switch (Shows)
			{
			case EView::Thanks: return TEXT("You kept your word");
			case EView::Holds:  return Data.Vows.Sworn.Num() > 1 ? TEXT("What you have sworn") : TEXT("Your word holds");
			default:            return IsRefused(Data) ? TEXT("Your word is broken") : TEXT("Give your word");
			}
		}

		FString Under(const FGloamHeroSave& Data) const
		{
			switch (Shows)
			{
			case EView::Thanks:
				return GloamVows::ItemOf(Data, Data.Vows.Gifts[0]).IsValid() ? TEXT("The house has put two things on the table for you. Take one of them, the other goes back.")
					: TEXT("The house has put a lens on the table for you. Deeper down there will be something to choose from.");
			case EView::Holds:  return TEXT("It holds until a boss falls. Break it and you lose nothing you own, but those who heard it will think less of you.");
			default:
				return IsRefused(Data) ? FString(TEXT("Nobody takes another before the next boss has fallen. These wait until then."))
					: TEXT("One promise, until a boss falls. As long as you keep it, it carries you. Nobody has to: you may go down without one.");
			}
		}

		void Swear(FName Id)
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (const FText Why = GloamVows::WhyNot(Who->Data(), Id); !Why.IsEmpty()) { Deny(Why.ToString()); return; }
			if (!Who->Change([Id](FGloamHeroSave& Data) { return GloamVows::Swear(Data, Id); })) { Deny(); return; }
			Cue(EGloamCue::MasteryGained);
			if (const GloamVows::FVow* Row = GloamVows::Vow(Id)) { Say(Row->Name.ToString(), Amber); }
			Done();
		}

		void AskBreak(int32 Index)
		{
			const UGloamHero* Who = Hero();
			if (!Who || !Who->Data().Vows.Sworn.IsValidIndex(Index)) { return; }
			const FGloamVowOath Sworn = Who->Data().Vows.Sworn[Index];
			const GloamVows::FVow* Row = GloamVows::Vow(Sworn.Vow);
			if (!Row) { return; }
			const FString Names = GloamVows::NamesOf(Sworn.Heard).ToString();
			Ask(TEXT("Take your word back?"), (Names.IsEmpty() ? FString() : FString::Printf(TEXT("%s heard it and will think less of you. "), *Names)) + TEXT("Nobody takes another before the next boss has fallen."),
				{ { TEXT("Keep it"), nullptr }, { TEXT("Take it back"), [this, Id = Sworn.Vow]()
				{
					UGloamHero* Again = Hero();
					if (!Again || !Again->Change([Id](FGloamHeroSave& Data) { return GloamVows::Break(Data, Id); })) { Deny(); return; }
					Cue(EGloamCue::WardBreak);
					Done();
				} } });
		}

		void Take(bool bItem)
		{
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (const FText Why = GloamVows::WhyNoGift(Who->Data(), bItem); !Why.IsEmpty()) { Deny(Why.ToString()); return; }
			if (!Who->Change([bItem](FGloamHeroSave& Data) { return GloamVows::TakeGift(Data, bItem); })) { Deny(); return; }
			Cue(EGloamCue::ContractDone);
			Say(bItem ? TEXT("It is in your satchel") : TEXT("It is in your lens tray"), Amber);
			Done();
		}

		void Done()
		{
			if (UGloamGameInstance* Owner = Game()) { Owner->SaveHero(false); }
			Read();
			if (Host) { Host->Turned(FirstFocus()); }
		}

		// ---- Drawing

		static void HoldBar(FGloamGui& G, const FSlateRect& R)
		{
			G.FocusFrame(R, 28.f);
			if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 28.f, R.Bottom - 10.f, FMath::Lerp(R.Left + 28.f, R.Right - 28.f, G.HoldDone), R.Bottom - 4.f), Amber); }
		}

		// The promise, then what it gives. The house reads a trade in the same order: what you do, what you get.
		static void Words(FGloamGui& G, const GloamVows::FVow& Row, const FSlateRect& R, float Size, bool bMay)
		{
			const float Mid = R.Top + (R.Bottom - R.Top) * 0.5f;
			G.Fit(FSlateRect(R.Left, R.Top, R.Right, R.Top + 26.f), TEXT("You promise"), 17.f, InkDim);
			G.ParaIn(FSlateRect(R.Left, R.Top + 28.f, R.Right, Mid - 6.f), Row.Price.ToString(), Size, bMay ? Ink : InkDim);
			G.Fit(FSlateRect(R.Left, Mid, R.Right, Mid + 26.f), TEXT("As long as you keep it"), 17.f, InkDim);
			G.ParaIn(FSlateRect(R.Left, Mid + 28.f, R.Right, R.Bottom), Row.Gift.ToString(), Size, bMay ? Teal : InkDim);
		}

		void DrawCard(FGloamGui& G, const FGloamHeroSave& Data, int32 Index, const FSlateRect& R)
		{
			const GloamVows::FVow* Row = GloamVows::Vow(Cards[Index]);
			if (!Row) { return; }
			const int32 Id = CardBase + Index;
			const FText Why = GloamVows::WhyNot(Data, Row->Id);
			const bool bMay = Why.IsEmpty();
			G.Hot(Id, R, bMay ? HoldSeconds : 0.f);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, bLit ? Amber : Brass, 26.f, CutAll, bLit ? 3.f : 2.f);
			const float X = R.Left + 36.f;
			const float Right = R.Right - 36.f;
			const float Mid = (R.Left + R.Right) * 0.5f;
			GloamLifePages::Picture(G, *Row, FSlateRect(Mid - 84.f, R.Top + 34.f, Mid + 84.f, R.Top + 202.f), bMay ? 1.f : 0.4f);
			G.Fit(FSlateRect(X, R.Top + 218.f, Right, R.Top + 268.f), Row->Name.ToString(), 32.f, bMay ? Amber : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
			const int32 Before = Data.Vows.Kept.FindRef(Row->Id);
			G.Fit(FSlateRect(X, R.Top + 268.f, Right, R.Top + 300.f), Before == 0 ? FString(TEXT("Never kept before")) : Before == 1 ? FString(TEXT("Kept once before")) : FString::Printf(TEXT("Kept %d times before"), Before), 18.f, InkDim, EGloamAlign::Centre);
			G.Rect(FSlateRect(X, R.Top + 312.f, Right, R.Top + 314.f), BrassDim);
			Words(G, *Row, FSlateRect(X, R.Top + 328.f, Right, R.Bottom - 26.f), 23.f, bMay);
			if (bLit) { HoldBar(G, R); }
		}

		void DrawHolds(FGloamGui& G, const FGloamHeroSave& Data)
		{
			const int32 Many = Data.Vows.Sworn.Num();
			const float Wide = Many > 1 ? 849.f : 1100.f;
			const float Start = 960.f - (Many * Wide + (Many - 1) * Gap) * 0.5f;
			for (int32 Index = 0; Index < Many; ++Index)
			{
				const FGloamVowOath& Sworn = Data.Vows.Sworn[Index];
				const GloamVows::FVow* Row = GloamVows::Vow(Sworn.Vow);
				if (!Row) { continue; }
				const FSlateRect R = Box(Start + Index * (Wide + Gap), 222.f, Wide, 620.f);
				const int32 Id = HoldsBase + Index;
				G.Hot(Id, R);
				const bool bLit = G.Is(Id);
				G.Plate(R, bLit ? Lit : Raised, bLit ? Amber : Brass, 26.f, CutAll, bLit ? 3.f : 2.f);
				const float X = R.Left + 40.f;
				const float Right = R.Right - 40.f;
				GloamLifePages::Picture(G, *Row, Box(X, R.Top + 38.f, 168.f, 168.f));
				G.Fit(FSlateRect(X + 196.f, R.Top + 44.f, Right, R.Top + 98.f), Row->Name.ToString(), 34.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(FSlateRect(X + 196.f, R.Top + 100.f, Right, R.Top + 134.f), GloamVows::Progress(Data, Sworn).ToString(), 21.f, Ink);
				// One notch for each floor that has to be behind him, and a last one for the boss.
				const int32 Need = GloamVows::LeastFloors;
				for (int32 Notch = 0; Notch < Need; ++Notch)
				{
					const FSlateRect Mark = Box(X + 196.f + Notch * 78.f, R.Top + 152.f, 68.f, 16.f);
					G.Plate(Mark, Notch < FMath::Min(Sworn.Walked, Need - 1) ? Teal : Night, Notch == Need - 1 ? Amber : Brass, 5.f, CutTL | CutBR, 2.f);
				}
				G.Rect(FSlateRect(X, R.Top + 230.f, Right, R.Top + 232.f), BrassDim);
				Words(G, *Row, FSlateRect(X, R.Top + 248.f, Right, R.Top + 500.f), 26.f, true);
				G.Rect(FSlateRect(X, R.Top + 512.f, Right, R.Top + 514.f), BrassDim);
				G.ParaIn(FSlateRect(X, R.Top + 526.f, Right, R.Bottom - 22.f), Warning(Data, *Row) + GloamVows::HeardLine(Data, Sworn).ToString(), 19.f, InkDim);
				if (bLit) { G.FocusFrame(R, 28.f); }
			}
		}

		// What he should know before he goes down again.
		static FString Warning(const FGloamHeroSave& Data, const GloamVows::FVow& Row)
		{
			if (Row.Act == EGloamVowAct::Change && !GloamVows::WearsTheSame(Data)) { return TEXT("You wear something else now: put the old things on again. "); }
			if (Row.Act == EGloamVowAct::Friend && Data.With != EGloamCompanion::None) { return TEXT("Somebody stands ready to go down with you: leave them here. "); }
			return FString();
		}

		void DrawThanks(FGloamGui& G, const UGloamHero& Who)
		{
			const FGloamHeroSave& Data = Who.Data();
			const FGloamVowGift& Gift = Data.Vows.Gifts[0];
			const FGloamLens Lens = GloamVows::LensOf(Data, Gift);
			const FGloamItem Item = GloamVows::ItemOf(Data, Gift);
			const FSlateRect Left = Box(270.f, 212.f, 640.f, 728.f);
			const FSlateRect Other = Box(1010.f, 212.f, 640.f, 728.f);
			G.Fit(FSlateRect(910.f, 500.f, 1010.f, 560.f), TEXT("or"), 26.f, InkDim, EGloamAlign::Centre);

			G.Hot(LensId, Left, HoldSeconds);
			G.Plate(Left, G.Is(LensId) ? Lit : Raised, G.Is(LensId) ? Amber : Brass, 26.f, CutAll, G.Is(LensId) ? 3.f : 2.f);
			const FGloamLensInfo& Kind = GloamRules::Lens(Lens.Kind);
			GloamHeroParts::LensPicture(G, Lens, Box(Left.Left + 210.f, Left.Top + 60.f, 220.f, 220.f));
			G.Fit(FSlateRect(Left.Left + 36.f, Left.Top + 310.f, Left.Right - 36.f, Left.Top + 364.f), Kind.Name.ToString(), 32.f, Kind.Colour, EGloamAlign::Centre, EGloamFace::Bold);
			G.Fit(FSlateRect(Left.Left + 36.f, Left.Top + 364.f, Left.Right - 36.f, Left.Top + 398.f), FString::Printf(TEXT("A lens of quality %d"), Lens.Quality), 20.f, InkDim, EGloamAlign::Centre);
			G.Rect(FSlateRect(Left.Left + 36.f, Left.Top + 414.f, Left.Right - 36.f, Left.Top + 416.f), BrassDim);
			G.ParaIn(FSlateRect(Left.Left + 36.f, Left.Top + 432.f, Left.Right - 36.f, Left.Bottom - 26.f), GloamRules::LensBlurb(Lens).ToString(), 21.f, Ink);
			if (G.Is(LensId)) { HoldBar(G, Left); }

			G.Hot(ItemId, Other, Item.IsValid() ? HoldSeconds : 0.f);
			if (Item.IsValid())
			{
				G.ItemCard(Other, Item, &Who, Who.CanWear(Item) ? GloamHeroScreens::SlotFor(Who, Item) : EGloamSlot::None);
			}
			else
			{
				G.Plate(Other, G.Is(ItemId) ? Lit : GloamStyle::Plate, BrassDim, 26.f, CutAll);
				G.Lock(FVector2f((Other.Left + Other.Right) * 0.5f, Other.Top + 180.f), 60.f, InkDim);
				G.ParaIn(FSlateRect(Other.Left + 60.f, Other.Top + 310.f, Other.Right - 60.f, Other.Top + 420.f), GloamVows::WhyNoGift(Data, true).ToString(), 22.f, InkDim);
			}
			if (G.Is(ItemId)) { HoldBar(G, Other); }
		}

		static FString CordWords(const FGloamHeroSave& Data)
		{
			const FText Line = GloamVows::CordLine(Data);
			return Line.IsEmpty() ? FString(TEXT("Your cord has no knot yet. Every word you keep ties one")) : Line.ToString();
		}

		// A cord with a knot for every word kept. Three of them lie closer together: these are the next habit.
		static void DrawCord(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Fit(FSlateRect(R.Left, R.Top, R.Right, R.Top + 34.f), CordWords(Data), 19.f, GloamVows::MayPayHabit(Data) ? Amber : InkDim, EGloamAlign::Centre);
			const float Y = R.Top + 74.f;
			const float From = 480.f;
			const float To = 1440.f;
			const auto At = [From, To, Y](float Share) { return FVector2f(FMath::Lerp(From, To, Share), Y + 12.f * FMath::Sin(Share * UE_PI)); };
			TArray<FVector2f> Rope;
			for (int32 Step = 0; Step <= 40; ++Step) { Rope.Add(At(Step / 40.f)); }
			G.Path(Rope, FLinearColor(0.f, 0.f, 0.f, 0.7f), 14.f);
			G.Path(Rope, FLinearColor(0.30f, 0.20f, 0.09f), 10.f);
			// The lay of the rope: short slanted strokes.
			for (int32 Step = 0; Step < 80; ++Step)
			{
				const FVector2f Here = At((Step + 0.5f) / 80.f);
				G.Line(Here + FVector2f(-3.f, 4.2f), Here + FVector2f(3.f, -4.2f), FLinearColor(0.52f, 0.37f, 0.18f), 2.f);
			}
			for (int32 End = 0; End < 2; ++End) { G.Plate(Grow(Box(At(static_cast<float>(End)).X - 9.f, At(static_cast<float>(End)).Y - 13.f, 18.f, 26.f), 0.f), Brass, BrassDim, 4.f, CutAll, 1.5f); }
			constexpr int32 Most = 12;
			const int32 Shown = FMath::Min(Data.Vows.Knots, Most);
			for (int32 Knot = 0; Knot < Most; ++Knot)
			{
				const int32 Group = Knot / GloamVows::KnotsForHabit;
				const FVector2f Here = At(0.11f + Group * 0.24f + (Knot % GloamVows::KnotsForHabit) * 0.055f);
				if (Knot >= Shown)
				{
					if (Group == Shown / GloamVows::KnotsForHabit) { G.Disc(Here, 14.f, Night); G.Arc(Here, 13.f, 0.f, 360.f, Brass, 2.f); }     // where the next ones go
					continue;
				}
				const bool bWhole = (Group + 1) * GloamVows::KnotsForHabit <= Shown;
				G.Disc(Here, 19.f, FLinearColor(0.f, 0.f, 0.f, 0.7f));
				G.Disc(Here, 16.f, bWhole ? FLinearColor(0.72f, 0.47f, 0.18f) : FLinearColor(0.42f, 0.29f, 0.13f));
				G.Arc(Here + FVector2f(-3.f, 0.f), 10.f, 300.f, 150.f, FLinearColor(0.16f, 0.10f, 0.04f), 3.f);
				G.Arc(Here + FVector2f(4.f, 1.f), 9.f, 120.f, 150.f, FLinearColor(0.95f, 0.74f, 0.42f), 2.f);
			}
		}

		EView Shows = EView::Nothing;
		TArray<FName> Cards;
	};
}

TSharedPtr<FGloamPage> MakeGloamVowsPage() { return MakeShared<GloamVowsPageLocal::FVowsPage>(); }

GloamVowsPage::FDoor GloamVowsPage::Door(const UGloamHero& Hero)
{
	const FGloamHeroSave& Data = Hero.Data();
	FDoor Out;
	if (Data.Vows.Gifts.Num() > 0) { Out.Under = TEXT("you kept your word: take your thanks"); Out.bCalls = true; return Out; }
	if (Data.Vows.Sworn.Num() > 0)
	{
		const GloamVows::FVow* Row = GloamVows::Vow(Data.Vows.Sworn[0].Vow);
		Out.Under = Row ? Row->Name.ToString() : FString();
		if (Data.Vows.Sworn.Num() > 1) { if (const GloamVows::FVow* Next = GloamVows::Vow(Data.Vows.Sworn[1].Vow)) { Out.Under += TEXT(", ") + Next->Name.ToString(); } }
		Out.Under += TEXT(": your word holds");
		return Out;
	}
	Out.Under = Data.Vows.Taken >= GloamVows::Most(Data) ? TEXT("not before the next boss has fallen") : TEXT("a promise until a boss falls, and what it gives");
	return Out;
}
