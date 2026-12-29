#include "Ui/GloamStyle.h"

#include "GloamRules.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Ui/GloamWords.h"

// ---------------------------------------------------------------- Style helpers

FSlateFontInfo GloamStyle::Font(float Size, EGloamFace Face, int32 Spacing)
{
	static const FName Regular(TEXT("Regular"));
	static const FName Heavy(TEXT("Bold"));
	static const FName Thin(TEXT("Light"));
	const FName Which = Face == EGloamFace::Bold ? Heavy : Face == EGloamFace::Light ? Thin : Regular;
	FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(Which, Size);
	Info.LetterSpacing = Spacing;
	return Info;
}

TArray<FVector2f> GloamStyle::CutShape(const FSlateRect& R, float Cut, uint8 Corners)
{
	TArray<FVector2f> Points;
	Points.Reserve(8);
	const bool bCut = Cut > 0.f;
	if (bCut && (Corners & CutTL)) { Points.Add(FVector2f(R.Left, R.Top + Cut)); Points.Add(FVector2f(R.Left + Cut, R.Top)); }
	else { Points.Add(FVector2f(R.Left, R.Top)); }
	if (bCut && (Corners & CutTR)) { Points.Add(FVector2f(R.Right - Cut, R.Top)); Points.Add(FVector2f(R.Right, R.Top + Cut)); }
	else { Points.Add(FVector2f(R.Right, R.Top)); }
	if (bCut && (Corners & CutBR)) { Points.Add(FVector2f(R.Right, R.Bottom - Cut)); Points.Add(FVector2f(R.Right - Cut, R.Bottom)); }
	else { Points.Add(FVector2f(R.Right, R.Bottom)); }
	if (bCut && (Corners & CutBL)) { Points.Add(FVector2f(R.Left + Cut, R.Bottom)); Points.Add(FVector2f(R.Left, R.Bottom - Cut)); }
	else { Points.Add(FVector2f(R.Left, R.Bottom)); }
	return Points;
}

FString GloamStyle::Clock(float Seconds)
{
	const int32 Minutes = FMath::Max(0, FMath::FloorToInt32(Seconds / 60.f));
	return Minutes >= 60 ? FString::Printf(TEXT("%d h %d min"), Minutes / 60, Minutes % 60)
		: FString::Printf(TEXT("%d min"), Minutes);
}

FString GloamStyle::Short(double Value)
{
	return GloamRules::ShortNumber(Value).ToString();
}

FString GloamStyle::Percent(float Fraction, int32 Decimals)
{
	// A fixed high-level health roll may replace a slot that has no health at all.
	// Reuse the sheet's compact suffixes, preserving the sign and percentage unit.
	const double Value = static_cast<double>(Fraction) * 100.0;
	if (FMath::Abs(Value) >= 10000.) { return Short(Value) + TEXT("%"); }
	return Decimals > 0 ? FString::Printf(TEXT("%.1f%%"), Value) : FString::Printf(TEXT("%.0f%%"), Value);
}

// ---------------------------------------------------------------- Painter

FGloamPainter::FGloamPainter(const FGeometry& InGeo, FSlateWindowElementList& InOut, int32 InLayer, EGloamFit InFit)
	: Geo(InGeo)
	, Out(InOut)
	, Layer(InLayer)
{
	const FVector2f Local = FVector2f(Geo.GetLocalSize());
	const float SafeX = FMath::Max(1.f, Local.X);
	const float SafeY = FMath::Max(1.f, Local.Y);
	if (InFit == EGloamFit::Menu)
	{
		Scale = FMath::Min(SafeX / 1920.f, SafeY / 1080.f);
		Offset = FVector2f((SafeX - 1920.f * Scale) * 0.5f, (SafeY - 1080.f * Scale) * 0.5f);
	}
	else
	{
		Scale = FMath::Min(SafeX / 1440.f, SafeY / 1080.f);
		Wide = SafeX / Scale;
		High = SafeY / Scale;
	}
	PixelScale = FMath::Max(0.05f, Geo.Scale * Scale);
}

int32 FGloamPainter::Finish()
{
	Flush();
	Last = EKind::Nothing;
	return Layer;
}

void FGloamPainter::Use(EKind Kind)
{
	if (Kind == Last && Kind != EKind::Icon) { return; }
	Flush();                                    // still on the old layer
	++Layer;
	Last = Kind;
}

void FGloamPainter::Flush()
{
	if (Indices.Num() > 0 && !GloamWords::Sheet())           // a page that is only checked is not drawn
	{
		// An empty handle draws with a plain white texture, so the vertex colour is the final colour.
		FSlateDrawElement::MakeCustomVerts(Out, Layer, FSlateResourceHandle(), Verts, Indices, nullptr, 0, 0);
	}
	Verts.Reset();
	Indices.Reset();
}

SlateIndex FGloamPainter::Vertex(const FVector2f& P, const FLinearColor& Colour)
{
	const FColor Packed = Faded(Colour).ToFColorSRGB();
	return static_cast<SlateIndex>(Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
		Geo.GetAccumulatedRenderTransform(), ToLocal(P), FVector2f(0.5f, 0.5f), Packed)));
}

void FGloamPainter::Triangle(SlateIndex A, SlateIndex B, SlateIndex C)
{
	Indices.Add(A);
	Indices.Add(B);
	Indices.Add(C);
}

void FGloamPainter::Rect(const FSlateRect& R, const FLinearColor& Colour)
{
	Fade(R, Colour, Colour);
}

void FGloamPainter::Fade(const FSlateRect& R, const FLinearColor& Top, const FLinearColor& Bottom)
{
	if (R.Right <= R.Left || R.Bottom <= R.Top) { return; }
	Use(EKind::Mesh);
	const SlateIndex A = Vertex(FVector2f(R.Left, R.Top), Top);
	const SlateIndex B = Vertex(FVector2f(R.Right, R.Top), Top);
	const SlateIndex C = Vertex(FVector2f(R.Right, R.Bottom), Bottom);
	const SlateIndex D = Vertex(FVector2f(R.Left, R.Bottom), Bottom);
	Triangle(A, B, C);
	Triangle(A, C, D);
}

void FGloamPainter::FadeAcross(const FSlateRect& R, const FLinearColor& LeftColour, const FLinearColor& RightColour)
{
	if (R.Right <= R.Left || R.Bottom <= R.Top) { return; }
	Use(EKind::Mesh);
	const SlateIndex A = Vertex(FVector2f(R.Left, R.Top), LeftColour);
	const SlateIndex B = Vertex(FVector2f(R.Right, R.Top), RightColour);
	const SlateIndex C = Vertex(FVector2f(R.Right, R.Bottom), RightColour);
	const SlateIndex D = Vertex(FVector2f(R.Left, R.Bottom), LeftColour);
	Triangle(A, B, C);
	Triangle(A, C, D);
}

void FGloamPainter::TopShade(const FSlateRect& R, const FLinearColor& Shade, EShade Anchor)
{
	if (R.Right <= R.Left || R.Bottom <= R.Top) { return; }
	Use(EKind::Mesh);
	constexpr float Stops[] = {0.f, .16f, .32f, .48f, .64f, .8f, 1.f};
	constexpr int32 N = UE_ARRAY_COUNT(Stops);
	SlateIndex Row[N]{};
	for (int32 J = 0; J < N; ++J)
	{
		SlateIndex LeftIndex = 0, AboveLeft = 0;
		for (int32 I = 0; I < N; ++I)
		{
			const float U = Stops[I], V = Stops[J];
			const bool bTitle = Anchor == EShade::Title;
			const float Side = bTitle ? FMath::SmoothStep(.0f, .205f, FMath::Min(U, 1.f - U)) : FMath::SmoothStep(.0f, .55f, U);
			const float A = Side * (1.f - FMath::SmoothStep(bTitle ? .5f : .35f, 1.f, V));
			const FVector2f P(FMath::Lerp(R.Left, R.Right, U), FMath::Lerp(R.Top, R.Bottom, V));
			const SlateIndex CurrentIndex = Vertex(P, FLinearColor(Shade.R, Shade.G, Shade.B, Shade.A * A));
			if (I && J)
			{
				Triangle(AboveLeft, Row[I], CurrentIndex);
				Triangle(AboveLeft, CurrentIndex, LeftIndex);
			}
			AboveLeft = Row[I];
			Row[I] = LeftIndex = CurrentIndex;
		}
	}
}

void FGloamPainter::Cover(const FLinearColor& Top, const FLinearColor& Bottom)
{
	const FVector2f Local = FVector2f(Geo.GetLocalSize());
	const FVector2f From = FromLocal(FVector2f(-2.f, -2.f));
	const FVector2f To = FromLocal(Local + FVector2f(2.f, 2.f));
	Fade(FSlateRect(From.X, From.Y, To.X, To.Y), Top, Bottom);
}

void FGloamPainter::Poly(TConstArrayView<FVector2f> Convex, const FLinearColor& Colour)
{
	if (Convex.Num() < 3) { return; }
	Use(EKind::Mesh);
	const SlateIndex First = Vertex(Convex[0], Colour);
	SlateIndex Before = Vertex(Convex[1], Colour);
	for (int32 i = 2; i < Convex.Num(); ++i)
	{
		const SlateIndex Now = Vertex(Convex[i], Colour);
		Triangle(First, Before, Now);
		Before = Now;
	}
}

void FGloamPainter::Disc(const FVector2f& Centre, float Radius, const FLinearColor& Colour)
{
	Sector(Centre, Radius, 0.f, 360.f, Colour);
}

void FGloamPainter::Sector(const FVector2f& Centre, float Radius, float StartDegrees, float SweepDegrees, const FLinearColor& Colour)
{
	if (SweepDegrees <= 0.f || Radius <= 0.f) { return; }
	Use(EKind::Mesh);
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(SweepDegrees / 360.f * FMath::Clamp(Radius * 1.2f, 16.f, 72.f)), 2, 72);
	const SlateIndex Middle = Vertex(Centre, Colour);
	SlateIndex Before = Vertex(GloamStyle::Around(Centre, Radius, StartDegrees), Colour);
	for (int32 i = 1; i <= Steps; ++i)
	{
		const SlateIndex Now = Vertex(GloamStyle::Around(Centre, Radius, StartDegrees + SweepDegrees * i / Steps), Colour);
		Triangle(Middle, Before, Now);
		Before = Now;
	}
}

void FGloamPainter::SectorIn(const FSlateRect& R, float SweepDegrees, const FLinearColor& Colour)
{
	const float Sweep = FMath::Clamp(SweepDegrees, 0.f, 360.f);
	if (Sweep <= 0.f) { return; }
	Use(EKind::Mesh);
	const FVector2f Centre((R.Left + R.Right) * 0.5f, (R.Top + R.Bottom) * 0.5f);
	const float HalfX = (R.Right - R.Left) * 0.5f;
	const float HalfY = (R.Bottom - R.Top) * 0.5f;
	auto OnEdge = [&](float Degrees)
	{
		const float A = FMath::DegreesToRadians(Degrees);
		const float S = FMath::Sin(A);
		const float C = FMath::Cos(A);
		const float Reach = FMath::Min(HalfX / FMath::Max(FMath::Abs(S), 0.0001f), HalfY / FMath::Max(FMath::Abs(C), 0.0001f));
		return FVector2f(Centre.X + S * Reach, Centre.Y - C * Reach);
	};
	const SlateIndex Middle = Vertex(Centre, Colour);
	SlateIndex Before = Vertex(OnEdge(0.f), Colour);
	// The corners sit at 45, 135, 225 and 315 degrees for a square, so steps of 15 always hit them.
	for (float At = 15.f; ; At += 15.f)
	{
		const float Here = FMath::Min(At, Sweep);
		const SlateIndex Now = Vertex(OnEdge(Here), Colour);
		Triangle(Middle, Before, Now);
		Before = Now;
		if (Here >= Sweep) { break; }
	}
}

void FGloamPainter::Band(const FVector2f& Centre, float Inner, float Outer, float StartDegrees, float SweepDegrees, const FLinearColor& Colour)
{
	if (SweepDegrees <= 0.f || Outer <= Inner) { return; }
	Use(EKind::Mesh);
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(SweepDegrees / 360.f * FMath::Clamp(Outer, 24.f, 96.f)), 2, 96);
	SlateIndex InBefore = Vertex(GloamStyle::Around(Centre, Inner, StartDegrees), Colour);
	SlateIndex OutBefore = Vertex(GloamStyle::Around(Centre, Outer, StartDegrees), Colour);
	for (int32 i = 1; i <= Steps; ++i)
	{
		const float At = StartDegrees + SweepDegrees * i / Steps;
		const SlateIndex InNow = Vertex(GloamStyle::Around(Centre, Inner, At), Colour);
		const SlateIndex OutNow = Vertex(GloamStyle::Around(Centre, Outer, At), Colour);
		Triangle(InBefore, OutBefore, OutNow);
		Triangle(InBefore, OutNow, InNow);
		InBefore = InNow;
		OutBefore = OutNow;
	}
}

void FGloamPainter::Plate(const FSlateRect& R, const FLinearColor& Fill, const FLinearColor& Rule, float Cut, uint8 Corners, float Thickness)
{
	TArray<FVector2f> Shape = GloamStyle::CutShape(R, Cut, Corners);
	if (Fill.A > 0.f) { Poly(Shape, Fill); GloamWords::PlateDrawn(R); }
	if (Rule.A > 0.f && Thickness > 0.f) { Path(MoveTemp(Shape), Rule, Thickness, true); }
}

void FGloamPainter::Line(const FVector2f& A, const FVector2f& B, const FLinearColor& Colour, float Thickness)
{
	TArray<FVector2f> Points;
	Points.Add(A);
	Points.Add(B);
	Path(MoveTemp(Points), Colour, Thickness, false);
}

void FGloamPainter::Path(TArray<FVector2f> Points, const FLinearColor& Colour, float Thickness, bool bClosed)
{
	if (Points.Num() < 2) { return; }
	if (bClosed)
	{
		const FVector2f First = Points[0];      // copied first: Add may move the array
		Points.Add(First);
	}
	for (FVector2f& P : Points) { P = ToLocal(P); }
	Use(EKind::Line);
	if (GloamWords::Sheet()) { return; }
	// Slate takes the thickness in screen pixels.
	const float Pixels = FMath::Max(1.f, Thickness * PixelScale);
	FSlateDrawElement::MakeLines(Out, Layer, Geo.ToPaintGeometry(), MoveTemp(Points), ESlateDrawEffect::None, Faded(Colour), true, Pixels);
}

void FGloamPainter::Arc(const FVector2f& Centre, float Radius, float StartDegrees, float SweepDegrees, const FLinearColor& Colour, float Thickness)
{
	if (SweepDegrees <= 0.f || Radius <= 0.f) { return; }
	const int32 Steps = FMath::Clamp(FMath::CeilToInt32(SweepDegrees / 360.f * FMath::Clamp(Radius * 0.8f, 20.f, 120.f)), 2, 120);
	TArray<FVector2f> Points;
	Points.Reserve(Steps + 1);
	for (int32 i = 0; i <= Steps; ++i)
	{
		Points.Add(GloamStyle::Around(Centre, Radius, StartDegrees + SweepDegrees * i / Steps));
	}
	Path(MoveTemp(Points), Colour, Thickness, false);
}

// ---------------------------------------------------------------- Text

FVector2f FGloamPainter::Measure(const FString& Str, float Size, EGloamFace Face, int32 Spacing) const
{
	const TSharedRef<FSlateFontMeasure> Service = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FVector2f Pixels = FVector2f(Service->Measure(FStringView(Str), GloamStyle::Font(Size, Face, Spacing), PixelScale));
	return Pixels / PixelScale;
}

float FGloamPainter::LineHigh(float Size) const
{
	return Size * (96.f / 72.f) * 1.22f;
}

FVector2f FGloamPainter::Text(float X, float Y, const FString& Str, float Size, const FLinearColor& Colour, EGloamAlign Align,
	EGloamFace Face, int32 Spacing)
{
	if (Str.IsEmpty()) { return FVector2f::ZeroVector; }
	const FVector2f Dim = Measure(Str, Size, Face, Spacing);
	const float Left = Align == EGloamAlign::Centre ? X - Dim.X * 0.5f : Align == EGloamAlign::Right ? X - Dim.X : X;
	Place(FVector2f(Left, Y), Dim, Str, GloamStyle::Font(Size, Face, Spacing), Colour);
	GloamWords::Line(Str, FSlateRect(Left, Y, Left + Dim.X, Y + Dim.Y), Size, Align);
	return Dim;
}

void FGloamPainter::Place(const FVector2f& At, const FVector2f& Dim, const FString& Str, const FSlateFontInfo& Font, const FLinearColor& Colour)
{
	if (GloamWords::Sheet()) { return; }
	Use(EKind::Text);
	FSlateDrawElement::MakeText(Out, Layer, Geo.ToPaintGeometry(Dim, FSlateLayoutTransform(Scale, ToLocal(At))), Str, Font, ESlateDrawEffect::None, Faded(Colour));
}

void FGloamPainter::Shadowed(float X, float Y, const FString& Str, float Size, const FLinearColor& Colour, EGloamAlign Align,
	EGloamFace Face, int32 Spacing)
{
	if (Str.IsEmpty()) { return; }
	// Measured once for both: the engine remembers the size only of longer strings, and most of ours are numbers.
	const FVector2f Dim = Measure(Str, Size, Face, Spacing);
	const float Left = Align == EGloamAlign::Centre ? X - Dim.X * 0.5f : Align == EGloamAlign::Right ? X - Dim.X : X;
	const FSlateFontInfo Letters = GloamStyle::Font(Size, Face, Spacing);
	const float Drop = FMath::Max(1.5f, Size * 0.07f);
	Place(FVector2f(Left + Drop, Y + Drop), Dim, Str, Letters, FLinearColor(0.f, 0.f, 0.f, 0.85f * Colour.A));
	Use(EKind::Mesh);                           // forces a new layer between the shadow and the text
	Place(FVector2f(Left, Y), Dim, Str, Letters, Colour);
	GloamWords::Line(Str, FSlateRect(Left, Y, Left + Dim.X, Y + Dim.Y), Size, Align);
}

void FGloamPainter::Fit(const FSlateRect& R, const FString& Str, float Size, const FLinearColor& Colour, EGloamAlign Align, EGloamFace Face)
{
	const float Room = R.Right - R.Left;
	if (Str.IsEmpty()) { return; }
	if (Room <= 4.f) { GloamWords::Cut(Str, FString()); return; }
	float Now = Size;
	FString Shown = Str;
	FVector2f Dim = Measure(Shown, Now, Face);
	if (Dim.X > Room)
	{
		const float Smallest = FMath::Min(Size, GloamWords::LastResort);
		Now = FMath::Max(Smallest, FMath::FloorToFloat(Size * Room / Dim.X));
		if (Now < GloamWords::Readable)
		{
			// Two rows of a size that can be read are better than one tiny row, where the box is high enough for them.
			for (float Half = FMath::Min(Size, FMath::FloorToFloat((R.Bottom - R.Top + 4.f) * 0.5f / LineHigh(1.f))); Half > Now; Half -= 1.f)
			{
				const TArray<FString> Two = Wrap(Str, Half, Room, Face);
				if (Two.Num() != 2 || FMath::Max(Measure(Two[0], Half, Face).X, Measure(Two[1], Half, Face).X) > Room) { continue; }
				const float Middle = (R.Top + R.Bottom) * 0.5f;
				if (Half < GloamWords::Readable) { GloamWords::Small(Str, Half); }
				Fit(FSlateRect(R.Left, Middle - LineHigh(Half), R.Right, Middle), Two[0], Half, Colour, Align, Face);
				Fit(FSlateRect(R.Left, Middle, R.Right, Middle + LineHigh(Half)), Two[1], Half, Colour, Align, Face);
				return;
			}
		}
		Dim = Measure(Shown, Now, Face);
		while (Dim.X > Room && Now > Smallest) { Now = FMath::Max(Smallest, Now - 1.f); Dim = Measure(Shown, Now, Face); }      // letters do not shrink evenly
		if (Now < GloamWords::Readable) { GloamWords::Small(Str, Now); }
		int32 Keep = Str.Len();
		while (Dim.X > Room && Keep > 1)
		{
			// Jump close to the right length, then step.
			Keep = FMath::Min(Keep - 1, FMath::Max(1, FMath::FloorToInt32(Keep * Room / Dim.X)));
			Shown = Str.Left(Keep).TrimEnd() + TEXT("..");
			Dim = Measure(Shown, Now, Face);
		}
		if (Shown.Len() != Str.Len()) { GloamWords::Cut(Str, GloamWords::Sheet() ? FString::Printf(TEXT("%s (size %.0f, at %.0f, %.0f, %.0f wide)"), *Shown, Now, R.Left, R.Top, Room) : Shown); }
	}
	const float X = Align == EGloamAlign::Centre ? (R.Left + R.Right) * 0.5f : Align == EGloamAlign::Right ? R.Right : R.Left;
	Text(X, (R.Top + R.Bottom - Dim.Y) * 0.5f, Shown, Now, Colour, Align, Face);
}

TArray<FString> FGloamPainter::Wrap(const FString& Str, float Size, float Width, EGloamFace Face) const
{
	TArray<FString> Result;
	TArray<FString> Lines;
	Str.ParseIntoArray(Lines, TEXT("\n"), false);
	for (const FString& Whole : Lines)
	{
		TArray<FString> Words;
		Whole.ParseIntoArray(Words, TEXT(" "), true);
		FString Now;
		for (const FString& Word : Words)
		{
			const FString Next = Now.IsEmpty() ? Word : Now + TEXT(" ") + Word;
			if (!Now.IsEmpty() && Measure(Next, Size, Face).X > Width)
			{
				Result.Add(Now);
				Now = Word;
			}
			else
			{
				Now = Next;
			}
		}
		Result.Add(Now);
	}
	return Result;
}

float FGloamPainter::Para(float X, float Y, float Width, const FString& Str, float Size, const FLinearColor& Colour, int32 MaxLines,
	EGloamFace Face)
{
	if (Str.IsEmpty()) { return 0.f; }
	TArray<FString> Lines = Wrap(Str, Size, Width, Face);
	const float Deep = LineHigh(Size) * MaxLines;
	if (MaxLines > 0 && Lines.Num() > MaxLines && Size > GloamWords::LastResort)
	{
		// The same room with smaller letters, before anything is cut off.
		Size = FMath::Max(SizeIn(FVector2f(Width, Deep), Str, Size - 1.f, Face, GloamWords::LastResort), GloamWords::LastResort);
		if (Size < GloamWords::Readable) { GloamWords::Small(Str, Size); }
		Lines = Wrap(Str, Size, Width, Face);
		MaxLines = FMath::Max(1, FMath::FloorToInt32((Deep + 1.f) / LineHigh(Size)));
	}
	if (MaxLines > 0 && Lines.Num() > MaxLines)
	{
		Lines.SetNum(MaxLines);
		Lines.Last() += TEXT(" ..");
		GloamWords::Cut(Str, FString::Join(Lines, TEXT(" ")));
	}
	const float Step = LineHigh(Size);
	float At = Y;
	for (const FString& One : Lines)
	{
		Fit(FSlateRect(X, At, X + Width, At + Step), One, Size, Colour, EGloamAlign::Left, Face);
		At += Step;
	}
	return At - Y;
}

float FGloamPainter::SizeIn(const FVector2f& Room, const FString& Str, float Size, EGloamFace Face, float Smallest) const
{
	// In steps of two: every size of every letter is drawn into the font texture once.
	float Now = Size;
	while (Now >= Smallest && Wrap(Str, Now, Room.X, Face).Num() * LineHigh(Now) > Room.Y + 1.f) { Now -= 2.f; }
	return Now;
}

float FGloamPainter::ParaIn(const FSlateRect& R, const FString& Str, float Size, const FLinearColor& Colour, EGloamFace Face, float Smallest)
{
	const FVector2f Room(R.Right - R.Left, R.Bottom - R.Top);
	float Now = SizeIn(Room, Str, Size, Face, Smallest);
	if (Now < Smallest)
	{
		Now = FMath::Max(SizeIn(Room, Str, Smallest - 1.f, Face, GloamWords::LastResort), GloamWords::LastResort);
		if (Now < GloamWords::Readable) { GloamWords::Small(Str, Now); }
		if (Wrap(Str, Now, Room.X, Face).Num() * LineHigh(Now) > Room.Y + 12.f) { GloamWords::Cut(Str, TEXT("more lines than its box holds")); }
	}
	return Para(R.Left, R.Top, R.Right - R.Left, Str, Now, Colour, 0, Face);
}

float FGloamPainter::BadgeWidth(const FString& Label, float Size) const
{
	const float Tall = LineHigh(Size) + 6.f;
	return FMath::Max(Tall, Measure(Label, Size, EGloamFace::Bold).X + 18.f);
}

float FGloamPainter::Badge(float X, float MiddleY, const FString& Label, float Size, bool bLit)
{
	const float Tall = LineHigh(Size) + 6.f;
	const float Long = BadgeWidth(Label, Size);
	const FSlateRect R(X, MiddleY - Tall * 0.5f, X + Long, MiddleY + Tall * 0.5f);
	Plate(R, bLit ? GloamStyle::Lit : GloamStyle::Night, bLit ? GloamStyle::Amber : GloamStyle::Brass, Tall * 0.3f, GloamStyle::CutAll, 1.5f);
	Fit(R, Label, Size, bLit ? GloamStyle::Amber : GloamStyle::Ink, EGloamAlign::Centre, EGloamFace::Bold);
	return Long;
}

// ---------------------------------------------------------------- Pictures and clipping

void FGloamPainter::Icon(const FSlateBrush* Brush, const FSlateRect& R, const FLinearColor& Tint)
{
	if (!Brush || !Brush->GetResourceObject() || GloamWords::Sheet()) { return; }
	Use(EKind::Icon);
	const FVector2f Size(R.Right - R.Left, R.Bottom - R.Top);
	FSlateDrawElement::MakeBox(Out, Layer, Geo.ToPaintGeometry(Size, FSlateLayoutTransform(Scale, ToLocal(FVector2f(R.Left, R.Top)))),
		Brush, ESlateDrawEffect::None, Faded(Tint));
}

void FGloamPainter::PushClip(const FSlateRect& R)
{
	if (GloamWords::FSheet* On = GloamWords::Sheet()) { On->Clips.Add(R); return; }
	Use(EKind::Nothing);
	const FVector2f Size(R.Right - R.Left, R.Bottom - R.Top);
	Out.PushClip(FSlateClippingZone(Geo.ToPaintGeometry(Size, FSlateLayoutTransform(Scale, ToLocal(FVector2f(R.Left, R.Top))))));
}

void FGloamPainter::PopClip()
{
	if (GloamWords::FSheet* On = GloamWords::Sheet()) { if (On->Clips.Num() > 0) { On->Clips.Pop(); } return; }
	Use(EKind::Nothing);
	Out.PopClip();
}

FVector2f FGloamPainter::FromPixels(const FVector2D& ViewPixels) const
{
	return FromLocal(FVector2f(ViewPixels) / FMath::Max(0.05f, Geo.Scale));
}
