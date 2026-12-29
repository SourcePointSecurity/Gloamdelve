#include "Foes/GloamWild.h"
#include "Rules/GloamAtlas.h"

#include "GloamBrain.h"
#include "Gloamdelve.h"
#include "GloamFoeHand.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamWildSigns.h"
#include "Hero/GloamWickPaths.h"
#include "Rules/GloamChart.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamAir.h"
#include "World/GloamPlants.h"
#if __has_include("World/GloamFloorExtras.h")
#include "World/GloamDoors.h"
#include "World/GloamFloorExtras.h"
#endif
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

namespace GloamWildLocal
{
	using namespace GloamWildRules;

	TAutoConsoleVariable<bool> WildSwitch(TEXT("Gloam.Trial.Wild"), true,
		TEXT("Trial: 1: animals live for themselves on floors from 2 on; takes effect on the next floor"));

	constexpr float WatchSeconds = 480.f;       // as 5-F2 has it
	constexpr float HeardFrom = 4500.f;         // a call is heard this far, and it comes from where the caller is
	constexpr float FightsWithin = 700.f;       // nearer than this to its enemy the brain takes over
	constexpr float HarriesWithin = 460.f;
	constexpr float BackAfter = 20.f;           // seconds, in the brawl
	constexpr int32 MostLamps = 10;
	constexpr int32 MostPools = 8;
	constexpr int32 MostRooms = 14;

	// By sort. The order is GloamWildRules::ESort.
	constexpr EGloamFoeKind Kinds[] = {
		EGloamFoeKind::KelpHound, EGloamFoeKind::LanternCrab, EGloamFoeKind::GutterEel, EGloamFoeKind::CinderMoth, EGloamFoeKind::InkRay, EGloamFoeKind::BellJelly,
		EGloamFoeKind::RustBoar, EGloamFoeKind::MirrorEelet, EGloamFoeKind::StarOwl, EGloamFoeKind::GlassHeron, EGloamFoeKind::Siltling,
	};
	static_assert(UE_ARRAY_COUNT(Kinds) == NumSorts, "A kind of foe for each sort of animal");

	// The rules write the regions as bits.
	static_assert(static_cast<int32>(EGloamBiome::DrownedHalls) == 0 && static_cast<int32>(EGloamBiome::Maw) == 8, "GloamWildRules counts on this order");

	bool IsFighting(EDoing Doing) { return Doing == EDoing::Hunt || Doing == EDoing::Harry || Doing == EDoing::Defend; }

	EDraw DrawOf(EGloamRoomSet Set)
	{
		switch (Set)
		{
		case EGloamRoomSet::Store:
		case EGloamRoomSet::DiveStore:
		case EGloamRoomSet::BarrelRun:      return EDraw::Grain;
		case EGloamRoomSet::InkVats:
		case EGloamRoomSet::PressRoom:      return EDraw::Ink;
		case EGloamRoomSet::MirrorHall:
		case EGloamRoomSet::GlobeRoom:
		case EGloamRoomSet::IceHouse:       return EDraw::Shine;
		case EGloamRoomSet::Pool:
		case EGloamRoomSet::TiltRaft:
		case EGloamRoomSet::Fountain:       return EDraw::Water;
		case EGloamRoomSet::LanternWalk:
		case EGloamRoomSet::ChandelierHall: return EDraw::Flame;
		case EGloamRoomSet::BookTowers:
		case EGloamRoomSet::OrganLoft:
		case EGloamRoomSet::Statues:        return EDraw::Quiet;
		case EGloamRoomSet::Nest:
		case EGloamRoomSet::Whale:
		case EGloamRoomSet::Maze:           return EDraw::Dark;
		default:                            return EDraw::Count;
		}
	}
}

// ---------------------------------------------------------------- Finding it

UGloamWild* UGloamWild::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamWild>() : nullptr;
}

bool UGloamWild::IsOn() { return GloamWildLocal::WildSwitch.GetValueOnGameThread(); }

TStatId UGloamWild::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamWild, STATGROUP_Tickables); }

bool UGloamWild::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamWild::Deinitialize()
{
	Field.Clear();
	Super::Deinitialize();
}

bool UGloamWild::SortOf(EGloamFoeKind Kind, GloamWildRules::ESort& Out)
{
	for (int32 i = 0; i < GloamWildRules::NumSorts; ++i)
	{
		if (GloamWildLocal::Kinds[i] == Kind)
		{
			Out = static_cast<GloamWildRules::ESort>(i);
			return true;
		}
	}
	return false;
}

EGloamFoeKind UGloamWild::KindOf(GloamWildRules::ESort Sort)
{
	return Sort < GloamWildRules::ESort::Count ? GloamWildLocal::Kinds[static_cast<int32>(Sort)] : EGloamFoeKind::Siltling;
}

int32 UGloamWild::PlaceOf(const AActor* Who) const
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	const int32 Place = Foe ? Foe->WildPlace : INDEX_NONE;
	return Place >= 0 && Place < Field.Num && Bodies[Place].Foe.Get() == Foe ? Place : INDEX_NONE;
}

int32 UGloamWild::NumLiving() const
{
	int32 Count = 0;
	for (int32 i = 0; i < Field.Num; ++i) { if (Field.A[i].bUp && Field.A[i].Doing != GloamWildRules::EDoing::Hero) { ++Count; } }
	return Count;
}

// ---------------------------------------------------------------- Laying out a floor

void UGloamWild::LeaveFloor(const UObject* WorldContext)
{
	UGloamWild* Wild = Get(WorldContext);
	if (!Wild) { return; }
	Wild->Field.Clear();
	for (FBody& Body : Wild->Bodies) { Body = FBody(); }
	Wild->Lures.Reset();
	Wild->Signs.Reset();
	Wild->SignsRead = 0;
	Wild->bLaid = Wild->bSettled = false;
	Wild->Awaited = INDEX_NONE;
	Wild->Owed = 0.f;
	Wild->Ticks = 0;
	Wild->WorstStep = Wild->SumSteps = 0.0;
	Wild->NumSteps = 0;
	Wild->Brawl = FBrawl();
}

bool UGloamWild::Fits(const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
#if __has_include("World/GloamFloorExtras.h")
	// Whoever is queued in a side delve belongs to its riddle: it guards, it does not graze.
	if (FGloamExtrasHand::IsInside(&Mode)) { return false; }
#endif
	return IsOn() && !Info.bBossFloor && !Info.IsMooring() && Info.Floor >= FirstFloor && Info.Width <= GloamWildRules::MostWide && Info.Height <= GloamWildRules::MostWide;
}

void UGloamWild::LayGround(const AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	GloamWildRules::FGround& Ground = Field.Ground;
	Ground.Wide = Info.Width;
	Ground.High = Info.Height;
	for (int32 i = 0; i < Info.Width * Info.Height; ++i)
	{
		const FIntPoint Cell(i % Info.Width, i / Info.Width);
		Ground.Open[i] = Info.IsOpen(Cell) ? 1 : 0;
		Ground.Wet[i] = Ground.Open[i] && Mode.Builder && Mode.Builder->IsWet(Cell) ? 1 : 0;
	}
#if __has_include("World/GloamFloorExtras.h")
	// Nobody goes through a lock or a bolt, not even while he is only a dot. The cells before it are shut for them, so they plan another way.
	if (const AGloamDoors* Doors = AGloamDoors::Find(&Mode))
	{
		for (const FGloamDoorPlan& Door : Doors->GetPlan().Doors)
		{
			if (Door.Use == EGloamDoorUse::Plain || Door.At.Beyond < Mode.Layout.Rooms.Num()) { continue; }        // between two rooms a nest might lie on them
			for (const FIntPoint& Cell : Door.At.Outside) { if (Info.InGrid(Cell)) { Ground.Open[Info.ToIndex(Cell)] = 0; } }
		}
	}
#endif
	const FVector First = Info.CellToWorld(FIntPoint(0, 0));
	Corner = FVector2D(First.X, First.Y) - FVector2D(GloamConst::CellSize * 0.5);
	bLaid = true;
}

void UGloamWild::LaySpots(const AGloamGameMode& Mode)
{
	using namespace GloamWildLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	FDice Dice;
	Dice.Seed(HashCombine(static_cast<uint32>(Info.Seed), 0x5907u));
	auto Put = [this, &Mode](EDraw What, const FVector& Wanted)
	{
		FVector At = Wanted;
		Mode.Flow.FindFreeNear(Wanted, 60.f, At);               // not inside of what stands there
		Field.AddSpot(What, At.X - Corner.X, At.Y - Corner.Y);
	};
	for (const FLure& Lure : Lures) { Put(Lure.What, Lure.At); }

	const TArray<FVector> Lamps = Mode.Builder ? Mode.Builder->LampSpots() : TArray<FVector>();
	const int32 Lit = FMath::Min(Lamps.Num(), MostLamps);
	for (int32 i = 0; i < Lit; ++i) { Put(EDraw::Flame, Lamps[i * Lamps.Num() / Lit]); }

	const TArray<FGloamRoom>& Rooms = Mode.Layout.Rooms;
	int32 Pools = 0;
	int32 Marked = 0;
	for (const FGloamRoom& Room : Rooms)
	{
		TArray<FIntPoint> Wet;
		for (const FIntPoint& Each : Room.Cells) { if (Mode.Builder && Mode.Builder->IsWet(Each)) { Wet.Add(Each); } }
		if (Wet.Num() > 0 && Pools < MostPools)
		{
			++Pools;
			Put(EDraw::Water, Info.CellToWorld(Wet[Dice.Below(Wet.Num())]));
		}
		const EDraw What = DrawOf(Room.Set);
		if (What != EDraw::Count && What != EDraw::Water && Marked < MostRooms)
		{
			++Marked;
			Put(What, Info.CellToWorld(Room.Centre));
		}
	}
	// Whatever is still missing lies in some room or other: nobody shall starve because of a floor plan.
	uint32 Have = 0;
	for (int32 i = 0; i < Field.NumSpots; ++i) { Have |= Bit(Field.Spots[i].What); }
	for (int32 i = static_cast<int32>(EDraw::Flame); i < static_cast<int32>(EDraw::Count) && Rooms.Num() > 0; ++i)
	{
		for (int32 Each = 0; Each < 2 && (Have & 1u << i) == 0; ++Each) { Put(static_cast<EDraw>(i), Info.CellToWorld(Rooms[Dice.Below(Rooms.Num())].Centre)); }
	}
}

float UGloamWild::Plan(AGloamGameMode& Mode, float Budget, TArray<TArray<FIntPoint>>& Homes, TArray<FGloamFoeSpawn>& Waiting)
{
	using namespace GloamWildLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	UGloamWild* Wild = Get(&Mode);
	if (!Wild || !Fits(Mode)) { return 0.f; }
	Wild->LayGround(Mode);

	FDice Dice;
	Dice.Seed(HashCombine(static_cast<uint32>(Info.Seed), 0x5EAu));
	const FGloamBiomeMask Home = GloamAtlas::Mask(Info.Biome);
	const bool bOnlyGroups = GloamChart::Of(Info.Road).bAllGroups;          // on such a road every pack has a leader
	float Spent = 0.f;
	uint32 Taken = 0;
	for (int32 Try = 0; Try < 6 && !bOnlyGroups && Homes.Num() >= 4; ++Try)
	{
		const int32 Which = PickWeb(Info.Floor, Home, Taken, Dice);
		if (Which < 0) { break; }
		Taken |= 1u << Which;
		const FWeb& Pair = Web(Which);
		const EGloamFoeKind A = KindOf(Pair.A);
		const EGloamFoeKind B = KindOf(Pair.B);
		int32 CountA = Pair.AMin + Dice.Below(Pair.AMax - Pair.AMin + 1);
		int32 CountB = Pair.BMin + Dice.Below(Pair.BMax - Pair.BMin + 1);
		auto Price = [&]() { return CountA * GloamRules::Foe(A).PackCost + CountB * GloamRules::Foe(B).PackCost; };
		if (Spent + Price() > Budget * BudgetShare) { CountA = Pair.AMin; CountB = Pair.BMin; }
		// The first pair may cost a little more than its share; a floor without one would be a floor without life.
		if (Spent + Price() > Budget * (Spent > 0.f ? BudgetShare : 0.45f)) { continue; }

		const TArray<FIntPoint> RoomA = Homes.Pop();
		const FIntPoint NestA = RoomA[Dice.Below(RoomA.Num())];
		// One or two rooms further on: near enough to meet, too far to begin with a fight.
		int32 Best = 0;
		double BestScore = UE_BIG_NUMBER;
		for (int32 i = 0; i < Homes.Num(); ++i)
		{
			const double Far = FVector::Dist2D(Info.CellToWorld(Homes[i][Homes[i].Num() / 2]), Info.CellToWorld(NestA));
			double Score = Far < 1100.0 ? 10000.0 - Far : Far;
			if (!Mode.Layout.Levels.IsSame(Homes[i][Homes[i].Num() / 2], NestA)) { Score += 100000.0; }        // on another level they would never meet
			if (Score < BestScore) { BestScore = Score; Best = i; }
		}
		const TArray<FIntPoint> RoomB = Homes[Best];
		Homes.RemoveAt(Best);
		const FIntPoint NestB = RoomB[Dice.Below(RoomB.Num())];

		auto Nest = [&](EGloamFoeKind Kind, int32 Count, const FVector& Heart)
		{
			for (int32 i = 0; i < Count; ++i)
			{
				FGloamFoeSpawn& Spawn = Waiting.AddDefaulted_GetRef();
				Spawn.Kind = Kind;
				Spawn.Floor = Info.Floor;
				const double Turn = 360.0 * (i + Dice.Unit() * 0.5) / Count;            // one throw after the other: C++ leaves the order inside a line open
				const double Out = Count > 1 ? 90.0 + 110.0 * Dice.Unit() : 0.0;
				const FVector Off = FRotator(0.0, Turn, 0.0).Vector() * Out;
				Spawn.Location = Info.IsOpen(Info.WorldToCell(Heart + Off)) ? Heart + Off : Heart;
			}
		};
		const FVector HeartA = Info.CellToWorld(NestA);
		Nest(A, CountA, HeartA);
		const FVector HeartB = Info.CellToWorld(NestB);
		Nest(B, CountB, HeartB);
		// What each kind likes lies beside the nest of the other. That is why they meet, and why nobody starves.
		auto Lay = [&](EDraw What, const FVector& Heart)
		{
			FLure& Lure = Wild->Lures.AddDefaulted_GetRef();
			Lure.What = What;
			Lure.At = Heart + FRotator(0.0, 360.0 * Dice.Unit(), 0.0).Vector() * 290.0;
			if (!Info.IsOpen(Info.WorldToCell(Lure.At))) { Lure.At = Heart; }
		};
		Lay(LureOf(Which), HeartA);
		if (TableOf(Which) != EDraw::Count) { Lay(TableOf(Which), HeartB); }
		Spent += Price();
		UE_LOG(LogGloam, Log, TEXT("wild: %d x kind %d and %d x kind %d live on floor %d"), CountA, GloamIndex(A), CountB, GloamIndex(B), Info.Floor);
	}
	Wild->LaySpots(Mode);
	return Spent;
}

bool UGloamWild::WillLive(const AGloamGameMode& Mode, const FGloamFoeSpawn& Spawn)
{
	GloamWildRules::ESort Sort = GloamWildRules::ESort::Siltling;
	return Fits(Mode) && !Spawn.bAwake && Spawn.Pack <= 0 && Spawn.Traits.Num() == 0 && SortOf(Spawn.Kind, Sort);
}

void UGloamWild::Join(AGloamFoe& Foe)
{
	using namespace GloamWildLocal;
	ESort Sort = ESort::Siltling;
	UGloamWild* Wild = Get(&Foe);
	const FGloamFoeSpawn& Spawn = Foe.GetSpawn();
	// Whoever is sent after the hero, or belongs to a group, or has a trait, has something better to do.
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
	if (!Wild || !Mode || !IsOn() || Spawn.bAwake || Spawn.Pack > 0 || Spawn.Traits.Num() > 0 || !SortOf(Spawn.Kind, Sort)) { return; }
	if (!Wild->bLaid)
	{
		// A floor that was kept is not planned anew, so nobody has laid the ground yet.
		if (!Fits(*Mode)) { return; }
		Wild->LayGround(*Mode);
		Wild->LaySpots(*Mode);
	}
	const FVector At = Foe.GetActorLocation();
	int32 Place = Wild->Awaited;
	Wild->Awaited = INDEX_NONE;
	if (Place < 0)
	{
		const uint32 Seed = HashCombine(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0xA11u), static_cast<uint32>(Wild->Field.Num));
		Place = Wild->Field.Add(Sort, At.X - Wild->Corner.X, At.Y - Wild->Corner.Y, Seed);
	}
	if (Place < 0) { return; }                  // eighty live here already: it waits for the hero as foes always did
	FBody& Body = Wild->Bodies[Place];
	Body = FBody();
	Body.Foe = &Foe;
	Body.LastAt = At;
	Foe.WildPlace = Place;
	Foe.bLiving = true;
	Foe.OnFallen.AddUObject(Wild, &UGloamWild::HandleFallen);
}

void UGloamWild::Settle(AGloamGameMode& Mode)
{
	bSettled = true;
	if (Mode.GetFloorInfo().Width != Field.Ground.Wide || Field.Num == 0) { return; }
	// A number for every room, and a nest for every kind in it.
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	TArray<int32> RoomOf;
	RoomOf.Init(INDEX_NONE, Info.Width * Info.Height);
	for (int32 Room = 0; Room < Mode.Layout.Rooms.Num(); ++Room)
	{
		for (const FIntPoint& Cell : Mode.Layout.Rooms[Room].Cells) { if (Info.InGrid(Cell)) { RoomOf[Info.ToIndex(Cell)] = Room; } }
	}
	TArray<GloamWildRules::FNest> Nests;
	for (int32 i = 0; i < Field.Num; ++i)
	{
		const GloamWildRules::FAnimal& One = Field.A[i];
		const int32 Cell = Field.Ground.CellAt(One.HomeX, One.HomeY);
		if (!One.bUp || Cell < 0) { continue; }
		GloamWildRules::FNest* Known = Nests.FindByPredicate([&](const GloamWildRules::FNest& Nest)
		{
			return Nest.Sort == One.Sort && RoomOf[Nest.CellY * Info.Width + Nest.CellX] == RoomOf[Cell];
		});
		if (Known) { ++Known->Heads; continue; }
		GloamWildRules::FNest& Nest = Nests.AddDefaulted_GetRef();
		Nest.Sort = One.Sort;
		Nest.CellX = Cell % Info.Width;
		Nest.CellY = Cell / Info.Width;
	}
	Signs = GetWorld()->SpawnActor<AGloamWildSigns>();
	if (AGloamWildSigns* Laid = Signs.Get()) { Laid->Lay(Mode, Field.Ground, RoomOf, Nests, SignsRead); }
}

// ---------------------------------------------------------------- What foes ask

bool UGloamWild::IsLivingActor(const AActor* Who)
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Who);
	return Foe && Foe->KeepsToItself();                     // a war of two powers is as little a blow at the hero
}

EGloamWildCall UGloamWild::Ask(const AGloamFoe& Foe, FGloamProwl& Out)
{
	using namespace GloamWildLocal;
	if (!Foe.bLiving || Foe.LureLeft > 0.f) { return EGloamWildCall::NotMine; }
	const UGloamWild* Wild = Get(&Foe);
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	if (Place < 0) { return EGloamWildCall::NotMine; }
	if (Wild->Bodies[Place].Aim >= 0) { return EGloamWildCall::Fight; }
	const FAnimal& Me = Wild->Field.A[Place];
	Out.Way = FVector(Me.WayX, Me.WayY, 0.0) * (Me.Pace > 0.0 ? 1.0 : 0.0);
	Out.Pace = FMath::Clamp(static_cast<float>(Me.Pace), 0.f, 1.f);
	Out.bFaceTravel = true;
	Out.bPath = false;
	return EGloamWildCall::Walk;
}

AActor* UGloamWild::TargetOf(const AGloamFoe& Foe)
{
	const UGloamWild* Wild = Get(&Foe);
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	if (Place < 0) { return nullptr; }
	if (const int32 Aim = Wild->Bodies[Place].Aim; Aim >= 0) { return Wild->Bodies[Aim].Foe.Get(); }
	const GloamWildRules::FAnimal& Me = Wild->Field.A[Place];
	if (Me.Doing != GloamWildRules::EDoing::Warn) { return nullptr; }       // nobody to look at
	return Me.Target == -2 ? static_cast<AActor*>(Foe.GetHeroUp()) : Me.Target >= 0 && Me.Target < Wild->Field.Num ? Wild->Bodies[Me.Target].Foe.Get() : nullptr;
}

EGloamRegard UGloamWild::RegardOf(const AGloamFoe& One, const AGloamFoe& Other)
{
	using namespace GloamWildLocal;
	const UGloamWild* Wild = Get(&One);
	const int32 Left = Wild ? Wild->PlaceOf(&One) : INDEX_NONE;
	const int32 Right = Wild ? Wild->PlaceOf(&Other) : INDEX_NONE;
	if (Left < 0 || Right < 0) { return EGloamRegard::Neutral; }
	const FAnimal& A = Wild->Field.A[Left];
	const FAnimal& B = Wild->Field.A[Right];
	if (A.Sort == B.Sort) { return EGloamRegard::Friend; }
	const bool bAtIt = (IsFighting(A.Doing) && A.Target == Right) || (IsFighting(B.Doing) && B.Target == Left);
	return bAtIt || AreFoes(A.Sort, B.Sort) ? EGloamRegard::Enemy : EGloamRegard::Neutral;
}

void UGloamWild::BlowBegan(const AGloamFoe& Foe)
{
	UGloamWild* Wild = Get(&Foe);
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	if (Place < 0) { return; }
	GloamWildRules::FAnimal& Me = Wild->Field.A[Place];
	Me.BlowLeft = GloamWildRules::Row(Me.Sort).Every;
}

void UGloamWild::WasStruck(AGloamCreature& Victim, AActor* Causer)
{
	AGloamFoe* Foe = Cast<AGloamFoe>(&Victim);
	if (!Foe || Foe->WildPlace < 0) { return; }
	UGloamWild* Wild = Get(Foe);
	const int32 Place = Wild ? Wild->PlaceOf(Foe) : INDEX_NONE;
	if (Place < 0) { return; }
	if (GloamSides::IsHeroSide(Causer))
	{
		Wild->Field.A[Place].bReal = true;
		Wild->Field.TurnOnHero(Place, true);
		for (int32 i = 0; i < Wild->Field.Num; ++i) { Wild->BeginLiving(i, Wild->Field.A[i].Doing != GloamWildRules::EDoing::Hero); }       // its kin at once as well
		return;
	}
	Wild->Field.HitBy(Place, Wild->PlaceOf(Causer));
}

void UGloamWild::Scare(const UObject* WorldContext, const FVector& At, float Radius)
{
	UGloamWild* Wild = Get(WorldContext);
	if (Wild && Wild->bLaid) { Wild->Field.Scare(At.X - Wild->Corner.X, At.Y - Wild->Corner.Y, Radius); }
}

int32 UGloamWild::Bait(const UObject* WorldContext, const FVector& At, uint32 Draws, float Meals)
{
	using namespace GloamWildLocal;
	constexpr double SmelledWithin = 2300.0;                    // a little less than blood is
	constexpr double SeenWithin = 5000.0;
	UGloamWild* Wild = Get(WorldContext);
	if (!Wild || !Wild->bLaid || !IsOn()) { return 0; }
	GloamWildRules::FField& Herd = Wild->Field;
	const double X = At.X - Wild->Corner.X, Y = At.Y - Wild->Corner.Y;
	int32 Place = 0;
	for (int32 Index = 1; Index < MostRemains; ++Index) { if (Herd.Remains[Index].Food < Herd.Remains[Place].Food) { Place = Index; } }
	Herd.Remains[Place] = { X, Y, static_cast<double>(FMath::Clamp(Meals, 0.2f, 3.f)) };
	for (int32 What = 0; What < static_cast<int32>(EDraw::Count); ++What)
	{
		if ((Draws & (1u << What)) == 0) { continue; }
		bool bThere = false;                                    // the same corner baited twice is one place, not two
		for (int32 Index = 0; Index < Herd.NumSpots; ++Index)
		{
			FSpot& Spot = Herd.Spots[Index];
			if (static_cast<int32>(Spot.What) == What && FMath::Square(Spot.X - X) + FMath::Square(Spot.Y - Y) < FMath::Square(300.0)) { Spot.Left = 1.0; bThere = true; }
		}
		if (!bThere) { Herd.AddSpot(static_cast<EDraw>(What), X, Y); }
	}
	int32 Coming = 0;
	for (int32 Index = 0; Index < Herd.Num; ++Index)
	{
		FAnimal& One = Herd.A[Index];
		if (!One.bUp || One.Doing == EDoing::Hero) { continue; }
		const double Far = FMath::Sqrt(FMath::Square(One.X - X) + FMath::Square(One.Y - Y));
		const bool bWants = (Row(One.Sort).bMeat && Far < SmelledWithin) || ((Row(One.Sort).Draws & Draws) != 0 && Far < SeenWithin);
		if (!bWants) { continue; }
		One.Food = FMath::Max(One.Food, 0.8);                   // a smell makes hungry
		++Coming;
	}
	return Coming;
}

void UGloamWild::HandleFallen(AGloamCreature* Who, AActor* Causer)
{
	const int32 Place = PlaceOf(Who);
	if (Place < 0) { return; }
	const FVector At = Who->GetActorLocation();
	Field.A[Place].X = At.X - Corner.X;
	Field.A[Place].Y = At.Y - Corner.Y;
	Field.Fallen(Place, PlaceOf(Causer));
	if (AGloamFoe* Foe = Bodies[Place].Foe.Get()) { Foe->bLiving = false; }
	if (Brawl.bOn)
	{
		++Brawl.Felled;
		Brawl.Back.Add({ KindOf(Field.A[Place].Sort), ToWorld(Field.A[Place].HomeX, Field.A[Place].HomeY), GloamWildLocal::BackAfter });
	}
}

// ---------------------------------------------------------------- Four times a second

void UGloamWild::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!bLaid || !Mode || !Mode->IsFloorReady()) { return; }
	if (!bSettled) { Settle(*Mode); }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (Hero && !Hero->IsUp()) { Hero = nullptr; }
	if (Brawl.bOn) { TickBrawl(*Mode, Hero, DeltaTime); }
	if (Field.Num == 0) { return; }

	WatchClock += DeltaTime;
	if (!bWatchGiven)
	{
		const uint32 First = static_cast<uint32>(Mode->GetFloorInfo().Seed) % 4u;
		Field.Watch = static_cast<GloamWildRules::EWatch>((First + static_cast<uint32>(WatchClock / GloamWildLocal::WatchSeconds)) % 4u);
	}
	Owed += FMath::Min(DeltaTime, static_cast<float>(GloamWildRules::Beat));       // after a hitch they do not catch up
	if (Owed < static_cast<float>(GloamWildRules::Beat)) { return; }
	Owed -= static_cast<float>(GloamWildRules::Beat);
	++Ticks;

	const double Begun = FPlatformTime::Seconds();
	Gather(Hero);
	Field.Step();
	HearNews(*Mode, Hero);
	Spread(*Mode, Hero);
	const double Took = (FPlatformTime::Seconds() - Begun) * 1000.0;
	WorstStep = FMath::Max(WorstStep, Took);
	SumSteps += Took;
	++NumSteps;
}

void UGloamWild::Gather(const AGloamWizard* Hero)
{
	using namespace GloamWildLocal;
	const bool bSeen = Hero && !Brawl.bOn && !GloamWickWorld::Hides(*Hero) && !AGloamPlants::Hides(*Hero);
	Field.Hero.bThere = bSeen;
	Field.Haze = GloamAir::Sight();
	if (Hero)
	{
		Field.Hero.X = Hero->GetActorLocation().X - Corner.X;
		Field.Hero.Y = Hero->GetActorLocation().Y - Corner.Y;
	}
	for (int32 i = 0; i < Field.Num; ++i)
	{
		FAnimal& Me = Field.A[i];
		if (!Me.bUp) { continue; }
		const AGloamFoe* Foe = Bodies[i].Foe.Get();
		if (!Foe || !Foe->IsUp())
		{
			Field.Fallen(i, -1);                // swept away by something that did not ask
			continue;
		}
		Me.bReal = Foe->IsAwake();
		if (Me.bReal)
		{
			const FVector At = Foe->GetActorLocation();
			Me.X = At.X - Corner.X;
			Me.Y = At.Y - Corner.Y;
			// Whatever stood for a while found something to do, or not: the brawl counts that.
			FBody& Body = Bodies[i];
			const bool bBusy = FGloamFoeHand::IsBusy(*Foe) || Me.Doing == EDoing::Sleep || FVector::DistSquared2D(At, Body.LastAt) > FMath::Square(12.0);
			Body.Idle = bBusy ? 0.f : Body.Idle + static_cast<float>(Beat);
			Body.LastAt = At;
			if (Brawl.bOn) { Brawl.WorstIdle = FMath::Max(Brawl.WorstIdle, Body.Idle); }
		}
		else if (Me.Doing == EDoing::Hero) { Field.HeroLost(i); }           // it lay down again: he is gone
		if (Me.Doing == EDoing::Hero && !Hero) { Field.HeroLost(i); }
		Me.Health = Foe->HealthFraction();
	}
}

void UGloamWild::HearNews(AGloamGameMode& Mode, const AGloamWizard* Hero)
{
	using namespace GloamWildLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	// A copy: a fall may write more of them.
	const int32 Count = Field.NumNews;
	FNews News[MostNews];
	for (int32 i = 0; i < Count; ++i) { News[i] = Field.News[i]; }

	auto Voice = [this, Fx, Hero](int32 Who, EGloamVoice What)
	{
		const FVector At = ToWorld(Field.A[Who].X, Field.A[Who].Y) + FVector(0.0, 0.0, 60.0);
		if (Fx && Hero && FVector::DistSquared2D(At, Hero->GetActorLocation()) < FMath::Square(HeardFrom)) { Fx->Voice(KindOf(Field.A[Who].Sort), What, At); }
	};
	for (int32 i = 0; i < Count; ++i)
	{
		const FNews& New = News[i];
		if (New.A < 0) { continue; }
		switch (New.What)
		{
		case ENews::Call:   Voice(New.A, EGloamVoice::Idle); break;
		case ENews::Met:
		case ENews::Warned: Voice(New.A, EGloamVoice::Alert); break;
		case ENews::OnHero: Voice(New.A, EGloamVoice::Alert); break;
		case ENews::Fell:
			// A dot has fallen to a dot. Its body goes the same way as any other, so that the floor counts right.
			if (AGloamFoe* Foe = Bodies[New.A].Foe.Get(); Foe && Foe->IsUp())
			{
				if (New.B >= 0) { Foe->HarmTaken.Foes += Foe->Health; }
				Foe->Fall(New.B >= 0 ? Bodies[New.B].Foe.Get() : nullptr);
			}
			break;
		case ENews::Born:
		{
			FGloamFoeSpawn Young;
			Young.Kind = KindOf(Field.A[New.A].Sort);
			Young.Floor = Mode.GetFloorInfo().Floor;
			Young.Location = ToWorld(Field.A[New.A].HomeX, Field.A[New.A].HomeY);
			Young.bNoRewards = true;            // or a patient hero would breed them
			Awaited = New.A;
			AGloamFoe* Foe = Mode.SpawnFoe(Young);
			Awaited = INDEX_NONE;
			if (!Foe) { Field.Fallen(New.A, -1); }
			break;
		}
		default: break;
		}
	}
}

void UGloamWild::BeginLiving(int32 Index, bool bLives)
{
	AGloamFoe* Foe = Bodies[Index].Foe.Get();
	if (!Foe || !Field.A[Index].bUp || Foe->bLiving == bLives) { return; }
	Foe->bLiving = bLives;
	Bodies[Index].Aim = INDEX_NONE;
	if (bLives) { return; }
	// What it was about to do to somebody else was not announced to the hero, so it does not happen.
	if (AGloamBrain* Brain = Foe->GetBrain(); Brain && Brain->IsAttacking()) { Brain->CutMove(); }
	Foe->Rouse(false);
}

void UGloamWild::Embody(AGloamGameMode& Mode, int32 Index)
{
	AGloamFoe* Foe = Bodies[Index].Foe.Get();
	if (!Foe || Foe->bAwake || Foe->bFallen || !Foe->HasActorBegunPlay()) { return; }
	MoveDot(Mode, Index);
	// What AGloamFoe::Rouse does, but without a cry and without waking the neighbours.
	Foe->bAwake = true;
	Foe->bEager = false;
	Foe->FarFor = 0.f;
	FGloamFoeHand::WakeQuietly(*Foe, 60.f);
	Field.A[Index].bReal = true;
	Bodies[Index].LastAt = Foe->GetActorLocation();
}

void UGloamWild::PutDown(int32 Index)
{
	Bodies[Index].Aim = INDEX_NONE;
	Field.A[Index].bReal = false;
	if (AGloamFoe* Foe = Bodies[Index].Foe.Get()) { Foe->Doze(false); }
}

void UGloamWild::MoveDot(AGloamGameMode& Mode, int32 Index)
{
	AGloamFoe* Foe = Bodies[Index].Foe.Get();
	if (!Foe) { return; }
	const GloamWildRules::FAnimal& Me = Field.A[Index];
	const FVector Wanted = ToWorld(Me.X, Me.Y);
	if (FVector::DistSquared2D(Wanted, Foe->GetActorLocation()) < FMath::Square(15.0)) { return; }
	FVector At = Wanted;
	if (!Mode.Flow.FindFreeNear(Wanted, Foe->GetCapsuleComponent()->GetScaledCapsuleRadius() + 8.f, At)) { return; }
	At.Z = Foe->GetActorLocation().Z;
	const FVector Way(Me.WayX, Me.WayY, 0.0);
	Foe->SetActorLocationAndRotation(At, Way.IsNearlyZero() ? Foe->GetActorRotation() : Way.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
}

// Whom the body fights by itself. Everything else, the long chase too, is walked as the rules say.
void UGloamWild::PickAim(int32 Index)
{
	using namespace GloamWildLocal;
	const FAnimal& Me = Field.A[Index];
	int32 Aim = INDEX_NONE;
	if (IsFighting(Me.Doing)) { Aim = Me.Target; }
	else if (Row(Me.Sort).bDrifts && Me.BlowLeft <= 0.0)
	{
		// It hunts nobody on purpose, but whoever swims into its threads is stung.
		for (int32 i = 0; i < Field.Num && Aim < 0; ++i)
		{
			const FAnimal& It = Field.A[i];
			if (It.bUp && It.bReal && (Row(Me.Sort).Hunts & Bit(It.Sort)) != 0 && FMath::Square(It.X - Me.X) + FMath::Square(It.Y - Me.Y) < FMath::Square(Row(Me.Sort).Reach)) { Aim = i; }
		}
	}
	const AGloamFoe* Foe = Bodies[Index].Foe.Get();
	bool bKeep = Aim >= 0 && Foe && Field.A[Aim].bUp && Field.A[Aim].bReal;
	if (bKeep)
	{
		const FAnimal& It = Field.A[Aim];
		const double Apart = FMath::Sqrt(FMath::Square(It.X - Me.X) + FMath::Square(It.Y - Me.Y));
		const bool bMidway = FGloamFoeHand::IsBusy(*Foe);           // it finishes what it has begun
		// The pack around a boar comes in one by one, when it has got its breath back.
		bKeep = bMidway || (Me.Doing == EDoing::Harry ? Apart < HarriesWithin && Me.BlowLeft <= 0.0 : Apart < FightsWithin);
		bKeep = bKeep && Field.Ground.Sees(Me.X, Me.Y, It.X, It.Y);
	}
	Bodies[Index].Aim = bKeep ? Aim : INDEX_NONE;
}

void UGloamWild::Spread(AGloamGameMode& Mode, const AGloamWizard* Hero)
{
	using namespace GloamWildLocal;
	int32 WithBody = 0;
	for (int32 i = 0; i < Field.Num; ++i) { if (Field.A[i].bUp && Field.A[i].bReal) { ++WithBody; } }
	int32 Awake = AGloamFoe::CountAwake(this);

	for (int32 i = 0; i < Field.Num; ++i)
	{
		FAnimal& Me = Field.A[i];
		AGloamFoe* Foe = Bodies[i].Foe.Get();
		if (!Foe || !Me.bUp || !Foe->IsUp()) { continue; }
		// Health goes both ways: sleep heals a body, a dot's blow hurts one.
		const float Now = Foe->HealthFraction();
		const float Wanted = static_cast<float>(Me.Health);
		if (Wanted > Now + 0.0005f) { Foe->Heal((Wanted - Now) * Foe->GetMaxHealth()); }
		else if (Wanted < Now - 0.0005f && !Me.bReal)
		{
			const float Lost = (Now - Wanted) * Foe->GetMaxHealth();
			Foe->Health = FMath::Max(Foe->Health - Lost, 1.f);
			Foe->HarmTaken.Foes += Lost;
		}

		BeginLiving(i, Me.Doing != EDoing::Hero);
		if (Me.Doing == EDoing::Hero) { continue; }                 // the brain has it

		const double Far = Hero ? FVector::Dist2D(ToWorld(Me.X, Me.Y), Hero->GetActorLocation()) : UE_BIG_NUMBER;
		Me.bNear = Far < Near;
		if (!Me.bReal)
		{
			const bool bRoom = WithBody < MostBodies && Awake < AGloamFoe::MostAwake - KeepsFree;
			if (Far < Near && (bRoom || (Far < Always && Awake < AGloamFoe::MostAwake)))
			{
				Embody(Mode, i);
				if (Me.bReal) { ++WithBody; ++Awake; }
			}
			else if (((i + Ticks) & 3) == 0) { MoveDot(Mode, i); }
		}
		else if (Far > NoLongerNear && !FGloamFoeHand::IsBusy(*Foe))
		{
			PutDown(i);
			--WithBody;
			--Awake;
		}
		if (Me.bReal)
		{
			Foe->FarFor = 0.f;
			FGloamFoeHand::NextIdle(*Foe, 60.f);                    // the rules say when it calls
			PickAim(i);
		}
	}
}

// ---------------------------------------------------------------- A floor that is kept

uint64 UGloamWild::Keep(const AGloamFoe& Foe)
{
	const UGloamWild* Wild = Get(&Foe);
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	if (Place < 0) { return 0; }
	const GloamWildRules::FPacked Small = Wild->Field.Pack(Place);
	static_assert(sizeof(Small) == sizeof(uint64), "Eight bytes for each animal");
	uint64 Out = 0;
	FMemory::Memcpy(&Out, &Small, sizeof(Out));
	return Out;
}

FVector UGloamWild::NestOf(const AGloamFoe& Foe)
{
	const UGloamWild* Wild = Get(&Foe);
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	return Place < 0 ? FVector::ZeroVector : Wild->ToWorld(Wild->Field.A[Place].HomeX, Wild->Field.A[Place].HomeY);
}

void UGloamWild::AfterHero(AGloamFoe& Foe)
{
	UGloamWild* Wild = Get(&Foe);
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	if (Place < 0) { return; }
	Wild->Field.TurnOnHero(Place, false);
	Wild->BeginLiving(Place, false);
}

TArray<FVector> UGloamWild::KeepLures(const UObject* WorldContext)
{
	TArray<FVector> Out;
	if (const UGloamWild* Wild = Get(WorldContext)) { for (const FLure& One : Wild->Lures) { Out.Add(FVector(One.At.X, One.At.Y, static_cast<double>(One.What))); } }
	return Out;
}

void UGloamWild::RestoreLures(const UObject* WorldContext, const TArray<FVector>& Kept)
{
	UGloamWild* Wild = Get(WorldContext);
	if (!Wild || Wild->bLaid) { return; }
	Wild->Lures.Reset();
	for (const FVector& One : Kept)
	{
		const int32 What = FMath::RoundToInt32(One.Z);
		if (What < 0 || What >= static_cast<int32>(GloamWildRules::EDraw::Count)) { continue; }
		FLure& Lure = Wild->Lures.AddDefaulted_GetRef();
		Lure.What = static_cast<GloamWildRules::EDraw>(What);
		Lure.At = FVector(One.X, One.Y, 0.0);
	}
}

uint64 UGloamWild::KeepSigns(const UObject* WorldContext)
{
	const UGloamWild* Wild = Get(WorldContext);
	if (!Wild) { return 0; }
	const AGloamWildSigns* Laid = Wild->Signs.Get();
	return Wild->SignsRead | (Laid ? Laid->KeepFound() : 0);
}

void UGloamWild::RestoreSigns(const UObject* WorldContext, uint64 Kept)
{
	if (UGloamWild* Wild = Get(WorldContext); Wild && !Wild->bSettled) { Wild->SignsRead = Kept; }
}

void UGloamWild::Restore(AGloamFoe& Foe, uint64 Kept, const FVector& Nest)
{
	UGloamWild* Wild = Kept != 0 ? Get(&Foe) : nullptr;
	const int32 Place = Wild ? Wild->PlaceOf(&Foe) : INDEX_NONE;
	AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
	if (Place < 0 || !Mode) { return; }
	GloamWildRules::FPacked Small;
	FMemory::Memcpy(&Small, &Kept, sizeof(Small));
	Wild->Field.Unpack(Place, Small);
	const FVector2D Home(Nest.X - Wild->Corner.X, Nest.Y - Wild->Corner.Y);
	if (!Nest.IsZero() && Wild->Field.Ground.OpenAt(Home.X, Home.Y))
	{
		Wild->Field.A[Place].HomeX = Home.X;
		Wild->Field.A[Place].HomeY = Home.Y;
	}
	if (Wild->Field.A[Place].bUp) { Foe.Health = FMath::Max(Foe.MaxHealth * static_cast<float>(Wild->Field.A[Place].Health), 1.f); }
	Wild->MoveDot(*Mode, Place);
}

// ---------------------------------------------------------------- Trying it out

void UGloamWild::BeginBrawl(int32 CountA, EGloamFoeKind A, int32 CountB, EGloamFoeKind B, float Seconds)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	GloamWildRules::ESort Sort = GloamWildRules::ESort::Siltling;
	if (!Mode || !Mode->IsFloorReady() || Mode->GetFloorInfo().Floor < 1 || Mode->GetFloorInfo().Width > GloamWildRules::MostWide || !SortOf(A, Sort) || !SortOf(B, Sort))
	{
		UE_LOG(LogGloam, Display, TEXT("wild: a brawl needs a floor and two kinds of animals"));
		return;
	}
	if (!bLaid)                                  // the first floor, or an arena
	{
		LayGround(*Mode);
		LaySpots(*Mode);
		bSettled = true;
	}
	Brawl = FBrawl();
	Brawl.bOn = true;
	Brawl.Lead = 5.f;
	Brawl.Left = Seconds;
	Brawl.CountA = CountA;
	Brawl.CountB = CountB;
	Brawl.A = A;
	Brawl.B = B;
}

void UGloamWild::TickBrawl(AGloamGameMode& Mode, const AGloamWizard* Hero, float DeltaTime)
{
	if (!Hero) { return; }
	if (Brawl.Lead > 0.f)
	{
		Brawl.Before += DeltaTime;
		++Brawl.FramesBefore;
		Brawl.Lead -= DeltaTime;
		if (Brawl.Lead > 0.f) { return; }
		const FVector Here(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
		auto Put = [&](EGloamFoeKind Kind, int32 Count, float Yaw)
		{
			for (int32 i = 0; i < Count; ++i)
			{
				const FVector Wanted = Here + FRotator(0.f, Yaw + 70.f * (Count > 1 ? static_cast<float>(i) / (Count - 1) - 0.5f : 0.f), 0.f).Vector() * 700.0;
				FGloamFoeSpawn Spawn;
				Spawn.Kind = Kind;
				Spawn.Floor = Mode.GetFloorInfo().Floor;
				Spawn.Location = Mode.ClampToFloor(Here, Wanted);
				Spawn.bNoRewards = true;
				Mode.SpawnFoe(Spawn);
			}
		};
		Put(Brawl.A, Brawl.CountA, 0.f);
		Put(Brawl.B, Brawl.CountB, 180.f);
		Field.bRestless = true;                 // nobody grows tired or full
		return;
	}
	Brawl.During += DeltaTime;
	++Brawl.FramesDuring;
	Brawl.Left -= DeltaTime;
	for (int32 i = Brawl.Back.Num() - 1; i >= 0; --i)
	{
		Brawl.Back[i].In -= DeltaTime;
		if (Brawl.Back[i].In > 0.f || Field.Num >= GloamWildRules::MostAnimals) { continue; }
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Brawl.Back[i].Kind;
		Spawn.Floor = Mode.GetFloorInfo().Floor;
		Spawn.Location = Brawl.Back[i].At;
		Spawn.bNoRewards = true;
		Brawl.Back.RemoveAt(i);
		Mode.SpawnFoe(Spawn);
	}
	if (Brawl.Left > 0.f) { return; }
	UE_LOG(LogGloam, Display, TEXT("wild: brawl over. %d fell, longest anybody stood idle %.2f s (5 allowed). Frame %.2f ms before, %.2f ms during"), Brawl.Felled, Brawl.WorstIdle,
		1000.0 * Brawl.Before / FMath::Max(Brawl.FramesBefore, 1), 1000.0 * Brawl.During / FMath::Max(Brawl.FramesDuring, 1));
	Field.bRestless = false;
	Brawl = FBrawl();
}

FString UGloamWild::Report() const
{
	using namespace GloamWildLocal;
	static const TCHAR* const Doings[] = { TEXT("roams"), TEXT("sleeps"), TEXT("grazes"), TEXT("eats"), TEXT("stalks"), TEXT("hunts"), TEXT("harries"), TEXT("flees"), TEXT("goes home"), TEXT("warns"), TEXT("defends"), TEXT("is after the hero") };
	static_assert(UE_ARRAY_COUNT(Doings) == static_cast<int32>(EDoing::Count), "A word for each doing");
	FString Out = FString::Printf(TEXT("wild: %d animals, watch %d, %d meetings, %d falls, %d born; a step takes %.3f ms, at most %.3f"),
		Field.Num, static_cast<int32>(Field.Watch), Field.Meetings, Field.Falls, Field.Births, NumSteps > 0 ? SumSteps / NumSteps : 0.0, WorstStep);
	for (int32 i = 0; i < Field.Num; ++i)
	{
		const FAnimal& One = Field.A[i];
		if (!One.bUp) { continue; }
		const FVector At = ToWorld(One.X, One.Y);
		Out += FString::Printf(TEXT("\n  %2d %-12s %-18s %5.0f %6.0f%s food %.2f rest %.2f safety %.2f health %.2f"), i, ANSI_TO_TCHAR(Row(One.Sort).Name), Doings[static_cast<int32>(One.Doing)],
			At.X, At.Y, One.bReal ? TEXT(" *") : TEXT("  "), One.Food, One.Rest, One.Safety, One.Health);
	}
	return Out;
}

#if !UE_BUILD_SHIPPING
namespace GloamWildLocal
{
	EGloamFoeKind Named(const FString& Word, EGloamFoeKind Otherwise)
	{
		for (int32 i = 0; i < NumSorts; ++i)
		{
			const UEnum* Names = StaticEnum<EGloamFoeKind>();
			if (Names && Names->GetNameStringByValue(static_cast<int64>(Kinds[i])).Equals(Word, ESearchCase::IgnoreCase)) { return Kinds[i]; }
		}
		return Otherwise;
	}

	void WildCommand(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamWild* Wild = UGloamWild::Get(World);
		if (Wild) { UE_LOG(LogGloam, Display, TEXT("%s"), *Wild->Report()); }
	}

	void BrawlCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamWild* Wild = UGloamWild::Get(World);
		if (!Wild) { return; }
		const int32 CountA = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, 20) : 8;
		const int32 CountB = Args.Num() > 2 ? FMath::Clamp(FCString::Atoi(*Args[2]), 1, 20) : 4;
		Wild->BeginBrawl(CountA, Named(Args.Num() > 1 ? Args[1] : FString(), EGloamFoeKind::KelpHound), CountB, Named(Args.Num() > 3 ? Args[3] : FString(), EGloamFoeKind::RustBoar),
			Args.Num() > 4 ? FMath::Clamp(FCString::Atof(*Args[4]), 10.f, 3600.f) : 600.f);
	}

	FAutoConsoleCommandWithWorldAndArgs WildConsole(TEXT("Gloam.Wild"), TEXT("What every animal of this floor is doing"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&WildCommand));
	FAutoConsoleCommandWithWorldAndArgs BrawlConsole(TEXT("Gloam.Wild.Brawl"),
		TEXT("Two kinds against each other around the hero, whom they ignore: Gloam.Wild.Brawl [8 KelpHound 4 RustBoar 600]. The last number is seconds. The log says how it went"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BrawlCommand));
}
#endif
