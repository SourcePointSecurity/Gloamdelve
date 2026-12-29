// The field book: pages about foes, regions, places and animals, and the goals with their rewards. The rules, texts and
// drawings come from Rules/GloamFieldBook.h.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamFieldBook.h"
#include "Ui/GloamWidgets.h"

class UGloamHero;
class AGloamWizard;

// The drawings of the book, and the frame that a goal lets a hero wear round its name. Other pages use them too.
namespace GloamBookArt
{
	void Sign(FGloamGui& G, const TArray<GloamFieldBook::FStroke>& Strokes, const FVector2f& Middle, float Half, const FLinearColor& Colour, float Thickness = 2.5f);
	void NameFrame(FGloamGui& G, const FSlateRect& R, int32 Which, float A = 1.f);           // nothing for 0
	void NameFrameOf(FGloamGui& G, const FSlateRect& R, const UGloamHero& Who);
}

class UGloamFieldBookPage : public FGloamPage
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

	static void TurnTo(int32 Leaf, FName Entry, bool bDetails = false);
	static FName Nearby(const UObject* Context, const AGloamGameMode* Mode, const AGloamWizard* Body);

private:
	enum : int32 { CellBase = 100, LeafCount = 5, GoalLeaf = 4 };

	struct FCell
	{
		FName Id;
		TArray<GloamFieldBook::FStroke> Sign;
		int32 Original = 0;
	};

	void Turn(int32 By);
	void Fill();
	void CycleFilter();
	int32 FilterCount() const;
	const TCHAR* FilterLabel() const;
	int32 Filters[LeafCount] = {};
	void NextOpen();
	bool bNotes = false;
	bool HasNotes() const;
	void DrawNotes(FGloamGui& G, const FSlateRect& R, const GloamFieldBook::FEntry& Entry, const FGloamFieldPage& Page, float X, float Width);
	void DrawLeaves(FGloamGui& G);
	void DrawGrid(FGloamGui& G);
	void DrawPage(FGloamGui& G, const FSlateRect& R, const FCell& Cell);
	void DrawGoal(FGloamGui& G, const FSlateRect& R, const GloamFieldBook::FGoal& Goal);
	void DrawReward(FGloamGui& G, const FSlateRect& R, GloamFieldBook::EReward Kind, int32 Which, float A) const;
	FSlateRect CellBox(int32 Index) const;

	TArray<FCell> Cells;
	FGloamScroll List;
	int32 Leaf = 0;                                              // foes, regions, places, animals, goals
	int32 Shown = 0;
};
