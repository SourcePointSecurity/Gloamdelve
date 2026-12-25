// What the third place of a recipe does (5-E1): patches of oil, ice, sand, grass and broken glass on the floor of a room. Where they lie
// comes from GloamRecipes::LayGround; wet rooms are the builder's own water and need nothing from here.
#pragma once

#include "GloamRecipes.h"
#include "GameFramework/Actor.h"
#include "GloamRoomGround.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UInstancedStaticMeshComponent;
class USceneComponent;

UCLASS(NotPlaceable, Transient)
class AGloamRoomGround : public AActor
{
	GENERATED_BODY()

public:
	AGloamRoomGround();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static void Arrive(AGloamGameMode* InMode, const TArray<GloamRecipes::FPatch>& Plan);
	static AGloamRoomGround* Find(const UObject* WorldContext);
	// For AGloamBrain::LookOut: grass and sand swallow steps, broken glass gives them away. Kept from the last look, so it costs nothing.
	static float StepShare(const UObject* WorldContext);

	FString Report() const;

private:
	enum class EKind : uint8 { None, Oily, Icy, Sand, Grass, Broken };
	struct FPatch { FVector At; float Radius; EKind Kind; float Burns; float Warned; int32 Sheet; int32 Instance; };

	EKind KindAt(const FVector& At) const;
	void Fill(AGloamGameMode* InMode, const TArray<GloamRecipes::FPatch>& Plan);
	void Slip(AGloamWizard* Hero, bool bOn);
	void Burn(FPatch& Patch, float DeltaTime);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<AGloamGameMode> Mode;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;       // one for each kind that is there
	TArray<FPatch> Patches;
	TWeakObjectPtr<AGloamWizard> Slides;
	float Kept[3] = { 0.f, 0.f, 0.f };          // how the hero walked before the ice
	float Look = 0.f;
	float Beat = 0.f;
	float Step = 1.f;
	EKind Under = EKind::None;
};
