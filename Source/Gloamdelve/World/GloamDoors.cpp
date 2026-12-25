#include "GloamDoors.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamSideDelves.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeHand.h"
#include "Foes/GloamWild.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamArrival.h"
#include "World/GloamDebris.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamDoors"

namespace GloamDoorsLocal
{
	constexpr float WallOut = 20.f;                     // from the edge of the cell to the middle of the wall, as in GloamFloorBuilder
	constexpr float LeafWidth = 200.f;                  // of the mesh
	constexpr float LeafHeight = 270.f;
	constexpr float GateHeight = 280.f;
	constexpr float BlockHeight = 300.f;
	constexpr float BlockThick = 36.f;
	constexpr float Touch = 95.f;                       // from here on somebody who walks at it opens it
	constexpr float FastTouch = 270.f;                  // the same for a dodge, which goes 35 cm in a frame
	constexpr float SwingSeconds = 0.28f;
	constexpr float SinkSeconds = 1.1f;                 // of a lock or a bolted gate
	constexpr float SmallHeld = 4.f;                    // seconds a shut door holds them
	constexpr float LargeHeld = 1.5f;
	constexpr float BurstReach = 200.f;
	constexpr float BurstStagger = 1.2f;
	constexpr float SmallCost = 1.5f;                   // share of the budget: hounds and siltlings, not bailiffs
	constexpr float BarSeconds = 1.2f;
	constexpr double Awake = 2600.0;                    // cm: doors further away than this do not tick
	constexpr float BellReach = 1500.f;
}

AGloamDoors* AGloamDoors::Find(const UObject* WorldContext) { return GloamFindOne<AGloamDoors>(WorldContext); }

bool AGloamDoors::IsSmall(const AGloamFoe& Foe)
{
	return !Foe.IsBoss() && !Foe.IsElite() && GloamRules::Foe(Foe.GetKind()).PackCost <= GloamDoorsLocal::SmallCost;
}

void AGloamDoors::Arrive(AGloamGameMode& InMode, FGloamExtras&& InPlan, int32 InWish)
{
	if (AGloamDoors* Old = Find(&InMode)) { Old->Destroy(); }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamDoors* Me = InMode.GetWorld()->SpawnActor<AGloamDoors>(AGloamDoors::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Plan = MoveTemp(InPlan);
	Me->Wish = InWish;
}

// ---------------------------------------------------------------- Building

void AGloamDoors::Dress()
{
	if (!Mode || bDressed) { return; }
	bDressed = true;
	for (int32 Index = 0; Index < Plan.Doors.Num(); ++Index) { Build(Index); }
	if (Plan.Wing.IsValid()) { PlaceKey(FGloamExtrasHand::IsReopening(*Mode)); }
}

void AGloamDoors::Build(int32 Index)
{
	using namespace GloamDoorsLocal;
	const FGloamDoorPlan& From = Plan.Doors[Index];
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	FDoor& Door = Doors.AddDefaulted_GetRef();
	Door.Use = From.Use;
	FVector Middle = FVector::ZeroVector;
	for (const FIntPoint& Cell : From.At.Inside) { Middle += Info.CellToWorld(Cell); }
	Middle /= FMath::Max(1, From.At.Inside.Num());
	const FIntPoint Way = From.At.Way();
	Door.Way = FVector(Way.X, Way.Y, 0.0);
	Door.At = Middle + Door.Way * (GloamConst::CellSize * 0.5 + WallOut);
	Door.Half = From.At.Width() * GloamConst::CellSize * 0.5f;
	const FVector Across(-Door.Way.Y, Door.Way.X, 0.0);
	const float Yaw = static_cast<float>(Door.Way.Rotation().Yaw);

	if (Door.Use == EGloamDoorUse::Plain)
	{
		// Two leaves, hung at the sides of the opening. In a wide one each is of several boards side by side, never one that is stretched.
		const int32 Boards = FMath::Max(1, From.At.Width());
		for (const float Side : { -1.f, 1.f })
		{
			FLeaf& Leaf = Door.Leaves.AddDefaulted_GetRef();
			Leaf.Rest = Door.At + Across * (Side * Door.Half);
			Leaf.Yaw = Yaw;
			Leaf.Swing = Side * 100.f;
			Leaf.Seat = MakeSeat(nullptr, Leaf.Rest, Yaw);
			for (int32 Board = 0; Board < Boards; ++Board) { MakeBody(MakeSeat(Leaf.Seat, FVector(0.0, -Side * LeafWidth * (Board + 0.5), 0.0), 0.f), TEXT("SM_Side_DoorLeaf")); }
		}
	}
	else
	{
		for (int32 Step = 0; Step < From.At.Width(); ++Step)
		{
			FLeaf& Leaf = Door.Leaves.AddDefaulted_GetRef();
			Leaf.Rest = Door.At + Across * ((Step + 0.5) * GloamConst::CellSize - Door.Half);
			Leaf.Yaw = Yaw;
			Leaf.Seat = MakeSeat(nullptr, Leaf.Rest, Yaw);
			UStaticMeshComponent* Body = MakeBody(Leaf.Seat, TEXT("SM_Side_Gate"));
			if (Door.Use == EGloamDoorUse::Lock) { Tint(Body, FLinearColor(0.85f, 0.55f, 0.2f), 0.f); }       // brass: this one has a key
		}
		for (int32 Step = 0; Step < From.At.Inside.Num(); ++Step) { FGloamExtrasHand::Gate(*Mode, From.At.Inside[Step], From.At.Outside[Step], true); }
	}
	Door.Block = MakeBlock(Door.At + FVector(0.0, 0.0, BlockHeight * 0.5), FVector(BlockThick, Door.Half * 2.0, BlockHeight), Yaw, Door.Use != EGloamDoorUse::Plain);

	if (Door.Use == EGloamDoorUse::Plain)
	{
		Door.Handle = MakeHandle(Door.At, LOCTEXT("Shut", "Shut the door"), 150.f);
		if (Door.Handle.IsValid())
		{
			Door.Handle->SetReady(false);
			Door.Handle->OnUsed.BindUObject(this, &AGloamDoors::OnShut, Index);
		}
	}
	else if (Door.Use == EGloamDoorUse::OneWay)
	{
		const double Side = From.bOpensFromInside ? -1.0 : 1.0;
		Door.Handle = MakeHandle(Door.At + Door.Way * (Side * 90.0), LOCTEXT("Bolt", "Draw the bolt"), 200.f);
		if (Door.Handle.IsValid())
		{
			Door.Handle->SetLight(FLinearColor(1.f, 0.72f, 0.36f), 10.f, 420.f);
			Door.Handle->OnUsed.BindUObject(this, &AGloamDoors::OnBolt, Index);
		}
	}
}

void AGloamDoors::PlaceKey(bool bAgain)
{
	const FVector At = Mode->GetFloorInfo().CellToWorld(Plan.Wing.KeyCell);
	EGloamWingKey Key = Plan.Wing.Key;
	if (Key == EGloamWingKey::CarriedByElite)
	{
		// On a floor that was left and opened again nobody can say which of them had it: it lies where he stood.
		if (!bAgain) { bWantsBearer = true; return; }
		Key = EGloamWingKey::Carried;
	}
	if (Key == EGloamWingKey::Lever)
	{
		AGloamUsable* Lever = FGloamExtrasHand::Place(*Mode, EGloamUsable::Lever, At);
		KeyThing = Lever;
		if (!Lever) { bHasKey = true; return; }             // the wing must never stay shut for good
		Lever->SetVerb(LOCTEXT("Lever", "Pull the lever"));
		Lever->SetLight(FLinearColor(1.f, 0.72f, 0.36f), 20.f, 600.f);
		Lever->OnUsed.BindUObject(this, &AGloamDoors::OnFarKey);
		return;
	}
	if (Key == EGloamWingKey::Bell)
	{
		MakeBody(MakeSeat(nullptr, At, GloamConst::CameraYaw + 180.f), TEXT("SM_ChoirBell"));
		MakeBlock(At + FVector(0.0, 0.0, 130.0), FVector(120.0, 120.0, 260.0), 0.f, true);
		AGloamUsable* Bell = MakeHandle(At, LOCTEXT("Bell", "Ring the bell: a lock opens, and everybody hears it"), 240.f);
		KeyThing = Bell;
		if (!Bell) { bHasKey = true; return; }
		Bell->SetLight(FLinearColor(1.f, 0.72f, 0.36f), 24.f, 700.f);
		Bell->OnUsed.BindUObject(this, &AGloamDoors::OnFarKey);
		return;
	}
	MakeBody(MakeSeat(nullptr, At, 0.f, FVector(0.5, 0.5, 0.35)), TEXT("SM_Pillar"));
	MakeBlock(At + FVector(0.0, 0.0, 60.0), FVector(60.0, 60.0, 120.0), 0.f, true);
	KeySeat = MakeSeat(nullptr, At + FVector(0.0, 0.0, 170.0), 0.f);
	MakeBody(KeySeat, TEXT("SM_HeldWindingKey"));
	AGloamUsable* Lies = MakeHandle(At, LOCTEXT("Key", "Take the key"), 220.f);
	KeyThing = Lies;
	if (!Lies) { bHasKey = true; return; }
	Lies->SetLight(FLinearColor(1.f, 0.72f, 0.36f), 24.f, 600.f);
	Lies->OnUsed.BindUObject(this, &AGloamDoors::OnKey);
}

// ---------------------------------------------------------------- Playing

void AGloamDoors::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady() || !bDressed || FGloamExtrasHand::IsReopening(*Mode)) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (bWantsBearer)
	{
		bWantsBearer = false;
		AGloamFoe* Foe = FGloamExtrasHand::Elite(*Mode, Info.CellToWorld(Plan.Wing.KeyCell), false);
		Bearer = Foe;
		if (Foe) { Foe->OnFallen.AddUObject(this, &AGloamDoors::KeyBearerFell); }
		else { PlaceKey(true); }
	}
	if (KeySeat) { KeySeat->AddLocalRotation(FRotator(0.f, 50.f * DeltaTime, 0.f)); }
	// Which chest is still shut is known only while it stands: the Old Floor asks for it many floors later.
	ChestClock -= DeltaTime;
	if (ChestClock <= 0.f)
	{
		ChestClock = 2.f;
		if (UGloamSideDelves* Sides = UGloamSideDelves::Get(this)) { Sides->NoteChest(FGloamExtrasHand::LeftChest(*Mode)); }
	}

	AGloamWizard* Wizard = GetHero();
	if (!Wizard) { return; }
	const FVector Here = Wizard->GetActorLocation();
	const bool bDodges = FGloamExtrasHand::Dodges(*Wizard);
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const FDoor& Door = Doors[Index];
		const bool bMoves = Door.Share > 0.f && Door.Share < 1.f;
		if (bMoves || FVector::DistSquared2D(Door.At, Here) < FMath::Square(GloamDoorsLocal::Awake)) { TickDoor(Index, DeltaTime, Wizard, bDodges); }
	}
}

void AGloamDoors::TickDoor(int32 Index, float DeltaTime, AGloamWizard* Wizard, bool bDodges)
{
	using namespace GloamDoorsLocal;
	FDoor& Door = Doors[Index];
	const FVector Here = Wizard->GetActorLocation();
	Door.Struck = FMath::Max(0.f, Door.Struck - DeltaTime);
	Door.Barred = FMath::Max(0.f, Door.Barred - DeltaTime);

	if (Door.State == EState::Shut)
	{
		const double Far = Along(Door, Here);
		const bool bBefore = Aside(Door, Here) < Door.Half;
		const FVector Speed = Wizard->GetVelocity();
		const bool bAtIt = bBefore && FMath::Abs(Far) < (bDodges ? FastTouch : Touch) && (Speed | Door.Way) * Far < -40.0 * FMath::Abs(Far);
		if (Door.Use == EGloamDoorUse::Plain)
		{
			if (bAtIt && Door.Barred <= 0.f)
			{
				SetState(Index, EState::Open, false, Far < 0.0 ? 1.f : -1.f);
				if (bDodges) { Burst(Door, Here); }
				return;
			}
			// An animal that goes about its own life noses it open: it does not lean, and the door stays whole. Looked at four times a second.
			if ((Door.Nosed -= DeltaTime) <= 0.f)
			{
				Door.Nosed = 0.25f;
				for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
				{
					const AGloamFoe* Foe = Entry.Get();
					if (!Foe || !Foe->IsUp() || !UGloamWild::IsLiving(*Foe)) { continue; }
					const FVector At = Foe->GetActorLocation();
					const double Near = Along(Door, At);
					if (FMath::Abs(Near) > Foe->GetSimpleCollisionRadius() + 75.0 || Aside(Door, At) > Door.Half || (Foe->GetActorForwardVector() | Door.Way) * Near > 0.0) { continue; }        // it only stands there, or goes away
					SetState(Index, EState::Open, false, Near < 0.0 ? 1.f : -1.f);
					return;
				}
			}
			// Whoever is awake and stands against it leans on it. The strongest counts, not their number.
			float Rate = 0.f;
			if (Mode->GetDanger() > 0.f)
			{
				for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
				{
					const AGloamFoe* Foe = Entry.Get();
					if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware()) { continue; }
					const FVector At = Foe->GetActorLocation();
					const double Near = Along(Door, At);
					if (FMath::Abs(Near) > Foe->GetSimpleCollisionRadius() + 75.0 || Aside(Door, At) > Door.Half || Near * Far > 0.0) { continue; }      // it wants to the hero's side
					Rate = FMath::Max(Rate, 1.f / (IsSmall(*Foe) ? SmallHeld : LargeHeld));
				}
			}
			const float Before = Door.Press;
			Door.Press = FMath::Clamp(Door.Press + (Rate > 0.f ? Rate : -0.5f) * DeltaTime, 0.f, 1.f);
			if (Rate > 0.f && FMath::FloorToInt32(Before * 4.f) != FMath::FloorToInt32(Door.Press * 4.f))
			{
				if (UGloamFx* Fx = GetFx())
				{
					Fx->Cue(EGloamCue::SmashWood, Door.At, 0.6f);
					Fx->Motes(EGloamMote::Dust, Door.At + FVector(0.0, 0.0, 180.0), FVector::UpVector, 8, 120.f, 0.8f);
				}
			}
			if (Door.Press >= 1.f) { SetState(Index, EState::Broken, false, Far < 0.0 ? -1.f : 1.f); return; }
		}
		else if (bAtIt || (bBefore && FMath::Abs(Far) < Touch + 40.f && !Door.bSaid))
		{
			if (Door.Use == EGloamDoorUse::Lock)
			{
				// From within it needs no key: a kite, a hole or a hatch may have set him down behind it, and nobody may be shut in.
				if (bHasKey || Far < 0.0) { OpenLock(); return; }
				if (!Door.bSaid)
				{
					Tell(Plan.Wing.Key == EGloamWingKey::CarriedByElite ? LOCTEXT("LockedElite", "Locked. Somebody on this floor carries the key: see the map")
						: Plan.Wing.Key == EGloamWingKey::Carried ? LOCTEXT("LockedKey", "Locked. The key lies on this floor: see the map")
						: Plan.Wing.Key == EGloamWingKey::Bell ? LOCTEXT("LockedBell", "Locked. A bell on this floor opens it: see the map") : LOCTEXT("LockedLever", "Locked. A lever on this floor opens it: see the map"));
				}
				if (UGloamFx* Fx = Door.bSaid ? nullptr : GetFx()) { Fx->Cue(EGloamCue::DoorLocked, Door.At); }
				bTried = true;
			}
			else if (!Door.bSaid && Door.Handle.IsValid() && Along(Door, Door.Handle->GetActorLocation()) * Far < 0.0)
			{
				Tell(LOCTEXT("Bolted", "Bolted from the other side"));
				if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::DoorLocked, Door.At, 0.9f); }
			}
			Door.bSaid = true;
		}
		// The bolt is out of reach through the gate.
		if (Door.Use == EGloamDoorUse::OneWay && Door.Handle.IsValid()) { Door.Handle->SetReady(Along(Door, Door.Handle->GetActorLocation()) * Far > 0.0); }
	}
	else if (Door.Use == EGloamDoorUse::Plain && Door.State == EState::Open && Door.Handle.IsValid())
	{
		// Offered only while somebody is after him, or it would be in the way of everything else.
		bool bFree = Mode->GetDanger() > 0.f && Door.Share >= 1.f && FMath::Abs(Along(Door, Here)) > 60.0;
		for (int32 Entry = 0; bFree && Entry < Mode->GetFoes().Num(); ++Entry)
		{
			const AGloamFoe* Foe = Mode->GetFoes()[Entry].Get();
			bFree = !Foe || !Foe->IsUp() || FMath::Abs(Along(Door, Foe->GetActorLocation())) > Foe->GetSimpleCollisionRadius() + 25.0 || Aside(Door, Foe->GetActorLocation()) > Door.Half + 20.f;
		}
		Door.Handle->SetReady(bFree);
	}

	const float Goal = Door.State == EState::Shut ? 0.f : 1.f;
	const float Was = Door.Share;
	Door.Share = FMath::FInterpConstantTo(Door.Share, Goal, DeltaTime, 1.f / (Door.Use == EGloamDoorUse::Plain ? SwingSeconds : SinkSeconds));
	if (Door.State == EState::Broken) { return; }
	const float Ease = FMath::InterpEaseInOut(0.f, 1.f, Door.Share, 2.f);
	for (const FLeaf& Leaf : Door.Leaves)
	{
		const float High = Door.Use == EGloamDoorUse::Plain ? LeafHeight : GateHeight;
		// Swung open they stand along the way; shut they are across it. Either way the hero must be seen behind them.
		const FVector Middle = Door.Use == EGloamDoorUse::Plain ? Leaf.Rest * 0.5 + Door.At * 0.5 : Leaf.Rest;
		const float Sink = SinkFor(Middle, Here, High, Door.Use == EGloamDoorUse::Plain ? Door.Half * 0.5f : GloamConst::CellSize * 0.5f);
		const double Goes = Door.Use == EGloamDoorUse::Plain ? Sink : FMath::Max(Sink, Ease * (GateHeight + 12.f));
		const FVector Now = Leaf.Seat->GetRelativeLocation();
		const double Down = FMath::FInterpTo(static_cast<float>(-Now.Z), static_cast<float>(Goes), DeltaTime, 9.f);
		const double Yaw = Leaf.Yaw + (Door.Use == EGloamDoorUse::Plain ? Leaf.Swing * Door.Side * Ease : 0.f);
		if (Was != Door.Share || FMath::Abs(Down + Now.Z) > 0.2) { Leaf.Seat->SetRelativeLocationAndRotation(FVector(Leaf.Rest.X, Leaf.Rest.Y, -Down), FRotator(0.0, Yaw, 0.0)); }
	}
}

void AGloamDoors::SetState(int32 Index, EState State, bool bQuiet, float Side)
{
	using namespace GloamDoorsLocal;
	FDoor& Door = Doors[Index];
	if (Door.State == State) { return; }
	const GloamArrival::FStep Timed("a door gives way");
	Door.State = State;
	Door.Press = Door.Harm = 0.f;
	Door.Side = Side;
	SetBlock(Door.Block, State == EState::Shut);
	if (Door.Handle.IsValid()) { Door.Handle->SetReady(false); }
	if (bQuiet) { Door.Share = State == EState::Shut ? 0.f : 0.99f; }        // the next tick puts the leaves where they belong
	if (State == EState::Broken)
	{
		for (const FLeaf& Leaf : Door.Leaves)
		{
			TArray<USceneComponent*> Under;
			Leaf.Seat->GetChildrenComponents(true, Under);
			for (USceneComponent* Part : Under)
			{
				UStaticMeshComponent* Body = Cast<UStaticMeshComponent>(Part);
				if (Body && !bQuiet) { GloamDebris::ShatterPart(Body, Door.Way * Side, 1.2f); }
			}
			Leaf.Seat->SetVisibility(false, true);
		}
	}
	if (Door.Use != EGloamDoorUse::Plain && State != EState::Shut)
	{
		const FGloamDoorway& At = Plan.Doors[Index].At;
		for (int32 Step = 0; Step < At.Inside.Num(); ++Step) { FGloamExtrasHand::Gate(*Mode, At.Inside[Step], At.Outside[Step], false); }
		FGloamExtrasHand::Flowed(*Mode);
	}
	UGloamFx* Fx = bQuiet ? nullptr : GetFx();
	if (!Fx) { return; }
	const FVector High = Door.At + FVector(0.0, 0.0, 120.0);
	if (State == EState::Broken)
	{
		Fx->Cue(EGloamCue::SmashWood, High, 0.8f);
		Fx->Motes(EGloamMote::Splinter, High, Door.Way * Side, 40, 420.f, 0.6f, 1.4f);
		Fx->Motes(EGloamMote::Dust, High, Door.Way * Side, 24, 220.f, 0.8f, 1.6f);
	}
	else
	{
		if (Door.Use == EGloamDoorUse::Plain) { Fx->Cue(State == EState::Shut ? EGloamCue::DoorShut : EGloamCue::DoorOpen, High); }
		else { Fx->Cue(EGloamCue::DoorGrind, High, 0.9f); }
		if (Door.Use != EGloamDoorUse::Plain) { Fx->Motes(EGloamMote::Dust, Door.At, FVector::UpVector, 40, 200.f, 0.9f, 2.f); }
	}
}

void AGloamDoors::Burst(FDoor& Door, const FVector& From)
{
	using namespace GloamDoorsLocal;
	const double Side = Along(Door, From);
	int32 Thrown = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Along(Door, Foe->GetActorLocation()) * Side > 0.0) { continue; }
		if (FVector::Dist2D(Door.At, Foe->GetActorLocation()) > BurstReach + Door.Half * 0.5f || !IsSmall(*Foe)) { continue; }
		Foe->Rouse(true);
		FGloamFoeHand::Stagger(*Foe, BurstStagger);
		++Thrown;
	}
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SmashWood, Door.At, 1.f);
		Fx->Motes(EGloamMote::Dust, Door.At + FVector(0.0, 0.0, 60.0), Door.Way * (Side < 0.0 ? 1.0 : -1.0), 26, 380.f, 0.6f, 1.4f);
		if (Thrown > 0) { Fx->Ring(Door.At, BurstReach, 0.3f, EGloamElement::Force); }
	}
	if (Thrown > 0) { if (AGloamWizard* Wizard = GetHero()) { Wizard->Shake(0.3f); } }
}

void AGloamDoors::ShutPlain(bool bShut)
{
	if (!Mode) { return; }
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		if (Doors[Index].Use != EGloamDoorUse::Plain || Doors[Index].State != EState::Shut) { continue; }
		const FGloamDoorway& At = Plan.Doors[Index].At;
		for (int32 Step = 0; Step < At.Inside.Num(); ++Step) { FGloamExtrasHand::Gate(*Mode, At.Inside[Step], At.Outside[Step], bShut); }
	}
}

int32 AGloamDoors::Struck(const FVector& From, const FVector& To, float Reach)
{
	int32 Count = 0;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		FDoor& Door = Doors[Index];
		if (Door.Use != EGloamDoorUse::Plain || Door.State != EState::Shut || Door.Struck > 0.f) { continue; }
		const FVector Across(-Door.Way.Y, Door.Way.X, 0.0);
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(FVector(From.X, From.Y, 0.0), FVector(To.X, To.Y, 0.0), Door.At - Across * Door.Half, Door.At + Across * Door.Half, A, B);
		if (FVector::DistSquared2D(A, B) > FMath::Square(FMath::Max(Reach, 10.f) + 25.f)) { continue; }
		// A heavy blow reaches far and is enough; of light ones it takes three.
		Door.Struck = 0.18f;
		Door.Harm += Reach >= 140.f ? 1.f : 0.34f;
		if (Door.Harm < 0.999f)
		{
			if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Splinter, B + FVector(0.0, 0.0, 110.0), Door.Way * (Along(Door, From) > 0.0 ? 1.0 : -1.0), 9, 220.f, 0.7f); }
			continue;
		}
		SetState(Index, EState::Broken, false, Along(Door, From) < 0.0 ? 1.f : -1.f);
		++Count;
	}
	return Count;
}

bool AGloamDoors::ShutBetween(const FVector& A, const FVector& B) const
{
	for (const FDoor& Door : Doors)
	{
		if (Door.State != EState::Shut) { continue; }
		const double Before = Along(Door, A);
		const double Behind = Along(Door, B);
		if (Before * Behind >= 0.0) { continue; }
		if (Aside(Door, FMath::Lerp(A, B, Before / (Before - Behind))) < Door.Half) { return true; }
	}
	return false;
}

bool AGloamDoors::IsLockedBetween(const FVector& A, const FVector& B) const
{
	return Doors.ContainsByPredicate([&A, &B](const FDoor& Door)
	{
		if (Door.State != EState::Shut || Door.Use == EGloamDoorUse::Plain) { return false; }
		const double Before = Along(Door, A);
		const double Behind = Along(Door, B);
		return Before * Behind < 0.0 && Aside(Door, FMath::Lerp(A, B, Before / (Before - Behind))) < Door.Half;
	});
}

// ---------------------------------------------------------------- Keys and hands

void AGloamDoors::KeyBearerFell(AGloamCreature* Who, AActor* Causer)
{
	if (bHasKey || !Who) { return; }
	GiveKey();
}

int32 AGloamDoors::Mark() const
{
	int32 Sum = bHasKey ? 1 : 0;
	for (const FDoor& Door : Doors) { if (Door.Use != EGloamDoorUse::Plain && Door.State != EState::Shut) { Sum += 2; } }
	return Sum;
}

void AGloamDoors::GiveKey()
{
	if (bHasKey) { return; }
	bHasKey = true;
	Tell(LOCTEXT("Got", "The key to the locked wing"));
	if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::PickupStoried); }
}

void AGloamDoors::OnKey(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	Thing->SetReady(false);
	Thing->SetLight(FLinearColor::White, 0.f);
	if (KeySeat) { KeySeat->SetVisibility(false, true); }
	GiveKey();
}

void AGloamDoors::OnFarKey(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	using namespace GloamDoorsLocal;
	Thing->SetReady(false);
	Thing->OpenLid();
	Thing->SetLight(FLinearColor(1.f, 0.72f, 0.36f), 4.f);
	bHasKey = true;
	const FVector At = Thing->GetActorLocation();
	UGloamFx* Fx = GetFx();
	if (Plan.Wing.Key == EGloamWingKey::Bell)
	{
		if (Fx)
		{
			Fx->Cue(EGloamCue::DeepToll, At);
			Fx->Ring(At, BellReach, 1.2f, EGloamElement::Force);
		}
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && FVector::Dist2D(Foe->GetActorLocation(), At) < BellReach) { Foe->Rouse(false); }
		}
	}
	else if (Fx) { Fx->Cue(EGloamCue::Lever, At); }
	OpenLock();
}

void AGloamDoors::OpenLock()
{
	const int32 Index = Doors.IndexOfByPredicate([](const FDoor& Door) { return Door.Use == EGloamDoorUse::Lock; });
	if (Index == INDEX_NONE || Doors[Index].State != EState::Shut) { return; }
	SetState(Index, EState::Open, false);
	Tell(LOCTEXT("WingOpen", "The locked wing is open"));
	if (AGloamWizard* Wizard = GetHero()) { Wizard->Shake(0.25f); }
}

void AGloamDoors::OnBolt(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!Doors.IsValidIndex(Index) || Doors[Index].State != EState::Shut) { return; }
	SetState(Index, EState::Open, false);
	Thing->SetLight(FLinearColor::White, 0.f);
	Tell(LOCTEXT("ShortCut", "A short cut is open"));
}

void AGloamDoors::OnShut(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!Doors.IsValidIndex(Index) || Doors[Index].State != EState::Open) { return; }
	const float Side = Doors[Index].Side;
	SetState(Index, EState::Shut, false, Side);
	Doors[Index].Barred = GloamDoorsLocal::BarSeconds;
}

void AGloamDoors::AddMarks(TArray<FVector>& Out) const
{
	if (!Mode || !Plan.Wing.IsValid() || !bTried) { return; }
	const FDoor* Lock = Doors.FindByPredicate([](const FDoor& Door) { return Door.Use == EGloamDoorUse::Lock; });
	if (!Lock || Lock->State != EState::Shut) { return; }
	if (bHasKey) { Out.Add(Lock->At); }
	else { Out.Add(Bearer.IsValid() && Bearer->IsUp() ? Bearer->GetActorLocation() : Mode->GetFloorInfo().CellToWorld(Plan.Wing.KeyCell)); }
}

bool AGloamDoors::PlaceOf(EGloamDoorUse Use, double Before, FVector& Out) const
{
	const FDoor* Door = Doors.FindByPredicate([Use](const FDoor& One) { return One.Use == Use; });
	if (Door) { Out = Door->At + Door->Way * Before; }
	return Door != nullptr;
}

// ---------------------------------------------------------------- The kept floor

void AGloamDoors::Write(GloamFloorCodec::FWriter& Out) const
{
	Out.List("Extras");
	Out.Row();
	Out.Int("Wish", Wish);
	Out.Flag("Key", bHasKey);
	Out.Flag("Tried", bTried);
	Out.List("Doors");
	for (const FDoor& Door : Doors)
	{
		Out.Row();
		Out.Int("State", static_cast<int32>(Door.State));
		Out.Flag("Back", Door.Side < 0.f);
	}
}

void AGloamDoors::Read(const GloamFloorCodec::FReader& In)
{
	const GloamFloorCodec::FRow Row = In.Row("Extras", 0);
	bTried = Row.Flag("Tried");
	bHasKey = bHasKey || Row.Flag("Key");
	if (bHasKey && KeyThing.IsValid())
	{
		KeyThing->SetReady(false);
		KeyThing->SetLight(FLinearColor::White, 0.f);
		if (KeySeat) { KeySeat->SetVisibility(false, true); }
	}
	// Another number of doors than then means other doors: they all stay shut, and the key is not lost.
	if (static_cast<int32>(In.NumRows("Doors")) != Doors.Num()) { return; }
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const GloamFloorCodec::FRow One = In.Row("Doors", static_cast<uint32>(Index));
		const int32 State = One.Int32("State");
		if (State == 1 || (State == 2 && Doors[Index].Use == EGloamDoorUse::Plain)) { SetState(Index, State == 1 ? EState::Open : EState::Broken, true, One.Flag("Back") ? -1.f : 1.f); }
	}
}

#undef LOCTEXT_NAMESPACE
