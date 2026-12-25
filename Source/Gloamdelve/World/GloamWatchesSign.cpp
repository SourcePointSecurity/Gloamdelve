// The hour in the display: a small dial of four quarters below the name of the region, and with the map open what the watch does and
// which one comes next.
#include "World/GloamWatches.h"

#include "GloamGameMode.h"
#include "Rules/GloamBelow.h"
#include "Ui/GloamWidgets.h"

namespace GloamWatchesSignLocal
{
	FLinearColor ColourOf(EGloamWatch Watch)
	{
		switch (Watch)
		{
		case EGloamWatch::Still:  return FLinearColor(0.80f, 0.74f, 0.50f);
		case EGloamWatch::Rising: return FLinearColor(0.10f, 0.42f, 0.52f);
		case EGloamWatch::Dark:   return FLinearColor(0.22f, 0.20f, 0.52f);
		default:                  return FLinearColor(0.72f, 0.40f, 0.26f);
		}
	}
}

float GloamWatches::DrawSign(FGloamGui& G, const AGloamGameMode& Mode, float Edge, float Y, bool bMap)
{
	using namespace GloamStyle;
	const FText Next = NextLine(&Mode);
	if (Next.IsEmpty()) { return Y; }                   // no clock runs here
	const EGloamWatch Watch = Mode.GetFloorInfo().Below.Watch;
	const float Radius = 11.f;
	const FVector2f Middle(Edge - Radius - 2.f, Y + 14.f);
	G.Disc(Middle, Radius + 3.f, FLinearColor(0.006f, 0.008f, 0.010f, 0.8f));
	for (int32 Index = 0; Index < GloamCount<EGloamWatch>(); ++Index)
	{
		const EGloamWatch One = static_cast<EGloamWatch>(Index);
		const FLinearColor Colour = GloamWatchesSignLocal::ColourOf(One);
		G.Sector(Middle, Radius, Index * 90.f + 3.f, 84.f, One == Watch ? Colour : WithAlpha(Colour * 0.3f, 0.8f));
	}
	G.Arc(Middle, Radius + 3.f, 0.f, 360.f, Brass, 1.5f);
	G.Shadowed(Edge - Radius * 2.f - 14.f, Y + 2.f, GloamBelow::Name(Watch).ToString(), 18.f, FMath::Lerp(GloamWatchesSignLocal::ColourOf(Watch), Ink, 0.6f), EGloamAlign::Right);
	Y += 32.f;
	if (!bMap) { return Y; }
	for (const FString& Line : G.Wrap(Does(Watch, Mode.IsAtMooring()).ToString(), 18.f, 330.f))
	{
		G.Shadowed(Edge, Y, Line, 18.f, InkDim, EGloamAlign::Right);
		Y += G.LineHigh(18.f);
	}
	G.Shadowed(Edge, Y, Next.ToString(), 18.f, Ink, EGloamAlign::Right);
	return Y + G.LineHigh(18.f) + 6.f;
}
