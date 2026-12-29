#include "Ui/GloamPartsLine.h"
#include "Ui/GloamInteractionLayout.h"

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamHome.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamPartsBelow.h"

void GloamPartsLine::Draw(FGloamGui& G, const UObject* WorldContext, bool bShowingPrompt)
{
	using namespace GloamStyle;
	const UGloamPartsBelow* Below = UGloamPartsBelow::Get(WorldContext);
	if (!Below || Below->News().Num() == 0) { return; }
	constexpr float Size = 17.f;
	constexpr float Sign = 24.f;
	constexpr float Gap = 26.f;
	float Long = -Gap;
	for (const UGloamPartsBelow::FNews& One : Below->News()) { Long += Sign + 8.f + G.Measure(One.Words, Size).X + Gap; }
	float X = (G.Wide - Long) * 0.5f;
	const float Y = G.High - GloamInteractionLayout::PartsAboveBase(bShowingPrompt);
	const FLinearColor Dark(0.f, 0.f, 0.f, 0.55f);
	const FLinearColor Clear(0.f, 0.f, 0.f, 0.f);
	G.FadeAcross(FSlateRect(X - 60.f, Y - 3.f, X, Y + 29.f), Clear, Dark);
	G.Rect(FSlateRect(X, Y - 3.f, X + Long, Y + 29.f), Dark);
	G.FadeAcross(FSlateRect(X + Long, Y - 3.f, X + Long + 60.f, Y + 29.f), Dark, Clear);
	for (const UGloamPartsBelow::FNews& One : Below->News())
	{
		const float A = FMath::Clamp((UGloamPartsBelow::NewsLife - One.Age) / 0.5f, 0.f, 1.f);
		const float Pop = One.Age < 0.18f ? 3.f * (1.f - One.Age / 0.18f) : 0.f;
		const FSlateRect Where = Grow(Box(X, Y + 1.f, Sign, Sign), Pop);
		if (G.HasPicture(One.Icon)) { G.Picture(One.Icon, FString(), Where, One.Colour, A); }
		else
		{
			// A small cut stone in its colour, until it has a picture.
			const FVector2f Mid = MidOf(Where);
			const float Half = (Where.Right - Where.Left) * 0.42f;
			const FVector2f Stone[] = { FVector2f(Mid.X, Mid.Y - Half), FVector2f(Mid.X + Half, Mid.Y), FVector2f(Mid.X, Mid.Y + Half), FVector2f(Mid.X - Half, Mid.Y) };
			G.Poly(Stone, WithAlpha(One.Colour, A));
		}
		X += Sign + 8.f;
		G.Shadowed(X, Y + 1.f, One.Words, Size, WithAlpha(Ink, A));
		X += G.Measure(One.Words, Size).X + Gap;
	}
}

int32 GloamPartsLine::BrewsMost(const UObject* WorldContext)
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(WorldContext);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	return Harbour && Hero ? FMath::Max(0, GloamHarbour::BrewsAStretch(Harbour->Data()) + GloamHome::MoreBrews(Hero->Data())) : 0;
}

void GloamPartsLine::Brews(FGloamGui& G, const UObject* WorldContext, float X, float MiddleY)
{
	using namespace GloamStyle;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(WorldContext);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	if (!Harbour || !Hero) { return; }
	const int32 All = GloamHarbour::BrewsAStretch(Harbour->Data()) + GloamHome::MoreBrews(Hero->Data());
	const int32 Left = GloamHarbour::BrewsLeft(Hero->Data(), Harbour->Data());
	const TArray<EGloamBrew>& Pots = Harbour->Data().Brews;
	for (int32 Index = 0; Index < All; ++Index)
	{
		// The first press drinks the first pot's brew, so the full ones stand at the end of the row.
		const bool bFull = Index >= All - Left;
		const FVector2f Mid(X + Index * 26.f, MiddleY + 4.f);
		const FLinearColor Colour = GloamHarbour::BrewColour(Pots.IsValidIndex(Index) ? Pots[Index] : EGloamBrew::Red);
		if (bFull) { G.Disc(Mid, 8.f, Colour); }
		G.Arc(Mid, 9.5f, 0.f, 360.f, bFull ? Brass : BrassDim, 2.f);
		G.Rect(FSlateRect(Mid.X - 3.f, Mid.Y - 17.f, Mid.X + 3.f, Mid.Y - 9.f), bFull ? Brass : BrassDim);
	}
}
