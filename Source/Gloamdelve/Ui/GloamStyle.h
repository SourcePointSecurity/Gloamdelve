// Colours, fonts and a small painter used by the HUD and every screen.
// Everything is drawn in a design space 1080 units high, so one set of numbers serves every resolution.
#pragma once

#include "GloamTypes.h"
#include "Fonts/SlateFontInfo.h"
#include "Layout/Geometry.h"
#include "Layout/SlateRect.h"
#include "Rendering/RenderingCommon.h"

class FSlateWindowElementList;
struct FSlateBrush;

enum class EGloamFace : uint8 { Body, Bold, Light };
enum class EGloamAlign : uint8 { Left, Centre, Right };

namespace GloamStyle
{
	inline const FLinearColor Night(0.006f, 0.008f, 0.010f);       // behind everything
	inline const FLinearColor Plate(0.018f, 0.024f, 0.030f);       // panels
	inline const FLinearColor Raised(0.040f, 0.052f, 0.063f);      // buttons and rows
	inline const FLinearColor Lit(0.095f, 0.078f, 0.050f);         // the focused button or row
	inline const FLinearColor Brass(0.55f, 0.38f, 0.14f);
	inline const FLinearColor BrassDim(0.16f, 0.12f, 0.06f);
	inline const FLinearColor Amber(1.00f, 0.58f, 0.22f);
	inline const FLinearColor Teal(0.05f, 0.75f, 0.62f);           // only ever means "good"
	inline const FLinearColor Coral(1.00f, 0.25f, 0.20f);
	inline const FLinearColor Worse(0.62f, 0.27f, 0.17f);
	inline const FLinearColor ManaBlue(0.16f, 0.32f, 0.78f);
	inline const FLinearColor Ink(0.76f, 0.73f, 0.66f);            // body text
	inline const FLinearColor InkDim(0.33f, 0.34f, 0.33f);         // secondary text

	FSlateFontInfo Font(float Size, EGloamFace Face = EGloamFace::Body, int32 Spacing = 0);
	inline FLinearColor WithAlpha(const FLinearColor& Colour, float A) { return FLinearColor(Colour.R, Colour.G, Colour.B, A); }
	inline FSlateRect Box(float X, float Y, float Wide, float High) { return FSlateRect(X, Y, X + Wide, Y + High); }
	inline FSlateRect Grow(const FSlateRect& R, float By) { return FSlateRect(R.Left - By, R.Top - By, R.Right + By, R.Bottom + By); }

	inline FVector2f MidOf(const FSlateRect& R) { return FVector2f((R.Left + R.Right) * 0.5f, (R.Top + R.Bottom) * 0.5f); }

	// A point on a circle. 0 degrees is up and angles run clockwise.
	inline FVector2f Around(const FVector2f& Centre, float Radius, float Degrees)
	{
		const float A = FMath::DegreesToRadians(Degrees);
		return FVector2f(Centre.X + Radius * FMath::Sin(A), Centre.Y - Radius * FMath::Cos(A));
	}

	// Corner bits for cut shapes.
	inline constexpr uint8 CutTL = 1;
	inline constexpr uint8 CutTR = 2;
	inline constexpr uint8 CutBR = 4;
	inline constexpr uint8 CutBL = 8;
	inline constexpr uint8 CutAll = 15;
	TArray<FVector2f> CutShape(const FSlateRect& R, float Cut, uint8 Corners);

	FString Clock(float Seconds);                                   // "3 h 20 min"
	FString Short(double Value);                                    // GloamRules::ShortNumber as a string
	FString Percent(float Fraction, int32 Decimals = 0);
	inline FString SignedPercent(float Fraction, int32 Decimals = 0)
	{
		return (Fraction > 0.f ? TEXT("+") : TEXT("")) + Percent(Fraction, Decimals);
	}
}

// Menus are fitted into 1920 x 1080 and centred. The HUD fills the view: Wide and High say how much room there is.
enum class EGloamFit : uint8 { Menu, Hud };

class FGloamPainter
{
public:
	FGloamPainter(const FGeometry& InGeo, FSlateWindowElementList& InOut, int32 InLayer, EGloamFit InFit);
	virtual ~FGloamPainter() { Flush(); }
	FGloamPainter(const FGloamPainter&) = delete;
	FGloamPainter& operator=(const FGloamPainter&) = delete;

	int32 Finish();                                                 // draws what is pending and returns the top layer

	// Filled shapes.
	void Rect(const FSlateRect& R, const FLinearColor& Colour);
	void Fade(const FSlateRect& R, const FLinearColor& Top, const FLinearColor& Bottom);
	void FadeAcross(const FSlateRect& R, const FLinearColor& LeftColour, const FLinearColor& RightColour);
	// Keep the objective and boss text legible over bright floors without covering the fight.
	enum class EShade : uint8 { Corner, Title };
	void TopShade(const FSlateRect& R, const FLinearColor& Shade, EShade Anchor = EShade::Corner);
	void Cover(const FLinearColor& Top, const FLinearColor& Bottom);  // the whole view, also outside the design area
	void Poly(TConstArrayView<FVector2f> Convex, const FLinearColor& Colour);
	void Disc(const FVector2f& Centre, float Radius, const FLinearColor& Colour);
	void Sector(const FVector2f& Centre, float Radius, float StartDegrees, float SweepDegrees, const FLinearColor& Colour);
	void SectorIn(const FSlateRect& R, float SweepDegrees, const FLinearColor& Colour);  // clock wipe that fills a square
	void Band(const FVector2f& Centre, float Inner, float Outer, float StartDegrees, float SweepDegrees, const FLinearColor& Colour);
	void Plate(const FSlateRect& R, const FLinearColor& Fill, const FLinearColor& Rule, float Cut = 0.f,
		uint8 Corners = GloamStyle::CutAll, float Thickness = 2.f);

	// Lines.
	void Line(const FVector2f& A, const FVector2f& B, const FLinearColor& Colour, float Thickness = 2.f);
	void Path(TArray<FVector2f> Points, const FLinearColor& Colour, float Thickness = 2.f, bool bClosed = false);
	void Arc(const FVector2f& Centre, float Radius, float StartDegrees, float SweepDegrees, const FLinearColor& Colour,
		float Thickness = 2.f);

	// Text. Y is the top of the line.
	FVector2f Measure(const FString& Str, float Size, EGloamFace Face = EGloamFace::Body, int32 Spacing = 0) const;
	FVector2f Text(float X, float Y, const FString& Str, float Size, const FLinearColor& Colour,
		EGloamAlign Align = EGloamAlign::Left, EGloamFace Face = EGloamFace::Body, int32 Spacing = 0);
	void Shadowed(float X, float Y, const FString& Str, float Size, const FLinearColor& Colour,
		EGloamAlign Align = EGloamAlign::Left, EGloamFace Face = EGloamFace::Body, int32 Spacing = 0);
	// One line, centred in height. Shrinks, then shortens, so it never leaves the box.
	void Fit(const FSlateRect& R, const FString& Str, float Size, const FLinearColor& Colour,
		EGloamAlign Align = EGloamAlign::Left, EGloamFace Face = EGloamFace::Body);
	TArray<FString> Wrap(const FString& Str, float Size, float Width, EGloamFace Face = EGloamFace::Body) const;
	// Wrapped text. Returns the height used.
	float Para(float X, float Y, float Width, const FString& Str, float Size, const FLinearColor& Colour,
		int32 MaxLines = 0, EGloamFace Face = EGloamFace::Body);
	float LineHigh(float Size) const;
	// Wrapped text that is never cut: it grows smaller, down to Smallest, until the box holds all of it. Returns the height used.
	float ParaIn(const FSlateRect& R, const FString& Str, float Size, const FLinearColor& Colour, EGloamFace Face = EGloamFace::Body, float Smallest = 14.f);
	// The size ParaIn would take. Below Smallest: even that is too large for the box, so the box or the text has to change.
	float SizeIn(const FVector2f& Room, const FString& Str, float Size, EGloamFace Face = EGloamFace::Body, float Smallest = 14.f) const;

	// A round or pill badge with a button name. X is the left edge. Returns the width used.
	float Badge(float X, float MiddleY, const FString& Label, float Size = 15.f, bool bLit = false);
	float BadgeWidth(const FString& Label, float Size = 15.f) const;

	void Icon(const FSlateBrush* Brush, const FSlateRect& R, const FLinearColor& Tint = FLinearColor::White);

	void PushClip(const FSlateRect& R);
	void PopClip();

	FVector2f FromPixels(const FVector2D& ViewPixels) const;        // viewport pixels to design space
	FVector2f FromLocal(const FVector2f& Local) const { return (Local - Offset) / Scale; }
	float GetScale() const { return Scale; }
	FVector2f GetOffset() const { return Offset; }

	float Wide = 1920.f;
	float High = 1080.f;
	float Alpha = 1.f;                                              // multiplies everything drawn after it is set
	float Curtain = 1.f;                                            // the same for a whole page that comes up. Pages leave it alone

private:
	enum class EKind : uint8 { Nothing, Mesh, Line, Text, Icon };
	void Use(EKind Kind);
	void Place(const FVector2f& At, const FVector2f& Dim, const FString& Str, const FSlateFontInfo& Font, const FLinearColor& Colour);
	void Flush();
	FVector2f ToLocal(const FVector2f& P) const { return P * Scale + Offset; }
	FLinearColor Faded(const FLinearColor& Colour) const { return FLinearColor(Colour.R, Colour.G, Colour.B, Colour.A * Alpha * Curtain); }
	SlateIndex Vertex(const FVector2f& P, const FLinearColor& Colour);
	void Triangle(SlateIndex A, SlateIndex B, SlateIndex C);

	const FGeometry& Geo;
	FSlateWindowElementList& Out;
	int32 Layer = 0;
	EKind Last = EKind::Nothing;
	float Scale = 1.f;
	float PixelScale = 1.f;
	FVector2f Offset = FVector2f::ZeroVector;
	TArray<FSlateVertex> Verts;
	TArray<SlateIndex> Indices;
};
