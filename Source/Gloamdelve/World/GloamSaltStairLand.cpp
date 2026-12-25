#include "GloamSaltStairLand.h"

#include "Gloamdelve.h"
#include "GloamAir.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamBookWatch.h"
#include "GloamCreature.h"
#include "GloamDoors.h"
#include "GloamFloorBuilder.h"
#include "GloamFloorParts.h"
#include "GloamFloorState.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGround.h"
#include "GloamLayout.h"
#include "GloamPartsBelow.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamDice.h"
#include "Rules/GloamFieldBook.h"
#include "Rules/GloamFloorCodec.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#include <cstring>

#define LOCTEXT_NAMESPACE "GloamSaltStairLand"

namespace GloamSaltStairLandLocal
{
	constexpr double Awake = 2600.0;                    // cm: nobody further from the hero than this breaks anything
	constexpr float TreadEvery = 0.05f;
	constexpr int32 MostTreads = 64;
	constexpr float RimOut = 58.f;                      // from the edge of a cell to where somebody climbs out
	constexpr double BrineDeep = 45.0;
	const FName Pages[3] = { TEXT("Place_ThinCrust"), TEXT("Place_Boom"), TEXT("Place_Hulk") };     // as in GloamFieldBook::Place, whose own names may not be ready yet when this file begins
	const FName SheetNames[4] = { TEXT("SM_Salt_FloorAlt"), TEXT("SM_HazardCrust"), TEXT("SM_HazardCrustSunk"), TEXT("SM_HazardCrustSunk_Water") };
	const FLinearColor SaltWhite(0.94f, 0.96f, 1.f);
	const FLinearColor Amber(1.f, 0.74f, 0.36f);
	const FLinearColor Alarm(1.f, 0.45f, 0.35f);

	bool Flies(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::CinderMoth || Kind == EGloamFoeKind::StarOwl || Kind == EGloamFoeKind::InkRay; }
	FVector Flat(const FVector& At) { return FVector(At.X, At.Y, 0.0); }
	int32 HeapOf(int32 Floor) { return 4 + Floor / 2; }
	bool IsWord(const char* A, const char* B) { return std::strcmp(A, B) == 0; }
}

// ---------------------------------------------------------------- What the game mode and the builder lend

void FGloamExtrasHand::LeaveOpen(AGloamGameMode& Mode, const TArray<FIntPoint>& Cells) { if (Mode.Builder) { Mode.Builder->KeepOpen.Append(Cells); } }
int32 FGloamExtrasHand::SightRoom(const AGloamGameMode& Mode) { return Mode.Sight.Id.IsNone() ? INDEX_NONE : Mode.Sight.Room; }
const FGloamSetPlan* FGloamExtrasHand::SetPlan(const AGloamGameMode& Mode) { return Mode.Builder ? &Mode.Builder->GetSetPlan() : nullptr; }

// ---------------------------------------------------------------- The part of the floor

namespace GloamSaltStairLandLocal
{
	// What the builder and the grid have to know before the furniture goes in.
	void TellGrid(AGloamGameMode& Delve, const GloamSaltStair::FPlan& Plan, bool bTake);

	// Only those pieces of the crust that leave a firm way to everything. The grid knows the rest of the plan already.
	void ThinCrust(const GloamSaltStair::FPlan& All, FGloamFlowGrid Grid, const FIntPoint& Start, GloamSaltStair::FPlan& Out)
	{
		TArray<int32> Now;                              // number of each piece in the new list
		Now.Init(INDEX_NONE, All.Crust.Num());
		Out.Crust.Reset();
		for (int32 Index = 0; Index < All.Crust.Num(); ++Index)
		{
			const FGloamFlowGrid Before = Grid;
			Grid.BlockCell(All.Crust[Index]);
			if (Grid.IsWhole(Start)) { Now[Index] = Out.Crust.Add(All.Crust[Index]); }
			else { Grid = Before; }
		}
		Out.Buried.Reset();
		for (GloamSaltStair::FBuried One : All.Buried)
		{
			if (One.Crust != INDEX_NONE)
			{
				One.Crust = Now.IsValidIndex(One.Crust) ? Now[One.Crust] : INDEX_NONE;
				if (One.Crust == INDEX_NONE) { continue; }
			}
			Out.Buried.Add(One);
		}
	}

	void TellGrid(AGloamGameMode& Delve, const GloamSaltStair::FPlan& Plan, bool bTake)
	{
		using namespace GloamSaltStair;
		FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(Delve);
		const FGloamFloorInfo& Info = Delve.GetFloorInfo();
		TArray<FIntPoint> Ours = Plan.Crust;
		TArray<FIntPoint> Open;
		// Shut while the rooms are furnished, so that the floor stays whole without them. Dress of the part lifts it again.
		for (const FIntPoint& C : Plan.Crust) { Grid.BlockCell(C); }
		for (const FBuried& One : Plan.Buried)
		{
			if (One.Crust != INDEX_NONE || One.Ship != INDEX_NONE) { continue; }
			Ours.Add(One.Cell);
			Grid.BlockCell(One.Cell);
			Grid.AddDisc(Info.CellToWorld(One.Cell), 62.f);
		}
		for (int32 Index = 0; Index < Plan.Vanes.Num(); ++Index)
		{
			Ours.Add(Plan.Vanes[Index]);
			Grid.AddDisc(Info.CellToWorld(Plan.Vanes[Index]) + FVector(Plan.VaneWalls[Index].X, Plan.VaneWalls[Index].Y, 0.0) * 120.0, 36.f);
		}
		for (const FShip& Ship : Plan.Ships)
		{
			const FHull& Hull = Of(Ship.Hull);
			const FVector Heart = Info.CellToWorld(Ship.Middle);
			for (int32 Index = -2; Index <= 2; ++Index) { Ours.Add(Ship.Cell(Index)); Open.Add(Ship.Cell(Index)); }
			if (Ship.Hull == EHull::Ribs)
			{
				// Three and a half metres to each side of the middle, along the keel.
				Grid.BlockEdge(Ship.Middle, Ship.Middle + Ship.TallWay());
				Grid.BlockEdge(Ship.Middle, Ship.Middle - Ship.TallWay());
				for (int32 Index = 0; Index < 4; ++Index) { Grid.BlockCorner(Ship.Middle + FIntPoint(Index % 2, Index / 2)); }
				for (int32 Index = -4; Index <= 4; ++Index) { for (const double Side : { -133.0, 133.0 }) { Grid.AddDisc(Ship.ToWorld(Heart, FVector(Index * 80.0, Side, 0.0)), 38.f); } }
				continue;
			}
			for (int32 Index = -1; Index <= 1; ++Index)
			{
				const FIntPoint C = Ship.KeelCell(Index);
				for (const bool bTall : { true, false })
				{
					const FIntPoint Beside = bTall ? C + Ship.TallWay() : C - Ship.TallWay();
					if ((((bTall ? Hull.Tall : Hull.Low) >> (Index + 1)) & 1) == 0 || !Info.IsOpen(Beside)) { continue; }
					Grid.BlockEdge(C, Beside);
					for (int32 Disc = -1; Disc <= 1; ++Disc) { Grid.AddDisc(Ship.ToWorld(Heart, FVector(Index * 400.0 + Disc * 140.0, bTall ? 200.0 : -200.0, 0.0)), 48.f); }
				}
			}
			for (const FHullPart& One : HullParts())
			{
				if (One.Hull == Ship.Hull && One.BlockX > 0.f) { Grid.AddDisc(Ship.ToWorld(Heart, FVector(One.X, One.Y, 0.0)), FMath::Max(One.BlockX, One.BlockY) * 0.42f); }
			}
		}
		if (!bTake) { return; }
		FGloamExtrasHand::TakeCells(Delve, Ours);
		FGloamExtrasHand::LeaveOpen(Delve, Open);
	}

	// The same plan with less on it. Finds know their crust and their ship by number, so whole kinds go.
	GloamSaltStair::FPlan Without(const GloamSaltStair::FPlan& Whole, bool bMounds, bool bCrust, bool bShips)
	{
		GloamSaltStair::FPlan Out = Whole;
		if (bCrust) { Out.Crust.Reset(); }
		if (bShips) { Out.Ships.Reset(); }
		if (bMounds && bCrust && bShips) { Out.Vanes.Reset(); Out.VaneWalls.Reset(); }
		Out.Buried.RemoveAll([=](const GloamSaltStair::FBuried& One)
		{
			if (One.Crust != INDEX_NONE) { return bCrust; }
			if (One.Ship != INDEX_NONE) { return bShips; }
			return bMounds;
		});
		return Out;
	}

	struct FSaltPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return "PartSaltStair"; }
		virtual int32 Order() const override { return 50; }

		virtual void Keep(AGloamGameMode& Delve) override
		{
			bHere = false;
			Plan = GloamSaltStair::FPlan();
			const FGloamFloorInfo& Info = Delve.GetFloorInfo();
			if (Info.Biome != EGloamBiome::Salt || Info.IsMooring()) { return; }
			bHere = true;
			Plan.Seed = Info.Seed;
			Plan.Side = GloamSaltStair::SideOf(Info.Seed);
			// The weather has only one wind here, or the sand would fly against the vanes.
			FGloamExtrasHand::Info(Delve).Below.WindYaw = static_cast<float>(GloamSaltStair::WayOf(Plan.Side).Rotation().Yaw);
			const FGloamLayout& Layout = FGloamExtrasHand::Layout(Delve);
			// The masts are solid. The grid knows them before the furniture comes.
			for (const FIntPoint& C : Layout.HazardCells) { FGloamExtrasHand::Flow(Delve).BlockCell(C); }
			if (Info.bBossFloor || Info.Below.HasOwnPlan()) { return; }

			TSet<FIntPoint> Taken;
			if (const TSet<FIntPoint>* Known = FGloamExtrasHand::Taken(Delve)) { Taken = *Known; }
			TSet<FIntPoint> Open;
			for (const FIntPoint& C : Layout.HazardCells) { for (int32 Index = 0; Index < 9; ++Index) { Open.Add(C + FIntPoint(Index % 3 - 1, Index / 3 - 1)); } }
			GloamSaltStair::FAsk Ask{ Layout, Info.Seed, Taken, Open, Layout.HazardCells, FGloamExtrasHand::SightRoom(Delve) };
			for (const FIntPoint& C : { Layout.ShrineCell, Info.EventCell }) { if (Layout.InGrid(C)) { Ask.Solid.Add(C); } }
			if (Info.Event == EGloamEvent::LampVigil || Info.Event == EGloamEvent::Cartographer) { Ask.Solid.Append(Layout.LampCells); }
			if (const AGloamDoors* Doors = AGloamDoors::Find(&Delve))
			{
				// The cell of the key counts as shut even when somebody carries it: a floor that is opened again must get the same plan.
				const FGloamExtras& Extras = Doors->GetPlan();
				for (const FIntPoint& C : { Extras.RestCell, Extras.SideCell }) { if (Layout.InGrid(C)) { Ask.Solid.Add(C); } }
				if (Extras.Wing.IsValid() && Layout.InGrid(Extras.Wing.KeyCell)) { Ask.Solid.Add(Extras.Wing.KeyCell); Taken.Add(Extras.Wing.KeyCell); }
			}
			const double Began = FPlatformTime::Seconds();
			Plan = GloamSaltStair::Make(Ask);
			const FString Wrong = GloamSaltStair::Check(Ask, Plan);
			if (!Wrong.IsEmpty())
			{
				// Never seen in the tests. Better a floor with nothing on it than one that cannot be crossed.
				UE_LOG(LogGloam, Warning, TEXT("Salt Stair, number %d: %s"), Info.Seed, *Wrong);
				const int32 Side = Plan.Side;
				Plan = GloamSaltStair::FPlan();
				Plan.Seed = Info.Seed;
				Plan.Side = Side;
			}
			FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(Delve);
			const bool bWhole = Grid.IsWhole(Info.Start);
			const FGloamFlowGrid Before = Grid;
			if (bWhole)
			{
				// Something of another part may stand where the plan did not know of it. Then as little as possible is left out.
				const GloamSaltStair::FPlan All = Plan;
				for (int32 Less = 0; Less < 8; ++Less)
				{
					Plan = Without(All, (Less & 1) != 0, (Less & 2) != 0, (Less & 4) != 0);
					TellGrid(Delve, Plan, false);
					const bool bFits = Grid.IsWhole(Info.Start);
					if (bFits && Less == 2) { ThinCrust(All, Grid, Info.Start, Plan); }
					Grid = Before;
					if (!bFits) { continue; }
					if (Less > 0) { UE_LOG(LogGloam, Log, TEXT("Salt Stair, number %d: left out%s%s%s, or the floor would not be whole; %d of %d pieces of crust"), Info.Seed, (Less & 1) != 0 ? TEXT(" mounds") : TEXT(""), (Less & 2) != 0 ? TEXT(" crust") : TEXT(""), (Less & 4) != 0 ? TEXT(" ships") : TEXT(""), Plan.Crust.Num(), All.Crust.Num()); }
					break;
				}
			}
			TellGrid(Delve, Plan, true);
			GloamSaltStair::SetTiles(Plan.Crust);
			UE_LOG(LogGloam, Log, TEXT("Salt Stair: %d ships, %d crust, %d finds, planned in %.1f ms"), Plan.Ships.Num(), Plan.Crust.Num(), Plan.Buried.Num(), (FPlatformTime::Seconds() - Began) * 1000.0);
		}

		virtual void Dress(AGloamGameMode& Delve) override
		{
			if (!bHere) { return; }
			FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(Delve);
			for (const FIntPoint& C : Plan.Crust) { Grid.FreeCell(C); }        // foes may be led over it
			const FGloamFloorInfo& Info = Delve.GetFloorInfo();
			if (AGloamSaltStair* Land = AGloamSaltStair::FindOrMake(Delve)) { Land->Build(Plan, Info.bBossFloor || Info.Below.HasOwnPlan()); }
			Grid.FlowFrom(Info.Start);
		}
		virtual void Leave(AGloamGameMode& Delve) override
		{
			bHere = false;
			Plan = GloamSaltStair::FPlan();
			GloamSaltStair::SetTiles(TArray<FIntPoint>());
		}
		virtual void AddMarks(const AGloamGameMode& Delve, TArray<FVector>& Out) const override { if (const AGloamSaltStair* Land = Of(Delve)) { Land->AddMarks(Out); } }
		virtual uint32 Mark(const AGloamGameMode& Delve) const override { const AGloamSaltStair* Land = Of(Delve); return Land ? Land->Mark() : 0; }
		virtual void Write(const AGloamGameMode& Delve, GloamFloorCodec::FWriter& Out) const override { if (const AGloamSaltStair* Land = Of(Delve)) { Land->Write(Out); } }
		virtual void Read(AGloamGameMode& Delve, const GloamFloorCodec::FReader& In) override { if (AGloamSaltStair* Land = Of(Delve)) { Land->Read(In); } }

	private:
		AGloamSaltStair* Of(const AGloamGameMode& Delve) const { return bHere ? AGloamSaltStair::Find(&Delve) : nullptr; }
		GloamSaltStair::FPlan Plan;
		bool bHere = false;
	};
	static FSaltPart SaltPart;
}

// ---------------------------------------------------------------- The actor

AGloamSaltStair* AGloamSaltStair::Find(const UObject* WorldContext) { return GloamFindOne<AGloamSaltStair>(WorldContext); }

AGloamSaltStair* AGloamSaltStair::FindOrMake(AGloamGameMode& InMode)
{
	if (AGloamSaltStair* Made = Find(&InMode)) { return Made; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamSaltStair* Made = InMode.GetWorld()->SpawnActor<AGloamSaltStair>(AGloamSaltStair::StaticClass(), FTransform::Identity, Params);
	if (!Made) { return nullptr; }
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	Made->Mode = &InMode;
	Made->LandPlan.Seed = Info.Seed;
	Made->LandPlan.Side = GloamSaltStair::SideOf(Info.Seed);
	Made->Air = GloamDice::Stream(Info.Seed, GloamDice::EWho::Crust, 9);
	return Made;
}

bool AGloamSaltStair::Take(AGloamGameMode* InMode, const TArray<FVector>& Spots, EGloamBiome Biome)
{
	if (Biome != EGloamBiome::Salt || !InMode) { return false; }
	if (Spots.Num() == 0) { return true; }
	// A side delve below the Salt Stair has no wind, so nothing would ever swing there: a mast without a boom.
	if (AGloamSaltStair* Land = FindOrMake(*InMode))
	{
		for (const FVector& At : Spots) { Land->AddBoom(At); }
		// In its own region the part of the floor builds the land. Lent to another one, nobody else would wake it, and its booms would never swing.
		if (InMode->GetFloorInfo().Biome != EGloamBiome::Salt) { Land->Lend(); }
	}
	return true;
}

void AGloamSaltStair::Lend()
{
	if (bBuilt) { return; }
	const GloamSaltStair::FPlan Own = LandPlan;             // nothing but the number and the side of the wind
	Build(Own, false);
	Force = { 0.f, 0.f };
}

void AGloamSaltStair::Build(const GloamSaltStair::FPlan& InPlan, bool bInHall)
{
	if (bBuilt || !Mode) { return; }
	bBuilt = true;
	bHall = bInHall;
	LandPlan = InPlan;
	const GloamConditions::FRow* State = GloamConditions::Find(Mode->GetFloorInfo().Way.Condition);
	bDust = State && State->Rule == GloamConditions::ERule::DustWind;
	bMirror = State && State->Rule == GloamConditions::ERule::Mirror;
	CrustHolds = GloamSaltStair::HoldsNow(State && State->Rule == GloamConditions::ERule::NightFrost);
	Treads.Reserve(GloamSaltStairLandLocal::MostTreads);
	Laters.Reserve(16);
	BuildCrust();
	BuildFinds();
	BuildShips();
	BuildWorks();
	BuildWind();
}

void AGloamSaltStair::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !bBuilt || !Mode->IsFloorReady()) { return; }
	AGloamWizard* Wizard = GetHero();
	if (!Wizard) { return; }
	const FVector Hero = GloamSaltStairLandLocal::Flat(Wizard->GetActorLocation());
	TickWind(DeltaTime, Hero);
	TickBooms(DeltaTime, Hero);
	TickCrust(DeltaTime, *Wizard);
	TickFinds(DeltaTime, Hero);
	TickLater(DeltaTime);
	TickShips(DeltaTime, Hero);
	TickWorks(DeltaTime, Hero);
}

// ---------------------------------------------------------------- Shared

float AGloamSaltStair::HazardWarn() const { return FMath::Max(1.f, GloamState::HazardWarn(this)); }

void AGloamSaltStair::NoteSeen(EPlace Which)
{
	const uint8 Bit = static_cast<uint8>(1u << static_cast<uint32>(Which));
	if ((Noted & Bit) != 0) { return; }
	Noted |= Bit;
	if (UGloamBookWatch* Watch = UGloamBookWatch::Get(this)) { Watch->NotePage(GloamSaltStairLandLocal::Pages[static_cast<int32>(Which)], 0); }
}

void AGloamSaltStair::NoteStruck(EPlace Which, int32 Foes) const
{
	UGloamBookWatch* Watch = Foes > 0 ? UGloamBookWatch::Get(this) : nullptr;
	if (Watch) { Watch->NotePage(GloamSaltStairLandLocal::Pages[static_cast<int32>(Which)], 1, Foes); }
}

float AGloamSaltStair::BookShare(EPlace Which) const { return GloamBook::PlaceStrength(this, GloamSaltStairLandLocal::Pages[static_cast<int32>(Which)]); }

void AGloamSaltStair::Everyone(const FVector& At, float Reach, TArray<AGloamCreature*, TInlineAllocator<48>>& Out) const
{
	for (const TWeakObjectPtr<AGloamCreature>& Friend : AGloamCreature::HeroSide(GetWorld()))
	{
		AGloamCreature* Body = Friend.Get();
		if (Body && Body->IsUp() && FVector::DistSquared2D(Body->GetActorLocation(), At) < FMath::Square(Reach + Body->GetSimpleCollisionRadius())) { Out.Add(Body); }
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Foe->IsBuried() || GloamSaltStairLandLocal::Flies(Foe->GetKind())) { continue; }
		if (FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Reach + Foe->GetSimpleCollisionRadius())) { Out.Add(Foe); }
	}
}

// Foes have far more health than the hero deals with, so the same blow counts for more on them. As in GloamRegionHazards.
FGloamHit AGloamSaltStair::HitFor(bool bHero, const FVector& From, float Share, EGloamElement Element, float Push) const
{
	const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Floor);
	FGloamHit Hit;
	Hit.Amount = bHero ? 9.f * Share * GloamRules::FoeDamageScale(Floor) : 22.f * Share * GloamRules::FoeHealthScale(Floor);
	Hit.Element = Element;
	Hit.PushSpeed = Push;
	Hit.Origin = From;
	Hit.bStagger = !bHero;
	return Hit;
}

void AGloamSaltStair::Strike(AGloamCreature& Body, const FVector& From, float HeroShare, float FoeShare, EGloamElement Element, float Push) const
{
	const bool bHero = Body.GetTeam() == EGloamTeam::Hero;
	Body.TakeHit(HitFor(bHero, From, bHero ? HeroShare : FoeShare, Element, Push), nullptr);
}

void AGloamSaltStair::StrikeCircle(const FVector& At, float Radius, float HeroShare, float FoeShare, EGloamElement Element, float Push) const
{
	const float Reach = Radius - GloamFair::CircleEdge;
	AGloamCreature::HitCircle(GetWorld(), At, Reach, HitFor(true, At, HeroShare, Element, Push), EGloamTeam::Hero, nullptr, false);
	AGloamCreature::HitCircle(GetWorld(), At, Reach, HitFor(false, At, FoeShare, Element, Push), EGloamTeam::Foe, nullptr, false);
}

void AGloamSaltStair::AddLater(ELater Kind, int32 Which, float Seconds, const FVector& At, const FVector& To)
{
	FLater& One = Laters.AddDefaulted_GetRef();
	One.Kind = Kind;
	One.Which = Which;
	One.Left = Seconds;
	One.At = At;
	One.To = To;
}

void AGloamSaltStair::TickLater(float DeltaTime)
{
	using namespace GloamSaltStair;
	for (int32 Index = Laters.Num() - 1; Index >= 0; --Index)
	{
		Laters[Index].Left -= DeltaTime;
		if (Laters[Index].Left > 0.f) { continue; }
		const FLater One = Laters[Index];
		Laters.RemoveAtSwap(Index);
		UGloamFx* Fx = GetFx();
		switch (One.Kind)
		{
		case Powder:
			if (Fx)
			{
				Fx->Burst(One.At + FVector(0.0, 0.0, 40.0), PowderReach, EGloamElement::Ember, 1.2f);
				Fx->Cue(EGloamCue::HazardHit, One.At, 0.7f);
				Fx->Motes(EGloamMote::Smoke, One.At, FVector::UpVector, 26, 260.f, 0.6f, 1.5f);
			}
			if (AGloamWizard* Wizard = GetHero()) { Wizard->Shake(0.5f); }
			StrikeCircle(One.At, PowderReach, PowderHero, PowderFoe, EGloamElement::Ember, 700.f);
			{
				const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Crust, 200 + One.Which);
				FGloamExtrasHand::DropLoot(*Mode, One.To, 1, 0.3f, EGloamRarity::Etched);
				FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, GloamSaltStairLandLocal::HeapOf(Mode->GetFloorInfo().Floor), One.To);
			}
			break;
		case Grip:
			RiseAround(One.At, 200 + One.Which, 0.09f, 5);
			break;
		case Net:
			NetFalls(One.Which, One.At);
			break;
		default:
			ShotLands(One.At, One.To);
			break;
		}
	}
}

int32 AGloamSaltStair::RiseAround(const FVector& At, int32 Which, float Share, int32 Most)
{
	TArray<FVector> Holes;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const double Angle = UE_DOUBLE_PI * (0.25 + 0.5 * Index);
		FVector Free;
		if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(At + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * 330.0, 60.f, Free) && CrustOf(Mode->GetFloorInfo().WorldToCell(Free)) == INDEX_NONE) { Holes.Add(Free); }
	}
	if (Holes.Num() == 0) { Holes.Add(At); }
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Crust, Which);
	return FGloamExtrasHand::Rise(*Mode, Holes, GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * Share, true, Most);
}

// ---------------------------------------------------------------- Crust

int32 AGloamSaltStair::CrustOf(const FIntPoint& Cell) const
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const int32* Known = CrustAt.Num() > 0 && Info.InGrid(Cell) ? CrustAt.Find(Info.ToIndex(Cell)) : nullptr;
	return Known ? *Known : INDEX_NONE;
}

void AGloamSaltStair::BuildCrust()
{
	using namespace GloamSaltStairLandLocal;
	if (LandPlan.Crust.Num() == 0) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (const FIntPoint& C : LandPlan.Crust)
	{
		CrustAt.Add(Info.ToIndex(C), Crust.Num());
		FCrust& One = Crust.AddDefaulted_GetRef();
		One.Cell = C;
		One.At = Info.CellToWorld(C);
	}
	UGloamAssets* Assets = UGloamAssets::Get(this);
	for (const FName& Name : SheetNames)
	{
		const FGloamMesh Found = Assets ? Assets->Find(Name) : FGloamMesh();
		SheetFix.Add(Found.Fix);
		if (!Found.Mesh) { Sheets.Add(nullptr); continue; }
		UInstancedStaticMeshComponent* Sheet = NewObject<UInstancedStaticMeshComponent>(this);
		Sheet->SetMobility(EComponentMobility::Movable);
		Sheet->SetupAttachment(Base);
		Sheet->SetStaticMesh(Found.Mesh);
		if (Found.Material) { Sheet->SetMaterial(0, Found.Material); }
		Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sheet->SetGenerateOverlapEvents(false);
		Sheet->SetCanEverAffectNavigation(false);
		Sheet->SetCastShadow(false);
		Sheet->RegisterComponent();
		TArray<FTransform> Laid;
		for (const FCrust& One : Crust) { Laid.Add(Found.Fix * FTransform(FRotator::ZeroRotator, One.At, FVector::ZeroVector)); }
		Sheet->AddInstances(Laid, false, true, false);
		Sheets.Add(Sheet);
	}
	for (int32 Index = 0; Index < Crust.Num(); ++Index) { Show(Index); }
}

// The three states lie on the same place with the same turn; two of them have no size.
void AGloamSaltStair::Show(int32 Index)
{
	const FCrust& One = Crust[Index];
	const int32 Seen = One.Stage == Sunk ? 2 : One.Steps > 0 || One.Stage == Warned ? 1 : 0;
	const FRotator Turn(0.f, 90.f * ((One.Cell.X * 7 + One.Cell.Y * 13) % 4), 0.f);
	const bool bNoHole = !Sheets.IsValidIndex(2) || !Sheets[2];          // then the cracked piece lies deeper
	for (int32 Which = 0; Which < Sheets.Num(); ++Which)
	{
		if (!Sheets[Which]) { continue; }
		bool bShown = Which == Seen || (Which == 3 && Seen == 2);
		double Down = 0.0;
		if (Seen == 2 && bNoHole && Which == 1) { bShown = true; Down = GloamSaltStairLandLocal::BrineDeep; }
		const FTransform Where(Turn, One.At - FVector(0.0, 0.0, Down), bShown ? FVector::OneVector : FVector::ZeroVector);
		Sheets[Which]->UpdateInstanceTransform(Index, SheetFix[Which] * Where, true, true, true);
	}
}

void AGloamSaltStair::TickCrust(float DeltaTime, AGloamWizard& Wizard)
{
	using namespace GloamSaltStairLandLocal;
	if (Crust.Num() == 0) { return; }
	for (int32 Index = 0; Index < Crust.Num(); ++Index)
	{
		if (Crust[Index].Stage == Warned && (Crust[Index].Clock -= DeltaTime) <= 0.f) { Sink(Index, false); }
	}
	if ((Beat -= DeltaTime) > 0.f) { return; }
	Beat = TreadEvery;
	// A dodge does not touch it. That is worth something.
	Tread(Wizard, FGloamExtrasHand::InDodge(Wizard) ? 0 : GloamSaltStair::StepsOf(0.f, true));
	const FVector Hero = Wizard.GetActorLocation();
	const TArray<TWeakObjectPtr<AGloamFoe>>& Foes = Mode->GetFoes();
	for (int32 Index = 0; Index < Foes.Num(); ++Index)
	{
		AGloamFoe* Foe = Foes[Index].Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsBuried() || Flies(Foe->GetKind()) || FVector::DistSquared2D(Foe->GetActorLocation(), Hero) > FMath::Square(Awake)) { continue; }
		Tread(*Foe, GloamSaltStair::StepsOf(Foe->GetSimpleCollisionRadius(), false));
	}
}

void AGloamSaltStair::Tread(AGloamCreature& Body, int32 Weight)
{
	const FVector At = Body.GetActorLocation();
	const int32 Here = Weight > 0 ? CrustOf(Mode->GetFloorInfo().WorldToCell(At)) : INDEX_NONE;
	FTread* Mine = nullptr;
	FTread* Spare = nullptr;
	for (FTread& One : Treads)
	{
		if (One.Who.Get() == &Body) { Mine = &One; break; }
		if (!Spare && (One.On == INDEX_NONE || !One.Who.IsValid())) { Spare = &One; }
	}
	if (Here == INDEX_NONE)
	{
		if (Mine) { Mine->On = INDEX_NONE; }
		return;
	}
	if (!Mine)
	{
		if (Spare) { Mine = Spare; }
		else if (Treads.Num() < GloamSaltStairLandLocal::MostTreads) { Mine = &Treads.AddDefaulted_GetRef(); }
		else { return; }                                    // more than sixty on the crust at once: the others count from the next beat on
		*Mine = FTread();
		Mine->Who = &Body;
	}
	const bool bNew = Mine->On != Here;
	Mine->Walked = bNew ? 0.f : Mine->Walked + static_cast<float>(FVector::Dist2D(At, Mine->Last));
	Mine->On = Here;
	Mine->Last = At;
	if (!bNew)
	{
		if (Mine->Walked < GloamSaltStair::StepEvery) { return; }
		Mine->Walked = 0.f;
	}
	Step(Here, Weight);
}

void AGloamSaltStair::Step(int32 Index, int32 Weight)
{
	FCrust& One = Crust[Index];
	if (One.Stage != Firm) { return; }
	const bool bFirst = One.Steps == 0;
	NoteSeen(EPlace::Crust);
	One.Steps += Weight;
	if (bFirst) { Show(Index); }
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::CrustCrack, One.At, 1.f + 0.12f * One.Steps);
		Fx->Motes(EGloamMote::Dust, One.At, FVector::UpVector, 7, 120.f, 0.8f, 0.7f, GloamSaltStairLandLocal::SaltWhite);
	}
	if (One.Steps >= CrustHolds) { Warn(Index); }
}

void AGloamSaltStair::Warn(int32 Index)
{
	FCrust& One = Crust[Index];
	if (One.Stage != Firm) { return; }
	One.Stage = Warned;
	One.Clock = GloamSaltStair::SinkWarn * HazardWarn();
	Show(Index);
	if (UGloamFx* Fx = GetFx())
	{
		// The mark is the whole piece: what lies inside it is gone in a second.
		const FVector Half(GloamSaltStair::CellHalf, 0.0, 0.0);
		Fx->WarnLine(One.At - Half, One.At + Half, GloamSaltStair::CellHalf * 2.f, One.Clock);
		Fx->Cue(EGloamCue::HazardWarn, One.At, 1.2f);
	}
	if (!bWarnedOnce)
	{
		bWarnedOnce = true;
		if (const AGloamWizard* Wizard = GetHero(); Wizard && FVector::Dist2D(Wizard->GetActorLocation(), One.At) < 300.0) { Tell(LOCTEXT("Sinks", "The crust gives way"), GloamSaltStairLandLocal::Alarm); }
	}
}

FVector AGloamSaltStair::RimFor(const FCrust& One, const FVector& From) const
{
	using namespace GloamSaltStairLandLocal;
	const FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(*Mode);
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector Off = Flat(From) - One.At;
	const double Out = GloamSaltStair::CellHalf + RimOut;
	FVector Best = One.At;
	double Least = TNumericLimits<double>::Max();
	for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) })
	{
		const FIntPoint Cell = One.Cell + Way;
		const int32 Other = CrustOf(Cell);
		if (!Info.IsOpen(Cell) || (Other != INDEX_NONE && Crust[Other].Stage == Sunk)) { continue; }
		for (const double Aside : { 0.0, 1.0, -1.0 })
		{
			const FVector At = One.At + (Way.X != 0 ? FVector(Way.X * Out, Aside != 0.0 ? Aside * 130.0 : FMath::Clamp(Off.Y, -140.0, 140.0), 0.0)
				: FVector(Aside != 0.0 ? Aside * 130.0 : FMath::Clamp(Off.X, -140.0, 140.0), Way.Y * Out, 0.0));
			if (!Grid.IsFree(At, 34.f)) { continue; }
			const double Far = FVector::Dist2D(At, From) + (Other != INDEX_NONE ? 400.0 : 0.0);
			if (Far < Least) { Least = Far; Best = At; }
		}
	}
	if (Least == TNumericLimits<double>::Max()) { Grid.FindFreeNear(One.At + FVector(Out, 0.0, 0.0), 40.f, Best); }
	return Best;
}

void AGloamSaltStair::Sink(int32 Index, bool bQuiet)
{
	using namespace GloamSaltStair;
	if (Crust[Index].Stage == Sunk) { return; }
	Crust[Index].Stage = Sunk;
	Crust[Index].Clock = 0.f;
	Show(Index);
	const FCrust One = Crust[Index];
	FGloamExtrasHand::Flow(*Mode).BlockCell(One.Cell);
	if (One.Buried != INDEX_NONE) { OpenFind(One.Buried); }

	if (!bQuiet)
	{
		if (UGloamFx* Fx = GetFx())
		{
			Fx->Cue(EGloamCue::CrustSink, One.At);
			Fx->Motes(EGloamMote::Splash, One.At, FVector::UpVector, 34, 420.f, 0.6f, 1.4f);
			Fx->Motes(EGloamMote::Chip, One.At, FVector::UpVector, 22, 300.f, 0.8f, 1.2f, GloamSaltStairLandLocal::SaltWhite);
			Fx->Ring(One.At + FVector(0.0, 0.0, 6.0), CellHalf, 0.4f, EGloamElement::Brine);
		}
		UGloamWetGround* Water = UGloamWetGround::Get(this);
		const float FoeShare = SinkFoe * BookShare(EPlace::Crust);
		int32 Fallen = 0;
		TArray<AGloamCreature*, TInlineAllocator<48>> Near;
		Everyone(One.At, CellHalf * 1.5f, Near);
		for (AGloamCreature* Body : Near)
		{
			if (!IsValid(Body) || !Body->IsUp()) { continue; }
			// What one sees is a square, a little kinder than its mark.
			const FVector Off = Body->GetActorLocation() - One.At;
			const double Reach = CellHalf - GloamFair::LineEdge + FMath::Min(Body->GetSimpleCollisionRadius(), GloamFair::HeroRadius);
			if (FMath::Abs(Off.X) >= Reach || FMath::Abs(Off.Y) >= Reach) { continue; }
			const FVector Out = RimFor(One, Body->GetActorLocation());
			Body->SetActorLocation(FVector(Out.X, Out.Y, Body->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
			AGloamFoe* Foe = ::Cast<AGloamFoe>(Body);
			if (Foe && Water) { Water->MakeWet(*Foe, 5.f, true); }
			if (!Foe) { if (AGloamWizard* Wizard = ::Cast<AGloamWizard>(Body)) { Wizard->Shake(0.4f); } }
			Fallen += Foe ? 1 : 0;
			Strike(*Body, One.At, SinkHero, FoeShare, EGloamElement::Brine, 0.f);
			if (Foe && Foe->IsUp()) { Foe->Root(SinkRoot); }
		}
		NoteStruck(EPlace::Crust, Fallen);
		// What lay on it is washed to the rim: nothing is lost in a hole.
		for (TActorIterator<AGloamPickup> It(GetWorld()); It; ++It)
		{
			const FVector Off = It->GetActorLocation() - One.At;
			if (FMath::Abs(Off.X) < CellHalf && FMath::Abs(Off.Y) < CellHalf) { It->Wash(RimFor(One, It->GetActorLocation())); }
		}
	}

	// Only bodies are kept out: shots fly over the hole, and nothing of it stands in the way of the camera.
	if (UBoxComponent* Block = MakeBlock(One.At + FVector(0.0, 0.0, 70.0), FVector(HoleHalf * 2.f, HoleHalf * 2.f, 140.f), 0.f, true))
	{
		Block->SetCollisionResponseToAllChannels(ECR_Ignore);
		Block->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	if (!bQuiet) { FGloamExtrasHand::Flowed(*Mode); }
}

// ---------------------------------------------------------------- Finds

void AGloamSaltStair::BuildFinds()
{
	using namespace GloamSaltStair;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Index = 0; Index < LandPlan.Buried.Num(); ++Index)
	{
		FDug& One = Dugs.AddDefaulted_GetRef();
		One.Plan = LandPlan.Buried[Index];
		One.At = Info.CellToWorld(One.Plan.Cell);
		One.Lies = Info.CellToWorld(One.Plan.Rim);
		if (One.Plan.Crust != INDEX_NONE)
		{
			Crust[One.Plan.Crust].Buried = Index;
			// Nearer than the middle of the cell beside it, or it would lie behind something there.
			One.Lies = One.At + (One.Lies - One.At).GetSafeNormal2D() * (CellHalf + 110.0);
			One.Seat = MakeSeat(nullptr, One.At - FVector(0.0, 0.0, 200.0), 28.f + 61.f * Index);
			MakeBody(One.Seat, TEXT("SM_Salt_Cask"));
			One.Seat->SetVisibility(false, true);
		}
		else if (One.Plan.Ship != INDEX_NONE)
		{
			One.Seat = MakeSeat(nullptr, One.At, 40.f * Index, FVector(1.1));
			MakeBody(One.Seat, TEXT("SM_Salt_Clutter"));
		}
		else
		{
			One.Seat = MakeSeat(nullptr, One.At, 73.f * Index);
			MakeBody(One.Seat, TEXT("SM_Salt_DigMound"));
			One.Block = MakeBlock(One.At + FVector(0.0, 0.0, 50.0), FVector(112.0, 100.0, 100.0), 73.f * Index, true);
		}
		One.Handle = MakeHandle(One.At, FText::GetEmpty(), One.Plan.Crust != INDEX_NONE ? 275.f : 210.f);
		if (AGloamUsable* Thing = One.Handle.Get())
		{
			Thing->OnUsed.BindUObject(this, &AGloamSaltStair::OnPull, Index);
			Thing->SetReady(One.Plan.Crust == INDEX_NONE);
		}
		ShowPulls(One);
	}
}

void AGloamSaltStair::ShowPulls(FDug& One)
{
	const int32 Whole = GloamSaltStair::Of(One.Plan.What).Pulls;
	const int32 Left = FMath::Max(1, Whole - One.Pulls);
	if (AGloamUsable* Thing = One.Handle.Get())
	{
		Thing->SetVerb(One.Plan.Crust != INDEX_NONE ? (Left > 1 ? FText::Format(LOCTEXT("Haul", "Haul it out ({0} more)"), Left) : LOCTEXT("HaulLast", "Haul it out"))
			: Left > 1 ? FText::Format(LOCTEXT("Dig", "Dig ({0} more)"), Left) : LOCTEXT("DigLast", "Dig it out"));
	}
	if (!One.Seat || One.bDone) { return; }
	const float Share = Whole > 0 ? static_cast<float>(One.Pulls) / Whole : 0.f;
	if (One.Plan.Crust != INDEX_NONE)
	{
		if (Crust[One.Plan.Crust].Stage == Sunk) { One.Seat->SetRelativeLocation(One.At + FVector(0.0, 0.0, -78.0 + 46.0 * Share)); }
	}
	else if (One.Plan.Ship == INDEX_NONE) { One.Seat->SetRelativeScale3D(FVector(1.0, 1.0, 1.0 - 0.6 * Share)); }
}

void AGloamSaltStair::OpenFind(int32 Index)
{
	FDug& One = Dugs[Index];
	if (One.bDone) { return; }
	if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(true); Thing->SetLight(GloamSaltStairLandLocal::Amber, 14.f, 420.f); }
	if (One.Seat) { One.Seat->SetVisibility(true, true); }
	ShowPulls(One);
}

void AGloamSaltStair::OnPull(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!Wizard || !Dugs.IsValidIndex(Index) || Dugs[Index].bDone || Dugs[Index].Rest > 0.f) { return; }
	FDug& One = Dugs[Index];
	One.Rest = GloamSaltStair::PullEvery;
	++One.Pulls;
	Wizard->Perform(EGloamAct::Kneel, GloamSaltStair::PullEvery);
	Thing->Shudder(0.25f);
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(One.Plan.Crust != INDEX_NONE ? EGloamCue::Plunge : EGloamCue::CrustCrack, One.At, 0.85f + 0.1f * One.Pulls);
		Fx->Motes(One.Plan.Crust != INDEX_NONE ? EGloamMote::Splash : EGloamMote::Chip, One.At + FVector(0.0, 0.0, 30.0), FVector::UpVector, 14, 260.f, 0.6f, 1.f, GloamSaltStairLandLocal::SaltWhite);
	}
	if (One.Pulls >= GloamSaltStair::Of(One.Plan.What).Pulls) { Haul(Index); }
	else { ShowPulls(One); }
}

void AGloamSaltStair::PutAway(FDug& One)
{
	One.bDone = true;
	if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(false); Thing->SetLight(FLinearColor::White, 0.f); }
	if (One.Seat) { One.Seat->SetVisibility(false, true); }
	if (One.Block)
	{
		SetBlock(One.Block, false);
		One.Block = nullptr;
		FGloamFlowGrid& Grid = FGloamExtrasHand::Flow(*Mode);
		Grid.RemoveDisc(One.At);
		Grid.FreeCell(One.Plan.Cell);
	}
}

void AGloamSaltStair::Haul(int32 Index)
{
	using namespace GloamSaltStair;
	using namespace GloamSaltStairLandLocal;
	FDug& One = Dugs[Index];
	const FVector Lies = One.Lies;
	const FVector At = One.At;
	const EFind What = One.Plan.What;
	PutAway(One);
	FGloamExtrasHand::Flowed(*Mode);
	UGloamFx* Fx = GetFx();
	if (Fx)
	{
		Fx->Cue(EGloamCue::ChestOpen, Lies);
		Fx->Motes(EGloamMote::Glint, Lies + FVector(0.0, 0.0, 60.0), FVector::UpVector, 30, 320.f, 0.5f, 1.2f, Amber);
	}
	Tell(FindName(What), What == EFind::Powder || What == EFind::Holdfast ? Alarm : Amber);
	FGloamDeed Deed;
	Deed.What = EGloamDeed::PlaceUsed;
	Deed.Id = FName(TEXT("SaltFind"));
	Deed.At = At;
	GloamDeeds::Tell(this, Deed);

	const int32 Heap = HeapOf(Mode->GetFloorInfo().Floor);
	UGloamPartsBelow* Bits = UGloamPartsBelow::Get(this);
	// Whoever digs in another order finds the same.
	const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Crust, 100 + Index);
	switch (What)
	{
	case EFind::SeaChest:
		FGloamExtrasHand::DropLoot(*Mode, Lies, 2, 0.2f, EGloamRarity::Plain);
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, Heap, Lies);
		break;
	case EFind::Purse:
		for (int32 Some = 0; Some < 4; ++Some) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, Heap, Lies); }
		break;
	case EFind::SaltBlock:
		if (Bits) { Bits->Drop(EGloamPart::StairSalt, 3, Lies); }
		break;
	case EFind::Medicine:
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, Lies);
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, Lies);
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Mote, 1, Lies);
		break;
	case EFind::Officer:
		FGloamExtrasHand::DropLoot(*Mode, Lies, 1, 0.5f, EGloamRarity::Gilded);
		break;
	case EFind::Holdfast:
		// First what it held, then who held it.
		FGloamExtrasHand::DropLoot(*Mode, Lies, 1, 0.4f, EGloamRarity::Gilded);
		if (Fx) { Fx->WarnCircle(Lies, 300.f, GripWarn); Fx->Cue(EGloamCue::HazardWarn, Lies, 0.7f); }
		AddLater(Grip, Index, GripWarn, Lies);
		break;
	case EFind::Logbook:
		bKnown = true;
		Tell(LogLine(LandPlan.Seed + Index), SaltWhite);
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Mote, 2, Lies);
		break;
	case EFind::Calm:
		HoldBreath(CalmSeconds * 1.5f);
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Mote, 2, Lies);
		break;
	case EFind::Powder:
		if (Fx) { Fx->WarnCircle(At, PowderReach, PowderWarn * HazardWarn()); Fx->Cue(EGloamCue::HazardWarn, At, 1.4f); }
		AddLater(Powder, Index, PowderWarn * HazardWarn(), At, Lies);
		break;
	default:
		if (Bits) { Bits->Drop(EGloamPart::StairSalt, 1, Lies); }
		FGloamExtrasHand::DropLoot(*Mode, Lies, 1, 0.1f, EGloamRarity::Etched);
		break;
	}
}

void AGloamSaltStair::TickFinds(float DeltaTime, const FVector& Hero)
{
	for (FDug& One : Dugs) { One.Rest = FMath::Max(0.f, One.Rest - DeltaTime); }
	if ((NextGlint -= DeltaTime) > 0.f) { return; }
	// Under water one sees further down.
	NextGlint = bMirror ? 0.9f : 1.6f;
	// The film of water is thin and lies everywhere: every foe that is up stays wet, and what is wet carries sparks further.
	if (UGloamWetGround* Water = bMirror ? UGloamWetGround::Get(this) : nullptr)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsBuried() && !GloamSaltStairLandLocal::Flies(Foe->GetKind())) { Water->MakeWet(*Foe, 1.6f, false); }
		}
	}
	UGloamFx* Fx = GetFx();
	if (!Fx) { return; }
	for (const FDug& One : Dugs)
	{
		if (!One.bDone && FVector::DistSquared2D(One.At, Hero) < FMath::Square(bMirror ? 1900.0 : 1300.0))
		{
			Fx->Motes(EGloamMote::Glint, One.At + FVector(0.0, 0.0, One.Block ? 80.0 : 12.0), FVector::UpVector, 5, 90.f, 0.5f, 1.1f, GloamSaltStairLandLocal::Amber);
		}
	}
}

void AGloamSaltStair::AddMarks(TArray<FVector>& Out) const
{
	if (!bKnown) { return; }
	for (const FDug& One : Dugs) { if (!One.bDone) { Out.Add(One.At); } }
}

// ---------------------------------------------------------------- A floor that is kept

uint32 AGloamSaltStair::Mark() const
{
	uint32 Done = 0;
	uint32 Gone = 0;
	uint32 Used = static_cast<uint32>(Turns);
	for (const FDug& One : Dugs) { Done += One.bDone ? 1 : 0; }
	for (const FCrust& One : Crust) { Gone += One.Stage == Sunk ? 1 : 0; }
	for (const FHullState& One : Hulls) { Used += One.Used; }
	for (const FWorkPlace& One : Works) { Used += One.Used; }
	return Done | (Gone / 4) << 8 | Used << 16;             // not for every single hole
}

void AGloamSaltStair::Write(GloamFloorCodec::FWriter& Out) const
{
	auto Row = [&Out](const char* Kind, const FIntPoint& Cell)
	{
		Out.Row();
		Out.Word("K", Kind);
		Out.Int("X", Cell.X);
		Out.Int("Y", Cell.Y);
	};
	Out.Row();
	Out.Word("K", "Air");
	Out.Int("Turns", Turns);
	Out.Real("Calm", Calm);
	Out.Flag("Known", bKnown);
	for (const FCrust& One : Crust)
	{
		if (One.Steps == 0 && One.Stage == Firm) { continue; }
		Row("Crust", One.Cell);
		Out.Int("Steps", One.Steps);
		Out.Flag("Sunk", One.Stage == Sunk);
	}
	for (int32 Index = 0; Index < Dugs.Num(); ++Index)
	{
		const FDug& One = Dugs[Index];
		// Powder that has not gone off yet still owes what lies under it: such a cask waits for its last pull again.
		const bool bOwes = One.bDone && Laters.ContainsByPredicate([Index](const FLater& Later) { return Later.Kind == Powder && Later.Which == Index; });
		const int32 Pulls = bOwes ? FMath::Max(0, One.Pulls - 1) : One.Pulls;
		if (Pulls == 0 && (!One.bDone || bOwes)) { continue; }
		Row("Find", One.Plan.Cell);
		Out.Word("What", GloamSaltStair::Of(One.Plan.What).Id);
		Out.Int("Pulls", Pulls);
		Out.Flag("Done", One.bDone && !bOwes);
	}
	for (const FHullState& One : Hulls) { if (One.Used > 0) { Row("Ship", One.Plan.Middle); Out.Int("Used", One.Used); } }
	for (const FWorkPlace& One : Works) { if (One.Used > 0) { Row("Work", One.Cell); Out.Int("Used", One.Used); } }
}

void AGloamSaltStair::Read(const GloamFloorCodec::FReader& In)
{
	using namespace GloamSaltStairLandLocal;
	const uint32 Rows = In.NumRows("PartSaltStair");
	for (uint32 At = 0; At < Rows; ++At)
	{
		const GloamFloorCodec::FRow Row = In.Row("PartSaltStair", At);
		const char* Kind = Row.Word("K");
		const FIntPoint Cell(Row.Int32("X"), Row.Int32("Y"));
		if (IsWord(Kind, "Air"))
		{
			Turns = FMath::Clamp(Row.Int32("Turns"), 0, 1000);
			Calm = FMath::Clamp(Row.Real("Calm"), 0.f, 60.f);
			bKnown = Row.Flag("Known");
		}
		else if (IsWord(Kind, "Crust"))
		{
			const int32 Index = CrustOf(Cell);
			if (Index == INDEX_NONE) { continue; }
			// What was about to sink waits for one more step.
			Crust[Index].Steps = FMath::Clamp(Row.Int32("Steps"), 0, CrustHolds - 1);
			if (Row.Flag("Sunk")) { Sink(Index, true); }
			else { Show(Index); }
		}
		else if (IsWord(Kind, "Find"))
		{
			FDug* One = Dugs.FindByPredicate([&Cell](const FDug& Other) { return Other.Plan.Cell == Cell; });
			if (!One || GloamSaltStair::FindOf(Row.Word("What")) != One->Plan.What) { continue; }
			One->Pulls = FMath::Clamp(Row.Int32("Pulls"), 0, GloamSaltStair::Of(One->Plan.What).Pulls - 1);
			if (Row.Flag("Done")) { PutAway(*One); }
			else { ShowPulls(*One); }
		}
		else if (IsWord(Kind, "Ship"))
		{
			if (FHullState* One = Hulls.FindByPredicate([&Cell](const FHullState& Other) { return Other.Plan.Middle == Cell; }))
			{
				One->Used = FMath::Clamp(Row.Int32("Used"), 0, 1000);
				if (AGloamUsable* Thing = One->Handle.Get(); Thing && One->Used >= GloamSaltStair::Of(One->Plan.Hull).Uses) { Thing->SetReady(false); }
			}
		}
		else if (IsWord(Kind, "Work"))
		{
			if (FWorkPlace* One = Works.FindByPredicate([&Cell](const FWorkPlace& Other) { return Other.Cell == Cell; }))
			{
				One->Used = FMath::Clamp(Row.Int32("Used"), 0, 1000);
				if (AGloamUsable* Thing = One->Handle.Get(); Thing && One->Kind == Rig && One->Used >= GloamSaltStair::RigCranks) { Thing->SetReady(false); }
			}
		}
	}
}

// ---------------------------------------------------------------- For the console

bool AGloamSaltStair::FindSpot(const FString& What, FVector& Out) const
{
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const FVector From = Wizard ? Wizard->GetActorLocation() : FVector::ZeroVector;
	double Least = TNumericLimits<double>::Max();
	auto Try = [&](const FVector& At)
	{
		const double Far = FVector::DistSquared2D(At, From);
		if (Far < Least) { Least = Far; Out = At; }
	};
	if (What == TEXT("crust")) { for (const FCrust& One : Crust) { if (One.Stage == Firm) { Try(One.At); } } }
	else if (What == TEXT("find")) { for (const FDug& One : Dugs) { if (!One.bDone) { Try(One.At); } } }
	else if (What == TEXT("mound")) { for (const FDug& One : Dugs) { if (!One.bDone && One.Block) { Try(One.At); } } }
	else if (What == TEXT("boom")) { for (const FBoom& One : Booms) { Try(One.At); } }
	else if (What == TEXT("vane")) { for (const FIntPoint& C : LandPlan.Vanes) { Try(Mode->GetFloorInfo().CellToWorld(C)); } }
	else if (What == TEXT("mill") || What == TEXT("pans") || What == TEXT("rig"))
	{
		const uint8 Kind = What == TEXT("mill") ? Mill : What == TEXT("pans") ? Pans : Rig;
		for (const FWorkPlace& One : Works) { if (One.Kind == Kind) { Try(One.At); } }
	}
	else { for (const FHullState& One : Hulls) { if (What == TEXT("ship") || What == GloamSaltStair::Of(One.Plan.Hull).Id) { Try(One.At); } } }
	return Least < TNumericLimits<double>::Max();
}

void AGloamSaltStair::Crack(const FVector& Near)
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Crust.Num(); ++Index)
	{
		if (Crust[Index].Stage == Firm && (Best == INDEX_NONE || FVector::DistSquared2D(Crust[Index].At, Near) < FVector::DistSquared2D(Crust[Best].At, Near))) { Best = Index; }
	}
	if (Best != INDEX_NONE) { Step(Best, FMath::Max(1, CrustHolds - Crust[Best].Steps)); }
}

void AGloamSaltStair::Dig(const FVector& Near)
{
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Dugs.Num(); ++Index)
	{
		if (!Dugs[Index].bDone && (Best == INDEX_NONE || FVector::DistSquared2D(Dugs[Index].At, Near) < FVector::DistSquared2D(Dugs[Best].At, Near))) { Best = Index; }
	}
	if (Best == INDEX_NONE) { return; }
	if (Dugs[Best].Plan.Crust != INDEX_NONE) { Sink(Dugs[Best].Plan.Crust, false); }
	Haul(Best);
}

bool AGloamSaltStair::UseNear(AGloamWizard* Wizard)
{
	if (!Wizard) { return false; }
	AGloamUsable* Best = nullptr;
	double Least = FMath::Square(900.0);
	auto Try = [&](const TWeakObjectPtr<AGloamUsable>& Handle)
	{
		AGloamUsable* Thing = Handle.Get();
		if (!Thing || !Thing->CanUse()) { return; }
		const double Far = FVector::DistSquared2D(Thing->GetActorLocation(), Wizard->GetActorLocation());
		if (Far < Least) { Least = Far; Best = Thing; }
	};
	for (const FHullState& One : Hulls) { Try(One.Handle); }
	for (const FWorkPlace& One : Works) { Try(One.Handle); }
	if (Best) { Best->Use(Wizard); }
	return Best != nullptr;
}

FString AGloamSaltStair::Report() const
{
	int32 Gone = 0;
	int32 Cracked = 0;
	int32 Done = 0;
	for (const FCrust& One : Crust) { Gone += One.Stage == Sunk ? 1 : 0; Cracked += One.Stage != Sunk && One.Steps > 0 ? 1 : 0; }
	for (const FDug& One : Dugs) { Done += One.bDone ? 1 : 0; }
	FString Out = FString::Printf(TEXT("crust %d (%d cracked, %d sunk, holds %d), finds %d (%d out)"), Crust.Num(), Cracked, Gone, CrustHolds, Dugs.Num(), Done);
	for (const FDug& One : Dugs) { Out += FString(TEXT(" ")) + ANSI_TO_TCHAR(GloamSaltStair::Of(One.Plan.What).Id); }
	Out += FString::Printf(TEXT("; %d booms, %d vanes, wind %.0f to %.0f degrees, calm %.0f s; ships"), Booms.Num(), VaneHeads.Num(), Now.Size(), WindWay().Rotation().Yaw, Calm);
	for (const FHullState& One : Hulls) { Out += FString::Printf(TEXT(" %s(%d)"), GloamSaltStair::Of(One.Plan.Hull).Id, One.Used); }
	static const TCHAR* const Names[] = { TEXT("mill"), TEXT("pans"), TEXT("rig") };
	Out += TEXT("; rooms");
	for (const FWorkPlace& One : Works) { Out += FString::Printf(TEXT(" %s(%d)"), Names[FMath::Min<int32>(One.Kind, 2)], One.Used); }
	return Out;
}

#undef LOCTEXT_NAMESPACE
