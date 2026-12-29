// By the fire of the Mooring, from level 30 on: a hero chooses a second calling and the three skills to borrow from it.
// What may be chosen, and what it costs, is decided in Rules/GloamCalling.h. Here it is only shown.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

class UGloamCallingPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual int32 FirstFocus() const override { return ClassBase + Shown; }
	virtual bool KeepsPlace() const override { return false; }
	virtual void Focused(int32 Id, bool bByPad) override;
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual bool Steer(int32 Id, EGloamKey Direction) override;
	virtual void Press(EGloamKey Key) override;
	virtual bool RawKey(const FKey& Key) override;
	virtual void Scroll(float Amount) override;
	virtual void Back() override;

	// Boxes of the texts that must never be cut; the tests measure every pair against them.
	static constexpr float KnotWide = 536.f;
	static constexpr float KnotHigh = 96.f;
	static constexpr float BlurbHigh = 92.f;

private:
#if WITH_DEV_AUTOMATION_TESTS
	friend class FGloamCallingSelectorTest;
#endif
	void BuildRoster(EGloamHeroClass Own, const UGloamHero* Who);

	// Page turns keep the absolute class ID. The skill and placement IDs must stay disjoint.
	enum : int32 { ClassBase = 100, SkillBase = 20, PlaceBase = 40, ConfirmId = 50 };
	static_assert(SkillBase + GloamConst::ClassSpellCount <= PlaceBase && ConfirmId < ClassBase);
	void ShowClass(int32 Next, bool bKeepSkill);
	static constexpr int32 Three = 3;

	struct FHand { EGloamSpell On[Three] = {}; };                                  // X, Y and RB

	EGloamHeroClass Which() const { return Classes.IsValidIndex(Shown) ? Classes[Shown] : EGloamHeroClass::Count; }
	EGloamSpell SkillAt(int32 Index) const;
	int32 PlaceOf(EGloamSpell Spell) const;                                        // INDEX_NONE: not among the three
	TArray<EGloamSpell> Picked() const;                                            // without the empty places
	void Toggle(EGloamSpell Spell);
	void NextButton(EGloamSpell Spell);
	void AskIt();
	void DoIt();

	void DrawClass(FGloamGui& G, const UGloamHero& Who, int32 Index, const FSlateRect& R) const;
	void DrawSkill(FGloamGui& G, const UGloamHero& Who, int32 Index, const FSlateRect& R) const;
	void DrawPair(FGloamGui& G, const UGloamHero& Who) const;

	TArray<EGloamHeroClass> Classes;
	TArray<FHand> Hands;                       // one for each class, so that looking at another one loses nothing
	double NextStickTurn = 0.0;
	int32 Shown = 0;                           // of Classes
	int32 Looked = 0;                          // the skill whose numbers are shown
};
