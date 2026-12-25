#include "Ui/GloamSavesPage.h"

#include "GloamGameInstance.h"
#include "GloamUi.h"
#include "Ui/GloamMenus.h"
#include "Ui/GloamWords.h"

namespace GloamSavesPageLocal
{
	constexpr float RowHigh = 86.f;
	constexpr float RowStep = 98.f;
	constexpr float ListHigh = 690.f;

	FString DateWords(const FDateTime& Utc) { return GloamWords::Date(FGloamBackups::Local(Utc)); }

	FString Age(const FDateTime& Utc)
	{
		const FTimespan Since = FDateTime::UtcNow() - Utc;
		const int32 Days = static_cast<int32>(Since.GetTotalDays());
		const int32 Hours = static_cast<int32>(Since.GetTotalHours());
		const int32 Minutes = static_cast<int32>(Since.GetTotalMinutes());
		if (Days > 1) { return FString::Printf(TEXT("%d days old"), Days); }
		if (Hours > 1) { return FString::Printf(TEXT("%d hours old"), Hours); }
		return Minutes > 1 ? FString::Printf(TEXT("%d minutes old"), Minutes) : FString(TEXT("just written"));
	}
}

void UGloamSavesPage::Look()
{
	const UGloamGameInstance* Slots = Game();
	Files = Slots ? FGloamDoctorVisit::LookAtAll(*Slots) : TArray<FGloamSaveHealth>();
	Files.RemoveAll([](const FGloamSaveHealth& One) { return One.Verdict == GloamDoctorRules::EVerdict::Absent; });
	Marked = FMath::Clamp(Marked, 0, FMath::Max(0, Files.Num() - 1));
}

void UGloamSavesPage::Opened()
{
	Marked = 0;
	List = FGloamScroll();
	Look();
	const int32 Ill = Files.IndexOfByPredicate([](const FGloamSaveHealth& One) { return !GloamDoctorRules::IsGreen(One.Verdict); });
	if (Ill != INDEX_NONE) { Marked = Ill; }
}

int32 UGloamSavesPage::NumIll() const
{
	int32 Count = 0;
	for (const FGloamSaveHealth& One : Files) { Count += GloamDoctorRules::NeedsRepair(One.Verdict) ? 1 : 0; }
	return Count;
}

int32 UGloamSavesPage::FirstFocus() const { return NumIll() > 0 ? static_cast<int32>(MendId) : RowBase + Marked; }

void UGloamSavesPage::Focused(int32 Id, bool bByPad)
{
	using namespace GloamSavesPageLocal;
	const int32 Row = Id - RowBase;
	if (!Files.IsValidIndex(Row)) { return; }
	Marked = Row;
	if (bByPad) { List.Show(Row * RowStep, Row * RowStep + RowHigh, ListHigh); }
}

bool UGloamSavesPage::Steer(int32 Id, EGloamKey Direction)
{
	// The button stands beside the list: right leads to it and left back to the row it was left from.
	if (Id >= RowBase && Direction == EGloamKey::Right) { SetFocus(MendId); return true; }
	if (Id == MendId && Direction == EGloamKey::Left && Files.Num() > 0) { SetFocus(RowBase + Marked); return true; }
	return Id == MendId || Direction == EGloamKey::Left;
}

void UGloamSavesPage::Accept(int32 Id, bool bByPad)
{
	if (Id != MendId) { SetFocus(MendId); return; }
	const int32 Ill = NumIll();
	if (Ill == 0) { Deny(TEXT("There is nothing to mend.")); return; }
	Cue(EGloamCue::UiAccept);
	Ask(Ill == 1 ? FString(TEXT("Mend one file")) : FString::Printf(TEXT("Mend %d files"), Ill),
		TEXT("Each one gets the newest state that is whole. What is there now is kept beside the copies first, also what cannot be read."),
		{ { TEXT("Leave everything as it is"), nullptr }, { TEXT("Mend"), [this]() { MendAll(); } } });
}

void UGloamSavesPage::MendAll()
{
	UGloamGameInstance* Slots = Game();
	if (!Slots) { return; }
	int32 Done = 0;
	int32 Failed = 0;
	const TArray<FGloamSaveHealth> Before = Files;
	for (const FGloamSaveHealth& One : Before)
	{
		if (!GloamDoctorRules::NeedsRepair(One.Verdict)) { continue; }
		if (FGloamDoctorVisit::Mend(*Slots, One)) { ++Done; } else { ++Failed; }
	}
	Look();
	if (Failed > 0) { Deny(FString::Printf(TEXT("%d of %d could not be mended. The disk may be full, or another program holds the file."), Failed, Done + Failed)); }
	else
	{
		Cue(EGloamCue::LevelUp);
		Say(Done == 1 ? FString(TEXT("One file is whole again.")) : FString::Printf(TEXT("%d files are whole again."), Done), GloamStyle::Teal);
	}
	SetFocus(FirstFocus());
}

void UGloamSavesPage::Press(EGloamKey Key)
{
	if (Key != EGloamKey::Act) { return; }
	Cue(EGloamCue::UiAccept);
	Look();
}

void UGloamSavesPage::Back()
{
	if (UGloamUi* Screens = Ui()) { Screens->OpenScreen(EGloamScreen::HeroSelect); }
}

void UGloamSavesPage::DrawRow(FGloamGui& G, int32 Index, const FSlateRect& R)
{
	using namespace GloamStyle;
	using GloamDoctorRules::EVerdict;
	const FGloamSaveHealth& One = Files[Index];
	const bool bLit = G.Is(RowBase + Index);
	const bool bGreen = GloamDoctorRules::IsGreen(One.Verdict);
	G.Hot(RowBase + Index, R);
	G.Plate(R, bLit ? Lit : Raised, Index == Marked ? Amber : BrassDim, 14.f);
	// Never by colour alone: a full disc is good, a ring asks for a look.
	const FVector2f Spot(R.Left + 40.f, (R.Top + R.Bottom) * 0.5f);
	G.Disc(Spot, 15.f, bGreen ? Teal : Coral);
	if (!bGreen) { G.Disc(Spot, 8.f, Raised); }
	G.Fit(FSlateRect(R.Left + 76.f, R.Top + 8.f, R.Right - 230.f, R.Top + 46.f), One.Name, 23.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(FSlateRect(R.Left + 76.f, R.Top + 46.f, R.Right - 24.f, R.Top + 78.f), FGloamSaveDoctor::Says(One), 18.f, bGreen ? InkDim : Coral);
	const FString Age = One.Written.GetTicks() > 0 ? GloamSavesPageLocal::Age(One.Written) : FString();
	G.Fit(FSlateRect(R.Right - 226.f, R.Top + 8.f, R.Right - 24.f, R.Top + 46.f), Age, 18.f, InkDim, EGloamAlign::Right);
	if (bLit) { G.FocusFrame(R, 14.f); }
}

void UGloamSavesPage::DrawSide(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	G.Plate(R, WithAlpha(GloamStyle::Plate, 0.94f), BrassDim, 20.f);
	const float X = R.Left + 40.f;
	const float Room = R.Right - R.Left - 80.f;
	if (Files.IsValidIndex(Marked))
	{
		const FGloamSaveHealth& One = Files[Marked];
		G.Fit(Box(X, R.Top + 30.f, Room, 44.f), One.Name, 28.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
		G.Fit(Box(X, R.Top + 76.f, Room, 34.f), One.Words, 20.f, Ink);
		float Y = R.Top + 128.f;
		const auto Line = [&G, &Y, X, Room](const TCHAR* What, const FString& Value)
		{
			G.Fit(Box(X, Y, 250.f, 36.f), What, 19.f, InkDim);
			G.Fit(Box(X + 250.f, Y, Room - 250.f, 36.f), Value, 19.f, Ink, EGloamAlign::Right);
			Y += 40.f;
		};
		Line(TEXT("Written"), One.Written.GetTicks() > 0 ? GloamSavesPageLocal::DateWords(One.Written) : FString(TEXT("no file")));
		Line(TEXT("Size"), FString::Printf(TEXT("%.1f KB"), static_cast<double>(One.Size) / 1024.0));
		Line(TEXT("Older copies"), One.Copies == One.WholeCopies ? FString::FromInt(One.Copies) : FString::Printf(TEXT("%d, of which %d are whole"), One.Copies, One.WholeCopies));
		if (One.BestCopy > 0) { Line(TEXT("Newest whole copy"), GloamSavesPageLocal::DateWords(One.BestTaken)); }
		G.ParaIn(FSlateRect(X, Y + 12.f, X + Room, Y + 130.f), FGloamSaveDoctor::Says(One) + TEXT("."), 20.f, GloamDoctorRules::IsGreen(One.Verdict) ? Teal : Coral);
	}
	else { G.Fit(Box(X, R.Top + 30.f, Room, 44.f), TEXT("There are no saves yet"), 26.f, InkDim); }

	const int32 Ill = NumIll();
	G.ParaIn(FSlateRect(X, R.Bottom - 262.f, X + Room, R.Bottom - 146.f),
		TEXT("Every save has a spare beside it and up to twelve dated copies. Mending takes the newest of them that is whole and throws nothing away."), 18.f, InkDim);
	G.Button(MendId, FSlateRect(X, R.Bottom - 126.f, X + Room, R.Bottom - 36.f), Ill == 1 ? FString(TEXT("Mend one file")) : Ill > 1 ? FString::Printf(TEXT("Mend %d files"), Ill) : FString(TEXT("All is well")),
		Ill > 0, Ill > 0 ? FString(TEXT("asks once more before it does")) : FString(TEXT("nothing to mend")));
}

void UGloamSavesPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamSavesPageLocal;
	GloamMenus::Backdrop(G, FVector2f(1500.f, 330.f), 0.45f);
	G.Heading(96.f, 56.f, TEXT("Save doctor"), 40.f);
	G.Rule(102.f, 134.f, 700.f);
	const FSlateRect View(88.f, 176.f, 866.f, 176.f + ListHigh);
	G.BeginScroll(View);
	for (int32 Index = 0; Index < Files.Num(); ++Index) { DrawRow(G, Index, Box(96.f, 180.f + Index * RowStep - List.Now, 760.f, RowHigh)); }
	G.EndScroll(View, List, Files.Num() * RowStep);
	DrawSide(G, FSlateRect(930.f, 176.f, 1824.f, 984.f));
	G.Prompts({ { EGloamKey::Accept, TEXT("Choose"), 0.f, false }, { EGloamKey::Act, TEXT("Look again") }, { EGloamKey::Back, TEXT("Back") } }, 96.f);
}

TSharedPtr<FGloamPage> MakeGloamSavesPage() { return MakeShared<UGloamSavesPage>(); }
