#include "GloamRegionRooms.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamDebris.h"
#include "GloamFloorBuilder.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamLayout.h"
#include "GloamRegionHazards.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamSleeper.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamHdProps.h"
#include "Hero/GloamSpellCaster.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "GloamRegionRooms"

// ---------------------------------------------------------------- Planning

namespace GloamRegionPlanLocal
{
	using GloamSetPieces::FScene;

	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };        // of a thing that leans on the wall of that side
	constexpr float ToCamera = 225.f;
	constexpr int32 TubesApart = 8;                                 // cells, by the shortest way
	constexpr int32 TubesLeast = 5;                                 // on small floors

	const FVector CarouselSize(460.0, 460.0, 400.0);
	const FVector TowerSize(240.0, 240.0, 460.0);
	const FVector TubeSize(130.0, 160.0, 270.0);
	const FVector HeartSize(300.0, 280.0, 360.0);
	const FVector HarpSize(90.0, 340.0, 330.0);
	const FVector FerrySize(640.0, 300.0, 320.0);
	const FVector PoolSize(380.0, 380.0, 36.0);

	FVector Turned(float Yaw, double Away) { return FRotator(0.f, Yaw, 0.f).Vector() * Away; }

	struct FLean { FIntPoint Cell; int32 Side; };

	struct FPlanner
	{
		FScene& S;
		FGloamSetPlan& Out;

		bool IsDoorway(const FIntPoint& Cell) const
		{
			for (const FIntPoint& Way : Ways) { if (S.Plan.At(Cell + Way) == EGloamCell::Passage) { return true; } }
			return false;
		}

		// Free cells of a room that have a tall wall behind them, in no order.
		TArray<FLean> Leans(const FGloamRoom& Room) const
		{
			TArray<FLean> List;
			for (const FIntPoint& Cell : Room.Cells)
			{
				if (S.Taken.Contains(Cell) || S.KeepOpen.Contains(Cell) || !S.Plan.IsOpen(Cell) || IsDoorway(Cell)) { continue; }
				for (int32 Side = 0; Side < 2; ++Side) { if (S.Plan.At(Cell + Ways[Side]) == EGloamCell::Void) { List.Add({ Cell, Side }); break; } }
			}
			for (int32 Index = List.Num() - 1; Index > 0; --Index) { List.Swap(Index, S.Dice.RandRange(0, Index)); }
			return List;
		}

		void Thing(const TCHAR* Mesh, const FVector& Size, const FVector& At, float Yaw, bool bSolid)
		{
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Mesh;
			Made.At = At;
			Made.Yaw = Yaw;
			Made.Size = Size;
			Made.bSolid = bSolid;
		}

		void Work(EGloamRegionWork Kind, const FVector& At, float Yaw, const FVector& Handle, float Reach)
		{
			FGloamRegionWork& Made = Out.Region.AddDefaulted_GetRef();
			Made.Kind = Kind;
			Made.At = At;
			Made.Yaw = Yaw;
			Made.HandleAt = Handle;
			Made.HandleReach = Reach;
		}

		// Free ground around a cell, for the hero and for what comes at him.
		void Clear(const FIntPoint& Cell)
		{
			S.Taken.Add(Cell);
			for (const FIntPoint& Way : Ways) { S.KeepOpen.Add(Cell + Way); }
		}

		// Something that leans on a tall wall, with its handle before it. The cell before it stays free.
		bool Lean(const FGloamRoom& Room, EGloamRegionWork Kind, const TCHAR* Mesh, const FVector& Size, float Reach)
		{
			S.Grid.FlowFrom(S.Facts.Start);
			for (const FLean& Spot : Leans(Room))
			{
				if (S.Grid.StepsAt(Spot.Cell) == MAX_int32) { continue; }
				const FVector Way(Ways[Spot.Side].X, Ways[Spot.Side].Y, 0.0);
				const FVector At = S.Facts.CellToWorld(Spot.Cell) + Way * (GloamConst::CellSize * 0.5 - 12.0 - Size.X * 0.5);
				const float Yaw = FacingYaw[Spot.Side];
				if (!GloamSetPieces::Claim(S, Size, At, Yaw)) { continue; }
				Thing(Mesh, Size, At, Yaw, true);
				Work(Kind, At, Yaw, At - Way * (Size.X * 0.5 + 70.0), Reach);
				S.Taken.Add(Spot.Cell);
				S.KeepOpen.Add(Spot.Cell);
				S.KeepOpen.Add(Spot.Cell - Ways[Spot.Side]);
				return true;
			}
			return false;
		}
	};
}

bool GloamRegionRooms::Owns(EGloamRoomSet Set) { return Set >= EGloamRoomSet::Carousel && Set <= EGloamRoomSet::DreamPool; }

bool GloamRegionRooms::Dress(GloamSetPieces::FScene& Scene, int32 RoomIndex, FGloamSetPlan& Out)
{
	using namespace GloamRegionPlanLocal;
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	FPlanner P{ Scene, Out };
	const FVector Heart = Scene.Facts.CellToWorld(Room.Centre);
	auto Glow = [&Out](const FVector& At, float Candela, float Radius) { Out.Glows.Add({ At, Candela, Radius }); };
	const FVector Front = Turned(ToCamera, 1.0);

	switch (Room.Set)
	{
	case EGloamRoomSet::Carousel:
		if (!GloamSetPieces::Claim(Scene, CarouselSize, Heart, ToCamera)) { break; }
		P.Work(EGloamRegionWork::Carousel, Heart, ToCamera, Heart + Front * 310.0, 200.f);
		P.Clear(Room.Centre);
		Glow(Heart + Front * 260.0 + FVector(0.0, 0.0, 170.0), 26.f, 900.f);
		break;

	case EGloamRoomSet::ClockTower:
		if (!GloamSetPieces::Claim(Scene, TowerSize, Heart, ToCamera)) { break; }
		P.Thing(TEXT("SM_ClockTower"), TowerSize, Heart, ToCamera, true);
		P.Work(EGloamRegionWork::ClockTower, Heart, ToCamera, Heart + Front * 190.0, 190.f);
		P.Clear(Room.Centre);
		Glow(Heart + Front * 190.0 + FVector(0.0, 0.0, 210.0), 20.f, 850.f);
		break;

	case EGloamRoomSet::TinOrchestra:
		// The hero climbs onto it, so only the players stand in the way; AGloamRegionRooms builds the deck.
		P.Work(EGloamRegionWork::Orchestra, Heart, ToCamera, Heart + Front * 128.0, 175.f);
		for (const FVector& Player : { FVector(-70.0, 92.0, 0.0), FVector(-70.0, -92.0, 0.0), FVector(-110.0, 0.0, 0.0) })
		{
			Scene.Grid.AddDisc(Heart + FRotator(0.f, ToCamera, 0.f).RotateVector(Player), 40.f);
		}
		P.Clear(Room.Centre);
		Glow(Heart + FVector(0.0, 0.0, 190.0), 26.f, 950.f);
		break;

	case EGloamRoomSet::PostTubes:
	{
		// The other end stands in a room some way off. Without a second end there is none at all.
		const FGloamFlowGrid::FMark Before = Scene.Grid.Save();
		const int32 Things = Out.Things.Num();
		const int32 Works = Out.Region.Num();
		if (!P.Lean(Room, EGloamRegionWork::PostTube, TEXT("SM_PostTube"), TubeSize, 170.f)) { break; }
		const TArray<int32> Steps = GloamLayouts::Distances(Scene.Plan, Scene.Facts.WorldToCell(Out.Region.Last().HandleAt));
		TArray<int32> Order;
		for (int32 Index = 0; Index < Scene.Plan.Rooms.Num(); ++Index)
		{
			const FGloamRoom& There = Scene.Plan.Rooms[Index];
			if (Index != RoomIndex && !There.bHub && There.Set < EGloamRoomSet::Carousel && There.Cells.Num() >= 9) { Order.Add(Index); }
		}
		for (int32 Index = Order.Num() - 1; Index > 0; --Index) { Order.Swap(Index, Scene.Dice.RandRange(0, Index)); }
		bool bPair = false;
		for (const int32 Least : { TubesApart, TubesLeast })
		{
			for (const int32 Index : Order)
			{
				if (bPair) { break; }
				const FGloamRoom& There = Scene.Plan.Rooms[Index];
				const int32 At = There.Centre.Y * Scene.Plan.Width + There.Centre.X;
				if (!Steps.IsValidIndex(At) || Steps[At] == INDEX_NONE || Steps[At] < Least + 2) { continue; }
				bPair = P.Lean(There, EGloamRegionWork::PostTube, TEXT("SM_PostTube"), TubeSize, 170.f);
			}
		}
		if (!bPair)
		{
			Out.Things.SetNum(Things);
			Out.Region.SetNum(Works);
			Scene.Grid.Restore(Before);                 // the discs of the first one stay in the grid; they lie against a wall
			break;
		}
		for (int32 Index = Works; Index < Out.Region.Num(); ++Index) { Glow(Out.Region[Index].HandleAt + FVector(0.0, 0.0, 150.0), 15.f, 620.f); }
		break;
	}

	case EGloamRoomSet::SleepingHeart:
		if (!GloamSetPieces::Claim(Scene, HeartSize, Heart, ToCamera)) { break; }
		P.Work(EGloamRegionWork::Heart, Heart, ToCamera, Heart, 0.f);
		P.Clear(Room.Centre);
		Glow(Heart + Front * 200.0 + FVector(0.0, 0.0, 120.0), 24.f, 900.f);
		break;

	case EGloamRoomSet::NerveHarp:
		if (P.Lean(Room, EGloamRegionWork::Harp, TEXT("SM_NerveHarp"), HarpSize, 200.f)) { Glow(Out.Region.Last().HandleAt + FVector(0.0, 0.0, 150.0), 18.f, 750.f); }
		break;

	case EGloamRoomSet::SwallowedFerry:
	{
		FIntPoint Low(MAX_int32, MAX_int32);
		FIntPoint High(-1, -1);
		for (const FIntPoint& C : Room.Cells)
		{
			Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
			High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
		}
		const bool bAlongX = High.X - Low.X >= High.Y - Low.Y;
		for (const bool bX : { bAlongX, !bAlongX })
		{
			const float Yaw = bX ? 0.f : 90.f;
			if (!GloamSetPieces::Claim(Scene, FerrySize, Heart, Yaw)) { continue; }
			P.Thing(TEXT("SM_SwallowedFerry"), FerrySize, Heart, Yaw, true);
			// The horn is reached from the side of the camera.
			const FVector Side = bX ? FVector(0.0, -1.0, 0.0) : FVector(-1.0, 0.0, 0.0);
			P.Work(EGloamRegionWork::Ferry, Heart, Yaw, Heart + Side * 225.0, 260.f);
			P.Clear(Room.Centre);
			Glow(Heart + Side * 230.0 + FVector(0.0, 0.0, 140.0), 22.f, 950.f);
			break;
		}
		break;
	}

	case EGloamRoomSet::DreamPool:
		P.Thing(TEXT("SM_DreamPool"), PoolSize, Heart, ToCamera, false);
		P.Work(EGloamRegionWork::DreamPool, Heart, ToCamera, Heart, 250.f);
		P.Clear(Room.Centre);
		Glow(Heart + FVector(0.0, 0.0, 110.0), 20.f, 850.f);
		break;

	default:
		return false;
	}
	return true;
}

// ---------------------------------------------------------------- The actor

namespace GloamRegionRoomsLocal
{
	constexpr float Awake = 2600.f;
	constexpr float ViewSlope = 1.28f;                  // tangent of the camera's pitch, as in GloamFloorBuilder
	constexpr float CarouselStart = 0.8f;
	constexpr float CarouselRuns = 6.f;
	constexpr float CarouselRests = 25.f;
	constexpr float CarouselReach = 300.f;
	constexpr float CarouselEvery = 0.5f;
	constexpr float ShySeconds = 2.f;
	constexpr float ShyReach = 520.f;
	constexpr float ClockStops = 3.f;
	constexpr float ClockSlows = 0.3f;
	constexpr float TubeSeconds = 0.6f;
	constexpr float TubeMouth = 250.f;
	constexpr float TubePuff = 220.f;
	constexpr float MusicSeconds = 8.f;
	constexpr float MusicHeard = 2000.f;
	constexpr float MusicClear = 1200.f;
	constexpr float MusicHaste = 0.2f;
	constexpr float StageReach = 250.f;
	constexpr float DeckHigh = 26.f;
	constexpr float HeartReach = 420.f;
	constexpr float HeartRests = 3.f;
	constexpr float HarpHears = 3000.f;
	constexpr float HornReach = 900.f;
	constexpr float HornStuns = 2.f;
	constexpr float HornChest = 1.1f;
	constexpr float HornBrings = 6.f;
	constexpr float HornWorth = 8.25f;                  // one and a half times the middle of a usual group
	constexpr float TwinSeconds = 15.f;
	constexpr float TwinShare = 0.4f;
	const FLinearColor Amber(1.f, 0.72f, 0.36f);
	const FLinearColor Rose(1.f, 0.55f, 0.5f);
	const FLinearColor Mist(0.7f, 0.88f, 1.f);

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
}

AGloamRegionRooms::AGloamRegionRooms()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

AGloamRegionRooms* AGloamRegionRooms::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) { return nullptr; }
	for (TActorIterator<AGloamRegionRooms> It(World); It; ++It) { if (!It->IsActorBeingDestroyed()) { return *It; } }
	return nullptr;
}

void AGloamRegionRooms::Arrive(AGloamGameMode* InMode, const FGloamSetPlan& Plan)
{
	if (!InMode || !InMode->GetWorld()) { return; }
	AGloamRegionHazards::LayRails(InMode, Plan.Rails);
	if (Plan.Region.Num() == 0) { return; }
	if (AGloamRegionRooms* Made = InMode->GetWorld()->SpawnActor<AGloamRegionRooms>()) { Made->Fill(InMode, Plan.Region); }
}

void AGloamRegionRooms::Fill(AGloamGameMode* InMode, const TArray<FGloamRegionWork>& Plan)
{
	using namespace GloamRegionRoomsLocal;
	Mode = InMode;
	Dice.Initialize(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0x3C0Du)));
	Works.SetNum(Plan.Num());
	int32 Lonely = INDEX_NONE;                              // the first tube of a pair
	for (int32 Index = 0; Index < Plan.Num(); ++Index)
	{
		FWork& One = Works[Index];
		One.Plan = Plan[Index];
		const FVector At = One.Plan.At;
		switch (One.Plan.Kind)
		{
		case EGloamRegionWork::Carousel:
			MakeBody(One, TEXT("SM_Carousel"));
			// Two boxes make a round thing round enough to slide along.
			for (const float Yaw : { 0.f, 45.f }) { MakeBlock(At, FVector(400.0, 400.0, 260.0), One.Plan.Yaw + Yaw); }
			MakeHandle(One, Index, LOCTEXT("VerbCarousel", "Start the carousel"));
			break;
		case EGloamRegionWork::ClockTower:
			MakeHandle(One, Index, LOCTEXT("VerbTower", "Pull the chain"));
			break;
		case EGloamRegionWork::PostTube:
			MakeHandle(One, Index, LOCTEXT("VerbTube", "Step into the post tube"));
			if (Lonely == INDEX_NONE) { Lonely = Index; }
			else { One.Other = Lonely; Works[Lonely].Other = Index; Lonely = INDEX_NONE; }
			break;
		case EGloamRegionWork::Orchestra:
			MakeBody(One, TEXT("SM_Bandstand"));
			// An eight-sided deck out of four long boxes, and one for the players at the back.
			for (const float Yaw : { 0.f, 45.f, 90.f, 135.f }) { MakeBlock(At, FVector(448.0, 186.0, DeckHigh), One.Plan.Yaw + Yaw, true); }
			MakeBlock(At + FRotator(0.f, One.Plan.Yaw, 0.f).RotateVector(FVector(-120.0, 0.0, 0.0)), FVector(90.0, 230.0, 150.0), One.Plan.Yaw);
			MakeHandle(One, Index, LOCTEXT("VerbKey", "Wind the key"));
			break;
		case EGloamRegionWork::Heart:
			MakeBody(One, TEXT("SM_SleeperHeart"));
			for (const float Yaw : { 0.f, 45.f }) { MakeBlock(At, FVector(230.0, 220.0, 260.0), One.Plan.Yaw + Yaw); }
			One.Clock = HeartRests;
			break;
		case EGloamRegionWork::Harp:
			MakeHandle(One, Index, LOCTEXT("VerbHarp", "Stroke the harp"));
			break;
		case EGloamRegionWork::Ferry:
			MakeHandle(One, Index, LOCTEXT("VerbHorn", "Blow the horn"));
			break;
		case EGloamRegionWork::DreamPool:
			MakeHandle(One, Index, LOCTEXT("VerbPool", "Look into the pool"));
			break;
		default:
			break;
		}
	}
}

void AGloamRegionRooms::MakeBody(FWork& One, FName Mesh)
{
	USceneComponent* Seat = NewObject<USceneComponent>(this);
	Seat->SetMobility(EComponentMobility::Movable);
	Seat->SetupAttachment(Base);
	Seat->SetRelativeLocationAndRotation(One.Plan.At, FRotator(0.f, One.Plan.Yaw, 0.f));
	Seat->RegisterComponent();
	Parts.Add(Seat);
	One.Seat = Seat;
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetMobility(EComponentMobility::Movable);
	Body->SetupAttachment(Seat);
	Body->RegisterComponent();
	Parts.Add(Body);
	One.Body = Body;
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, Mesh); }
}

void AGloamRegionRooms::MakeBlock(const FVector& At, const FVector& Size, float Yaw, bool bStep)
{
	UBoxComponent* Block = NewObject<UBoxComponent>(this);
	Block->SetupAttachment(Base);
	Block->SetRelativeLocationAndRotation(FVector(At.X, At.Y, Size.Z * 0.5), FRotator(0.f, Yaw, 0.f));
	Block->SetBoxExtent(Size * 0.5, false);
	Block->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	Block->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Block->SetGenerateOverlapEvents(false);
	Block->SetCanEverAffectNavigation(true);
	Block->CanCharacterStepUpOn = bStep ? ECB_Yes : ECB_No;
	Block->RegisterComponent();
	Parts.Add(Block);
}

AGloamUsable* AGloamRegionRooms::MakeHandle(FWork& One, int32 Index, const FText& Verb)
{
	AGloamUsable* Thing = Mode->PlaceUsable(EGloamUsable::RoomThing, One.Plan.HandleAt);
	if (!Thing) { return nullptr; }
	Thing->SetVerb(Verb);
	Thing->SetReach(One.Plan.HandleReach);
	Thing->SetLight(GloamRegions::IsNew(Mode->GetFloorInfo().Biome) && Mode->GetFloorInfo().Biome == EGloamBiome::Maw ? GloamRegionRoomsLocal::Rose : GloamRegionRoomsLocal::Amber, 7.f, 380.f);
	Thing->OnUsed.BindUObject(this, &AGloamRegionRooms::Pulled, Index);
	One.Handle = Thing;
	return Thing;
}

// ---------------------------------------------------------------- From outside

bool AGloamRegionRooms::FindWork(EGloamRegionWork Kind, FVector& Out) const
{
	for (const FWork& One : Works)
	{
		if (One.Plan.Kind != Kind && Kind != EGloamRegionWork::Count) { continue; }
		Out = One.Plan.HandleReach > 0.f ? One.Plan.HandleAt : One.Plan.At - FVector(200.0, 200.0, 0.0);
		return true;
	}
	return false;
}

void AGloamRegionRooms::UseFirst(AGloamWizard* Wizard)
{
	if (!Wizard) { return; }
	int32 Best = INDEX_NONE;
	double BestFar = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Works.Num(); ++Index)
	{
		const double Far = FVector::DistSquared2D(Works[Index].Plan.At, Wizard->GetActorLocation());
		if (Far < BestFar) { BestFar = Far; Best = Index; }
	}
	if (Best == INDEX_NONE) { return; }
	if (AGloamUsable* Thing = Works[Best].Handle.Get()) { Thing->Use(Wizard); }
	else if (Works[Best].Plan.Kind == EGloamRegionWork::Heart) { Smashed(this, Works[Best].Plan.At, Works[Best].Plan.At, 10.f); }
}

FString AGloamRegionRooms::Report() const
{
	FString Line;
	for (const FWork& One : Works) { Line += FString::Printf(TEXT(" %s(%d)"), GloamRegions::WorkName(One.Plan.Kind), static_cast<int32>(One.State)); }
	return Line.IsEmpty() ? FString(TEXT(" none")) : Line;
}

int32 AGloamRegionRooms::Smashed(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach)
{
	AGloamRegionRooms* Here = Find(WorldContext);
	int32 Count = 0;
	if (!Here) { return 0; }
	for (FWork& One : Here->Works)
	{
		if (One.Plan.Kind != EGloamRegionWork::Heart || One.State != Ready || One.Clock < GloamRegionRoomsLocal::HeartRests) { continue; }
		if (FMath::PointDistToSegment(One.Plan.At, GloamRegionRoomsLocal::Flat(From), GloamRegionRoomsLocal::Flat(To)) > Reach + 150.0) { continue; }
		One.State = Starting;                               // it beats in the next tick: this call comes from inside a blow
		++Count;
	}
	return Count;
}

void AGloamRegionRooms::AddMarks(const UObject* WorldContext, TArray<FVector>& Out)
{
	const AGloamRegionRooms* Here = Find(WorldContext);
	if (!Here || !Here->Mode) { return; }
	if (Here->bShowsExit) { Out.Add(Here->Mode->GetFloorInfo().CellToWorld(Here->Mode->GetFloorInfo().Exit)); }
	if (Here->bShowsChest) { Out.Add(Here->ChestAt); }
	const AGloamFloorBuilder* Builder = Here->Mode->Builder;
	for (const int32 Nook : Here->Found) { if (Builder && Nook < Builder->NumNooks() && !Builder->IsNookOpen(Nook)) { Out.Add(Builder->NookWall(Nook)); } }
}

void AGloamRegionRooms::Pulled(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamRegionRoomsLocal;
	if (!Works.IsValidIndex(Index) || !Mode || !Mode->IsFloorReady() || !Thing || !Wizard) { return; }
	FWork& One = Works[Index];
	if (One.State != Ready) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	Wizard->Perform(EGloamAct::Use, 0.7f);
	switch (One.Plan.Kind)
	{
	case EGloamRegionWork::Carousel:
		One.State = Starting;
		One.Clock = 0.f;
		Thing->SetReady(false);
		if (Fx) { Fx->Cue(EGloamCue::Lever, One.Plan.HandleAt); Fx->Cue(EGloamCue::Overwind, One.Plan.At, 0.8f); }
		break;
	case EGloamRegionWork::ClockTower:
		StrikeClock(One);
		Thing->SetReady(false);
		break;
	case EGloamRegionWork::PostTube:
		StartTravel(Index, Wizard);
		break;
	case EGloamRegionWork::Orchestra:
		One.State = Running;
		One.Clock = One.Beat = 0.f;
		One.Count = 0;
		Thing->SetReady(false);
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && !Foe->IsBoss() && FVector::Dist2D(Foe->GetActorLocation(), One.Plan.At) < MusicHeard) { Foe->DrawTo(Thing, 3.5f); }
		}
		if (Fx) { Fx->Cue(EGloamCue::Overwind, One.Plan.HandleAt, 1.2f); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("StageHint", "Everybody is coming to listen. Stay on the stage: your hands are quicker there."), Amber); }
		break;
	case EGloamRegionWork::Harp:
		StrokeHarp(One);
		Thing->SetReady(false);
		break;
	case EGloamRegionWork::Ferry:
	{
		One.State = Running;
		One.Clock = 0.f;
		One.Count = 0;
		Thing->SetReady(false);
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBuried() && FVector::Dist2D(Foe->GetActorLocation(), One.Plan.At) < HornReach) { Foe->Stagger(HornStuns, false); }
		}
		// Whatever lies loose slides away from the ship.
		FGloamHit Cough;
		Cough.PushSpeed = 700.f;
		Cough.Origin = One.Plan.At;
		GloamDebris::BlowLanded(this, One.Plan.At, One.Plan.At, 600.f, Cough);
		GloamSleeper::Heard(this, GloamSleeper::ENoise::Horn, One.Plan.At);
		Wizard->Shake(0.7f);
		if (Fx)
		{
			Fx->Cue(EGloamCue::BossRoar, One.Plan.At, 0.45f);
			Fx->Cue(EGloamCue::DeepToll, One.Plan.At, 0.7f);
			Fx->Ring(One.Plan.At, HornReach, 0.9f, EGloamElement::Force);
			for (int32 Way = 0; Way < 12; ++Way) { Fx->Motes(EGloamMote::Dust, One.Plan.At + FRotator(0.f, Way * 30.f, 0.f).Vector() * 260.0 + FVector(0.0, 0.0, 14.0), FRotator(0.f, Way * 30.f, 0.f).Vector(), 6, 640.f, 0.25f, 1.5f); }
		}
		break;
	}
	case EGloamRegionWork::DreamPool:
		LookIntoPool(One, Wizard);
		Thing->SetReady(false);
		break;
	default:
		break;
	}
	if (One.State == Spent || !Thing->CanUse()) { Thing->SetLight(Amber, 0.f); }
}

// ---------------------------------------------------------------- Every frame

void AGloamRegionRooms::Tick(float DeltaTime)
{
	using namespace GloamRegionRoomsLocal;
	Super::Tick(DeltaTime);
	if (TravelLeft > 0.f) { TickTravel(DeltaTime); }
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Mode->IsFloorReady() || !Wizard) { return; }
	const FVector Hero = Flat(Wizard->GetActorLocation());
	for (FWork& One : Works)
	{
		const bool bNear = FVector::DistSquared2D(One.Plan.At, Hero) < FMath::Square(Awake);
		// What has been set going runs on, whether anybody looks or not.
		if (!bNear && One.State != Starting && One.State != Running) { One.Clock += DeltaTime; if (One.State == Ready || One.Plan.Kind != EGloamRegionWork::Carousel) { continue; } }
		else { One.Clock += DeltaTime; }
		switch (One.Plan.Kind)
		{
		case EGloamRegionWork::Carousel:   TickCarousel(One, DeltaTime); Hide(One, 400.f, 230.f, DeltaTime, Hero); break;
		case EGloamRegionWork::ClockTower: TickClock(One, DeltaTime, Hero); break;
		case EGloamRegionWork::Orchestra:  TickStage(One, DeltaTime, Hero); break;
		case EGloamRegionWork::Heart:      TickHeart(One, DeltaTime); Hide(One, 360.f, 150.f, DeltaTime, Hero); break;
		case EGloamRegionWork::Harp:       TickHarp(One, DeltaTime, Hero); break;
		case EGloamRegionWork::Ferry:      TickFerry(One, DeltaTime); break;
		default: break;
		}
	}
}

// The same rule by which the builder's tall things sink. The boxes that stop a body stay where they are.
void AGloamRegionRooms::Hide(FWork& One, float High, float Radius, float DeltaTime, const FVector& Hero)
{
	if (!One.Seat) { return; }
	const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
	const FVector2D Toward(-FMath::Cos(Angle), -FMath::Sin(Angle));
	const FVector2D Off = FVector2D(One.Plan.At) - FVector2D(Hero);
	float Goal = 0.f;
	if (Off.SizeSquared() < FMath::Square(900.0))
	{
		const double Along = Off | Toward;
		const double Aside = FMath::Abs(Off ^ Toward);
		if (Along > 10.0 && Aside < Radius + 48.0) { Goal = static_cast<float>(FMath::Max(0.0, High - FMath::Max(50.0, FMath::Max(0.0, Along - Radius) * GloamRegionRoomsLocal::ViewSlope))); }
	}
	if (FMath::IsNearlyEqual(One.Sunk, Goal, 0.5f)) { return; }
	One.Sunk = FMath::FInterpConstantTo(One.Sunk, Goal, DeltaTime, Goal > One.Sunk ? 1500.f : 700.f);
	One.Seat->SetRelativeLocation(FVector(One.Plan.At.X, One.Plan.At.Y, -One.Sunk));
}

void AGloamRegionRooms::Hurt(const FVector& At, float Radius, float Share, float Push)
{
	FGloamHit Hit;
	Hit.Amount = 22.f * Share * GloamRules::FoeHealthScale(FMath::Max(1, Mode->GetFloorInfo().Floor));
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.bStagger = true;
	AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Foe, nullptr, false);       // the thing itself would stand in its own line of sight
}

int32 AGloamRegionRooms::AwakeWithin(const FVector& At, float Radius) const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		Count += Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Radius) ? 1 : 0;
	}
	return Count;
}

// ---------------------------------------------------------------- Carousel

void AGloamRegionRooms::TickCarousel(FWork& One, float DeltaTime)
{
	using namespace GloamRegionRoomsLocal;
	UGloamFx* Fx = UGloamFx::Get(this);
	const float Wanted = One.State == Running ? 240.f : (One.State == Starting ? 70.f : 0.f);
	One.Speed = FMath::FInterpConstantTo(One.Speed, Wanted, DeltaTime, Wanted > One.Speed ? 260.f : 90.f);
	if (One.Speed > 0.f && One.Seat)
	{
		One.Turn = FMath::Fmod(One.Turn + One.Speed * DeltaTime, 360.f);
		One.Seat->SetRelativeRotation(FRotator(0.f, One.Plan.Yaw + One.Turn, 0.f));
	}
	switch (One.State)
	{
	case Starting:
		if (One.Clock < CarouselStart) { return; }
		One.State = Running;
		One.Clock = 0.f;
		One.Beat = 0.f;
		One.Count = 0;
		One.Beaten.Reset();
		return;
	case Running:
	{
		One.Beat -= DeltaTime;
		// Whoever has been struck once keeps away from it for a while.
		for (FBeaten& Each : One.Beaten)
		{
			AGloamFoe* Foe = Each.Foe.Get();
			Each.Shy -= DeltaTime;
			if (!Foe || !Foe->IsUp() || Foe->IsBoss() || Each.Shy <= 0.f) { continue; }
			const FVector Off = Flat(Foe->GetActorLocation()) - One.Plan.At;
			if (Off.SizeSquared2D() < FMath::Square(ShyReach)) { Foe->AddActorWorldOffset(Off.GetSafeNormal2D() * (170.f * DeltaTime), true); }
		}
		if (One.Beat <= 0.f)
		{
			One.Beat += CarouselEvery;
			static const float Tune[] = { 1.f, 1.26f, 1.5f, 1.26f, 1.12f, 1.33f, 1.68f, 1.5f };
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
			{
				AGloamFoe* Foe = Entry.Get();
				if (!Foe || !Foe->IsUp() || FVector::DistSquared2D(Foe->GetActorLocation(), One.Plan.At) > FMath::Square(CarouselReach + Foe->GetSimpleCollisionRadius())) { continue; }
				if (!One.Beaten.ContainsByPredicate([Foe](const FBeaten& Each) { return Each.Foe.Get() == Foe; })) { One.Beaten.Add({ Foe, ShySeconds }); }
			}
			Hurt(One.Plan.At, CarouselReach, 1.f, 640.f);
			// The hero's side is pushed and not hurt.
			FGloamHit Shove;
			Shove.PushSpeed = 420.f;
			Shove.Origin = One.Plan.At;
			Shove.bStatus = false;
			AGloamCreature::HitCircle(GetWorld(), One.Plan.At, CarouselReach - 40.f, Shove, EGloamTeam::Hero, nullptr, false);
			if (Fx)
			{
				Fx->Cue(EGloamCue::WispChime, One.Plan.At, Tune[One.Count % UE_ARRAY_COUNT(Tune)]);
				Fx->Ring(One.Plan.At, CarouselReach, 0.45f, EGloamElement::Force);
				for (int32 Horse = 0; Horse < 6; ++Horse)
				{
					const FRotator Way(0.f, One.Turn + Horse * 60.f, 0.f);
					Fx->Motes(EGloamMote::Glint, One.Plan.At + Way.Vector() * 260.0 + FVector(0.0, 0.0, 90.0), Way.RotateVector(FVector::RightVector), 3, 340.f, 0.3f, 1.1f, Amber);
				}
			}
			++One.Count;
		}
		if (One.Clock < CarouselRuns) { return; }
		One.State = Resting;
		One.Clock = 0.f;
		One.Beaten.Reset();
		if (Fx) { Fx->Cue(EGloamCue::MachineFold, One.Plan.At, 0.7f); }
		return;
	}
	case Resting:
		if (One.Clock < CarouselRests) { return; }
		One.State = Ready;
		if (AGloamUsable* Lever = One.Handle.Get()) { Lever->SetReady(true); Lever->SetLight(Amber, 7.f, 380.f); }
		if (Fx) { Fx->Cue(EGloamCue::WispChime, One.Plan.At, 0.8f); }
		return;
	default:
		return;
	}
}

// ---------------------------------------------------------------- Clock tower

TArray<FVector> AGloamRegionRooms::WayTo(const FIntPoint& From, const FIntPoint& To, int32 Most) const
{
	TArray<FVector> Way;
	const FGloamLayout& Layout = Mode->Layout;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	int32 Link = INDEX_NONE;
	bool bTop = false;
	const FIntPoint Goal = Layout.Levels.IsSame(From, To) ? To : GloamLevels::FirstGoal(Layout, From, To, Link, bTop);
	const TArray<int32> Steps = GloamLayouts::Distances(Layout, Goal);
	auto StepsAt = [&Steps, &Layout](const FIntPoint& C) { return Layout.InGrid(C) && Steps.IsValidIndex(C.Y * Layout.Width + C.X) ? Steps[C.Y * Layout.Width + C.X] : INDEX_NONE; };
	FIntPoint Now = From;
	int32 Left = StepsAt(Now);
	while (Left > 0 && Way.Num() < Most)
	{
		FIntPoint Next = Now;
		for (const FIntPoint& Side : GloamRegionPlanLocal::Ways)
		{
			const int32 There = StepsAt(Now + Side);
			if (There != INDEX_NONE && There < Left) { Left = There; Next = Now + Side; }
		}
		if (Next == Now) { break; }
		Now = Next;
		Way.Add(Info.CellToWorld(Now));
	}
	return Way;
}

void AGloamRegionRooms::ShowWay(const TArray<FVector>& Way, const FLinearColor& Colour)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx) { return; }
	for (int32 Index = 0; Index + 1 < Way.Num(); ++Index)
	{
		const FVector Along = (Way[Index + 1] - Way[Index]).GetSafeNormal2D();
		Fx->Motes(EGloamMote::Glint, Way[Index] + FVector(0.0, 0.0, 30.0), Along, 4, 300.f, 0.12f, 1.2f, Colour);
	}
}

void AGloamRegionRooms::StrikeClock(FWork& One)
{
	using namespace GloamRegionRoomsLocal;
	One.State = Running;
	One.Clock = 0.f;
	One.Beat = 0.8f;
	One.Count = 1;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (UGloamRegionAir* Air = UGloamRegionAir::Get(this)) { Air->SlowFoes(ClockSlows, ClockStops, 1.f); }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBoss() || !GloamRegions::IsClockwork(Foe->GetKind())) { continue; }
		Foe->Stagger(ClockStops, false);
		Foe->Root(ClockStops);
		if (Fx) { Fx->Motes(EGloamMote::Glint, Foe->GetActorLocation() + FVector(0.0, 0.0, 40.0), FVector::UpVector, 10, 160.f, 0.9f, 1.f, Amber); }
	}
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	WayOut = WayTo(Info.WorldToCell(One.Plan.At), Info.Exit, 8);
	bShowsExit = true;
	if (Fx)
	{
		Fx->Cue(EGloamCue::Bell, One.Plan.At, 0.7f);
		Fx->Cue(EGloamCue::OmenToll, One.Plan.At, 1.1f);
		Fx->Ring(One.Plan.At, 1500.f, 1.1f, EGloamElement::Ember);
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("ClockHint", "The clock has struck. Its hands point to the way down."), Amber); }
}

void AGloamRegionRooms::TickClock(FWork& One, float DeltaTime, const FVector& Hero)
{
	using namespace GloamRegionRoomsLocal;
	if (One.State == Ready) { return; }
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f) { return; }
	if (One.State == Running && One.Count < 3)
	{
		++One.Count;
		One.Beat = 0.8f;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::Bell, One.Plan.At, 0.7f); Fx->Ring(One.Plan.At, 900.f, 0.8f, EGloamElement::Ember); }
		return;
	}
	One.State = Spent;
	One.Beat = 2.2f;
	if (FVector::DistSquared2D(One.Plan.At, Hero) < FMath::Square(1600.f)) { ShowWay(WayOut, Amber); }
}

// ---------------------------------------------------------------- Post tubes

void AGloamRegionRooms::StartTravel(int32 From, AGloamWizard* Wizard)
{
	using namespace GloamRegionRoomsLocal;
	FWork& One = Works[From];
	if (TravelLeft > 0.f || !Works.IsValidIndex(One.Other)) { return; }
	UGloamFx* Fx = UGloamFx::Get(this);
	if (AwakeWithin(One.Plan.HandleAt, TubeMouth) > 0)
	{
		if (Fx) { Fx->CueUi(EGloamCue::Denied); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("TubeBusy", "Not while something stands at the mouth of the tube"), Rose); }
		return;
	}
	TravelTo = One.Other;
	TravelLeft = TubeSeconds;
	Traveller = Wizard;
	if (Fx)
	{
		Fx->Cue(EGloamCue::SmokePuff, One.Plan.HandleAt, 0.8f);
		Fx->Cue(EGloamCue::MagnetPull, One.Plan.HandleAt, 1.3f);
		Fx->Motes(EGloamMote::Page, One.Plan.HandleAt + FVector(0.0, 0.0, 80.0), FVector::UpVector, 14, 420.f, 0.4f, 1.1f);
	}
	Wizard->SetInputEnabled(false);
	Wizard->SetActorHiddenInGame(true);
	// The body goes at once, so that nothing can strike what is no longer there; the eye follows and the hero steps out a moment later.
	FVector Spot = Works[TravelTo].Plan.HandleAt;
	FVector Free;
	if (Mode->Flow.FindFreeNear(Spot, 45.f, Free)) { Spot = Free; }
	Spot.Z = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
	const FVector Look = GloamRegionPlanLocal::Turned(Works[TravelTo].Plan.Yaw, 1.0);
	Wizard->TeleportTo(Spot, Look.Rotation(), false, true);
}

void AGloamRegionRooms::TickTravel(float DeltaTime)
{
	using namespace GloamRegionRoomsLocal;
	TravelLeft -= DeltaTime;
	if (TravelLeft > 0.f) { return; }
	TravelLeft = 0.f;
	AGloamWizard* Wizard = Traveller.Get();
	Traveller.Reset();
	if (!Wizard) { return; }
	Wizard->SetActorHiddenInGame(false);
	if (Wizard->IsUp()) { Wizard->SetInputEnabled(true); }
	if (!Mode || !Works.IsValidIndex(TravelTo)) { return; }
	const FVector Mouth = Works[TravelTo].Plan.HandleAt;
	FGloamHit Puff;                                         // carries nothing but its push
	Puff.PushSpeed = 760.f;
	Puff.Origin = Works[TravelTo].Plan.At;
	Puff.bStagger = true;
	AGloamCreature::HitCircle(GetWorld(), Mouth, TubePuff, Puff, EGloamTeam::Foe, nullptr, false);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::SmokePuff, Mouth, 1.1f);
		Fx->Cue(EGloamCue::PageRustle, Mouth);
		Fx->Ring(Mouth, TubePuff, 0.35f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Page, Mouth + FVector(0.0, 0.0, 90.0), GloamRegionPlanLocal::Turned(Works[TravelTo].Plan.Yaw, 1.0), 16, 520.f, 0.5f, 1.1f);
		Fx->Motes(EGloamMote::Steam, Mouth + FVector(0.0, 0.0, 40.0), FVector::UpVector, 10, 260.f, 0.9f, 2.f);
	}
}

// ---------------------------------------------------------------- Tin Orchestra

// A boon that is given on the stage and taken back beside it. A new floor ends all boons by itself, so nothing can be left over.
void AGloamRegionRooms::Haste(bool bOn)
{
	if (bHasted == bOn) { return; }
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	bHasted = bOn;
	FGloamAffix Boon;
	Boon.Stat = EGloamStat::CastSpeed;
	Boon.Value = bOn ? GloamRegionRoomsLocal::MusicHaste : -GloamRegionRoomsLocal::MusicHaste;
	Hero->AddBoon(Boon);
}

void AGloamRegionRooms::TickStage(FWork& One, float DeltaTime, const FVector& Hero)
{
	using namespace GloamRegionRoomsLocal;
	const FVector2D Off = FVector2D(One.Plan.At) - FVector2D(Hero);
	const float Far = static_cast<float>(Off.Size());
	// The roof turns to glass while the hero is under it or behind it; sinking it would pull the stage from under his feet.
	const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
	const FVector2D Toward(-FMath::Cos(Angle), -FMath::Sin(Angle));
	const bool bBehind = Far < 700.f && (Off | Toward) > 10.0 && FMath::Abs(Off ^ Toward) < 310.0;
	const bool bGhost = bBehind || Far < (One.bGhost ? 300.f : 270.f);
	if (bGhost != One.bGhost && One.Body)
	{
		One.bGhost = bGhost;
		if (!Ghost)
		{
			UGloamAssets* Assets = UGloamAssets::Get(this);
			if (UMaterialInterface* Veil = Assets ? Assets->Material(EGloamMat::Veil) : nullptr) { Ghost = UMaterialInstanceDynamic::Create(Veil, this); }
			UGloamAssets::Paint(Ghost, FLinearColor(0.75f, 0.5f, 0.3f, 0.3f), 0.15f);
		}
		if (bGhost && Ghost) { for (int32 Slot = 0; Slot < One.Body->GetNumMaterials(); ++Slot) { One.Body->SetMaterial(Slot, Ghost); } }
		else if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(One.Body, TEXT("SM_Bandstand")); }
	}

	UGloamFx* Fx = UGloamFx::Get(this);
	if (One.State == Running)
	{
		Haste(Far < (bHasted ? StageReach + 45.f : StageReach));
		One.Beat -= DeltaTime;
		if (One.Beat <= 0.f)
		{
			// Two bars that go up, two that come home.
			static const float Tune[] = { 1.f, 1.19f, 1.33f, 1.5f, 1.33f, 1.78f, 1.5f, 1.19f, 1.12f, 1.33f, 1.5f, 1.68f, 1.5f, 1.33f, 1.12f, 1.f };
			One.Beat += 0.25f;
			if (Fx)
			{
				Fx->Cue(EGloamCue::WispChime, One.Plan.At, Tune[One.Count % UE_ARRAY_COUNT(Tune)]);
				if (One.Count % 4 == 0) { Fx->Cue(EGloamCue::CoilHum, One.Plan.At, 0.8f); Fx->Ring(One.Plan.At, 260.f, 0.5f, EGloamElement::Ember); }
				Fx->Motes(EGloamMote::Glint, One.Plan.At + FVector(Dice.FRandRange(-160.f, 160.f), Dice.FRandRange(-160.f, 160.f), 120.0), FVector::UpVector, 3, 200.f, 0.4f, 1.2f, Amber);
			}
			++One.Count;
		}
		if (One.Clock < MusicSeconds) { return; }
		Haste(false);
		One.State = Resting;
		One.Clock = 0.f;
		One.Beat = 1.f;
		if (Fx) { Fx->Cue(EGloamCue::MachineFold, One.Plan.At); }
		return;
	}
	if (One.State != Resting) { return; }
	// The applause: when nobody is left who came to listen.
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f) { return; }
	One.Beat = 0.5f;
	if (AwakeWithin(One.Plan.At, MusicClear) > 0) { return; }
	One.State = Spent;
	const FVector Front = GloamRegionPlanLocal::Turned(One.Plan.Yaw, 1.0);
	Mode->PlaceChest(One.Plan.At + Front * 340.0, 2, EGloamRarity::Gilded);
	if (Fx)
	{
		Fx->Cue(EGloamCue::BountyDone, One.Plan.At);
		Fx->Motes(EGloamMote::Page, One.Plan.At + FVector(0.0, 0.0, 240.0), Front, 30, 380.f, 0.8f, 1.f, Amber);
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("Applause", "The orchestra bows. Something stands before the stage."), Amber); }
}

// ---------------------------------------------------------------- Sleeping Heart

void AGloamRegionRooms::TickHeart(FWork& One, float DeltaTime)
{
	using namespace GloamRegionRoomsLocal;
	if (One.State == Starting)
	{
		One.State = Ready;
		One.Clock = 0.f;                                    // counts up to the next beat
		Hurt(One.Plan.At, HeartReach, 1.2f, 780.f);
		FGloamHit Shove;
		Shove.PushSpeed = 520.f;
		Shove.Origin = One.Plan.At;
		Shove.bStatus = false;
		AGloamCreature::HitCircle(GetWorld(), One.Plan.At, HeartReach, Shove, EGloamTeam::Hero, nullptr, false);
		if (AGloamWizard* Wizard = AGloamWizard::Find(this)) { Wizard->Shake(0.4f); }
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Cue(EGloamCue::DeepToll, One.Plan.At, 0.55f);
			Fx->Cue(EGloamCue::EngineStomp, One.Plan.At, 0.6f);
			Fx->Ring(One.Plan.At, HeartReach, 0.4f, EGloamElement::Force);
			Fx->Haze(One.Plan.At + FVector(0.0, 0.0, 120.0), HeartReach, 0.5f);
			Fx->Motes(EGloamMote::Spore, One.Plan.At + FVector(0.0, 0.0, 170.0), FVector::UpVector, 30, 420.f, 1.f, 1.3f, Rose);
		}
	}
	if (!One.Seat) { return; }
	// At rest it swells a little with the drum of the place, every four seconds. A struck one jumps.
	const float Slow = 0.025f * FMath::Max(0.f, static_cast<float>(FMath::Sin(GetWorld()->GetTimeSeconds() * UE_DOUBLE_TWO_PI / 4.0)));
	const float Jump = One.Clock < 0.9f ? 0.24f * FMath::Exp(-One.Clock * 5.f) * FMath::Cos(One.Clock * 11.f) : 0.f;
	const float Ready01 = FMath::Clamp(One.Clock / HeartRests, 0.f, 1.f);
	const float Size = 0.93f + 0.07f * Ready01 + Slow + Jump;
	One.Seat->SetRelativeScale3D(FVector(Size, Size, 0.94f + 0.06f * Ready01 + Slow - Jump * 0.5f));
}

// ---------------------------------------------------------------- Nerve Harp

void AGloamRegionRooms::StrokeHarp(FWork& One)
{
	using namespace GloamRegionRoomsLocal;
	One.State = Spent;
	One.Beat = 0.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Cue(EGloamCue::WispChime, One.Plan.At, 0.5f);
		Fx->Cue(EGloamCue::LensJoin, One.Plan.At, 0.8f);
		Fx->Ring(One.Plan.HandleAt, 1200.f, 1.2f, EGloamElement::Volt);
	}
	const AGloamFloorBuilder* Builder = Mode->Builder;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Nook = 0; Builder && Nook < Builder->NumNooks(); ++Nook)
	{
		if (Builder->IsNookOpen(Nook) || Builder->IsVault(Nook) || FVector::Dist2D(Builder->NookWall(Nook), One.Plan.At) > HarpHears) { continue; }
		Found.Add(Nook);
		const FVector Middle = Info.CellToWorld(Builder->NookPlan(Nook).Centre);
		int32 Cries = 0;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (Fx && Cries < 3 && Foe && Foe->IsUp() && FVector::Dist2D(Foe->GetActorLocation(), Middle) < 700.0) { Fx->Voice(Foe->GetKind(), EGloamVoice::Alert, Foe->GetActorLocation()); ++Cries; }
		}
	}
	UGloamUi* Ui = UGloamUi::Get(this);
	if (Found.Num() > 0)
	{
		if (Ui) { Ui->Toast(Found.Num() == 1 ? LOCTEXT("HarpOne", "One wall answers. It is hollow.") : FText::Format(LOCTEXT("HarpMany", "{0} walls answer. They are hollow."), Found.Num()), Mist); }
		return;
	}
	// Nothing hidden near: the nearest chest that is still shut.
	const AGloamUsable* Best = nullptr;
	double BestFar = TNumericLimits<double>::Max();
	for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It)
	{
		const double Far = FVector::DistSquared2D(It->GetActorLocation(), One.Plan.At);
		if (It->GetKind() == EGloamUsable::SeaChest && It->CanUse() && Far < BestFar) { Best = *It; BestFar = Far; }
	}
	if (Best)
	{
		ChestAt = Best->GetActorLocation();
		bShowsChest = true;
		WayToChest = WayTo(Info.WorldToCell(One.Plan.HandleAt), Info.WorldToCell(ChestAt), 10);
	}
	if (Ui) { Ui->Toast(Best ? LOCTEXT("HarpChest", "No wall answers, but a chest does.") : LOCTEXT("HarpNone", "Nothing answers. There is nothing hidden here any more."), Mist); }
}

void AGloamRegionRooms::TickHarp(FWork& One, float DeltaTime, const FVector& Hero)
{
	using namespace GloamRegionRoomsLocal;
	if (One.State != Spent) { return; }
	One.Beat -= DeltaTime;
	if (One.Beat > 0.f) { return; }
	One.Beat = 1.1f;
	UGloamFx* Fx = UGloamFx::Get(this);
	const AGloamFloorBuilder* Builder = Mode->Builder;
	for (int32 Row = Found.Num() - 1; Row >= 0; --Row)
	{
		const int32 Nook = Found[Row];
		if (!Builder || Nook >= Builder->NumNooks() || Builder->IsNookOpen(Nook)) { Found.RemoveAt(Row); continue; }
		const FVector Wall = Builder->NookWall(Nook);
		const FVector Out = Builder->NookOutward(Nook);
		if (!Fx || FVector::DistSquared2D(Wall, Hero) > FMath::Square(2200.f)) { continue; }
		// It glows out of the joints of the wall.
		for (const double Side : { -110.0, 0.0, 110.0 }) { Fx->Motes(EGloamMote::Glint, Wall + Out * 30.0 + FVector(-Out.Y, Out.X, 0.0) * Side + FVector(0.0, 0.0, 70.0 + FMath::Abs(Side) * 0.5), Out, 4, 90.f, 0.6f, 1.4f, Mist); }
		Fx->Ring(Wall + Out * 60.0, 120.f, 0.9f, EGloamElement::Volt);
	}
	if (!bShowsChest) { return; }
	bShowsChest = false;
	for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It) { bShowsChest |= It->GetKind() == EGloamUsable::SeaChest && It->CanUse() && It->GetActorLocation().Equals(ChestAt, 5.0); }
	if (bShowsChest && FVector::DistSquared2D(One.Plan.At, Hero) < FMath::Square(1800.f)) { ShowWay(WayToChest, Mist); }
}

// ---------------------------------------------------------------- Swallowed Ferry

void AGloamRegionRooms::TickFerry(FWork& One, float DeltaTime)
{
	using namespace GloamRegionRoomsLocal;
	if (One.State != Running) { return; }
	const FVector Side = Flat(One.Plan.HandleAt - One.Plan.At).GetSafeNormal2D();
	const FVector Along = GloamRegionPlanLocal::Turned(One.Plan.Yaw, 1.0);
	const FVector Spot = One.Plan.At + Side * 270.0 + Along * 230.0;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (One.Count == 0)
	{
		// It is heard and seen before it is there. The chest itself hurts nobody.
		One.Beat -= DeltaTime;
		if (Fx && One.Beat <= 0.f) { One.Beat = 0.12f; Fx->Motes(EGloamMote::Dust, Spot + FVector(0.0, 0.0, 420.0), -FVector::UpVector, 5, 520.f, 0.1f, 1.3f); }
		if (One.Clock < HornChest) { return; }
		One.Count = 1;
		Mode->PlaceChest(Spot, 2, EGloamRarity::Etched);
		if (Fx) { Fx->Cue(EGloamCue::SmashWood, Spot, 0.6f); Fx->Motes(EGloamMote::Dust, Spot + FVector(0.0, 0.0, 14.0), FVector::UpVector, 24, 330.f, 1.f, 1.7f); }
		GloamDebris::Crack(this, Spot, 130.f);
		return;
	}
	if (One.Clock < HornBrings) { return; }
	One.State = Spent;
	const int32 Came = Mode->SpawnPack(One.Plan.At, 700.f, 1700.f, HornWorth, true);
	if (Fx) { Fx->Cue(EGloamCue::FoeWindup, One.Plan.At, 0.6f); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { if (Came > 0) { Ui->Toast(LOCTEXT("HornHeard", "Somebody has heard the horn"), Rose); } }
}

// ---------------------------------------------------------------- Dream Pool

void AGloamRegionRooms::LookIntoPool(FWork& One, AGloamWizard* Wizard)
{
	using namespace GloamRegionRoomsLocal;
	One.State = Spent;
	AGloamDreamTwin::StepOut(Wizard, One.Plan.At, Mode->LastSkill);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Cue(EGloamCue::GutterOut, One.Plan.At, 0.7f);
		Fx->Cue(EGloamCue::WispChime, One.Plan.At, 0.6f);
		Fx->Ring(One.Plan.At, 240.f, 0.8f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Steam, One.Plan.At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 26, 240.f, 0.7f, 2.4f, Mist);
	}
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("PoolHint", "Somebody with your face steps out of the pool"), Mist); }
}

AGloamDreamTwin::AGloamDreamTwin()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	Base->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Base);
}

AGloamDreamTwin* AGloamDreamTwin::StepOut(AGloamWizard* Hero, const FVector& At, EGloamSpell InSkill)
{
	if (!Hero || !Hero->GetWorld()) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamDreamTwin* Made = Hero->GetWorld()->SpawnActor<AGloamDreamTwin>(AGloamDreamTwin::StaticClass(), GloamRegionRoomsLocal::Flat(At), FRotator(0.f, static_cast<float>(Hero->GetActorRotation().Yaw), 0.f), Params);
	if (!Made) { return nullptr; }
	Made->Dreamer = Hero;
	Made->Skill = InSkill < EGloamSpell::Count ? InSkill : EGloamSpell::None;
	Made->bClose = Hero->HeroClass() == EGloamHeroClass::Bellwarden || Hero->HeroClass() == EGloamHeroClass::Wickblade;
	Made->BuildBody(*Hero);
	return Made;
}

void AGloamDreamTwin::BuildBody(const AGloamWizard& Hero)
{
	EGloamStance Stance = EGloamStance::Staff;
	switch (Hero.HeroClass())
	{
	case EGloamHeroClass::Bellwarden:  Stance = EGloamStance::TwoHanded; break;
	case EGloamHeroClass::Harrier:     Stance = EGloamStance::Bow; break;
	case EGloamHeroClass::Wickblade:   Stance = EGloamStance::Knives; break;
	case EGloamHeroClass::Clockwright: Stance = EGloamStance::OneHanded; break;
	default: break;
	}
	UGloamAssets* Assets = UGloamAssets::Get(this);
	UMaterialInterface* Veil = Assets ? Assets->Material(EGloamMat::Veil) : nullptr;
	UMaterialInstanceDynamic* Skin = Veil ? UMaterialInstanceDynamic::Create(Veil, this) : nullptr;
	UGloamAssets::Paint(Skin, FLinearColor(0.62f, 0.82f, 1.f, 0.3f), 0.5f);

	UGloamBody* Copy = NewObject<UGloamBody>(this);
	Copy->SetupAttachment(Base);
	Copy->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Copy->SetGenerateOverlapEvents(false);
	Copy->SetCastShadow(false);
	Copy->RegisterComponent();
	if (Copy->Dress(GloamRules::Class(Hero.HeroClass()).BodyMesh, Stance))
	{
		FName Weapon;
		if (const UGloamHero* Life = UGloamGameInstance::HeroOf(this))
		{
			const FGloamItem& Held = Life->Worn(EGloamSlot::Weapon);
			const FGloamItemBase* Made = Held.IsValid() ? GloamRules::FindBase(Held.Base) : GloamRules::FindBase(GloamRules::Class(Hero.HeroClass()).StartWeapon);
			if (Made) { Weapon = GloamHdProps::Held(*Made, Held); }
		}
		Copy->Hold(true, Weapon);
		if (Skin) { for (int32 Slot = 0; Slot < Copy->GetNumMaterials(); ++Slot) { Copy->SetMaterial(Slot, Skin); } }
		Figure = Copy;
		return;
	}
	Copy->DestroyComponent();
	// Without a body a light the size of a head does the work.
	USceneComponent* Seat = NewObject<USceneComponent>(this);
	Seat->SetupAttachment(Base);
	Seat->SetRelativeLocation(FVector(0.0, 0.0, 120.0));
	Seat->SetRelativeScale3D(FVector(0.6));
	Seat->RegisterComponent();
	Wisp = NewObject<UStaticMeshComponent>(this);
	Wisp->SetupAttachment(Seat);
	Wisp->SetCastShadow(false);
	Wisp->RegisterComponent();
	if (Assets) { Assets->Dress(Wisp, TEXT("SM_FxShell")); }
	if (Skin) { Wisp->SetMaterial(0, Skin); }
}

void AGloamDreamTwin::Walk(const FVector& Goal, float Stop, float DeltaTime)
{
	const FVector Here = GetActorLocation();
	const FVector Off(Goal.X - Here.X, Goal.Y - Here.Y, 0.0);
	const float Far = static_cast<float>(Off.Size2D());
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	FVector Speed = FVector::ZeroVector;
	if (Far > Stop && Mode)
	{
		const float Step = FMath::Min(520.f * DeltaTime, Far - Stop);
		const FVector Next = Mode->ClampToFloor(Here, Here + Off.GetSafeNormal2D() * Step);
		if (DeltaTime > KINDA_SMALL_NUMBER) { Speed = GloamRegionRoomsLocal::Flat(Next - Here) / DeltaTime; }
		SetActorLocation(FVector(Next.X, Next.Y, 0.0));
	}
	Base->ComponentVelocity = Speed;                        // the body takes its gait from this
	if (Off.SizeSquared2D() > 1.0)
	{
		const FRotator Look(0.f, static_cast<float>(Off.Rotation().Yaw), 0.f);
		SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Look, DeltaTime, 720.f));
		if (Figure) { Figure->SetAim(Off.GetSafeNormal2D()); }
	}
}

void AGloamDreamTwin::Strike(const AGloamWizard& Hero)
{
	AGloamCreature* Victim = Prey.Get();
	UGloamSpellCaster* From = Hero.GetCaster();
	if (!Victim || !Victim->IsUp() || !From) { return; }
	const FVector At = GloamRegionRoomsLocal::Flat(Victim->GetActorLocation());
	FGloamHit Hit;
	if (Skill != EGloamSpell::None) { Hit = From->HitOf(Skill, GloamRegionRoomsLocal::TwinShare); }
	const float Usual = From->PowerDamage(1.5f * GloamRegionRoomsLocal::TwinShare, Hit.Element);
	if (Hit.Amount <= 0.f) { Hit.Amount = Usual; }          // a skill that shields or calls does no harm of its own
	// Great skills come as seldom from it as they do from the hero.
	Wait = FMath::Clamp(1.1f * Hit.Amount / FMath::Max(Usual, 0.01f), 1.f, 6.f);
	Hit.PushSpeed = 140.f;
	Hit.Origin = GetActorLocation();
	const EGloamElement Element = Hit.Element;
	const FVector Hand = GetActorLocation() + GetActorForwardVector() * 50.0 + FVector(0.0, 0.0, 115.0);
	{
		const FGloamCredit Credit(From, EGloamSpell::None);     // what it does belongs to no skill, so no lens works on it
		From->StrikeCircle(At, 110.f, Hit);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (bClose) { Fx->Arc(Hand, GetActorForwardVector(), 150.f, 140.f, 0.18f, Element); }
		else { Fx->Beam(Hand, At + FVector(0.0, 0.0, 80.0), 10.f, 0.2f, Element); }
		Fx->Burst(At + FVector(0.0, 0.0, 60.0), 110.f, Element, 0.6f);
		Fx->Cue(EGloamCue::Hit, At, 1.3f);
	}
}

void AGloamDreamTwin::Tick(float DeltaTime)
{
	using namespace GloamRegionRoomsLocal;
	Super::Tick(DeltaTime);
	Age += DeltaTime;
	const AGloamWizard* Hero = Dreamer.Get();
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!bLeaving && (Age >= TwinSeconds || !Hero || !Hero->IsUp()))
	{
		bLeaving = true;
		Base->ComponentVelocity = FVector::ZeroVector;
		if (Fx) { Fx->Motes(EGloamMote::Steam, GetActorLocation() + FVector(0.0, 0.0, 80.0), FVector::UpVector, 26, 200.f, 0.9f, 2.2f, Mist); Fx->Cue(EGloamCue::GutterOut, GetActorLocation(), 1.2f); }
		SetActorHiddenInGame(true);
		SetLifeSpan(0.3f);
	}
	if (bLeaving || !Hero) { return; }
	MoteLeft -= DeltaTime;
	if (Fx && MoteLeft <= 0.f) { MoteLeft = 0.15f; Fx->Motes(EGloamMote::Steam, GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 2, 60.f, 0.9f, 1.5f, Mist); }

	const FVector Home = Flat(Hero->GetActorLocation());
	if (FVector::DistSquared2D(Home, GetActorLocation()) > FMath::Square(1700.f)) { SetActorLocation(Home); Prey.Reset(); }
	UGloamSpellCaster* From = Hero->GetCaster();
	LookLeft -= DeltaTime;
	if (From && LookLeft <= 0.f)
	{
		LookLeft = 0.3f;
		const AGloamCreature* Before = Prey.Get();
		TArray<AGloamCreature*> Near;
		From->Gather(GetActorLocation(), 950.f, Near);
		AGloamCreature* Best = nullptr;
		double BestFar = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Near)
		{
			const AGloamFoe* Foe = ::Cast<AGloamFoe>(Each);
			if (Foe && (!Foe->IsAwake() || Foe->IsBuried())) { continue; }
			const double Far = FVector::DistSquared2D(Each->GetActorLocation(), GetActorLocation());
			if (Far < BestFar && From->CanSee(GetActorLocation() + FVector(0.0, 0.0, 80.0), Each)) { BestFar = Far; Best = Each; }
		}
		Prey = Best;
		// Whoever it turns to turns to it.
		if (Best && Best != Before) { if (AGloamFoe* Foe = ::Cast<AGloamFoe>(Best)) { Foe->DrawTo(this, 2.f); } }
	}
	Wait -= DeltaTime;
	if (Landing >= 0.f)
	{
		Landing -= DeltaTime;
		if (Landing < 0.f) { Strike(*Hero); }
	}
	const AGloamCreature* Victim = Prey.Get();
	if (!Victim || !Victim->IsUp())
	{
		Walk(Home, 170.f, DeltaTime);
		return;
	}
	const FVector Goal = Flat(Victim->GetActorLocation());
	const float Reach = bClose ? 130.f + Victim->GetSimpleCollisionRadius() : 480.f;
	Walk(Goal, Landing >= 0.f ? 5000.f : Reach, DeltaTime);
	if (Wait > 0.f || Landing >= 0.f || FVector::Dist2D(Goal, GetActorLocation()) > Reach + 40.f) { return; }
	Landing = 0.32f;
	Wait = 1.f;
	if (!Figure) { return; }
	switch (Hero->HeroClass())
	{
	case EGloamHeroClass::Bellwarden:  Figure->Act(EGloamAct::SwingA, 0.7f, 0.45f); break;
	case EGloamHeroClass::Harrier:     Figure->Act(EGloamAct::Shoot, 0.7f, 0.45f); break;
	case EGloamHeroClass::Wickblade:   Figure->Act(EGloamAct::CutA, 0.7f, 0.45f); break;
	case EGloamHeroClass::Clockwright: Figure->Act(EGloamAct::Shoot, 0.7f, 0.45f); break;
	default:                           Figure->Act(EGloamAct::CastOne, 0.7f, 0.45f); break;
	}
}

#undef LOCTEXT_NAMESPACE
