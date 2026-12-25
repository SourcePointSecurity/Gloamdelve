#include "Ui/GloamTalkPage.h"

#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Ui/GloamHeroParts.h"

namespace GloamTalkPageLocal
{
	using namespace GloamStyle;

	// One talk at a time: from Open until the page has taken it.
	FGloamTalk& Waiting()
	{
		static FGloamTalk One;
		return One;
	}
	bool bWaits = false;

	// The lower half of the picture. Above it the place stays to be seen.
	constexpr float BoxX = 210.f;
	constexpr float BoxY = 400.f;
	constexpr float BoxWide = 1500.f;
	constexpr float BoxHigh = 600.f;
	constexpr float FaceWide = 300.f;
	constexpr float FaceHigh = 400.f;
	constexpr float Edge = 26.f;
	constexpr float TextX = BoxX + Edge + FaceWide + 34.f;
	constexpr float TextWide = BoxX + BoxWide - Edge - TextX;
	constexpr float RowsBottom = BoxY + BoxHigh - 22.f;
	constexpr float RowHigh = 72.f;
	constexpr float RowStep = 80.f;
	constexpr float LineSize = 24.f;
	constexpr float TitleHigh = 38.f;
	constexpr float NoPressYet = 0.25f;         // a button that was still hammered in the fight chooses nothing

	int32 WordsIn(const FString& Line)
	{
		TArray<FString> Words;
		return Line.ParseIntoArrayWS(Words);
	}
}

// ---------------------------------------------------------------- Opening

bool GloamTalk::IsCalm(const UObject* WorldContext, const AActor* Except)
{
	const AGloamWizard* Hero = AGloamWizard::Find(WorldContext);
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Mode || !Hero) { return true; }        // the title, a test
	if (!Hero->IsUp()) { return false; }
	for (const TWeakObjectPtr<AGloamFoe>& One : Mode->GetFoes())
	{
		const AGloamFoe* Foe = One.Get();
		if (!Foe || Foe == Except || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware()) { continue; }
		if (FVector::DistSquared2D(Foe->GetActorLocation(), Hero->GetActorLocation()) < FMath::Square(static_cast<double>(CalmReach))) { return false; }
	}
	return true;
}

bool GloamTalk::IsOpen(const UObject* WorldContext)
{
	const UGloamUi* Screens = UGloamUi::Get(WorldContext);
	return Screens && Screens->GetScreen() == EGloamScreen::Talk;
}

bool GloamTalk::Open(const UObject* WorldContext, FGloamTalk&& Talk)
{
	using namespace GloamTalkPageLocal;
	UGloamUi* Screens = UGloamUi::Get(WorldContext);
	if (!Screens || Talk.Lines.Num() == 0 || Screens->GetScreen() == EGloamScreen::Talk) { return false; }
	// Out of play only another page may lead here, for example the trader's.
	if (Screens->IsPlayBlocked() && Screens->GetScreen() == EGloamScreen::None) { return false; }
	if (!Talk.bEvenInAFight && !IsCalm(WorldContext)) { return false; }
	if (Talk.Lines.Num() > MostLines) { Talk.Lines.SetNum(MostLines); }
	if (Talk.Answers.Num() > MostAnswers) { Talk.Answers.SetNum(MostAnswers); }
	Waiting() = MoveTemp(Talk);
	bWaits = true;
	Screens->OpenScreen(EGloamScreen::Talk);
	return true;
}

// ---------------------------------------------------------------- The page

void UGloamTalkPage::Opened()
{
	using namespace GloamTalkPageLocal;
	bHas = bWaits;
	if (bWaits) { Now = MoveTemp(Waiting()); }
	bWaits = false;
	Waiting() = FGloamTalk();
	Part = EPart::Lines;
	Shown = 1;
	Clock = 0.f;
	Given = INDEX_NONE;
	Cue(EGloamCue::PageRustle);
}

void UGloamTalkPage::Closing()
{
	if (!bHas) { return; }
	bHas = false;
	if (Now.After) { Now.After(Given); }
}

float UGloamTalkPage::SecondsFor(const FString& Line) const { return 0.35f + GloamTalkPageLocal::WordsIn(Line) * GloamTalk::SecondsAWord; }

void UGloamTalkPage::Step(float DeltaTime)
{
	Clock += DeltaTime;
	if (Part != EPart::Lines) { return; }
	const int32 Last = Now.Lines.IsValidIndex(Shown - 1) ? Shown - 1 : INDEX_NONE;
	if (Last == INDEX_NONE || Clock < SecondsFor(Now.Lines[Last])) { return; }
	Clock = 0.f;
	if (Shown < Now.Lines.Num()) { ++Shown; }
	else if (Now.Answers.Num() > 0) { Go(EPart::Answers); }
}

int32 UGloamTalkPage::FirstFocus() const
{
	if (Part != EPart::Answers) { return NextId; }
	for (int32 Index = 0; Index < Now.Answers.Num(); ++Index) { if (Now.Answers[Index].Why.IsEmpty()) { return AnswerBase + Index; } }
	return NextId;
}

void UGloamTalkPage::Go(EPart Next)
{
	Part = Next;
	Clock = 0.f;
	Shown = Now.Lines.Num();
	if (Host) { Host->Turned(FirstFocus()); }
}

void UGloamTalkPage::Accept(int32 Id, bool bByPad)
{
	switch (Part)
	{
	case EPart::Lines:
		// A shows all that is left. Only when all of it has been there does the next press go on.
		if (Shown < Now.Lines.Num()) { Shown = Now.Lines.Num(); Clock = 0.f; Cue(EGloamCue::UiMove); }
		else if (Now.Answers.Num() > 0) { Go(EPart::Answers); }
		else { Back(); }
		return;
	case EPart::Reply:
		if (Clock >= GloamTalkPageLocal::NoPressYet) { Back(); }
		return;
	default:
		break;
	}
	const int32 Index = Id - AnswerBase;
	if (!Now.Answers.IsValidIndex(Index) || Clock < GloamTalkPageLocal::NoPressYet) { return; }
	if (!Now.Answers[Index].Why.IsEmpty()) { Deny(Now.Answers[Index].Why); return; }
	const FString Line = Now.Chosen ? Now.Chosen(Index) : FString(TEXT(" "));
	if (Line.IsEmpty()) { Deny(TEXT("That does not work any more.")); return; }
	Given = Index;
	Cue(EGloamCue::UiAccept);
	Reply = Line.TrimStartAndEnd();
	if (Reply.IsEmpty()) { Back(); }
	else { Go(EPart::Reply); }
}

bool UGloamTalkPage::Steer(int32 Id, EGloamKey Direction)
{
	if (Part != EPart::Answers) { return true; }
	const int32 By = Direction == EGloamKey::Up ? -1 : Direction == EGloamKey::Down ? 1 : 0;
	const int32 Next = Id - AnswerBase + By;
	if (By != 0 && Now.Answers.IsValidIndex(Next)) { SetFocus(AnswerBase + Next); }
	return true;
}

void UGloamTalkPage::Draw(FGloamGui& G)
{
	using namespace GloamTalkPageLocal;
	G.Cover(FLinearColor(0.005f, 0.007f, 0.009f, 0.35f), FLinearColor(0.005f, 0.007f, 0.009f, 0.86f));
	const FSlateRect Whole = Box(BoxX, BoxY, BoxWide, BoxHigh);
	G.Plate(Whole, WithAlpha(GloamStyle::Plate, 0.97f), Brass, 20.f, CutTL | CutBR);

	// Who speaks.
	const FSlateRect Face = Box(BoxX + Edge, BoxY + Edge, FaceWide, FaceHigh);
	G.Plate(Face, Night, BrassDim, 14.f, CutTL | CutBR);
	G.Picture(Now.Picture, Now.Speaker, Grow(Face, -6.f), Ink);
	G.Fit(Box(Face.Left, Face.Bottom + 10.f, FaceWide, 40.f), Now.Speaker, 24.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);

	// What is said. The space is that of four lines and does not move while they come.
	float Y = BoxY + Edge - 4.f;
	if (!Now.Title.IsEmpty() && Now.Title != Now.Speaker)
	{
		G.Fit(Box(TextX, Y, TextWide, 30.f), Now.Title, 18.f, InkDim);
		Y += TitleHigh;
	}
	const float RowsTop = RowsBottom - RowStep * FMath::Max(1, Now.Answers.Num()) + (RowStep - RowHigh);
	if (Part == EPart::Reply)
	{
		const FString Words = Now.Answers.IsValidIndex(Given) ? Now.Answers[Given].Text : FString();
		G.Fit(Box(TextX, Y, TextWide, 34.f), Words, 20.f, InkDim);
		G.ParaIn(FSlateRect(TextX, Y + 52.f, TextX + TextWide, RowsBottom - RowStep - 12.f), Reply, 28.f, Ink);
		G.Button(NextId, Box(TextX, RowsBottom - RowHigh, TextWide, RowHigh), TEXT("Go on"));
		G.Prompts({ { EGloamKey::Accept, TEXT("Go on") } });
		return;
	}
	for (int32 Index = 0; Index < FMath::Min(Shown, Now.Lines.Num()); ++Index)
	{
		const bool bNew = Part == EPart::Lines && Index == Shown - 1;
		const float There = bNew ? FMath::Clamp(Clock / 0.18f, 0.f, 1.f) : 1.f;
		const float Left = RowsTop - 10.f - Y;
		const float High = G.ParaIn(FSlateRect(TextX, Y, TextX + TextWide, Y + FMath::Max(30.f, FMath::Min(Left, 66.f))), Now.Lines[Index], LineSize, WithAlpha(Ink, There));
		Y += High + 12.f;
	}

	const FString Leave = Now.Leave.IsEmpty() ? FString(TEXT("Leave")) : Now.Leave;
	if (Part == EPart::Lines)
	{
		const bool bAll = Shown >= Now.Lines.Num();
		G.Button(NextId, Box(TextX, RowsBottom - RowHigh, TextWide, RowHigh), bAll ? TEXT("Go on") : TEXT("Show all of it"));
		G.Prompts({ { EGloamKey::Accept, bAll ? TEXT("Go on") : TEXT("Show all of it") }, { EGloamKey::Back, Leave } });
		return;
	}

	for (int32 Index = 0; Index < Now.Answers.Num(); ++Index)
	{
		const FGloamTalkAnswer& One = Now.Answers[Index];
		const int32 Id = AnswerBase + Index;
		const FSlateRect R = Box(TextX, RowsTop + RowStep * Index, TextWide, RowHigh);
		const bool bHere = G.Is(Id);
		const bool bMay = One.Why.IsEmpty();
		G.Hot(Id, R);
		G.Plate(R, bHere ? Lit : Raised, bHere ? WithAlpha(Brass, G.Pulse()) : BrassDim, 12.f, CutTL | CutBR);
		constexpr float PriceWide = 300.f;
		const bool bSide = !One.Price.IsEmpty() || !bMay;
		const float Room = TextWide - 36.f - (bSide ? PriceWide + 12.f : 0.f);
		G.Fit(Box(R.Left + 20.f, R.Top + (One.Hint.IsEmpty() ? 14.f : 6.f), Room, 36.f), One.Text, 23.f, bMay ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
		if (!One.Hint.IsEmpty()) { G.Fit(Box(R.Left + 20.f, R.Top + 40.f, Room, 26.f), One.Hint, 17.f, InkDim); }
		if (bSide) { G.Fit(FSlateRect(R.Right - PriceWide - 18.f, R.Top + 12.f, R.Right - 18.f, R.Bottom - 12.f), bMay ? One.Price : One.Why, 19.f, bMay ? Amber : Coral, EGloamAlign::Right, EGloamFace::Bold); }
	}
	G.Prompts({ { EGloamKey::Accept, TEXT("Say it") }, { EGloamKey::Back, Leave } });
}

TSharedPtr<FGloamPage> MakeGloamTalkPage() { return MakeShared<UGloamTalkPage>(); }
