// The kitchen (6-B6): what goes into the bag below, twenty dishes, eight brews, and how a hero finds out what makes what.
//
// A recipe is two things together. The first belongs to the dish and is in its name or nearly; the second is dealt from the hero's
// number, so every hero knows other recipes. A failed try is still a small meal, and it says when one of the two was right.
// A dish changes how something works, not how big it is. Hero/GloamTradeHands does what they say.
#pragma once

#include "CoreMinimal.h"
#include "GloamTradesSave.h"
#include "Rules/GloamBiomeMask.h"

namespace GloamKitchen
{
	enum class ESort : uint8 { Herb, Fish, Beast };
	struct FFood
	{
		FName Id;                                       // saved. Never rename
		FText Name;
		ESort Sort = ESort::Herb;
		FGloamBiomeMask Regions = 0;                             // where it is found, one bit for each EGloamBiome; all bits: everywhere
		FLinearColor Colour = FLinearColor::White;
	};
	const TArray<FFood>& Foods();                       // twenty-four
	const FFood* FindFood(FName Id);
	// What a bed, a trap or a nest of this region gives: Count things of this sort. Two different ones when there are two.
	TArray<FName> Found(ESort Sort, int32 Biome, int32 Seed, int32 Count);

	struct FMeal
	{
		FName Id;                                       // saved. Never rename
		FText Name;
		FText Does;                                     // one line, with its numbers
		FName First;                                    // the food that belongs to it
		bool bBrew = false;
		int32 Uses = 0;                                 // it works so many times, then it is over; 0: as long as it lasts
	};
	const TArray<FMeal>& Meals();                       // twenty dishes, then eight brews
	const FMeal* FindMeal(FName Id);
	const TArray<FMeal>& Plain();                       // three for an empty bag: always there, cost nothing
	FName SecondOf(int32 HeroSeed, FName Meal);         // the other half of this hero's recipe
	FName MealOf(int32 HeroSeed, FName A, FName B);     // None: this makes nothing
	bool IsHalf(int32 HeroSeed, FName A, FName B);      // nothing, but one of the two is the heart of something

	// ---- The bag and the pot.
	int32 Have(const FGloamTradesSave& Save, FName Food);
	int32 HaveAny(const FGloamTradesSave& Save, ESort Sort);
	void Put(FGloamTradesSave& Save, FName Food, int32 Count);          // below zero: takes
	bool TakeAny(FGloamTradesSave& Save, ESort Sort, int32 Count);      // the ones he has most of; all or none
	bool Knows(const FGloamTradesSave& Save, FName Meal);
	bool Tried(const FGloamTradesSave& Save, FName A, FName B);         // and it gave nothing
	bool CanCook(const FGloamTradesSave& Save, int32 HeroSeed, FName Meal);

	enum class ETry : uint8 { NotThere, Nothing, Half, Dish, Brew };
	// Takes one of each. OutMeal: what came of it; for Nothing and Half the plain broth, which he eats all the same.
	ETry Try(FGloamTradesSave& Save, int32 HeroSeed, FName A, FName B, FName& OutMeal);
	FName Teach(FGloamTradesSave& Save, int32 Seed);    // one he does not know yet, None when he knows all
	void KnowFromBirth(FGloamTradesSave& Save, int32 HeroSeed, int32 Count);    // for the ship's cook (6-A1): five

	// ---- Eaten and drunk.
	bool IsEaten(const FGloamTradesSave& Save, FName Meal);             // and there is something left of it
	bool Spend(FGloamTradesSave& Save, FName Meal);                     // one use of a dish that has a number. False: it is over
	FName NextFlask(const FGloamTradesSave& Save, int32 Tonics);        // None: a tonic follows
	bool FillFlask(FGloamTradesSave& Save, FName Brew);                 // a place of the belt holds it from now on
	FName DrinkFlask(FGloamTradesSave& Save);
	void Homecoming(FGloamTradesSave& Save);                            // the harbour: the dish is over
}
