#include "Ui/GloamPracticePage.h"

#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Ui/GloamPages4.h"
#include "World/GloamPractice.h"

namespace GloamPracticePageLocal
{
	struct FDoor { const TCHAR* Name; EGloamScreen To; };
	const FDoor Doors[] =
	{
		{ TEXT("Attributes"), EGloamScreen::Attributes }, { TEXT("Skills"), EGloamScreen::Spells }, { TEXT("Masteries"), EGloamScreen::Masteries },
		{ TEXT("Lenses"), EGloamScreen::Lenses }, { TEXT("The lens wheel"), EGloamScreen::LensGrinder }, { TEXT("Second calling"), EGloamScreen::Calling },
	};
	constexpr int32 DoorCount = UE_ARRAY_COUNT(Doors);
	const TCHAR* const Letters[] = { TEXT("A"), TEXT("B"), TEXT("C") };

	FString SkillName(int32 Skill)
	{
		return Skill == 0 ? FString(TEXT("Fire, friends and others")) : GloamRules::Spell(static_cast<EGloamSpell>(Skill)).Name.ToString();
	}
}

// ---------------------------------------------------------------- Presses

void FGloamPracticePage::Turn(int32 Row, int32 By)
{
	using namespace GloamPracticeCore;
	UGloamPractice* Practice = UGloamPractice::Get(Host);
	if (!Practice || !Practice->IsOn()) { Deny(); return; }
	switch (Row)
	{
	case BuildRow: Practice->SetBuild((Practice->Build() + By + Builds) % Builds); break;
	case StateRow: Practice->SetState(static_cast<EState>((static_cast<int32>(Practice->State()) + By + static_cast<int32>(EState::Count)) % static_cast<int32>(EState::Count))); break;
	case CrowdRow: Practice->TurnCrowd(By); break;
	case FloorRow: Practice->SetDummyFloor(Practice->DummyFloor() + By); break;
	case StrikeRow: Practice->SetStrikes(!Practice->Strikes()); break;
	case GrowRow:
		if (!Practice->MayGrow()) { Deny(TEXT("This hero is grown already.")); return; }
		Practice->Grow();
		Cue(EGloamCue::MasteryGained);
		Say(TEXT("Lent to you until you row home: all points of level 40"), GloamStyle::Amber);
		return;
	default:
		if (!Practice->TakeBack()) { Deny(TEXT("Nothing is spent yet.")); return; }
		Cue(EGloamCue::UiAccept);
		Say(TEXT("All points of this build are yours to spend again"), GloamStyle::Amber);
		return;
	}
	Cue(EGloamCue::UiAccept);
}

void FGloamPracticePage::Accept(int32 Id, bool bByPad)
{
	using namespace GloamPracticePageLocal;
	if (Id >= RowBase && Id < RowBase + RowCount) { Turn(Id - RowBase, 1); return; }
	if (Id >= DoorBase && Id < DoorBase + DoorCount)
	{
		if (UGloamUi* Screens = Ui()) { Cue(EGloamCue::UiAccept); Screens->OpenScreen(Doors[Id - DoorBase].To); }
	}
}

bool FGloamPracticePage::Steer(int32 Id, EGloamKey Direction)
{
	if (Direction != EGloamKey::Left && Direction != EGloamKey::Right) { return false; }
	const int32 Row = Id - RowBase;
	if (Row < 0 || Row >= GrowRow) { return false; }        // the others are pressed, not turned
	Turn(Row, Direction == EGloamKey::Right ? 1 : -1);
	return true;
}

void FGloamPracticePage::Press(EGloamKey Key)
{
	UGloamPractice* Practice = UGloamPractice::Get(Host);
	if (!Practice || !Practice->IsOn()) { return; }
	if (Key == EGloamKey::Mark) { Practice->Clear(); Cue(EGloamCue::PageRustle); }
	else if (Key == EGloamKey::Prev || Key == EGloamKey::Next)
	{
		if (FocusNow() == RowBase + FloorRow) { Practice->SetDummyFloor(Practice->DummyFloor() + (Key == EGloamKey::Next ? 10 : -10)); Cue(EGloamCue::UiAccept); }
		else { Turn(BuildRow, Key == EGloamKey::Next ? 1 : -1); }
	}
}

// ---------------------------------------------------------------- Drawing

const GloamPracticeCore::FRun& FGloamPracticePage::ShownRun(const UGloamPractice& Practice) const
{
	const int32 Row = FocusNow() - RunBase;
	const GloamPracticeCore::FMeter& Meter = Practice.Counts();
	return Row >= 0 && Row < Meter.NumKept() ? Meter.Kept(Row) : Meter.Run();
}

void FGloamPracticePage::DrawRow(FGloamGui& G, const UGloamPractice& Practice, int32 Row, const FSlateRect& R) const
{
	using namespace GloamStyle;
	using namespace GloamPracticePageLocal;
	const int32 Id = RowBase + Row;
	FString Label;
	FString Value;
	bool bTurns = true;
	switch (Row)
	{
	case BuildRow:
		Label = TEXT("Build");
		Value = Letters[Practice.Build()];
		for (int32 Which = 0; Which < GloamPracticeCore::Builds; ++Which) { if (!Practice.HasBuild(Which)) { Value += FString::Printf(TEXT("   (%s is free)"), Letters[Which]); break; } }
		break;
	case StateRow:  Label = TEXT("Dummies"); Value = FString(ANSI_TO_TCHAR(GloamPracticeCore::StateName(Practice.State()))); break;
	case CrowdRow:  Label = TEXT("Crowd"); Value = FString::FromInt(Practice.CrowdSize()); break;
	case FloorRow:  Label = TEXT("As hard as on floor"); Value = FString::FromInt(Practice.DummyFloor()); break;
	case StrikeRow: Label = TEXT("The Swinging Arm"); Value = Practice.Strikes() ? TEXT("strikes back") : TEXT("hangs still"); break;
	case GrowRow:   Label = TEXT("Try it grown, at level 40"); Value = Practice.MayGrow() ? FString() : FString(TEXT("done")); bTurns = false; break;
	default:        Label = TEXT("Take all points back"); bTurns = false; break;
	}
	G.Hot(Id, R);
	const bool bLit = G.Is(Id);
	G.Plate(R, bLit ? Lit : Raised, bLit ? Brass : BrassDim, 10.f, CutTL | CutBR, 1.5f);
	const float Middle = bTurns ? R.Left + (R.Right - R.Left) * 0.46f : R.Right - 124.f;
	G.Fit(FSlateRect(R.Left + 20.f, R.Top, Middle, R.Bottom), Label, 21.f, bLit ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	if (bTurns && bLit)
	{
		G.Text(Middle + 6.f, R.Top + 15.f, TEXT("<"), 24.f, Amber);
		G.Text(R.Right - 16.f, R.Top + 15.f, TEXT(">"), 24.f, Amber, EGloamAlign::Right);
	}
	G.Fit(FSlateRect(Middle + (bTurns ? 30.f : 8.f), R.Top, R.Right - 36.f, R.Bottom), Value, 21.f, Ink, bTurns ? EGloamAlign::Centre : EGloamAlign::Right);
	if (bLit) { G.FocusFrame(R); }
}

void FGloamPracticePage::DrawRuns(FGloamGui& G, const UGloamPractice& Practice, const FSlateRect& R) const
{
	using namespace GloamStyle;
	using namespace GloamPracticePageLocal;
	G.Plate(R, GloamStyle::Plate, BrassDim, 20.f, CutTL | CutBR);
	const GloamPracticeCore::FMeter& Meter = Practice.Counts();
	const float X = R.Left + 30.f;
	const float Room = R.Right - R.Left - 60.f;
	if (Meter.NumKept() == 0)
	{
		G.Para(X, R.Top + 30.f, Room, TEXT("Nothing has been counted yet. Close this and strike something: a run begins with your first blow and ends three seconds after the last."), 21.f, Ink);
		return;
	}

	// The runs, the newest first.
	const TCHAR* const Heads[] = { TEXT("Build"), TEXT("A second"), TEXT("Best 5 s"), TEXT("Seconds"), TEXT("Hits"), TEXT("Crits"), TEXT("Fell"), TEXT("Opened"), TEXT("Taken") };
	constexpr int32 Columns = UE_ARRAY_COUNT(Heads);
	const float Wide = Room / Columns;
	for (int32 Column = 0; Column < Columns; ++Column) { G.Fit(FSlateRect(X + Column * Wide, R.Top + 18.f, X + (Column + 1) * Wide - 6.f, R.Top + 50.f), Heads[Column], 17.f, InkDim, EGloamAlign::Centre); }
	float Y = R.Top + 54.f;
	const GloamPracticeCore::FRun& Shown = ShownRun(Practice);
	for (int32 Back = 0; Back < Meter.NumKept(); ++Back)
	{
		const GloamPracticeCore::FRun& Run = Meter.Kept(Back);
		const FSlateRect Row(X, Y, X + Room, Y + 46.f);
		G.Hot(RunBase + Back, Row);
		const bool bLit = G.Is(RunBase + Back);
		if (bLit || Run.Number == Shown.Number) { G.Plate(Row, Lit, bLit ? Brass : BrassDim, 8.f, CutTL | CutBR, 1.5f); }
		const FString Cells[] =
		{
			Letters[Run.Build], Short(Run.PerSecond()), Short(Run.BestPerSecond()), FString::Printf(TEXT("%.0f"), Run.Seconds()), FString::FromInt(Run.Hits),
			Percent(Run.CritShare()), FString::FromInt(Run.Falls), FString::FromInt(Run.Openings), Short(Run.Taken)
		};
		static_assert(UE_ARRAY_COUNT(Cells) == UE_ARRAY_COUNT(Heads));
		for (int32 Column = 0; Column < Columns; ++Column)
		{
			G.Fit(FSlateRect(X + Column * Wide, Y, X + (Column + 1) * Wide - 6.f, Y + 46.f), Cells[Column], Column == 1 ? 24.f : 20.f, Column <= 1 ? Amber : Ink, EGloamAlign::Centre,
				Column <= 1 ? EGloamFace::Bold : EGloamFace::Body);
		}
		if (bLit) { G.FocusFrame(Row, 8.f); }
		Y += 50.f;
	}

	// What each skill did in the chosen one.
	Y = R.Top + 54.f + GloamPracticeCore::KeptRuns * 50.f + 20.f;
	G.Rule(X + 5.f, Y, Room);
	Y += 18.f;
	int Top[6];
	const int32 Found = Shown.Top(Top, UE_ARRAY_COUNT(Top));
	const float Most = Found > 0 ? FMath::Max(Shown.ShareOf(Top[0]), 0.01f) : 1.f;
	for (int32 Index = 0; Index < Found; ++Index)
	{
		const float Share = Shown.ShareOf(Top[Index]);
		G.Fit(Box(X, Y, Room * 0.40f, 34.f), SkillName(Top[Index]), 20.f, Ink);
		const float Start = X + Room * 0.42f;
		G.Rect(Box(Start, Y + 10.f, Room * 0.42f, 14.f), BrassDim);
		G.Rect(Box(Start, Y + 10.f, Room * 0.42f * Share / Most, 14.f), Amber);
		G.Fit(FSlateRect(X + Room * 0.86f, Y, X + Room, Y + 34.f), Percent(Share), 20.f, Ink, EGloamAlign::Right, EGloamFace::Bold);
		Y += 38.f;
	}

	// The builds against each other.
	int Better = 0;
	int Other = 0;
	float More = 0.f;
	const bool bTwo = Meter.Compare(Better, Other, More);
	const FString Verdict = bTwo ? FString::Printf(TEXT("Build %s does %s more damage a second than build %s, each in its best run."), Letters[Better], *Percent(More), Letters[Other])
		: FString(TEXT("Give build A and build B a run of five seconds each, and this line compares them."));
	G.Rule(X + 5.f, R.Bottom - 92.f, Room);
	G.Para(X, R.Bottom - 74.f, Room, Verdict, 20.f, bTwo ? Teal : InkDim, 2);
	if (Shown.Deaths > 0) { G.Fit(FSlateRect(X, R.Bottom - 124.f, X + Room, R.Bottom - 96.f), Shown.Deaths == 1 ? FString(TEXT("Once you would have fallen.")) : FString::Printf(TEXT("%d times you would have fallen."), Shown.Deaths), 18.f, Coral); }
}

void FGloamPracticePage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamPracticePageLocal;
	G.Cover(WithAlpha(Night, 0.80f), WithAlpha(Night, 0.92f));
	G.Heading(48.f, 34.f, TEXT("The Practice Raft"));
	G.Text(1872.f, 48.f, TEXT("Nothing is won or lost here. When you row home, all is as it was."), 20.f, InkDim, EGloamAlign::Right);
	const UGloamPractice* Practice = UGloamPractice::Get(Host);
	if (!Practice || !Practice->IsOn())
	{
		G.Para(48.f, 140.f, 900.f, TEXT("The raft is only there while you are on it. A boat leaves from the harbor."), 21.f, Ink);
		G.Prompts({ { EGloamKey::Back, TEXT("Back") } });
		return;
	}
	for (int32 Row = 0; Row < RowCount; ++Row) { DrawRow(G, *Practice, Row, Box(48.f, 118.f + Row * 68.f, 620.f, 58.f)); }
	G.Fit(Box(48.f, 608.f, 620.f, 34.f), TEXT("Change the build you wear"), 19.f, InkDim);
	for (int32 Door = 0; Door < DoorCount; ++Door)
	{
		G.Button(DoorBase + Door, Box(48.f + (Door % 2) * 315.f, 648.f + (Door / 2) * 78.f, 305.f, 66.f), Doors[Door].Name);
	}
	G.Para(48.f, 896.f, 620.f, TEXT("A build is all of it: points, paths, gear on the body, lenses. Turn to a free letter to go on from a copy. Filings are lent as well."), 18.f, InkDim, 3);
	DrawRuns(G, *Practice, FSlateRect(708.f, 110.f, 1872.f, 992.f));
	TArray<FGloamPrompt> List;
	const int32 Row = G.Focus - RowBase;
	if (Row >= 0 && Row < RowCount) { List.Add({ EGloamKey::Accept, Row < GrowRow ? TEXT("Turn") : TEXT("Do it"), 0.f, false }); }
	else if (G.Focus >= DoorBase && G.Focus < DoorBase + DoorCount) { List.Add({ EGloamKey::Accept, TEXT("Open"), 0.f, false }); }
	List.Add({ EGloamKey::Next, Row == FloorRow ? TEXT("Ten floors") : TEXT("Next build") });
	List.Add({ EGloamKey::Mark, TEXT("Wipe the board"), 0.4f });
	List.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(List);
}

TSharedPtr<FGloamPage> MakeGloamPracticePage() { return MakeShared<FGloamPracticePage>(); }
