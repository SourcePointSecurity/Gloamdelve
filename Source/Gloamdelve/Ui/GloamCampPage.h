// The page of the fire (6-B5, 6-B6): five things of which two may be done, the kitchen, what Watch has seen, and whoever has come
// in the night. World/GloamCamp does the work.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

class AGloamCamp;

class UGloamCampPage : public FGloamPage
{
public:
	virtual void Opened() override;
	virtual void Draw(FGloamGui& G) override;
	virtual void Closing() override;
	virtual int32 FirstFocus() const override;
	virtual bool KeepsPlace() const override { return false; }
	virtual void Accept(int32 Id, bool bByPad) override;
	virtual void Press(EGloamKey Key) override;
	virtual float HoldFor(EGloamKey Key) const override { return Key == EGloamKey::Act && View == EView::Acts ? 0.35f : 0.f; }
	virtual void Back() override;
	virtual void StartKey() override { FGloamPage::Back(); }

private:
	enum class EView : uint8 { Acts, Bag, Recipes, Seen, Guest };
	enum : int32 { ActBase = 1, SleepId = 10, FoodBase = 100, CookId = 140, MealBase = 200, GuestBase = 300 };

	AGloamCamp* Camp() const;
	void Show(EView Next);
	void DrawActs(FGloamGui& G);
	void DrawBag(FGloamGui& G);
	void DrawRecipes(FGloamGui& G);
	void DrawSeen(FGloamGui& G);
	void DrawGuest(FGloamGui& G);
	void DrawPlates(FGloamGui& G, float X, float Y, float Wide) const;     // what he has eaten, and the three flasks
	void Do(int32 Index);
	void PutIn(int32 Index);
	void Cook();
	void Take(int32 Index);

	EView View = EView::Acts;
	FName Pot[2];
	FString Said;                                           // the last thing that happened, below the page
	bool bGoesOn = false;                                   // closes only to open the bench
};
