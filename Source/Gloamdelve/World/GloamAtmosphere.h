// Light and air. One actor for each floor, made after the floor is built: mist that drifts, shafts of light from openings above,
// light that came through water, leaves or panes, things that float, colour, lamps that breathe, light from spells, and the
// weather inside a floor. It changes looks only: nothing here hurts, helps, blocks or is saved.
//
// Gloam.Look.Air 0 switches all of it off, and the parts have switches of their own; every one works while the floor stands.
// Materials come from Tools/ue_atmosphere.py. Without them the parts that need them stay away and the rest works.
#pragma once

#include "GloamTypes.h"
#include "Engine/Scene.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "GloamAtmosphere.generated.h"

class AGloamFloorBuilder;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UInstancedStaticMeshComponent;
class ULightComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UPostProcessComponent;
class UPrimitiveComponent;
class USceneComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

// The weather inside a floor.
enum class EGloamAirTurn : uint8 { None, Current, Silt, LampFail, Count };

UCLASS(NotPlaceable, Transient)
class AGloamAtmosphere : public AActor
{
	GENERATED_BODY()

public:
	AGloamAtmosphere();
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// Once the floor is built. Asking twice for the same floor does nothing. The game mode removes the actor with the floor.
	static void Arrive(AGloamFloorBuilder& Builder, const FGloamFloorInfo& Info);

	// The light of a spell or a blow. False when the part is off: then the caller lights it the old way.
	static bool SpellLight(const UObject* WorldContext, const FVector& At, const FLinearColor& Colour, float Radius, float Peak, float Seconds);

	static AGloamAtmosphere* Find(const UObject* WorldContext);   // null between floors
	bool StartTurn(EGloamAirTurn Which);                          // for the console; None ends what is on
	FString Report() const;

private:
	// A light that belongs to somebody else, who may set it again at any time. Whatever it was set to last counts as its full strength.
	struct FDimmer
	{
		float Base = 0.f;
		float Last = -1.f;
		void Send(ULightComponent& Light, float Share);
		void Undo(ULightComponent& Light) const;
	};
	struct FLampState
	{
		TWeakObjectPtr<UPointLightComponent> Lamp;
		FDimmer Dimmer;
		float Phase = 0.f;
		float Haze = 1.f;                       // its scattering before we came
		bool bSpot = false;
	};
	struct FShaft
	{
		FVector Foot = FVector::ZeroVector;
		float Candela = 0.f;
		float Phase = 0.f;
	};
	struct FSpellFlash
	{
		FVector At = FVector::ZeroVector;
		FLinearColor Colour = FLinearColor::White;
		float Age = 0.f;
		float Life = 0.f;                       // 0: free
		float Peak = 0.f;
		float From = 0.f;                       // how bright it was when it was lit again
	};

	void Setup();                               // everything that is switched on
	void Undo();                                // everything as it was
	void SetFog();
	void SetKey();
	void SetGrade();
	void SetShafts();
	void SetMatter();
	void SetLamps();
	void SetSpells();
	void PlanTurns();
	UMaterialInstanceDynamic* Skin(const TCHAR* Name);
	UInstancedStaticMeshComponent* MakeSheet(UStaticMesh* Mesh, UMaterialInstanceDynamic* Look, const TArray<FTransform>& Places, const TArray<float>& Numbers);
	void Quiet(UPrimitiveComponent& Part) const;
	void Track(UActorComponent* Part);

	void TickTurn(float DeltaTime, const FVector& Focus);
	void TickLamps(const FVector& Focus);
	void TickSpells(float DeltaTime);
	void SendSkins(const FVector& Focus, const FVector& Eye);
	float LampTurn(const FVector& At, float Phase) const;         // what the weather leaves of a lamp
	float TurnPower() const;                                      // 0..1
	bool Has(int32 Part) const { return (Parts & Part) != 0; }
	bool AddSpell(const FVector& At, const FLinearColor& Colour, float Radius, float Peak, float Seconds);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<UStaticMesh> Cube;
	UPROPERTY() TObjectPtr<UStaticMesh> Square;
	UPROPERTY() TArray<TObjectPtr<UActorComponent>> Made;         // all components that Undo removes
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bank;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> StormSheet;
	UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> ShaftLights;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> SpellLamps;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BankSkin;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> KeySkin;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BeamSkin;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ShaftSkins;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MatterSkins;      // near, deep, storm
	UPROPERTY() FPostProcessSettings GradeBefore;

	TWeakObjectPtr<AGloamFloorBuilder> Floor;
	TWeakObjectPtr<UExponentialHeightFogComponent> Fog;
	TWeakObjectPtr<UPostProcessComponent> Post;
	TWeakObjectPtr<UDirectionalLightComponent> Key;
	TWeakObjectPtr<UDirectionalLightComponent> Fill;
	FGloamFloorInfo Facts;
	FRandomStream Dice;

	int32 Parts = 0;                            // what is on now
	int32 Level = 0;                            // quality when it was set up
	int32 Region = 0;
	bool bGradeSet = false;
	bool bFogSet = false;
	bool bKeySet = false;
	float FogBefore[6] = {};                    // distance, scattering, and density, falloff and height of the second fog
	float KeyBefore[3] = {};                    // scattering, contact shadow, brightness without its pattern
	FVector KeyScaleBefore = FVector::OneVector;
	bool bContactBefore = false;
	float KeyGain = 1.f;                        // makes up for what the pattern takes away

	FDimmer KeyDimmer;
	FDimmer FillDimmer;
	TArray<FLampState> Lamps;
	TArray<FShaft> Shafts;
	TArray<FSpellFlash> Flashes;
	float Glare = 0.f;                          // how much light spells made lately

	// This floor's own temper, from its seed.
	float Thicker = 1.f;
	float Grain = 1.f;
	float Warmer = 0.f;
	float GoboSeed = 0.f;
	FVector Wind = FVector::ForwardVector;
	FVector SunLean = FVector::ForwardVector;

	float Clock = 0.f;
	float GoboNow = 0.f;                        // runs faster while a current passes
	float FanTurn = 0.f;
	FVector Drift = FVector::ZeroVector;        // cm the air has moved
	FVector Middle = FVector::ZeroVector;       // follows the hero softly
	bool bPlaced = false;

	EGloamAirTurn Turn = EGloamAirTurn::None;
	float TurnClock = 0.f;
	float TurnEbb = 0.f;                        // when it begins to go
	float NextTurn = 0.f;
	float NextGust = 0.f;
	float NextSound = 0.f;
	bool bTurnTold = false;
	FVector TurnFrom = FVector::ZeroVector;
	TArray<EGloamAirTurn> Coming;
	int32 TurnsSeen = 0;
};
