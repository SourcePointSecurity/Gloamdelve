// What one sees of the sky from above: the sea and its rocks below the edge, gulls and their shadows, masts with a vane, rain, snow,
// fog and wind, snow that lies and the prints in it, the lightning, and bodies on their way down. One actor on each floor under open
// sky, and one at the harbour, where weather is only looked at. Looks only, but for the lightning and the masts.
// Private to World/GloamSky. Materials come from Tools/ue_atmosphere.py; without them small particles have to do.
#pragma once

#include "World/GloamFloorExtras.h"
#include "World/GloamSkyRules.h"
#include "GloamSkyThings.generated.h"

class AGloamCreature;
class AGloamFoe;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMesh;

UCLASS(NotPlaceable, Transient)
class AGloamSky : public AGloamExtraThing
{
	GENERATED_BODY()

public:
	AGloamSky();
	virtual void Tick(float DeltaTime) override;

	static AGloamSky* Arrive(AGloamGameMode& InMode, bool bAtHarbour);
	static AGloamSky* Find(const UObject* WorldContext);

	void PutMasts(const TArray<FIntPoint>& Cells);
	void LayTrails();                                           // snow: the way that sleepers came
	void SendOver(AGloamFoe& Who, const FVector& Out, float Speed);        // it has fallen; this is its body
	void StrikeSoon();                                          // for the console
	const TArray<FVector>& MastSpots() const { return Masts; }
	FString Report() const;

private:
	static constexpr int32 MostBodies = 8;
	static constexpr int32 MostPrints = 420;
	static constexpr int32 MostWalkers = 160;
	static constexpr int32 MostGulls = 5;

	// A weather made of particles that the graphics card moves.
	struct FFlock
	{
		UInstancedStaticMeshComponent* Sheet = nullptr;         // both are kept by Parts and Skins
		UMaterialInstanceDynamic* Skin = nullptr;
		FVector2D Room = FVector2D(2400.0, 1000.0);             // width and height of its box
		float Falls = 0.f;                                      // cm a second
		float Shown = -1.f;
		bool bTried = false;
	};
	struct FBody { TWeakObjectPtr<AGloamFoe> Who; FVector Speed = FVector::ZeroVector; float Age = 0.f; };
	struct FWalker { TWeakObjectPtr<const AGloamCreature> Who; FVector Last = FVector::ZeroVector; bool bLeft = false; };
	struct FGull { USceneComponent* Seat = nullptr; FVector Round = FVector::ZeroVector; float Wide = 500.f; float High = 600.f; float Turn = 0.f; float Speed = 20.f; };

	void Quieten(UPrimitiveComponent& Part) const;
	UMaterialInstanceDynamic* SkinOf(const TCHAR* Name);
	UInstancedStaticMeshComponent* MakeSet(UStaticMesh* Mesh, UMaterialInterface* Look);
	void MakeSea();
	void MakeRocks(const FBox2D& Box);
	void MakeGulls();
	void MakeFlock(FFlock& Flock, int32 Count, float Shape, const FLinearColor& Colour, float Size, float Low, float Dense, float Solid);
	void ShowFlock(FFlock& Flock, float Share, const FVector& Way, float Stretch, const FVector& Focus, const FVector& Eye);
	void TickAir(float DeltaTime, const FVector& Focus);
	void TickStorm(float DeltaTime, const FVector& Focus, float Storm);
	void Strike();
	void TickPrints(const FVector& Focus);
	void Step(FWalker& Walker, const AGloamCreature& Who, float Size);
	void Print(const FVector& At, float Yaw, float Size);
	void MakeCover();
	void TickBodies(float DeltaTime);
	void TickGulls(float DeltaTime, const FVector& Focus);

	UPROPERTY() TObjectPtr<UStaticMesh> Cube;
	UPROPERTY() TObjectPtr<UStaticMesh> Square;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Skins;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bank;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BankSkin;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Cover;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Prints;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;

	FFlock Rain;
	FFlock Snow;
	FFlock Streaks;
	FBody Bodies[MostBodies];
	FWalker Walkers[MostWalkers];
	FGull Gulls[MostGulls];
	TArray<FVector> Masts;
	TArray<USceneComponent*> Vanes;                             // kept by Parts
	TArray<GloamSkyRules::FTall> Talls;                         // room for everybody is made once
	FTransform PrintFix;
	FVector Middle = FVector::ZeroVector;
	FVector Drifted = FVector::ZeroVector;
	FVector StrikeAt = FVector::ZeroVector;
	float Clock = 0.f;
	float StrikeIn = GloamSkyRules::StrikeEvery;
	float FlashLeft = 0.f;
	float NextSplash = 0.f;
	float NextGust = 0.f;
	float NextPuff = 0.f;
	float NextCue = 6.f;
	float Veiled = 0.f;                                         // somebody hides the distance: fog, or the dust of the Salt Stair
	int32 NextPrint = 0;
	int32 NextBody = 0;
	int32 Strikes = 0;
	bool bHarbour = false;
	bool bWarned = false;
	bool bCoverTried = false;
	bool bBankTried = false;
};

// Reaches into a foe that is pushed over the edge. A friend of AGloamCreature.
struct FGloamSkyHand
{
	static void Fell(AGloamCreature& Who, AActor* Causer);
};

// Between the part and its actor.
namespace GloamSky
{
	float Amount(EGloamWeather Which);                          // 0 to 1: how much of it is in the air just now, harbour included
	float OpenNow();                                            // 1 under the sky, 0 below ground
	EGloamSkyLight HourOf();
	const TMap<FIntPoint, uint8>& GapsNow();
}
