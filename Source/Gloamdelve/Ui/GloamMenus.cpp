#include "Ui/GloamMenus.h"
#include "Ui/GloamReactionGuide.h"
#include "Ui/GloamHeroSearch.h"
#include "Ui/GloamNamePad.h"
#include "Ui/GloamHeroFinder.h"
#include "Rules/GloamStarSigns.h"
#include "Ui/GloamPages4.h"
#include "Hero/GloamSecondHand.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Ui/GloamHeroStage.h"

#include "GloamController.h"
#include "Gloamdelve.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "InputCoreTypes.h"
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
#include "Rules/GloamHeroSlots.h"
#include "Rules/GloamLessons.h"
#include "Rules/GloamQuality.h"
#include "Rules/GloamReach.h"
#include "Misc/AutomationTest.h"
#include "Rules/GloamWindow.h"
#include "Ui/GloamBuildPanel.h"
#include "Ui/GloamCredits.h"
#include "Ui/GloamFieldBookPage.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHeroPreview.h"
#include "Ui/GloamWidgets.h"
#include "Ui/GloamPadCheck.h"
#include "World/GloamTitleScene.h"
#include "Ui/GloamWords.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Framework/Application/SlateApplication.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#endif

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

int32 GloamMenus::RosterStep(int32 Index, EGloamKey Direction)
{
	constexpr int32 Count = GloamCount<EGloamHeroClass>();
	if (Index < 0 || Index >= Count) { return INDEX_NONE; }
	if (Direction == EGloamKey::Up) { return Index >= RosterColumns ? Index - RosterColumns : INDEX_NONE; }
	if (Direction == EGloamKey::Down) { return Index + RosterColumns < Count ? Index + RosterColumns : INDEX_NONE; }
	// Horizontal movement also reaches the next row, so a single axis can visit the entire roster.
	return (Index + (Direction == EGloamKey::Right ? 1 : Count - 1)) % Count;
}

int32 GloamMenus::TurnRoster(int32 Index, int32 Count, EGloamKey Direction)
{
	if (Count <= 0 || Index < 0 || Index >= Count) { return INDEX_NONE; }
	if (Direction != EGloamKey::Prev && Direction != EGloamKey::Next) { return Index; }
	const int32 Pages = FMath::DivideAndRoundUp(Count, PerPage);
	const int32 Page = (Index / PerPage + (Direction == EGloamKey::Prev ? Pages - 1 : 1)) % Pages;
	return FMath::Min(Count - 1, Page * PerPage + Index % PerPage);
}

EGloamKey GloamMenus::ScrollRoster(float Amount, bool bPad, double& NextTurn)
{
	if (FMath::IsNearlyZero(Amount)) { return EGloamKey::None; }
	// Wheel notches are discrete. The right stick sends an amount every frame.
	if (bPad)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now < NextTurn) { return EGloamKey::None; }
		NextTurn = Now + 0.38;
	}
	return Amount < 0.f ? EGloamKey::Prev : EGloamKey::Next;
}

void GloamMenus::RosterPager(FGloamGui& G, float X, float Y, int32 Index, int32 Count, bool bTyping)
{
	using namespace GloamStyle;
	if (Count <= PerPage) { return; }
	const int32 Pages = FMath::DivideAndRoundUp(Count, PerPage);
	const int32 Page = Index / PerPage;
	const int32 First = Page * PerPage;
	const float Middle = X + 321.f;
	// Prompt IDs route a pointer click to the exact same Press call as a bumper.
	auto Turn = [&](float Left, EGloamKey Key, const TCHAR* Title)
	{
		const FSlateRect R = Box(Left, Y, 188.f, 54.f);
		const int32 Id = GloamHotId::PromptBase + static_cast<int32>(Key);
		const bool bOver = G.Hovered == Id;
		G.Hot(Id, R, 0.f, true);
		G.Plate(R, bOver ? Lit : Raised, bOver ? Brass : BrassDim, 12.f, CutTL | CutBR);
		const FString KeyName = bTyping && !G.bPad
			? FString(Key == EGloamKey::Prev ? TEXT("PgUp") : TEXT("PgDn"))
			: GloamNav::Label(Key, G.bPad);
		const float Used = G.Badge(Left + 14.f, Y + 27.f, KeyName, 15.f, bOver);
		G.Fit(FSlateRect(Left + Used + 23.f, Y + 6.f, R.Right - 12.f, R.Bottom - 6.f), Title, 18.f,
			bOver ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
	};
	Turn(X, EGloamKey::Prev, TEXT("Previous"));
	Turn(X + 454.f, EGloamKey::Next, TEXT("Next"));
	G.Fit(Box(Middle - 122.f, Y - 1.f, 244.f, 36.f),
		FString::Printf(TEXT("Heroes %d - %d of %d"), First + 1, FMath::Min(First + PerPage, Count), Count),
		18.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
	for (int32 i = 0; i < Pages; ++i)
	{
		const float At = Middle + (i - 0.5f * (Pages - 1)) * 42.f;
		G.Rect(Box(At - 17.f, Y + 41.f, 34.f, 4.f), i == Page ? Amber : BrassDim);
	}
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
			Count = 0;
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
			// Keep the hand-set wordmark and astronomical seal sharp on every width.
			if (G.HasPicture(TEXT("T_ObservatoryMark")))
			{
				G.Picture(TEXT("T_ObservatoryMark"), TEXT("GLOAMDELVE"), Box(59.f, 76.f, 756.f, 243.f), Amber);
			}
			else
			{
				G.Shadowed(128.f, 168.f, TEXT("GLOAMDELVE"), 82.f, Amber, EGloamAlign::Left, EGloamFace::Bold, 140);
				G.Rule(136.f, 318.f, 620.f);
			}
			G.Shadowed(437.f, 336.f, TEXT("Something is moving under the drowned observatory."), 19.f, Ink, EGloamAlign::Centre);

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
			const FString Roster = Count > GloamHeroSlots::Capacity ? FString::Printf(TEXT("Hero slots   %d saves"), Count)
				: FString::Printf(TEXT("Hero slots   %d / %d"), Count, GloamHeroSlots::Capacity);
			G.Button(2, Box(X, Y, 610.f, 68.f), bList ? Roster : FString(TEXT("New hero")), true, FString(), 0.f, EGloamAlign::Left);
			Y += 84.f;
			if (!bList)
			{
				G.Button(6, Box(X, Y, 610.f, 68.f), Roster, true, FString(), 0.f, EGloamAlign::Left);
				Y += 84.f;
			}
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
			case 6: Screens->OpenScreen(EGloamScreen::HeroSelect); break;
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
		// The title shares its composition with the startup screen. When a returning
		// hero has finished loading, the picture dissolves into their live harbor.
		static void DrawBehind(FGloamGui& G)
		{
			const float Seen = GloamTitleScene::Share(G.Ui);
			if (Seen < 1.f)
			{
				const float Original = G.Alpha;
				G.Alpha = Original * (1.f - Seen);
				if (G.HasPicture(TEXT("T_Observatory")))
				{
					G.Rect(Box(-4000.f, -2000.f, 9920.f, 5080.f), FLinearColor(.002f,.005f,.009f));
					G.Picture(TEXT("T_Observatory"), FString(), Box(0.f, 0.f, 1920.f, 1080.f), Brass);
					const FLinearColor Shade(.002f,.005f,.009f,.67f);
					G.FadeAcross(Box(0.f, 0.f, 1010.f, 1080.f), Shade, WithAlpha(Shade, 0.f));
					G.Fade(Box(0.f, 905.f, 1920.f, 175.f), WithAlpha(Shade, 0.f), Shade);
					const float T = static_cast<float>(FMath::Fmod(G.Time, 600.0));
					for (int32 N = 0; N < 24; ++N)
					{
						const float Rise = FMath::Frac(T * (0.086f + 0.012f * (N % 5)) + .618034f * N);
						const float Light = FMath::Square(FMath::Sin(PI * Rise));
						const FVector2f Point(1780.f + FMath::Sin(7.f * N + T * .86f) * (13.f + Rise * 46.f) - Rise * 42.f,
							502.f - Rise * (94.f + 29.f * (N % 6)));
						G.Disc(Point, 4.8f, WithAlpha(Amber, .14f * Light));
						G.Disc(Point, 1.65f, WithAlpha(Amber, .9f * Light));
					}
				}
				else { GloamMenus::Backdrop(G, FVector2f(1360.f, 560.f), 1.f); }
				G.Alpha = Original;
				if (Seen <= 0.f) { return; }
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
		virtual void Opened() override
		{
			if (UGloamGameInstance* Slots = Game()) { Chosen = FMath::Max(0, Slots->TakeHeroSlot() - 1); }
			Reload();
		}
		virtual int32 FirstFocus() const override { return View != EView::Heroes ? CopyBase : Heroes.IsValidIndex(Chosen) ? RowBase + Chosen : static_cast<int32>(NewId); }

		void Reload()
		{
			const UGloamGameInstance* Slots = Game();
			Heroes = Slots ? Slots->ListHeroSlots() : TArray<FGloamHeroSummary>();
			Lost = Slots ? Slots->ListLostHeroes() : TArray<FGloamHeroCopy>();
			Chosen = Heroes.Num() > 0 ? FMath::Clamp(Chosen, 0, Heroes.Num() - 1) : INDEX_NONE;
			Page = FMath::Max(0, Chosen) / PerSheet;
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
			if (bByPad && Id == NewId && GloamHeroSlots::Available(Heroes)) { Choose(INDEX_NONE); }
			else if (bByPad && Id >= RowBase && Id < FloorBase) { Choose(Id - RowBase); }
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
			if (bRow)
			{
				const int32 Row = Id - RowBase;
				if (Direction == EGloamKey::Right)
				{
					if (Occupied(Row)) { Choose(Row); SetFocus(Heroes[Row].bDamaged ? DeleteId : HomeId); }
					return true;
				}
				if (Direction == EGloamKey::Left) { return true; }
				// The D-pad walks across page boundaries. Bumpers keep the same row on the next page.
				const int32 Next = Row + (Direction == EGloamKey::Up ? -1 : 1);
				if (Next < 0 && GloamHeroSlots::Available(Heroes)) { SetFocus(NewId); }
				else if (Heroes.IsValidIndex(Next))
				{
					if (Next / PerSheet == Page) { SetFocus(RowBase + Next); }
					else { ShowSlot(Next); }
				}
				return true;
			}
			if (Id == NewId)
			{
				if (Direction == EGloamKey::Down) { SetFocus(RowBase + Page * PerSheet); }
				return true;
			}
			// The short way to Delete also works for heroes with hundreds of landings.
			if (Id == HomeId && Direction == EGloamKey::Up) { SetFocus(DeleteId); return true; }
			if (Id == DeleteId && Direction == EGloamKey::Down)
			{
				if (Occupied(Chosen) && !Heroes[Chosen].bDamaged) { SetFocus(HomeId); }
				return true;
			}
			const int32 Last = Occupied(Chosen) ? Landings(Heroes[Chosen]) - 1 : 0;
			const bool bRightEdge = Id == HomeId || Id == CurrentId || Id == DeleteId || (Id >= FloorBase && ((Id - FloorBase) % 6 == 5 || Id - FloorBase == Last));
			if (bRightEdge && Direction == EGloamKey::Right) { return true; }
			if (Id == CurrentId && Direction == EGloamKey::Down) { SetFocus(FloorBase); return true; }
			const bool bLeftEdge = Id == HomeId || Id == CurrentId || Id == DeleteId || (Id >= FloorBase && (Id - FloorBase) % 6 == 0);
			if (bLeftEdge && Direction == EGloamKey::Left && Occupied(Chosen))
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
			G.Heading(96.f, 56.f, TEXT("Hero slots"), 40.f);
			const int32 Used = GloamHeroSlots::Used(Heroes);
			const int32 Free = GloamHeroSlots::Available(Heroes);
			G.Fit(Box(400.f, 60.f, 456.f, 54.f), Used > GloamHeroSlots::Capacity ? FString::Printf(TEXT("%d saved heroes"), Used)
				: FString::Printf(TEXT("%d of %d used"), Used, GloamHeroSlots::Capacity), 22.f, Brass, EGloamAlign::Right, EGloamFace::Bold);
			G.Rule(102.f, 134.f, 748.f);

			G.Button(NewId, Box(96.f, 164.f, 760.f, 72.f), Free ? FString::Printf(TEXT("New hero    /    Slot %02d"), Free)
				: FString(TEXT("All slots in use")), Free != 0, FString(), 0.f, EGloamAlign::Left);
			const int32 First = Page * PerSheet;
			for (int32 I = First; I < FMath::Min(Heroes.Num(), First + PerSheet); ++I)
			{
				DrawRow(G, I, Box(96.f, 260.f + (I - First) * 111.f, 760.f, RowHigh));
			}
			DrawPager(G);
			G.Fit(Box(96.f, 927.f, 760.f, 45.f), Used > GloamHeroSlots::Capacity ? TEXT("Existing heroes stay available on extra pages.")
				: Free ? TEXT("Choose an empty slot to start there.") : TEXT("Select a hero to play, see copies or delete."), 18.f, InkDim, EGloamAlign::Centre);

			const FSlateRect Side(930.f, 164.f, 1824.f, 984.f);
			G.Plate(Side, WithAlpha(GloamStyle::Plate, 0.94f), BrassDim, 20.f);
			if (!Occupied(Chosen))
			{
				const int32 Number = Chosen != INDEX_NONE ? Chosen + 1 : Free;
				G.Fit(Box(970.f, 196.f, 800.f, 44.f), FString::Printf(TEXT("Slot %02d    /    A new hero"), Number), 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
				constexpr int32 Count = GloamCount<EGloamHeroClass>();
				G.ParaIn(Box(970.f, 244.f, 810.f, 70.f),
					FString::Printf(TEXT("Choose from %d heroes. Each has a separate save. They all share your stash."), Count), 20.f, Ink);
				constexpr int32 Across = 6;
				const float Step = 650.f / FMath::DivideAndRoundUp(Count, Across);
				for (int32 i = 0; i < Count; ++i)
				{
					const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
					const float X = 972.f + (i % Across) * 135.f;
					const float Y = 310.f + (i / Across) * Step;
					const float Size = FMath::Min(94.f, Step - 34.f);
					G.ClassPicture(Which, Box(X + (135.f - Size) * 0.5f, Y, Size, Size));
					G.Fit(Box(X, Y + Size + 2.f, 135.f, 28.f), GloamClassText::Word(Which), 16.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
				}
			}
			else { DrawChosen(G, Heroes[Chosen]); }

			TArray<FGloamPrompt> List;
			List.Add({ EGloamKey::Accept, TEXT("Choose"), 0.f, false });
			if (Occupied(Chosen)) { List.Add({ EGloamKey::Mark, TEXT("Older copies") }); }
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
			const bool bRow = Id >= RowBase && Id < FloorBase;
			if (bRow) { Choose(Id - RowBase); }
			if (Id == NewId || (bRow && !Occupied(Chosen)))
			{
				const int32 Free = GloamHeroSlots::Available(Heroes, bRow ? Chosen + 1 : 0);
				if (!Free) { Deny(TEXT("Free a hero slot first.")); return; }
				Slots->RequestHeroSlot(Free);
				Cue(EGloamCue::UiAccept);
				Screens->OpenScreen(EGloamScreen::NewHero);
				return;
			}
			if (!Occupied(Chosen)) { return; }
			const FGloamHeroSummary Who = Heroes[Chosen];
			if (bRow)
			{
				Cue(EGloamCue::UiAccept);
				if (bByPad) { SetFocus(Who.bDamaged ? DeleteId : HomeId); }
				return;
			}
			if (Id == DeleteId)
			{
				const FString Name = Who.HeroName.IsEmpty() ? FString(TEXT("Unknown hero")) : Who.HeroName;
				const FString Body = Who.bDamaged
					? FString::Printf(TEXT("Slot %02d has no readable save. Deleting clears the slot. Only older copies, if any, can bring this hero back. The shared stash stays intact."), Chosen + 1)
					: FString::Printf(TEXT("Slot %02d holds %s, a level %d %s on floor %d. A copy will stay under Lost heroes. The shared stash stays intact."),
						Chosen + 1, *Name, Who.Level, *GloamClassText::Word(Who.HeroClass), Who.CurrentFloor);
				Ask(FString::Printf(TEXT("Delete %s?"), *Name), Body, {
					{ TEXT("Keep this hero"), nullptr },
					{ FString::Printf(TEXT("Delete %s"), *Name), [this, Who, Index = Chosen]() { ConfirmDelete(Who, Index); } }
				});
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
			if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
			{
				if (Heroes.IsEmpty()) { return; }
				const int32 Pages = FMath::DivideAndRoundUp(Heroes.Num(), PerSheet);
				const int32 Next = (Page + (Key == EGloamKey::Prev ? Pages - 1 : 1)) % Pages;
				ShowSlot(FMath::Min(Heroes.Num() - 1, Next * PerSheet + FMath::Max(Chosen, 0) % PerSheet));
				return;
			}
			if (Key == EGloamKey::Mark)
			{
				if (!Occupied(Chosen)) { Deny(); return; }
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

		virtual bool RawKey(const FKey& Key) override
		{
			if (View != EView::Heroes || (Key != EKeys::PageUp && Key != EKeys::PageDown)) { return false; }
			Press(Key == EKeys::PageUp ? EGloamKey::Prev : EGloamKey::Next);
			return true;
		}

		virtual void Scroll(float Amount) override
		{
			if (View != EView::Heroes) { CopyScroll.By(Amount); return; }
			const int32 Focus = FocusNow();
			if (Focus >= FloorBase || Focus == HomeId || Focus == CurrentId || Focus == DeleteId) { FloorScroll.By(Amount); return; }
			const EGloamKey Key = GloamMenus::ScrollRoster(Amount, Host && Host->IsPad(), NextStickTurn);
			if (Key != EGloamKey::None) { Press(Key); }
		}

	private:
		enum class EView : uint8 { Heroes, Copies, Lost };
		enum : int32 { NewId = 1, HomeId = 9, CurrentId = 10, DeleteId = 20, RowBase = 100, FloorBase = 1000, CopyBase = 5000 };
		static constexpr float RowHigh = 92.f;
		static constexpr float RowStep = 104.f;
		static constexpr int32 PerSheet = GloamHeroSlots::PageSize;
		static constexpr float FloorHigh = 268.f;
		static constexpr float CopyHigh = 820.f;

		// Floors 1, 6, 11 and so on, up to the deepest one reached.
		static int32 Landings(const FGloamHeroSummary& Who) { return 1 + (FMath::Max(1, Who.DeepestFloor) - 1) / GloamConst::BossEvery; }

		bool Occupied(int32 Index) const { return Heroes.IsValidIndex(Index) && Heroes[Index].Id.IsValid(); }

		void ShowSlot(int32 Index)
		{
			if (!Heroes.IsValidIndex(Index)) { return; }
			Choose(Index);
			Turn(RowBase + Index);
			Cue(EGloamCue::UiMove);
		}

		void ConfirmDelete(const FGloamHeroSummary& Who, int32 Index)
		{
			UGloamGameInstance* Slots = Game();
			if (!Slots) { return; }
			// Re-read the slot. A fresh save, a rename or even a replaced order file
			// must not turn an open confirmation into consent to delete someone else.
			Reload();
			if (!Occupied(Index) || Heroes[Index].Id != Who.Id || Heroes[Index].HeroName != Who.HeroName
				|| Heroes[Index].bDamaged != Who.bDamaged || Heroes[Index].LastPlayed != Who.LastPlayed)
			{
				Deny(TEXT("That slot changed. Check its contents and try again."));
			}
			else if (Slots->DeleteHero(Who.Id))
			{
				Cue(EGloamCue::WardBreak);
				Reload();
				const bool bCopy = Lost.ContainsByPredicate([&Who](const FGloamHeroCopy& One) { return One.Who.Id == Who.Id; });
				Say(FString::Printf(TEXT("Slot %02d cleared.%s"), Index + 1, bCopy ? TEXT(" A copy is kept under Lost heroes.") : TEXT("")), Ink);
			}
			else { Deny(TEXT("That save could not be deleted. Check the disk and try again.")); Reload(); }
			Turn(FirstFocus());
		}

		void Choose(int32 Index)
		{
			const bool bOther = Index != Chosen;
			if (bOther) { FloorScroll.Now = 0.f; }
			Chosen = Index;
			if (Heroes.IsValidIndex(Index)) { Page = Index / PerSheet; }
			if (bOther) { LookForFloor(); }
		}

		// Reads the hero's file, so it is asked once for each choice and not while drawing.
		void LookForFloor() { Waits = Occupied(Chosen) && !Heroes[Chosen].bDamaged ? GloamFloorSave::GlanceAt(Heroes[Chosen].Id) : GloamFloorSave::FGlance(); }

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
			if (!GloamHeroSlots::Find(Heroes, Id) && !GloamHeroSlots::Available(Heroes))
			{
				Deny(TEXT("All hero slots are in use. Free one before bringing this hero back."));
				return;
			}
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

		void DrawPager(FGloamGui& G)
		{
			constexpr float Y = 843.f;
			auto Arrow = [&](float X, EGloamKey Key, const TCHAR* Label)
			{
				const FSlateRect R = Box(X, Y, 208.f, 60.f);
				const int32 Id = GloamHotId::PromptBase + static_cast<int32>(Key);
				const bool bOver = G.Hovered == Id;
				G.Hot(Id, R, 0.f, true);
				G.Plate(R, bOver ? Lit : Raised, bOver ? Brass : BrassDim, 12.f, CutTL | CutBR);
				const float Used = G.Badge(X + 16.f, Y + 30.f, GloamNav::Label(Key, G.bPad), 16.f, bOver);
				G.Fit(FSlateRect(X + Used + 24.f, Y + 4.f, R.Right - 16.f, R.Bottom - 4.f), Label, 19.f,
					bOver ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
			};
			Arrow(96.f, EGloamKey::Prev, TEXT("Previous"));
			Arrow(648.f, EGloamKey::Next, TEXT("Next"));
			const int32 Pages = FMath::DivideAndRoundUp(Heroes.Num(), PerSheet);
			G.Fit(Box(310.f, Y - 2.f, 332.f, 40.f), FString::Printf(TEXT("Page %d of %d"), Page + 1, Pages),
				20.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
			// One tick per slot. The current five are taller.
			if (Pages <= 6)
			{
				for (int32 I = 0; I < Heroes.Num(); ++I)
				{
					const float X = 476.f + (I - 0.5f * (Heroes.Num() - 1)) * 9.f + (I / PerSheet - 0.5f * (Pages - 1)) * 12.f;
					const bool bHere = I / PerSheet == Page;
					G.Rect(Box(X - 3.f, Y + (bHere ? 41.f : 45.f), 6.f, bHere ? 13.f : 5.f), Occupied(I) ? bHere ? Amber : Brass : BrassDim);
				}
			}
		}

		void DrawRow(FGloamGui& G, int32 Index, const FSlateRect& R)
		{
			const FGloamHeroSummary& Who = Heroes[Index];
			if (!Who.Id.IsValid())
			{
				DrawEntry(G, RowBase + Index, Index == Chosen, R, Who, FString::Printf(TEXT("%02d    Empty slot"), Index + 1),
					TEXT("Choose a class and start a new hero"));
				return;
			}
			DrawEntry(G, RowBase + Index, Index == Chosen, R, Who, FString::Printf(TEXT("%02d    %s"), Index + 1, Who.HeroName.IsEmpty() ? TEXT("Unknown hero") : *Who.HeroName),
				Who.bDamaged ? FString(TEXT("This save and its backup cannot be read"))
				: FString::Printf(TEXT("%s, level %d, floor %d, %s"), *GloamClassText::Word(Who.HeroClass), Who.Level, Who.CurrentFloor, *Clock(Who.SecondsPlayed)));
		}

		void DrawEntry(FGloamGui& G, int32 Id, bool bChosen, const FSlateRect& R, const FGloamHeroSummary& Who, const FString& Title, const FString& Under)
		{
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			G.Plate(R, bLit ? Lit : Raised, bChosen ? Brass : BrassDim, 14.f, CutTL | CutBR);
			if (bChosen) { G.Rect(FSlateRect(R.Right - 8.f, R.Top + 14.f, R.Right - 4.f, R.Bottom - 14.f), Amber); }
			if (!Who.Id.IsValid() || Who.bDamaged) { G.Lantern(FVector2f(R.Left + 46.f, R.Top + 52.f), 62.f, InkDim, 0.f); }
			else { G.ClassPicture(Who.HeroClass, Box(R.Left + 8.f, R.Top + 7.f, 78.f, 78.f)); }
			G.Fit(FSlateRect(R.Left + 92.f, R.Top + 10.f, R.Right - 24.f, R.Top + 48.f), Title, 24.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
			G.Fit(FSlateRect(R.Left + 92.f, R.Top + 50.f, R.Right - 24.f, R.Top + 82.f), Under, 18.f, InkDim);
			if (bLit) { G.FocusFrame(R, 16.f); }
		}

		void DrawChosen(FGloamGui& G, const FGloamHeroSummary& Who)
		{
			const float X = 970.f;
			if (!Who.bDamaged) { G.ClassPicture(Who.HeroClass, Box(1668.f, 186.f, 128.f, 128.f)); }
			G.Fit(Box(X, 192.f, 680.f, 44.f), FString::Printf(TEXT("Slot %02d    /    %s"), Chosen + 1, Who.HeroName.IsEmpty() ? TEXT("Unknown hero") : *Who.HeroName), 30.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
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
		int32 Page = 0;
		double NextStickTurn = 0.0;
		FGloamScroll FloorScroll;
	};

	// ------------------------------------------------------------ New hero

	// One card per class, more about the chosen one below them, then the name and the buttons.
	// The stick walks along the cards; A takes one.
	class FNewHeroPage : public FGloamPage
	{
	public:
		virtual void Opened() override
		{
			Name = GloamMenus::RollName();
			if (UGloamGameInstance* Slots = Game())
			{
				SlotNumber = Slots->TakeHeroSlot();
				if (!SlotNumber) { SlotNumber = GloamHeroSlots::Available(Slots->ListHeroSlots()); }
			}
		}
		virtual int32 FirstFocus() const override { return NamePad.bOpen ? NamePad.Key : InProfile() ? GloamHeroPreview::SkillBase + Preview : Search.bOpen ? Search.Focus() : CardBase + Chosen; }
		virtual bool Typing() const override { return !InProfile() && !Search.bOpen; }
		GloamHeroPreview::EStudy StudyPage() const { return Study; }

		virtual void Closing() override { CloseStage(); }

		virtual void Step(float Dt) override
		{
			if (!InProfile()) { return; }
			if (auto* Stage=Studio.Get())
			{
				if (FMath::Abs(Lens)>.18f) { Stage->Zoom(Lens*Dt*.85f); }
				Stage->Step(Dt,Preview,bAttack,Spin);
			}
		}

		virtual bool RawAnalog(const FKey& Key,float Amount) override
		{
			if (Studio.IsValid())
			{
				if (Key==EKeys::Gamepad_RightX) { Spin=Amount; return true; }
				if (Key==EKeys::Gamepad_RightY) { Lens=Amount; return true; }
			}
			return false;
		}

		virtual bool KeepsPlace() const override { return false; }

		virtual bool RawKey(const FKey& Key) override
		{
			if (NamePad.bOpen)
			{
				if (Key == EKeys::Enter || Key == EKeys::Gamepad_RightThumbstick) { UseName(); }
				else if (Key == EKeys::Delete) { Edit(NamePad.Remove(true)); }
				else if (Key == EKeys::Home || Key == EKeys::End) { NamePad.Cursor(Key == EKeys::Home ? -GloamMenus::MaxName : GloamMenus::MaxName); }
				else if (Key == EKeys::Gamepad_RightTrigger) { Edit(NamePad.Write(TEXT(' '))); }
				else { return false; }
				return true;
			}
			if (!InProfile() && !Search.bOpen && Key == EKeys::Gamepad_RightThumbstick)
			{
				EditName();
				return true;
			}
			if (!InProfile() && (Key == EKeys::Gamepad_LeftThumbstick || Key == EKeys::F2))
			{
				ToggleSearch();
				return true;
			}
			if (Searching() && (Key == EKeys::Gamepad_LeftTrigger || Key == EKeys::Gamepad_RightTrigger))
			{
				SearchPreview(Key == EKeys::Gamepad_LeftTrigger ? GloamConst::SpellButtons : 0);
				return true;
			}
			if (InProfile())
			{
				if (Key==EKeys::Gamepad_RightThumbstick || Key==EKeys::V) { ToggleStage(); return true; }
				if (Key == EKeys::Gamepad_LeftThumbstick || Key == EKeys::P) { TurnStudy(); return true; }
				if (auto* Stage=Studio.Get())
				{
					if (Key==EKeys::A || Key==EKeys::D) { Stage->Turn(Key==EKeys::A?20.f:-20.f); return true; }
					if (Key==EKeys::W || Key==EKeys::S) { Stage->Zoom(Key==EKeys::W?.12f:-.12f); return true; }
				}
			}
			if (Key == EKeys::F1) { Press(EGloamKey::Mark); return true; }
			if (Key == EKeys::Gamepad_LeftTrigger || Key == EKeys::Gamepad_RightTrigger)
			{
				// From a roster card, preview the skill bound to the trigger.
				// Once inside, the same pair steps through all eight skill cards.
				const bool bLeft = Key == EKeys::Gamepad_LeftTrigger;
				Browse(InProfile() ? Preview + (bLeft ? -1 : 1) : (bLeft ? GloamConst::SpellButtons : 0));
				return true;
			}
			// Q and E belong to the hero name while the keyboard is typing.
			if (Key != EKeys::PageUp && Key != EKeys::PageDown) { return false; }
			Press(Key == EKeys::PageUp ? EGloamKey::Prev : EGloamKey::Next);
			return true;
		}

		virtual void Scroll(float Amount) override
		{
			const EGloamKey Key = GloamMenus::ScrollRoster(Amount, Host && Host->IsPad(), NextStickTurn);
			if (Key == EGloamKey::None) { return; }
			if (InProfile()) { Browse(Preview + (Key == EGloamKey::Prev ? -1 : 1)); }
			else { Press(Key); }
		}

		virtual void Typed(TCHAR Letter) override
		{
			if (NamePad.bOpen) { Edit(Letter == TEXT('\b') ? NamePad.Remove() : NamePad.Write(Letter)); return; }
			if (Search.bOpen) { return; }
			if (InProfile()) { return; }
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

		virtual void Focused(int32 Id, bool bByPad) override
		{
			if (NamePad.bOpen)
			{
				if (Id >= FGloamNamePad::First && Id <= FGloamNamePad::Done) { NamePad.Key = Id; }
				return;
			}
			if (Searching())
			{
				if (Search.List.IsValidIndex(Id - FGloamHeroSearch::RowBase)) { Search.Index = Id - FGloamHeroSearch::RowBase; }
				return;
			}
			if (InProfile() && GloamHeroPreview::IsSkill(Id)) { Preview = Id - GloamHeroPreview::SkillBase; }
			else if (bByPad && IsCard(Id)) { Chosen = Id - CardBase; }
		}

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (NamePad.bOpen) { NamePad.Move(Direction); SetFocus(NamePad.Key); return true; }
			if (Searching())
			{
				if (Direction == EGloamKey::Left || Direction == EGloamKey::Right)
				{
					Search.SetGroup(Search.Group + (Direction == EGloamKey::Right ? 1 : -1), Search.Selected());
				}
				else { Search.Move(Direction == EGloamKey::Down ? 1 : -1); }
				RefreshSearch(TEXT("step"));
				return true;
			}
			if (InProfile())
			{
				const int32 By = Direction == EGloamKey::Left ? -1 : Direction == EGloamKey::Right ? 1 :
					Direction == EGloamKey::Up ? -GloamHeroPreview::Columns : GloamHeroPreview::Columns;
				Browse(Preview + By);
				return true;
			}
			if (IsCard(Id))
			{
				const int32 Next = GloamMenus::RosterStep(Id - CardBase, Direction);
				if (Next == INDEX_NONE) { SetFocus(BeginId); }
				else if (Chosen / GloamMenus::PerPage != Next / GloamMenus::PerPage) { ShowCard(Next); }
				else { SetFocus(CardBase + Next); }
				return true;
			}
			if (Direction == EGloamKey::Up || Direction == EGloamKey::Down) { SetFocus(CardBase + Chosen); return true; }
			return false;
		}

		virtual void Draw(FGloamGui& G) override
		{
			if (NamePad.bOpen) { NamePad.Draw(G, static_cast<EGloamHeroClass>(Chosen)); return; }
			if (Searching())
			{
				const FPitch Intro = Pitch(static_cast<EGloamHeroClass>(Search.Selected()));
				Search.Draw(G, Intro.Style, Intro.Gauge);
				return;
			}
			if (InProfile())
			{
				const EGloamHeroClass Which = static_cast<EGloamHeroClass>(Chosen);
				const FPitch Intro = Pitch(Which);
				auto* Stage=Studio.Get();
				auto* Frame=Stage?Stage->Picture():nullptr;
				if (Frame && Live.GetResourceObject()!=Frame)
				{
					Live.SetResourceObject(Frame);
					Live.SetImageSize(FVector2D(AGloamHeroStage::Size,AGloamHeroStage::Size));
					Live.DrawAs=ESlateBrushDrawType::Image;
				}
				GloamHeroPreview::Draw(G, Which, Preview, bAttack, Intro.Style, Intro.Gauge, Frame ? &Live : nullptr, Study);
				return;
			}
			GloamMenus::Backdrop(G, FVector2f(960.f, 440.f), 0.30f);
			G.Heading(96.f, 34.f, SlotNumber ? FString::Printf(TEXT("Who goes down?    /    Slot %02d"), SlotNumber)
				: FString(TEXT("All hero slots are in use")), 32.f);
			G.Rule(102.f, 104.f, 700.f);
			const FSlateRect Profile = Box(805.f, 36.f, 335.f, 54.f);
			G.Hot(ProfileId, Profile, 0.f, true);
			G.Plate(Profile, G.Hovered == ProfileId ? Lit : Raised, Brass, 12.f, CutTL | CutBR);
			G.Badge(824.f, 63.f, G.bPad ? TEXT("Y") : TEXT("F1"), 16.f, true);
			G.Fit(Box(877.f, 40.f, 245.f, 46.f), TEXT("Preview hero and skills"), 18.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
			GloamMenus::RosterPager(G, 1182.f, 36.f, Chosen, ClassCount, true);
			const int32 First = (Chosen / GloamMenus::PerPage) * GloamMenus::PerPage;
			const int32 End = FMath::Min(First + GloamMenus::PerPage, ClassCount);
			for (int32 i = First; i < End; ++i)
			{
				const int32 Column = (i - First) % GloamMenus::RosterColumns;
				const int32 Row = (i - First) / GloamMenus::RosterColumns;
				DrawCard(G, static_cast<EGloamHeroClass>(i), CardBase + i, Box(96.f + Column * 348.f, 122.f + Row * 251.f, 336.f, 239.f));
			}
			DrawMore(G, static_cast<EGloamHeroClass>(Chosen), FSlateRect(96.f, 626.f, 1824.f, 830.f));

			const FSlateRect Field = Box(96.f, 872.f, 560.f, 84.f);
			G.Hot(NameId, Field, 0.f, true);
			if (G.bPad) { G.Badge(96.f, 850.f, TEXT("R3"), 16.f, true); }
			G.Text(G.bPad ? 157.f : 96.f, 836.f, G.bPad ? TEXT("Edit name    /    16 characters") : TEXT("Click to edit or type a name. Up to 16 characters."), 18.f, InkDim);
			G.Plate(Field, G.Hovered == NameId ? Lit : Night, Brass, 14.f, CutTL | CutBR);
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
			if (G.bPad)
			{
				List.Add({ EGloamKey::Mark, TEXT("Hero preview") });
				List.Add({ EGloamKey::Act, TEXT("Another name") });
			}
			List.Add({ EGloamKey::Back, TEXT("Back") });
			G.Prompts(List, 96.f);
			const FSlateRect Find = Box(1469.f, 1001.f, 355.f, 58.f);
			G.Hot(FindId, Find, 0.f, true);
			G.Plate(Find, G.Hovered == FindId ? Lit : Raised, Brass, 12.f, CutTL | CutBR);
			G.Badge(1492.f, 1030.f, G.bPad ? TEXT("L3") : TEXT("F2"), 17.f, true);
			G.Fit(Box(1555.f, 1004.f, 240.f, 52.f), TEXT("Find a hero"), 21.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
		}

		virtual void Press(EGloamKey Key) override
		{
			if (NamePad.bOpen)
			{
				if (Key == EGloamKey::Act || Key == EGloamKey::Drop) { Edit(NamePad.Remove(Key == EGloamKey::Drop)); }
				else if (Key == EGloamKey::Mark) { NamePad.Shift(); Edit(true); }
				else if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
				{
					NamePad.Cursor(Key == EGloamKey::Prev ? -1 : 1);
					TracePad(TEXT("cursor"));
					Cue(EGloamCue::UiMove);
				}
				return;
			}
			if (Searching())
			{
				if (Key == EGloamKey::Mark) { SearchPreview(0); }
				else if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
				{
					Search.Page(Key == EGloamKey::Next ? 1 : -1);
					RefreshSearch(TEXT("page"));
				}
				else if (Key == EGloamKey::Act) { Search.Random(); RefreshSearch(TEXT("random")); }
				return;
			}
			if (Key == EGloamKey::Mark)
			{
				if (InProfile()) { LeaveProfile(false); }
				else { Browse(0); }
				return;
			}
			if (InProfile())
			{
				if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
				{
					const int32 StepBy = Key == EGloamKey::Prev ? -1 : 1;
					if (Search.bOpen)
					{
						Search.Move(StepBy);
						Chosen = Search.Selected();
						Search.Trace(TEXT("browse"));
					}
					else { Chosen = (Chosen + ClassCount + StepBy) % ClassCount; }
					Browse(Preview);
				}
				else if (Key == EGloamKey::Act) { bAttack = !bAttack; Cue(EGloamCue::UiMove); }
				else if (Key == EGloamKey::Drop) { Browse(Preview - 1); }
				return;
			}
			if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
			{
				ShowCard(GloamMenus::TurnRoster(Chosen, ClassCount, Key));
				return;
			}
			if (Key == EGloamKey::Act)
			{
				Name = GloamMenus::RollName();
				bOwnWords = false;
				Cue(EGloamCue::UiMove);
			}
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (NamePad.bOpen)
			{
				using Pad = FGloamNamePad;
				if (Id == Pad::Done || Id == Pad::Save) { UseName(); }
				else if (Id == Pad::Cancel) { Cue(EGloamCue::UiBack); Back(); }
				else if (Id == Pad::Space) { Edit(NamePad.Write(TEXT(' '))); }
				else if (Id == Pad::Backspace) { Press(EGloamKey::Act); }
				else if (Id == Pad::Case) { Press(EGloamKey::Mark); }
				else if (Id >= Pad::First && Id < Pad::Done) { Edit(NamePad.Write(NamePad.Glyph(Id))); }
				return;
			}
			if (Searching())
			{
				using S = FGloamHeroSearch;
				if (Id == S::FilterPrev || Id == S::FilterNext)
				{
					Search.SetGroup(Search.Group + (Id == S::FilterNext ? 1 : -1), Search.Selected());
					RefreshSearch(TEXT("filter"));
				}
				else if (Id >= S::FilterBase && Id < S::FilterPrev)
				{
					Search.SetGroup(Id - S::FilterBase, Search.Selected());
					RefreshSearch(TEXT("filter"));
				}
				else if (GloamHeroPreview::IsSkill(Id)) { SearchPreview(Id - GloamHeroPreview::SkillBase); }
				else if (Id == S::Preview) { SearchPreview(0); }
				else if (Id == S::Choose || Search.List.IsValidIndex(Id - S::RowBase))
				{
					if (Id != S::Choose) { Search.Index = Id - S::RowBase; }
					if (!bByPad && Id != S::Choose) { RefreshSearch(TEXT("row")); return; }
					Search.Trace(TEXT("select"));
					Search.bOpen = false;
					ShowCard(Search.Selected());
				}
				return;
			}
			if (Id == FindId && !InProfile()) { ToggleSearch(); return; }
			if (Id == NameId && !InProfile()) { EditName(); return; }
			if (InProfile())
			{
				if (Id == GloamHeroPreview::ChooseId || bByPad) { LeaveProfile(true); }
				else if (Id == GloamHeroPreview::ToggleId) { Press(EGloamKey::Act); }
				else if (Id==GloamHeroPreview::ModelId) { ToggleStage(); }
				else if (Id == GloamHeroPreview::StudyId) { TurnStudy(); }
				else if (GloamHeroPreview::IsSkill(Id)) { Browse(Id - GloamHeroPreview::SkillBase); }
				return;
			}
			if (Id == ProfileId) { Browse(0); return; }
			if (GloamHeroPreview::IsSkill(Id)) { Browse(Id - GloamHeroPreview::SkillBase); return; }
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
			if (!SlotNumber || !Slots->CreateHero(Clean, false, static_cast<EGloamHeroClass>(Chosen), SlotNumber))
			{
				Deny(SlotNumber && GloamHeroSlots::Available(Slots->ListHeroSlots(), SlotNumber)
					? TEXT("The new hero could not be saved. Check free space on the disk.")
					: TEXT("That slot is unavailable. Go back and choose an empty slot."));
				return;
			}
			Cue(EGloamCue::UiAccept);
			// A player who has never been here goes straight to the first foe and sees the harbor two floors later. All others begin at home.
			if (GloamLessons::IsNewPlayer()) { Begin(Ui(), Mode(), 1); } else { GoHome(Ui(), Mode()); }
		}

		virtual void StartKey() override
		{
			if (NamePad.bOpen) { UseName(); }
			else { Back(); }
		}

		virtual void Back() override
		{
			if (NamePad.bOpen)
			{
				TracePad(TEXT("cancel"));
				NamePad.bOpen = false;
				if (Host) { Host->Turned(FirstFocus()); }
				return;
			}
			if (InProfile()) { LeaveProfile(false, false); return; }
			if (Searching()) { ToggleSearch(); return; }
			if (Game() && From == EGloamScreen::HeroSelect) { Game()->RequestHeroSlot(SlotNumber); }
			if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(From == EGloamScreen::Title ? EGloamScreen::Title : EGloamScreen::HeroSelect); }
		}

	private:
		static constexpr int32 BeginId = 1;
		static constexpr int32 OtherId = 2;
		static constexpr int32 BackId = 3;
		static constexpr int32 ProfileId = 4;
		static constexpr int32 FindId = 5;
		static constexpr int32 NameId = 6;
		static constexpr int32 CardBase = 11;
		static constexpr int32 ClassCount = static_cast<int32>(EGloamHeroClass::Count);

		bool InProfile() const { return Preview != INDEX_NONE; }

		bool Searching() const { return Search.bOpen && !InProfile(); }

		void TracePad(const TCHAR* What) const
		{
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(), TEXT("GloamTraceNames")))
			{
				UE_LOG(LogGloam, Display, TEXT("NAMEPAD %s length %d caret %d selected %d"), What,
					NamePad.Draft.Len(), NamePad.Caret, NamePad.bSelected ? 1 : 0);
			}
#endif
		}

		void Edit(bool bChanged)
		{
			TracePad(bChanged ? TEXT("edit") : TEXT("deny"));
			if (bChanged) { Cue(EGloamCue::UiMove); }
			else { Deny(); }
		}

		void EditName()
		{
			NamePad.Open(Name, !bOwnWords);
			TracePad(TEXT("open"));
			if (Host) { Host->Turned(FirstFocus()); }
			Cue(EGloamCue::UiMove);
		}

		void UseName()
		{
			if (!NamePad.CanSave()) { Edit(false); return; }
			TracePad(TEXT("apply"));
			Name = NamePad.Draft.TrimStartAndEnd();
			bOwnWords = true;
			NamePad.bOpen = false;
			if (Host) { Host->Turned(FirstFocus()); }
			Cue(EGloamCue::UiAccept);
		}

		void ToggleSearch()
		{
			if (Search.bOpen)
			{
				Search.Trace(TEXT("cancel"));
				Search.bOpen = false;
				ShowCard(Search.Original);
				return;
			}
			if (!Search.Open(Chosen)) { Deny(); return; }
			RefreshSearch(TEXT("open"));
		}

		void RefreshSearch(const TCHAR* What)
		{
			Search.Trace(What);
			if (Host) { Host->Turned(Search.Focus()); }
			Cue(EGloamCue::UiMove);
		}

		void SearchPreview(int32 Skill)
		{
			Chosen = Search.Selected();
			Search.Trace(TEXT("preview"));
			Browse(Skill);
		}

		void TurnStudy()
		{
			Study = GloamHeroPreview::NextStudy(Study);
			if (Host) { Host->Turned(FirstFocus()); }
			TraceStudy();
			Cue(EGloamCue::UiMove);
		}

		void TraceStudy() const
		{
#if !UE_BUILD_SHIPPING
			if (InProfile() && FParse::Param(FCommandLine::Get(), TEXT("GloamTracePreview")))
			{
				const EGloamSpell Skill = GloamRules::Class(static_cast<EGloamHeroClass>(Chosen)).Spells[Preview];
				const TCHAR* Title = Study == GloamHeroPreview::EStudy::Overview ? TEXT("Overview") :
					Study == GloamHeroPreview::EStudy::Paths ? TEXT("Paths") : TEXT("Masteries");
				UE_LOG(LogGloam, Display, TEXT("STUDY %s hero %s skill %d %s"), Title,
					*StaticEnum<EGloamHeroClass>()->GetNameStringByValue(Chosen), Preview + 1,
					*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Skill)));
			}
#endif
		}

		void CloseStage()
		{
			Live.SetResourceObject(nullptr);
			if (auto* Stage=Studio.Get()) { Stage->Destroy(); }
			Studio.Reset();
			Spin=Lens=0.f;
		}
		void ToggleStage()
		{
			if (Studio.IsValid()) { CloseStage(); }
			else if (Host)
			{
				Studio=AGloamHeroStage::Open(Host->GetWorld());
				if (auto* Stage=Studio.Get())
				{
					if (!Stage->Show(static_cast<EGloamHeroClass>(Chosen))) { CloseStage(); }
				}
			}
			Cue(EGloamCue::UiMove);
		}


		void Browse(int32 Index)
		{
			Preview = (Index + GloamHeroPreview::Cards) % GloamHeroPreview::Cards;
			TraceStudy();
			if (auto* Stage=Studio.Get())
			{
				if (!Stage->Show(static_cast<EGloamHeroClass>(Chosen))) { CloseStage(); }
			}
#if !UE_BUILD_SHIPPING
			if (FParse::Param(FCommandLine::Get(), TEXT("GloamTracePreview")))
			{
				const EGloamHeroClass Which = static_cast<EGloamHeroClass>(Chosen);
				const EGloamSpell Spell = GloamRules::Class(Which).Spells[Preview];
				UE_LOG(LogGloam, Display, TEXT("PREVIEW page %d hero %s skill %d %s"), Chosen / GloamMenus::PerPage + 1,
					*StaticEnum<EGloamHeroClass>()->GetNameStringByValue(Chosen), Preview + 1,
					*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Spell)));
			}
#endif
			if (Host) { Host->Turned(FirstFocus()); }
			Cue(EGloamCue::UiMove);
		}

		void LeaveProfile(bool bChoose, bool bPlayCue = true)
		{
			CloseStage();
			Preview = INDEX_NONE;
			if (Search.bOpen)
			{
				if (bChoose) { Search.bOpen = false; }
				else
				{
					const int32 Found = Search.List.IndexOfByKey(static_cast<EGloamHeroClass>(Chosen));
					if (Found != INDEX_NONE) { Search.Index = Found; }
					Chosen = Search.Selected();
					Search.Trace(TEXT("return"));
				}
			}
			Study = GloamHeroPreview::EStudy::Overview;
			if (Host) { Host->Turned(bChoose ? BeginId : FirstFocus()); }
			if (bPlayCue) { Cue(bChoose ? EGloamCue::UiAccept : EGloamCue::UiBack); }
		}

		void ShowCard(int32 Next)
		{
			if (Next < 0 || Next >= ClassCount) { return; }
			Chosen = Next;
			if (Host) { Host->Turned(CardBase + Chosen); }
			Cue(EGloamCue::UiMove);
		}

		static bool IsCard(int32 Id) { return Id >= CardBase && Id < CardBase + ClassCount; }

		struct FPitch { const TCHAR* Style; const TCHAR* Gauge; };

		static FPitch Pitch(EGloamHeroClass Which)
		{
			static const FPitch Rows[] = {
				{ TEXT("From afar, with lamplight"), TEXT("Spells cost it. It comes back by itself.") },
				{ TEXT("Up close, with a great maul"), TEXT("Every blow builds it. Skills let it out.") },
				{ TEXT("Always moving, with a hound"), TEXT("Skills cost it. It comes back fast.") },
				{ TEXT("Very close and very quick"), TEXT("Different skills one after another build it.") },
				{ TEXT("Builds machines that fight"), TEXT("It recovers between builds.") },
				{ TEXT("Cold waves and crowd control"), TEXT("Salt Needle refills it. Every third skill raises a wave.") },
				{ TEXT("Fire, steel and steam"), TEXT("Hammer blows stoke it. Quench burning foes to recover more.") },
				{ TEXT("Plants seeds with arrows"), TEXT("It grows back quickly. Arrows restore more.") },
				{ TEXT("Quick knives and lightning"), TEXT("Running and knife blows build it.") },
				{ TEXT("Calls the drowned to fight"), TEXT("It returns by itself. Soul Thread restores more.") } };
			static_assert(UE_ARRAY_COUNT(Rows) == GloamReach::Start && ClassCount == GloamReach::Start + GloamReach::Total);
			if (GloamReach::Is(Which))
			{
				const GloamReach::FCrew& Crew = GloamReach::Crew(Which);
				return { Crew.Tagline, Crew.Gauge };
			}
			return Rows[FMath::Clamp(static_cast<int32>(Which), 0, GloamReach::Start - 1)];
		}

		void DrawCard(FGloamGui& G, EGloamHeroClass Which, int32 Id, const FSlateRect& R)
		{
			const FGloamClassInfo& Kind = GloamRules::Class(Which);
			G.Hot(Id, R);
			const bool bLit = G.Is(Id);
			const bool bTaken = Id == CardBase + Chosen;
			const float Strength = bTaken ? 1.f : 0.62f;
			G.Plate(R, bTaken ? FLinearColor(0.050f, 0.045f, 0.036f, 0.97f) : WithAlpha(GloamStyle::Plate, 0.95f), bTaken ? Brass : BrassDim, 26.f, CutAll, bTaken ? 3.f : 2.f);

			const FVector2f Mid(R.Left + 87.f, R.Top + 83.f);
			if (bTaken) { for (int32 i = 4; i > 0; --i) { G.Disc(Mid, 20.f * i, WithAlpha(Kind.GaugeColour, 0.048f)); } }
			G.Picture(GloamMenus::PortraitName(Which), GloamClassText::Word(Which), Box(Mid.X - 74.f, Mid.Y - 74.f, 148.f, 148.f), Brass, Strength);

			const float X = R.Left + 172.f;
			const float Side = R.Right - X - 20.f;
			G.Fit(Box(X, R.Top + 14.f, Side, 32.f), Kind.GaugeName.ToString(), 19.f, FMath::Lerp(Kind.GaugeColour, Ink, 0.35f), EGloamAlign::Left, EGloamFace::Bold);
			auto Fact = [&](const TCHAR* Word, float Value, float Least, float Most, const FLinearColor& Tone, float Y)
			{
				G.Fit(Box(X, Y, Side, 24.f), Word, 17.f, Ink);
				const FSlateRect Bar = Box(X, Y + 28.f, Side, 7.f);
				G.Rect(Bar, Night);
				G.Rect(FSlateRect(Bar.Left, Bar.Top, FMath::Lerp(Bar.Left, Bar.Right, FMath::Clamp((Value - Least) / (Most - Least), 0.08f, 1.f)), Bar.Bottom), WithAlpha(Tone, Strength));
			};
			Fact(TEXT("Health"), Kind.BaseHealth, 50.f, 125.f, Coral, R.Top + 55.f);
			Fact(TEXT("Speed"), Kind.MoveSpeed, 460.f, 600.f, Brass, R.Top + 101.f);
			G.Fit(Box(R.Left + 18.f, R.Top + 152.f, 300.f, 42.f), GloamClassText::Word(Which), 27.f, bTaken ? Amber : Ink, EGloamAlign::Centre, EGloamFace::Bold);
			G.Fit(Box(R.Left + 18.f, R.Top + 194.f, 300.f, 31.f), Pitch(Which).Style, 18.f, Brass, EGloamAlign::Centre);
			if (bLit) { G.FocusFrame(R, 28.f); }
		}

		// Both additional skills are shown beside the hero's complete starting hand.
		void DrawMore(FGloamGui& G, EGloamHeroClass Which, const FSlateRect& R)
		{
			const FGloamClassInfo& Kind = GloamRules::Class(Which);
			G.Plate(R, WithAlpha(GloamStyle::Plate, 0.96f), FMath::Lerp(Kind.GaugeColour, BrassDim, 0.55f), 18.f, CutTL | CutBR);
			const float X = R.Left + 26.f;
			const float Right = X + 624.f;
			G.Fit(FSlateRect(X, R.Top + 10.f, Right, R.Top + 50.f), Kind.Name.ToString(), 24.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
			const FString Trait = GloamReach::Is(Which) ? FString(GloamReach::Crew(Which).Trait) : Kind.Blurb.ToString();
			G.ParaIn(FSlateRect(X, R.Top + 53.f, Right, R.Bottom - 58.f), Trait, 18.f, Ink);
			const FLinearColor Accent = FMath::Lerp(Kind.GaugeColour, Ink, 0.35f);
			if (GloamReach::Is(Which))
			{
				const GloamReach::FCrew& Crew = GloamReach::Crew(Which);
				const FString Paths = FString::Printf(TEXT("%s   /   %s   /   %s"), Crew.Branches[0], Crew.Branches[1], Crew.Branches[2]);
				G.Fit(FSlateRect(X, R.Bottom - 52.f, Right, R.Bottom - 10.f), Paths, 19.f, Accent, EGloamAlign::Left, EGloamFace::Bold);
			}
			else
			{
				G.ParaIn(FSlateRect(X, R.Bottom - 56.f, Right, R.Bottom - 6.f), Kind.GaugeName.ToString() + TEXT(". ") + Pitch(Which).Gauge, 17.f, Accent);
			}
			G.Rect(Box(Right + 18.f, R.Top + 22.f, 2.f, 160.f), BrassDim);

			for (int32 i = 0; i < GloamConst::ClassSpellCount; ++i)
			{
				const EGloamSpell Skill = Kind.Spells[i];
				if (Skill == EGloamSpell::None) { continue; }
				const FGloamSpellInfo& Row = GloamRules::Spell(Skill);
				const bool bStarter = i <= GloamConst::SpellButtons;
				const float Left = R.Left + 688.f + (i % 4) * 257.f;
				const float Y = R.Top + 19.f + (i / 4) * 88.f;
				const int32 Id = GloamHeroPreview::SkillBase + i;
				const FSlateRect Tile = Box(Left, Y, 249.f, 77.f);
				G.Hot(Id, Tile, 0.f, true);
				if (G.Hovered == Id) { G.Plate(Tile, Raised, BrassDim, 10.f); }
				G.SpellPicture(Skill, Box(Left, Y + 2.f, 72.f, 72.f), bStarter ? 1.f : 0.62f);
				G.Fit(Box(Left + 80.f, Y + 28.f, 166.f, 39.f), Row.Name.ToString(), 19.f, bStarter ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
				if (bStarter)
				{
					const EGloamInput Binding = i == 0 ? EGloamInput::Basic : static_cast<EGloamInput>(GloamIndex(EGloamInput::Spell1) + i - 1);
					G.Badge(Left + 80.f, Y + 16.f, AGloamController::ButtonLabel(Binding, G.bPad).ToString(), 15.f, true);
				}
				else
				{
					G.Fit(Box(Left + 80.f, Y + 1.f, 166.f, 27.f), FString::Printf(TEXT("Level %d"), Row.UnlockLevel), 16.f, Brass);
				}
			}
		}

		int32 SlotNumber = 0;
		FGloamHeroSearch Search;
		FGloamNamePad NamePad;
		FString Name;
		bool bOwnWords = false;
		double NextStickTurn = 0.0;
		int32 Chosen = 0;
		int32 Preview = INDEX_NONE;
		GloamHeroPreview::EStudy Study = GloamHeroPreview::EStudy::Overview;
		bool bAttack = true;
		TWeakObjectPtr<AGloamHeroStage> Studio;
		FSlateBrush Live;
		float Spin=0.f;
		float Lens=0.f;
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
			FieldEntry = UGloamFieldBookPage::Nearby(Host, Delve, Host ? ::Cast<AGloamWizard>(Host->GetOwningPlayerPawn()) : nullptr);
		}

		virtual bool Steer(int32 Id, EGloamKey Key) override
		{
			if (BeforeGuide == INDEX_NONE) { return false; }
			if (Guide.Move(Key)) { Cue(EGloamCue::UiMove); }
			return true;
		}

		virtual void Press(EGloamKey Key) override
		{
			if (BeforeGuide != INDEX_NONE)
			{
				if (Key == EGloamKey::Drop)
				{
					if (Guide.Pin(Hero())) { Cue(EGloamCue::UiAccept); }
				}
				else if (Guide.Move(Key)) { Cue(EGloamCue::UiMove); }
				return;
			}
			if (Key == EGloamKey::Prev && !FieldEntry.IsNone() && Ui())
			{
				if (const auto* Entry = GloamFieldBook::Find(FieldEntry))
				{
					UGloamFieldBookPage::TurnTo(static_cast<int32>(Entry->Kind), FieldEntry, true);
					Cue(EGloamCue::PageRustle);
					Ui()->OpenScreen(EGloamScreen::FieldBook);
				}
				return;
			}
			if (Key == EGloamKey::Next && Hero() && Host)
			{
				Guide.Read(*Hero(), SecondBar(), Host);
				BeforeGuide = FocusNow();
				Host->Turned(FGloamReactionGuide::SwapId);
				Cue(EGloamCue::UiAccept);
			}
			else if (Key == EGloamKey::Act && Hero()) { bBuild = !bBuild; Cue(EGloamCue::UiMove); }
			else if (Key == EGloamKey::Mark && Hero() && Ui()) { Cue(EGloamCue::UiAccept); Ui()->OpenScreen(EGloamScreen::TravelBook); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			if (BeforeGuide != INDEX_NONE) { Guide.Draw(G); return; }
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
			if (Who) { FGloamPadCheck::DrawBindings(G, *Who, SecondBar()); }
			// Orla has not told a new player of her contracts yet: at home nothing else would stand here.
			const bool bContracts = GloamFirsts::IsHere(Mode(), EGloamFirst::Contracts);
			if ((bBuild || (bAtHome && !bContracts)) && Who) { Build.Draw(G, FSlateRect(1184.f, 96.f, 1824.f, 980.f)); }
			else { DrawSide(G, Delve, Who, bAtHome); }
			TArray<FGloamPrompt> Prompts = { { EGloamKey::Accept, TEXT("Choose"), 0.f, false },
				{ EGloamKey::Act, !bBuild || (bAtHome && !bContracts) ? TEXT("Your build") : bAtHome ? TEXT("Contracts") : TEXT("This floor") },
				{ EGloamKey::Mark, TEXT("Travel book") } };
			if (!FieldEntry.IsNone())
			{
				const auto* Entry = GloamFieldBook::Find(FieldEntry);
				if (Entry) { Prompts.Add({ EGloamKey::Prev, Entry->Kind == GloamFieldBook::EPage::Foe ? TEXT("Inspect foe") : TEXT("Inspect region") }); }
			}
			Prompts.Add({ EGloamKey::Next, TEXT("Reactions") });
			Prompts.Add({ EGloamKey::Back, TEXT("Resume") });
			G.Prompts(Prompts, 96.f);
		}

		virtual void Accept(int32 Id, bool bByPad) override
		{
			if (BeforeGuide != INDEX_NONE)
			{
				if (Id == FGloamReactionGuide::PinId)
				{
					if (Guide.Pin(Hero())) { Cue(EGloamCue::UiAccept); }
				}
				else if (Guide.Pick(Id)) { Cue(EGloamCue::UiMove); }
				return;
			}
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

		virtual void Back() override
		{
			if (BeforeGuide != INDEX_NONE)
			{
				const int32 Restore = BeforeGuide;
				BeforeGuide = INDEX_NONE;
				if (Host) { Host->Turned(Restore); }
				return;
			}
			if (UGloamUi* Screens = Ui()) { Screens->CloseScreen(); }
		}

	private:
		enum : int32 { ResumeId = 1, SatchelId, SkillsId, LensesId, AttributesId, MasteriesId, HomeId, OptionsId, LeaveId, FieldBookId, ChartId };
		static constexpr float RowHigh = 56.f;                         // eleven rows fit

		bool SecondBar() const
		{
			const AGloamWizard* Body = Host ? ::Cast<AGloamWizard>(Host->GetOwningPlayerPawn()) : nullptr;
			const UGloamSecondHand* Other = Body ? UGloamSecondHand::Get(Body) : nullptr;
			return Other && Other->IsUp();
		}

		FGloamReactionGuide Guide;
		FName FieldEntry;
		int32 BeforeGuide = INDEX_NONE;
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
				if (Delve->GetFloorInfo().Floor >= GloamStarSigns::FirstFloor)
				{
					const int32 Which = GloamStarSigns::Favored(Delve->GetFloorInfo().Floor);
					const FLinearColor Star(.44f,.82f,1.f);
					const auto& Kind = GloamStarSigns::Sign(Which);
					G.Fit(Box(X,Y,Room,36.f),FString::Printf(TEXT("Favored star    %s"),Kind.Name),20.f,Star,EGloamAlign::Left,EGloamFace::Bold);
					G.Fit(Box(X,Y+36.f,Room,32.f),FString(TEXT("Wear two for  ")) + G.StatWords(GloamStarSigns::Pair(Which)),17.f,Ink);
					Y += 76.f;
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
			PadCheck.Tick(DeltaTime);
			// A drag changes the value many times a second. Writing the file waits until it settles.
			if (bDirty && (Quiet -= DeltaTime) <= 0.f) { Commit(); }
		}

		virtual void Draw(FGloamGui& G) override
		{
			if (From == EGloamScreen::Title) { GloamMenus::Backdrop(G, FVector2f(1540.f, 620.f), 0.30f); }
			else { G.Cover(FLinearColor(0.004f, 0.006f, 0.008f, 0.96f), FLinearColor(0.010f, 0.012f, 0.014f, 0.97f)); }
			if (PadCheck.IsOpen())
			{
				const UGloamHero* Current = Hero();
				PadCheck.Draw(G,Mine,Current ? &Current->Data() : nullptr);
				return;
			}
			G.Heading(96.f, 56.f, TEXT("Options"), 40.f);
			G.Rule(102.f, 134.f, 700.f);
			const TArray<FOptionRow>& Rows = OptionRows();
			for (int32 i = 0; i < Rows.Num(); ++i) { DrawRow(G, Rows[i], i + 1, Box(96.f, 158.f + i * RowStep, 1140.f, RowHigh)); }
			DrawPicture(G, Box(96.f, 158.f + Rows.Num() * RowStep, 1140.f, RowHigh));
			DrawChoice(G, WindowId, Box(96.f, 158.f + (Rows.Num() + 1) * RowStep, 1140.f, RowHigh), TEXT("Screen"), GloamWindow::IsFull() ? TEXT("Full screen") : TEXT("In a window"));
			const int32 Limit = GloamWindow::FrameCap();
			DrawChoice(G, CapId, Box(96.f, 158.f + (Rows.Num() + 2) * RowStep, 1140.f, RowHigh), TEXT("Frame rate limit"),
				Limit > 0 ? FString::Printf(TEXT("%d fps"), Limit) : FString(TEXT("Follow display")));
			G.Button(ResetId, Box(96.f, 158.f + (Rows.Num() + 3) * RowStep + 8.f, 420.f, 58.f), TEXT("Restore defaults"));
			G.Button(HintsId, Box(536.f, 158.f + (Rows.Num() + 3) * RowStep + 8.f, 700.f, 58.f), GloamLessons::IsOn() ? TEXT("Hints for beginners: on") : TEXT("Hints for beginners: off"));

			const FSlateRect Side(1290.f, 166.f, 1824.f, 520.f);
			G.Plate(Side, WithAlpha(GloamStyle::Plate, 0.95f), BrassDim, 18.f);
			const int32 At = G.Focus - 1;
			const bool bPicture = G.Focus == PictureId;
			const bool bWindow = G.Focus == WindowId;
			const FString Title = Rows.IsValidIndex(At) ? Rows[At].Name : bPicture ? TEXT("Picture quality") : bWindow ? TEXT("Screen") : G.Focus == CapId ? TEXT("Frame rate limit") : G.Focus == HintsId ? TEXT("Hints for beginners") : TEXT("Restore defaults");
			const FString Help = Rows.IsValidIndex(At) ? Rows[At].Help : bPicture ? PictureHelp()
				: G.Focus == HintsId ? FString(TEXT("Short lines at the moment you need them, until floor 8. Each goes away for good once you have done what it says. Off also opens everything at the harbor, from your next visit on. Turned on again, they begin anew."))
				: G.Focus == CapId ? FString(TEXT("A lower limit can reduce graphics load. Choose 60 fps for a steady target or 30 fps to save power. Follow display lets the game run up to the refresh rate of your monitor. This choice stays on this computer."))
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
			G.Prompts({ { EGloamKey::Left, TEXT("Change"), 0.f, false }, { EGloamKey::Mark, TEXT("Controller check") }, { EGloamKey::Back, TEXT("Back") } }, 96.f);
		}

		virtual void Press(EGloamKey Key) override
		{
			if (Key == EGloamKey::Mark && !PadCheck.IsOpen())
			{
				Commit();
				PadCheck.Open();
				Cue(EGloamCue::UiAccept);
			}
		}

		virtual void Back() override
		{
			if (PadCheck.IsOpen()) { PadCheck.Close(); return; }
			FGloamPage::Back();
		}

		virtual bool RawKey(const FKey& Key) override
		{
			if (!PadCheck.IsOpen()) { return false; }
			if (Key == EKeys::Gamepad_FaceButton_Bottom)
			{
				if (AGloamController* Pad = AGloamController::Find(Host)) { Pad->Rumble(.36f,.18f); }
			}
			return PadCheck.Input(Key,true);
		}
		virtual bool RawRelease(const FKey& Key) override { return PadCheck.Input(Key,false); }
		virtual bool RawAnalog(const FKey& Key, float Value) override { return PadCheck.Analog(Key,Value); }

		virtual bool Steer(int32 Id, EGloamKey Direction) override
		{
			if (PadCheck.IsOpen()) { return true; }
			const TArray<FOptionRow>& Rows = OptionRows();
			if (Id == PictureId && (Direction == EGloamKey::Left || Direction == EGloamKey::Right))
			{
				TurnPicture(Direction == EGloamKey::Right ? 1 : -1);
				return true;
			}
			if (Id == CapId && (Direction == EGloamKey::Left || Direction == EGloamKey::Right))
			{
				TurnCap(Direction == EGloamKey::Right ? 1 : -1);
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
			if (PadCheck.IsOpen()) { return; }
			const TArray<FOptionRow>& Rows = OptionRows();
			if (Id == ResetId)
			{
				Mine = FGloamOptions();
				GloamQuality::SetWish(GloamQuality::Automatic);
				GloamWindow::SetCap(0);
				Cue(EGloamCue::UiAccept);
				Touch();
			}
			else if (Id == PictureId) { TurnPicture(1); }
			else if (Id == WindowId) { TurnWindow(); }
			else if (Id == CapId) { TurnCap(1); }
			else if (Id == HintsId) { GloamLessons::SetOn(!GloamLessons::IsOn()); Cue(EGloamCue::UiAccept); }
			else if (Rows.IsValidIndex(Id - 1) && Rows[Id - 1].Switch)
			{
				Set(Rows[Id - 1], Mine.*Rows[Id - 1].Switch ? -1.f : 1.f);
			}
		}

	private:
		FGloamPadCheck PadCheck;
		enum : int32 { ResetId = 50, PictureId = 51, HintsId = 52, WindowId = 53, CapId = 54 };
		static constexpr float RowStep = 51.f;
		static constexpr float RowHigh = 46.f;
		void TurnCap(int32 By)
		{
			GloamWindow::SetCap(GloamWindow::NextCap(GloamWindow::FrameCap(), By));
			Cue(EGloamCue::UiMove);
		}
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

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamHeroSearchTest, "Gloamdelve.Ui.SearchOnPad",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamHeroSearchTest::RunTest(const FString& Parameters)
{
	using S = FGloamHeroSearch;
	const int32 Filters = GloamHeroFinder::CategoryCount();
	for (int32 Group = 0; Group < Filters; ++Group)
	{
		const auto Hits = GloamHeroFinder::Matches(Group);
		S Search;
		if (!TestTrue(TEXT("Open the filter"), Search.SetGroup(Group))) { return false; }
		for (int32 I = 0; I < Hits.Num(); ++I)
		{
			TestEqual(TEXT("Reach each result"), Search.Selected(), GloamIndex(Hits[I]));
			Search.Move(1);
		}
		TestEqual(TEXT("Wrap down"), Search.Index, 0);
		Search.Move(-1);
		TestEqual(TEXT("Wrap up"), Search.Index, Hits.Num() - 1);
		Search.Move(1);
		if (Hits.Num() > S::PerPage)
		{
			Search.Page(-1);
			TestTrue(TEXT("LB from first to last page"), Search.Index + S::PerPage >= Hits.Num());
			Search.Page(1);
			TestEqual(TEXT("RB from last to first"), Search.Index, 0);
		}
		Search.Random();
		TestTrue(TEXT("X chooses another within the filter"), Search.Index > 0 && Hits.IsValidIndex(Search.Index));
	}
	using C = EGloamHeroClass;
	for (int32 I = 0; I < GloamCount<C>(); ++I)
	{
		GloamMenusLocal::FNewHeroPage Page;
		const int32 First = Page.FirstFocus();
		Page.Focused(First + I, true);
		TestTrue(TEXT("L3 opens finder"), Page.RawKey(EKeys::Gamepad_LeftThumbstick) && !Page.Typing());
		const int32 Start = Page.FirstFocus();
		TestTrue(TEXT("Focus lands on a match"), Start >= S::RowBase && Start < S::FilterBase);
		Page.Press(EGloamKey::Mark);
		TestEqual(TEXT("Y opens the first skill"), Page.FirstFocus(), GloamHeroPreview::SkillBase);
		Page.Back();
		TestEqual(TEXT("Preview returns to same hit"), Page.FirstFocus(), Start);
		Page.Accept(Start, true);
		TestTrue(TEXT("A highlights the right roster card"), Page.Typing() && Page.FirstFocus() == First + I);
		TestTrue(TEXT("Keyboard opens finder"), Page.RawKey(EKeys::F2));
		Page.Steer(Page.FirstFocus(), EGloamKey::Right);
		Page.Press(EGloamKey::Act);
		Page.Back();
		TestTrue(TEXT("B cancels and restores hero"), Page.Typing() && Page.FirstFocus() == First + I);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRosterPagesTest, "Gloamdelve.Ui.RosterPages",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamRosterPagesTest::RunTest(const FString& Parameters)
{
	using namespace GloamMenus;
	constexpr int32 Count = GloamCount<EGloamHeroClass>();
	GloamMenusLocal::FNewHeroPage Page;
	const int32 First = Page.FirstFocus();
	TestTrue(TEXT("LB pages while typing"), GloamNav::KeyFor(EKeys::Gamepad_LeftShoulder, true) == EGloamKey::Prev);
	TestTrue(TEXT("RB pages while typing"), GloamNav::KeyFor(EKeys::Gamepad_RightShoulder, true) == EGloamKey::Next);
	TestTrue(TEXT("Q and E can be typed into a name"), !Page.RawKey(EKeys::Q) && !Page.RawKey(EKeys::E));
	TSet<int32> Reachable;
	for (int32 i = 0; i < Count; ++i)
	{
		Page.Focused(First + i, true);
		Page.Press(EGloamKey::Next);
		const int32 Jump = Page.FirstFocus() - First;
		TestEqual(TEXT("Page preserves column and row"), Jump, (i + PerPage) % Count);
		Reachable.Add(Jump);
		Page.Press(EGloamKey::Prev);
		TestEqual(TEXT("Bumper round trip"), Page.FirstFocus(), First + i);
		Page.RawKey(EKeys::PageDown);
		TestEqual(TEXT("Keyboard agrees with controller"), Page.FirstFocus(), First + Jump);
		Page.Scroll(-90.f);
		TestEqual(TEXT("Wheel goes back one page"), Page.FirstFocus(), First + i);
	}
	TestEqual(TEXT("All heroes reached"), Reachable.Num(), Count);
	TestTrue(TEXT("Y opens the profile while typing"), GloamNav::KeyFor(EKeys::Gamepad_FaceButton_Top, true) == EGloamKey::Mark);
	for (int32 i = 0; i < Count; ++i)
	{
		Page.Focused(First + i, true);
		Page.RawKey(EKeys::Gamepad_LeftTrigger);
		TestEqual(TEXT("LT opens its equipped skill"), Page.FirstFocus(), GloamHeroPreview::SkillBase + GloamConst::SpellButtons);
		Page.Back();
		Page.RawKey(EKeys::Gamepad_RightTrigger);
		TestEqual(TEXT("RT opens the basic attack"), Page.FirstFocus(), GloamHeroPreview::SkillBase);
		Page.Back();
		TestEqual(TEXT("Trigger preview returns to the same hero"), Page.FirstFocus(), First + i);
		Page.Press(EGloamKey::Mark);
		TestFalse(TEXT("Preview keeps letters out of the name"), Page.Typing());
		TestEqual(TEXT("Opens on basic attack"), Page.FirstFocus(), GloamHeroPreview::SkillBase);
		using EStudy = GloamHeroPreview::EStudy;
		TestTrue(TEXT("Start with overview"), Page.StudyPage() == EStudy::Overview);
		TestTrue(TEXT("L3 switches to both paths"), Page.RawKey(EKeys::Gamepad_LeftThumbstick) && Page.StudyPage() == EStudy::Paths);
		TestTrue(TEXT("Keyboard reaches keystones"), Page.RawKey(EKeys::P) && Page.StudyPage() == EStudy::Masteries);
		Page.Accept(GloamHeroPreview::StudyId, false);
		TestTrue(TEXT("Pointer completes the loop"), Page.StudyPage() == EStudy::Overview);
		Page.RawKey(EKeys::P);
		TestEqual(TEXT("Reading paths keeps skill focus"), Page.FirstFocus(), GloamHeroPreview::SkillBase);
		TSet<int32> Previewed;
		for (int32 j = 0; j < GloamHeroPreview::Cards; ++j)
		{
			Previewed.Add(Page.FirstFocus());
			Page.RawKey(EKeys::Gamepad_RightTrigger);
		}
		TestEqual(TEXT("Every skill is reachable by trigger"), Previewed.Num(), GloamHeroPreview::Cards);
		Page.RawKey(EKeys::Gamepad_LeftTrigger);
		TestEqual(TEXT("Reverse wrap"), Page.FirstFocus(), GloamHeroPreview::SkillBase + GloamHeroPreview::Cards - 1);
		Page.Steer(Page.FirstFocus(), EGloamKey::Right);
		Page.Steer(Page.FirstFocus(), EGloamKey::Down);
		TestEqual(TEXT("Directional input selects second row"), Page.FirstFocus(), GloamHeroPreview::SkillBase + GloamHeroPreview::Columns);
		Page.Press(EGloamKey::Next);
		TestEqual(TEXT("Changing heroes preserves skill slot"), Page.FirstFocus(), GloamHeroPreview::SkillBase + GloamHeroPreview::Columns);
		TestTrue(TEXT("Changing hero preserves path comparison"), Page.StudyPage() == EStudy::Paths);
		Page.Back();
		TestTrue(TEXT("Typing resumes on the roster"), Page.Typing());
		TestTrue(TEXT("Closing profile resets selected page"), Page.StudyPage() == EStudy::Overview);
		TestEqual(TEXT("Return to newly previewed hero"), Page.FirstFocus(), First + (i + 1) % Count);
		Page.Accept(GloamHeroPreview::SkillBase + 3, false);
		TestEqual(TEXT("Pointer can open a particular skill"), Page.FirstFocus(), GloamHeroPreview::SkillBase + 3);
		Page.Accept(GloamHeroPreview::SkillBase + 7, false);
		TestEqual(TEXT("Pointer browses inside the profile"), Page.FirstFocus(), GloamHeroPreview::SkillBase + 7);
		Page.RawKey(EKeys::F1);
		TestTrue(TEXT("Keyboard closes profile"), Page.Typing());
	}
	TestEqual(TEXT("Partial final page clamps"), TurnRoster(19, 29, EGloamKey::Next), 28);
	TestEqual(TEXT("Left bumper wraps"), TurnRoster(0, 29, EGloamKey::Prev), 20);
	TestEqual(TEXT("Empty roster"), TurnRoster(0, 0, EGloamKey::Next), INDEX_NONE);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamPreviewWordsTest, "Gloamdelve.Words.HeroPreviews",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamPreviewWordsTest::RunTest(const FString& Parameters)
{
	if (!FSlateApplication::IsInitialized() || !FSlateApplication::Get().GetRenderer())
	{
		AddWarning(TEXT("A Slate renderer is required to check the preview text."));
		return true;
	}
	GloamMenusLocal::FNewHeroPage Page;
	const int32 First = Page.FirstFocus();
	const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
	TSet<FString> Errors;
	int32 Views = 0;
	const auto Measure = [&](const FString& Label, bool bPad)
	{
		FSlateWindowElementList Elements{ TSharedPtr<SWindow>() };
		GloamWords::FSheet Sheet;
		{
			const GloamWords::FWatch Watch(Sheet);
			FGloamGui Canvas(Room, Elements, 0, EGloamFit::Menu);
			Canvas.Focus = Page.FirstFocus();
			Canvas.bPad = bPad;
			Canvas.Time = Views * .13;
			Page.Draw(Canvas);
			Canvas.Finish();
		}
		for (const FString& Fault : GloamWords::Faults(Sheet)) { Errors.Add(Label + TEXT(" / ") + Fault); }
		for (const FString& Fault : GloamWords::Touching(Sheet)) { Errors.Add(Label + TEXT(" / ") + Fault); }
		++Views;
	};
	for (int32 i = 0; i < GloamCount<EGloamHeroClass>(); ++i)
	{
		const EGloamHeroClass Which = static_cast<EGloamHeroClass>(i);
		const FString Name = GloamClassText::Word(Which);
		Page.Focused(First + i, true);
		Measure(Name, true);
		Page.Press(EGloamKey::Mark);
		for (const EGloamSpell Spell : GloamRules::Class(Which).Spells)
		{
			const FString Label = Name + TEXT(" / ") + GloamRules::Spell(Spell).Name.ToString();
			Measure(Label, true);
			Measure(Label, false);
			Page.RawKey(EKeys::Gamepad_RightTrigger);
		}
		Page.Back();
	}
	for (const FString& Mistake : Errors) { AddError(Mistake); }
	TestEqual(TEXT("A card and each spell on keyboard and pad"), Views,
		GloamCount<EGloamHeroClass>() * (1 + 2 * GloamHeroPreview::Cards));
	return Errors.IsEmpty();
}
#endif
