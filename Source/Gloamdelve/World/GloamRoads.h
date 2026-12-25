// The world's side of the chart (Rules/GloamChart.h): what the road under the hero's feet does to a floor that is being built,
// when the chart is opened, and what is handed out at the end of a road. AGloamGameMode calls these with one line each.
#pragma once

#include "GloamTypes.h"

class AGloamGameMode;
class AGloamUsable;
class UGloamHero;
struct FGloamLayout;
struct FRandomStream;

namespace GloamRoads
{
	// ---- While a floor is made, in this order.
	void Settle(UGloamHero& Hero, int32 Floor);                                     // no road was chosen: Still Water
	void Mark(const UGloamHero& Hero, FGloamFloorInfo& Info);                       // sets Info.Road and adds its omens
	EGloamEvent EventFor(const FGloamFloorInfo& Info, const FGloamLayout& Layout, EGloamEvent Rolled);     // traders, benches, the cart
	void Shape(FGloamLayout& Layout, const FGloamFloorInfo& Info);                  // more or fewer chests, one more hidden room
	bool HideRoom(FGloamLayout& Layout);                                            // one more; false: there is no rock left for it
	FText BannerLine(const FGloamFloorInfo& Info, const FText& Else);               // what stands under the name of the floor
	void Arrived(AGloamGameMode& Mode);                                             // the hero stands there: the gift of Still Water, a word about the road

	// ---- Shares. Each asks Info.Road; a floor without a road gets back what it came with.
	float FoeHealth(const FGloamFloorInfo& Info);
	float FoeDamage(const FGloamFloorInfo& Info);
	float FoeCount(const FGloamFloorInfo& Info);
	float Xp(const FGloamFloorInfo& Info);
	float Luck(const UGloamHero* Hero, const FGloamFloorInfo& Info);
	float EliteChance(const FGloamFloorInfo& Info, float Usual);
	bool MayHaveChampions(const FGloamFloorInfo& Info);
	bool WantsBeast(const FGloamFloorInfo& Info);
	float WakeReach(const FGloamFloorInfo& Info, float Usual);

	// ---- During play.
	void FoeFell(UGloamHero& Hero, EGloamFoeKind Kind, const FGloamFloorInfo& Info);
	void BossFell(AGloamGameMode& Mode, UGloamHero& Hero, EGloamFoeKind Boss);      // pays the road and lays out the next ones

	// ---- When the chart opens. True: it is open, and the page goes on from there by itself.
	enum class EWhy : uint8 { Look, Hatch, Bell };
	bool AskAtHatch(AGloamGameMode& Mode);
	bool AskAtBell(AGloamGameMode& Mode);
	void OpenChart(const AGloamGameMode& Mode, EWhy Why);                           // lays roads out first when a choice is due
	EWhy WhyOpen();                                                                 // for the page: why it was opened last
	int32 RoadsOffered(const UObject* WorldContext);                                // three, or four with the light on the dock's mast
	FVector TableAt();                                                              // where to stand at Orla's chart table
	void DressTable(AGloamGameMode& Mode, AGloamUsable& Table);

	// ---- Marrow's stock. The dice of every offer are noted while the stock is rolled, so that one can be kept and made again.
	void NoteOffer(int32 Index, const FRandomStream& Before, const FGloamFloorInfo& Info);
	void FinishOffers(const UGloamHero* Hero, const FGloamFloorInfo& Info, TArray<FGloamTraderOffer>& Offers);      // kept ones, and prices of the Trader's Road
	void OfferBought(UGloamHero& Hero, int32 Index);
	bool MayKeep(const UGloamHero& Hero, int32 Index);
	bool IsKept(const UGloamHero& Hero, int32 Index);
	bool KeepOffer(UGloamHero& Hero, int32 Index);                                  // or lets it go again
}
