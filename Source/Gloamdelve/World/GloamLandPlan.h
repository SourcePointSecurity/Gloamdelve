// Small helpers for the rooms of the Salt Stair and the Rootwell: one great thing in the middle, and what belongs on it.
#pragma once

#include "GloamLayout.h"
#include "GloamSetPieces.h"
#include "GloamTypes.h"

namespace GloamLandPlan
{
	inline constexpr float ToCamera = 225.f;

	// 0 when the room is longer along X, else 90.
	inline float LongYaw(const FGloamRoom& Room)
	{
		FIntPoint Low(MAX_int32, MAX_int32);
		FIntPoint High(-1, -1);
		for (const FIntPoint& C : Room.Cells)
		{
			Low = FIntPoint(FMath::Min(Low.X, C.X), FMath::Min(Low.Y, C.Y));
			High = FIntPoint(FMath::Max(High.X, C.X), FMath::Max(High.Y, C.Y));
		}
		return High.X - Low.X >= High.Y - Low.Y ? 0.f : 90.f;
	}

	// Claims the ground and puts it there, with a light before it. Tries a second turn. False, and nothing changed, when there is no place.
	inline bool Middle(GloamSetPieces::FScene& Scene, const FGloamRoom& Room, FGloamSetPlan& Out, const TCHAR* Mesh, const FVector& Size,
		float Yaw, float LightHigh, float Candela)
	{
		const FVector Heart = Scene.Facts.CellToWorld(Room.Centre);
		for (const float Turn : { Yaw, Yaw == 0.f ? 90.f : 0.f })
		{
			if (!GloamSetPieces::Claim(Scene, Size, Heart, Turn)) { continue; }
			FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
			Made.Mesh = Mesh;
			Made.At = Heart;
			Made.Yaw = Turn;
			Made.Size = Size;
			Made.bSolid = true;
			Scene.Taken.Add(Room.Centre);
			for (const FIntPoint& Way : { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) }) { Scene.KeepOpen.Add(Room.Centre + Way); }
			const FVector Front = FRotator(0.f, ToCamera, 0.f).Vector();
			Out.Glows.Add({ Heart + Front * (FMath::Min(Size.X, Size.Y) * 0.5 + 60.0) + FVector(0.0, 0.0, LightHigh), Candela, 850.f });
			return true;
		}
		return false;
	}

	// A part that belongs to the thing put down last. Offset in the frame of that thing. It blocks nothing.
	inline void On(FGloamSetPlan& Out, const TCHAR* Mesh, const FVector& Size, const FVector& Offset)
	{
		if (Out.Things.Num() == 0) { return; }
		const FVector At = Out.Things.Last().At + FRotator(0.f, Out.Things.Last().Yaw, 0.f).RotateVector(Offset);
		const float Yaw = Out.Things.Last().Yaw;
		FGloamSetThing& Made = Out.Things.AddDefaulted_GetRef();
		Made.Mesh = Mesh;
		Made.At = At;
		Made.Yaw = Yaw;
		Made.Size = Size;
		Made.bSolid = false;
	}
}
