#include "Ui/GloamMenus.h"

#include "GloamController.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "Rules/GloamLife.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Hero/GloamPadGuard.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamFloorSave.h"
#include "Rules/GloamHeroBackups.h"
#include "Rules/GloamLessons.h"
#include "Rules/GloamQuality.h"
#include "Rules/GloamWindow.h"
#include "Ui/GloamBuildPanel.h"
#include "Ui/GloamCredits.h"
#include "Ui/GloamFieldBookPage.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamTitleScene.h"
#include "Ui/GloamWords.h"

FString GloamMenus::RollName()
{
	static const TCHAR* const First[] = { TEXT("Orsel"), TEXT("Wenna"), TEXT("Tamsitt"), TEXT("Corvane"), TEXT("Ildry"), TEXT("Marrow"), TEXT("Pell"),
		TEXT("Ysolt"), TEXT("Brannic"), TEXT("Odile"), TEXT("Fennimer"), TEXT("Sorrel"), TEXT("Hesper"), TEXT("Lowen"), TEXT("Quill"), TEXT("Averin"),
		TEXT("Nerys"), TEXT("Dunstane"), TEXT("Maudlin"), TEXT("Thessaly"), TEXT("Kerrow"), TEXT("Jessamy"), TEXT("Ruan"), TEXT("Elowick") };
	static const TCHAR* const Last[] = { TEXT("Tarn"), TEXT("Vane"), TEXT("Wick"), TEXT("Mere"), TEXT("Sound"), TEXT("Plumb"), TEXT("Gauge"), TEXT("Reed"),
		TEXT("Loam"), TEXT("Ebb"), TEXT("Slate"), TEXT("Lens") };
	FString Name = First[FMath::RandRange(0, UE_ARRAY_COUNT(First) - 1)];
	if (FMath::RandBool()) { Name += FString(TEXT(" ")) + Last[FMath::RandRange(0, UE_ARRAY_COUNT(Last) - 1)]; }
	return Name.Left(MaxName).TrimEnd();
}

void GloamMenus::Backdrop(FGloamGui& G, const FVector2f& Middle, float Strength)
{
	using namespace GloamStyle;
	// Behind the pages that lie over the title the harbor goes on, very dark: they are to be read, not looked through.
	const float Seen = GloamTitleScene::Share(G.Ui);
	Strength *= 1.f - 0.75f * Seen;
	const float Cover = 1.f - 0.13f * Seen;
	G.Cover(FLinearColor(0.004f, 0.006f, 0.008f, Cover), FLinearColor(0.017f, 0.020f, 0.021f, Cover));
	for (int32 i = 5; i > 0; --i) { G.Disc(Middle, 95.f * i, WithAlpha(Amber, 0.011f * Strength)); }

	struct FCircle { float Radius; float Degrees; int32 Teeth; float Body; };
	static const FCircle Circles[] = { { 118.f, 9.f, 24, 9.f }, { 206.f, -5.5f, 40, 13.f }, { 312.f, 3.2f, 60, 10.f }, { 436.f, -1.8f, 90, 17.f } };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Circles); ++i)
	{
		const FCircle& C = Circles[i];
		const float Turned = static_cast<float>(FMath::Fmod(G.Time * C.Degrees, 360.0));
		const FLinearColor Tone = WithAlpha(Brass, (0.50f - 0.08f * i) * Strength);
		G.Arc(Middle, C.Radius, 0.f, 360.f, Tone, 2.f);
		G.Arc(Middle, C.Radius + 9.f, Turned, 200.f, WithAlpha(Tone, Tone.A * 0.6f), 1.5f);
		for (int32 t = 0; t < C.Teeth; ++t)
		{
			const float At = Turned + 360.f * t / C.Teeth;
			G.Line(Around(Middle, C.Radius, At), Around(Middle, C.Radius + (t % 5 == 0 ? 9.f : 5.f), At), Tone, 1.5f);
		}
		const FVector2f Body = Around(Middle, C.Radius, Turned * 2.f + 70.f * i);
		const bool bGrowth = i == 2;              // one of the four lights is the living one
		const FLinearColor Glow = bGrowth ? Teal : Amber;
		G.Disc(Body, C.Body * 2.6f, WithAlpha(Glow, 0.10f * Strength));
		G.Disc(Body, C.Body, WithAlpha(Glow, 0.85f * Strength));
	}
	G.Lantern(Middle, 130.f, Amber, G.Pulse() * Strength);
}

FName GloamMenus::PortraitName(EGloamHeroClass Which)
{
	return FName(*(TEXT("T_Portrait_") + StaticEnum<EGloamHeroClass>()->GetNameStringByValue(static_cast<int64>(Which))));
}

namespace GloamMenusLocal
{
	using namespace GloamStyle;

	// Closes the menu and starts a delve with the hero that is selected.
	void Begin(UGloamUi* Ui, AGloamGameMode* Mode, int32 Floor)
	{
		if (!Ui || !Mode) { return; }
		Ui->SetLoading(true, FText::FromString(FString::Printf(TEXT("Winding down to floor %d"), Floor)));
		Ui->CloseScreen();
		Mode->BeginDelve(Floor);
	}

	// The same, but to the harbour. The floor the hero stands on does not change.
	void GoHome(UGloamUi* Ui, AGloamGameMode* Mode)
	{
		if (!Ui || !Mode) { return; }
		Ui->SetLoading(true, FText::FromString(TEXT("Coming up to the Mooring")));
		Ui->CloseScreen();
		Mode->GoToMooring();
	}

	FString DateWords(const FDateTime& Utc) { return GloamWords::Date(FGloamBackups::Local(Utc)); }

	// "A Wizard, a Bellwarden, a Harrier, ...", however many classes there are.
	FString AllClasses()
	{
		FString List;
		const int32 Count = GloamCount<EGloamHeroClass>();
		for (int32 i = 0; i < Count; ++i)
		{
			if (i > 0) { List += i == Count - 1 ? TEXT(" or ") : TEXT(", "); }
			List += (i == 0 ? TEXT("A ") : TEXT("a ")) + GloamClassText::Word(static_cast<EGloamHeroClass>(i));
		}
		return List + TEXT(".");
	}

	void LeaveToTitle(UGloamUi* Ui, AGloamGameMode* Mode)
	{
		if (!Ui) { return; }
		if (Mode) { Mode->ReturnToTitle(); }
		if (Ui->GetScreen() != EGloamScreen::Title) { Ui->OpenScreen(EGloamScreen::Title); }
	}

	// ------------------------------------------------------------ Title

	class FTitlePage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			bHasHero = false;
			GConfig->GetString(TEXT("/Script/EngineSettings.GeneralProjectSettings"), TEXT("ProjectVersion"), Edition, GGameIni);
			if (const UGloamGameInstance* Slots = Game())
			{
				for (const FGloamHeroSummary& One : Slots->ListHeroes())
				{
					++Count;
					if (!bHasHero && !One.bDamaged) { bHasHero = true; Newest = One; }
				}
				Waits = bHasHero ? GloamFloorSave::GlanceAt(Newest.Id) : GloamFloorSave::FGlance();
				bList = Count > 0 || Slots->ListLostHeroes().Num() > 0;      // the way to a lost hero stays open when no other is left
			}
			GloamTitleScene::Newest(Host, bHasHero ? &Newest : nullptr);
		}

		virtual int32 FirstFocus() const override { return bHasHero ? 1 : 2; }

		virtual void Draw(FGloamGui& G) override
		{
			if (bCredits)
			{
				GloamMenus::Backdrop(G, FVector2f(1500.f, 330.f), 0.30f);
				GloamCredits::Draw(G, Edition);
				return;
			}
			DrawBehind(G);
			G.Shadowed(128.f, 168.f, TEXT("GLOAMDELVE"), 82.f, Amber, EGloamAlign::Left, EGloamFace::Bold, 140);
			G.Rule(136.f, 318.f, 620.f);
			G.Text(132.f, 334.f, TEXT("Something is moving under the drowned observatory."), 20.f, Ink);

			const float X = 132.f;
			float Y = 440.f;
			if (bHasHero)
			{
				G.Button(1, Box(X, Y, 610.f, 88.f), TEXT("Continue"), true,
					Waits.bWaits ? FString::Printf(TEXT("%s, %s, level %d. %s"), *Newest.HeroName, *GloamClassText::Word(Newest.HeroClass), Newest.Level, *Waits.Words().ToString())
						: FString::Printf(TEXT("%s, %s, level %d, floor %d"), *Newest.HeroName, *GloamClassText::Word(Newest.HeroClass), Newest.Level, Newest.CurrentFloor),
					0.f, EGloamAlign::Left);
				G.ClassPicture(Newest.HeroClass, Box(X + 610.f - 90.f, Y + 6.f, 76.f, 76.f));
				Y += 104.f;
			}
			G.Button(2, Box(X, Y, 610.f, 68.f), bList ? TEXT("Heroes") : TEXT("New hero"), true, FString(), 0.f, EGloamAlign::Left);
			Y += 84.f;
			G.Button(3, Box(X, Y, 610.f, 68.f), TEXT("Options"), true, FString(), 0.f, EGloamAlign::Left);
			Y += 84.f;
			G.Button(5, Box(X, Y, 610.f, 68.f), TEXT("Credits"), true, FString(), 0.f, EGloamAlign::Left);
			Y += 84.f;
			G.Button(4, Box(X, Y, 610.f, 68.f), TEXT("Quit"), true, FString(), 0.f, EGloamAlign::Left);
			G.Prompts({ { EGloamKey::Accept, TEXT("Choose"), 0.f, false } }, 132.f);
			G.Shadowed(1872.f, 1024.f, FString::Printf(TEXT("Version %s"), *Edition), 17.f, WithAlpha(Ink, 0.55f), EGloamAlign::Right);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamUi* Screens = Ui();
			UGloamGameInstance* Slots = Game();
			if (!Screens || !Slots) { return; }
			Cue(EGloamCue::UiAccept);
			switch (Id)
			{
			case 1:
				if (Slots->SelectHero(Newest.Id))
				{
					if (Waits.bWaits) { Begin(Screens, Mode(), Waits.Floor); } else { GoHome(Screens, Mode()); }
				}
				else { Deny(TEXT("That hero could not be read.")); }
				break;
			case 2: Screens->OpenScreen(bList ? EGloamScreen::HeroSelect : EGloamScreen::NewHero); break;
			case 3: Screens->OpenScreen(EGloamScreen::Options); break;
			case 4: UKismetSystemLibrary::QuitGame(Host, Host->GetOwningPlayer(), EQuitPreference::Quit, false); break;
			case 5:
				bCredits = true;
				if (Host) { Host->Turned(0); }
				break;
			default: break;
			}
		}

		// Nothing lies behind the title itself.
		virtual void Back() override
		{
			if (!bCredits) { return; }
			bCredits = false;
			if (Host) { Host->Turned(5); }
		}

	private:
		// The harbor when it stands, and until then the flat drawing, which fades out over it.
		static void DrawBehind(FGloamGui& G)
		{
			const float Seen = GloamTitleScene::Share(G.Ui);
			if (Seen <= 0.f) { GloamMenus::Backdrop(G, FVector2f(1360.f, 560.f), 1.f); return; }
			if (Seen < 1.f)
			{
				G.Alpha = 1.f - Seen;
				GloamMenus::Backdrop(G, FVector2f(1360.f, 560.f), 1.f);
				G.Alpha = 1.f;
			}
			// Shade where the words are. Wider than the page, for screens that are wider than it.
			const FLinearColor Dark(0.002f, 0.003f, 0.005f, 0.90f * Seen);
			G.Rect(FSlateRect(-4000.f, -2000.f, 560.f, 3080.f), Dark);
			G.FadeAcross(FSlateRect(560.f, -2000.f, 1120.f, 3080.f), Dark, WithAlpha(Dark, 0.f));
			G.Fade(FSlateRect(560.f, 900.f, 5920.f, 1080.f), WithAlpha(Dark, 0.f), WithAlpha(Dark, 0.6f * Seen));
			G.Rect(FSlateRect(560.f, 1080.f, 5920.f, 3080.f), WithAlpha(Dark, 0.6f * Seen));
		}

		bool bHasHero = false;
		bool bCredits = false;                       // the page of credits lies over it
		bool bList = false;
		int32 Count = 0;
		FString Edition;                             // ProjectVersion in DefaultGame.ini
		FGloamHeroSummary Newest;
		GloamFloorSave::FGlance Waits;               // the floor the newest hero has left half explored
	};

	// ------------------------------------------------------------ Hero select

	// Three lists on one page: the heroes, the older copies of one of them (Y), and heroes whose save is gone (X).
	class FHeroSelectPage : public FGloamPage
	{
	public:
		virtual void Opened() override { Reload(); }
		virtual int32 FirstFocus() const override { return View != EView::Heroes ? CopyBase : Heroes.Num() > 0 ? RowBase : NewId; }

		void Reload()
		{
			const UGloamGameInstance* Slots = Game();
			Heroes = Slots ? Slots->ListHeroes() : TArray<FGloamHeroSummary>();
			Lost = Slots ? Slots->ListLostHeroes() : TArray<FGloamHeroCopy>();
			Chosen = Heroes.Num() > 0 ? FMath::Clamp(Chosen, 0, Heroes.Num() - 1) : INDEX_NONE;
			LookForFloor();
		}

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (View != EView::Heroes)
			{
				const int32 Row = Id - CopyBase;
				if (Row >= 0 && Row < (View == EView::Copies ? Copies : Lost).Num())
				{
					Marked = Row;
					if (bByPad) { CopyScroll.Show(Row * RowStep, Row * RowStep + RowHigh, CopyHigh); }
				}
				return;
			}
			// The mouse passes over other rows on its way to the right side, so there only a click chooses.
			if (bByPad && Id == NewId) { Choose(INDEX_NONE); }
			else if (bByPad && Id >= RowBase && Id < FloorBase) { Choose(Id - RowBase); }
			if (Id >= RowBase && Id < FloorBase && bByPad) { ListScroll.Show((Id - RowBase) * RowStep, (Id - RowBase) * RowStep + RowHigh, ListHigh); }
			if (Id >= FloorBase && bByPad)
			{
				const float Top = ((Id - FloorBase) / 6) * 68.f;
				FloorScroll.Show(Top, Top + 60.f, FloorHigh);
			}
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (View != EView::Heroes) { return Direction == EGloamKey::Left || Direction == EGloamKey::Right; }      // one list, nothing beside it
			// Crossing between the two sides always keeps the hero that was chosen.
			const bool bRow = Id >= RowBase && Id < FloorBase;
			if (bRow && Direction == EGloamKey::Right && Heroes.IsValidIndex(Chosen))
			{
				SetFocus(Heroes[Chosen].bDamaged ? DeleteId : HomeId);
				return true;
			}
			// The end of the list and the right edge stay put, so the choice is never lost by accident.
			if (bRow && Direction == EGloamKey::Down && Id - RowBase == Heroes.Num() - 1) { return true; }
			if (Id == HomeId && Direction == EGloamKey::Up) { return true; }
			const int32 Last = Heroes.IsValidIndex(Chosen) ? Landings(Heroes[Chosen]) - 1 : 0;
			const bool bRightEdge = Id == HomeId || Id == CurrentId || Id == DeleteId || (Id >= FloorBase && ((Id - FloorBase) % 6 == 5 || Id - FloorBase == Last));
			if (bRightEdge && Direction == EGloamKey::Right) { return true; }
			if (Id == CurrentId && Direction == EGloamKey::Down) { SetFocus(FloorBase); return true; }
			const bool bLeftEdge = Id == HomeId || Id == CurrentId || Id == DeleteId || (Id >= FloorBase && (Id - FloorBase) % 6 == 0);
			if (bLeftEdge && Direction == EGloamKey::Left && Heroes.IsValidIndex(Chosen))
			{
				SetFocus(RowBase + Chosen);
				return true;
			}
			return false;
		}

		virtual void Draw(FGloamGui& G) override
		{
			GloamMenus::Backdrop(G, FVector2f(1500.f, 330.f), 0.45f);
			if (View != EView::Heroes) { DrawCopies(G); return; }
			G.Heading(96.f, 56.f, TEXT("Heroes"), 40.f);
			G.Rule(102.f, 134.f, 700.f);

			G.Button(NewId, Box(96.f, 164.f, 760.f, 72.f), TEXT("New hero"), true, FString(), 0.f, EGloamAlign::Left);
			const FSlateRect RowView(88.f, 252.f, 866.f, 252.f + ListHigh);
			G.BeginScroll(RowView);
			for (int32 i = 0; i < Heroes.Num(); ++i) { DrawRow(G, i, Box(96.f, 256.f + i * RowStep - ListScroll.Now, 760.f, RowHigh)); }
			G.EndScroll(RowView, ListScroll, Heroes.Num() * RowStep);

			const FSlateRect Side(930.f, 164.f, 1824.f, 984.f);
			G.Plate(Side, WithAlpha(GloamStyle::Plate, 0.94f), BrassDim, 20.f);
			if (!Heroes.IsValidIndex(Chosen))
			{
				G.Fit(Box(970.f, 196.f, 800.f, 44.f), TEXT("A new hero"), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				G.Para(970.f, 250.f, 800.f, AllClasses() + TEXT(" Every hero has a save of their own, and a delve that never repeats a floor. The stash is shared."), 20.f, Ink);
				for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
				{
					const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
					const FSlateRect Spot = Box(970.f + i * 164.f, 380.f, 154.f, 154.f);
					G.Picture(GloamMenus::PortraitName(Which), GloamClassText::Word(Which), Spot, Brass);
					G.Fit(FSlateRect(Spot.Left, Spot.Bottom + 8.f, Spot.Right, Spot.Bottom + 44.f), GloamClassText::Word(Which), 19.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
				}
			}
			else { DrawChosen(G, Heroes[Chosen]); }

			TArray<FGloamPrompt> List;
			List.Add({ EGloamKey::Accept, TEXT("Choose"), 0.f, false });
			if (Heroes.IsValidIndex(Chosen)) { List.Add({ EGloamKey::Mark, TEXT("Older copies") }); }
			if (Lost.Num() > 0) { List.Add({ EGloamKey::Act, FString::Printf(TEXT("Lost heroes (%d)"), Lost.Num()) }); }
			List.Add({ EGloamKey::Drop, TEXT("Save doctor") });
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List, 96.f);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamUi* Screens = Ui();
			UGloamGameInstance* Slots = Game();
			if (!Screens || !Slots) { return; }
			if (View != EView::Heroes)
			{
				const int32 Row = Id - CopyBase;
				if (View == EView::Lost && Lost.IsValidIndex(Row))
				{
					Cue(EGloamCue::UiAccept);
					OpenCopies(Lost[Row].Who, Row);
				}
				else if (View == EView::Copies && Copies.IsValidIndex(Row))
				{
					Cue(EGloamCue::UiAccept);
					AskForIt(Copies[Row]);
				}
				return;
			}
			if (Id == NewId)
			{
				Cue(EGloamCue::UiAccept);
				Screens->OpenScreen(EGloamScreen::NewHero);
				return;
			}
			if (Id >= RowBase && Id < FloorBase)
			{
				Choose(Id - RowBase);
				Cue(EGloamCue::UiAccept);
				if (bByPad && Heroes.IsValidIndex(Chosen)) { SetFocus(Heroes[Chosen].bDamaged ? DeleteId : HomeId); }
				return;
			}
			if (!Heroes.IsValidIndex(Chosen)) { return; }
			const FGloamHeroSummary Who = Heroes[Chosen];
			if (Id == DeleteId)
			{
				// If this hero is the one still in memory, let go of it first. Otherwise quitting would write it back.
				if (Slots->GetHero() && Slots->GetHero()->Data().Id == Who.Id) { Slots->ReleaseHero(); }
				if (Slots->DeleteHero(Who.Id))
				{
					Cue(EGloamCue::WardBreak);
					Reload();
					const bool bCopy = Lost.ContainsByPredicate([&Who](const FGloamHeroCopy& One) { return One.Who.Id == Who.Id; });
					Say(FString::Printf(TEXT("%s is gone.%s"), Who.HeroName.IsEmpty() ? TEXT("That hero") : *Who.HeroName, bCopy ? TEXT(" A copy is kept under Lost heroes.") : TEXT("")), Ink);
				}
				else { Deny(TEXT("That save could not be deleted.")); Reload(); }
				SetFocus(Heroes.IsValidIndex(Chosen) ? RowBase + Chosen : static_cast<int32>(NewId));
				return;
			}
			if (Id == HomeId)
			{
				if (Who.bDamaged || !Slots->SelectHero(Who.Id)) { Deny(TEXT("That hero could not be read.")); Reload(); return; }
				Cue(EGloamCue::UiAccept);
				GoHome(Screens, Mode());
				return;
			}
			const int32 Floor = Id == CurrentId ? Who.CurrentFloor : 1 + (Id - FloorBase) * GloamConst::BossEvery;
			if (Who.bDamaged || Floor > FMath::Max(Who.DeepestFloor, Who.CurrentFloor)) { Deny(); return; }
			if (!Slots->SelectHero(Who.Id)) { Deny(TEXT("That hero could not be read.")); Reload(); return; }
			Cue(EGloamCue::Descend);
			Begin(Screens, Mode(), Floor);
		}

		virtual void Press(EGloamKey Key) override
		{
			if (View != EView::Heroes) { return; }
			if (Key == EGloamKey::Mark)
			{
				if (!Heroes.IsValidIndex(Chosen)) { Deny(); return; }
				Cue(EGloamCue::UiAccept);
				const FGloamHeroSummary Who = Heroes[Chosen];
				OpenCopies(Who, INDEX_NONE);
			}
			else if (Key == EGloamKey::Act && Lost.Num() > 0)
			{
				Cue(EGloamCue::UiAccept);
				OpenLost(0);
			}
			else if (UGloamUi* Screens = Key == EGloamKey::Drop ? Ui() : nullptr)
			{
				Cue(EGloamCue::UiAccept);
				Screens->OpenScreen(EGloamScreen::Saves);
			}
		}

		virtual void Back() override
		{
			if (View == EView::Copies && LostRow != INDEX_NONE) { OpenLost(LostRow); }
			else if (View != EView::Heroes)
			{
				View = EView::Heroes;
				Turn(Heroes.IsValidIndex(Chosen) ? RowBase + Chosen : static_cast<int32>(NewId));
			}
			else if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::Title); }
		}

		virtual void Scroll(float Amount) override { (View != EView::Heroes ? CopyScroll : FocusNow() >= FloorBase || FocusNow() < RowBase ? FloorScroll : ListScroll).By(Amount); }

	private:
		enum class EView : uint8 { Heroes, Copies, Lost };
		enum : int32 { NewId = 1, HomeId = 9, CurrentId = 10, DeleteId = 20, RowBase = 100, FloorBase = 1000, CopyBase = 5000 };
		static constexpr float RowHigh = 92.f;
		static constexpr float RowStep = 104.f;
		static constexpr float ListHigh = 732.f;
		static constexpr float FloorHigh = 268.f;
		static constexpr float CopyHigh = 820.f;

		// Floors 1, 6, 11 and so on, up to the deepest one reached.
		static int32 Landings(const FGloamHeroSummary& Who) { return 1 + (FMath::Max(1, Who.DeepestFloor) - 1) / GloamConst::BossEvery; }

		void Choose(int32 Index)
		{
			const bool bOther = Index != Chosen;
			if (bOther) { FloorScroll.Now = 0.f; }
			Chosen = Index;
			if (bOther) { LookForFloor(); }
		}

		// Reads the hero's file, so it is asked once for each choice and not while drawing.
		void LookForFloor() { Waits = Heroes.IsValidIndex(Chosen) && !Heroes[Chosen].bDamaged ? GloamFloorSave::GlanceAt(Heroes[Chosen].Id) : GloamFloorSave::FGlance(); }

		void Turn(int32 Id) { if (Host) { Host->Turned(Id); } }

		// FromLost: the place in the list of lost heroes it was opened from, to go back there.
		void OpenCopies(const FGloamHeroSummary& Who, int32 FromLost)
		{
			const UGloamGameInstance* Slots = Game();
			if (!Slots) { return; }
			Present = Slots->PresentState(Who.Id);
			Copies = Slots->ListCopies(Who.Id);
			OfWhom = !Present.Who.bDamaged ? Present.Who.HeroName : Copies.Num() > 0 ? Copies[0].Who.HeroName : FString();
			if (OfWhom.IsEmpty()) { OfWhom = TEXT("this hero"); }
			LostRow = FromLost;
			Marked = 0;
			CopyScroll.Now = 0.f;
			View = EView::Copies;
			Turn(Copies.Num() > 0 ? static_cast<int32>(CopyBase) : 0);
		}

		void OpenLost(int32 Row)
		{
			Marked = FMath::Clamp(Row, 0, FMath::Max(0, Lost.Num() - 1));
			CopyScroll.Now = 0.f;
			View = EView::Lost;
			Turn(CopyBase + Marked);
		}

		void AskForIt(const FGloamHeroCopy& Copy)
		{
			FString Body;
			if (Present.Who.bDamaged)
			{
				Body = FString::Printf(TEXT("%s has no save that can be read. This copy brings the hero back at level %d, on floor %d, after %s of play."),
					*OfWhom, Copy.Who.Level, Copy.Who.CurrentFloor, *Clock(Copy.Who.SecondsPlayed));
			}
			else
			{
				Body = FString::Printf(TEXT("%s goes from level %d to level %d and from floor %d to floor %d. Gear, skills, lenses, contracts and filings are again what they were then. ")
					TEXT("The way things are now is kept as a copy first, so you can come back to it."),
					*OfWhom, Present.Who.Level, Copy.Who.Level, Present.Who.CurrentFloor, Copy.Who.CurrentFloor);
			}
			Body += TEXT(" Tobit's chest stays as it is.");
			const FGuid Id = Copy.Who.Id;
			const int32 Number = Copy.Number;
			Ask(FString::Printf(TEXT("The copy of %s"), *DateWords(Copy.Taken)), Body,
				{ { TEXT("Leave everything as it is"), nullptr }, { TEXT("Bring it back"), [this, Id, Number]() { BringBack(Id, Number); } } });
		}

		void BringBack(FGuid Id, int32 Number)
		{
			UGloamGameInstance* Slots = Game();
			if (!Slots) { return; }
			const bool bDone = Slots->RestoreHero(Id, Number);
			if (!bDone) { Deny(TEXT("That copy could not be brought back. It is damaged, or the disk is full.")); }
			Reload();
			View = EView::Heroes;
			const int32 Row = Heroes.IndexOfByPredicate([&Id](const FGloamHeroSummary& One) { return One.Id == Id; });
			if (Row != INDEX_NONE) { Choose(Row); }
			if (bDone && Row != INDEX_NONE)
			{
				Cue(EGloamCue::LevelUp);
				Say(FString::Printf(TEXT("%s is back, at level %d."), Heroes[Row].HeroName.IsEmpty() ? TEXT("That hero") : *Heroes[Row].HeroName, Heroes[Row].Level), Teal);
			}
			Turn(Heroes.IsValidIndex(Chosen) ? RowBase + Chosen : static_cast<int32>(NewId));
		}

		// Both lists, the copies of one hero and the lost heroes, with more about the marked row beside them.
		void DrawCopies(FGloamGui& G)
		{
			const bool bLost = View == EView::Lost;
			const TArray<FGloamHeroCopy>& Rows = bLost ? Lost : Copies;
			G.Heading(96.f, 56.f, bLost ? FString(TEXT("Lost heroes")) : FString::Printf(TEXT("Older copies of %s"), *OfWhom), 40.f);
			G.Rule(102.f, 134.f, 700.f);

			const FSlateRect ListView(88.f, 164.f, 866.f, 164.f + CopyHigh);
			G.BeginScroll(ListView);
			for (int32 i = 0; i < Rows.Num(); ++i)
			{
				const FGloamHeroCopy& One = Rows[i];
				const FString Day = DateWords(One.Taken);
				const FString What = FString::Printf(TEXT("level %d, floor %d, %s"), One.Who.Level, One.Who.CurrentFloor, *Clock(One.Who.SecondsPlayed));
				DrawEntry(G, CopyBase + i, i == Marked, Box(96.f, 168.f + i * RowStep - CopyScroll.Now, 760.f, RowHigh), One.Who,
					!bLost ? Day : One.Who.HeroName.IsEmpty() ? FString(TEXT("Unknown hero")) : One.Who.HeroName, bLost ? What + TEXT(", copy of ") + Day : What);
			}
			G.EndScroll(ListView, CopyScroll, Rows.Num() * RowStep);

			G.Plate(FSlateRect(930.f, 164.f, 1824.f, 984.f), WithAlpha(GloamStyle::Plate, 0.94f), BrassDim, 20.f);
			const float X = 970.f;
			const float Room = 814.f;
			if (!Rows.IsValidIndex(Marked))
			{
				G.Fit(Box(X, 196.f, Room, 44.f), TEXT("No copies yet"), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				G.Para(X, 250.f, Room, TEXT("A copy is kept each time you choose this hero, after every boss and at every fifth level."), 20.f, Ink);
				G.Prompts({ { EGloamKey::Back, TEXT("Back") } }, 96.f);
				return;
			}

			const FGloamHeroCopy& Copy = Rows[Marked];
			const bool bNow = !bLost && !Present.Who.bDamaged;               // there is something to compare with
			G.ClassPicture(Copy.Who.HeroClass, Box(1668.f, 186.f, 128.f, 128.f));
			G.Fit(Box(X, 192.f, 680.f, 44.f), Copy.Who.HeroName.IsEmpty() ? FString(TEXT("Unknown hero")) : Copy.Who.HeroName, 30.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(Box(X, 242.f, 680.f, 32.f), FString::Printf(TEXT("%s. Copy of %s."), *GloamClassText::Word(Copy.Who.HeroClass), *DateWords(Copy.Taken)), 20.f, Ink);

			const float ColA = X + 540.f;
			const float ColB = X + Room;
			float Y = 330.f;
			if (bNow) { G.Fit(FSlateRect(X + 300.f, Y, ColA, Y + 30.f), TEXT("Now"), 18.f, InkDim, EGloamAlign::Right); }
			G.Fit(FSlateRect(ColA + 30.f, Y, ColB, Y + 30.f), TEXT("In this copy"), 18.f, InkDim, EGloamAlign::Right);
			Y += 32.f;
			G.Rule(X + 5.f, Y, Room);
			Y += 8.f;
			auto Line = [&](const TCHAR* Name, const FString& Before, const FString& After)
			{
				G.Fit(FSlateRect(X, Y, X + 300.f, Y + 34.f), Name, 20.f, Ink);
				if (bNow) { G.Fit(FSlateRect(X + 300.f, Y, ColA, Y + 34.f), Before, 20.f, Ink, EGloamAlign::Right, EGloamFace::Bold); }
				G.Fit(FSlateRect(ColA + 30.f, Y, ColB, Y + 34.f), After, 20.f, bNow && Before == After ? InkDim : Amber, EGloamAlign::Right, EGloamFace::Bold);
				Y += 34.f;
			};
			Line(TEXT("Level"), FString::FromInt(Present.Who.Level), FString::FromInt(Copy.Who.Level));
			Line(TEXT("Floor"), FString::FromInt(Present.Who.CurrentFloor), FString::FromInt(Copy.Who.CurrentFloor));
			Line(TEXT("Deepest floor"), FString::FromInt(Present.Who.DeepestFloor), FString::FromInt(Copy.Who.DeepestFloor));
			Line(TEXT("Time played"), Clock(Present.Who.SecondsPlayed), Clock(Copy.Who.SecondsPlayed));
			Line(TEXT("Bosses felled"), FString::FromInt(Present.BossesFelled), FString::FromInt(Copy.BossesFelled));
			Line(TEXT("Filings"), Short(Present.Filings), Short(Copy.Filings));

			Y += 24.f;
			Y += G.Para(X, Y, Room, bNow ? TEXT("Bringing this copy back turns the whole hero back to that day: level, points, gear, satchel, skills, lenses, contracts and filings. What you have now is kept as a copy first.")
				: TEXT("There is no save of this hero that can be read. A copy brings the hero back as on that day, with level, gear, satchel, skills, lenses, contracts and filings."), 20.f, Ink) + 14.f;
			Y += G.Para(X, Y, Room, TEXT("Tobit's chest is not turned back with a hero. What lies in it now stays in it. An item that was taken out of it after that day is not in this copy, and one that another hero has taken since may then exist twice."), 20.f, Ink) + 14.f;
			G.Para(X, Y, Room, FString::Printf(TEXT("Up to %d copies of each hero are kept: the newest %d, and some from older days."), FGloamBackups::Most, FGloamBackups::Newest), 18.f, InkDim);
			G.Prompts({ { EGloamKey::Accept, bLost ? TEXT("See the copies") : TEXT("Bring it back"), 0.f, false }, { EGloamKey::Back, TEXT("Back") } }, 96.f);
		}

		void DrawRow(FGloamGui& G, int32 Index, const FSlateRect& R)
		{
			const FGloamHeroSummary& Who = Heroes[Index];
			DrawEntry(G, RowBase + Index, Index == Chosen, R, Who, Who.HeroName.IsEmpty() ? FString(TEXT("Unknown hero")) : Who.HeroName,
				Who.bDamaged ? FString(TEXT("This save and its backup cannot be read"))
				: FString::Printf(TEXT("%s, level %d, floor %d, %s"), *GloamClassText::Word(Who.HeroClass), Who.Level, Who.CurrentFloor, *Clock(Who.SecondsPlayed)));
		}

		void DrawEntry(FGloamGui& G, int32 Id, bool bChosen, const FSlateRect& R, const FGloamHeroSummary& Who, const FString& Title, const FString& Under)
		{
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, bChosen ? Brass : BrassDim, 14.f, CutTL | CutBR);
			if (bChosen) { G.Rect(FSlateRect(R.Right - 8.f, R.Top + 14.f, R.Right - 4.f, R.Bottom - 14.f), Amber); }
			if (Who.bDamaged) { G.Lantern(FVector2f(R.Left + 46.f, R.Top + 52.f), 62.f, InkDim, 0.f); }
			else { G.ClassPicture(Who.HeroClass, Box(R.Left + 8.f, R.Top + 7.f, 78.f, 78.f)); }
			G.Fit(FSlateRect(R.Left + 92.f, R.Top + 10.f, R.Right - 24.f, R.Top + 48.f), Title, 24.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Left + 92.f, R.Top + 50.f, R.Right - 24.f, R.Top + 82.f), Under, 18.f, InkDim);
			if (bLit) { G.FocusFrame(R, 16.f); }
		}

		void DrawChosen(FGloamGui& G, const FGloamHeroSummary& Who)
		{
			const float X = 970.f;
			if (!Who.bDamaged) { G.ClassPicture(Who.HeroClass, Box(1668.f, 186.f, 128.f, 128.f)); }
			G.Fit(Box(X, 192.f, 680.f, 44.f), Who.HeroName.IsEmpty() ? FString(TEXT("Unknown hero")) : Who.HeroName, 30.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			const FSlateRect DeleteBox = Box(X, 896.f, 380.f, 62.f);
			if (Who.bDamaged)
			{
				G.Para(X, 250.f, 800.f, TEXT("Neither the save nor its backup could be read. Nothing has been removed from the disk. Look at the older copies: one of them may bring this hero back. You may also delete it here."), 20.f, Ink);
				G.Button(DeleteId, DeleteBox, TEXT("Hold to delete"), true, FString(), 0.9f);
				return;
			}
			G.Fit(Box(X, 242.f, 680.f, 32.f), FString::Printf(TEXT("%s, level %d.   Deepest floor %d.   Played %s."), *GloamClassText::Word(Who.HeroClass), Who.Level, Who.DeepestFloor, *Clock(Who.SecondsPlayed)), 20.f, Ink);
			if (Who.LastPlayed.GetTicks() > 0)
			{
				G.Fit(Box(X, 276.f, 800.f, 32.f), FString::Printf(TEXT("Last delve on %s."), *DateWords(Who.LastPlayed)), 18.f, InkDim);
			}
			G.Button(HomeId, Box(X, 322.f, 814.f, 84.f), TEXT("To the Mooring"), true, Waits.bWaits ? TEXT("the floor that waits below is given up") : TEXT("stash, bench, lenses and the bell"));
			if (Waits.bWaits) { G.Button(CurrentId, Box(X, 418.f, 814.f, 72.f), TEXT("Go on where you left it"), true, Waits.Words().ToString()); }
			else { G.Button(CurrentId, Box(X, 418.f, 814.f, 72.f), FString::Printf(TEXT("Straight down to floor %d"), Who.CurrentFloor)); }
			G.Fit(Box(X, 504.f, 800.f, 34.f), Waits.bWaits ? TEXT("Or begin at an earlier landing, and give up the floor that waits") : TEXT("Or begin at an earlier landing"), 20.f, InkDim);

			const int32 Num = Landings(Who);
			const FSlateRect FloorView(X - 8.f, 544.f, 1792.f, 544.f + FloorHigh + 12.f);
			G.BeginScroll(FloorView);
			for (int32 i = 0; i < Num; ++i)
			{
				G.Button(FloorBase + i, Box(X + (i % 6) * 137.f, 552.f + (i / 6) * 68.f - FloorScroll.Now, 125.f, 56.f), FString::FromInt(1 + i * GloamConst::BossEvery));
			}
			G.EndScroll(FloorView, FloorScroll, FMath::DivideAndRoundUp(Num, 6) * 68.f + 8.f);
			G.Button(DeleteId, DeleteBox, TEXT("Hold to delete"), true, FString(), 0.9f);
			G.Fit(FSlateRect(X + 400.f, DeleteBox.Top, 1784.f, DeleteBox.Bottom), TEXT("A copy stays under Lost heroes."), 18.f, InkDim);
		}

		TArray<FGloamHeroSummary> Heroes;
		TArray<FGloamHeroCopy> Lost;
		TArray<FGloamHeroCopy> Copies;
		FGloamHeroCopy Present;                              // of the hero whose copies are shown
		FString OfWhom;
		EView View = EView::Heroes;
		int32 Marked = 0;                                    // row in Copies or Lost
		int32 LostRow = INDEX_NONE;
		FGloamScroll CopyScroll;
		int32 Chosen = 0;
		GloamFloorSave::FGlance Waits;                       // the floor the chosen hero has left half explored
		FGloamScroll ListScroll;
		FGloamScroll FloorScroll;
	};

	// ------------------------------------------------------------ New hero

	// One card per class, more about the chosen one below them, then the name and the buttons.
	// The stick walks along the cards; A takes one.
	class FNewHeroPage : public FGloamPage
	{
	public:
		virtual void Opened() override { Name = GloamMenus::RollName(); }
		virtual int32 FirstFocus() const override { return CardBase + Chosen; }
		virtual bool Typing() const override { return true; }

		virtual void Typed(TCHAR Letter) override
		{
			if (Letter == TEXT('\b'))
			{
				bOwnWords = true;
				Name.LeftChopInline(1);
				return;
			}
			const bool bAllowed = FChar::IsAlnum(Letter) || Letter == TEXT(' ') || Letter == TEXT('-') || Letter == TEXT('\'');
			if (!bAllowed) { return; }
			if (!bOwnWords) { Name.Reset(); bOwnWords = true; }          // the first letter replaces the rolled name
			if (Name.Len() < GloamMenus::MaxName && !(Name.IsEmpty() && Letter == TEXT(' '))) { Name.AppendChar(Letter); }
		}

		virtual void Focused(int32 Id, bool bByPad) override { if (bByPad && IsCard(Id)) { Chosen = Id - CardBase; } }

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (IsCard(Id))
			{
				if (Direction == EGloamKey::Down || Direction == EGloamKey::Up) { SetFocus(BeginId); return true; }
				const int32 Along = Direction == EGloamKey::Right ? 1 : ClassCount - 1;
				SetFocus(CardBase + (Id - CardBase + Along) % ClassCount);
				return true;
			}
			if (Direction == EGloamKey::Up || Direction == EGloamKey::Down) { SetFocus(CardBase + Chosen); return true; }
			return false;
		}

		virtual void Draw(FGloamGui& G) override
		{
			GloamMenus::Backdrop(G, FVector2f(960.f, 440.f), 0.30f);
			G.Heading(96.f, 34.f, TEXT("Who goes down?"), 36.f);
			G.Rule(102.f, 104.f, 700.f);
			for (int32 i = 0; i < ClassCount; ++i) { DrawCard(G, static_cast<EGloamHeroClass>(i), CardBase + i, Box(96.f + i * 348.f, 122.f, 336.f, 490.f)); }
			DrawMore(G, static_cast<EGloamHeroClass>(Chosen), FSlateRect(96.f, 626.f, 1824.f, 830.f));

			const FSlateRect Field = Box(96.f, 872.f, 560.f, 84.f);
			G.Text(96.f, 840.f, FString::Printf(TEXT("Name. A keyboard may type here, up to %d letters."), GloamMenus::MaxName), 18.f, InkDim);
			G.Plate(Field, Night, Brass, 14.f, CutTL | CutBR);
			G.Fit(FSlateRect(Field.Left + 26.f, Field.Top, Field.Right - 26.f, Field.Bottom), Name, 32.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
			if (FMath::Fmod(G.Time, 1.0) < 0.55)
			{
				const float Caret = FMath::Min(Field.Right - 22.f, Field.Left + 30.f + G.Measure(Name, 32.f, EGloamFace::Bold).X);
				G.Rect(FSlateRect(Caret, Field.Top + 20.f, Caret + 3.f, Field.Bottom - 20.f), Amber);
			}
			G.Button(OtherId, Box(680.f, 872.f, 270.f, 84.f), TEXT("Another name"));
			G.Button(BeginId, Box(966.f, 872.f, 580.f, 84.f), TEXT("Begin"), true, TEXT("as the ") + GloamClassText::Word(static_cast<EGloamHeroClass>(Chosen)));
			G.Button(BackId, Box(1562.f, 872.f, 262.f, 84.f), TEXT("Back"));

			// Typing takes the letter keys, so without a pad the button above serves instead of a key.
			TArray<FGloamPrompt> List = { { EGloamKey::Accept, IsCard(G.Focus) ? TEXT("Take this one") : TEXT("Choose"), 0.f, false } };
			if (G.bPad) { List.Add({ EGloamKey::Act, TEXT("Another name") }); }
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List, 96.f);
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Act)
			{
				Name = GloamMenus::RollName();
				bOwnWords = false;
				Cue(EGloamCue::UiMove);
			}
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (IsCard(Id))
			{
				Chosen = Id - CardBase;
				Cue(EGloamCue::UiAccept);
				if (bByPad) { SetFocus(BeginId); }
				return;
			}
			if (Id == OtherId) { Press(EGloamKey::Act); return; }
			if (Id == BackId) { Cue(EGloamCue::UiBack); Back(); return; }
			if (Id != BeginId) { return; }
			UGloamGameInstance* Slots = Game();
			FString Clean = Name.TrimStartAndEnd();
			if (Clean.IsEmpty()) { Clean = GloamMenus::RollName(); }
			if (!Slots || !Mode()) { return; }
			if (!Slots->CreateHero(Clean, false, static_cast<EGloamHeroClass>(Chosen))) { Deny(TEXT("The new hero could not be saved.")); return; }
			Cue(EGloamCue::UiAccept);
			// A player who has never been here goes straight to the first foe and sees the harbor two floors later. All others begin at home.
			if (GloamLessons::IsNewPlayer()) { Begin(Ui(), Mode(), 1); } else { GoHome(Ui(), Mode()); }
		}

		virtual void Back() override
		{
			if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(From == EGloamScreen::Title ? EGloamScreen::Title : EGloamScreen::HeroSelect); }
		}

	private:
		static constexpr int32 BeginId = 1;
		static constexpr int32 OtherId = 2;
		static constexpr int32 BackId = 3;
		static constexpr int32 CardBase = 11;
		static constexpr int32 ClassCount = static_cast<int32>(EGloamHeroClass::Count);

		static bool IsCard(int32 Id) { return Id >= CardBase && Id < CardBase + ClassCount; }

		struct FPitch { const TCHAR* Style; const TCHAR* Gauge; };

		static const FPitch& Pitch(EGloamHeroClass Which)
		{
			static const FPitch Rows[] = {
				{ TEXT("From afar, with lamplight"), TEXT("Spells cost it. It comes back by itself.") },
				{ TEXT("Up close, with a great maul"), TEXT("Every blow builds it. Skills let it out.") },
				{ TEXT("Always moving, with a hound"), TEXT("Skills cost it. It comes back fast.") },
				{ TEXT("Very close and very quick"), TEXT("Different skills one after another build it.") },
				{ TEXT("Builds machines that fight"), TEXT("The more of it, the slower it falls again.") } };
			static_assert(UE_ARRAY_COUNT(Rows) == ClassCount, "One row per class");
			return Rows[FMath::Clamp(static_cast<int32>(Which), 0, ClassCount - 1)];
		}

		void DrawCard(FGloamGui& G, EGloamHeroClass Which, int32 Id, const FSlateRect& R)
		{
			const FGloamClassInfo& Kind = GloamRules::Class(Which);
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			const bool bTaken = Id == CardBase + Chosen;
			const float Strength = bTaken ? 1.f : 0.62f;
			G.Plate(R, bTaken ? FLinearColor(0.050f, 0.045f, 0.036f, 0.97f) : WithAlpha(GloamStyle::Plate, 0.95f), bTaken ? Brass : BrassDim, 26.f, CutAll, bTaken ? 3.f : 2.f);

			const FVector2f Mid((R.Left + R.Right) * 0.5f, R.Top + 142.f);
			if (bTaken) { for (int32 i = 4; i > 0; --i) { G.Disc(Mid, 34.f * i, WithAlpha(Kind.GaugeColour, 0.035f)); } }
			G.Picture(GloamMenus::PortraitName(Which), GloamClassText::Word(Which), FSlateRect(Mid.X - 120.f, R.Top + 18.f, Mid.X + 120.f, R.Top + 258.f), Brass, Strength);

			const float X = R.Left + 26.f;
			const float Side = R.Right - R.Left - 52.f;
			G.Fit(Box(X, R.Top + 266.f, Side, 46.f), GloamClassText::Word(Which), 30.f, bTaken ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
			G.Fit(Box(X, R.Top + 312.f, Side, 32.f), Pitch(Which).Style, 19.f, Brass, EGloamAlign::Centre);
			float Y = R.Top + 356.f;
			auto Fact = [&](const TCHAR* Word, float Value, float Least, float Most, const FLinearColor& Tone)
			{
				G.Fit(FSlateRect(X, Y, X + 92.f, Y + 30.f), Word, 18.f, Ink);
				const FSlateRect Bar(X + 98.f, Y + 11.f, X + Side, Y + 19.f);
				G.Rect(Bar, Night);
				G.Rect(FSlateRect(Bar.Left, Bar.Top, FMath::Lerp(Bar.Left, Bar.Right, FMath::Clamp((Value - Least) / (Most - Least), 0.08f, 1.f)), Bar.Bottom), WithAlpha(Tone, Strength));
				Y += 32.f;
			};
			Fact(TEXT("Health"), Kind.BaseHealth, 50.f, 125.f, Coral);
			Fact(TEXT("Speed"), Kind.MoveSpeed, 460.f, 560.f, Brass);
			G.Rect(Box(X, R.Top + 438.f, 8.f, 28.f), Kind.GaugeColour);
			G.Fit(FSlateRect(X + 20.f, R.Top + 434.f, X + Side, R.Top + 470.f), Kind.GaugeName.ToString(), 20.f, FMath::Lerp(Kind.GaugeColour, Ink, 0.35f), EGloamAlign::Left, EGloamFace::Bold);
			if (bLit) { G.FocusFrame(R, 28.f); }
		}

		// What the cards have no room for: the words, the gauge, and the first three skills.
		void DrawMore(FGloamGui& G, EGloamHeroClass Which, const FSlateRect& R)
		{
			const FGloamClassInfo& Kind = GloamRules::Class(Which);
			G.Plate(R, WithAlpha(GloamStyle::Plate, 0.95f), BrassDim, 18.f, CutTL | CutBR);
			const float X = R.Left + 28.f;
			constexpr float Room = 1010.f;
			G.Para(X, R.Top + 16.f, Room, Kind.Blurb.ToString(), 20.f, Ink, 4);
			G.Fit(Box(X, R.Bottom - 52.f, Room, 36.f), Kind.GaugeName.ToString() + TEXT(". ") + Pitch(Which).Gauge, 20.f, FMath::Lerp(Kind.GaugeColour, Ink, 0.35f));
			const float Side = R.Left + 1080.f;
			for (int32 i = 0; i < 3; ++i)
			{
				const EGloamSpell Skill = Kind.Spells[i];
				if (Skill == EGloamSpell::None) { continue; }
				const FGloamSpellInfo& Row = GloamRules::Spell(Skill);
				const float Y = R.Top + 12.f + i * 62.f;
				G.SpellPicture(Skill, Box(Side, Y, 56.f, 56.f));
				G.Fit(FSlateRect(Side + 74.f, Y, R.Right - 150.f, Y + 56.f), Row.Name.ToString(), 21.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
				G.Fit(FSlateRect(R.Right - 146.f, Y, R.Right - 28.f, Y + 56.f), i == 0 ? FString(TEXT("basic")) : FString::Printf(TEXT("level %d"), Row.UnlockLevel), 18.f, InkDim, EGloamAlign::Right);
			}
		}

		FString Name;
		bool bOwnWords = false;
		int32 Chosen = 0;
	};

	// ------------------------------------------------------------ Pause

	class FPausePage : public FGloamPage
	{
	public:
		virtual int32 FirstFocus() const override { return ResumeId; }

		// The build is read once: nothing changes it while this page is open.
		virtual void Opened() override
		{
			if (const UGloamHero* Who = Hero()) { Build = FGloamBuild::Make(*Who); }
			const AGloamGameMode* Delve = Mode();
			bBuild = Delve && Delve->IsAtMooring();                    // out in the delve the omens come first
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Act && Hero()) { bBuild = !bBuild; Cue(EGloamCue::UiMove); }
			else if (Key == EGloamKey::Mark && Hero() && Ui()) { Cue(EGloamCue::UiAccept); Ui()->OpenScreen(EGloamScreen::TravelBook); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			G.Cover(FLinearColor(0.f, 0.f, 0.f, 0.66f), FLinearColor(0.f, 0.f, 0.f, 0.80f));
			G.Plate(Box(96.f, 96.f, 600.f, 884.f), WithAlpha(GloamStyle::Plate, 0.97f), Brass, 24.f);
			G.Heading(136.f, 122.f, TEXT("Paused"), 38.f);
			if (const FText Why = UGloamPadGuard::Words(Host); !Why.IsEmpty()) { G.ParaIn(FSlateRect(320.f, 116.f, 672.f, 184.f), Why.ToString(), 16.f, Coral); }
			const AGloamGameMode* Delve = Mode();
			const UGloamHero* Who = Hero();
			const bool bAtHome = Delve && Delve->IsAtMooring();
			if (Who)
			{
				const FString Where = bAtHome ? FString(TEXT("at the Mooring")) : FString::Printf(TEXT("on floor %d"), Delve ? Delve->GetFloorInfo().Floor : Who->Data().CurrentFloor);
				GloamBookArt::NameFrameOf(G, FSlateRect(128.f, 186.f, 664.f, 226.f), *Who);
				G.Fit(Box(136.f, 190.f, 520.f, 32.f), FString::Printf(TEXT("%s, %s, level %d, %s"), *Who->Data().HeroName, *GloamClassText::Word(Who->HeroClass()), Who->Data().Level, *Where), 20.f, Ink);
			}

			float Y = 240.f;
			auto Row = [&](int32 Id, const FString& Label, bool bEnabled = true, const FString& Under = FString())
			{
				G.Button(Id, Box(136.f, Y, 520.f, RowHigh), Label, bEnabled, Under, 0.f, EGloamAlign::Left);
				Y += RowHigh + 10.f;
			};
			auto Left = [](int32 Points) { return Points > 0 ? FString::Printf(TEXT("  (%d to spend)"), Points) : FString(); };
			const bool bCaster = !Who || Who->HeroClass() == EGloamHeroClass::Wizard;
			const int32 Open = Who ? GloamHeroParts::FillablePlaces(*Who) : 0;
			Row(ResumeId, TEXT("Resume"));
			Row(SatchelId, TEXT("Satchel"));
			Row(SkillsId, (bCaster ? TEXT("Spells") : TEXT("Skills")) + Left(Who ? Who->Data().SpellPoints : 0));
			Row(LensesId, TEXT("Lenses") + (Open > 0 ? FString::Printf(TEXT("  (%d to set)"), Open) : FString()));
			Row(AttributesId, TEXT("Attributes") + Left(Who ? Who->Data().AttributePoints : 0));
			Row(MasteriesId, TEXT("Masteries") + Left(Who ? Who->MasteryPoints() : 0));
			Row(FieldBookId, TEXT("Field book"));
			if (GloamFirsts::IsHere(Mode(), EGloamFirst::Chart)) { Row(ChartId, TEXT("Chart")); }
			if (!bAtHome) { Row(HomeId, TEXT("Return to the Mooring"), MayGoHome(), MayGoHome() ? FString() : FString(TEXT("not while something is hunting you"))); }
			Row(OptionsId, TEXT("Options"));
			Row(LeaveId, TEXT("Leave to title"));
			// Orla has not told a new player of her contracts yet: at home nothing else would stand here.
			const bool bContracts = GloamFirsts::IsHere(Mode(), EGloamFirst::Contracts);
			if ((bBuild || (bAtHome && !bContracts)) && Who) { Build.Draw(G, FSlateRect(1184.f, 96.f, 1824.f, 980.f)); }
			else { DrawSide(G, Delve, Who, bAtHome); }
			G.Prompts({ { EGloamKey::Accept, TEXT("Choose"), 0.f, false }, { EGloamKey::Act, !bBuild || (bAtHome && !bContracts) ? TEXT("Your build") : bAtHome ? TEXT("Contracts") : TEXT("This floor") },
				{ EGloamKey::Mark, TEXT("Travel book") }, { EGloamKey::Back, TEXT("Resume") } }, 96.f);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamUi* Screens = Ui();
			if (!Screens) { return; }
			if (Id == HomeId && !MayGoHome()) { Deny(TEXT("Not while something is hunting you.")); return; }
			Cue(EGloamCue::UiAccept);
			switch (Id)
			{
			case ResumeId:     Screens->CloseScreen(); break;
			case SatchelId:    Screens->OpenScreen(EGloamScreen::Satchel); break;
			case SkillsId:     Screens->OpenScreen(EGloamScreen::Spells); break;
			case LensesId:     Screens->OpenScreen(EGloamScreen::Lenses); break;
			case AttributesId: Screens->OpenScreen(EGloamScreen::Attributes); break;
			case MasteriesId:  Screens->OpenScreen(EGloamScreen::Masteries); break;
			case FieldBookId:  Screens->OpenScreen(EGloamScreen::FieldBook); break;
			case ChartId:      Screens->OpenScreen(EGloamScreen::Chart); break;
			case OptionsId:    Screens->OpenScreen(EGloamScreen::Options); break;
			case HomeId:
				Ask(TEXT("Return to the Mooring?"), TEXT("This floor is given up. What lies on the ground stays there. The bell brings you back to the same depth, on a new floor.") + GloamVowWorld::HomeWords(Host),
					{ { TEXT("Return"), [this]() { GoHome(Ui(), Mode()); } }, { TEXT("Stay"), nullptr } });
				break;
			case LeaveId:
				Ask(TEXT("Leave to the title?"), LeaveWords(),
					{ { TEXT("Leave"), [this]() { LeaveToTitle(Ui(), Mode()); } }, { TEXT("Stay"), nullptr } });
				break;
			default: break;
			}
		}

		virtual void Back() override { if (UGloamUi* Screens = Ui()) { Screens->CloseScreen(); } }

	private:
		enum : int32 { ResumeId = 1, SatchelId, SkillsId, LensesId, AttributesId, MasteriesId, HomeId, OptionsId, LeaveId, FieldBookId, ChartId };
		static constexpr float RowHigh = 56.f;                         // eleven rows fit

		FGloamBuild Build;
		bool bBuild = false;

		// What becomes of the floor. A lent hero keeps nothing, and at the harbour there is no floor to keep.
		FString LeaveWords() const
		{
			const UGloamGameInstance* Slots = Game();
			const AGloamGameMode* Delve = Mode();
			if (Slots && Slots->IsTemporary()) { return TEXT("What this hero does is not kept, and neither is this floor."); }
			if (Delve && Delve->IsAtMooring()) { return TEXT("Your hero is saved."); }
			return TEXT("Your hero is saved, and so is this floor. Continue brings you back to where you stand now. A boss you are fighting begins afresh.");
		}

		bool MayGoHome() const
		{
			const APlayerController* Player = Host ? Host->GetOwningPlayer() : nullptr;
			const AGloamWizard* Body = Player ? ::Cast<AGloamWizard>(Player->GetPawn()) : nullptr;
			return Body && Body->MayCallHome();
		}

		// What hangs over this floor, and how the contracts stand.
		void DrawSide(FGloamGui& G, const AGloamGameMode* Delve, const UGloamHero* Who, bool bAtHome)
		{
			if (!Who) { return; }
			const FSlateRect R(1184.f, 96.f, 1824.f, 980.f);
			G.Plate(R, WithAlpha(GloamStyle::Plate, 0.97f), BrassDim, 24.f);
			const float X = R.Left + 32.f;
			const float Room = R.Right - R.Left - 64.f;
			float Y = R.Top + 24.f;
			if (Delve && !bAtHome)
			{
				const TArray<EGloamOmen>& Omens = Delve->GetOmens();
				G.Fit(Box(X, Y, Room, 38.f), Who->Tide() > 0 ? FString::Printf(TEXT("This floor, at tide %d"), Who->Tide()) : FString(TEXT("This floor")), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				Y += 48.f;
				if (Omens.Num() == 0) { G.Fit(Box(X, Y, Room, 32.f), TEXT("No omens. The water is still."), 19.f, InkDim); Y += 42.f; }
				for (int32 i = 0; i < FMath::Min(3, Omens.Num()); ++i)
				{
					G.Picture(GloamHeroParts::EnumIcon(TEXT("T_Omen_"), Omens[i]), FString(), Box(X, Y + 2.f, 76.f, 76.f), Brass);
					G.Fit(Box(X + 94.f, Y, Room - 94.f, 34.f), GloamRules::OmenName(Omens[i]).ToString(), 21.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
					G.ParaIn(FSlateRect(X + 94.f, Y + 34.f, X + Room, Y + 94.f), GloamRules::OmenBlurb(Omens[i]).ToString(), 18.f, FMath::Lerp(InkDim, Ink, 0.6f));
					Y += 96.f;
				}
				if (!GloamFirsts::IsHere(Mode(), EGloamFirst::Contracts)) { return; }
				G.Rule(X + 5.f, Y + 8.f, Room);
				Y += 26.f;
			}
			G.Fit(Box(X, Y, Room, 38.f), TEXT("Contracts"), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			Y += 48.f;
			for (int32 i = 0; i < FMath::Min(GloamConst::ContractCount, Who->Data().Contracts.Num()); ++i)
			{
				const FGloamContractState& One = Who->Data().Contracts[i];
				GloamHeroParts::ContractPicture(G, One, Box(X, Y + 2.f, 76.f, 76.f));
				G.Para(X + 94.f, Y, Room - 94.f, GloamRules::ContractLine(One).ToString(), 19.f, Ink, 2);
				if (One.IsDone()) { G.Fit(Box(X + 94.f, Y + 56.f, Room - 94.f, 30.f), TEXT("Orla has the reward."), 18.f, Teal); }
				else
				{
					const FSlateRect Bar = Box(X + 94.f, Y + 64.f, Room - 94.f, 8.f);
					G.Rect(Bar, Night);
					G.Rect(FSlateRect(Bar.Left, Bar.Top, FMath::Lerp(Bar.Left, Bar.Right, FMath::Clamp(static_cast<float>(One.Have) / FMath::Max(1, One.Need), 0.f, 1.f)), Bar.Bottom), Amber);
				}
				Y += 104.f;
			}
			if (Who->Data().Contracts.Num() == 0) { G.Fit(Box(X, Y, Room, 32.f), TEXT("Ask Orla at the bell."), 19.f, InkDim); }
		}
	};

	// ------------------------------------------------------------ Options

	struct FOptionRow
	{
		const TCHAR* Name;
		const TCHAR* Help;
		float FGloamOptions::* Number;       // one of these two is set
		bool FGloamOptions::* Switch;
		float Low;
		float High;
		float Step;
	};

	const TArray<FOptionRow>& OptionRows()
	{
		static const TArray<FOptionRow> Rows = {
			{ TEXT("Overall volume"), TEXT("The loudness of everything."), &FGloamOptions::MasterVolume, nullptr, 0.f, 1.f, 0.05f },
			{ TEXT("Effects volume"), TEXT("Spells, foes and menus."), &FGloamOptions::EffectsVolume, nullptr, 0.f, 1.f, 0.05f },
			{ TEXT("Ambience volume"), TEXT("The drone, the drips and the slow tick of the deep."), &FGloamOptions::AmbienceVolume, nullptr, 0.f, 1.f, 0.05f },
			{ TEXT("Camera shake"), TEXT("How far blows and sights move or bend the view. At zero it only follows you."), &FGloamOptions::ShakeScale, nullptr, 0.f, 1.f, 0.05f },
			{ TEXT("Aim assist"), TEXT("How strongly spells lean toward the foe nearest your aim. Used with a pad only."), &FGloamOptions::AimAssist, nullptr, 0.f, 1.f, 0.05f },
			{ TEXT("Move stick dead zone"), TEXT("How far the left stick must travel before your hero walks. Raise it if they wander off on their own."), &FGloamOptions::MoveDeadZone, nullptr, 0.05f, 0.60f, 0.01f },
			{ TEXT("Aim stick dead zone"), TEXT("How far the right stick must travel before it steers your aim."), &FGloamOptions::AimDeadZone, nullptr, 0.05f, 0.60f, 0.01f },
			{ TEXT("Rumble"), TEXT("Lets the pad shake when you are hurt or something heavy lands."), nullptr, &FGloamOptions::bRumble, 0.f, 0.f, 0.f },
			{ TEXT("Weight of blows"), TEXT("Holds the picture for an instant when something heavy lands."), nullptr, &FGloamOptions::bHitStop, 0.f, 0.f, 0.f },
			{ TEXT("Lock-on"), TEXT("Pressing the right stick keeps your aim on one foe until you press it again."), nullptr, &FGloamOptions::bLockOn, 0.f, 0.f, 0.f },
			{ TEXT("Damage numbers"), TEXT("Shows the figures that rise from everything that is struck."), nullptr, &FGloamOptions::bDamageNumbers, 0.f, 0.f, 0.f },
			{ TEXT("Hand turns back by itself"), TEXT("For heroes with a second calling: after one borrowed skill your own skills return to X, Y and RB."), nullptr, &FGloamOptions::bHandTurnsBack, 0.f, 0.f, 0.f },
		};
		return Rows;
	}

	class FOptionsPage : public FGloamPage
	{
	public:
		virtual void Opened() override { if (const UGloamGameInstance* Slots = Game()) { Mine = Slots->GetOptions(); } }
		virtual int32 FirstFocus() const override { return 1; }
		virtual void Closing() override { Commit(); }

		virtual void Step(float DeltaTime) override
		{
			// A drag changes the value many times a second. Writing the file waits until it settles.
			if (bDirty && (Quiet -= DeltaTime) <= 0.f) { Commit(); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			if (From == EGloamScreen::Title) { GloamMenus::Backdrop(G, FVector2f(1540.f, 620.f), 0.30f); }
			else { G.Cover(FLinearColor(0.004f, 0.006f, 0.008f, 0.96f), FLinearColor(0.010f, 0.012f, 0.014f, 0.97f)); }
			G.Heading(96.f, 56.f, TEXT("Options"), 40.f);
			G.Rule(102.f, 134.f, 700.f);
			const TArray<FOptionRow>& Rows = OptionRows();
			for (int32 i = 0; i < Rows.Num(); ++i) { DrawRow(G, Rows[i], i + 1, Box(96.f, 158.f + i * RowStep, 1140.f, RowHigh)); }
			DrawPicture(G, Box(96.f, 158.f + Rows.Num() * RowStep, 1140.f, RowHigh));
			DrawChoice(G, WindowId, Box(96.f, 158.f + (Rows.Num() + 1) * RowStep, 1140.f, RowHigh), TEXT("Screen"), GloamWindow::IsFull() ? TEXT("Full screen") : TEXT("In a window"));
			G.Button(ResetId, Box(96.f, 158.f + (Rows.Num() + 2) * RowStep + 8.f, 420.f, 58.f), TEXT("Restore defaults"));
			G.Button(HintsId, Box(536.f, 158.f + (Rows.Num() + 2) * RowStep + 8.f, 700.f, 58.f), GloamLessons::IsOn() ? TEXT("Hints for beginners: on") : TEXT("Hints for beginners: off"));

			const FSlateRect Side(1290.f, 166.f, 1824.f, 520.f);
			G.Plate(Side, WithAlpha(GloamStyle::Plate, 0.95f), BrassDim, 18.f);
			const int32 At = G.Focus - 1;
			const bool bPicture = G.Focus == PictureId;
			const bool bWindow = G.Focus == WindowId;
			const FString Title = Rows.IsValidIndex(At) ? Rows[At].Name : bPicture ? TEXT("Picture quality") : bWindow ? TEXT("Screen") : G.Focus == HintsId ? TEXT("Hints for beginners") : TEXT("Restore defaults");
			const FString Help = Rows.IsValidIndex(At) ? Rows[At].Help : bPicture ? PictureHelp()
				: G.Focus == HintsId ? FString(TEXT("Short lines at the moment you need them, until floor 8. Each goes away for good once you have done what it says. Off also opens everything at the harbor, from your next visit on. Turned on again, they begin anew."))
				: bWindow ? FString(TEXT("The whole screen, or a window that you can move and make larger. Alt+Enter changes it at any time."))
				: TEXT("Puts every option on this page back to where it started.");
			const float Used = G.Para(1322.f, 192.f, 470.f, Title, 24.f, Amber, 2, EGloamFace::Bold);
			G.Para(1322.f, 204.f + Used, 470.f, Help, 20.f, Ink);
			if (bPicture)
			{
				// What the level is now, what memory is free, and what would allow more.
				G.Plate(FSlateRect(1290.f, 540.f, 1824.f, 880.f), WithAlpha(GloamStyle::Plate, 0.95f), BrassDim, 18.f);
				const float Said = G.Para(1322.f, 566.f, 470.f, GloamQuality::StateLine(), 20.f, Amber);
				G.Para(1322.f, 582.f + Said, 470.f, GloamQuality::AdviceLine(), 20.f, Ink);
			}
			G.Prompts({ { EGloamKey::Left, TEXT("Change"), 0.f, false }, { EGloamKey::Back, TEXT("Back") } }, 96.f);
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			const TArray<FOptionRow>& Rows = OptionRows();
			if (Id == PictureId && (Direction == EGloamKey::Left || Direction == EGloamKey::Right))
			{
				TurnPicture(Direction == EGloamKey::Right ? 1 : -1);
				return true;
			}
			if (Id == WindowId && (Direction == EGloamKey::Left || Direction == EGloamKey::Right)) { TurnWindow(); return true; }
			if (!Rows.IsValidIndex(Id - 1) || (Direction != EGloamKey::Left && Direction != EGloamKey::Right)) { return false; }
			const FOptionRow& Row = Rows[Id - 1];
			const float Sign = Direction == EGloamKey::Right ? 1.f : -1.f;
			if (Row.Switch) { Set(Row, Sign); }
			else { Set(Row, Mine.*Row.Number + Sign * Row.Step); }
			return true;
		}

		virtual void Drag(int32 Id, const FVector2f& At) override
		{
			const TArray<FOptionRow>& Rows = OptionRows();
			if (!Rows.IsValidIndex(Id - 1) || !Rows[Id - 1].Number || At.X < TrackLeft - 30.f) { return; }
			const FOptionRow& Row = Rows[Id - 1];
			Set(Row, FMath::Lerp(Row.Low, Row.High, FMath::Clamp((At.X - TrackLeft) / (TrackRight - TrackLeft), 0.f, 1.f)));
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			const TArray<FOptionRow>& Rows = OptionRows();
			if (Id == ResetId)
			{
				Mine = FGloamOptions();
				GloamQuality::SetWish(GloamQuality::Automatic);
				Cue(EGloamCue::UiAccept);
				Touch();
			}
			else if (Id == PictureId) { TurnPicture(1); }
			else if (Id == WindowId) { TurnWindow(); }
			else if (Id == HintsId) { GloamLessons::SetOn(!GloamLessons::IsOn()); Cue(EGloamCue::UiAccept); }
			else if (Rows.IsValidIndex(Id - 1) && Rows[Id - 1].Switch)
			{
				Set(Rows[Id - 1], Mine.*Rows[Id - 1].Switch ? -1.f : 1.f);
			}
		}

	private:
		enum : int32 { ResetId = 50, PictureId = 51, HintsId = 52, WindowId = 53 };
		static constexpr float RowStep = 54.f;                 // twelve rows, the picture, the screen and one line of buttons have to fit
		static constexpr float RowHigh = 49.f;
		static constexpr float TrackLeft = 600.f;
		static constexpr float TrackRight = 1060.f;

		void Touch() { bDirty = true; Quiet = 0.2f; }

		// Picture quality goes round: automatic, small, high, ultra. It belongs to the computer and not to the saved options.
		void TurnPicture(int32 By)
		{
			const int32 Many = GloamQuality::Levels + 1;
			const int32 At = GloamQuality::Wish() - GloamQuality::Automatic;
			GloamQuality::SetWish((At + By + Many) % Many + GloamQuality::Automatic);
			Cue(EGloamCue::UiMove);
		}

		// Belongs to the computer too.
		void TurnWindow()
		{
			GloamWindow::SetFull(!GloamWindow::IsFull());
			Cue(EGloamCue::UiMove);
		}

		static FString PictureHelp()
		{
			switch (GloamQuality::Wish())
			{
			case GloamQuality::Small: return TEXT("Needs the least graphics memory. The right choice while other programs use the graphics card.");
			case GloamQuality::High: return TEXT("Sharper stone and shadows, livelier light and more sparks. Wants a good part of the graphics card.");
			case GloamQuality::Ultra: return TEXT("Everything the graphics card can give: true reflections, the finest picture. It may run below 60 pictures a second.");
			default: return TEXT("Looks at the free graphics memory and at how smooth the game runs, and picks a level. It goes one step at a time, and in a fight only when the picture stands still.");
			}
		}

		void DrawPicture(FGloamGui& G, const FSlateRect& R)
		{
			const int32 Wish = GloamQuality::Wish();
			const FString Value = Wish == GloamQuality::Automatic
				? FString::Printf(TEXT("%s: %s"), GloamQuality::Name(Wish), *FString(GloamQuality::Name(GloamQuality::Level())).ToLower())
				: FString(GloamQuality::Name(Wish));
			DrawChoice(G, PictureId, R, TEXT("Picture quality"), Value);
		}

		void DrawChoice(FGloamGui& G, int32 Id, const FSlateRect& R, const FString& Name, const FString& Value)
		{
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : WithAlpha(Raised, 0.8f), bLit ? Brass : BrassDim, 10.f, CutTL | CutBR);
			G.Fit(FSlateRect(R.Left + 22.f, R.Top, TrackLeft - 24.f, R.Bottom), Name, 21.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(TrackLeft, R.Top, R.Right - 18.f, R.Bottom), Value, 21.f, Ink, EGloamAlign::Right);
			if (bLit) { G.FocusFrame(R, 12.f); }
		}

		void Commit()
		{
			if (!bDirty) { return; }
			bDirty = false;
			if (UGloamGameInstance* Slots = Game()) { Slots->SetOptions(Mine); }
		}

		void Set(const FOptionRow& Row, float Value)
		{
			if (Row.Switch)
			{
				if (Mine.*Row.Switch == (Value > 0.f)) { return; }
				Mine.*Row.Switch = Value > 0.f;
			}
			else
			{
				const float Snapped = FMath::Clamp(FMath::RoundToFloat(Value / Row.Step) * Row.Step, Row.Low, Row.High);
				if (FMath::IsNearlyEqual(Mine.*Row.Number, Snapped, 0.0005f)) { return; }
				Mine.*Row.Number = Snapped;
			}
			Cue(EGloamCue::UiMove);
			Touch();
		}

		void DrawRow(FGloamGui& G, const FOptionRow& Row, int32 Id, const FSlateRect& R)
		{
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : WithAlpha(Raised, 0.8f), bLit ? Brass : BrassDim, 10.f, CutTL | CutBR);
			G.Fit(FSlateRect(R.Left + 22.f, R.Top, TrackLeft - 24.f, R.Bottom), Row.Name, 21.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			const float Y = (R.Top + R.Bottom) * 0.5f;
			if (Row.Switch)
			{
				const bool bOn = Mine.*Row.Switch;
				G.Plate(Box(TrackLeft, Y - 17.f, 84.f, 34.f), Night, bOn ? Amber : BrassDim, 9.f);
				G.Plate(Box(TrackLeft + (bOn ? 46.f : 4.f), Y - 13.f, 34.f, 26.f), bOn ? Amber : InkDim, WithAlpha(Amber, 0.f), 7.f);
				G.Fit(FSlateRect(TrackRight + 24.f, R.Top, R.Right - 18.f, R.Bottom), bOn ? TEXT("On") : TEXT("Off"), 21.f, Ink, EGloamAlign::Right);
			}
			else
			{
				const float Share = (Mine.*Row.Number - Row.Low) / (Row.High - Row.Low);
				const float Knob = FMath::Lerp(TrackLeft, TrackRight, FMath::Clamp(Share, 0.f, 1.f));
				G.Rect(FSlateRect(TrackLeft, Y - 3.f, TrackRight, Y + 3.f), Night);
				G.Rect(FSlateRect(TrackLeft, Y - 3.f, Knob, Y + 3.f), Brass);
				G.Plate(FSlateRect(Knob - 10.f, Y - 17.f, Knob + 10.f, Y + 17.f), bLit ? Amber : Brass, WithAlpha(Night, 0.8f), 6.f);
				G.Fit(FSlateRect(TrackRight + 24.f, R.Top, R.Right - 18.f, R.Bottom), Percent(Mine.*Row.Number), 21.f, Ink, EGloamAlign::Right);
			}
			if (bLit) { G.FocusFrame(R, 12.f); }
		}

		FGloamOptions Mine;
		bool bDirty = false;
		float Quiet = 0.f;
	};

	// ------------------------------------------------------------ Death

	class FDeathPage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			if (const AGloamGameMode* Delve = Mode())
			{
				Floor = Delve->GetFloorInfo().Floor;
				FellBy = Delve->GetFellBy().ToString();
			}
		}

		virtual int32 FirstFocus() const override { return 1; }
		virtual float Guard() const override { return 0.4f; }      // the fight was still being played a moment ago; a held button does not count here
		virtual void Step(float DeltaTime) override { Age += DeltaTime; }

		virtual void Draw(FGloamGui& G) override
		{
			const float In = FMath::Clamp(Age / 0.8f, 0.f, 1.f);
			G.Alpha = In;
			G.Cover(FLinearColor(0.f, 0.f, 0.f, 0.70f), FLinearColor(0.f, 0.f, 0.f, 0.92f));
			G.Lantern(FVector2f(960.f, 270.f), 190.f, InkDim, 0.10f);
			G.Fit(Box(360.f, 392.f, 1200.f, 90.f), TEXT("Your lantern has gone out"), 50.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
			const FString Where = FellBy.IsEmpty() ? FString::Printf(TEXT("On floor %d, in the dark"), Floor)
				: FString::Printf(TEXT("On floor %d, felled by %s"), Floor, *FellBy);
			G.Fit(Box(360.f, 490.f, 1200.f, 44.f), Where, 26.f, Ink, EGloamAlign::Centre);
			G.Fit(Box(360.f, 542.f, 1200.f, 36.f), TEXT("A tenth of this level's experience is lost. Everything else is still yours."), 20.f, InkDim, EGloamAlign::Centre);
			G.Button(1, Box(710.f, 640.f, 500.f, 88.f), TEXT("Try again"), true, TEXT("the same depth, a new floor"));
			G.Button(2, Box(710.f, 744.f, 500.f, 72.f), TEXT("To the Mooring"));
			G.Button(3, Box(710.f, 832.f, 500.f, 72.f), TEXT("Leave to title"));
			if (const UGloamHero* Who = Hero(); Who && GloamLife::MayTakeScar(Who->Data())) { G.Button(4, Box(710.f, 920.f, 500.f, 84.f), TEXT("Keep a scar instead"), true, TEXT("and the tenth comes back to you")); }
			G.Alpha = 1.f;
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			UGloamUi* Screens = Ui();
			AGloamGameMode* Delve = Mode();
			if (!Screens || !Delve) { return; }
			Cue(EGloamCue::UiAccept);
			if (Id == 1)
			{
				Screens->SetLoading(true, FText::FromString(TEXT("Lighting the lantern again")));
				Screens->CloseScreen();
				Delve->RetryFloor();
			}
			else if (Id == 2) { GoHome(Screens, Delve); }
			else if (Id == 3) { LeaveToTitle(Screens, Delve); }
			else if (Id == 4) { Screens->OpenScreen(EGloamScreen::LifeCards); }
		}

		virtual void Back() override {}              // a choice has to be made

	private:
		int32 Floor = 0;
		FString FellBy;
		float Age = 0.f;
	};
}

TSharedPtr<FGloamPage> MakeGloamMenuPage(EGloamScreen Screen)
{
	switch (Screen)
	{
	case EGloamScreen::Title:      return MakeShared<GloamMenusLocal::FTitlePage>();
	case EGloamScreen::HeroSelect: return MakeShared<GloamMenusLocal::FHeroSelectPage>();
	case EGloamScreen::NewHero:    return MakeShared<GloamMenusLocal::FNewHeroPage>();
	case EGloamScreen::Pause:      return MakeShared<GloamMenusLocal::FPausePage>();
	case EGloamScreen::Options:    return MakeShared<GloamMenusLocal::FOptionsPage>();
	case EGloamScreen::Death:      return MakeShared<GloamMenusLocal::FDeathPage>();
	default:                       return nullptr;
	}
}
