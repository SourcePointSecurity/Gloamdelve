// Marks: what attributes are for. Twenty, forty and seventy points in one of them open a mark, and each mark has a side for the fight
// and one for everything else. Only one side works at a time.
#include "Rules/GloamLife.h"
#include "Rules/GloamLifeInner.h"

#define LOCTEXT_NAMESPACE "GloamLifeMarks"

namespace GloamLifeMarksLocal
{
	using EWhat = EGloamLifeWhat;
	using EWhen = EGloamLifeWhen;
	using EGift = EGloamLifeGift;
	using FMark = GloamLife::FMark;

	struct FSide
	{
		FText Name;
		FText Gift;
		EGift Special = EGift::None;
		TArray<FGloamLifeEffect> Effects;
		EGloamLifeNeed Needs = EGloamLifeNeed::None;
	};

	FMark Make(EGloamAttribute Attribute, const TCHAR* Word, int32 Points, const FSide& Fight, const FSide& Else)
	{
		FMark Out;
		Out.Attribute = Attribute;
		Out.Points = Points;
		Out.Id = FName(*(FString(Word) + FString::FromInt(Points)));
		const FSide* const Two[] = { &Fight, &Else };
		for (int32 Index = 0; Index < 2; ++Index)
		{
			FGloamLifeRow& Row = Out.Sides[Index];
			Row.Id = FName(*(FString(Word) + FString::FromInt(Points) + (Index == 0 ? TEXT("Fight") : TEXT("Outside"))));
			Row.Name = Two[Index]->Name;
			Row.Gift = Two[Index]->Gift;
			Row.Special = Two[Index]->Special;
			Row.Effects = Two[Index]->Effects;
			Row.Needs = Two[Index]->Needs;
		}
		return Out;
	}
}

const TArray<GloamLife::FMark>& GloamLife::Marks()
{
	using namespace GloamLifeMarksLocal;
	static const TArray<FMark> Rows =
	{
		Make(EGloamAttribute::Insight, TEXT("Insight"), 20,
			{ LOCTEXT("I20F", "Wide waters"), LOCTEXT("I20FGift", "Reactions reach 15% further"), EGift::None, { { EWhat::React, 0.15f } } },
			{ LOCTEXT("I20O", "Old signs"), LOCTEXT("I20OGift", "You can read them: one hidden room of each floor stands on your map"), EGift::OneSecret, {} }),
		Make(EGloamAttribute::Insight, TEXT("Insight"), 40,
			{ LOCTEXT("I40F", "Three colors"), LOCTEXT("I40FGift", "The third different element within 6 seconds strikes 14% harder"), EGift::ThirdElement, {} },
			{ LOCTEXT("I40O", "Sees it coming"), LOCTEXT("I40OGift", "At the bench you see the first line a thing would get before you pay"), EGift::ForgeTells, {} }),
		Make(EGloamAttribute::Insight, TEXT("Insight"), 70,
			{ LOCTEXT("I70F", "Stained hands"), LOCTEXT("I70FGift", "Your basic attack carries the element you used last"), EGift::BasicElement, {} },
			{ LOCTEXT("I70O", "Wet ink"), LOCTEXT("I70OGift", "Once in each descent the roads of the chart may be drawn again"), EGift::Redraw, {} }),

		Make(EGloamAttribute::Vigor, TEXT("Vigor"), 20,
			{ LOCTEXT("V20F", "Heavy boots"), LOCTEXT("V20FGift", "Small foes cannot push you"), EGift::SmallCannotPush, {} },
			{ LOCTEXT("V20O", "Broad shoulder"), LOCTEXT("V20OGift", "You force stuck doors and lids"), EGift::ForceLids, {}, EGloamLifeNeed::Trades }),
		Make(EGloamAttribute::Vigor, TEXT("Vigor"), 40,
			{ LOCTEXT("V40F", "Give it back"), LOCTEXT("V40FGift", "Strike back within 3 seconds of a heavy blow, and a third of it returns as health"), EGift::StrikeBack, {} },
			{ LOCTEXT("V40O", "Deep pockets"), LOCTEXT("V40OGift", "You carry one tonic more"), EGift::None, { { EWhat::Tonics, 1.f } } }),
		Make(EGloamAttribute::Vigor, TEXT("Vigor"), 70,
			{ LOCTEXT("V70F", "Falling tower"), LOCTEXT("V70FGift", "Once in each fight the first foe you stagger bursts"), EGift::StaggerBurst, {} },
			{ LOCTEXT("V70O", "Up before dawn"), LOCTEXT("V70OGift", "A camp gives you time for one thing more"), EGift::CampAct, {}, EGloamLifeNeed::Camps }),

		Make(EGloamAttribute::Clarity, TEXT("Clarity"), 20,
			{ LOCTEXT("C20F", "Deep breath"), LOCTEXT("C20FGift", "An elite that falls gives 15 of your gauge"), EGift::EliteFills, {} },
			{ LOCTEXT("C20O", "Quiet ear"), LOCTEXT("C20OGift", "Stand still at a doorway, and you hear how many wait behind it"), EGift::HearRoom, {} }),
		Make(EGloamAttribute::Clarity, TEXT("Clarity"), 40,
			{ LOCTEXT("C40F", "Overflow"), LOCTEXT("C40FGift", "With a full gauge the next skill costs nothing, once in 25 seconds"), EGift::FreeSkill, {} },
			{ LOCTEXT("C40O", "Steady hand"), LOCTEXT("C40OGift", "When a trade goes wrong you may try a second time"), EGift::SecondTry, {}, EGloamLifeNeed::Trades }),
		Make(EGloamAttribute::Clarity, TEXT("Clarity"), 70,
			{ LOCTEXT("C70F", "Without a break"), LOCTEXT("C70FGift", "A dodge no longer ends a skill that you hold"), EGift::HeldDodge, {} },
			{ LOCTEXT("C70O", "A fourth hook"), LOCTEXT("C70OGift", "You may keep a fourth build"), EGift::FourthBuild, {} }),

		Make(EGloamAttribute::Reflex, TEXT("Reflex"), 20,
			{ LOCTEXT("R20F", "Cat's blink"), LOCTEXT("R20FGift", "The last moment for a dodge is 0.03 seconds longer"), EGift::None, { { EWhat::LateWindow, 0.03f } } },
			{ LOCTEXT("R20O", "Small tools"), LOCTEXT("R20OGift", "Stand still beside a trap for a moment, and it is out of order"), EGift::StopTraps, {} }),
		Make(EGloamAttribute::Reflex, TEXT("Reflex"), 40,
			{ LOCTEXT("R40F", "Like smoke"), LOCTEXT("R40FGift", "After a dodge at the last moment you walk through foes for a second"), EGift::WalkThrough, {} },
			{ LOCTEXT("R40O", "Let them sleep"), LOCTEXT("R40OGift", "Sleepers do not wake when you pass: they notice you from less than half as far"), EGift::None, { { EWhat::Wake, -0.55f } } }),
		Make(EGloamAttribute::Reflex, TEXT("Reflex"), 70,
			{ LOCTEXT("R70F", "Twice as quick"), LOCTEXT("R70FGift", "Every 18 seconds a second dodge is ready"), EGift::SecondDodge, {} },
			{ LOCTEXT("R70O", "Light fingers"), LOCTEXT("R70OGift", "Dodge through an elite, and you have one thing of it in your hand"), EGift::Thief, {} }),
	};
	return Rows;
}

const GloamLife::FMark* GloamLife::Mark(FName Id)
{
	return Id.IsNone() ? nullptr : Marks().FindByPredicate([Id](const FMark& One) { return One.Id == Id; });
}

int32 GloamLife::Spent(const FGloamHeroSave& Hero, EGloamAttribute Attribute) { return Hero.Attributes.FindRef(Attribute); }
bool GloamLife::IsOpen(const FGloamHeroSave& Hero, const FMark& Row) { return Spent(Hero, Row.Attribute) >= Row.Points; }

int32 GloamLife::SideOf(const FGloamHeroSave& Hero, FName Id)
{
	const int32* Side = Hero.Life.Marks.Find(Id);
	const FMark* Row = Side ? Mark(Id) : nullptr;
	return Row && IsOpen(Hero, *Row) && (*Side == Fighting || *Side == Outside) ? *Side : 0;
}

FText GloamLife::WhyNot(const FGloamHeroSave& Hero, FName Id, int32 Side, bool bAtMooring)
{
	const FMark* Row = Mark(Id);
	if (!Row || (Side != Fighting && Side != Outside)) { return LOCTEXT("NoMark", "There is no such mark"); }
	if (!IsOpen(Hero, *Row)) { return FText::Format(LOCTEXT("Shut", "It opens with {0} points of your own"), Row->Points); }
	if (!IsThere(Row->Sides[Side - 1].Needs)) { return LOCTEXT("Waits", "This side begins later in this tale"); }
	const int32 Now = Hero.Life.Marks.FindRef(Id);
	if (Now == Side) { return LOCTEXT("Same", "This side is the one that shows"); }
	if (Now != 0 && !bAtMooring) { return LOCTEXT("OnlyHome", "A mark is turned at the Mooring"); }
	return FText();
}

bool GloamLife::Turn(FGloamHeroSave& Hero, FName Id, int32 Side, bool bAtMooring)
{
	if (!WhyNot(Hero, Id, Side, bAtMooring).IsEmpty()) { return false; }
	Hero.Life.Marks.Add(Id, Side);
	return true;
}

#undef LOCTEXT_NAMESPACE
