// Two more tabs of Bram's bench. Forge (only at the Mooring): a frame, a core and a temper become a new piece, and the page says what is
// certain and what is open. Memory (at every bench): gear that remembers, its three deeds and the two endings of each.
// The rules are in Rules/GloamForge.h. Private to Ui.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamForge.h"
#include "Ui/GloamCraftPage.h"
#include "Ui/GloamWidgets.h"

class UGloamHero;

namespace GloamForgePages
{
	void SetNext(GloamCraftPages::ETab Tab);                       // which tab the screen of the bench shows when it opens
	bool TakesIt();                                                // that tab is one of the two here
}

class UGloamForgePage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual void Step(float DeltaTime) override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual float HoldFor(EGloamKey Key) const override;

private:
	bool AtHome() const;
	bool MayForgeHere() const;
	void Show(GloamCraftPages::ETab Next);
	void Settle(const UGloamHero& Who);                            // the plan always names things that exist
	void Turn(int32 Row, int32 By);
	void Forge();
	void DrawForge(FGloamGui& G, const UGloamHero& Who);
	void DrawPlan(FGloamGui& G, const UGloamHero& Who, const FSlateRect& Card);
	void DrawCores(FGloamGui& G, const UGloamHero& Who);
	void DrawMemory(FGloamGui& G, const UGloamHero& Who);
	void DrawDeeds(FGloamGui& G, const UGloamHero& Who, const FGloamItem& Item);
	void Speak();                                                  // the chosen piece is heard in place of another one
	int32 IdOf(int32 Where) const;
	void End(int32 Which);                                         // deed x 2 + ending

	GloamCraftPages::ETab Tab = GloamCraftPages::ETab::Memory;
	int32 Place = 0;                                               // of the chosen thing, see GloamCraft::ItemAt
	FGloamItem Made;                                               // shown until the plan changes
	float Fresh = 0.f;                                             // fades after something was done
};

TSharedPtr<FGloamPage> MakeGloamForgePage();
