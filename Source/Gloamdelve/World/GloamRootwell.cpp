#include "GloamRootwell.h"

#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamDoors.h"
#include "GloamFloorParts.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamWaters.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Scene.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamRootwell"

namespace GloamRootwellLocal
{
	TWeakObjectPtr<AGloamRootwell> Live;

	constexpr double Awake = 2600.0;                    // cm: further from the hero than this a door is not dressed up every frame
	constexpr float BlockHigh = 300.f;
	constexpr float BlockThick = 40.f;
	constexpr float PostWide = (GloamRootwell::FrameWide - GloamRootwell::Opening) * 0.5f;
	constexpr float PostAt = (GloamRootwell::FrameWide + GloamRootwell::Opening) * 0.25f;        // from the middle of a frame to the middle of its post
	constexpr float HalfShut = 0.45f;                   // a door that waits for somebody stands like this
	constexpr float LeastLeft = 8.f;                    // on a floor that is opened again nobody is met by a turn at once
	constexpr float CreakEvery = 1.5f;
	const FLinearColor OpenLight(1.f, 0.72f, 0.38f);
	const FLinearColor ShutLight(0.42f, 0.75f, 0.42f);
	const FLinearColor Earth(0.55f, 0.42f, 0.30f);

	bool IsHere(const FGloamFloorInfo& Info) { return Info.Biome == EGloamBiome::Rootwell && !Info.IsMooring(); }

	bool HasRule(const FGloamFloorInfo& Info, GloamConditions::ERule Rule)
	{
		const GloamConditions::FRow* Row = GloamConditions::Find(Info.Way.Condition);
		return Row && Row->Rule == Rule;
	}

	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	// What hangs the Rootwell into the making and the keeping of a floor.
	struct FRootPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartRootwell"; }
		virtual int32 Order() const override { return 50; }

		virtual void Shape(AGloamGameMode& Mode) override
		{
			const FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
			if (!GloamRootwell::HasDoors(Info)) { return; }
			const double Began = FPlatformTime::Seconds();
			const int32 Dug = GloamRootwell::Dig(FGloamExtrasHand::Layout(Mode), Info.Seed);
			UE_LOG(LogGloam, Log, TEXT("Rootwell: %d passages dug through the earth in %.1f ms"), Dug, (FPlatformTime::Seconds() - Began) * 1000.0);
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!IsHere(Mode.GetFloorInfo())) { return; }
			if (AGloamRootwell* Made = AGloamRootwell::FindOrMake(Mode)) { Made->Dress(); }
		}

		virtual void Leave(AGloamGameMode& Mode) override { if (AGloamRootwell* Made = AGloamRootwell::Find(&Mode)) { Made->Destroy(); } }
		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override { if (const AGloamRootwell* Made = AGloamRootwell::Find(&Mode)) { Made->AddMarks(Out); } }

		virtual FText Line(const AGloamGameMode& Mode) const override
		{
			const AGloamRootwell* Made = AGloamRootwell::Find(&Mode);
			return Made ? Made->GetLine() : FText::GetEmpty();
		}

		virtual float Bar(const AGloamGameMode& Mode) const override
		{
			const AGloamRootwell* Made = AGloamRootwell::Find(&Mode);
			return Made ? Made->GetBar() : -1.f;
		}

		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const AGloamRootwell* Made = AGloamRootwell::Find(&Mode);
			return Made ? Made->Mark() : 0;
		}

		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamRootwell* Made = AGloamRootwell::Find(&Mode)) { Made->Write(Out); } }
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { if (AGloamRootwell* Made = AGloamRootwell::Find(&Mode)) { Made->Read(In); } }
	};
	FRootPart RootPart;
}

AGloamRootwell::AGloamRootwell()
{
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Base);
	Flash->SetMobility(EComponentMobility::Movable);
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(0.f);
	Flash->SetAttenuationRadius(700.f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

AGloamRootwell* AGloamRootwell::Find(const UObject* WorldContext)
{
	AGloamRootwell* Known = GloamRootwellLocal::Live.Get();
	return Known && WorldContext && !Known->IsActorBeingDestroyed() && Known->GetWorld() == WorldContext->GetWorld() ? Known : nullptr;
}

AGloamRootwell* AGloamRootwell::FindOrMake(AGloamGameMode& InMode)
{
	if (AGloamRootwell* Known = Find(&InMode)) { return Known; }
	UWorld* World = InMode.GetWorld();
	if (!World) { return nullptr; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamRootwell* Made = World->SpawnActor<AGloamRootwell>(AGloamRootwell::StaticClass(), FTransform::Identity, Params);
	if (!Made) { return nullptr; }
	Made->Mode = &InMode;
	Made->Dice = GloamDice::Stream(InMode.GetFloorInfo().Seed, GloamDice::EWho::Root, 90);
	Made->Fires.Reserve(48);
	GloamRootwellLocal::Live = Made;
	return Made;
}

// ---------------------------------------------------------------- Building

void AGloamRootwell::Dress()
{
	using namespace GloamRootwellLocal;
	if (!Mode || bDressed) { return; }
	bDressed = true;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	PlaceRooms();
	if (!GloamRootwell::HasDoors(Info)) { return; }
	const double Began = FPlatformTime::Seconds();
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
	// A copy, with every pond and every water of the machine at its highest: roots and water together must not part the floor.
	FGloamFlowGrid Flow = FGloamExtrasHand::Flow(*Mode);
	const FGloamLies& Lies = GloamWaters::Now();
	for (int32 Index = 0; Index < Lies.Shut.Num() && Info.Width > 0; ++Index) { if (Lies.IsShut(Index)) { Flow.SetDeep(FIntPoint(Index % Info.Width, Index / Info.Width), true); } }
	const AGloamDoors* Others = AGloamDoors::Find(this);
	const TArray<FGloamDoorway> Chosen = GloamRootwell::Choose(Layout, Others ? &Others->GetPlan() : nullptr, Flow, Info.Seed);
	// The locks and bolts of the floor are shut in the grid by now, also on a floor that is opened again: its turns are the same ones.
	Order = GloamRootwell::Order(Chosen, Flow, Info.Seed, HasRule(Info, GloamConditions::ERule::RootWar) ? GloamRootwell::WarShare : GloamRootwell::ShutShare);
	Doors.Reserve(Chosen.Num());
	for (const FGloamDoorway& Place : Chosen) { BuildDoor(Place); }
	Left = Every();
	TakeTurn(0, true);
	if (HasRule(Info, GloamConditions::ERule::InBud)) { PlaceBuds(); }
	UE_LOG(LogGloam, Log, TEXT("Rootwell: %d levels, %d root doors, %d buds, planned in %.1f ms"), Layout.Levels.Num(), Doors.Num(), Buds.Num(), (FPlatformTime::Seconds() - Began) * 1000.0);
}

void AGloamRootwell::BuildDoor(const FGloamDoorway& Place)
{
	using namespace GloamRootwellLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(*Mode);
	FDoor& Door = Doors.AddDefaulted_GetRef();
	Door.Place = Place;
	FVector Middle = FVector::ZeroVector;
	for (const FIntPoint& Cell : Place.Inside) { Middle += Info.CellToWorld(Cell); }
	Middle /= FMath::Max(1, Place.Inside.Num());
	Door.Way = FVector(Place.Way().X, Place.Way().Y, 0.0);
	Door.At = Middle + Door.Way * (GloamConst::CellSize * 0.5 + GloamRootwell::WallOut);
	Door.Half = Place.Width() * GloamConst::CellSize * 0.5f;
	const FVector Across(-Door.Way.Y, Door.Way.X, 0.0);
	const float Yaw = static_cast<float>(Door.Way.Rotation().Yaw);
	for (int32 Step = 0; Step < Place.Width(); ++Step)
	{
		FFrame& Frame = Door.Frames.AddDefaulted_GetRef();
		Frame.Rest = Info.CellToWorld(Place.Inside[Step]) + Door.Way * (GloamConst::CellSize * 0.5 + GloamRootwell::WallOut);
		Frame.Seat = MakeSeat(nullptr, Frame.Rest, Yaw);
		MakeBody(Frame.Seat, TEXT("SM_RootDoor"));
		for (int32 Side = 0; Side < 2; ++Side)
		{
			// One closes the side of +Y, the other is the same turned round.
			Frame.Halves[Side] = MakeSeat(Frame.Seat, FVector(0.0, (Side == 0 ? 1.0 : -1.0) * GloamRootwell::HalfOut, 0.0), Side == 0 ? 0.f : 180.f);
			MakeBody(Frame.Halves[Side], TEXT("SM_RootDoorHalf"));
			const FVector Post = Frame.Rest + Across * ((Side == 0 ? 1.0 : -1.0) * PostAt);
			MakeBlock(Post + FVector(0.0, 0.0, BlockHigh * 0.5), FVector(GloamRootwell::FrameThick * 0.8, PostWide, BlockHigh), Yaw, true);
			Flow.AddDisc(Post, 45.f);
		}
	}
	// Nobody cuts the corner through the posts between two frames.
	for (int32 Step = 0; Step + 1 < Place.Width(); ++Step)
	{
		FIntPoint Corner = Place.Inside[Step];
		for (const FIntPoint& Cell : { Place.Inside[Step + 1], Place.Outside[Step], Place.Outside[Step + 1] }) { Corner = FIntPoint(FMath::Max(Corner.X, Cell.X), FMath::Max(Corner.Y, Cell.Y)); }
		Flow.BlockCorner(Corner);
	}
	Door.Block = MakeBlock(Door.At + FVector(0.0, 0.0, BlockHigh * 0.5), FVector(BlockThick, Door.Half * 2.0, BlockHigh), Yaw, true);
	SetBlock(Door.Block, false);
	Door.Lamp = MakeLight(nullptr, Door.At + FVector(0.0, 0.0, 230.0), OpenLight, 7.f, 420.f);
	ShowDoor(Door, 0.f);
}

// ---------------------------------------------------------------- Turns

float AGloamRootwell::Every() const
{
	const bool bWar = Mode && GloamRootwellLocal::HasRule(Mode->GetFloorInfo(), GloamConditions::ERule::RootWar);
	return bWar ? GloamConditions::DoorsAtWar : GloamConditions::DoorsEvery;
}

uint32 AGloamRootwell::BitsAt(int32 Number) const
{
	if (Order.Num() == 0) { return 0; }
	uint32 Bits = Order[FMath::Max(Number, 0) % Order.Num()];
	for (int32 Index = 0; Index < Doors.Num(); ++Index) { if (Doors[Index].bBurnt || Doors[Index].bBurning) { Bits &= ~(1u << Index); } }
	return Bits;
}

bool AGloamRootwell::TurnNow()
{
	if (bCreaks || Doors.Num() == 0 || Left <= CreakSeconds || BitsAt(Turn) == BitsAt(Turn + 1)) { return false; }
	Left = CreakSeconds;
	BeginCreak();
	return true;
}

void AGloamRootwell::TickTurn(float DeltaTime, const FVector& Hero)
{
	if (Doors.Num() == 0) { return; }
	Left -= DeltaTime;
	if (Left > CreakSeconds) { return; }
	if (!bCreaks) { BeginCreak(); }
	CreakBeat -= DeltaTime;
	if (CreakBeat <= 0.f && Moving != 0) { Creak(Hero); }
	if (Left > 0.f) { return; }
	bCreaks = false;
	Moving = 0;
	Left = Every();
	TakeTurn(Turn + 1, false);
}

void AGloamRootwell::BeginCreak()
{
	const uint32 Now = BitsAt(Turn);
	const uint32 Next = BitsAt(Turn + 1);
	Moving = Now ^ Next;
	CreakBeat = 0.f;
	if (Moving == 0) { return; }                            // nothing to announce, then
	bCreaks = true;
	for (int32 Index = 0; Index < Rooms.Num(); ++Index) { RefreshRoom(Index); }
	const int32 Close = FMath::CountBits(Next & ~Now);
	const int32 Open = FMath::CountBits(Now & ~Next);
	Line = FText::Format(LOCTEXT("Moving", "The roots are moving: {0} {0}|plural(one=door closes,other=doors close), {1} {1}|plural(one=opens,other=open)"), Close, Open);
	if (!bToldTurn)
	{
		bToldTurn = true;
		Tell(LOCTEXT("FirstTurn", "The roots creak. In a moment some doors close and others open. There is always a way"));
	}
}

// Heard wherever he is, from the side of the nearest door that will move.
void AGloamRootwell::Creak(const FVector& Hero)
{
	CreakBeat = GloamRootwellLocal::CreakEvery;
	UGloamFx* Fx = GetFx();
	if (!Fx) { return; }
	const FDoor* Nearest = nullptr;
	double Best = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		if (!(Moving & (1u << Index))) { continue; }
		const FDoor& Door = Doors[Index];
		const double Far = FVector::DistSquared2D(Door.At, Hero);
		if (Far < Best) { Best = Far; Nearest = &Door; }
		if (Far < FMath::Square(GloamRootwellLocal::Awake)) { Fx->Motes(EGloamMote::Dust, Door.At + FVector(0.0, 0.0, 250.0), -FVector::UpVector, 10, 90.f, 0.8f, 1.2f, GloamRootwellLocal::Earth); }
	}
	if (Nearest) { Fx->Cue(EGloamCue::RootCreak, Hero + (Nearest->At - Hero).GetClampedToMaxSize(700.0), 0.92f + 0.16f * (1.f - Left / CreakSeconds)); }
}

// What opens is open at once, what closes takes its time. So at every moment only doors of this one turn are shut, and those were
// proved together: see GloamRootwellRules.
void AGloamRootwell::TakeTurn(int32 Number, bool bQuiet)
{
	Turn = Number;
	const uint32 Want = BitsAt(Turn);
	for (int32 Index = 0; Index < Doors.Num(); ++Index) { if (!(Want & (1u << Index)) && Doors[Index].State != EDoor::Open) { OpenDoor(Index, bQuiet); } }
	float Delay = 0.f;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		FDoor& Door = Doors[Index];
		if (!(Want & (1u << Index)) || Door.State != EDoor::Open) { continue; }
		if (bQuiet && IsDoorwayFree(Door)) { ShutDoor(Index, true); continue; }
		Door.State = EDoor::Closing;
		Door.Delay = Delay;
		Delay += 0.09f;                                     // their blocks change the paths: not all in one frame
	}
	FGloamExtrasHand::Flowed(*Mode);
	for (int32 Index = 0; Index < Rooms.Num(); ++Index) { RefreshRoom(Index); }
}

// ---------------------------------------------------------------- Doors

void AGloamRootwell::PutGate(const FDoor& Door, bool bShut)
{
	for (int32 Step = 0; Step < Door.Place.Width(); ++Step) { FGloamExtrasHand::Gate(*Mode, Door.Place.Inside[Step], Door.Place.Outside[Step], bShut); }
}

void AGloamRootwell::GateAll(bool bShut)
{
	if (!Mode) { return; }
	for (const FDoor& Door : Doors) { PutGate(Door, bShut || Door.State == EDoor::Shut); }
}

bool AGloamRootwell::IsDoorwayFree(const FDoor& Door) const
{
	auto Stands = [&Door](const AGloamCreature& Body)
	{
		const FVector At = Body.GetActorLocation();
		return FMath::Abs(Along(Door, At)) < Body.GetSimpleCollisionRadius() + 45.0 && Aside(Door, At) < Door.Half + 20.0;
	};
	for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(GetWorld())) { if (const AGloamCreature* Body = Entry.Get(); Body && Body->IsUp() && Stands(*Body)) { return false; } }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes()) { if (const AGloamFoe* Foe = Entry.Get(); Foe && Foe->IsUp() && Stands(*Foe)) { return false; } }
	return true;
}

void AGloamRootwell::OpenDoor(int32 Index, bool bQuiet)
{
	FDoor& Door = Doors[Index];
	const bool bWasShut = Door.State == EDoor::Shut;
	Door.State = EDoor::Open;
	if (bWasShut)
	{
		SetBlock(Door.Block, false);
		PutGate(Door, false);
		for (const FFrame& Frame : Door.Frames) { FGloamExtrasHand::Flow(*Mode).RemoveDisc(Frame.Rest); }
	}
	if (Door.Lamp) { Door.Lamp->SetLightColor(GloamRootwellLocal::OpenLight); }
	if (bQuiet) { Door.Share = 1.f; ShowDoor(Door, 0.f); return; }
	UGloamFx* Fx = bWasShut ? GetFx() : nullptr;
	if (!Fx) { return; }
	Fx->Cue(EGloamCue::RootClose, Door.At, 1.25f);
	Fx->Motes(EGloamMote::Leaf, Door.At + FVector(0.0, 0.0, 170.0), FVector::UpVector, 10, 140.f, 0.9f, 1.f);
}

void AGloamRootwell::ShutDoor(int32 Index, bool bQuiet)
{
	FDoor& Door = Doors[Index];
	if (Door.State == EDoor::Shut) { return; }
	Door.State = EDoor::Shut;
	Door.Share = 0.f;
	SetBlock(Door.Block, true);
	PutGate(Door, true);
	for (const FFrame& Frame : Door.Frames) { FGloamExtrasHand::Flow(*Mode).AddDisc(Frame.Rest, 70.f); }      // nobody is set down in it
	if (Door.Lamp) { Door.Lamp->SetLightColor(GloamRootwellLocal::ShutLight); }
	ShowDoor(Door, 0.f);
	if (bQuiet) { return; }
	FGloamExtrasHand::Flowed(*Mode);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::RootClose, Door.At, 0.9f);
		Fx->Motes(EGloamMote::Dust, Door.At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 22, 200.f, 0.9f, 1.6f, GloamRootwellLocal::Earth);
	}
}

void AGloamRootwell::ShowDoor(FDoor& Door, float Shiver)
{
	const double Out = GloamRootwell::HalfOut * FMath::InterpEaseInOut(0.f, 1.f, FMath::Clamp(Door.Share, 0.f, 1.f), 2.f);
	for (const FFrame& Frame : Door.Frames)
	{
		if (Frame.Halves[0]) { Frame.Halves[0]->SetRelativeLocation(FVector(0.0, Out + Shiver, 0.0)); }
		if (Frame.Halves[1]) { Frame.Halves[1]->SetRelativeLocation(FVector(0.0, -Out + Shiver, 0.0)); }
	}
}

void AGloamRootwell::TickDoors(float DeltaTime, const FVector& Hero)
{
	using namespace GloamRootwellLocal;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		FDoor& Door = Doors[Index];
		const float Was = Door.Share;
		if (Door.State == EDoor::Open) { Door.Share = FMath::FInterpConstantTo(Door.Share, 1.f, DeltaTime, 1.f / GloamRootwell::OpenSeconds); }
		else if (Door.State == EDoor::Closing)
		{
			Door.Delay -= DeltaTime;
			if (Door.Delay <= 0.f)
			{
				// It never closes on anybody: half shut it waits until he has gone through.
				Door.Share = FMath::FInterpConstantTo(Door.Share, IsDoorwayFree(Door) ? 0.f : HalfShut, DeltaTime, 1.f / GloamRootwell::CloseSeconds);
				if (Door.Share <= 0.f) { ShutDoor(Index, false); continue; }
			}
		}

		if (FVector::DistSquared2D(Door.At, Hero) > FMath::Square(Awake))
		{
			if (Was != Door.Share) { ShowDoor(Door, 0.f); }
			continue;
		}
		const bool bShivers = bCreaks && (Moving & (1u << Index)) != 0;
		if (Was != Door.Share || bShivers) { ShowDoor(Door, bShivers ? 3.f * FMath::Sin(Left * 31.f + Index) : 0.f); }
		if (Door.Lamp && bShivers) { Door.Lamp->SetIntensity(7.f + 5.f * FMath::Sin(Left * 9.f)); }
		else if (Door.Lamp && Door.Lamp->Intensity != 7.f) { Door.Lamp->SetIntensity(7.f); }
		// Tall as they are, they go down where they would hide him.
		for (const FFrame& Frame : Door.Frames)
		{
			const FVector Now = Frame.Seat->GetRelativeLocation();
			const float Goes = SinkFor(Frame.Rest, Hero, GloamRootwell::FrameHigh, GloamRootwell::FrameWide * 0.5f);
			const double Down = FMath::FInterpTo(static_cast<float>(-Now.Z), Goes, DeltaTime, 9.f);
			if (FMath::Abs(Down + Now.Z) > 0.2) { Frame.Seat->SetRelativeLocation(FVector(Frame.Rest.X, Frame.Rest.Y, -Down)); }
		}
		if (!bToldShut && Door.State == EDoor::Shut && FMath::Abs(Along(Door, Hero)) < 110.0 && Aside(Door, Hero) < Door.Half)
		{
			bToldShut = true;
			Tell(HasRule(Mode->GetFloorInfo(), GloamConditions::ERule::Drought) ? LOCTEXT("ShutDry", "Roots, grown shut. They open when they move again, or when they burn")
				: LOCTEXT("Shut", "Roots, grown shut. They open when they move again. Another way is open"));
		}
	}

	// The promise was proved when the floor was made. Should anything else on the floor ever have shut a way since, the roots give in.
	LookClock -= DeltaTime;
	if (LookClock > 0.f) { return; }
	LookClock = 0.5f;
	const FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(*Mode);
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		if (Doors[Index].State != EDoor::Shut) { continue; }
		const bool bIn = Flow.StepsAt(Doors[Index].Place.Inside[0]) != MAX_int32;
		const bool bOut = Flow.StepsAt(Doors[Index].Place.Outside[0]) != MAX_int32;
		if (bIn == bOut) { continue; }
		UE_LOG(LogGloam, Warning, TEXT("Rootwell: door %d parted the floor in turn %d and opens"), Index, Turn);
		OpenDoor(Index, false);
		FGloamExtrasHand::Flowed(*Mode);
		break;
	}
}

bool AGloamRootwell::ShutBetween(const UObject* WorldContext, const FVector& A, const FVector& B)
{
	const AGloamRootwell* Me = Find(WorldContext);
	if (!Me) { return false; }
	for (const FDoor& Door : Me->Doors)
	{
		if (Door.State != EDoor::Shut) { continue; }
		const double Before = Along(Door, A);
		const double Behind = Along(Door, B);
		if (Before * Behind >= 0.0) { continue; }
		if (Aside(Door, FMath::Lerp(A, B, Before / (Before - Behind))) < Door.Half) { return true; }
	}
	return false;
}

void AGloamRootwell::AddMarks(TArray<FVector>& Out) const
{
	if (!bCreaks) { return; }
	for (int32 Index = 0; Index < Doors.Num(); ++Index) { if (Moving & (1u << Index)) { Out.Add(Doors[Index].At); } }
}

// ---------------------------------------------------------------- Every frame

void AGloamRootwell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (FlashLeft > 0.f)
	{
		FlashLeft = FMath::Max(0.f, FlashLeft - DeltaTime);
		Flash->SetIntensity(FlashFull * FMath::Square(FlashLeft / 0.35f));
		if (FlashLeft <= 0.f) { Flash->SetVisibility(false); }
	}
	if (!Mode || !Mode->IsFloorReady() || FGloamExtrasHand::IsReopening(*Mode)) { return; }
	// What has begun to strike runs to its end even when he is down; the doors wait for him.
	if (const AGloamWizard* Wizard = AGloamWizard::Find(this))
	{
		const FVector Hero = GloamRootwellLocal::Flat(Wizard->GetActorLocation());
		TickHazards(DeltaTime, Hero);
		TickFires(DeltaTime);
		if (!Wizard->IsUp()) { return; }
		TickTurn(DeltaTime, Hero);
		TickDoors(DeltaTime, Hero);
		TickBuds(DeltaTime, Hero);
		TickGuests(DeltaTime);
	}
}

// ---------------------------------------------------------------- The kept floor

uint32 AGloamRootwell::Mark() const
{
	uint32 Sum = 0;
	for (const FRoomThing& Room : Rooms) { Sum += Room.Uses; }
	for (const FDoor& Door : Doors) { Sum += Door.bBurnt ? 1 : 0; }
	for (const FBud& Bud : Buds) { Sum += Bud.bSpent ? 1 : 0; }
	return Sum;
}

void AGloamRootwell::Write(GloamFloorCodec::FWriter& Out) const
{
	int64 Burnt = 0;
	int64 Gone = 0;
	int64 Spent = 0;
	for (int32 Index = 0; Index < Doors.Num(); ++Index) { Burnt |= Doors[Index].bBurnt || Doors[Index].bBurning ? int64(1) << Index : 0; }
	for (int32 Index = 0; Index < FMath::Min(Hazards.Num(), 60); ++Index) { Gone |= Hazards[Index].bGone || Hazards[Index].bBurning ? int64(1) << Index : 0; }
	for (int32 Index = 0; Index < Buds.Num(); ++Index) { Spent |= Buds[Index].bSpent ? int64(1) << Index : 0; }
	Out.Row();
	Out.Int("Turn", Turn);
	Out.Real("Left", Left);
	Out.Flag("Told", bToldTurn);
	Out.Int("Doors", Doors.Num());
	Out.Int("Burnt", Burnt);
	Out.Int("Gone", Gone);
	Out.Int("Buds", Buds.Num());
	Out.Int("Spent", Spent);
	for (const FRoomThing& Room : Rooms)
	{
		if (Room.Set == EGloamRoomSet::RootStair) { Out.Int("Stair", Room.Uses); }
		else if (Room.Set == EGloamRoomSet::WellMouth) { Out.Int("Well", Room.Uses); }
		else { Out.Int("Press", Room.Uses); }
	}
}

void AGloamRootwell::Read(const GloamFloorCodec::FReader& In)
{
	using namespace GloamRootwellLocal;
	const GloamFloorCodec::FRow Row = In.Row("PartRootwell", 0);
	bToldTurn = Row.Flag("Told");
	const int64 Gone = Row.Int("Gone");
	for (int32 Index = 0; Index < FMath::Min(Hazards.Num(), 60); ++Index)
	{
		if (!(Gone & (int64(1) << Index))) { continue; }
		FFire Fire;
		Fire.Hazard = Index;
		BurnDown(Fire, true);
	}
	// Another number of doors than then means other doors: they begin anew, and nothing is lost by it.
	if (Row.Int32("Doors") == Doors.Num() && Doors.Num() > 0)
	{
		const int64 Burnt = Row.Int("Burnt");
		for (int32 Index = 0; Index < Doors.Num(); ++Index)
		{
			if (!(Burnt & (int64(1) << Index))) { continue; }
			FFire Fire;
			Fire.Door = Index;
			BurnDown(Fire, true);
		}
		TakeTurn(FMath::Clamp(Row.Int32("Turn"), 0, 1000000), true);
		Left = Row.Has("Left") ? FMath::Clamp(Row.Real("Left"), LeastLeft, Every()) : Every();
	}
	if (Row.Int32("Buds") == Buds.Num())
	{
		const int64 Spent = Row.Int("Spent");
		for (int32 Index = 0; Index < Buds.Num(); ++Index) { if (Spent & (int64(1) << Index)) { OpenBud(Buds[Index], true); } }
	}
	for (int32 Index = 0; Index < Rooms.Num(); ++Index)
	{
		FRoomThing& Room = Rooms[Index];
		const char* const Key = Room.Set == EGloamRoomSet::RootStair ? "Stair" : Room.Set == EGloamRoomSet::WellMouth ? "Well" : "Press";
		Room.Uses = FMath::Clamp(Row.Int32(Key), 0, 1000);
		RefreshRoom(Index);
	}
}

// ---------------------------------------------------------------- For the console

bool AGloamRootwell::PlaceOfDoor(bool bShut, const FVector& Near, FVector& Out) const
{
	double Best = TNumericLimits<double>::Max();
	for (const FDoor& Door : Doors)
	{
		const double Far = FVector::DistSquared2D(Door.At, Near);
		if ((Door.State == EDoor::Shut) != bShut || Far >= Best) { continue; }
		Best = Far;
		Out = Door.At;
	}
	return Best < TNumericLimits<double>::Max();
}

FString AGloamRootwell::Report() const
{
	FString Text = FString::Printf(TEXT("%d levels, turn %d, next in %.0f s, %d root doors:"), Mode ? FGloamExtrasHand::Layout(*Mode).Levels.Num() : 0, Turn, Left, Doors.Num());
	for (const FDoor& Door : Doors) { Text += Door.bBurnt ? TEXT(" burned") : Door.State == EDoor::Shut ? TEXT(" shut") : Door.State == EDoor::Closing ? TEXT(" closing") : TEXT(" open"); }
	int32 Loops = 0;
	int32 Gone = 0;
	int32 Spent = 0;
	for (const FHazard& One : Hazards) { Loops += One.Kind == GloamRootwell::EHazard::Loop ? 1 : 0; Gone += One.bGone ? 1 : 0; }
	for (const FBud& Bud : Buds) { Spent += Bud.bSpent ? 1 : 0; }
	Text += FString::Printf(TEXT(". %d loops, %d tap roots, %d of them burned. %d buds, %d spent. Rooms:"), Loops, Hazards.Num() - Loops, Gone, Buds.Num(), Spent);
	for (const FRoomThing& Room : Rooms) { Text += FString::Printf(TEXT(" %s(%d)"), GloamLayouts::SetName(Room.Set), Room.Uses); }
	return Text;
}

#undef LOCTEXT_NAMESPACE
