#include "Ui/GloamFloorMapHud.h"

#include "GloamController.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Ui/GloamFloorMapPaint.h"
#include "Ui/GloamWidgets.h"

namespace GloamFloorMapHudLocal
{
	constexpr float SheetEvery = 0.1f;              // seconds: the hero walks a cell in less than one
	constexpr float SignsEvery = 0.5f;
	constexpr int32 SmallReach = 8;                 // cells to each side
}

void FGloamHudMap::Forget()
{
	Sheet.Forget();
	Signs.Forget();
	Page = INDEX_NONE;
	Hurry();
}

void FGloamHudMap::Step(const UObject* WorldContext, float DeltaTime)
{
	using namespace GloamFloorMapHudLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	if (!Mode || !GloamFloorMap::IsSomewhere(Mode->GetFloorInfo())) { return; }
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(Mode);
	const int32 Shown = Levels ? Levels->ShownLevel() : 0;
	const FIntPoint Here(Mode->GetFloorInfo().Floor, Mode->GetFloorInfo().Seed);
	if (Shown != Page || Here != Place)
	{
		Page = Shown;
		Place = Here;
		Hurry();
	}
	SheetWait -= DeltaTime;
	SignWait -= DeltaTime;
	if (SheetWait <= 0.f)
	{
		SheetWait = SheetEvery;
		GloamFloorMap::Renew(*Mode, Sheet);
	}
	if (SignWait <= 0.f)
	{
		SignWait = SignsEvery;
		Signs.Gather(*Mode, Sheet);
	}
}

void FGloamHudMap::DrawSmall(FGloamGui& G, const AGloamGameMode& Mode, const AGloamWizard& Wizard, const FVector2f& Middle, float Half) const
{
	using namespace GloamFloorMapHudLocal;
	FGloamMapView View;
	View.Middle = Middle;
	View.Focus = GloamFloorMap::CellsOf(Mode.GetFloorInfo(), Wizard.GetActorLocation());
	View.CellSize = Half / ((SmallReach + 0.5f) * UE_SQRT_2);        // Half is the reach along a diagonal
	View.Reach = SmallReach;
	View.SignSize = FMath::Clamp(View.CellSize * 0.42f, 6.f, 9.f);
	GloamFloorMapPaint::All(G, View, Sheet, Signs, Mode, Wizard);
}

// The explored part of the level, as large as it fits, with a key to the signs.
void FGloamHudMap::DrawLarge(FGloamGui& G, const AGloamGameMode& Mode, const AGloamWizard& Wizard, bool bTurns) const
{
	using namespace GloamStyle;
	const FVector2f Middle(G.Wide * 0.5f, G.High * 0.42f);
	FVector2f Half(300.f, 90.f);
	if (!Sheet.IsEmpty())
	{
		FVector2f Low, High;
		Signs.Span(Sheet, Low, High);
		const FVector2f Span = High - Low;
		FGloamMapView View;
		View.Middle = Middle;
		View.Focus = GloamFloorMap::TurnBack((Low + High) * 0.5f);
		View.CellSize = GloamFloorMap::CellSizeFor(Span, FVector2f(G.Wide * 0.6f, G.High * 0.58f), 5.f, 22.f)      /* the words below it stay clear of the map */;
		View.Strength = 0.88f;
		View.SignSize = FMath::Clamp(View.CellSize * 0.42f, 6.f, 9.f);
		Half = Span * View.CellSize * 0.5f + FVector2f(70.f, 50.f);
		G.FadeAcross(FSlateRect(Middle.X - Half.X, Middle.Y - Half.Y, Middle.X, Middle.Y + Half.Y), FLinearColor(0.f, 0.f, 0.f, 0.12f), FLinearColor(0.f, 0.f, 0.f, 0.36f));
		G.FadeAcross(FSlateRect(Middle.X, Middle.Y - Half.Y, Middle.X + Half.X, Middle.Y + Half.Y), FLinearColor(0.f, 0.f, 0.f, 0.36f), FLinearColor(0.f, 0.f, 0.f, 0.12f));
		GloamFloorMapPaint::All(G, View, Sheet, Signs, Mode, Wizard);
	}
	if (const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(&Mode))
	{
		FString Title = Levels->PageTitle().ToString();
		// Only while the button is held do the two shoulder buttons belong to the map.
		if (bTurns) { Title += FString::Printf(TEXT("     %s / %s"), *AGloamController::ButtonLabel(EGloamInput::Spell4, G.bPad).ToString(), *AGloamController::ButtonLabel(EGloamInput::Spell3, G.bPad).ToString()); }
		G.Shadowed(Middle.X, FMath::Max(24.f, Middle.Y - Half.Y - 14.f), Title, 24.f, Amber, EGloamAlign::Centre, EGloamFace::Bold);
	}
	GloamFloorMapPaint::Key(G, Signs, Mode.GetFloorInfo().Event, Middle.X, FMath::Min(Middle.Y + Half.Y - 32.f, G.High - 296.f), G.Wide * 0.48f);      // between the lantern and the skills
}
