#include "Ui/GloamHatchPage.h"

#include "Gloamdelve.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamParts.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "World/GloamHatchesBelow.h"

#include "Engine/World.h"

namespace GloamHatchPageLocal
{
	constexpr float HoldToGo = 0.3f;                    // a floor cannot be gone back to
	constexpr float CardWide = 580.f;
	constexpr float CardGap = 34.f;
	constexpr float CardTop = 132.f;

	// A drawn sign for each gain, for as long as there is no picture. Never only a colour.
	void GainSign(FGloamGui& G, FName Gain, const FSlateRect& R, const FLinearColor& Colour)
	{
		using namespace GloamHatches;
		const FVector2f C = GloamStyle::MidOf(R);
		const float S = (R.Right - R.Left) * 0.36f;
		if (Gain == GainChest)
		{
			G.Plate(GloamStyle::Box(C.X - S, C.Y - S * 0.6f, S * 2.f, S * 1.3f), GloamStyle::Raised, Colour, 5.f, GloamStyle::CutTL | GloamStyle::CutTR, 3.f);
			G.Line(FVector2f(C.X - S, C.Y - S * 0.1f), FVector2f(C.X + S, C.Y - S * 0.1f), Colour, 3.f);
		}
		else if (Gain == GainRoom)
		{
			G.Path({ FVector2f(C.X - S * 0.6f, C.Y + S), FVector2f(C.X - S * 0.6f, C.Y - S * 0.3f), FVector2f(C.X, C.Y - S), FVector2f(C.X + S * 0.6f, C.Y - S * 0.3f), FVector2f(C.X + S * 0.6f, C.Y + S) }, Colour, 3.f);
			G.Line(FVector2f(C.X - S, C.Y + S), FVector2f(C.X + S, C.Y + S), Colour, 3.f);
		}
		else if (Gain == GainLens)
		{
			G.Arc(C, S * 0.9f, 0.f, 360.f, Colour, 3.f);
			G.Arc(C, S * 0.55f, 200.f, 110.f, Colour, 3.f);
		}
		else if (Gain == GainParts)
		{
			for (int32 Tooth = 0; Tooth < 8; ++Tooth) { G.Line(GloamStyle::Around(C, S * 0.6f, Tooth * 45.f), GloamStyle::Around(C, S, Tooth * 45.f), Colour, 5.f); }
			G.Arc(C, S * 0.6f, 0.f, 360.f, Colour, 3.f);
		}
		else if (Gain == GainFilings)
		{
			for (int32 Row = 0; Row < 3; ++Row) { for (int32 One = 0; One <= Row; ++One) { G.Disc(FVector2f(C.X + (One - Row * 0.5f) * S * 0.7f, C.Y + (Row - 1.f) * S * 0.65f), S * 0.26f, Colour); } }
		}
		else if (Gain == GainTonic)
		{
			G.Path({ FVector2f(C.X - S * 0.25f, C.Y - S), FVector2f(C.X - S * 0.25f, C.Y - S * 0.3f), FVector2f(C.X - S * 0.65f, C.Y + S), FVector2f(C.X + S * 0.65f, C.Y + S), FVector2f(C.X + S * 0.25f, C.Y - S * 0.3f), FVector2f(C.X + S * 0.25f, C.Y - S) }, Colour, 3.f, true);
			G.Line(FVector2f(C.X - S * 0.5f, C.Y + S * 0.35f), FVector2f(C.X + S * 0.5f, C.Y + S * 0.35f), Colour, 3.f);
		}
		else if (Gain == GainXp)
		{
			G.Line(FVector2f(C.X, C.Y + S), FVector2f(C.X, C.Y - S), Colour, 4.f);
			G.Path({ FVector2f(C.X - S * 0.6f, C.Y - S * 0.35f), FVector2f(C.X, C.Y - S), FVector2f(C.X + S * 0.6f, C.Y - S * 0.35f) }, Colour, 4.f);
		}
		else
		{
			// A trader: a barge with its lamp.
			G.Path({ FVector2f(C.X - S, C.Y + S * 0.2f), FVector2f(C.X - S * 0.6f, C.Y + S * 0.8f), FVector2f(C.X + S * 0.6f, C.Y + S * 0.8f), FVector2f(C.X + S, C.Y + S * 0.2f) }, Colour, 3.f, true);
			G.Line(FVector2f(C.X, C.Y + S * 0.2f), FVector2f(C.X, C.Y - S * 0.7f), Colour, 3.f);
			G.Disc(FVector2f(C.X + S * 0.3f, C.Y - S * 0.6f), S * 0.2f, Colour);
		}
	}
}

void UGloamHatchPage::Opened()
{
	Roads.Reset();
	RoadAt = 0;
	const UGloamHero* Who = Hero();
	const AGloamGameMode* Delve = Mode();
	if (Who && Delve && GloamChart::MayCross(Who->Data(), Delve->GetFloorInfo().Floor))
	{
		Roads.Add(Who->Data().Chart.Road);
		for (const EGloamRoad One : Who->Data().Chart.Offers) { if (One != EGloamRoad::None) { Roads.AddUnique(One); } }
	}
	const AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(Host);
	Here = Below ? Below->GetAt() : 0;
	Build();
}

void UGloamHatchPage::Build()
{
	Cards.Reset();
	const AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(Host);
	const UGloamHero* Who = Hero();
	if (!Below || !Who) { return; }
	const EGloamRoad Road = Roads.IsValidIndex(RoadAt) && RoadAt > 0 ? Roads[RoadAt] : EGloamRoad::None;
	for (int32 Index = 0; Index < Below->Num(); ++Index)
	{
		FCard& Card = Cards.AddDefaulted_GetRef();
		Card.bRead = Below->IsRead(Index);
		Card.Plate = Road == EGloamRoad::None ? Below->PlateOf(Index) : GloamHatches::Under(Below->PlateOf(Index), Who->Data(), Road);
		Card.Whither = Below->WayTo(Index);
	}
}

int32 UGloamHatchPage::FirstFocus() const { return PlateId + Here; }

// ---------------------------------------------------------------- Presses

void UGloamHatchPage::Accept(int32 Id, bool bByPad)
{
	if (Id >= RoadId && Roads.IsValidIndex(Id - RoadId)) { SetRoad(Id - RoadId); return; }
	const int32 Index = Id - PlateId;
	if (!Cards.IsValidIndex(Index)) { return; }
	if (!Cards[Index].bRead) { Deny(TEXT("Its plate has not been read. It lies ") + Cards[Index].Whither.ToString() + TEXT(".")); return; }
	AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(Host);
	if (!Below) { return; }
	const FString Why = Below->Take(Index, RoadAt > 0 && Roads.IsValidIndex(RoadAt) ? Roads[RoadAt] : EGloamRoad::None);
	if (!Why.IsEmpty()) { Deny(Why); }
	// Else the next floor is loading, and that has closed this page: nothing of it may be touched any more.
}

void UGloamHatchPage::Press(EGloamKey Key)
{
	if (Key == EGloamKey::Prev) { TurnRoad(-1); }
	else if (Key == EGloamKey::Next) { TurnRoad(1); }
}

void UGloamHatchPage::TurnRoad(int32 By)
{
	if (Roads.Num() < 2) { return; }
	SetRoad(((RoadAt + By) % Roads.Num() + Roads.Num()) % Roads.Num());
}

void UGloamHatchPage::SetRoad(int32 Index)
{
	if (Index == RoadAt) { return; }
	RoadAt = Index;
	Cue(EGloamCue::UiAccept);
	Build();
}

// ---------------------------------------------------------------- Drawing

void UGloamHatchPage::DrawCard(FGloamGui& G, int32 Index, const FSlateRect& R)
{
	using namespace GloamStyle;
	const FCard& Card = Cards[Index];
	const int32 Id = PlateId + Index;
	const bool bLit = G.Is(Id);
	G.Hot(Id, R, Card.bRead ? GloamHatchPageLocal::HoldToGo : 0.f);
	G.Plate(R, bLit ? Lit : GloamStyle::Plate, bLit ? Amber : Card.bRead ? Brass : BrassDim, 26.f, CutTL | CutBR);
	const float X = R.Left + 34.f;
	const float Room = R.Right - R.Left - 68.f;
	const FString Where = Index == Here ? FString(TEXT("You stand here")) : Card.Whither.ToString();
	G.Fit(Box(X, R.Top + 22.f, Room, 32.f), Where, 19.f, Index == Here ? Teal : InkDim);
	if (!Card.bRead)
	{
		G.Lantern(FVector2f((R.Left + R.Right) * 0.5f, R.Top + 230.f), 150.f, InkDim, 0.2f);
		G.Fit(Box(X, R.Top + 350.f, Room, 44.f), TEXT("Not read yet"), 27.f, Ink, EGloamAlign::Centre, EGloamFace::Bold);
		G.ParaIn(FSlateRect(X, R.Top + 404.f, X + Room, R.Top + 480.f), TEXT("The plate hangs at the hatch itself."), 20.f, InkDim);
		if (bLit) { G.FocusFrame(R, 28.f); }
		return;
	}

	const GloamHatches::FPlate& Shown = Card.Plate;
	const GloamConditions::FRow* State = GloamConditions::Find(Shown.Way.Condition);
	// The region and its state.
	G.Fit(Box(X, R.Top + 58.f, Room, 46.f), GloamRules::BiomeName(Shown.Biome).ToString(), 31.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(X, R.Top + 106.f, Room, 36.f), State ? State->Name.ToString() : FString(TEXT("As always")), 24.f, State ? Ink : InkDim, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(FSlateRect(X, R.Top + 148.f, X + Room, R.Top + 256.f), State ? State->Line.ToString() : FString(TEXT("Nothing has changed down there, as far as anybody knows.")), 20.f, Ink);
	G.Rect(FSlateRect(X, R.Top + 268.f, X + Room, R.Top + 270.f), BrassDim);

	// The shape.
	G.Fit(Box(X, R.Top + 282.f, 110.f, 34.f), TEXT("Shape"), 19.f, InkDim);
	G.Fit(FSlateRect(X + 112.f, R.Top + 282.f, X + Room, R.Top + 316.f), GloamHatches::ShapeLine(Shown.Way.Shape).ToString(), 21.f, Ink);

	// The danger: a word, one to three marks, and what it means.
	const GloamHatches::FDanger& Danger = GloamHatches::DangerOf(Shown.Way.Danger);
	G.Fit(Box(X, R.Top + 328.f, 110.f, 40.f), TEXT("Danger"), 19.f, InkDim);
	G.Fit(FSlateRect(X + 112.f, R.Top + 326.f, X + Room - 110.f, R.Top + 368.f), Danger.Name.ToString(), 26.f, Danger.Colour, EGloamAlign::Left, EGloamFace::Bold);
	for (int32 Mark = 0; Mark < 3; ++Mark)
	{
		const FVector2f Middle(X + Room - 84.f + Mark * 34.f, R.Top + 348.f);
		if (Mark < Danger.Marks) { G.Disc(Middle, 11.f, Danger.Colour); }
		else { G.Arc(Middle, 10.f, 0.f, 360.f, BrassDim, 2.f); }
	}
	G.ParaIn(FSlateRect(X + 112.f, R.Top + 370.f, X + Room, R.Top + 432.f), Danger.Line.ToString(), 18.f, InkDim);

	// The gain.
	const FSlateRect Art = Box(X, R.Top + 448.f, 84.f, 84.f);
	G.Plate(Art, Night, Brass, 12.f, CutTL | CutBR);
	const GloamHatches::FGain* Gain = GloamHatches::GainOf(Shown.Way.Gain);
	if (Gain && G.HasPicture(Gain->Icon)) { G.Picture(Gain->Icon, FString(), Grow(Art, -8.f), Teal); }
	else if (Gain) { GloamHatchPageLocal::GainSign(G, Gain->Id, Grow(Art, -8.f), Teal); }
	G.ParaIn(FSlateRect(X + 104.f, R.Top + 452.f, X + Room, R.Top + 530.f), GloamHatches::GainLine(Shown.Way.Gain, Shown.Biome).ToString(), 21.f, Ink, EGloamFace::Bold);

	const FString Do = Index == Here ? TEXT("Go down here") : TEXT("Back there, and down");
	const FSlateRect Go = FSlateRect(X, R.Bottom - 76.f, X + Room, R.Bottom - 24.f);
	G.Plate(Go, bLit ? Raised : Night, bLit ? Amber : BrassDim, 10.f, CutTL | CutBR);
	if (bLit && G.HoldDone > 0.f) { G.Rect(FSlateRect(Go.Left + 3.f, Go.Bottom - 7.f, FMath::Lerp(Go.Left + 3.f, Go.Right - 3.f, G.HoldDone), Go.Bottom - 3.f), Amber); }
	G.Fit(Go, Do, 21.f, bLit ? Ink : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
	if (bLit) { G.FocusFrame(R, 28.f); }
}

void UGloamHatchPage::DrawRoads(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	const UGloamHero* Who = Hero();
	if (!Who || Roads.Num() < 2) { return; }
	const float Keeps = GloamErrands::CrossingKeeps(Who->Data());
	G.Fit(Box(R.Left, R.Top, R.Right - R.Left, 32.f), TEXT("Here the roads cross, once in this stretch"), 21.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	G.Fit(Box(R.Left, R.Top, R.Right - R.Left, 32.f), Keeps > 0.f ? TEXT("Who changes over keeps half the reward of the old road") : TEXT("Who changes over leaves the reward of the old road behind"), 18.f, InkDim, EGloamAlign::Right);
	const float Wide = (R.Right - R.Left - 20.f * (Roads.Num() - 1)) / Roads.Num();
	for (int32 Index = 0; Index < Roads.Num(); ++Index)
	{
		const FSlateRect One = Box(R.Left + Index * (Wide + 20.f), R.Top + 42.f, Wide, R.Bottom - R.Top - 42.f);
		const int32 Id = RoadId + Index;
		const bool bLit = G.Is(Id);
		const bool bChosen = Index == RoadAt;
		G.Hot(Id, One);
		G.Plate(One, bLit ? Lit : bChosen ? Raised : GloamStyle::Plate, bLit ? Amber : bChosen ? GloamChart::Colour(Roads[Index]) : BrassDim, 16.f, CutTL | CutBR, bChosen ? 3.f : 2.f);
		const FVector2f Dot(One.Left + 36.f, One.Top + 38.f);
		G.Arc(Dot, 13.f, 0.f, 360.f, GloamChart::Colour(Roads[Index]), 3.f);
		if (bChosen) { G.Disc(Dot, 7.f, GloamChart::Colour(Roads[Index])); }
		G.Fit(FSlateRect(One.Left + 64.f, One.Top + 14.f, One.Right - 20.f, One.Top + 50.f), GloamChart::Name(Roads[Index]).ToString() + (Index == 0 ? TEXT(", your road") : TEXT("")), 22.f, Ink, EGloamAlign::Left, EGloamFace::Bold);
		G.ParaIn(FSlateRect(One.Left + 64.f, One.Top + 52.f, One.Right - 20.f, One.Bottom - 12.f), GloamChart::Blurb(Roads[Index]).ToString(), 18.f, InkDim);
		if (bLit) { G.FocusFrame(One, 18.f); }
	}
}

void UGloamHatchPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamHatchPageLocal;
	GloamHeroParts::Dark(G);
	const AGloamGameMode* Delve = Mode();
	G.Heading(48.f, 34.f, Delve ? FString::Printf(TEXT("The Ways to Floor %d"), Delve->GetFloorInfo().Floor + 1) : FString(TEXT("The Ways Down")), 34.f);
	G.Rule(54.f, 100.f, 760.f);
	if (Cards.Num() == 0) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	const bool bRoads = Roads.Num() > 1;
	const float High = 660.f;
	const float All = Cards.Num() * CardWide + (Cards.Num() - 1) * CardGap;
	const float Top = bRoads ? CardTop : CardTop + 70.f;
	for (int32 Index = 0; Index < Cards.Num(); ++Index) { DrawCard(G, Index, Box(960.f - All * 0.5f + Index * (CardWide + CardGap), Top, CardWide, High)); }
	if (bRoads) { DrawRoads(G, FSlateRect(74.f, 812.f, 1846.f, 984.f)); }

	TArray<FGloamPrompt> Row;
	const int32 At = G.Focus - PlateId;
	if (G.Focus >= RoadId) { Row.Add({ EGloamKey::Accept, TEXT("Look at the hatches on this road"), 0.f, false }); }
	else if (Cards.IsValidIndex(At) && Cards[At].bRead) { Row.Add({ EGloamKey::Accept, RoadAt > 0 ? TEXT("Change over and go down (hold)") : TEXT("Go down (hold)"), 0.f, false }); }
	if (bRoads) { Row.Add({ EGloamKey::Next, TEXT("Another road") }); }
	Row.Add({ EGloamKey::Back, TEXT("Stay") });
	G.Prompts(Row);
}

TSharedPtr<FGloamPage> MakeGloamHatchPage() { return MakeShared<UGloamHatchPage>(); }
