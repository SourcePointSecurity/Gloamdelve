// What the people of the Mooring offer: Orla's bell and tide, her contracts, and Tobit's stash.
// Bram's bench and Marrow's sacks are the bench and trader pages; Pell's wheel is in GloamLensScreens.cpp.
#include "Ui/GloamHeroParts.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamStash.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDaily.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFirsts.h"
#include "GloamUi.h"
#include "Ui/GloamErrandPage.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamVowsPage.h"
#include "Ui/GloamWords.h"

namespace GloamMooringScreensLocal
{
	using namespace GloamStyle;
	using namespace GloamHeroParts;

	bool AtHome(const AGloamGameMode* Delve) { return Delve && Delve->IsAtMooring(); }

	// ------------------------------------------------------------ The bell

	class FBellPage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			TwistToday = GloamDaily::PlanOf(GloamDaily::Today()).Twist;
			Landings.Reset();
			const UGloamHero* Who = Hero();
			const AGloamGameMode* Delve = Mode();
			if (!Who || !Delve) { return; }
			for (int32 Floor = Who->Data().DeepestFloor; Floor >= 1; --Floor)
			{
				if (Floor != Who->Data().CurrentFloor && Delve->MayTravelTo(Floor)) { Landings.Add(Floor); }
			}
		}

		virtual int32 FirstFocus() const override { return CurrentId; }

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (bByPad && Id >= LandingBase) { List.Show((Id - LandingBase) * RowStep, (Id - LandingBase) * RowStep + RowHigh, ListHigh()); }
		}

		virtual void Scroll(float Amount) override { List.By(Amount); }

		virtual void Draw(FGloamGui& G) override
		{
			Dark(G);
			const UGloamHero* Who = Hero();
			KeeperHeading(G, EGloamFolk::Orla, TEXT("The Diving Bell"), AtHome(Mode()));
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			const FGloamHeroSave& Life = Who->Data();
			DrawWhere(G, Life);
			DrawTide(G, Life);
			if (HasTide()) { DrawOmens(G, Life); }

			TArray<FGloamPrompt> Row;
			if (G.Focus == TideId) { Row.Add({ EGloamKey::Left, TEXT("Change the tide"), 0.f, false }); }
			else { Row.Add({ EGloamKey::Accept, G.Focus == ContractsId ? TEXT("Look at them") : G.Focus == DailyId ? TEXT("Look at the day") : G.Focus == VowId ? TEXT("Look at it") : TEXT("Go down"), 0.f, false }); }
			if (HasTide()) { Row.Add({ EGloamKey::Prev, TEXT("Lower tide") }); Row.Add({ EGloamKey::Next, TEXT("Higher tide") }); }
			if (HasVows()) { Row.Add({ EGloamKey::Act, TEXT("A vow") }); }
			if (HasContracts()) { Row.Add({ EGloamKey::Mark, TEXT("Contracts") }); }
			Row.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(Row);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			const UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (Id == CurrentId) { Ring(Who->Data().CurrentFloor); }
			else if (Id == DailyId) { Cue(EGloamCue::UiAccept); if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::Daily); } }
			else if (Id == VowId) { ToVows(); }
			else if (Landings.IsValidIndex(Id - LandingBase)) { Ring(Landings[Id - LandingBase]); }
			else if (Id == ContractsId) { ToContracts(); }
			else if (Id == TideId) { ChangeTide(1); }
			else if (Id >= NotchBase && Id <= NotchBase + GloamConst::MaxTide) { ChangeTide(Id - NotchBase - Who->Tide()); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Prev && HasTide()) { ChangeTide(-1); }
			else if (Key == EGloamKey::Next && HasTide()) { ChangeTide(1); }
			else if (Key == EGloamKey::Act && HasVows()) { ToVows(); }
			else if (Key == EGloamKey::Mark && HasContracts()) { ToContracts(); }
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (Id != TideId) { return false; }
			if (Direction == EGloamKey::Left)
			{
				const UGloamHero* Who = Hero();
				if (!Who || Who->Tide() <= 0) { return false; }        // at the low end the stick leads back to the landings
				ChangeTide(-1);
				return true;
			}
			if (Direction == EGloamKey::Right) { ChangeTide(1); return true; }
			return false;
		}

	private:
		enum : int32 { CurrentId = 1, TideId = 2, ContractsId = 3, DailyId = 4, VowId = 5, NotchBase = 50, LandingBase = 100 };
		static constexpr float RowStep = 84.f;
		static constexpr float RowHigh = 74.f;
		// The list of landings begins lower once the button for the vows stands above it.
		float ListTop() const { return HasVows() ? 488.f : 402.f; }
		float ListHigh() const { return 964.f - ListTop(); }

		static FString PlaceName(const FGloamHeroSave& Life, int32 Floor)
		{
			const FString Name = GloamRules::BiomeName(GloamChart::BiomeAt(Life, Floor)).ToString();
			return Floor % GloamConst::BossEvery == 0 ? Name + TEXT(", a boss") : Name;
		}

		void Ring(int32 Floor)
		{
			UGloamUi* Screens = Ui();
			AGloamGameMode* Delve = Mode();
			if (!Screens || !Delve) { return; }
			if (!Delve->MayTravelTo(Floor)) { Deny(TEXT("The bell does not go there.")); return; }
			Cue(EGloamCue::BellTravel);
			Screens->CloseScreen();
			Delve->TravelTo(Floor);
		}

		void ToVows()
		{
			Cue(EGloamCue::UiAccept);
			if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::Vows); }
		}

		void ToContracts()
		{
			Cue(EGloamCue::UiAccept);
			if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::Contracts); }
		}

		void ChangeTide(int32 By)
		{
			UGloamHero* Who = Hero();
			if (!Who || By == 0) { return; }
			const int32 Wanted = FMath::Clamp(Who->Tide() + By, 0, GloamConst::MaxTide);
			if (Wanted == Who->Tide()) { Deny(); return; }
			if (Wanted > Who->Data().OpenTide)
			{
				Deny(FString::Printf(TEXT("Tide %d opens when a boss is beaten at tide %d."), Who->Data().OpenTide + 1, Who->Data().OpenTide));
				return;
			}
			if (Who->SetTide(Wanted)) { Cue(EGloamCue::OmenToll); }
			else { Deny(); }
		}

		void DrawWhere(FGloamGui& G, const FGloamHeroSave& Life)
		{
			G.Fit(Box(48.f, 120.f, 520.f, 38.f), TEXT("Where to"), 24.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			G.Button(CurrentId, Box(48.f, 164.f, 520.f, 104.f), FString::Printf(TEXT("Floor %d"), Life.CurrentFloor), true, PlaceName(Life, Life.CurrentFloor), 0.f, EGloamAlign::Left);
			{
				const bool bMay = GloamDaily::MayDive(Life);
				G.Button(DailyId, Box(48.f, 280.f, 520.f, 74.f), TEXT("Today's Dive"), bMay, bMay ? GloamDaily::TwistName(TwistToday).ToString() : FString::Printf(TEXT("from level %d on"), GloamDaily::FromLevel), 0.f, EGloamAlign::Left);
			}
			if (const UGloamHero* Who = HasVows() ? Hero() : nullptr)
			{
				const GloamVowsPage::FDoor Vow = GloamVowsPage::Door(*Who);
				const FSlateRect Seat = Box(48.f, 366.f, 520.f, 74.f);
				G.Button(VowId, Seat, TEXT("A vow"), true, Vow.Under, 0.f, EGloamAlign::Left);
				if (Vow.bCalls) { G.Disc(FVector2f(Seat.Right - 30.f, Seat.Top + 37.f), 8.f, WithAlpha(Amber, G.Pulse())); }
			}
			G.Fit(Box(48.f, ListTop() - 40.f, 520.f, 32.f), Landings.Num() > 0 ? TEXT("Or an earlier landing") : TEXT("Every fifth floor you reach becomes a landing."), 18.f, InkDim);
			const FSlateRect View(40.f, ListTop(), 576.f, ListTop() + ListHigh());
			G.BeginScroll(View);
			for (int32 i = 0; i < Landings.Num(); ++i)
			{
				const float Y = ListTop() + 4.f + i * RowStep - List.Now;
				if (Y + RowHigh < View.Top - 4.f * RowStep || Y > View.Bottom + 4.f * RowStep) { continue; }     // a few beyond the edge stay, for the pad
				const FSlateRect R = Box(48.f, Y, 520.f, RowHigh);
				G.Hot(LandingBase + i, R);
				const bool bLit = G.Is(LandingBase + i);
				G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 12.f, CutTL | CutBR);
				G.Fit(FSlateRect(R.Left + 22.f, R.Top, R.Left + 170.f, R.Bottom), FString::Printf(TEXT("Floor %d"), Landings[i]), 21.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(FSlateRect(R.Left + 176.f, R.Top, R.Right - 18.f, R.Bottom), PlaceName(Life, Landings[i]), 18.f, InkDim);
				if (bLit) { G.FocusFrame(R, 14.f); }
			}
			G.EndScroll(View, List, Landings.Num() * RowStep);
		}

		// A new player hears of these three later (Rules/GloamFirsts.h). Until then the bell only asks where to.
		bool HasTide() const { return GloamFirsts::IsHere(Mode(), EGloamFirst::Tide); }
		bool HasContracts() const { return GloamFirsts::IsHere(Mode(), EGloamFirst::Contracts); }
		bool HasVows() const { return GloamFirsts::IsHere(Mode(), EGloamFirst::Vows); }

		void DrawTide(FGloamGui& G, const FGloamHeroSave& Life)
		{
			if (!HasTide())
			{
				if (!HasContracts()) { return; }
				G.Plate(FSlateRect(612.f, 652.f, 1184.f, 990.f), GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
				DrawContracts(G, Life, 642.f, 512.f);
				return;
			}
			const FSlateRect R(612.f, 120.f, 1184.f, 990.f);
			G.Plate(R, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			const float X = R.Left + 30.f;
			const float Room = R.Right - R.Left - 60.f;
			const int32 Tide = Life.Tide;

			// The whole gauge is one box for the pad; the mouse can take a notch.
			const FSlateRect Seat(X - 10.f, 136.f, X + Room + 10.f, 356.f);
			G.Hot(TideId, Seat);
			const bool bLit = G.Is(TideId);
			if (bLit) { G.Plate(Seat, Lit, Brass, 16.f, CutTL | CutBR); }
			G.Fit(FSlateRect(X, 146.f, X + Room, 202.f), FString::Printf(TEXT("Tide %d"), Tide), 38.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(X + 180.f, 156.f, X + Room, 196.f), Tide == 0 ? TEXT("still water") : Tide >= GloamConst::MaxTide ? TEXT("the highest there is") : TEXT("the deep leans in"), 19.f, InkDim, EGloamAlign::Right);
			const float NotchWide = Room / (GloamConst::MaxTide + 1);
			for (int32 i = 0; i <= GloamConst::MaxTide; ++i)
			{
				const bool bOpen = i <= Life.OpenTide;
				const float Tall = 34.f + 7.f * i;
				const FSlateRect Notch(X + i * NotchWide + 3.f, 334.f - Tall, X + (i + 1) * NotchWide - 3.f, 334.f);
				G.Hot(NotchBase + i, FSlateRect(Notch.Left, 220.f, Notch.Right, 346.f), 0.f, true);
				const FLinearColor Water = FMath::Lerp(FLinearColor(0.05f, 0.28f, 0.34f), FLinearColor(0.10f, 0.55f, 0.85f), static_cast<float>(i) / GloamConst::MaxTide);
				G.Plate(Notch, i <= Tide ? Water : bOpen ? FLinearColor(0.03f, 0.06f, 0.07f) : Night, i == Tide ? Amber : bOpen ? Brass : BrassDim, 5.f, CutTL | CutTR, i == Tide ? 3.f : 1.5f);
				if (bOpen) { G.Fit(FSlateRect(Notch.Left, Notch.Bottom - 30.f, Notch.Right, Notch.Bottom - 2.f), FString::FromInt(i), 17.f, i == Tide ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold); }
				else { G.Lock(FVector2f(MidOf(Notch).X, Notch.Bottom - 17.f), 16.f, InkDim); }
			}
			if (bLit) { G.FocusFrame(Seat, 18.f); }

			// What the water does. Every figure is the rules' own, against still water.
			struct FEffect { const TCHAR* Name; float Share; bool bGood; };
			const FEffect Effects[] = {
				{ TEXT("Health of foes"), GloamRules::TideHealth(Tide) - GloamRules::TideHealth(0), false },
				{ TEXT("Damage of foes"), GloamRules::TideDamage(Tide) - GloamRules::TideDamage(0), false },
				{ TEXT("Experience"), GloamRules::TideXp(Tide) - GloamRules::TideXp(0), true },
				{ TEXT("Luck"), GloamRules::TideLuck(Tide) - GloamRules::TideLuck(0), true } };
			float Y = 378.f;
			for (const FEffect& One : Effects)
			{
				const bool bSame = FMath::Abs(One.Share) < 0.0005f;
				ChangeArrow(G, FVector2f(X + 10.f, Y + 21.f), 8.f, bSame ? 0.f : One.bGood ? 1.f : -1.f);
				G.Fit(FSlateRect(X + 32.f, Y, X + 330.f, Y + 42.f), One.Name, 21.f, Ink);
				G.Fit(FSlateRect(X + 330.f, Y, X + Room, Y + 42.f), bSame ? FString(TEXT("as always")) : TEXT("+") + Percent(One.Share), 22.f, bSame ? InkDim : One.bGood ? Teal : Worse, EGloamAlign::Right, EGloamFace::Bold);
				Y += 44.f;
			}
			Y += 10.f;
			const FString Next = Life.OpenTide >= GloamConst::MaxTide ? FString(TEXT("Every tide is open to you."))
				: FString::Printf(TEXT("Beat a boss at tide %d and tide %d opens. The tide can be lowered again at any time."), Life.OpenTide, Life.OpenTide + 1);
			G.Para(X, Y, Room, Next, 18.f, InkDim, 3);
			if (HasContracts()) { DrawContracts(G, Life, X, Room); }
		}

		// The way to the contracts, with where they stand.
		void DrawContracts(FGloamGui& G, const FGloamHeroSave& Life, float X, float Room)
		{
			int32 Done = 0;
			for (const FGloamContractState& One : Life.Contracts) { Done += One.IsDone() ? 1 : 0; }
			G.Rule(X + 5.f, 672.f, Room);
			for (int32 i = 0; i < FMath::Min(3, Life.Contracts.Num()); ++i)
			{
				const FGloamContractState& One = Life.Contracts[i];
				const float Top = 686.f + i * 62.f;
				ContractPicture(G, One, Box(X, Top, 52.f, 52.f));
				G.Fit(FSlateRect(X + 66.f, Top, X + Room, Top + 52.f), GloamRules::ContractLine(One).ToString(), 18.f, One.IsDone() ? Teal : Ink);
			}
			G.Button(ContractsId, Box(X, 886.f, Room, 82.f), TEXT("Contracts"), true, Done == 0 ? FString(TEXT("three things Orla would pay for")) : Done == 1 ? FString(TEXT("one is done, take the reward")) : FString::Printf(TEXT("%d are done, take the rewards"), Done));
		}

		void DrawOmens(FGloamGui& G, const FGloamHeroSave& Life)
		{
			const FSlateRect R(1220.f, 120.f, 1872.f, 990.f);
			G.Plate(R, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
			// How many hang over a floor at this tide. Any floor without a boss tells; which ones they are is only known below.
			const int32 Sample = Life.CurrentFloor % GloamConst::BossEvery == 0 ? Life.CurrentFloor + 1 : Life.CurrentFloor;
			const int32 Count = GloamRules::OmensFor(Sample, Life.Tide, 1).Num();
			G.Fit(FSlateRect(R.Left + 28.f, 130.f, R.Left + 190.f, 170.f), TEXT("Omens"), 24.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Left + 190.f, 130.f, R.Right - 28.f, 170.f), Count == 0 ? FString(TEXT("none at this tide")) : Count == 1 ? FString(TEXT("one of these on every floor")) : FString::Printf(TEXT("%d of these on every floor"), Count),
				19.f, Count > 0 ? Amber : InkDim, EGloamAlign::Right);
			const float A = Count > 0 ? 1.f : 0.4f;
			for (int32 i = 1; i < GloamCount<EGloamOmen>(); ++i)
			{
				const EGloamOmen Omen = static_cast<EGloamOmen>(i);
				const float Y = 178.f + (i - 1) * 100.f;
				G.Picture(EnumIcon(TEXT("T_Omen_"), Omen), FString(), Box(R.Left + 24.f, Y + 4.f, 84.f, 84.f), Brass, A);
				G.Fit(FSlateRect(R.Left + 126.f, Y, R.Right - 24.f, Y + 34.f), GloamRules::OmenName(Omen).ToString(), 21.f, Count > 0 ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
				G.Para(R.Left + 126.f, Y + 34.f, R.Right - R.Left - 150.f, GloamRules::OmenBlurb(Omen).ToString(), 18.f, Count > 0 ? FMath::Lerp(InkDim, Ink, 0.6f) : InkDim, 2);
			}
		}

		TArray<int32> Landings;                   // deepest first
		EGloamTwist TwistToday = EGloamTwist::Leaders;
		FGloamScroll List;
	};

	// ------------------------------------------------------------ Contracts

	class FContractsPage : public FGloamPage
	{
	public:
		virtual int32 FirstFocus() const override
		{
			const UGloamHero* Who = Hero();
			for (int32 i = 0; Who && i < Who->Data().Contracts.Num(); ++i) { if (Who->Data().Contracts[i].IsDone()) { return CardBase + i; } }
			return CardBase;
		}

		virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Act ? 0.5f : 0.f; }
		virtual void Step(float DeltaTime) override { Flash = FMath::Max(0.f, Flash - DeltaTime * 1.4f); }

		virtual void Draw(FGloamGui& G) override
		{
			Dark(G);
			const UGloamHero* Who = Hero();
			const AGloamGameMode* Delve = Mode();
			const bool bHere = AtHome(Delve);
			KeeperHeading(G, EGloamFolk::Orla, TEXT("Contracts"), bHere);
			if (!Who) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
			Purse(G, 1872.f, 62.f, Who->Data().Filings);
			G.Fit(FSlateRect(1240.f, 104.f, 1872.f, 136.f), FString::Printf(TEXT("%d done so far"), Who->Data().ContractsDone), 18.f, InkDim, EGloamAlign::Right);

			const TArray<FGloamContractState>& All = Who->Data().Contracts;
			for (int32 i = 0; i < FMath::Min(All.Num(), GloamConst::ContractCount); ++i) { DrawCard(G, All[i], CardBase + i, Box(48.f + i * 618.f, 144.f, 588.f, 760.f)); }
			if (All.Num() == 0) { G.Para(48.f, 160.f, 900.f, TEXT("Orla has nothing for you just now. Go down, and ask her again when you are back."), 22.f, Ink); }
			const FString Errands = UGloamErrandPage::CarriedLine(Who->Data());
			if (!Errands.IsEmpty()) { G.ParaIn(FSlateRect(48.f, 950.f, 1872.f, 1006.f), Errands, 19.f, Amber); }
			G.Para(48.f, 920.f, 1700.f, TEXT("Contracts go on over as many floors as they need. Another one comes each time a reward is taken."), 18.f, InkDim, 1);

			const int32 At = G.Focus - CardBase;
			TArray<FGloamPrompt> List;
			if (All.IsValidIndex(At))
			{
				if (All[At].IsDone()) { List.Add({ EGloamKey::Accept, TEXT("Take the reward"), 0.f, false }); }
				else { List.Add({ EGloamKey::Act, FString::Printf(TEXT("Swap it for %s filings (hold)"), *Short(GloamRules::DropContractPrice(Who->Data()))), 0.f, false }); }
			}
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamHero* Who = Hero();
			const int32 Index = Id - CardBase;
			if (!Who || !Who->Data().Contracts.IsValidIndex(Index)) { return; }
			const FGloamContractState Was = Who->Data().Contracts[Index];
			if (!Was.IsDone()) { Deny(FString::Printf(TEXT("Not done yet: %d of %d."), Was.Have, Was.Need)); return; }
			if (Was.bItem && Who->FreeCells() <= 0) { Deny(TEXT("The satchel is full. Make room for the reward first.")); return; }
			if (Was.Lens.IsValid() && Who->Data().Lenses.Num() >= GloamErrands::TrayRoom(Who->Data())) { Deny(TEXT("The lens tray is full. Make room for the reward first.")); return; }
			if (!Who->TakeContractReward(Index)) { Deny(TEXT("There is no room for the reward.")); return; }
			Cue(EGloamCue::ContractDone);
			Flash = 1.f;
			FlashAt = Index;
			if (Was.Filings > 0) { Say(FString::Printf(TEXT("%s filings"), *Short(Was.Filings)), Amber); }
			if (Was.Lens.IsValid()) { Say(FString::Printf(TEXT("%s lens, quality %d"), *GloamRules::Lens(Was.Lens.Kind).Name.ToString(), Was.Lens.Quality), GloamRules::Lens(Was.Lens.Kind).Colour); }
			if (Was.bItem) { Say(TEXT("An item is in your satchel"), GloamRarityColour(EGloamRarity::Gilded)); }
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key != EGloamKey::Act) { return; }
			UGloamHero* Who = Hero();
			const int32 Index = FocusNow() - CardBase;
			if (!Who || !Who->Data().Contracts.IsValidIndex(Index)) { return; }
			if (Who->Data().Contracts[Index].IsDone()) { Accept(FocusNow(), true); return; }
			const int32 Before = Who->Data().Filings;
			if (!Who->DropContract(Index)) { Deny(FString::Printf(TEXT("It costs %s to swap one."), *GloamWords::Filings(GloamRules::DropContractPrice(Who->Data())))); return; }
			Cue(EGloamCue::Filings);
			Flash = 1.f;
			FlashAt = Index;
			if (Before > Who->Data().Filings) { Say(FString::Printf(TEXT("Swapped for %s"), *GloamWords::Filings(Before - Who->Data().Filings)), Amber); }
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override { return Direction == EGloamKey::Up || Direction == EGloamKey::Down; }

	private:
		static constexpr int32 CardBase = 1;

		void DrawCard(FGloamGui& G, const FGloamContractState& One, int32 Id, const FSlateRect& R)
		{
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			const bool bDone = One.IsDone();
			G.Plate(R, bLit ? FLinearColor(0.055f, 0.050f, 0.040f) : GloamStyle::Plate, bDone ? Teal : bLit ? Brass : BrassDim, 24.f, CutAll, bDone ? 3.f : 2.f);
			const float Mid = (R.Left + R.Right) * 0.5f;
			for (int32 i = 4; i > 0; --i) { G.Disc(FVector2f(Mid, R.Top + 142.f), 34.f * i, WithAlpha(bDone ? Teal : Amber, 0.022f)); }
			ContractPicture(G, One, Box(Mid - 92.f, R.Top + 50.f, 184.f, 184.f));
			const float X = R.Left + 40.f;
			const float Room = R.Right - R.Left - 80.f;
			G.Para(X, R.Top + 264.f, Room, GloamRules::ContractLine(One).ToString(), 25.f, Ink, 3, EGloamFace::Bold);
			float Y = R.Top + 390.f;
			if (One.Kind == EGloamContract::BeatOmen && One.Omen != EGloamOmen::None) { G.Para(X, Y - 26.f, Room, GloamRules::OmenBlurb(One.Omen).ToString(), 18.f, InkDim, 2); }

			Y = R.Top + 434.f;
			const float Share = FMath::Clamp(static_cast<float>(One.Have) / FMath::Max(1, One.Need), 0.f, 1.f);
			G.Rect(FSlateRect(X, Y, X + Room, Y + 14.f), Night);                       // the line above has the count
			G.Rect(FSlateRect(X, Y, X + Room * Share, Y + 14.f), bDone ? Teal : Amber);

			Y += 48.f;
			G.Rule(X + 5.f, Y, Room);
			G.Fit(Box(X, Y + 12.f, Room, 30.f), TEXT("Pays"), 18.f, InkDim);
			Y += 50.f;
			if (One.Filings > 0) { G.Fit(Box(X, Y, Room, 38.f), FString::Printf(TEXT("%s filings"), *Short(One.Filings)), 22.f, Amber, EGloamAlign::Left, EGloamFace::Bold); Y += 42.f; }
			if (One.Lens.IsValid())
			{
				LensPicture(G, One.Lens, Box(X, Y, 60.f, 60.f));
				G.Fit(Box(X + 74.f, Y, Room - 74.f, 60.f), FString::Printf(TEXT("%s lens, quality %d"), *GloamRules::Lens(One.Lens.Kind).Name.ToString(), One.Lens.Quality), 21.f, GloamRules::Lens(One.Lens.Kind).Colour);
				Y += 66.f;
			}
			if (One.bItem) { G.Fit(Box(X, Y, Room, 38.f), GloamRules::RarityName(EGloamRarity::Gilded).ToString() + TEXT(" gear or better"), 21.f, GloamRarityColour(EGloamRarity::Gilded)); }
			if (bDone)
			{
				const FSlateRect Seal(X, R.Bottom - 84.f, X + Room, R.Bottom - 26.f);
				G.Plate(Seal, FLinearColor(0.01f, 0.12f, 0.10f), WithAlpha(Teal, G.Pulse()), 12.f, CutTL | CutBR);
				G.Fit(Seal, TEXT("Done. Take the reward."), 22.f, Teal, EGloamAlign::Centre, EGloamFace::Bold);
			}
			if (Flash > 0.f && Id == CardBase + FlashAt) { G.Plate(Grow(R, -4.f), WithAlpha(Amber, 0.22f * Flash), WithAlpha(Amber, Flash), 22.f, CutAll, 4.f); }
			if (bLit)
			{
				if (G.HoldDone > 0.f) { G.Rect(FSlateRect(R.Left + 28.f, R.Bottom - 12.f, R.Left + 28.f + (R.Right - R.Left - 56.f) * G.HoldDone, R.Bottom - 5.f), Amber); }
				G.FocusFrame(R, 26.f);
			}
		}

		float Flash = 0.f;
		int32 FlashAt = 0;
	};

	// ------------------------------------------------------------ The stash

	class FStashPage : public FGloamPage
	{
	public:
		virtual void Opened() override { Cue(EGloamCue::StashOpen); }
		virtual int32 FirstFocus() const override { return PackBase; }

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (UGloamHero* Who = Hero(); Who && IsPack(Id)) { Who->MarkSeen(Id - PackBase); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			Dark(G);
			const UGloamHero* Who = Hero();
			const UGloamStash* Chest = Stash();
			KeeperHeading(G, EGloamFolk::Tobit, TEXT("The Stash"), AtHome(Mode()));
			if (!Who || !Chest) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }

			if (!Chest->IsUsable()) { G.Para(PackX, UnderPack() + 198.f, 618.f, TEXT("The chest cannot be written to the disk. Until it can, nothing goes in or out, so nothing is lost."), 20.f, Coral, 4); }
			else if (Chest->WasUnreadable()) { G.Para(PackX, UnderPack() + 198.f, 618.f, TEXT("The chest was found damaged. A copy of it was put aside on the disk."), 18.f, Coral, 3); }
			G.Fit(FSlateRect(PackX, 116.f, PackX + 400.f, 152.f), TEXT("Your satchel"), 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(PackX + 400.f, 116.f, PackX + 618.f, 152.f), FString::Printf(TEXT("%d free"), Who->FreeCells()), 19.f, Who->FreeCells() > 0 ? InkDim : Amber, EGloamAlign::Right);
			for (int32 i = 0; i < Who->Data().Pack.Num(); ++i)
			{
				G.ItemCell(PackBase + i, Box(PackX + (i % GloamConst::PackColumns) * PackStep, GridY + (i / GloamConst::PackColumns) * PackStep, PackCellSize, PackCellSize), PackItem(*Who, i), FString());
			}
			G.Fit(FSlateRect(StashX, 116.f, StashX + 420.f, 152.f), TEXT("Tobit's chest"), 22.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(StashX + 420.f, 116.f, StashX + 764.f, 152.f), FString::Printf(TEXT("%d of %d free"), Chest->FreeCells(), StashNum()), 19.f, Chest->FreeCells() > 0 ? InkDim : Amber, EGloamAlign::Right);
			const int32 Columns = StashColumns();
			const float Gap = StashStep();
			for (int32 i = 0; i < Chest->Items().Num(); ++i)
			{
				G.ItemCell(StashBase + i, Box(StashX + (i % Columns) * Gap, GridY + (i / Columns) * Gap, Gap - 4.f, Gap - 4.f), StashItem(*Chest, i), FString());
			}

			G.Button(SortPackId, Box(PackX, UnderPack(), 300.f, 60.f), TEXT("Sort the satchel"));
			G.Button(SortStashId, Box(StashX, 812.f, 300.f, 60.f), TEXT("Sort the chest"));
			G.Para(PackX, UnderPack() + 86.f, 618.f, TEXT("Whatever lies in the chest is there for every one of your heroes, and stays when a hero is gone. A locked item will not leave the satchel."), 18.f, InkDim, 4);

			const FGloamItem& Item = IsPack(G.Focus) ? PackItem(*Who, G.Focus - PackBase) : IsStash(G.Focus) ? StashItem(*Chest, G.Focus - StashBase) : Nothing();
			G.ItemCard(FSlateRect(1488.f, 116.f, 1872.f, 990.f), Item, Who, Item.IsValid() && Who->CanWear(Item) ? GloamHeroScreens::SlotFor(*Who, Item) : EGloamSlot::None);

			TArray<FGloamPrompt> List;
			if (Item.IsValid())
			{
				List.Add({ EGloamKey::Accept, IsPack(G.Focus) ? TEXT("Put it in") : TEXT("Take it out"), 0.f, false });
				if (IsPack(G.Focus)) { List.Add({ EGloamKey::Mark, Item.bLocked ? TEXT("Unlock") : TEXT("Lock"), 0.f, false }); }
			}
			else if (G.Focus == SortPackId || G.Focus == SortStashId) { List.Add({ EGloamKey::Accept, TEXT("Sort"), 0.f, false }); }
			List.Add({ EGloamKey::Act, TEXT("Other side") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamHero* Who = Hero();
			UGloamStash* Chest = Stash();
			if (!Who || !Chest) { return; }
			if (Id == SortPackId) { Who->SortPack(); Cue(EGloamCue::UiAccept); }
			else if (Id == SortStashId) { Chest->Sort(); Cue(EGloamCue::UiAccept); }
			else if (IsPack(Id))
			{
				const int32 Index = Id - PackBase;
				if (!PackItem(*Who, Index).IsValid()) { Deny(); return; }
				if (PackItem(*Who, Index).bLocked) { Deny(TEXT("That item is locked.")); return; }
				if (Chest->IsUsable() && Chest->FreeCells() <= 0) { Deny(TEXT("The chest is full.")); return; }
				if (!Chest->PutIn(Who, Index)) { Deny(TEXT("It could not be put away. It is still in your satchel.")); return; }
				Cue(EGloamCue::UiEquip);
				if (bByPad) { StepOn(Id); }
			}
			else if (IsStash(Id))
			{
				const int32 Index = Id - StashBase;
				if (!StashItem(*Chest, Index).IsValid()) { Deny(); return; }
				if (Who->FreeCells() <= 0) { Deny(TEXT("The satchel is full.")); return; }
				if (!Chest->TakeOut(Who, Index)) { Deny(TEXT("It could not be taken out. It is still in the chest.")); return; }
				Cue(EGloamCue::UiEquip);
				if (bByPad) { StepOn(Id); }
			}
		}

		virtual void Press(EGloamKey Key) override
		{
			const int32 Id = FocusNow();
			UGloamHero* Who = Hero();
			if (!Who) { return; }
			if (Key == EGloamKey::Mark && IsPack(Id) && PackItem(*Who, Id - PackBase).IsValid()) { Who->ToggleLock(Id - PackBase); Cue(EGloamCue::UiAccept); }
			else if (Key == EGloamKey::Context) { Accept(Id, false); }
			else if (Key == EGloamKey::Act)
			{
				// Twelve steps are too many for the stick, so one button crosses over, and comes back to the same cell.
				const bool bToStash = !IsStash(Id);
				(bToStash ? LastPack : LastStash) = IsPack(Id) || IsStash(Id) ? Id : bToStash ? LastPack : LastStash;
				SetFocus(bToStash ? LastStash : LastPack);
			}
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			// Out of one grid into the other at the same height, whatever the size of the cells.
			if (IsPack(Id) && Direction == EGloamKey::Right && (Id - PackBase) % GloamConst::PackColumns == GloamConst::PackColumns - 1)
			{
				const float Y = ((Id - PackBase) / GloamConst::PackColumns + 0.5f) * PackStep;
				SetFocus(StashBase + FMath::Clamp(FMath::FloorToInt32(Y / StashStep()), 0, (StashNum() - 1) / StashColumns()) * StashColumns());
				return true;
			}
			if (IsStash(Id) && Direction == EGloamKey::Left && (Id - StashBase) % StashColumns() == 0)
			{
				const float Y = ((Id - StashBase) / StashColumns() + 0.5f) * StashStep();
				SetFocus(PackBase + FMath::Clamp(FMath::FloorToInt32(Y / PackStep), 0, PackNum() / GloamConst::PackColumns - 1) * GloamConst::PackColumns + GloamConst::PackColumns - 1);
				return true;
			}
			return false;
		}

	private:
		enum : int32 { SortPackId = 10, SortStashId = 11, PackBase = 100, StashBase = 1000 };
		static constexpr float GridY = 160.f;
		static constexpr float PackX = 48.f;
		static constexpr float PackStep = 78.f;
		static constexpr float PackCellSize = 72.f;
		static constexpr float StashX = 700.f;

		// Two errands make the satchel and the chest larger. The larger chest has smaller cells and two columns more.
		int32 PackNum() const { return Hero() ? FMath::Max(Hero()->Data().Pack.Num(), GloamConst::PackColumns) : GloamConst::PackSize; }
		int32 StashNum() const { return Stash() ? FMath::Max(Stash()->Items().Num(), GloamConst::StashSize) : GloamConst::StashSize; }
		int32 StashColumns() const { return StashNum() > GloamConst::StashSize ? 14 : GloamConst::StashColumns; }
		float StashStep() const { return StashNum() > GloamConst::StashSize ? 54.f : 64.f; }
		float UnderPack() const { return GridY + PackNum() / GloamConst::PackColumns * PackStep + 12.f; }
		bool IsPack(int32 Id) const { return Id >= PackBase && Id < PackBase + PackNum(); }
		bool IsStash(int32 Id) const { return Id >= StashBase && Id < StashBase + StashNum(); }

		UGloamStash* Stash() const
		{
			const UGloamGameInstance* Slots = Game();
			return Slots ? Slots->GetStash() : nullptr;
		}

		static const FGloamItem& StashItem(const UGloamStash& Chest, int32 Index)
		{
			return Chest.Items().IsValidIndex(Index) ? Chest.Items()[Index] : Nothing();
		}

		// On to the next thing on the same side, so that a whole row can be moved with one button.
		void StepOn(int32 Id)
		{
			const UGloamHero* Who = Hero();
			const UGloamStash* Chest = Stash();
			if (!Who || !Chest) { return; }
			const bool bPack = IsPack(Id);
			const int32 Base = bPack ? static_cast<int32>(PackBase) : static_cast<int32>(StashBase);
			const int32 Size = bPack ? PackNum() : StashNum();
			for (int32 i = 0; i < Size; ++i)
			{
				const int32 Index = (Id - Base + i) % Size;
				if ((bPack ? PackItem(*Who, Index) : StashItem(*Chest, Index)).IsValid()) { SetFocus(Base + Index); return; }
			}
		}

		int32 LastPack = PackBase;
		int32 LastStash = StashBase;
	};
}

TSharedPtr<FGloamPage> MakeGloamMooringPage(EGloamScreen Screen)
{
	switch (Screen)
	{
	case EGloamScreen::Bell:      return MakeShared<GloamMooringScreensLocal::FBellPage>();
	case EGloamScreen::Contracts: return MakeShared<GloamMooringScreensLocal::FContractsPage>();
	case EGloamScreen::Stash:     return MakeShared<GloamMooringScreensLocal::FStashPage>();
	default:                      return nullptr;
	}
}
