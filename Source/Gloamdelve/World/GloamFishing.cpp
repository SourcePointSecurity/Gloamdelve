#include "World/GloamFishing.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamController.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Foes/GloamWild.h"
#include "Hero/GloamDeviceWatcher.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamHarbour.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamHarbourRafts.h"
#include "World/GloamHeights.h"
#include "World/GloamLayout.h"
#include "World/GloamPickup.h"
#include "World/GloamSetPieces.h"
#include "World/GloamUsable.h"
#include "World/GloamWaterSkin.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"

#define LOCTEXT_NAMESPACE "GloamFishing"

namespace GloamFishingLocal
{
	const FLinearColor Teal(0.35f, 0.85f, 0.85f);
	const FLinearColor Gold(1.f, 0.78f, 0.3f);

	// The rail of the harbour between the barrels and Tobit's dock. The sea lies 42 cm below the planks.
	const FVector DockShore(-1660.0, -40.0, 0.0);
	const FVector DockWater(-2090.0, -40.0, -40.0);
	const FVector WallAt(1560.0, 1725.0, 0.0);

	constexpr float DeadZone = 0.25f;
	constexpr float BiteSeconds = 1.15f;                // time to pull after the float went under
	constexpr float ShowSeconds = 1.5f;
	constexpr float EelRadius = 130.f;
	constexpr float EelSeconds = 1.f;
	static_assert(EelSeconds >= GloamFair::Needs(GloamFair::OutOfCircle(EelRadius)), "The eel leaves too little time to walk away");
	constexpr float BaitSeconds = 150.f;
	constexpr double Bubbles = 1700.0;                  // the hero is that near: the pool shows where something moves

	bool bForce = false;                                // the console: the next floor has a pool, whatever its number says

	// Own numbers beside those of Rules/GloamFish.cpp, which has 1 to 9.
	enum EOwnPart : int32 { PartFight = 11, PartPrize = 12, PartSpot = 0 };
	constexpr int32 PoolSpot = 100;                     // Which of EWho::Pool; below it is GloamBelow

	bool IsLent(const UObject* WorldContext)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
		return !Game || Game->IsLent();
	}

	bool IsWetHere(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FGloamRoom& Room)
	{
		if (GloamSetPieces::IsWet(Room.Set)) { return true; }
		for (const FIntPoint& Cell : Room.Cells)
		{
			const int32 Index = Cell.Y * Layout.Width + Cell.X;
			if (Layout.Ways.IsWet(Index) || Info.Below.WaterAt(Index) != EGloamWater::Dry) { return true; }
		}
		return false;
	}

	// Regions that drip by themselves.
	bool IsWetLand(EGloamBiome Biome)
	{
		return Biome == EGloamBiome::DrownedHalls || Biome == EGloamBiome::KelpGardens || Biome == EGloamBiome::GlassReef || Biome == EGloamBiome::Maw;
	}

	FIntPoint Round(const FIntPoint& Cell, int32 Side)
	{
		static const FIntPoint Ways[8] = { { 1, 0 }, { 0, 1 }, { -1, 0 }, { 0, -1 }, { 1, 1 }, { -1, 1 }, { -1, -1 }, { 1, -1 } };
		return Cell + Ways[Side];
	}

	// A quiet corner: one or two walls beside it, no way through, nothing else that wants to stand there.
	bool IsStill(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FGloamRoom& Room, const FIntPoint& Cell)
	{
		if (Layout.At(Cell) != EGloamCell::Room || Cell == Room.Centre || Layout.Levels.IsMouth(Cell, 1)) { return false; }
		if (Info.Below.WaterAt(Cell.Y * Layout.Width + Cell.X) >= EGloamWater::Knee) { return false; }
		int32 Walls = 0;
		for (int32 Side = 0; Side < 8; ++Side)
		{
			const FIntPoint Next = Round(Cell, Side);
			const EGloamCell What = Layout.At(Next);
			if (What == EGloamCell::Passage) { return false; }
			if (Side < 4 && What != EGloamCell::Room) { ++Walls; }
		}
		if (Walls < 1 || Walls > 2) { return false; }
		const auto Near = [&Cell](const FIntPoint& Other, int32 Reach) { return Other.X >= 0 && FMath::Abs(Other.X - Cell.X) <= Reach && FMath::Abs(Other.Y - Cell.Y) <= Reach; };
		if (Near(Layout.Start, 2) || Near(Layout.Exit, 2) || Near(Layout.EventCell, 2) || Near(Layout.ShrineCell, 1) || Near(Info.Below.MachineCell, 2)) { return false; }
		for (const FIntPoint& Other : Layout.ChestCells) { if (Near(Other, 1)) { return false; } }
		for (const FIntPoint& Other : Layout.HazardCells) { if (Near(Other, 2)) { return false; } }
		for (const FIntPoint& Other : Layout.LampCells) { if (Near(Other, 1)) { return false; } }
		for (const FIntPoint& Other : Layout.Ways.Hatches) { if (Near(Other, 2)) { return false; } }
		for (const FIntPoint& Other : Layout.Ways.Kept) { if (Near(Other, 0)) { return false; } }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Near(Nook.Door, 1)) { return false; } }
		return !Near(Layout.Vault.Door, 1);
	}

	FIntPoint PickCell(const FGloamLayout& Layout, const FGloamFloorInfo& Info, bool bAnywhere)
	{
		TArray<FIntPoint> Wet, Dry;
		for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
		{
			const FGloamRoom& Room = Layout.Rooms[Index];
			if (Index == Layout.StartRoom || Room.bHub || Room.Cells.Num() < 6) { continue; }
			TArray<FIntPoint>& Into = IsWetHere(Layout, Info, Room) ? Wet : Dry;
			for (const FIntPoint& Cell : Room.Cells) { if (IsStill(Layout, Info, Room, Cell)) { Into.Add(Cell); } }
		}
		const TArray<FIntPoint>& From = Wet.Num() > 0 ? Wet : Dry;
		if (From.Num() == 0 || (Wet.Num() == 0 && !bAnywhere && !IsWetLand(Info.Biome))) { return FIntPoint(-1, -1); }
		return From[GloamDice::Stream(Info.Seed, GloamDice::EWho::Pool, PoolSpot, PartSpot).RandRange(0, From.Num() - 1)];
	}

	// The side of the pool on which most room is: away from its walls.
	FVector ShoreWay(const FGloamFloorInfo& Info, const FIntPoint& Cell)
	{
		FVector Way = FVector::ZeroVector;
		for (int32 Side = 0; Side < 4; ++Side)
		{
			const FIntPoint Next = Round(Cell, Side);
			if (Info.IsOpen(Next)) { Way += FVector(Next.X - Cell.X, Next.Y - Cell.Y, 0.0); }
		}
		return Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	}

	FText Key(const UObject* WorldContext, EGloamInput Input)
	{
		const AGloamController* Pad = AGloamController::Find(WorldContext);
		return AGloamController::ButtonLabel(Input, Pad && Pad->IsUsingPad());
	}
}

// ---------------------------------------------------------------- The part of the floor

struct FGloamFishingPart : FGloamFloorPart
{
	virtual const char* Id() const override { return "PartFishing"; }
	virtual int32 Order() const override { return 60; }                      // the water has to be known

	virtual void Opens() override
	{
		GloamBelow::Open(GloamBelow::EPart::Fishing);
		GloamFishing::HandInLeaf();
	}

	virtual void Shape(AGloamGameMode& Mode) override
	{
		using namespace GloamFishingLocal;
		Done = 0;
		FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
		FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
		Info.Below.Pools.Reset();
		if (Info.bBossFloor || Info.Below.HasOwnPlan() || IsLent(&Mode)) { return; }
		const bool bAsked = bForce && !FGloamExtrasHand::IsReopening(Mode);
		if (bAsked) { Info.Below.bFishing = true; }
		if (!Info.Below.bFishing) { return; }
		const FIntPoint Cell = PickCell(Layout, Info, bForce);
		if (Cell.X < 0) { return; }
		Info.Below.Pools.Add(Cell);
		// No furniture on it, and none on the cell before it.
		Layout.Ways.Kept.AddUnique(Cell);
		for (int32 Side = 0; Side < 4; ++Side)
		{
			if (Layout.At(Round(Cell, Side)) == EGloamCell::Room && Layout.At(Round(Cell, (Side + 2) % 4)) != EGloamCell::Room) { Layout.Ways.Kept.AddUnique(Round(Cell, Side)); }
		}
	}

	virtual void Keep(AGloamGameMode& Mode) override
	{
		FGloamFloorInfo& Info = FGloamExtrasHand::Info(Mode);
		if (Info.Below.Pools.Num() == 0) { return; }
		FGloamFlowGrid& Flow = FGloamExtrasHand::Flow(Mode);
		const FGloamFlowGrid::FMark Before = Flow.Save();
		Flow.BlockCell(Info.Below.Pools[0]);
		if (Flow.IsWhole(Info.Start)) { return; }
		Flow.Restore(Before);
		Info.Below.Pools.Reset();
	}

	virtual void Dress(AGloamGameMode& Mode) override
	{
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		if (Info.Below.Pools.Num() == 0) { return; }
		const FIntPoint Cell = Info.Below.Pools[0];
		const FVector Middle = GloamHeights::OnFloor(Info.CellToWorld(Cell));
		Hole = AGloamFishingHole::Arrive(Mode, Middle, Middle + GloamFishingLocal::ShoreWay(Info, Cell) * 230.0, false);
	}

	virtual void Home(AGloamGameMode& Mode) override
	{
		using namespace GloamFishingLocal;
		Done = 0;
		if (!IsLent(&Mode)) { Hole = AGloamFishingHole::Arrive(Mode, DockWater, DockShore, true); }
		AGloamFishWall::Arrive(Mode);
	}

	virtual void Ready(AGloamGameMode& Mode) override
	{
		if (AGloamFishingHole* Pool = Hole.Get(); Pool && !Mode.IsAtMooring()) { Pool->SetDone(Done); }
	}

	virtual void Leave(AGloamGameMode& Mode) override
	{
		if (AGloamFishingHole* Pool = Hole.Get()) { Pool->GiveUp(); }
		Hole.Reset();
		Done = 0;
	}

	virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override
	{
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		if (!Hole.IsValid() || Hole->NumLeft() <= 0 || Info.Below.Pools.Num() == 0) { return; }
		const int32 Index = Info.ToIndex(Info.Below.Pools[0]);
		if (Info.Seen.IsValidIndex(Index) && Info.Seen[Index]) { Out.Add(Info.CellToWorld(Info.Below.Pools[0])); }
	}

	virtual uint32 Mark(const AGloamGameMode& Mode) const override { return Hole.IsValid() && !Mode.IsAtMooring() ? static_cast<uint32>(Hole->GetDone()) : 0u; }
	virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
	{
		Out.Row();
		Out.Int("Done", Hole.IsValid() ? Hole->GetDone() : Done);
	}
	virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override { Done = FMath::Clamp(In.Row(Id(), 0).Int32("Done"), 0, GloamFish::CatchesEach); }

	TWeakObjectPtr<AGloamFishingHole> Hole;
	int32 Done = 0;
};
static FGloamFishingPart GGloamFishingPart;

// Only for the words and the bar: whoever has a fish on the line wants to read of nothing else.
struct FGloamFishingLinePart : FGloamFloorPart
{
	virtual const char* Id() const override { return "PartFishingLine"; }
	virtual int32 Order() const override { return 1; }
	virtual FText Line(const AGloamGameMode& Mode) const override { return GloamFishing::Line(&Mode); }
	virtual float Bar(const AGloamGameMode& Mode) const override
	{
		const AGloamFishingHole* Pool = GGloamFishingPart.Hole.Get();
		return Pool ? Pool->GetBar() : -1.f;
	}
};
static FGloamFishingLinePart GGloamFishingLinePart;

FText GloamFishing::Line(const UObject* WorldContext)
{
	const AGloamFishingHole* Pool = GGloamFishingPart.Hole.Get();
	return Pool && Pool->IsFishing() ? Pool->GetWords() : FText::GetEmpty();
}

// ---------------------------------------------------------------- The pool

AGloamFishingHole* AGloamFishingHole::Find(const UObject* WorldContext) { return GloamFindOne<AGloamFishingHole>(WorldContext); }

bool& AGloamFishingHole::PlaysAlone()
{
	static bool bOn = false;
	return bOn;
}

AGloamFishingHole* AGloamFishingHole::Arrive(AGloamGameMode& InMode, const FVector& InMiddle, const FVector& InShore, bool bInHarbour)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamFishingHole* Me = InMode.GetWorld()->SpawnActor<AGloamFishingHole>(AGloamFishingHole::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return nullptr; }
	Me->Mode = &InMode;
	Me->Middle = InMiddle;
	Me->Shore = InShore;
	Me->bHarbour = bInHarbour;
	Me->Wide = bInHarbour ? 150.f : 105.f;
	Me->Build();
	return Me;
}

void AGloamFishingHole::Build()
{
	using namespace GloamFishingLocal;
	if (!bHarbour)
	{
		// Dark water in a ring of stones. Which stone lies where follows from the place, so the pool looks the same when he comes back.
		FRandomStream Dice(static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0xF15Bu)));
		Tint(Put(TEXT("SM_FxDisc"), Middle + FVector(0.0, 0.0, 3.0), 0.f, FVector(2.9, 2.9, 1.0)), FLinearColor(0.01f, 0.07f, 0.09f), 0.1f);
		Put(TEXT("SM_HazardLeak"), Middle + FVector(0.0, 0.0, 2.0), Dice.FRandRange(0.f, 360.f), FVector(1.12, 1.12, 0.8));
		constexpr int32 Stones = 13;
		for (int32 Index = 0; Index < Stones; ++Index)
		{
			const float Angle = 360.f * (Index + Dice.FRandRange(-0.25f, 0.25f)) / Stones;
			const double Far = Dice.FRandRange(141.f, 156.f);
			const double Size = Dice.FRandRange(1.5f, 2.5f);
			Put(TEXT("SM_BitStone"), Middle + FRotator(0.0, Angle, 0.0).Vector() * Far + FVector(0.0, 0.0, 6.0), Dice.FRandRange(0.f, 360.f), FVector(Size, Size, Size * 0.8));
		}
		// Two boxes across each other: near enough to round.
		for (const float Turn : { 0.f, 45.f }) { MakeBlock(Middle + FVector(0.0, 0.0, 40.0), FVector(240.0, 240.0, 80.0), Turn, true); }
	}
	const FVector Out = (Middle - Shore).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Aside(-Out.Y, Out.X, 0.0);
	Put(TEXT("SM_Harbour_Life_Bucket"), Shore + Aside * 95.0 + Out * (bHarbour ? 55.0 : 20.0), 30.f);
	Glow = MakeLight(nullptr, Middle + FVector(0.0, 0.0, 70.0), Teal, 6.f, 520.f);

	// What only shows while somebody fishes.
	FloatSeat = MakeSeat(nullptr, Middle, 0.f, FVector(0.22));
	Tint(MakeBody(FloatSeat, TEXT("SM_FxLamp")), FLinearColor(1.f, 0.35f, 0.12f), 3.f);
	RodSeat = MakeSeat(nullptr, Shore, 0.f, FVector(0.4, 0.4, 1.7));
	MakeBody(RodSeat, TEXT("SM_HeldBrassRod"));
	TipSeat = MakeSeat(nullptr, Shore, 0.f);
	CordSeat = MakeSeat(nullptr, Shore, 0.f);
	Tint(MakeBody(CordSeat, TEXT("SM_DiverRope")), FLinearColor(0.9f, 0.95f, 1.f), 0.4f);
	CaughtSeat = MakeSeat(nullptr, Middle, 0.f);
	CaughtBody = MakeBody(CaughtSeat, TEXT("SM_CritterFish"));
	PrizeSeat = MakeSeat(nullptr, Middle, 0.f, FVector(0.28));
	Tint(MakeBody(PrizeSeat, TEXT("SM_FxShell")), Gold, 1.5f);
	for (USceneComponent* One : { FloatSeat.Get(), RodSeat.Get(), CordSeat.Get(), CaughtSeat.Get(), PrizeSeat.Get() }) { One->SetVisibility(false, true); }

	AGloamUsable* Thing = MakeHandle(bHarbour ? Shore : Middle, FText::GetEmpty(), bHarbour ? 200.f : 320.f);
	Handle = Thing;
	if (Thing) { Thing->OnUsed.BindUObject(this, &AGloamFishingHole::OnUsed); }
	if (bHarbour)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		Done = Hero ? GloamFish::CatchesEach - GloamFish::LeftAtHarbour(Hero->Data()) : GloamFish::CatchesEach;
	}
	RefreshHandle();
}

void AGloamFishingHole::EndPlay(const EEndPlayReason::Type Reason)
{
	Stop(FText());
	Super::EndPlay(Reason);
}

int32 AGloamFishingHole::NumLeft() const { return FMath::Clamp(GloamFish::CatchesEach - Done, 0, GloamFish::CatchesEach); }

void AGloamFishingHole::SetDone(int32 Catches)
{
	Done = FMath::Clamp(Catches, 0, GloamFish::CatchesEach);
	RefreshHandle();
}

void AGloamFishingHole::RefreshHandle()
{
	const int32 Left = NumLeft();
	if (Glow) { Glow->SetIntensity(Left > 0 ? 6.f : 1.5f); }
	if (Left > 0 && State == EState::Idle) { Catch = GloamFish::CatchOf(GetPlace(), Done); }        // for the bubbles: TickQuiet asks no dice
	if (!Handle.IsValid()) { return; }
	Handle->SetReady(Left > 0 && State == EState::Idle);
	Handle->SetVerb(FText::Format(LOCTEXT("Verb", "Cast a line ({0} left)"), Left));
}

GloamFish::FPlace AGloamFishingHole::GetPlace() const
{
	GloamFish::FPlace Out;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Mode || !Hero) { return Out; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	Out.bHarbour = bHarbour;
	Out.Biome = Info.Biome;
	Out.Watch = GloamBelow::WatchAt(Hero->Data().Below.WatchClock);
	Out.Weather = bHarbour ? Hero->Data().Below.HarbourWeather : Info.Below.Weather;
	Out.HeroSeed = Hero->Data().HeroSeed;
	Out.Seed = bHarbour ? GloamFish::SeedOfHarbour(Out.HeroSeed, Hero->Data().FloorVisits) : Info.Seed;
	Out.Floor = Info.Floor;
	return Out;
}

float AGloamFishingHole::GetBar() const { return State == EState::Reel ? Cord.Strain() : -1.f; }

FVector AGloamFishingHole::OnWater(const FVector2D& Share) const { return Middle + FVector(Share.X * Wide, Share.Y * Wide, bHarbour ? 0.0 : 6.0); }

void AGloamFishingHole::Shake(float Strength, float Seconds) const
{
	if (AGloamController* Pad = AGloamController::Find(this)) { Pad->Rumble(Strength, Seconds); }
}

void AGloamFishingHole::OnUsed(AGloamUsable* Thing, AGloamWizard* Wizard) { Begin(Wizard); }

void AGloamFishingHole::Begin(AGloamWizard* Wizard)
{
	using namespace GloamFishingLocal;
	if (State != EState::Idle || !Wizard || !Wizard->IsUp() || NumLeft() <= 0 || EelIn > 0.f) { return; }
	if (!Wizard->MayCallHome())
	{
		if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::Denied); }
		Tell(LOCTEXT("NotNow", "Not with somebody after you"));
		return;
	}
	Fisher = Wizard;
	Wizard->SetInputEnabled(false);
	LastHealth = Wizard->GetHealth();
	Mark = Pushed = FVector2D::ZeroVector;
	Losses = 0;
	bLetGo = true;
	bStill = false;
	if (RodSeat) { RodSeat->SetVisibility(true, true); }
	Go(EState::Aim);
	RefreshHandle();
}

void AGloamFishingHole::Go(EState Next)
{
	using namespace GloamFishingLocal;
	State = Next;
	Clock = 0.f;
	UGloamFx* Fx = GetFx();
	const bool bLine = Next == EState::Wait || Next == EState::Bite || Next == EState::Reel || Next == EState::Show;
	if (CordSeat) { CordSeat->SetVisibility(bLine, true); }
	if (FloatSeat) { FloatSeat->SetVisibility(Next != EState::Idle && Next != EState::Leave && Next != EState::Show, true); }
	switch (Next)
	{
	case EState::Aim:
	{
		HeldFor = 0.f;
		Dip = 0.f;
		// What the hour brings is settled with each cast, not when he sits down.
		Catch = GloamFish::CatchOf(GetPlace(), Done);
		if (NextOdd != GloamFish::EOdd::None)
		{
			Catch.Odd = NextOdd;
			Catch.Fish = NAME_None;
			Catch.bOwn = false;
		}
		Words = FText::Format(LOCTEXT("Aim", "Push the stick to where something stirs and let it go. {0}: enough"), Key(this, EGloamInput::Dodge));
		break;
	}
	case EState::Wait: Words = LOCTEXT("Wait", "Quiet now. Wait until it pulls the float under"); break;
	case EState::Bite: Words = FText::Format(LOCTEXT("Bite", "{0}! Now!"), Key(this, EGloamInput::Basic)); break;
	case EState::Reel: Words = FText::Format(LOCTEXT("Reel", "Hold {0} to pull. Let go when the line hums"), Key(this, EGloamInput::Basic)); break;
	default: break;
	}
}

void AGloamFishingHole::GiveBack()
{
	AGloamWizard* Wizard = Fisher.Get();
	Fisher.Reset();
	if (Wizard && Wizard->IsUp() && Mode && Mode->IsFloorReady()) { Wizard->SetInputEnabled(true); }
}

// Whatever happens, his buttons are his own again after this.
void AGloamFishingHole::Stop(const FText& Why)
{
	if (State == EState::Idle) { return; }
	Go(EState::Idle);
	for (USceneComponent* One : { RodSeat.Get(), CaughtSeat.Get(), PrizeSeat.Get() }) { if (One) { One->SetVisibility(false, true); } }
	GiveBack();
	RefreshHandle();
	if (!Why.IsEmpty()) { Tell(Why); }
}

// ---------------------------------------------------------------- The hands

AGloamFishingHole::FHands AGloamFishingHole::ReadHands(const AGloamController& Pad) const
{
	FHands Out;
	FVector2D Raw(Pad.GetInputAnalogKeyState(EKeys::Gamepad_LeftX), Pad.GetInputAnalogKeyState(EKeys::Gamepad_LeftY));
	Raw = GloamStick::Shape(Raw, GloamFishingLocal::DeadZone);
	if (Raw.IsNearlyZero())
	{
		Raw.X = (Pad.IsInputKeyDown(EKeys::D) ? 1.0 : 0.0) - (Pad.IsInputKeyDown(EKeys::A) ? 1.0 : 0.0);
		Raw.Y = (Pad.IsInputKeyDown(EKeys::W) ? 1.0 : 0.0) - (Pad.IsInputKeyDown(EKeys::S) ? 1.0 : 0.0);
		Raw = Raw.GetClampedToMaxSize(1.0);
	}
	const FVector Way = GloamStick::ToFloor(Raw);
	Out.Stick = FVector2D(Way.X, Way.Y);
	// The trigger is a button and an axis; whichever the pad reports counts.
	Out.bPull = Pad.IsInputKeyDown(EKeys::Gamepad_RightTrigger) || Pad.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) > 0.35f || Pad.IsInputKeyDown(EKeys::LeftMouseButton);
	Out.bPullNow = Pad.WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger) || Pad.WasInputKeyJustPressed(EKeys::LeftMouseButton);
	Out.bCast = Pad.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom) || Pad.WasInputKeyJustPressed(EKeys::E) || Out.bPullNow;
	const bool bLeaves = Pad.IsInputKeyDown(EKeys::Gamepad_FaceButton_Right) || Pad.IsInputKeyDown(EKeys::SpaceBar);
	Out.bLeave = Pad.WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right) || Pad.WasInputKeyJustPressed(EKeys::SpaceBar);
	Out.bAny = Out.bPull || bLeaves || Pad.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || Pad.IsInputKeyDown(EKeys::E);
	return Out;
}

// For tours and for whoever wants to look: a calm player with a slow hand.
AGloamFishingHole::FHands AGloamFishingHole::PlayAlone() const
{
	FHands Out;
	switch (State)
	{
	case EState::Aim: if (Clock > 0.5f && Clock < 1.3f) { Out.Stick = Catch.Stir; } break;
	case EState::Bite: Out.bPull = Out.bPullNow = Clock > 0.3f; break;
	case EState::Reel: Out.bPull = !Cord.Runs() && Cord.Strain() < 0.76f && !(Dip > 0.5f); break;
	default: break;
	}
	return Out;
}

// ---------------------------------------------------------------- One after the other

void AGloamFishingHole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady()) { return; }
	TickQuiet(DeltaTime);
	if (EelIn > 0.f) { TickEel(DeltaTime); }
	if (State == EState::Idle) { return; }

	AGloamWizard* Wizard = Fisher.Get();
	if (!Wizard || !Wizard->IsUp()) { Stop(FText()); return; }
	const UGloamUi* Ui = UGloamUi::Get(this);
	if (Ui && Ui->IsPlayBlocked()) { bLetGo = true; return; }
	// He is hurt, or somebody comes: nobody dies for a herring.
	const bool bHurt = Wizard->GetHealth() < LastHealth - 0.5f;
	LastHealth = Wizard->GetHealth();
	Checked -= DeltaTime;
	bool bDanger = bHurt;
	if (!bDanger && Checked <= 0.f)
	{
		Checked = 0.2f;
		bDanger = !Wizard->MayCallHome();
	}
	if (bDanger)
	{
		// What lies on the shore already is his.
		if (State == EState::Show) { TickShow(100.f); }
		if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::HazardWarn); }
		Stop(LOCTEXT("SomebodyComes", "Somebody comes. The line is in"));
		return;
	}

	Clock += DeltaTime;
	FHands Hands;
	if (const AGloamController* Pad = AGloamController::Find(this)) { Hands = ReadHands(*Pad); }
	if (bLetGo)
	{
		// The press that brought him here, or that shut a page, is no pull on the line.
		if (!Hands.bAny) { bLetGo = false; }
		const FVector2D Stick = Hands.Stick;
		Hands = FHands();
		Hands.Stick = Stick;
	}
	if (!bStill)
	{
		// He came here walking. Letting go of that is no throw.
		bStill = Hands.Stick.Size() <= 0.3;
		Hands.Stick = FVector2D::ZeroVector;
	}
	if (PlaysAlone())
	{
		const bool bLeave = Hands.bLeave;
		Hands = PlayAlone();
		Hands.bLeave = bLeave;
	}
	if (Hands.bLeave && State != EState::Show && State != EState::Leave) { Go(EState::Leave); }

	Wizard->FaceFor((OnWater(Mark) - Wizard->GetActorLocation()).GetSafeNormal2D(), 0.3f);
	switch (State)
	{
	case EState::Aim:  TickAim(Hands, DeltaTime); break;
	case EState::Wait:
	case EState::Bite: TickWait(Hands, DeltaTime); break;
	case EState::Reel: TickReel(Hands, DeltaTime); break;
	case EState::Show: TickShow(DeltaTime); break;
	case EState::Leave: if (!Hands.bAny && !bLetGo ? Clock > 0.05f : Clock > 0.8f) { Stop(FText()); return; } break;
	default: break;
	}
	if (State != EState::Idle) { TickRod(DeltaTime); }
}

void AGloamFishingHole::TickAim(const FHands& Hands, float DeltaTime)
{
	const double Long = Hands.Stick.Size();
	if (Long > 0.3)
	{
		HeldFor += DeltaTime;
		Pushed = Hands.Stick;
		Mark = FMath::Vector2DInterpTo(Mark, Pushed, DeltaTime, 14.f);
	}
	// Let go: the stick springs back and the line flies.
	if ((Long <= 0.3 && HeldFor > 0.12f) || Hands.bCast) { ThrowOut(); }
	else if (Long <= 0.3) { HeldFor = 0.f; }
}

void AGloamFishingHole::ThrowOut()
{
	if (HeldFor > 0.f) { Mark = Pushed.GetClampedToMaxSize(1.0); }
	AGloamWizard* Wizard = Fisher.Get();
	if (Wizard) { Wizard->Perform(EGloamAct::Throw, 0.55f, 0.4f); }
	BiteAt = GloamFish::WaitFor(Catch, Mark);
	NibblesDone = 0;
	Go(EState::Wait);
	const FVector At = OnWater(Mark);
	UGloamWaterSkin::Drop(this, At, 40.f, 1.5f, 0.3f);
	Shake(0.2f, 0.08f);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::LineCast, At);
		Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 8, 160.f, 0.5f, 0.7f);
	}
}

void AGloamFishingHole::TickWait(const FHands& Hands, float DeltaTime)
{
	using namespace GloamFishingLocal;
	const FVector At = OnWater(Mark);
	Dip = FMath::FInterpTo(Dip, State == EState::Bite ? 1.f : 0.f, DeltaTime, State == EState::Bite ? 18.f : 7.f);
	if (State == EState::Wait)
	{
		if (Hands.bPullNow && Clock > 0.4f)
		{
			Tell(LOCTEXT("TooSoon", "Too soon. Wait until the float is under"));
			Go(EState::Aim);
			return;
		}
		// It tries the bait first: a tap, no more.
		const float Next = BiteAt * (NibblesDone + 1) / (Catch.Nibbles + 1.f);
		if (NibblesDone < Catch.Nibbles && Clock >= Next)
		{
			++NibblesDone;
			Dip = 0.45f;
			Shake(0.18f, 0.07f);
			UGloamWaterSkin::Drop(this, At, 30.f, 0.8f);
		}
		if (Clock < BiteAt) { return; }
		Go(EState::Bite);
		Shake(0.85f, 0.35f);
		UGloamWaterSkin::Drop(this, At, 60.f, 4.f);
		if (UGloamFx* Fx = GetFx())
		{
			Fx->Cue(EGloamCue::FishBite, At);
			Fx->Ring(At + FVector(0.0, 0.0, 4.0), 110.f, 0.5f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 18, 260.f, 0.5f, 1.f);
		}
		return;
	}
	if (Hands.bPullNow)
	{
		// The same fish on the same pool pulls in the same way, but it has grown tired of us.
		const int32 Seed = GloamDice::Number(GetPlace().Seed, GloamDice::EWho::Fish, Done * 16 + FMath::Min(Losses, 15), PartFight);
		Cord.Begin(Catch.Fight * FMath::Pow(0.8f, static_cast<float>(Losses)), Seed);
		Beat = 0.f;
		Go(EState::Reel);
		return;
	}
	if (Clock >= BiteSeconds) { Lost(LOCTEXT("Missed", "It took the bait and went. It is still down there"), EGloamCue::SnareSet); }
}

void AGloamFishingHole::Lost(const FText& Why, EGloamCue Sound)
{
	++Losses;
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(Sound, OnWater(Mark)); }
	Tell(Why);
	bLetGo = true;
	Go(EState::Aim);
}

void AGloamFishingHole::TickReel(const FHands& Hands, float DeltaTime)
{
	using ETell = GloamFish::FLine::ETell;
	UGloamFx* Fx = GetFx();
	const FVector At = FloatSeat ? FloatSeat->GetComponentLocation() : OnWater(Mark);
	const ETell News = Cord.Step(DeltaTime, Hands.bPull);
	Dip = FMath::FInterpTo(Dip, Cord.Runs() ? 1.f : 0.25f, DeltaTime, 10.f);
	switch (News)
	{
	case ETell::RunSoon:
		Words = LOCTEXT("RunSoon", "It gathers itself...");
		Dip = 0.6f;
		Shake(0.3f, 0.1f);
		if (Fx) { Fx->Ring(At + FVector(0.0, 0.0, 4.0), 90.f, GloamFish::FLine::RunWarning, EGloamElement::Volt); }
		break;
	case ETell::Run:
		Words = LOCTEXT("Run", "It runs! Let it");
		Shake(0.6f, 0.25f);
		if (Fx) { Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 16, 300.f, 0.6f, 1.f); }
		break;
	case ETell::Snapped:
		Shake(1.f, 0.2f);
		Lost(LOCTEXT("Snapped", "The line parted. It is still down there, and more tired than before"), EGloamCue::SnareSnap);
		return;
	case ETell::Slipped:
		Lost(LOCTEXT("Slipped", "The line hung slack and it shook itself free"), EGloamCue::SnareSet);
		return;
	case ETell::Landed:
		Landed();
		return;
	default:
		break;
	}
	Beat -= DeltaTime;
	if (Beat > 0.f) { return; }
	if (Cord.IsHumming())
	{
		// One hears it, feels it and reads it. From here there is more than half a second.
		const float Over = FMath::Clamp((Cord.Strain() - GloamFish::FLine::Hums) / (1.f - GloamFish::FLine::Hums), 0.f, 1.f);
		Beat = 0.16f;
		Words = LOCTEXT("Hums", "The line hums. Let go!");
		Shake(0.35f + 0.55f * Over, 0.18f);
		if (Fx) { Fx->Cue(EGloamCue::LineHum, At, 0.95f + 0.45f * Over); }
		return;
	}
	Beat = 0.3f;
	if (Hands.bPull) { Shake(0.1f + 0.15f * Cord.Strain(), 0.12f); }
	if (!Cord.Runs())
	{
		static const FText Close = LOCTEXT("Close", "Nearly there");
		static const FText Pull = LOCTEXT("PullOn", "It tires. Pull");
		static const FText Heavy = LOCTEXT("Heavy", "Pull, and let go when the line hums");
		Words = Cord.Far() < 0.25f ? Close : (Cord.Far() < 0.6f ? Pull : Heavy);
	}
	UGloamWaterSkin::Drop(this, At, 35.f, 1.f + Cord.Strain() * 2.f);
}

void AGloamFishingHole::Landed()
{
	using namespace GloamFishingLocal;
	const FVector At = FloatSeat ? FloatSeat->GetComponentLocation() : OnWater(Mark);
	Go(EState::Show);
	Words = FText::GetEmpty();
	Shake(0.5f, 0.3f);
	UGloamWaterSkin::Drop(this, At, 80.f, 5.f);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::FishLand, At);
		Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 30, 380.f, 0.6f, 1.2f);
	}
	USceneComponent* Shown = Catch.Odd == GloamFish::EOdd::None ? CaughtSeat.Get() : PrizeSeat.Get();
	if (const GloamFish::FKind* Kind = GloamFish::Find(Catch.Fish); Kind && CaughtSeat)
	{
		Tint(CaughtBody, Kind->Colour, 0.25f);
		// As long as it is heavy, but never longer than an arm span.
		const double Size = FMath::Clamp(0.75 + 0.55 * FMath::Pow(Catch.Weight, 1.f / 3.f), 0.8, 3.2);
		CaughtSeat->SetRelativeScale3D(FVector(Size * Kind->Long, Size, Size));
	}
	if (Shown)
	{
		Shown->SetWorldLocation(At);
		Shown->SetVisibility(Catch.Odd != GloamFish::EOdd::Eel, true);
	}
	// Counted before it is shown, so that nothing which happens in these moments can take it away or give it twice.
	if (Catch.Odd == GloamFish::EOdd::None) { GiveFish(); } else { GiveOdd(); }
	NextOdd = GloamFish::EOdd::None;
	Losses = 0;
	++Done;
	if (bHarbour)
	{
		if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this)) { Hero->Change([](FGloamHeroSave& Data) { GloamFish::UseAtHarbour(Data); return true; }); }
	}
}

void AGloamFishingHole::GiveFish()
{
	using namespace GloamFishingLocal;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const GloamFish::FKind* Kind = GloamFish::Find(Catch.Fish);
	if (!Hero || !Kind) { return; }
	GloamFish::FNews News;
	const FName Id = Kind->Id;
	const float Weight = Catch.Weight;
	Hero->Change([Id, Weight, &News](FGloamHeroSave& Data) { News = GloamFish::Note(Data.Below, Id, Weight); return true; });
	const FText Words1 = FText::Format(News.bNew ? LOCTEXT("New", "{0}, {1}. New in the book") : (News.bBest ? LOCTEXT("Best", "{0}, {1}. Your heaviest") : LOCTEXT("Caught", "{0}, {1}")), Kind->Name, GloamFish::WeightWords(Weight));
	Tell(Words1, News.bNew || News.bBest ? Gold : Teal);
	if (Catch.bOwn) { Tell(LOCTEXT("Own", "It lives in no other pool on this road"), Gold); }
	if (UGloamFx* Fx = GetFx()) { Fx->CueUi(News.bNew ? EGloamCue::PickupStoried : EGloamCue::Pickup); }
}

void AGloamFishingHole::GiveOdd()
{
	using namespace GloamFishingLocal;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamWizard* Wizard = Fisher.Get();
	if (!Hero || !Wizard || !Mode) { return; }
	const GloamFish::FPlace Place = GetPlace();
	FRandomStream Dice = GloamDice::Stream(Place.Seed, GloamDice::EWho::Fish, Done, PartPrize);
	const FVector Here = Wizard->GetActorLocation();
	const FVector Feet = GloamHeights::OnFloor(Here);
	const auto Purse = [&]()
	{
		const int32 Filings = Dice.RandRange(10, 16) + FMath::Min(Hero->Data().DeepestFloor, 60);
		Hero->AddFilings(Filings);
		Tell(FText::Format(LOCTEXT("Purse", "A purse, well oiled and not yours: {0} filings"), GloamRules::ShortNumber(Filings)), Gold);
	};
	switch (Catch.Odd)
	{
	case GloamFish::EOdd::Lens:
	{
		const FGloamLens Lens = GloamRules::RollLens(Dice, bHarbour ? FMath::Max(1, Hero->Data().DeepestFloor) : Place.Floor, 0.f);
		if (!Lens.IsValid()) { Purse(); break; }
		if (bHarbour)
		{
			// Nothing lies about on the deck, so it goes straight into the tray. A full tray gets the worth of it.
			if (!Hero->AddLens(Lens)) { Purse(); break; }
			Tell(LOCTEXT("LensHome", "No fish: a lens, and it is in your tray"), Gold);
			break;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Shore, 40.f, Spot)) { Spot = Feet; }
		if (AGloamPickup* Drop = GetWorld()->SpawnActor<AGloamPickup>(AGloamPickup::StaticClass(), OnWater(Mark) + FVector(0.0, 0.0, 60.0), FRotator::ZeroRotator, Params)) { Drop->HoldLens(Lens, Spot); }
		Tell(LOCTEXT("Lens", "No fish: a lens, grown over with weed"), Gold);
		break;
	}
	case GloamFish::EOdd::Chest:
	{
		FVector Spot;
		const FVector Out = (Shore - Middle).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Shore + Out * 170.0, 90.f, Spot)) { Spot = Shore; }
		FGloamExtrasHand::PlaceChest(*Mode, Spot, 2, EGloamRarity::Etched);
		Tell(LOCTEXT("Chest", "No fish: a chest. The line held, nobody knows why"), Gold);
		break;
	}
	case GloamFish::EOdd::Eel:
	{
		FVector Spot;
		if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Shore, 60.f, Spot)) { Spot = Feet; }
		EelAt = Spot;
		EelIn = EelSeconds;
		if (UGloamFx* Fx = GetFx())
		{
			Fx->WarnCircle(Spot, EelRadius, EelSeconds);
			Fx->Cue(EGloamCue::HazardWarn, Spot);
		}
		Tell(LOCTEXT("Eel", "That is no fish. That is somebody's bad day"), FLinearColor(1.f, 0.4f, 0.3f));
		break;
	}
	default: Purse(); break;
	}
}

void AGloamFishingHole::TickShow(float DeltaTime)
{
	using namespace GloamFishingLocal;
	const AGloamWizard* Wizard = Fisher.Get();
	const bool bEel = Catch.Odd == GloamFish::EOdd::Eel;
	USceneComponent* Shown = Catch.Odd == GloamFish::EOdd::None ? CaughtSeat.Get() : PrizeSeat.Get();
	if (Shown && Wizard)
	{
		// Out of the water in an arc, and then before the hands, so that one can look at it.
		const float Part = FMath::Clamp(Clock / 0.55f, 0.f, 1.f);
		const FVector Hands = Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 55.0 + FVector(0.0, 0.0, 45.0);
		const FVector At = FMath::Lerp(OnWater(Mark), Hands, FMath::SmoothStep(0.f, 1.f, Part)) + FVector(0.0, 0.0, 130.0 * FMath::Sin(Part * UE_PI));
		const float Yaw = static_cast<float>(Wizard->GetActorRotation().Yaw) + 90.f;
		Shown->SetWorldLocationAndRotation(At, FRotator(FMath::Sin(Clock * 21.f) * 14.f * FMath::Max(0.f, 1.f - Clock / ShowSeconds), Yaw, 0.f));
	}
	if (DeltaTime < 50.f && Clock < (bEel ? 0.05f : ShowSeconds)) { return; }
	for (USceneComponent* One : { CaughtSeat.Get(), PrizeSeat.Get() }) { if (One) { One->SetVisibility(false, true); } }
	if (DeltaTime >= 50.f) { return; }                  // Stop does the rest
	// With an eel on the shore he needs his feet at once.
	if (bEel) { Stop(FText()); return; }
	if (NumLeft() <= 0)
	{
		Stop(bHarbour ? LOCTEXT("EmptyHome", "They know your bait by now. Come back after the next floor") : LOCTEXT("Empty", "The pool is empty and still"));
		return;
	}
	RefreshHandle();
	bLetGo = true;
	Mark = FVector2D::ZeroVector;
	Go(EState::Aim);
}

void AGloamFishingHole::TickEel(float DeltaTime)
{
	EelIn -= DeltaTime;
	if (EelIn > 0.f) { return; }
	EelIn = 0.f;
	FGloamFoeSpawn Spawn;
	Spawn.Kind = EGloamFoeKind::GutterEel;
	Spawn.Floor = Mode->GetFloorInfo().Floor;
	Spawn.Location = EelAt;
	Spawn.bAwake = true;
	Mode->SpawnFoe(Spawn);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::FishLand, EelAt, 0.7f);
		Fx->Motes(EGloamMote::Splash, EelAt, FVector::UpVector, 34, 420.f, 0.6f, 1.3f);
	}
}

// ---------------------------------------------------------------- What one sees

void AGloamFishingHole::TickRod(float DeltaTime)
{
	const AGloamWizard* Wizard = Fisher.Get();
	if (!Wizard || !RodSeat || !TipSeat || !FloatSeat) { return; }
	const FVector Hand = Wizard->HandAt(false);
	const bool bPlays = State == EState::Reel;
	// The float comes nearer with the fish.
	FVector At = OnWater(Mark);
	if (bPlays)
	{
		const FVector Edge = Middle + (Wizard->GetActorLocation() - Middle).GetSafeNormal2D() * Wide;
		At = FMath::Lerp(FVector(Edge.X, Edge.Y, At.Z), At, FMath::Clamp(Cord.Far(), 0.f, 1.f));
		const float Swing = FMath::Sin(Clock * (Cord.Runs() ? 13.f : 5.f)) * (Cord.Runs() ? 34.f : 14.f);
		const FVector Out = (At - Hand).GetSafeNormal2D();
		At += FVector(-Out.Y, Out.X, 0.0) * Swing;
	}
	At.Z += (State == EState::Aim ? 22.0 : 8.0) + FMath::Sin(Clock * 2.6f) * 2.0 - Dip * 16.0;
	if (State == EState::Show) { At = Hand; }
	FloatSeat->SetWorldLocation(At);

	const FVector Out = (At - Hand).GetSafeNormal2D(UE_SMALL_NUMBER, Wizard->GetActorForwardVector());
	const double Bend = bPlays ? Cord.Strain() : (State == EState::Bite ? 0.35 : 0.0);
	const FVector Way = (Out * (0.7 + 0.3 * Bend) + FVector(0.0, 0.0, 0.75 - 0.5 * Bend)).GetSafeNormal();
	const double Long = 150.0;
	RodSeat->SetWorldLocationAndRotation(Hand + Way * (Long * 0.5 - 12.0), FRotationMatrix::MakeFromZ(Way).Rotator());
	const FVector Tip = Hand + Way * (Long - 12.0);
	TipSeat->SetWorldLocation(Tip);
	// A thread from tip to float. The rope is 100 long along x and 3 thick.
	if (CordSeat && !(At - Tip).IsNearlyZero(1.0)) { CordSeat->SetWorldTransform(FTransform((At - Tip).Rotation(), (Tip + At) * 0.5, FVector((At - Tip).Size() / 100.0, 0.45, 0.45))); }
}

void AGloamFishingHole::TickQuiet(float DeltaTime)
{
	using namespace GloamFishingLocal;
	QuietBeat -= DeltaTime;
	if (QuietBeat > 0.f) { return; }
	QuietBeat = State == EState::Aim ? 0.35f : 0.9f;
	const AGloamWizard* Wizard = GetHero();
	if (!Wizard || NumLeft() <= 0 || State == EState::Reel || FVector::DistSquared2D(Wizard->GetActorLocation(), Middle) > FMath::Square(Bubbles)) { return; }
	// The same place that makes the wait short, so whoever looks before he casts is better off.
	const FVector At = OnWater(Catch.Stir);
	UGloamWaterSkin::Drop(this, At, 34.f, 1.2f);
	if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Bubble, At, FVector::UpVector, 3, 60.f, 0.5f, 0.8f, Teal); }
}

// ---------------------------------------------------------------- The wall beside the museum

void AGloamFishWall::Arrive(AGloamGameMode& InMode)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (AGloamFishWall* Me = InMode.GetWorld()->SpawnActor<AGloamFishWall>(AGloamFishWall::StaticClass(), FTransform::Identity, Params)) { Me->Mode = &InMode; }
}

void AGloamFishWall::Build()
{
	using namespace GloamFishingLocal;
	bBuilt = true;
	Put(TEXT("SM_Harbour_Noticeboard"), WallAt, -90.f);
	MakeBlock(WallAt + FVector(0.0, 0.0, 100.0), FVector(200.0, 40.0, 200.0), 0.f, true);
	MakeLight(nullptr, WallAt + FVector(0.0, -110.0, 190.0), FLinearColor(1.f, 0.7f, 0.4f), 7.f, 420.f);
	// Dark planks over the papers of the board, or nobody would see small fish on it.
	USceneComponent* Planks = MakeSeat(nullptr, WallAt + FVector(0.0, -13.0, 121.0), 0.f, FVector(0.49, 0.33, 0.2));
	Planks->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::UpVector, FVector(0.0, -1.0, 0.0)));
	Tint(MakeBody(Planks, TEXT("SM_Moor_Raft")), FLinearColor(0.10f, 0.07f, 0.05f), 0.f);
	AGloamUsable* Thing = MakeHandle(WallAt + FVector(0.0, -60.0, 0.0), LOCTEXT("WallEmpty", "Hang up your catch"), 170.f);
	Handle = Thing;
	if (Thing) { Thing->OnUsed.BindUObject(this, &AGloamFishWall::OnUsed); }
}

void AGloamFishWall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Checked -= DeltaTime;
	if (Checked > 0.f || !Mode || !Mode->IsFloorReady()) { return; }
	Checked = 0.5f;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	if (!Harbour || Harbour->Stage(EGloamPlace::Museum) < 1) { return; }
	if (!bBuilt) { Build(); }
	Refresh();
}

void AGloamFishWall::Refresh()
{
	using namespace GloamFishingLocal;
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Harbour || !Hero) { return; }
	const TMap<FName, float>& Wall = Harbour->Data().Fish;
	const TArray<GloamFish::FKind>& Kinds = GloamFish::Kinds();
	int32 Free = 0;
	for (int32 Index = 0; Index < Kinds.Num(); ++Index)
	{
		const GloamFish::FKind& Kind = Kinds[Index];
		if (GloamFish::MayHang(Hero->Data(), Wall, Kind.Id)) { ++Free; }
		const float* Weight = Wall.Find(Kind.Id);
		if (!Weight || Hung.Contains(Kind.Id)) { continue; }
		// Five rows of six, each kind at its own nail, so the gaps say what is missing.
		Hung.Add(Kind.Id);
		const double Size = FMath::Clamp(0.75 + 0.12 * FMath::Pow(*Weight, 1.f / 3.f), 0.75, 1.05);
		const FVector At = WallAt + FVector((Index % 6 - 2.5) * 31.0, -20.0, 172.0 - (Index / 6) * 24.0);
		Tint(Put(TEXT("SM_CritterFish"), At, 0.f, FVector(Size * FMath::Min(Kind.Long, 1.25f), Size, Size)), Kind.Colour, 0.35f);
	}
	if (Free == Waiting || !Handle.IsValid()) { return; }
	Waiting = Free;
	Handle->SetReady(Free > 0 && !IsLent(this) && Harbour->IsUsable());
	Handle->SetVerb(FText::Format(LOCTEXT("WallVerb", "Hang up your catch ({0} new)"), Free));
}

void AGloamFishWall::OnUsed(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	using namespace GloamFishingLocal;
	UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Harbour || !Hero || !Harbour->IsUsable() || IsLent(this)) { return; }
	TMap<FName, float> Wall = Harbour->Data().Fish;
	int32 More = 0;
	// The harbour first: should the light go out in between, a fish hangs there and is still in the bucket.
	FGloamHeroSave After = Hero->Data();
	More = GloamFish::Hang(After, Wall);
	if (More <= 0) { return; }
	if (!Harbour->Change([&Wall](FGloamHarbourSave& Data) { Data.Fish = Wall; return true; })) { return; }
	Hero->Change([&After](FGloamHeroSave& Data) { Data.Below.FishHeld = After.Below.FishHeld; return true; });
	Harbour->RefreshLasting();
	Refresh();
	Tell(FText::Format(LOCTEXT("Hung", "{0} new on the wall, {1} of {2}. The harbor is a little luckier"), More, Wall.Num(), GloamFish::NumKinds), Gold);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SetComplete, WallAt);
		Fx->Motes(EGloamMote::Star, WallAt + FVector(0.0, -40.0, 130.0), FVector::UpVector, 20, 200.f, 0.8f, 1.f, Gold);
	}
}

// ---------------------------------------------------------------- Bait

FText GloamFishing::WhyNoBait(const UObject* WorldContext, FName Fish)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	if (!Mode || !Hero || !GloamFish::Find(Fish) || Hero->Data().Below.FishHeld.FindRef(Fish) <= 0) { return LOCTEXT("NoneHeld", "None in the bucket"); }
	if (!Mode->IsFloorReady() || Mode->IsAtMooring() || FGloamExtrasHand::IsInside(WorldContext)) { return LOCTEXT("NotHere", "Bait is for the animals of a floor"); }
	const UGloamWild* Wild = UGloamWild::Get(WorldContext);
	if (!UGloamWild::IsOn() || !Wild || Wild->NumLiving() <= 0) { return LOCTEXT("NoAnimals", "No animal lives on this floor"); }
	return FText::GetEmpty();
}

bool GloamFishing::LayBait(const UObject* WorldContext, FName Fish)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(WorldContext);
	const AGloamWizard* Wizard = AGloamWizard::Find(WorldContext);
	const GloamFish::FKind* Kind = GloamFish::Find(Fish);
	if (!Mode || !Hero || !Wizard || !Wizard->IsUp() || !Kind || !WhyNoBait(WorldContext, Fish).IsEmpty()) { return false; }
	const FVector Wanted = Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 110.0;
	FVector At;
	if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Wanted, 40.f, At)) { At = Wizard->GetActorLocation(); }
	At = GloamHeights::OnFloor(At);
	const float Weight = Hero->Data().Below.FishBest.FindRef(Fish);
	const int32 Coming = UGloamWild::Bait(WorldContext, At, Kind->Draws, 1.f + FMath::Min(Weight, 10.f) * 0.1f);
	UGloamUi* Ui = UGloamUi::Get(WorldContext);
	Hero->Change([Fish](FGloamHeroSave& Data)
	{
		int32& Held = Data.Below.FishHeld.FindOrAdd(Fish);
		if (--Held <= 0) { Data.Below.FishHeld.Remove(Fish); }
		return true;
	});
	AGloamBait::Arrive(*Mode, At, *Kind);
	if (Ui)
	{
		Ui->Toast(Coming > 0 ? FText::Format(LOCTEXT("Coming", "{0} laid out. Something lifts its nose"), Kind->Name) : FText::Format(LOCTEXT("NobodyNear", "{0} laid out. Nobody near enough to smell it yet"), Kind->Name), GloamFishingLocal::Teal);
	}
	return true;
}

void AGloamBait::Arrive(AGloamGameMode& InMode, const FVector& InAt, const GloamFish::FKind& Kind)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamBait* Me = InMode.GetWorld()->SpawnActor<AGloamBait>(AGloamBait::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Place = InAt;
	Me->Left = GloamFishingLocal::BaitSeconds;
	UStaticMeshComponent* Body = Me->Put(TEXT("SM_CritterFish"), InAt + FVector(0.0, 0.0, 7.0), FMath::FRandRange(0.f, 360.f), FVector(1.5 * FMath::Min(Kind.Long, 1.5f), 1.5, 1.5));
	Me->Tint(Body, Kind.Colour, 0.2f);
	if (USceneComponent* Seat = Body ? Body->GetAttachParent() : nullptr) { Seat->AddLocalRotation(FRotator(0.f, 0.f, 84.f)); }         // it lies on its side
	if (UGloamFx* Fx = Me->GetFx()) { Fx->Cue(EGloamCue::FishLand, InAt, 0.85f); }
}

void AGloamBait::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Left -= DeltaTime;
	if (Left <= 0.f) { Destroy(); return; }
	Beat -= DeltaTime;
	if (Beat > 0.f) { return; }
	Beat = 0.7f;
	// The smell, for eyes.
	if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Spore, Place + FVector(0.0, 0.0, 20.0), FVector::UpVector, 2, 45.f, 0.6f, 0.8f, FLinearColor(0.6f, 0.75f, 0.5f)); }
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamFishingLocal
{
	using FArgs = TArray<FString>;

	AGloamFishingHole* PoolOr(UWorld* World)
	{
		AGloamFishingHole* Pool = AGloamFishingHole::Find(World);
		if (!Pool) { UE_LOG(LogGloam, Display, TEXT("FISHING: no pool here. Gloam.Fishing.Force 1, then a new floor; or the harbour")); }
		return Pool;
	}

	void Stand(AGloamWizard& Wizard, const FVector& At, const FVector& Look)
	{
		const FVector Way = (Look - At).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		Wizard.TeleportTo(FVector(At.X, At.Y, Wizard.GetActorLocation().Z), Way.Rotation(), false, true);
	}

	void RunForce(const FArgs& Args, UWorld* World)
	{
		bForce = Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0;
		UE_LOG(LogGloam, Display, TEXT("FISHING: the next floors %s"), bForce ? TEXT("have a pool, wet or not") : TEXT("have one when their number says so"));
	}

	void RunGo(const FArgs& Args, UWorld* World)
	{
		const AGloamFishingHole* Pool = PoolOr(World);
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		if (Pool && Wizard) { Stand(*Wizard, Pool->GetShore(), Pool->GetMiddle()); }
	}

	void RunBegin(const FArgs& Args, UWorld* World)
	{
		AGloamFishingHole* Pool = PoolOr(World);
		AGloamFishingHole::PlaysAlone() = Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0;
		if (!Pool) { return; }
		if (!Pool->IsFishing()) { Pool->Begin(AGloamWizard::Find(World)); }
	}

	void RunOdd(const FArgs& Args, UWorld* World)
	{
		AGloamFishingHole* Pool = PoolOr(World);
		if (!Pool || Args.Num() == 0) { return; }
		using EOdd = GloamFish::EOdd;
		const FString& Word = Args[0];
		Pool->SetOdd(Word == TEXT("lens") ? EOdd::Lens : Word == TEXT("chest") ? EOdd::Chest : Word == TEXT("eel") ? EOdd::Eel : Word == TEXT("purse") ? EOdd::Purse : EOdd::None);
	}

	void RunRefill(const FArgs& Args, UWorld* World)
	{
		if (AGloamFishingHole* Pool = PoolOr(World)) { Pool->SetDone(0); }
	}

	void RunReport(const FArgs& Args, UWorld* World)
	{
		const AGloamFishingHole* Pool = PoolOr(World);
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Pool || !Hero) { return; }
		const GloamFish::FPlace Place = Pool->GetPlace();
		UE_LOG(LogGloam, Display, TEXT("FISHING: %d left, region %d, watch %d, weather %d, own kind %s, %d of %d kinds known"), Pool->NumLeft(), GloamIndex(Place.Biome), GloamIndex(Place.Watch), GloamIndex(Place.Weather),
			*GloamFish::OwnOf(Place.HeroSeed, Place.Floor).ToString(), GloamFish::Known(Hero->Data().Below), GloamFish::NumKinds);
		for (int32 Index = 0; Index < GloamFish::CatchesEach; ++Index)
		{
			const GloamFish::FCatch One = GloamFish::CatchOf(Place, Index);
			UE_LOG(LogGloam, Display, TEXT("FISHING:   %d: %s, %.2f kg, odd %d, fight %.2f, waits %.1f s%s"), Index + 1, *One.Fish.ToString(), One.Weight, static_cast<int32>(One.Odd), One.Fight, One.Wait, One.bOwn ? TEXT(", only here") : TEXT(""));
		}
		for (const GloamFish::FKind* One : GloamFish::BitesAt(Place)) { UE_LOG(LogGloam, Display, TEXT("FISHING:   may bite: %s"), *One->Id.ToString()); }
	}

	// Only for a hero that is never saved.
	void RunFill(const FArgs& Args, UWorld* World)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Game || !Hero || !Game->IsTemporary()) { UE_LOG(LogGloam, Display, TEXT("FISHING: only for the hero of a tour (Gloam.PlayAs)")); return; }
		const int32 Many = Args.Num() > 0 ? FMath::Clamp(FCString::Atoi(*Args[0]), 1, GloamFish::NumKinds) : 18;
		Hero->Change([Many](FGloamHeroSave& Data)
		{
			FRandomStream Dice(77);
			for (int32 Index = 0; Index < Many; ++Index)
			{
				const GloamFish::FKind& Kind = GloamFish::Kinds()[Index];
				for (int32 Time = Dice.RandRange(1, 4); Time > 0; --Time) { GloamFish::Note(Data.Below, Kind.Id, Dice.FRandRange(Kind.Least, Kind.Most)); }
			}
			return true;
		});
	}

	void RunBait(const FArgs& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		FName Fish = Args.Num() > 0 ? FName(*Args[0]) : FName();
		if (Fish.IsNone()) { for (const TPair<FName, int32>& One : Hero->Data().Below.FishHeld) { if (One.Value > 0) { Fish = One.Key; break; } } }
		const FText Why = GloamFishing::WhyNoBait(World, Fish);
		if (!Why.IsEmpty()) { UE_LOG(LogGloam, Display, TEXT("FISHING: %s"), *Why.ToString()); return; }
		GloamFishing::LayBait(World, Fish);
	}

	void RunWall(const FArgs& Args, UWorld* World)
	{
		AGloamWizard* Wizard = AGloamWizard::Find(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (Wizard && Mode && Mode->IsAtMooring()) { Stand(*Wizard, WallAt + FVector(0.0, -170.0, 0.0), WallAt); }
	}

	FAutoConsoleCommandWithWorldAndArgs ForceCommand(TEXT("Gloam.Fishing.Force"), TEXT("Every floor made from now on has a still pool (1, 0 as usual)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunForce));
	FAutoConsoleCommandWithWorldAndArgs GoCommand(TEXT("Gloam.Fishing.Go"), TEXT("Stand at the pool"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunGo));
	FAutoConsoleCommandWithWorldAndArgs AutoCommand(TEXT("Gloam.Fishing.Auto"), TEXT("Begin to fish. 1 (or nothing): it plays by itself; 0: with the pad"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunBegin));
	FAutoConsoleCommandWithWorldAndArgs OddCommand(TEXT("Gloam.Fishing.Odd"), TEXT("The next catch is no fish: lens, chest, eel or purse"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunOdd));
	FAutoConsoleCommandWithWorldAndArgs RefillCommand(TEXT("Gloam.Fishing.Refill"), TEXT("The pool has its three catches again"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunRefill));
	FAutoConsoleCommandWithWorldAndArgs ReportCommand(TEXT("Gloam.Fishing.Report"), TEXT("What is in this pool, and what may bite now"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunReport));
	FAutoConsoleCommandWithWorldAndArgs FillFishCommand(TEXT("Gloam.Fishing.Fill"), TEXT("So many kinds are in the book and the bucket of a hero of a tour (18)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunFill));
	FAutoConsoleCommandWithWorldAndArgs BaitCommand(TEXT("Gloam.Fishing.Bait"), TEXT("Lay a held fish out as bait: Gloam.Fishing.Bait [kind]"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunBait));
	FAutoConsoleCommandWithWorldAndArgs WallCommand(TEXT("Gloam.Fishing.Wall"), TEXT("Stand before the wall of fish at the harbor (museum from its first stage on)"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunWall));
}
#endif

#undef LOCTEXT_NAMESPACE
