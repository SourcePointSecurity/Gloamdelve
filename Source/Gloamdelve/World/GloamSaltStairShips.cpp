// The hulls and the rooms of the Salt Stair: what stands there and what a press does to it.
#include "GloamSaltStairLand.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFlowGrid.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamGround.h"
#include "GloamPartsBelow.h"
#include "GloamRules.h"
#include "GloamSetPieces.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeTools.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamDice.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamSaltStairShips"

namespace GloamSaltStairShipsLocal
{
	const FLinearColor Lamp(1.f, 0.72f, 0.38f);
	const FLinearColor Pale(0.86f, 0.94f, 1.f);
	constexpr float WallThick = 40.f;
	constexpr float WallAt = 200.f;                     // from the keel
	constexpr float RibsStay = 130.f;                   // cm of the ribs one still sees round a hero who stands in them

	FVector AtFront(const FVector& At, float Yaw, double Far) { return At + FRotator(0.f, Yaw, 0.f).RotateVector(FVector(Far, 0.0, 0.0)); }

	void TellUsed(const UObject* WorldContext, const FName& What, const FVector& At, int32 Struck)
	{
		FGloamDeed Deed;
		Deed.What = EGloamDeed::PlaceUsed;
		Deed.Id = What;
		Deed.At = At;
		Deed.Count = Struck;
		GloamDeeds::Tell(WorldContext, Deed);
	}
}

void AGloamSaltStair::ReachFor(USceneComponent* Seat, const FVector& At, const FVector& Hero, float High, float Radius, float DeltaTime, float& Down) const
{
	if (!Seat) { return; }
	const float Wanted = SinkFor(At, Hero, High, Radius);
	if (FMath::IsNearlyEqual(Wanted, Down, 0.5f)) { return; }
	Down = FMath::FInterpTo(Down, Wanted, DeltaTime, 7.f);
	Seat->SetRelativeLocation(At - FVector(0.0, 0.0, Down));
}

// ---------------------------------------------------------------- Ships

void AGloamSaltStair::BuildShips()
{
	using namespace GloamSaltStair;
	using namespace GloamSaltStairShipsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	for (int32 Index = 0; Index < LandPlan.Ships.Num(); ++Index)
	{
		FHullState& One = Hulls.AddDefaulted_GetRef();
		One.Plan = LandPlan.Ships[Index];
		One.At = Info.CellToWorld(One.Plan.Middle);
		const FHull& Hull = Of(One.Plan.Hull);
		const float KeelYaw = One.Plan.YawOf(0.f);

		if (One.Plan.Hull == EHull::Ribs)
		{
			for (const double Side : { -133.0, 133.0 }) { MakeBlock(One.Plan.ToWorld(One.At, FVector(0.0, Side, 100.0)), FVector(720.0, 60.0, 200.0), KeelYaw, true); }
		}
		else
		{
			for (int32 Along = -1; Along <= 1; ++Along)
			{
				const FIntPoint C = One.Plan.KeelCell(Along);
				for (const bool bTall : { true, false })
				{
					// Where the room ends there is a wall already.
					const FIntPoint Beside = bTall ? C + One.Plan.TallWay() : C - One.Plan.TallWay();
					if ((((bTall ? Hull.Tall : Hull.Low) >> (Along + 1)) & 1) == 0 || !Info.IsOpen(Beside)) { continue; }
					const FVector At = One.Plan.ToWorld(One.At, FVector(Along * 400.0, bTall ? WallAt : -WallAt, 0.0));
					const float High = bTall ? 320.f : 60.f;
					USceneComponent* Seat = MakeSeat(nullptr, At, One.Plan.YawOf(-90.f));
					MakeBody(Seat, bTall ? FName(TEXT("SM_Salt_WallAlt")) : FName(TEXT("SM_Salt_WallLow")));
					MakeBlock(At + FVector(0.0, 0.0, High * 0.5), FVector(400.0, WallThick, High), KeelYaw, true);
					if (!bTall) { continue; }
					FTallPart& Tall = One.Tall.AddDefaulted_GetRef();
					Tall.Seat = Seat;
					Tall.At = At;
					Tall.High = High;
					Tall.Radius = 190.f;
				}
			}
		}
		for (const FHullPart& Part : HullParts())
		{
			if (Part.Hull != One.Plan.Hull) { continue; }
			const FVector At = One.Plan.ToWorld(One.At, FVector(Part.X, Part.Y, Part.Z));
			USceneComponent* Seat = MakeSeat(nullptr, At, One.Plan.YawOf(Part.Yaw), FVector(Part.Scale));
			MakeBody(Seat, Part.Mesh);
			if (Part.BlockX > 0.f) { MakeBlock(At + FVector(0.0, 0.0, Part.BlockZ * 0.5), FVector(Part.BlockX, Part.BlockY, Part.BlockZ), One.Plan.YawOf(Part.Yaw), true); }
			if (Part.High > 0.f)
			{
				FTallPart& Tall = One.Tall.AddDefaulted_GetRef();
				Tall.Seat = Seat;
				Tall.At = At;
				Tall.High = Part.High;
				Tall.Radius = Part.Hull == EHull::Ribs ? 170.f : FMath::Max(Part.BlockX, Part.BlockY) * 0.5f;
			}
		}
		if (One.Plan.Hull == EHull::Netter)
		{
			for (int32 Side = 0; Side < 2; ++Side)
			{
				One.Nets[Side] = MakeSeat(nullptr, One.Plan.ToWorld(One.At, FVector(Side == 0 ? -NetOut : NetOut, 0.0, 0.0)), KeelYaw, FVector(NetReach / 100.f, NetReach / 100.f, 0.5f));
				MakeBody(One.Nets[Side], TEXT("SM_Moor_Nets"));
				One.Nets[Side]->SetVisibility(false, true);
			}
		}
		MakeLight(nullptr, One.Plan.ToWorld(One.At, FVector(0.0, 60.0, 190.0)), Lamp, 16.f, 900.f);
		if (Hull.Uses > 0)
		{
			One.Handle = MakeHandle(One.Plan.ToWorld(One.At, FVector(0.0, 110.0, 0.0)), HullVerb(One.Plan.Hull), 220.f);
			if (AGloamUsable* Thing = One.Handle.Get()) { Thing->OnUsed.BindUObject(this, &AGloamSaltStair::OnShip, Index); }
		}
	}
}

void AGloamSaltStair::OnShip(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamSaltStair;
	using namespace GloamSaltStairShipsLocal;
	if (!Wizard || !Hulls.IsValidIndex(Index)) { return; }
	FHullState& One = Hulls[Index];
	const FHull& Hull = Of(One.Plan.Hull);
	if (One.Rest > 0.f || One.Used >= Hull.Uses) { return; }
	++One.Used;
	One.Rest = FMath::Max(0.5f, Hull.Rest);
	Thing->SetReady(false);                             // TickShips gives it back
	Thing->Shudder(0.3f);
	Tell(HullLine(One.Plan.Hull), Pale);
	TellUsed(this, FName(Hull.Id), One.At, 0);
	UGloamFx* Fx = GetFx();
	switch (One.Plan.Hull)
	{
	case EHull::Ferry:
		Wizard->Perform(EGloamAct::Use, 0.5f);
		if (Fx) { Fx->Cue(EGloamCue::Bell, One.At, 0.8f); }
		HoldBreath(CalmSeconds);
		break;

	case EHull::Netter:
		Wizard->Perform(EGloamAct::Crank, 0.5f);
		if (Fx) { Fx->Cue(EGloamCue::Lever, One.At); }
		for (const double Side : { -1.0, 1.0 })
		{
			const FVector At = One.Plan.ToWorld(One.At, FVector(Side * NetOut, 0.0, 0.0));
			const float Seconds = NetWarn * HazardWarn();
			if (Fx) { Fx->WarnCircle(At, NetReach, Seconds); }
			AddLater(Net, Index, Seconds, At);
		}
		break;

	case EHull::Tender:
	{
		Wizard->Perform(EGloamAct::Use, 0.6f);
		if (Fx) { Fx->Cue(EGloamCue::PageRustle, One.At); }
		bKnown = true;
		TArray<FIntPoint> Shown;
		for (const FDug& Dug : Dugs) { if (!Dug.bDone) { Shown.Add(Dug.Plan.Cell); } }
		FGloamExtrasHand::ShowCells(*Mode, Shown);
		break;
	}

	case EHull::Gunboat:
	{
		Wizard->Perform(EGloamAct::Kneel, 0.5f);
		// Over the bow as far as nothing stands in the way.
		const FVector From = One.Plan.ToWorld(One.At, FVector(620.0, 0.0, 0.0));
		const FVector Way = (From - One.At).GetSafeNormal2D();
		double Far = 0.0;
		while (Far < ShotLong && Mode->GetFloorInfo().IsOpen(Mode->GetFloorInfo().WorldToCell(From + Way * (Far + 50.0)))) { Far += 50.0; }
		const FVector To = From + Way * FMath::Max(Far, 100.0);
		const float Seconds = ShotWarn * HazardWarn();
		if (Fx)
		{
			Fx->WarnLine(From, To, ShotHalf * 2.f, Seconds);
			Fx->Cue(EGloamCue::HazardWarn, From, 0.8f);
			Fx->Motes(EGloamMote::Spark, One.Plan.ToWorld(One.At, FVector(20.0, 128.0, 110.0)), FVector::UpVector, 16, 200.f, 0.5f, 0.8f);
		}
		AddLater(Shot, Index, Seconds, From, To);
		break;
	}

	default:
		break;
	}
}

// Nets are for what does not know them. The hero lifts the edge and walks on.
void AGloamSaltStair::NetFalls(int32 Ship, const FVector& At)
{
	using namespace GloamSaltStair;
	if (!Hulls.IsValidIndex(Ship)) { return; }
	FHullState& One = Hulls[Ship];
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (!One.Nets[Side] || FVector::Dist2D(One.Nets[Side]->GetComponentLocation(), At) > 100.0) { continue; }
		One.Nets[Side]->SetVisibility(true, true);
		One.NetLeft[Side] = NetHolds;
	}
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::SnareSnap, At, 0.7f);
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 24, 260.f, 1.f, 1.3f, GloamSaltStairShipsLocal::Pale);
	}
	TArray<AGloamCreature*, TInlineAllocator<48>> Near;
	Everyone(At, NetReach - GloamFair::CircleEdge, Near);
	int32 Held = 0;
	for (AGloamCreature* Body : Near)
	{
		AGloamFoe* Foe = IsValid(Body) ? ::Cast<AGloamFoe>(Body) : nullptr;
		if (!Foe || !Foe->IsUp()) { continue; }
		++Held;
		Strike(*Foe, At, 0.f, 0.6f * BookShare(EPlace::Hulk), EGloamElement::Force, 0.f);
		if (Foe->IsUp()) { Foe->Root(NetHolds); }
	}
	NoteStruck(EPlace::Hulk, Held);
}

void AGloamSaltStair::ShotLands(const FVector& From, const FVector& To)
{
	using namespace GloamSaltStair;
	if (UGloamFx* Fx = GetFx())
	{
		const FVector Up(0.0, 0.0, 70.0);
		Fx->Beam(From + Up, To + Up, 60.f, 0.25f, EGloamElement::Ember);
		Fx->Burst(To + Up, 200.f, EGloamElement::Ember, 1.f);
		Fx->Motes(EGloamMote::Smoke, From + Up, (To - From).GetSafeNormal2D(), 24, 420.f, 0.4f, 1.6f);
		Fx->Cue(EGloamCue::BarrelRoll, From, 0.6f);
		Fx->Cue(EGloamCue::HazardHit, To, 0.7f);
	}
	if (AGloamWizard* Wizard = GetHero()) { Wizard->Shake(0.5f); }
	const float Half = ShotHalf - GloamFair::LineEdge;
	AGloamCreature::HitLine(GetWorld(), From, To, Half, HitFor(true, From, ShotHero, EGloamElement::Ember, 800.f), EGloamTeam::Hero, nullptr);
	const TArray<AGloamCreature*> Struck = AGloamCreature::HitLine(GetWorld(), From, To, Half, HitFor(false, From, ShotFoe * BookShare(EPlace::Hulk), EGloamElement::Ember, 800.f), EGloamTeam::Foe, nullptr);
	NoteStruck(EPlace::Hulk, Struck.Num());
}

void AGloamSaltStair::TickShips(float DeltaTime, const FVector& Hero)
{
	using namespace GloamSaltStairShipsLocal;
	for (FHullState& One : Hulls)
	{
		if (One.Rest > 0.f && (One.Rest -= DeltaTime) <= 0.f && One.Used < GloamSaltStair::Of(One.Plan.Hull).Uses)
		{
			if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(true); }
		}
		for (int32 Side = 0; Side < 2; ++Side)
		{
			if (One.NetLeft[Side] > 0.f && (One.NetLeft[Side] -= DeltaTime) <= 0.f && One.Nets[Side]) { One.Nets[Side]->SetVisibility(false, true); }
		}
		const double Far = FVector::DistSquared2D(One.At, Hero);
		if (Far > FMath::Square(2000.0)) { continue; }
		if (!One.bSeen && Far < FMath::Square(750.0))
		{
			One.bSeen = true;
			NoteSeen(EPlace::Hulk);
			Tell(GloamSaltStair::HullName(One.Plan.Hull), Pale);
		}
		const FVector Off = Hero - One.At;
		const bool bAlongX = One.Plan.Along.X != 0;
		const bool bInRibs = One.Plan.Hull == GloamSaltStair::EHull::Ribs && FMath::Abs(bAlongX ? Off.X : Off.Y) < 380.0 && FMath::Abs(bAlongX ? Off.Y : Off.X) < 130.0;
		for (FTallPart& Tall : One.Tall)
		{
			if (!bInRibs) { ReachFor(Tall.Seat, Tall.At, Hero, Tall.High, Tall.Radius, DeltaTime, Tall.Down); continue; }
			// Whoever stands between the ribs has one side of them before the camera.
			Tall.Down = FMath::FInterpTo(Tall.Down, Tall.High - RibsStay, DeltaTime, 7.f);
			Tall.Seat->SetRelativeLocation(Tall.At - FVector(0.0, 0.0, Tall.Down));
		}
	}
}

// ---------------------------------------------------------------- Rooms

void AGloamSaltStair::BuildWorks()
{
	using namespace GloamSaltStairShipsLocal;
	const FGloamSetPlan* Plan = FGloamExtrasHand::SetPlan(*Mode);
	if (!Plan) { return; }
	static const FName Names[] = { TEXT("SM_SaltMill"), TEXT("SM_SaltPans"), TEXT("SM_DigRig") };
	for (const FGloamSetThing& Thing : Plan->Things)
	{
		for (int32 Kind = 0; Kind < 3; ++Kind)
		{
			if (Thing.Mesh != Names[Kind]) { continue; }
			FWorkPlace& One = Works.AddDefaulted_GetRef();
			One.Kind = static_cast<uint8>(Kind);
			One.At = Thing.At;
			One.Yaw = Thing.Yaw;
			One.Cell = Mode->GetFloorInfo().WorldToCell(Thing.At);
			if (Kind == Mill)
			{
				// The axis of the sails, as Docs/ART_V4B.md gives it.
				One.Sails = MakeSeat(nullptr, AtFront(Thing.At, Thing.Yaw, 62.0) + FVector(0.0, 0.0, 352.0), Thing.Yaw);
				MakeBody(One.Sails, TEXT("SM_SaltMillSails"));
			}
			const double Front = Kind == Pans ? 235.0 : 165.0;
			One.Handle = MakeHandle(AtFront(Thing.At, Thing.Yaw, Front), Kind == Mill ? LOCTEXT("MillVerb", "Let the brake go") : Kind == Pans ? LOCTEXT("PansVerb", "Open the sluice")
				: LOCTEXT("RigVerb", "Turn the winch"), 210.f);
			if (AGloamUsable* Grab = One.Handle.Get()) { Grab->OnUsed.BindUObject(this, &AGloamSaltStair::OnWork, Works.Num() - 1); }
			break;
		}
	}
}

void AGloamSaltStair::OnWork(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	using namespace GloamSaltStair;
	using namespace GloamSaltStairShipsLocal;
	if (!Wizard || !Works.IsValidIndex(Index) || Works[Index].Rest > 0.f) { return; }
	FWorkPlace& One = Works[Index];
	++One.Used;
	Thing->SetReady(false);                             // TickWorks gives it back
	Thing->Shudder(0.3f);
	UGloamFx* Fx = GetFx();
	switch (One.Kind)
	{
	case Mill:
		One.Rest = BrakeRest;
		Wizard->Perform(EGloamAct::Crank, 0.6f);
		Turns = (Turns + 1) % 4;
		if (Fx) { Fx->Cue(EGloamCue::DoorGrind, One.At, 1.2f); }
		Tell(LOCTEXT("MillLine", "The wind goes round"), Pale);
		TellUsed(this, FName(TEXT("SM_SaltMill")), One.At, 0);
		GustNow();
		break;

	case Pans:
	{
		One.Rest = FloodRest;
		Wizard->Perform(EGloamAct::Crank, 0.6f);
		if (Fx)
		{
			Fx->Cue(EGloamCue::SluiceTurn, One.At);
			Fx->Ring(One.At + FVector(0.0, 0.0, 8.0), FloodReach, 0.6f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, One.At + FVector(0.0, 0.0, 60.0), FVector::UpVector, 40, 520.f, 1.f, 1.5f);
		}
		// Brine for the hero's own use: it holds foes, and what is wet carries sparks further.
		UGloamWetGround::PuddleLaidAt(this, One.At, FloodReach, 8.f, EGloamElement::Brine, true);
		UGloamWetGround* Water = UGloamWetGround::Get(this);
		TArray<AGloamCreature*, TInlineAllocator<48>> Near;
		Everyone(One.At, FloodReach, Near);
		int32 Held = 0;
		for (AGloamCreature* Body : Near)
		{
			AGloamFoe* Foe = IsValid(Body) ? ::Cast<AGloamFoe>(Body) : nullptr;
			if (!Foe || !Foe->IsUp()) { continue; }
			if (Water) { Water->MakeWet(*Foe, 8.f, true); }
			Foe->Root(FloodHolds);
			++Held;
		}
		if (One.Used == 1)
		{
			if (UGloamPartsBelow* Bits = UGloamPartsBelow::Get(this)) { Bits->Drop(EGloamPart::StairSalt, 1, AtFront(One.At, One.Yaw, 320.0)); }
		}
		Tell(LOCTEXT("PansLine", "Brine runs over the crust"), Pale);
		TellUsed(this, FName(TEXT("SM_SaltPans")), One.At, Held);
		break;
	}

	default:
	{
		One.Rest = CrankEvery;
		Wizard->Perform(EGloamAct::Crank, CrankEvery);
		if (Fx)
		{
			Fx->Cue(EGloamCue::DoorGrind, One.At, 0.8f + 0.08f * One.Used);
			Fx->Motes(EGloamMote::Chip, One.At, FVector::UpVector, 16, 240.f, 0.7f, 1.f, Pale);
		}
		if (One.Used < RigCranks) { break; }
		// Something this heavy is heard. The chest stands there before they come.
		FVector Lies = AtFront(One.At, One.Yaw, 330.0);
		FVector Free;
		if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(Lies, 70.f, Free)) { Lies = Free; }
		{
			const GloamDice::FTurn Turn = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Crust, 400 + Index);
			FGloamExtrasHand::PlaceChest(*Mode, Lies, 2, EGloamRarity::Gilded);
		}
		if (Fx) { Fx->Cue(EGloamCue::ChestOpen, Lies, 0.8f); Fx->Motes(EGloamMote::Splash, One.At, FVector::UpVector, 30, 380.f, 0.6f, 1.3f); }
		Tell(LOCTEXT("RigLine", "It hangs in the hoist, and somebody has heard it"), Lamp);
		TellUsed(this, FName(TEXT("SM_DigRig")), One.At, 0);
		if (Fx) { Fx->WarnCircle(One.At, 400.f, GripWarn); }
		AddLater(Grip, 100 + Index, GripWarn, One.At);
		break;
	}
	}
}

void AGloamSaltStair::TickWorks(float DeltaTime, const FVector& Hero)
{
	for (FWorkPlace& One : Works)
	{
		if (One.Rest > 0.f && (One.Rest -= DeltaTime) <= 0.f && (One.Kind != Rig || One.Used < GloamSaltStair::RigCranks))
		{
			if (AGloamUsable* Thing = One.Handle.Get()) { Thing->SetReady(true); }
		}
		if (!One.Sails || FVector::DistSquared2D(One.At, Hero) > FMath::Square(3200.0)) { continue; }
		One.Turn = FMath::Fmod(One.Turn + static_cast<float>(Now.Size()) * 0.35f * DeltaTime, 360.f);
		One.Sails->SetRelativeRotation(FRotator(0.f, One.Yaw, One.Turn));
		// They go down with their mill, or they would hang in the air.
		ReachFor(One.Sails, GloamSaltStairShipsLocal::AtFront(One.At, One.Yaw, 62.0) + FVector(0.0, 0.0, 352.0), Hero, 440.f, 170.f, DeltaTime, One.Down);
	}
}

#undef LOCTEXT_NAMESPACE
