#include "World/GloamFallingFloor.h"

#include "Gloamdelve.h"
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
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Foes/GloamFoeTools.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamCritters.h"
#include "World/GloamFallTools.h"
#include "World/GloamFloorParts.h"
#include "World/GloamPlants.h"
#include "World/GloamRoomGround.h"

#define LOCTEXT_NAMESPACE "GloamFallingFloor"

namespace GloamFallingFloorLocal
{
	constexpr float Pull = 1500.f;                      // cm a second, a second
	constexpr float Sinks = 1.25f;                      // seconds until a cell is out of sight
	constexpr float ShowEvery = 1.f / 40.f;
	constexpr float SweepEvery = 0.2f;
	constexpr float Seen = 2600.f;                      // cm: dust and noise further away than this is for nobody
	constexpr float SettlesAt = GloamFallingPlan::Grace - GloamFallingPlan::Shake - 0.5f;       // his pace is measured until here
	constexpr float SafeLead = 5.f;                     // seconds a hero has at least when the floor is opened again
	constexpr float HeapReach = 250.f;
	constexpr int32 DiceOfGuards = 110;                 // EWho::Journey; 100 and 101 are the course

	// One cell is left within its shaking, by whoever looks up first and then walks.
	static_assert(GloamFallingPlan::Shake >= GloamFair::Needs(GloamConst::CellSize), "a cell falls too soon");

	const FLinearColor Warn(1.f, 0.36f, 0.22f);

	AGloamFloorBuilder* BuilderOf(const UObject* WorldContext)
	{
		const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
		if (!World) { return nullptr; }
		for (TActorIterator<AGloamFloorBuilder> It(World); It; ++It) { return *It; }
		return nullptr;
	}
}

// It rests there as if it had been dropped there.
void AGloamPickup::WashUp(const FVector& To)
{
	if (IsActorBeingDestroyed()) { return; }
	RestsAt = LaunchedFrom = FVector(To.X, To.Y, 0.0);
	bPulled = false;
	Age = FMath::Max(Age, 1.f);                          // no flight
	SetActorLocation(RestsAt + FVector(0.0, 0.0, Hover));
	if (UGloamFx* Fx = Beam != 0 ? UGloamFx::Get(this) : nullptr) { Fx->MovePool(Beam, RestsAt); }
}

// ---------------------------------------------------------------- Laying it

AGloamFallingFloor::AGloamFallingFloor() { PrimaryActorTick.bCanEverTick = false; }        // the part of the floor steps it

void AGloamFallingFloor::Lay(AGloamGameMode& InMode, const GloamFallingPlan::FPlan& InPlan)
{
	using namespace GloamFallingFloorLocal;
	Mode = &InMode;
	Course = InPlan;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	PlaceOf.Init(INDEX_NONE, Course.Falls.Num());
	for (int32 Index = 0; Index < Course.Falls.Num(); ++Index)
	{
		const float Number = Course.Falls[Index];
		if (Number < 0.f || Number >= GloamFallingPlan::Never) { continue; }
		FFall& One = Falls.AddDefaulted_GetRef();
		One.Cell = FIntPoint(Index % Course.Layout.Width, Index / Course.Layout.Width);
		One.At = Info.CellToWorld(One.Cell);
		One.Falls = Number;
		One.Turn = static_cast<float>((Index * 137) % 360);
	}
	Falls.Sort([](const FFall& A, const FFall& B) { return A.Falls != B.Falls ? A.Falls < B.Falls : (A.Cell.Y != B.Cell.Y ? A.Cell.Y < B.Cell.Y : A.Cell.X < B.Cell.X); });
	for (int32 Index = 0; Index < Falls.Num(); ++Index) { PlaceOf[Falls[Index].Cell.Y * Course.Layout.Width + Falls[Index].Cell.X] = Index; }
	Fresh.Reserve(Falls.Num());
	Gather();

	for (const GloamFallingPlan::FPad& Pad : Course.Pads)
	{
		if (Pad.Prize != GloamFallingPlan::EPrize::Heap) { continue; }
		FHeap& Heap = Heaps.AddDefaulted_GetRef();
		Heap.At = Info.CellToWorld(Pad.Cell);
		Heap.Seat = MakeSeat(nullptr, Heap.At, 30.f, FVector(3.2));
		MakeBody(Heap.Seat, TEXT("SM_LootFilings"));
		Heap.Light = MakeLight(nullptr, Heap.At + FVector(0.0, 0.0, 120.0), FLinearColor(1.f, 0.66f, 0.26f), 26.f, 620.f);
	}

	// Small animals and plants have homes of their own on the cells and would stay in the air.
	for (TActorIterator<AGloamCritters> It(GetWorld()); It; ++It) { It->Destroy(); }
	for (TActorIterator<AGloamPlants> It(GetWorld()); It; ++It) { It->Destroy(); }
	for (TActorIterator<AGloamRoomGround> It(GetWorld()); It; ++It) { It->Destroy(); }
}

// The builder has put everything into sheets of instances. Each instance belongs to the cell it lies on or leans over; a post between
// cells goes with the last of them.
void AGloamFallingFloor::Gather()
{
	using namespace GloamFallingFloorLocal;
	AGloamFloorBuilder* Builder = BuilderOf(this);
	if (!Builder) { return; }
	struct FOwned { int32 Fall; FBit Bit; };
	TArray<FOwned> Owned;
	TArray<UInstancedStaticMeshComponent*> Found;
	Builder->GetComponents(Found);
	for (UInstancedStaticMeshComponent* Set : Found)
	{
		if (!Set) { continue; }
		const int32 Before = Owned.Num();
		for (int32 Index = 0; Index < Set->GetInstanceCount(); ++Index)
		{
			FTransform At;
			// Sheets of deep water lie under many cells at once. They stay.
			if (!Set->GetInstanceTransform(Index, At, true) || At.GetScale3D().GetAbsMax() > 8.0) { continue; }
			const int32 Fall = FallAt(At.GetLocation());
			if (Fall != INDEX_NONE) { Owned.Add({ Fall, { Sheets.Num(), Index, At } }); }
		}
		if (Owned.Num() == Before) { continue; }
		Sheets.Add(Set);
		if (Set->Mobility != EComponentMobility::Movable) { Set->SetMobility(EComponentMobility::Movable); }
	}
	Owned.StableSort([](const FOwned& A, const FOwned& B) { return A.Fall < B.Fall; });
	Bits.Reserve(Owned.Num());
	for (const FOwned& One : Owned)
	{
		FFall& Fall = Falls[One.Fall];
		if (Fall.Count++ == 0) { Fall.First = Bits.Num(); }
		Bits.Add(One.Bit);
	}

	TArray<UPointLightComponent*> Lights;
	Builder->GetComponents(Lights);
	for (UPointLightComponent* Light : Lights)
	{
		const int32 Fall = Light && Light->GetComponentLocation().Z > 0.0 && Light->GetComponentLocation().Z < 400.0 ? FallAt(Light->GetComponentLocation()) : INDEX_NONE;
		if (Fall != INDEX_NONE) { Lamps.Add({ Light, Fall }); }
	}
	Lamps.Sort([](const FLamp& A, const FLamp& B) { return A.Fall < B.Fall; });
}

int32 AGloamFallingFloor::FallAt(const FVector& At) const
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FIntPoint Cell = Info.WorldToCell(At);
	int32 Best = INDEX_NONE;
	for (int32 DY = -1; DY <= 1; ++DY)
	{
		for (int32 DX = -1; DX <= 1; ++DX)
		{
			const FIntPoint Here = Cell + FIntPoint(DX, DY);
			const float Number = Course.FallOf(Here);
			if (Number < 0.f) { continue; }
			const FVector Off = At - Info.CellToWorld(Here);
			if (FMath::Max(FMath::Abs(Off.X), FMath::Abs(Off.Y)) > GloamConst::CellSize * 0.5 + 45.0) { continue; }
			if (Number >= GloamFallingPlan::Never) { return INDEX_NONE; }                // it stands on what stays
			Best = FMath::Max(Best, PlaceOf[Here.Y * Course.Layout.Width + Here.X]);
		}
	}
	return Best;
}

bool AGloamFallingFloor::IsGone(const FVector& At) const
{
	const FIntPoint Cell = Mode->GetFloorInfo().WorldToCell(At);
	if (!Course.Layout.InGrid(Cell)) { return false; }
	const int32 Place = PlaceOf[Cell.Y * Course.Layout.Width + Cell.X];
	return Place != INDEX_NONE && Place < NextFall;
}

float AGloamFallingFloor::Lead(const AGloamWizard& Hero) const
{
	const float Number = Course.FallOf(Mode->GetFloorInfo().WorldToCell(Hero.GetActorLocation()));
	return Number < 0.f ? 0.f : Number >= GloamFallingPlan::Never ? 999.f : (Number - Edge()) / GloamFallingPlan::Rate(Pace);
}

// ---------------------------------------------------------------- The hero stands there

void AGloamFallingFloor::Begin()
{
	using namespace GloamFallingFloorLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	TArray<FIntPoint> All;
	for (const FFall& Fall : Falls) { All.Add(Fall.Cell); }
	FGloamExtrasHand::ShowCells(*Mode, All);             // where it forks has to be known before one runs
	bGoes = true;

	if (FGloamExtrasHand::IsReopening(*Mode))
	{
		// What had fallen is gone at once, and nobody begins in the middle of a fall.
		while (NextFall < Falls.Num() && Falls[NextFall].Falls <= Edge())
		{
			Fresh.Add(Falls[NextFall].Cell);
			Move(Falls[NextFall], 0.f, 0.f, 0.f, true);
			++NextFall;
		}
		NextRest = NextShake = NextFall;
		bSaid = NextFall > 0;
		bStill = NextFall >= Falls.Num();
		Shut();
		Sweep();
		AGloamWizard* Hero = GetHero();
		if (Hero && Time > GloamFallingPlan::Grace && Lead(*Hero) < SafeLead)
		{
			GloamFallTools::PutHero(*Mode, *Hero, Info.CellToWorld(GloamFallingPlan::PutAhead(Course, Edge(), Info.WorldToCell(Hero->GetActorLocation()))));
			FGloamExtrasHand::Flowed(*Mode);
		}
		return;
	}

	// Who lives here is put down by hand: a whole floor of foes on a way this narrow would be a wall and no run.
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Journey, DiceOfGuards);
	FRandomStream Dice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Journey, DiceOfGuards + 1);
	const float Whole = static_cast<float>(GloamRules::FoeBudget(Info.Floor));
	for (const GloamFallingPlan::FPad& Pad : Course.Pads)
	{
		if (Pad.Prize == GloamFallingPlan::EPrize::Guarded) { FGloamExtrasHand::Rise(*Mode, { Info.CellToWorld(Pad.Heart) }, Whole * 0.07f, false, 3); }
	}
	TArray<int32> Knots;
	for (int32 Knot = 2; Knot < Course.Knots.Num() - 1; ++Knot) { Knots.Add(Knot); }
	for (int32 Count = 0; Count < 3 && Knots.Num() > 0; ++Count)
	{
		const int32 Pick = Dice.RandRange(0, Knots.Num() - 1);
		FGloamExtrasHand::Rise(*Mode, { Info.CellToWorld(Course.Knots[Knots[Pick]]) }, Whole * 0.05f, false, 3);
		Knots.RemoveAt(Pick);
	}
	if (UGloamUi* Ui = UGloamUi::Get(this))
	{
		Ui->Banner(FText::Format(LOCTEXT("Title", "Floor {0}: the falling floor"), Info.Floor), LOCTEXT("Under", "It will not hold. What lies beside the way costs time"));
	}
}

// ---------------------------------------------------------------- While it is played

void AGloamFallingFloor::Step(float DeltaTime)
{
	using namespace GloamFallingFloorLocal;
	AGloamWizard* Hero = GetHero();
	if (!Mode || !bGoes || !Hero) { return; }

	for (FHeap& Heap : Heaps)
	{
		if (!Heap.bSpent && FVector::DistSquared2D(Heap.At, Hero->GetActorLocation()) < FMath::Square(HeapReach)) { Spill(Heap); }
	}
	if (bStill)
	{
		// The rims went with the rest: nobody walks out over the deep now either, and what is dropped there comes back.
		if ((SweepIn -= DeltaTime) <= 0.f) { SweepIn = SweepEvery; Sweep(); }
		if (!FGloamExtrasHand::Dodges(*Hero) && IsGone(Hero->GetActorLocation())) { Caught(*Hero); }
		return;
	}

	const float Before = Time;
	Time += DeltaTime;
	if (const UCharacterMovementComponent* Legs = Hero->GetCharacterMovement(); Legs && Before < SettlesAt)
	{
		// The best he shows while he looks round: a skill in his hands or a chill must not make the edge slow for good.
		Pace = FMath::Clamp(Before <= 0.f ? Legs->MaxWalkSpeed : FMath::Max(Pace, Legs->MaxWalkSpeed), GloamFallingPlan::LeastPace, GloamFallingPlan::MostPace);
	}

	UGloamFx* Fx = GetFx();
	const FVector Here = Hero->GetActorLocation();
	const float Now = Edge();
	const float Soon = Now + GloamFallingPlan::Shake * GloamFallingPlan::Rate(Pace);
	const int32 Under = [&]() { const FIntPoint Cell = Mode->GetFloorInfo().WorldToCell(Here); return Course.Layout.InGrid(Cell) ? PlaceOf[Cell.Y * Course.Layout.Width + Cell.X] : INDEX_NONE; }();
	SoundIn -= DeltaTime;

	for (; NextShake < Falls.Num() && Falls[NextShake].Falls <= Soon; ++NextShake)
	{
		const FFall& Fall = Falls[NextShake];
		if (!Fx || FVector::DistSquared2D(Fall.At, Here) > FMath::Square(Seen)) { continue; }
		Fx->Motes(EGloamMote::Dust, Fall.At + FVector(0.0, 0.0, 8.0), FVector::UpVector, 5, 90.f, 1.f, 1.1f);
		if (SoundIn <= 0.f) { SoundIn = 0.4f; Fx->Cue(EGloamCue::StoneShake, Fall.At); }
	}
	if (Under != INDEX_NONE && Under < NextShake && Under >= NextFall && Under != WarnedOn)
	{
		// The mark that all dangers have, on the one cell that matters: his.
		WarnedOn = Under;
		if (Fx) { Fx->WarnCircle(Falls[Under].At, GloamConst::CellSize * 0.5f, FMath::Max(0.1f, (Falls[Under].Falls - Now) / GloamFallingPlan::Rate(Pace))); }
	}
	if (!bSaid && NextShake > 0)
	{
		bSaid = true;
		Tell(LOCTEXT("Run", "Run!"), Warn);
		Hero->Shake(0.5f);
	}

	const int32 First = NextFall;
	for (; NextFall < Falls.Num() && Falls[NextFall].Falls <= Now; ++NextFall)
	{
		const FFall& Fall = Falls[NextFall];
		Fresh.Add(Fall.Cell);
		if (!Fx || FVector::DistSquared2D(Fall.At, Here) > FMath::Square(Seen)) { continue; }
		Fx->Motes(EGloamMote::Chip, Fall.At, FVector::UpVector, 6, 220.f, 0.8f, 1.f);
		if (NextFall == First) { Fx->Cue(EGloamCue::StoneDrop, Fall.At, 0.94f + 0.03f * (NextFall % 5)); }
	}
	if (NextFall != First) { Shut(); }

	ShowIn -= DeltaTime;
	if (ShowIn <= 0.f) { ShowIn = ShowEvery; Show(); }
	SweepIn -= DeltaTime;
	if (SweepIn <= 0.f) { SweepIn = SweepEvery; Sweep(); }

	// A dodge carries him over what is gone; when it ends there, he falls.
	if (!FGloamExtrasHand::Dodges(*Hero) && IsGone(Hero->GetActorLocation())) { Caught(*Hero); }

	if (NextRest >= Falls.Num())
	{
		bStill = true;
		Sweep();
		if (Fx) { Fx->Cue(EGloamCue::DeepToll, Here, 0.8f); }
		Tell(LOCTEXT("Holds", "What is left will hold"));
	}
}

void AGloamFallingFloor::Move(const FFall& Fall, float Down, float Tip, float Jolt, bool bGone)
{
	const FVector Middle(Fall.At.X, Fall.At.Y, 0.0);
	const FVector Axis = FRotator(0.f, Fall.Turn, 0.f).Vector();
	const FTransform Away(FQuat::Identity, -Middle);
	const FTransform Back(FQuat(Axis, FMath::DegreesToRadians(static_cast<double>(Tip))), Middle + FVector(0.0, 0.0, Jolt - Down));
	for (int32 Index = Fall.First; Index < Fall.First + Fall.Count; ++Index)
	{
		const FBit& Bit = Bits[Index];
		UInstancedStaticMeshComponent* Set = Sheets[Bit.Set].Get();              // gone when somebody has laid the ground anew
		if (!Set) { continue; }
		const FTransform At = bGone ? FTransform(FQuat::Identity, Bit.At.GetLocation(), FVector::ZeroVector) : Bit.At * Away * Back;
		Set->UpdateInstanceTransform(Bit.Index, At, true, false, false);
	}
}

void AGloamFallingFloor::Show()
{
	using namespace GloamFallingFloorLocal;
	const float PerSecond = GloamFallingPlan::Rate(Pace);
	const float Now = Edge();
	for (int32 Index = NextRest; Index < NextShake; ++Index)
	{
		const FFall& Fall = Falls[Index];
		const float Age = (Now - Fall.Falls) / PerSecond;                        // below zero: it still shakes
		if (Age < 0.f)
		{
			const float Share = FMath::Clamp(1.f + Age / GloamFallingPlan::Shake, 0.f, 1.f);
			const float Swing = FMath::Sin(Time * 47.f + Fall.Turn);
			Move(Fall, 5.f * Share, Swing * 1.1f * Share, Swing * (1.5f + 4.f * Share), false);
		}
		else if (Age < Sinks) { Move(Fall, 5.f + 0.5f * Pull * Age * Age, 38.f * Age, 0.f, false); }
		else { Move(Fall, 0.f, 0.f, 0.f, true); }
	}
	while (NextRest < NextFall && (Now - Falls[NextRest].Falls) / PerSecond >= Sinks) { ++NextRest; }
}

void AGloamFallingFloor::Shut()
{
	if (Fresh.Num() == 0) { return; }
	FGloamExtrasHand::Flow(*Mode).OpenCells(Fresh, EGloamCell::Blocked);         // which shuts them: nobody walks, dashes or looks for a way there
	FGloamFloorInfo& Info = FGloamExtrasHand::Info(*Mode);
	for (const FIntPoint& Cell : Fresh) { if (Info.InGrid(Cell)) { Info.Cells[Info.ToIndex(Cell)] = EGloamCell::Blocked; } }
	Fresh.Reset();
	FGloamExtrasHand::Flowed(*Mode);
	while (Lamps.Num() > 0 && Lamps[0].Fall < NextFall)
	{
		if (UPointLightComponent* Light = Lamps[0].Light.Get()) { Light->SetHiddenInGame(true); }
		Lamps.RemoveAt(0, EAllowShrinking::No);
	}
	for (FHeap& Heap : Heaps)
	{
		if (Heap.bSpent || !IsGone(Heap.At)) { continue; }
		Heap.bSpent = true;
		if (Heap.Seat) { Heap.Seat->SetVisibility(false, true); }
		if (Heap.Light) { Heap.Light->SetVisibility(false); }
	}
}

void AGloamFallingFloor::Sweep()
{
	if (NextFall == 0) { return; }
	// By number: whoever falls may leave somebody behind who joins the list.
	for (int32 Index = 0; Index < Mode->GetFoes().Num(); ++Index)
	{
		AGloamFoe* Foe = Mode->GetFoes()[Index].Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBoss() || !IsGone(Foe->GetActorLocation())) { continue; }
		GloamFallTools::Strike(*Foe, 40.f, EGloamElement::Force, Foe->GetActorLocation(), 0.f, nullptr);
		if (IsValid(Foe) && Foe->IsUp()) { Foe->Destroy(); }                      // something had saved it, but there is nothing to stand on
	}
	AGloamWizard* Hero = GetHero();
	for (int32 Index = 0; Index < AGloamCreature::HeroSide(GetWorld()).Num(); ++Index)
	{
		AGloamCreature* Friend = AGloamCreature::HeroSide(GetWorld())[Index].Get();
		if (!Hero || !Friend || Friend == Hero || !Friend->IsUp() || !IsGone(Friend->GetActorLocation()) || IsGone(Hero->GetActorLocation())) { continue; }
		FVector Beside = Hero->GetActorLocation();
		FGloamExtrasHand::Flow(*Mode).FindFreeNear(Beside + Hero->GetActorForwardVector() * 120.0, 40.f, Beside);
		Friend->SetActorLocation(FVector(Beside.X, Beside.Y, Friend->GetSimpleCollisionHalfHeight() + 3.0), false, nullptr, ETeleportType::TeleportPhysics);
	}
	// What the hero has not picked up is not lost: the deep washes it up by the hatch. A chest he never opened is.
	for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It)
	{
		AGloamUsable* Thing = *It;
		if (Thing->IsActorBeingDestroyed() || !IsGone(Thing->GetActorLocation())) { continue; }
		if (AGloamPickup* Loot = ::Cast<AGloamPickup>(Thing)) { Loot->WashUp(ByTheHatch()); }
		else if (Thing->GetKind() == EGloamUsable::SeaChest) { Thing->Destroy(); }
		else { Thing->SetActorLocation(ByTheHatch()); }
	}
}

FVector AGloamFallingFloor::ByTheHatch()
{
	// Round the hatch in a widening spiral that never leaves the platform.
	const int32 Number = Washed++;
	const double Angle = Number * 2.399963;
	const double Far = 330.0 + (Number * 53) % 440;
	const FVector At = Mode->GetFloorInfo().CellToWorld(Course.Layout.Exit);
	return At + FVector(FMath::Cos(Angle) * Far, FMath::Sin(Angle) * Far, 0.0);
}

void AGloamFallingFloor::Caught(AGloamWizard& Hero)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector From = Hero.GetActorLocation();
	++Times;
	const FVector To = Info.CellToWorld(GloamFallingPlan::PutAhead(Course, Edge(), Info.WorldToCell(From)));
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::Plunge, From);
		Fx->Motes(EGloamMote::Splash, From, FVector::UpVector, 24, 380.f, 0.7f, 1.4f);
		Fx->Ring(To, 260.f, 0.6f, EGloamElement::Brine);
		Fx->Motes(EGloamMote::Splash, To, FVector::UpVector, 18, 260.f, 0.7f, 1.2f);
	}
	GloamFallTools::PutHero(*Mode, Hero, To);                                    // first, so that whoever is saved from death stands on something
	Hero.Shake(0.8f);
	WarnedOn = INDEX_NONE;
	Tell(LOCTEXT("Caught", "The deep has thrown you ahead"), GloamFallingFloorLocal::Warn);
	GloamFallTools::Drain(Hero, GloamFallingPlan::CaughtShare, EGloamElement::Brine);
}

void AGloamFallingFloor::Spill(FHeap& Heap)
{
	Heap.bSpent = true;
	if (Heap.Seat) { Heap.Seat->SetVisibility(false, true); }
	if (Heap.Light) { Heap.Light->SetVisibility(false); }
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Journey, 120 + static_cast<int32>(&Heap - Heaps.GetData()));
	for (int32 Pile = 0; Pile < 6; ++Pile) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 4 + Mode->GetFloorInfo().Floor / 2, Heap.At); }
	FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Mote, 1, Heap.At);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SmashPot, Heap.At, 0.9f);
		Fx->Motes(EGloamMote::Glint, Heap.At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 26, 320.f, 0.8f, 1.f, FLinearColor(1.f, 0.72f, 0.3f));
	}
}

// ---------------------------------------------------------------- What it says, and what is kept

FText AGloamFallingFloor::Line() const
{
	if (!bGoes || bStill) { return FText::GetEmpty(); }
	if (Time < GloamFallingPlan::Grace) { return FText::Format(LOCTEXT("LineLook", "The floor will not hold. Look round: {0}"), FMath::CeilToInt32(GloamFallingPlan::Grace - Time)); }
	const AGloamWizard* Hero = GetHero();
	const float Left = Hero ? Lead(*Hero) : 0.f;
	return Left > 900.f ? LOCTEXT("LineSafe", "Here it holds. The hatch is open") : FText::Format(LOCTEXT("LineRun", "Run for the hatch. The edge is {0} s behind you"), FMath::Max(0, FMath::FloorToInt32(Left)));
}

float AGloamFallingFloor::Bar() const
{
	if (!bGoes || bStill) { return -1.f; }
	if (Time < GloamFallingPlan::Grace) { return 1.f - FMath::Clamp(Time / GloamFallingPlan::Grace, 0.f, 1.f); }
	const AGloamWizard* Hero = GetHero();
	return Hero ? FMath::Clamp(Lead(*Hero) / 20.f, 0.f, 1.f) : 0.f;
}

void AGloamFallingFloor::AddMarks(TArray<FVector>& Out) const
{
	for (const FHeap& Heap : Heaps) { if (!Heap.bSpent) { Out.Add(Heap.At); } }
}

uint32 AGloamFallingFloor::Mark() const
{
	uint32 Spent = 0;
	for (const FHeap& Heap : Heaps) { Spent += Heap.bSpent ? 1 : 0; }
	return 1u + Spent + static_cast<uint32>(Times) * 8u + static_cast<uint32>(FMath::Max(0.f, Edge()) / GloamFallingPlan::Span) * 1024u + (bStill ? 0x100000u : 0u);
}

void AGloamFallingFloor::Write(GloamFloorCodec::FWriter& Out) const
{
	int64 Spent = 0;
	for (int32 Index = 0; Index < Heaps.Num(); ++Index) { Spent |= Heaps[Index].bSpent ? int64(1) << Index : 0; }
	Out.Row();
	Out.Real("Time", Time);
	Out.Real("Pace", Pace);
	Out.Int("Times", Times);
	Out.Int("Spent", Spent);
	Out.Int("Washed", Washed);
}

void AGloamFallingFloor::Read(const GloamFloorCodec::FReader& In)
{
	const GloamFloorCodec::FRow Row = In.Row("PartFalling", 0);
	Time = FMath::Clamp(Row.Real("Time"), 0.f, 3600.f);
	Pace = FMath::Clamp(Row.Real("Pace", GloamFallingPlan::UsualPace), GloamFallingPlan::LeastPace, GloamFallingPlan::MostPace);
	Times = FMath::Clamp(Row.Int32("Times"), 0, 1000);
	Washed = FMath::Clamp(Row.Int32("Washed"), 0, 100000);
	const int64 Spent = Row.Int("Spent");
	for (int32 Index = 0; Index < Heaps.Num(); ++Index)
	{
		FHeap& Heap = Heaps[Index];
		Heap.bSpent = (Spent & (int64(1) << Index)) != 0;
		if (Heap.bSpent && Heap.Seat) { Heap.Seat->SetVisibility(false, true); }
		if (Heap.bSpent && Heap.Light) { Heap.Light->SetVisibility(false); }
	}
}

// ---------------------------------------------------------------- For the console

void AGloamFallingFloor::BringNear(float Seconds)
{
	const AGloamWizard* Hero = GetHero();
	const float Left = Mode && Hero ? Lead(*Hero) : 0.f;
	if (Left < 900.f) { Time += FMath::Max(0.f, Left - Seconds); }
}

bool AGloamFallingFloor::PutAt(int32 Way, bool bRound)
{
	AGloamWizard* Hero = GetHero();
	if (!Mode || !Hero || !Course.Pads.IsValidIndex(Way)) { return false; }
	int32 Fork = 0;
	for (int32 Index = 0; Index < Course.Kinds.Num(); ++Index)
	{
		if (Course.Kinds[Index] != GloamFallingPlan::EWay::Fork || Fork++ != Way) { continue; }
		GloamFallTools::PutHero(*Mode, *Hero, Mode->GetFloorInfo().CellToWorld(bRound ? Course.Pads[Way].Heart : Course.Knots[Index]));
		return true;
	}
	return false;
}

FString AGloamFallingFloor::Report() const
{
	const AGloamWizard* Hero = GetHero();
	return FString::Printf(TEXT("%d cells, %d pieces on them, %.1f s, pace %.0f, edge %.1f of %.0f, %d gone, lead %.1f s, caught %d times, whole course %.0f s%s"), Falls.Num(), Bits.Num(), Time, Pace, Edge(),
		Course.Last, NextFall, Hero && Mode ? Lead(*Hero) : -1.f, Times, GloamFallingPlan::SecondsFor(Course, Pace), Course.bPlain ? TEXT(", the plain one") : TEXT(""));
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamFallingFloorLocal
{
	struct FFallingPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartFalling"; }
		virtual int32 Order() const override { return 50; }                             // the console may turn the floor into this journey: before the others ask
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Falling); }

		virtual bool Make(AGloamGameMode& Mode) override
		{
			Plan = GloamFallingPlan::FPlan();
			FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (GloamFallTools::Forced().bFalling && !Info.bBossFloor && !FGloamExtrasHand::IsReopening(Mode))
			{
				const EGloamWatch Watch = Info.Below.Watch;
				Info.Below = FGloamBelowFacts();
				Info.Below.Watch = Watch;
				Info.Below.Journey = EGloamJourney::Falling;
			}
			if (Info.Below.Journey != EGloamJourney::Falling || Info.bBossFloor) { return false; }
			Plan = GloamFallingPlan::Make(Info.Seed, Info.Floor);
			if (Plan.bPlain) { UE_LOG(LogGloam, Warning, TEXT("Floor %d seed %d: no course was found, using the plain one"), Info.Floor, Info.Seed); }
			FGloamExtrasHand::Layout(Mode) = Plan.Layout;
			Info.Style = Plan.Layout.Style;
			return true;
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!Plan.IsValid()) { return; }
			AGloamFallingFloor* Floor = Mode.GetWorld()->SpawnActor<AGloamFallingFloor>();
			if (!Floor) { return; }
			Floor->Lay(Mode, Plan);
			Now = Floor;
			// A kept floor brings its chests along.
			if (FGloamExtrasHand::IsReopening(Mode)) { return; }
			for (const GloamFallingPlan::FPad& Pad : Plan.Pads)
			{
				if (Pad.Prize == GloamFallingPlan::EPrize::Guarded) { FGloamExtrasHand::PlaceChest(Mode, Mode.GetFloorInfo().CellToWorld(Pad.Cell), 3, EGloamRarity::Etched); }
			}
		}

		virtual void Ready(AGloamGameMode& Mode) override { if (AGloamFallingFloor* Floor = Now.Get()) { Floor->Begin(); } }
		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override { if (AGloamFallingFloor* Floor = Now.Get()) { Floor->Step(DeltaTime); } }
		virtual void Leave(AGloamGameMode& Mode) override { Now.Reset(); }              // the plan stays until Make: a floor may be left between the two
		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override { if (const AGloamFallingFloor* Floor = Now.Get()) { Floor->AddMarks(Out); } }
		virtual FText Line(const AGloamGameMode& Mode) const override { const AGloamFallingFloor* Floor = Now.Get(); return Floor ? Floor->Line() : FText::GetEmpty(); }
		virtual float Bar(const AGloamGameMode& Mode) const override { const AGloamFallingFloor* Floor = Now.Get(); return Floor ? Floor->Bar() : -1.f; }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override { const AGloamFallingFloor* Floor = Now.Get(); return Floor ? Floor->Mark() : 0u; }
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamFallingFloor* Floor = Now.Get()) { Floor->Write(Out); } }
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { if (AGloamFallingFloor* Floor = Now.Get()) { Floor->Read(In); } }

	private:
		GloamFallingPlan::FPlan Plan;
		TWeakObjectPtr<AGloamFallingFloor> Now;
	};
}
static GloamFallingFloorLocal::FFallingPart GloamFallingFloorPart;

#undef LOCTEXT_NAMESPACE
