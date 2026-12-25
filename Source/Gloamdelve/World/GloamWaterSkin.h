// Water that lives: depth, refraction, foam, flow, ripples and wakes, wet footprints and drips.
// Behind Gloam.Look.Water (default 1). It changes nothing but looks: which cells are wet, what blocks and what hurts stay the same.
// With the switch off, or while the materials of Tools/ue_water.py are missing, the old water of the floor builder is shown.
//
// How: a small height field runs on two render targets around the hero (M_GloamWaterStep reads one and draws the other). In water it
// holds waves and foam, on dry ground it holds how wet the stones are. The water's own material bends and lights by it, and one flat
// decal darkens the ground by it. All of it sleeps while nothing is wet or moving.
#pragma once

#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamWaterSkin.generated.h"

class AActor;
class AGloamCreature;
class AGloamFloorBuilder;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPostProcessComponent;
class UStaticMesh;
class UTexture2D;
class UTextureRenderTarget2D;

// What can lie on water for a while. Looks only: the rules are in Rules\GloamReactions and World\GloamGround.
enum class EGloamWaterFilm : uint8 { Ice, Oil, Live, Count };       // Live: volt runs over it

UCLASS()
class UGloamWaterSkin : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamWaterSkin* Get(const UObject* WorldContext);
	static bool IsOn();                                             // Gloam.Look.Water

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	// What UGloamFx tells it, so that every blow of the game reaches the water. All of these are safe at any time.
	static void Struck(const UObject* WorldContext, const FVector& At, float Radius, EGloamElement Element, float Force);
	static void Swept(const UObject* WorldContext, const FVector& At, const FVector& Facing, float Radius, float Degrees);
	static void Stepped(const UObject* WorldContext, const FVector& At, EGloamSurface Surface, float Weight);
	static void Rained(const UObject* WorldContext, EGloamMote Kind, const FVector& At, int32 Count, float Speed);     // chips and splinters fall in

	// For the reactions of elements and anybody else. A film lies only where there is water. The handle ends it early; 0 when there is none.
	static int32 LayFilm(const UObject* WorldContext, EGloamWaterFilm Film, const FVector& At, float Radius, float Seconds);
	static void EndFilm(const UObject* WorldContext, int32 Handle);        // it fades within a third of a second
	static void Drop(const UObject* WorldContext, const FVector& At, float Radius, float Strength, float Wait = 0.f);  // one ripple; Strength 1 is a pebble, 8 a boulder
	static void Wet(const UObject* WorldContext, const FVector& At, float Radius, float Share);     // a wet spot on dry ground, 0..1

	// For water that others lay (GloamWaters.h): the same look with a shore map of their own, painted as PaintMap does. SeemsDeep: cm, below zero
	// as the region has it. Dark and Foam: shares of the region's. Null when the look is off or its materials are missing: then paint it yourself.
	static UMaterialInstanceDynamic* Lend(const UObject* WorldContext, UTexture2D* ShoreMap, float SeemsDeep, float Dark, float FoamShare);
	static void Relook(const UObject* WorldContext);                       // it has moved: the shores next to it are drawn anew

	bool IsWaterAt(const FVector& At) const;                               // of the floor, shallow or deep
	FString Report() const;                                                // for the console

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;       // play worlds only

private:
	struct FDrop
	{
		FVector2D At = FVector2D::ZeroVector;
		float Radius = 20.f;                    // cm; below zero: a wet spot on the ground
		float Strength = 1.f;                   // cm of height, or how wet
		float Wait = 0.f;
	};
	struct FFilm
	{
		int32 Handle = 0;
		EGloamWaterFilm Kind = EGloamWaterFilm::Ice;
		FVector2D At = FVector2D::ZeroVector;
		float Radius = 100.f;
		float Age = 0.f;
		float Life = 1.f;
	};
	// Somebody who is in water now or was a moment ago.
	struct FWader
	{
		TWeakObjectPtr<AGloamCreature> Who;
		FVector Last = FVector::ZeroVector;
		float Wetness = 0.f;                    // 1 in the water, dries in some seconds
		float NextDrip = 0.f;
		float NextRing = 0.f;                   // of one who stands still
		bool bSide = false;                     // the other foot
	};
	struct FDeep
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Sheet;
		TWeakObjectPtr<UMaterialInterface> Old;
	};

	bool FindParts();                           // the materials; false when they are missing
	bool BuildStage();
	void BuildSheets(int32 Level);              // the render targets
	void Dress(AGloamFloorBuilder& Builder);    // looks for water of the builder that is not ours yet
	void Undress();                             // back to the old water
	void Forget();                              // the floor is gone
	void PaintMap();
	void FindFlow(TArray<FVector2f>& Out) const;                           // by cell
	UMaterialInstanceDynamic* MakeWater(bool bDeep);
	void SendFrame(UMaterialInstanceDynamic& Skin) const;                  // where the floor lies
	void Send(UMaterialInstanceDynamic& Skin) const;                       // what changes every frame
	void Queue(const FVector2D& At, float Radius, float Strength, float Wait);
	void TickWaders(float DeltaTime);
	void TickFilms(float DeltaTime);
	void TickIdle(float DeltaTime);
	void TickSheets(float DeltaTime);
	bool IsAwake() const;                       // on, on a floor, and able to draw
	bool IsShallowAt(const FIntPoint& Cell) const;
	FVector FocusSpot() const;

	UPROPERTY() TObjectPtr<UMaterialInterface> WaterBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> StepBase;
	UPROPERTY() TObjectPtr<UMaterialInterface> DampBase;
	UPROPERTY() TObjectPtr<UStaticMesh> Square;
	UPROPERTY() TObjectPtr<AActor> Stage;
	UPROPERTY() TObjectPtr<UDecalComponent> Damp;                          // the wet ground
	UPROPERTY() TObjectPtr<UPostProcessComponent> Mirror;                  // asks for the better reflections on water
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Pond;            // our shallow water, over the wet cells and a little beyond
	UPROPERTY() TObjectPtr<UTexture2D> Map;                                // R shore, G distance to the walls, BA flow
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PondSkin;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DeepSkin;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> DampSkin;
	UPROPERTY() TArray<TObjectPtr<UTextureRenderTarget2D>> Sheets;         // two; Front is the newest
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> StepSkins;    // one for each step within a frame

	TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Lent;
	TArray<FDrop> Drops;
	TArray<FFilm> Films;
	TArray<FWader> Waders;
	TArray<FDeep> Deeps;
	TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>> Hidden;          // the builder's shallow water while ours is shown
	TArray<bool> WetCells;
	FVector2D Corner = FVector2D::ZeroVector;                              // of the height field, in the world
	int32 Front = 0;
	int32 Level = -1;
	int32 LastFilm = 0;
	float Span = 0.f;                                                      // cm along one side of the height field
	float Owed = 0.f;                                                      // time not yet stepped
	float Quiet = 1000.f;                                                  // seconds since anything happened
	float Clock = 0.f;
	float NextLook = 0.f;
	float NextIdle = 1.f;
	float MapMs = 0.f;
	int32 StepsLast = 0;
	bool bLooked = false;
	bool bRelook = false;
	bool bOnFloor = false;
	bool bAllDeep = false;                                                 // water lies under everything that is not floor
	bool bAsleep = true;
};
