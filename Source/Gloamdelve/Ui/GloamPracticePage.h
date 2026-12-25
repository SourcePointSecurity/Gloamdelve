// The desk of the practice raft: how the dummies stand, which build is worn, and what the last runs came to.
// The raft itself is World/GloamPractice.h, the numbers are Rules/GloamPracticeCore.h.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamPracticeCore.h"
#include "Ui/GloamWidgets.h"

class UGloamPractice;

class FGloamPracticePage : public FGloamPage
{
public:
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override { return RowBase; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Mark ? 0.4f : 0.f; }

private:
	enum : int32
	{
		BuildRow, StateRow, CrowdRow, FloorRow, StrikeRow, GrowRow, BackRow, RowCount,
		RowBase = 1, DoorBase = 40, RunBase = 60            // ids of what can be chosen
	};

	void Turn(int32 Row, int32 By);
	void DrawRow(FGloamGui& G, const UGloamPractice& Practice, int32 Row, const FSlateRect& R) const;
	void DrawRuns(FGloamGui& G, const UGloamPractice& Practice, const FSlateRect& R) const;
	const GloamPracticeCore::FRun& ShownRun(const UGloamPractice& Practice) const;
};
