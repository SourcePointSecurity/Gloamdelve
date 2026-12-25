// The three things every helper actor of a floor needs again and again: many copies of one mesh, a box that stops a body, and a
// light without a shadow. Whoever asks keeps them alive in a list of its own.
#pragma once

#include "GloamTypes.h"

class AActor;
class UBoxComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;

namespace GloamFloorThings
{
	// Null when the mesh is missing and has no stand-in. Skin: another of our materials; Count: its own. Add instances as OutFix * where.
	UInstancedStaticMeshComponent* Sheet(AActor& Who, USceneComponent* Seat, FName Mesh, FTransform& OutFix, EGloamMat Skin, const FLinearColor* Tint = nullptr);
	// The box of a mesh as it stands on the floor, the stand-in's size counted in. False when there is no such mesh.
	bool BoxOf(AActor& Who, FName Mesh, FBox& Out, bool& bOutSolid);
	UBoxComponent* Block(AActor& Who, USceneComponent* Seat, const FVector& OnFloor, const FVector& Half, float Yaw = 0.f);
	UPointLightComponent* Light(AActor& Who, USceneComponent* Seat, const FVector& At, const FLinearColor& Colour, float Candela, float Radius);
}
