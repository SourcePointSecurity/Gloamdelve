#include "World/GloamRoads.h"
#include "Rules/GloamAtlas.h"

#include "World/GloamForecast.h"
#include "World/GloamRoadPick.h"

#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "HAL/IConsoleManager.h"
#include "Math/RandomStream.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamHarbour.h"
#include "World/GloamLayout.h"
#include "World/GloamOmens.h"
#include "World/GloamUsable.h"

#define LOCTEXT_NAMESPACE "GloamRoads"

namespace GloamRoadsLocal
{
	const FLinearColor RoadAmber(1.f, 0.58f, 0.22f);
	const FVector TableSpot(1610.0, 1190.0, 0.0);       // at the foot of the table, a step away from Orla herself
	constexpr float TableReach = 190.f;
	constexpr int32 HiddenSide = 3;                     // cells

	GloamRoads::EWhy Why = GloamRoads::EWhy::Look;

	// What the last stock was rolled from, one for each offer. One game mode rolls at a time.
	TArray<GloamChart::FKept> OfferDice;

	// The lent hero of the daily floor walks a road that was chosen for them: no page, no rewards.
	bool IsLent(const UObject* WorldContext)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
		return Game && Game->IsLent();
	}

	int32 RoadDice(const FGloamFloorInfo& Info, uint32 Salt) { return static_cast<int32>(HashCombine(GetTypeHash(Info.Seed), Salt)); }

	int32 FarFrom(const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X - B.X), FMath::Abs(A.Y - B.Y)); }

	bool TouchesDoorway(const FGloamLayout& Layout, const FIntPoint& C)
	{
		for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			if (Layout.At(C + Way) == EGloamCell::Passage) { return true; }
		}
		return false;
	}

	// The same manners as GloamLayouts: against a tall wall if there is one, away from doorways, one to a room.
	void AddChest(FGloamLayout& Layout, FRandomStream& Rng)
	{
		TArray<int32> Order;
		for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room)
		{
			if (Room != Layout.StartRoom && Room != Layout.ExitRoom && !Layout.Rooms[Room].bHub) { Order.Add(Room); }
		}
		for (int32 Index = Order.Num() - 1; Index > 0; --Index) { Order.Swap(Index, Rng.RandHelper(Index + 1)); }
		TArray<FIntPoint> Doors;
		for (const FGloamNook& Nook : Layout.Secrets) { Doors.Add(Nook.Door); }
		if (Layout.Vault.IsValid()) { Doors.Add(Layout.Vault.Door); }
		for (int32 Care = 0; Care < 3; ++Care)
		{
			for (const int32 Room : Order)
			{
				TArray<FIntPoint> Good;
				bool bHasOne = false;
				for (const FIntPoint& C : Layout.Rooms[Room].Cells)
				{
					bHasOne |= Layout.ChestCells.Contains(C);
					if (!Layout.IsOpen(C) || Layout.LampCells.Contains(C) || Doors.Contains(C) || C == Layout.ShrineCell || C == Layout.EventCell || Layout.Levels.IsMouth(C, 1)) { continue; }
					// Hazards were set out before this chest, so it keeps away from them and not the other way round.
					bool bBad = false;
					for (const FIntPoint& Hazard : Layout.HazardCells) { bBad |= FarFrom(C, Hazard) < 2; }
					const bool bWall = Layout.At(C + FIntPoint(1, 0)) == EGloamCell::Void || Layout.At(C + FIntPoint(0, 1)) == EGloamCell::Void;
					if (bBad || (Care == 0 && !bWall) || (Care < 2 && TouchesDoorway(Layout, C))) { continue; }
					Good.Add(C);
				}
				if (!bHasOne && Good.Num() > 0) { Layout.ChestCells.Add(Good[Rng.RandHelper(Good.Num())]); return; }
			}
		}
	}

	// Every floor has a place set aside for the Sunken Vault, shut in rock. Where the vault does not come, a small room is made of it.
	bool AddHiddenRoom(FGloamLayout& Layout)
	{
		if (!Layout.Vault.IsValid()) { return false; }
		FGloamNook Nook = Layout.Vault;
		const FIntPoint Way = Nook.Throat - Nook.Door;
		const FIntPoint Across(Way.Y, Way.X);
		TArray<FIntPoint> Cells;
		for (const FIntPoint& C : Nook.Cells)
		{
			const FIntPoint Off = C - Nook.Throat;
			const int32 Along = Off.X * Way.X + Off.Y * Way.Y;
			const int32 Aside = Off.X * Across.X + Off.Y * Across.Y;
			if (Along >= 1 && Along <= HiddenSide && FMath::Abs(Aside) <= 1) { Cells.Add(C); }
		}
		const FIntPoint Middle = Nook.Throat + Way * 2;
		if (!Cells.Contains(Nook.Throat + Way) || !Cells.Contains(Middle)) { return false; }
		Nook.Cells = MoveTemp(Cells);
		Nook.Centre = Middle;
		Layout.Secrets.Add(MoveTemp(Nook));
		Layout.Vault = FGloamNook();
		return true;
	}

	// One step further on the page about this kind. A page never goes back, whatever its counts say.
	bool GivePage(const UObject* World, EGloamFoeKind Kind)
	{
		UGloamHarbour* Harbour = Kind < EGloamFoeKind::Count ? UGloamHarbour::Get(World) : nullptr;
		if (!Harbour) { return false; }
		const FName Id = GloamFieldBook::IdOf(Kind);
		if (Id.IsNone()) { return false; }
		return Harbour->Change([Id](FGloamHarbourSave& Data)
		{
			FGloamFieldPage& Page = Data.Pages.FindOrAdd(Id);
			if (Page.Step >= GloamFieldBook::Full) { return false; }
			++Page.Step;
			return true;
		});
	}

	EGloamRoad RoadNamed(const FString& Word)
	{
		for (int32 Index = 1; Index < GloamCount<EGloamRoad>(); ++Index)
		{
			const EGloamRoad One = static_cast<EGloamRoad>(Index);
			if (StaticEnum<EGloamRoad>()->GetNameStringByValue(Index).Equals(Word, ESearchCase::IgnoreCase)) { return One; }
		}
		return EGloamRoad::None;
	}

	FString RoadWord(EGloamRoad Road) { return StaticEnum<EGloamRoad>()->GetNameStringByValue(static_cast<int64>(Road)); }
}

// ---------------------------------------------------------------- While a floor is made

void GloamRoads::Settle(UGloamHero& Hero, int32 Floor)
{
	Hero.Change([Floor](FGloamHeroSave& Data) { return GloamChart::Settle(Data, Floor); });
}

void GloamRoads::Mark(const UGloamHero& Hero, FGloamFloorInfo& Info)
{
	Info.Road = GloamChart::RoadAt(Hero.Data(), Info.Floor);
	const int32 Wanted = GloamChart::OmensOn(Hero.Data(), Info.Road, Info.Floor);
	if (Wanted <= 0) { return; }
	GloamForecast::AddRoadOmens(Info.Seed, Wanted, Info.Omens);        // where a forecast looks as well
}

EGloamEvent GloamRoads::EventFor(const FGloamFloorInfo& Info, const FGloamLayout& Layout, EGloamEvent Rolled)
{
	const GloamChart::FRules& Rules = GloamChart::Of(Info.Road);
	if (Info.bBossFloor || Layout.EventCell.X < 0) { return Rolled; }
	const int32 Step = GloamChart::StepOf(Info.Floor);
	if (Rules.bCart && Step == 3) { return EGloamEvent::Smuggler; }
	if (Rules.bTrader && (Step == 2 || Step == 4))
	{
		if (Rolled == EGloamEvent::TraderBarge || Rolled == EGloamEvent::TinkersBench) { return Rolled; }
		// One of each in a stretch: the dice only say which comes first.
		FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(GloamChart::StretchOf(Info.Floor)), 0x54726164u)));
		return (Rng.FRand() < 0.5f) == (Step == 2) ? EGloamEvent::TraderBarge : EGloamEvent::TinkersBench;
	}
	return Rolled;
}

void GloamRoads::Shape(FGloamLayout& Layout, const FGloamFloorInfo& Info)
{
	using namespace GloamRoadsLocal;
	const GloamChart::FRules& Rules = GloamChart::Of(Info.Road);
	if (Info.bBossFloor || Info.IsMooring()) { return; }
	FRandomStream Rng(RoadDice(Info, 0x53686170u));
	if (Rules.MoreSecrets > 0 && Info.Event != EGloamEvent::SunkenVault && !AddHiddenRoom(Layout))
	{
		UE_LOG(LogGloam, Log, TEXT("Floor %d has no rock left for another hidden room"), Info.Floor);
	}
	for (int32 More = Rules.MoreChests; More > 0; --More) { AddChest(Layout, Rng); }
	for (int32 Less = Rules.MoreChests; Less < 0 && Layout.ChestCells.Num() > 0; ++Less) { Layout.ChestCells.RemoveAt(Rng.RandHelper(Layout.ChestCells.Num())); }
}

bool GloamRoads::HideRoom(FGloamLayout& Layout) { return GloamRoadsLocal::AddHiddenRoom(Layout); }

FText GloamRoads::BannerLine(const FGloamFloorInfo& Info, const FText& Else)
{
	if (Info.Road == EGloamRoad::None || Info.IsMooring()) { return Else; }
	if (Info.Event == EGloamEvent::Lampfail) { return FText::Format(LOCTEXT("RoadLampfail", "{0}. {1}"), GloamChart::Name(Info.Road), Else); }      // that has to be said
	FText Under = GloamChart::Name(Info.Road);
	if (Info.Omens.Num() > 0)
	{
		TArray<FText> Names;
		for (const EGloamOmen One : Info.Omens) { Names.Add(GloamRules::OmenName(One)); }
		Under = FText::Format(LOCTEXT("RoadOmens", "{0}: {1}"), Under, FText::Join(LOCTEXT("OmenComma", ", "), Names));
	}
	return Info.Tide > 0 ? FText::Format(LOCTEXT("RoadTide", "{0}. Tide {1}"), Under, Info.Tide) : Under;
}

void GloamRoads::Arrived(AGloamGameMode& Mode)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	UGloamUi* Ui = UGloamUi::Get(&Mode);
	if (!Hero || GloamRoadsLocal::IsLent(&Mode)) { return; }
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (Info.IsMooring())
	{
		if (Ui && GloamChart::PrizeWaits(Hero->Data())) { Ui->Toast(LOCTEXT("PrizeHome", "Orla has something of yours on the chart table"), GloamRoadsLocal::RoadAmber); }
		else if (Ui && GloamChart::NeedsChoice(Hero->Data())) { Ui->Toast(LOCTEXT("ChoiceHome", "Choose a road on the chart first"), GloamRoadsLocal::RoadAmber); }
		return;
	}

	bool bGauge = false;
	if (GloamChart::GiftDue(Hero->Data(), Info.Floor, bGauge))
	{
		Hero->Change([](FGloamHeroSave& Data) { return GloamChart::GiftGiven(Data); });
		if (AGloamWizard* Wizard = AGloamWizard::Find(&Mode))
		{
			Wizard->TakeRoadGift(bGauge);
			if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Ring(Wizard->GetActorLocation() * FVector(1.0, 1.0, 0.0), 260.f, 0.8f, EGloamElement::Brine); Fx->CueUi(EGloamCue::Tonic); }
		}
		if (Ui) { Ui->Toast(bGauge ? LOCTEXT("StillGift", "The quiet of Still Water: a full gauge and one tonic more") : LOCTEXT("StillGiftHalf", "The quiet of Still Water: one tonic more"), GloamChart::Colour(EGloamRoad::Still)); }
	}
	UE_LOG(LogGloam, Log, TEXT("Floor %d lies on the road %s, stretch %d"), Info.Floor, *GloamRoadsLocal::RoadWord(Info.Road), GloamChart::StretchOf(Info.Floor));
}

// Lives here because only a road gives more than the hero can carry.
void AGloamWizard::TakeRoadGift(bool bFullGauge)
{
	Tonics = FMath::Max(Tonics, UGloamHarbour::MostTonics(this)) + 1;
	if (bFullGauge) { GainMana(GetMaxMana()); }
}

// ---------------------------------------------------------------- Shares

float GloamRoads::FoeHealth(const FGloamFloorInfo& Info)
{
	const GloamChart::FRules& Rules = GloamChart::Of(Info.Road);
	return Rules.Deeper > 0 ? Rules.FoeHealth * GloamRules::FoeHealthScale(Info.Floor + Rules.Deeper) / GloamRules::FoeHealthScale(Info.Floor) : Rules.FoeHealth;
}

float GloamRoads::FoeDamage(const FGloamFloorInfo& Info)
{
	const GloamChart::FRules& Rules = GloamChart::Of(Info.Road);
	return Rules.Deeper > 0 ? Rules.FoeDamage * GloamRules::FoeDamageScale(Info.Floor + Rules.Deeper) / GloamRules::FoeDamageScale(Info.Floor) : Rules.FoeDamage;
}

float GloamRoads::FoeCount(const FGloamFloorInfo& Info) { return GloamChart::Of(Info.Road).FoeCount; }

float GloamRoads::Xp(const FGloamFloorInfo& Info)
{
	const GloamChart::FRules& Rules = GloamChart::Of(Info.Road);
	return Rules.Deeper > 0 ? Rules.Xp * GloamRules::FoeXpScale(Info.Floor + Rules.Deeper) / GloamRules::FoeXpScale(Info.Floor) : Rules.Xp;
}

float GloamRoads::Luck(const UGloamHero* Hero, const FGloamFloorInfo& Info)
{
	return Hero ? GloamChart::LuckOf(Hero->Data(), Info.Road) : GloamChart::Of(Info.Road).Luck;
}

float GloamRoads::EliteChance(const FGloamFloorInfo& Info, float Usual)
{
	const GloamChart::FRules& Rules = GloamChart::Of(Info.Road);
	return Rules.EliteChance > 0.f ? FMath::Max(Usual, Rules.EliteChance) : Usual * Rules.Elites;
}

bool GloamRoads::MayHaveChampions(const FGloamFloorInfo& Info) { return !GloamChart::Of(Info.Road).bNoChampions; }
bool GloamRoads::WantsBeast(const FGloamFloorInfo& Info) { return GloamChart::Of(Info.Road).bBeast; }

float GloamRoads::WakeReach(const FGloamFloorInfo& Info, float Usual)
{
	const float Mine = GloamChart::Of(Info.Road).WakeReach;
	return Mine > 0.f ? FMath::Min(Mine, Usual) : Usual;
}

// ---------------------------------------------------------------- During play

void GloamRoads::FoeFell(UGloamHero& Hero, EGloamFoeKind Kind, const FGloamFloorInfo& Info)
{
	if (Info.Road != EGloamRoad::Hunting) { return; }   // the only road that asks
	// Happens a few times in a stretch, so the sheet is not built again for every foe.
	Hero.Change([Kind](FGloamHeroSave& Data) { return GloamChart::NoteFoe(Data, Kind); });
}

void GloamRoads::BossFell(AGloamGameMode& Mode, UGloamHero& Hero, EGloamFoeKind Boss)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (Info.IsMooring() || !Info.bBossFloor || GloamRoadsLocal::IsLent(&Mode)) { return; }
	const int32 HowMany = RoadsOffered(&Mode);
	GloamChart::FReward Reward;
	Hero.Change([&Reward, &Info, Boss, HowMany](FGloamHeroSave& Data)
	{
		Reward = GloamChart::BossFelled(Data, Info.Floor, Boss, HowMany);
		return true;
	});
	const bool bPage = Reward.bGiven && GloamRoadsLocal::GivePage(&Mode, Reward.Page);
	// That the stretch is done is told by GloamTell::FloorDone, when the hero leaves. It asks EndedRoad.

	UGloamUi* Ui = UGloamUi::Get(&Mode);
	if (!Ui) { return; }
	if (Reward.AtlasStock > 0)
	{
		Ui->Toast(FText::Format(LOCTEXT("SealSupplies", "Atlas  {0}/{1}    +{2} part from each sealed region"),
			Reward.AtlasSeals, GloamCount<EGloamBiome>(), Reward.AtlasStock), GloamRoadsLocal::RoadAmber);
	}
	else if (Reward.AtlasSeals > 0)
	{
		Ui->Toast(FText::Format(LOCTEXT("SealNew", "{0} sealed    Atlas  {1}/{2}"),
			GloamRules::BiomeName(Info.Biome), Reward.AtlasSeals, GloamCount<EGloamBiome>()), GloamRoadsLocal::RoadAmber);
	}
	if (Reward.Road == EGloamRoad::None) { return; }
	const FLinearColor Tone = GloamChart::Colour(Reward.Road);
	if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->CueUi(Reward.bGiven ? EGloamCue::ContractDone : EGloamCue::Denied); }
	Ui->Toast(FText::Format(Reward.bGiven ? LOCTEXT("RoadEnds", "{0} ends here") : LOCTEXT("RoadEndsBare", "{0} ends here. The crossing has cost what waited"), GloamChart::Name(Reward.Road)), Tone);
	if (Reward.bPrize) { Ui->Toast(LOCTEXT("PrizeWord", "One of three things is yours: the chart shows them"), Tone); }
	if (Reward.bToken) { Ui->Toast(LOCTEXT("TokenWord", "One token more of the boss"), Tone); }
	if (Reward.bTonic) { Ui->Toast(LOCTEXT("StillWord", "The next stretch will begin well rested"), Tone); }
	if (Reward.LensQuality > 0) { Ui->Toast(FText::Format(LOCTEXT("LensWord", "A lens of quality {0}"), Reward.LensQuality), Tone); }
	if (bPage) { Ui->Toast(FText::Format(LOCTEXT("PageWord", "A page about the {0} for the field book"), GloamRules::Foe(Reward.Page).Name), Tone); }
	if (Reward.Keeps > 0) { Ui->Toast(FText::Format(LOCTEXT("KeepWord", "Marrow will put {0} {0}|plural(one=offer,other=offers) aside for you"), Reward.Keeps), Tone); }
}

// ---------------------------------------------------------------- When the chart opens

int32 GloamRoads::RoadsOffered(const UObject* WorldContext)
{
	const UGloamHarbour* Harbour = UGloamHarbour::Get(WorldContext);
	return Harbour ? GloamHarbour::RoadsOffered(Harbour->Data()) : 3;
}

GloamRoads::EWhy GloamRoads::WhyOpen() { return GloamRoadsLocal::Why; }

void GloamRoads::OpenChart(const AGloamGameMode& Mode, EWhy Why)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	UGloamUi* Ui = UGloamUi::Get(&Mode);
	if (!Hero || !Ui) { return; }
	const int32 Stretch = GloamChart::StretchToChoose(Hero->Data());
	const int32 HowMany = RoadsOffered(&Mode);
	if (Stretch > 0 && !GloamChart::IsOpen(Hero->Data())) { Hero->Change([Stretch, HowMany](FGloamHeroSave& Data) { GloamChart::Roll(Data, Stretch, HowMany); return true; }); }
	// Which floors lie on the roads. At a crossing the others are looked at again: the hero has met more since.
	Hero->Change([Why](FGloamHeroSave& Data) { return GloamRoadPick::Prepare(Data, Why == EWhy::Hatch); });
	GloamRoadsLocal::Why = Why;
	Ui->OpenScreen(EGloamScreen::Chart);
}

bool GloamRoads::AskAtHatch(AGloamGameMode& Mode)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (!Hero || !UGloamUi::Get(&Mode) || Info.IsMooring() || !Mode.IsFloorReady() || GloamRoadsLocal::IsLent(&Mode)) { return false; }
	if (Info.bBossFloor)
	{
		// A boss that vanished without falling leaves no roads behind. They are laid out here, without a reward.
		const int32 Next = GloamChart::StretchOf(Info.Floor) + 1;
		const int32 HowMany = RoadsOffered(&Mode);
		if (Hero->Data().Chart.Stretch != Next) { Hero->Change([Next, HowMany](FGloamHeroSave& Data) { GloamChart::Roll(Data, Next, HowMany); return true; }); }
		if (!GloamChart::NeedsChoice(Hero->Data()) && !GloamChart::PrizeWaits(Hero->Data())) { return false; }
	}
	else if (!GloamChart::MayCross(Hero->Data(), Info.Floor)) { return false; }
	OpenChart(Mode, EWhy::Hatch);
	return true;
}

bool GloamRoads::AskAtBell(AGloamGameMode& Mode)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Hero || !UGloamUi::Get(&Mode) || GloamRoadsLocal::IsLent(&Mode) || (!GloamChart::NeedsChoice(Hero->Data()) && !GloamChart::PrizeWaits(Hero->Data()))) { return false; }
	OpenChart(Mode, EWhy::Bell);
	return true;
}

FVector GloamRoads::TableAt() { return GloamRoadsLocal::TableSpot; }

void GloamRoads::DressTable(AGloamGameMode& Mode, AGloamUsable& Table)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	const bool bDue = Hero && (GloamChart::NeedsChoice(Hero->Data()) || GloamChart::PrizeWaits(Hero->Data()));
	Table.SetVerb(bDue ? LOCTEXT("VerbChoose", "Choose a road on the chart") : LOCTEXT("VerbChart", "Look at the chart"));
	Table.SetReach(GloamRoadsLocal::TableReach);
	if (bDue) { Table.SetLight(GloamRoadsLocal::RoadAmber, 22.f, 600.f); }
	Table.OnUsed.BindWeakLambda(&Mode, [&Mode](AGloamUsable* Thing, AGloamWizard* Wizard)
	{
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->CueUi(EGloamCue::PageRustle); }
		OpenChart(Mode, EWhy::Look);
	});
}

// ---------------------------------------------------------------- Marrow's stock

void GloamRoads::NoteOffer(int32 Index, const FRandomStream& Before, const FGloamFloorInfo& Info)
{
	using namespace GloamRoadsLocal;
	if (Index == 0) { OfferDice.Reset(); }
	GloamChart::FKept& One = OfferDice.AddDefaulted_GetRef();
	One.Dice = Before.GetCurrentSeed();
	One.Floor = FMath::Max(1, Info.Floor);
	One.Tide = Info.Tide;
	One.bFirst = Index == 0;
}

void GloamRoads::FinishOffers(const UGloamHero* Hero, const FGloamFloorInfo& Info, TArray<FGloamTraderOffer>& Offers)
{
	using namespace GloamRoadsLocal;
	if (!Hero) { return; }
	const TArray<GloamChart::FKept> Kept = Info.IsMooring() ? GloamChart::Kept(Hero->Data()) : TArray<GloamChart::FKept>();
	for (int32 Index = 0; Index < Kept.Num(); ++Index)
	{
		// They take the last places, so that the good piece at the front stays.
		const int32 At = Offers.Num() - 1 - Index;
		const FGloamItem Item = GloamChart::OfferItem(Kept[Index], Hero->HeroClass());
		if (!Offers.IsValidIndex(At) || !OfferDice.IsValidIndex(At) || !Item.IsValid()) { continue; }
		Offers[At].Item = Item;
		Offers[At].Price = FMath::Max(1, GloamRules::BuyPrice(Item));           // the errands take off theirs when it is bought
		Offers[At].bSold = false;
		OfferDice[At] = Kept[Index];
	}
	for (FGloamTraderOffer& One : Offers) { One.Price = GloamChart::Priced(Hero->Data(), One.Price); }
}

void GloamRoads::OfferBought(UGloamHero& Hero, int32 Index)
{
	if (!GloamRoadsLocal::OfferDice.IsValidIndex(Index)) { return; }
	const int32 Dice = GloamRoadsLocal::OfferDice[Index].Dice;
	Hero.Change([Dice](FGloamHeroSave& Data) { return GloamChart::Unkeep(Data, Dice); });
}

bool GloamRoads::IsKept(const UGloamHero& Hero, int32 Index)
{
	if (!GloamRoadsLocal::OfferDice.IsValidIndex(Index)) { return false; }
	const int32 Dice = GloamRoadsLocal::OfferDice[Index].Dice;
	return GloamChart::Kept(Hero.Data()).ContainsByPredicate([Dice](const GloamChart::FKept& One) { return One.Dice == Dice; });
}

bool GloamRoads::MayKeep(const UGloamHero& Hero, int32 Index)
{
	return GloamRoadsLocal::OfferDice.IsValidIndex(Index) && !IsKept(Hero, Index) && GloamChart::KeepsLeft(Hero.Data()) > 0;
}

bool GloamRoads::KeepOffer(UGloamHero& Hero, int32 Index)
{
	if (!GloamRoadsLocal::OfferDice.IsValidIndex(Index)) { return false; }
	const GloamChart::FKept Offer = GloamRoadsLocal::OfferDice[Index];
	const bool bGiveBack = IsKept(Hero, Index);
	return Hero.Change([&Offer, bGiveBack](FGloamHeroSave& Data) { return bGiveBack ? GloamChart::Unkeep(Data, Offer.Dice) : GloamChart::Keep(Data, Offer); });
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamRoadsLocal
{
	void ReportChart(const UGloamHero& Hero)
	{
		const FGloamHeroSave& Data = Hero.Data();
		FString Offers;
		for (const EGloamRoad One : Data.Chart.Offers)
		{
			Offers += FString::Printf(TEXT(" %s (%s)"), *RoadWord(One), *GloamRules::BiomeName(GloamChart::BiomeOf(Data, GloamChart::LastFloorOf(Data.Chart.Stretch), One)).ToString());
		}
		const int32 BossFloor = GloamOmens::NextBossFloor(Data.CurrentFloor);
		UE_LOG(LogGloam, Display, TEXT("Chart: stretch %d,%s; road %s%s. Floor %d is on %s in %s, boss on floor %d: %s. Choice due: %s, may cross here: %s, prize waits: %s, offers Marrow may still keep: %d"),
			Data.Chart.Stretch, Offers.IsEmpty() ? TEXT(" nothing laid out") : *Offers, *RoadWord(Data.Chart.Road), Data.Chart.bCrossed ? TEXT(", crossed") : TEXT(""),
			Data.CurrentFloor, *RoadWord(GloamChart::RoadAt(Data, Data.CurrentFloor)), *GloamRules::BiomeName(GloamChart::BiomeAt(Data, Data.CurrentFloor)).ToString(),
			BossFloor, *GloamRules::Foe(GloamOmens::BossOf(Data, BossFloor)).Name.ToString(), GloamChart::NeedsChoice(Data) ? TEXT("yes") : TEXT("no"),
			GloamChart::MayCross(Data, Data.CurrentFloor) ? TEXT("yes") : TEXT("no"), GloamChart::PrizeWaits(Data) ? TEXT("yes") : TEXT("no"), GloamChart::KeepsLeft(Data));
	}

	void RunOpen(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Mode || !UGloamGameInstance::HeroOf(World)) { return; }
		const FString Word = Args.Num() > 0 ? Args[0].ToLower() : FString();
		if (Word == TEXT("hatch")) { if (!GloamRoads::AskAtHatch(*Mode)) { UE_LOG(LogGloam, Display, TEXT("This hatch asks nothing")); } return; }
		if (Word == TEXT("bell")) { if (!GloamRoads::AskAtBell(*Mode)) { UE_LOG(LogGloam, Display, TEXT("Nothing has to be chosen")); } return; }
		GloamRoads::OpenChart(*Mode, GloamRoads::EWhy::Look);
	}

	// The roads of any stretch, without walking there.
	void RunRoll(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		const int32 Stretch = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 200) : GloamChart::StretchOf(Hero->Data().CurrentFloor) + 1;
		const int32 HowMany = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 3, 4) : GloamRoads::RoadsOffered(World);
		Hero->Change([Stretch, HowMany](FGloamHeroSave& Data)
		{
			Data.Chart.Stretch = 0;
			Data.Chart.Offers.Reset();
			GloamChart::Roll(Data, Stretch, HowMany);
			Data.CurrentFloor = FMath::Max(1, (Stretch - 1) * GloamChart::Floors);
			Data.DeepestFloor = FMath::Max(Data.DeepestFloor, Data.CurrentFloor);
			return true;
		});
		ReportChart(*Hero);
	}

	// Puts the hero on a road, wherever they are, and builds the floor there.
	void RunRoad(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const EGloamRoad Road = Args.Num() > 0 ? RoadNamed(Args[0]) : EGloamRoad::None;
		if (!Mode || !Hero || Road == EGloamRoad::None) { UE_LOG(LogGloam, Display, TEXT("Gloam.Chart.Road <Gilded|Still|Hunting|Trader|Drowned> [floor]")); return; }
		const int32 Floor = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 1000) : FMath::Max(1, Hero->Data().CurrentFloor);
		Hero->Change([Road, Floor](FGloamHeroSave& Data)
		{
			const int32 Stretch = GloamChart::StretchOf(Floor);
			Data.Chart.Stretch = 0;
			Data.Chart.Offers.Reset();
			GloamChart::Roll(Data, Stretch, 4);
			Data.Chart.Offers.AddUnique(Road);
			GloamChart::Take(Data, Road);
			Data.DeepestFloor = FMath::Max(Data.DeepestFloor, Floor);
			return true;
		});
		Mode->BeginDelve(Floor);
	}

	void RunTake(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const EGloamRoad Road = Args.Num() > 0 ? RoadNamed(Args[0]) : EGloamRoad::None;
		if (!Hero) { return; }
		const bool bDone = Hero->Change([Road](FGloamHeroSave& Data) { return GloamChart::Take(Data, Road); });
		UE_LOG(LogGloam, Display, TEXT("Gloam.Chart.Take: %s"), bDone ? TEXT("taken") : TEXT("that road does not lie open"));
		ReportChart(*Hero);
	}

	void RunCross(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const EGloamRoad Road = Args.Num() > 0 ? RoadNamed(Args[0]) : EGloamRoad::None;
		if (!Hero) { return; }
		const bool bDone = Hero->Change([Road](FGloamHeroSave& Data) { return GloamChart::Cross(Data, Road); });
		UE_LOG(LogGloam, Display, TEXT("Gloam.Chart.Cross: %s"), bDone ? TEXT("crossed") : TEXT("there is no crossing to that road here"));
		ReportChart(*Hero);
	}

	// As if the road had been walked to its boss.
	void RunReward(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const EGloamRoad Road = Args.Num() > 0 ? RoadNamed(Args[0]) : EGloamRoad::None;
		if (!Hero || Road == EGloamRoad::None) { UE_LOG(LogGloam, Display, TEXT("Gloam.Chart.Reward <road>: gives what waits at its end")); return; }
		const int32 HowMany = GloamRoads::RoadsOffered(World);
		GloamChart::FReward Reward;
		Hero->Change([&Reward, Road, HowMany](FGloamHeroSave& Data)
		{
			const int32 Stretch = GloamChart::StretchOf(Data.CurrentFloor);
			const int32 Last = GloamChart::LastFloorOf(Stretch);
			Data.Chart.Stretch = 0;
			Data.Chart.Offers.Reset();
			GloamChart::Roll(Data, Stretch, 4);
			Data.Chart.Offers.AddUnique(Road);
			GloamChart::Take(Data, Road);
			for (int32 Floor = Last - GloamChart::Floors + 1; Floor <= Last; ++Floor) { GloamChart::Settle(Data, Floor); }
			GloamChart::NoteFoe(Data, EGloamFoeKind::RustBoar);
			Data.CurrentFloor = Last;
			Data.DeepestFloor = FMath::Max(Data.DeepestFloor, Last);
			Reward = GloamChart::BossFelled(Data, Last, GloamOmens::BossOf(Data, Last), HowMany);
			return true;
		});
		if (Reward.bGiven) { GivePage(World, Reward.Page); }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Chart.Reward %s: prize %d, token %d, tonic %d, gauge %d, lens %d, page %s, offers kept %d"), *RoadWord(Reward.Road), Reward.bPrize ? 1 : 0, Reward.bToken ? 1 : 0,
			Reward.bTonic ? 1 : 0, Reward.bGauge ? 1 : 0, Reward.LensQuality, Reward.Page < EGloamFoeKind::Count ? *GloamRules::Foe(Reward.Page).Name.ToString() : TEXT("none"), Reward.Keeps);
		ReportChart(*Hero);
	}

	// Walks a stretch with numbers only: what each road gives on average, and how much that is for the time.
	void RunWalk(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const int32 Floor = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 1000) : (Hero ? Hero->Data().CurrentFloor : 1);
		const int32 Seeds = Args.Num() > 1 ? FMath::Clamp(FCString::Atoi(*Args[1]), 1, 2000) : 200;
		const int32 Stretch = GloamChart::StretchOf(Floor);
		const GloamChart::FHaul Plain = GloamChart::Average(EGloamRoad::None, Stretch, Seeds);
		UE_LOG(LogGloam, Display, TEXT("Floors %d to %d, average of %d walks. Worth: against the same floors without a road, for each minute"), (Stretch - 1) * GloamChart::Floors + 1, GloamChart::LastFloorOf(Stretch), Seeds);
		UE_LOG(LogGloam, Display, TEXT("road     minutes  foes elites chests hidden items good lenses parts      xp  item worth filings  worth"));
		for (int32 Index = 0; Index < GloamCount<EGloamRoad>(); ++Index)
		{
			const EGloamRoad Road = static_cast<EGloamRoad>(Index);
			const GloamChart::FHaul One = GloamChart::Average(Road, Stretch, Seeds);
			UE_LOG(LogGloam, Display, TEXT("%-8s %7.1f %5d %6d %6d %6d %5d %4d %6d %5d %7.0f %11.0f %7.0f %6.2f"), *RoadWord(Road), One.Minutes, One.Foes, One.Elites, One.Chests, One.Secrets, One.Pieces,
				One.Good, One.Lenses, One.Parts, One.Xp, One.Items, One.Filings, GloamChart::WorthPerMinute(One, Plain));
		}
	}

	// A way for the pictures: as if so many stretches had been walked, each on another road.
	void RunWay(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		const int32 Many = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 120) : 6;
		const int32 HowMany = GloamRoads::RoadsOffered(World);
		Hero->Change([Many, HowMany](FGloamHeroSave& Data)
		{
			Data.Chart = FGloamChart();
			FRandomStream Rng(Data.HeroSeed);
			for (int32 Stretch = 1; Stretch <= Many; ++Stretch)
			{
				GloamChart::Roll(Data, Stretch, HowMany);
				GloamChart::Take(Data, Data.Chart.Offers[Rng.RandHelper(Data.Chart.Offers.Num())]);
			}
			Data.CurrentFloor = GloamChart::LastFloorOf(Many);
			Data.DeepestFloor = FMath::Max(Data.DeepestFloor, Data.CurrentFloor);
			GloamChart::Roll(Data, Many + 1, HowMany);
			return true;
		});
		ReportChart(*Hero);
	}

	void RunTable(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (!Mode || !Wizard || !Mode->IsAtMooring()) { UE_LOG(LogGloam, Display, TEXT("Gloam.Chart.Table: only at the Mooring")); return; }
		const FVector Spot = GloamRoads::TableAt() + FVector(0.0, 60.0, 0.0);
		Wizard->TeleportTo(FVector(Spot.X, Spot.Y, Wizard->GetActorLocation().Z), Wizard->GetActorRotation());
	}

	void RunReport(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(World)) { ReportChart(*Hero); }
	}

	FAutoConsoleCommandWithWorldAndArgs ChartOpen(TEXT("Gloam.Chart.Open"), TEXT("Open the chart: Gloam.Chart.Open [hatch|bell], as the hatch or the bell would"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOpen));
	FAutoConsoleCommandWithWorldAndArgs ChartRoll(TEXT("Gloam.Chart.Roll"), TEXT("Lay out the roads of a stretch: Gloam.Chart.Roll [stretch] [3|4]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRoll));
	FAutoConsoleCommandWithWorldAndArgs ChartRoad(TEXT("Gloam.Chart.Road"), TEXT("Walk on a road: Gloam.Chart.Road <Gilded|Still|Hunting|Trader|Drowned> [floor]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRoad));
	FAutoConsoleCommandWithWorldAndArgs ChartTake(TEXT("Gloam.Chart.Take"), TEXT("Take one of the roads that lie open: Gloam.Chart.Take <road>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTake));
	FAutoConsoleCommandWithWorldAndArgs ChartCross(TEXT("Gloam.Chart.Cross"), TEXT("Change roads on the third floor of a stretch: Gloam.Chart.Cross <road>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunCross));
	FAutoConsoleCommandWithWorldAndArgs ChartReward(TEXT("Gloam.Chart.Reward"), TEXT("What waits at the end of a road: Gloam.Chart.Reward <road>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReward));
	FAutoConsoleCommandWithWorldAndArgs ChartWalk(TEXT("Gloam.Chart.Walk"), TEXT("Walk a stretch with numbers only and print what each road gave: Gloam.Chart.Walk [floor] [walks]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWalk));
	FAutoConsoleCommandWithWorldAndArgs ChartWay(TEXT("Gloam.Chart.Way"), TEXT("A walked way for the pictures: Gloam.Chart.Way [stretches]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWay));
	FAutoConsoleCommandWithWorldAndArgs ChartTable(TEXT("Gloam.Chart.Table"), TEXT("Stand at Orla's chart table"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunTable));
	FAutoConsoleCommandWithWorldAndArgs ChartReport(TEXT("Gloam.Chart.Report"), TEXT("Where the hero stands on the chart"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
}
#endif

#undef LOCTEXT_NAMESPACE
