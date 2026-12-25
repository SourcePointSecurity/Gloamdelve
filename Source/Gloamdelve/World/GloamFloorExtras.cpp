#include "GloamFloorExtras.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamDoors.h"
#include "GloamFloorBuilder.h"
#include "GloamFloorKeeper.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamNavBounds.h"
#include "GloamPickup.h"
#include "GloamRestRooms.h"
#include "World/GloamCamp.h"
#include "GloamRootwell.h"
#include "GloamRules.h"
#include "GloamSideDelves.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamBarge.h"
#include "World/GloamDailyDive.h"
#include "World/GloamWaters.h"
#include "World/GloamSunkRules.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

#if __has_include("GloamRecipes.h")
#include "GloamRecipes.h"
#define GLOAM_HAS_RECIPES 1
#else
#define GLOAM_HAS_RECIPES 0
#endif

#if __has_include("World/GloamForecast.h")
#include "World/GloamForecast.h"
#endif
#if __has_include("Rules/GloamFloorMenu.h")
#include "Rules/GloamFloorMenu.h"
#define GLOAM_HAS_FLOOR_MENU 1
#else
#define GLOAM_HAS_FLOOR_MENU 0
#endif

namespace GloamFloorExtrasLocal
{
	const FLinearColor Amber(1.f, 0.72f, 0.36f);
	constexpr float ViewSlope = 1.28f;                  // tangent of the camera's pitch, as in GloamFloorBuilder

	// What the hatches have put off for a later floor (r5-hatches: FGloamWaysSave::Waiting). Nothing as long as they are not joined.
	template <typename THero>
	TArray<FName> DueFor(const THero& Data)
	{
		if constexpr (requires { Data.Ways.Waiting; }) { return Data.Ways.Waiting; }
		else { return TArray<FName>(); }
	}

	// Which extras this floor asks for. With the floor menu of 5-A2 in the game the menu decides about wing and side delve.
	FGloamExtraWish WishFor(const FGloamFloorInfo& Info, const UGloamHero* Hero)
	{
		FGloamExtraWish Wish = GloamWings::Roll(Info.Seed, Info.Floor, Info.Style, 1.f);
#if GLOAM_HAS_FLOOR_MENU
		static const bool bSaid = []()
		{
			GloamFloorMenu::Open(TEXT("SideDelve"));
			GloamFloorMenu::Open(TEXT("LockedWing"));
			return true;
		}();
		if (bSaid && Wish.bDoors)                       // false on floors that get nothing at all
		{
			const GloamFloorMenu::FMenu Menu = GloamFloorMenu::Deal(Info.Floor, Info.Seed, Hero ? DueFor(Hero->Data()) : TArray<FName>());
			Wish.bWing = Menu.Has(TEXT("LockedWing"));
			Wish.bSide = Menu.Has(TEXT("SideDelve"));
			Wish.bShortCut = Wish.bShortCut && !Wish.bWing;
		}
#endif
		return Wish;
	}

	int32 ToBits(const FGloamExtraWish& Wish) { return (Wish.bDoors ? 1 : 0) | (Wish.bWing ? 2 : 0) | (Wish.bShortCut ? 4 : 0) | (Wish.bRest ? 8 : 0) | (Wish.bSide ? 16 : 0); }
	void FromBits(int32 Bits, FGloamExtraWish& Wish)
	{
		Wish.bDoors = (Bits & 1) != 0;
		Wish.bWing = (Bits & 2) != 0;
		Wish.bShortCut = (Bits & 4) != 0;
		Wish.bRest = (Bits & 8) != 0;
		Wish.bSide = (Bits & 16) != 0;
	}
}

// ---------------------------------------------------------------- Making a floor

template <typename TMode>
void FGloamExtrasHand::FillCup(TMode& Mode, int32 Seed)
{
	if constexpr (requires { Mode.Cup.Fill(Seed); }) { Mode.Cup.Fill(Seed); }
}

bool FGloamExtrasHand::MakeSide(AGloamGameMode& Mode)
{
	UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode);
	if (!Sides) { return false; }
	const FGloamSidePlan* Plan = Sides->Begins(Mode.LoadFloor);
	if (!Plan) { return false; }

	Mode.BuildBegan = FPlatformTime::Seconds();
	Mode.EventRng.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Plan->Seed), 0xE7u)));
	Mode.LootRng.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Plan->Seed), 0x10u)));
	FillCup(Mode, Plan->Seed);
	Mode.Layout = Plan->Layout;
	// Depth, region, tide and omens are those of the floor above; events, roads and secrets stay up there.
	const FGloamFloorInfo& Above = Sides->Above();
	FGloamFloorInfo& Info = Mode.Info;
	Info = FGloamFloorInfo();
	Info.Floor = Above.Floor;
	Info.Biome = Above.Biome;
	Info.Tide = Above.Tide;
	Info.Omens = Above.Omens;
	Info.Seed = Plan->Seed;
	Info.Style = Plan->Layout.Style;
	Info.Width = Plan->Layout.Width;
	Info.Height = Plan->Layout.Height;
	Info.Cells = Plan->Layout.Cells;
	Info.Seen.Init(false, Info.Cells.Num());
	Info.Start = Plan->Layout.Start;
	Info.Exit = Plan->Layout.Exit;
	Mode.Flow.Load(Info);
	for (const FGloamSideMark& Mark : Plan->Marks) { if (GloamSidePlans::IsSolid(Mark.What) && Mark.What != EGloamSideMark::Prize && Mark.What != EGloamSideMark::Chest) { Mode.Flow.BlockCell(Mark.Cell); } }
	if (Mode.Builder)
	{
		Mode.Builder->Begin(Mode.Layout, Info, false);
		TSet<FIntPoint>& Taken = Mode.Builder->Taken;
		for (const FGloamSideMark& Mark : Plan->Marks) { Taken.Add(Mark.Cell); }
		for (const FGloamSideGate& Gate : Plan->Gates) { Taken.Add(Gate.A); Taken.Add(Gate.B); }
		Taken.Append(Plan->Panes);
		Taken.Append(Plan->Deck);
	}
	return true;
}

template <typename TMode>
TArray<int32> FGloamExtrasHand::LoudRooms(const TMode& Mode, int32& OutSight)
{
	TArray<int32> Out;
#if GLOAM_HAS_RECIPES
	if constexpr (requires { Mode.Recipes; Mode.Sight.Room; })
	{
		OutSight = Mode.Sight.Id.IsNone() ? INDEX_NONE : Mode.Sight.Room;
		for (int32 Room = 0; Room < Mode.Recipes.Num(); ++Room)
		{
			const FGloamRoomRecipe& Recipe = Mode.Recipes[Room];
			bool bLoud = GloamRecipes::IsPiece(Recipe.Of(EGloamRoomPart::Middle)) || GloamRecipes::IsWet(Recipe);
			for (const EGloamRoomPart Place : { EGloamRoomPart::Middle, EGloamRoomPart::Ground, EGloamRoomPart::State })
			{
				const FGloamRecipeRow* Row = GloamRecipes::Find(Place, Recipe.Of(Place));
				bLoud = bLoud || (Row && Row->bLoud);
			}
			if (bLoud) { Out.Add(Room); }
		}
	}
#endif
	return Out;
}

template <typename TMode>
void FGloamExtrasHand::Quieten(TMode& Mode, int32 Room)
{
#if GLOAM_HAS_RECIPES
	if constexpr (requires { Mode.Recipes; Mode.Sight.Room; })
	{
		if (!Mode.Recipes.IsValidIndex(Room)) { return; }
		FGloamRoomRecipe& Recipe = Mode.Recipes[Room];
		const FName Middle = Recipe.Of(EGloamRoomPart::Middle);
		const FGloamRecipeRow* Row = GloamRecipes::Find(EGloamRoomPart::Middle, Middle);
		if (Row && (Row->bLoud || GloamRecipes::IsPiece(Middle))) { Recipe.Put(EGloamRoomPart::Middle, FName(TEXT("Bare"))); }
		if (!Recipe.Of(EGloamRoomPart::Ground).IsNone()) { Recipe.Put(EGloamRoomPart::Ground, FName(TEXT("Dry"))); }
		if (!Recipe.Of(EGloamRoomPart::State).IsNone()) { Recipe.Put(EGloamRoomPart::State, FName(TEXT("Fresh"))); }
		Recipe.Put(EGloamRoomPart::Meet, FName());
	}
#endif
}

void FGloamExtrasHand::Plan(AGloamGameMode& Mode)
{
	using namespace GloamFloorExtrasLocal;
	const FGloamFloorInfo& Info = Mode.Info;
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
	const UGloamDailyDive* Daily = UGloamDailyDive::Get(&Mode);
	if (!Game || Game->IsLent() || (Daily && Daily->IsOn()) || Info.bBossFloor || Info.IsMooring() || Info.Below.HasOwnPlan()) { return; }

	FGloamExtraWish Wish = WishFor(Info, UGloamGameInstance::HeroOf(&Mode));
	// A floor that comes back gets what it had, whatever the menu would say today.
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (Keeper && Keeper->Pending)
	{
		const GloamFloorCodec::FRow Row = Keeper->Pending->Floor.Row("Extras", 0);
		FromBits(Row.Int32("Wish"), Wish);
	}
	else if (UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode)) { Sides->ShapeWish(Wish); }          // the console
	Wish.bEvent = Info.EventCell.X >= 0;
	Wish.bLamps = Info.Event == EGloamEvent::LampVigil || Info.Event == EGloamEvent::Cartographer;
	Wish.Loud = LoudRooms(Mode, Wish.NoRest);
	GloamSunk::AddLoud(Mode.Layout, Info, Wish.Loud);      // no fire under water
	if (UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode)) { Sides->Made(Mode, Keeper && Keeper->Pending); }
	const double Began = FPlatformTime::Seconds();
	FGloamExtras Extras = GloamWings::Make(GloamWaters::Firm(Mode.Layout), Wish, Info.Seed);      // where a machine may take the way, nothing is locked by it
	if (Extras.RestRoom != INDEX_NONE) { Quieten(Mode, Extras.RestRoom); }
	UE_LOG(LogGloam, Log, TEXT("Floor %d: %d doors, wing of %d rooms, %s, %s, %s, planned in %.1f ms"), Info.Floor, Extras.Doors.Num(), Extras.Wing.Rooms.Num(),
		Extras.ShortCut() ? TEXT("a short cut") : TEXT("no short cut"), Extras.RestRoom != INDEX_NONE ? TEXT("a rest room") : TEXT("no rest room"),
		Extras.SideRoom != INDEX_NONE ? TEXT("a side delve") : TEXT("no side delve"), (FPlatformTime::Seconds() - Began) * 1000.0);
	AGloamDoors::Arrive(Mode, MoveTemp(Extras), ToBits(Wish));
}

void FGloamExtrasHand::Keep(AGloamGameMode& Mode)
{
	const AGloamDoors* Doors = AGloamDoors::Find(&Mode);
	if (!Doors || !Mode.Builder) { return; }
	const FGloamExtras& Extras = Doors->GetPlan();
	Mode.Builder->Taken.Append(Extras.Keep);
	// Known before the furniture goes in, so that the way round them stays open.
	if (Extras.RestRoom != INDEX_NONE) { Mode.Flow.BlockCell(Extras.RestCell); }
	if (Extras.SideRoom != INDEX_NONE) { Mode.Flow.BlockCell(Extras.SideCell); }
	if (Extras.Wing.IsValid() && (Extras.Wing.Key != EGloamWingKey::CarriedByElite || IsReopening(Mode))) { Mode.Flow.BlockCell(Extras.Wing.KeyCell); }
}

TArray<int32> FGloamExtrasHand::BusyRooms(const AGloamGameMode& Mode)
{
	int32 OfSight = INDEX_NONE;
	TArray<int32> Out = LoudRooms(Mode, OfSight);
	if (OfSight != INDEX_NONE) { Out.AddUnique(OfSight); }
	return Out;
}

TArray<int32> FGloamExtrasHand::MiddleRooms(const AGloamGameMode& Mode)
{
	TArray<int32> Out = BusyRooms(Mode);
	Out.RemoveAll([&Mode](int32 Room)
	{
		if (!Mode.Recipes.IsValidIndex(Room) || (!Mode.Sight.Id.IsNone() && Mode.Sight.Room == Room) || GloamRecipes::IsWet(Mode.Recipes[Room])) { return true; }
		for (const EGloamRoomPart Place : { EGloamRoomPart::Ground, EGloamRoomPart::State })
		{
			const FGloamRecipeRow* Row = GloamRecipes::Find(Place, Mode.Recipes[Room].Of(Place));
			if (Row && Row->bLoud) { return true; }
		}
		return false;
	});
	return Out;
}

bool FGloamExtrasHand::DressSide(AGloamGameMode& Mode)
{
	UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode);
	if (!Sides || !Sides->IsBuilding()) { return false; }
	Mode.SpawnHelpers();
	Sides->Dress(Mode);
	if (Mode.Bounds && Mode.Builder) { Mode.Bounds->SetFloorBox(Mode.Builder->GetFloorBox()); }
	UE_LOG(LogGloam, Log, TEXT("Side delve %s, seed %d, %d x %d cells, built in %.0f ms"), GloamSidePlans::Row(Sides->GetPlan().Kind).Id, Mode.Info.Seed, Mode.Info.Width, Mode.Info.Height,
		(FPlatformTime::Seconds() - Mode.BuildBegan) * 1000.0);
	return true;
}

void FGloamExtrasHand::Dress(AGloamGameMode& Mode)
{
	AGloamDoors* Doors = AGloamDoors::Find(&Mode);
	if (!Doors) { return; }
	const FGloamExtras& Extras = Doors->GetPlan();
	Doors->Dress();
	// The chests of a kept floor come back with it.
	if (Extras.Wing.IsValid() && !IsReopening(Mode)) { Mode.PlaceChest(Mode.Info.CellToWorld(Extras.Wing.Prize), 3, EGloamRarity::Gilded); }
	if (Extras.RestRoom != INDEX_NONE) { AGloamCamp::Arrive(Mode, Extras); }
	if (Extras.SideRoom != INDEX_NONE) { AGloamSideDoor::Arrive(Mode, Extras); }
	Mode.Flow.FlowFrom(Mode.Info.Start);
}

bool FGloamExtrasHand::QueueSide(AGloamGameMode& Mode)
{
	UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode);
	if (!Sides || !Sides->IsBuilding()) { return false; }
	Mode.Waiting.Empty();
	Sides->QueueFoes(Mode);
	return true;
}

bool FGloamExtrasHand::IsQuiet(const AGloamGameMode& Mode, int32 Room)
{
	const AGloamDoors* Doors = AGloamDoors::Find(&Mode);
	return Doors && Room != INDEX_NONE && Doors->GetPlan().RestRoom == Room;
}

void FGloamExtrasHand::ShutPlain(AGloamGameMode& Mode, bool bShut)
{
	if (AGloamDoors* Doors = AGloamDoors::Find(&Mode)) { Doors->ShutPlain(bShut); }
	if (AGloamRootwell* Roots = AGloamRootwell::Find(&Mode)) { Roots->GateAll(bShut); }        // no round through a door that closes later
}

// ---------------------------------------------------------------- While it is played

bool FGloamExtrasHand::IsInside(const UObject* WorldContext)
{
	const UGloamSideDelves* Sides = UGloamSideDelves::Get(WorldContext);
	return Sides && Sides->IsBuilding();
}

bool FGloamExtrasHand::Fell(AGloamGameMode& Mode, AGloamWizard* Wizard)
{
	UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode);
	return Sides && Sides->IsBuilding() && Sides->Leave(true);
}

FText FGloamExtrasHand::Line(const UObject* WorldContext)
{
	const AGloamSideRules* Rules = AGloamSideRules::Find(WorldContext);
	return Rules ? Rules->Line() : FText::GetEmpty();
}

float FGloamExtrasHand::Bar(const UObject* WorldContext)
{
	const AGloamSideRules* Rules = AGloamSideRules::Find(WorldContext);
	return Rules ? Rules->Bar() : -1.f;
}

void FGloamExtrasHand::AddMarks(const UObject* WorldContext, TArray<FVector>& Out)
{
	if (const AGloamSideRules* Rules = AGloamSideRules::Find(WorldContext)) { Rules->AddMarks(Out); }
	if (const AGloamDoors* Doors = AGloamDoors::Find(WorldContext)) { Doors->AddMarks(Out); }
	if (const AGloamRestRoom* Rest = AGloamRestRoom::Find(WorldContext)) { Rest->AddMarks(Out); }
	if (const AGloamCamp* Camp = AGloamCamp::Find(WorldContext)) { Camp->AddMarks(Out); }
}

int32 FGloamExtrasHand::Struck(AGloamGameMode& Mode, const FVector& From, const FVector& To, float Reach)
{
	int32 Count = 0;
	if (AGloamDoors* Doors = AGloamDoors::Find(&Mode)) { Count += Doors->Struck(From, To, Reach); }
	if (AGloamSideRules* Rules = AGloamSideRules::Find(&Mode)) { Count += Rules->Struck(From, To, Reach); }
	if (AGloamBarge* Barge = AGloamBarge::Find(&Mode)) { Count += Barge->Struck(From, To, Reach); }
	return Count;
}

bool FGloamExtrasHand::IsMuffled(const UObject* WorldContext, const FVector& A, const FVector& B)
{
	const AGloamDoors* Doors = AGloamDoors::Find(WorldContext);
	return (Doors && Doors->ShutBetween(A, B)) || AGloamRootwell::ShutBetween(WorldContext, A, B);
}

// ---------------------------------------------------------------- The kept floor

void FGloamExtrasHand::Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out)
{
	const AGloamDoors* Doors = AGloamDoors::Find(&Mode);
	if (!Doors) { return; }
	Doors->Write(Out);
	if (const AGloamRestRoom* Rest = AGloamRestRoom::Find(&Mode)) { Rest->Write(Out); }
}

void FGloamExtrasHand::Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In)
{
	if (AGloamDoors* Doors = AGloamDoors::Find(&Mode)) { Doors->Read(In); }
	if (AGloamRestRoom* Rest = AGloamRestRoom::Find(&Mode)) { Rest->Read(In); }
}

bool FGloamExtrasHand::IsReopening(const AGloamGameMode& Mode)
{
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	return Keeper && Keeper->Pending;
}

int32 FGloamExtrasHand::KeptInt(const AGloamGameMode& Mode, const char* List, const char* Key)
{
	const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	return Keeper && Keeper->Pending && Keeper->Pending->Floor.NumRows(List) > 0 ? Keeper->Pending->Floor.Row(List, 0).Int32(Key) : 0;
}

void FGloamExtrasHand::TakeCells(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells) { if (Mode.Builder) { Mode.Builder->Taken.Append(Cells); } }

void FGloamExtrasHand::HouseRooms(AGloamGameMode& Mode, const TArray<int32>& Rooms)
{
	if (!Mode.Builder) { return; }
	for (const int32 Room : Rooms)
	{
		Quieten(Mode, Room);
		if (Mode.Recipes.IsValidIndex(Room) && Mode.Builder->Recipes.IsValidIndex(Room)) { Mode.Builder->Recipes[Room] = Mode.Recipes[Room]; }
		// Only in the builder's copy: the layout of the game mode is what a kept floor is known by.
		if (Mode.Builder->Plan.Rooms.IsValidIndex(Room)) { Mode.Builder->Plan.Rooms[Room].Set = EGloamRoomSet::None; }
	}
}

bool FGloamExtrasHand::HoldFloor(AGloamGameMode& Mode, TArray<uint8>& Out)
{
	Out.Reset();
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (!Keeper || !Keeper->IsOpen(&Mode)) { return false; }                 // a hero that is never saved, or the trial is off
	if (!FGloamFloorHand::Write(Mode, *Keeper, Keeper->Held)) { return false; }
	Out.Append(Keeper->Held.data(), static_cast<int32>(Keeper->Held.size()));
	return Out.Num() > 0;
}

void FGloamExtrasHand::GiveBack(AGloamGameMode& Mode, const TArray<uint8>& Floor)
{
	UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(&Mode);
	if (Keeper && Floor.Num() > 0) { Keeper->Held.assign(Floor.GetData(), Floor.GetData() + Floor.Num()); }
}

// ---------------------------------------------------------------- For our own actors

FGloamFlowGrid& FGloamExtrasHand::Flow(AGloamGameMode& Mode) { return Mode.Flow; }
void FGloamExtrasHand::KeepClear(AGloamGameMode& Mode, const FIntPoint& Cell) { if (Mode.Builder) { Mode.Builder->Taken.Add(Cell); } }
FGloamLayout& FGloamExtrasHand::Layout(AGloamGameMode& Mode) { return Mode.Layout; }
FGloamFloorInfo& FGloamExtrasHand::Info(AGloamGameMode& Mode) { return Mode.Info; }
AGloamUsable* FGloamExtrasHand::Place(AGloamGameMode& Mode, EGloamUsable What, const FVector& At) { return Mode.PlaceUsable(What, At); }
void FGloamExtrasHand::PlaceChest(AGloamGameMode& Mode, const FVector& At, int32 Count, EGloamRarity AtLeast) { Mode.PlaceChest(At, Count, AtLeast); }
void FGloamExtrasHand::DropLoot(AGloamGameMode& Mode, const FVector& At, int32 Count, float Luck, EGloamRarity AtLeast) { Mode.DropLoot(At, Count, Luck, AtLeast); }
void FGloamExtrasHand::DropLoose(AGloamGameMode& Mode, EGloamPickup What, int32 Amount, const FVector& At) { Mode.DropLoose(What, Amount, At); }

void FGloamExtrasHand::DropExact(AGloamGameMode& Mode, const FVector& At, EGloamRarity Rarity)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	FGloamFindPlace Where;
	Where.Region = Mode.Info.Biome;
	Mode.DropItem(GloamRules::RollItem(Mode.LootRng, FMath::Max(1, Mode.Info.Floor), Rarity, EGloamSlot::None, Hero ? Hero->HeroClass() : EGloamHeroClass::Count, &Where), At);
}

bool FGloamExtrasHand::Gate(AGloamGameMode& Mode, const FIntPoint& A, const FIntPoint& B, bool bShut)
{
	Mode.Flow.SetGate(A, B, bShut);
	return bShut;
}

void FGloamExtrasHand::Flowed(AGloamGameMode& Mode) { Mode.Flow.FlowFrom(Mode.HeroCell.X >= 0 ? Mode.HeroCell : Mode.Info.Start); }

int32 FGloamExtrasHand::Queue(AGloamGameMode& Mode, FRandomStream& Rng, const FVector& At, float Budget, float Health)
{
	EGloamFoeKind Kinds[2] = { EGloamFoeKind::Siltling, EGloamFoeKind::Siltling };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		if (!Mode.PickKind(Rng, Mode.Info.Floor, FMath::Max(1.f, Budget), Index == 1, AGloamGameMode::EKin::Any, Kinds[Index])) { return 0; }
	}
	int32 Count = 0;
	float Spent = 0.f;
	while (Count < 7 && Mode.Waiting.Num() < 40)
	{
		const EGloamFoeKind Kind = Kinds[Count > 0 && Rng.FRand() < 0.35f ? 1 : 0];
		const float Cost = GloamRules::Foe(Kind).PackCost;
		if (Count >= 1 && Spent + Cost > Budget) { break; }
		FGloamFoeSpawn& Spawn = Mode.Waiting.AddDefaulted_GetRef();
		Spawn.Kind = Kind;
		Spawn.Floor = Mode.Info.Floor;
		Spawn.HealthScale = Health;
		Spawn.Location = At + FVector(Rng.FRandRange(-220.f, 220.f), Rng.FRandRange(-220.f, 220.f), 0.0);
		Spent += Cost;
		++Count;
	}
	return Count;
}

int32 FGloamExtrasHand::Rise(AGloamGameMode& Mode, const TArray<FVector>& At, float Budget, bool bAwake, int32 Most, float Health, bool bNoRewards)
{
	int32 Count = 0;
	float Left = Budget;
	while (At.Num() > 0 && Count < Most && Left > 0.f)
	{
		FGloamFoeSpawn Spawn;
		if (!Mode.PickKind(Mode.EventRng, Mode.Info.Floor, FMath::Max(1.f, Left), Count > 1, AGloamGameMode::EKin::Any, Spawn.Kind)) { break; }
		Spawn.Floor = Mode.Info.Floor;
		Spawn.HealthScale = Health;
		Spawn.bAwake = bAwake;
		Spawn.bNoRewards = bNoRewards;
		Spawn.Location = At[Count % At.Num()] + FVector(Mode.EventRng.FRandRange(-90.f, 90.f), Mode.EventRng.FRandRange(-90.f, 90.f), 0.0);
		Left -= FMath::Max(0.25f, GloamRules::Foe(Spawn.Kind).PackCost);
		if (Count >= 2 && Mode.bReady)                      // the third and all after it in the next pictures, one in each
		{
			Mode.SpawnSoon(Spawn);
			++Count;
			continue;
		}
		const AGloamFoe* Foe = Mode.SpawnFoe(Spawn);
		if (!Foe) { break; }
		++Count;
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Motes(EGloamMote::Splash, Foe->GetActorLocation(), FVector::UpVector, 14, 260.f, 0.6f, 1.2f); }
	}
	return Count;
}

AGloamFoe* FGloamExtrasHand::Elite(AGloamGameMode& Mode, const FVector& At, bool bAwake, bool bNoRewards, bool bAnimal)
{
	FGloamFoeSpawn Spawn;
	const bool bFound = bAnimal && Mode.PickKind(Mode.EventRng, Mode.Info.Floor, 100.f, false, AGloamGameMode::EKin::Animal, Spawn.Kind);
	if (!bFound && !Mode.PickKind(Mode.EventRng, Mode.Info.Floor, 100.f, false, AGloamGameMode::EKin::Any, Spawn.Kind)) { return nullptr; }
	Spawn.Floor = Mode.Info.Floor;
	Spawn.Traits = Mode.RollTraits(Mode.EventRng, FMath::Max(1, GloamRules::EliteTraitCount(Mode.Info.Floor)), true);     // none that splits, hides or hangs on a chain
	Spawn.Location = At;
	Spawn.bAwake = bAwake;
	Spawn.bNoRewards = bNoRewards;
	return Mode.SpawnFoe(Spawn);
}

// Not by DodgeFraction, nor by the mode's DodgeLeft that is made from it: both stay at nought while a second dodge is ready.
bool FGloamExtrasHand::Dodges(const AGloamWizard& Wizard) { return Wizard.bDodging || Wizard.IsRushing(); }
bool FGloamExtrasHand::InDodge(const AGloamWizard& Wizard) { return Wizard.bDodging; }
void FGloamExtrasHand::SetLights(AGloamGameMode& Mode, float Scale) { if (Mode.Builder) { Mode.Builder->SetRoomLight(Scale); } }
void FGloamExtrasHand::SetHearing(AGloamGameMode& Mode, float Scale) { Mode.WakeScale = Scale; }

void FGloamExtrasHand::ShowCells(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells)
{
	for (const FIntPoint& Cell : Cells) { if (Mode.Info.InGrid(Cell)) { Mode.Info.Seen[Mode.Info.ToIndex(Cell)] = true; } }
}

void FGloamExtrasHand::SetHealth(AGloamWizard& Wizard, float Share) { Wizard.Health = FMath::Clamp(Share, 0.01f, 1.f) * Wizard.MaxHealth; }

void FGloamExtrasHand::SetTank(AGloamWizard& Wizard, float InManaShare, int32 Tonics)
{
	Wizard.Mana = FMath::Clamp(InManaShare, 0.f, 1.f) * Wizard.GetMaxMana();
	Wizard.Tonics = FMath::Max(0, Tonics);
}

float FGloamExtrasHand::ManaShare(const AGloamWizard& Wizard) { return Wizard.GetMaxMana() > 0.f ? Wizard.Mana / Wizard.GetMaxMana() : 0.f; }

bool FGloamExtrasHand::IsStriking(const AGloamWizard& Wizard)
{
	const UGloamSpellCaster* Caster = Wizard.GetCaster();
	return Caster && (Caster->CastingNow() != EGloamSpell::None || Caster->HeldSkill() != EGloamSpell::None);
}

void FGloamExtrasHand::Load(AGloamGameMode& Mode, int32 Floor) { Mode.StartLoad(Floor); }
TSet<FIntPoint>* FGloamExtrasHand::Taken(AGloamGameMode& Mode) { return Mode.Builder ? &Mode.Builder->Taken : nullptr; }
void FGloamExtrasHand::OpenHatch(AGloamGameMode& Mode, bool bQuiet) { Mode.OpenHatch(bQuiet); }
void FGloamExtrasHand::ForceSeed(AGloamGameMode& Mode, int32 Seed) { Mode.ForcedSeed = Seed; }

void FGloamExtrasHand::ShutHatch(AGloamGameMode& Mode)
{
	Mode.bHatchOpen = false;
	if (AGloamUsable* Way = Mode.Hatch.Get())
	{
		Way->SetReady(false);
		Way->SetLight(FLinearColor::White, 0.f);
	}
}

void FGloamExtrasHand::InTurn(AGloamGameMode& Mode, int32 Which, TFunctionRef<void()> Do)
{
	const GloamDice::FTurn Turn(Mode.Cup, Mode.LootRng, Mode.EventRng, GloamDice::EWho::Journey, Which);
	Do();
}

bool FGloamExtrasHand::HasOther(const AGloamGameMode& Mode, const AGloamWizard& Wizard, const AGloamUsable* Than)
{
	for (const TWeakObjectPtr<AGloamUsable>& Entry : Mode.Usables)
	{
		const AGloamUsable* Thing = Entry.Get();
		if (Thing && Thing != Than && Thing->CanUse() && FVector::Dist2D(Thing->GetActorLocation(), Wizard.GetActorLocation()) <= Thing->GetReach()) { return true; }
	}
	return false;
}

bool FGloamExtrasHand::HasLoot(const AGloamGameMode& Mode)
{
	return Mode.Usables.ContainsByPredicate([](const TWeakObjectPtr<AGloamUsable>& Entry) { return Entry.IsValid() && Entry->GetKind() == EGloamUsable::Loot && Entry->CanUse(); });
}

FIntPoint FGloamExtrasHand::LeftChest(const AGloamGameMode& Mode)
{
	for (const TWeakObjectPtr<AGloamUsable>& Entry : Mode.Usables)
	{
		if (Entry.IsValid() && Entry->GetKind() == EGloamUsable::SeaChest && Entry->CanUse()) { return Mode.Info.WorldToCell(Entry->GetActorLocation()); }
	}
	return FIntPoint(-1, -1);
}

template <typename TMode>
uint64 FGloamExtrasHand::AsideOf(const TMode& Mode, int32 Seed, EGloamBiome Biome)
{
	// The game mode knew them itself in round four. With r5-dice they follow from the number of the floor.
	if constexpr (requires { Mode.LastSets[1]; }) { return Mode.ForcedSeed != 0 ? 0 : Mode.LastSets[0] | Mode.LastSets[1]; }
#if __has_include("World/GloamForecast.h")
	else { return GloamForecast::AsideOf(Seed, Biome); }
#else
	else { return 0; }
#endif
}

void FGloamExtrasHand::Remember(AGloamGameMode& Mode, int32 Seed, EGloamFloorStyle Style, EGloamBiome Biome, EGloamFoeKind Boss)
{
	UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode);
	if (!Sides) { return; }
	FGloamFloorRecipe Recipe;
	Recipe.Floor = Mode.LoadFloor;
	Recipe.Seed = Seed;
	Recipe.Style = GloamIndex(Style);
	Recipe.Biome = GloamIndex(Biome);
	Recipe.Boss = GloamIndex(Boss);
	Recipe.SeenSets = static_cast<int64>(AsideOf(Mode, Seed, Biome));
	Sides->Making(Recipe);
}

// ---------------------------------------------------------------- What our actors share

AGloamExtraThing::AGloamExtraThing()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

USceneComponent* AGloamExtraThing::MakeSeat(USceneComponent* Under, const FVector& At, float Yaw, const FVector& Scale)
{
	USceneComponent* Seat = NewObject<USceneComponent>(this);
	Seat->SetMobility(EComponentMobility::Movable);
	Seat->SetupAttachment(Under ? Under : Base.Get());
	Seat->SetRelativeTransform(FTransform(FRotator(0.f, Yaw, 0.f), At, Scale));
	Seat->RegisterComponent();
	Parts.Add(Seat);
	return Seat;
}

UStaticMeshComponent* AGloamExtraThing::MakeBody(USceneComponent* Seat, FName Mesh)
{
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetupAttachment(Seat);
	Body->RegisterComponent();
	Parts.Add(Body);
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, Mesh); }
	return Body;
}

UStaticMeshComponent* AGloamExtraThing::Put(FName Mesh, const FVector& At, float Yaw, const FVector& Scale) { return MakeBody(MakeSeat(nullptr, At, Yaw, Scale), Mesh); }

UBoxComponent* AGloamExtraThing::MakeBlock(const FVector& Middle, const FVector& Size, float Yaw, bool bPaths)
{
	UBoxComponent* Block = NewObject<UBoxComponent>(this);
	Block->SetMobility(EComponentMobility::Movable);
	Block->SetupAttachment(Base);
	Block->SetRelativeLocationAndRotation(Middle, FRotator(0.f, Yaw, 0.f));
	Block->SetBoxExtent(Size * 0.5, false);
	Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Block->SetGenerateOverlapEvents(false);
	Block->SetCanEverAffectNavigation(bPaths);
	Block->CanCharacterStepUpOn = ECB_No;
	if (bPaths) { Block->ComponentTags.Add(TEXT("Paths")); }
	Block->RegisterComponent();
	Parts.Add(Block);
	return Block;
}

void AGloamExtraThing::SetBlock(UBoxComponent* Block, bool bOn)
{
	if (!Block) { return; }
	Block->SetCollisionProfileName(bOn ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	if (bOn) { Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
	if (Block->ComponentHasTag(TEXT("Paths"))) { Block->SetCanEverAffectNavigation(bOn); }
}

UPointLightComponent* AGloamExtraThing::MakeLight(USceneComponent* Under, const FVector& At, const FLinearColor& Colour, float Candela, float Radius)
{
	UPointLightComponent* Lamp = NewObject<UPointLightComponent>(this);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetupAttachment(Under ? Under : Base.Get());
	Lamp->SetRelativeLocation(At);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetIntensity(Candela);
	Lamp->SetLightColor(Colour);
	Lamp->SetAttenuationRadius(Radius);
	Lamp->SetCastShadows(false);
	Lamp->SetMaxDrawDistance(3600.f);
	Lamp->RegisterComponent();
	Parts.Add(Lamp);
	return Lamp;
}

AGloamUsable* AGloamExtraThing::MakeHandle(const FVector& At, const FText& Verb, float Reach)
{
	AGloamUsable* Thing = Mode ? FGloamExtrasHand::Place(*Mode, EGloamUsable::RoomThing, At) : nullptr;
	if (!Thing) { return nullptr; }
	Thing->SetVerb(Verb);
	Thing->SetReach(Reach);
	Thing->SetLight(FLinearColor::White, 0.f);
	return Thing;
}

void AGloamExtraThing::Tint(UStaticMeshComponent* Body, const FLinearColor& Colour, float Glow)
{
	if (!Body) { return; }
	UMaterialInstanceDynamic* Skin = Cast<UMaterialInstanceDynamic>(Body->GetMaterial(0));
	if (!Skin) { Skin = Body->CreateDynamicMaterialInstance(0); }
	if (Skin) { UGloamAssets::Paint(Skin, Colour, Glow); }
}

AGloamWizard* AGloamExtraThing::GetHero() const
{
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	return Wizard && Wizard->IsUp() ? Wizard : nullptr;
}

UGloamFx* AGloamExtraThing::GetFx() const { return UGloamFx::Get(this); }
void AGloamExtraThing::Tell(const FText& Words) const { Tell(Words, GloamFloorExtrasLocal::Amber); }
void AGloamExtraThing::Tell(const FText& Words, const FLinearColor& Colour) const { if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Words, Colour); } }

float AGloamExtraThing::SinkFor(const FVector& At, const FVector& Hero, float High, float Radius)
{
	const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
	const FVector2D Toward(-FMath::Cos(Angle), -FMath::Sin(Angle));
	const FVector2D Off = FVector2D(At) - FVector2D(Hero);
	if (Off.SizeSquared() > FMath::Square(1000.0)) { return 0.f; }
	const double Along = Off | Toward;
	if (Along <= 10.0 || FMath::Abs(Off ^ Toward) > Radius + 48.0) { return 0.f; }
	return static_cast<float>(FMath::Max(0.0, High - FMath::Max(50.0, FMath::Max(0.0, Along - Radius) * GloamFloorExtrasLocal::ViewSlope)));
}
