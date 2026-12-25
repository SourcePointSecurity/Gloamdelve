#include "World/GloamWatchesBelow.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"
#include "Rules/GloamDice.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamPickup.h"
#include "World/GloamSoundscape.h"
#include "World/GloamUsable.h"
#include "World/GloamWatches.h"
#include "World/GloamWaters.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "GloamWatchesBelow"

namespace GloamWatchesBelowLocal
{
	constexpr float RiseTime = 12.f;                    // seconds from dry to ankle-deep
	constexpr double SheetLow = -7.0;                   // under the tiles
	constexpr double SheetHigh = 5.0;                   // as the shallow water of the floor
	constexpr float BeatTime = 1.1f;
	constexpr double SeenFrom = 2000.0;
	constexpr int32 DiceFrom = 700;                     // of EWho::Nook
	const FLinearColor Teal(0.18f, 0.80f, 0.68f);
	const FLinearColor Amber(1.f, 0.72f, 0.36f);
}

AGloamWatchThings::AGloamWatchThings()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SheetFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Square = SheetFinder.Object;
}

AGloamWatchThings* AGloamWatchThings::Find(const UObject* WorldContext) { return GloamFindOne<AGloamWatchThings>(WorldContext); }

AGloamWatchThings* AGloamWatchThings::Arrive(AGloamGameMode& InMode, AGloamFloorBuilder* InBuilder)
{
	if (!InBuilder || !InMode.GetWorld()) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamWatchThings* Me = InMode.GetWorld()->SpawnActor<AGloamWatchThings>(AGloamWatchThings::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return nullptr; }
	Me->Mode = &InMode;
	Me->Builder = InBuilder;
	Me->Fill();
	return Me;
}

void AGloamWatchThings::Fill()
{
	using namespace GloamWatchesBelowLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	TArray<bool> Wet;
	Wet.Init(false, Info.Width * Info.Height);
	for (int32 Index = 0; Index < Wet.Num(); ++Index)
	{
		const FIntPoint Cell(Index % Info.Width, Index / Info.Width);
		Wet[Index] = Info.IsOpen(Cell) && (Builder->IsWet(Cell) || Info.Below.WaterAt(Index) != EGloamWater::Dry);
	}
	Tide = GloamWatches::TideCells(Info, Wet, Info.Seed);
	// Ponds and the water of the machine have a sheet and a ground of their own, and theirs comes and goes by other clocks.
	const FGloamLies& Lies = GloamWaters::Now();
	Tide.RemoveAll([&Lies, &Info](const FIntPoint& Cell) { return Lies.Has(Info.ToIndex(Cell)); });

	UGloamAssets* Assets = UGloamAssets::Get(this);
	UMaterialInterface* Liquid = Assets ? Assets->Material(Info.Biome == EGloamBiome::InkArchive ? EGloamMat::Ink : EGloamMat::Water) : nullptr;
	if (Tide.Num() > 0 && Square && Liquid)
	{
		TArray<FTransform> Where;
		Where.Reserve(Tide.Num());
		const double Size = GloamConst::CellSize / 100.0;
		for (const FIntPoint& Cell : Tide) { Where.Emplace(FQuat::Identity, Info.CellToWorld(Cell), FVector(Size, Size, 1.0)); }
		Sheet = NewObject<UInstancedStaticMeshComponent>(this);
		Sheet->SetMobility(EComponentMobility::Movable);
		Sheet->SetStaticMesh(Square);
		Sheet->SetMaterial(0, Liquid);
		Sheet->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Sheet->SetGenerateOverlapEvents(false);
		Sheet->SetCanEverAffectNavigation(false);
		Sheet->SetCastShadow(false);
		Sheet->SetupAttachment(Base);
		Sheet->SetRelativeLocation(FVector(0.0, 0.0, SheetLow));
		Sheet->AddInstances(Where, false, false);
		Sheet->SetVisibility(false);
		Sheet->RegisterComponent();
		Parts.Add(Sheet);
	}

	// Not beside a hazard, a chest or a shrine: a press there belongs to them, and nobody digs under a steam vent.
	const AGloamGameMode* Delve = Mode;
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
	const auto May = [Delve, &Info, &Layout, &Lies](const FIntPoint& Cell)
	{
		// Nor where deep water may lie or shut the way: the find would wait there out of reach.
		if (Lies.IsShut(Info.ToIndex(Cell)) || Lies.IsBehind(Info.ToIndex(Cell))) { return false; }
		const auto Near = [&Cell](const FIntPoint& Other) { return FMath::Max(FMath::Abs(Other.X - Cell.X), FMath::Abs(Other.Y - Cell.Y)) <= 1; };
		return !Near(Layout.ShrineCell) && !Layout.HazardCells.ContainsByPredicate(Near) && !Layout.ChestCells.ContainsByPredicate(Near) && Delve->IsWalkable(Info.CellToWorld(Cell));
	};
	const TArray<FIntPoint> Cells = GloamWatches::BareCells(Info, Wet, Info.Seed, May);
	for (const FIntPoint& Cell : Cells) { Bare.AddDefaulted_GetRef().Cell = Cell; }
	for (int32 Index = 0; Index < Bare.Num(); ++Index) { PutBare(Index); }

	for (int32 Nook = 0; Nook < Builder->NumNooks(); ++Nook)
	{
		if (Builder->IsVault(Nook) || Builder->IsNookOpen(Nook)) { continue; }
		FCrack& One = Cracks.AddDefaulted_GetRef();
		One.Nook = Nook;
		One.At = Builder->NookWall(Nook) + Builder->NookOutward(Nook) * 90.0;
		One.Light = MakeLight(nullptr, One.At + FVector(0.0, 0.0, 110.0), Teal, 22.f, 520.f);
		if (One.Light) { One.Light->SetVisibility(false); }
	}
}

void AGloamWatchThings::PutBare(int32 Index)
{
	using namespace GloamWatchesBelowLocal;
	FBare& One = Bare[Index];
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	One.At = Info.CellToWorld(One.Cell);
	FRandomStream Rng = GloamDice::Stream(Info.Seed, GloamDice::EWho::Nook, DiceFrom + Index, 1);
	One.Seat = MakeSeat(nullptr, One.At, Rng.FRandRange(0.f, 360.f));
	// A low heap of mud, and something that sticks out of it.
	static const FName Things[] = { TEXT("SM_DiverHelm"), TEXT("SM_LootSatchel"), TEXT("SM_HeldLogbook"), TEXT("SM_Harbour_Life_Bucket") };
	MakeBody(MakeSeat(One.Seat, FVector::ZeroVector, 0.f, FVector(0.55, 0.55, 0.35)), TEXT("SM_SiltMound"));
	USceneComponent* Askew = MakeSeat(One.Seat, FVector(12.0, 0.0, 14.0), 0.f, FVector(1.1));
	Askew->SetRelativeRotation(FRotator(24.f, 40.f, 16.f));
	MakeBody(Askew, Things[Rng.RandHelper(UE_ARRAY_COUNT(Things))]);
	MakeLight(One.Seat, FVector(0.0, 0.0, 90.0), Amber, 12.f, 380.f);
	One.Seat->SetVisibility(false, true);
	if (AGloamUsable* Handle = MakeHandle(One.At, LOCTEXT("Dig", "Dig it out of the mud"), 190.f))
	{
		Handle->OnUsed.BindUObject(this, &AGloamWatchThings::Dug, Index);
		Handle->SetReady(false);
		One.Handle = Handle;
	}
}

void AGloamWatchThings::SetBare(const TArray<FIntPoint>& Cells, uint32 Taken)
{
	const bool bWas = bBare;
	ShowBare(false, true);
	for (const FBare& One : Bare)
	{
		if (One.Seat) { One.Seat->SetVisibility(false, true); }
		if (AGloamUsable* Handle = One.Handle.Get()) { Handle->Destroy(); }
	}
	Bare.Reset();
	for (int32 Index = 0; Index < FMath::Min(Cells.Num(), GloamWatches::MostBare); ++Index)
	{
		FBare& One = Bare.AddDefaulted_GetRef();
		One.Cell = Cells[Index];
		One.bTaken = (Taken >> Index & 1u) != 0u;
	}
	for (int32 Index = 0; Index < Bare.Num(); ++Index) { PutBare(Index); }
	ShowBare(bWas, true);
}

uint32 AGloamWatchThings::TakenBits() const
{
	uint32 Bits = 0;
	for (int32 Index = 0; Index < Bare.Num(); ++Index) { Bits |= Bare[Index].bTaken ? 1u << Index : 0u; }
	return Bits;
}

void AGloamWatchThings::ShowBare(bool bOn, bool bQuiet)
{
	bBare = bOn;
	UGloamFx* Fx = bQuiet || !bOn ? nullptr : GetFx();
	const AGloamWizard* Hero = Fx ? GetHero() : nullptr;
	for (const FBare& One : Bare)
	{
		const bool bThere = bOn && !One.bTaken;
		if (One.Seat) { One.Seat->SetVisibility(bThere, true); }
		if (AGloamUsable* Handle = One.Handle.Get()) { Handle->SetReady(bThere); }
		if (bThere && Hero && FVector::DistSquared2D(One.At, Hero->GetActorLocation()) < FMath::Square(GloamWatchesBelowLocal::SeenFrom))
		{
			Fx->Motes(EGloamMote::Bubble, One.At + FVector(0.0, 0.0, 10.0), FVector::UpVector, 14, 90.f, 0.6f);
		}
	}
	for (const FCrack& One : Cracks) { if (One.Light) { One.Light->SetVisibility(bOn && Builder && !Builder->IsNookOpen(One.Nook)); } }
}

void AGloamWatchThings::AddMarks(TArray<FVector>& Out) const
{
	if (!bBare) { return; }
	for (const FBare& One : Bare) { if (!One.bTaken) { Out.Add(One.At); } }
	for (const FCrack& One : Cracks) { if (Builder && One.Nook < Builder->NumNooks() && !Builder->IsNookOpen(One.Nook)) { Out.Add(One.At); } }
}

void AGloamWatchThings::SetHour(EGloamWatch Watch, bool bAtOnce)
{
	Goal = GloamWatches::HasTide(Watch) ? 1.f : 0.f;
	if (bAtOnce)
	{
		Level = Goal;
		PlaceSheet();
	}
	else if (Tide.Num() > 0 && !FMath::IsNearlyEqual(Level, Goal))
	{
		const AGloamWizard* Hero = GetHero();
		if (Hero) { GloamSound::Water(this, Goal > 0.5f, Hero->GetActorLocation()); }
	}
	const bool bWanted = Watch == EGloamWatch::Ebb;
	if (bWanted != bBare || bAtOnce) { ShowBare(bWanted, bAtOnce); }
}

void AGloamWatchThings::PlaceSheet()
{
	using namespace GloamWatchesBelowLocal;
	if (Sheet)
	{
		Sheet->SetVisibility(Level > 0.f);
		Sheet->SetRelativeLocation(FVector(0.0, 0.0, FMath::Lerp(SheetLow, SheetHigh, double(FMath::SmoothStep(0.f, 1.f, Level)))));
	}
	// The ground is wet from the moment one sees it: footsteps, puddles and volt ask the builder.
	const bool bNow = Level >= 0.6f;
	if (bNow != bWet && Builder)
	{
		bWet = bNow;
		Builder->Tide(Tide, bNow);
	}
}

void AGloamWatchThings::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	using namespace GloamWatchesBelowLocal;
	if (Level != Goal)
	{
		Level = FMath::FInterpConstantTo(Level, Goal, DeltaTime, 1.f / RiseTime);
		PlaceSheet();
	}
	Beat += DeltaTime;
	if (Beat < BeatTime) { return; }
	Beat = 0.f;
	const AGloamWizard* Hero = GetHero();
	UGloamFx* Fx = GetFx();
	if (!Hero || !Fx || !Mode) { return; }
	const FVector Here = Hero->GetActorLocation();
	if (Level != Goal && Tide.Num() > 0)
	{
		// Where the shore moves, near the hero.
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		int32 Left = 3;
		for (int32 Try = 0; Try < 12 && Left > 0; ++Try)
		{
			const FVector At = Info.CellToWorld(Tide[FMath::RandHelper(Tide.Num())]) + FVector(FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(-150.f, 150.f), 8.0);
			if (FVector::DistSquared2D(At, Here) > FMath::Square(SeenFrom)) { continue; }
			Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 7, 130.f, 0.8f, 0.9f);
			--Left;
		}
	}
	if (!bBare) { return; }
	for (const FCrack& One : Cracks)
	{
		if (!Builder || Builder->IsNookOpen(One.Nook)) { if (One.Light) { One.Light->SetVisibility(false); } continue; }
		if (FVector::DistSquared2D(One.At, Here) < FMath::Square(SeenFrom)) { Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, 70.0), FVector::UpVector, 5, 40.f, 0.9f, 1.f, Teal); }
	}
	for (const FBare& One : Bare)
	{
		if (!One.bTaken && FVector::DistSquared2D(One.At, Here) < FMath::Square(SeenFrom)) { Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, 45.0), FVector::UpVector, 3, 40.f, 0.9f, 1.f, Amber); }
	}
}

void AGloamWatchThings::Dug(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamWatchesBelowLocal;
	if (!Mode || !Bare.IsValidIndex(Index) || Bare[Index].bTaken || !bBare) { return; }
	FBare& One = Bare[Index];
	One.bTaken = true;
	if (Thing) { Thing->SetReady(false); }
	if (One.Seat) { One.Seat->SetVisibility(false, true); }
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const FVector From = One.At + FVector(0.0, 0.0, 40.0);
	FRandomStream Rng = GloamDice::Stream(Mode->GetFloorInfo().Seed, GloamDice::EWho::Nook, DiceFrom + Index);
	const float Roll = Rng.FRand();
	const int32 Heaps = Roll < 0.45f ? 4 : 2;
	for (int32 Heap = 0; Heap < Heaps; ++Heap) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 3 + Floor / 2, From); }
	if (Roll >= 0.45f && Roll < 0.65f) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, From); }
	else if (Roll >= 0.65f) { FGloamExtrasHand::DropLoot(*Mode, From, 1, 0.15f, Roll >= 0.9f ? EGloamRarity::Etched : EGloamRarity::Plain); }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SmashPot, One.At, 0.8f);
		Fx->Motes(EGloamMote::Dust, One.At + FVector(0.0, 0.0, 15.0), FVector::UpVector, 16, 170.f, 0.7f, 1.f, FLinearColor(0.26f, 0.22f, 0.17f));
		Fx->Motes(EGloamMote::Splash, One.At + FVector(0.0, 0.0, 15.0), FVector::UpVector, 12, 220.f, 0.8f);
	}
}

// ---------------------------------------------------------------- The ground, for AGloamFloorBuilder

// Only the answers change (IsWet, SurfaceAt): the water itself is the sheet above. What a cell was before comes back when it goes.
void AGloamFloorBuilder::Tide(const TArray<FIntPoint>& Cells, bool bHigh)
{
	if (!bHigh)
	{
		for (const TPair<int32, EGloamSurface>& One : TideBefore)
		{
			if (!Wet.IsValidIndex(One.Key) || !Ground.IsValidIndex(One.Key)) { continue; }
			Wet[One.Key] = false;
			Ground[One.Key] = One.Value;
		}
		TideBefore.Reset();
		return;
	}
	for (const FIntPoint& Cell : Cells)
	{
		if (!Plan.IsOpen(Cell) || IsWet(Cell)) { continue; }
		const int32 Index = Facts.ToIndex(Cell);
		if (!Wet.IsValidIndex(Index) || !Ground.IsValidIndex(Index)) { continue; }
		TideBefore.Add(Index, Ground[Index]);
		Wet[Index] = true;
		Ground[Index] = EGloamSurface::Water;
	}
}

void AGloamFloorBuilder::SetHour(float Share)
{
	HourLight = FMath::Clamp(Share, 0.f, 2.f);
	if (bHome) { SetLook(Biome); } else { SendLamps(); }       // the harbour changes its colours as well
}

#undef LOCTEXT_NAMESPACE
