#include "Ui/GloamFloorMapPage.h"

#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "HAL/PlatformTime.h"
#include "InputCoreTypes.h"
#include "Ui/GloamFloorMapPaint.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamHud.h"
#include "Ui/GloamPages4.h"
#include "World/GloamDailyDive.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamLayout.h"
#include "World/GloamLevels.h"

UGloamFloorMapPage* UGloamFloorMapPage::Live = nullptr;

namespace GloamFloorMapPageLocal
{
	constexpr float Every = 0.5f;                       // seconds: the game stands still, but the console may change things
	constexpr double OneGo = 0.2;                       // seconds between two steps of the cursor that belong together. The host repeats every 0.1

	const FSlateRect MapPart(48.f, 124.f, 1370.f, 984.f);
	const FSlateRect CardPart(1394.f, 124.f, 1872.f, 516.f);
	const FSlateRect KeyPart(1394.f, 536.f, 1872.f, 984.f);

	// The four corners of a square: the cursor.
	void Corners(FGloamGui& G, const FVector2f& P, float Half, const FLinearColor& Colour)
	{
		const float Long = Half * 0.55f;
		const float Thick = 3.f;
		for (const float X : { -1.f, 1.f })
		{
			for (const float Y : { -1.f, 1.f })
			{
				const FVector2f C = P + FVector2f(X * Half, Y * Half);
				G.Rect(FSlateRect(FMath::Min(C.X, C.X - X * Long), C.Y - Thick * 0.5f, FMath::Max(C.X, C.X - X * Long), C.Y + Thick * 0.5f), Colour);
				G.Rect(FSlateRect(C.X - Thick * 0.5f, FMath::Min(C.Y, C.Y - Y * Long), C.X + Thick * 0.5f, FMath::Max(C.Y, C.Y - Y * Long)), Colour);
			}
		}
	}
}

// ---------------------------------------------------------------- What it shows

UGloamFloorMapPage::~UGloamFloorMapPage()
{
	if (Live == this) { Live = nullptr; }
}

void UGloamFloorMapPage::Opened()
{
	Live = this;
	if (AGloamGameMode* Delve = Mode())
	{
		if (AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Delve)) { Levels->ShutMap(); }        // begins on the hero's own level
		const AGloamWizard* Wizard = AGloamWizard::Find(Delve);
		const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Delve);
		const FIntPoint Stands = Wizard ? Delve->GetFloorInfo().WorldToCell(Wizard->GetActorLocation()) : FIntPoint(-1, -1);
		if (Layout.IsOpen(Stands)) { Paces = GloamLevels::Distances(Layout, Stands); }
	}
	Renew(true);
}

void UGloamFloorMapPage::Closing()
{
	if (AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Host)) { Levels->ShutMap(); }
	if (Live == this) { Live = nullptr; }
}

int32 UGloamFloorMapPage::FirstFocus() const { return MapId; }

bool UGloamFloorMapPage::IsHeroHere() const
{
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Host);
	return !Levels || Levels->ShownLevel() == Levels->HeroLevel();
}

FVector2f UGloamFloorMapPage::HeroCells() const
{
	const AGloamGameMode* Delve = Mode();
	const AGloamWizard* Wizard = Delve ? AGloamWizard::Find(Delve) : nullptr;
	return Wizard ? GloamFloorMap::CellsOf(Delve->GetFloorInfo(), Wizard->GetActorLocation()) : FVector2f::ZeroVector;
}

void UGloamFloorMapPage::Renew(bool bPlace)
{
	AGloamGameMode* Delve = Mode();
	if (!Delve) { return; }
	GloamFloorMap::Renew(*Delve, Sheet);
	Signs.Gather(*Delve, Sheet);
	Signs.Span(Sheet, AreaLow, AreaHigh);
	if (bPlace)
	{
		const FVector2f Here = HeroCells();
		Eye = IsHeroHere() ? GloamFloorMap::Turn(Here.X, Here.Y) : (AreaLow + AreaHigh) * 0.5f;
		Chosen = INDEX_NONE;
		Run = 0;
	}
	Choose();
}

void UGloamFloorMapPage::LookAgain() { Renew(false); }

void UGloamFloorMapPage::Step(float DeltaTime)
{
	Wait -= DeltaTime;
	if (Wait > 0.f) { return; }
	Wait = GloamFloorMapPageLocal::Every;
	Renew(false);
}

FIntPoint UGloamFloorMapPage::CursorCell() const
{
	return GloamFloorMap::CellOf(Signs.Spots.IsValidIndex(Chosen) ? Signs.Spots[Chosen].At : GloamFloorMap::TurnBack(Eye));
}

void UGloamFloorMapPage::Choose()
{
	// A sign that was gone to by name stays chosen as long as the cursor has not left it.
	const bool bStays = Signs.Spots.IsValidIndex(Chosen) && FVector2f::Distance(GloamFloorMap::Turn(Signs.Spots[Chosen].At.X, Signs.Spots[Chosen].At.Y), Eye) < 0.05f;
	if (!bStays) { Chosen = GloamFloorMap::PickSign(Signs.Spots, Eye, GloamFloorMap::SnapReach); }
	AGloamGameMode* Delve = Mode();
	if (!Delve) { Card = FGloamMapCard(); return; }
	const FIntPoint Cell = CursorCell();
	Card = Signs.Spots.IsValidIndex(Chosen) ? GloamFloorMapWords::OfSpot(*Delve, Signs.Spots[Chosen]) : GloamFloorMapWords::OfCell(Sheet, Cell);
	const FGloamFloorInfo& Info = Delve->GetFloorInfo();
	const int32 Index = Info.InGrid(Cell) ? Info.ToIndex(Cell) : INDEX_NONE;
	const bool bFar = Signs.Spots.IsValidIndex(Chosen) && Signs.Spots[Chosen].bAway;        // the way is told, not the thing
	const FString Walk = Paces.IsValidIndex(Index) && Sheet.IsSeen(Cell) ? GloamFloorMapWords::Walk(Paces[Index]) : FString();
	if (!Walk.IsEmpty()) { Card.Lines.Add(Walk + (bFar ? TEXT(", and on from there.") : TEXT("."))); }
}

// ---------------------------------------------------------------- Presses

bool UGloamFloorMapPage::Steer(int32 Id, EGloamKey Direction)
{
	if (Id != MapId) { SetFocus(MapId); }
	if (Sheet.IsEmpty()) { return true; }
	const double Now = FPlatformTime::Seconds();
	Run = Now - LastSteer < GloamFloorMapPageLocal::OneGo ? Run + 1 : 0;
	LastSteer = Now;
	const FIntPoint Way = Direction == EGloamKey::Up ? FIntPoint(0, -1) : Direction == EGloamKey::Down ? FIntPoint(0, 1) : Direction == EGloamKey::Left ? FIntPoint(-1, 0) : FIntPoint(1, 0);
	Eye = GloamFloorMap::Along(Eye, Way, GloamFloorMap::StrideFor(Run), AreaLow, AreaHigh);
	const int32 Was = Chosen;
	Chosen = INDEX_NONE;
	Choose();
	if (Chosen != INDEX_NONE && Chosen != Was) { Cue(EGloamCue::UiMove); }
	return true;                                        // there is nowhere else to go
}

void UGloamFloorMapPage::Drag(int32 Id, const FVector2f& At)
{
	if (Id != MapId || Sheet.IsEmpty()) { return; }
	const FIntPoint Was = CursorCell();
	const FVector2f Cells = ViewIn(MapBox).Back(At);
	Eye = GloamFloorMap::Along(GloamFloorMap::Turn(Cells.X, Cells.Y), FIntPoint(0, 0), 0.f, AreaLow, AreaHigh);
	Chosen = INDEX_NONE;
	Choose();
	bDragged |= CursorCell() != Was;
}

void UGloamFloorMapPage::Accept(int32 Id, bool bByPad)
{
	if (Id >= LevelId && Id < LevelId + GloamLevels::MostLevels) { TurnTo(Id - LevelId); return; }
	if (Id != MapId) { return; }
	// With the mouse the first click goes there, and one more on the same place sets the mark.
	const bool bOnlyMoved = !bByPad && bDragged;
	bDragged = false;
	if (!bOnlyMoved) { Mark(); }
}

bool UGloamFloorMapPage::IsOnMark() const
{
	const AGloamGameMode* Delve = Mode();
	const UGloamHero* Who = Hero();
	if (!Delve || !Who || !GloamFloorMap::IsMarked(Who->Data(), Delve->GetFloorInfo(), FGloamExtrasHand::IsInside(Delve))) { return false; }
	return Who->Data().Below.MarkCell == CursorCell() || (Signs.Spots.IsValidIndex(Chosen) && Signs.Spots[Chosen].Sign == EGloamMapSign::Own);
}

void UGloamFloorMapPage::Mark()
{
	AGloamGameMode* Delve = Mode();
	UGloamHero* Who = Hero();
	if (!Delve || !Who) { return; }
	const FGloamFloorInfo& Info = Delve->GetFloorInfo();
	if (!GloamFloorMap::MayMark(Info, FGloamExtrasHand::IsInside(Delve))) { Deny(Info.IsMooring() ? TEXT("No need for a mark at home.") : TEXT("Marks are for the floor above.")); return; }
	const FIntPoint Cell = CursorCell();
	if (!Info.InGrid(Cell) || !(Sheet.IsSeen(Cell) || Signs.Spots.IsValidIndex(Chosen))) { Deny(TEXT("You have not been there.")); return; }
	// His mark may stand on another level: then the way to it is under the cursor, and the mark itself is meant.
	const FIntPoint Where = IsOnMark() ? Who->Data().Below.MarkCell : Cell;
	Who->Change([&Where](FGloamHeroSave& Data) { return GloamFloorMap::SetMark(Data, Where); });
	Cue(EGloamCue::UiAccept);
	Renew(false);
}

void UGloamFloorMapPage::TurnTo(int32 Level)
{
	AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Host);
	if (!Levels) { return; }
	const int32 Was = Levels->ShownLevel();
	Levels->TurnPage(Level - Was);
	if (Levels->ShownLevel() != Was) { Renew(true); }
}

void UGloamFloorMapPage::NextSignOn()
{
	if (Signs.Spots.Num() == 0) { Deny(); return; }
	const FVector2f Here = IsHeroHere() ? HeroCells() : GloamFloorMap::TurnBack((AreaLow + AreaHigh) * 0.5f);
	Chosen = GloamFloorMap::NextSign(Signs.Spots, Chosen, Here);
	// After the last one back to the hero, and then round again.
	const FVector2f To = Signs.Spots.IsValidIndex(Chosen) ? Signs.Spots[Chosen].At : Here;
	Eye = GloamFloorMap::Turn(To.X, To.Y);
	Cue(EGloamCue::UiMove);
	Choose();
}

void UGloamFloorMapPage::LayOver()
{
	UGloamUi* Screens = Ui();
	UGloamHud* View = Screens ? Screens->GetHud() : nullptr;
	if (!View) { return; }
	View->bMapOpen = true;
	Cue(EGloamCue::UiAccept);
	Screens->CloseScreen();                             // nothing of this page may be touched after it
}

void UGloamFloorMapPage::Press(EGloamKey Key)
{
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Host);
	switch (Key)
	{
	case EGloamKey::Prev: if (Levels) { TurnTo(Levels->ShownLevel() - 1); } break;
	case EGloamKey::Next: if (Levels) { TurnTo(Levels->ShownLevel() + 1); } break;
	case EGloamKey::Act:  NextSignOn(); break;
	case EGloamKey::Mark: LayOver(); break;
	default: break;
	}
}

bool UGloamFloorMapPage::RawKey(const FKey& Key)
{
	// The key that opened it closes it again. On the pad that button is a direction here, so there it is B.
	if (Key != EKeys::Tab) { return false; }
	Cue(EGloamCue::UiBack);
	Back();
	return true;
}

// ---------------------------------------------------------------- Drawing

FGloamMapView UGloamFloorMapPage::ViewIn(const FSlateRect& R) const
{
	FGloamMapView View;
	const FVector2f Space(R.Right - R.Left - 70.f, R.Bottom - R.Top - 70.f);
	View.Middle = GloamStyle::MidOf(R);
	View.Focus = GloamFloorMap::TurnBack((AreaLow + AreaHigh) * 0.5f);
	View.CellSize = GloamFloorMap::CellSizeFor(AreaHigh - AreaLow, Space, 6.f, 34.f);
	View.SignSize = FMath::Clamp(View.CellSize * 0.5f, 8.f, 13.f);
	return View;
}

void UGloamFloorMapPage::DrawHead(FGloamGui& G)
{
	using namespace GloamStyle;
	const AGloamGameMode* Delve = Mode();
	if (!Delve) { return; }
	const FGloamFloorInfo& Info = Delve->GetFloorInfo();
	G.Heading(48.f, 24.f, Info.IsMooring() ? FString(TEXT("The Mooring")) : FString::Printf(TEXT("Floor %d"), Info.Floor), 34.f);
	G.Rule(54.f, 110.f, 900.f);
	G.Fit(FSlateRect(48.f, 77.f, 1100.f, 109.f), GloamFloorMapWords::FloorLine(Info), 21.f, Ink);
	// Sky and hour at the right. A daily floor keeps no hour.
	const UGloamHero* Who = Hero();
	const UGloamDailyDive* Dive = UGloamDailyDive::Get(Host);
	const FString Hour = Who && !(Dive && Dive->IsOn()) ? GloamFloorMapWords::WatchLine(Info, Who->Data().Below.WatchClock) : FString();
	const FString Sky = GloamFloorMapWords::SkyLine(Info);
	float Y = 34.f;
	if (!Hour.IsEmpty()) { G.Fit(FSlateRect(1110.f, Y, 1872.f, Y + 32.f), Hour, 20.f, Amber, EGloamAlign::Right, EGloamFace::Bold); Y += 34.f; }
	if (!Sky.IsEmpty()) { G.Fit(FSlateRect(1110.f, Y, 1872.f, Y + 32.f), Sky, 20.f, Ink, EGloamAlign::Right); }
}

void UGloamFloorMapPage::DrawLevels(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Host);
	const AGloamGameMode* Delve = Mode();
	if (!Levels || !Delve || Levels->NumLevels() < 2) { return; }
	const int32 Count = Levels->NumLevels();
	const float Used = G.Badge(R.Left, R.Top + 22.f, GloamNav::Label(EGloamKey::Prev, G.bPad)) + 12.f;
	const float Behind = G.BadgeWidth(GloamNav::Label(EGloamKey::Next, G.bPad)) + 12.f;
	const float Wide = (R.Right - R.Left - Used - Behind - 12.f * (Count - 1)) / Count;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FSlateRect One = Box(R.Left + Used + Index * (Wide + 12.f), R.Top, Wide, 44.f);
		const bool bShown = Index == Levels->ShownLevel();
		G.Hot(LevelId + Index, One, 0.f, true);
		G.Plate(One, bShown ? Lit : GloamStyle::Plate, bShown ? Amber : BrassDim, 10.f, CutTL | CutBR);
		FString Name = AGloamLevelsKeeper::LevelName(Index, Count).ToString();
		if (Index == Levels->HeroLevel()) { Name += TEXT(", where you are"); }
		if (Index == Delve->GetFloorInfo().Below.SunkLevel) { Name += TEXT(", under water"); }
		G.Fit(Grow(One, -6.f), Name, 19.f, bShown ? Ink : InkDim, EGloamAlign::Centre, bShown ? EGloamFace::Bold : EGloamFace::Body);
	}
	G.Badge(R.Right - Behind + 12.f, R.Top + 22.f, GloamNav::Label(EGloamKey::Next, G.bPad));
}

void UGloamFloorMapPage::DrawCard(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	G.Plate(R, GloamStyle::Plate, Brass, 22.f, CutTL | CutBR);
	const float X = R.Left + 28.f;
	const float Right = R.Right - 24.f;
	float Y = R.Top + 20.f;
	float TextX = X;
	if (Card.Sign < EGloamMapSign::Count)
	{
		GloamFloorMapPaint::Sign(G, Card.Sign, FVector2f(X + 22.f, Y + 30.f), 15.f, 1.f);
		TextX = X + 62.f;
	}
	G.Fit(FSlateRect(TextX, Y, Right, Y + 40.f), Card.Title, 26.f, Card.Sign < EGloamMapSign::Count ? Amber : Card.Colour, EGloamAlign::Left, EGloamFace::Bold);
	if (!Card.Under.IsEmpty()) { G.Fit(FSlateRect(TextX, Y + 38.f, Right, Y + 68.f), Card.Under, 19.f, InkDim); }
	Y += 82.f;
	G.Rect(FSlateRect(X, Y, Right, Y + 2.f), BrassDim);
	Y += 14.f;
	for (const FString& Line : Card.Lines)
	{
		if (Y > R.Bottom - 40.f) { break; }
		Y += G.ParaIn(FSlateRect(X, Y, Right, FMath::Min(Y + 84.f, R.Bottom - 12.f)), Line, 20.f, Ink) + 8.f;
	}
}

// Two columns leave room for short words only.
static FString GloamShortWords(EGloamMapSign Sign, int32 Count, const FString& Usual)
{
	switch (Sign)
	{
	case EGloamMapSign::Start:     return Count > 1 ? Usual : FString(TEXT("Way in"));
	case EGloamMapSign::HatchRead: return Count > 1 ? Usual : FString(TEXT("Hatch, read"));
	case EGloamMapSign::Silt:      return Count > 1 ? Usual : FString(TEXT("Silt to dig"));
	case EGloamMapSign::Folk:      return Count > 1 ? FString::Printf(TEXT("%d people"), Count) : FString(TEXT("Somebody"));
	case EGloamMapSign::Beast:     return Count > 1 ? FString::Printf(TEXT("%d beasts"), Count) : FString(TEXT("Marked beast"));
	case EGloamMapSign::Place:     return Count > 1 ? FString::Printf(TEXT("%d places"), Count) : Usual;
	default:                       return Usual;
	}
}

void UGloamFloorMapPage::DrawKey(FGloamGui& G, const FSlateRect& R)
{
	using namespace GloamStyle;
	const AGloamGameMode* Delve = Mode();
	G.Plate(R, GloamStyle::Plate, BrassDim, 22.f, CutTL | CutBR);
	G.Fit(FSlateRect(R.Left + 28.f, R.Top + 12.f, R.Right - 24.f, R.Top + 44.f), TEXT("On this map"), 20.f, Brass, EGloamAlign::Left, EGloamFace::Bold);
	TArray<EGloamMapSign, TInlineAllocator<24>> Shown;
	for (int32 Index = 0; Index < GloamCount<EGloamMapSign>(); ++Index) { if (Signs.CountOf(static_cast<EGloamMapSign>(Index)) > 0) { Shown.Add(static_cast<EGloamMapSign>(Index)); } }
	// The signs first, with one shape after the other; then the water, when there is any.
	const int32 Water = (Sheet.bAnyWater ? 1 : 0) + (Sheet.bAnyDeep ? 1 : 0);
	const int32 Entries = Shown.Num() + Water;
	const int32 Columns = Entries > 10 ? 2 : 1;
	const int32 Rows = FMath::Max(1, FMath::DivideAndRoundUp(Entries, Columns));
	const float RowHigh = FMath::Min(38.f, (R.Bottom - R.Top - 66.f) / Rows);
	const float Wide = (R.Right - R.Left - 40.f) / Columns;
	auto Place = [&](int32 Index) { return Box(R.Left + 24.f + (Index / Rows) * Wide, R.Top + 50.f + (Index % Rows) * RowHigh, Wide - 8.f, RowHigh); };
	const EGloamEvent Event = Delve ? Delve->GetFloorInfo().Event : EGloamEvent::None;
	for (int32 Index = 0; Index < Shown.Num(); ++Index)
	{
		const FSlateRect One = Place(Index);
		GloamFloorMapPaint::Sign(G, Shown[Index], FVector2f(One.Left + 18.f, (One.Top + One.Bottom) * 0.5f), FMath::Min(9.5f, RowHigh * 0.27f), 1.f);
	}
	for (int32 Index = 0; Index < Water; ++Index)
	{
		// Once as it lies where he wades, once as where he cannot go: with the waves the ground has.
		const FVector2f P = MidOf(Place(Shown.Num() + Index));
		const float X = Place(Shown.Num() + Index).Left + 18.f;
		G.Rect(FSlateRect(X - 14.f, P.Y - 9.f, X + 14.f, P.Y + 9.f), Index == 0 ? FLinearColor(0.04f, 0.20f, 0.34f) : FLinearColor(0.02f, 0.13f, 0.50f));
		const FLinearColor Wave(0.42f, 0.72f, 0.95f, 0.8f);
		if (Index == 0) { G.Rect(FSlateRect(X - 9.f, P.Y - 1.f, X + 6.f, P.Y + 1.f), Wave); }
		else
		{
			G.Rect(FSlateRect(X - 9.f, P.Y - 4.5f, X + 6.f, P.Y - 2.5f), Wave);
			G.Rect(FSlateRect(X - 6.f, P.Y + 2.5f, X + 9.f, P.Y + 4.5f), Wave);
		}
	}
	for (int32 Index = 0; Index < Entries; ++Index)
	{
		const FSlateRect One = Place(Index);
		FString Words = Index < Shown.Num() ? GloamFloorMap::Words(Shown[Index], Signs.CountOf(Shown[Index]), Event) : FString(Index == Shown.Num() ? TEXT("Water: you wade") : TEXT("Too deep to wade"));
		if (Columns > 1 && Index < Shown.Num()) { Words = GloamShortWords(Shown[Index], Signs.CountOf(Shown[Index]), Words); }
		G.Fit(FSlateRect(One.Left + 42.f, One.Top, One.Right, One.Bottom), Words, 18.f, Card.Sign < EGloamMapSign::Count && Index < Shown.Num() && Shown[Index] == Card.Sign ? Amber : Ink);
	}
}

void UGloamFloorMapPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamFloorMapPageLocal;
	GloamHeroParts::Dark(G);
	DrawHead(G);
	const AGloamGameMode* Delve = Mode();
	const AGloamWizard* Wizard = Delve ? AGloamWizard::Find(Delve) : nullptr;
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Host);
	const bool bLevels = Levels && Levels->NumLevels() > 1;

	MapBox = MapPart;
	if (bLevels)
	{
		DrawLevels(G, FSlateRect(MapPart.Left, MapPart.Top, MapPart.Right, MapPart.Top + 44.f));
		MapBox.Top += 56.f;
	}
	G.Hot(MapId, MapBox);
	G.Plate(MapBox, FLinearColor(0.004f, 0.006f, 0.008f), BrassDim, 26.f, CutTL | CutBR);
	if (Sheet.IsEmpty() || !Wizard)
	{
		G.Fit(MapBox, TEXT("Nobody has drawn this one yet"), 27.f, InkDim, EGloamAlign::Centre, EGloamFace::Bold);
	}
	else
	{
		const FGloamMapView View = ViewIn(MapBox);
		GloamFloorMapPaint::All(G, View, Sheet, Signs, *Delve, *Wizard);
		const FVector2f At = Signs.Spots.IsValidIndex(Chosen) ? Signs.Spots[Chosen].At : GloamFloorMap::TurnBack(Eye);
		Corners(G, View.Put(At), Signs.Spots.IsValidIndex(Chosen) ? View.SignSize * 2.1f : FMath::Max(9.f, View.CellSize * 0.8f), WithAlpha(Amber, G.Pulse()));
	}
	DrawCard(G, CardPart);
	DrawKey(G, KeyPart);

	TArray<FGloamPrompt> Row;
	if (Delve && GloamFloorMap::MayMark(Delve->GetFloorInfo(), FGloamExtrasHand::IsInside(Delve))) { Row.Add({ EGloamKey::Accept, IsOnMark() ? TEXT("Take your mark away") : TEXT("Set your mark here"), 0.f, false }); }
	Row.Add({ EGloamKey::Act, TEXT("Next sign") });
	if (bLevels) { Row.Add({ EGloamKey::Next, TEXT("Another level") }); }
	Row.Add({ EGloamKey::Mark, TEXT("Lay it over the view") });
	Row.Add({ EGloamKey::Back, TEXT("Back") });
	G.Prompts(Row);
}

FString UGloamFloorMapPage::Report() const
{
	return FString::Printf(TEXT("level %d, %d cells seen, %d signs, %d bars, cursor on %s: %s"), Sheet.Level + 1, Sheet.SeenCells, Signs.Spots.Num(), Signs.Bars.Num(), *CursorCell().ToString(), *Card.Title);
}

TSharedPtr<FGloamPage> MakeGloamFloorMapPage() { return MakeShared<UGloamFloorMapPage>(); }
