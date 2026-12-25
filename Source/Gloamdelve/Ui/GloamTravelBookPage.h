// The travel book (5-H2): the last sixty floors of the hero with name, region, landmark, sky, time and best find, and the five he marks
// as favourites. Opened from the pause page with Y. A plain page like those of GloamPages4.h.
//
// Besides the floors the book has leaves of others, such as the one about fish. Whoever has one hands it in once, from Opens() of
// his part of the floor; LB and RB turn to it. The page draws it like its own: a list at the left, words at the right.
//
//     GloamTravelBook::FLeaf Fish;
//     Fish.Id = TEXT("Fish");
//     Fish.Name = LOCTEXT("Fish", "Fish");
//     Fish.Fill = [](const FGloamHeroSave& Hero, TArray<GloamTravelBook::FRow>& Out) { ... };
//     GloamTravelBook::HandIn(Fish);
#pragma once

#include "GloamTypes.h"
#include "Templates/Function.h"
#include "Ui/GloamWidgets.h"

namespace GloamTravelBook
{
	struct FRow
	{
		FString Title;                              // "Lantern carp"
		FString Under;                              // smaller, below it
		FString Right;                              // at the right end: "3 caught"
		FLinearColor Colour = GloamStyle::Ink;      // of the title
		FName Icon;                                 // T_...; None or a missing picture: a small stone in the colour
		bool bKnown = true;                         // false: pale, and a question mark for a picture
		TArray<TPair<FString, FString>> Facts;      // at the right side of the page, at most eight
		FString Words;                              // a few sentences below them
	};

	struct FLeaf
	{
		FName Id;                                   // the same one twice: the later one takes the place
		FText Name;                                 // on the tab
		FString Empty;                              // said when there is no row
		TFunction<void(const FGloamHeroSave&, TArray<FRow>&)> Fill;      // when the leaf is turned to
		// Both or none: what A does on a row, for the line at the bottom; empty: nothing. Do says true when the rows have changed.
		TFunction<FString(UGloamUi*, int32)> Offer;
		TFunction<bool(UGloamUi*, int32)> Do;
	};
	void HandIn(const FLeaf& Leaf);
}

class UGloamTravelBookPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Scroll(float Amount) override { List.By(Amount); }

private:
	enum : int32 { RowBase = 100 };
	void Fill();
	void Turn(int32 By);
	void Favourite();
	int32 NumLeaves() const;
	void DrawTabs(FGloamGui& G);
	void DrawRow(FGloamGui& G, int32 Index, const FSlateRect& R);
	void DrawSide(FGloamGui& G, const FSlateRect& R);

	TArray<GloamTravelBook::FRow> Rows;
	TArray<int32> Places;                           // floors only: which entry of the save a row shows, the newest first
	FGloamScroll List;
	int32 Leaf = 0;                                 // 0: the floors
	int32 Marked = 0;
};
