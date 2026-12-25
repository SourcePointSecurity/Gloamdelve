// The game's hand on the surface materials: turns the look of round four on and off, tells the materials the quality level, and
// makes stone, wood and metal wet, burnt or frozen in a circle around a point. Only looks: nothing here changes a rule.
// The other end is MPC_GloamSurface and the materials in Tools/ue_surfaces.py. While those assets are missing, nothing happens.
// Gloam.Look.Surfaces 0 brings back the look before; Gloam.Look.Touches 0 only the places; Gloam.Touch tries one out.
#pragma once

#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamSurfaces.generated.h"

class UMaterialParameterCollection;

enum class EGloamTouch : uint8 { Wet, Burnt, Frozen };

namespace GloamSurfaces
{
	inline constexpr int32 Places = 12;             // as many as SPOTS in Tools/ue_surfaces.py
	inline constexpr int32 MostKept = 40;           // of which the nearest twelve are drawn

	// Everything of ours within Radius of At, floors, walls and props alike, with an uneven edge. Amount 0..1: how much of it.
	// It comes within a moment and goes over the last part of Seconds. Fire dries water and thaws frost, water puts out coals,
	// frost closes wet ground. A second touch near the first renews it, so this may be called for every blow.
	void Touch(const UObject* WorldContext, EGloamTouch Kind, const FVector& At, float Radius, float Amount = 1.f, float Seconds = 14.f);

	// What a burst of an element leaves: ember burns, brine wets, volt scorches a little, force nothing.
	void Strike(const UObject* WorldContext, const FVector& At, float Radius, EGloamElement Element, float Strength = 1.f);

	// Under ground that burns or stands under water for a while. Seconds 0 or less: nobody knows how long, so a usual while.
	void Lie(const UObject* WorldContext, const FVector& At, float Radius, float Seconds, EGloamElement Element);

	void Forget(const UObject* WorldContext);       // a new floor: nothing of the old one stays

	// How far a touch has come at an age, 0..1, and how hot its coals still are. Plain arithmetic, for the test as well.
	float ShareAt(float Age, float Seconds);
	float HeatAt(float Age);
}

UCLASS()
class UGloamSurfaces : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamSurfaces* Get(const UObject* WorldContext);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	void Add(EGloamTouch Kind, const FVector& At, float Radius, float Amount, float Seconds);
	void Clear();
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FPlace
	{
		FVector At = FVector::ZeroVector;
		float Radius = 0.f;
		float Age = 0.f;
		float Seconds = 0.f;
		float Hot = 100.f;                  // seconds since the last flame
		float Wet = 0.f;
		float Burnt = 0.f;
		float Frozen = 0.f;
	};

	bool Prepare();                         // false while the collection is missing
	void WritePlaces(bool bShow);
	void KeepFineTextures(float DeltaTime, bool bWanted);

	UPROPERTY() TObjectPtr<UMaterialParameterCollection> Numbers;
	TArray<FPlace> Kept;
	bool bLooked = false;
	float LastOn = -1.f;
	float LastLevel = -1.f;
	int32 LastCount = -1;
	float FineRest = 0.f;
	int32 FineCount = 0;
};
