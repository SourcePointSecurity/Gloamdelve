// The twelve rules of the side delves. Each kind has one function that runs every frame; what they share stands first.
// Every blow of the place itself is announced: 1.2 seconds for a press, 1.9 for a beam, a second for a pane.
#include "GloamSideDelves.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamDoors.h"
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
#include "Foes/GloamFoeHand.h"
#include "Rules/GloamHdProps.h"
#include "World/GloamSoundscape.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "GloamSideRules"

namespace GloamSideRulesLocal
{
	const FLinearColor Amber(1.f, 0.72f, 0.36f);
	const FLinearColor Fiery(1.f, 0.5f, 0.18f);
	const FLinearColor Cold(0.45f, 0.75f, 1.f);
	const FLinearColor Way(0.45f, 0.95f, 0.75f);
	constexpr float WallOut = 20.f;
	constexpr float GateHeight = 280.f;
	constexpr float AskSeconds = 6.f;

	constexpr float FireReach = 260.f;                  // Cold Cellar
	constexpr float FireSeconds = 25.f;
	constexpr float FireGain = 0.42f;                   // of the warmth, a second
	constexpr float ColdDrain = 0.03f;                  // of his health, a second

	constexpr float SignLead = 8.f;                     // Ferryman's Cut: from the sign to the fork
	constexpr float FirstFork = 15.f;
	constexpr float ArmSeconds = 30.f;
	constexpr float BeamWarn = 1.9f;
	constexpr float BeamHalf = 300.f;
	constexpr double DeckLong = 1800.0;                 // half of it
	constexpr double DeckWide = 800.0;

	constexpr float LampInHand = 480.f;                 // Lamp Cell: radius of the light
	constexpr float LampStands = 850.f;
	constexpr float LampHangs = 1250.f;

	constexpr float BreathGain = 0.45f;                 // Drowned Stair, a second under a bell
	constexpr float BreathDrain = 0.06f;
	constexpr float BellReach = 210.f;

	constexpr float NoiseHalf = 0.5f;                   // Quiet Ward

	constexpr float WaterDrain = 0.04f;                 // Sluice
	constexpr float PaneHolds = 1.1f;                   // Glass Nave
	constexpr float PaneGone = 10.f;
	constexpr float PaneHarm = 0.12f;

	constexpr float PressEvery = 7.f;                   // Stamping Hall
	constexpr float PressFoes = 0.45f;
	constexpr float PressHero = 0.18f;
	constexpr float LeverRest = 8.f;

	FText Seconds(float Left) { return FText::AsNumber(FMath::Max(0, FMath::CeilToInt32(Left))); }
}

// ---------------------------------------------------------------- What all kinds share

AGloamSideRules* AGloamSideRules::Find(const UObject* WorldContext) { return GloamFindOne<AGloamSideRules>(WorldContext); }
FVector AGloamSideRules::Feet(const AActor& Who) const { const FVector At = Who.GetActorLocation(); return FVector(At.X, At.Y, 0.0); }
float AGloamSideRules::Budget(float Share) const { return GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * Share; }

TArray<AGloamFoe*> AGloamSideRules::Up() const
{
	TArray<AGloamFoe*> Out;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { if (AGloamFoe* Foe = Entry.Get(); Foe && Foe->IsUp()) { Out.Add(Foe); } }
	return Out;
}

const AGloamSideRules::FSpot* AGloamSideRules::NearSpot(EGloamSideMark What, const FVector& At, float Reach, int32 State) const
{
	return Spots.FindByPredicate([&](const FSpot& Spot) { return Spot.What == What && (State == INDEX_NONE || Spot.State == State) && FVector::DistSquared2D(Spot.At, At) < FMath::Square(Reach); });
}

void AGloamSideRules::Drain(AGloamWizard& Wizard, float Share, EGloamElement Element)
{
	const float Left = Wizard.HealthFraction() - Share;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Number(Wizard.GetActorLocation(), Share * Wizard.GetMaxHealth(), false, Element, true); }
	if (Left > 0.01f) { FGloamExtrasHand::SetHealth(Wizard, Left); return; }
	// The last of it goes the way every blow goes, so that whatever saves a hero may still do it.
	FGloamHit Hit;
	Hit.Amount = Wizard.GetMaxHealth() * 20.f;
	Hit.Element = Element;
	Hit.bStatus = false;
	Hit.Origin = Wizard.GetActorLocation();
	Wizard.TakeHit(Hit, nullptr);
}

void AGloamSideRules::Strike(AGloamCreature& Who, float Share, EGloamElement Element, const FVector& From, float Push)
{
	FGloamHit Hit;
	Hit.Amount = Share * Who.GetMaxHealth();
	Hit.Element = Element;
	Hit.bStatus = false;
	Hit.bStagger = true;
	Hit.PushSpeed = Push;
	Hit.Origin = From;
	Who.TakeHit(Hit, nullptr);
}

void AGloamSideRules::Begin(AGloamGameMode& InMode, const FGloamSidePlan& InPlan)
{
	Mode = &InMode;
	Plan = InPlan;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	PrizeGrade = GloamSidePlans::PrizeRarity(Plan.Seed, Info.Floor, 0.f);
	PhaseNow = 0;
	if (Plan.Deck.Num() > 0)
	{
		for (const FIntPoint& Cell : Plan.Deck) { DeckMiddle += Info.CellToWorld(Cell); }
		DeckMiddle /= Plan.Deck.Num();
		DeckWay = FVector(Plan.DeckAlong.X, Plan.DeckAlong.Y, 0.0);
		DeckRight = FVector(-DeckWay.Y, DeckWay.X, 0.0);
		// Planks from rail to rail, above the film of water that a wet floor has.
		UInstancedStaticMeshComponent* Planks = MakeSet(TEXT("SM_Moor_Raft"), Plan.Deck.Num());
		UGloamAssets* Assets = UGloamAssets::Get(this);
		if (Planks && Assets)
		{
			const FTransform Fix = Assets->Find(TEXT("SM_Moor_Raft")).Fix;
			for (const FIntPoint& Cell : Plan.Deck) { Planks->AddInstance(Fix * FTransform(FRotator(0.f, static_cast<float>(DeckWay.Rotation().Yaw) + ((Cell.X + Cell.Y) % 2) * 180.f, 0.f), Info.CellToWorld(Cell) + FVector(0.0, 0.0, 6.0))); }
		}
	}
	Spots.Reserve(Plan.Marks.Num());
	for (const FGloamSideMark& Mark : Plan.Marks)
	{
		const int32 Index = Spots.AddDefaulted();
		FSpot& Spot = Spots[Index];
		Spot.What = Mark.What;
		Spot.Cell = Mark.Cell;
		Spot.Group = Mark.Group;
		Spot.At = Info.CellToWorld(Mark.Cell);
		BuildSpot(Spot, Index);
	}
	BuildBarriers();
	MakeWayOut(Info.CellToWorld(Info.Start), false);

	switch (Plan.Kind)
	{
	case EGloamSideKind::LampCell:
		FGloamExtrasHand::SetLights(*Mode, 0.3f);
		break;
	case EGloamSideKind::QuietWard:
		FGloamExtrasHand::SetLights(*Mode, 0.55f);
		Gauge = 0.f;
		break;
	case EGloamSideKind::ColdCellar:
		FGloamExtrasHand::SetLights(*Mode, 0.6f);
		break;
	case EGloamSideKind::DrownedStair:
		GloamSound::Under(this, true);
		break;
	case EGloamSideKind::Sluice:
		WaterSet = MakeSet(TEXT("SM_Side_Water"), Info.Cells.Num());
		break;
	case EGloamSideKind::GlassNave:
	{
		HoleSet = MakeSet(TEXT("SM_Side_Hole"), Plan.Panes.Num());
		PaneSet = MakeSet(TEXT("SM_Side_Pane"), Plan.Panes.Num());
		if (UGloamAssets* Assets = UGloamAssets::Get(this))
		{
			PaneFix = Assets->Find(TEXT("SM_Side_Pane")).Fix;
			HoleFix = Assets->Find(TEXT("SM_Side_Hole")).Fix;
		}
		PaneState.Init(255, Plan.Panes.Num());
		PaneClock.Init(0.f, Plan.Panes.Num());
		for (int32 Index = 0; Index < Plan.Panes.Num(); ++Index)
		{
			PaneOf.Add(Plan.Panes[Index], Index);
			if (PaneSet) { PaneSet->AddInstance(FTransform::Identity); }
			if (HoleSet) { HoleSet->AddInstance(FTransform::Identity); }
		}
		for (int32 Index = 0; Index < Plan.Panes.Num(); ++Index) { SetPane(Index, 0); }
		break;
	}
	default:
		break;
	}
}

UInstancedStaticMeshComponent* AGloamSideRules::MakeSet(FName Mesh, int32 Room)
{
	UGloamAssets* Assets = UGloamAssets::Get(this);
	const FGloamMesh Found = Assets ? Assets->Find(Mesh) : FGloamMesh();
	if (!Found.Mesh) { return nullptr; }
	UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
	Set->SetMobility(EComponentMobility::Movable);
	Set->SetStaticMesh(Found.Mesh);
	if (Found.Material) { Set->SetMaterial(0, Found.Material); }
	Set->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Set->SetGenerateOverlapEvents(false);
	Set->SetCanEverAffectNavigation(false);
	Set->SetCastShadow(false);
	Set->SetupAttachment(Base);
	Set->PreAllocateInstancesMemory(Room);
	Set->RegisterComponent();
	Parts.Add(Set);
	return Set;
}

void AGloamSideRules::BuildSpot(FSpot& Spot, int32 Index)
{
	using namespace GloamSideRulesLocal;
	const auto Handle = [this, &Spot, Index](const FVector& At, const FText& Verb, float Reach)
	{
		AGloamUsable* Thing = MakeHandle(At, Verb, Reach);
		Spot.Thing = Thing;
		if (Thing) { Thing->OnUsed.BindUObject(this, &AGloamSideRules::OnSpot, Index); }
		return Thing;
	};
	const auto Lever = [this, &Spot, Index](const FText& Verb)
	{
		AGloamUsable* Thing = FGloamExtrasHand::Place(*Mode, EGloamUsable::Lever, Spot.At);
		Spot.Thing = Thing;
		if (!Thing) { return; }
		Thing->SetVerb(Verb);
		Thing->SetLight(Amber, 18.f, 500.f);
		Thing->OnUsed.BindUObject(this, &AGloamSideRules::OnSpot, Index);
	};

	switch (Spot.What)
	{
	case EGloamSideMark::Prize:
	{
		if (Plan.Kind == EGloamSideKind::CountingHouse)
		{
			Put(TEXT("SM_TinkersBench"), Spot.At, 0.f);     // the desk of the house; it has nothing to give
			MakeBlock(Spot.At + FVector(0.0, 0.0, 60.0), FVector(110.0, 220.0, 120.0), 0.f, true);
			break;
		}
		AGloamUsable* Chest = FGloamExtrasHand::Place(*Mode, EGloamUsable::SeaChest, Spot.At);
		Spot.Thing = Chest;
		if (!Chest) { break; }
		const FString Grade = GloamHdProps::GradeName(PrizeGrade);
		Chest->DressChest(Grade);
		Chest->SetLight(GloamHdProps::ChestLight(Grade, Amber), 40.f, 900.f);
		Chest->OnUsed.BindUObject(this, &AGloamSideRules::OnPrize);
		break;
	}
	case EGloamSideMark::Chest:
	{
		if (Spot.Group < 0) { FGloamExtrasHand::PlaceChest(*Mode, Spot.At, 1, EGloamRarity::Etched); break; }
		AGloamUsable* Chest = FGloamExtrasHand::Place(*Mode, EGloamUsable::SeaChest, Spot.At);
		Spot.Thing = Chest;
		if (!Chest) { break; }
		const FString Grade = GloamHdProps::GradeName(Spot.Group >= 4 ? PrizeGrade : GloamSidePlans::ChestOf(Spot.Group, Mode->GetFloorInfo().Floor));
		Chest->DressChest(Grade);
		Chest->SetLight(GloamHdProps::ChestLight(Grade, Amber), 25.f, 600.f);
		Chest->OnUsed.BindUObject(this, &AGloamSideRules::OnSpot, Index);
		break;
	}
	case EGloamSideMark::Fire:
		Put(TEXT("SM_Moor_FirePit"), Spot.At, 0.f);
		MakeBlock(Spot.At + FVector(0.0, 0.0, 30.0), FVector(130.0, 130.0, 60.0), 45.f, true);
		Spot.Light = MakeLight(nullptr, Spot.At + FVector(0.0, 0.0, 130.0), Fiery, 0.f, 1100.f);
		break;
	case EGloamSideMark::Lamp:
		Spot.Seat = MakeSeat(nullptr, Spot.At, 0.f);
		MakeBody(Spot.Seat, TEXT("SM_LanternStand"));
		Spot.Light = MakeLight(Spot.Seat, FVector(0.0, 0.0, 210.0), Amber, 70.f, LampStands);
		Spot.State = 1;
		Handle(Spot.At, LOCTEXT("TakeLamp", "Take up the lamp"), 200.f);
		break;
	case EGloamSideMark::Hook:
		Put(TEXT("SM_Pillar"), Spot.At, 0.f, FVector(0.4, 0.4, 0.95));
		MakeBlock(Spot.At + FVector(0.0, 0.0, 100.0), FVector(40.0, 40.0, 200.0), 0.f, true);
		if (AGloamUsable* Thing = Handle(Spot.At, LOCTEXT("Hang", "Hang the lamp here: it lights the room"), 220.f)) { Thing->SetReady(false); }
		break;
	case EGloamSideMark::AirBell:
		Put(TEXT("SM_Harbour_AirBell"), Spot.At + FVector(0.0, 0.0, 190.0), 0.f);
		Spot.Light = MakeLight(nullptr, Spot.At + FVector(0.0, 0.0, 180.0), Way, 30.f, 700.f);
		break;
	case EGloamSideMark::Cage:
	{
		Spot.Seat = MakeSeat(nullptr, Spot.At, 0.f);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const float Yaw = Side * 90.f;
			const FVector Out = FRotator(0.f, Yaw, 0.f).Vector();
			// The gate hangs from its end, not from its middle, and is 109 wide.
			MakeBody(MakeSeat(Spot.Seat, Out * 160.0 + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(0.0, 153.0, 0.0)), Yaw, FVector(1.0, 2.93, 2.2)), TEXT("SM_Harbour_Kennel1_Gate"));
			MakeBody(MakeSeat(Spot.Seat, FRotator(0.f, Yaw + 45.f, 0.f).RotateVector(FVector(228.0, 0.0, 0.0)), Yaw, FVector(0.7, 0.7, 1.35)), TEXT("SM_Moor_Post"));
			Spot.Blocks.Add(MakeBlock(Spot.At + Out * 160.0 + FVector(0.0, 0.0, 130.0), FVector(16.0, 336.0, 260.0), Yaw, true));
		}
		Handle(Spot.At, LOCTEXT("Cage", "Open the cage"), 330.f);
		break;
	}
	case EGloamSideMark::PairLever: Lever(LOCTEXT("Pair", "Open two cages and let them fight")); break;
	case EGloamSideMark::BoltLever: Lever(LOCTEXT("Bolt", "Draw the bolt of the short way")); break;
	case EGloamSideMark::PressLever: Lever(LOCTEXT("Presses", "Let the presses fall")); break;
	case EGloamSideMark::Sleeper:
		Put(TEXT("SM_DreamArena_Bed"), Spot.At, 0.f, FVector(0.85, 0.85, 0.35));      // low: whoever sleeps on it must be seen
		break;
	case EGloamSideMark::Purse:
		Spot.Seat = MakeSeat(nullptr, Spot.At + FVector(0.0, 0.0, 2.0), 0.f);
		MakeBody(Spot.Seat, TEXT("SM_Side_Purse"));
		if (AGloamUsable* Thing = Handle(Spot.At, LOCTEXT("Lift", "Lift the purse"), 150.f)) { Thing->SetLight(Amber, 6.f, 260.f); }
		break;
	case EGloamSideMark::Press:
		Tint(Put(TEXT("SM_FxRing"), Spot.At + FVector(0.0, 0.0, 1.5), 0.f, FVector(4.6, 4.6, 0.4)), FLinearColor(0.30f, 0.19f, 0.08f), 0.15f);       // where it lands: dull brass in the stones
		Spot.Seat = MakeSeat(nullptr, Spot.At + FVector(0.0, 0.0, 700.0), 0.f);
		MakeBody(Spot.Seat, TEXT("SM_Side_Press"));
		// The four ropes it falls on. They reach out of the picture, so it hangs from somewhere.
		for (int32 Side = 0; Side < 4; ++Side)
		{
			USceneComponent* Rope = MakeSeat(Spot.Seat, FRotator(0.f, 45.f + 90.f * Side, 0.f).RotateVector(FVector(130.0, 0.0, 600.0)), 0.f, FVector(10.2, 1.8, 1.8));       // 100 long, lying along x
			Rope->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
			MakeBody(Rope, TEXT("SM_DiverRope"));
		}
		Spot.Seat->SetVisibility(false, true);
		Spot.Clock = 3.f + FMath::Fmod(Index * 2.6f, PressEvery);     // never all at once by themselves
		break;
	case EGloamSideMark::Wheel:
		Put(TEXT("SM_ValveWheel"), Spot.At + FVector(0.0, 0.0, 110.0), static_cast<float>(DeckWay.Rotation().Yaw), FVector(1.8));
		Put(TEXT("SM_Pillar"), Spot.At, 0.f, FVector(0.4, 0.4, 0.33));
		MakeBlock(Spot.At + FVector(0.0, 0.0, 60.0), FVector(50.0, 50.0, 120.0), 0.f, true);
		if (AGloamUsable* Thing = Handle(Spot.At, LOCTEXT("CastOff", "Cast off"), 230.f)) { Thing->SetLight(Amber, 26.f, 700.f); }
		break;
	default:
		break;                                              // Foe and Board are only places
	}
}

void AGloamSideRules::BuildBarriers()
{
	using namespace GloamSideRulesLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const FGloamSideGate& Gate : Plan.Gates)
	{
		FBarrier& One = Barriers.AddDefaulted_GetRef();
		One.A = Gate.A;
		One.B = Gate.B;
		One.Phase = Gate.Phase;
		One.Way = FVector(Gate.B.X - Gate.A.X, Gate.B.Y - Gate.A.Y, 0.0);
		One.At = Info.CellToWorld(Gate.A) + One.Way * (GloamConst::CellSize * 0.5 + WallOut);
		const float Yaw = static_cast<float>(One.Way.Rotation().Yaw);
		One.Seat = MakeSeat(nullptr, One.At, Yaw);
		MakeBody(One.Seat, TEXT("SM_Side_Gate"));
		One.Block = MakeBlock(One.At + FVector(0.0, 0.0, 150.0), FVector(36.0, 400.0, 300.0), Yaw, true);
		// Upside Hall shuts those of the phase that is on, and the stern gate of the barge is open until it casts off.
		SetBarrier(One, One.Phase == 0, true);
	}
}

void AGloamSideRules::SetBarrier(FBarrier& Barrier, bool bShut, bool bQuiet)
{
	Barrier.bShut = bShut;
	if (bQuiet) { Barrier.Share = bShut ? 0.01f : 0.99f; }
	SetBlock(Barrier.Block, bShut);
	FGloamExtrasHand::Gate(*Mode, Barrier.A, Barrier.B, bShut);
	if (bShut && !bQuiet) { PushOut(Barrier); }
}

void AGloamSideRules::PushOut(const FBarrier& Barrier)
{
	const FVector Across(-Barrier.Way.Y, Barrier.Way.X, 0.0);
	const auto Push = [&](ACharacter& Who)
	{
		const FVector Off = Who.GetActorLocation() - Barrier.At;
		const double Along = Off | Barrier.Way;
		const double Need = Who.GetSimpleCollisionRadius() + 26.0;
		if (FMath::Abs(Along) >= Need || FMath::Abs(Off | Across) > 200.0) { return; }
		Who.SetActorLocation(Who.GetActorLocation() + Barrier.Way * ((Along < 0.0 ? -Need : Need) - Along), false, nullptr, ETeleportType::TeleportPhysics);
	};
	if (AGloamWizard* Wizard = GetHero()) { Push(*Wizard); }
	for (AGloamFoe* Foe : Up()) { Push(*Foe); }
}

void AGloamSideRules::TickBarriers(float DeltaTime, const FVector& Here)
{
	using namespace GloamSideRulesLocal;
	for (FBarrier& Barrier : Barriers)
	{
		Barrier.Share = FMath::FInterpConstantTo(Barrier.Share, Barrier.bShut ? 0.f : 1.f, DeltaTime, 1.6f);
		const double Goes = FMath::Max(double(SinkFor(Barrier.At, Here, GateHeight, 200.f)), Barrier.Share * (GateHeight + 12.0));
		const double Now = -Barrier.Seat->GetRelativeLocation().Z;
		const double Down = FMath::FInterpTo(static_cast<float>(Now), static_cast<float>(Goes), DeltaTime, 11.f);
		if (FMath::Abs(Down - Now) > 0.2) { Barrier.Seat->SetRelativeLocation(FVector(Barrier.At.X, Barrier.At.Y, -Down)); }
	}
}

void AGloamSideRules::MakeWayOut(const FVector& At, bool bAtPrize)
{
	using namespace GloamSideRulesLocal;
	Put(TEXT("SM_FxRing"), At + FVector(0.0, 0.0, 2.0), 0.f, FVector(2.2, 2.2, 0.4));
	MakeLight(nullptr, At + FVector(0.0, 0.0, 170.0), Way, 30.f, 700.f);
	if (AGloamUsable* Thing = MakeHandle(At, bAtPrize ? LOCTEXT("OutPrize", "Back to the floor, with what you have") : LOCTEXT("Out", "Back to the floor: this door opens only once"), 190.f))
	{
		Thing->OnUsed.BindUObject(this, &AGloamSideRules::OnWayOut);
	}
}

void AGloamSideRules::OnWayOut(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	using namespace GloamSideRulesLocal;
	UGloamSideDelves* Sides = UGloamSideDelves::Get(this);
	if (!Sides) { return; }
	// One question at most, and only when something would be lost.
	const bool bLoot = FGloamExtrasHand::HasLoot(*Mode);
	if (AskLeft <= 0.f && (bLoot || !bPrizeTaken))
	{
		AskLeft = AskSeconds;
		Tell(bLoot ? LOCTEXT("AskLoot", "Something still lies here. Once more to go") : LOCTEXT("AskPrize", "The prize is still here, and the door opens only once. Once more to go"));
		return;
	}
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::Descend, Thing->GetActorLocation(), 1.2f); }
	Sides->Leave(false);
}

void AGloamSideRules::OnPrize(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (bPrizeTaken) { return; }
	Thing->SetReady(false);
	Thing->OpenLid();
	Thing->SetLight(GloamSideRulesLocal::Amber, 6.f);
	const FVector Out = Thing->GetActorLocation() + Thing->GetActorForwardVector() * 130.0;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::ChestOpen, Out);
		Fx->Motes(EGloamMote::Glint, Out + FVector(0.0, 0.0, 80.0), FVector::UpVector, 60, 420.f, 0.5f, 1.4f, GloamSideRulesLocal::Amber);
	}
	FGloamExtrasHand::DropExact(*Mode, Out, PrizeGrade);
	FGloamExtrasHand::DropLoot(*Mode, Out, 1, 0.25f, EGloamRarity::Etched);
	FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 6 + Mode->GetFloorInfo().Floor / 2, Out);
	PrizeTaken();
}

void AGloamSideRules::PrizeTaken()
{
	bPrizeTaken = true;
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		const FName Id(GloamSidePlans::Row(Plan.Kind).Id);
		Hero->Change([Id](FGloamHeroSave& Data)
		{
			if (Data.Sides.Done.Contains(Id)) { return false; }
			Data.Sides.Done.Add(Id);
			return true;
		});
	}
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (Plan.Kind == EGloamSideKind::Sluice)
	{
		// Here the way back is the whole point.
		Lifted = 0.f;
		OrderWater();
		TArray<FVector> Holes;
		for (const FSpot& Spot : Spots) { if (Spot.What == EGloamSideMark::Foe && Spot.Group == 1) { Holes.Add(Spot.At); } }
		FGloamExtrasHand::Rise(*Mode, Holes, Budget(0.12f), true, 9);
		if (AGloamWizard* Wizard = GetHero()) { Wizard->Shake(0.6f); }
		if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::DeepToll, Info.CellToWorld(Info.Exit)); }
		Tell(LOCTEXT("WaterComes", "The water comes. Out, by the way you came in"), GloamSideRulesLocal::Cold);
		return;
	}
	if (Plan.Kind == EGloamSideKind::OldFloor)
	{
		for (AGloamFoe* Foe : Up()) { Foe->Rouse(false); }
		if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::DeepToll, Info.CellToWorld(Info.Exit), 0.8f); }
		Tell(LOCTEXT("Heard", "Whoever moved in here has heard the lid"));
	}
	if (Plan.Kind == EGloamSideKind::CountingHouse) { return; }        // he stands at the way out already
	const FVector Exit = Info.CellToWorld(Info.Exit);
	const FVector Toward = (Info.CellToWorld(Info.Start) - Exit).GetSafeNormal2D();
	FVector Spot;
	if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(Exit + Toward * 330.0, 90.f, Spot)) { MakeWayOut(Spot, true); }
}

void AGloamSideRules::OnSpot(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamSideRulesLocal;
	if (!Spots.IsValidIndex(Index) || !Wizard) { return; }
	FSpot& Spot = Spots[Index];
	UGloamFx* Fx = GetFx();
	switch (Spot.What)
	{
	case EGloamSideMark::Chest:
		OpenChest(Spot);
		break;
	case EGloamSideMark::Lamp:
		SetLamp(!bCarried, INDEX_NONE);
		break;
	case EGloamSideMark::Hook:
		if (bCarried) { SetLamp(false, Index); }
		break;
	case EGloamSideMark::Wheel:
		Thing->SetReady(false);
		Thing->SetLight(FLinearColor::White, 0.f);
		BeginRide();
		break;
	case EGloamSideMark::Cage:
		OpenCage(Spot, true);
		break;
	case EGloamSideMark::PairLever:
	{
		// The two nearest to the lever that are still shut.
		TArray<int32> Shut;
		for (int32 Other = 0; Other < Spots.Num(); ++Other) { if (Spots[Other].What == EGloamSideMark::Cage && Spots[Other].State == 0 && Spots[Other].Beast.IsValid()) { Shut.Add(Other); } }
		if (Shut.Num() < 2) { Tell(LOCTEXT("NoPair", "It takes two")); break; }
		Shut.Sort([this, &Spot](int32 A, int32 B) { return FVector::DistSquared2D(Spots[A].At, Spot.At) < FVector::DistSquared2D(Spots[B].At, Spot.At); });
		Thing->SetReady(false);
		Thing->OpenLid();
		bDuel = true;
		OpenCage(Spots[Shut[0]], false);
		OpenCage(Spots[Shut[1]], false);
		if (Fx) { Fx->Cue(EGloamCue::Lever, Spot.At); }
		Tell(LOCTEXT("Duel", "Whoever is left comes for you"));
		break;
	}
	case EGloamSideMark::Purse:
	{
		Thing->SetReady(false);
		Thing->SetLight(FLinearColor::White, 0.f);
		if (Spot.Seat) { Spot.Seat->SetVisibility(false, true); }
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 5 + Mode->GetFloorInfo().Floor / 3, Spot.At);
		if (Fx) { Fx->Cue(EGloamCue::Filings, Spot.At); }
		if (Plan.Kind == EGloamSideKind::QuietWard) { AddNoise(0.08f, *Wizard); }
		break;
	}
	case EGloamSideMark::BoltLever:
		Thing->SetReady(false);
		Thing->OpenLid();
		bBolt = true;
		for (FBarrier& Barrier : Barriers) { SetBarrier(Barrier, false); }
		FGloamExtrasHand::Flowed(*Mode);
		if (Lifted >= 0.f) { OrderWater(); }
		if (Fx) { Fx->Cue(EGloamCue::DoorGrind, Spot.At); }
		Tell(LOCTEXT("BoltDrawn", "The short way is open. Remember it"));
		break;
	case EGloamSideMark::PressLever:
		if (Spot.Clock > 0.f) { break; }
		Spot.Clock = LeverRest;
		Thing->SetReady(false);
		Thing->OpenLid();
		if (Fx) { Fx->Cue(EGloamCue::Lever, Spot.At); }
		for (FSpot& Press : Spots)
		{
			// Its warning runs in full, also for the hand that pulled the lever.
			if (Press.What == EGloamSideMark::Press && Press.Group == Spot.Group && Press.State == 0) { Press.Clock = GloamSidePlans::PressWarn; }
		}
		break;
	default:
		break;
	}
}

void AGloamSideRules::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady()) { return; }
	AskLeft = FMath::Max(0.f, AskLeft - DeltaTime);
	AGloamWizard* Wizard = GetHero();
	if (!Wizard) { return; }
	Clock += DeltaTime;
	TickBarriers(DeltaTime, Wizard->GetActorLocation());
	switch (Plan.Kind)
	{
	case EGloamSideKind::ColdCellar:    TickCellar(DeltaTime, *Wizard); break;
	case EGloamSideKind::FerrymansCut:  TickCut(DeltaTime, *Wizard); break;
	case EGloamSideKind::LampCell:      TickLamp(DeltaTime, *Wizard); break;
	case EGloamSideKind::CountingHouse: TickCounting(DeltaTime, *Wizard); break;
	case EGloamSideKind::DrownedStair:  TickStair(DeltaTime, *Wizard); break;
	case EGloamSideKind::UpsideHall:    TickUpside(DeltaTime, *Wizard); break;
	case EGloamSideKind::OldFloor:      TickOld(DeltaTime, *Wizard); break;
	case EGloamSideKind::BeastMarket:   TickMarket(DeltaTime, *Wizard); break;
	case EGloamSideKind::QuietWard:     TickWard(DeltaTime, *Wizard); break;
	case EGloamSideKind::Sluice:        TickSluice(DeltaTime, *Wizard); break;
	case EGloamSideKind::GlassNave:     TickNave(DeltaTime, *Wizard); break;
	case EGloamSideKind::StampingHall:  TickStamping(DeltaTime, *Wizard); break;
	default: break;
	}
	bStarted = true;
}

// ---------------------------------------------------------------- Cold Cellar. Fire: State 0 waits, 1 burns, 2 is dead; Clock: seconds it still burns

void AGloamSideRules::TickCellar(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	const FVector Here = Wizard.GetActorLocation();
	UGloamFx* Fx = GetFx();
	bool bWarm = false;
	MoteClock -= DeltaTime;
	const bool bMotes = MoteClock <= 0.f;
	if (bMotes) { MoteClock = 0.14f; }
	for (FSpot& Fire : Spots)
	{
		if (Fire.What != EGloamSideMark::Fire) { continue; }
		const bool bNear = FVector::DistSquared2D(Fire.At, Here) < FMath::Square(FireReach);
		if (Fire.State == 0 && bNear)
		{
			Fire.State = 1;
			Fire.Clock = FireSeconds;
			if (Fx)
			{
				Fx->Cue(EGloamCue::LampLit, Fire.At);
				Fx->Burst(Fire.At, 160.f, EGloamElement::Ember, 0.6f);
			}
		}
		if (Fire.State != 1) { continue; }
		Fire.Clock -= DeltaTime;
		bWarm = bWarm || bNear;
		if (Fire.Light) { Fire.Light->SetIntensity(80.f * FMath::Clamp(Fire.Clock / 6.f, 0.15f, 1.f) * (0.9f + 0.1f * FMath::Sin(Clock * 11.f))); }
		if (Fx && bMotes) { Fx->Motes(EGloamMote::Ember, Fire.At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 3, 150.f, 0.35f); }
		if (Fire.Clock <= 0.f)
		{
			Fire.State = 2;
			if (Fire.Light) { Fire.Light->SetIntensity(0.f); }
			if (Fx) { Fx->Motes(EGloamMote::Smoke, Fire.At, FVector::UpVector, 16, 110.f, 0.6f, 1.4f); Fx->Cue(EGloamCue::GutterOut, Fire.At); }
		}
	}
	Gauge = FMath::Clamp(Gauge + (bWarm ? FireGain : -1.f / GloamSidePlans::WarmSeconds) * DeltaTime, 0.f, 1.f);
	if (Fx && bMotes && Gauge < 0.35f) { Fx->Motes(EGloamMote::Frost, Here + FVector(0.0, 0.0, 40.0), Wizard.GetActorForwardVector(), 2, 60.f, 0.8f); }
	if (Gauge < 0.3f && !bLowSaid) { bLowSaid = true; Tell(LOCTEXT("Freezing", "You are freezing. To a fire that has not burned yet"), Cold); }
	if (Gauge > 0.6f) { bLowSaid = false; }
	Beat -= DeltaTime;
	if (Gauge <= 0.f && Beat <= 0.f) { Beat = 1.f; Drain(Wizard, ColdDrain, EGloamElement::Brine); }
}

// ---------------------------------------------------------------- Ferryman's Cut

void AGloamSideRules::BeginRide()
{
	using namespace GloamSideRulesLocal;
	if (Ride >= 0.f || bLanded) { return; }
	Ride = 0.f;
	for (FBarrier& Barrier : Barriers) { SetBarrier(Barrier, true); }
	FGloamExtrasHand::Flowed(*Mode);
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::Bell, OnDeck(DeckLong * 0.8, 0.0), 0.8f); }
	for (const double Along : { -DeckLong * 0.55, DeckLong * 0.55 })
	{
		// Lamps of its own at both rims: the quays go dark behind and before it.
		for (const double Side : { -1.0, 1.0 }) { MakeLight(nullptr, OnDeck(Along, Side * DeckWide * 0.9) + FVector(0.0, 0.0, 190.0), Amber, 42.f, 1300.f); }
	}
	// What stands on the banks and goes by. The barge itself never moves.
	const FName Banks[4] = { TEXT("SM_Pillar"), TEXT("SM_WallLow"), TEXT("SM_SiltMound"), TEXT("SM_LanternStand") };
	for (int32 Index = 0; Index < 12; ++Index)
	{
		FDrift& One = Drifts.AddDefaulted_GetRef();
		One.Aside = (Index % 2 == 0 ? -1.0 : 1.0) * FMath::FRandRange(1250.f, 2000.f);
		One.Along = -3600.0 + Index * 600.0;
		One.Speed = 430.f;
		One.Seat = MakeSeat(nullptr, OnDeck(One.Along, One.Aside) - FVector(0.0, 0.0, 120.0), FMath::FRandRange(0.f, 360.f), FVector(1.5));
		MakeBody(One.Seat, Banks[Index % 4]);
	}
	Tell(LOCTEXT("Under", "Three forks. The barge takes the arm on whose side you stand"));
}

void AGloamSideRules::BeginArm(EGloamCutArm Arm, AGloamWizard& Wizard)
{
	ArmNow = Arm;
	ArmClock = 0.f;
	ArmBeats = 0;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::DoorGrind, DeckMiddle, 0.7f);
		for (const double Side : { -1.0, 1.0 }) { Fx->Motes(EGloamMote::Splash, OnDeck(GloamSideRulesLocal::DeckLong, Side * GloamSideRulesLocal::DeckWide), -DeckWay, 40, 420.f, 0.5f, 1.4f); }
	}
	if (Arm == EGloamCutArm::Calm)
	{
		Wizard.Heal(Wizard.GetMaxHealth() * 0.10f);
		Tell(LOCTEXT("Calm", "Quiet water. You catch your breath"), GloamSideRulesLocal::Way);
	}
	else { Tell(FText::FromString(GloamSidePlans::ArmName(Arm))); }
}

void AGloamSideRules::TickCut(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	if (Ride < 0.f) { return; }
	Ride += DeltaTime;
	UGloamFx* Fx = GetFx();
	const FVector Here = Wizard.GetActorLocation();
	const double HeroAlong = (Here - DeckMiddle) | DeckWay;
	const double HeroAside = (Here - DeckMiddle) | DeckRight;

	Beat -= DeltaTime;
	if (Beat <= 0.f)
	{
		Beat = 0.5f;
		Mode->DimLights(0.2f, 0.9f);
		if (Fx) { for (const double Side : { -1.0, 1.0 }) { Fx->Motes(EGloamMote::Splash, OnDeck(FMath::FRandRange(-1700.f, 1700.f), Side * (DeckWide + 60.0)), -DeckWay, 6, 260.f, 0.4f); } }
	}

	const float ForkAt = FirstFork + Forks * ArmSeconds;
	if (Forks < 3 && Signs == Forks && Ride >= ForkAt - SignLead)
	{
		++Signs;
		Tell(FText::Format(LOCTEXT("Sign", "Fork ahead. Left: {0}. Right: {1}"), FText::FromString(GloamSidePlans::ArmName(Plan.Arms[Forks * 2])), FText::FromString(GloamSidePlans::ArmName(Plan.Arms[Forks * 2 + 1]))));
		if (Fx) { Fx->Cue(EGloamCue::Bell, OnDeck(DeckLong, 0.0), 1.3f); }
	}
	if (Forks < 3 && Ride >= ForkAt)
	{
		const EGloamCutArm Arm = Plan.Arms[Forks * 2 + (HeroAside > 0.0 ? 1 : 0)];
		++Forks;
		BeginArm(Arm, Wizard);
	}

	// What the arm brings.
	ArmClock += DeltaTime;
	TArray<FVector> Boards;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	switch (ArmNow)
	{
	case EGloamCutArm::Boarders:
		if (ArmBeats < 2 && ArmClock > 3.f + ArmBeats * 11.f)
		{
			// From the rim he is further away from.
			for (const FGloamSideMark& Mark : Plan.Marks) { if (Mark.What == EGloamSideMark::Board && Mark.Group == (HeroAside > 0.0 ? 0 : 1)) { Boards.Add(Info.CellToWorld(Mark.Cell)); } }
			if (Boards.Num() > 0 && ((Boards[0] - DeckMiddle) | DeckRight) * HeroAside > 0.0) { for (FVector& At : Boards) { At -= DeckRight * (2.0 * ((At - DeckMiddle) | DeckRight)); } }
			FGloamExtrasHand::Rise(*Mode, Boards, Budget(0.10f), true, 6);
			++ArmBeats;
		}
		break;
	case EGloamCutArm::Brute:
		if (ArmBeats == 0 && ArmClock > 2.f)
		{
			ArmBeats = 1;
			const double Far = HeroAlong > 0.0 ? -DeckLong * 0.7 : DeckLong * 0.7;
			FGloamExtrasHand::Elite(*Mode, OnDeck(Far, 0.0), true);
			if (Fx) { Fx->Motes(EGloamMote::Splash, OnDeck(Far, 0.0), FVector::UpVector, 50, 520.f, 0.5f, 1.6f); }
			Wizard.Shake(0.5f);
		}
		break;
	case EGloamCutArm::Beams:
		if (ArmClock > 2.f + ArmBeats * 3.6f && ArmClock < ArmSeconds - 4.f)
		{
			// Over the band he stands in, and never over all of the deck.
			++ArmBeats;
			FBeam& Beam = Beams.AddDefaulted_GetRef();
			Beam.Aside = FMath::Clamp(HeroAside + FMath::FRandRange(-160.f, 160.f), -DeckWide + BeamHalf, DeckWide - BeamHalf);
			Beam.Left = BeamWarn;
			Beam.Along = DeckLong + 900.0;
			Beam.Seat = MakeSeat(nullptr, OnDeck(Beam.Along, Beam.Aside) + FVector(0.0, 0.0, 120.0), static_cast<float>(DeckWay.Rotation().Yaw), FVector(1.0, 3.0, 1.0));
			MakeBody(Beam.Seat, TEXT("SM_Side_Beam"));
			Beam.Seat->SetVisibility(false, true);
			if (Fx) { Fx->WarnLine(OnDeck(DeckLong, Beam.Aside), OnDeck(-DeckLong, Beam.Aside), BeamHalf * 2.f, BeamWarn); Fx->Cue(EGloamCue::HazardWarn, OnDeck(DeckLong, Beam.Aside)); }
		}
		break;
	case EGloamCutArm::Cargo:
		if (ArmClock > 2.f + ArmBeats * 4.f && ArmClock < ArmSeconds - 6.f)
		{
			FDrift& One = Drifts.AddDefaulted_GetRef();
			One.bCargo = true;
			One.Aside = (ArmBeats++ % 2 == 0 ? -1.0 : 1.0) * (DeckWide + 95.0);
			One.Along = DeckLong + 1200.0;
			One.Speed = 520.f;
			One.Seat = MakeSeat(nullptr, OnDeck(One.Along, One.Aside) - FVector(0.0, 0.0, 30.0), FMath::FRandRange(0.f, 90.f));
			MakeBody(One.Seat, TEXT("SM_SpecimenCrate"));
			MakeLight(One.Seat, FVector(0.0, 0.0, 120.0), Amber, 16.f, 420.f);
		}
		break;
	default:
		break;
	}

	for (int32 Index = Beams.Num() - 1; Index >= 0; --Index)
	{
		FBeam& Beam = Beams[Index];
		if (Beam.Left > 0.f)
		{
			Beam.Left -= DeltaTime;
			if (Beam.Left <= 0.f) { Beam.Seat->SetVisibility(true, true); if (Fx) { Fx->Cue(EGloamCue::ChargeRush, OnDeck(DeckLong, Beam.Aside)); } }
			continue;
		}
		const double Was = Beam.Along;
		Beam.Along -= 4200.0 * DeltaTime;
		Beam.Seat->SetRelativeLocation(OnDeck(Beam.Along, Beam.Aside) + FVector(0.0, 0.0, 120.0));
		const auto Meets = [&](const FVector& At)
		{
			const double Along = (At - DeckMiddle) | DeckWay;
			return Along < Was + 45.0 && Along > Beam.Along - 45.0 && FMath::Abs(((At - DeckMiddle) | DeckRight) - Beam.Aside) < BeamHalf;
		};
		const FVector From = OnDeck(Beam.Along + 600.0, Beam.Aside);
		if (!Beam.bHit && Meets(Here)) { Beam.bHit = true; Strike(Wizard, 0.18f, EGloamElement::Force, From, 700.f); if (Fx) { Fx->Cue(EGloamCue::HazardHit, Here); } }
		for (AGloamFoe* Foe : Up()) { if (Meets(Foe->GetActorLocation())) { Strike(*Foe, 0.35f, EGloamElement::Force, From, 600.f); } }
		if (Beam.Along < -DeckLong - 900.0) { Beam.Seat->SetVisibility(false, true); Beams.RemoveAt(Index); }
	}
	for (int32 Index = Drifts.Num() - 1; Index >= 0; --Index)
	{
		FDrift& One = Drifts[Index];
		One.Along -= One.Speed * DeltaTime;
		if (One.Along < -3600.0)
		{
			if (One.bCargo || bLanded) { One.Seat->SetVisibility(false, true); Drifts.RemoveAt(Index); continue; }
			One.Along += 7200.0;
		}
		One.Seat->SetRelativeLocation(OnDeck(One.Along, One.Aside) - FVector(0.0, 0.0, One.bCargo ? 30.0 + 8.0 * FMath::Sin(Clock * 2.0 + Index) : 120.0));
	}

	if (!bLanded && Ride > FirstFork + 3.f * ArmSeconds + SignLead)
	{
		bLanded = true;
		ArmNow = EGloamCutArm::Count;
		for (FBarrier& Barrier : Barriers) { if (Barrier.Phase == 0) { SetBarrier(Barrier, false); } }
		FGloamExtrasHand::Flowed(*Mode);
		Wizard.Shake(0.5f);
		if (Fx) { Fx->Cue(EGloamCue::DoorGrind, OnDeck(DeckLong, 0.0)); }
		Tell(LOCTEXT("Landed", "Landed. The prize is at the end of the quay"));
	}
	if (bLanded && Drifts.Num() == 0 && Beams.Num() == 0) { Ride = -1.f; }
}

int32 AGloamSideRules::Struck(const FVector& From, const FVector& To, float Reach)
{
	int32 Count = 0;
	if (Plan.Kind == EGloamSideKind::QuietWard && bStarted && Beat <= 0.f)
	{
		Beat = 0.3f;
		if (const AGloamWizard* Wizard = GetHero()) { AddNoise(0.05f, *Wizard); }
	}
	for (int32 Index = Drifts.Num() - 1; Index >= 0; --Index)
	{
		const FDrift& One = Drifts[Index];
		const FVector At = OnDeck(One.Along, One.Aside);
		if (!One.bCargo || FMath::PointDistToSegmentSquared(At, FVector(From.X, From.Y, 0.0), FVector(To.X, To.Y, 0.0)) > FMath::Square(Reach + 110.f)) { continue; }
		// It breaks open and what was in it comes on board.
		const FVector Board = OnDeck(FMath::Clamp(One.Along, -(GloamSideRulesLocal::DeckLong - 250.0), (GloamSideRulesLocal::DeckLong - 250.0)), One.Aside > 0.0 ? 560.0 : -560.0);
		if (UGloamFx* Fx = GetFx())
		{
			Fx->Cue(EGloamCue::SmashWood, At);
			Fx->Motes(EGloamMote::Splinter, At, FVector::UpVector, 30, 380.f, 0.7f, 1.2f);
		}
		if (FMath::RandBool()) { FGloamExtrasHand::DropLoot(*Mode, Board, 1, 0.1f, EGloamRarity::Plain); }
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 3 + Mode->GetFloorInfo().Floor / 4, Board);
		One.Seat->SetVisibility(false, true);
		Drifts.RemoveAt(Index);
		++Count;
	}
	return Count;
}

// ---------------------------------------------------------------- Lamp Cell. Lamp: State 1 stands, 0 is in his hand, 2 hangs

void AGloamSideRules::SetLamp(bool bCarry, int32 Hook)
{
	using namespace GloamSideRulesLocal;
	FSpot* Lamp = Spots.FindByPredicate([](const FSpot& Spot) { return Spot.What == EGloamSideMark::Lamp; });
	const AGloamWizard* Wizard = GetHero();
	if (!Lamp || !Wizard || !Lamp->Seat) { return; }
	bCarried = bCarry;
	HungOn = Hook;
	Lamp->State = bCarry ? 0 : (Hook != INDEX_NONE ? 2 : 1);
	if (!bCarry)
	{
		Lamp->At = Hook != INDEX_NONE ? Spots[Hook].At : Feet(*Wizard);
		Lamp->Seat->SetRelativeLocation(Lamp->At + FVector(0.0, 0.0, Hook != INDEX_NONE ? 120.0 : 0.0));
		if (Lamp->Thing.IsValid()) { Lamp->Thing->SetActorLocation(Lamp->At); Lamp->Thing->SetReady(true); }
	}
	if (Lamp->Thing.IsValid()) { Lamp->Thing->SetVerb(bCarry ? LOCTEXT("SetDown", "Set the lamp down") : LOCTEXT("TakeUp", "Take up the lamp")); }
	if (Lamp->Light) { Lamp->Light->SetAttenuationRadius(bCarry ? LampInHand * 1.4f : (Hook != INDEX_NONE ? LampHangs * 1.4f : LampStands * 1.4f)); }
	for (FSpot& Spot : Spots) { if (Spot.What == EGloamSideMark::Hook && Spot.Thing.IsValid()) { Spot.Thing->SetReady(bCarry); } }
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::LampLit, Lamp->At, bCarry ? 1.2f : 0.9f); }
}

void AGloamSideRules::TickLamp(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	FSpot* Lamp = Spots.FindByPredicate([](const FSpot& Spot) { return Spot.What == EGloamSideMark::Lamp; });
	if (!Lamp || !Lamp->Seat) { return; }
	if (bCarried)
	{
		// Beside him and a little behind. A lamp in the hand gives less light and makes him slower: setting it down pays.
		Lamp->At = Feet(Wizard);
		const FVector Beside = Wizard.GetActorRightVector() * 55.0 - Wizard.GetActorForwardVector() * 25.0;
		Lamp->Seat->SetRelativeLocation(FMath::VInterpTo(Lamp->Seat->GetRelativeLocation(), Lamp->At + Beside + FVector(0.0, 0.0, 12.0 + 4.0 * FMath::Sin(Clock * 7.0)), DeltaTime, 14.f));
		GloamHeroBonds::Slow(Wizard, 0.14f, 0.2f);
		if (AGloamUsable* Thing = Lamp->Thing.Get())
		{
			Thing->SetActorLocation(Lamp->At);
			Thing->SetReady(!FGloamExtrasHand::HasOther(*Mode, Wizard, Thing));      // it is always the nearest thing, so it steps back
		}
	}
	if (Lamp->Light) { Lamp->Light->SetIntensity((Lamp->State == 2 ? 120.f : Lamp->State == 1 ? 75.f : 45.f) * (0.95f + 0.05f * FMath::Sin(Clock * 13.f))); }

	Beat -= DeltaTime;
	if (Beat > 0.f) { return; }
	Beat = 0.25f;
	const float Reach = Lamp->State == 2 ? LampHangs : Lamp->State == 1 ? LampStands : LampInHand;
	UGloamFx* Fx = GetFx();
	for (AGloamFoe* Foe : Up())
	{
		if (!Foe->IsAwake()) { continue; }
		const bool bLit = FVector::DistSquared2D(Foe->GetActorLocation(), Lamp->At) < FMath::Square(Reach);
		if (bLit)
		{
			Foe->Weaken(0.45f, 0.6f);
			if (Fx && FMath::FRand() < 0.35f) { Fx->Motes(EGloamMote::Smoke, Foe->GetActorLocation(), FVector::UpVector, 2, 80.f, 0.6f, 0.8f); }
		}
		else
		{
			FGloamFoeHand::Hasten(*Foe, 0.3f, 0.6f);
			if (Foe->HealthFraction() < 1.f) { Foe->Heal(Foe->GetMaxHealth() * 0.0075f); }
		}
	}
}

// ---------------------------------------------------------------- Counting House

void AGloamSideRules::OpenChest(FSpot& Spot)
{
	using namespace GloamSideRulesLocal;
	if (bPaid || Spot.State != 0) { return; }
	Spot.State = 1;
	if (Spot.Thing.IsValid()) { Spot.Thing->SetReady(false); Spot.Thing->OpenLid(); Spot.Thing->SetLight(Amber, 5.f); }
	const int32 Number = Purse.Num();                       // the guard goes by how many are open, whichever booth it was
	Purse.Add(Spot.Group >= 4 ? PrizeGrade : GloamSidePlans::ChestOf(Spot.Group, Mode->GetFloorInfo().Floor));
	TArray<FVector> Corners;
	for (const FSpot& Other : Spots) { if (Other.What == EGloamSideMark::Foe) { Corners.Add(Other.At); } }
	const float Guard = Budget(GloamSidePlans::GuardOf(Number));
	const int32 Came = FGloamExtrasHand::Rise(*Mode, Corners, Guard, true, 14);
	// Fourteen are a crowd. What the budget still holds comes as something larger.
	if (Number >= 3 && Corners.Num() > 0) { for (int32 Index = 0; Index < Number - 2; ++Index) { FGloamExtrasHand::Elite(*Mode, Corners[Index % Corners.Num()], true); } }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::ChestOpen, Spot.At);
		Fx->Cue(EGloamCue::Bell, Spot.At, 1.4f - Number * 0.12f);
	}
	Tell(Number == 0 ? LOCTEXT("First", "Into the purse. It is yours when you walk out, and the next guard is twice as strong")
		: FText::Format(LOCTEXT("More", "{0} in the purse, {1} on guard"), FText::AsNumber(Purse.Num()), FText::AsNumber(Came)));
}

void AGloamSideRules::PayOut()
{
	bPaid = true;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector At = Info.CellToWorld(Info.Start);
	for (const EGloamRarity Grade : Purse) { FGloamExtrasHand::DropExact(*Mode, At, Grade); }
	FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 5 * Purse.Num() + Info.Floor / 2, At);
	for (FSpot& Spot : Spots)
	{
		if (Spot.What == EGloamSideMark::Chest && Spot.Group >= 0 && Spot.State == 0 && Spot.Thing.IsValid()) { Spot.Thing->SetReady(false); Spot.Thing->SetLight(FLinearColor::White, 0.f); }
	}
	if (UGloamFx* Fx = GetFx())
	{
		Fx->CueUi(EGloamCue::ContractDone);
		Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 80.0), FVector::UpVector, 60, 420.f, 0.6f, 1.4f, GloamSideRulesLocal::Amber);
	}
	Tell(LOCTEXT("Paid", "The account is closed. All of it is yours"));
	PrizeTaken();
}

void AGloamSideRules::TickCounting(float DeltaTime, AGloamWizard& Wizard)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (!bPaid && Purse.Num() > 0 && FVector::DistSquared2D(Wizard.GetActorLocation(), Info.CellToWorld(Info.Start)) < FMath::Square(230.0)) { PayOut(); }
}

// ---------------------------------------------------------------- Drowned Stair

void AGloamSideRules::TickStair(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	const FVector Here = Wizard.GetActorLocation();
	const bool bAir = NearSpot(EGloamSideMark::AirBell, Here, BellReach) != nullptr;
	const float Was = Gauge;
	Gauge = FMath::Clamp(Gauge + (bAir ? BreathGain : -1.f / GloamSidePlans::BreathSeconds) * DeltaTime, 0.f, 1.f);
	GloamHeroBonds::Slow(Wizard, 0.10f, 0.2f);
	UGloamFx* Fx = GetFx();
	if (Fx && bAir && Was < 1.f && Gauge >= 1.f) { Fx->Cue(EGloamCue::AirBell, Here); }

	// Water carries: a dodge goes on for half its length once it has ended.
	const bool bNow = FGloamExtrasHand::InDodge(Wizard);
	if (bNow) { KickWay = Wizard.GetVelocity().GetSafeNormal2D(); }
	else if (bInDodge && !KickWay.IsNearlyZero())
	{
		Wizard.Rush(KickWay, GloamFeel::DodgeLength * 0.5f, 0.2f, true);
		if (Fx) { Fx->Motes(EGloamMote::Bubble, Here, -KickWay, 14, 160.f, 0.5f); }
	}
	bInDodge = bNow;

	MoteClock -= DeltaTime;
	if (MoteClock <= 0.f && Fx)
	{
		MoteClock = Gauge < 0.25f ? 0.18f : 0.45f;
		Fx->Motes(EGloamMote::Bubble, Here + FVector(0.0, 0.0, 60.0), FVector::UpVector, 2, 110.f, 0.3f);
		for (const FSpot& Bell : Spots) { if (Bell.What == EGloamSideMark::AirBell && FVector::DistSquared2D(Bell.At, Here) < FMath::Square(1600.0)) { Fx->Motes(EGloamMote::Bubble, Bell.At, FVector::UpVector, 3, 140.f, 0.5f); } }
	}
	if (Gauge < 0.25f && !bLowSaid) { bLowSaid = true; Tell(LOCTEXT("Air", "Air. To the nearest bell"), Cold); }
	if (Gauge > 0.6f) { bLowSaid = false; }
	Beat -= DeltaTime;
	if (Gauge <= 0.f && Beat <= 0.f) { Beat = 1.f; Drain(Wizard, BreathDrain, EGloamElement::Brine); }
}

// ---------------------------------------------------------------- Upside Hall

void AGloamSideRules::TickUpside(float DeltaTime, AGloamWizard& Wizard)
{
	const float Left = GloamSidePlans::SwapSeconds - FMath::Fmod(Clock, GloamSidePlans::SwapSeconds);
	UGloamFx* Fx = GetFx();
	const int32 Due = Left <= 5.f ? 5 - FMath::FloorToInt32(Left) : 0;      // five strokes, one a second
	if (Due > Strokes)
	{
		Strokes = Due;
		if (Fx) { Fx->Cue(EGloamCue::Bell, Wizard.GetActorLocation(), 0.8f + 0.06f * Due); }
		if (Fx && Due == 1)
		{
			// Those that will shut are marked on the floor for as long as the strokes last.
			for (const FBarrier& Barrier : Barriers) { if (!Barrier.bShut) { const FVector Across(-Barrier.Way.Y, Barrier.Way.X, 0.0); Fx->WarnLine(Barrier.At - Across * 200.0, Barrier.At + Across * 200.0, 90.f, 5.f); } }
		}
	}
	const int32 Phase = FMath::FloorToInt32(Clock / GloamSidePlans::SwapSeconds) % 2;
	if (Phase == PhaseNow) { return; }
	PhaseNow = Phase;
	Strokes = 0;
	for (FBarrier& Barrier : Barriers) { SetBarrier(Barrier, Barrier.Phase == PhaseNow); }
	FGloamExtrasHand::Flowed(*Mode);
	Wizard.Shake(0.35f);
	if (Fx) { Fx->Cue(EGloamCue::DoorGrind, Wizard.GetActorLocation(), 0.8f); }
}

// ---------------------------------------------------------------- Old Floor

void AGloamSideRules::TickOld(float DeltaTime, AGloamWizard& Wizard)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (!bStarted)
	{
		TArray<FIntPoint> All;
		for (int32 Index = 0; Index < Info.Cells.Num(); ++Index) { All.Add(FIntPoint(Index % FMath::Max(1, Info.Width), Index / FMath::Max(1, Info.Width))); }
		FGloamExtrasHand::ShowCells(*Mode, All);            // he knows his way about here
	}
	MoteClock -= DeltaTime;
	if (MoteClock > 0.f) { return; }
	MoteClock = 0.35f;
	if (UGloamFx* Fx = GetFx())
	{
		const FVector At = Wizard.GetActorLocation() + FVector(FMath::FRandRange(-900.f, 900.f), FMath::FRandRange(-900.f, 900.f), 160.0);
		Fx->Motes(FMath::RandBool() ? EGloamMote::Spore : EGloamMote::Leaf, At, FVector(0.3, 0.2, -1.0), 3, 50.f, 0.8f, 1.1f, FLinearColor(0.5f, 0.9f, 0.45f));
	}
}

// ---------------------------------------------------------------- Beast Market. Cage: State 0 shut, 1 open, 2 its beast is dead; Extra: share of its health the hero took; Clock: its health last seen

void AGloamSideRules::OpenCage(FSpot& Spot, bool bAlone)
{
	AGloamFoe* Beast = Spot.Beast.Get();
	if (Spot.State != 0 || !Beast) { return; }
	Spot.State = 1;
	Spot.Clock = Beast->HealthFraction();
	Spot.Extra = bAlone ? 1.f : 0.f;                        // a fight man against beast is always the hero's
	for (UBoxComponent* Block : Spot.Blocks) { SetBlock(Block, false); }
	if (Spot.Seat) { Spot.Seat->SetVisibility(false, true); }
	if (Spot.Thing.IsValid()) { Spot.Thing->SetReady(false); }
	// Its cell counts as built up: it starts one step in front of the cage.
	FVector Out;
	const FVector Middle = Mode->GetFloorInfo().CellToWorld(FIntPoint(Spot.Cell.X, Spot.Cell.Y + 1));
	if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(Middle, Beast->GetSimpleCollisionRadius() + 8.f, Out)) { Out.Z = Beast->GetActorLocation().Z; Beast->TeleportTo(Out, Beast->GetActorRotation(), false, true); }
	Beast->Rouse(true);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::DoorGrind, Spot.At, 1.3f);
		Fx->Motes(EGloamMote::Dust, Spot.At, FVector::UpVector, 26, 240.f, 0.9f, 1.4f);
	}
}

void AGloamSideRules::BeastFell(AGloamCreature* Who, AActor* Causer)
{
	FSpot* Spot = Spots.FindByPredicate([Who](const FSpot& One) { return One.What == EGloamSideMark::Cage && One.Beast.Get() == Who; });
	if (!Spot || Spot->State == 2 || !Who) { return; }
	if (!bMyBlow) { Spot->Extra += Spot->Clock; }
	Spot->State = 2;
	const AGloamFoe* Beast = Spot->Beast.Get();
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Beast) { return; }
	// Whoever only watched gets half of what he would have learnt, and nothing to carry away.
	const bool bEarned = Spot->Extra >= 1.f / 3.f;
	Hero->AddXp(GloamRules::Foe(Beast->GetKind()).Xp * GloamRules::FoeXpScale(Mode->GetFloorInfo().Floor) * 4.f * (bEarned ? 1.f : 0.5f));
	if (bEarned) { FGloamExtrasHand::DropLoot(*Mode, Who->GetActorLocation(), 2, 0.5f, EGloamRarity::Etched); }
	else { Tell(LOCTEXT("Watched", "You only watched: half of what there was to learn, and no spoils")); }
}

void AGloamSideRules::TickMarket(float DeltaTime, AGloamWizard& Wizard)
{
	if (!bStarted)
	{
		for (FSpot& Spot : Spots)
		{
			if (Spot.What != EGloamSideMark::Cage) { continue; }
			AGloamFoe* Beast = FGloamExtrasHand::Elite(*Mode, Spot.At, false, true, true);       // paid by hand, see BeastFell
			Spot.Beast = Beast;
			if (!Beast) { Spot.State = 2; if (Spot.Thing.IsValid()) { Spot.Thing->SetReady(false); } continue; }
			Beast->OnFallen.AddUObject(this, &AGloamSideRules::BeastFell);
			if (Spot.Thing.IsValid()) { Spot.Thing->SetVerb(FText::Format(LOCTEXT("OpenBeast", "Open the cage: {0}"), Beast->GetFoeName())); }
		}
		// Nothing would come, so nothing may bar the way.
		if (!Spots.ContainsByPredicate([](const FSpot& Spot) { return Spot.What == EGloamSideMark::Cage && Spot.State == 0; })) { bPaid = true; }
	}

	int32 Free = 0;
	int32 Dead = 0;
	TArray<FSpot*> Fighters;
	for (FSpot& Spot : Spots)
	{
		if (Spot.What != EGloamSideMark::Cage) { continue; }
		AGloamFoe* Beast = Spot.Beast.Get();
		if (Spot.State == 0 && Beast)
		{
			if (Beast->IsAwake()) { Beast->Doze(false); }   // it may rage as it likes behind its bars
			if (Beast->HealthFraction() < 1.f) { Beast->Heal(Beast->GetMaxHealth()); }       // nobody is worn down through the bars
			if (FVector::DistSquared2D(Beast->GetActorLocation(), Spot.At) > FMath::Square(120.0)) { Beast->SetActorLocation(FVector(Spot.At.X, Spot.At.Y, Beast->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics); }
		}
		else if (Spot.State == 1 && !Beast) { Spot.State = 2; }
		if (Spot.State == 1)
		{
			++Free;
			const float Now = Beast->HealthFraction();
			if (Now < Spot.Clock) { Spot.Extra += Spot.Clock - Now; }
			Spot.Clock = Now;
			Fighters.Add(&Spot);
		}
		Dead += Spot.State == 2 ? 1 : 0;
	}

	if (bDuel && Fighters.Num() == 2)
	{
		Beat -= DeltaTime;
		if (Beat <= 0.f)
		{
			Beat = 0.9f;
			AGloamFoe* A = Fighters[0]->Beast.Get();
			AGloamFoe* B = Fighters[1]->Beast.Get();
			A->DrawTo(B, 1.6f);
			B->DrawTo(A, 1.6f);
			if (FVector::Dist2D(A->GetActorLocation(), B->GetActorLocation()) < A->GetSimpleCollisionRadius() + B->GetSimpleCollisionRadius() + 260.f)
			{
				// Their own blows only hurt the hero's side, so what they do to each other is done here.
				TGuardValue<bool> Mine(bMyBlow, true);
				Strike(*A, FMath::FRandRange(0.03f, 0.075f), EGloamElement::Force, B->GetActorLocation(), 160.f);
				if (A->IsUp()) { Fighters[0]->Clock = A->HealthFraction(); }
				if (A->IsUp() && B->IsUp()) { Strike(*B, FMath::FRandRange(0.03f, 0.075f), EGloamElement::Force, A->GetActorLocation(), 160.f); }
				if (B->IsUp()) { Fighters[1]->Clock = B->HealthFraction(); }
				if (UGloamFx* Fx = GetFx()) { Fx->Sparks((A->GetActorLocation() + B->GetActorLocation()) * 0.5, FVector::UpVector, 14, EGloamElement::Force); }
			}
		}
	}
	else if (bDuel && Fighters.Num() < 2) { bDuel = false; }

	if (!bPrizeTaken && Barriers.Num() > 0 && Barriers[0].bShut && ((Dead > 0 && Free == 0) || bPaid))
	{
		for (FBarrier& Barrier : Barriers) { SetBarrier(Barrier, false); }
		FGloamExtrasHand::Flowed(*Mode);
		if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::DoorGrind, Barriers[0].At); }
		Tell(LOCTEXT("Won", "The gate to the prize is open. Another cage is another fight"));
	}
}

// ---------------------------------------------------------------- Quiet Ward

void AGloamSideRules::AddNoise(float Amount, const AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	if (bAllUp) { return; }
	const float Was = Gauge;
	Gauge = FMath::Clamp(Gauge + Amount, 0.f, 1.f);
	UGloamFx* Fx = GetFx();
	if (Gauge >= 1.f)
	{
		bAllUp = true;
		for (AGloamFoe* Foe : Up()) { Foe->Rouse(false); }
		if (Fx) { Fx->Cue(EGloamCue::DeepToll, Wizard.GetActorLocation(), 1.3f); }
		Tell(LOCTEXT("AllUp", "The whole ward is awake"));
		return;
	}
	if (Was < NoiseHalf && Gauge >= NoiseHalf)
	{
		AGloamFoe* Nearest = nullptr;
		double Best = UE_BIG_NUMBER;
		for (AGloamFoe* Foe : Up())
		{
			const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Wizard.GetActorLocation());
			if (!Foe->IsAwake() && Far < Best) { Best = Far; Nearest = Foe; }
		}
		if (Nearest) { Nearest->Rouse(false); FGloamFoeHand::Hush(*Nearest); }
		Tell(LOCTEXT("Stirs", "Somebody stirs. Softly"));
	}
}

void AGloamSideRules::TickWard(float DeltaTime, AGloamWizard& Wizard)
{
	if (!bStarted) { FGloamExtrasHand::SetHearing(*Mode, 0.15f); }       // his mere presence wakes nobody
	Beat = FMath::Max(0.f, Beat - DeltaTime);
	if (bAllUp) { return; }
	const bool bNow = FGloamExtrasHand::IsStriking(Wizard);
	if (bNow && !bStriking) { AddNoise(0.12f, Wizard); }
	bStriking = bNow;
	const bool bRolls = FGloamExtrasHand::Dodges(Wizard);
	if (bRolls && !bInDodge) { AddNoise(0.10f, Wizard); }
	bInDodge = bRolls;

	bool bLoud = false;
	const bool bRuns = Wizard.GetVelocity().Size2D() > 300.0;
	for (AGloamFoe* Foe : Up())
	{
		if (Foe->IsAwake()) { FGloamFoeHand::Hush(*Foe); }  // one that is up does not wake the others: only noise does
		else if (bRuns && FVector::DistSquared2D(Foe->GetActorLocation(), Wizard.GetActorLocation()) < FMath::Square(340.0)) { bLoud = true; }
	}
	if (bLoud) { AddNoise(0.14f * DeltaTime, Wizard); }
	else { Gauge = FMath::Max(0.f, Gauge - 0.08f * DeltaTime); }
}

// ---------------------------------------------------------------- Sluice

void AGloamSideRules::OrderWater()
{
	const TArray<float> Fresh = GloamSidePlans::WaterAt(Plan, bBolt);
	if (WaterTimes.Num() != Fresh.Num()) { WaterTimes = Fresh; }
	// A bolt drawn late lets the water through as well, but never where it would have been already.
	else { for (int32 Index = 0; Index < Fresh.Num(); ++Index) { if (WaterTimes[Index] > Lifted) { WaterTimes[Index] = FMath::Min(WaterTimes[Index], FMath::Max(Fresh[Index], Lifted + 0.6f)); } } }
	WaterOrder.Reset();
	for (int32 Index = 0; Index < WaterTimes.Num(); ++Index) { if (WaterTimes[Index] < 1.e8f && WaterTimes[Index] > Lifted) { WaterOrder.Add(Index); } }
	WaterOrder.Sort([this](int32 A, int32 B) { return WaterTimes[A] < WaterTimes[B]; });
	WaterDone = 0;
}

void AGloamSideRules::TickSluice(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	if (Lifted < 0.f) { return; }
	Lifted += DeltaTime;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	UGloamAssets* Assets = UGloamAssets::Get(this);
	UGloamFx* Fx = GetFx();
	while (WaterDone < WaterOrder.Num() && WaterTimes[WaterOrder[WaterDone]] <= Lifted)
	{
		const int32 Index = WaterOrder[WaterDone++];
		const FVector At = Info.CellToWorld(FIntPoint(Index % Info.Width, Index / Info.Width)) + FVector(0.0, 0.0, 5.0);          // a film over the stones: higher, and its edge hovers
		if (WaterSet && Assets) { WaterSet->AddInstance(Assets->Find(TEXT("SM_Side_Water")).Fix * FTransform(At)); }
		if (Fx && FVector::DistSquared2D(At, Wizard.GetActorLocation()) < FMath::Square(1900.0)) { Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 10, 260.f, 0.7f, 1.2f); }
	}
	const int32 Mine = Info.ToIndex(Info.WorldToCell(Wizard.GetActorLocation()));
	Beat -= DeltaTime;
	if (!WaterTimes.IsValidIndex(Mine) || WaterTimes[Mine] > Lifted) { return; }
	GloamHeroBonds::Slow(Wizard, 0.35f, 0.25f);
	if (Beat <= 0.f) { Beat = 0.5f; Drain(Wizard, WaterDrain * 0.5f, EGloamElement::Brine); }
}

// ---------------------------------------------------------------- Glass Nave

void AGloamSideRules::SetPane(int32 Index, uint8 State)
{
	if (!PaneState.IsValidIndex(Index) || PaneState[Index] == State) { return; }
	PaneState[Index] = State;
	const FVector At = Mode->GetFloorInfo().CellToWorld(Plan.Panes[Index]);
	const FTransform Away(FQuat::Identity, At - FVector(0.0, 0.0, 400.0), FVector(0.001));
	// Broken: a dark square lies over the tile. A real hole would need another floor builder.
	if (PaneSet) { PaneSet->UpdateInstanceTransform(Index, State == 2 ? Away : PaneFix * FTransform(At + FVector(0.0, 0.0, 6.0)), false, true, true); }
	if (HoleSet) { HoleSet->UpdateInstanceTransform(Index, State == 2 ? HoleFix * FTransform(At + FVector(0.0, 0.0, 4.0)) : Away, false, true, true); }
}

void AGloamSideRules::TickNave(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(*Mode);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	if (!bStarted) { GridBefore = Grid.Save(); FirmPlace = Info.CellToWorld(Info.Start); }
	UGloamFx* Fx = GetFx();
	const FIntPoint Here = Info.WorldToCell(Wizard.GetActorLocation());
	const bool bDodges = FGloamExtrasHand::Dodges(Wizard);
	const int32* Mine = PaneOf.Find(Here);
	if (!Mine && Info.IsOpen(Here)) { FirmPlace = Info.CellToWorld(Here); }

	const auto Step = [&](int32 Index)
	{
		if (PaneState[Index] != 0) { return; }
		SetPane(Index, 1);
		PaneClock[Index] = PaneHolds;
		if (!Fx) { return; }
		const FVector At = Info.CellToWorld(Plan.Panes[Index]);
		Fx->WarnCircle(At, 185.f, PaneHolds);
		Fx->Cue(EGloamCue::IceCrack, At, 1.f + FMath::FRandRange(-0.1f, 0.1f));
		Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 6, 120.f, 0.9f);
	};
	if (Mine && !bDodges) { Step(*Mine); }
	const TArray<AGloamFoe*> Everybody = Up();
	for (const AGloamFoe* Foe : Everybody) { if (Foe->IsAwake()) { if (const int32* Theirs = PaneOf.Find(Info.WorldToCell(Foe->GetActorLocation()))) { Step(*Theirs); } } }

	bool bChanged = false;
	for (int32 Index = 0; Index < PaneState.Num(); ++Index)
	{
		if (PaneState[Index] == 0) { continue; }
		PaneClock[Index] -= DeltaTime;
		if (PaneClock[Index] > 0.f) { continue; }
		bChanged = true;
		if (PaneState[Index] == 2) { SetPane(Index, 0); continue; }
		SetPane(Index, 2);
		PaneClock[Index] = PaneGone;
		const FVector At = Info.CellToWorld(Plan.Panes[Index]);
		if (Fx)
		{
			Fx->Cue(EGloamCue::SmashGlass, At);
			Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 24, 260.f, 0.9f, 1.f, Cold);
		}
	}
	if (bChanged)
	{
		Grid.Restore(GridBefore);
		for (int32 Index = 0; Index < PaneState.Num(); ++Index) { if (PaneState[Index] == 2) { Grid.BlockCell(Plan.Panes[Index]); } }
		FGloamExtrasHand::Flowed(*Mode);
	}

	// Whoever stands where none is any more. A dodge goes over it.
	if (Mine && PaneState[*Mine] == 2 && !bDodges)
	{
		if (Fx) { Fx->Motes(EGloamMote::Splash, Wizard.GetActorLocation(), FVector::UpVector, 40, 420.f, 0.5f, 1.4f); }
		Wizard.SetActorLocation(FVector(FirmPlace.X, FirmPlace.Y, Wizard.GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		Wizard.GetCharacterMovement()->StopMovementImmediately();
		Wizard.Shake(0.5f);
		Drain(Wizard, PaneHarm, EGloamElement::Brine);
	}
	for (AGloamFoe* Foe : Everybody)
	{
		const int32* Theirs = Foe->IsUp() ? PaneOf.Find(Info.WorldToCell(Foe->GetActorLocation())) : nullptr;
		if (!Theirs || PaneState[*Theirs] != 2) { continue; }
		FVector Bank;
		if (Fx) { Fx->Motes(EGloamMote::Splash, Foe->GetActorLocation(), FVector::UpVector, 24, 380.f, 0.5f, 1.2f); }
		if (Grid.FindFreeNear(Foe->GetActorLocation(), Foe->GetSimpleCollisionRadius() + 6.f, Bank)) { Bank.Z = Foe->GetActorLocation().Z; Foe->TeleportTo(Bank, Foe->GetActorRotation(), false, true); }
		Strike(*Foe, 0.4f, EGloamElement::Brine, Foe->GetActorLocation(), 0.f);
	}
}

// ---------------------------------------------------------------- Stamping Hall. Press: State 0 waits, 1 falls, 2 lies; Clock: seconds until it lands or rises

void AGloamSideRules::Slam(FSpot& Press)
{
	using namespace GloamSideRulesLocal;
	const float Radius = GloamSidePlans::PressRadius;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::EngineStomp, Press.At);
		Fx->Motes(EGloamMote::Dust, Press.At, FVector::UpVector, 40, 320.f, 1.f, 1.8f);
		Fx->Ring(Press.At, Radius * 1.3f, 0.35f, EGloamElement::Force);
	}
	AGloamWizard* Wizard = GetHero();
	if (Wizard)
	{
		const double Far = FVector::Dist2D(Wizard->GetActorLocation(), Press.At);
		if (Far < 1400.0) { Wizard->Shake(0.3f * (1.f - static_cast<float>(Far) / 1400.f)); }
		if (Far < Radius) { Strike(*Wizard, PressHero, EGloamElement::Force, Press.At, 650.f); }
	}
	for (AGloamFoe* Foe : Up())
	{
		if (FVector::DistSquared2D(Foe->GetActorLocation(), Press.At) < FMath::Square(Radius + Foe->GetSimpleCollisionRadius() * 0.5f)) { Strike(*Foe, PressFoes, EGloamElement::Force, Press.At, 500.f); }
	}
}

void AGloamSideRules::TickStamping(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSideRulesLocal;
	UGloamFx* Fx = GetFx();
	const FVector Here = Wizard.GetActorLocation();
	for (FSpot& Spot : Spots)
	{
		if (Spot.What == EGloamSideMark::PressLever && Spot.Clock > 0.f)
		{
			Spot.Clock -= DeltaTime;
			if (Spot.Clock <= 0.f && Spot.Thing.IsValid()) { Spot.Thing->ShutLid(); Spot.Thing->SetReady(true); }
			continue;
		}
		if (Spot.What != EGloamSideMark::Press || !Spot.Seat) { continue; }
		const float Was = Spot.Clock;
		Spot.Clock -= DeltaTime;
		if (Spot.State == 0 && Spot.Clock <= GloamSidePlans::PressWarn)
		{
			Spot.State = 1;
			Spot.Clock = GloamSidePlans::PressWarn;             // in full, whatever the frame took
			if (Fx && FVector::DistSquared2D(Spot.At, Here) < FMath::Square(2600.0)) { Fx->WarnCircle(Spot.At, GloamSidePlans::PressRadius, GloamSidePlans::PressWarn); Fx->Cue(EGloamCue::HazardWarn, Spot.At); }
		}
		if (Spot.State == 1)
		{
			// It is only to be seen while it falls, or it would hang between the camera and the hall.
			const float Fall = FMath::Clamp(1.f - Spot.Clock / 0.3f, 0.f, 1.f);
			if (Was > 0.3f && Spot.Clock <= 0.3f) { Spot.Seat->SetVisibility(true, true); }
			Spot.Seat->SetRelativeLocation(Spot.At + FVector(0.0, 0.0, 700.0 * (1.0 - Fall * Fall)));
			if (Spot.Clock <= 0.f)
			{
				Spot.State = 2;
				Spot.Clock = 1.1f;
				Slam(Spot);
			}
		}
		else if (Spot.State == 2)
		{
			const float Rise = FMath::Clamp(1.f - Spot.Clock / 0.6f, 0.f, 1.f);
			Spot.Seat->SetRelativeLocation(Spot.At + FVector(0.0, 0.0, 700.0 * Rise * Rise));
			if (Spot.Clock <= 0.f)
			{
				Spot.State = 0;
				Spot.Clock = PressEvery - 1.1f;
				Spot.Seat->SetVisibility(false, true);
			}
		}
	}
}

// ---------------------------------------------------------------- For the screen

FText AGloamSideRules::Line() const
{
	using namespace GloamSideRulesLocal;
	if (Plan.Kind == EGloamSideKind::Sluice && Lifted >= 0.f) { return LOCTEXT("LineOut", "Out, before the water"); }
	if (bPrizeTaken) { return LOCTEXT("LineBack", "Take what is yours and go back"); }
	switch (Plan.Kind)
	{
	case EGloamSideKind::ColdCellar:    return Gauge <= 0.f ? LOCTEXT("LineFrozen", "Freezing. Find a fire") : LOCTEXT("LineWarm", "Warmth");
	case EGloamSideKind::FerrymansCut:
		if (bLanded) { return LOCTEXT("LineLanded", "The prize is at the end of the quay"); }
		if (Ride < 0.f) { return LOCTEXT("LineWheel", "Cast off at the wheel"); }
		if (Signs > Forks) { return FText::Format(LOCTEXT("LineFork", "In {0}: {1} | {2}"), Seconds(FirstFork + Forks * ArmSeconds - Ride), FText::FromString(GloamSidePlans::ArmName(Plan.Arms[Forks * 2])), FText::FromString(GloamSidePlans::ArmName(Plan.Arms[Forks * 2 + 1]))); }
		return FText::Format(LOCTEXT("LineRide", "Forks taken: {0} of 3"), FText::AsNumber(Forks));
	case EGloamSideKind::LampCell:      return bCarried ? LOCTEXT("LineCarried", "Set the lamp down where you want to fight") : LOCTEXT("LineLamp", "They are weak in the light of the lamp");
	case EGloamSideKind::CountingHouse: return Purse.Num() == 0 ? LOCTEXT("LineEmpty", "Open a chest") : FText::Format(LOCTEXT("LinePurse", "In the purse: {0}. Walk out to keep it"), FText::AsNumber(Purse.Num()));
	case EGloamSideKind::DrownedStair:  return Gauge <= 0.f ? LOCTEXT("LineDrown", "Air, now") : LOCTEXT("LineBreath", "Breath");
	case EGloamSideKind::UpsideHall:    return FText::Format(LOCTEXT("LineSwap", "The walls change in {0}"), Seconds(GloamSidePlans::SwapSeconds - FMath::Fmod(Clock, GloamSidePlans::SwapSeconds)));
	case EGloamSideKind::OldFloor:      return LOCTEXT("LineOld", "Fetch the chest that was left");
	case EGloamSideKind::BeastMarket:   return Barriers.Num() > 0 && !Barriers[0].bShut ? LOCTEXT("LineWon", "The prize is free") : LOCTEXT("LineCages", "Open one cage, or two with the lever");
	case EGloamSideKind::QuietWard:     return bAllUp ? LOCTEXT("LineUp", "They are all awake") : LOCTEXT("LineNoise", "Noise");
	case EGloamSideKind::Sluice:        return LOCTEXT("LineSluice", "Look for a short way before you lift the prize");
	case EGloamSideKind::GlassNave:     return LOCTEXT("LineGlass", "Do not stand still on the glass");
	case EGloamSideKind::StampingHall:  return LOCTEXT("LinePress", "Lure them under the presses");
	default:                            return FText::GetEmpty();
	}
}

float AGloamSideRules::Bar() const
{
	using namespace GloamSideRulesLocal;
	switch (Plan.Kind)
	{
	case EGloamSideKind::ColdCellar:
	case EGloamSideKind::DrownedStair:
	case EGloamSideKind::QuietWard:    return Gauge;
	case EGloamSideKind::FerrymansCut: return Ride >= 0.f && !bLanded ? FMath::Clamp(Ride / (FirstFork + 3.f * ArmSeconds + SignLead), 0.f, 1.f) : -1.f;
	case EGloamSideKind::UpsideHall:   return FMath::Fmod(Clock, GloamSidePlans::SwapSeconds) / GloamSidePlans::SwapSeconds;
	default:                           return -1.f;
	}
}

void AGloamSideRules::AddMarks(TArray<FVector>& Out) const
{
	if (!Mode) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const FSpot& Spot : Spots)
	{
		const bool bSeen = Info.Seen.IsValidIndex(Info.ToIndex(Spot.Cell)) && Info.Seen[Info.ToIndex(Spot.Cell)];
		const bool bShown = (Spot.What == EGloamSideMark::Fire && Spot.State == 0) || Spot.What == EGloamSideMark::AirBell || (Spot.What == EGloamSideMark::Prize && !bPrizeTaken && Plan.Kind != EGloamSideKind::CountingHouse);
		if (bSeen && bShown) { Out.Add(Spot.At); }
	}
	if (bPrizeTaken || Purse.Num() > 0) { Out.Add(Info.CellToWorld(Info.Start)); }
}

#undef LOCTEXT_NAMESPACE
