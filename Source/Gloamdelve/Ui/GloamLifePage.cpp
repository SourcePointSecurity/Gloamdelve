// One page for everything a life has left on a hero: where he comes from, his habits, his scars, the twelve marks of his attributes, and
// what still waits for him. It is read without scrolling; what lies under the choice is told in full below.
#include "Ui/GloamLifePages.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Hero/GloamLifeHand.h"
#include "Rules/GloamVows.h"
#include "Rules/GloamBuilds.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamStyle.h"
#include "Ui/GloamWidgets.h"
#include "Ui/GloamWords.h"

namespace GloamLifePageLocal
{
	using namespace GloamStyle;

	constexpr int32 OriginId = 1;
	constexpr int32 HabitBase = 10;
	constexpr int32 ScarBase = 20;
	constexpr int32 MarkBase = 30;
	constexpr int32 CardsId = 50;
	constexpr int32 BuildsId = 51;
	constexpr int32 HabitPlaces = 4;
	constexpr int32 MostLines = 7;

	TArray<GloamLifePages::FAddLines>& Adders()
	{
		static TArray<GloamLifePages::FAddLines> List;
		return List;
	}

	const TCHAR* TradeName(FName Trade)
	{
		// The ids of trades are plain words already; this only keeps a name of a later table from showing raw.
		static const FName Known[] = { FName(TEXT("Wayfinding")), FName(TEXT("Fieldcraft")), FName(TEXT("Salvaging")), FName(TEXT("Locks")), FName(TEXT("Bargaining")), FName(TEXT("Listening")) };
		static const TCHAR* const Words[] = { TEXT("finding ways"), TEXT("reading beasts"), TEXT("salvaging"), TEXT("locks"), TEXT("bargaining"), TEXT("listening") };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Known); ++Index) { if (Known[Index] == Trade) { return Words[Index]; } }
		return TEXT("");
	}

	class FLifePage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			// What was counted since the last save belongs to him too: the habits look at it.
			if (UGloamLifeHand* Hand = UGloamLifeHand::Get(Host)) { Hand->Flush(); }
			Read();
		}

		virtual int32 FirstFocus() const override { return Asks != GloamLifePages::EAsk::None ? CardsId : MarkBase; }
		virtual bool KeepsPlace() const override { return false; }

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (Id == CardsId) { Go(EGloamScreen::LifeCards); return; }
			if (Id == BuildsId) { Go(EGloamScreen::Builds); return; }
			if (Id >= MarkBase && Id < MarkBase + GloamLife::Marks().Num()) { TurnMark(Id - MarkBase); return; }
			if (Id >= HabitBase && Id < HabitBase + HabitPlaces) { AskHabit(Id - HabitBase); return; }
			if (Id == OriginId && Hero() && GloamLife::MayChooseOrigin(Hero()->Data())) { Accept(CardsId, bByPad); return; }
			Deny();
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Mark) { Go(EGloamScreen::Builds); }
			else if (Key == EGloamKey::Act) { if (Asks != GloamLifePages::EAsk::None) { Go(EGloamScreen::LifeCards); } else { Deny(); } }
		}

		virtual void Draw(FGloamGui& G) override
		{
			GloamHeroParts::Dark(G);
			const UGloamHero* Who = Hero();
			G.Heading(48.f, 34.f, Who ? FString::Printf(TEXT("The life of %s"), *Who->Data().HeroName) : FString(TEXT("A life")), 34.f);
			G.Rule(54.f, 100.f, 760.f);
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			const FGloamHeroSave& Data = Who->Data();
			DrawOrigin(G, Data, FSlateRect(48.f, 124.f, 640.f, 330.f));
			DrawHabits(G, Data, FSlateRect(48.f, 346.f, 640.f, 770.f));
			DrawScars(G, Data, FSlateRect(48.f, 786.f, 640.f, 988.f));
			DrawMarks(G, Data, FSlateRect(660.f, 124.f, 1360.f, 770.f));
			DrawTold(G, Data, FSlateRect(660.f, 786.f, 1360.f, 988.f));
			DrawMatters(G, FSlateRect(1380.f, 124.f, 1872.f, 562.f));
			DrawOthers(G, Data, FSlateRect(1380.f, 578.f, 1872.f, 804.f));
			G.Button(CardsId, FSlateRect(1380.f, 820.f, 1872.f, 896.f), CardsWord(), Asks != GloamLifePages::EAsk::None);
			G.Button(BuildsId, FSlateRect(1380.f, 912.f, 1872.f, 988.f), TEXT("Saved builds"));

			TArray<FGloamPrompt> Row;
			if (const TCHAR* Word = AcceptWord(G.Focus, Data)) { Row.Add({ EGloamKey::Accept, Word, 0.f, false }); }
			if (Asks != GloamLifePages::EAsk::None && G.Focus != CardsId) { Row.Add({ EGloamKey::Act, CardsWord() }); }
			if (G.Focus != BuildsId) { Row.Add({ EGloamKey::Mark, TEXT("Builds") }); }
			Row.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(Row);
		}

	private:
		bool AtHome() const { const AGloamGameMode* Delve = Mode(); return Delve && Delve->IsAtMooring(); }
		bool IsLent() const { const UGloamGameInstance* Owner = Game(); return !Owner || Owner->IsLent(); }

		void Read()
		{
			const UGloamHero* Who = Hero();
			Asks = Who && !IsLent() ? GloamLifePages::Next(Who->Data(), AtHome()) : GloamLifePages::EAsk::None;
			Matters = Who ? GloamLife::Matters(Who->Data()) : TArray<GloamLife::FMatter>();
			Lines = Who ? GloamLifePages::OtherLines(Who->Data()) : TArray<GloamLifePages::FLine>();
		}

		void Go(EGloamScreen Where)
		{
			UGloamUi* Screens = Ui();
			if (!Screens) { return; }
			if (Where == EGloamScreen::LifeCards && Asks == GloamLifePages::EAsk::None) { Deny(TEXT("Nothing is asked of you here.")); return; }
			Cue(EGloamCue::UiAccept);
			Screens->OpenScreen(Where);
		}

		FString CardsWord() const
		{
			switch (Asks)
			{
			case GloamLifePages::EAsk::Scar:   return TEXT("What the fall left");
			case GloamLifePages::EAsk::Origin: return TEXT("Where you come from");
			case GloamLifePages::EAsk::Habit:  return TEXT("Choose a habit");
			case GloamLifePages::EAsk::Memory: return TEXT("Something comes back");
			default:                           return TEXT("Nothing is asked now");
			}
		}

		const TCHAR* AcceptWord(int32 Focus, const FGloamHeroSave& Data) const
		{
			if (Focus == CardsId) { return Asks != GloamLifePages::EAsk::None ? TEXT("Look") : nullptr; }
			if (Focus == BuildsId) { return TEXT("Open"); }
			if (Focus >= MarkBase && Focus < MarkBase + GloamLife::Marks().Num())
			{
				const GloamLife::FMark& Row = GloamLife::Marks()[Focus - MarkBase];
				if (!GloamLife::IsOpen(Data, Row)) { return nullptr; }
				return GloamLife::SideOf(Data, Row.Id) == 0 ? TEXT("Choose a side") : TEXT("Turn it");
			}
			if (Focus >= HabitBase && Focus < HabitBase + HabitPlaces) { return Data.Level >= GloamLife::HabitLevels[Focus - HabitBase] ? TEXT("Another habit") : nullptr; }
			return nullptr;
		}

		// ---- What A does

		void TurnMark(int32 Index)
		{
			UGloamHero* Who = Hero();
			if (!Who || IsLent()) { Deny(); return; }
			const GloamLife::FMark& Row = GloamLife::Marks()[Index];
			if (!GloamLife::IsOpen(Who->Data(), Row)) { Deny(FString::Printf(TEXT("It opens with %d points of your own in %s."), Row.Points, *GloamRules::AttributeName(Row.Attribute).ToString())); return; }
			const bool bHome = AtHome();
			TArray<FGloamChoice> Choices;
			FString Body;
			for (const int32 Side : { GloamLife::Fighting, GloamLife::Outside })
			{
				const FGloamLifeRow& One = Row.Sides[Side - 1];
				const FText Why = GloamLife::WhyNot(Who->Data(), Row.Id, Side, bHome);
				Body += FString::Printf(TEXT("%s: %s.%s\n"), *One.Name.ToString(), *One.Gift.ToString(), Why.IsEmpty() ? TEXT("") : *(TEXT(" (") + Why.ToString() + TEXT(")")));
				if (!Why.IsEmpty()) { continue; }
				Choices.Add({ One.Name.ToString(), [this, Index, Side, bHome]()
				{
					UGloamHero* Again = Hero();
					const FName Id = GloamLife::Marks()[Index].Id;
					if (!Again || !Again->Change([Id, Side, bHome](FGloamHeroSave& Data) { return GloamLife::Turn(Data, Id, Side, bHome); })) { Deny(); return; }
					Cue(EGloamCue::MasteryGained);
					if (UGloamGameInstance* Owner = Game()) { Owner->SaveHero(false); }
					Read();
				} });
			}
			if (Choices.Num() == 0) { Deny(bHome ? TEXT("There is no other side to turn to yet.") : TEXT("A mark is turned at the Mooring.")); return; }
			Choices.Add({ TEXT("Leave it"), nullptr });
			Ask(FString::Printf(TEXT("%s, %d points"), *GloamRules::AttributeName(Row.Attribute).ToString(), Row.Points), Body.TrimEnd(), MoveTemp(Choices));
		}

		// Round six, the vows: whoever has three knots in his cord may untie them instead of paying.
		void AskKnots(int32 Level, int32 Cost)
		{
			const auto Show = [this, Level](bool bKnots)
			{
				UGloamHero* Again = Hero();
				if (!Again || !Again->Change([Level, bKnots](FGloamHeroSave& Data) { return bKnots ? GloamVows::PayHabit(Data, Level) : GloamLife::ChangeHabit(Data, Level); }))
				{
					Deny(Again && !bKnots && Again->Data().Filings < GloamLife::ChangePrice(Again->Data()) ? FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(GloamLife::ChangePrice(Again->Data()))) : FString(TEXT("Something else has to be answered first.")));
					return;
				}
				Read();
				Go(EGloamScreen::LifeCards);
			};
			Ask(TEXT("Grow another habit?"), FString::Printf(TEXT("Three knots of your cord, or %s: then three others are shown for this place. The one you have stays until you take one of them."), *GloamWords::Filings(Cost)),
				{ { TEXT("Untie three knots"), [Show]() { Show(true); } }, { TEXT("Pay filings"), [Show]() { Show(false); } }, { TEXT("Keep it"), nullptr } });
		}

		void AskHabit(int32 Place)
		{
			UGloamHero* Who = Hero();
			if (!Who || IsLent()) { Deny(); return; }
			const int32 Level = GloamLife::HabitLevels[Place];
			if (Who->Data().Level < Level) { Deny(FString::Printf(TEXT("A habit takes until level %d to grow."), Level)); return; }
			if (!AtHome()) { Deny(TEXT("Habits are changed at the Mooring.")); return; }
			if (Asks == GloamLifePages::EAsk::Habit) { Go(EGloamScreen::LifeCards); return; }
			const int32 Cost = GloamLife::ChangePrice(Who->Data());
			if (GloamVows::MayPayHabit(Who->Data())) { AskKnots(Level, Cost); return; }
			if (Who->Data().Filings < Cost) { Deny(FString::Printf(TEXT("It costs %s."), *GloamWords::Filings(Cost))); return; }
			Ask(TEXT("Grow another habit?"), FString::Printf(TEXT("For %s three others are shown for this place. The one you have stays until you take one of them."), *GloamWords::Filings(Cost)),
				{ { TEXT("Show me"), [this, Level]()
				{
					UGloamHero* Again = Hero();
					if (!Again || !Again->Change([Level](FGloamHeroSave& Data) { return GloamLife::ChangeHabit(Data, Level); })) { Deny(TEXT("Something else has to be answered first.")); return; }
					Read();
					Go(EGloamScreen::LifeCards);
				} }, { TEXT("Keep it"), nullptr } });
		}

		// ---- Drawing

		static void Title(FGloamGui& G, const FSlateRect& R, const FString& Name, const FString& Side = FString())
		{
			G.Fit(FSlateRect(R.Left + 28.f, R.Top + 12.f, R.Right - 28.f, R.Top + 46.f), Name, 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			if (!Side.IsEmpty()) { G.Fit(FSlateRect(R.Left + 28.f, R.Top + 12.f, R.Right - 28.f, R.Top + 46.f), Side, 18.f, InkDim, EGloamAlign::Right); }
		}

		void DrawOrigin(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Hot(OriginId, R);
			const bool bLit = G.Is(OriginId);
			G.Plate(R, bLit ? Lit : GloamStyle::Plate, bLit ? Brass : BrassDim, 22.f, CutTL | CutBR);
			const FGloamLifeRow* Row = GloamLife::Origin(Data.Life.Origin);
			const FSlateRect Art = Box(R.Left + 28.f, R.Top + 28.f, 132.f, 132.f);
			const float X = Art.Right + 24.f;
			const float Right = R.Right - 28.f;
			if (Row)
			{
				GloamLifePages::Picture(G, *Row, Art);
				G.Fit(FSlateRect(X, R.Top + 22.f, Right, R.Top + 64.f), Row->Name.ToString(), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				G.ParaIn(FSlateRect(X, R.Top + 68.f, Right, R.Top + 128.f), Row->Gift.ToString(), 19.f, Ink);
				G.ParaIn(FSlateRect(X, R.Top + 130.f, Right, R.Bottom - 16.f), Row->Price.ToString(), 18.f, Worse);
			}
			else
			{
				G.Plate(Art, Night, BrassDim, 16.f, CutTL | CutBR);
				G.Fit(Art, TEXT("?"), 60.f, InkDim, EGloamAlign::Centre, EGloamFace::Bold);
				G.Fit(FSlateRect(X, R.Top + 22.f, Right, R.Top + 64.f), TEXT("Where from?"), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				G.ParaIn(FSlateRect(X, R.Top + 72.f, Right, R.Bottom - 16.f), TEXT("Nobody has asked you yet. At the Mooring somebody will."), 19.f, Ink);
			}
			if (bLit) { G.FocusFrame(R, 24.f); }
		}

		void DrawHabits(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
			Title(G, R, TEXT("Habits"), TEXT("one more at 5, 15, 25 and 35"));
			constexpr float High = 89.f;
			for (int32 Index = 0; Index < HabitPlaces; ++Index)
			{
				const int32 Level = GloamLife::HabitLevels[Index];
				const FSlateRect Line = Box(R.Left + 16.f, R.Top + 51.f + Index * (High + 4.f), R.Right - R.Left - 32.f, High);
				const int32 Id = HabitBase + Index;
				G.Hot(Id, Line);
				const bool bLit = G.Is(Id);
				G.Plate(Line, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
				const GloamLife::FHabit* Row = GloamLife::Habit(GloamLife::HabitAt(Data, Level));
				const float X = Line.Left + 86.f;
				const float Right = Line.Right - 16.f;
				if (Row)
				{
					GloamLifePages::Picture(G, *Row, Box(Line.Left + 10.f, Line.Top + 10.f, 68.f, 68.f));
					G.Fit(FSlateRect(X, Line.Top + 5.f, Right, Line.Top + 33.f), Row->Name.ToString(), 21.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
					G.ParaIn(FSlateRect(X, Line.Top + 34.f, Right, Line.Bottom - 3.f), Row->Gift.ToString(), 18.f, Ink);
				}
				else
				{
					const bool bGrown = Data.Level >= Level;
					G.Fit(Box(Line.Left + 10.f, Line.Top + 10.f, 68.f, 68.f), FString::FromInt(Level), 30.f, bGrown ? Brass : BrassDim, EGloamAlign::Centre, EGloamFace::Bold);
					G.Fit(FSlateRect(X, Line.Top, Right, Line.Bottom), bGrown ? FString(TEXT("No habit here")) : FString::Printf(TEXT("Grows at level %d"), Level), 20.f, InkDim);
				}
				if (bLit) { G.FocusFrame(Line, 14.f); }
			}
		}

		void DrawScars(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
			Title(G, R, TEXT("Scars"), FString::Printf(TEXT("%d of %d"), Data.Life.Scars.Num(), GloamLife::MostScars));
			const float Wide = (R.Right - R.Left - 40.f) / GloamLife::MostScars;
			for (int32 Index = 0; Index < GloamLife::MostScars; ++Index)
			{
				const FSlateRect Cell = Box(R.Left + 20.f + Index * Wide, R.Top + 56.f, Wide - 8.f, 132.f);
				const GloamLife::FScar* Row = Data.Life.Scars.IsValidIndex(Index) ? GloamLife::Scar(Data.Life.Scars[Index].Scar) : nullptr;
				const int32 Id = ScarBase + Index;
				if (Row) { G.Hot(Id, Cell); }
				const bool bLit = Row && G.Is(Id);
				G.Plate(Cell, bLit ? Lit : Row ? Raised : Night, bLit ? Brass : BrassDim, 10.f, CutTL | CutBR);
				if (!Row) { continue; }
				GloamLifePages::Picture(G, *Row, Box(Cell.Left + (Wide - 8.f - 66.f) * 0.5f, Cell.Top + 8.f, 66.f, 66.f));
				G.ParaIn(FSlateRect(Cell.Left + 3.f, Cell.Top + 78.f, Cell.Right - 2.f, Cell.Bottom - 2.f), Row->Name.ToString(), 16.f, Ink, EGloamFace::Body, 12.f);
				if (bLit) { G.FocusFrame(Cell, 12.f); }
			}
		}

		void DrawMarks(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
			Title(G, R, TEXT("Marks"), TEXT("20, 40 and 70 points of your own in one attribute"));
			const TArray<GloamLife::FMark>& Rows = GloamLife::Marks();
			constexpr int32 Across = UE_ARRAY_COUNT(GloamLife::MarkPoints);
			constexpr float High = 142.f;
			const float Wide = (R.Right - R.Left - 48.f) / Across;
			for (int32 Index = 0; Index < Rows.Num(); ++Index)
			{
				const GloamLife::FMark& Row = Rows[Index];
				const int32 Line = Index / Across;
				const float Top = R.Top + 56.f + Line * (High + 5.f);
				const FSlateRect Cell = Box(R.Left + 24.f + (Index % Across) * Wide, Top + 30.f, Wide - 8.f, High - 32.f);
				const int32 Mine = GloamLife::Spent(Data, Row.Attribute);
				if (Index % Across == 0)
				{
					G.Fit(Box(R.Left + 28.f, Top, 320.f, 28.f), FString::Printf(TEXT("%s %d"), *GloamRules::AttributeName(Row.Attribute).ToString(), Mine), 18.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
					const FSlateRect Bar = Box(R.Left + 300.f, Top + 12.f, R.Right - R.Left - 332.f, 6.f);
					G.Rect(Bar, Night);
					const float Share = FMath::Clamp(static_cast<float>(Mine) / GloamLife::MarkPoints[Across - 1], 0.f, 1.f);
					G.Rect(FSlateRect(Bar.Left, Bar.Top, FMath::Lerp(Bar.Left, Bar.Right, Share), Bar.Bottom), Brass);
				}
				const int32 Id = MarkBase + Index;
				G.Hot(Id, Cell);
				const bool bLit = G.Is(Id);
				const bool bOpen = Mine >= Row.Points;
				const int32 Side = GloamLife::SideOf(Data, Row.Id);
				G.Plate(Cell, bLit ? Lit : bOpen ? Raised : Night, bLit || (bOpen && Side == 0) ? Brass : BrassDim, 12.f, CutTL | CutBR);
				if (Side > 0)
				{
					GloamLifePages::Picture(G, Row.Sides[Side - 1], Box(Cell.Left + 10.f, Cell.Top + 20.f, 70.f, 70.f));
					G.ParaIn(FSlateRect(Cell.Left + 90.f, Cell.Top + 16.f, Cell.Right - 10.f, Cell.Top + 72.f), Row.Sides[Side - 1].Name.ToString(), 19.f, Amber, EGloamFace::Bold);
					G.Fit(FSlateRect(Cell.Left + 90.f, Cell.Top + 74.f, Cell.Right - 10.f, Cell.Bottom - 8.f), Side == GloamLife::Fighting ? TEXT("in a fight") : TEXT("outside"), 16.f, InkDim);
				}
				else if (bOpen) { G.Fit(Cell, TEXT("Choose a side"), 20.f, WithAlpha(Amber, G.Pulse()), EGloamAlign::Centre, EGloamFace::Bold); }
				else { G.Fit(Cell, FString::Printf(TEXT("at %d"), Row.Points), 20.f, InkDim, EGloamAlign::Centre); }
				if (bLit) { G.FocusFrame(Cell, 14.f); }
			}
		}

		// What lies under the choice, in full.
		void DrawTold(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, Brass, 22.f, CutTL | CutBR);
			FString Name;
			FString Gift;
			FString Price;
			const auto Take = [&](const FGloamLifeRow& Row)
			{
				Name = Row.Name.ToString();
				Gift = Row.Gift.ToString();
				Price = Row.Price.ToString();
				const FText Later = GloamLife::Tells(Row);
				if (!Later.IsEmpty()) { Price += TEXT(". ") + Later.ToString(); }
			};
			const int32 Id = G.Focus;
			if (Id >= MarkBase && Id < MarkBase + GloamLife::Marks().Num())
			{
				const GloamLife::FMark& Row = GloamLife::Marks()[Id - MarkBase];
				Name = FString::Printf(TEXT("%s or %s"), *Row.Sides[0].Name.ToString(), *Row.Sides[1].Name.ToString());
				const auto Told = [](const TCHAR* Where, const FGloamLifeRow& One)
				{
					const FText Later = GloamLife::Tells(One);
					return FString::Printf(TEXT("%s: %s.%s"), Where, *One.Gift.ToString(), Later.IsEmpty() ? TEXT("") : *(TEXT(" ") + Later.ToString()));
				};
				Gift = Told(TEXT("In a fight"), Row.Sides[0]);
				Price = Told(TEXT("Outside"), Row.Sides[1]);
				G.Fit(FSlateRect(R.Left + 28.f, R.Top + 14.f, R.Right - 28.f, R.Top + 52.f), Name, 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				const int32 Side = GloamLife::SideOf(Data, Row.Id);
				G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 58.f, R.Right - 28.f, R.Top + 124.f), Gift, 20.f, Side == GloamLife::Fighting ? Amber : Ink);
				G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 128.f, R.Right - 28.f, R.Bottom - 12.f), Price, 20.f, Side == GloamLife::Outside ? Amber : Ink);
				return;
			}
			if (Id == OriginId) { if (const FGloamLifeRow* Row = GloamLife::Origin(Data.Life.Origin)) { Take(*Row); } }
			else if (Id >= HabitBase && Id < HabitBase + HabitPlaces) { if (const GloamLife::FHabit* Row = GloamLife::Habit(GloamLife::HabitAt(Data, GloamLife::HabitLevels[Id - HabitBase]))) { Take(*Row); } }
			else if (Data.Life.Scars.IsValidIndex(Id - ScarBase))
			{
				const FGloamLifeScar& One = Data.Life.Scars[Id - ScarBase];
				if (const GloamLife::FScar* Row = GloamLife::Scar(One.Scar)) { Take(*Row); }
				Name += One.From.IsEmpty() ? FString::Printf(TEXT(", from floor %d"), One.Floor) : FString::Printf(TEXT(", by %s on floor %d"), *One.From, One.Floor);
			}
			if (Name.IsEmpty())
			{
				G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 24.f, R.Right - 28.f, R.Bottom - 16.f),
					TEXT("Habits grow from how you play. Marks grow from your attributes. Scars come from falls, and none of them is only bad."), 20.f, InkDim);
				return;
			}
			G.Fit(FSlateRect(R.Left + 28.f, R.Top + 14.f, R.Right - 28.f, R.Top + 52.f), Name, 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 58.f, R.Right - 28.f, R.Top + 124.f), Gift, 20.f, Teal);
			G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 128.f, R.Right - 28.f, R.Bottom - 12.f), Price, 20.f, Worse);
		}

		void DrawMatters(FGloamGui& G, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
			Title(G, R, TEXT("What waits"));
			if (Matters.Num() == 0) { G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 60.f, R.Right - 28.f, R.Bottom - 20.f), TEXT("Nothing. You may simply go down."), 20.f, InkDim); return; }
			float Y = R.Top + 58.f;
			for (const GloamLife::FMatter& Each : Matters)
			{
				G.Disc(FVector2f(R.Left + 36.f, Y + 16.f), 5.f, Amber);
				G.Fit(FSlateRect(R.Left + 54.f, Y + 2.f, R.Right - 24.f, Y + 30.f), Each.Line.ToString(), 19.f, Ink);
				G.Fit(FSlateRect(R.Left + 54.f, Y + 30.f, R.Right - 24.f, Y + 54.f), Each.Where.ToString(), 16.f, InkDim);
				Y += 72.f;
			}
		}

		void DrawOthers(FGloamGui& G, const FGloamHeroSave& Data, const FSlateRect& R)
		{
			G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
			Title(G, R, TEXT("And besides"));
			const float Step = Lines.Num() >= MostLines ? 23.f : 28.f;          // seven lines still fit the plate
			float Y = R.Top + (Lines.Num() >= MostLines ? 50.f : 54.f);
			for (int32 Index = 0; Index < Lines.Num() && Index < MostLines; ++Index)
			{
				G.Fit(FSlateRect(R.Left + 28.f, Y, R.Left + 140.f, Y + 27.f), Lines[Index].Name.ToString(), 17.f, InkDim);
				G.Fit(FSlateRect(R.Left + 148.f, Y, R.Right - 24.f, Y + 27.f), Lines[Index].Value.ToString(), 18.f, Ink);
				Y += Step;
			}
		}

		GloamLifePages::EAsk Asks = GloamLifePages::EAsk::None;
		TArray<GloamLife::FMatter> Matters;
		TArray<GloamLifePages::FLine> Lines;
	};
}

GloamLifePages::EAsk GloamLifePages::Next(const FGloamHeroSave& Hero, bool bAtMooring)
{
	if (GloamLife::MayTakeScar(Hero)) { return EAsk::Scar; }
	if (!bAtMooring) { return EAsk::None; }
	if (GloamLife::MayChooseOrigin(Hero)) { return EAsk::Origin; }
	// Cards that lie on the table are a question too: a habit that is being changed is not due.
	if (GloamLife::HabitDue(Hero) > 0 || Hero.Life.HabitCards.Cards.Num() > 0) { return EAsk::Habit; }
	return GloamLife::MemoryDue(Hero) > 0 ? EAsk::Memory : EAsk::None;
}

void GloamLifePages::Picture(FGloamGui& G, const FGloamLifeRow& Row, const FSlateRect& R, float A)
{
	using namespace GloamStyle;
	const FName Icon(*(FString(TEXT("T_Icon_Life_")) + Row.Id.ToString()));
	G.Plate(R, WithAlpha(Night, A), WithAlpha(BrassDim, A), 10.f, CutTL | CutBR);
	if (G.HasPicture(Icon)) { G.Picture(Icon, FString(), R, Brass, A); return; }
	// Until there is a picture: the first letters of its two first words, which nobody mistakes for a broken icon.
	FString Letters;
	TArray<FString> Words;
	Row.Name.ToString().ParseIntoArray(Words, TEXT(" "));
	for (const FString& Word : Words) { if (Letters.Len() < 2 && Word.Len() > 0) { Letters += Word.Left(1).ToUpper(); } }
	G.Fit(R, Letters, (R.Bottom - R.Top) * 0.42f, WithAlpha(Brass, A), EGloamAlign::Centre, EGloamFace::Bold);
}

void GloamLifePages::AlsoShow(FAddLines Who) { if (Who) { GloamLifePageLocal::Adders().AddUnique(Who); } }

FString GloamLifePages::TradesLine(FName Origin)
{
	FString Out;
	for (const FName Each : GloamLife::TradesOf(Origin))
	{
		const FString Word = GloamLifePageLocal::TradeName(Each);
		if (!Word.IsEmpty()) { Out += (Out.IsEmpty() ? TEXT("") : TEXT(", ")) + Word; }
	}
	return Out;
}

TArray<GloamLifePages::FLine> GloamLifePages::OtherLines(const FGloamHeroSave& Hero)
{
	TArray<FLine> Out;
	const auto Put = [&Out](const TCHAR* Name, const FString& Value)
	{
		FLine One;
		One.Name = FText::FromString(Name);
		One.Value = FText::FromString(Value);
		Out.Add(One);
	};
	const FString Trades = TradesLine(Hero.Life.Origin);
	if (!Trades.IsEmpty()) { Put(TEXT("Knows about"), Trades); }
	int32 Memories = 0;
	for (const TPair<int32, FName>& Pair : Hero.Life.Memories)
	{
		if (const FGloamLifeRow* Row = GloamLife::Find(Pair.Value); Row && Memories < 3) { Put(Memories == 0 ? TEXT("Remembers") : TEXT(""), Row->Name.ToString()); ++Memories; }
	}
	Put(TEXT("Falls"), FString::FromInt(Hero.Deaths));
	for (const FAddLines Each : GloamLifePageLocal::Adders()) { Each(Hero, Out); }
	return Out;
}

TSharedPtr<FGloamPage> MakeGloamLifePage() { return MakeShared<GloamLifePageLocal::FLifePage>(); }
