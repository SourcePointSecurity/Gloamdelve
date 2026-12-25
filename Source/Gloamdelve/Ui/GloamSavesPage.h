// The page of the save doctor: every save file with a green or a red mark, its age and its copies, and one button that mends.
// Opened from the hero list. A plain page like those of GloamPages4.h.
#pragma once

#include "Rules/GloamSaveDoctor.h"
#include "Ui/GloamWidgets.h"

class UGloamSavesPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Scroll(float Amount) override { List.By(Amount); }
	virtual void Back() override;

private:
	enum : int32 { MendId = 1, RowBase = 100 };
	void Look();
	int32 NumIll() const;
	void MendAll();
	void DrawRow(FGloamGui& G, int32 Index, const FSlateRect& R);
	void DrawSide(FGloamGui& G, const FSlateRect& R);

	TArray<FGloamSaveHealth> Files;
	FGloamScroll List;
	int32 Marked = 0;
};
