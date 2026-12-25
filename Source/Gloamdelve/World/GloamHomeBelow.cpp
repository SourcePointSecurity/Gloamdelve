#include "World/GloamHomeBelow.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Foes/GloamBrain.h"
#include "Foes/GloamCompanion.h"
#include "Foes/GloamFoeHand.h"
#include "Rules/GloamAshore.h"
#include "Rules/GloamCabin.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFinds.h"
#include "Rules/GloamHappenings.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamParts.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamForecast.h"
#include "World/GloamHomeCat.h"
#include "World/GloamHomeFigure.h"
#include "World/GloamOwnRoom.h"
#include "World/GloamPickup.h"
#include "World/GloamRoadPick.h"
#include "World/GloamRoads.h"
#include "World/GloamSetPieces.h"

#define LOCTEXT_NAMESPACE "GloamHomeBelow"

namespace GloamHomeBelowLocal
{
	constexpr float WriteEvery = 30.f;              // seconds: every change of a hero makes his sheet anew, so counts are written in heaps
	constexpr float WriteAtHome = 3.f;
	constexpr float QuietNeeded = 1.2f;
	constexpr double WayOutReach = 560.0;           // from the hatch: from here on they find the way themselves
	constexpr float AmbushBudget = 3.f;
	constexpr int32 PullsNeeded = 3;
	constexpr float PrimerShare = 0.15f;
	constexpr float NoteShare = 1.f / 3.f;
	constexpr float SongShare = 0.2f;
	constexpr double SongReach = 1000.0;
	constexpr float BellSeconds = 20.f;
	constexpr float DrillSeconds = 8.f;
	constexpr float ShoveReach = 260.f;
	constexpr double LootReach = 1500.0;
	constexpr int32 BirdFloors = 2;

	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Glass(0.45f, 0.85f, 1.f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);
	const FLinearColor Coral(1.f, 0.25f, 0.20f);

	bool IsBossFloor(int32 Floor) { return Floor % GloamConst::BossEvery == 0; }

	void Tell(const UObject* From, const FText& Line, const FLinearColor& Colour)
	{
		if (UGloamUi* Ui = UGloamUi::Get(From)) { Ui->Toast(Line, Colour); }
	}

	// A share of the full health, whatever armour says: what the armour took off the first time is added once more.
	void TakeShare(AGloamFoe& Foe, float Share, AActor* Causer)
	{
		FGloamHit Hit;
		Hit.Amount = Foe.GetMaxHealth() * Share;
		Hit.bStatus = false;
		Hit.Origin = Foe.GetActorLocation();
		const float Wanted = Hit.Amount;
		const float Had = Foe.TakeHit(Hit, Causer);
		if (Had <= 0.f || Had >= Wanted * 0.98f || !Foe.IsUp()) { return; }
		Hit.Amount = (Wanted - Had) * FMath::Min(Wanted / Had, 4.f);
		Foe.TakeHit(Hit, Causer);
	}
}

// ---------------------------------------------------------------- The hand inside the game mode

AGloamUsable* FGloamHomeHand::Place(AGloamGameMode& Mode, EGloamUsable What, const FVector& At) { return Mode.PlaceUsable(What, At); }

AGloamErrandThing* FGloamHomeHand::Lay(AGloamGameMode& Mode, FName Mesh, float Largest, const FVector& At, float Lift, float Yaw)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamErrandThing* Thing = Mode.GetWorld()->SpawnActor<AGloamErrandThing>(AGloamErrandThing::StaticClass(), FVector(At.X, At.Y, 0.0), FRotator(0.f, GloamConst::CameraYaw + 180.f + Yaw, 0.f), Params);
	if (!Thing) { return nullptr; }
	Thing->Configure(EGloamUsable::Loot);
	Thing->Show(Mesh, Largest, Lift);
	Mode.Usables.Add(Thing);
	return Thing;
}

void FGloamHomeHand::Stand(AGloamGameMode& Mode, const FVector& At, float Radius) { Mode.Flow.AddDisc(At, Radius); }
void FGloamHomeHand::Leave(AGloamGameMode& Mode, const FVector& At) { Mode.Flow.RemoveDisc(At); }

void FGloamHomeHand::Forget(AGloamGameMode& Mode, AGloamUsable* Thing)
{
	if (!Thing) { return; }
	Mode.Usables.RemoveAll([Thing](const TWeakObjectPtr<AGloamUsable>& One) { return One.Get() == Thing; });
	Thing->Destroy();
}

bool FGloamHomeHand::FindSpot(AGloamGameMode& Mode, FRandomStream& Rng, FVector& OutAt)
{
	const FGloamLayout& Plan = Mode.Layout;
	const FGloamFloorInfo& Info = Mode.Info;
	const int32 Rooms = Plan.Rooms.Num();
	if (Rooms == 0) { return false; }
	const auto IsSpare = [&Plan, &Mode](const FIntPoint& Cell)
	{
		if (Plan.At(Cell) != EGloamCell::Room || Cell == Plan.EventCell || Cell == Plan.ShrineCell || Cell == Plan.Start || Cell == Plan.Exit || Cell == Plan.BossCell) { return false; }
		return !Plan.LampCells.Contains(Cell) && !Plan.ChestCells.Contains(Cell) && !Plan.HazardCells.Contains(Cell) && Mode.Flow.StepsAt(Cell) != MAX_int32;
	};
	// Neither where one arrives nor beside the way out, as long as there is another room. Not on top of anything that can be used.
	for (int32 Pass = 0; Pass < 2; ++Pass)
	{
		const int32 From = Rng.RandHelper(Rooms);
		for (int32 Step = 0; Step < Rooms; ++Step)
		{
			const int32 Index = (From + Step) % Rooms;
			const FGloamRoom& Room = Plan.Rooms[Index];
			if (Index == Plan.StartRoom || Room.Cells.Num() == 0 || (Pass == 0 && (Index == Plan.ExitRoom || Room.bHub))) { continue; }
			for (int32 Try = 0; Try < 12; ++Try)
			{
				const FIntPoint Cell = Room.Cells[Rng.RandHelper(Room.Cells.Num())];
				const FVector Spot = Info.CellToWorld(Cell) + FVector(Rng.FRandRange(-60.f, 60.f), Rng.FRandRange(-60.f, 60.f), 0.0);
				if (!IsSpare(Cell) || !Mode.Flow.IsFree(Spot, 100.f)) { continue; }
				const bool bNear = Mode.Usables.ContainsByPredicate([&Spot](const TWeakObjectPtr<AGloamUsable>& One) { return One.IsValid() && FVector::DistSquared2D(One->GetActorLocation(), Spot) < FMath::Square(420.0); });
				if (bNear) { continue; }
				OutAt = Spot;
				return true;
			}
		}
	}
	return false;
}

FVector FGloamHomeHand::FreeNear(const AGloamGameMode& Mode, const FVector& At, float Margin)
{
	FVector Out = At;
	return Mode.Flow.FindFreeNear(At, Margin, Out) ? Out : At;
}

int32 FGloamHomeHand::Ambush(AGloamGameMode& Mode, const FVector& At, float Budget) { return Mode.SpawnPack(At, 500.f, 1200.f, Budget, true, false, true); }

bool FGloamHomeHand::Collectors(AGloamGameMode& Mode, const FVector& At)
{
	const FVector There = FreeNear(Mode, At + FVector(420.0, 0.0, 0.0), 70.f);
	return Mode.SpawnElite(There, true) != nullptr;
}

void FGloamHomeHand::ForceRoom(AGloamGameMode& Mode, FName Room, bool& bOutDone)
{
	bOutDone = false;
	int32 Value = 0;
	for (int32 Index = 1; Index < static_cast<int32>(EGloamRoomSet::Count); ++Index) { if (Room == FName(GloamLayouts::SetName(static_cast<EGloamRoomSet>(Index)))) { Value = Index; } }
	if (Value <= 0 || Mode.ForcedSet != INDEX_NONE) { return; }
	bOutDone = GloamLayouts::ForceSet(Mode.Layout, static_cast<EGloamRoomSet>(Value)) != INDEX_NONE;
}

bool FGloamHomeHand::HideRoom(AGloamGameMode& Mode)
{
	return !Mode.Info.bBossFloor && Mode.Info.Event != EGloamEvent::SunkenVault && GloamRoads::HideRoom(Mode.Layout);
}

void FGloamHomeHand::AskForBeast(AGloamGameMode& Mode)
{
	if (!Mode.Info.bBossFloor && Mode.ForcedBounty == EGloamBounty::None) { Mode.ForcedBounty = EGloamBounty::BeastHunt; }
}

void FGloamHomeHand::EaseGoal(AGloamGameMode& Mode, const FGloamHeroSave& Hero)
{
	if (Mode.Bounty.Kind == EGloamBounty::None) { return; }
	// A goal that is a clock has nothing to count: there a quarter less is a quarter more time.
	if (Mode.Bounty.Kind == EGloamBounty::SwiftDescent) { Mode.Bounty.SecondsLeft *= GloamHome::IsOpen(Hero, TEXT("ShortGoals")) ? 1.25f : 1.f; }
	else { Mode.Bounty.Need = GloamHome::GoalOf(Hero, Mode.Bounty.Need); }
}

void FGloamHomeHand::OpenMap(AGloamGameMode& Mode)
{
	// Everything but the rooms that nobody has found yet.
	for (int32 Index = 0; Index < Mode.Info.Cells.Num() && Index < Mode.Info.Seen.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Mode.Info.Width, Index / Mode.Info.Width);
		bool bShut = false;
		for (const FGloamNook& Secret : Mode.Layout.Secrets) { bShut |= !Mode.Info.IsOpen(Cell) && Secret.Holds(Cell); }
		bShut |= !Mode.Info.IsOpen(Cell) && Mode.Layout.Vault.Holds(Cell);
		if (!bShut) { Mode.Info.Seen[Index] = true; }
	}
}

void FGloamHomeHand::DropLens(AGloamGameMode& Mode, const FVector& At) { Mode.DropLens(At); }

void FGloamHomeHand::OtherGoods(AGloamGameMode& Mode)
{
	// As AGloamGameMode::RollOffers makes them, with dice that lie far behind those of the first load.
	constexpr int32 Behind = 1000;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	const int32 Stock = FMath::Max(1, Mode.Offers.Num());
	const int32 Level = FMath::Max(1, Mode.Info.Floor) + 1;
	Mode.Offers.Empty();
	for (int32 Index = 0; Index < Stock; ++Index)
	{
		FRandomStream Own = GloamDice::Stream(Mode.Info.Seed, GloamDice::EWho::Offer, Behind + Index);
		GloamRoads::NoteOffer(Index, Own, Mode.Info);
		EGloamRarity Rarity = GloamRules::RollRarity(Own, Mode.Info.Floor, 1.f + GloamRules::TideLuck(Mode.Info.Tide));
		const EGloamRarity Least = Index == 0 ? EGloamRarity::Gilded : EGloamRarity::Etched;
		if (GloamRarityRank(Rarity) < GloamRarityRank(Least)) { Rarity = Least; }
		FGloamTraderOffer& Offer = Mode.Offers.AddDefaulted_GetRef();
		Offer.Item = GloamRules::RollItem(Own, Level, Rarity, EGloamSlot::None, Hero ? Hero->HeroClass() : EGloamHeroClass::Count);
		Offer.Price = FMath::Max(1, GloamRules::BuyPrice(Offer.Item));
	}
	GloamRoads::FinishOffers(Hero, Mode.Info, Mode.Offers);
}

FVector FGloamHomeHand::ShrineAt(const AGloamGameMode& Mode, bool& bOutThere)
{
	bOutThere = Mode.Layout.ShrineCell.X >= 0;
	return bOutThere ? Mode.Info.CellToWorld(Mode.Layout.ShrineCell) : FVector::ZeroVector;
}

TArray<AGloamUsable*> FGloamHomeHand::Chests(const AGloamGameMode& Mode)
{
	TArray<AGloamUsable*> Out;
	for (const TWeakObjectPtr<AGloamUsable>& One : Mode.Usables) { if (AGloamUsable* Thing = One.Get(); Thing && Thing->GetKind() == EGloamUsable::SeaChest) { Out.Add(Thing); } }
	return Out;
}

TArray<FGloamHomeHand::FWall> FGloamHomeHand::Walls(const AGloamGameMode& Mode)
{
	TArray<FWall> Out;
	if (!Mode.Builder) { return Out; }
	for (int32 Index = 0; Index < Mode.Builder->NumNooks(); ++Index)
	{
		if (Mode.Builder->IsVault(Index) || Mode.Builder->IsNookOpen(Index)) { continue; }
		FWall& One = Out.AddDefaulted_GetRef();
		One.At = Mode.Builder->NookWall(Index);
		One.Outward = Mode.Builder->NookOutward(Index);
	}
	return Out;
}

TArray<FVector> FGloamHomeHand::BarrelSpots(AGloamGameMode& Mode, FRandomStream& Rng, int32 Count)
{
	TArray<FVector> Out;
	const FGloamLayout& Plan = Mode.Layout;
	const FVector Middle = Mode.Info.CellToWorld(Plan.BossCell);
	const float First = Rng.FRandRange(0.f, 360.f);
	for (int32 Try = 0; Try < Count * 24 && Out.Num() < Count; ++Try)
	{
		// On a circle round the boss, a third of it apart, further out or in where something stands.
		const double Turn = First + 360.0 * Out.Num() / Count + Rng.FRandRange(-28.f, 28.f);
		const FVector At = Middle + FRotator(0.0, Turn, 0.0).Vector() * Rng.FRandRange(620.f, 1050.f);
		const FIntPoint Cell = Mode.Info.WorldToCell(At);
		bool bOpen = true;
		for (int32 DY = -1; DY <= 1 && bOpen; ++DY) { for (int32 DX = -1; DX <= 1 && bOpen; ++DX) { bOpen = Plan.IsOpen(Cell + FIntPoint(DX, DY)); } }
		if (!bOpen || !Mode.Flow.IsFree(At, 110.f) || FVector::Dist2D(At, Mode.Info.CellToWorld(Plan.Exit)) < 320.0) { continue; }
		if (Out.ContainsByPredicate([&At](const FVector& One) { return FVector::DistSquared2D(One, At) < FMath::Square(330.0); })) { continue; }
		Out.Add(At);
		Mode.Flow.AddDisc(At, 39.f);
	}
	return Out;
}

// ---------------------------------------------------------------- Life

UGloamHomeBelow* UGloamHomeBelow::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamHomeBelow>() : nullptr;
}

bool UGloamHomeBelow::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamHomeBelow::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Ear = GloamDeeds::OnDeed().AddUObject(this, &UGloamHomeBelow::Heard);
}

void UGloamHomeBelow::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Ear);
	Super::Deinitialize();
}

TStatId UGloamHomeBelow::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamHomeBelow, STATGROUP_Tickables);
}

UGloamHero* UGloamHomeBelow::HeroWithHouse(const UObject* WorldContext)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	return Game && !Game->IsLent() ? Game->GetHero() : nullptr;
}

void UGloamHomeBelow::Forget()
{
	Here = NAME_None;
	Meeting = EMeeting::None;
	Person = nullptr;
	Talk = nullptr;
	Prop = nullptr;
	Best = nullptr;
	Cat = nullptr;
	Shown.Reset();
	Pulls = 0;
	Quiet = 0.f;
	bArrive = bPrimed = bSang = bLastNote = bBossSeen = bPersonDone = false;
	DrillRest = 0.f;
	Wake = 1.f;
}

void UGloamHomeBelow::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Beat += DeltaTime;
	if (Beat < 0.1f) { return; }
	const float Seconds = FMath::Min(Beat, 0.5f);
	Beat = 0.f;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = HeroWithHouse(this);
	if (!Mode || !Mode->IsFloorReady() || !Hero) { return; }
	SinceWritten += Seconds;
	if (Pending.Num() > 0 && SinceWritten > (Mode->IsAtMooring() ? GloamHomeBelowLocal::WriteAtHome : GloamHomeBelowLocal::WriteEvery) && Mode->GetDanger() < 0.1f) { Flush(); }
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (Mode->IsAtMooring() || !Wizard) { return; }
	// A side delve is no new floor, and nobody is told of it. Whoever waits and whatever is marked belongs to the floor above, which is
	// opened again afterwards and then arrives here once more.
	if (FGloamExtrasHand::IsInside(this))
	{
		if (!bAside) { Forget(); bAside = true; }
		return;
	}
	bAside = false;
	if (bArrive) { bArrive = false; Arrive(*Mode, *Hero); }
	DrillRest = FMath::Max(0.f, DrillRest - Seconds);
	if (!Wizard->IsUp()) { return; }
	TickMeeting(Seconds, *Mode, *Wizard);
	TickFoes(*Mode, *Hero, *Wizard);
}

// ---------------------------------------------------------------- Counting

void UGloamHomeBelow::Note(FName Source, float By) { Pending.FindOrAdd(Source) += By; }

void UGloamHomeBelow::Flush()
{
	SinceWritten = 0.f;
	UGloamHero* Hero = HeroWithHouse(this);
	if (!Hero || Pending.Num() == 0) { return; }
	// With nobody in the house nobody listens, and then nothing has to be written either.
	if (GloamHome::Those(Hero->Data(), GloamHome::LivesHere).Num() > 0)
	{
		Hero->Change([this](FGloamHeroSave& Data)
		{
			for (const TPair<FName, float>& One : Pending) { GloamHome::Count(Data, One.Key, One.Value); }
			return true;
		});
	}
	Pending.Reset();
}

// A hero who had stayed ashore and is played again does not stand on the others' deck at the same time.
void UGloamHomeBelow::ComeBack(const UGloamHero& Hero)
{
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	const FGuid Id = Hero.Data().Id;
	if (!Harbour || !GloamAshore::Find(Harbour->Data().Ashore, Id)) { return; }
	if (Harbour->Change([Id](FGloamHarbourSave& All) { return GloamAshore::ComeBack(All.Ashore, Id); }))
	{
		GloamHomeBelowLocal::Tell(this, LOCTEXT("WentBelow", "Back in the old coat. Your place on the deck is free again"), GloamHomeBelowLocal::Glass);
	}
}

void UGloamHomeBelow::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	UGloamHero* Hero = HeroWithHouse(this);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Hero || !Mode) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered:
		Flush();
		Forget();
		bArrive = true;                             // on the next beat: whoever else places something has done it by then
		ComeBack(*Hero);
		break;
	case EGloamDeed::HarbourEntered:
		Flush();
		Forget();
		ComeBack(*Hero);
		break;
	case EGloamDeed::FloorDone:
		Flush();
		Hero->Change([](FGloamHeroSave& Data) { return Data.Home.Promised.Num() > 0 && Data.Home.Promised.Remove(TEXT("Secret")) > 0; });
		break;
	case EGloamDeed::FoeFell:
	{
		static const FName Foes(TEXT("Foes"));
		static const FName Elites(TEXT("Elites"));
		Note(Foes);
		if (Deed.bElite) { Note(Elites); }
		if (Deed.Foe == EGloamFoeKind::TideCantor && !bLastNote && GloamHome::IsOpen(Hero->Data(), TEXT("LastNote")))
		{
			bLastNote = true;
			if (AGloamWizard* Wizard = AGloamWizard::Find(this); Wizard && Wizard->IsUp())
			{
				Wizard->Heal(Wizard->GetMaxHealth() * GloamHomeBelowLocal::NoteShare);
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Wizard->GetActorLocation(), 220.f, 0.6f, EGloamElement::Brine); }
				GloamHomeBelowLocal::Tell(this, LOCTEXT("LastNote", "Ebba's last note: a third of your health"), GloamHomeBelowLocal::Teal);
			}
		}
		break;
	}
	case EGloamDeed::BossFell:      BossFell(*Mode, *Hero, Deed); break;
	case EGloamDeed::HarmTaken:     { static const FName Harm(TEXT("Harm")); Note(Harm, Deed.Amount); break; }
	case EGloamDeed::HeroFell:      { static const FName Fell(TEXT("HeroFell")); Note(Fell); Flush(); break; }
	case EGloamDeed::SecretFound:   { static const FName Name(TEXT("SecretFound")); Note(Name); break; }
	case EGloamDeed::ShrineUsed:    { static const FName Name(TEXT("ShrineUsed")); Note(Name); break; }
	case EGloamDeed::ThingSmashed:  { static const FName Name(TEXT("ThingSmashed")); Note(Name); break; }
	case EGloamDeed::BeastFelled:   { static const FName Name(TEXT("BeastFelled")); Note(Name); break; }
	case EGloamDeed::PlaceUsed:     { static const FName Name(TEXT("PlaceUsed")); Note(Name); break; }
	case EGloamDeed::FinishingMove: { static const FName Name(TEXT("FinishingMove")); Note(Name); break; }
	case EGloamDeed::LateDodge:     { static const FName Name(TEXT("LateDodge")); Note(Name); break; }
	case EGloamDeed::TonicDrunk:    { static const FName Name(TEXT("TonicDrunk")); Note(Name); break; }
	case EGloamDeed::ErrandEnded:   { static const FName Name(TEXT("ErrandEnded")); Note(Name); break; }
	case EGloamDeed::ItemImproved:  { static const FName Name(TEXT("ItemImproved")); Note(Name); break; }
	case EGloamDeed::AnimalPetted:  { static const FName Name(TEXT("AnimalPetted")); Note(Name); break; }
	case EGloamDeed::Reaction:      { static const FName Name(TEXT("Reaction")); Note(Name); break; }
	case EGloamDeed::FriendUp:      { static const FName Name(TEXT("FriendUp")); Note(Name); break; }
	case EGloamDeed::FriendDown:    { static const FName Name(TEXT("FriendDown")); Note(Name); break; }
	case EGloamDeed::ChestOpened:
	{
		static const FName Name(TEXT("ChestOpened"));
		Note(Name);
		const AGloamWizard* Wizard = AGloamWizard::Find(this);
		if (Wizard && GloamHome::IsReady(Hero->Data(), TEXT("SpareKey")) && Hero->Change([](FGloamHeroSave& Data) { return GloamHome::Use(Data, TEXT("SpareKey")); }))
		{
			FGloamHomeHand::DropLens(*Mode, Wizard->GetActorLocation());
			GloamHomeBelowLocal::Tell(this, LOCTEXT("SpareKey", "Hanne's spare key fits a second lid"), GloamHomeBelowLocal::Glass);
		}
		break;
	}
	case EGloamDeed::PartFound:
	{
		static const FName Name(TEXT("PartFound"));
		Note(Name, static_cast<float>(FMath::Max(1, Deed.Count)));
		const EGloamPart Twice = GloamCabin::Doubles(Hero->Data(), Deed.Part);
		if (Twice == EGloamPart::None) { break; }
		const int32 Count = FMath::Max(1, Deed.Count);
		Hero->Change([Twice, Count](FGloamHeroSave& Data)
		{
			GloamParts::Add(Data, Twice, Count);
			GloamCabin::NoteDouble(Data);
			return true;
		});
		GloamHomeBelowLocal::Tell(this, FText::Format(LOCTEXT("Twice", "The tackle box: {0} {1} more"), Count, GloamParts::Name(Twice)), GloamParts::Colour(Twice));
		break;
	}
	default: break;
	}
}

// ---------------------------------------------------------------- While a floor is made

void UGloamHomeBelow::ShapeFloor(AGloamGameMode& Mode, int32 Seed, bool bKept)
{
	UGloamHero* Hero = HeroWithHouse(&Mode);
	if (!Hero) { return; }
	if (bKept)
	{
		// The choice is spent already. Without the same room again the plan would differ, and the kept floor would be given up.
		bool bAgain = false;
		if (Hero->Data().Home.DrawnFor == Seed && !Hero->Data().Home.DrawnRoom.IsNone()) { FGloamHomeHand::ForceRoom(Mode, Hero->Data().Home.DrawnRoom, bAgain); }
		return;
	}
	const int32 Floor = FMath::Max(1, Hero->Data().CurrentFloor);
	const FName Answer = GloamCabin::Picked(Hero->Data(), TEXT("MapTable"));
	if (Answer.IsNone() || GloamChart::StepOf(Floor) < 2 || GloamHomeBelowLocal::IsBossFloor(Floor)) { return; }
	// The second floor of the descent, or the next one that has a room for it.
	const FName Room = GloamCabin::RoomFor(Hero->Data(), Answer);
	bool bDone = false;
	FGloamHomeHand::ForceRoom(Mode, Room, bDone);
	if (!bDone) { return; }
	Hero->Change([Room, Seed](FGloamHeroSave& Data)
	{
		if (!GloamCabin::Spend(Data, TEXT("MapTable"))) { return false; }
		Data.Home.DrawnRoom = Room;
		Data.Home.DrawnFor = Seed;
		return true;
	});
}

void UGloamHomeBelow::HideRooms(AGloamGameMode& Mode)
{
	const UGloamHero* Hero = HeroWithHouse(&Mode);
	if (Hero && GloamHome::MoreSecrets(Hero->Data()) > 0) { FGloamHomeHand::HideRoom(Mode); }
}

TArray<FGloamWork> UGloamHomeBelow::Works(AGloamGameMode& Mode, const TArray<FGloamWork>& Plan)
{
	TArray<FGloamWork> All = Plan;
	const UGloamHero* Hero = HeroWithHouse(&Mode);
	const int32 Count = Hero && Mode.GetFloorInfo().bBossFloor ? GloamHome::BarrelsAtBoss(Hero->Data()) : 0;
	if (Count <= 0) { return All; }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Mode.GetFloorInfo().Seed), GloamHome::Mark(TEXT("Barrels")))));
	for (const FVector& At : FGloamHomeHand::BarrelSpots(Mode, Rng, Count))
	{
		FGloamWork& One = All.AddDefaulted_GetRef();
		One.Kind = EGloamWork::OilBarrel;
		One.At = At;
		One.Yaw = Rng.FRandRange(0.f, 360.f);
	}
	return All;
}

void UGloamHomeBelow::BeforeGoal(AGloamGameMode& Mode)
{
	const UGloamHero* Hero = HeroWithHouse(&Mode);
	const FName Bait = Hero ? GloamCabin::Picked(Hero->Data(), TEXT("Aquarium")) : FName(NAME_None);
	if (!Bait.IsNone() && GloamChart::StepOf(FMath::Max(1, Mode.GetFloorInfo().Floor)) >= GloamCabin::FloorOf(Bait)) { FGloamHomeHand::AskForBeast(Mode); }
}

void UGloamHomeBelow::AfterGoal(AGloamGameMode& Mode)
{
	UGloamHero* Hero = HeroWithHouse(&Mode);
	if (!Hero) { return; }
	const FName Bait = GloamCabin::Picked(Hero->Data(), TEXT("Aquarium"));
	if (!Bait.IsNone() && Mode.GetBounty().Kind == EGloamBounty::BeastHunt && GloamChart::StepOf(FMath::Max(1, Mode.GetFloorInfo().Floor)) >= GloamCabin::FloorOf(Bait))
	{
		Hero->Change([](FGloamHeroSave& Data) { return GloamCabin::Spend(Data, TEXT("Aquarium")); });
	}
	FGloamHomeHand::EaseGoal(Mode, Hero->Data());
}

void UGloamHomeBelow::SawLid(AGloamGameMode& Mode, AGloamUsable& Chest, int32 Rank)
{
	// While the floor loads, before FloorEntered makes a clean table: hence a place of its own. On a floor that is opened again the lids
	// that are still shut come by here as well. A chest that shows itself later lay behind a wall, and that is not Hanne's to tell.
	UGloamHomeBelow* Home = Get(&Mode);
	if (!Home || Mode.IsFloorReady() || !HeroWithHouse(&Mode) || (Home->BestSeen.IsValid() && Rank <= Home->BestRank)) { return; }
	Home->BestSeen = &Chest;
	Home->BestRank = Rank;
}

float UGloamHomeBelow::RoomLight(const UObject* WorldContext, float Share)
{
	const UGloamHero* Hero = HeroWithHouse(WorldContext);
	return Hero ? GloamHome::RoomLight(Hero->Data(), Share) : Share;
}

float UGloamHomeBelow::WakeShare(const UObject* WorldContext)
{
	const UGloamHomeBelow* Home = Get(WorldContext);
	return Home ? Home->Wake : 1.f;
}

// ---------------------------------------------------------------- Arriving on a floor

void UGloamHomeBelow::Arrive(AGloamGameMode& Mode, UGloamHero& Hero)
{
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Wizard) { return; }
	// Once for a floor means once: the way back out of a side delve arrives here a second time.
	bPrimed = PrimedOn != 0 && PrimedOn == Mode.GetFloorInfo().Seed;
	bSang = SangOn != 0 && SangOn == Mode.GetFloorInfo().Seed;
	Promises(Mode, Hero, *Wizard);
	PlacePerson(Mode, Hero.Data());

	// What stands on the map from the start.
	const FGloamHeroSave& Data = Hero.Data();
	const int32 Step = GloamChart::StepOf(FMath::Max(1, Mode.GetFloorInfo().Floor));
	const FName Bird = GloamCabin::Picked(Data, TEXT("BirdCage"));
	const bool bBird = !Bird.IsNone() && Step <= GloamHomeBelowLocal::BirdFloors;
	bool bShrine = false;
	const FVector ShrineSpot = FGloamHomeHand::ShrineAt(Mode, bShrine);
	if (bShrine && (GloamHome::IsOpen(Data, TEXT("ShrineLight")) || (bBird && Bird == FName(TEXT("Shrine"))))) { Shown.Add(ShrineSpot); }
	if (bBird && Bird == FName(TEXT("Hatch"))) { Shown.Add(Mode.GetFloorInfo().CellToWorld(Mode.GetFloorInfo().Exit)); }
	if (GloamHome::IsOpen(Data, TEXT("BestChest"))) { Best = BestSeen; }
	BestSeen = nullptr;
	if (Data.Home.Promised.Contains(TEXT("Secret")))
	{
		const TArray<FGloamHomeHand::FWall> Walls = FGloamHomeHand::Walls(Mode);
		if (Walls.Num() > 0) { Shown.Add(Walls[0].At); }
	}
	if (GloamHome::OpenFloor(Data) == Step && !Mode.GetFloorInfo().bBossFloor)
	{
		FGloamHomeHand::OpenMap(Mode);
		GloamHomeBelowLocal::Tell(this, LOCTEXT("WholeMap", "Perrin has lent you the sheet of this floor"), GloamHomeBelowLocal::Glass);
	}
	if (GloamHome::IsOpen(Data, TEXT("Cat")) && !Mode.GetFloorInfo().bBossFloor) { Cat = AGloamHomeCat::Come(GetWorld(), Wizard->GetActorLocation(), GloamHome::IsOpen(Data, TEXT("Fetch"))); }
}

void UGloamHomeBelow::Promises(AGloamGameMode& Mode, UGloamHero& Hero, AGloamWizard& Wizard)
{
	using namespace GloamHomeBelowLocal;
	const int32 Floor = FMath::Max(1, Mode.GetFloorInfo().Floor);
	const int32 Step = GloamChart::StepOf(Floor);
	const bool bFirst = GloamHome::IsFirstFloor(Floor);
	int32 Tonics = 0;
	bool bGauge = false;
	bool bWard = false;
	Wake = 1.f;
	Hero.Change([&](FGloamHeroSave& Data)
	{
		bool bChanged = false;
		if (Data.Home.Since < 0.f) { Data.Home.Since = Data.SecondsPlayed; bChanged = true; }
		if (Data.Home.MoreTonics > 0) { Tonics += GloamHome::TakeTonics(Data); bChanged = true; }
		if (Data.Home.Promised.Remove(TEXT("Ward")) > 0) { bWard = true; bChanged = true; }
		if (bFirst)
		{
			if (GloamHome::Use(Data, TEXT("Poultice"))) { ++Tonics; bChanged = true; }
			const FName Bottle = GloamCabin::Picked(Data, TEXT("MedicineShelf"));
			if (!Bottle.IsNone())
			{
				bWard |= Bottle == FName(TEXT("Ward"));
				bGauge |= Bottle == FName(TEXT("Fresh"));
				Tonics += Bottle == FName(TEXT("Ward")) ? 0 : 1;
				bChanged |= GloamCabin::Spend(Data, TEXT("MedicineShelf"));
			}
			// The kind word goes out when the hero does.
			const FName Word = GloamCabin::Picked(Data, TEXT("LetterDesk"));
			if (!Word.IsNone())
			{
				const FGloamHomePerson* Whom = nullptr;
				const bool bColdest = Word == FName(TEXT("First"));
				for (const FName& Id : GloamHome::Those(Data, GloamHome::LivesHere))
				{
					const FGloamHomePerson* Each = GloamHome::StateOf(const_cast<const FGloamHeroSave&>(Data), Id);
					if (!Whom || (bColdest ? Each->Step < Whom->Step : Each->Step > Whom->Step)) { Whom = Each; }
				}
				if (Whom) { const FName Id = Whom->Id; GloamHome::Vote(Data, Id, 1); bChanged |= GloamCabin::Spend(Data, TEXT("LetterDesk")); }
			}
		}
		else { bChanged |= GloamCabin::Spend(Data, TEXT("Whetstone")); }          // it was for one floor
		// What was chosen for a floor that lies behind the hero is over, whether he was there or not.
		for (const FName Thing : { FName(TEXT("Hourglass")), FName(TEXT("Radio")) })
		{
			const FName Answer = GloamCabin::Picked(Data, Thing);
			if (!Answer.IsNone() && Step > GloamCabin::FloorOf(Answer)) { bChanged |= GloamCabin::Spend(Data, Thing); }
		}
		if (Step > BirdFloors) { bChanged |= GloamCabin::Spend(Data, TEXT("BirdCage")); }
		return bChanged;
	});

	for (int32 Index = 0; Index < Tonics; ++Index) { Wizard.TakeRoadGift(bGauge && Index == 0); }
	if (Tonics > 0) { Tell(this, FText::Format(LOCTEXT("Tonics", "From home: {0} {0}|plural(one=tonic,other=tonics) more"), Tonics), Teal); }
	if (bWard)
	{
		Wizard.Shield(Wizard.GetMaxHealth() * GloamCabin::WardShare);
		Tell(this, LOCTEXT("Ward", "From home: a ward of a third of your health"), Glass);
	}

	// Lines that are not saved: a floor that begins again begins with them.
	if (const FGloamAffix Dish = GloamHome::DishLine(Hero.Data()); Dish.Value > 0.f) { Hero.AddBoon(Dish); }
	if (bFirst)
	{
		if (const FGloamAffix Bite = GloamCabin::BiteLine(Hero.Data()); Bite.Value > 0.f)
		{
			Hero.AddBoon(Bite);
			Tell(this, FText::Format(LOCTEXT("Bite", "The whetstone: {0} on this floor"), GloamRules::StatLine(Bite)), Amber);
		}
	}
	if (const FName Answer = GloamCabin::Picked(Hero.Data(), TEXT("Hourglass")); !Answer.IsNone() && GloamCabin::FloorOf(Answer) == Step)
	{
		Wake = GloamCabin::Deeper;
		Tell(this, LOCTEXT("Deeper", "The hourglass runs: they sleep deeper here"), Glass);
	}
}

// ---------------------------------------------------------------- Whoever is to be met here

void UGloamHomeBelow::PlacePerson(AGloamGameMode& Mode, const FGloamHeroSave& Hero)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FName Id = Info.bBossFloor ? FName(NAME_None) : GloamHome::PersonOn(Hero, Info.Floor);
	const GloamHome::FPerson* Row = GloamHome::Find(Id);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), GloamHome::Mark(Id))));
	if (!Row || !FGloamHomeHand::FindSpot(Mode, Rng, PersonAt)) { return; }
	Person = AGloamHomeFigure::Stand(GetWorld(), PersonAt, GloamConst::CameraYaw + 180.f);
	Talk = FGloamHomeHand::Place(Mode, EGloamUsable::Folk, PersonAt);
	if (!Person.IsValid() || !Talk.IsValid()) { return; }
	Here = Id;
	Meeting = EMeeting::Waits;
	Person->BePerson(Id);
	Person->SetSolid(false);                                // nobody gets stuck on them in the middle of a fight
	Talk->OnUsed.BindUObject(this, &UGloamHomeBelow::OnPerson);
	const auto Lean = [this, &Mode](const TCHAR* Mesh, float Largest, const FVector& Off, float Lift = 0.f)
	{
		Prop = FGloamHomeHand::Lay(Mode, FName(Mesh), Largest, PersonAt + Off, Lift);
		if (Prop.IsValid()) { Prop->SetReady(false); Prop->SetLight(GloamHomeBelowLocal::Amber, 8.f, 420.f); }
	};
	switch (Row->Trouble)
	{
	case GloamHome::ETrouble::Caged:
		Person->Note(LOCTEXT("NoteCaged", "locked in"));
		Lean(TEXT("SM_Home_Cage"), 234.f, FVector::ZeroVector);
		break;
	case GloamHome::ETrouble::Lost:
		Person->Note(LOCTEXT("NoteLost", "has lost the way"));
		Lean(TEXT("SM_WizLantern"), 44.f, FVector(-60.0, 34.0, 0.0));
		break;
	case GloamHome::ETrouble::Owed:
		Person->Note(LOCTEXT("NoteOwed", "held for a debt"));
		Lean(TEXT("SM_LootFilings"), 46.f, FVector(56.0, -40.0, 0.0));
		break;
	default:
		Person->Note(LOCTEXT("NoteStuck", "cannot get loose"));
		Lean(TEXT("SM_Halls_Rubble"), 120.f, FVector(-34.0, -34.0, 0.0));
		break;
	}
	DressVerb(Hero);
}

void UGloamHomeBelow::DressVerb(const FGloamHeroSave& Hero)
{
	const GloamHome::FPerson* Row = GloamHome::Find(Here);
	if (!Row || !Talk.IsValid()) { return; }
	const int32 Price = GloamHome::PriceOf(Hero, Here);
	switch (Row->Trouble)
	{
	case GloamHome::ETrouble::Caged: Talk->SetVerb(FText::Format(LOCTEXT("VerbCaged", "Break {0} out. It will be heard"), Row->Name)); break;
	case GloamHome::ETrouble::Lost:  Talk->SetVerb(FText::Format(LOCTEXT("VerbLost", "Take {0} along to the way down"), Row->Name)); break;
	case GloamHome::ETrouble::Owed:
		Talk->SetVerb(Hero.Filings >= Price ? FText::Format(LOCTEXT("VerbOwed", "Pay the debt of {0}: {1} filings"), Row->Name, GloamRules::ShortNumber(Price))
			: FText::Format(LOCTEXT("VerbFight", "Stand up to the collectors of {0}"), Row->Name));
		break;
	default:
		Talk->SetVerb(FText::Format(LOCTEXT("VerbStuck", "Pull {0} free: {1} more"), Row->Name, FMath::Max(1, GloamHomeBelowLocal::PullsNeeded - Pulls)));
		break;
	}
}

void UGloamHomeBelow::OnPerson(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	using namespace GloamHomeBelowLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = HeroWithHouse(this);
	const GloamHome::FPerson* Row = GloamHome::Find(Here);
	if (!Mode || !Hero || !Row || !Wizard || Meeting != EMeeting::Waits || !Person.IsValid()) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Wizard->MayCallHome())
	{
		if (Fx) { Fx->CueUi(EGloamCue::Denied); }
		Tell(this, LOCTEXT("NotNow", "Not while something hunts you"), Coral);
		return;
	}
	Wizard->Perform(EGloamAct::Use, 0.6f);
	const auto Trouble = [this, Thing]()
	{
		Meeting = EMeeting::Fight;
		Quiet = 0.f;
		Thing->SetReady(false);
	};
	switch (Row->Trouble)
	{
	case GloamHome::ETrouble::Caged:
		if (Prop.IsValid()) { FGloamHomeHand::Forget(*Mode, Prop.Get()); }
		// The same cage with its door open. Things are laid by the middle of their box, and the door makes this one longer to the front.
		Prop = FGloamHomeHand::Lay(*Mode, TEXT("SM_Home_CageOpen"), 234.f, PersonAt + FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f).Vector() * 26.6);
		if (Prop.IsValid()) { Prop->SetReady(false); Prop->SetLight(Amber, 8.f, 420.f); }
		if (Fx)
		{
			Fx->Cue(EGloamCue::SmashWood, PersonAt);
			Fx->Motes(EGloamMote::Splinter, PersonAt + FVector(0.0, 0.0, 80.0), FVector::UpVector, 30, 260.f, 0.8f);
		}
		FGloamHomeHand::Ambush(*Mode, PersonAt, AmbushBudget);
		Person->Note(LOCTEXT("NoteHeard", "They have heard it"));
		Trouble();
		break;
	case GloamHome::ETrouble::Lost:
		Meeting = EMeeting::Walks;
		Thing->SetReady(false);
		Person->Note(LOCTEXT("NoteWalks", "walks behind you"));
		Person->Follow(true);
		if (Prop.IsValid()) { FGloamHomeHand::Forget(*Mode, Prop.Get()); }
		Tell(this, LOCTEXT("ToHatch", "Take them to the hatch"), Amber);
		break;
	case GloamHome::ETrouble::Owed:
	{
		const int32 Price = GloamHome::PriceOf(Hero->Data(), Here);
		if (Hero->SpendFilings(Price))
		{
			if (Fx) { Fx->Cue(EGloamCue::Filings, PersonAt); }
			Met(Here);
			return;
		}
		FGloamHomeHand::Collectors(*Mode, PersonAt);
		Person->Note(LOCTEXT("NoteCollectors", "Here they are"));
		Trouble();
		break;
	}
	default:
		++Pulls;
		if (Prop.IsValid()) { Prop->Shudder(0.35f); }
		if (Fx)
		{
			Fx->Cue(EGloamCue::DoorGrind, PersonAt, 1.f + 0.1f * Pulls);
			Fx->Motes(EGloamMote::Dust, PersonAt + FVector(0.0, 0.0, 40.0), FVector::UpVector, 16, 180.f, 0.9f, 1.4f);
		}
		if (Pulls >= PullsNeeded) { Met(Here); return; }
		DressVerb(Hero->Data());
		break;
	}
}

void UGloamHomeBelow::TickMeeting(float Seconds, AGloamGameMode& Mode, const AGloamWizard& Wizard)
{
	using namespace GloamHomeBelowLocal;
	if (Meeting == EMeeting::Fight)
	{
		Quiet = Wizard.MayCallHome() ? Quiet + Seconds : 0.f;
		if (Quiet >= QuietNeeded) { Met(Here); }
	}
	else if (Meeting == EMeeting::Walks && Person.IsValid())
	{
		const FVector Out = Mode.GetFloorInfo().CellToWorld(Mode.GetFloorInfo().Exit);
		if (FVector::Dist2D(Person->GetActorLocation(), Out) < WayOutReach && FVector::Dist2D(Wizard.GetActorLocation(), Out) < WayOutReach && Wizard.MayCallHome()) { Met(Here); }
	}
	else if (Meeting == EMeeting::Waits)
	{
		// The purse changes, and with it what can be offered.
		const UGloamHero* Hero = HeroWithHouse(this);
		if (Hero && Person.IsValid() && FVector::Dist2D(Wizard.GetActorLocation(), PersonAt) < 500.0) { DressVerb(Hero->Data()); }
	}
}

void UGloamHomeBelow::Met(FName Id)
{
	UGloamHero* Hero = HeroWithHouse(this);
	const GloamHome::FPerson* Row = GloamHome::Find(Id);
	if (!Hero || !Row || !Hero->Change([Id](FGloamHeroSave& Data) { return GloamHome::Meet(Data, Id); })) { return; }
	Meeting = EMeeting::Thanks;
	bPersonDone = true;
	if (Talk.IsValid()) { Talk->SetReady(false); }
	if (AGloamHomeFigure* Who = Person.Get(); Who && Who->GetId() == Id)
	{
		Who->Follow(false);
		Who->Note(FText::GetEmpty());
		Who->Say(GloamHome::Line(Id, GloamHome::ELine::Meet));
		Who->Fade(6.f);
	}
	if (Prop.IsValid()) { Prop->SetLight(GloamHomeBelowLocal::Amber, 0.f); }
	FString Trade = Row->Trade.ToString();
	if (!Trade.IsEmpty()) { Trade[0] = FChar::ToUpper(Trade[0]); }          // it begins the line
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(Row->Name, FText::Format(LOCTEXT("MetUnder", "{0}. Waits at the Mooring and asks for a bed"), FText::FromString(Trade))); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BountyDone); }
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

// ---------------------------------------------------------------- In the fight

void UGloamHomeBelow::TickFoes(AGloamGameMode& Mode, UGloamHero& Hero, AGloamWizard& Wizard)
{
	using namespace GloamHomeBelowLocal;
	const FGloamHeroSave& Data = Hero.Data();
	if (!bBossSeen)
	{
		if (AGloamFoe* Great = Mode.GetBoss())
		{
			bBossSeen = true;
			const float Weak = GloamHome::BossWeak(Data);
			if (Weak > 0.f)
			{
				Great->Weaken(Weak, BellSeconds);
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, Wizard.GetActorLocation(), 0.8f); }
				Tell(this, FText::Format(LOCTEXT("BossBell", "Jory's bell: it hits weaker for {0} seconds"), FMath::RoundToInt32(BellSeconds)), Glass);
			}
		}
	}
	const bool bPrimer = !bPrimed && GloamHome::IsOpen(Data, TEXT("Primer"));
	const bool bSinger = !bSang && GloamHome::IsOpen(Data, TEXT("SungFor"));
	if (!bPrimer && !bSinger) { return; }
	AGloamFoe* Welcome = nullptr;
	AGloamFoe* Singer = nullptr;
	for (const TWeakObjectPtr<AGloamFoe>& Each : Mode.GetFoes())
	{
		AGloamFoe* Foe = Each.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware()) { continue; }       // whoever has its own quarrel, or none, is not to be drawn into ours
		if (bPrimer && !Welcome && Foe->IsElite()) { Welcome = Foe; }
		if (bSinger && !Singer && Foe->GetKind() == EGloamFoeKind::TideCantor)
		{
			const AGloamBrain* Mind = FGloamFoeHand::Brain(*Foe);
			if (Mind && Mind->GetMind() == EGloamMind::Stagger) { Singer = Foe; }
		}
	}
	// After the walk over the list: a blow may take somebody out of it.
	if (Welcome)
	{
		bPrimed = true;
		PrimedOn = Mode.GetFloorInfo().Seed;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Burst(Welcome->GetActorLocation(), 130.f, EGloamElement::Ember, 0.7f); }
		TakeShare(*Welcome, PrimerShare, &Wizard);
	}
	if (Singer)
	{
		bSang = true;
		SangOn = Mode.GetFloorInfo().Seed;
		Wizard.Heal(Wizard.GetMaxHealth() * SongShare);
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Singer->GetActorLocation(), static_cast<float>(SongReach), 1.f, EGloamElement::Brine); }
		FGloamHit Cold;
		Cold.Element = EGloamElement::Brine;
		Cold.Origin = Singer->GetActorLocation();
		TArray<AGloamFoe*> Those;
		for (const TWeakObjectPtr<AGloamFoe>& Each : Mode.GetFoes())
		{
			AGloamFoe* Foe = Each.Get();
			if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::Dist2D(Foe->GetActorLocation(), Singer->GetActorLocation()) < SongReach) { Those.Add(Foe); }
		}
		for (AGloamFoe* Foe : Those) { Foe->TakeHit(Cold, &Wizard); }
		Tell(this, LOCTEXT("SungFor", "Ebba's hymn: it sings for you"), Teal);
	}
}

bool UGloamHomeBelow::Blocks(AGloamCompanion& Friend)
{
	using namespace GloamHomeBelowLocal;
	UGloamHomeBelow* Home = Get(&Friend);
	const UGloamHero* Hero = HeroWithHouse(&Friend);
	if (!Home || !Hero || Home->DrillRest > 0.f || !GloamHome::IsOpen(Hero->Data(), TEXT("Block"))) { return false; }
	Home->DrillRest = DrillSeconds;
	const FVector At = Friend.GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(&Friend))
	{
		Fx->Cue(EGloamCue::GuardHit, At);
		Fx->Motes(EGloamMote::Spark, At, FVector::UpVector, 14, 260.f, 0.8f);
	}
	if (GloamHome::IsOpen(Hero->Data(), TEXT("Shove")))
	{
		FGloamHit Push;
		Push.bStatus = false;
		Push.bStagger = true;
		Push.PushSpeed = 720.f;
		Push.Origin = At;
		AGloamCreature::HitCircle(Friend.GetWorld(), At, ShoveReach, Push, EGloamTeam::Foe, &Friend);
	}
	return true;
}

// ---------------------------------------------------------------- A boss has fallen

void UGloamHomeBelow::BossFell(AGloamGameMode& Mode, UGloamHero& Hero, const FGloamDeed& Deed)
{
	using namespace GloamHomeBelowLocal;
	Flush();
	TArray<GloamHome::FChange> Changes;
	bool bKept = false;
	bool bThing = false;
	Hero.Change([&](FGloamHeroSave& Data)
	{
		// Before the road pays: this deed is told before GloamRoads::BossFell looks at the crossing.
		bKept = GloamHome::KeepReward(Data);
		Changes = GloamHome::EndDescent(Data);
		const int32 Had = Data.Home.Things.Num();
		GloamCabin::EndDescent(Data);
		bThing = Data.Home.Things.Num() > Had;
		GloamHappenings::Deal(Data);
		return true;
	});
	if (bKept) { Tell(this, LOCTEXT("KeptReward", "Dov knows both banks: the crossing costs nothing"), Teal); }
	int32 Up = 0;
	int32 Down = 0;
	for (const GloamHome::FChange& One : Changes) { Up += One.By > 0 ? 1 : 0; Down += One.By < 0 || One.bLeft ? 1 : 0; }
	if (Up > 0) { Tell(this, FText::Format(LOCTEXT("Better", "At home {0} {0}|plural(one=thinks,other=think) better of you"), Up), Teal); }
	if (Down > 0) { Tell(this, FText::Format(LOCTEXT("Worse", "At home {0} {0}|plural(one=thinks,other=think) worse of you"), Down), Coral); }
	int32 Aside = 0;
	for (const GloamHome::FChange& One : Changes) { Aside += One.Part != EGloamPart::None ? GloamHome::PutBy : 0; }
	if (Aside > 0) { Tell(this, FText::Format(LOCTEXT("Aside", "Those at home who are fond of you put {0} materials by"), Aside), Teal); }
	if (bThing) { Tell(this, LOCTEXT("NewThing", "Something new stands in your cabin"), Amber); }

	const FName Trophy = GloamCabin::TrophyOf(Deed.Foe);
	if (!GloamCabin::MayTake(Hero.Data(), Trophy)) { return; }
	const FVector At = FGloamHomeHand::FreeNear(Mode, FVector(Deed.At.X, Deed.At.Y, 0.0) + FVector(-260.0, -260.0, 0.0), 80.f);
	AGloamErrandThing* Thing = FGloamHomeHand::Lay(Mode, GloamOwnRoom::TrophyMesh(Trophy), 110.f, At, 20.f);
	if (!Thing) { return; }
	Thing->SetReach(230.f);
	Thing->SetLight(Amber, 20.f, 600.f);
	Thing->SetVerb(FText::Format(LOCTEXT("TakeTrophy", "Take for your wall: {0}. Leaves the least find here"), GloamCabin::TrophyName(Trophy)));
	Thing->OnUsed.BindUObject(this, &UGloamHomeBelow::OnTrophy, Trophy);
}

void UGloamHomeBelow::OnTrophy(AGloamUsable* Thing, AGloamWizard* Wizard, FName Trophy)
{
	using namespace GloamHomeBelowLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = HeroWithHouse(this);
	if (!Mode || !Hero || !Thing || !GloamCabin::MayTake(Hero->Data(), Trophy)) { return; }
	// It costs one of the things that lie there: the least of them, and never a Storied one. Nothing left to give: filings.
	AGloamPickup* Least = nullptr;
	for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It)
	{
		AGloamPickup* Each = *It;
		if (!IsValid(Each) || !Each->GetItem().IsValid() || Each->GetItem().Rarity == EGloamRarity::Storied || FVector::Dist2D(Each->GetActorLocation(), Thing->GetActorLocation()) > LootReach) { continue; }
		if (!Least || GloamRarityRank(Each->GetItem().Rarity) < GloamRarityRank(Least->GetItem().Rarity)) { Least = Each; }
	}
	const int32 Price = GloamHome::FloorPay(Hero->Data()) / 2;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Least && !Hero->SpendFilings(Price))
	{
		if (Fx) { Fx->CueUi(EGloamCue::Denied); }
		Tell(this, FText::Format(LOCTEXT("TrophyPrice", "Nothing lies here to leave for it. Then it is {0} filings"), GloamRules::ShortNumber(Price)), Coral);
		return;
	}
	const FText Left = Least ? FText::Format(LOCTEXT("LeftItem", "{0} stays here for it"), FText::FromString(Least->GetItem().Name)) : FText::Format(LOCTEXT("LeftFilings", "{0} filings stay here for it"), GloamRules::ShortNumber(Price));
	if (Least) { Least->Destroy(); }
	Hero->Change([Trophy](FGloamHeroSave& Data) { return GloamCabin::Hang(Data, Trophy); });
	if (Fx)
	{
		Fx->Cue(EGloamCue::PickupStoried, Thing->GetActorLocation());
		Fx->Motes(EGloamMote::Glint, Thing->GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 24, 260.f, 0.6f);
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(GloamCabin::TrophyName(Trophy), Left); }
	FGloamHomeHand::Forget(*Mode, Thing);
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

// ---------------------------------------------------------------- What is shown and said

void UGloamHomeBelow::AddMarks(const UObject* WorldContext, TArray<FVector>& OutAt)
{
	const UGloamHomeBelow* Home = Get(WorldContext);
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const UGloamHero* Hero = HeroWithHouse(WorldContext);
	if (!Home || !Mode || !Hero || Mode->IsAtMooring() || !Mode->IsFloorReady()) { return; }
	OutAt.Append(Home->Shown);
	if (const AGloamUsable* Chest = Home->Best.Get(); Chest && Chest->CanUse()) { OutAt.Add(Chest->GetActorLocation()); }
	const FName Bird = GloamCabin::Picked(Hero->Data(), TEXT("BirdCage"));
	if (Bird == FName(TEXT("Chests")) && GloamChart::StepOf(FMath::Max(1, Mode->GetFloorInfo().Floor)) <= GloamHomeBelowLocal::BirdFloors)
	{
		for (const AGloamUsable* Chest : FGloamHomeHand::Chests(*Mode)) { if (Chest->CanUse() && Chest != Home->Best.Get()) { OutAt.Add(Chest->GetActorLocation()); } }
	}
	// Somebody in trouble is on the map from the moment the hero has seen the place.
	if (!Home->bPersonDone && Home->Person.IsValid())
	{
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const FIntPoint Cell = Info.WorldToCell(Home->Person->GetActorLocation());
		if (Info.InGrid(Cell) && Info.Seen.IsValidIndex(Info.ToIndex(Cell)) && Info.Seen[Info.ToIndex(Cell)]) { OutAt.Add(Home->Person->GetActorLocation()); }
	}
}

TArray<FText> UGloamHomeBelow::Truths(const FGloamHeroSave& Hero, int32 Floor, int32 Most)
{
	TArray<FText> Out;
	const EGloamRoad Road = GloamChart::RoadAt(Hero, Floor);
	const int32 Seed = Floor > 0 ? GloamRoadPick::PlannedFloor(Hero, Floor, Road) : 0;
	if (Seed == 0) { return Out; }
	const GloamForecast::FAsk Ask = GloamForecast::Of(Hero, Floor, Road);
	// Each is made by the same functions that make the floor, so it is true. The order goes by the floor: not always the same thing first.
	const EGloamEvent Event = GloamForecast::EventOf(Seed, Ask);
	const TArray<EGloamOmen> Omens = GloamForecast::OmensOf(Seed, Ask);
	if (GloamHomeBelowLocal::IsBossFloor(Floor)) { Out.Add(LOCTEXT("TruthBoss", "Somebody large waits there, and has heard of you.")); }
	else
	{
		const EGloamFoeKind Leader = GloamForecast::LeaderOf(Seed, Floor, Ask.Biome);
		if (Leader < EGloamFoeKind::Count) { Out.Add(FText::Format(LOCTEXT("TruthLeader", "More {0} than anything else."), GloamRules::Foe(Leader).Name)); }
		// The event may still ask for a place that is not there. That is rare, and then nothing at all happens: hence the wording.
		Out.Add(Event == EGloamEvent::None ? LOCTEXT("TruthNoEvent", "Nothing out of the ordinary. That is what she said.") : FText::Format(LOCTEXT("TruthEvent", "If there is room for it: {0}."), GloamRules::EventName(Event)));
	}
	for (const EGloamOmen One : Omens) { Out.Add(FText::Format(LOCTEXT("TruthOmen", "An omen: {0}."), GloamRules::OmenName(One))); }
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Seed), GloamHome::Mark(TEXT("TrueWord")))));
	for (int32 Index = Out.Num() - 1; Index > 0; --Index) { Out.Swap(Index, Rng.RandRange(0, Index)); }
	if (Out.Num() > Most) { Out.SetNum(FMath::Max(0, Most)); }
	return Out;
}

#undef LOCTEXT_NAMESPACE
