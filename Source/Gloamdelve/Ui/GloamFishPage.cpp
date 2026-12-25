// The leaf about fish in the travel book (5-G6, 5-H2): all thirty kinds in the order of the table, the unknown ones pale and with no
// more than where they live, so that the leaf also says where to look. A on a kind that lies in the bucket lays one out as bait.
#include "Ui/GloamTravelBookPage.h"

#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "Rules/GloamFish.h"
#include "World/GloamFishing.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamFishPage"

namespace GloamFishPageLocal
{
	void Fill(const FGloamHeroSave& Hero, TArray<GloamTravelBook::FRow>& Out)
	{
		const FGloamBelowSave& Save = Hero.Below;
		// The kind that only the pool of the floor he is on has, for whoever has met it already.
		const FName Own = GloamFish::OwnOf(Hero.HeroSeed, Hero.CurrentFloor);
		for (const GloamFish::FKind& Kind : GloamFish::Kinds())
		{
			const int32 Caught = Save.FishCaught.FindRef(Kind.Id);
			const int32 Held = Save.FishHeld.FindRef(Kind.Id);
			const FString Place = GloamFish::PlaceWords(Kind).ToString();
			const FString Time = GloamFish::TimeWords(Kind).ToString();
			GloamTravelBook::FRow& Row = Out.AddDefaulted_GetRef();
			Row.bKnown = Caught > 0;
			Row.Title = Row.bKnown ? Kind.Name.ToString() : LOCTEXT("Unknown", "Not caught yet").ToString();
			Row.Under = Place;
			Row.Right = Row.bKnown ? FText::Format(LOCTEXT("Count", "{0} caught"), Caught).ToString() : FString();
			Row.Colour = Kind.Colour;
			if (Row.bKnown)
			{
				Row.Facts.Emplace(LOCTEXT("FactCaught", "Caught").ToString(), FString::FromInt(Caught));
				Row.Facts.Emplace(LOCTEXT("FactBest", "The heaviest").ToString(), GloamFish::WeightWords(Save.FishBest.FindRef(Kind.Id)).ToString());
				Row.Facts.Emplace(LOCTEXT("FactHeld", "In the bucket").ToString(), FString::FromInt(Held));
			}
			Row.Facts.Emplace(LOCTEXT("FactPlace", "Where").ToString(), Place);
			Row.Facts.Emplace(LOCTEXT("FactTime", "When").ToString(), Time.IsEmpty() ? LOCTEXT("Always", "At any hour").ToString() : Time);
			if (Row.bKnown)
			{
				Row.Words = Kind.Words.ToString();
				if (Kind.Id == Own) { Row.Words += TEXT(" ") + LOCTEXT("Own", "If this floor has a pool, it lives there, and in no other on this road.").ToString(); }
			}
			else { Row.Words = LOCTEXT("Look", "A still pool lies on some floors with water. The sea at the dock bites after every floor. Look for the place where something stirs.").ToString(); }
		}
	}

	const UObject* WorldOf(const UGloamUi* Screens) { return Screens && Screens->GetLocalPlayer() ? Screens->GetLocalPlayer()->GetWorld() : nullptr; }

	FString Offer(UGloamUi* Screens, int32 Row)
	{
		const UObject* World = WorldOf(Screens);
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero || !GloamFish::Kinds().IsValidIndex(Row)) { return FString(); }
		const FName Kind = GloamFish::Kinds()[Row].Id;
		if (Hero->Data().Below.FishHeld.FindRef(Kind) <= 0 || !GloamFishing::WhyNoBait(World, Kind).IsEmpty()) { return FString(); }
		return LOCTEXT("Lay", "Lay one out as bait").ToString();
	}

	bool Do(UGloamUi* Screens, int32 Row)
	{
		const UObject* World = WorldOf(Screens);
		if (!World || !GloamFish::Kinds().IsValidIndex(Row)) { return false; }
		const FName Kind = GloamFish::Kinds()[Row].Id;
		const FText Why = GloamFishing::WhyNoBait(World, Kind);
		if (!Why.IsEmpty())
		{
			Screens->Toast(Why);
			return false;
		}
		// Back on the floor first: he wants to see who comes.
		Screens->CloseScreen();
		GloamFishing::LayBait(World, Kind);
		return false;
	}
}

void GloamFishing::HandInLeaf()
{
	GloamTravelBook::FLeaf Leaf;
	Leaf.Id = TEXT("Fish");
	Leaf.Name = LOCTEXT("Leaf", "Fish");
	Leaf.Empty = LOCTEXT("Empty", "Nothing has bitten yet. Look for a still pool below, or fish from the end of the dock.").ToString();
	Leaf.Fill = &GloamFishPageLocal::Fill;
	Leaf.Offer = &GloamFishPageLocal::Offer;
	Leaf.Do = &GloamFishPageLocal::Do;
	GloamTravelBook::HandIn(Leaf);
}

#undef LOCTEXT_NAMESPACE
