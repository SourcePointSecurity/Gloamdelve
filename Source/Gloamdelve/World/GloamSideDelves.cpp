#include "GloamSideDelves.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamDoors.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRestRooms.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Rules/GloamTravels.h"

#define LOCTEXT_NAMESPACE "GloamSideDelves"

namespace GloamSideDelvesLocal
{
	const FLinearColor Amber(1.f, 0.72f, 0.36f);
	constexpr float FallPause = 1.5f;                   // seconds from the fall to the way back
	constexpr float WakeShare = 0.5f;                   // of his health, when he fell
	constexpr float RuleReach = 620.f;                  // so near to the door its rule is told
}

// ---------------------------------------------------------------- The way in and out

UGloamSideDelves* UGloamSideDelves::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UGloamSideDelves>() : nullptr;
}

void UGloamSideDelves::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UGloamSideDelves::Tick));
}

void UGloamSideDelves::Deinitialize()
{
	FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
	Super::Deinitialize();
}

bool UGloamSideDelves::IsBuilding() const
{
	if (Step != EStep::Inside && Step != EStep::GoOut) { return false; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(GetGameInstance());
	return Mode && SidePlan.IsValid() && Mode->GetFloorInfo().Floor > 0 && !Mode->GetFloorInfo().IsMooring() && Mode->GetFloorInfo().Seed == SidePlan.Seed;
}

const FGloamSidePlan* UGloamSideDelves::Begins(int32 Floor)
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(GetGameInstance());
	const bool bOurs = Hero && Hero->Data().Id == Who && Floor == AboveInfo.Floor;
	if (Step == EStep::GoingIn && bOurs)
	{
		Step = EStep::Inside;
		return &SidePlan;
	}
	// The hero went another way: home by the bell, or another floor from the console.
	if (Step != EStep::GoingOut || !bOurs)
	{
		Step = EStep::None;
		bCarries = false;
	}
	return nullptr;
}

EGloamSideKind UGloamSideDelves::KindFor(const AGloamGameMode& Mode) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Hero) { return EGloamSideKind::ColdCellar; }
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	FGloamFloorRecipe Old;
	return GloamSidePlans::Pick(Info.Seed, Info.Floor, Info.Biome, Hero->Data().Sides.LastKinds, FindOld(Hero->Data(), Info.Seed, Old));
}

bool UGloamSideDelves::FindOld(const FGloamHeroSave& Hero, int32 Seed, FGloamFloorRecipe& Out) const
{
	if (GloamTravels::PickOld(Hero, Seed, Out)) { return true; }       // 5-H2: one of his favourites
	TArray<const FGloamFloorRecipe*> Fit;
	for (const FGloamFloorRecipe& One : Hero.Sides.Past) { if (One.IsValid() && One.Seed != Seed && One.Style != GloamIndex(EGloamFloorStyle::Arena)) { Fit.Add(&One); } }
	// Not the five he has just come from, as long as there are others. The newest stand last.
	for (int32 Fresh = FMath::Clamp(Fit.Num() - 5, 0, 5); Fresh > 0; --Fresh) { Fit.Pop(EAllowShrinking::No); }
	if (Fit.Num() == 0) { return false; }
	Out = *Fit[static_cast<int32>(HashCombine(static_cast<uint32>(Seed), 0x01Du) % static_cast<uint32>(Fit.Num()))];
	return true;
}

bool UGloamSideDelves::IsSpent() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(GetGameInstance());
	return Hero && Hero->Data().Sides.SideVisit == Hero->Data().FloorVisits;
}

void UGloamSideDelves::Enter(EGloamSideKind Kind, bool bTrial)
{
	if (Step != EStep::None || Kind >= EGloamSideKind::Count) { return; }
	Step = EStep::GoIn;
	Wanted = Kind;
	bTrialRun = bTrial;
	Wait = 0.f;
}

bool UGloamSideDelves::Leave(bool bFell)
{
	if (Step != EStep::Inside) { return Step == EStep::GoOut; }       // already on the way: a second fall changes nothing
	Step = EStep::GoOut;
	bHeroFell = bFell;
	Wait = bFell ? GloamSideDelvesLocal::FallPause : 0.f;
	return true;
}

void UGloamSideDelves::Carry(const AGloamWizard& Wizard)
{
	bCarries = true;
	HealthShare = Wizard.HealthFraction();
	GaugeShare = FGloamExtrasHand::ManaShare(Wizard);
	TonicsLeft = Wizard.GetTonics();
}

void UGloamSideDelves::GoIn(AGloamGameMode& Mode, AGloamWizard& Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	Step = EStep::None;
	if (!Hero) { return; }
	const bool bKept = FGloamExtrasHand::HoldFloor(Mode, KeptFloor);
	if (!bKept && !bTrialRun)
	{
		// Without the floor above there is no way back to it, and that would cost him everything on it.
		if (UGloamFx* Fx = UGloamFx::Get(&Mode)) { Fx->Cue(EGloamCue::DoorLocked, Wizard.GetActorLocation()); }
		if (UGloamUi* Ui = UGloamUi::Get(&Mode)) { Ui->Toast(LOCTEXT("Stuck", "The door does not move"), GloamSideDelvesLocal::Amber); }
		UE_LOG(LogGloam, Warning, TEXT("Side delve: the floor above could not be kept, so the door stays shut"));
		return;
	}
	AboveInfo = Mode.GetFloorInfo();
	Who = Hero->Data().Id;
	const int32 Seed = FMath::Max(1, static_cast<int32>(HashCombine(static_cast<uint32>(AboveInfo.Seed), 0x51DE1u) & 0x7FFFFFFFu));
	FGloamFloorRecipe Old;
	const bool bOld = FindOld(Hero->Data(), AboveInfo.Seed, Old);
	if (Wanted == EGloamSideKind::OldFloor && !bOld)
	{
		// Only from the console: a floor that nobody has seen.
		Old.Floor = FMath::Max(1, AboveInfo.Floor - 3);
		Old.Seed = Seed ^ 0x5A5A;
		Old.Style = GloamIndex(EGloamFloorStyle::Rings);
		Old.Biome = GloamIndex(AboveInfo.Biome);
	}
	const double Began = FPlatformTime::Seconds();
	SidePlan = GloamSidePlans::Make(Wanted, Seed, AboveInfo.Floor, AboveInfo.Biome, Wanted == EGloamSideKind::OldFloor ? &Old : nullptr);
	UE_LOG(LogGloam, Log, TEXT("Side delve %s planned in %.1f ms"), GloamSidePlans::Row(SidePlan.Kind).Id, (FPlatformTime::Seconds() - Began) * 1000.0);
	const FName Id(GloamSidePlans::Row(SidePlan.Kind).Id);
	Hero->Change([Id](FGloamHeroSave& Data)
	{
		Data.Sides.SideVisit = Data.FloorVisits;
		Data.Sides.NoteKind(Id);
		return true;
	});
	Carry(Wizard);
	Step = EStep::GoingIn;
	FGloamExtrasHand::Load(Mode, AboveInfo.Floor);
}

bool UGloamSideDelves::Tick(float DeltaTime)
{
	if (Step == EStep::None && !bCarries) { return true; }
	AGloamGameMode* Mode = AGloamGameMode::Get(GetGameInstance());
	if (!Mode || !Mode->IsFloorReady()) { return true; }
	AGloamWizard* Wizard = AGloamWizard::Find(Mode);
	if (!Wizard) { return true; }

	if (Step == EStep::GoIn)
	{
		if (Wizard->IsUp() && !Mode->IsAtMooring()) { GoIn(*Mode, *Wizard); } else { Step = EStep::None; }
		return true;
	}
	if (Step == EStep::GoOut)
	{
		Wait -= DeltaTime;
		if (Wait > 0.f) { return true; }
		if (!Wizard->IsUp()) { bHeroFell = true; }       // he fell in the very moment he left
		Carry(*Wizard);
		if (bHeroFell) { HealthShare = GloamSideDelvesLocal::WakeShare; }
		FGloamExtrasHand::GiveBack(*Mode, KeptFloor);
		Step = EStep::GoingOut;
		FGloamExtrasHand::Load(*Mode, AboveInfo.Floor);
		return true;
	}
	if (!bCarries || Step == EStep::GoingIn || FGloamExtrasHand::IsReopening(*Mode)) { return true; }

	// A floor has just been opened, ours or the old one: he is as he was when he left the other.
	bCarries = false;
	FGloamExtrasHand::SetHealth(*Wizard, HealthShare);
	FGloamExtrasHand::SetTank(*Wizard, GaugeShare, TonicsLeft);
	UGloamUi* Ui = UGloamUi::Get(Mode);
	if (Step == EStep::Inside)
	{
		const FGloamSideRow& Row = GloamSidePlans::Row(SidePlan.Kind);
		if (Ui) { Ui->Banner(FText::FromString(Row.Name), FText::FromString(Row.Rule)); }
	}
	else if (Step == EStep::GoingOut)
	{
		Step = EStep::None;
		KeptFloor.Empty();
		if (UGloamFx* Fx = bHeroFell ? UGloamFx::Get(Mode) : nullptr) { Fx->Cue(EGloamCue::DoorShut, Wizard->GetActorLocation(), 0.85f); }
		if (Ui && bHeroFell) { Ui->Banner(LOCTEXT("WokeTitle", "You wake at the door"), LOCTEXT("WokeUnder", "It has fallen shut behind you")); }
		bHeroFell = false;
	}
	return true;
}

void UGloamSideDelves::ShapeWish(FGloamExtraWish& Wish)
{
	if (!bForced) { return; }
	bForced = false;
	Wish = Forced;
}

void UGloamSideDelves::Made(AGloamGameMode& Mode, bool bAgain)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Hero || bAgain || Recent.Seed != Mode.GetFloorInfo().Seed || !Recent.IsValid()) { ChestLeft = FIntPoint(-1, -1); return; }
	const FGloamFloorRecipe Now = Recent;
	const FIntPoint Chest = ChestLeft;
	ChestLeft = FIntPoint(-1, -1);
	Hero->Change([Now, Chest](FGloamHeroSave& Data)
	{
		if (Data.Sides.Past.Num() > 0 && Chest.X >= 0) { Data.Sides.Past.Last().LeftChest = Chest; }
		Data.Sides.NoteFloor(Now);
		return true;
	});
}

void UGloamSideDelves::Dress(AGloamGameMode& Mode)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AGloamSideRules* Rules = Mode.GetWorld()->SpawnActor<AGloamSideRules>(AGloamSideRules::StaticClass(), FTransform::Identity, Params)) { Rules->Begin(Mode, SidePlan); }
}

void UGloamSideDelves::QueueFoes(AGloamGameMode& Mode)
{
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FGloamSideRow& Row = GloamSidePlans::Row(SidePlan.Kind);
	FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(SidePlan.Seed), 0xF0u)));
	TArray<FIntPoint> Homes;
	for (const FGloamSideMark& Mark : SidePlan.Marks)
	{
		if (Mark.What == EGloamSideMark::Foe && Mark.Group == 0) { Homes.Add(Mark.Cell); }
		if (Mark.What == EGloamSideMark::Sleeper) { FGloamExtrasHand::Queue(Mode, Rng, Info.CellToWorld(Mark.Cell), 0.4f); }      // one in each bed
	}
	if (Homes.Num() == 0 || Row.FoeShare <= 0.f) { return; }
	// In the Stamping Hall there are fewer of them, and no blow is meant to be enough.
	const float Health = SidePlan.Kind == EGloamSideKind::StampingHall ? 6.5f : 1.f;
	const float Each = GloamRules::FoeBudget(Info.Floor) * Row.FoeShare / Homes.Num();
	for (const FIntPoint& Cell : Homes) { FGloamExtrasHand::Queue(Mode, Rng, Info.CellToWorld(Cell), Each, Health); }
}

// ---------------------------------------------------------------- The door on the floor above

AGloamSideDoor* AGloamSideDoor::Find(const UObject* WorldContext) { return GloamFindOne<AGloamSideDoor>(WorldContext); }

void AGloamSideDoor::Arrive(AGloamGameMode& InMode, const FGloamExtras& Extras)
{
	const UGloamSideDelves* Sides = UGloamSideDelves::Get(&InMode);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamSideDoor* Me = Sides ? InMode.GetWorld()->SpawnActor<AGloamSideDoor>(AGloamSideDoor::StaticClass(), FTransform::Identity, Params) : nullptr;
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Kind = Sides->KindFor(InMode);
	const FVector Wall(Extras.SideWall.X, Extras.SideWall.Y, 0.0);
	const FVector At = InMode.GetFloorInfo().CellToWorld(Extras.SideCell);
	const FGloamSideRow& Row = GloamSidePlans::Row(Me->Kind);
	const FString Shape(Row.Door);
	const float Yaw = Wall.IsNearlyZero() ? 0.f : static_cast<float>((-Wall).Rotation().Yaw);
	Me->Place = At;
	if (Shape == TEXT("Well"))
	{
		Me->Put(TEXT("SM_Side_Well"), At, 0.f);
		Me->MakeBlock(At + FVector(0.0, 0.0, 45.0), FVector(190.0, 190.0, 90.0), 0.f, true);
	}
	else if (Shape == TEXT("Boat"))
	{
		Me->Put(TEXT("SM_Moor_Water"), At + FVector(0.0, 0.0, 3.0), 0.f, FVector(0.095, 0.095, 1.0));
		Me->Put(TEXT("SM_Moor_Boat"), At + FVector(0.0, 0.0, 4.0), Yaw + 90.f, FVector(0.78));
		Me->MakeBlock(At + FVector(0.0, 0.0, 60.0), FVector(140.0, 340.0, 120.0), Yaw, true);
	}
	else
	{
		// In the wall itself, as low as a child.
		Me->Place = At + Wall * 170.0;
		Me->Put(TEXT("SM_VaultDoor"), At + Wall * (GloamConst::CellSize * 0.5 - 6.0), Yaw, FVector(0.7, 0.42, 0.55));
	}
	const bool bSpent = Sides->IsSpent();
	Me->MakeLight(nullptr, Me->Place + FVector(0.0, 0.0, 170.0), bSpent ? FLinearColor(0.3f, 0.4f, 0.6f) : FLinearColor(0.45f, 0.95f, 0.75f), bSpent ? 6.f : 34.f, 800.f);
	if (bSpent) { Me->bToldRule = true; return; }          // it has fallen shut
	const FText Verb = Shape == TEXT("Well") ? LOCTEXT("GoWell", "Climb down: {0}") : (Shape == TEXT("Boat") ? LOCTEXT("GoBoat", "Take the boat: {0}") : LOCTEXT("GoDoor", "Through the small door: {0}"));
	if (AGloamUsable* Thing = Me->MakeHandle(Me->Place, FText::Format(Verb, FText::FromString(Row.Name)), 240.f)) { Thing->OnUsed.BindUObject(Me, &AGloamSideDoor::OnEnter); }
}

void AGloamSideDoor::OnEnter(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::Descend, Place); }
	if (UGloamSideDelves* Sides = UGloamSideDelves::Get(this)) { Sides->Enter(Kind); }
}

void AGloamSideDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bToldRule || !Mode || !Mode->IsFloorReady()) { return; }
	const AGloamWizard* Wizard = GetHero();
	if (!Wizard || FVector::DistSquared2D(Wizard->GetActorLocation(), Place) > FMath::Square(GloamSideDelvesLocal::RuleReach)) { return; }
	bToldRule = true;
	Tell(FText::FromString(GloamSidePlans::Row(Kind).Rule), FLinearColor(0.55f, 0.95f, 0.8f));
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
struct FGloamSideCommands
{
	static bool Go(UWorld* World, const FVector& At)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		FVector Spot;
		if (!Mode || !Wizard || !Mode->IsFloorReady() || !FGloamExtrasHand::Flow(*Mode).FindFreeNear(At, 45.f, Spot)) { return false; }
		Spot.Z = Wizard->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		return Wizard->TeleportTo(Spot, Wizard->GetActorRotation(), false, true);
	}

	static void RunSide(const TArray<FString>& Args, UWorld* World)
	{
		UGloamSideDelves* Sides = UGloamSideDelves::Get(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Sides || !Mode || !Mode->IsFloorReady() || Mode->IsAtMooring()) { UE_LOG(LogGloam, Display, TEXT("Gloam.Side needs a floor")); return; }
		const FString Asked = Args.Num() > 0 ? Args[0] : FString();
		if (Asked == TEXT("back")) { Sides->Leave(false); return; }
		if (Asked == TEXT("at"))
		{
			static const TCHAR* const Marks[] = { TEXT("Foe"), TEXT("Prize"), TEXT("Fire"), TEXT("Lamp"), TEXT("Hook"), TEXT("Chest"), TEXT("AirBell"), TEXT("Cage"), TEXT("PairLever"), TEXT("Sleeper"),
				TEXT("Purse"), TEXT("BoltLever"), TEXT("Press"), TEXT("PressLever"), TEXT("Wheel"), TEXT("Board") };
			static_assert(UE_ARRAY_COUNT(Marks) == static_cast<int32>(EGloamSideMark::Count), "One name for each mark");
			const AGloamSideRules* Rules = AGloamSideRules::Find(World);
			const FString Which = Args.Num() > 1 ? Args[1] : FString();
			TArray<FIntPoint> Cells;
			if (Rules && Which == TEXT("Pane")) { Cells = Rules->GetPlan().Panes; }
			for (int32 Index = 0; Rules && Index < Rules->GetPlan().Marks.Num(); ++Index)
			{
				const FGloamSideMark& Mark = Rules->GetPlan().Marks[Index];
				if (Which.Equals(Marks[static_cast<int32>(Mark.What)], ESearchCase::IgnoreCase)) { Cells.Add(Mark.Cell); }
			}
			const int32 Pick = Args.Num() > 2 ? FCString::Atoi(*Args[2]) : 0;
			if (!Cells.IsValidIndex(Pick) || !Go(World, Mode->GetFloorInfo().CellToWorld(Cells[Pick]))) { UE_LOG(LogGloam, Display, TEXT("Gloam.Side at: no %s with the number %d here"), *Which, Pick); }
			return;
		}
		if (Asked == TEXT("door"))
		{
			const AGloamSideDoor* Door = AGloamSideDoor::Find(World);
			if (!Door || !Go(World, Door->GetPlace())) { UE_LOG(LogGloam, Display, TEXT("This floor has no side delve. Gloam.Extras side makes one that has")); }
			return;
		}
		FString Names;
		for (const FGloamSideRow& Row : GloamSidePlans::Rows())
		{
			Names += FString(TEXT(" ")) + Row.Id;
			if (Asked.Equals(Row.Id, ESearchCase::IgnoreCase)) { Sides->Enter(Row.Kind, true); return; }
		}
		UE_LOG(LogGloam, Display, TEXT("Gloam.Side back, door, or one of:%s"), *Names);
	}

	static void RunExtras(const TArray<FString>& Args, UWorld* World)
	{
		UGloamSideDelves* Sides = UGloamSideDelves::Get(World);
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Sides || !Mode || !Mode->IsFloorReady()) { return; }
		FGloamExtraWish Wish;
		Wish.bWing = Args.Contains(TEXT("wing"));
		Wish.bShortCut = Args.Contains(TEXT("cut"));
		Wish.bRest = Args.Contains(TEXT("rest"));
		Wish.bSide = Args.Contains(TEXT("side"));
		Sides->Force(Wish);
		Mode->BeginDelve(FMath::Max(1, Mode->GetFloorInfo().Floor));
	}

	static void RunDoors(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamDoors* Doors = AGloamDoors::Find(World);
		FVector At;
		if (!Doors) { UE_LOG(LogGloam, Display, TEXT("Nothing of doors on this floor")); return; }
		for (int32 Index = 0; Index < Doors->GetPlan().Doors.Num(); ++Index)
		{
			const FGloamDoorPlan& Door = Doors->GetPlan().Doors[Index];
			UE_LOG(LogGloam, Display, TEXT("Door %d: use %d, %d wide, room %d to %d"), Index, static_cast<int32>(Door.Use), Door.At.Width(), Door.At.Room, Door.At.Beyond);
		}
		if (Doors->PlaceOf(EGloamDoorUse::Plain, -260.0, At)) { Go(World, At); }
	}

	static void RunWing(const TArray<FString>& Args, UWorld* World)
	{
		AGloamDoors* Doors = AGloamDoors::Find(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		FVector At;
		if (!Doors || !Mode || !Doors->GetPlan().Wing.IsValid()) { UE_LOG(LogGloam, Display, TEXT("This floor has no wing. Gloam.Extras wing makes one that may have")); return; }
		const FString Asked = Args.Num() > 0 ? Args[0] : FString();
		if (Asked == TEXT("key")) { Go(World, Mode->GetFloorInfo().CellToWorld(Doors->GetPlan().Wing.KeyCell)); return; }
		const bool bHave = Asked == TEXT("have");
		if (bHave) { Doors->GiveKey(); }
		if (Doors->PlaceOf(EGloamDoorUse::Lock, bHave ? 100.0 : 210.0, At)) { Go(World, At); }
	}

	static void RunRest(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamRestRoom* Rest = AGloamRestRoom::Find(World);
		if (!Rest || !Go(World, Rest->GetPlace())) { UE_LOG(LogGloam, Display, TEXT("This floor has no rest room. Gloam.Extras rest makes one that may have")); }
	}
};

namespace GloamSideDelvesLocal
{
	FAutoConsoleCommandWithWorldAndArgs SideCommand(TEXT("Gloam.Side"), TEXT("Gloam.Side <kind> goes into a side delve from here, Gloam.Side at <mark> [number] goes to something in it, such as Press or Pane, Gloam.Side back leaves it, Gloam.Side door goes to the door of this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamSideCommands::RunSide));
	FAutoConsoleCommandWithWorldAndArgs ExtrasCommand(TEXT("Gloam.Extras"), TEXT("This floor anew with what is named: Gloam.Extras wing cut rest side"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamSideCommands::RunExtras));
	FAutoConsoleCommandWithWorldAndArgs DoorsCommand(TEXT("Gloam.Doors"), TEXT("Lists the doors of this floor and goes to the first"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamSideCommands::RunDoors));
	FAutoConsoleCommandWithWorldAndArgs WingCommand(TEXT("Gloam.Wing"), TEXT("Goes to the locked wing; Gloam.Wing key to its key, Gloam.Wing have hands it over"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamSideCommands::RunWing));
	FAutoConsoleCommandWithWorldAndArgs RestCommand(TEXT("Gloam.Rest"), TEXT("Goes to the fire of the rest room"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FGloamSideCommands::RunRest));
}
#endif

#undef LOCTEXT_NAMESPACE
