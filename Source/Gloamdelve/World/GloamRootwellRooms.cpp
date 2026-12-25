// What can be used in the three rooms of the Rootwell. Where they stand is planned in GloamRootRooms.
// The root stair shows its whole level, the well gives what the roots have not drunk yet, the sap press turns the doors now.
#include "GloamRootwell.h"

#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPartsBelow.h"
#include "GloamPickup.h"
#include "GloamRootRooms.h"
#include "GloamRules.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Rules/GloamConditions.h"
#include "Rules/GloamDice.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamRootwellRooms"

namespace GloamRootwellRoomsLocal
{
	constexpr float StairReach = 350.f;                 // from the middle of the thing; it is wide
	constexpr float WellReach = 350.f;
	constexpr float PressReach = 270.f;
	constexpr double GuestsFar = 350.0;                 // from the middle of the well
	constexpr float GuestReach = 90.f;
	constexpr float GuestWarn = 1.1f;
	constexpr float GuestBudget = 0.12f;                // of the floor's foes
	constexpr int32 MostGuests = 4;
	const FLinearColor Warm(1.f, 0.72f, 0.36f);
	const FLinearColor Damp(0.45f, 0.85f, 0.6f);

	float ReachOf(EGloamRoomSet Set) { return Set == EGloamRoomSet::RootStair ? StairReach : Set == EGloamRoomSet::WellMouth ? WellReach : PressReach; }

	int32 DrawsOf(const FGloamFloorInfo& Info)
	{
		const GloamConditions::FRow* Row = GloamConditions::Find(Info.Way.Condition);
		return Row && Row->Rule == GloamConditions::ERule::Drought ? 1 : GloamRootwell::Draws;
	}
}

void AGloamRootwell::PlaceRooms()
{
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
	for (const FGloamRoom& Room : Layout.Rooms)
	{
		if (!GloamRootRooms::Owns(Room.Set)) { continue; }
		const FVector At = Info.CellToWorld(Room.Centre);
		// The builder leaves a great thing out when it would cut the floor: then nothing stands there to be used.
		if (FGloamExtrasHand::Flow(*Mode).IsFree(At)) { continue; }
		AGloamUsable* Handle = MakeHandle(At, FText::GetEmpty(), GloamRootwellRoomsLocal::ReachOf(Room.Set));
		if (!Handle) { continue; }
		FRoomThing& Thing = Rooms.AddDefaulted_GetRef();
		Thing.Set = Room.Set;
		Thing.At = At;
		Thing.Handle = Handle;
		Handle->OnUsed.BindUObject(this, &AGloamRootwell::OnRoom, Rooms.Num() - 1);
		RefreshRoom(Rooms.Num() - 1);
	}
}

void AGloamRootwell::RefreshRoom(int32 Index)
{
	using namespace GloamRootwellRoomsLocal;
	if (!Rooms.IsValidIndex(Index) || !Rooms[Index].Handle.IsValid()) { return; }
	const FRoomThing& Thing = Rooms[Index];
	AGloamUsable& Handle = *Thing.Handle;
	bool bReady = true;
	FLinearColor Colour = Warm;
	switch (Thing.Set)
	{
	case EGloamRoomSet::RootStair:
		bReady = Thing.Uses == 0;
		Handle.SetVerb(LOCTEXT("Climb", "Climb the root and look round: this level on the map"));
		break;
	case EGloamRoomSet::WellMouth:
	{
		const int32 Still = DrawsOf(Mode->GetFloorInfo()) - Thing.Uses;
		bReady = Still > 0;
		Colour = Damp;
		Handle.SetVerb(FText::Format(LOCTEXT("Draw", "Let the bucket down ({0} left)"), FText::AsNumber(FMath::Max(Still, 0))));
		break;
	}
	default:
		// Without doors it is only a jar of sap, and that is empty after once.
		bReady = Doors.Num() > 0 ? !bCreaks : Thing.Uses == 0;
		Handle.SetVerb(Doors.Num() > 0 ? LOCTEXT("Press", "Press the sap: the root doors change now") : LOCTEXT("Jar", "Empty the jar of sap"));
		break;
	}
	Handle.SetReady(bReady);
	Handle.SetLight(Colour, bReady ? 9.f : 0.f, 460.f);
}

FVector AGloamRootwell::PlaceBefore(const FVector& Thing, const FVector& From, float Far) const
{
	const FVector Way = (From - Thing).GetSafeNormal2D();
	const FVector Wanted = Thing + (Way.IsZero() ? FVector(-0.707, -0.707, 0.0) : Way) * Far;
	FVector Spot;
	return FGloamExtrasHand::Flow(*Mode).FindFreeNear(Wanted, 40.f, Spot) ? FVector(Spot.X, Spot.Y, 0.0) : FVector(From.X, From.Y, 0.0);
}

void AGloamRootwell::OnRoom(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!Mode || !Rooms.IsValidIndex(Index) || !Wizard) { return; }
	const FVector From = Wizard->GetActorLocation();
	switch (Rooms[Index].Set)
	{
	case EGloamRoomSet::RootStair: UseStair(Rooms[Index]); break;
	case EGloamRoomSet::WellMouth: UseWell(Rooms[Index], From); break;
	default:                       UsePress(Rooms[Index], From); break;
	}
	RefreshRoom(Index);
}

bool AGloamRootwell::UseRoom(EGloamRoomSet Set, AGloamWizard* Wizard)
{
	const int32 Index = Rooms.IndexOfByPredicate([Set](const FRoomThing& Room) { return Room.Set == Set; });
	if (Index == INDEX_NONE || !Rooms[Index].Handle.IsValid() || !Rooms[Index].Handle->CanUse()) { return false; }
	OnRoom(Rooms[Index].Handle.Get(), Wizard, Index);
	return true;
}

bool AGloamRootwell::PlaceOfRoom(EGloamRoomSet Set, FVector& Out) const
{
	const FRoomThing* Room = Rooms.FindByPredicate([Set](const FRoomThing& One) { return Set == EGloamRoomSet::None || One.Set == Set; });
	if (Room) { Out = Room->At; }
	return Room != nullptr;
}

// ---------------------------------------------------------------- The root stair

void AGloamRootwell::UseStair(FRoomThing& Room)
{
	++Room.Uses;
	const FGloamLayout& Layout = FGloamExtrasHand::Layout(*Mode);
	const int32 Here = Layout.Levels.LevelOf(Mode->GetFloorInfo().WorldToCell(Room.At));
	TArray<FIntPoint> Seen;
	for (int32 Index = 0; Index < Layout.Cells.Num(); ++Index)
	{
		// What is hidden stays hidden: its cells are closed in the plan.
		const FIntPoint C(Index % Layout.Width, Index / Layout.Width);
		if (Layout.IsOpen(C) && Layout.Levels.LevelOf(C) == Here) { Seen.Add(C); }
	}
	FGloamExtrasHand::ShowCells(*Mode, Seen);
	Tell(LOCTEXT("Looked", "From up here one sees every way of this level. It is on the map"));
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::RootCreak, Room.At, 1.3f);
		Fx->Motes(EGloamMote::Leaf, Room.At + FVector(0.0, 0.0, 300.0), FVector::UpVector, 24, 200.f, 0.9f, 1.2f);
	}
}

// ---------------------------------------------------------------- The well

void AGloamRootwell::UseWell(FRoomThing& Room, const FVector& From)
{
	using namespace GloamRootwell;
	using namespace GloamRootwellRoomsLocal;
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const EDraw What = DrawAt(Info.Seed, Room.Uses);
	++Room.Uses;
	// Wherever he stands: the same bucket brings up the same.
	const GloamDice::FTurn Luck = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Root, 100 + Room.Uses);
	const FVector At = PlaceBefore(Room.At, From, 300.f);
	UGloamFx* Fx = GetFx();
	if (Fx)
	{
		Fx->Cue(EGloamCue::Plunge, Room.At, 1.1f);
		Fx->Motes(EGloamMote::Splash, Room.At + FVector(0.0, 0.0, 130.0), FVector::UpVector, 30, 380.f, 0.7f, 1.3f);
	}
	switch (What)
	{
	case EDraw::Filings:
		for (int32 Heap = 0; Heap < 3; ++Heap) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 3 + Info.Floor / 2, At); }
		Tell(LOCTEXT("GotFilings", "The bucket comes up heavy: filings"));
		break;
	case EDraw::Heartroot:
		if (UGloamPartsBelow* Below = UGloamPartsBelow::Get(this)) { Below->Drop(EGloamPart::Heartroot, 2, At); }
		Tell(LOCTEXT("GotRoot", "A piece of heartroot has grown round the bucket"));
		break;
	case EDraw::Tonic:
		FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Tonic, 1, At);
		Tell(LOCTEXT("GotTonic", "Somebody kept a tonic cool down there"));
		break;
	case EDraw::Find:
		FGloamExtrasHand::DropLoot(*Mode, At, 1, 0.3f, EGloamRarity::Etched);
		Tell(LOCTEXT("GotFind", "Something somebody let fall, long ago"));
		break;
	default:
		// They are announced like any blow: a ring on the ground wherever one of them will climb out.
		Guests.Reset();
		for (int32 Side = 0; Side < 3; ++Side)
		{
			const FVector Wanted = Room.At + ((From - Room.At).GetSafeNormal2D().RotateAngleAxis(90.f + 90.f * Side, FVector::UpVector)) * GuestsFar;
			FVector Spot;
			if (!FGloamExtrasHand::Flow(*Mode).FindFreeNear(Wanted, 50.f, Spot)) { continue; }
			Guests.Add(FVector(Spot.X, Spot.Y, 0.0));
			if (Fx) { Fx->WarnCircle(Guests.Last(), GuestReach, GuestWarn); }
		}
		GuestClock = GuestWarn;
		if (Fx) { Fx->Cue(EGloamCue::HazardWarn, Room.At, 0.6f); }
		Tell(LOCTEXT("GotGuests", "Something climbs up along the rope"));
		break;
	}
}

void AGloamRootwell::TickGuests(float DeltaTime)
{
	using namespace GloamRootwellRoomsLocal;
	if (Guests.Num() == 0) { return; }
	GuestClock -= DeltaTime;
	if (GuestClock > 0.f) { return; }
	const TArray<FVector> Places(Guests.GetData(), Guests.Num());
	Guests.Reset();
	const GloamDice::FTurn Luck = FGloamExtrasHand::TurnOf(*Mode, GloamDice::EWho::Root, 120);
	FGloamExtrasHand::Rise(*Mode, Places, GloamRules::FoeBudget(FMath::Max(1, Mode->GetFloorInfo().Floor)) * GuestBudget, true, MostGuests);
}

// ---------------------------------------------------------------- The sap press

void AGloamRootwell::UsePress(FRoomThing& Room, const FVector& From)
{
	const bool bFirst = Room.Uses++ == 0;
	const FVector At = PlaceBefore(Room.At, From, 220.f);
	if (bFirst)
	{
		if (UGloamPartsBelow* Below = UGloamPartsBelow::Get(this)) { Below->Drop(EGloamPart::Heartroot, 1, At); }
		if (Doors.Num() == 0) { FGloamExtrasHand::DropLoose(*Mode, EGloamPickup::Filings, 6 + Mode->GetFloorInfo().Floor / 2, At); }
	}
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::Lever, Room.At, 0.8f);
		Fx->Motes(EGloamMote::Splash, Room.At + FVector(0.0, 0.0, 120.0), FVector::UpVector, 18, 240.f, 0.7f, 1.1f, FLinearColor(0.85f, 0.6f, 0.2f));
	}
	if (Doors.Num() == 0) { return; }
	// The same five seconds as always: whoever stands in a doorway hears it in time.
	if (TurnNow()) { Tell(LOCTEXT("Pressed", "The sap goes up. The roots will move in five seconds")); }
	else { Tell(LOCTEXT("PressedAlready", "The roots are about to move by themselves")); }
}

#undef LOCTEXT_NAMESPACE
