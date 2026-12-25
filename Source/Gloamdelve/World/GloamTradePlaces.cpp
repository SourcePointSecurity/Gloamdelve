#include "GloamTradePlaces.h"

#include "Gloamdelve.h"
#include "GloamDoors.h"
#include "GloamFloorBuilder.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Hero/GloamTradeHands.h"
#include "Rules/GloamFirsts.h"
#include "Rules/GloamKitchen.h"
#include "Rules/GloamParts.h"
#include "World/GloamTradeHelper.h"
#include "World/GloamTradesHand.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "GloamTradePlaces"

namespace GloamTradePlacesLocal
{
	constexpr double FromWall = 118.0;                  // cm from the middle of the cell towards the wall it leans on
	const FLinearColor Amber(1.f, 0.72f, 0.36f);

	struct FTradeColour { FName Trade; FLinearColor Colour; };
	FLinearColor ColourOf(FName Trade)
	{
		static const FTradeColour Table[] =
		{
			{ GloamTrades::Locks, FLinearColor(1.f, 0.62f, 0.22f) }, { GloamTrades::Salvaging, FLinearColor(0.95f, 0.36f, 0.18f) },
			{ GloamTrades::Fieldcraft, FLinearColor(0.45f, 0.95f, 0.45f) }, { GloamTrades::Listening, FLinearColor(0.55f, 0.65f, 1.f) },
			{ GloamTrades::Bargaining, FLinearColor(1.f, 0.88f, 0.42f) }, { GloamTrades::Wayfinding, FLinearColor(0.35f, 0.95f, 0.95f) }
		};
		for (const FTradeColour& One : Table) { if (One.Trade == Trade) { return One.Colour; } }
		return FLinearColor::White;
	}

	// Planned before the actor can exist, taken up by it a few ticks later. One floor at a time.
	struct FPlanned { TWeakObjectPtr<const UWorld> World; int32 Seed = 0; TArray<GloamTrades::FSpot> Spots; };
	FPlanned Waiting;

	bool IsBit(const FGloamTradesSave& Save, int32 Index) { return (Save.Worked & (1 << Index)) != 0; }
}

AGloamTradePlaces* AGloamTradePlaces::Find(const UObject* WorldContext) { return GloamFindOne<AGloamTradePlaces>(WorldContext); }

// ---------------------------------------------------------------- Putting them there

void AGloamTradePlaces::Plan(AGloamGameMode& InMode)
{
	using namespace GloamTradePlacesLocal;
	Waiting = FPlanned();
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&InMode);
	if (!FGloamTradesHand::HasPlace(InMode) || !Hero || !GloamFirsts::IsDue(&InMode, EGloamFirst::Trades, InMode.GetFloorInfo().Floor)) { return; }
	FGloamTradesHand::Born(*Hero);                         // before the places are dealt: they go by what he can do
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(InMode);
	const AGloamDoors* Doors = AGloamDoors::Find(&InMode);
	TSet<FIntPoint> Avoid, Locked;
	if (Doors)
	{
		const FGloamExtras& Extras = Doors->GetPlan();
		for (const FIntPoint& Cell : Extras.Keep) { Avoid.Add(Cell); }
		if (Floor.Rooms.IsValidIndex(Extras.RestRoom)) { Avoid.Append(Floor.Rooms[Extras.RestRoom].Cells); }
		if (Extras.Wing.IsValid()) { for (const int32 Room : Extras.Wing.Rooms) { if (Floor.Rooms.IsValidIndex(Room)) { Locked.Append(Floor.Rooms[Room].Cells); } } }
	}
	FGloamTradesHand::Barred(InMode, Avoid);
	GloamTrades::FGround Ground;
	Ground.Floor = Info.Floor;
	Ground.Seed = Info.Seed;
	Ground.Biome = GloamIndex(Info.Biome);
	Ground.bBoss = Info.bBossFloor;
	Ground.bSecret = Floor.Secrets.Num() > 0;
	Ground.bWide = GloamTrades::HasFarRooms(Floor, Locked);
	Hero->Change([&Ground](FGloamHeroSave& Data) { return GloamTrades::Arrive(Data.Trades, Ground); });

	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
	Waiting.World = InMode.GetWorld();
	Waiting.Seed = Info.Seed;
	Waiting.Spots = GloamTrades::Lay(Floor, Save.Places, Info.Seed, Avoid, Locked);
	// No furniture where they stand. The grid stays open: they lean on walls and block next to nothing.
	FGloamTradesHand::KeepFree(InMode, Planned(InMode));
}

TArray<FIntPoint> AGloamTradePlaces::Planned(const AGloamGameMode& InMode)
{
	using namespace GloamTradePlacesLocal;
	TArray<FIntPoint> Cells;
	const UWorld* Here = InMode.GetWorld();
	if (Waiting.World.Get() != Here || Waiting.Seed != InMode.GetFloorInfo().Seed) { return Cells; }
	for (const GloamTrades::FSpot& Spot : Waiting.Spots)
	{
		if (Spot.IsValid()) { Cells.Add(Spot.Cell); }
		if (Spot.Other.X >= 0) { Cells.Add(Spot.Other); }
	}
	return Cells;
}

void AGloamTradePlaces::Arrive(AGloamGameMode& InMode)
{
	using namespace GloamTradePlacesLocal;
	const UWorld* Here = InMode.GetWorld();
	if (Waiting.World.Get() != Here || Waiting.Seed != InMode.GetFloorInfo().Seed || Waiting.Spots.Num() == 0) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamTradePlaces* Me = InMode.GetWorld()->SpawnActor<AGloamTradePlaces>(AGloamTradePlaces::StaticClass(), FTransform::Identity, Params);
	if (Me) { Me->Mode = &InMode; Me->Build(); }
}

void AGloamTradePlaces::Build()
{
	using namespace GloamTradePlacesLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const GloamTrades::FSpot& Spot : Waiting.Spots)
	{
		// An empty one keeps its number: the bits of the save go by it.
		FPlace& One = Places.AddDefaulted_GetRef();
		One.Kind = GloamTrades::FindKind(Spot.Kind);
		One.Spot = Spot;
		if (!One.Kind) { static const GloamTrades::FKind Nothing; One.Kind = &Nothing; One.Spot.Cell = FIntPoint(-1, -1); }
	}
	Waiting = FPlanned();
	for (int32 Index = 0; Index < Places.Num(); ++Index)
	{
		FPlace& One = Places[Index];
		if (!One.Spot.IsValid()) { UE_LOG(LogGloam, Log, TEXT("Trades: no room for %s"), *One.Spot.Kind.ToString()); continue; }
		const FVector Wall(One.Spot.Wall.X, One.Spot.Wall.Y, 0.0);
		One.Front = Info.CellToWorld(One.Spot.Cell);
		One.At = One.Front + Wall * FromWall;
		if (One.Spot.Other.X >= 0) { One.Other = Info.CellToWorld(One.Spot.Other) + FVector(One.Spot.OtherWall.X, One.Spot.OtherWall.Y, 0.0) * FromWall; }
		Stand(Index);
	}
	UE_LOG(LogGloam, Log, TEXT("Trades: %d places on floor %d"), Places.Num(), Info.Floor);
}

void AGloamTradePlaces::Stand(int32 Index)
{
	using namespace GloamTradePlacesLocal;
	FPlace& One = Places[Index];
	const GloamTrades::FKind& Kind = *One.Kind;
	// It turns its front to the room.
	const FVector Wall(One.Spot.Wall.X, One.Spot.Wall.Y, 0.0);
	const float Yaw = Wall.IsZero() ? static_cast<float>((One.Spot.Cell.X * 37 + One.Spot.Cell.Y * 91) % 360) : static_cast<float>((-Wall).Rotation().Yaw);
	One.Body = Put(Kind.Mesh, One.At, Yaw, Kind.Scale);
	if (Kind.Id == TEXT("SentryGun"))
	{
		// Its head comes with the helper once it is turned round; until then a dark one looks at the floor.
		Put(TEXT("SM_MachTurretHead"), One.At + FVector(0.0, 0.0, 75.0), Yaw, FVector(1.3));
	}
	const bool bFlat = Kind.Stand == GloamTrades::EStand::Crack || Kind.Id == TEXT("HerbBed") || Kind.Id == TEXT("LeftNest") || Kind.Id == TEXT("SnaredBeast") || Kind.Id == TEXT("LostParcel");
	if (!bFlat) { MakeBlock(One.At + FVector(0.0, 0.0, 60.0), FVector(80.0, 80.0, 120.0), Yaw, false); }
	One.Handle = MakeHandle(One.At, Kind.Verb, 235.f);
	if (AGloamUsable* Thing = One.Handle.Get())
	{
		Thing->SetLight(ColourOf(Kind.Trade), 7.f, 330.f);
		Thing->OnUsed.BindUObject(this, &AGloamTradePlaces::OnUse, Index);
	}
	if (Kind.Stand == GloamTrades::EStand::Rope)
	{
		const FVector Far(One.Spot.OtherWall.X, One.Spot.OtherWall.Y, 0.0);
		Put(Kind.Mesh, One.Other, Far.IsZero() ? 0.f : static_cast<float>((-Far).Rotation().Yaw), Kind.Scale);
		One.OtherHandle = MakeHandle(One.Other, LOCTEXT("Climb", "Along the rope"), 235.f);
		if (AGloamUsable* Thing = One.OtherHandle.Get())
		{
			Thing->SetReady(false);                     // it is made fast at the other end
			Thing->OnUsed.BindUObject(this, &AGloamTradePlaces::OnRope, Index, true);
		}
	}
}

bool AGloamTradePlaces::IsWorked(int32 Index) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	return Hero && Mode && FGloamTradesHand::Of(*Hero).PlaceSeed == Mode->GetFloorInfo().Seed && GloamTradePlacesLocal::IsBit(FGloamTradesHand::Of(*Hero), Index);
}

void AGloamTradePlaces::Refresh()
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
	for (FPlace& One : Places)
	{
		AGloamUsable* Thing = One.Handle.Get();
		if (!Thing || One.bSpent) { continue; }
		const GloamTrades::FTrade* Trade = GloamTrades::Find(One.Kind->Trade);
		Thing->SetVerb(GloamTrades::MayWork(Save, *One.Kind) || !Trade ? One.Kind->Verb : FText::Format(LOCTEXT("Needs", "{0} (needs {1} {2})"), One.Kind->Verb, Trade->Name, One.Kind->Grade));
	}
}

// ---------------------------------------------------------------- Words

int32 AGloamTradePlaces::TollOf() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const float Share = Hero ? GloamTrades::PriceShare(FGloamTradesHand::Of(*Hero)) : 1.f;
	return Mode ? FMath::Max(1, FMath::RoundToInt32(6.f * (10.f + Mode->GetFloorInfo().Floor) * Share)) : 0;
}

bool AGloamTradePlaces::Describe(const AGloamWizard& Wizard, FSays& Out) const
{
	const FVector Here = Wizard.GetActorLocation();
	for (const FChoice& One : Choices)
	{
		const AGloamUsable* Thing = One.Handle.Get();
		if (Thing && Thing->CanUse() && FVector::DistSquared2D(Thing->GetActorLocation(), Here) < FMath::Square(double(Thing->GetReach())))
		{
			Out.Name = One.Name; Out.Gives = One.Says; Out.Colour = One.Colour;
			return true;
		}
	}
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return false; }
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
	for (const FPlace& One : Places)
	{
		const AGloamUsable* Thing = One.Handle.Get();
		if (!Thing || !Thing->CanUse() || One.bSpent || FVector::DistSquared2D(One.At, Here) >= FMath::Square(double(Thing->GetReach()))) { continue; }
		Out.Name = One.Kind->Name;
		Out.Gives = One.Kind->Id == TEXT("TollBox") ? FText::Format(LOCTEXT("Toll", "Costs {0} filings. A fifth more luck until the next hatch"), GloamRules::ShortNumber(TollOf())) : One.Kind->Gives;
		Out.Colour = GloamTradePlacesLocal::ColourOf(One.Kind->Trade);
		Out.Trade = One.Kind->Trade;
		const GloamTrades::FTrade* Trade = GloamTrades::Find(One.Kind->Trade);
		if (Trade)
		{
			const int32 Grade = GloamTrades::GradeOf(Save, Trade->Id);
			Out.Needs = One.Kind->Grade > Grade ? FText::Format(LOCTEXT("Lacks", "{0} {1} is needed. You have {2}"), Trade->Name, One.Kind->Grade, Grade)
				: FText::Format(LOCTEXT("Has", "{0} {1}"), Trade->Name, Grade);
		}
		return true;
	}
	return false;
}

void AGloamTradePlaces::AddMarks(const UObject* WorldContext, TArray<FVector>& Out)
{
	const AGloamTradePlaces* Me = Find(WorldContext);
	if (!Me || !Me->Mode) { return; }
	const FGloamFloorInfo& Info = Me->Mode->GetFloorInfo();
	for (const FVector& One : Me->Marks) { Out.Add(One); }
	if (Me->bMarkChests)
	{
		for (TActorIterator<AGloamUsable> It(Me->GetWorld()); It; ++It) { if (It->GetKind() == EGloamUsable::SeaChest && It->CanUse()) { Out.Add(It->GetActorLocation()); } }
	}
	// Wayfinding 1: cracks in walls, once he has seen the room before them.
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	if (!Hero || !GloamTrades::SeesCracks(FGloamTradesHand::Of(*Hero))) { return; }
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Me->Mode);
	for (int32 Index = 0; Index < Floor.Secrets.Num(); ++Index)
	{
		if (FGloamTradesHand::IsSecretOpen(*Me->Mode, Index)) { continue; }
		const FIntPoint Throat = Floor.Secrets[Index].Throat;
		for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
		{
			const FIntPoint Before = Throat + Way;
			if (Info.InGrid(Before) && Info.IsOpen(Before) && Info.Seen[Info.ToIndex(Before)]) { Out.Add(Info.CellToWorld(Throat)); break; }
		}
	}
}

FVector AGloamTradePlaces::HiddenThing(const FVector& Near) const
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
	for (int32 Index = 0; Index < Floor.Secrets.Num(); ++Index) { if (!FGloamTradesHand::IsSecretOpen(*Mode, Index)) { return Info.CellToWorld(Floor.Secrets[Index].Throat); } }
	FVector Best = FVector::ZeroVector;
	double Least = TNumericLimits<double>::Max();
	for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It)
	{
		if (It->GetKind() != EGloamUsable::SeaChest || !It->CanUse()) { continue; }
		const double Far = FVector::DistSquared2D(It->GetActorLocation(), Near);
		if (Far < Least) { Least = Far; Best = It->GetActorLocation(); }
	}
	return Best;
}

// ---------------------------------------------------------------- Hands on

void AGloamTradePlaces::OnUse(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	UGloamTradeHands* Hands = UGloamTradeHands::Get(this);
	if (!Wizard || !Hero || !Hands || Hands->IsWorking() || !Places.IsValidIndex(Index)) { return; }
	const GloamTrades::FKind& Kind = *Places[Index].Kind;
	if (Places[Index].bSpent)
	{
		if (Kind.Stand == GloamTrades::EStand::Rope) { OnRope(Thing, Wizard, Index, false); }
		return;
	}
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
	if (!GloamTrades::MayWork(Save, Kind))
	{
		const GloamTrades::FTrade* Trade = GloamTrades::Find(Kind.Trade);
		if (Trade) { Tell(FText::Format(LOCTEXT("TooHard", "{0} {1} is needed for this. You have {2}"), Trade->Name, Kind.Grade, GloamTrades::GradeOf(Save, Kind.Trade))); }
		if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::Denied); }
		return;
	}
	UGloamTradeHands::FWork Task;
	Task.Name = Kind.Name;
	Task.At = Places[Index].At;
	Task.Seconds = Kind.Seconds;
	Task.bLock = Kind.bLock;
	if (Kind.bLock) { Task.Lock = GloamLockFeel::Make(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), static_cast<uint32>(Index + 71))), Kind.Grade, GloamTrades::GradeOf(Save, Kind.Trade)); }
	Task.SecondTries = Kind.bLock && FGloamTradesHand::Gift(*Hero, TEXT("SecondTry")) ? 1 : 0;
	TWeakObjectPtr<AGloamTradePlaces> Me(this);
	Task.Then = [Me, Index](UGloamTradeHands::EEnd How) { if (Me.IsValid()) { Me->Work(Index, How == UGloamTradeHands::EEnd::Done); } };
	Hands->Begin(*Wizard, MoveTemp(Task));
}

void AGloamTradePlaces::Work(int32 Index, bool bGood)
{
	AGloamWizard* Wizard = GetHero();
	if (!Wizard || !Places.IsValidIndex(Index) || Places[Index].bSpent || !Places[Index].Spot.IsValid()) { return; }
	if (!bGood) { Fail(Index); return; }
	const FName Id = Places[Index].Kind->Id;
	if (Id == TEXT("StoppedLoom")) { OfferLoom(Index); return; }          // spent when he has chosen
	if (Id == TEXT("LostParcel")) { OfferParcel(Index); return; }
	if (Do(Index, *Wizard)) { Spend(Index, true); }
}

void AGloamTradePlaces::Fail(int32 Index)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FPlace& One = Places[Index];
	if (!Hero) { return; }
	if (!One.Kind->bAlarm && FGloamTradesHand::Gift(*Hero, TEXT("ForceLids")))
	{
		Tell(LOCTEXT("Force", "It jams. You put your shoulder to it, and it opens all the same"));
		if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::SmashWood, One.At, 0.7f); }
		if (AGloamWizard* Wizard = GetHero(); Wizard && Do(Index, *Wizard)) { Spend(Index, false); }
		return;
	}
	Spend(Index, false);
	if (!One.Kind->bAlarm)
	{
		Tell(LOCTEXT("Jammed", "The lock has jammed. It stays shut"));
		return;
	}
	if (FGloamTradesHand::Gift(*Hero, TEXT("StopTraps")))
	{
		Tell(LOCTEXT("Caught", "You catch the hammer of the alarm with your hand. Nobody has heard it"));
		return;
	}
	const int32 Came = FGloamTradesHand::WakeGroup(*Mode, One.At, 4200.f);
	Tell(Came > 0 ? FText::Format(LOCTEXT("Rang", "The alarm rings. {0} are on their way"), Came) : LOCTEXT("RangEmpty", "The alarm rings, and nobody is left to hear it"), FLinearColor(1.f, 0.4f, 0.3f));
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::Bell, One.At, 1.5f); Fx->Ring(One.At, 700.f, 0.6f, EGloamElement::Ember); }
}

void AGloamTradePlaces::Spend(int32 Index, bool bLearn)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Places.IsValidIndex(Index)) { return; }
	FPlace& One = Places[Index];
	One.bSpent = true;
	Hero->Change([Index](FGloamHeroSave& Data) { Data.Trades.Worked |= 1 << Index; return true; });
	if (AGloamUsable* Thing = One.Handle.Get())
	{
		const bool bGoesOn = One.Kind->Stand == GloamTrades::EStand::Rope && bLearn;
		Thing->SetReady(bGoesOn);
		if (!bGoesOn) { Thing->SetLight(FLinearColor::White, 0.f); }
	}
	if (UGloamFx* Fx = GetFx(); Fx && bLearn)
	{
		Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, 70.0), FVector::UpVector, 26, 260.f, 0.8f, 1.1f, GloamTradePlacesLocal::ColourOf(One.Kind->Trade));
	}
	if (bLearn) { FGloamTradesHand::Learn(*Mode, One.Kind->Trade, One.Kind->Points, false); }
	Lasts(Index);
	Refresh();
}

// ---------------------------------------------------------------- What they do

bool AGloamTradePlaces::Do(int32 Index, AGloamWizard& Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return false; }
	FPlace& One = Places[Index];
	const FName Id = One.Kind->Id;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
	const int32 Grade = GloamTrades::GradeOf(FGloamTradesHand::Of(*Hero), One.Kind->Trade);
	const int32 Seed = static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), static_cast<uint32>(Index + 501)));
	UGloamFx* Fx = GetFx();
	auto Pantry = [this, Hero, &Info, Seed](GloamKitchen::ESort Sort, int32 Count)
	{
		const TArray<FName> Got = GloamKitchen::Found(Sort, GloamIndex(Info.Biome), Seed, Count);
		Hero->Change([&Got](FGloamHeroSave& Data) { for (const FName Food : Got) { GloamKitchen::Put(Data.Trades, Food, 1); } return true; });
		TArray<FText> Names;
		for (const FName Food : Got) { if (const GloamKitchen::FFood* Row = GloamKitchen::FindFood(Food)) { Names.Add(Row->Name); } }
		Tell(FText::Format(LOCTEXT("Got", "Into the bag: {0}"), FText::Join(LOCTEXT("Comma", ", "), Names)));
	};

	// ---- Locks
	if (Id == TEXT("TinCabinet")) { FGloamExtrasHand::DropLoot(*Mode, One.Front, 1, 0.1f, EGloamRarity::Etched); }
	else if (Id == TEXT("WallSafe")) { FGloamTradesHand::Lens(*Mode, One.Front, 0.2f); }
	else if (Id == TEXT("SleepingAlarm")) { Tell(LOCTEXT("Silent", "The bell has no tongue any more. Whoever sleeps here sleeps deeper")); }
	else if (Id == TEXT("OfficeChest"))
	{
		FGloamExtrasHand::DropLoot(*Mode, One.Front, 1, 0.15f, EGloamRarity::Gilded);
		FGloamExtrasHand::DropLoot(*Mode, One.Front, 1, 0.15f, EGloamRarity::Etched);
		if (Fx) { Fx->Cue(EGloamCue::ChestOpen, One.At); }
	}
	else if (Id == TEXT("LockedCage"))
	{
		Hero->Change([](FGloamHeroSave& Data) { Data.Trades.Friends = FMath::Min(9, Data.Trades.Friends + 1); return true; });
		Mark(HiddenThing(One.At));
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(LOCTEXT("Prisoner", "The prisoner"), LOCTEXT("PrisonerSays", "I have marked it on your map. And I will find your fire, wherever you light it.")); }
	}
	else if (Id == TEXT("SentryGun")) { Tell(LOCTEXT("Gun", "It looks the other way now")); }
	// ---- Salvaging
	else if (Id == TEXT("SplitCrate") || Id == TEXT("FallenPump"))
	{
		const int32 Count = Id == TEXT("SplitCrate") ? 2 : Grade >= 1 ? 5 : 3;
		FGloamTradesHand::GiveParts(*Hero, Info.Biome, Count);
		Tell(FText::Format(LOCTEXT("PartsGot", "{0} x {1}"), Count, GloamParts::Name(GloamParts::OfRegion(Info.Biome))));
		if (Fx) { Fx->Cue(EGloamCue::SmashWood, One.At, 1.2f); }
	}
	else if (Id == TEXT("HummingCoil")) { Tell(LOCTEXT("Coil", "The wire hums in your coat: a quarter more gauge until the next hatch")); }
	else if (Id == TEXT("BrokenWalker")) { Tell(LOCTEXT("Walks", "It shakes, coughs, and stands beside you")); if (Fx) { Fx->Cue(EGloamCue::MachineBuild, One.At); } }
	// ---- Fieldcraft
	else if (Id == TEXT("HerbBed")) { Pantry(GloamKitchen::ESort::Herb, Grade >= 1 ? 3 : 2); }
	else if (Id == TEXT("FishTrap")) { Pantry(GloamKitchen::ESort::Fish, 2); }
	else if (Id == TEXT("LeftNest"))
	{
		Hero->Change([](FGloamHeroSave& Data) { GloamKitchen::Put(Data.Trades, TEXT("Mothdown"), 1); GloamKitchen::Put(Data.Trades, TEXT("HoneyWax"), 1); return true; });
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, One.Front);
		Tell(LOCTEXT("Nest", "Down and wax for the bag, and somebody's tonic"));
	}
	else if (Id == TEXT("LightComb"))
	{
		if (!Hero->Change([](FGloamHeroSave& Data) { return GloamKitchen::FillFlask(Data.Trades, TEXT("Calm")); }))
		{
			Hero->Change([](FGloamHeroSave& Data) { GloamKitchen::Put(Data.Trades, TEXT("HoneyWax"), 2); return true; });
			Tell(LOCTEXT("BeltFull", "All your flasks are full. The wax goes into the bag"));
		}
		else
		{
			if (Wizard.GetTonics() < FGloamTradesHand::Of(*Hero).Flasks.Num()) { Wizard.AddTonic(); }        // it needs a flask to be in
			Tell(LOCTEXT("Honey", "A honey flask on your belt. You drink it before the tonics"));
		}
	}
	else if (Id == TEXT("SnaredBeast"))
	{
		Tell(LOCTEXT("Freed", "It limps away. The others have seen it"));
		if (Fx) { Fx->Cue(EGloamCue::HoundBark, One.At, 1.3f); }
	}
	// ---- Listening
	else if (Id == TEXT("SpeakingTube"))
	{
		const TArray<int32> Count = FGloamTradesHand::CountRooms(*Mode);
		TArray<int32> Rooms;
		for (int32 Room = 0; Room < Count.Num(); ++Room) { if (Count[Room] > 0) { Rooms.Add(Room); } }
		if (Rooms.Num() == 0) { Tell(LOCTEXT("Breath", "Only your own breath comes back. Nobody is left on this floor")); return true; }
		Rooms.Sort([&Count](int32 A, int32 B) { return Count[A] > Count[B]; });
		TArray<FText> Numbers;
		for (int32 At = 0; At < FMath::Min(3, Rooms.Num()); ++At)
		{
			FGloamExtrasHand::ShowCells(*Mode, Floor.Rooms[Rooms[At]].Cells);
			Mark(Info.CellToWorld(Floor.Rooms[Rooms[At]].Centre));
			Numbers.Add(FText::AsNumber(Count[Rooms[At]]));
		}
		Tell(FText::Format(LOCTEXT("Heard", "The fullest rooms, by their voices: {0}"), FText::Join(LOCTEXT("Comma", ", "), Numbers)));
	}
	else if (Id == TEXT("HollowWall"))
	{
		const FVector At = HiddenThing(One.At);
		if (At.IsZero()) { Tell(LOCTEXT("Solid", "Solid. There is nothing left to find here")); }
		else { Mark(At); Tell(LOCTEXT("Knocked", "It answers from over there. It is on the map")); }
		if (Fx) { Fx->Cue(EGloamCue::SmashPot, One.At, 0.5f); }
	}
	else if (Id == TEXT("SleepTalker")) { Tell(LOCTEXT("Talked", "He counts chests in his sleep, and where they stand")); }
	else if (Id == TEXT("VoiceShell"))
	{
		FName Learned;
		Hero->Change([&Learned, Seed](FGloamHeroSave& Data) { Learned = GloamKitchen::Teach(Data.Trades, Seed); return !Learned.IsNone(); });
		const GloamKitchen::FMeal* Meal = GloamKitchen::FindMeal(Learned);
		const GloamKitchen::FFood* A = Meal ? GloamKitchen::FindFood(Meal->First) : nullptr;
		const GloamKitchen::FFood* B = Meal ? GloamKitchen::FindFood(GloamKitchen::SecondOf(Hero->Data().HeroSeed, Learned)) : nullptr;
		if (Meal && A && B) { Tell(FText::Format(LOCTEXT("Taught", "{0}: {1} and {2}, says the voice"), Meal->Name, A->Name, B->Name)); }
		else { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, One.Front); Tell(LOCTEXT("KnowsAll", "You know everything the voice knows. There is a tonic in the shell")); }
	}
	else if (Id == TEXT("OrdersPipe"))
	{
		// The fullest room whose people all sleep, away from him; and the furthest room that can take them.
		int32 From = INDEX_NONE, To = INDEX_NONE;
		TArray<AGloamFoe*> Who;
		for (int32 Room = 0; Room < Floor.Rooms.Num(); ++Room)
		{
			TArray<AGloamFoe*> Here = FGloamTradesHand::SleepersIn(*Mode, TSet<FIntPoint>(Floor.Rooms[Room].Cells));
			if (Here.Num() > Who.Num()) { Who = MoveTemp(Here); From = Room; }
		}
		if (From == INDEX_NONE) { Tell(LOCTEXT("NoOne", "Nobody answers. There is nobody left to send")); return true; }
		double Most = 0.0;
		const AGloamDoors* Doors = AGloamDoors::Find(this);
		for (int32 Room = 0; Room < Floor.Rooms.Num(); ++Room)
		{
			if (Room == From || Room == Floor.StartRoom || Floor.Rooms[Room].Cells.Num() < 6 || (Doors && (Doors->GetPlan().RestRoom == Room || Doors->GetPlan().Wing.Rooms.Contains(Room)))) { continue; }
			const FVector There = Info.CellToWorld(Floor.Rooms[Room].Centre);
			const double Far = FMath::Min(FVector::Dist2D(There, Wizard.GetActorLocation()), 0.7 * FVector::Dist2D(There, Info.CellToWorld(Info.Exit)) + 0.3 * FVector::Dist2D(There, Wizard.GetActorLocation()));
			if (Far > Most) { Most = Far; To = Room; }
		}
		const int32 Moved = To == INDEX_NONE ? 0 : FGloamTradesHand::Shift(*Mode, Who, To, Seed);
		if (Moved > 0) { Mark(Info.CellToWorld(Floor.Rooms[From].Centre)); }
		Tell(Moved > 0 ? FText::Format(LOCTEXT("Sent", "{0} get up, grumble, and march off. Their room is on your map, and empty"), Moved) : LOCTEXT("Stay", "They have heard you, and stay in bed"));
	}
	// ---- Bargaining
	else if (Id == TEXT("TollBox"))
	{
		const int32 Price = TollOf();
		if (!Hero->SpendFilings(Price)) { Tell(FText::Format(LOCTEXT("TollShort", "The toll is {0} filings"), GloamRules::ShortNumber(Price))); if (Fx) { Fx->CueUi(EGloamCue::Denied); } return false; }
		Tell(LOCTEXT("Luck", "Paid, and stamped. A fifth more luck until the next hatch"));
		if (Fx) { Fx->Cue(EGloamCue::Filings, One.At); }
	}
	else if (Id == TEXT("SwapStone"))
	{
		int32 Cell = INDEX_NONE;
		const TArray<FGloamItem>& Pack = Hero->Data().Pack;
		for (int32 At = 0; At < Pack.Num(); ++At)
		{
			if (!Pack[At].IsValid() || Pack[At].bLocked) { continue; }
			if (Cell == INDEX_NONE || GloamRarityRank(Pack[At].Rarity) < GloamRarityRank(Pack[Cell].Rarity)
				|| (Pack[At].Rarity == Pack[Cell].Rarity && Pack[At].ItemLevel < Pack[Cell].ItemLevel)) { Cell = At; }
		}
		const FGloamItem Given = Cell == INDEX_NONE ? FGloamItem() : Hero->TakeFromPack(Cell);
		if (!Given.IsValid()) { Tell(LOCTEXT("NothingToSwap", "You have nothing in the pack that you could leave here")); return false; }
		FGloamExtrasHand::DropExact(*Mode, One.Front, Given.Rarity);
		Tell(FText::Format(LOCTEXT("Swapped", "You leave {0}. When you look again, something else lies there"), FText::FromString(Given.Name)));
	}
	else if (Id == TEXT("DebtLedger"))
	{
		const int32 Count = 25 * (6 + Info.Floor);
		Hero->AddFilings(Count);
		Tell(FText::Format(LOCTEXT("Ledger", "An honest mistake in your favor: {0} filings"), GloamRules::ShortNumber(Count)));
		if (Fx) { Fx->Cue(EGloamCue::PageRustle, One.At); }
	}
	else if (Id == TEXT("TiredGuard"))
	{
		AGloamFoe* Elite = FGloamTradesHand::NearestSleeper(*Mode, One.At, 100000.f, true);
		if (!Elite)
		{
			Tell(LOCTEXT("NoElite", "All his betters are awake or gone already. He gives you his own purse"));
			Hero->AddFilings(10 * (6 + Info.Floor));
			return true;
		}
		if (!FGloamTradesHand::PayParts(*Hero, Info.Biome, 1))
		{
			Tell(FText::Format(LOCTEXT("GuardShort", "He wants one of these: {0}"), GloamParts::Name(GloamParts::OfRegion(Info.Biome))));
			if (Fx) { Fx->CueUi(EGloamCue::Denied); }
			return false;
		}
		const FVector There = Elite->GetActorLocation();
		Tell(FText::Format(LOCTEXT("WentHome", "{0} goes home tonight, and leaves what he carried"), Elite->GetFoeName()));
		FGloamExtrasHand::DropLoot(*Mode, FVector(There.X, There.Y, 0.0), 2, 0.2f, EGloamRarity::Etched);
		Mark(FVector(There.X, There.Y, 0.0));
		if (Fx) { Fx->Motes(EGloamMote::Smoke, There, FVector::UpVector, 24, 160.f, 1.f, 2.f); }
		Elite->Destroy();
	}
	// ---- Wayfinding
	else if (Id == TEXT("ChalkSign"))
	{
		const TArray<int32> Steps = GloamLayouts::Distances(Floor, Info.Exit);
		TArray<FIntPoint> Cells;
		FIntPoint At = One.Spot.Cell;
		for (int32 Go = 0; Go < 400 && Info.InGrid(At) && Steps[Info.ToIndex(At)] > 0; ++Go)
		{
			Cells.Add(At);
			FIntPoint Next = At;
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
			{
				const FIntPoint There = At + Way;
				if (Info.InGrid(There) && Steps[Info.ToIndex(There)] != INDEX_NONE && Steps[Info.ToIndex(There)] < Steps[Info.ToIndex(Next)]) { Next = There; }
			}
			if (Next == At) { break; }
			At = Next;
		}
		Cells.Add(Info.Exit);
		FGloamExtrasHand::ShowCells(*Mode, Cells);
		Tell(LOCTEXT("Chalk", "An arrow, a fish, a hand: the way to the hatch"));
	}
	else if (Id == TEXT("SurveyStone"))
	{
		TArray<FIntPoint> Cells;
		for (int32 X = -12; X <= 12; ++X) { for (int32 Y = -12; Y <= 12; ++Y) { const FIntPoint Cell = One.Spot.Cell + FIntPoint(X, Y); if (X * X + Y * Y <= 144 && Info.InGrid(Cell) && Info.IsOpen(Cell)) { Cells.Add(Cell); } } }
		FGloamExtrasHand::ShowCells(*Mode, Cells);
		Tell(LOCTEXT("Survey", "Twelve cells round about are on the map"));
	}
	else if (Id == TEXT("CrackedWall"))
	{
		if (!FGloamTradesHand::OpenSecret(*Mode, One.Spot.Secret)) { Tell(LOCTEXT("OpenAlready", "It stands open already")); }
	}
	else if (Id == TEXT("OldRope")) { Tell(LOCTEXT("Rope", "The rope holds. From now on it goes there and back")); if (Fx) { Fx->Cue(EGloamCue::AnchorHit, One.At, 1.3f); } }
	return true;
}

void AGloamTradePlaces::Lasts(int32 Index)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	UGloamTradeHands* Hands = UGloamTradeHands::Get(this);
	if (!Hero || !Hands) { return; }
	const FPlace& One = Places[Index];
	const FName Id = One.Kind->Id;
	auto Boon = [Hero](EGloamStat Stat, float Value) { FGloamAffix Line; Line.Stat = Stat; Line.Value = Value; Hero->AddBoon(Line); };
	if (Id == TEXT("SleepingAlarm")) { Hands->SetQuiet(true); }
	else if (Id == TEXT("HummingCoil")) { Boon(EGloamStat::ManaRegen, 0.25f); }
	else if (Id == TEXT("TollBox")) { Boon(EGloamStat::Luck, 0.2f); }
	else if (Id == TEXT("SentryGun")) { AGloamTradeHelper::Raise(*Mode, One.At, false); }
	else if (Id == TEXT("BrokenWalker"))
	{
		AGloamTradeHelper::Raise(*Mode, One.Front, true);
		if (UStaticMeshComponent* Body = One.Body.Get()) { Body->SetVisibility(false, true); }
	}
	else if (Id == TEXT("SleepTalker")) { bMarkChests = true; }
	else if (Id == TEXT("SnaredBeast"))
	{
		if (UStaticMeshComponent* Body = One.Body.Get()) { Body->SetVisibility(false, true); }
		for (const TWeakObjectPtr<AGloamFoe>& Entry : TArray<TWeakObjectPtr<AGloamFoe>>(Mode->GetFoes()))
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && !Foe->IsAwake() && !Foe->IsBoss() && FGloamTradesHand::IsAnimal(Foe->GetKind())) { Hands->Calm(*Foe, 0.f); }
		}
	}
	else if (Id == TEXT("OldRope"))
	{
		if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(true); Thing->SetVerb(LOCTEXT("Climb", "Along the rope")); }
		if (AGloamUsable* Thing = One.OtherHandle.Get()) { Thing->SetReady(true); Thing->SetLight(GloamTradePlacesLocal::ColourOf(One.Kind->Trade), 7.f, 330.f); }
	}
}

void AGloamTradePlaces::OnRope(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index, bool bBack)
{
	if (!Wizard || !Places.IsValidIndex(Index)) { return; }
	if (!Wizard->MayCallHome()) { Tell(LOCTEXT("RopeNotNow", "Not with somebody awake near by")); return; }
	const FPlace& One = Places[Index];
	const FVector To = bBack ? One.Front : Mode->GetFloorInfo().CellToWorld(One.Spot.Other);
	FVector Spot;
	if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(To, Wizard->GetSimpleCollisionRadius() + 12.f, Spot)) { return; }
	Spot.Z = Wizard->GetActorLocation().Z;
	Mode->DimLights(0.1f, 0.5f);
	if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Dust, Wizard->GetActorLocation(), FVector::UpVector, 20, 200.f, 0.8f, 1.6f); Fx->Cue(EGloamCue::HookThrow, Spot); }
	Wizard->TeleportTo(Spot, Wizard->GetActorRotation(), false, true);
	FGloamTradesHand::Safe(*Wizard, 0.6f);
}

// ---------------------------------------------------------------- Choices that lie on the ground

TArray<FGloamItem> AGloamTradePlaces::LoomItems() const
{
	// From the floor alone: whoever loads again sees the same three.
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x100Du)));
	TArray<FGloamItem> Out;
	FGloamFindPlace Where;
	Where.Region = Info.Biome;
	for (int32 Go = 0; Go < 24 && Out.Num() < 3; ++Go)
	{
		const EGloamRarity Rarity = Rng.FRand() < 0.4f ? EGloamRarity::Gilded : EGloamRarity::Etched;
		const FGloamItem One = GloamRules::RollItem(Rng, FMath::Max(1, Info.Floor), Rarity, EGloamSlot::None, Hero ? Hero->HeroClass() : EGloamHeroClass::Count, &Where);
		// Three different things, not three hats.
		if (One.IsValid() && !Out.ContainsByPredicate([&One](const FGloamItem& Other) { return Other.Base == One.Base; })) { Out.Add(One); }
	}
	return Out;
}

void AGloamTradePlaces::OfferLoom(int32 Index)
{
	if (Choices.Num() > 0) { return; }
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	ChoiceOf = Index;
	const TArray<FGloamItem> Items = LoomItems();
	const FVector Middle = Places[Index].Front;
	const FVector Out = (Middle - Places[Index].At).GetSafeNormal2D();
	const FVector Side(-Out.Y, Out.X, 0.0);
	for (int32 Which = 0; Which < Items.Num(); ++Which)
	{
		FChoice& One = Choices.AddDefaulted_GetRef();
		const FVector At = Mode->ClampToFloor(Middle, Middle + Side * (Which - 1) * 170.0 + Out * 60.0);
		One.Handle = MakeHandle(At, LOCTEXT("TakeThis", "Take this one"), 105.f);
		One.Name = FText::FromString(Items[Which].Name);
		One.Colour = GloamRarityColour(Items[Which].Rarity);
		TArray<FText> Lines;
		for (const FGloamAffix& Line : GloamRules::BaseStats(Items[Which])) { Lines.Add(GloamRules::StatLineFor(Line, Hero ? Hero->HeroClass() : EGloamHeroClass::Count)); }
		for (const FGloamAffix& Line : Items[Which].Affixes) { Lines.Add(GloamRules::StatLineFor(Line, Hero ? Hero->HeroClass() : EGloamHeroClass::Count)); }
		One.Says = FText::Join(LOCTEXT("Comma", ", "), Lines);
		if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetLight(One.Colour, 14.f, 260.f); Thing->OnUsed.BindUObject(this, &AGloamTradePlaces::OnChoice, Index, Which); }
	}
	if (AGloamUsable* Thing = Places[Index].Handle.Get()) { Thing->SetReady(false); }
	Tell(LOCTEXT("Loom", "Three pieces hang in it. The rest falls apart when you take one"));
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::MachineFold, Places[Index].At); }
}

void AGloamTradePlaces::OfferParcel(int32 Index)
{
	if (Choices.Num() > 0) { return; }
	ChoiceOf = Index;
	const FVector Middle = Places[Index].Front;
	const FVector Out = (Middle - Places[Index].At).GetSafeNormal2D();
	const FVector Side(-Out.Y, Out.X, 0.0);
	const FText Names[2] = { LOCTEXT("OpenIt", "Open it"), LOCTEXT("KeepIt", "Keep it for its owner") };
	const FText Says[2] = { LOCTEXT("OpenSays", "One thing, now, Etched at least"), LOCTEXT("KeepSays", "Its owner finds your next fire, with something Gilded") };
	for (int32 Which = 0; Which < 2; ++Which)
	{
		FChoice& One = Choices.AddDefaulted_GetRef();
		const FVector At = Mode->ClampToFloor(Middle, Middle + Side * (Which == 0 ? -110.0 : 110.0) + Out * 40.0);
		One.Handle = MakeHandle(At, Names[Which], 105.f);
		One.Name = Names[Which];
		One.Says = Says[Which];
		One.Colour = GloamTradePlacesLocal::Amber;
		if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetLight(One.Colour, 10.f, 240.f); Thing->OnUsed.BindUObject(this, &AGloamTradePlaces::OnChoice, Index, Which); }
	}
	if (AGloamUsable* Thing = Places[Index].Handle.Get()) { Thing->SetReady(false); }
}

void AGloamTradePlaces::OnChoice(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index, int32 Which)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || ChoiceOf != Index || !Places.IsValidIndex(Index)) { return; }
	if (Places[Index].Kind->Id == TEXT("StoppedLoom"))
	{
		const TArray<FGloamItem> Items = LoomItems();
		if (!Items.IsValidIndex(Which)) { return; }
		FGloamItem Taken = Items[Which];
		Taken.Id = FGuid::NewGuid();
		Mode->DropItem(Taken, Places[Index].Front);
	}
	else if (Which == 0) { FGloamExtrasHand::DropLoot(*Mode, Places[Index].Front, 1, 0.1f, EGloamRarity::Etched); }
	else
	{
		Hero->Change([](FGloamHeroSave& Data) { Data.Trades.Friends = FMath::Min(9, Data.Trades.Friends + 1); return true; });
		Tell(LOCTEXT("Owner", "Somebody will be glad, and will want to say so"));
	}
	EndChoice();
	Spend(Index, true);
}

void AGloamTradePlaces::EndChoice()
{
	for (const FChoice& One : Choices) { if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(false); Thing->SetLight(FLinearColor::White, 0.f); } }
	Choices.Reset();
	ChoiceOf = INDEX_NONE;
}

// ---------------------------------------------------------------- Every frame

void AGloamTradePlaces::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady() || FGloamExtrasHand::IsReopening(*Mode)) { return; }
	if (!bStarted)
	{
		// The first frame of play, also of a floor that he comes back to: what was done stays done.
		bStarted = true;
		for (int32 Index = 0; Index < Places.Num(); ++Index)
		{
			if (!Places[Index].Spot.IsValid() || !IsWorked(Index)) { continue; }
			Places[Index].bSpent = true;
			if (AGloamUsable* Thing = Places[Index].Handle.Get()) { Thing->SetReady(false); Thing->SetLight(FLinearColor::White, 0.f); }
			Lasts(Index);
		}
		Refresh();
	}
	LookClock -= DeltaTime;
	if (LookClock > 0.f) { return; }
	LookClock = 0.5f;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamWizard* Wizard = GetHero();
	if (!Hero || !Wizard) { return; }
	int32 Sum = 0;
	for (const TPair<FName, int32>& Each : FGloamTradesHand::Of(*Hero).Learned) { Sum += Each.Value; }
	if (Sum != KnownPoints) { KnownPoints = Sum; Refresh(); }
	// A mark goes when he has been there.
	Marks.RemoveAll([Wizard](const FVector& At) { return FVector::DistSquared2D(At, Wizard->GetActorLocation()) < FMath::Square(420.0); });
}

#undef LOCTEXT_NAMESPACE
