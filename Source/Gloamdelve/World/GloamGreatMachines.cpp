#include "World/GloamGreatMachines.h"

#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamLayout.h"
#include "GloamLevels.h"
#include "GloamPieceRules.h"
#include "GloamRecipes.h"
#include "GloamRoomPieces.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamFloorMenu.h"
#include "World/GloamFloorParts.h"
#include "World/GloamSoundscape.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamGreatMachines"

namespace GloamMachinesLocal
{
	FGloamGreatMachinePlan Plan;                                 // of the floor that is being made or played
	EGloamMachineKind ForcedKind = EGloamMachineKind::Count;     // the console; Count: as the dice say

	constexpr double SeenFrom = 1100.0;
	constexpr double NoiseReach = 1800.0;                   // the machine is heard so far
	constexpr double StirReach = 300.0;                     // from the middle of a cell that changes
	constexpr double SwimmersHear = 1000.0;                 // fresh water brings them out
	constexpr double Audible = 2600.0;
	constexpr float LookEvery = 0.3f;
	constexpr float SoundEvery = 0.45f;
	constexpr float DimShare = 0.35f;                       // foes of fire in the wet
	constexpr float DimSeconds = 12.f;

	bool IsOfFire(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::WickAngler || Kind == EGloamFoeKind::WickPriest; }

	FText VerbOf(EGloamMachineKind Kind)
	{
		switch (Kind)
		{
		case EGloamMachineKind::Sluice:  return LOCTEXT("VerbSluice", "Raise the gate");
		case EGloamMachineKind::Furnace: return LOCTEXT("VerbFurnace", "Open the furnace");
		default:                         return LOCTEXT("VerbFan", "Start the fan");
		}
	}

	FText HintOf(const FGloamGreatMachinePlan& What)
	{
		switch (What.Kind)
		{
		case EGloamMachineKind::Sluice:  return LOCTEXT("HintSluice", "The great sluice: it takes the water from one half of this floor and gives it to the other");
		case EGloamMachineKind::Furnace: return What.bHot ? LOCTEXT("HintSlag", "The great furnace: lit, it melts the cold slag, and the crusts with it") : LOCTEXT("HintIce", "The great furnace: lit, it melts the ice, the walls of it and the floors of it");
		default:                         return LOCTEXT("HintFan", "The great fan: it blows the fog off this floor, and moves whatever lies still on the water");
		}
	}

	FText DoneOf(EGloamMachineKind Kind, bool bAfter)
	{
		switch (Kind)
		{
		case EGloamMachineKind::Sluice:  return bAfter ? LOCTEXT("DoneSluice", "The water has changed sides") : LOCTEXT("BackSluice", "The water is back where it was");
		case EGloamMachineKind::Furnace: return bAfter ? LOCTEXT("DoneFurnace", "The floor is warm now") : LOCTEXT("BackFurnace", "The floor has gone cold again");
		default:                         return bAfter ? LOCTEXT("DoneFan", "The air is clear, and the rafts have moved") : LOCTEXT("BackFan", "The air stands still again");
		}
	}

	struct FPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartMachines"; }
		virtual int32 Order() const override { return 30; }

		virtual void Opens() override
		{
			GloamBelow::Open(GloamBelow::EPart::Machine);
			GloamFloorMenu::Open(TEXT("Machine"));
		}

		// Only the console has a say here: which machine the next floors get. The plan of the floor stays.
		virtual bool Make(AGloamGameMode& Mode) override
		{
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (ForcedKind == EGloamMachineKind::Count || FGloamExtrasHand::IsReopening(Mode) || Info.bBossFloor || Info.Below.HasOwnPlan()) { return false; }
			Info.Below.Machine = ForcedKind;
			if (ForcedKind == EGloamMachineKind::Sluice && Info.Below.SunkLevel != INDEX_NONE)
			{
				UE_LOG(LogGloam, Display, TEXT("A level of this floor is sunk: it gets the fan instead of the sluice"));
				Info.Below.Machine = EGloamMachineKind::Fan;
			}
			return false;
		}

		virtual void Shape(AGloamGameMode& Mode) override
		{
			Plan = FGloamGreatMachinePlan();
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (Info.Below.Machine == EGloamMachineKind::None || Info.bBossFloor || Info.IsMooring() || Info.Below.HasOwnPlan()) { return; }
			Plan = GloamGreatMachines::Plan(FGloamExtrasHand::Layout(Mode), Info.Below.Machine, Info.Biome, Info.Seed, Info.Below.SunkLevel);
			if (!Plan.IsValid())
			{
				UE_LOG(LogGloam, Display, TEXT("Floor %d has no room for its machine"), Info.Floor);
				Info.Below.Machine = EGloamMachineKind::None;
				return;
			}
			Info.Below.MachineCell = Plan.Cell;
			TArray<FIntPoint> Chests;
			if (Plan.Chest.X >= 0) { Chests.Add(Plan.Chest); }
			if (Plan.Small.X >= 0) { Chests.Add(Plan.Small); }
			FGloamLies Lies = Plan.Lies;
			GloamWaters::Take(Mode, MoveTemp(Lies), Chests);
			if (!Plan.bPiece) { FGloamExtrasHand::Layout(Mode).Ways.Kept.AddUnique(Plan.Cell); }
		}

		virtual void Keep(AGloamGameMode& Mode) override
		{
			if (!Plan.IsValid() || Plan.bPiece) { return; }
			FGloamExtrasHand::Flow(Mode).BlockCell(Plan.Cell);
			FGloamExtrasHand::TakeCells(Mode, { Plan.Cell });
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!Plan.IsValid()) { return; }
			AGloamGreatMachine::Arrive(Mode);
			if (FGloamExtrasHand::IsReopening(Mode)) { return; }                // the keeper puts the chests back, or not
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			if (Plan.Chest.X >= 0) { FGloamExtrasHand::PlaceChest(Mode, Info.CellToWorld(Plan.Chest), 3, EGloamRarity::Gilded); }
			if (Plan.Small.X >= 0) { FGloamExtrasHand::PlaceChest(Mode, Info.CellToWorld(Plan.Small), 2, EGloamRarity::Etched); }
		}

		virtual void Leave(AGloamGameMode& Mode) override { Plan = FGloamGreatMachinePlan(); }

		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override
		{
			const AGloamGreatMachine* Machine = Plan.IsValid() ? AGloamGreatMachine::Find(&Mode) : nullptr;
			if (Machine && Machine->IsSeen()) { Out.Add(Machine->GetHandle()); }
		}

		virtual FText Line(const AGloamGameMode& Mode) const override
		{
			const AGloamGreatMachine* Machine = Plan.IsValid() ? AGloamGreatMachine::Find(&Mode) : nullptr;
			return Machine && Machine->IsRunning() ? Machine->GetLine() : FText::GetEmpty();
		}

		virtual float Bar(const AGloamGameMode& Mode) const override
		{
			const AGloamGreatMachine* Machine = Plan.IsValid() ? AGloamGreatMachine::Find(&Mode) : nullptr;
			return Machine && Machine->IsRunning() ? Machine->GetShare() : -1.f;
		}

		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const AGloamGreatMachine* Machine = Plan.IsValid() ? AGloamGreatMachine::Find(&Mode) : nullptr;
			return Machine ? static_cast<uint32>(Machine->GetTimes()) * 2u + (Machine->IsSeen() ? 1u : 0u) : 0u;
		}

		// A change that is under way counts as done: the floor comes back in the state it was turning into.
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			const AGloamGreatMachine* Machine = Plan.IsValid() ? AGloamGreatMachine::Find(&Mode) : nullptr;
			if (!Machine) { return; }
			Out.Row();
			Out.Flag("On", Machine->IsAfter());
			Out.Int("Times", Machine->GetTimes());
			Out.Flag("Seen", Machine->IsSeen());
		}

		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			AGloamGreatMachine* Machine = Plan.IsValid() ? AGloamGreatMachine::Find(&Mode) : nullptr;
			if (!Machine) { return; }
			const GloamFloorCodec::FRow Row = In.Row("PartMachines", 0);
			Machine->SetState(Row.Flag("On"), FMath::Clamp(Row.Int32("Times"), 0, 100000), Row.Flag("Seen"));
		}
	};
	static FPart Part;
}

const FGloamGreatMachinePlan& GloamGreatMachines::Now() { return GloamMachinesLocal::Plan; }

void GloamGreatMachines::Wish(const AGloamGameMode& Mode, GloamRecipes::FWish& Wish)
{
	const FGloamGreatMachinePlan& Mine = Now();
	if (!Mine.IsValid() || !Mine.bPiece) { return; }
	Wish.Machine = PieceOf(Mine.Kind);
	Wish.MachineRoom = Mine.Room;
}

// ---------------------------------------------------------------- The machine

AGloamGreatMachine* AGloamGreatMachine::Find(const UObject* WorldContext) { return GloamFindOne<AGloamGreatMachine>(WorldContext); }

AGloamGreatMachine* AGloamGreatMachine::Arrive(AGloamGameMode& InMode)
{
	if (AGloamGreatMachine* Old = Find(&InMode)) { Old->Destroy(); }
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	if (!Plan.IsValid()) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamGreatMachine* Me = InMode.GetWorld()->SpawnActor<AGloamGreatMachine>(AGloamGreatMachine::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return nullptr; }
	Me->Mode = &InMode;
	Me->Held.Init(false, Plan.Groups.Num());
	Me->Speed = GloamGreatMachines::SpeedFor(Plan.Far.Num() > 0 ? Plan.Far.Last() : 0.f);
	const FVector Middle = InMode.GetFloorInfo().CellToWorld(Plan.Cell);
	Me->HandleAt = Middle;

	// The piece of the room is the machine, when it stands there. Its handle, its blow and its rest are its own affair; we hear of the pull.
	const AGloamRoomPieces* Pieces = AGloamRoomPieces::Find(&InMode);
	FVector Where = Middle;
	if (Pieces && Pieces->FindNear(Middle, GloamGreatMachines::PieceOf(Plan.Kind), Where) && FVector::Dist2D(Where, Middle) < GloamConst::CellSize * 2.5)
	{
		Me->HandleAt = FVector(Where.X, Where.Y, 0.0);
		Me->Hears = AGloamRoomPieces::OnMachine().AddUObject(Me, &AGloamGreatMachine::Used);
		return Me;
	}
	const FName Body = Plan.Kind == EGloamMachineKind::Sluice ? TEXT("SM_VaultDoor") : Plan.Kind == EGloamMachineKind::Furnace ? TEXT("SM_Moor_Forge") : TEXT("SM_Gears");
	Me->Put(Body, Middle, 0.f);
	Me->MakeBlock(Middle + FVector(0.0, 0.0, 120.0), FVector(170.0, 170.0, 240.0), 0.f, true);
	Me->HandleAt = Middle + FVector(-150.0, 0.0, 0.0);
	Me->Handle = Me->MakeHandle(Me->HandleAt, GloamMachinesLocal::VerbOf(Plan.Kind), 190.f);
	if (Me->Handle) { Me->Handle->OnUsed.BindUObject(Me, &AGloamGreatMachine::UsedOwn); }
	return Me;
}

void AGloamGreatMachine::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Hears.IsValid()) { AGloamRoomPieces::OnMachine().Remove(Hears); Hears.Reset(); }
	Super::EndPlay(Reason);
}

void AGloamGreatMachine::SetState(bool bAfter, int32 InTimes, bool bInSeen)
{
	bOn = bAfter;
	Times = InTimes;
	bSeen = bInSeen;
	Next = MAX_int32;
	if (bOn) { GloamSound::Machine(this, GloamGreatMachines::Now().Kind, HandleAt, true); }       // it has been running all the time
	AGloamWaters* Water = AGloamWaters::Find(this);
	if (!Water) { return; }
	for (const int32 Index : GloamGreatMachines::Now().Order) { Water->Lay(Index, Goal(Index), false); }
}

void AGloamGreatMachine::Used(AGloamGameMode* Where, const FGloamPieceWork& Work, AGloamWizard* Wizard)
{
	if (Where != Mode || Work.Id != GloamGreatMachines::PieceOf(GloamGreatMachines::Now().Kind) || Work.Room != GloamGreatMachines::Now().Room) { return; }
	Start();
}

void AGloamGreatMachine::UsedOwn(AGloamUsable* Thing, AGloamWizard* Wizard) { Pull(); }

bool AGloamGreatMachine::Pull()
{
	if (RestLeft > 0.f || !GloamGreatMachines::Now().IsValid()) { return false; }
	Start();
	return true;
}

void AGloamGreatMachine::Start()
{
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	bOn = !bOn;
	bSeen = true;
	++Times;
	Front = 0.f;
	Next = 0;
	NextSound = 0.f;
	RestLeft = GloamGreatMachines::Rest;
	for (bool& bHeld : Held) { bHeld = false; }
	if (Handle) { Handle->SetReady(false); }
	if (AGloamWaters* Water = AGloamWaters::Find(this)) { Water->SetRunning((Plan.Far.Num() > 0 ? Plan.Far.Last() / Speed : 0.f) + 12.f); }
	GloamSound::Machine(this, Plan.Kind, HandleAt, bOn);       // it starts and goes on running, or comes to rest
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Motes(Plan.Kind == EGloamMachineKind::Sluice ? EGloamMote::Splash : Plan.Kind == EGloamMachineKind::Furnace ? EGloamMote::Ember : EGloamMote::Dust, HandleAt + FVector(0.0, 0.0, 90.0), FVector::UpVector, 30, 320.f, 0.8f, 1.3f);
	}
	// Such a thing is not started in secret.
	if (!Mode) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && !Foe->IsAwake() && !Foe->IsBoss() && FVector::DistSquared2D(Foe->GetActorLocation(), HandleAt) < FMath::Square(GloamMachinesLocal::NoiseReach)) { Foe->Rouse(false); }
	}
}

float AGloamGreatMachine::GetShare() const
{
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	return Plan.Far.Num() > 0 && Plan.Far.Last() > 0.f ? FMath::Clamp(Front / Plan.Far.Last(), 0.f, 1.f) : 1.f;
}

FText AGloamGreatMachine::GetLine() const
{
	switch (GloamGreatMachines::Now().Kind)
	{
	case EGloamMachineKind::Sluice:  return LOCTEXT("LineSluice", "The water is moving: get out of the low rooms");
	case EGloamMachineKind::Furnace: return bOn ? LOCTEXT("LineFurnace", "The heat is spreading: do not stand on what can melt") : LOCTEXT("LineCold", "The cold is spreading");
	default:                         return LOCTEXT("LineFan", "The wind goes through the floor: the rafts are moving");
	}
}

int32 AGloamGreatMachine::GroupOf(int32 Index) const
{
	return GloamGreatMachines::Now().Groups.IndexOfByPredicate([Index](const FGloamMachineGroup& Group) { return Group.Mouth.Contains(Index); });
}

EGloamLie AGloamGreatMachine::Goal(int32 Index) const
{
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	const int32 Group = GroupOf(Index);
	// Held open for the hero: it stays in the state in which it is a way.
	const bool bState = Held.IsValidIndex(Group) && Held[Group] ? !Plan.Groups[Group].bAfter : bOn;
	return bState ? Plan.Lies.Other[Index] : Plan.Lies.First[Index];
}

bool AGloamGreatMachine::IsHeroIn(const FGloamMachineGroup& Group, bool bMouthToo) const
{
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero || !Mode) { return false; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Here = Info.WorldToCell(Hero->GetActorLocation());
	if (!Info.InGrid(Here)) { return false; }
	const int32 Index = Info.ToIndex(Here);
	return Group.Behind.Contains(Index) || (bMouthToo && Group.Mouth.Contains(Index));
}

void AGloamGreatMachine::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	if (!Mode || !Plan.IsValid() || !Mode->IsFloorReady()) { return; }
	if (RestLeft > 0.f)
	{
		RestLeft -= DeltaTime;
		if (RestLeft <= 0.f && Handle) { Handle->SetReady(true); }
	}
	if (IsRunning()) { TickWave(DeltaTime); }
	NextLook -= DeltaTime;
	if (NextLook <= 0.f)
	{
		NextLook = GloamMachinesLocal::LookEvery;
		TickHeld(DeltaTime);
		const AGloamWizard* Hero = bSeen ? nullptr : GetHero();
		if (Hero && FVector::DistSquared2D(Hero->GetActorLocation(), HandleAt) < FMath::Square(GloamMachinesLocal::SeenFrom))
		{
			bSeen = true;
			Tell(GloamMachinesLocal::HintOf(Plan));
		}
	}
	if (TriesLeft > 0) { TickTry(DeltaTime); }
}

void AGloamGreatMachine::TickWave(float DeltaTime)
{
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	AGloamWaters* Water = AGloamWaters::Find(this);
	if (!Water) { Next = MAX_int32; return; }
	Front += Speed * DeltaTime;
	const int32 First = Next;
	for (int32 Left = GloamGreatMachines::MostAtOnce; Left > 0 && Plan.Order.IsValidIndex(Next) && Plan.Far[Next] <= Front; --Left, ++Next)
	{
		const int32 Index = Plan.Order[Next];
		const int32 Group = GroupOf(Index);
		// Nobody is shut in: a dead end waits until he has left it.
		if (Held.IsValidIndex(Group) && !Held[Group] && Plan.Groups[Group].bAfter == bOn && IsHeroIn(Plan.Groups[Group], true))
		{
			// What of its mouth had closed already opens again too: the cell that is left might lead nowhere by itself.
			Held[Group] = true;
			for (const int32 Cell : Plan.Groups[Group].Mouth) { Water->Lay(Cell, Goal(Cell), true); }
		}
		Water->Lay(Index, Goal(Index), true);
		Stir(Index);
	}
	NextSound -= DeltaTime;
	if (Next > First && NextSound <= 0.f)
	{
		const AGloamWizard* Hero = GetHero();
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const int32 Index = Plan.Order[Next - 1];
		const FVector Place = Info.CellToWorld(FIntPoint(Index % Info.Width, Index / Info.Width));
		UGloamFx* Fx = Hero && FVector::DistSquared2D(Hero->GetActorLocation(), Place) < FMath::Square(GloamMachinesLocal::Audible) ? GetFx() : nullptr;
		if (Fx)
		{
			NextSound = GloamMachinesLocal::SoundEvery;
			EGloamCue Which = GloamWaters::HeightOf(Goal(Index)) > 0.f ? EGloamCue::WaterRise : EGloamCue::WaterDrain;
			if (Plan.Kind == EGloamMachineKind::Fan) { Which = EGloamCue::WindGust; }
			if (Plan.Kind == EGloamMachineKind::Furnace && !Plan.bHot) { Which = EGloamCue::IceCrack; }
			Fx->Cue(Which, Place);
		}
	}
	if (!IsRunning()) { Finish(); }
}

void AGloamGreatMachine::Finish()
{
	Next = MAX_int32;
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	Tell(GloamMachinesLocal::DoneOf(Plan.Kind, bOn));
}

// However he got there, a hero who stands behind a shut way gets it opened.
void AGloamGreatMachine::TickHeld(float DeltaTime)
{
	const FGloamGreatMachinePlan& Plan = GloamGreatMachines::Now();
	AGloamWaters* Water = AGloamWaters::Find(this);
	if (!Water) { return; }
	for (int32 Group = 0; Group < Plan.Groups.Num() && Group < Held.Num(); ++Group)
	{
		const FGloamMachineGroup& One = Plan.Groups[Group];
		const bool bShut = One.Mouth.ContainsByPredicate([Water](int32 Index) { return GloamWaters::IsShut(Water->LieOf(Index)); });
		if (!Held[Group] && bShut && IsHeroIn(One, false)) { Held[Group] = true; }
		else if (Held[Group] && !IsHeroIn(One, true)) { Held[Group] = false; }
		else { continue; }
		for (const int32 Index : One.Mouth) { Water->Lay(Index, Goal(Index), true); }
	}
}

void AGloamGreatMachine::Stir(int32 Index)
{
	using namespace GloamMachinesLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector Place = Info.CellToWorld(FIntPoint(Index % Info.Width, Index / Info.Width));
	const bool bWet = GloamWaters::IsWet(Goal(Index));
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss()) { continue; }
		const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Place);
		const bool bNear = Far < FMath::Square(StirReach);
		if (bNear && bWet && IsOfFire(Foe->GetKind()))
		{
			Foe->Weaken(DimShare, DimSeconds);
			if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Steam, Foe->GetActorLocation(), FVector::UpVector, 6, 160.f, 0.5f, 1.1f); }
		}
		if (!Foe->IsAwake() && (bNear || (bWet && GloamWaters::Swims(Foe->GetKind()) && Far < FMath::Square(SwimmersHear)))) { Foe->Rouse(false); }
	}
}

FString AGloamGreatMachine::Check() const
{
	if (!Mode) { return TEXT("no floor"); }
	const AGloamWaters* Water = AGloamWaters::Find(this);
	FGloamLayout Layout = FGloamExtrasHand::Layout(*Mode);
	for (int32 Index = 0; Water && Index < Layout.Cells.Num(); ++Index) { if (Water->IsClosed(Index)) { Layout.Cells[Index] = EGloamCell::Blocked; } }
	const TArray<int32> Steps = GloamLevels::Distances(Layout, Layout.Start);
	const auto IsLost = [&](const FIntPoint& Cell) { return !Layout.InGrid(Cell) || Steps[Cell.Y * Layout.Width + Cell.X] == INDEX_NONE; };
	if (IsLost(Layout.Exit)) { return TEXT("the first hatch cannot be reached"); }
	for (const FIntPoint& Hatch : Layout.Ways.Hatches) { if (IsLost(Hatch)) { return FString::Printf(TEXT("the hatch at %d %d cannot be reached"), Hatch.X, Hatch.Y); } }
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (Hero && IsLost(Mode->GetFloorInfo().WorldToCell(Hero->GetActorLocation()))) { return TEXT("the hero is shut in"); }
	return FString();
}

void AGloamGreatMachine::TickTry(float DeltaTime)
{
	const AGloamWaters* Water = AGloamWaters::Find(this);
	if (IsRunning() || (Water && !Water->IsStill())) { TryLeft = 0.5f; return; }
	TryLeft -= DeltaTime;
	if (TryLeft > 0.f) { return; }
	const FString Wrong = Check();
	if (!Wrong.IsEmpty()) { bTrySound = false; UE_LOG(LogGloam, Warning, TEXT("Machine, pull %d: %s"), Times, *Wrong); }
	if (--TriesLeft > 0) { Start(); }
	else { UE_LOG(LogGloam, Display, TEXT("Machine tried, %d pulls in all: %s"), Times, bTrySound ? TEXT("every hatch could be reached each time") : TEXT("NOT SOUND, see above")); }
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING

namespace GloamMachinesLocal
{
	void Beside(UWorld* World, const FVector& What)
	{
		AGloamGameMode* Mode = AGloamGameMode::Get(World);
		AGloamWizard* Hero = AGloamWizard::Find(World);
		if (!Mode || !Hero || !Mode->IsFloorReady()) { return; }
		FVector Place = What;
		for (int32 Turn = 0; Turn < 16; ++Turn)
		{
			// Two rings, the nearer first.
			const FVector Try = What + FRotator(0.0, 180.0 + Turn * 45.0, 0.0).Vector() * (Turn < 8 ? 190.0 : 330.0);
			if (FGloamExtrasHand::Flow(*Mode).IsFree(Try, 45.f)) { Place = Try; break; }
		}
		if (Place.Equals(What) && !FGloamExtrasHand::Flow(*Mode).FindFreeNear(What, 45.f, Place)) { return; }
		const FVector Look = (What - Place).GetSafeNormal2D();
		Place.Z = Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 4.0;
		Hero->TeleportTo(Place, Look.IsNearlyZero() ? Hero->GetActorRotation() : FRotator(0.0, Look.Rotation().Yaw, 0.0), false, true);
	}

	void NextCommand(const TArray<FString>& Args, UWorld* World)
	{
		const FString Name = Args.Num() > 0 ? Args[0] : FString();
		ForcedKind = Name.Equals(TEXT("Sluice"), ESearchCase::IgnoreCase) ? EGloamMachineKind::Sluice : Name.Equals(TEXT("Furnace"), ESearchCase::IgnoreCase) ? EGloamMachineKind::Furnace
			: Name.Equals(TEXT("Fan"), ESearchCase::IgnoreCase) ? EGloamMachineKind::Fan : Name.Equals(TEXT("None"), ESearchCase::IgnoreCase) ? EGloamMachineKind::None : EGloamMachineKind::Count;
		UE_LOG(LogGloam, Display, TEXT("The next floors: %s"), ForcedKind == EGloamMachineKind::Count ? TEXT("as the dice say") : *Name);
	}

	void UseCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamGreatMachine* Machine = AGloamGreatMachine::Find(World);
		if (!Machine) { UE_LOG(LogGloam, Display, TEXT("No machine on this floor")); return; }
		if (!Machine->Pull()) { UE_LOG(LogGloam, Display, TEXT("The machine still rests")); }
	}

	void TryCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (AGloamGreatMachine* Machine = AGloamGreatMachine::Find(World)) { Machine->Try(FMath::Clamp(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 10, 1, 100) + 1); }
	}

	// machine, chest, small, or change: a cell that turns next to the machine.
	void GoCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGreatMachine* Machine = AGloamGreatMachine::Find(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Machine || !Mode) { UE_LOG(LogGloam, Display, TEXT("No machine on this floor")); return; }
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const FString Name = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("machine"));
		if (Name == TEXT("machine")) { Beside(World, Machine->GetHandle()); return; }
		FIntPoint Cell(-1, -1);
		if (Name == TEXT("change") && Plan.Order.Num() > 0) { const int32 Index = Plan.Order[Plan.Order.Num() / 3]; Cell = FIntPoint(Index % Info.Width, Index / Info.Width); }
		if (Name == TEXT("small")) { Cell = Plan.Small; }
		if (Name == TEXT("chest"))
		{
			// In front of what shuts it, not in there: that would open it.
			Cell = Plan.Chest;
			const FGloamMachineGroup* Group = Plan.Groups.FindByPredicate([](const FGloamMachineGroup& One) { return !One.bAfter; });
			const int32 Out = Group && Group->Mouth.Num() > 0 ? Plan.Lies.Out[Group->Mouth[0]] : INDEX_NONE;
			if (!Machine->IsAfter() && Out != INDEX_NONE) { Cell = FIntPoint(Out % Info.Width, Out / Info.Width); }
		}
		if (Cell.X < 0) { UE_LOG(LogGloam, Display, TEXT("Not on this floor: %s"), *Name); return; }
		Beside(World, Info.CellToWorld(Cell));
	}

	void ReportCommand(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamGreatMachine* Machine = AGloamGreatMachine::Find(World);
		if (!Machine) { UE_LOG(LogGloam, Display, TEXT("No machine on this floor")); return; }
		const FString Wrong = Machine->Check();
		UE_LOG(LogGloam, Display, TEXT("Machine %d in room %d (%s), %s, pulled %d times%s: %d rooms and %d cells change, %d dead ends, chest %s, small chest %s; %s"), static_cast<int32>(Plan.Kind), Plan.Room,
			Plan.bPiece ? TEXT("a piece") : TEXT("a body of our own"), Machine->IsAfter() ? TEXT("after") : TEXT("before"), Machine->GetTimes(), Machine->IsRunning() ? TEXT(", running") : TEXT(""),
			Plan.Changed.Num(), Plan.Order.Num(), Plan.Groups.Num(), Plan.Chest.X >= 0 ? TEXT("yes") : TEXT("NO"), Plan.Small.X >= 0 ? TEXT("yes") : TEXT("no"), Wrong.IsEmpty() ? TEXT("all hatches can be reached") : *Wrong);
	}

	FAutoConsoleCommandWithWorldAndArgs NextCall(TEXT("Gloam.Machines.Next"), TEXT("Sluice, Furnace, Fan or None for the next floors; without a word the dice again"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&NextCommand));
	FAutoConsoleCommandWithWorldAndArgs UseCall(TEXT("Gloam.Machines.Use"), TEXT("Turns the floor over, as its handle does"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&UseCommand));
	FAutoConsoleCommandWithWorldAndArgs TryCall(TEXT("Gloam.Machines.Try"), TEXT("Pulls so many times without a rest and says whether every hatch could be reached: Gloam.Machines.Try 10"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&TryCommand));
	FAutoConsoleCommandWithWorldAndArgs GoCall(TEXT("Gloam.Machines.Go"), TEXT("To the machine, to its chest, to the small chest or to a place that changes: Gloam.Machines.Go machine|chest|small|change"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&GoCommand));
	FAutoConsoleCommandWithWorldAndArgs ReportCall(TEXT("Gloam.Machines.Report"), TEXT("What the machine of this floor changes, and whether the ways are sound now"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ReportCommand));
}

#endif

#undef LOCTEXT_NAMESPACE
