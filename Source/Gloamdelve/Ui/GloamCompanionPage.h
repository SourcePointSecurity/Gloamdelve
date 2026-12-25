// The page of the companions: all five in a row, on the left the chosen one alive, on the right what they do, how much they
// like the hero, what they like as far as that is known, and what they wear.
#pragma once

#include "GloamTypes.h"
#include "Styling/SlateBrush.h"
#include "Ui/GloamWidgets.h"

class AGloamCompanionStage;

class UGloamCompanionPage : public FGloamPage
{
public:
	virtual ~UGloamCompanionPage() override;
	virtual void Opened() override;
	virtual void Closing() override;
	virtual void Step(float DeltaTime) override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }      // whoever opens it says who is meant
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Back() override;                                   // from the pack to the place, from a place to the row, then out
	virtual void StartKey() override { FGloamPage::Back(); }
	virtual void Scroll(float Amount) override;                     // the right stick turns the figure

private:
	enum : int32 { FaceBase = 1, GearBase = 20, ListBase = 100 };   // FaceBase + 0..4: Wenna first

	void Choose(EGloamCompanion Who);
	void Refresh();                                                 // worked out once for each change, never while drawing
	void Pick(int32 Place);                                         // opens the list of what fits there; below zero closes it
	void Hand(int32 Row);                                           // that one from the list
	void TakeOff(int32 Place);
	bool IsKnown() const;
	void DrawFaces(FGloamGui& G) const;
	void DrawFigure(FGloamGui& G);
	void DrawKnown(FGloamGui& G, const UGloamHero& Who) const;
	void DrawUnknown(FGloamGui& G) const;
	void DrawGear(FGloamGui& G, const UGloamHero& Who) const;
	void DrawList(FGloamGui& G, const UGloamHero& Who);

	EGloamCompanion Shown = EGloamCompanion::Wenna;
	int32 Picking = -1;                                             // the gear place the list is open for
	TArray<int32> Fitting;                                          // cells of the pack, the best first
	FGloamScroll Sliding;
	TWeakObjectPtr<AGloamCompanionStage> Stage;
	FSlateBrush Alive;
	float Yaw = -18.f;
};
