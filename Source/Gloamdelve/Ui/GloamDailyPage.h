// Today's Dive at the bell: the card of the day, what the last dive was worth, the days before, and the small box.
// The rules are in Rules/GloamDaily.h, the dive itself is World/GloamDailyDive.h.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamDaily.h"
#include "Rules/GloamFieldBook.h"
#include "Ui/GloamWidgets.h"

class UGloamDailyPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Closing() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override { return bFresh || BoxDay == 0 ? DiveId : BoxId; }
	virtual bool KeepsPlace() const override { return false; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;

private:
	enum : int32 { DiveId = 1, BoxId = 2 };

	FString WhyNot() const;                                      // empty when A dives
	void TurnPart(int32 By);
	void OpenBox();
	void Refresh();
	void DrawCard(FGloamGui& G, const FSlateRect& R);
	void DrawResult(FGloamGui& G, const FSlateRect& R);
	void DrawBox(FGloamGui& G, const FSlateRect& R);
	void DrawDays(FGloamGui& G, const FSlateRect& R);

	GloamDaily::FPlan Card;                                      // of today
	TArray<GloamFieldBook::FStroke> Sign;
	TArray<EGloamPart> Choices;
	int32 PartAt = 0;
	int32 BoxDay = 0;                                            // the day whose box waits; 0: none
	int32 InRow = 0;
	int32 BestToday = -1;                                        // with this class; -1: not dived yet
	TArray<int32> Days;                                          // the best of each day, the oldest first; -1: no dive
	bool bFresh = false;                                         // it opened to tell how a dive went
};
