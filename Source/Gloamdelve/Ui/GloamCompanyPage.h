// What is between the hero and those who go with him (round six): trust, what they told, who they become and how they keep
// themselves; the kennel with its young ones; and the jobs that hang at the harbour. Three leaves, LB and RB turn them. It is
// opened with X from the page of the companions and leads back there. The rules are in Rules/GloamTrust, GloamYoung and
// GloamJobs; everything that changes something goes through UGloamCompanyKeeper.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamJobs.h"
#include "Ui/GloamWidgets.h"

class UGloamCompanyKeeper;

class UGloamCompanyPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Closing() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }      // whoever opens it says who is meant
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Back() override;                                   // out of a choice first
	virtual void StartKey() override { FGloamPage::Back(); }

private:
	enum : int32 { FaceBase = 1, MannerBase = 20, ListenId = 30, EndBase = 31, YoungBase = 40, AlongId = 50, NameId, PairId, LetGoId, OfferBase = 60, WhoBase = 70, JobBase = 90 };
	enum class ELeaf : uint8 { Trust, Young, Jobs, Count };

	void Turn(ELeaf To);
	void ReadJobs();                                                // who can go, worked out once for each change
	void DrawTabs(FGloamGui& G) const;
	void DrawTrust(FGloamGui& G, const FGloamHeroSave& Save) const;
	void DrawMinds(FGloamGui& G, const FGloamHeroSave& Save, float X, float Y, float Wide) const;
	void DrawSecret(FGloamGui& G, const FGloamHeroSave& Save, const FSlateRect& R) const;
	void DrawEndings(FGloamGui& G, const FGloamHeroSave& Save, const FSlateRect& R) const;
	void DrawKennel(FGloamGui& G, const FGloamHeroSave& Save) const;
	void DrawJobs(FGloamGui& G, const FGloamHeroSave& Save) const;
	UGloamCompanyKeeper* Keeper() const;

	ELeaf Leaf = ELeaf::Trust;
	EGloamCompanion Shown = EGloamCompanion::Wenna;
	int32 YoungShown = 0;                                           // its Id
	int32 PairWith = 0;                                             // above zero: another one is chosen for this one
	int32 Offer = INDEX_NONE;                                       // zero and more: somebody is chosen for this offer
	TArray<GloamJobs::FWho> Who;
};
