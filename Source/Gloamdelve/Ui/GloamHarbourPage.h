// The page of the growing harbour: the four places on the left, and on the right what the chosen one gives, what is still
// missing for its next stage, and whatever can be decided there: the brews, Tobit's dive, the cases and the dome.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamHarbour.h"
#include "Ui/GloamWidgets.h"

class UGloamHarbourPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }      // whoever opens it says which place is meant
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Act || Key == EGloamKey::Mark ? 0.35f : 0.f; }
	virtual void Back() override;                                   // from a choice to its place, from a place out
	virtual void StartKey() override { FGloamPage::Back(); }

private:
	enum : int32 { CardBase = 1, PotBase = 20, DiveId = 30, HangId = 60, TakeId = 61, BookId = 62, FriendsId = 63, CrownId = 64, ShelfId = 65, CaseBase = 100, CasesAcross = 12, ShelfSize = CasesAcross * 4 };

	void ShowCase(int32 Index);
	void Refresh();                                                 // what the drawing needs, worked out once for each change
	int32 FirstChoice() const;                                      // 0: this place has none yet
	void Give(bool bFilings);
	void TurnPot(int32 Pot, int32 By);
	void TurnDive(int32 By);
	void TurnHang(int32 By);

	void DrawCard(FGloamGui& G, int32 Index) const;
	void DrawPlace(FGloamGui& G) const;
	void DrawMissing(FGloamGui& G, float X, float Y, float Room) const;
	void DrawChoices(FGloamGui& G, const UGloamHero& Who, float X, float Y, float Room) const;
	void DrawRow(FGloamGui& G, int32 Id, const FSlateRect& R, const FString& Label, const FString& Value, const FString& Under, const FLinearColor& Dot) const;
	static void DrawPart(FGloamGui& G, EGloamPart Part, const FSlateRect& R, float A);
	static void DrawView(FGloamGui& G, EGloamPlace Place, int32 Stage, const FSlateRect& R, float A);

	EGloamPlace Shown = EGloamPlace::Garden;
	float Shares[static_cast<int32>(EGloamPlace::Count)] = {};
	GloamHarbour::FCost Whole;                                      // of the next stage of the shown place
	GloamHarbour::FCost Left;
	GloamHarbour::FCost Would;                                      // what a press would hand over
	TArray<EGloamPart> Order;                                       // the parts of Whole, always in the same order
	TArray<EGloamPart> Tokens;                                      // of all bosses
	TArray<int32> Storied;                                          // cells of the pack that may hang under the dome
	int32 Shelf = 0;
	int32 HangAt = 0;
};
