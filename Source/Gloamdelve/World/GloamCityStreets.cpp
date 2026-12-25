#include "GloamCityStreets.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamDoors.h"
#include "GloamFloorParts.h"
#include "GloamFloorState.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamRegions.h"
#include "GloamRules.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamHdStone.h"
#include "World/GloamBookWatch.h"
#include "World/GloamDailyDive.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

#define LOCTEXT_NAMESPACE "GloamCityStreets"

namespace GloamCityStreetsLocal
{
	const FIntPoint Ways[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };
	const float FacingYaw[4] = { 180.f, -90.f, 0.f, 90.f };
	const FLinearColor Lamplight(1.f, 0.78f, 0.42f);
	const FLinearColor Glass(0.62f, 0.95f, 0.92f);
	constexpr float LampCandela = 26.f;
	constexpr float LampGutters = 7.f;                  // the last seconds, so that nobody is surprised by the dark
	constexpr float HouseCandela = 20.f;
	constexpr float SpentShare = 0.45f;                 // of its light, once a house has nothing more to give
	constexpr int32 PaneSlots = 4;
	constexpr float PaneHigh = 1100.f;                  // it comes from out of the picture
	constexpr float PaneFalls = 0.45f;                  // the last part of the warning
	constexpr float GlassReach = 150.f;                 // of what lies there; the ring was wider
	constexpr float ClockHeld = 25.f;
	constexpr float ClockBoss = 6.f;
	constexpr float ClockSlow = 0.35f;
	constexpr float ToyReach = 1700.f;
	constexpr float ToySeconds = 9.f;
	constexpr int32 ToyTurns = 3;
	constexpr float HornWait = 2.2f;                    // seconds between the horn and those who heard it
	constexpr float BreadShare = 0.08f;
	constexpr double LampOff = 128.0;                   // from the middle of its cell towards the wall
	constexpr float ShyBrave = 0.7f;                    // below this share of its health a foe no longer minds the light

	TWeakObjectPtr<AGloamCityStreets> Here;
	EGloamHouse Forced = EGloamHouse::Count;            // from the console: this kind is on the next floor of the city

	int32 MostUses(EGloamHouse Kind) { return Kind == EGloamHouse::ToyMaker ? ToyTurns : Kind == EGloamHouse::PostOffice ? 2 : 1; }
	int32 Heap(int32 Floor) { return 3 + Floor / 2; }                    // as other things on the floor pay
	int32 BoxPrice(int32 Floor) { return 20 + 6 * FMath::Max(1, Floor); }
	FVector To(int32 Side) { return FVector(Ways[Side].X, Ways[Side].Y, 0.0); }
	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	// What is behind a door that does not open. Said once per door.
	FText Through(int32 Which)
	{
		switch (Which)
		{
		case 0:  return LOCTEXT("Knock0", "\"We gave at the last bell.\"");
		case 1:  return LOCTEXT("Knock1", "\"Is it Tuesday yet?\"");
		case 2:  return LOCTEXT("Knock2", "\"Mind your head. The sky is loose.\"");
		case 3:  return LOCTEXT("Knock3", "\"Light the lamp, would you? Something is looking in.\"");
		case 4:  return LOCTEXT("Knock4", "\"The tailor is out. The tailor is always out.\"");
		case 5:  return LOCTEXT("Knock5", "\"No, you are the draft.\"");
		case 6:  return LOCTEXT("Knock6", "\"Leave it on the step. Whatever it is.\"");
		default: return LOCTEXT("Knock7", "\"Third street, second door. Not this one.\"");
		}
	}
	constexpr int32 KnockLines = 8;
}

// ---------------------------------------------------------------- Coming and building

AGloamCityStreets* AGloamCityStreets::Live(const UObject* WorldContext)
{
	AGloamCityStreets* One = GloamCityStreetsLocal::Here.Get();
	return One && WorldContext && One->GetWorld() == WorldContext->GetWorld() && !One->IsActorBeingDestroyed() ? One : nullptr;
}

void AGloamCityStreets::Arrive(AGloamGameMode& InMode)
{
	if (!GloamCity::Now().IsThere()) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamCityStreets* Me = InMode.GetWorld()->SpawnActor<AGloamCityStreets>(AGloamCityStreets::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Plan = GloamCity::Now();
	Me->Build();
	GloamCityStreetsLocal::Here = Me;
}

const GloamCity::FHome* AGloamCityStreets::HomeOf(int32 Index) const { return Plan.Homes.IsValidIndex(Index) && Houses.IsValidIndex(Index) ? &Plan.Homes[Index] : nullptr; }

UStaticMeshComponent* AGloamCityStreets::PutRich(FName Simple, const FVector& At, float Yaw, bool bOnlyRich)
{
	const int32 Kind = GloamHdStone::KindAt(Simple, At);
	return Kind == 0 && bOnlyRich ? nullptr : Put(GloamHdStone::Named(Simple, Kind), At, Yaw);
}

void AGloamCityStreets::Build()
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	Dice = GloamDice::Stream(Info.Seed, GloamDice::EWho::Street, 10);
	const GloamConditions::FRow* State = GloamConditions::Find(Info.Way.Condition);
	bCracked = State && State->Rule == GloamConditions::ERule::CrackedBell;
	bPanes = !UGloamDailyDive::Has(this, EGloamTwist::NoHazards);
	bWantsSleepers = !FGloamExtrasHand::IsReopening(*Mode);
	BuildLamps();
	BuildHouses();
	BuildFronts();
	BuildSquares();
	BuildAbove();
	BuildPanes();
	FGloamExtrasHand::Flow(*Mode).FlowFrom(Info.Start);
	UE_LOG(LogGloam, Log, TEXT("City: %s"), *Report());
}

void AGloamCityStreets::BuildLamps()
{
	using namespace GloamCityStreetsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const GloamCity::FLampSpot& Spot : Plan.Lamps)
	{
		const int32 Index = Lamps.AddDefaulted();
		FLamp& One = Lamps[Index];
		One.At = Info.CellToWorld(Spot.Cell) + To(Spot.Side) * LampOff;
		PutRich(TEXT("SM_Town_Light"), One.At, FacingYaw[Spot.Side], false);
		MakeBlock(One.At + FVector(0.0, 0.0, 110.0), FVector(52.0, 52.0, 220.0), FacingYaw[Spot.Side], true);
		FGloamExtrasHand::Flow(*Mode).AddDisc(One.At, 32.f);
		One.Light = MakeLight(nullptr, One.At - To(Spot.Side) * 45.0 + FVector(0.0, 0.0, 205.0), Lamplight, 0.f, GloamConditions::LampReach);
		One.Light->SetVisibility(false);
		if (AGloamUsable* Thing = MakeHandle(One.At, LOCTEXT("LightLamp", "Light the street lamp"), 200.f))
		{
			Thing->OnUsed.BindUObject(this, &AGloamCityStreets::OnLamp, Index);
			One.Handle = Thing;
		}
	}
}

void AGloamCityStreets::BuildHouses()
{
	using namespace GloamCityStreetsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
	Houses.SetNum(Plan.Homes.Num());
	for (int32 Index = 0; Index < Plan.Homes.Num(); ++Index)
	{
		GloamCity::FHome& Home = Plan.Homes[Index];
		FHouseState& One = Houses[Index];
		const GloamCity::FHouse& Row = GloamCity::House(Home.Kind);
		const FVector Heart = Info.CellToWorld(Floor.Rooms.IsValidIndex(Home.Room) ? Floor.Rooms[Home.Room].Centre : Home.Sill);
		if (!Home.bFurnished) { Home.MainAt = Home.HandleAt = Heart; Home.Behind = EGloamBehind::Nobody; }
		One.Light = MakeLight(nullptr, Heart + FVector(0.0, 0.0, 235.0), Row.Light, HouseCandela, 1000.f);
		if (Home.Kind == EGloamHouse::Bath && Home.bMain)
		{
			// Warm water over the mirror that lies in this pool elsewhere.
			UStaticMeshComponent* Water = Put(TEXT("SM_FxDisc"), Home.MainAt + FVector(0.0, 0.0, 21.0), 0.f, FVector(2.72, 2.72, 1.0));
			UGloamAssets* Assets = UGloamAssets::Get(this);
			UMaterialInterface* Under = Assets ? Assets->Material(EGloamMat::Water) : nullptr;
			if (Water && Under)
			{
				UMaterialInstanceDynamic* Own = UMaterialInstanceDynamic::Create(Under, this);
				UGloamAssets::Paint(Own, FLinearColor(0.05f, 0.30f, 0.32f), 0.12f);
				Water->SetMaterial(0, Own);
			}
		}

		// Two lanterns in its colour beside the door: this one can be entered.
		const FVector Mouth = (Info.CellToWorld(Home.Sill) + Info.CellToWorld(Home.Door)) * 0.5;
		const FVector Out = (Info.CellToWorld(Home.Door) - Info.CellToWorld(Home.Sill)).GetSafeNormal2D();
		const FVector Aside(-Out.Y, Out.X, 0.0);
		for (const double Way : { -1.0, 1.0 }) { Tint(Put(TEXT("SM_PaperLantern"), Mouth + Aside * (Way * 150.0) + Out * 30.0 + FVector(0.0, 0.0, 255.0), 0.f, FVector(0.8)), Row.Light, 3.f); }
		MakeLight(nullptr, Mouth + Out * 70.0 + FVector(0.0, 0.0, 190.0), Row.Light, 9.f, 460.f);

		if (AGloamUsable* Thing = MakeHandle(Home.HandleAt, Row.Verb, 190.f))
		{
			Thing->OnUsed.BindUObject(this, &AGloamCityStreets::OnHouse, Index);
			One.Handle = Thing;
		}
		if (Home.Behind == EGloamBehind::Drawers)
		{
			if (AGloamUsable* Thing = MakeHandle(Home.ExtraAt, LOCTEXT("Search", "Search the shelves"), 160.f))
			{
				Thing->OnUsed.BindUObject(this, &AGloamCityStreets::OnDrawers, Index);
				One.Drawers = Thing;
			}
		}
		// The chests of a kept floor come back with it.
		if (Home.Behind == EGloamBehind::Chest && bWantsSleepers) { FGloamExtrasHand::PlaceChest(*Mode, Home.ExtraAt, 2, EGloamRarity::Etched); }
	}
}

void AGloamCityStreets::BuildFronts()
{
	using namespace GloamCityStreetsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	Fronts.SetNum(Plan.Fronts.Num());
	for (int32 Index = 0; Index < Plan.Fronts.Num(); ++Index)
	{
		const GloamCity::FFront& Front = Plan.Fronts[Index];
		FFrontState& One = Fronts[Index];
		One.At = Info.CellToWorld(Front.Cell) + To(Front.Side) * 120.0;
		if (!Front.bKnock) { continue; }
		if (AGloamUsable* Thing = MakeHandle(One.At, LOCTEXT("Knock", "Knock"), 150.f))
		{
			Thing->OnUsed.BindUObject(this, &AGloamCityStreets::OnKnock, Index);
			One.Handle = Thing;
		}
	}
}

void AGloamCityStreets::BuildSquares()
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(*Mode);
	for (int32 Index = 0; Index < Plan.Squares.Num(); ++Index)
	{
		const FVector At = Info.CellToWorld(Plan.Squares[Index]);
		if (Index == 0)
		{
			// A fountain on the first square, or what the town has instead.
			const bool bRich = PutRich(TEXT("SM_Town_Fountain"), At, 225.f, true) != nullptr;
			if (!bRich) { PutRich(TEXT("SM_Town_Big"), At, 225.f, false); }
			MakeBlock(At + FVector(0.0, 0.0, 100.0), bRich ? FVector(270.0, 270.0, 200.0) : FVector(240.0, 185.0, 200.0), 225.f, true);
			Grid.AddDisc(At, bRich ? 150.f : 130.f);
			continue;
		}
		if (!PutRich(TEXT("SM_Town_TinTree"), At, Dice.FRandRange(0.f, 360.f), true)) { PutRich(TEXT("SM_Town_Tall"), At, 45.f, false); }
		MakeBlock(At + FVector(0.0, 0.0, 120.0), FVector(80.0, 80.0, 240.0), 45.f, true);
		Grid.AddDisc(At, 46.f);
	}
}

void AGloamCityStreets::BuildAbove()
{
	using namespace GloamCityStreetsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	// Roofs behind the shut doors, away from the camera.
	for (const GloamCity::FFront& Front : Plan.Fronts)
	{
		PutRich(TEXT("SM_Town_Roofs"), Info.CellToWorld(Front.Cell + Ways[Front.Side]) + FVector(0.0, 0.0, 250.0), FacingYaw[Front.Side], true);
	}
	// Washing over streets of two cells.
	TArray<FIntPoint> Hung;
	for (int32 Index = 0; Index < Info.Cells.Num() && Hung.Num() < 5; ++Index)
	{
		const FIntPoint C(Index % Info.Width, Index / Info.Width);
		if (!Plan.IsUnderSky(C) || Hung.ContainsByPredicate([&C](const FIntPoint& Other) { return FMath::Max(FMath::Abs(Other.X - C.X), FMath::Abs(Other.Y - C.Y)) < 7; })) { continue; }
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (!Plan.IsUnderSky(C + Ways[Side]) || Info.IsOpen(C - Ways[Side]) || Info.IsOpen(C + Ways[Side] * 2)) { continue; }
			if (Dice.FRand() < 0.6f) { break; }
			PutRich(TEXT("SM_Town_ClothesLine"), (Info.CellToWorld(C) + Info.CellToWorld(C + Ways[Side])) * 0.5, Side == 0 ? 90.f : 0.f, true);
			Hung.Add(C);
			break;
		}
	}
}

void AGloamCityStreets::BuildPanes()
{
	using namespace GloamCityStreetsLocal;
	Panes.SetNum(PaneSlots);
	for (FPane& One : Panes)
	{
		One.Sheet = MakeSeat(nullptr, FVector::ZeroVector, 0.f, FVector(0.75));
		Tint(MakeBody(One.Sheet, TEXT("SM_Side_Pane")), Glass, 0.6f);
		One.Shards = MakeSeat(nullptr, FVector::ZeroVector, 0.f);
		for (int32 Index = 0; Index < 5; ++Index)
		{
			const double Angle = UE_DOUBLE_TWO_PI * Index / 5.0;
			USceneComponent* Seat = MakeSeat(One.Shards, FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * (Index % 2 == 0 ? 95.0 : 50.0), Index * 77.f, FVector(0.6, 0.6, 0.28));
			Tint(MakeBody(Seat, TEXT("SM_HazardShards")), Glass, 0.8f);
		}
		Hide(One);
	}
}

void AGloamCityStreets::Hide(FPane& One)
{
	One.State = EPane::Idle;
	if (One.Sheet) { One.Sheet->SetVisibility(false, true); }
	if (One.Shards) { One.Shards->SetVisibility(false, true); }
}

// ---------------------------------------------------------------- Lamps

bool AGloamCityStreets::InLight(const FVector& At) const
{
	for (const FLamp& One : Lamps) { if (One.Left > 0.f && FVector::DistSquared2D(One.At, At) < FMath::Square(GloamConditions::LampReach)) { return true; } }
	return false;
}

void AGloamCityStreets::LightLamp(int32 Index, bool bQuiet)
{
	using namespace GloamCityStreetsLocal;
	if (!Lamps.IsValidIndex(Index)) { return; }
	FLamp& One = Lamps[Index];
	One.Left = GloamConditions::LampSeconds;
	One.Rest = 0.f;
	if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(false); }
	if (One.Light) { One.Light->SetVisibility(true); One.Light->SetIntensity(LampCandela); }
	if (UGloamFx* Fx = bQuiet ? nullptr : GetFx())
	{
		Fx->Cue(EGloamCue::StreetLamp, One.At);
		Fx->Motes(EGloamMote::Ember, One.At + FVector(0.0, 0.0, 205.0), FVector::UpVector, 14, 150.f, 0.7f, 0.9f);
		Fx->Ring(One.At, 420.f, 0.5f, EGloamElement::Ember);
	}
}

void AGloamCityStreets::OnLamp(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	LightLamp(Index, false);
	if (Wizard) { Wizard->Perform(EGloamAct::Use, 0.4f); }
}

void AGloamCityStreets::TickLamps(float DeltaTime)
{
	using namespace GloamCityStreetsLocal;
	for (FLamp& One : Lamps)
	{
		if (One.Rest > 0.f)
		{
			One.Rest -= DeltaTime;
			if (One.Rest <= 0.f) { if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(true); } }
			continue;
		}
		if (One.Left <= 0.f) { continue; }
		const bool bWasSteady = One.Left > LampGutters;
		One.Left = FMath::Max(0.f, One.Left - DeltaTime);
		if (One.Light && (One.Left <= LampGutters || !bWasSteady))
		{
			const float Dying = One.Left / LampGutters;
			One.Light->SetIntensity(LampCandela * Dying * (0.8f + 0.2f * FMath::Sin(One.Left * 19.f)));
		}
		if (One.Left > 0.f) { continue; }
		One.Rest = GloamCity::LampRest;
		if (One.Light) { One.Light->SetVisibility(false); }
	}
}

// ---------------------------------------------------------------- Panes

int32 AGloamCityStreets::Hurt(const FVector& At, float Reach, float HeroShare, float FoeShare, float Push, bool bHeavy)
{
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	const float Radius = FMath::Max(Reach - GloamFair::CircleEdge, 20.f);
	FGloamHit Hit;
	Hit.Element = EGloamElement::Force;
	Hit.PushSpeed = Push;
	Hit.Origin = At;
	Hit.Amount = 9.f * HeroShare * GloamRules::FoeDamageScale(Floor);
	AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Hero, nullptr, false);
	Hit.Amount = 22.f * FoeShare * GloamRules::FoeHealthScale(Floor);
	Hit.bStagger = bHeavy;
	return AGloamCreature::HitCircle(GetWorld(), At, Radius, Hit, EGloamTeam::Foe, nullptr, false).Num();
}

bool AGloamCityStreets::StartPane(const FVector& At, float Warn)
{
	FPane* Free = Panes.FindByPredicate([](const FPane& One) { return One.State == EPane::Idle; });
	if (!Free) { return false; }
	Free->State = EPane::Warned;
	Free->At = GloamCityStreetsLocal::Flat(At);
	Free->Clock = Free->Beat = 0.f;
	Free->Warn = FMath::Max(Warn, GloamCity::PaneWarn);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->WarnCircle(Free->At, GloamCity::PaneReach, Free->Warn);
		Fx->Cue(EGloamCue::HazardWarn, Free->At, 1.3f);
	}
	return true;
}

bool AGloamCityStreets::PickPane(const AGloamWizard& Wizard, FVector& OutAt)
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector Hero = GloamCityStreetsLocal::Flat(Wizard.GetActorLocation());
	for (int32 Try = 0; Try < 6; ++Try)
	{
		const double Angle = Dice.FRandRange(0.f, UE_TWO_PI);
		const FVector At = Hero + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * (Try == 0 ? Dice.FRandRange(0.f, 120.f) : Dice.FRandRange(150.f, 620.f));
		const FIntPoint Cell = Info.WorldToCell(At);
		const FIntPoint FromStart = Cell - Info.Start;
		if (!Plan.IsUnderSky(Cell) || FMath::Max(FMath::Abs(FromStart.X), FMath::Abs(FromStart.Y)) < 3) { continue; }
		// Two rings side by side would leave no way out.
		if (Panes.ContainsByPredicate([&At](const FPane& Other) { return Other.State != EPane::Idle && FVector::DistSquared2D(Other.At, At) < FMath::Square(GloamCity::PanesApart); })) { continue; }
		OutAt = At;
		return true;
	}
	return false;
}

void AGloamCityStreets::TickPane(FPane& One, float DeltaTime)
{
	using namespace GloamCityStreetsLocal;
	if (One.State == EPane::Idle) { return; }
	One.Clock += DeltaTime;
	One.Beat -= DeltaTime;
	UGloamFx* Fx = GetFx();
	if (One.State == EPane::Warned)
	{
		const float Left = One.Warn - One.Clock;
		if (Fx && One.Beat <= 0.f)
		{
			// Splinters come first: one looks up.
			One.Beat = 0.16f;
			Fx->Motes(EGloamMote::Glint, One.At + FVector(Dice.FRandRange(-90.f, 90.f), Dice.FRandRange(-90.f, 90.f), 430.0), -FVector::UpVector, 2, 480.f, 0.1f, 0.8f, Glass);
		}
		if (Left > 0.f)
		{
			if (Left < PaneFalls && One.Sheet)
			{
				One.Sheet->SetVisibility(true, true);
				One.Sheet->SetRelativeLocationAndRotation(One.At + FVector(0.0, 0.0, PaneHigh * Left / PaneFalls + 12.0), FRotator(Left * 60.f, Left * 210.f, Left * 34.f));
			}
			return;
		}
		One.State = EPane::Lying;
		One.Clock = 0.f;
		One.Beat = GloamCity::GlassBeat;
		if (One.Sheet) { One.Sheet->SetVisibility(false, true); }
		if (One.Shards) { One.Shards->SetRelativeLocationAndRotation(One.At, FRotator(0.f, Dice.FRandRange(0.f, 360.f), 0.f)); One.Shards->SetVisibility(true, true); }
		if (Fx)
		{
			Fx->Cue(EGloamCue::PaneFall, One.At);
			Fx->Motes(EGloamMote::Chip, One.At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 30, 460.f, 0.9f, 1.2f, Glass);
			Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 24, 340.f, 1.f, 1.1f, Glass);
			Fx->Ring(One.At, GloamCity::PaneReach, 0.35f, EGloamElement::Force);
			Fx->Pool(One.At, GlassReach, GloamCity::GlassSeconds, EGloamElement::Force);
		}
		const FName Page = GloamFieldBook::Place::FallingPane;
		const int32 Foes = Hurt(One.At, GloamCity::PaneReach, GloamCity::PaneHero, GloamCity::PaneFoe * GloamBook::PlaceStrength(this, Page), 360.f, true);
		if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(Page, Foes > 0 ? 1 : 0, Foes); }
		return;
	}
	if (One.Beat <= 0.f)
	{
		One.Beat += GloamCity::GlassBeat;
		Hurt(One.At, GlassReach, GloamCity::PaneHero * GloamCity::GlassShare, GloamCity::PaneFoe * GloamCity::GlassShare, 0.f, false);
	}
	if (One.Clock >= GloamCity::GlassSeconds) { Hide(One); }
}

void AGloamCityStreets::TickPanes(float DeltaTime)
{
	for (FPane& One : Panes) { TickPane(One, DeltaTime); }
	if (Lull > 0.f) { Lull = FMath::Max(0.f, Lull - DeltaTime); return; }
	if (!bPanes) { return; }
	PaneIn -= DeltaTime * GloamState::HazardClock(this);
	if (PaneIn > 0.f) { return; }
	const AGloamWizard* Wizard = GetHero();
	FVector At;
	if (!Wizard || LastHome != INDEX_NONE || !PickPane(*Wizard, At)) { PaneIn = 1.5f; return; }       // under a roof: it waits for him outside
	StartPane(At, GloamCity::PaneWarn * FMath::Max(1.f, GloamState::HazardWarn(this)));
	PaneIn = Dice.FRandRange(GloamCity::PaneLeast, GloamCity::PaneMost) * (bCracked ? GloamCity::CrackedPace : 1.f);
}

bool AGloamCityStreets::DropPane(const FVector& At) { return StartPane(At, GloamCity::PaneWarn); }

// ---------------------------------------------------------------- Houses

bool AGloamCityStreets::HasCoat() const
{
	for (int32 Index = 0; Index < Houses.Num(); ++Index) { if (Houses[Index].Used > 0 && Plan.Homes[Index].Kind == EGloamHouse::Tailor) { return true; } }
	return false;
}

int32 AGloamCityStreets::AwakeNear(const FVector& At, float Reach) const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Reach)) { ++Count; }
	}
	return Count;
}

int32 AGloamCityStreets::CallFoes(AActor& Lure, float Reach, float Seconds)
{
	int32 Count = 0;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware() || Foe->IsBoss() || FVector::DistSquared2D(Foe->GetActorLocation(), Lure.GetActorLocation()) > FMath::Square(Reach)) { continue; }
		Foe->DrawTo(&Lure, Seconds);
		++Count;
	}
	return Count;
}

void AGloamCityStreets::GiveBread()
{
	if (UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
	{
		FGloamAffix Bread;
		Bread.Stat = EGloamStat::Health;
		Bread.Value = FMath::Max(1.f, Hero->Sheet().MaxHealth * GloamCityStreetsLocal::BreadShare);
		Hero->AddBoon(Bread);
	}
}

void AGloamCityStreets::ShowTown()
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
	TArray<FIntPoint> Cells;
	for (const GloamCity::FHome& Home : Plan.Homes)
	{
		if (Floor.Rooms.IsValidIndex(Home.Room)) { Cells.Append(Floor.Rooms[Home.Room].Cells); }
		Cells.Add(Home.Door);
	}
	// And the streets round the way down.
	for (int32 Y = -6; Y <= 6; ++Y) { for (int32 X = -6; X <= 6; ++X) { const FIntPoint C = Info.Exit + FIntPoint(X, Y); if (Info.IsOpen(C)) { Cells.Add(C); } } }
	FGloamExtrasHand::ShowCells(*Mode, Cells);
	for (FHouseState& One : Houses) { One.bSeen = true; }
}

void AGloamCityStreets::SoundHorn()
{
	// They come out of the streets round him, never on top of him.
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const AGloamWizard* Wizard = GetHero();
	if (!Wizard) { return; }
	const FVector Hero = Wizard->GetActorLocation();
	TArray<FVector> Near;
	for (int32 Index = 0; Index < Plan.Sky.Num(); ++Index)
	{
		const FIntPoint C(Index % Plan.Width, Index / Plan.Width);
		const FVector At = Plan.Sky[Index] ? Info.CellToWorld(C) : FVector::ZeroVector;
		const double Far = Plan.Sky[Index] ? FVector::Dist2D(At, Hero) : 0.0;
		if (Far > 1000.0 && Far < 2200.0 && Mode->IsWalkable(At)) { Near.Add(At); }
	}
	TArray<FVector> Spots;
	while (Near.Num() > 0 && Spots.Num() < 3)
	{
		const int32 Index = Dice.RandRange(0, Near.Num() - 1);
		Spots.Add(Near[Index]);
		Near.RemoveAt(Index);
	}
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 60);
	if (Spots.Num() > 0) { FGloamExtrasHand::Rise(*Mode, Spots, GloamRules::FoeBudget(Info.Floor) * 0.1f, true, 6); }
}

void AGloamCityStreets::LayParcels(int32 Index)
{
	using namespace GloamCityStreetsLocal;
	const GloamCity::FHome* Home = HomeOf(Index);
	if (!Home || Houses[Index].Parcels.Num() > 0) { return; }
	const FText Names[3] = { LOCTEXT("Heavy", "Take the heavy one"), LOCTEXT("Soft", "Take the soft one"), LOCTEXT("Rattles", "Take the one that rattles") };
	// Three places around him, left, middle, right, as the camera sees them.
	for (int32 Which = 0; Which < 3; ++Which)
	{
		const double Angle = FMath::DegreesToRadians(double(GloamConst::CameraYaw) + 180.0 + (Which - 1) * 75.0);
		const FVector At = Home->HandleAt + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * 135.0;
		FVector Free = At;
		FGloamExtrasHand::Flow(*Mode).FindFreeNear(At, 30.f, Free);
		USceneComponent* Seat = MakeSeat(nullptr, Flat(Free), Which * 31.f, FVector(Which == 0 ? 0.42 : 0.5, 0.5, Which == 1 ? 0.3 : 0.45));
		MakeBody(Seat, TEXT("SM_SpecimenCrate"));
		AGloamUsable* Thing = MakeHandle(Flat(Free), Names[Which], 105.f);
		Houses[Index].Parcels.Add(Thing);
		if (!Thing) { continue; }
		Thing->SetLight(GloamCity::House(Home->Kind).Light, 7.f, 260.f);
		Thing->OnUsed.BindUObject(this, &AGloamCityStreets::OnParcel, Index * 3 + Which);
		Seat->ComponentTags.Add(TEXT("Parcel"));
	}
}

void AGloamCityStreets::OnParcel(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamCityStreetsLocal;
	const int32 House = Index / 3;
	const GloamCity::FHome* Home = HomeOf(House);
	if (!Home || !Thing || Houses[House].Used != 1) { return; }
	Houses[House].Used = 2;
	++Changes;
	const FVector At = Thing->GetActorLocation();
	for (const TWeakObjectPtr<AGloamUsable>& One : Houses[House].Parcels) { if (One.IsValid()) { One->SetReady(false); One->SetLight(FLinearColor::White, 0.f); } }
	for (USceneComponent* Seat : Parts) { if (Seat && Seat->ComponentHasTag(TEXT("Parcel"))) { Seat->SetVisibility(false, true); } }
	const int32 Floor = Mode->GetFloorInfo().Floor;
	{
		const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 40 + Index % 3);
		switch (Index % 3)
		{
		case 0:  for (int32 One = 0; One < 6; ++One) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, Heap(Floor), At); } break;
		case 1:  FGloamExtrasHand::DropLoot(*Mode, At, 2, 0.2f, EGloamRarity::Plain); break;
		default: FGloamExtrasHand::DropLoot(*Mode, At, 1, 0.8f, EGloamRarity::Etched); break;
		}
	}
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::PageRustle, At);
		Fx->Motes(EGloamMote::Page, At + FVector(0.0, 0.0, 40.0), FVector::UpVector, 16, 240.f, 0.8f);
	}
	Tell(LOCTEXT("Signed", "Signed for. The other two go back"));
	ShowSpent(House);
}

bool AGloamCityStreets::Work(int32 Index, AGloamWizard& Wizard)
{
	using namespace GloamCityStreetsLocal;
	const GloamCity::FHome& Home = Plan.Homes[Index];
	FHouseState& One = Houses[Index];
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	UGloamFx* Fx = GetFx();
	switch (Home.Kind)
	{
	case EGloamHouse::Tailor:
		if (Fx) { Fx->Cue(EGloamCue::PageRustle, Home.MainAt, 0.8f); }
		Tell(LOCTEXT("TailorDone", "It fits. On this floor foes notice you a fifth later"));
		return true;

	case EGloamHouse::ClockShop:
		if (AwakeNear(Home.HandleAt, 3200.f) == 0) { Tell(LOCTEXT("ClockWait", "It ticks. Hold it when somebody is after you")); return false; }
		if (UGloamRegionAir* Air = UGloamRegionAir::Get(this)) { Air->SlowFoes(ClockSlow, ClockHeld, ClockBoss); }
		if (Fx) { Fx->Cue(EGloamCue::Bell, Home.MainAt, 0.6f); Fx->Ring(Home.MainAt, 1600.f, 0.9f, EGloamElement::Volt); }
		Tell(LOCTEXT("ClockDone", "The clocks stop, and so, nearly, does everybody else"));
		return true;

	case EGloamHouse::Bath:
		if (Wizard.HealthFraction() > 0.97f) { Tell(LOCTEXT("BathWait", "There is nothing to wash")); return false; }
		Wizard.Heal(Wizard.GetMaxHealth() * GloamCity::BathShare);
		Wizard.Perform(EGloamAct::Sit, 1.2f);
		if (Fx) { Fx->Cue(EGloamCue::Tonic, Home.MainAt); Fx->Motes(EGloamMote::Steam, Home.MainAt + FVector(0.0, 0.0, 40.0), FVector::UpVector, 26, 130.f, 0.7f, 1.6f); }
		Tell(LOCTEXT("BathDone", "Warm to the bones"));
		return true;

	case EGloamHouse::School:
		ShowTown();
		if (Fx) { Fx->Cue(EGloamCue::MapTurn, Home.MainAt); }
		Tell(LOCTEXT("SchoolDone", "Every open house, and the streets round the hatch, are on the map"));
		return true;

	case EGloamHouse::Bakery:
		GiveBread();
		if (Fx) { Fx->Cue(EGloamCue::Tonic, Home.MainAt, 0.85f); Fx->Motes(EGloamMote::Ember, Home.MainAt + FVector(0.0, 0.0, 90.0), FVector::UpVector, 20, 200.f, 0.6f); }
		Tell(LOCTEXT("BakeryDone", "8% more health until the next hatch"));
		return true;

	case EGloamHouse::Apothecary:
	{
		const int32 Before = Wizard.GetTonics();
		Wizard.AddTonic(2);
		if (Wizard.GetTonics() == Before) { Tell(LOCTEXT("FlasksFull", "Every flask is full")); return false; }
		if (Fx) { Fx->Cue(EGloamCue::Tonic, Home.MainAt); }
		Tell(LOCTEXT("ApothecaryDone", "The flasks are filled"));
		return true;
	}

	case EGloamHouse::HornMaker:
	{
		HornIn = HornWait;
		if (Fx) { Fx->Cue(EGloamCue::Bell, Home.MainAt, 0.45f); Fx->Ring(Home.MainAt, 1800.f, 1.1f, EGloamElement::Force); }
		const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 61);
		FGloamExtrasHand::DropLoot(*Mode, Home.HandleAt, 2, 0.4f, EGloamRarity::Etched);
		Tell(LOCTEXT("HornDone", "The case springs open. Every street has heard it"));
		return true;
	}

	case EGloamHouse::Lamplighter:
		for (int32 Lamp = 0; Lamp < Lamps.Num(); ++Lamp) { LightLamp(Lamp, true); }
		if (Fx) { Fx->Cue(EGloamCue::StreetLamp, Home.MainAt, 0.8f); Fx->Burst(Home.MainAt + FVector(0.0, 0.0, 190.0), 160.f, EGloamElement::Ember, 0.6f); }
		if (Lamps.Num() == 0) { for (int32 Pile = 0; Pile < 3; ++Pile) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, Heap(Info.Floor), Home.HandleAt); } }
		Tell(Lamps.Num() > 0 ? LOCTEXT("LamplighterDone", "For one minute the whole town is lit") : LOCTEXT("LamplighterNone", "No street has a lamp left. His wages lie here still"));
		return true;

	case EGloamHouse::PostOffice:
		LayParcels(Index);
		if (Fx) { Fx->Cue(EGloamCue::Lever, Home.MainAt); }
		Tell(LOCTEXT("PostDone", "Three parcels. One is yours"));
		return true;

	case EGloamHouse::Glazier:
		Lull = GloamCity::GlazierPeace;
		if (Fx) { Fx->Cue(EGloamCue::Lever, Home.MainAt, 0.9f); Fx->Motes(EGloamMote::Glint, Home.MainAt + FVector(0.0, 0.0, 120.0), FVector::UpVector, 30, 420.f, 0.3f, 1.1f, Glass); }
		Tell(LOCTEXT("GlazierDone", "For three minutes the bell holds"));
		return true;

	case EGloamHouse::CountingHouse:
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		const int32 Price = BoxPrice(Info.Floor);
		if (!Hero || !Hero->SpendFilings(Price)) { Tell(FText::Format(LOCTEXT("TooPoor", "A sealed box costs {0} filings"), GloamRules::ShortNumber(Price))); return false; }
		const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 62);
		FGloamExtrasHand::DropExact(*Mode, Home.HandleAt, EGloamRarity::Gilded);
		if (Fx) { Fx->Cue(EGloamCue::Filings, Home.MainAt); }
		Tell(FText::Format(LOCTEXT("CountingDone", "Sold for {0} filings"), GloamRules::ShortNumber(Price)));
		return true;
	}

	case EGloamHouse::ToyMaker:
	{
		AGloamUsable* Drummer = One.Handle.Get();
		if (!Drummer || CallFoes(*Drummer, ToyReach, ToySeconds) == 0) { Tell(LOCTEXT("ToyWait", "It wants an audience. Wind it up when they are after you")); return false; }
		Drummer->Shudder(ToySeconds);
		if (Fx) { Fx->Cue(EGloamCue::Lever, Home.MainAt, 1.3f); Fx->Ring(Home.HandleAt, ToyReach * 0.5f, 0.7f, EGloamElement::Ember); }
		Tell(FText::Format(LOCTEXT("ToyDone", "They have to look. {0} more turns in the spring"), FText::AsNumber(FMath::Max(0, ToyTurns - One.Used - 1))));
		return true;
	}

	default:
		return false;
	}
}

void AGloamCityStreets::OnHouse(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamCityStreetsLocal;
	const GloamCity::FHome* Home = HomeOf(Index);
	if (!Home || !Wizard || Houses[Index].Used >= MostUses(Home->Kind)) { return; }
	if (!Work(Index, *Wizard)) { return; }
	++Houses[Index].Used;
	Houses[Index].bSeen = true;
	++Changes;
	if (Home->Kind != EGloamHouse::Bath) { Wizard->Perform(EGloamAct::Use, 0.5f); }
	if (Home->Kind == EGloamHouse::PostOffice && Thing) { Thing->SetReady(false); }        // now the parcels are asked
	if (Houses[Index].Used >= MostUses(Home->Kind)) { ShowSpent(Index); }
}

void AGloamCityStreets::ShowSpent(int32 Index)
{
	if (AGloamUsable* Thing = Houses[Index].Handle.Get()) { Thing->SetReady(false); }
	if (Houses[Index].Light) { Houses[Index].Light->SetIntensity(GloamCityStreetsLocal::HouseCandela * GloamCityStreetsLocal::SpentShare); }
}

void AGloamCityStreets::OnDrawers(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamCityStreetsLocal;
	const GloamCity::FHome* Home = HomeOf(Index);
	if (!Home || Houses[Index].bSearched) { return; }
	Houses[Index].bSearched = true;
	++Changes;
	if (Thing) { Thing->SetReady(false); }
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 20 + Index);
	FRandomStream Own = GloamDice::Stream(Mode->GetFloorInfo().Seed, GloamDice::EWho::Street, 20 + Index, 1);
	const int32 Piles = Own.RandRange(2, 4);
	for (int32 Pile = 0; Pile < Piles; ++Pile) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, Heap(Mode->GetFloorInfo().Floor), Home->ExtraAt); }
	if (Own.FRand() < 0.25f) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, Home->ExtraAt); }
	if (Own.FRand() < 0.35f) { FGloamExtrasHand::DropLoot(*Mode, Home->ExtraAt, 1, 0.f, EGloamRarity::Plain); }
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::PageRustle, Home->ExtraAt); Fx->Motes(EGloamMote::Dust, Home->ExtraAt + FVector(0.0, 0.0, 110.0), FVector::UpVector, 14, 120.f, 0.8f); }
}

void AGloamCityStreets::OnKnock(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamCityStreetsLocal;
	if (!Fronts.IsValidIndex(Index) || Fronts[Index].bKnocked) { return; }
	Fronts[Index].bKnocked = true;
	++Changes;
	if (Thing) { Thing->SetReady(false); }
	if (Wizard) { Wizard->Perform(EGloamAct::Use, 0.4f); }
	FRandomStream Own = GloamDice::Stream(Mode->GetFloorInfo().Seed, GloamDice::EWho::Street, 100 + Index);
	const float Roll = Own.FRand();
	UGloamFx* Fx = GetFx();
	if (Roll < 0.25f)
	{
		if (Fx) { Fx->Cue(EGloamCue::DoorLocked, Fronts[Index].At); }
		Tell(LOCTEXT("NoAnswer", "Nobody answers"));
		return;
	}
	if (Fx) { Fx->Cue(EGloamCue::DoorShut, Fronts[Index].At, 1.1f); }
	Tell(Through(Own.RandRange(0, KnockLines - 1)));
	if (Roll < 0.62f) { return; }
	// Something is pushed out through the slot.
	const FVector Step = Fronts[Index].At - To(Plan.Fronts[Index].Side) * 60.0;
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 100 + Index);
	if (Roll < 0.9f) { for (int32 Pile = 0; Pile < 2; ++Pile) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, Heap(Mode->GetFloorInfo().Floor), Step); } }
	else { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, Step); }
}

// ---------------------------------------------------------------- While it runs

void AGloamCityStreets::Settle()
{
	using namespace GloamCityStreetsLocal;
	if (bSettled) { return; }
	bSettled = true;
	// A lamp that burnt when the floor was left goes on burning.
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const float Left = Lamps[Index].Left;
		if (Left <= 0.f) { continue; }
		LightLamp(Index, true);
		Lamps[Index].Left = Left;
	}
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		const EGloamHouse Kind = Plan.Homes[Index].Kind;
		if (Houses[Index].bSearched) { if (AGloamUsable* Thing = Houses[Index].Drawers.Get()) { Thing->SetReady(false); } }
		if (Houses[Index].Used <= 0) { continue; }
		if (Kind == EGloamHouse::Bakery) { GiveBread(); }                   // boons are never saved
		if (Kind == EGloamHouse::PostOffice && Houses[Index].Used == 1) { LayParcels(Index); }
		if (Houses[Index].Used >= MostUses(Kind)) { ShowSpent(Index); }
		else if (Kind == EGloamHouse::PostOffice) { if (AGloamUsable* Thing = Houses[Index].Handle.Get()) { Thing->SetReady(false); } }
	}
	for (FFrontState& One : Fronts) { if (One.bKnocked) { if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(false); } } }
}

void AGloamCityStreets::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !bSettled || !Mode->IsFloorReady()) { return; }
	if (bWantsSleepers)
	{
		bWantsSleepers = false;
		for (int32 Index = 0; Index < Plan.Homes.Num(); ++Index)
		{
			if (Plan.Homes[Index].Behind != EGloamBehind::Sleeper) { continue; }
			const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Street, 80 + Index);
			FGloamExtrasHand::Elite(*Mode, Plan.Homes[Index].ExtraAt, false);
		}
	}
	TickLamps(DeltaTime);
	TickPanes(DeltaTime);
	if (HornIn > 0.f && (HornIn -= DeltaTime) <= 0.f) { SoundHorn(); }

	const AGloamWizard* Wizard = GetHero();
	if (!Wizard) { return; }
	const int32 Home = Plan.HomeAt(Mode->GetFloorInfo().WorldToCell(Wizard->GetActorLocation()));
	if (Home == LastHome) { return; }
	LastHome = Home;
	if (!HomeOf(Home) || Houses[Home].bSeen) { return; }
	Houses[Home].bSeen = true;
	const GloamCity::FHouse& Row = GloamCity::House(Plan.Homes[Home].Kind);
	Tell(FText::Format(LOCTEXT("Enter", "{0}. {1}"), Row.Name, Row.Line), Row.Light);
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::DoorOpen, Wizard->GetActorLocation(), 1.1f); }
}

void AGloamCityStreets::AddMarks(TArray<FVector>& Out) const
{
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		if (Houses[Index].bSeen && Houses[Index].Used < GloamCityStreetsLocal::MostUses(Plan.Homes[Index].Kind)) { Out.Add(Plan.Homes[Index].HandleAt); }
	}
}

void AGloamCityStreets::Write(GloamFloorCodec::FWriter& Out) const
{
	Out.Row();
	Out.Word("Is", "City");
	Out.Real("Lull", Lull);
	Out.Real("Horn", HornIn);
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		if (Houses[Index].Used == 0 && !Houses[Index].bSeen && !Houses[Index].bSearched) { continue; }
		Out.Row();
		Out.Word("Is", "House");
		Out.Word("Kind", TCHAR_TO_UTF8(GloamCity::House(Plan.Homes[Index].Kind).Id));
		Out.Int("Used", Houses[Index].Used);
		Out.Flag("Seen", Houses[Index].bSeen);
		Out.Flag("Searched", Houses[Index].bSearched);
	}
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		if (Lamps[Index].Left <= 0.f) { continue; }
		Out.Row();
		Out.Word("Is", "Lamp");
		Out.Int("At", Index);
		Out.Real("Left", Lamps[Index].Left);
	}
	for (int32 Index = 0; Index < Fronts.Num(); ++Index)
	{
		if (!Fronts[Index].bKnocked) { continue; }
		Out.Row();
		Out.Word("Is", "Knocked");
		Out.Int("At", Index);
	}
}

void AGloamCityStreets::Read(const GloamFloorCodec::FReader& In)
{
	using namespace GloamCityStreetsLocal;
	const uint32 Rows = In.NumRows("PartCity");
	for (uint32 Index = 0; Index < Rows; ++Index)
	{
		const GloamFloorCodec::FRow Row = In.Row("PartCity", Index);
		const FString Is = UTF8_TO_TCHAR(Row.Word("Is"));
		const int32 At = Row.Int32("At", 0);
		if (Is == TEXT("City"))
		{
			Lull = FMath::Clamp(Row.Real("Lull"), 0.f, GloamCity::GlazierPeace);
			HornIn = FMath::Clamp(Row.Real("Horn"), 0.f, HornWait);
		}
		else if (Is == TEXT("House"))
		{
			EGloamHouse Kind = EGloamHouse::Count;
			if (!GloamCity::FindHouse(UTF8_TO_TCHAR(Row.Word("Kind")), Kind)) { continue; }
			const int32 Home = Plan.Homes.IndexOfByPredicate([Kind](const GloamCity::FHome& One) { return One.Kind == Kind; });
			if (!Houses.IsValidIndex(Home)) { continue; }
			Houses[Home].Used = FMath::Clamp(Row.Int32("Used"), 0, MostUses(Kind));
			Houses[Home].bSeen = Row.Flag("Seen");
			Houses[Home].bSearched = Row.Flag("Searched");
		}
		else if (Is == TEXT("Lamp")) { if (Lamps.IsValidIndex(At)) { Lamps[At].Left = FMath::Clamp(Row.Real("Left"), 0.f, GloamConditions::LampSeconds); } }
		else if (Is == TEXT("Knocked")) { if (Fronts.IsValidIndex(At)) { Fronts[At].bKnocked = true; } }
	}
}

// ---------------------------------------------------------------- For the console

FString AGloamCityStreets::Report() const
{
	FString Kinds;
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		static const TCHAR* const Behind[] = { TEXT("nobody"), TEXT("shelves"), TEXT("a chest"), TEXT("a sleeper"), TEXT("?") };
		const GloamCity::FHome& Home = Plan.Homes[Index];
		Kinds += FString::Printf(TEXT(" %s(%s, used %d%s)"), GloamCity::House(Home.Kind).Id, Behind[FMath::Clamp(static_cast<int32>(Home.Behind), 0, 4)], Houses[Index].Used, Home.bMain ? TEXT("") : TEXT(", its thing found no wall"));
	}
	int32 Lit = 0;
	for (const FLamp& One : Lamps) { Lit += One.Left > 0.f ? 1 : 0; }
	return FString::Printf(TEXT("%d houses to enter, %d shut doors, %d lamps (%d lit), %d squares, next pane in %.0f s, peace %.0f s, coat %d;%s"),
		Houses.Num(), Fronts.Num(), Lamps.Num(), Lit, Plan.Squares.Num(), PaneIn, Lull, HasCoat() ? 1 : 0, *Kinds);
}

bool AGloamCityStreets::HouseAt(EGloamHouse Kind, FVector& OutHandle) const
{
	for (int32 Index = 0; Index < Houses.Num(); ++Index)
	{
		if (Kind == EGloamHouse::Count ? Houses[Index].Used > 0 : Plan.Homes[Index].Kind != Kind) { continue; }
		OutHandle = Plan.Homes[Index].HandleAt;
		return true;
	}
	return false;
}

bool AGloamCityStreets::UseHouse(EGloamHouse Kind)
{
	AGloamWizard* Wizard = GetHero();
	for (int32 Index = 0; Index < Houses.Num() && Wizard; ++Index)
	{
		if (Kind == EGloamHouse::Count ? Houses[Index].Used > 0 : Plan.Homes[Index].Kind != Kind) { continue; }
		if (Plan.Homes[Index].Kind == EGloamHouse::PostOffice && Houses[Index].Used == 1) { OnParcel(Houses[Index].Parcels.Num() > 1 ? Houses[Index].Parcels[1].Get() : nullptr, Wizard, Index * 3 + 1); }
		else { OnHouse(Houses[Index].Handle.Get(), Wizard, Index); }
		return true;
	}
	return false;
}

bool AGloamCityStreets::LampNear(const FVector& At, FVector& OutAt) const
{
	double Best = UE_DOUBLE_BIG_NUMBER;
	for (const FLamp& One : Lamps) { if (const double Far = FVector::DistSquared2D(One.At, At); Far < Best) { Best = Far; OutAt = One.At; } }
	return Lamps.Num() > 0;
}

bool AGloamCityStreets::FrontNear(const FVector& At, FVector& OutAt) const
{
	double Best = UE_DOUBLE_BIG_NUMBER;
	for (int32 Index = 0; Index < Fronts.Num(); ++Index)
	{
		if (!Plan.Fronts[Index].bKnock || Fronts[Index].bKnocked) { continue; }
		if (const double Far = FVector::DistSquared2D(Fronts[Index].At, At); Far < Best) { Best = Far; OutAt = Fronts[Index].At; }
	}
	return Best < UE_DOUBLE_BIG_NUMBER;
}

void AGloamCityStreets::LightNear(const FVector& At)
{
	for (int32 Index = 0; Index < Lamps.Num(); ++Index) { if (FVector::DistSquared2D(Lamps[Index].At, At) < 100.0) { LightLamp(Index, false); return; } }
}

void AGloamCityStreets::KnockNear(const FVector& At)
{
	for (int32 Index = 0; Index < Fronts.Num(); ++Index) { if (FVector::DistSquared2D(Fronts[Index].At, At) < 100.0) { OnKnock(Fronts[Index].Handle.Get(), GetHero(), Index); return; } }
}

// ---------------------------------------------------------------- What foes ask

float GloamCityFoes::WakeShare(const AGloamFoe& Foe)
{
	const AGloamCityStreets* City = AGloamCityStreets::Live(&Foe);
	if (!City) { return 1.f; }
	float Share = City->HasCoat() ? GloamCity::QuietCoat : 1.f;
	const AGloamWizard* Hero = AGloamWizard::Find(&Foe);
	if (Hero && City->InLight(Hero->GetActorLocation()))
	{
		Share *= GloamConditions::LampWake;
		if (GloamConditions::IsLightShy(Foe.GetKind())) { Share *= GloamConditions::LampShy; }
	}
	return Share;
}

float GloamCityFoes::Pace(const AGloamCreature& Who)
{
	const AGloamCityStreets* City = AGloamCityStreets::Live(&Who);
	const AGloamFoe* Foe = City ? ::Cast<AGloamFoe>(&Who) : nullptr;
	return Foe && GloamConditions::IsLightShy(Foe->GetKind()) && City->InLight(Foe->GetActorLocation()) ? GloamConditions::LampShy : 1.f;
}

bool GloamCityFoes::KeepsOut(const AGloamFoe& Foe, const AActor& Prey, FGloamProwl& Out)
{
	// Leaders and bosses put up with it, and so does one that has been hurt: standing in the light is a refuge, no safe place to shoot from.
	if (!GloamConditions::IsLightShy(Foe.GetKind()) || Foe.IsBoss() || Foe.IsElite() || Foe.HealthFraction() < GloamCityStreetsLocal::ShyBrave) { return false; }
	const AGloamCityStreets* City = AGloamCityStreets::Live(&Foe);
	const AGloamFloorState* State = AGloamFloorState::Find(&Foe);
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Foe);
	if ((!City && !State) || !Mode) { return false; }
	auto Lit = [City, State](const FVector& At) { return (City && City->InLight(At)) || (State && State->InLamplight(At)); };
	const FVector There = Prey.GetActorLocation();
	if (!Lit(There)) { return false; }

	const FVector Here = Foe.GetActorLocation();
	FVector Away = (Here - There).GetSafeNormal2D();
	if (Away.IsNearlyZero()) { Away = FVector::ForwardVector; }
	const float Turn = (Foe.GetUniqueID() & 1) != 0 ? 1.f : -1.f;
	if (Lit(Here))
	{
		// Out of it, by the way that is dark soonest, first of all away from him.
		for (const double Far : { 260.0, 560.0, 900.0, 1300.0 })
		{
			for (const float Angle : { 0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f })
			{
				const FVector Way = Away.RotateAngleAxis(Angle * Turn, FVector::UpVector);
				if (Lit(Here + Way * Far) || !Mode->IsWalkable(Here + Way * Far) || !Mode->IsWalkable(Here + Way * FMath::Min(Far, 180.0))) { continue; }
				Out = FGloamProwl();
				Out.Way = Way;
				Out.Pace = 1.f;
				return true;
			}
		}
		return false;                                           // nowhere to go: it fights
	}
	if (!Lit(Here - Away * 170.0)) { return false; }            // still far from it, so it comes nearer as any other
	// Along the edge, with its eyes on him.
	const FVector Along = Away.RotateAngleAxis(90.f * Turn, FVector::UpVector);
	Out = FGloamProwl();
	Out.bFaceTravel = false;
	Out.Pace = 0.45f;
	if (!Lit(Here + Along * 130.0) && Mode->IsWalkable(Here + Along * 130.0)) { Out.Way = Along; }
	return true;
}

// ---------------------------------------------------------------- The part of the floor

namespace GloamCityStreetsLocal
{
	struct FCityPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartCity"; }
		virtual int32 Order() const override { return 50; }

		virtual bool Make(AGloamGameMode& InMode) override { GloamCity::Forget(); return false; }

		static bool IsCity(const FGloamFloorInfo& Info) { return Info.Biome == EGloamBiome::Town && !Info.bBossFloor && !Info.IsMooring() && !Info.Below.HasOwnPlan(); }

		virtual void Shape(AGloamGameMode& InMode) override { if (IsCity(InMode.GetFloorInfo())) { GloamCity::ClearHouses(FGloamExtrasHand::Layout(InMode)); } }

		virtual void Keep(AGloamGameMode& InMode) override
		{
			GloamCity::Forget();
			const FGloamFloorInfo& Info = InMode.GetFloorInfo();
			if (!IsCity(Info)) { return; }
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(InMode);
			GloamCity::FBarred Barred;
			// Lamps Lit and Lamps Out have lamps of their own, in the same streets.
			const GloamConditions::FRow* State = GloamConditions::Find(Info.Way.Condition);
			Barred.bLamps = !State || (State->Rule != GloamConditions::ERule::LampsLit && State->Rule != GloamConditions::ERule::LampsOut);
			if (const int32 Sight = FGloamExtrasHand::SightRoom(InMode); Sight != INDEX_NONE) { Barred.Rooms.Add(Sight); }
			if (const AGloamDoors* Doors = AGloamDoors::Find(&InMode))
			{
				const FGloamExtras& Extras = Doors->GetPlan();
				for (const FIntPoint& C : Extras.Keep) { Barred.Street.Add(C); }        // the ground before a door: a house may well have one
				for (const int32 Room : { Extras.RestRoom, Extras.SideRoom, Extras.Wing.KeyRoom }) { if (Room != INDEX_NONE) { Barred.Rooms.Add(Room); } }
				if (Extras.Wing.IsValid()) { Barred.Cells.Add(Extras.Wing.Prize); Barred.Cells.Add(Extras.Wing.KeyCell); }
			}
			for (const FIntPoint& C : Info.Below.Pools) { Barred.Cells.Add(C); }
			if (Info.Below.MachineCell.X >= 0) { for (int32 Index = 0; Index < 9; ++Index) { Barred.Cells.Add(Info.Below.MachineCell + FIntPoint(Index % 3 - 1, Index / 3 - 1)); } }
			Barred.bEvent = Info.Event != EGloamEvent::None;
			if (const TSet<FIntPoint>* Taken = FGloamExtrasHand::Taken(InMode))
			{
				// What the layout itself has put into a room GloamCity knows. Whatever else is there belongs to another part of the floor.
				TSet<FIntPoint> Known(Layout.ChestCells);
				Known.Append(Layout.LampCells);
				Known.Add(Layout.EventCell);
				for (const FGloamNook& Nook : Layout.Secrets) { Known.Add(Nook.Door); }
				if (Layout.Vault.IsValid()) { Known.Add(Layout.Vault.Door); }
				for (const FGloamCut& Cut : Layout.Cuts) { Known.Add(Cut.Cell); }
				for (const FIntPoint& C : *Taken)
				{
					if (!Known.Contains(C) && !Barred.Street.Contains(C)) { Barred.Cells.Add(C); }
				}
			}

			GloamCity::FPlan& Plan = GloamCity::Now();
			Plan = GloamCity::Make(Layout, Barred, Forced);
			// Something solid on a square, as long as every street can still be walked.
			FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(InMode);
			for (int32 Index = Plan.Squares.Num() - 1; Index >= 0; --Index)
			{
				const FGloamFlowGrid::FMark Before = Grid.Save();
				Grid.BlockCell(Plan.Squares[Index]);
				if (!Grid.IsWhole(Info.Start)) { Grid.Restore(Before); Plan.Squares.RemoveAt(Index); }
			}
			TArray<int32> Rooms;
			for (const GloamCity::FHome& Home : Plan.Homes) { Rooms.Add(Home.Room); }
			FGloamExtrasHand::HouseRooms(InMode, Rooms);
			TArray<FIntPoint> Cells = Plan.Squares;
			for (const GloamCity::FLampSpot& One : Plan.Lamps) { Cells.Add(One.Cell); }
			for (const GloamCity::FFront& One : Plan.Fronts) { Cells.Add(One.Cell); }
			for (const GloamCity::FHome& Home : Plan.Homes) { Cells.Add(Home.Door); }
			FGloamExtrasHand::TakeCells(InMode, Cells);
		}

		virtual void Dress(AGloamGameMode& InMode) override { AGloamCityStreets::Arrive(InMode); }
		virtual void Ready(AGloamGameMode& InMode) override { if (AGloamCityStreets* City = AGloamCityStreets::Live(&InMode)) { City->Settle(); } }
		virtual void Leave(AGloamGameMode& InMode) override { GloamCity::Forget(); Here.Reset(); }
		virtual void AddMarks(const AGloamGameMode& InMode, TArray<FVector>& Out) const override { if (const AGloamCityStreets* City = AGloamCityStreets::Live(&InMode)) { City->AddMarks(Out); } }
		virtual uint32 Mark(const AGloamGameMode& InMode) const override { const AGloamCityStreets* City = AGloamCityStreets::Live(&InMode); return City ? City->Mark() : 0; }
		virtual void Write(const AGloamGameMode& InMode, GloamFloorCodec::FWriter& Out) const override { if (const AGloamCityStreets* City = AGloamCityStreets::Live(&InMode)) { City->Write(Out); } }
		virtual void Read(AGloamGameMode& InMode, const GloamFloorCodec::FReader& In) override { if (AGloamCityStreets* City = AGloamCityStreets::Live(&InMode)) { City->Read(In); } }
	};
	FCityPart CityPart;
}

void GloamCityStreets::Force(EGloamHouse Kind) { GloamCityStreetsLocal::Forced = Kind; }

#undef LOCTEXT_NAMESPACE
