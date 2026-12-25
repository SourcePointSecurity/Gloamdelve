#include "GloamRootRooms.h"

#include "GloamLandPlan.h"

bool GloamRootRooms::Owns(EGloamRoomSet Set) { return Set >= EGloamRoomSet::RootStair && Set <= EGloamRoomSet::SapPress; }

bool GloamRootRooms::Dress(GloamSetPieces::FScene& Scene, int32 RoomIndex, FGloamSetPlan& Out)
{
	const FGloamRoom& Room = Scene.Plan.Rooms[RoomIndex];
	switch (Room.Set)
	{
	case EGloamRoomSet::RootStair:
		GloamLandPlan::Middle(Scene, Room, Out, TEXT("SM_RootStair"), FVector(431.0, 356.0, 355.0), GloamLandPlan::LongYaw(Room), 210.f, 18.f);
		break;
	case EGloamRoomSet::WellMouth:
		if (GloamLandPlan::Middle(Scene, Room, Out, TEXT("SM_WellMouth"), FVector(412.0, 436.0, 257.0), GloamLandPlan::ToCamera, 190.f, 20.f))
		{
			GloamLandPlan::On(Out, TEXT("SM_WellMouth_Water"), FVector(412.0, 436.0, 4.0), FVector::ZeroVector);
		}
		break;
	case EGloamRoomSet::SapPress:
		GloamLandPlan::Middle(Scene, Room, Out, TEXT("SM_SapPress"), FVector(245.0, 215.0, 247.0), GloamLandPlan::ToCamera, 190.f, 18.f);
		break;
	default:
		return false;
	}
	return true;
}
