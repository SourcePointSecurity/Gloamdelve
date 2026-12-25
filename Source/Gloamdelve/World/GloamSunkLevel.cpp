// The sunk level: where it lies, what the hero breathes there, and the hooks by which the water reaches blows, shots and foes.
#include "World/GloamSunkLevel.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeHand.h"
#include "Hero/GloamFeel.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamReactions.h"
#include "World/GloamDoors.h"
#include "World/GloamFloorParts.h"
#include "World/GloamFlowGrid.h"
#include "World/GloamLayout.h"
#include "World/GloamPlants.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

#define LOCTEXT_NAMESPACE "GloamSunkLevel"

namespace GloamSunkLocal
{
	const FLinearColor Cold(0.45f, 0.75f, 1.f);
	const FLinearColor Deep(0.16f, 0.62f, 0.72f);
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	// Who was struck a moment ago. A fixed list: this is asked in the middle of a blow, and nothing may be allocated there. When it is
	// full the entry that ends first makes room, and one foe is forgotten a little early.
	template <int32 Size>
	struct TMemory
	{
		struct FOne { TWeakObjectPtr<const AActor> Who; double Until = 0.0; };
		FOne List[Size];

		bool Holds(const AActor& Who, double Now) const
		{
			for (const FOne& One : List) { if (One.Until > Now && One.Who.Get() == &Who) { return true; } }
			return false;
		}
		void Put(const AActor& Who, double Until)
		{
			FOne* Best = &List[0];
			for (FOne& One : List)
			{
				if (One.Who.Get() == &Who) { Best = &One; break; }
				if (One.Until < Best->Until) { Best = &One; }
			}
			Best->Who = &Who;
			Best->Until = Until;
		}
		void Drop(const AActor& Who) { for (FOne& One : List) { if (One.Who.Get() == &Who) { One.Until = 0.0; } } }
		void Clear() { for (FOne& One : List) { One = FOne(); } }
	};

	// The floor that is loaded. One game, one floor.
	struct FNow
	{
		bool bOn = false;
		int32 Width = 0;
		int32 Height = 0;
		TArray<bool> Under;                             // for each cell, those of shut side rooms as well
		TArray<FIntPoint> Bells;
		GloamSunk::FBreath Breath;
		bool bBelow = false;                            // the hero, now
		bool bTold = false;
		bool bLowSaid = false;
		bool bAir = false;
		bool bInDodge = false;
		FVector KickWay = FVector::ZeroVector;
		TMemory<48> Embers;
		TMemory<48> Lifted;
		mutable int32 LineSecond = INDEX_NONE;          // the words are made once a second, not once a picture
		mutable FText LineText;
	};
	FNow& Now()
	{
		static FNow One;
		return One;
	}

	bool IsLocked(TConstArrayView<GloamSunk::FEdge> Locked, const FIntPoint& A, const FIntPoint& B)
	{
		for (const GloamSunk::FEdge& One : Locked) { if ((One.A == A && One.B == B) || (One.A == B && One.B == A)) { return true; } }
		return false;
	}

	// Steps on foot over the cells of one level. Out has a number for each cell and is INDEX_NONE where there was none in reach.
	struct FWalk
	{
		const FGloamLayout& Layout;
		int32 Level;
		TConstArrayView<GloamSunk::FEdge> Locked;
		TArray<int32> Steps;
		TArray<FIntPoint> Queue;

		bool Is(const FIntPoint& C) const { return Layout.IsOpen(C) && Layout.Levels.LevelOf(C) == Level; }
		void From(TConstArrayView<FIntPoint> Roots, int32 Most)
		{
			Steps.Init(INDEX_NONE, Layout.Width * Layout.Height);
			Queue.Reset();
			for (const FIntPoint& C : Roots) { if (Is(C) && Steps[C.Y * Layout.Width + C.X] == INDEX_NONE) { Steps[C.Y * Layout.Width + C.X] = 0; Queue.Add(C); } }
			for (int32 Head = 0; Head < Queue.Num(); ++Head)
			{
				const FIntPoint C = Queue[Head];
				const int32 Here = Steps[C.Y * Layout.Width + C.X];
				if (Here >= Most) { continue; }
				for (const FIntPoint& Way : Ways)
				{
					const FIntPoint To = C + Way;
					if (!Is(To) || Steps[To.Y * Layout.Width + To.X] != INDEX_NONE || IsLocked(Locked, C, To)) { continue; }
					Steps[To.Y * Layout.Width + To.X] = Here + 1;
					Queue.Add(To);
				}
			}
		}
	};

	TArray<GloamSunk::FEdge> LockedOf(const AGloamGameMode& Mode)
	{
		TArray<GloamSunk::FEdge> Out;
		const AGloamDoors* Doors = AGloamDoors::Find(&Mode);
		if (!Doors) { return Out; }
		for (const FGloamDoorPlan& Door : Doors->GetPlan().Doors)
		{
			if (Door.Use == EGloamDoorUse::Plain) { continue; }
			for (int32 Index = 0; Index < Door.At.Inside.Num() && Index < Door.At.Outside.Num(); ++Index) { Out.Add({ Door.At.Inside[Index], Door.At.Outside[Index] }); }
		}
		return Out;
	}

	void Drain(AGloamWizard& Wizard, float Share)
	{
		const float Left = Wizard.HealthFraction() - Share;
		if (UGloamUi* Ui = UGloamUi::Get(&Wizard)) { Ui->Number(Wizard.GetActorLocation(), Share * Wizard.GetMaxHealth(), false, EGloamElement::Brine, true); }
		if (Left > 0.01f) { FGloamExtrasHand::SetHealth(Wizard, Left); return; }
		// The last of it goes the way every blow goes, so that whatever saves a hero may still do it.
		FGloamHit Hit;
		Hit.Amount = Wizard.GetMaxHealth() * 20.f;
		Hit.Element = EGloamElement::Brine;
		Hit.bStatus = false;
		Hit.Origin = Wizard.GetActorLocation();
		Wizard.TakeHit(Hit, nullptr);
	}
}

// ---------------------------------------------------------------- Breath

void GloamSunk::FBreath::Fill(float InMost)
{
	Most = FMath::IsFinite(InMost) ? FMath::Clamp(InMost, 10.f, 600.f) : BreathSeconds;
	Left = Most;
	Beat = 0.f;
}

void GloamSunk::FBreath::Give(float Seconds)
{
	if (FMath::IsFinite(Seconds) && Seconds > 0.f) { Left = FMath::Min(Most, Left + Seconds); }
}

float GloamSunk::FBreath::Step(float DeltaTime, bool bAir)
{
	if (!FMath::IsFinite(DeltaTime) || DeltaTime <= 0.f) { return 0.f; }
	if (bAir)
	{
		Left = FMath::Min(Most, Left + Most / FillSeconds * DeltaTime);
		Beat = 0.f;
		return 0.f;
	}
	Left = FMath::Max(0.f, Left - DeltaTime);
	if (Left > 0.f) { Beat = 0.f; return 0.f; }
	Beat += FMath::Min(DeltaTime, DrainBeat);           // a long picture costs one beat at most
	if (Beat < DrainBeat) { return 0.f; }
	Beat -= DrainBeat;
	return DrainShare * DrainBeat;
}

void GloamSunk::FBreath::Restore(float InMost, float InLeft)
{
	Fill(InMost);
	if (FMath::IsFinite(InLeft)) { Left = FMath::Clamp(InLeft, 0.f, Most); }
}

float GloamSunk::BreathOf(const FGloamHeroSave& Hero) { return BreathSeconds + GloamErrands::MoreBreath(Hero); }

// ---------------------------------------------------------------- Where the bells stand

TArray<FIntPoint> GloamSunk::Bells(const FGloamLayout& Layout, int32 Level, TFunctionRef<bool(const FIntPoint&)> IsTaken, TConstArrayView<FEdge> Locked)
{
	using namespace GloamSunkLocal;
	TArray<FIntPoint> Out;
	const int32 Cells = Layout.Width * Layout.Height;
	if (Level < 0 || Level >= Layout.Levels.Num() || Cells <= 0 || Layout.Cells.Num() != Cells) { return Out; }

	// How much one would mind a bell in each cell. 0 is the open floor of a plain room, 3 a cell that belongs to somebody else or lies behind a
	// wall: only when nothing else is near enough.
	TArray<uint8> Mind;
	Mind.Init(3, Cells);
	for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
	{
		const FGloamRoom& Room = Layout.Rooms[Index];
		for (const FIntPoint& C : Room.Cells) { if (Layout.InGrid(C)) { Mind[C.Y * Layout.Width + C.X] = Room.Set == EGloamRoomSet::None && C != Room.Centre ? 0 : 1; } }
	}
	FWalk Near{ Layout, Level, Locked };
	FWalk Reach{ Layout, Level, Locked };
	TArray<bool> Open;
	Open.Init(false, Cells);
	int32 Left = 0;
	for (int32 Index = 0; Index < Cells; ++Index)
	{
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		if (!Near.Is(C)) { continue; }
		Open[Index] = true;
		++Left;
		if (Layout.At(C) == EGloamCell::Passage) { Mind[Index] = FMath::Min<uint8>(Mind[Index], 2); }
		if (IsTaken(C) || Layout.Levels.IsMouth(C, 1)) { Mind[Index] = 3; }
		for (const FGloamNook& Nook : Layout.Secrets) { if (Nook.Holds(C)) { Mind[Index] = 3; } }
	}

	// The first cell without air gets the bell that helps the most cells besides. Every round covers at least the cell it began with.
	for (int32 First = 0; First < Cells && Left > 0; ++First)
	{
		if (!Open[First]) { continue; }
		const FIntPoint From(First % Layout.Width, First / Layout.Width);
		Near.From(MakeArrayView(&From, 1), BellSteps);
		FIntPoint Best = From;
		int32 BestMind = MAX_int32;
		int32 BestCount = 0;
		for (const FIntPoint& C : Near.Queue)
		{
			const int32 Minds = Mind[C.Y * Layout.Width + C.X];
			if (Minds > BestMind) { continue; }
			Reach.From(MakeArrayView(&C, 1), BellSteps);
			int32 Count = 0;
			for (const FIntPoint& Other : Reach.Queue) { Count += Open[Other.Y * Layout.Width + Other.X] ? 1 : 0; }
			if (Minds < BestMind || Count > BestCount) { Best = C; BestMind = Minds; BestCount = Count; }
		}
		Out.Add(Best);
		Reach.From(MakeArrayView(&Best, 1), BellSteps);
		for (const FIntPoint& Other : Reach.Queue)
		{
			bool& bOpen = Open[Other.Y * Layout.Width + Other.X];
			Left -= bOpen ? 1 : 0;
			bOpen = false;
		}
	}
	return Out;
}

int32 GloamSunk::Furthest(const FGloamLayout& Layout, int32 Level, TConstArrayView<FIntPoint> Hung, TConstArrayView<FEdge> Locked)
{
	GloamSunkLocal::FWalk Walk{ Layout, Level, Locked };
	Walk.From(Hung, MAX_int32);
	int32 Most = 0;
	for (int32 Index = 0; Index < Walk.Steps.Num(); ++Index)
	{
		if (!Walk.Is(FIntPoint(Index % Layout.Width, Index / Layout.Width))) { continue; }
		if (Walk.Steps[Index] == INDEX_NONE) { return MAX_int32; }
		Most = FMath::Max(Most, Walk.Steps[Index]);
	}
	return Most;
}

// ---------------------------------------------------------------- What the water does to everybody

bool GloamSunk::IsOn() { return GloamSunkLocal::Now().bOn; }

bool GloamSunk::IsSunk(const FIntPoint& Cell)
{
	const GloamSunkLocal::FNow& Now = GloamSunkLocal::Now();
	return Now.bOn && Cell.X >= 0 && Cell.Y >= 0 && Cell.X < Now.Width && Cell.Y < Now.Height && Now.Under[Cell.Y * Now.Width + Cell.X];
}

bool GloamSunk::IsUnder(const FVector& At)
{
	const GloamSunkLocal::FNow& Now = GloamSunkLocal::Now();
	if (!Now.bOn) { return false; }
	// As FGloamFloorInfo::WorldToCell.
	return IsSunk(FIntPoint(FMath::FloorToInt32(At.X / GloamConst::CellSize + Now.Width * 0.5f), FMath::FloorToInt32(At.Y / GloamConst::CellSize + Now.Height * 0.5f)));
}

bool GloamSunk::Smothers(const AGloamCreature& Who)
{
	GloamSunkLocal::FNow& Now = GloamSunkLocal::Now();
	if (!Now.bOn || Who.IsScorched() || !IsUnder(Who.GetActorLocation()) || !Who.GetWorld()) { return false; }
	const double Time = Who.GetWorld()->GetTimeSeconds();
	if (Now.Embers.Holds(Who, Time)) { Now.Embers.Drop(Who); return false; }
	Now.Embers.Put(Who, Time + ScorchMemory);
	if (UGloamFx* Fx = UGloamFx::Get(&Who)) { Fx->Motes(EGloamMote::Bubble, Who.GetActorLocation() + FVector(0.0, 0.0, 30.0), FVector::UpVector, 8, 170.f, 0.6f); }
	return true;
}

GloamReactions::FRow GloamSunk::Shock(const GloamReactions::FRow& Row, const FVector& At)
{
	GloamReactions::FRow Out = Row;
	if (IsUnder(At)) { Out.BodyGap = FMath::Max(Out.BodyGap, ShockGap); }
	return Out;
}

bool GloamSunk::Bubbles(AGloamFoe& Foe)
{
	GloamSunkLocal::FNow& Now = GloamSunkLocal::Now();
	const FVector Middle = Foe.GetActorLocation();
	const AGloamGameMode* Mode = Now.bOn && IsUnder(Middle) ? AGloamGameMode::Get(&Foe) : nullptr;
	if (!Mode || !Foe.GetWorld()) { return false; }
	const double Time = Foe.GetWorld()->GetTimeSeconds();
	UGloamFx* Fx = UGloamFx::Get(&Foe);
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* One = Entry.Get();
		if (!One || !One->IsUp() || One->IsBuried() || FVector::DistSquared2D(One->GetActorLocation(), Middle) > FMath::Square(BubbleRadius) || Now.Lifted.Holds(*One, Time)) { continue; }
		Now.Lifted.Put(*One, Time + BubbleRest);
		++Count;
		FGloamFoeHand::Stagger(*One, BubbleSeconds);
		// A boss is shaken at most: it stays on its feet.
		if (const UCharacterMovementComponent* Legs = One->GetCharacterMovement(); Legs && Legs->IsMovingOnGround() && !One->IsBoss()) { One->LaunchCharacter(FVector(0.0, 0.0, 330.0), false, true); }
		if (Fx) { Fx->Motes(EGloamMote::Bubble, One->GetActorLocation() - FVector(0.0, 0.0, 40.0), FVector::UpVector, 16, 240.f, 0.5f, 1.3f); }
	}
	if (Count == 0) { return false; }
	if (Fx)
	{
		Fx->Ring(FVector(Middle.X, Middle.Y, 0.0), BubbleRadius, 0.4f, EGloamElement::Brine);
		Fx->Cue(EGloamCue::AirBell, Middle, 0.7f);
	}
	return true;
}

void GloamSunk::FoeFell(const FVector& At) { if (GloamSunkLocal::Now().bBelow && IsUnder(At)) { GloamSunkLocal::Now().Breath.Give(BreathPerFoe); } }
void GloamSunk::Give(float Seconds) { if (GloamSunkLocal::Now().bBelow) { GloamSunkLocal::Now().Breath.Give(Seconds); } }

void GloamSunk::AddLoud(const FGloamLayout& Layout, const FGloamFloorInfo& Info, TArray<int32>& Rooms)
{
	if (Info.Below.SunkLevel == INDEX_NONE) { return; }
	for (int32 Room = 0; Room < Layout.Rooms.Num(); ++Room) { if (Layout.Levels.LevelOf(Layout.Rooms[Room].Centre) == Info.Below.SunkLevel) { Rooms.AddUnique(Room); } }
}

// ---------------------------------------------------------------- Bells, light and colour

AGloamSunkWater::AGloamSunkWater()
{
	PrimaryActorTick.bCanEverTick = true;
	Veil = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Veil"));
	Veil->SetupAttachment(Base);
	Veil->bUnbound = true;
	Veil->Priority = 5.f;                               // over the grade of the floor, which has none
	Veil->BlendWeight = 0.f;
	Veil->bEnabled = false;
	FPostProcessSettings& Look = Veil->Settings;
	Look.bOverride_SceneColorTint = true;
	Look.SceneColorTint = FLinearColor(0.62f, 0.95f, 1.f);
	Look.bOverride_ColorSaturation = true;
	Look.ColorSaturation = FVector4(0.82, 0.96, 1.05, 1.0);
	Look.bOverride_VignetteIntensity = true;
	Look.VignetteIntensity = 0.75f;
	Look.bOverride_SceneFringeIntensity = true;
	Look.SceneFringeIntensity = 0.9f;
}

void AGloamSunkWater::Fill(AGloamGameMode& InMode, const TArray<FIntPoint>& Cells)
{
	Mode = &InMode;
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	for (const FIntPoint& Cell : Cells)
	{
		const FVector At = Info.CellToWorld(Cell);
		Bells.Add(At);
		Put(TEXT("SM_Harbour_AirBell"), At, static_cast<float>((Cell.X * 73 + Cell.Y * 151) % 360));
		MakeLight(nullptr, At + FVector(0.0, 0.0, 170.0), FLinearColor(0.65f, 0.95f, 1.f), 26.f, 720.f);
	}
	Shimmer = MakeLight(nullptr, FVector(0.0, 0.0, 420.0), GloamSunkLocal::Deep, 0.f, 1500.f);
}

int32 AGloamSunkWater::BellAt(const FVector& At) const
{
	for (int32 Index = 0; Index < Bells.Num(); ++Index) { if (FVector::DistSquared2D(Bells[Index], At) < FMath::Square(GloamSunk::BellReach)) { return Index; } }
	return INDEX_NONE;
}

void AGloamSunkWater::Surface(bool bUnder)
{
	bBelow = bUnder;
	const AGloamWizard* Wizard = GetHero();
	UGloamFx* Fx = GetFx();
	if (!Wizard || !Fx) { return; }
	const FVector At = Wizard->GetActorLocation();
	Fx->Cue(bUnder ? EGloamCue::Plunge : EGloamCue::Surfacing, At);
	Fx->Motes(bUnder ? EGloamMote::Bubble : EGloamMote::Splash, At, FVector::UpVector, 40, 300.f, 0.7f, 1.3f);
}

void AGloamSunkWater::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const float Goal = bBelow ? 1.f : 0.f;
	Depth = FMath::FInterpConstantTo(Depth, Goal, DeltaTime, 1.6f);
	Veil->bEnabled = Depth > 0.f;
	Veil->BlendWeight = Depth;
	const AGloamWizard* Wizard = GetHero();
	if (Shimmer)
	{
		// Slow waves over a level that has no sky: three of them, so that the eye finds no beat in it.
		Clock += DeltaTime;
		const float Wave = 1.f + 0.16f * FMath::Sin(Clock * 1.3f) + 0.10f * FMath::Sin(Clock * 2.9f + 1.f) + 0.06f * FMath::Sin(Clock * 5.3f);
		Shimmer->SetIntensity(Depth * 24.f * Wave);
		if (Wizard && Depth > 0.f) { Shimmer->SetRelativeLocation(Wizard->GetActorLocation() + FVector(90.0 * FMath::Sin(Clock * 0.7f), 90.0 * FMath::Cos(Clock * 0.9f), 420.0)); }
	}
	UGloamFx* Fx = GetFx();
	if (!Fx || !Wizard || !bBelow) { return; }
	const FVector Here = Wizard->GetActorLocation();
	NextBubble -= DeltaTime;
	if (NextBubble <= 0.f)
	{
		NextBubble = GloamSunkLocal::Now().Breath.Share() < GloamSunk::LowShare ? 0.16f : 0.42f;
		Fx->Motes(EGloamMote::Bubble, Here + FVector(0.0, 0.0, 60.0), FVector::UpVector, 2, 110.f, 0.3f);
		// And out of the ground, anywhere around him.
		Fx->Motes(EGloamMote::Bubble, FVector(Here.X + FMath::FRandRange(-900.f, 900.f), Here.Y + FMath::FRandRange(-900.f, 900.f), 5.0), FVector::UpVector, 3, 130.f, 0.25f, 0.8f);
	}
	NextBell -= DeltaTime;
	if (NextBell <= 0.f)
	{
		NextBell = 0.35f;
		for (const FVector& Bell : Bells) { if (FVector::DistSquared2D(Bell, Here) < FMath::Square(1600.0)) { Fx->Motes(EGloamMote::Bubble, Bell + FVector(0.0, 0.0, 30.0), FVector::UpVector, 4, 170.f, 0.4f, 1.1f); } }
	}
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamSunkLocal
{
	struct FPartSunk : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartSunk"; }
		virtual void Opens() override { GloamBelow::Open(GloamBelow::EPart::Sunk); }

		virtual void Keep(AGloamGameMode& Mode) override
		{
			FNow& One = Now();
			One = FNow();
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			const int32 Level = Info.Below.SunkLevel;
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Mode);
			TSet<FIntPoint>* Taken = FGloamExtrasHand::Taken(Mode);
			if (Level == INDEX_NONE || !Layout.Levels.Levels.IsValidIndex(Level) || Layout.Cells.Num() == 0 || !Taken) { return; }

			One.bOn = true;
			One.Width = Layout.Width;
			One.Height = Layout.Height;
			One.Under.SetNumUninitialized(Layout.Cells.Num());
			for (int32 Index = 0; Index < One.Under.Num(); ++Index) { One.Under[Index] = Layout.Levels.LevelOf(FIntPoint(Index % Layout.Width, Index / Layout.Width)) == Level; }

			// The doors are known by now, so no bell counts that lies behind a lock.
			const FGloamLayout Whole = GloamLayouts::OpenAll(Layout, Info.Event == EGloamEvent::SunkenVault && Layout.Vault.IsValid());
			const auto IsTaken = [&](const FIntPoint& C)
			{
				return Taken->Contains(C) || C == Info.Start || C == Info.Exit || C == Layout.EventCell || C == Layout.ShrineCell || C == Info.Below.MachineCell || Layout.ChestCells.Contains(C)
					|| Layout.LampCells.Contains(C) || Info.MoreExits.Contains(C) || Info.Below.Pools.Contains(C)
					|| Layout.HazardCells.ContainsByPredicate([&C](const FIntPoint& Hazard) { return FMath::Max(FMath::Abs(Hazard.X - C.X), FMath::Abs(Hazard.Y - C.Y)) <= 1; });
			};
			One.Bells = GloamSunk::Bells(Whole, Level, IsTaken, LockedOf(Mode));
			Taken->Append(One.Bells);
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!Now().bOn || !Mode.GetWorld()) { return; }
			if (AGloamSunkWater* Water = Mode.GetWorld()->SpawnActor<AGloamSunkWater>()) { Water->Fill(Mode, Now().Bells); }
		}

		virtual void Ready(AGloamGameMode& Mode) override
		{
			FNow& One = Now();
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			if (!One.bOn || Info.IsMooring()) { return; }
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			const float Spent = FMath::Max(0.f, One.Breath.Most - One.Breath.Left);         // Read has been here, if there was something to read
			const float Most = Hero ? GloamSunk::BreathOf(Hero->Data()) : GloamSunk::BreathSeconds;
			One.Breath.Restore(Most, Most - Spent);
			if (AGloamPlants* Plants = AGloamPlants::Find(&Mode)) { Plants->OnBreath.AddLambda([](float Seconds) { GloamSunk::Give(Seconds); }); }
			UE_LOG(LogGloam, Log, TEXT("Floor %d: level %d of %d lies under water, %d bells"), Info.Floor, Info.Below.SunkLevel + 1, FGloamExtrasHand::Layout(Mode).Levels.Num(), One.Bells.Num());
			if (UGloamUi* Ui = One.bTold ? nullptr : UGloamUi::Get(&Mode)) { Ui->Toast(LOCTEXT("Told", "One level of this floor lies under water"), Cold); }
		}

		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override
		{
			FNow& One = Now();
			if (!One.bOn || Mode.GetFloorInfo().IsMooring()) { return; }
			AGloamWizard* Wizard = AGloamWizard::Find(&Mode);
			AGloamSunkWater* Water = GloamFindOne<AGloamSunkWater>(&Mode);
			if (!Wizard || !Wizard->IsUp() || !Water) { return; }
			const FVector Here = Wizard->GetActorLocation();
			UGloamFx* Fx = UGloamFx::Get(&Mode);
			UGloamUi* Ui = UGloamUi::Get(&Mode);

			const bool bUnder = GloamSunk::IsUnder(Here);
			if (bUnder != One.bBelow)
			{
				One.bBelow = bUnder;
				One.bInDodge = false;
				One.KickWay = FVector::ZeroVector;
				Water->Surface(bUnder);
				if (!bUnder) { One.Breath.Fill(One.Breath.Most); One.bLowSaid = false; }
				else if (!One.bTold && Ui)
				{
					One.bTold = true;
					Ui->Toast(LOCTEXT("Rules", "Hold your breath. The bells have air, and every foe that falls gives you a little"), Cold);
				}
			}
			if (!bUnder) { return; }

			GloamHeroBonds::Slow(*Wizard, GloamSunk::PaceLoss, 0.2f);
			const bool bAir = Water->BellAt(Here) != INDEX_NONE;
			if (bAir && !One.bAir && Fx) { Fx->Cue(EGloamCue::AirBell, Here); }
			One.bAir = bAir;
			if (const float Share = One.Breath.Step(DeltaTime, bAir); Share > 0.f) { Drain(*Wizard, Share); }
			if (One.Breath.Share() < GloamSunk::LowShare && !One.bLowSaid)
			{
				One.bLowSaid = true;
				if (Fx) { Fx->CueUi(EGloamCue::HeartBeat); }
				if (Ui) { Ui->Toast(LOCTEXT("Low", "Air! The bells are on the map"), Cold); }
			}
			if (One.Breath.Share() > 0.6f) { One.bLowSaid = false; }

			// Water carries: a dodge goes on for half its length once it has ended.
			const bool bNow = FGloamExtrasHand::InDodge(*Wizard);
			if (bNow) { One.KickWay = Wizard->GetVelocity().GetSafeNormal2D(); }
			else if (One.bInDodge && !One.KickWay.IsNearlyZero() && Wizard->IsUp())
			{
				Wizard->Rush(One.KickWay, GloamFeel::DodgeLength * GloamSunk::GlideMore, GloamSunk::GlideSeconds, true);
				if (Fx) { Fx->Motes(EGloamMote::Bubble, Here, -One.KickWay, 14, 160.f, 0.5f); }
			}
			One.bInDodge = bNow;
		}

		virtual void Leave(AGloamGameMode& Mode) override { Now() = FNow(); }

		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override
		{
			// Only while he is down there: from above they would all be drawn at the same stair.
			if (!Now().bBelow) { return; }
			if (const AGloamSunkWater* Water = GloamFindOne<AGloamSunkWater>(&Mode)) { Water->AddMarks(Out); }
		}

		virtual FText Line(const AGloamGameMode& Mode) const override
		{
			const FNow& One = Now();
			if (!One.bBelow) { return FText::GetEmpty(); }
			const int32 Second = FMath::CeilToInt32(One.Breath.Left);
			if (Second != One.LineSecond)
			{
				One.LineSecond = Second;
				One.LineText = Second > 0 ? FText::Format(LOCTEXT("Line", "Under water. Air for {0} s"), Second) : LOCTEXT("NoAir", "Under water. No air left");
			}
			return One.LineText;
		}

		virtual float Bar(const AGloamGameMode& Mode) const override { return Now().bBelow ? Now().Breath.Share() : -1.f; }

		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			if (!Now().bOn) { return; }
			Out.Row();
			Out.Real("Spent", Now().Breath.Most - Now().Breath.Left);
			Out.Flag("Told", Now().bTold);
		}

		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			if (!Now().bOn) { return; }
			const GloamFloorCodec::FRow Row = In.Row(Id(), 0);
			Now().Breath.Restore(GloamSunk::BreathSeconds + 60.f, GloamSunk::BreathSeconds + 60.f - FMath::Clamp(Row.Real("Spent"), 0.f, GloamSunk::BreathSeconds + 60.f));
			Now().bTold = Row.Flag("Told");
		}
	};
	FPartSunk PartSunk;
}

// ---------------------------------------------------------------- The console

#if !UE_BUILD_SHIPPING

void GloamSunkConsole::SetBreath(float Seconds) { GloamSunkLocal::Now().Breath.Left = FMath::Clamp(Seconds, 0.f, GloamSunkLocal::Now().Breath.Most); }

FString GloamSunkConsole::Report()
{
	const GloamSunkLocal::FNow& Now = GloamSunkLocal::Now();
	if (!Now.bOn) { return TEXT("No level of this floor lies under water"); }
	return FString::Printf(TEXT("%d bells. The hero is %s, breath %.1f of %.0f s"), Now.Bells.Num(), Now.bBelow ? TEXT("under water") : TEXT("above water"), Now.Breath.Left, Now.Breath.Most);
}

#endif

#undef LOCTEXT_NAMESPACE
