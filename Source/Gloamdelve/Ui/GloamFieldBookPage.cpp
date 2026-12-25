#include "Ui/GloamFieldBookPage.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamHarbour.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "World/GloamBookWatch.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamFieldBookPageLocal
{
	constexpr int32 Across = 6;
	constexpr float CellSide = 126.f;
	constexpr float CellStep = 138.f;
	constexpr float RowStep = 160.f;                    // the name stands below the picture
	constexpr float GridTop = 176.f;
	constexpr float GridHigh = 800.f;

	const TCHAR* const LeafNames[] = { TEXT("Foes"), TEXT("Regions"), TEXT("Places"), TEXT("Animals"), TEXT("Goals") };

	// Where the book lay open last. Kept over the whole session, as everybody does with a book.
	int32 LastLeaf = 0;
	int32 LastShown[5] = {};
}

// ---------------------------------------------------------------- Drawings

void GloamBookArt::Sign(FGloamGui& G, const TArray<GloamFieldBook::FStroke>& Strokes, const FVector2f& Middle, float Half, const FLinearColor& Colour, float Thickness)
{
	const float By = Half / 10.f;                       // drawn from -10 to 10
	for (const GloamFieldBook::FStroke& One : Strokes)
	{
		if (One.Points.Num() == 1)
		{
			const FVector2f At = Middle + One.Points[0] * By;
			if (One.bDot) { G.Disc(At, FMath::Max(1.5f, One.Radius * By), Colour); }
			else { G.Arc(At, One.Radius * By, 0.f, 360.f, Colour, Thickness); }
			continue;
		}
		for (int32 Index = 0; Index + 1 < One.Points.Num(); ++Index) { G.Line(Middle + One.Points[Index] * By, Middle + One.Points[Index + 1] * By, Colour, Thickness); }
	}
}

void GloamBookArt::NameFrame(FGloamGui& G, const FSlateRect& R, int32 Which, float A)
{
	using namespace GloamStyle;
	if (Which < 1 || Which > GloamFieldBook::FrameCount) { return; }
	const FLinearColor Colour = WithAlpha(GloamFieldBook::RewardColour(GloamFieldBook::EReward::Frame, Which), A);
	const FLinearColor Dim = WithAlpha(Colour, A * 0.45f);
	const float MiddleY = (R.Top + R.Bottom) * 0.5f;
	const float High = R.Bottom - R.Top;
	// Two rules in every one of them, so that a name is never hidden; the ends tell them apart.
	G.Line(FVector2f(R.Left + 10.f, R.Top), FVector2f(R.Right - 10.f, R.Top), Colour, 2.f);
	G.Line(FVector2f(R.Left + 10.f, R.Bottom), FVector2f(R.Right - 10.f, R.Bottom), Colour, 2.f);
	for (const float Side : { -1.f, 1.f })
	{
		const float X = Side < 0.f ? R.Left : R.Right;
		const auto At = [X, Side, MiddleY](float Out, float Down) { return FVector2f(X + Side * Out, MiddleY + Down); };
		const float H = High * 0.5f;
		switch (Which)
		{
		case 1:         // a point
			G.Path({ At(-10.f, -H), At(8.f, 0.f), At(-10.f, H) }, Colour, 2.f);
			break;
		case 2:         // four roads
			for (int32 Road = 0; Road < 4; ++Road) { G.Line(At(-10.f, -H + High * Road / 3.f), At(12.f, (Road - 1.5f) * 3.f), Colour, 1.5f); }
			break;
		case 3:         // steps going down
			G.Path({ At(-10.f, -H), At(0.f, -H), At(0.f, -H * 0.3f), At(7.f, -H * 0.3f), At(7.f, H * 0.4f), At(14.f, H * 0.4f), At(14.f, H), At(-10.f, H) }, Colour, 2.f);
			break;
		case 4:         // a drop
			G.Line(At(-10.f, -H), At(-10.f, H), Colour, 2.f);
			G.Path({ At(8.f, -7.f), At(12.f, 1.f), At(8.f, 6.f), At(4.f, 1.f), At(8.f, -7.f) }, Colour, 2.f);
			break;
		case 5:         // a wall
			G.Line(At(-10.f, -H), At(-10.f, H), Dim, 2.f);
			G.Line(At(3.f, -H), At(3.f, H), Colour, 5.f);
			break;
		case 6:         // a shield
			G.Path({ At(-10.f, -H), At(8.f, -H), At(8.f, H * 0.2f), At(-1.f, H), At(-10.f, H) }, Colour, 2.f);
			break;
		case 7:         // an arrow, from far away
			G.Line(At(-10.f, 0.f), At(22.f, 0.f), Colour, 2.f);
			G.Line(At(22.f, 0.f), At(14.f, -6.f), Colour, 2.f);
			G.Line(At(22.f, 0.f), At(14.f, 6.f), Colour, 2.f);
			break;
		case 8:         // two knives
			G.Line(At(-10.f, -H), At(16.f, H), Colour, 2.f);
			G.Line(At(-10.f, H), At(16.f, -H), Colour, 2.f);
			break;
		default:        // a cog
			G.Arc(At(4.f, 0.f), H * 0.55f, 0.f, 360.f, Colour, 2.f);
			for (int32 Tooth = 0; Tooth < 8; ++Tooth) { G.Line(Around(At(4.f, 0.f), H * 0.55f, 45.f * Tooth), Around(At(4.f, 0.f), H * 0.85f, 45.f * Tooth), Colour, 3.f); }
			break;
		}
	}
}

void GloamBookArt::NameFrameOf(FGloamGui& G, const FSlateRect& R, const UGloamHero& Who)
{
	NameFrame(G, R, GloamFieldBook::Worn(Who.Data(), GloamFieldBook::EReward::Frame));
}

// ---------------------------------------------------------------- What it shows

void UGloamFieldBookPage::TurnTo(int32 InLeaf, FName Entry)
{
	using namespace GloamFieldBookPageLocal;
	LastLeaf = FMath::Clamp(InLeaf, 0, LeafCount - 1);
	LastShown[LastLeaf] = 0;
	if (Entry.IsNone()) { return; }
	if (LastLeaf == GoalLeaf) { LastShown[LastLeaf] = FMath::Max(0, GloamFieldBook::Goals().IndexOfByPredicate([Entry](const GloamFieldBook::FGoal& One) { return One.Id == Entry; })); return; }
	const TArray<const GloamFieldBook::FEntry*> Row = GloamFieldBook::Of(static_cast<GloamFieldBook::EPage>(LastLeaf));
	LastShown[LastLeaf] = FMath::Max(0, Row.IndexOfByPredicate([Entry](const GloamFieldBook::FEntry* One) { return One->Id == Entry; }));
}

void UGloamFieldBookPage::Opened()
{
	// What was seen a moment ago is in the book already when it opens.
	if (Host) { GloamBook::Flush(Host); }
	Leaf = FMath::Clamp(GloamFieldBookPageLocal::LastLeaf, 0, LeafCount - 1);
	Fill();
}

void UGloamFieldBookPage::Fill()
{
	Cells.Reset();
	if (Leaf == GoalLeaf)
	{
		for (const GloamFieldBook::FGoal& One : GloamFieldBook::Goals()) { Cells.Add({ One.Id, {} }); }
	}
	else
	{
		for (const GloamFieldBook::FEntry* One : GloamFieldBook::Of(static_cast<GloamFieldBook::EPage>(Leaf))) { Cells.Add({ One->Id, GloamFieldBook::ReadSign(One->Sign) }); }
	}
	List = FGloamScroll();
	Shown = Cells.Num() > 0 ? FMath::Clamp(GloamFieldBookPageLocal::LastShown[Leaf], 0, Cells.Num() - 1) : 0;
}

int32 UGloamFieldBookPage::FirstFocus() const { return CellBase + Shown; }

void UGloamFieldBookPage::Focused(int32 Id, bool bByPad)
{
	using namespace GloamFieldBookPageLocal;
	if (!Cells.IsValidIndex(Id - CellBase)) { return; }
	Shown = Id - CellBase;
	LastLeaf = Leaf;
	LastShown[Leaf] = Shown;
	if (bByPad)
	{
		const float Top = (Shown / Across) * RowStep;
		List.Show(Top, Top + RowStep, GridHigh);
	}
}

void UGloamFieldBookPage::Turn(int32 By)
{
	Leaf = ((Leaf + By) % LeafCount + LeafCount) % LeafCount;
	GloamFieldBookPageLocal::LastLeaf = Leaf;
	Fill();
	Cue(EGloamCue::PageRustle);
	if (Host) { Host->Turned(CellBase + Shown); }
}

// The next thing that is begun and not finished, after the one shown now.
void UGloamFieldBookPage::NextOpen()
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	if (!Harbour || !Who) { return; }
	for (int32 Ahead = 1; Ahead <= Cells.Num(); ++Ahead)
	{
		const int32 Index = (Shown + Ahead) % Cells.Num();
		const FName Id = Cells[Index].Id;
		bool bOpen = false;
		if (Leaf == GoalLeaf)
		{
			const GloamFieldBook::FGoal* Goal = GloamFieldBook::FindGoal(Id);
			bOpen = Goal && GloamFieldBook::IsFor(*Goal, Who->Data().HeroClass) && !GloamFieldBook::IsDone(Who->Data(), Id);
		}
		else
		{
			const int32 At = GloamFieldBook::StepOf(Harbour->Data(), Id);
			bOpen = At > 0 && At < GloamFieldBook::Full;
		}
		if (bOpen && Index != Shown) { Cue(EGloamCue::UiMove); if (Host) { Host->Turned(CellBase + Index); } return; }      // it may lie where nothing is drawn yet
	}
	Deny(TEXT("Nothing else is begun and unfinished here."));
}

void UGloamFieldBookPage::Press(EGloamKey Key)
{
	if (Key == EGloamKey::Prev) { Turn(-1); }
	else if (Key == EGloamKey::Next) { Turn(1); }
	else if (Key == EGloamKey::Act) { NextOpen(); }
}

void UGloamFieldBookPage::Accept(int32 Id, bool bByPad)
{
	if (Id >= GloamHotId::TabBase && Id < GloamHotId::TabBase + LeafCount)
	{
		if (Id - GloamHotId::TabBase != Leaf) { Turn(Id - GloamHotId::TabBase - Leaf); }
		return;
	}
	if (!Cells.IsValidIndex(Id - CellBase)) { return; }
	Focused(Id, bByPad);
	UGloamHero* Who = Hero();
	const GloamFieldBook::FGoal* Goal = Leaf == GoalLeaf ? GloamFieldBook::FindGoal(Cells[Shown].Id) : nullptr;
	if (!Goal || !Who) { return; }
	if (Game() && Game()->IsLent()) { Deny(TEXT("This hero is lent. It gives nothing away and gets nothing new to wear.")); return; }
	if (!GloamFieldBook::IsFor(*Goal, Who->Data().HeroClass)) { Deny(TEXT("This goal is for another calling.")); return; }
	if (!GloamFieldBook::IsDone(Who->Data(), Goal->Id)) { Deny(TEXT("Not reached yet.")); return; }
	if (Goal->Reward == GloamFieldBook::EReward::Lamp) { Say(TEXT("It burns at the harbor, all by itself."), GloamStyle::Amber); return; }
	const bool bOff = GloamFieldBook::Worn(Who->Data(), Goal->Reward) == Goal->Which;
	const GloamFieldBook::EReward Kind = Goal->Reward;
	const int32 Which = bOff ? 0 : Goal->Which;
	if (!Who->Change([Kind, Which](FGloamHeroSave& Data) { return GloamFieldBook::Wear(Data, Kind, Which); })) { Deny(); return; }
	Cue(EGloamCue::UiEquip);
	if (UGloamBookWatch* Watch = UGloamBookWatch::Get(Host)) { Watch->Dye(); }
}

// ---------------------------------------------------------------- Drawing

FSlateRect UGloamFieldBookPage::CellBox(int32 Index) const
{
	using namespace GloamFieldBookPageLocal;
	return GloamStyle::Box(56.f + (Index % Across) * CellStep, GridTop + (Index / Across) * RowStep - List.Now, CellSide, CellSide);
}

void UGloamFieldBookPage::DrawLeaves(FGloamGui& G)
{
	using namespace GloamStyle;
	float X = 48.f;
	X += G.Badge(X, 62.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f;
	for (int32 Index = 0; Index < LeafCount; ++Index)
	{
		const int32 Id = GloamHotId::TabBase + Index;
		const FSlateRect R = Box(X, 34.f, 164.f, 56.f);
		const bool bHere = Index == Leaf;
		const bool bOver = G.Hovered == Id && !G.bPad;
		G.Hot(Id, R, 0.f, true);
		G.Plate(R, bHere ? Lit : bOver ? Raised : GloamStyle::Plate, bHere ? Brass : BrassDim, 14.f, CutTL | CutTR);
		if (bHere) { G.Rect(FSlateRect(R.Left + 2.f, R.Bottom - 4.f, R.Right - 2.f, R.Bottom), Amber); }
		G.Fit(Grow(R, -8.f), GloamFieldBookPageLocal::LeafNames[Index], 20.f, bHere ? Amber : bOver ? Ink : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		X += 172.f;
	}
	G.Badge(X + 4.f, 62.f, GloamNav::Label(EGloamKey::Next, G.bPad));
	G.Fit(FSlateRect(1240.f, 42.f, 1872.f, 82.f), TEXT("The Field Book"), 28.f, Brass, EGloamAlign::Right, EGloamFace::Bold);
	G.Rect(FSlateRect(48.f, 90.f, 1872.f, 92.f), BrassDim);
}

void UGloamFieldBookPage::DrawReward(FGloamGui& G, const FSlateRect& R, GloamFieldBook::EReward Kind, int32 Which, float A) const
{
	using namespace GloamStyle;
	const FLinearColor Colour = GloamFieldBook::RewardColour(Kind, Which);
	const FVector2f Mid = MidOf(R);
	const float Half = FMath::Min(R.Right - R.Left, R.Bottom - R.Top) * 0.5f;
	switch (Kind)
	{
	case GloamFieldBook::EReward::Dye:
		// A splash of it, still wet.
		G.Disc(Mid, Half * 0.62f, WithAlpha(Colour, A));
		G.Disc(Mid + FVector2f(Half * 0.60f, Half * 0.34f), Half * 0.20f, WithAlpha(Colour, A));
		G.Disc(Mid + FVector2f(-Half * 0.52f, Half * 0.56f), Half * 0.15f, WithAlpha(Colour, A));
		G.Disc(Mid + FVector2f(-Half * 0.20f, -Half * 0.22f), Half * 0.12f, FLinearColor(1.f, 1.f, 1.f, 0.35f * A));
		break;
	case GloamFieldBook::EReward::Lamp:
		G.Lantern(Mid, Half * 1.8f, WithAlpha(Colour, A), A);
		break;
	default:
		GloamBookArt::NameFrame(G, FSlateRect(R.Left + 22.f, Mid.Y - 20.f, R.Right - 22.f, Mid.Y + 20.f), Which, A);
		break;
	}
}

void UGloamFieldBookPage::DrawGrid(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamFieldBookPageLocal;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const UGloamHero* Who = Hero();
	int32 Done = 0;
	for (const FCell& Cell : Cells)
	{
		Done += Leaf == GoalLeaf ? (Who && GloamFieldBook::IsDone(Who->Data(), Cell.Id) ? 1 : 0) : (Harbour && GloamFieldBook::IsFull(Harbour->Data(), Cell.Id) ? 1 : 0);
	}
	int32 Mine = Cells.Num();
	if (Leaf == GoalLeaf && Who)
	{
		Mine = 0;
		for (const GloamFieldBook::FGoal& One : GloamFieldBook::Goals()) { Mine += GloamFieldBook::IsFor(One, Who->Data().HeroClass) ? 1 : 0; }
	}
	G.Fit(Box(56.f, 112.f, 816.f, 40.f), FString::Printf(TEXT("%d of %d %s"), Done, Mine, Leaf == GoalLeaf ? TEXT("goals reached") : TEXT("pages full")), 20.f, InkDim);

	const FSlateRect View(40.f, GridTop - 10.f, 896.f, GridTop + GridHigh);
	G.BeginScroll(View);
	for (int32 Index = 0; Index < Cells.Num(); ++Index)
	{
		const FCell& Cell = Cells[Index];
		const FSlateRect R = CellBox(Index);
		if (R.Bottom < View.Top - 2.f * RowStep || R.Top > View.Bottom + 2.f * RowStep) { continue; }      // a few beyond the edge stay, for the pad
		const int32 Id = CellBase + Index;
		G.Hot(Id, R);
		const bool bLit = G.Is(Id);
		FString Label;
		if (Leaf == GoalLeaf)
		{
			const GloamFieldBook::FGoal* Goal = GloamFieldBook::FindGoal(Cell.Id);
			if (!Goal || !Who) { continue; }
			const bool bMine = GloamFieldBook::IsFor(*Goal, Who->Data().HeroClass);
			const bool bDone = bMine && GloamFieldBook::IsDone(Who->Data(), Goal->Id);
			const bool bWorn = bDone && GloamFieldBook::Worn(Who->Data(), Goal->Reward) == Goal->Which;
			G.Plate(R, bLit ? Lit : bDone ? Raised : GloamStyle::Plate, bWorn ? Amber : bDone ? Brass : BrassDim, 12.f, CutTL | CutBR);
			const FName Icon(*FString::Printf(TEXT("T_Icon_Goal_%s"), *Goal->Id.ToString()));
			const float A = bDone ? 1.f : bMine ? 0.55f : 0.16f;
			if (G.HasPicture(Icon)) { G.Picture(Icon, FString(), Grow(R, -16.f), bDone ? FLinearColor::White : InkDim, A); }
			else { DrawReward(G, Grow(R, -22.f), Goal->Reward, Goal->Which, A); }
			if (bMine && !bDone && Goal->Need > 1)
			{
				const float Share = FMath::Clamp(static_cast<float>(GloamFieldBook::Have(Who->Data(), Goal->Id)) / Goal->Need, 0.f, 1.f);
				const FSlateRect Bar(R.Left + 14.f, R.Bottom - 14.f, R.Right - 14.f, R.Bottom - 8.f);
				G.Rect(Bar, Night);
				G.Rect(FSlateRect(Bar.Left, Bar.Top, FMath::Lerp(Bar.Left, Bar.Right, Share), Bar.Bottom), Amber);
			}
			if (!bMine) { G.ClassPicture(Goal->Class, Box(R.Right - 40.f, R.Top + 8.f, 32.f, 32.f), 0.5f); }
			Label = Goal->Name.ToString();
		}
		else
		{
			const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(Cell.Id);
			if (!Entry) { continue; }
			const int32 At = Harbour ? GloamFieldBook::StepOf(Harbour->Data(), Cell.Id) : 0;
			G.Plate(R, bLit ? Lit : At > 0 ? Raised : GloamStyle::Plate, At >= GloamFieldBook::Full ? Amber : At > 0 ? Brass : BrassDim, 12.f, CutTL | CutBR);
			const FLinearColor Pen = At >= GloamFieldBook::Full ? Amber : At > 0 ? Ink : WithAlpha(InkDim, 0.45f);
			GloamBookArt::Sign(G, Cell.Sign, MidOf(R) - FVector2f(0.f, 6.f), CellSide * 0.36f, Pen, At > 0 ? 2.5f : 1.5f);
			for (int32 Dot = 0; Dot < GloamFieldBook::Full; ++Dot)
			{
				const FVector2f Pip(MidOf(R).X + (Dot - 1) * 16.f, R.Bottom - 11.f);
				G.Disc(Pip, 4.f, Dot < At ? Amber : Night);
			}
			Label = At > 0 ? Entry->Name.ToString() : FString(TEXT("?"));
		}
		G.Fit(FSlateRect(R.Left - 4.f, R.Bottom + 1.f, R.Right + 4.f, R.Bottom + 33.f), Label, 15.f, bLit ? Amber : InkDim, EGloamAlign::Centre);
		if (bLit) { G.FocusFrame(R, 14.f); }
	}
	G.EndScroll(View, List, FMath::DivideAndRoundUp(Cells.Num(), Across) * RowStep + 10.f);
}

void UGloamFieldBookPage::DrawPage(FGloamGui& G, const FSlateRect& R, const FCell& Cell)
{
	using namespace GloamStyle;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(Host);
	const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(Cell.Id);
	if (!Harbour || !Entry) { return; }
	const FGloamFieldPage* Found = Harbour->Data().Pages.Find(Cell.Id);
	const FGloamFieldPage Page = Found ? *Found : FGloamFieldPage();
	const int32 At = GloamFieldBook::StepOf(Harbour->Data(), Cell.Id);
	const float X = R.Left + 36.f;
	const float Room = R.Right - R.Left - 72.f;

	const FSlateRect Art = Box(X, R.Top + 34.f, 236.f, 236.f);
	G.Plate(Art, Night, At > 0 ? Brass : BrassDim, 18.f, CutTL | CutBR);
	GloamBookArt::Sign(G, Cell.Sign, MidOf(Art), 88.f, At >= GloamFieldBook::Full ? Amber : At > 0 ? Ink : WithAlpha(InkDim, 0.5f), 3.5f);

	const float Side = X + 268.f;
	G.Fit(FSlateRect(Side, R.Top + 34.f, X + Room, R.Top + 86.f), At > 0 ? Entry->Name.ToString() : FString(TEXT("An empty page")), 34.f, At > 0 ? Amber : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	const TCHAR* const Kind = Leaf == 0 ? (Entry->bBoss ? TEXT("A boss") : TEXT("A foe")) : Leaf == 1 ? TEXT("A region") : Leaf == 2 ? TEXT("A place that works") : TEXT("An animal of the harbor");
	G.Fit(FSlateRect(Side, R.Top + 88.f, X + Room, R.Top + 118.f), Kind, 19.f, InkDim);
	for (int32 Dot = 0; Dot < GloamFieldBook::Full; ++Dot)
	{
		const FVector2f Pip(Side + 12.f + Dot * 34.f, R.Top + 144.f);
		G.Disc(Pip, 10.f, Dot < At ? Amber : Night);
		G.Arc(Pip, 11.f, 0.f, 360.f, Dot < At ? Brass : BrassDim, 2.f);
	}
	const FString Next = GloamFieldBook::NextStep(*Entry, Page).ToString();
	G.ParaIn(FSlateRect(Side, R.Top + 172.f, X + Room, R.Top + 270.f), Next.IsEmpty() ? FString(TEXT("The page is full.")) : FString(TEXT("Next: ")) + Next, 20.f, Next.IsEmpty() ? Teal : Ink);

	G.Rule(X + 5.f, R.Top + 296.f, Room);
	struct FPart { const TCHAR* Head; FString Body; };
	const FPart Parts[] = {
		{ TEXT("Seen"), Entry->First.ToString() },
		{ TEXT("Learned"), Entry->Next.ToString() },
		{ TEXT("Said"), Entry->Voice.ToString() } };
	float Y = R.Top + 318.f;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Parts); ++Index)
	{
		const bool bOpen = Index < At;
		const FString Head = Index == 2 && bOpen ? GloamRules::FolkName(Entry->Speaker).ToString() + TEXT(" says") : FString(Parts[Index].Head);
		G.Fit(Box(X, Y, Room, 32.f), Head, 20.f, bOpen ? Brass : BrassDim, EGloamAlign::Left, EGloamFace::Bold);
		if (bOpen) { G.ParaIn(FSlateRect(X, Y + 36.f, X + Room, Y + 136.f), Parts[Index].Body, 21.f, Ink); }
		else { G.Line(FVector2f(X, Y + 60.f), FVector2f(X + Room * 0.86f, Y + 60.f), BrassDim, 1.5f); G.Line(FVector2f(X, Y + 90.f), FVector2f(X + Room * 0.62f, Y + 90.f), BrassDim, 1.5f); }
		Y += 150.f;
	}
	const FSlateRect Gift(X - 8.f, R.Bottom - 92.f, X + Room + 8.f, R.Bottom - 26.f);
	const bool bFull = At >= GloamFieldBook::Full;
	G.Plate(Gift, bFull ? Lit : Night, bFull ? Teal : BrassDim, 12.f, CutTL | CutBR);
	const FString Gives = GloamFieldBook::Gift(*Entry, GloamHarbour::PlacePages(Harbour->Data())).ToString();
	G.ParaIn(FSlateRect(Gift.Left + 14.f, Gift.Top + 6.f, Gift.Right - 14.f, Gift.Bottom - 6.f), (bFull ? TEXT("Full page: ") : TEXT("A full page gives: ")) + Gives, 20.f, bFull ? Teal : InkDim, EGloamFace::Body, 13.f);
}

void UGloamFieldBookPage::DrawGoal(FGloamGui& G, const FSlateRect& R, const GloamFieldBook::FGoal& Goal)
{
	using namespace GloamStyle;
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	const FGloamHeroSave& Life = Who->Data();
	const bool bMine = GloamFieldBook::IsFor(Goal, Life.HeroClass);
	const bool bDone = bMine && GloamFieldBook::IsDone(Life, Goal.Id);
	const float X = R.Left + 36.f;
	const float Room = R.Right - R.Left - 72.f;
	G.Fit(FSlateRect(X, R.Top + 34.f, X + Room, R.Top + 86.f), Goal.Name.ToString(), 34.f, bDone ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(X, R.Top + 88.f, X + Room, R.Top + 118.f), Goal.Class == EGloamHeroClass::Count ? FString(TEXT("For everybody")) : TEXT("For the ") + GloamClassText::Word(Goal.Class), 19.f, bMine ? InkDim : Worse);
	G.ParaIn(FSlateRect(X, R.Top + 136.f, X + Room, R.Top + 246.f), Goal.How.ToString(), 22.f, Ink);

	const int32 Have = bMine ? FMath::Min(GloamFieldBook::Have(Life, Goal.Id), Goal.Need) : 0;
	const FSlateRect Bar(X, R.Top + 272.f, X + Room, R.Top + 290.f);
	G.Plate(Bar, Night, BrassDim, 6.f);
	if (Have > 0) { G.Plate(FSlateRect(Bar.Left, Bar.Top, FMath::Lerp(Bar.Left + 12.f, Bar.Right, FMath::Clamp(static_cast<float>(Have) / FMath::Max(1, Goal.Need), 0.f, 1.f)), Bar.Bottom), bDone ? Teal : Amber, Brass, 6.f); }
	G.Fit(FSlateRect(X, R.Top + 298.f, X + Room, R.Top + 328.f), bDone ? FString(TEXT("Reached")) : !bMine ? FString(TEXT("Begin with a hero of that calling")) : FString::Printf(TEXT("%d of %d"), Have, Goal.Need), 19.f, bDone ? Teal : InkDim);

	G.Rule(X + 5.f, R.Top + 350.f, Room);
	G.Fit(Box(X, R.Top + 372.f, Room, 34.f), GloamFieldBook::RewardKind(Goal.Reward).ToString(), 21.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(X, R.Top + 408.f, Room, 44.f), GloamFieldBook::RewardName(Goal.Reward, Goal.Which).ToString(), 28.f, bDone ? Amber : Ink, EGloamAlign::Left, EGloamFace::Bold);
	const FSlateRect Look = Box(X, R.Top + 468.f, Room, 220.f);
	G.Plate(Look, Night, bDone ? Brass : BrassDim, 18.f, CutTL | CutBR);
	if (Goal.Reward == GloamFieldBook::EReward::Frame)
	{
		// Tried on at once, round the name it would stand beside.
		const FVector2f Mid = MidOf(Look);
		GloamBookArt::NameFrame(G, FSlateRect(Mid.X - 220.f, Mid.Y - 26.f, Mid.X + 220.f, Mid.Y + 26.f), Goal.Which, bDone ? 1.f : 0.6f);
		G.Fit(FSlateRect(Mid.X - 200.f, Mid.Y - 22.f, Mid.X + 200.f, Mid.Y + 22.f), Life.HeroName, 26.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
	}
	else { DrawReward(G, Grow(Look, -20.f), Goal.Reward, Goal.Which, bDone ? 1.f : 0.55f); }
	const FString Use = Goal.Reward == GloamFieldBook::EReward::Dye ? TEXT("Colors the cloth your hero wears. Whatever you put on, it stays.")
		: Goal.Reward == GloamFieldBook::EReward::Lamp ? TEXT("Stands on the deck of the harbor and burns there from your next visit on.")
		: TEXT("Stands round your name on every page that shows it.");
	G.ParaIn(FSlateRect(X, R.Top + 704.f, X + Room, R.Top + 764.f), Use, 19.f, InkDim);
	if (bDone && Goal.Reward != GloamFieldBook::EReward::Lamp)
	{
		const bool bWorn = GloamFieldBook::Worn(Life, Goal.Reward) == Goal.Which;
		G.Fit(FSlateRect(X, R.Bottom - 74.f, X + Room, R.Bottom - 34.f), bWorn ? TEXT("You wear it.") : TEXT("Yours. Press to wear it."), 21.f, bWorn ? Teal : Amber, EGloamAlign::Left, EGloamFace::Bold);
	}
}

void UGloamFieldBookPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	GloamHeroParts::Dark(G);
	DrawLeaves(G);
	DrawGrid(G);
	const FSlateRect R(924.f, 116.f, 1872.f, 986.f);
	G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
	bool bWearable = false;
	bool bWorn = false;
	if (Cells.IsValidIndex(Shown))
	{
		if (Leaf == GoalLeaf)
		{
			const GloamFieldBook::FGoal* Goal = GloamFieldBook::FindGoal(Cells[Shown].Id);
			const UGloamHero* Who = Hero();
			if (Goal) { DrawGoal(G, R, *Goal); }
			bWearable = Goal && Who && Goal->Reward != GloamFieldBook::EReward::Lamp && GloamFieldBook::IsFor(*Goal, Who->Data().HeroClass) && GloamFieldBook::IsDone(Who->Data(), Goal->Id);
			bWorn = bWearable && GloamFieldBook::Worn(Who->Data(), Goal->Reward) == Goal->Which;
		}
		else { DrawPage(G, R, Cells[Shown]); }
	}
	TArray<FGloamPrompt> Row;
	if (bWearable) { Row.Add({ EGloamKey::Accept, bWorn ? TEXT("Take it off") : TEXT("Wear it"), 0.f, false }); }
	Row.Add({ EGloamKey::Prev, TEXT("Leaf back") });
	Row.Add({ EGloamKey::Next, TEXT("Leaf on") });
	Row.Add({ EGloamKey::Act, TEXT("Next one begun") });
	Row.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(Row);
}

// ---------------------------------------------------------------- Console

namespace GloamFieldBookPageLocal
{
	void OpenAt(UWorld* World, int32 Leaf, FName Entry)
	{
		UGloamFieldBookPage::TurnTo(Leaf, Entry);
		UGloamUi* Screens = UGloamUi::Get(World);
		if (!Screens || !UGloamGameInstance::HeroOf(World)) { UE_LOG(LogGloam, Display, TEXT("There is no hero to read it")); return; }
		if (Screens->GetScreen() != EGloamScreen::None) { Screens->OpenScreen(EGloamScreen::None); }
		Screens->OpenScreen(EGloamScreen::FieldBook);
	}

	// Gloam.FieldBook.Open Foe_BrineWitch, Goals, HundredReactions, or nothing at all.
	void RunOpen(const TArray<FString>& Args, UWorld* World)
	{
		if (Args.Num() == 0) { OpenAt(World, LastLeaf, NAME_None); return; }
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(LeafNames); ++Index) { if (Args[0].Equals(LeafNames[Index], ESearchCase::IgnoreCase)) { OpenAt(World, Index, NAME_None); return; } }
		const FName Id(*Args[0]);
		if (const GloamFieldBook::FEntry* Entry = GloamFieldBook::Find(Id)) { OpenAt(World, static_cast<int32>(Entry->Kind), Id); }
		else if (GloamFieldBook::FindGoal(Id)) { OpenAt(World, 4, Id); }
		else { UE_LOG(LogGloam, Display, TEXT("Foes, Regions, Places, Animals, Goals, or the id of a page or a goal")); }
	}

	// Pages and goals can be filled for a look. A real hero is left alone.
	bool MayPretend(UWorld* World)
	{
		UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		const bool bMay = Game && Game->GetHero() && Game->IsTemporary();
		if (!bMay) { UE_LOG(LogGloam, Display, TEXT("Only with a temporary hero (Gloam.PlayAs or -GloamAuto): the book belongs to all heroes and is saved")); }
		return bMay;
	}

	void RunFill(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		if (!Harbour || !MayPretend(World)) { return; }
		const int32 Step = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 0, GloamFieldBook::Full) : GloamFieldBook::Full;
		const FName Only = Args.Num() > 1 ? FName(*Args[1]) : FName();
		Harbour->Change([Step, Only](FGloamHarbourSave& Data)
		{
			int32 Index = 0;
			for (const GloamFieldBook::FEntry& Entry : GloamFieldBook::All())
			{
				++Index;
				if (!Only.IsNone() && Entry.Id != Only) { continue; }
				Data.Pages.FindOrAdd(Entry.Id).Step = Step;
			}
			return Index > 0;
		});
		UE_LOG(LogGloam, Display, TEXT("Pages are at step %d"), Step);
	}

	void RunGoal(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero || !MayPretend(World)) { return; }
		if (Args.Num() == 0) { UE_LOG(LogGloam, Display, TEXT("Gloam.FieldBook.Goal <id or all> [how much]")); return; }
		const bool bAll = Args[0].Equals(TEXT("all"), ESearchCase::IgnoreCase);
		const int32 By = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 100000;
		Hero->Change([&Args, bAll, By](FGloamHeroSave& Data)
		{
			for (const GloamFieldBook::FGoal& One : GloamFieldBook::Goals()) { if (bAll || One.Id == FName(*Args[0])) { GloamFieldBook::AddTo(Data, One.Id, By); } }
			return true;
		});
	}

	void RunWear(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero || Args.Num() < 2) { UE_LOG(LogGloam, Display, TEXT("Gloam.FieldBook.Wear dye|frame <number>, 0 takes it off")); return; }
		const GloamFieldBook::EReward Kind = Args[0].Equals(TEXT("frame"), ESearchCase::IgnoreCase) ? GloamFieldBook::EReward::Frame : GloamFieldBook::EReward::Dye;
		const int32 Which = FCString::Atoi(*Args[1]);
		const bool bDone = Hero->Change([Kind, Which](FGloamHeroSave& Data) { return GloamFieldBook::Wear(Data, Kind, Which); });
		if (UGloamBookWatch* Watch = UGloamBookWatch::Get(World)) { Watch->Dye(); }
		UE_LOG(LogGloam, Display, TEXT("%s: %s"), *GloamFieldBook::RewardName(Kind, Which).ToString(), bDone ? TEXT("worn") : TEXT("not owned, or worn already"));
	}

	void RunSums(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHarbour* Harbour = UGloamHarbour::Get(World);
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Harbour) { return; }
		GloamBook::Flush(World);
		for (int32 Leaf = 0; Leaf < 4; ++Leaf)
		{
			UE_LOG(LogGloam, Display, TEXT("%s: %d full"), LeafNames[Leaf], GloamFieldBook::CountFull(Harbour->Data(), static_cast<GloamFieldBook::EPage>(Leaf)));
		}
		for (const TPair<FName, FGloamFieldPage>& Each : Harbour->Data().Pages)
		{
			UE_LOG(LogGloam, Display, TEXT("  %s: step %d, %d and %d"), *Each.Key.ToString(), Each.Value.Step, Each.Value.Count, Each.Value.Second);
		}
		for (const GloamFieldBook::FGoal& One : GloamFieldBook::Goals())
		{
			if (Hero && GloamFieldBook::Have(Hero->Data(), One.Id) > 0) { UE_LOG(LogGloam, Display, TEXT("  goal %s: %d of %d"), *One.Id.ToString(), GloamFieldBook::Have(Hero->Data(), One.Id), One.Need); }
		}
	}

	FAutoConsoleCommandWithWorldAndArgs OpenCommand(TEXT("Gloam.FieldBook.Open"), TEXT("Opens the field book: Foes, Regions, Places, Animals, Goals, or the id of a page or goal"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOpen));
	FAutoConsoleCommandWithWorldAndArgs FillCommand(TEXT("Gloam.FieldBook.Fill"), TEXT("Sets all pages, or one, to a step from 0 to 3. Temporary heroes only"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunFill));
	FAutoConsoleCommandWithWorldAndArgs GoalCommand(TEXT("Gloam.FieldBook.Goal"), TEXT("Reaches a goal, or all of the class. Temporary heroes only"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGoal));
	FAutoConsoleCommandWithWorldAndArgs WearCommand(TEXT("Gloam.FieldBook.Wear"), TEXT("Wears a dye or a name frame that is owned"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWear));
	FAutoConsoleCommandWithWorldAndArgs SumsCommand(TEXT("Gloam.FieldBook.Sums"), TEXT("Lists all pages and goals with their counts"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunSums));
}

TSharedPtr<FGloamPage> MakeGloamFieldBookPage() { return MakeShared<UGloamFieldBookPage>(); }
