#include "Ui/GloamCampPage.h"

#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamCampRules.h"
#include "Rules/GloamKitchen.h"
#include "Ui/GloamHeroParts.h"
#include "Ui/GloamPages4.h"
#include "World/GloamCamp.h"
#include "World/GloamTradesHand.h"

#include "Engine/World.h"

namespace GloamCampPageLocal
{
	constexpr float HoldToAnswer = 0.3f;
	constexpr int32 FoodsInRow = 6;
	constexpr int32 MealsInRow = 2;

	const TArray<const GloamKitchen::FMeal*>& Rows()
	{
		// The plain ones first: they are always there.
		static const TArray<const GloamKitchen::FMeal*> List = []()
		{
			TArray<const GloamKitchen::FMeal*> Out;
			for (const GloamKitchen::FMeal& One : GloamKitchen::Plain()) { Out.Add(&One); }
			for (const GloamKitchen::FMeal& One : GloamKitchen::Meals()) { Out.Add(&One); }
			return Out;
		}();
		return List;
	}

	FString NameOf(FName Food) { const GloamKitchen::FFood* Row = GloamKitchen::FindFood(Food); return Row ? Row->Name.ToString() : FString(); }

	// Three shapes for three sorts, so that nobody has to tell them apart by colour: a leaf, a fish, an egg.
	void FoodSign(FGloamGui& G, const GloamKitchen::FFood& Food, const FVector2f& C, float S, float A)
	{
		if (const FName Own(*(TEXT("T_Icon_Food_") + Food.Id.ToString())); G.HasPicture(Own))
		{
			const float Half = S * 1.35f;
			G.Picture(Own, FString(), FSlateRect(C.X - Half, C.Y - Half, C.X + Half, C.Y + Half), FLinearColor::White, A);
			return;
		}
		const FLinearColor Ink = GloamStyle::WithAlpha(Food.Colour, A);
		if (Food.Sort == GloamKitchen::ESort::Herb)
		{
			const FVector2f Leaf[] = { { C.X, C.Y - S }, { C.X + S * 0.55f, C.Y - S * 0.2f }, { C.X + S * 0.35f, C.Y + S * 0.45f }, { C.X, C.Y + S * 0.7f }, { C.X - S * 0.35f, C.Y + S * 0.45f }, { C.X - S * 0.55f, C.Y - S * 0.2f } };
			G.Poly(Leaf, Ink);
			G.Line(FVector2f(C.X, C.Y - S * 0.6f), FVector2f(C.X, C.Y + S), GloamStyle::WithAlpha(GloamStyle::Night, A), 3.f);
		}
		else if (Food.Sort == GloamKitchen::ESort::Fish)
		{
			const FVector2f Body[] = { { C.X - S, C.Y }, { C.X - S * 0.3f, C.Y - S * 0.5f }, { C.X + S * 0.45f, C.Y - S * 0.15f }, { C.X + S * 0.45f, C.Y + S * 0.15f }, { C.X - S * 0.3f, C.Y + S * 0.5f } };
			const FVector2f Tail[] = { { C.X + S * 0.4f, C.Y }, { C.X + S, C.Y - S * 0.5f }, { C.X + S, C.Y + S * 0.5f } };
			G.Poly(Body, Ink);
			G.Poly(Tail, Ink);
			G.Disc(FVector2f(C.X - S * 0.55f, C.Y - S * 0.08f), S * 0.1f, GloamStyle::WithAlpha(GloamStyle::Night, A));
		}
		else
		{
			G.Disc(FVector2f(C.X, C.Y + S * 0.12f), S * 0.72f, Ink);
			G.Disc(FVector2f(C.X - S * 0.2f, C.Y - S * 0.15f), S * 0.16f, GloamStyle::WithAlpha(GloamStyle::Ink, A * 0.6f));
		}
	}
}

AGloamCamp* UGloamCampPage::Camp() const { return AGloamCamp::Find(Host); }

void UGloamCampPage::Opened()
{
	const AGloamCamp* Fire = Camp();
	View = Fire && Fire->Guest() ? EView::Guest : EView::Acts;
	bGoesOn = false;
	Said.Reset();
}

void UGloamCampPage::Closing()
{
	// Nothing left to do: he lies down by himself when he closes the page.
	AGloamCamp* Fire = Camp();
	if (Fire && !bGoesOn && Fire->State() == AGloamCamp::EState::Burning && Fire->Left() == 0) { Fire->LieDown(); }
}

int32 UGloamCampPage::FirstFocus() const
{
	switch (View)
	{
	case EView::Bag:     return FoodBase;
	case EView::Recipes: return MealBase;
	case EView::Seen:    return SleepId;
	case EView::Guest:   return GuestBase;
	default:             break;
	}
	const AGloamCamp* Fire = Camp();
	const TArray<GloamCampRules::FAct>& Acts = GloamCampRules::Acts();
	for (int32 Index = 0; Index < Acts.Num(); ++Index) { if (Fire && Fire->May(Acts[Index].Id)) { return ActBase + Index; } }
	return SleepId;
}

void UGloamCampPage::Show(EView Next)
{
	View = Next;
	if (Host) { Host->Turned(FirstFocus()); }
}

void UGloamCampPage::Back()
{
	if (View == EView::Bag || View == EView::Recipes || View == EView::Seen) { Cue(EGloamCue::UiBack); Show(EView::Acts); return; }
	FGloamPage::Back();
}

// ---------------------------------------------------------------- Presses

void UGloamCampPage::Accept(int32 Id, bool bByPad)
{
	AGloamCamp* Fire = Camp();
	if (!Fire) { return; }
	if (Id >= GuestBase) { Take(Id - GuestBase); }
	else if (Id >= MealBase)
	{
		const TArray<const GloamKitchen::FMeal*>& Rows = GloamCampPageLocal::Rows();
		const UGloamHero* Who = Hero();
		if (!Rows.IsValidIndex(Id - MealBase) || !Who) { return; }
		const GloamKitchen::FMeal& Row = *Rows[Id - MealBase];
		const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
		if (!Row.First.IsNone() && !GloamKitchen::Knows(Save, Row.Id)) { Deny(TEXT("You do not know yet how that is made.")); return; }
		if (!GloamKitchen::CanCook(Save, Who->Data().HeroSeed, Row.Id)) { Deny(TEXT("Something for it is missing in the bag.")); return; }
		if (Row.bBrew && Save.Flasks.Num() >= FGloamTradesSave::MostFlasks) { Deny(TEXT("All three flasks are full.")); return; }
		if (Row.bBrew ? Fire->Fill(Row.Id) : Fire->Eat(Row.Id)) { Said = Row.Name.ToString() + TEXT(". ") + Row.Does.ToString(); Cue(EGloamCue::Tonic); }
		else { Deny(TEXT("There is no time left for that at this fire.")); }
	}
	else if (Id == CookId) { Cook(); }
	else if (Id >= FoodBase) { PutIn(Id - FoodBase); }
	else if (Id == SleepId)
	{
		if (Fire->State() != AGloamCamp::EState::Burning) { FGloamPage::Back(); return; }
		if (Fire->Left() == 0) { FGloamPage::Back(); return; }          // closing it is lying down
		Ask(TEXT("Lie down already?"), TEXT("There is still time for something else at this fire."),
			{ { TEXT("Lie down"), [this]() { if (AGloamCamp* Now = Camp()) { bGoesOn = true; Now->LieDown(); FGloamPage::Back(); } } }, { TEXT("Stay up"), nullptr } });
	}
	else { Do(Id - ActBase); }
}

void UGloamCampPage::Do(int32 Index)
{
	using namespace GloamCampRules;
	AGloamCamp* Fire = Camp();
	if (!Fire || !Acts().IsValidIndex(Index)) { return; }
	const FName Act = Acts()[Index].Id;
	const UGloamHero* Who = Hero();
	const bool bDone = Who && FGloamTradesHand::Of(*Who).CampActs.Contains(Act);
	const bool bBurns = Fire->State() == AGloamCamp::EState::Burning;
	// Pot, bench and look-out may be gone back to for as long as the fire burns.
	if (bDone && bBurns && Act == Eat) { Show(EView::Bag); return; }
	if (bDone && bBurns && Act == Watch) { Show(EView::Seen); return; }
	if (!(bDone && bBurns && Act == Plan) && !Fire->May(Act)) { Deny(bDone ? TEXT("That is done.") : TEXT("There is no time left for that at this fire.")); return; }
	if (Act == Eat) { Show(EView::Bag); return; }            // spent with the first thing that goes into the pot
	if (Act == Plan)
	{
		bGoesOn = true;
		if (!Fire->OpenPlan()) { bGoesOn = false; }          // else this page is gone: nothing of it may be touched any more
		return;
	}
	if (Act == Mend && Fire->DoMend()) { Said = TEXT("Whole again, and every tonic is back."); }
	else if (Act == Talk)
	{
		FText Words;
		if (Fire->DoTalk(Words)) { Said = Words.ToString(); Cue(EGloamCue::UiAccept); }
	}
	else if (Act == Watch && Fire->DoWatch()) { Cue(EGloamCue::PageRustle); Show(EView::Seen); return; }
	if (Fire->Left() == 0) { SetFocus(SleepId); }
}

void UGloamCampPage::PutIn(int32 Index)
{
	const TArray<GloamKitchen::FFood>& Foods = GloamKitchen::Foods();
	const UGloamHero* Who = Hero();
	if (!Foods.IsValidIndex(Index) || !Who) { return; }
	const FName Food = Foods[Index].Id;
	for (FName& One : Pot) { if (One == Food) { One = FName(); Cue(EGloamCue::UiBack); return; } }
	if (GloamKitchen::Have(FGloamTradesHand::Of(*Who), Food) <= 0) { Deny(TEXT("You have none of that.")); return; }
	if (Pot[0].IsNone()) { Pot[0] = Food; }
	else { Pot[1] = Food; }
	Cue(EGloamCue::UiAccept);
	if (!Pot[0].IsNone() && !Pot[1].IsNone()) { SetFocus(CookId); }
}

void UGloamCampPage::Cook()
{
	AGloamCamp* Fire = Camp();
	const UGloamHero* Who = Hero();
	if (!Fire || !Who) { return; }
	if (Pot[0].IsNone() || Pot[1].IsNone()) { Deny(TEXT("Two different things have to go into the pot.")); return; }
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	if (GloamKitchen::Tried(Save, Pot[0], Pot[1])) { Deny(TEXT("You have tried that before. It gives nothing.")); return; }
	const FName Known = GloamKitchen::MealOf(Who->Data().HeroSeed, Pot[0], Pot[1]);
	const bool bKnew = !Known.IsNone() && GloamKitchen::Knows(Save, Known);
	FName Meal;
	bool bHalf = false;
	if (!Fire->Cook(Pot[0], Pot[1], Meal, bHalf)) { Deny(bKnew && Save.Flasks.Num() >= FGloamTradesSave::MostFlasks ? TEXT("All three flasks are full.") : TEXT("There is no time left for that at this fire.")); return; }
	const GloamKitchen::FMeal* Row = GloamKitchen::FindMeal(Meal);
	const bool bMade = Row && !Row->First.IsNone();
	Said = !Row ? FString() : bMade ? (bKnew ? FString() : FString(TEXT("Something new! "))) + Row->Name.ToString() + TEXT(". ") + Row->Does.ToString()
		: bHalf ? FString(TEXT("Thin broth. But one of the two was the heart of something.")) : FString(TEXT("Thin broth, no more. These two do not like each other."));
	Cue(bMade && !bKnew ? EGloamCue::MasteryGained : EGloamCue::Tonic);
	Pot[0] = Pot[1] = FName();
	SetFocus(FoodBase);
}

void UGloamCampPage::Take(int32 Index)
{
	AGloamCamp* Fire = Camp();
	if (!Fire || !Fire->Guest()) { FGloamPage::Back(); return; }
	if (!Fire->MayAnswer(Index)) { Deny(TEXT("You do not have what that costs.")); return; }
	Cue(EGloamCue::UiAccept);
	UGloamUi* Screens = Ui();
	Fire->Answer(Index);                                   // what he gives lies by the fire, so the page goes
	if (Screens) { Screens->CloseScreen(); }
}

void UGloamCampPage::Press(EGloamKey Key)
{
	if (View == EView::Bag || View == EView::Recipes)
	{
		if (Key == EGloamKey::Prev || Key == EGloamKey::Next) { Cue(EGloamCue::UiMove); Show(View == EView::Bag ? EView::Recipes : EView::Bag); }
		else if (Key == EGloamKey::Act && View == EView::Bag) { Cook(); }
		return;
	}
	if (View != EView::Acts || (Key != EGloamKey::Act && Key != EGloamKey::Mark)) { return; }
	AGloamCamp* Fire = Camp();
	const UGloamHero* Who = Hero();
	if (!Fire || !Who || !FGloamTradesHand::Of(*Who).CampActs.Contains(GloamCampRules::Plan)) { return; }
	if (Key == EGloamKey::Mark)
	{
		UGloamUi* Screens = Ui();
		if (!Screens || Fire->State() != AGloamCamp::EState::Burning) { return; }
		bGoesOn = true;
		Screens->OpenScreen(EGloamScreen::Builds);           // this page is gone now, and comes back by itself
		return;
	}
	Ask(TEXT("Take all points back?"), TEXT("Attributes, skills and masteries, all of them, and at the fire it costs nothing. Then spend them again at the bench."),
		{ { TEXT("Take them back"), [this]()
		{
			AGloamCamp* Now = Camp();
			if (Now && Now->TakePointsBack()) { Cue(EGloamCue::LevelUp); Said = TEXT("All points are yours again."); }
			else { Deny(TEXT("There is nothing to take back.")); }
		} }, { TEXT("Leave them"), nullptr } });
}

// ---------------------------------------------------------------- Drawing

void UGloamCampPage::Draw(FGloamGui& G)
{
	using namespace GloamStyle;
	GloamHeroParts::Dark(G);
	const UGloamHero* Who = Hero();
	const AGloamCamp* Fire = Camp();
	if (!Who || !Fire) { G.Prompts({ { EGloamKey::Back, TEXT("Back") } }); return; }
	if (View == EView::Guest && !Fire->Guest()) { View = EView::Acts; }
	G.Heading(48.f, 38.f, View == EView::Guest ? TEXT("Somebody at the fire") : View == EView::Bag || View == EView::Recipes ? TEXT("The pot") : View == EView::Seen ? TEXT("The watch") : TEXT("The fire"));
	GloamHeroParts::Purse(G, 1872.f, 62.f, Who->Data().Filings);
	switch (View)
	{
	case EView::Bag:     DrawBag(G); break;
	case EView::Recipes: DrawRecipes(G); break;
	case EView::Seen:    DrawSeen(G); break;
	case EView::Guest:   DrawGuest(G); break;
	default:             DrawActs(G); break;
	}
	if (!Said.IsEmpty() && View != EView::Guest) { G.Fit(Box(48.f, 950.f, 1824.f, 40.f), Said, 22.f, Teal, EGloamAlign::Left, EGloamFace::Bold); }
}

void UGloamCampPage::DrawActs(FGloamGui& G)
{
	using namespace GloamStyle;
	const AGloamCamp* Fire = Camp();
	const UGloamHero* Who = Hero();
	const TArray<GloamCampRules::FAct>& Acts = GloamCampRules::Acts();
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	const int32 Left = Fire->Left();
	G.Fit(Box(48.f, 108.f, 1200.f, 36.f), Left > 0 ? FString::Printf(TEXT("The night is short. You can still do %d of these."), Left) : FString(TEXT("The fire is low. Time to lie down.")), 22.f, Left > 0 ? Ink : Amber);
	const float Wide = (1824.f - 4.f * 24.f) / 5.f;
	for (int32 Index = 0; Index < Acts.Num(); ++Index)
	{
		const int32 Id = ActBase + Index;
		const FSlateRect R = Box(48.f + Index * (Wide + 24.f), 170.f, Wide, 470.f);
		const bool bLit = G.Is(Id);
		const bool bDone = Save.CampActs.Contains(Acts[Index].Id);
		const bool bMay = Fire->May(Acts[Index].Id);
		G.Hot(Id, R);
		G.Plate(R, bLit ? Lit : GloamStyle::Plate, bLit ? Amber : bDone ? Teal : bMay ? Brass : BrassDim, 22.f, CutTL | CutBR);
		const FVector2f C((R.Left + R.Right) * 0.5f, R.Top + 104.f);
		const FLinearColor Tone = bDone ? Teal : bMay ? Amber : InkDim;
		const FName Act = Acts[Index].Id;
		// A sign for each: a pot, a mended flask, a plan, two who talk, an eye.
		if (Act == GloamCampRules::Eat)
		{
			G.Path({ { C.X - 46.f, C.Y - 16.f }, { C.X - 38.f, C.Y + 36.f }, { C.X + 38.f, C.Y + 36.f }, { C.X + 46.f, C.Y - 16.f } }, Tone, 4.f);
			G.Line(FVector2f(C.X - 58.f, C.Y - 16.f), FVector2f(C.X + 58.f, C.Y - 16.f), Tone, 4.f);
			for (int32 Wisp = -1; Wisp <= 1; ++Wisp) { G.Path({ { C.X + Wisp * 22.f, C.Y - 28.f }, { C.X + Wisp * 22.f + 7.f, C.Y - 40.f }, { C.X + Wisp * 22.f, C.Y - 52.f } }, Tone, 3.f); }
		}
		else if (Act == GloamCampRules::Mend)
		{
			G.Path({ { C.X - 12.f, C.Y - 50.f }, { C.X - 12.f, C.Y - 18.f }, { C.X - 34.f, C.Y + 40.f }, { C.X + 34.f, C.Y + 40.f }, { C.X + 12.f, C.Y - 18.f }, { C.X + 12.f, C.Y - 50.f } }, Tone, 4.f, true);
			G.Line(FVector2f(C.X - 14.f, C.Y + 16.f), FVector2f(C.X + 14.f, C.Y + 16.f), Tone, 5.f);
			G.Line(FVector2f(C.X, C.Y + 2.f), FVector2f(C.X, C.Y + 30.f), Tone, 5.f);
		}
		else if (Act == GloamCampRules::Plan)
		{
			G.Path({ { C.X - 52.f, C.Y - 38.f }, { C.X + 52.f, C.Y - 38.f }, { C.X + 52.f, C.Y + 38.f }, { C.X - 52.f, C.Y + 38.f } }, Tone, 4.f, true);
			G.Path({ { C.X - 36.f, C.Y + 20.f }, { C.X - 10.f, C.Y - 14.f }, { C.X + 12.f, C.Y + 8.f }, { C.X + 38.f, C.Y - 20.f } }, Tone, 3.f);
			G.Disc(FVector2f(C.X - 36.f, C.Y + 20.f), 6.f, Tone);
			G.Disc(FVector2f(C.X + 38.f, C.Y - 20.f), 6.f, Tone);
		}
		else if (Act == GloamCampRules::Talk)
		{
			for (const float Side : { -1.f, 1.f })
			{
				G.Arc(FVector2f(C.X + Side * 32.f, C.Y - 18.f), 15.f, 0.f, 360.f, Tone, 4.f);
				G.Path({ { C.X + Side * 60.f, C.Y + 38.f }, { C.X + Side * 48.f, C.Y + 6.f }, { C.X + Side * 16.f, C.Y + 6.f }, { C.X + Side * 6.f, C.Y + 38.f } }, Tone, 4.f);
			}
		}
		else
		{
			G.Path({ { C.X - 58.f, C.Y }, { C.X - 26.f, C.Y - 28.f }, { C.X + 26.f, C.Y - 28.f }, { C.X + 58.f, C.Y }, { C.X + 26.f, C.Y + 28.f }, { C.X - 26.f, C.Y + 28.f } }, Tone, 4.f, true);
			G.Disc(C, 13.f, Tone);
		}
		G.Fit(Box(R.Left + 20.f, R.Top + 178.f, Wide - 40.f, 46.f), Acts[Index].Name.ToString(), 30.f, bMay || bDone ? Ink : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		FString Line = Acts[Index].Line.ToString();
		if (Act == GloamCampRules::Talk && Who->Data().With == EGloamCompanion::None) { Line = TEXT("Nobody walks with you. You go over the day aloud, and learn something for a trade."); }
		G.ParaIn(FSlateRect(R.Left + 24.f, R.Top + 236.f, R.Right - 24.f, R.Bottom - 70.f), Line, 20.f, bMay || bDone ? Ink : InkDim);
		G.Fit(FSlateRect(R.Left + 24.f, R.Bottom - 60.f, R.Right - 24.f, R.Bottom - 18.f), bDone ? TEXT("Done") : bMay ? TEXT("") : TEXT("No time left"), 19.f, bDone ? Teal : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
		if (bLit) { G.FocusFrame(R, 24.f); }
	}
	DrawPlates(G, 48.f, 676.f, 1200.f);
	G.Button(SleepId, Box(1320.f, 700.f, 552.f, 96.f), TEXT("Lie down"), true, Save.CampActs.Contains(GloamCampRules::Watch) ? TEXT("You keep watch. Nobody surprises you") : TEXT("Nobody keeps watch. Somebody may come"));
	TArray<FGloamPrompt> Row = { { EGloamKey::Accept, TEXT("Do it"), 0.f, false } };
	if (Save.CampActs.Contains(GloamCampRules::Plan))
	{
		Row.Add({ EGloamKey::Mark, TEXT("Saved builds") });
		Row.Add({ EGloamKey::Act, TEXT("Hold: take all points back"), HoldFor(EGloamKey::Act) });
	}
	Row.Add({ EGloamKey::Back, Left > 0 ? TEXT("Back to the room") : TEXT("Lie down") });
	G.Prompts(Row);
}

void UGloamCampPage::DrawPlates(FGloamGui& G, float X, float Y, float Wide) const
{
	using namespace GloamStyle;
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero());
	const GloamKitchen::FMeal* Dish = Save.Dish.IsNone() ? nullptr : GloamKitchen::FindMeal(Save.Dish);
	G.Fit(Box(X, Y, 170.f, 40.f), TEXT("Eaten"), 20.f, InkDim);
	G.Fit(Box(X + 170.f, Y, Wide - 170.f, 40.f), Dish ? Dish->Name.ToString() + TEXT(". ") + Dish->Does.ToString() : FString(TEXT("Nothing yet")), 21.f, Dish ? Ink : InkDim);
	G.Fit(Box(X, Y + 54.f, 170.f, 40.f), TEXT("Flasks"), 20.f, InkDim);
	const float One = (Wide - 170.f) / FGloamTradesSave::MostFlasks;
	for (int32 At = 0; At < FGloamTradesSave::MostFlasks; ++At)
	{
		const GloamKitchen::FMeal* Brew = Save.Flasks.IsValidIndex(At) ? GloamKitchen::FindMeal(Save.Flasks[At]) : nullptr;
		const GloamKitchen::FFood* Food = Brew ? GloamKitchen::FindFood(Brew->First) : nullptr;
		const FSlateRect R = Box(X + 170.f + At * One, Y + 50.f, One - 14.f, 46.f);
		G.Plate(R, Raised, Food ? Food->Colour : BrassDim, 8.f, CutTL | CutBR);
		G.Fit(Grow(R, -10.f), Brew ? Brew->Name.ToString() : FString(TEXT("Tonic")), 19.f, Brew ? Ink : InkDim, EGloamAlign::Centre);
	}
}

void UGloamCampPage::DrawBag(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamCampPageLocal;
	const UGloamHero* Who = Hero();
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	const TArray<GloamKitchen::FFood>& Foods = GloamKitchen::Foods();
	G.Fit(Box(48.f, 108.f, 1240.f, 36.f), TEXT("Put two different things together. What fails still fills the belly a little."), 21.f, InkDim);
	const float Wide = 196.f;
	for (int32 Index = 0; Index < Foods.Num(); ++Index)
	{
		const int32 Id = FoodBase + Index;
		const FSlateRect R = Box(48.f + (Index % FoodsInRow) * (Wide + 12.f), 160.f + (Index / FoodsInRow) * 178.f, Wide, 166.f);
		const int32 Count = GloamKitchen::Have(Save, Foods[Index].Id);
		const bool bIn = Pot[0] == Foods[Index].Id || Pot[1] == Foods[Index].Id;
		const bool bLit = G.Is(Id);
		G.Hot(Id, R);
		G.Plate(R, bLit ? Lit : bIn ? Raised : GloamStyle::Plate, bIn ? Teal : bLit ? Amber : BrassDim, 12.f, CutTL | CutBR, bIn ? 3.f : 2.f);
		FoodSign(G, Foods[Index], FVector2f((R.Left + R.Right) * 0.5f, R.Top + 62.f), 36.f, Count > 0 ? 1.f : 0.18f);
		if (Count > 0) { G.Fit(FSlateRect(R.Right - 60.f, R.Top + 8.f, R.Right - 14.f, R.Top + 38.f), FString::FromInt(Count), 21.f, Ink, EGloamAlign::Right, EGloamFace::Bold); }
		G.Fit(FSlateRect(R.Left + 8.f, R.Bottom - 48.f, R.Right - 8.f, R.Bottom - 12.f), Foods[Index].Name.ToString(), 19.f, Count > 0 ? Ink : InkDim, EGloamAlign::Centre);
		if (bLit) { G.FocusFrame(R, 14.f); }
	}

	// The pot.
	const float X = 1336.f;
	G.Plate(Box(X, 160.f, 536.f, 332.f), GloamStyle::Plate, Brass, 20.f, CutTL | CutBR);
	for (int32 At = 0; At < 2; ++At)
	{
		const FSlateRect R = Box(X + 34.f + At * 242.f, 190.f, 226.f, 150.f);
		G.Plate(R, Night, Pot[At].IsNone() ? BrassDim : Teal, 12.f, CutTL | CutBR);
		if (const GloamKitchen::FFood* Food = GloamKitchen::FindFood(Pot[At]))
		{
			FoodSign(G, *Food, FVector2f((R.Left + R.Right) * 0.5f, R.Top + 58.f), 36.f, 1.f);
			G.Fit(FSlateRect(R.Left + 8.f, R.Bottom - 44.f, R.Right - 8.f, R.Bottom - 10.f), Food->Name.ToString(), 19.f, Ink, EGloamAlign::Centre);
		}
	}
	const FName Makes = Pot[0].IsNone() || Pot[1].IsNone() ? FName() : GloamKitchen::MealOf(Who->Data().HeroSeed, Pot[0], Pot[1]);
	const GloamKitchen::FMeal* Row = !Makes.IsNone() && GloamKitchen::Knows(Save, Makes) ? GloamKitchen::FindMeal(Makes) : nullptr;
	const bool bTried = !Pot[1].IsNone() && GloamKitchen::Tried(Save, Pot[0], Pot[1]);
	G.Fit(Box(X + 34.f, 356.f, 468.f, 34.f), Row ? Row->Name.ToString() : bTried ? FString(TEXT("Tried before: nothing")) : Pot[1].IsNone() ? FString(TEXT("Two things")) : FString(TEXT("Who knows?")), 21.f, Row ? Teal : InkDim, EGloamAlign::Centre, EGloamFace::Bold);
	G.Button(CookId, Box(X + 34.f, 402.f, 468.f, 70.f), TEXT("Cook"), !Pot[0].IsNone() && !Pot[1].IsNone() && !bTried);

	G.Fit(Box(X, 520.f, 536.f, 34.f), TEXT("Three plain meals are always there, under recipes"), 18.f, InkDim);
	const GloamKitchen::FMeal* Dish = Save.Dish.IsNone() ? nullptr : GloamKitchen::FindMeal(Save.Dish);
	G.Fit(Box(X, 566.f, 536.f, 34.f), TEXT("Eaten"), 19.f, InkDim);
	G.ParaIn(Box(X, 600.f, 536.f, 96.f), Dish ? Dish->Name.ToString() + TEXT(". ") + Dish->Does.ToString() : FString(TEXT("Nothing yet")), 20.f, Dish ? Ink : InkDim);
	G.Fit(Box(X, 706.f, 536.f, 34.f), FString::Printf(TEXT("Flasks filled: %d of %d"), Save.Flasks.Num(), FGloamTradesSave::MostFlasks), 19.f, InkDim);
	G.Prompts({ { EGloamKey::Accept, TEXT("Into the pot, or out"), 0.f, false }, { EGloamKey::Act, TEXT("Cook") }, { EGloamKey::Next, TEXT("Recipes") }, { EGloamKey::Back, TEXT("To the fire") } });
}

void UGloamCampPage::DrawRecipes(FGloamGui& G)
{
	using namespace GloamStyle;
	using namespace GloamCampPageLocal;
	const UGloamHero* Who = Hero();
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	const TArray<const GloamKitchen::FMeal*>& List = Rows();
	G.Fit(Box(48.f, 108.f, 1240.f, 34.f), FString::Printf(TEXT("You know %d of %d. Nobody else cooks them quite like you."), Save.Dishes.Num(), GloamKitchen::Meals().Num()), 21.f, InkDim);
	const float Wide = 900.f;
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		const GloamKitchen::FMeal& Row = *List[Index];
		const int32 Id = MealBase + Index;
		const FSlateRect R = Box(48.f + (Index % MealsInRow) * (Wide + 24.f), 150.f + (Index / MealsInRow) * 49.f, Wide, 44.f);
		const bool bPlain = Row.First.IsNone();
		const bool bKnown = bPlain || GloamKitchen::Knows(Save, Row.Id);
		const bool bCan = bKnown && GloamKitchen::CanCook(Save, Who->Data().HeroSeed, Row.Id);
		const bool bLit = G.Is(Id);
		G.Hot(Id, R);
		G.Plate(R, bLit ? Lit : GloamStyle::Plate, bLit ? Amber : bCan ? Brass : BrassDim, 8.f, CutTL | CutBR);
		const FLinearColor Tone = bCan ? Ink : InkDim;
		G.Fit(FSlateRect(R.Left + 14.f, R.Top, R.Left + 218.f, R.Bottom), bKnown ? Row.Name.ToString() : FString(Row.bBrew ? TEXT("A brew") : TEXT("A dish")), 19.f, bCan ? Amber : Tone, EGloamAlign::Left, EGloamFace::Bold);
		FString Needs = TEXT("always there");
		// What belongs to it is no secret: that is where trying begins.
		if (!bPlain) { Needs = NameOf(Row.First) + TEXT(" + ") + (bKnown ? NameOf(GloamKitchen::SecondOf(Who->Data().HeroSeed, Row.Id)) : FString(TEXT("?"))); }
		G.Fit(FSlateRect(R.Left + 226.f, R.Top, R.Left + 470.f, R.Bottom), Needs, 17.f, Tone);
		G.Fit(FSlateRect(R.Left + 478.f, R.Top, R.Right - 12.f, R.Bottom), bKnown ? Row.Does.ToString() : FString(), 17.f, Tone);
		if (bLit) { G.FocusFrame(R, 10.f); }
	}
	G.Prompts({ { EGloamKey::Accept, TEXT("Cook it"), 0.f, false }, { EGloamKey::Prev, TEXT("The bag") }, { EGloamKey::Back, TEXT("To the fire") } });
}

void UGloamCampPage::DrawSeen(FGloamGui& G)
{
	using namespace GloamStyle;
	const TArray<FText> Lines = Camp()->Ahead();
	G.Fit(Box(48.f, 108.f, 1240.f, 36.f), TEXT("From up here you hear and see what waits below."), 21.f, InkDim);
	float Y = 176.f;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FSlateRect R = Box(48.f, Y, 1500.f, 92.f);
		G.Plate(R, GloamStyle::Plate, Index == 0 ? Brass : BrassDim, 14.f, CutTL | CutBR);
		G.ParaIn(FSlateRect(R.Left + 28.f, R.Top + 14.f, R.Right - 28.f, R.Bottom - 12.f), Lines[Index].ToString(), Index == 0 ? 27.f : 23.f, Index == 0 ? Amber : Ink, Index == 0 ? EGloamFace::Bold : EGloamFace::Body);
		Y += 108.f;
	}
	G.Button(SleepId, Box(48.f, 850.f, 552.f, 76.f), Camp()->Left() > 0 ? TEXT("Lie down") : TEXT("Lie down, and nobody comes"));
	G.Prompts({ { EGloamKey::Accept, TEXT("Do it"), 0.f, false }, { EGloamKey::Back, TEXT("To the fire") } });
}

void UGloamCampPage::DrawGuest(FGloamGui& G)
{
	using namespace GloamStyle;
	const AGloamCamp* Fire = Camp();
	const GloamCampRules::FVisitor* Came = Fire->Guest();
	if (!Came) { return; }
	const FSlateRect Said0 = Box(360.f, 170.f, 1200.f, 330.f);
	G.Plate(Said0, GloamStyle::Plate, Brass, 26.f, CutTL | CutBR);
	// Who sits there: the bodies are those of Looks[] in World/GloamCamp.cpp.
	static const TMap<FName, FName> Faces = {
		{ TEXT("LampWoman"), TEXT("T_Talk_Lampwright") }, { TEXT("OldCook"), TEXT("T_Talk_Usher") }, { TEXT("FreedMan"), TEXT("T_Talk_Runner") },
		{ TEXT("GreyCat"), TEXT("T_Talk_CritterCat") }, { TEXT("BellGirl"), TEXT("T_Talk_Chime") }, { TEXT("Pedlar"), TEXT("T_Talk_Priest") },
		{ TEXT("HurtBailiff"), TEXT("T_Talk_Bailiff") }, { TEXT("MapChild"), TEXT("T_Talk_Chime") }, { TEXT("ScrapPair"), TEXT("T_Talk_Diver") } };
	if (const FName* Known = Faces.Find(Came->Id); Known && G.HasPicture(*Known))
	{
		const FSlateRect Face = Box(48.f, 170.f, 288.f, 384.f);
		G.Plate(Face, Night, BrassDim, 14.f, CutTL | CutBR);
		G.Picture(*Known, FString(), Grow(Face, -6.f), Ink);
	}
	G.Fit(FSlateRect(Said0.Left + 44.f, Said0.Top + 26.f, Said0.Right - 44.f, Said0.Top + 76.f), Came->Name.ToString(), 32.f, Amber, EGloamAlign::Left, EGloamFace::Bold);
	G.ParaIn(FSlateRect(Said0.Left + 44.f, Said0.Top + 92.f, Said0.Right - 44.f, Said0.Bottom - 28.f), Came->Says.ToString(), 25.f, Ink);
	for (int32 Index = 0; Index < Came->Answers.Num(); ++Index)
	{
		FText Price;
		const bool bMay = Fire->MayAnswer(Index, &Price);
		G.Button(GuestBase + Index, Box(360.f, 536.f + Index * 112.f, 1200.f, 96.f), Came->Answers[Index].Words.ToString(), bMay, Price.ToString(), GloamCampPageLocal::HoldToAnswer, EGloamAlign::Left);
	}
	G.Prompts({ { EGloamKey::Accept, TEXT("Hold: answer"), 0.f, false }, { EGloamKey::Back, TEXT("Let the guest wait") } });
}

TSharedPtr<FGloamPage> MakeGloamCampPage() { return MakeShared<UGloamCampPage>(); }
