// What the game mode does with the dice of one floor: who holds what, what it gives, and the entry in the hero's book.
// Part of AGloamGameMode; the rules are in Rules/GloamFinds.h, Rules/GloamDice.h and Rules/GloamSeen.h.
#include "GloamGameMode.h"

#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamOmens.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Gloamdelve.h"
#include "Rules/GloamStarSigns.h"
#include "GloamUsable.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamArmoury.h"
#include "Rules/GloamBirthright.h"
#include "Rules/GloamHdProps.h"
#include "Rules/GloamSeen.h"
#include "World/GloamArrival.h"
#include "World/GloamForecast.h"
#if __has_include("World/GloamPasts.h")
#include "World/GloamHomeBelow.h"
#include "World/GloamPasts.h"
#include "World/GloamWatches.h"
#endif
#include "Engine/World.h"

namespace GloamGameModeFindsLocal
{
	const FLinearColor ChestAmber(1.f, 0.58f, 0.22f);
	bool bLeavesFilings = false;                            // while an animal gives what it has to a beast friend

	// Receives an item after Open Hand and any arena reward are resolved.
	void GiveRolled(AGloamGameMode& Mode, const FGloamItem& Item, const FVector& At)
	{
		if (Item.Rarity == EGloamRarity::Storied || Item.Rarity == EGloamRarity::Abyssal)
		{
			if (UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode))
			{
				Hero->Change([&Item](FGloamHeroSave& Data) { GloamFinds::Note(Data.Owed, Item.Rarity); return true; });
			}
		}
		GloamWatches::NoteFind(&Mode, Item);                                   // 5-H2: the travel book
		Mode.DropItem(Item, At);
	}

	GloamFinds::FGiver GiverOf(const FGloamFoeSpawn& Spawn)
	{
		GloamFinds::FGiver Out;
		Out.Who = GloamDice::EWho::Foe;
		Out.Which = Spawn.Number;
		Out.Kind = GloamRules::Foe(Spawn.Kind).bBoss ? GloamFinds::EGiver::Boss : Spawn.Traits.Num() > 0 ? GloamFinds::EGiver::Elite : GloamFinds::EGiver::Foe;
		Out.bLeader = Spawn.Pack > 0 && Spawn.bLeader;
		return Out;
	}

	GloamFinds::FGiver BountyGiver()
	{
		GloamFinds::FGiver Out;
		Out.Who = GloamDice::EWho::Bounty;
		Out.Kind = GloamFinds::EGiver::Bounty;
		Out.AtLeast = EGloamRarity::Etched;
		return Out;
	}
}

// Everybody who will stand on this floor is known now, and nothing has been opened yet.
void AGloamGameMode::FillFinds()
{
	using namespace GloamGameModeFindsLocal;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	Holds = GloamFinds::FLoad();
	Holds.Seed = Info.Seed;
	Holds.Floor = FMath::Max(1, Info.Floor);
	Holds.Tide = Info.Tide;
	Holds.Luck = LuckNow(0.f);
	Holds.bLampfail = Info.Event == EGloamEvent::Lampfail;
	Holds.bBossFloor = Info.bBossFloor;
	Holds.MoreItems = GloamOmens::MoreItems(Info);
	Holds.Region = Info.Biome;
	Holds.Boss = Info.bBossFloor ? Info.BossKind : EGloamFoeKind::Count;
	if (Hero)
	{
		Holds.bSalvor = Hero->Sheet().Has(EGloamSetPower::SalvorsLuck);
		Holds.Class = Hero->HeroClass();
		Holds.Eyes = GloamFinds::EyesOf(Hero->Data());
		Holds.Finder = GloamArmoury::FinderOf(Hero->Data());
		Holds.bKnowsFinder = true;
	}

	SlotsOfPast();

	TArray<GloamFinds::FGiver> Givers;
	Givers.Reserve(Waiting.Num() + ShutChests.Num() + 2);
	for (int32 Index = 0; Index < Waiting.Num(); ++Index)
	{
		Waiting[Index].Number = Index + 1;                  // its dice, whoever falls first
		if (!Waiting[Index].bNoRewards) { Givers.Add(GiverOf(Waiting[Index])); }
	}
	if (bBeastWaits)
	{
		BeastSpawn.Number = Waiting.Num() + 1;
		Givers.Add(GiverOf(BeastSpawn));
	}
	for (const FShutChest& One : ShutChests) { Givers.Add(One.Giver); }
	if (Bounty.Kind != EGloamBounty::None) { Givers.Add(BountyGiver()); }
	OneStoried.Fill(Holds, Givers);

	for (const FShutChest& One : ShutChests) { if (AGloamUsable* Chest = One.Thing.Get()) { ShowLid(*Chest, One.Giver); } }
	ShutChests.Empty();
}

// The past of a floor likes to give certain things (5-C2). On its own, because a floor that is kept needs it again.
void AGloamGameMode::SlotsOfPast()
{
	Holds.SlotOf = nullptr;
#if __has_include("World/GloamPasts.h")
	const FName Past = Info.Way.Past;
	if (!Past.IsNone()) { Holds.SlotOf = [Past](FRandomStream& Rng) { return GloamPasts::LootSlot(Past, Rng); }; }
#endif
}

// Its best thing is decided by its dice, and the chest looks like it: from across a room it already tells what lies in it.
void AGloamGameMode::ShowLid(AGloamUsable& Chest, const GloamFinds::FGiver& Giver)
{
	const EGloamRarity Best = GloamFinds::Best(Holds, Giver, OneStoried);
	const FString Grade = GloamHdProps::GradeName(Best);
	GloamShots::Treasure(&Chest, Best);
	Chest.DressChest(Grade);
	UGloamHomeBelow::SawLid(*this, Chest, GloamRarityRank(Best));
	Chest.SetLight(GloamHdProps::ChestLight(Grade, GloamGameModeFindsLocal::ChestAmber), 25.f, 600.f);
}

void AGloamGameMode::NumberFoe(FGloamFoeSpawn& Spawn)
{
	if (Spawn.Number != 0) { return; }                      // one of the queue
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Info.ToIndex(Info.WorldToCell(Spawn.Location)));
	Spawn.Number = Cup.NextBorn();
	if (!Spawn.bNoRewards && Holds.Seed != 0) { OneStoried.Offer(Holds, GloamGameModeFindsLocal::GiverOf(Spawn)); }
}

void AGloamGameMode::Give(const GloamFinds::FGiver& Giver, const FVector& At)
{
	const GloamArrival::FStep Timed("a find is given");
	const GloamWatches::FNight Night(Holds, Giver, Info);                 // 5-F2: better luck in the Dark Watch, only for this one
	GloamFinds::FFound Found = GloamFinds::Open(Holds, Giver, OneStoried);
	if (GloamGameModeFindsLocal::bLeavesFilings) { Found.Filings = 0; }   // after the dice: everything else stays as it was
	if (Giver.Kind == GloamFinds::EGiver::Boss && bBossSeen && !bHatchOpen && !bHeroDown && Boss.IsValid()
		&& GloamStarSigns::EarnedTwins(Info, bTonicTaken, Boss->GetSpawn().Number, Giver.Which))
	{
		// An Open Hand vow can replace a find. Pick the pair from the actual
		// final pieces, then hand them out through the usual drop bookkeeping.
		for (FGloamItem& Item : Found.Items) { Item = GloamVowWorld::Better(this, Item, Holds); }
		const int32 Gifts = GloamStarSigns::TwinStars(Found.Items, Holds.Class, Info.Floor, Info.Seed);
		for (const FGloamItem& Item : Found.Items) { GloamGameModeFindsLocal::GiveRolled(*this, Item, At); }
		const auto& Featured = GloamStarSigns::Sign(GloamStarSigns::Favored(Info.Floor));
		if (UGloamUi* Ui = UGloamUi::Get(this); Ui && Gifts > 0)
		{
			const FText Line = Gifts == 2
				? NSLOCTEXT("GloamStars", "TwinPair", "Twin Stars    Two pieces bear the {0} star.")
				: NSLOCTEXT("GloamStars", "TwinOne", "No tonics used    One piece bears the {0} star.");
			Ui->ToastLater(FText::Format(Line, FText::FromString(Featured.Name)), FLinearColor(.44f, .82f, 1.f));
		}
#if !UE_BUILD_SHIPPING
		UE_LOG(LogGloam, Display, TEXT("TWINSTARS floor %d seed %d sign %s pieces %d of %d"), Info.Floor, Info.Seed, Featured.Name, Gifts, Found.Items.Num());
#endif
	}
	else
	{
		for (const FGloamItem& Item : Found.Items) { GiveItem(Item, At); }
	}
	for (const FGloamLens& Lens : Found.Lenses) { LayLens(Lens, At); }
	if (Found.Filings > 0) { DropLoose(EGloamPickup::Filings, Found.Filings, At); }
	if (Found.Motes > 0) { DropLoose(EGloamPickup::Mote, Found.Motes, At); }
}

// Not DropItem: what the hero throws out of the satchel has not been found again.
void AGloamGameMode::GiveItem(const FGloamItem& Found, const FVector& At)
{
	GloamGameModeFindsLocal::GiveRolled(*this, GloamVowWorld::Better(this, Found, Holds), At);
}

void AGloamGameMode::GiveOfFoe(const AGloamFoe& Foe, const FVector& At)
{
	const GloamFinds::FGiver Giver = GloamGameModeFindsLocal::GiverOf(Foe.GetSpawn());
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Giver.Who, Giver.Which);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	{
		const TGuardValue<bool> Leaves(GloamGameModeFindsLocal::bLeavesFilings, Hero && !GloamBirthright::TakesFilings(Hero->Data(), Foe.GetKind()));
		Give(Giver, At);
	}
	// Bad luck ends. Asked after its own things: when a Storied one lies among them nothing is owed any more.
	if (!Hero) { return; }
	if (Giver.Kind == GloamFinds::EGiver::Elite && GloamFinds::OwesStoried(Hero->Data().Owed)) { GiveItem(GloamFinds::Pay(Holds, EGloamRarity::Storied), At); }
	if (Giver.Kind == GloamFinds::EGiver::Boss && GloamFinds::OwesRed(Hero->Data().Owed, Info.Floor)) { GiveItem(GloamFinds::Pay(Holds, EGloamRarity::Abyssal), At); }
}

void AGloamGameMode::GiveOfBounty(const FVector& At)
{
	const GloamFinds::FGiver Giver = GloamGameModeFindsLocal::BountyGiver();
	const GloamDice::FTurn Turn(Cup, LootRng, EventRng, Giver.Who, Giver.Which);
	Give(Giver, At);
}

void AGloamGameMode::LayLens(const FGloamLens& Lens, const FVector& At)
{
	if (!Lens.IsValid()) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector From(At.X, At.Y, FMath::Clamp(At.Z, 30.0, 120.0));
	if (AGloamPickup* Drop = GetWorld()->SpawnActor<AGloamPickup>(AGloamPickup::StaticClass(), From, FRotator::ZeroRotator, Params)) { Drop->HoldLens(Lens, Scatter(At, 60.f, 150.f)); }
}

// The hero stands on this floor from now on, so the book has it: the next one will be another.
void AGloamGameMode::NoteFloor()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || Info.IsMooring()) { return; }
	GloamSeen::FFacts Facts;
	GloamForecast::ReadMade(Info, Layout, FloorAsk, Bounty.Kind, Facts);
	// What really stands in the middles, the new pieces too.
	Facts.RemoveAll([](const GloamSeen::FFact& One) { return One.List == GloamForecast::Room; });
	for (const FName& Middle : GloamRecipes::MiddlesOf(Recipes)) { Facts.Emplace(GloamForecast::Room, Middle); }
#if __has_include("World/GloamPasts.h")
	// A floor that is made again after a fall has other rooms and another number, but keeps its past and the state of its region.
	Facts.RemoveAll([](const GloamSeen::FFact& One) { return One.List == TEXT("Past") || One.List.ToString().StartsWith(TEXT("Condition.")); });
	if (!Info.Way.Past.IsNone()) { Facts.Emplace(FName(TEXT("Past")), Info.Way.Past); }
	if (!Info.Way.Condition.IsNone()) { Facts.Emplace(FName(*(TEXT("Condition.") + GloamForecast::BiomeRow(Info.Biome).ToString())), Info.Way.Condition); }
#endif
	Hero->Change([&Facts](FGloamHeroSave& Data) { GloamSeen::Note(Data.Seen, Facts); return true; });
}
