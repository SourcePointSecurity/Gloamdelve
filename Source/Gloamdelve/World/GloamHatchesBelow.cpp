#include "World/GloamHatchesBelow.h"

#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamParts.h"
#include "World/GloamDailyDive.h"
#include "World/GloamFloorThings.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamLevelLinks.h"
#include "World/GloamPartsBelow.h"
#include "World/GloamUsable.h"
#include "World/GloamWaysHand.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "GloamHatchesBelow"

namespace GloamHatchesBelowLocal
{
	constexpr float LookEvery = 0.2f;
	constexpr double SeesWithin = 1100.0;       // of a hatch, on the way there: then one is told about the others
	constexpr float HatchCandela = 40.f;
	constexpr float HatchLight = 900.f;
	const FLinearColor Lamplight(1.f, 0.62f, 0.28f);

	TWeakObjectPtr<AGloamHatchesBelow> Live;

	FVector Flat(const FVector& P) { return FVector(P.X, P.Y, 0.0); }

	// Where a hatch lies, seen from the hero. The levels of a floor lie beside each other in the grid, so the straight line to a hatch
	// on another one would lead into rock: the words lead to the stair then.
	FText LiesWhere(const UObject* World, const FGloamLevelPlan& Levels, const FGloamFloorInfo& Info, const FVector& Hero, const FVector& Hatch)
	{
		const int32 On = Levels.LevelOf(Info.WorldToCell(Hero));
		const int32 There = Levels.LevelOf(Info.WorldToCell(Hatch));
		if (On == There) { return GloamHatches::Whither(Hero, Hatch); }
		const FText Way = GloamHatches::Whither(Hero, AGloamLevelsKeeper::Toward(World, Hatch));
		return There > On ? FText::Format(LOCTEXT("LevelBelow", "on a level further down. The way there lies {0}"), Way) : FText::Format(LOCTEXT("LevelAbove", "on a level further up. The way there lies {0}"), Way);
	}
}

AGloamHatchesBelow::AGloamHatchesBelow()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

AGloamHatchesBelow* AGloamHatchesBelow::Find(const UObject* WorldContext)
{
	AGloamHatchesBelow* Known = GloamHatchesBelowLocal::Live.Get();
	return Known && WorldContext && Known->GetWorld() == WorldContext->GetWorld() ? Known : nullptr;
}

void AGloamHatchesBelow::Arrive(AGloamGameMode& InMode)
{
	// The copy of a hero on a daily dive has no way of its own: that floor is the same for everybody.
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&InMode);
	if (InMode.GetFloorInfo().IsMooring() || !Game || Game->IsLent() || !UGloamGameInstance::HeroOf(&InMode) || !InMode.GetWorld()) { return; }
	if (AGloamHatchesBelow* Made = InMode.GetWorld()->SpawnActor<AGloamHatchesBelow>())
	{
		GloamHatchesBelowLocal::Live = Made;
		Made->Fill(InMode);
	}
}

void AGloamHatchesBelow::Fill(AGloamGameMode& InMode)
{
	using namespace GloamHatchesBelowLocal;
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	const FGloamFloorPlan& Ways = FGloamWaysHand::Layout(InMode).Ways;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);

	// What the plate of this floor promised, as long as the save says that it is still owed.
	const FGloamWayDown& Next = Hero->Data().Ways.Next;
	if (Next.Floor == Info.Floor && Next.Seed == Info.Seed && (Next.Gain == GloamHatches::GainLens || Next.Gain == GloamHatches::GainParts || Next.Gain == GloamHatches::GainTonic)) { Owed = Next.Gain; }
	if (!Owed.IsNone() && Owed != GloamHatches::GainTonic && Ways.LastChest.X >= 0)
	{
		const FVector Where = Info.CellToWorld(Ways.LastChest);
		double Best = FMath::Square(double(GloamConst::CellSize));
		for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It)
		{
			const double Far = FVector::DistSquared2D(It->GetActorLocation(), Where);
			if (It->GetKind() == EGloamUsable::SeaChest && Far < Best) { Best = Far; LastChest = *It; }
		}
	}

	const TArray<GloamHatches::FPlate> Plates = GloamHatches::Offer(Hero->Data(), Info.Floor, Info.Seed);
	AGloamUsable* Exit = FGloamWaysHand::Hatch(InMode);
	if (Info.bBossFloor || Plates.Num() < 2 || Ways.Hatches.Num() == 0 || !Exit) { return; }
	Doors.Add({ Exit, Flat(Exit->GetActorLocation()), Plates[0], false });
	for (int32 Index = 0; Index < Ways.Hatches.Num() && Index + 1 < Plates.Num(); ++Index)
	{
		const FVector Where = Info.CellToWorld(Ways.Hatches[Index]);
		AGloamUsable* Hatch = FGloamWaysHand::Place(InMode, EGloamUsable::Hatch, Where);
		if (!Hatch) { continue; }
		Hatch->OnUsed.BindUObject(this, &AGloamHatchesBelow::Used, Doors.Num());
		Doors.Add({ Hatch, Where, Plates[Index + 1], false });
	}
	if (Doors.Num() < 2) { Doors.Reset(); return; }
	// Read before the game was closed: read still.
	if (Hero->Data().Ways.OfferedAt == Info.Seed) { for (int32 Index = 0; Index < Doors.Num(); ++Index) { Doors[Index].bRead = (Hero->Data().Ways.PlatesRead >> Index & 1) != 0; } }
	for (const FDoor& Door : Doors)
	{
		AGloamUsable* Hatch = Door.Hatch.Get();
		Hatch->SetVerb(LOCTEXT("ReadPlate", "Read the plate"));
		Hatch->SetLight(GloamHatches::DangerOf(Door.Plate.Way.Danger).Colour, HatchCandela, HatchLight);
	}
	FillMarks();
}

// One, two or three lanterns behind the hatch: the danger, to be read from the door of the room and without seeing colours.
void AGloamHatchesBelow::FillMarks()
{
	FTransform Fix;
	UInstancedStaticMeshComponent* Set = GloamFloorThings::Sheet(*this, Base, TEXT("SM_LanternStand"), Fix, EGloamMat::Count);
	if (!Set) { return; }
	Parts.Add(Set);
	const FVector Behind = FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector();
	const FVector Across = FRotator(0.f, GloamConst::CameraYaw + 90.f, 0.f).Vector();
	TArray<FTransform> Where;
	for (const FDoor& Door : Doors)
	{
		const int32 Marks = GloamHatches::DangerOf(Door.Plate.Way.Danger).Marks;
		for (int32 Index = 0; Index < Marks; ++Index)
		{
			Where.Add(Fix * FTransform(FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f), Door.At + Behind * 175.0 + Across * ((Index - (Marks - 1) * 0.5) * 80.0), FVector(0.7)));
		}
	}
	Set->AddInstances(Where, false, true, false);
}

// ---------------------------------------------------------------- Every frame

void AGloamHatchesBelow::Tick(float DeltaTime)
{
	using namespace GloamHatchesBelowLocal;
	Super::Tick(DeltaTime);
	Look -= DeltaTime;
	if (Look > 0.f || !Mode || !Mode->IsFloorReady()) { return; }
	Look = LookEvery;
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Wizard) { return; }
	const FVector Hero = Flat(Wizard->GetActorLocation());

	if (!Owed.IsNone())
	{
		// A tonic stands at the foot of the ladder. The rest lies in the last chest, or here if there is no such chest.
		const AGloamUsable* Chest = LastChest.Get();
		if (!Chest) { Pay(Mode->GetFloorInfo().CellToWorld(Mode->GetFloorInfo().Start) + FVector(90.0, -90.0, 0.0)); }
		else if (!Chest->CanUse()) { Pay(Flat(Chest->GetActorLocation())); }
	}
	if (bTold || Doors.Num() == 0) { return; }
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		if (FVector::DistSquared2D(Hero, Doors[Index].At) > FMath::Square(SeesWithin)) { continue; }
		const FIntPoint Cell = Mode->GetFloorInfo().WorldToCell(Doors[Index].At);
		if (FGloamWaysHand::Flow(*Mode).StepsAt(Cell) > 5) { continue; }        // behind a wall: not found yet
		bTold = true;
		// The nearest of the others, so that the words lead somewhere.
		int32 Other = INDEX_NONE;
		for (int32 Next = 0; Next < Doors.Num(); ++Next)
		{
			if (Next != Index && (Other == INDEX_NONE || FVector::DistSquared2D(Hero, Doors[Next].At) < FVector::DistSquared2D(Hero, Doors[Other].At))) { Other = Next; }
		}
		if (UGloamUi* Ui = UGloamUi::Get(this))
		{
			const FText Way = LiesWhere(this, FGloamWaysHand::Layout(*Mode).Levels, Mode->GetFloorInfo(), Hero, Doors[Other].At);
			Ui->Toast(Doors.Num() == 2 ? FText::Format(LOCTEXT("OneMore", "This is not the only way down. The other lies {0}"), Way) : FText::Format(LOCTEXT("TwoMore", "Three ways lead down from here. The next lies {0}"), Way), Lamplight);
		}
		break;
	}
}

void AGloamHatchesBelow::Pay(const FVector& From)
{
	const FName What = Owed;
	Owed = NAME_None;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (!Hero) { return; }
	// Struck off first: after a fall the floor is made again, and the promise is not kept twice.
	Hero->Change([&Info, What](FGloamHeroSave& Data)
	{
		if (Data.Ways.Next.Floor != Info.Floor || Data.Ways.Next.Gain != What) { return false; }
		Data.Ways.Next.Gain = NAME_None;
		return true;
	});
	const FVector High = From + FVector(0.0, 0.0, 80.0);
	if (What == GloamHatches::GainLens) { FGloamWaysHand::Lens(*Mode, High, 0.25f); }
	else if (What == GloamHatches::GainTonic) { FGloamWaysHand::Loose(*Mode, EGloamPickup::Tonic, 1, High); }
	else if (UGloamPartsBelow* Below = UGloamPartsBelow::Get(this)) { Below->Drop(GloamParts::OfRegion(Info.Biome), GloamHatches::PartsMore, High); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, High, FVector::UpVector, 24, 300.f, 0.5f, 1.3f, GloamHatchesBelowLocal::Lamplight); }
}

// ---------------------------------------------------------------- The plates

bool AGloamHatchesBelow::Ask(AGloamGameMode& InMode)
{
	AGloamHatchesBelow* Below = Find(&InMode);
	return Below && Below->Open(0);
}

void AGloamHatchesBelow::Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index) { Open(Index); }

bool AGloamHatchesBelow::Open(int32 Index)
{
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Doors.IsValidIndex(Index) || !Mode || !Mode->IsFloorReady() || !Ui) { return false; }
	At = Index;
	Doors[Index].bRead = true;
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		const int32 Seed = Mode->GetFloorInfo().Seed;
		Hero->Change([Seed, Index](FGloamHeroSave& Data)
		{
			if (Data.Ways.OfferedAt != Seed || (Data.Ways.PlatesRead >> Index & 1) != 0) { return false; }
			Data.Ways.PlatesRead |= 1 << Index;
			return true;
		});
	}
	bTold = true;                                               // the page says where the others lie
	Ui->OpenScreen(EGloamScreen::Hatch);
	return true;
}

FText AGloamHatchesBelow::WayTo(int32 Index) const
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	return Wizard && Mode && Doors.IsValidIndex(Index) ? GloamHatchesBelowLocal::LiesWhere(this, FGloamWaysHand::Layout(*Mode).Levels, Mode->GetFloorInfo(), Wizard->GetActorLocation(), Doors[Index].At) : FText::GetEmpty();
}

FString AGloamHatchesBelow::Take(int32 Index, EGloamRoad Road)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Mode || !Mode->IsFloorReady() || !IsRead(Index)) { return TEXT("That plate has not been read yet."); }
	const bool bCross = Road != EGloamRoad::None && Road != Hero->Data().Chart.Road;
	if (bCross && !GloamChart::MayCross(Hero->Data(), Mode->GetFloorInfo().Floor)) { return TEXT("There is no way over to that road."); }
	const GloamHatches::FPlate Plate = bCross ? GloamHatches::Under(Doors[Index].Plate, Hero->Data(), Road) : Doors[Index].Plate;
	// Both or neither: a crossing without its hatch would lead to another floor than the plate says.
	const bool bDone = Hero->Change([&Plate, bCross, Road](FGloamHeroSave& Data)
	{
		if (bCross && !GloamChart::Cross(Data, Road)) { return false; }
		return GloamHatches::Take(Data, Plate);
	});
	if (!bDone) { return TEXT("The hatch does not move."); }
	for (const FDoor& Door : Doors) { if (AGloamUsable* Hatch = Door.Hatch.Get()) { Hatch->SetReady(false); Hatch->SetLight(FLinearColor::White, 0.f); } }
	UE_LOG(LogGloam, Log, TEXT("Hatch %d of %d taken: %s"), Index + 1, Doors.Num(), *GloamHatches::Report(Hero->Data().Ways).Left(200));
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
	FGloamWaysHand::Descend(*Mode);
	return FString();
}

void AGloamHatchesBelow::ReadAll() { for (FDoor& Door : Doors) { Door.bRead = true; } }

FString AGloamHatchesBelow::Report() const
{
	FString Out = FString::Printf(TEXT("%d hatches%s%s\n"), FMath::Max(1, Doors.Num()), Owed.IsNone() ? TEXT("") : TEXT(", still owed: "), Owed.IsNone() ? TEXT("") : *Owed.ToString());
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const FGloamWayDown& Way = Doors[Index].Plate.Way;
		Out += FString::Printf(TEXT("  %d%s: floor %d, number %d, %s, state %s, danger %s, gain %s, %s\n"), Index + 1, Doors[Index].bRead ? TEXT(" (read)") : TEXT(""), Way.Floor, Way.Seed,
			*Way.Shape.ToString(), *Way.Condition.ToString(), *Way.Danger.ToString(), *Way.Gain.ToString(), *WayTo(Index).ToString());
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
