#include "Ui/GloamFloorMapPaint.h"

#include "GloamFoe.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Ui/GloamFloorMapSigns.h"
#include "Ui/GloamWidgets.h"

namespace GloamFloorMapPaintLocal
{
	constexpr float Rim = 0.16f;                    // of a cell: how thick a wall is

	FLinearColor Black(float A) { return FLinearColor(0.f, 0.f, 0.f, 0.82f * A); }
	bool Same(float A, float B) { return FMath::Abs(A - B) < 0.02f; }

	// A piece of the floor, from corner to corner, in cells.
	void Slab(FGloamGui& G, const FGloamMapView& View, float Ax, float Ay, float Bx, float By, const FLinearColor& Colour)
	{
		const FVector2f Quad[] = { View.Put(FVector2f(Ax, Ay)), View.Put(FVector2f(Bx, Ay)), View.Put(FVector2f(Bx, By)), View.Put(FVector2f(Ax, By)) };
		G.Poly(Quad, Colour);
	}

	void Three(FGloamGui& G, const FVector2f& A, const FVector2f& B, const FVector2f& C, const FLinearColor& Colour)
	{
		const FVector2f Shape[] = { A, B, C };
		G.Poly(Shape, Colour);
	}

	void Gem(FGloamGui& G, const FVector2f& P, float Wide, float High, const FLinearColor& Colour)
	{
		const FVector2f Shape[] = { P + FVector2f(0.f, -High), P + FVector2f(Wide, 0.f), P + FVector2f(0.f, High), P + FVector2f(-Wide, 0.f) };
		G.Poly(Shape, Colour);
	}

	// A box around a point, moved by a share of the size.
	FSlateRect Block(const FVector2f& P, float Left, float Top, float Right, float Bottom) { return FSlateRect(P.X + Left, P.Y + Top, P.X + Right, P.Y + Bottom); }

	FLinearColor WaterColour(EGloamWater Depth, float A)
	{
		switch (Depth)
		{
		case EGloamWater::Ankle: return FLinearColor(0.05f, 0.15f, 0.20f, 0.85f * A);
		case EGloamWater::Knee:  return FLinearColor(0.04f, 0.20f, 0.34f, 0.88f * A);
		default:                 return FLinearColor(0.02f, 0.13f, 0.50f, 0.92f * A);
		}
	}
}

float FGloamMapView::FadeAt(float X, float Y) const
{
	if (Reach >= GloamConst::MaxGrid) { return Strength; }
	const float Away = FMath::Max(FMath::Abs(X - Focus.X), FMath::Abs(Y - Focus.Y));
	return FMath::Clamp((Reach + 0.5f - Away) / 1.5f, 0.f, 1.f) * Strength;
}

// ---------------------------------------------------------------- Signs

void GloamFloorMapPaint::Sign(FGloamGui& G, EGloamMapSign Which, const FVector2f& P, float Size, float A)
{
	using namespace GloamFloorMapPaintLocal;
	using S = EGloamMapSign;
	const float K = Size;
	const FLinearColor Tone = GloamStyle::WithAlpha(GloamFloorMap::Row(Which).Colour, A);
	const FLinearColor Dark = Black(A);
	const FLinearColor Hollow = GloamStyle::WithAlpha(GloamStyle::Night, A);
	switch (Which)
	{
	case S::Start:                                  // two steps of a foot rail
		G.Rect(Block(P, -K * 0.9f, -K * 0.5f, K * 0.9f, -K * 0.2f), Tone);
		G.Rect(Block(P, -K * 0.9f, K * 0.2f, K * 0.9f, K * 0.5f), Tone);
		break;

	case S::Hatch:                                  // a trapdoor on its corner. With its plate read a light shows in it
	case S::HatchRead:
		Gem(G, P, K * 1.75f, K * 1.75f, Dark);
		Gem(G, P, K * 1.5f, K * 1.5f, Tone);
		Gem(G, P, K * 0.8f, K * 0.8f, Hollow);
		if (Which == S::HatchRead) { G.Disc(P, K * 0.4f, GloamStyle::WithAlpha(GloamStyle::Ink, A)); }
		break;

	case S::WayDown:
		Three(G, P + FVector2f(-K * 1.5f, -K * 1.1f), P + FVector2f(K * 1.5f, -K * 1.1f), P + FVector2f(0.f, K * 1.6f), Dark);
		Three(G, P + FVector2f(-K, -K * 0.8f), P + FVector2f(K, -K * 0.8f), P + FVector2f(0.f, K), Tone);
		break;

	case S::WayUp:
		Three(G, P + FVector2f(K * 1.5f, K * 1.1f), P + FVector2f(-K * 1.5f, K * 1.1f), P + FVector2f(0.f, -K * 1.6f), Dark);
		Three(G, P + FVector2f(K, K * 0.8f), P + FVector2f(-K, K * 0.8f), P + FVector2f(0.f, -K), Tone);
		break;

	case S::Shut:                                   // a grating
		G.Rect(Block(P, -K, -K, K, K), Dark);
		for (int32 Bar = -1; Bar <= 1; ++Bar) { G.Rect(Block(P, K * (Bar * 0.6f - 0.14f), -K * 0.85f, K * (Bar * 0.6f + 0.14f), K * 0.85f), Tone); }
		G.Rect(Block(P, -K * 0.85f, -K * 0.14f, K * 0.85f, K * 0.14f), Tone);
		break;

	case S::Lock:                                   // a padlock
		G.Disc(P + FVector2f(0.f, -K * 0.35f), K * 0.95f, Dark);
		G.Rect(Block(P, -K * 1.05f, -K * 0.35f, K * 1.05f, K * 1.15f), Dark);
		G.Band(P + FVector2f(0.f, -K * 0.3f), K * 0.42f, K * 0.72f, -90.f, 180.f, Tone);
		G.Rect(Block(P, -K * 0.85f, -K * 0.2f, K * 0.85f, K * 0.95f), Tone);
		G.Rect(Block(P, -K * 0.14f, K * 0.12f, K * 0.14f, K * 0.65f), Hollow);
		break;

	case S::Bolt:                                   // a bar through two eyes
		G.Rect(Block(P, -K * 1.35f, -K * 0.8f, K * 1.35f, K * 0.8f), Dark);
		G.Rect(Block(P, -K * 1.2f, -K * 0.2f, K * 1.2f, K * 0.2f), Tone);
		G.Rect(Block(P, -K * 0.75f, -K * 0.62f, -K * 0.4f, K * 0.62f), Tone);
		G.Rect(Block(P, K * 0.4f, -K * 0.62f, K * 0.75f, K * 0.62f), Tone);
		break;

	case S::Silt:                                   // three heaps
		G.Disc(P + FVector2f(0.f, -K * 0.35f), K * 0.75f, Dark);
		G.Disc(P + FVector2f(-K * 0.65f, K * 0.4f), K * 0.75f, Dark);
		G.Disc(P + FVector2f(K * 0.65f, K * 0.4f), K * 0.75f, Dark);
		G.Disc(P + FVector2f(0.f, -K * 0.35f), K * 0.5f, Tone);
		G.Disc(P + FVector2f(-K * 0.65f, K * 0.4f), K * 0.5f, Tone);
		G.Disc(P + FVector2f(K * 0.65f, K * 0.4f), K * 0.5f, Tone);
		break;

	case S::Key:
		G.Disc(P + FVector2f(-K * 0.7f, 0.f), K * 0.8f, Dark);
		G.Rect(Block(P, -K * 0.6f, -K * 0.35f, K * 1.45f, K * 0.75f), Dark);
		G.Band(P + FVector2f(-K * 0.7f, 0.f), K * 0.25f, K * 0.6f, 0.f, 360.f, Tone);
		G.Rect(Block(P, -K * 0.15f, -K * 0.16f, K * 1.3f, K * 0.16f), Tone);
		G.Rect(Block(P, K * 0.65f, K * 0.1f, K * 0.88f, K * 0.6f), Tone);
		G.Rect(Block(P, K * 1.07f, K * 0.1f, K * 1.3f, K * 0.6f), Tone);
		break;

	case S::Chest:
		G.Rect(Block(P, -K - 1.5f, -K * 0.75f - 1.5f, K + 1.5f, K * 0.75f + 1.5f), Dark);
		G.Rect(Block(P, -K, -K * 0.75f, K, K * 0.75f), Tone);
		G.Rect(Block(P, -K, -K * 0.2f, K, -K * 0.2f + 1.5f), Dark);
		G.Rect(Block(P, -1.5f, -K * 0.35f, 1.5f, K * 0.15f), Dark);
		break;

	case S::Shrine:                                 // a cairn: a triangle on a foot
		Three(G, P + FVector2f(0.f, -K * 1.5f), P + FVector2f(K * 1.15f, K * 0.7f), P + FVector2f(-K * 1.15f, K * 0.7f), Dark);
		G.Rect(Block(P, -K * 1.2f, K * 0.55f, K * 1.2f, K * 1.15f), Dark);
		Three(G, P + FVector2f(0.f, -K * 1.15f), P + FVector2f(K * 0.75f, K * 0.45f), P + FVector2f(-K * 0.75f, K * 0.45f), Tone);
		G.Rect(Block(P, -K * 1.05f, K * 0.65f, K * 1.05f, K * 0.95f), Tone);
		break;

	case S::Event:                                  // a ring around a dot
		G.Disc(P, K * 1.4f, Dark);
		G.Band(P, K * 0.9f, K * 1.2f, 0.f, 360.f, Tone);
		G.Disc(P, K * 0.38f, Tone);
		break;

	case S::Landmark:                               // a star with four points
		Gem(G, P, K * 0.75f, K * 1.85f, Dark);
		Gem(G, P, K * 1.85f, K * 0.75f, Dark);
		Gem(G, P, K * 0.45f, K * 1.5f, Tone);
		Gem(G, P, K * 1.5f, K * 0.45f, Tone);
		break;

	case S::SideDoor:                               // an archway
		G.Disc(P + FVector2f(0.f, -K * 0.25f), K * 1.05f, Dark);
		G.Rect(Block(P, -K * 1.05f, -K * 0.25f, K * 1.05f, K * 1.2f), Dark);
		G.Sector(P + FVector2f(0.f, -K * 0.25f), K * 0.88f, -90.f, 180.f, Tone);
		G.Rect(Block(P, -K * 0.88f, -K * 0.27f, K * 0.88f, K * 1.05f), Tone);
		G.Sector(P + FVector2f(0.f, -K * 0.15f), K * 0.48f, -90.f, 180.f, Hollow);
		G.Rect(Block(P, -K * 0.48f, -K * 0.17f, K * 0.48f, K * 1.05f), Hollow);
		break;

	case S::Rest:                                   // a flame over a log
		G.Disc(P + FVector2f(0.f, K * 0.15f), K * 0.9f, Dark);
		Three(G, P + FVector2f(-K * 0.8f, -K * 0.1f), P + FVector2f(K * 0.1f, -K * 1.65f), P + FVector2f(K * 0.8f, -K * 0.1f), Dark);
		G.Disc(P + FVector2f(0.f, K * 0.15f), K * 0.6f, Tone);
		Three(G, P + FVector2f(-K * 0.57f, 0.f), P + FVector2f(K * 0.1f, -K * 1.3f), P + FVector2f(K * 0.57f, 0.f), Tone);
		G.Disc(P + FVector2f(0.f, K * 0.32f), K * 0.26f, Hollow);
		G.Rect(Block(P, -K * 1.1f, K * 0.85f, K * 1.1f, K * 1.15f), Tone);
		break;

	case S::Machine:                                // a cogwheel
		G.Disc(P, K * 1.4f, Dark);
		for (int32 Tooth = 0; Tooth < 6; ++Tooth) { G.Sector(P, K * 1.25f, Tooth * 60.f - 13.f, 26.f, Tone); }
		G.Disc(P, K * 0.88f, Tone);
		G.Disc(P, K * 0.36f, Hollow);
		break;

	case S::Pool:                                   // a fish
		Gem(G, P + FVector2f(-K * 0.2f, 0.f), K * 1.3f, K * 0.85f, Dark);
		Three(G, P + FVector2f(K * 0.35f, 0.f), P + FVector2f(K * 1.55f, -K * 0.95f), P + FVector2f(K * 1.55f, K * 0.95f), Dark);
		Gem(G, P + FVector2f(-K * 0.2f, 0.f), K * 1.0f, K * 0.58f, Tone);
		Three(G, P + FVector2f(K * 0.5f, 0.f), P + FVector2f(K * 1.3f, -K * 0.65f), P + FVector2f(K * 1.3f, K * 0.65f), Tone);
		break;

	case S::Bell:
	{
		const FVector2f Back[] = { P + FVector2f(-K * 0.55f, -K * 1.1f), P + FVector2f(K * 0.55f, -K * 1.1f), P + FVector2f(K * 1.2f, K * 0.85f), P + FVector2f(-K * 1.2f, K * 0.85f) };
		const FVector2f Front[] = { P + FVector2f(-K * 0.38f, -K * 0.9f), P + FVector2f(K * 0.38f, -K * 0.9f), P + FVector2f(K * 0.95f, K * 0.6f), P + FVector2f(-K * 0.95f, K * 0.6f) };
		G.Poly(Back, Dark);
		G.Disc(P + FVector2f(0.f, K * 0.85f), K * 0.48f, Dark);
		G.Poly(Front, Tone);
		G.Disc(P + FVector2f(0.f, K * 0.85f), K * 0.28f, Tone);
		break;
	}

	case S::Folk:                                   // head and shoulders
		G.Disc(P + FVector2f(0.f, -K * 0.45f), K * 0.75f, Dark);
		G.Sector(P + FVector2f(0.f, K * 1.1f), K * 1.15f, -90.f, 180.f, Dark);
		G.Disc(P + FVector2f(0.f, -K * 0.45f), K * 0.5f, Tone);
		G.Sector(P + FVector2f(0.f, K * 0.98f), K * 0.88f, -90.f, 180.f, Tone);
		break;

	case S::Beast:                                  // horns over an eye
	{
		const float Wide = K * 1.25f;
		const FVector2f Eye = P + FVector2f(0.f, K * 0.25f);
		G.Disc(Eye, Wide + 1.5f, Dark);
		for (const float Side : { -1.f, 1.f }) { Three(G, P + FVector2f(Side * Wide * 0.95f, 0.f), P + FVector2f(Side * Wide * 1.25f, -K * 1.7f), P + FVector2f(Side * Wide * 0.25f, -K * 0.6f), Tone); }
		G.Disc(Eye, Wide * 0.85f, Tone);
		G.Disc(Eye, Wide * 0.35f, Hollow);
		break;
	}

	case S::Own:                                    // a pennant on a pole; its foot stands on the place
		G.Rect(Block(P, -K * 0.35f, -K * 2.1f, K * 0.35f, K * 0.3f), Dark);
		Three(G, P + FVector2f(-K * 0.1f, -K * 2.25f), P + FVector2f(K * 1.75f, -K * 1.4f), P + FVector2f(-K * 0.1f, -K * 0.5f), Dark);
		G.Rect(Block(P, -K * 0.14f, -K * 1.9f, K * 0.14f, K * 0.1f), Tone);
		Three(G, P + FVector2f(K * 0.14f, -K * 1.9f), P + FVector2f(K * 1.35f, -K * 1.4f), P + FVector2f(K * 0.14f, -K * 0.85f), Tone);
		G.Disc(P, K * 0.3f, Tone);
		break;

	default:                                        // a pin that points down at the place
		Three(G, P + FVector2f(-K - 2.5f, -K * 1.5f - 1.5f), P + FVector2f(K + 2.5f, -K * 1.5f - 1.5f), P + FVector2f(0.f, K * 0.6f + 3.f), Dark);
		Three(G, P + FVector2f(-K, -K * 1.5f), P + FVector2f(K, -K * 1.5f), P + FVector2f(0.f, K * 0.6f), Tone);
		G.Disc(P + FVector2f(0.f, -K * 0.95f), K * 0.3f, Hollow);
		break;
	}
}

// ---------------------------------------------------------------- The ground

void GloamFloorMapPaint::Ground(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet)
{
	using namespace GloamFloorMapPaintLocal;
	if (Sheet.IsEmpty()) { return; }
	const FIntPoint Here = GloamFloorMap::CellOf(View.Focus);
	const int32 X0 = FMath::Max(Sheet.CellLow.X, Here.X - View.Reach - 1);
	const int32 X1 = FMath::Min(Sheet.CellHigh.X, Here.X + View.Reach + 1);
	const int32 Y0 = FMath::Max(Sheet.CellLow.Y, Here.Y - View.Reach - 1);
	const int32 Y1 = FMath::Min(Sheet.CellHigh.Y, Here.Y + View.Reach + 1);
	auto Fade = [&View](int32 X, int32 Y) { return View.FadeAt(X + 0.5f, Y + 0.5f); };

	// A big floor has thousands of cells. Neighbours in a row that look the same are drawn as one long piece.
	for (int32 Y = Y0; Y <= Y1; ++Y)
	{
		for (int32 X = X0; X <= X1; ++X)
		{
			const uint8 Kind = Sheet.LookAt(X, Y);
			if (Kind == FGloamMapSheet::Unseen) { continue; }
			const float A = Fade(X, Y);
			if (A <= 0.01f) { continue; }
			const EGloamWater Depth = Sheet.WaterAt(X, Y);
			const int32 From = X;
			while (X < X1 && Sheet.LookAt(X + 1, Y) == Kind && Sheet.WaterAt(X + 1, Y) == Depth && Same(Fade(X + 1, Y), A)) { ++X; }
			const FLinearColor Tone = Depth != EGloamWater::Dry ? WaterColour(Depth, A)
				: Kind == FGloamMapSheet::Room ? FLinearColor(0.10f, 0.12f, 0.13f, 0.80f * A) : FLinearColor(0.055f, 0.065f, 0.075f, 0.80f * A);
			Slab(G, View, static_cast<float>(From), static_cast<float>(Y), X + 1.f, Y + 1.f, Tone);
		}
	}

	// Waves say the same as the colour: one now and then where he wades, two in every cell where he cannot go.
	if (Sheet.bAnyWater)
	{
		const float Long = FMath::Max(2.f, View.CellSize * 0.32f);
		const float Thick = FMath::Clamp(View.CellSize * 0.09f, 1.f, 2.5f);
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			for (int32 X = X0; X <= X1; ++X)
			{
				const EGloamWater Depth = Sheet.WaterAt(X, Y);
				if (Depth < EGloamWater::Knee || (Depth == EGloamWater::Knee && (X + Y * 2) % 3 != 0)) { continue; }
				const float A = Fade(X, Y);
				if (A <= 0.01f) { continue; }
				const FVector2f P = View.Put(GloamFloorMap::MidOf(FIntPoint(X, Y)));
				const FLinearColor Tone(0.42f, 0.72f, 0.95f, 0.55f * A);
				const float Up = Depth == EGloamWater::Deep ? View.CellSize * 0.16f : 0.f;
				G.Rect(FSlateRect(P.X - Long, P.Y - Up - Thick * 0.5f, P.X + Long * 0.6f, P.Y - Up + Thick * 0.5f), Tone);
				if (Depth == EGloamWater::Deep) { G.Rect(FSlateRect(P.X - Long * 0.6f, P.Y + Up - Thick * 0.5f, P.X + Long, P.Y + Up + Thick * 0.5f), Tone); }
			}
		}
	}

	// Walls in the two directions, merged the same way.
	struct FSide { uint8 Bit; bool bAlongX; bool bLow; };
	static constexpr FSide Sides[] = { { FGloamMapSheet::WallLowY, true, true }, { FGloamMapSheet::WallHighY, true, false }, { FGloamMapSheet::WallLowX, false, true }, { FGloamMapSheet::WallHighX, false, false } };
	for (const FSide& Side : Sides)
	{
		const int32 Lane0 = Side.bAlongX ? Y0 : X0;
		const int32 Lane1 = Side.bAlongX ? Y1 : X1;
		const int32 Run0 = Side.bAlongX ? X0 : Y0;
		const int32 Run1 = Side.bAlongX ? X1 : Y1;
		for (int32 Lane = Lane0; Lane <= Lane1; ++Lane)
		{
			auto Is = [&](int32 Run) { return ((Side.bAlongX ? Sheet.WallsAt(Run, Lane) : Sheet.WallsAt(Lane, Run)) & Side.Bit) != 0; };
			auto FadeOf = [&](int32 Run) { return Side.bAlongX ? Fade(Run, Lane) : Fade(Lane, Run); };
			for (int32 Run = Run0; Run <= Run1; ++Run)
			{
				if (!Is(Run)) { continue; }
				const float A = FadeOf(Run);
				if (A <= 0.01f) { continue; }
				const int32 From = Run;
				while (Run < Run1 && Is(Run + 1) && Same(FadeOf(Run + 1), A)) { ++Run; }
				const float Low = Side.bLow ? static_cast<float>(Lane) : Lane + 1.f - Rim;
				const FLinearColor Tone(0.36f, 0.33f, 0.26f, 0.85f * A);
				if (Side.bAlongX) { Slab(G, View, static_cast<float>(From), Low, Run + 1.f, Low + Rim, Tone); }
				else { Slab(G, View, Low, static_cast<float>(From), Low + Rim, Run + 1.f, Tone); }
			}
		}
	}
}

void GloamFloorMapPaint::Bars(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet, const FGloamMapSigns& Signs)
{
	using namespace GloamFloorMapPaintLocal;
	for (const FGloamMapBar& Bar : Signs.Bars)
	{
		const FVector2f Middle = (GloamFloorMap::MidOf(Bar.A) + GloamFloorMap::MidOf(Bar.B)) * 0.5f;
		const float A = View.FadeAt(Middle.X, Middle.Y);
		if (A <= 0.01f) { continue; }
		const bool bAcrossX = Bar.A.X != Bar.B.X;                               // the way through lies along X, so the bar lies along Y
		// A door is thin, a gate thick, silt fills the whole passage.
		const float Half = Bar.Kind == EGloamMapBar::Door ? 0.10f : Bar.Kind == EGloamMapBar::Gate ? 0.19f : 0.34f;
		const FLinearColor Tone = Bar.Kind == EGloamMapBar::Door ? FLinearColor(0.50f, 0.33f, 0.14f, A)
			: Bar.Kind == EGloamMapBar::Gate ? FLinearColor(0.72f, 0.72f, 0.70f, A) : FLinearColor(0.33f, 0.26f, 0.17f, 0.95f * A);
		const FVector2f Wide = bAcrossX ? FVector2f(Half, 0.5f) : FVector2f(0.5f, Half);
		Slab(G, View, Middle.X - Wide.X, Middle.Y - Wide.Y, Middle.X + Wide.X, Middle.Y + Wide.Y, Tone);
	}
}

// ---------------------------------------------------------------- What stands and moves on it

void GloamFloorMapPaint::Spots(FGloamGui& G, const FGloamMapView& View, const FGloamMapSigns& Signs)
{
	for (const FGloamMapSpot& One : Signs.Spots)
	{
		FVector2f At = One.At;
		float A = View.FadeAt(At.X, At.Y);
		if (One.bHunted)
		{
			// Too far for the small map: at its rim, in the right direction.
			const FVector2f Away = At - View.Focus;
			const float Far = FMath::Max(FMath::Abs(Away.X), FMath::Abs(Away.Y));
			if (Far > View.Reach) { At = View.Focus + Away * (View.Reach / Far); }
			A = View.Strength * (One.Sign == EGloamMapSign::Landmark || One.Sign == EGloamMapSign::Own ? 0.9f : 0.65f + 0.35f * G.Pulse());
		}
		if (A <= 0.f) { continue; }
		Sign(G, One.Sign, View.Put(At), View.SignSize, One.bPale ? A * 0.45f : A);
	}
}

void GloamFloorMapPaint::Foes(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet, const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	for (const TWeakObjectPtr<AGloamFoe>& Weak : Mode.GetFoes())
	{
		const AGloamFoe* Foe = Weak.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware()) { continue; }
		const FVector At = Foe->GetActorLocation();
		if (!Sheet.IsSeen(Info.WorldToCell(At))) { continue; }
		const FVector2f Cells = GloamFloorMap::CellsOf(Info, At);
		const float A = View.FadeAt(Cells.X, Cells.Y);
		const float Size = Foe->IsBoss() ? 8.f : Foe->IsElite() ? 6.f : 3.5f;
		if (A > 0.f) { GloamFloorMapPaintLocal::Gem(G, View.Put(Cells), Size, Size, GloamStyle::WithAlpha(GloamStyle::Coral, A)); }
	}
}

void GloamFloorMapPaint::Hero(FGloamGui& G, const FGloamMapView& View, const AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	const AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(&Mode);
	if (Levels && Levels->ShownLevel() != Levels->HeroLevel()) { return; }
	const FVector2f Spot = View.Put(GloamFloorMap::CellsOf(Mode.GetFloorInfo(), Wizard.GetActorLocation()));
	const FVector Aim = Wizard.GetAim();
	const FVector2f Ahead = GloamFloorMap::Turn(static_cast<float>(Aim.X), static_cast<float>(Aim.Y)).GetSafeNormal();
	const FVector2f Across(-Ahead.Y, Ahead.X);
	// The arrow has a notch, so it is drawn as two triangles.
	const FVector2f Tip = Spot + Ahead * 11.f;
	const FVector2f Notch = Spot - Ahead * 3.f;
	GloamFloorMapPaintLocal::Three(G, Tip, Spot - Ahead * 7.f + Across * 7.f, Notch, GloamStyle::Amber);
	GloamFloorMapPaintLocal::Three(G, Tip, Notch, Spot - Ahead * 7.f - Across * 7.f, GloamStyle::Amber);
}

void GloamFloorMapPaint::All(FGloamGui& G, const FGloamMapView& View, const FGloamMapSheet& Sheet, const FGloamMapSigns& Signs, const AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	Ground(G, View, Sheet);
	Bars(G, View, Sheet, Signs);
	Spots(G, View, Signs);
	Foes(G, View, Sheet, Mode);
	Hero(G, View, Mode, Wizard);
}

float GloamFloorMapPaint::Key(FGloamGui& G, const FGloamMapSigns& Signs, EGloamEvent Event, float MiddleX, float Y, float Long)
{
	constexpr float Size = 18.f;
	constexpr float Step = 34.f;
	struct FEntry { EGloamMapSign Sign; FString Label; float Wide; };
	TArray<FEntry, TInlineAllocator<24>> Entries;
	for (int32 Index = 0; Index < GloamCount<EGloamMapSign>(); ++Index)
	{
		const EGloamMapSign Which = static_cast<EGloamMapSign>(Index);
		const int32 Count = Signs.CountOf(Which);
		if (Count == 0 || Which == EGloamMapSign::Start) { continue; }
		FEntry& One = Entries.AddDefaulted_GetRef();
		One.Sign = Which;
		One.Label = GloamFloorMap::Words(Which, Count, Event);
		One.Wide = 34.f + G.Measure(One.Label, Size).X + 34.f;
	}
	float Used = 0.f;
	for (int32 First = 0; First < Entries.Num(); )
	{
		int32 Next = First;
		float Total = 0.f;
		while (Next < Entries.Num() && (Next == First || Total + Entries[Next].Wide <= Long)) { Total += Entries[Next++].Wide; }
		float X = MiddleX - Total * 0.5f + 17.f;
		for (int32 Index = First; Index < Next; ++Index)
		{
			Sign(G, Entries[Index].Sign, FVector2f(X + 12.f, Y + Used + 16.f), 8.f, 1.f);
			G.Shadowed(X + 34.f, Y + Used, Entries[Index].Label, Size, GloamStyle::Ink);
			X += Entries[Index].Wide;
		}
		Used += Step;
		First = Next;
	}
	return Used;
}
