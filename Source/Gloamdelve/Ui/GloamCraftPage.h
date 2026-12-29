// Bram's bench, the two tabs beside the old one: making gear after a pattern (only at the Mooring) and improving what one has
// (also at the Tinker's Bench below). The rules are in Rules/GloamCraft.h. Private to Ui.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamCraft.h"
#include "Ui/GloamWidgets.h"

class UGloamHero;
class UGloamUi;

namespace GloamCraftPages
{
	enum class ETab : uint8 { Bench, Make, Improve, Forge, Memory, Count };

	void DrawTabs(FGloamGui& G, ETab Here, bool bAtMooring, bool bForge);       // from the bench page too
	ETab TabAt(int32 HotId);                                       // the tab a mouse click means; Count: none
	ETab Beside(ETab Here, int32 By, bool bAtMooring, bool bForge);             // the next one that is there, round and round
	void Open(UGloamUi* Screens, ETab Tab);
}

class UGloamCraftPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual void Step(float DeltaTime) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }     // the two tabs have other boxes
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual void Back() override;
	virtual float HoldFor(EGloamKey Key) const override { return Material == INDEX_NONE && Key == EGloamKey::Act ? 0.5f : 0.f; }

private:
	// What stands on the page about the chosen thing. Worked out when something changed, not in every picture.
	struct FView
	{
		uint32 Stamp = 0;
		FGloamItem Now;
		FGloamItem After;
		GloamCraft::FBill Bill;
		TArray<FGloamAffix> Lines;                                 // the three to choose from
		TArray<EGloamPower> Powers;
		bool bCan = false;                                         // it can be improved once more
		bool bPays = false;
		bool bCompares = false;
		float Damage = 0.f;                                        // changes as shares, when it is worn
		float Toughness = 0.f;
	};

	struct FPlan
	{
		uint32 Stamp = 0;
		FGloamItem Sample;                                         // without its rolled lines
		GloamCraft::FBill Bill;
		FString Sure;
		FString Likely;
		FString Why;                                               // what is missing; empty when it can be made
	};

	bool AtHome() const;
	void Show(GloamCraftPages::ETab Next);
	void Refresh(const UGloamHero& Who);
	void RefreshPlan(const FGloamGui& G, const UGloamHero& Who);
	void DrawImprove(FGloamGui& G, const UGloamHero& Who);
	void DrawChange(FGloamGui& G, const UGloamHero& Who);
	void DrawMake(FGloamGui& G, const UGloamHero& Who);
	void DrawMaterials(FGloamGui& G, const UGloamHero& Who);
	void CloseMaterials(bool bUse);
	void DrawBill(FGloamGui& G, const UGloamHero& Who, const GloamCraft::FBill& Bill, float Top, float Bottom);
	int32 Offers() const { return View.Lines.Num() + View.Powers.Num(); }
	int32 IdOf(int32 Where) const;
	void Choose(int32 Where);
	void Improve();
	void Make();
	void Turn(int32 Row, int32 By);
	void Settle(const UGloamHero& Who);                            // the pattern always names things that exist

	GloamCraftPages::ETab Tab = GloamCraftPages::ETab::Improve;
	int32 Place = 0;                                               // of the chosen thing, see GloamCraft::ItemAt
	int32 Choice = INDEX_NONE;
	int32 Material = INDEX_NONE;                                    // zero-based Atlas cell while choosing the material for a pattern
	int32 BeforeMaterials = 0;
	int32 WarmedMaterials = 0;
	FView View;
	FPlan Plan;
	FGloamItem Made;                                               // shown until the pattern changes
	float Fresh = 0.f;                                             // fades after something was done
};
