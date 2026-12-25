#include "GloamSaltRooms.h"

#include "GloamLandPlan.h"

bool GloamSaltRooms::Owns(EGloamRoomSet Set) { return Set >= EGloamRoomSet::StrandedShip && Set <= EGloamRoomSet::DigSite; }

bool GloamSaltRooms::Dress(GloamSetPieces::FScene& Scene, int32 RoomIndex, FGloamSetPlan& Out)
{
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	const float Along = GloamLandPlan::LongYaw(Room);
	switch (Room.Set)
	{
	case EGloamRoomSet::StrandedShip:
	{
		// The ship itself is one of the five hulls of GloamSaltStair and lies there before the furniture comes. What fell off it lies here.
		const FVector Heart = Scene.Facts.CellToWorld(Room.Centre);
		const FVector Way = Along == 0.f ? FVector(1.0, 0.0, 0.0) : FVector(0.0, 1.0, 0.0);
		for (const double Side : { -1.0, 1.0 })
		{
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = TEXT("SM_Salt_Clutter");
			Made.At = Heart + Way * (Side * 60.0);
			Made.Yaw = 70.f + 100.f * static_cast<float>(Side);
			Made.Size = FVector(120.0, 120.0, 30.0);
			Made.bSolid = false;
		}
		FGloamSetGlow& Glow = Out.Glows.AddDefaulted_GetRef();
		Glow.At = Heart + FVector(0.0, 0.0, 190.0);
		Glow.Candela = 14.f;
		Glow.Radius = 800.f;
		break;
	}
	case EGloamRoomSet::SaltMill:
		// Its sails belong to AGloamSaltStair, which turns them in the wind.
		if (GloamLandPlan::Middle(Scene, Room, Out, TEXT("SM_SaltMill"), FVector(270.0, 250.0, 440.0), GloamLandPlan::ToCamera, 240.f, 16.f))
		{
			GloamLandPlan::On(Out, TEXT("SM_Salt_Clutter"), FVector(120.0, 120.0, 30.0), FVector(-40.0, 190.0, 0.0));
		}
		break;
	case EGloamRoomSet::SaltPans:
		if (GloamLandPlan::Middle(Scene, Room, Out, TEXT("SM_SaltPans"), FVector(406.0, 458.0, 139.0), GloamLandPlan::ToCamera, 160.f, 20.f))
		{
			GloamLandPlan::On(Out, TEXT("SM_SaltPans_Water"), FVector(406.0, 458.0, 4.0), FVector::ZeroVector);
		}
		break;
	case EGloamRoomSet::DigSite:
		GloamLandPlan::Middle(Scene, Room, Out, TEXT("SM_DigRig"), FVector(268.0, 270.0, 344.0), GloamLandPlan::ToCamera, 150.f, 16.f);
		break;
	default:
		return false;
	}
	return true;
}
