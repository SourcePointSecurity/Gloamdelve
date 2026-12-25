#include "Ui/GloamVowMark.h"

#include "GloamHero.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamVows.h"
#include "Ui/GloamStyle.h"
#include "Ui/GloamWidgets.h"

namespace GloamVowMarkLocal
{
	constexpr int32 FewDodges = 5;
	constexpr float CandleLow = 120.f;
	constexpr float CandleShort = 30.f;

	struct FLine
	{
		FString Says;
		float Share = -1.f;                 // of a bar; below zero: none
		bool bNow = false;                  // it speaks up by itself
		bool bClose = false;                // the next one breaks it
	};

	FLine Of(const FGloamHeroSave& Data, const GloamVows::FVow& Row, const UGloamVowHand& Hand)
	{
		FLine Out;
		Out.Says = Row.Name.ToString();
		switch (Row.Act)
		{
		case EGloamVowAct::Dodge:
		{
			const int32 Left = GloamVows::Left(Data, Row.Act);
			Out.Says = Left == 1 ? FString(TEXT("1 dodge left")) : FString::Printf(TEXT("%d dodges left"), Left);
			Out.Share = static_cast<float>(Left) / FMath::Max(Row.Limit, 1);
			Out.bNow = Left <= FewDodges;
			Out.bClose = Left <= 1;
			break;
		}
		case EGloamVowAct::Time:
		{
			const float Left = GloamVows::SecondsLeft(Data);
			const int32 Whole = FMath::CeilToInt32(Left);
			Out.Says = FString::Printf(TEXT("Candle %d:%02d"), Whole / 60, Whole % 60);
			Out.Share = Left / FMath::Max(Row.Limit, 1);
			Out.bNow = Left <= CandleLow;
			Out.bClose = Left <= CandleShort;
			break;
		}
		case EGloamVowAct::Sleeper:
		{
			const int32 Left = GloamVows::Left(Data, Row.Act);
			Out.Says = Left == 0 ? FString(TEXT("No more sleepers")) : FString::Printf(TEXT("%d of %d sleepers struck"), Row.Limit - Left, Row.Limit);
			Out.bNow = Left < Row.Limit;
			Out.bClose = Left == 0;
			break;
		}
		case EGloamVowAct::Leave:
			if (const int32 Yet = Hand.StillToFall(); Yet > 0)
			{
				Out.Says = Yet == 1 ? FString(TEXT("1 more has to fall")) : FString::Printf(TEXT("%d more have to fall"), Yet);
				Out.bNow = Out.bClose = Hand.IsAtExit();
			}
			break;
		case EGloamVowAct::Change:
			if (!GloamVows::WearsTheSame(Data)) { Out.Says = TEXT("Not the coat you swore in"); Out.bNow = Out.bClose = true; }
			break;
		default: break;
		}
		return Out;
	}
}

float GloamVowMark::Draw(FGloamGui& G, const UObject* WorldContext, float Edge, float Y, bool bAll)
{
	using namespace GloamStyle;
	const UGloamVowHand* Hand = UGloamVowHand::Get(WorldContext);
	const UGloamHero* Hero = Hand ? Hand->Sworn() : nullptr;
	if (!Hero) { return Y; }
	for (const FGloamVowOath& Each : Hero->Data().Vows.Sworn)
	{
		const GloamVows::FVow* Row = GloamVows::Vow(Each.Vow);
		if (!Row) { continue; }
		const GloamVowMarkLocal::FLine One = GloamVowMarkLocal::Of(Hero->Data(), *Row, *Hand);
		if (!One.bNow && !bAll) { continue; }
		Y += 6.f;
		const FLinearColor Tone = One.bClose ? Coral : One.bNow ? Amber : Brass;
		G.Shadowed(Edge, Y, One.Says, 18.f, Tone, EGloamAlign::Right, EGloamFace::Bold);
		// A knot before the line: the sign of the vows, also on their page.
		const FVector2f Knot(Edge - G.Measure(One.Says, 18.f, EGloamFace::Bold).X - 18.f, Y + G.LineHigh(18.f) * 0.5f);
		G.Line(Knot - FVector2f(14.f, 0.f), Knot + FVector2f(11.f, 0.f), Tone, 3.f);
		G.Disc(Knot, 6.f, Tone);
		Y += G.LineHigh(18.f);
		if (One.Share < 0.f) { continue; }
		const FSlateRect Bar(Edge - 160.f, Y + 3.f, Edge, Y + 9.f);
		G.Rect(Grow(Bar, 2.f), FLinearColor(0.f, 0.f, 0.f, 0.7f));
		G.Rect(FSlateRect(Bar.Right - 160.f * FMath::Clamp(One.Share, 0.f, 1.f), Bar.Top, Bar.Right, Bar.Bottom), Tone);
		Y += 14.f;
	}
	return Y;
}
