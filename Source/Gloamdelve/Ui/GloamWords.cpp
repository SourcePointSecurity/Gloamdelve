#include "Ui/GloamWords.h"

#include "Gloamdelve.h"

namespace GloamWordsLocal
{
	// The letters themselves: a line is measured with some room above and below them.
	FSlateRect Ink(const FSlateRect& R)
	{
		const float High = R.Bottom - R.Top;
		return FSlateRect(R.Left, R.Top + High * 0.20f, R.Right, R.Bottom - High * 0.20f);
	}

	bool Holds(const FSlateRect& R, const FVector2f& P) { return P.X >= R.Left && P.X <= R.Right && P.Y >= R.Top && P.Y <= R.Bottom; }
	float Area(const FSlateRect& R) { return (R.Right - R.Left) * (R.Bottom - R.Top); }
	bool IsSet(const FSlateRect& R) { return R.Right > R.Left && R.Bottom > R.Top; }
}

GloamWords::FSheet*& GloamWords::Sheet()
{
	static FSheet* On = nullptr;
	return On;
}

void GloamWords::Line(const FString& Shown, const FSlateRect& Box, float Size, EGloamAlign Align)
{
	FSheet* On = Sheet();
	if (!On || On->Quiet > 0 || Shown.TrimStartAndEnd().IsEmpty()) { return; }
	FLine One;
	One.Shown = Shown;
	One.Box = Box;
	One.Clip = On->Clips.Num() > 0 ? On->Clips.Last() : FSlateRect();
	One.Align = Align;
	One.Size = Size;
	One.Plates = On->Plates.Num();
	On->Lines.Add(MoveTemp(One));
}

void GloamWords::PlateDrawn(const FSlateRect& Box)
{
	FSheet* On = Sheet();
	if (!On || On->Quiet > 0) { return; }
	FSlateRect Seen = Box;
	if (On->Clips.Num() > 0 && GloamWordsLocal::IsSet(On->Clips.Last()))
	{
		// In a scrolling area only what is inside it is painted; what has been scrolled away lies under no words.
		const FSlateRect& Clip = On->Clips.Last();
		Seen = FSlateRect(FMath::Max(Box.Left, Clip.Left), FMath::Max(Box.Top, Clip.Top), FMath::Min(Box.Right, Clip.Right), FMath::Min(Box.Bottom, Clip.Bottom));
		if (!GloamWordsLocal::IsSet(Seen)) { return; }
	}
	On->Plates.Add(Seen);
}

void GloamWords::Cut(const FString& Whole, const FString& Shown)
{
	if (FSheet* On = Sheet())
	{
		if (On->Quiet == 0) { On->Cut.AddUnique(FString::Printf(TEXT("'%s' is cut to '%s'"), *Whole, *Shown)); }
		return;
	}
#if !UE_BUILD_SHIPPING
	static TSet<uint32> Told;
	bool bKnown = false;
	Told.Add(GetTypeHash(Whole), &bKnown);
	if (!bKnown) { UE_LOG(LogGloam, Warning, TEXT("CUT OFF: '%s' is shown as '%s'"), *Whole, *Shown); }
#endif
}

void GloamWords::Small(const FString& Whole, float Size)
{
	if (FSheet* On = Sheet(); On && On->Quiet == 0) { On->Small.AddUnique(FString::Printf(TEXT("'%s' is written at size %.0f"), *Whole, Size)); }
}

TArray<FString> GloamWords::Faults(const FSheet& On)
{
	using namespace GloamWordsLocal;
	TArray<FString> List = On.Cut;
	for (int32 i = On.First; i < On.Lines.Num(); ++i)
	{
		const FLine& One = On.Lines[i];
		const FSlateRect Letters = Ink(One.Box);
		const float Middle = (Letters.Top + Letters.Bottom) * 0.5f;
		const float Start = One.Align == EGloamAlign::Left ? Letters.Left + 1.f : One.Align == EGloamAlign::Right ? Letters.Right - 1.f : (Letters.Left + Letters.Right) * 0.5f;
		const FVector2f Begin(Start, Middle);
		const bool bScrolls = IsSet(One.Clip);
		if (bScrolls && !Holds(One.Clip, Begin)) { continue; }                      // scrolled away
		if (Letters.Left < -1.f || Letters.Right > 1921.f || Letters.Top < -1.f || Letters.Bottom > 1081.f)
		{
			List.AddUnique(FString::Printf(TEXT("'%s' leaves the screen (%.0f to %.0f, %.0f to %.0f)"), *One.Shown, Letters.Left, Letters.Right, Letters.Top, Letters.Bottom));
			continue;
		}
		// The smallest plate it begins on is the box it belongs to.
		const FSlateRect* Under = nullptr;
		for (int32 k = 0; k < FMath::Min(One.Plates, On.Plates.Num()); ++k)
		{
			const FSlateRect& Plate = On.Plates[k];
			if (Holds(Plate, Begin) && (!Under || Area(Plate) <= Area(*Under))) { Under = &Plate; }
		}
		if (!Under) { continue; }
		const bool bAside = Letters.Left < Under->Left - 2.f || Letters.Right > Under->Right + 2.f;
		const bool bBelow = !bScrolls && (Letters.Bottom > Under->Bottom + 3.f || Letters.Top < Under->Top - 3.f);
		if (bAside || bBelow)
		{
			List.AddUnique(FString::Printf(TEXT("'%s' runs over its box: letters %.0f to %.0f and %.0f to %.0f, box %.0f to %.0f and %.0f to %.0f"), *One.Shown,
				Letters.Left, Letters.Right, Letters.Top, Letters.Bottom, Under->Left, Under->Right, Under->Top, Under->Bottom));
		}
	}
	return List;
}

TArray<FString> GloamWords::Touching(const FSheet& On)
{
	using namespace GloamWordsLocal;
	TArray<FString> List;
	for (int32 i = On.First; i < On.Lines.Num(); ++i)
	{
		const FSlateRect A = Ink(On.Lines[i].Box);
		for (int32 k = i + 1; k < On.Lines.Num(); ++k)
		{
			if (IsSet(On.Lines[i].Clip) != IsSet(On.Lines[k].Clip)) { continue; }     // one of them moves under the other
			const FSlateRect B = Ink(On.Lines[k].Box);
			const float Wide = FMath::Min(A.Right, B.Right) - FMath::Max(A.Left, B.Left);
			const float High = FMath::Min(A.Bottom, B.Bottom) - FMath::Max(A.Top, B.Top);
			if (Wide > 5.f && High > 0.25f * FMath::Min(A.Bottom - A.Top, B.Bottom - B.Top))
			{
				List.AddUnique(FString::Printf(TEXT("'%s' and '%s' lie on each other"), *On.Lines[i].Shown, *On.Lines[k].Shown));
			}
		}
	}
	return List;
}

FString GloamWords::Many(double Count, const TCHAR* One, const TCHAR* More)
{
	return GloamStyle::Short(Count) + TEXT(" ") + (FMath::RoundToDouble(FMath::Abs(Count)) == 1.0 ? One : More);
}

FString GloamWords::Filings(double Count)
{
	return Many(Count, TEXT("filing"), TEXT("filings"));
}

FString GloamWords::Date(const FDateTime& Local)
{
	static const TCHAR* const Months[] = { TEXT("Jan"), TEXT("Feb"), TEXT("Mar"), TEXT("Apr"), TEXT("May"), TEXT("Jun"), TEXT("Jul"), TEXT("Aug"), TEXT("Sep"), TEXT("Oct"), TEXT("Nov"), TEXT("Dec") };
	return FString::Printf(TEXT("%s %d, %d at %d:%02d %s"), Months[FMath::Clamp(Local.GetMonth() - 1, 0, 11)], Local.GetDay(), Local.GetYear(),
		Local.GetHour12(), Local.GetMinute(), Local.IsMorning() ? TEXT("AM") : TEXT("PM"));
}

FString GloamWords::Cost(double Have, double Need)
{
	return Have >= Need ? GloamStyle::Short(Need) : FString::Printf(TEXT("%s (you have %s)"), *GloamStyle::Short(Need), *GloamStyle::Short(Have));
}
