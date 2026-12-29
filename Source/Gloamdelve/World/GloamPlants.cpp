#include "World/GloamPlants.h"
#include "Rules/GloamAtlas.h"

#include "Foes/GloamFoeHand.h"
#include "Foes/GloamWild.h"
#include "GloamAssets.h"
#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "World/GloamDoors.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamFloorExtras.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamPlantsLocal
{
	using GloamPlantRules::EPlant;

	TAutoConsoleVariable<bool> PlantSwitch(TEXT("Gloam.Trial.Plants"), true,
		TEXT("Trial: 1: plants that do something grow on the floors; takes effect on the next floor"));

	TWeakObjectPtr<AGloamPlants> Now;           // one floor, one bed
	uint32 Told = 0;                            // kinds that have been explained since the game was started

	constexpr float BurnMark = 0.92f;           // seconds from the spark to the first beat: 190 cm of oil to run out of
	constexpr float BurnSeconds = 4.f;
	constexpr float BurnBeat = 0.5f;

	struct FLook { const TCHAR* Mesh; float Size; FLinearColor Tint; };
	const FLook Looks[] = {
		{ TEXT("SM_SwellcapCap"), 0.75f, FLinearColor(0.72f, 0.62f, 0.9f) },
		{ TEXT("SM_GrowthTall"), 0.42f, FLinearColor(0.2f, 0.6f, 0.4f) },
		{ TEXT("SM_Harbour_Plant_Lampbloom"), 1.f, FLinearColor(1.f, 0.74f, 0.32f) },
		{ TEXT("SM_Harbour_Plant_Reed"), 1.5f, FLinearColor(0.75f, 0.85f, 0.6f) },
		{ TEXT("SM_GrowthCluster"), 0.7f, FLinearColor(0.35f, 0.26f, 0.12f) },
		{ TEXT("SM_UrchinSpines"), 0.6f, FLinearColor(0.6f, 0.95f, 1.f) },
		{ TEXT("SM_JellyBell"), 0.6f, FLinearColor(0.7f, 0.92f, 1.f) },
		{ TEXT("SM_Harbour_Plant_Cushion"), 2.4f, FLinearColor(0.3f, 0.62f, 0.4f) },
	};
	static_assert(UE_ARRAY_COUNT(Looks) == GloamPlantRules::NumPlants, "A look for each plant");
	const FLook& LookOf(EPlant Kind) { return Looks[static_cast<int32>(Kind)]; }

	// The hatches down and the last chest of round five. A template, so that this file does not mind when they are not joined.
	template <typename TLayout, typename TKeep>
	void WaysOf(const TLayout& Layout, TKeep& KeepClear)
	{
		if constexpr (requires { Layout.Ways.Hatches; Layout.Ways.LastChest; })
		{
			for (const FIntPoint& Cell : Layout.Ways.Hatches) { KeepClear(Cell); }
			KeepClear(Layout.Ways.LastChest);
		}
	}

	bool IsNear(const AActor& Who, const FVector& At, double Radius) { return FVector::DistSquared2D(Who.GetActorLocation(), At) < FMath::Square(Radius); }
}

// ---------------------------------------------------------------- Growing

AGloamPlants::AGloamPlants()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
	Sheets.SetNum(GloamPlantRules::NumPlants);
	Fixes.SetNum(GloamPlantRules::NumPlants);
}

AGloamPlants* AGloamPlants::Find(const UObject* WorldContext)
{
	AGloamPlants* Plants = GloamPlantsLocal::Now.Get();
	return Plants && WorldContext && Plants->GetWorld() == WorldContext->GetWorld() ? Plants : nullptr;
}

AGloamPlants* AGloamPlants::Grow(AGloamGameMode& InMode)
{
	using namespace GloamPlantRules;
	GloamPlantsLocal::Now.Reset();
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	if (!GloamPlantsLocal::PlantSwitch.GetValueOnGameThread() || Info.bBossFloor || Info.IsMooring() || Info.Floor < 1
		|| Info.Width > GloamWildRules::MostWide || Info.Height > GloamWildRules::MostWide) { return nullptr; }
	if (Info.Below.Journey == EGloamJourney::Barge) { return nullptr; }                // planks
	if (FGloamExtrasHand::IsInside(&InMode)) { return nullptr; }                       // a side delve is laid out to the last cell for its riddle

	// The same kind of map as the animals have, made here once more: plants grow with Gloam.Trial.Wild off as well.
	const TUniquePtr<GloamWildRules::FGround> Ground = MakeUnique<GloamWildRules::FGround>();
	Ground->Wide = Info.Width;
	Ground->High = Info.Height;
	for (int32 i = 0; i < Info.Width * Info.Height; ++i)
	{
		const FIntPoint Cell(i % Info.Width, i / Info.Width);
		Ground->Open[i] = Info.IsOpen(Cell) ? 1 : 0;
		Ground->Wet[i] = Ground->Open[i] && InMode.Builder && InMode.Builder->IsWet(Cell) ? 1 : 0;
	}
	TArray<int32> RoomOf;
	RoomOf.Init(INDEX_NONE, Info.Width * Info.Height);
	for (int32 Room = 0; Room < InMode.Layout.Rooms.Num(); ++Room)
	{
		for (const FIntPoint& Cell : InMode.Layout.Rooms[Room].Cells) { if (Info.InGrid(Cell)) { RoomOf[Info.ToIndex(Cell)] = Room; } }
	}
	const FVector Corner = Info.CellToWorld(FIntPoint(0, 0)) - FVector(GloamConst::CellSize * 0.5, GloamConst::CellSize * 0.5, 0.0);
	TArray<FPlace> Clear;
	auto KeepClear = [&](const FIntPoint& Cell)
	{
		if (!Info.InGrid(Cell)) { return; }
		const FVector At = Info.CellToWorld(Cell) - Corner;
		Clear.Add({ EPlant::Puffcap, At.X, At.Y });
	};
	KeepClear(Info.Start);
	KeepClear(Info.Exit);
	KeepClear(Info.EventCell);
	KeepClear(InMode.Layout.ShrineCell);
	for (const FIntPoint& Cell : InMode.Layout.ChestCells) { KeepClear(Cell); }        // whoever opens one stands still there
	for (const FIntPoint& Cell : InMode.Layout.LampCells) { KeepClear(Cell); }
	GloamPlantsLocal::WaysOf(InMode.Layout, KeepClear);
	for (const FIntPoint& Cell : InMode.Layout.HazardCells) { KeepClear(Cell); }        // two warnings in one place are none
	// Doors, the lock with its key and its prize, the fire of the rest room and the way into the side delve.
	if (const AGloamDoors* Doors = AGloamDoors::Find(&InMode)) { for (const FIntPoint& Cell : Doors->GetPlan().Keep) { KeepClear(Cell); } }

	FWeather Weather;
	Weather.bFlooded = Info.HasOmen(EGloamOmen::FloodedFloor);
	Weather.bDive = Info.Below.SunkLevel != INDEX_NONE; // bladders: air for the sunk level
	FPlace Out[MostPlants];
	const uint32 Seed = HashCombine(static_cast<uint32>(Info.Seed), 0x91A7u);
	const int32 Count = Lay(*Ground, RoomOf.GetData(), Info.Floor, GloamAtlas::Mask(Info.Biome), Weather, Seed, Clear.GetData(), Clear.Num(), Out);
	if (Count == 0) { return nullptr; }
	AGloamPlants* Plants = InMode.GetWorld()->SpawnActor<AGloamPlants>();
	if (!Plants) { return nullptr; }
	Plants->Mode = &InMode;
	for (int32 i = 0; i < Count; ++i)
	{
		FVector At = Corner + FVector(Out[i].X, Out[i].Y, 0.0);
		FVector Free = At;
		if (InMode.Flow.FindFreeNear(At, 50.f, Free)) { At = Free; }
		At.Z = 0.0;
		Plants->Plant(Out[i].Plant, At, HashCombine(Seed, static_cast<uint32>(i)));
	}
	GloamPlantsLocal::Now = Plants;
	return Plants;
}

void AGloamPlants::Plant(GloamPlantRules::EPlant Kind, const FVector& At, uint32 Seed)
{
	const GloamPlantsLocal::FLook& Looks = GloamPlantsLocal::LookOf(Kind);
	const int32 Sheet = static_cast<int32>(Kind);
	if (!Sheets[Sheet])
	{
		UGloamAssets* Assets = UGloamAssets::Get(this);
		const FGloamMesh Known = Assets ? Assets->Find(Looks.Mesh) : FGloamMesh();
		if (Known.Mesh)
		{
			Fixes[Sheet] = Known.Fix;
			UInstancedStaticMeshComponent* Set = NewObject<UInstancedStaticMeshComponent>(this);
			Set->SetMobility(EComponentMobility::Movable);
			Set->SetupAttachment(Base);
			Set->SetStaticMesh(Known.Mesh);
			if (Known.Material) { Set->SetMaterial(0, Known.Material); }
			Set->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Set->SetGenerateOverlapEvents(false);
			Set->SetCanEverAffectNavigation(false);
			Set->SetCastShadow(false);
			Set->SetCullDistances(2800, 3200);
			Set->RegisterComponent();
			Sheets[Sheet] = Set;
		}
	}
	FRandomStream Rng(static_cast<int32>(Seed));
	FGrown& One = List.AddDefaulted_GetRef();
	One.Life.Kind = Kind;
	One.At = At;
	One.Yaw = Rng.FRandRange(0.f, 360.f);
	One.Size = Looks.Size * Rng.FRandRange(0.85f, 1.15f);
	if (UInstancedStaticMeshComponent* Set = Sheets[Sheet]) { One.Index = Set->AddInstance(Fixes[Sheet] * FTransform(FRotator(0.f, One.Yaw, 0.f), At, FVector(One.Size)), true); }
	One.Shown = One.Size;
}

// ---------------------------------------------------------------- What sets them off

void AGloamPlants::Tell(GloamPlantRules::EPlant Kind) const
{
	const uint32 Which = 1u << static_cast<uint32>(Kind);
	if ((GloamPlantsLocal::Told & Which) != 0) { return; }
	GloamPlantsLocal::Told |= Which;
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::FromString(ANSI_TO_TCHAR(GloamPlantRules::Row(Kind).What)), FLinearColor(0.7f, 0.92f, 0.68f)); }
}

void AGloamPlants::SetOff(FGrown& One, GloamPlantRules::EBy By, bool bByHero)
{
	using namespace GloamPlantRules;
	const FRow& Known = Row(One.Life.Kind);
	// Oil that lies there already waits only for a spark.
	if (One.Life.Kind == EPlant::OilGourd && One.Life.Stage == EStage::Open && By == EBy::Flame && !One.bBurns)
	{
		Ignite(One);
		return;
	}
	if (!Touch(One.Life, By)) { return; }
	One.Caught.Reset();
	One.bBurns = false;
	bRungByHero = bByHero;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && Known.Wait > 0.0)
	{
		One.Mark = Fx->WarnCircle(One.At, static_cast<float>(Known.Radius), static_cast<float>(Known.Wait));
		Fx->Cue(EGloamCue::HazardWarn, One.At, 1.35f);
	}
	if (One.Life.Kind == EPlant::OilGourd && By == EBy::Flame) { One.bBurns = true; }       // it catches as it breaks
	if (bByHero) { Tell(One.Life.Kind); }
}

void AGloamPlants::Look(AGloamWizard* Hero)
{
	using namespace GloamPlantRules;
	const AGloamGameMode* Delve = Mode.Get();
	if (!Delve) { return; }
	bInMoss = false;
	for (FGrown& One : List)
	{
		const FRow& Known = Row(One.Life.Kind);
		if (One.Life.Kind == EPlant::SleeperMoss)
		{
			if (Hero && GloamPlantsLocal::IsNear(*Hero, One.At, Known.Radius))
			{
				bInMoss = true;
				Tell(One.Life.Kind);
			}
			continue;
		}
		if (One.Life.Stage != EStage::Ready || Known.Reach <= 0.0) { continue; }
		if (Hero && GloamPlantsLocal::IsNear(*Hero, One.At, Known.Reach))
		{
			// The fruit waits for somebody who needs it.
			if (One.Life.Kind != EPlant::LanternFruit || Hero->HealthFraction() < 0.995f) { SetOff(One, EBy::Step, true); }
			continue;
		}
		if (One.Life.Kind == EPlant::LanternFruit || One.Life.Kind == EPlant::AirBladder) { continue; }
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Delve->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || Foe->IsBoss() || UGloamWild::IsLiving(*Foe)) { continue; }
			if (!GloamPlantsLocal::IsNear(*Foe, One.At, Known.Reach)) { continue; }
			SetOff(One, EBy::Step, false);
			break;
		}
	}
}

void AGloamPlants::BlowLanded(const UObject* WorldContext, const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit, bool bOfHero)
{
	AGloamPlants* Plants = Hit.bStatus ? Find(WorldContext) : nullptr;                      // ticks of a burn move nothing
	if (!Plants) { return; }
	const FVector A(From.X, From.Y, 0.0);
	const FVector B(To.X, To.Y, 0.0);
	for (FGrown& One : Plants->List)
	{
		if (One.Life.Kind == GloamPlantRules::EPlant::SleeperMoss || FMath::PointDistToSegmentSquared(One.At, A, B) > FMath::Square(Radius + 45.0)) { continue; }
		Plants->SetOff(One, Hit.Element == EGloamElement::Ember ? GloamPlantRules::EBy::Flame : GloamPlantRules::EBy::Blow, bOfHero);
	}
}

bool AGloamPlants::Hides(const AGloamWizard& Hero)
{
	const AGloamPlants* Plants = Find(&Hero);
	return Plants && Plants->bInMoss && Plants->StillFor >= GloamPlantRules::MossStill;
}

// ---------------------------------------------------------------- What they do

// As the hazards do it: foes have far more health than the hero deals with, so the same blow counts for more on them.
void AGloamPlants::Hurt(const FVector& At, float Radius, float Share, EGloamElement Element, float Push, bool bStatus)
{
	const int32 Floor = Mode.IsValid() ? FMath::Max(1, Mode->GetFloorInfo().Floor) : 1;
	FGloamHit Hit;
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.bStatus = bStatus;
	Hit.Amount = 9.f * Share * GloamRules::FoeDamageScale(Floor);
	AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Hero, nullptr);
	Hit.Amount = 22.f * Share * GloamRules::FoeHealthScale(Floor);
	Hit.bStagger = bStatus;
	AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Foe, nullptr);
}

void AGloamPlants::Ignite(FGrown& One)
{
	One.bBurns = true;
	One.Life.Left = GloamPlantsLocal::BurnMark + GloamPlantsLocal::BurnSeconds;
	One.Beat = GloamPlantsLocal::BurnMark;
	const float Radius = static_cast<float>(GloamPlantRules::Row(One.Life.Kind).Radius);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		One.Mark = Fx->WarnCircle(One.At, Radius, GloamPlantsLocal::BurnMark);
		Fx->Pool(One.At, Radius, GloamPlantsLocal::BurnMark + GloamPlantsLocal::BurnSeconds, EGloamElement::Ember);
		Fx->Cue(EGloamCue::HazardWarn, One.At, 0.8f);
	}
	UGloamWild::Scare(this, One.At, 900.f);
}

void AGloamPlants::Deed(FGrown& One, AGloamWizard* Hero)
{
	using namespace GloamPlantRules;
	UGloamFx* Fx = UGloamFx::Get(this);
	const FRow& Known = Row(One.Life.Kind);
	const float Radius = static_cast<float>(Known.Radius);
	const FLinearColor Tint = GloamPlantsLocal::LookOf(One.Life.Kind).Tint;
	const FVector Up = One.At + FVector(0.0, 0.0, 40.0);
	One.Mark = 0;
	switch (One.Life.Kind)
	{
	case EPlant::Puffcap:
		if (Fx)
		{
			Fx->Motes(EGloamMote::Spore, Up, FVector::UpVector, 46, 210.f, 1.f, 1.6f, Tint);
			Fx->Ring(One.At, Radius, 0.35f, EGloamElement::Force);
			Fx->Cue(EGloamCue::SmokePuff, One.At, 1.2f);
		}
		break;
	case EPlant::GrabKelp:
		if (Fx) { Fx->Motes(EGloamMote::Leaf, Up, FVector::UpVector, 14, 220.f, 0.8f, 1.f, Tint); Fx->Cue(EGloamCue::SnareSnap, One.At, 0.85f); }
		if (Hero && GloamPlantsLocal::IsNear(*Hero, One.At, Radius)) { Hero->Root(static_cast<float>(KelpHero)); }
		if (const AGloamGameMode* Delve = Mode.Get())
		{
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Delve->GetFoes())
			{
				AGloamFoe* Foe = Entry.Get();
				if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBuried() && !UGloamWild::IsLiving(*Foe) && GloamPlantsLocal::IsNear(*Foe, One.At, Radius)) { Foe->Root(static_cast<float>(KelpFoe)); }
			}
		}
		break;
	case EPlant::LanternFruit:
		if (Hero) { Hero->Heal(Hero->GetMaxHealth() * static_cast<float>(FruitShare)); }
		if (Fx) { Fx->Motes(EGloamMote::Glint, Up, FVector::UpVector, 18, 160.f, 0.8f, 1.f, Tint); Fx->Cue(EGloamCue::Pickup, One.At, 1.15f); }
		break;
	case EPlant::BellReed:
		if (Fx) { Fx->Ring(One.At, 260.f, 0.6f, EGloamElement::Force); Fx->Cue(EGloamCue::Bell, One.At, bRungByHero ? 1.3f : 0.95f); }     // two notes: him, or somebody else
		if (!bRungByHero) { break; }
		if (const AGloamGameMode* Delve = Mode.Get())
		{
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Delve->GetFoes())
			{
				AGloamFoe* Foe = Entry.Get();
				if (Foe && Foe->IsUp() && !Foe->IsAwake() && !Foe->IsBoss() && !UGloamWild::IsLiving(*Foe) && GloamPlantsLocal::IsNear(*Foe, One.At, Radius)) { Foe->Wake(); }
			}
		}
		break;
	case EPlant::OilGourd:
		if (Fx)
		{
			Fx->Motes(EGloamMote::Splash, Up, FVector::UpVector, 22, 260.f, 0.9f, 1.2f, Tint);
			Fx->Scar(One.At, Radius, EGloamElement::Force);
			Fx->Cue(EGloamCue::SmashPot, One.At, 0.8f);
		}
		if (One.bBurns) { Ignite(One); }
		break;
	case EPlant::GlassThistle:
		if (Fx)
		{
			Fx->Motes(EGloamMote::Splinter, Up, FVector::UpVector, 34, 420.f, 1.f, 1.2f, Tint);
			Fx->Ring(One.At, Radius, 0.2f, EGloamElement::Force);
			Fx->Cue(EGloamCue::SmashGlass, One.At, 1.f);
		}
		Hurt(One.At, Radius, 1.1f, EGloamElement::Force, 180.f, true);
		break;
	case EPlant::AirBladder:
		if (Fx) { Fx->Motes(EGloamMote::Bubble, Up, FVector::UpVector, 26, 200.f, 0.7f, 1.2f, Tint); Fx->Cue(EGloamCue::WispChime, One.At, 0.9f); }
		OnBreath.Broadcast(static_cast<float>(Breath));
		break;
	default:
		break;
	}
}

void AGloamPlants::Going(FGrown& One, AGloamWizard* Hero, float DeltaTime)
{
	using namespace GloamPlantRules;
	const FRow& Known = Row(One.Life.Kind);
	if (One.Life.Kind == EPlant::OilGourd && One.bBurns)
	{
		One.Beat -= DeltaTime;
		if (One.Beat > 0.f) { return; }
		One.Beat += GloamPlantsLocal::BurnBeat;
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Ember, One.At + FVector(0.0, 0.0, 12.0), FVector::UpVector, 12, 180.f, 0.8f, 1.1f); }
		Hurt(One.At, static_cast<float>(Known.Radius), 0.3f, EGloamElement::Ember, 0.f, false);
		return;
	}
	if (One.Life.Kind != EPlant::Puffcap) { return; }
	// Whoever breathes it once sleeps; the same cloud does not take him twice.
	if (Hero && GloamPlantsLocal::IsNear(*Hero, One.At, Known.Radius) && !One.Caught.Contains(Hero))
	{
		One.Caught.Add(Hero);
		GloamHeroBonds::Slow(*Hero, 0.45f, static_cast<float>(Drowse));                      // he only gets heavy legs: a hero who stands still is no fun
	}
	const AGloamGameMode* Delve = Mode.Get();
	if (!Delve) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Delve->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || Foe->IsBoss() || !GloamPlantsLocal::IsNear(*Foe, One.At, Known.Radius) || One.Caught.Contains(Foe)) { continue; }
		One.Caught.Add(Foe);
		FGloamFoeHand::Stagger(*Foe, static_cast<float>(Drowse));
	}
}

// ---------------------------------------------------------------- Every frame

void AGloamPlants::Draw(FGrown& One, float DeltaTime)
{
	using namespace GloamPlantRules;
	const FRow& Known = Row(One.Life.Kind);
	float Wanted = One.Size;
	if (One.Life.Stage == EStage::Marked) { Wanted *= 1.f + 0.12f * FMath::Sin(static_cast<float>(One.Life.Left) * 34.f); }       // it trembles before it bursts
	else if (One.Life.Stage == EStage::Spent) { Wanted *= Known.Rest < 0.0 ? 0.f : 0.45f; }
	else if (One.Life.Stage == EStage::Open && Known.Rest < 0.0) { Wanted *= 0.25f; }
	if (FMath::IsNearlyEqual(Wanted, One.Shown, 0.004f)) { return; }
	One.Shown = FMath::FInterpTo(One.Shown, Wanted, DeltaTime, One.Life.Stage == EStage::Ready ? 2.5f : 22.f);
	if (FMath::IsNearlyEqual(Wanted, One.Shown, 0.004f)) { One.Shown = Wanted; }
	const int32 Sheet = static_cast<int32>(One.Life.Kind);
	if (UInstancedStaticMeshComponent* Set = Sheets[Sheet]) { Set->UpdateInstanceTransform(One.Index, Fixes[Sheet] * FTransform(FRotator(0.f, One.Yaw, 0.f), One.At, FVector(One.Shown)), true, true, false); }
}

void AGloamPlants::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode.IsValid() || !Mode->IsFloorReady()) { return; }
	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (Hero && !Hero->IsUp()) { Hero = nullptr; }
	StillFor = Hero && Hero->GetVelocity().SizeSquared2D() < FMath::Square(30.0) ? StillFor + DeltaTime : 0.f;
	LookIn -= DeltaTime;
	if (LookIn <= 0.f)
	{
		LookIn = 0.1f;
		Look(Hero);
	}
	for (int32 i = 0; i < List.Num(); ++i)
	{
		FGrown& One = List[i];
		const GloamPlantRules::ENow What = GloamPlantRules::Step(One.Life, DeltaTime);
		if (What == GloamPlantRules::ENow::Deed) { Deed(One, Hero); }
		if (One.Life.Stage == GloamPlantRules::EStage::Open) { Going(One, Hero, DeltaTime); }
		Draw(One, DeltaTime);
	}
}

uint64 AGloamPlants::Keep() const
{
	GloamPlantRules::FPlant All[GloamPlantRules::MostPlants];
	const int32 Count = FMath::Min(List.Num(), GloamPlantRules::MostPlants);
	for (int32 i = 0; i < Count; ++i) { All[i] = List[i].Life; }
	return GloamPlantRules::Pack(All, Count);
}

void AGloamPlants::Restore(uint64 Kept)
{
	GloamPlantRules::FPlant All[GloamPlantRules::MostPlants];
	const int32 Count = FMath::Min(List.Num(), GloamPlantRules::MostPlants);
	for (int32 i = 0; i < Count; ++i) { All[i] = List[i].Life; }
	GloamPlantRules::Unpack(All, Count, Kept);
	for (int32 i = 0; i < Count; ++i) { List[i].Life = All[i]; }
}

void AGloamPlants::Show(GloamPlantRules::EPlant Kind, const FVector& At) { Plant(Kind, FVector(At.X, At.Y, 0.0), static_cast<uint32>(List.Num()) * 7919u + 3u); }

FString AGloamPlants::Report() const
{
	FString Out = FString::Printf(TEXT("plants: %d%s"), List.Num(), bInMoss ? TEXT(", the hero stands in moss") : TEXT(""));
	for (const FGrown& One : List)
	{
		Out += FString::Printf(TEXT("\n  %-14s %6.0f %6.0f stage %d, %.1f s"), ANSI_TO_TCHAR(GloamPlantRules::Row(One.Life.Kind).Name), One.At.X, One.At.Y,
			static_cast<int32>(One.Life.Stage), FMath::Max(One.Life.Left, 0.0));
	}
	return Out;
}

#if !UE_BUILD_SHIPPING
namespace GloamPlantsLocal
{
	// Gloam.Plants: the list. Gloam.Plants all: one of each in front of the hero.
	void PlantsCommand(const TArray<FString>& Args, UWorld* World)
	{
		AGloamPlants* Plants = AGloamPlants::Find(World);
		const AGloamWizard* Hero = AGloamWizard::Find(World);
		const AGloamGameMode* Mode = AGloamGameMode::Get(World);
		if (!Plants)
		{
			UE_LOG(LogGloam, Display, TEXT("plants: none on this floor"));
			return;
		}
		if (Args.Num() > 0 && Args[0] == TEXT("all") && Hero && Mode)
		{
			for (int32 i = 0; i < GloamPlantRules::NumPlants; ++i)
			{
				const FVector Here(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
				Plants->Show(static_cast<EPlant>(i), Mode->ClampToFloor(Here, Here + FRotator(0.0, 360.0 * i / GloamPlantRules::NumPlants, 0.0).Vector() * 520.0));
			}
		}
		UE_LOG(LogGloam, Display, TEXT("%s"), *Plants->Report());
	}

	FAutoConsoleCommandWithWorldAndArgs PlantsConsole(TEXT("Gloam.Plants"), TEXT("The plants of this floor. Gloam.Plants all: one of each around the hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PlantsCommand));
}
#endif
