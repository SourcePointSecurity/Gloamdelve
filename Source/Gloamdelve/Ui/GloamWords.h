// What the painters write, looked at from outside. A sheet records every line of text and every plate of one picture, and Faults says
// which words were cut off, run over their plate or leave the screen. The test Gloamdelve.Words.* lays every page on such a sheet.
// In play there is no sheet, but a text that had to be cut is written to the log once ("CUT OFF"), so every tour finds them too.
#pragma once

#include "GloamTypes.h"
#include "Layout/SlateRect.h"
#include "Ui/GloamStyle.h"

namespace GloamWords
{
	struct FLine
	{
		FString Shown;
		FSlateRect Box;                     // the letters, in design space
		FSlateRect Clip;                    // of the scrolling area it stands in; empty: none
		EGloamAlign Align = EGloamAlign::Left;
		float Size = 0.f;
		int32 Plates = 0;                   // how many plates lay there when it was written
	};

	struct FSheet
	{
		TArray<FLine> Lines;
		TArray<FSlateRect> Plates;
		TArray<FSlateRect> Clips;
		TArray<FString> Cut;                // texts that lost words
		TArray<FString> Small;              // texts that had to be smaller than Readable
		int32 Quiet = 0;                    // above zero: stand-ins for missing pictures, not words of the page
		int32 First = 0;                    // lines before this one lie under a question
		void Clear() { *this = FSheet(); }
	};

	inline constexpr float Readable = 13.f;                     // nothing should be smaller
	inline constexpr float LastResort = 11.f;                   // but smaller is better than cut off

	FSheet*& Sheet();                                           // null in play
	struct FWatch                                               // records from here to the end of the block
	{
		explicit FWatch(FSheet& On) : Before(Sheet()) { Sheet() = &On; }
		~FWatch() { Sheet() = Before; }
		FSheet* Before;
	};
	struct FQuiet
	{
		FQuiet() { if (FSheet* On = Sheet()) { ++On->Quiet; } }
		~FQuiet() { if (FSheet* On = Sheet()) { --On->Quiet; } }
	};

	void Line(const FString& Shown, const FSlateRect& Box, float Size, EGloamAlign Align);
	void PlateDrawn(const FSlateRect& Box);
	void Cut(const FString& Whole, const FString& Shown);       // some of Whole is not to be seen
	void Small(const FString& Whole, float Size);

	TArray<FString> Faults(const FSheet& On);                   // cut off, over the edge of a plate, off the screen
	TArray<FString> Touching(const FSheet& On);                 // two lines that lie on each other

	// How many, as a word before a noun: "1 filing", "1,200 filings".
	FString Many(double Count, const TCHAR* One, const TCHAR* More);
	FString Filings(double Count);
	// What something costs, and what the hero has of it: "330", or "330 (you have 12)" when that is too little.
	FString Cost(double Have, double Need);
	FString Date(const FDateTime& Local);                       // "Dec 24, 2026 at 9:05 PM"
}
