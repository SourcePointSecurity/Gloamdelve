// What breaks leaves real pieces, what hangs swings, whoever falls is carried along by the last blow, and heavy blows crack the
// floor for a while. All of it is only for the eye: no piece blocks a step, a shot or a look, none lies on loot, and each of the
// four parts has a switch of its own and leaves the old look alone when it is off or its art is missing.
//   Gloam.Look.Shards   pieces cut out of the meshes themselves (Tools/blender/kit_shards.py, Tools/ue_shards.py), moved by Chaos
//   Gloam.Look.Swing    chains, lamps, pennants and fronds on the far walls; lanterns, chandeliers and tall growth that give way
//   Gloam.Look.Topple   the fallen slide off in the direction of the blow that felled them
//   Gloam.Look.Cracks   decals and loosened stones where a heavy blow landed
// Other files call only the functions in the namespace. They are safe at any time, also without a world or before a floor is ready.
#pragma once

#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "GloamDebris.generated.h"

class AActor;
class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FStreamableHandle;

namespace GloamDebris
{
	// Breaks something into its pieces. Source is the name of its mesh, Where the transform it stood with, Way where the blow went.
	// False: there is nothing to show for it, so the caller shows what it always showed.
	bool Shatter(const UObject* Context, FName Source, const FTransform& Where, const FVector& Way, float Strength = 1.f);
	// The same for a component, named after the mesh it wears. Call it before the component is hidden.
	bool ShatterPart(const UStaticMeshComponent* Body, const FVector& Way, float Strength = 1.f);

	// A blow of either side landed here, whether it met anyone or not. Call it before things break: they fly by its strength.
	void BlowLanded(const UObject* Context, const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit);
	void Crack(const UObject* Context, const FVector& At, float Radius);

	// A skinned foe that has just begun to fall. Way holds direction and strength, cm/s.
	void PushFallen(AGloamFoe* Who, const FVector& Way);

	// Existing things that shall give way when something passes. Sways must be asked before the sheet is registered, because it has to be
	// movable; Sway takes all instances the sheet has.
	bool Sways(FName Mesh);
	void Sway(UInstancedStaticMeshComponent* Sheet, FName Mesh);
	void SwayPart(UStaticMeshComponent* Body);             // hangs from its origin
}

// The meshes of one broken thing, in the order of the files, the largest first.
USTRUCT()
struct FGloamShardSet
{
	GENERATED_BODY()

	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Meshes;
};

UCLASS()
class UGloamDebris : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamDebris* Get(const UObject* Context);

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual void Deinitialize() override;

	bool Order(FName Source, const FTransform& Where, const FVector& Way, float Strength);
	void Blow(const FVector& From, const FVector& To, float Radius, const FGloamHit& Hit);
	void AddCrack(const FVector& At, float Radius);
	void AddFallen(AGloamFoe* Who, const FVector& Way);
	void AddSheet(UInstancedStaticMeshComponent* Sheet, FName Mesh);
	void AddPart(UStaticMeshComponent* Body);

	// For the console and the tours.
	void TryAll(const FVector& At, float Strength);
	FString Report() const;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;    // play worlds only

private:
	enum class EPiece : uint8 { Free, Flying, Lying, Sinking };
	struct FPiece
	{
		EPiece State = EPiece::Free;
		EGloamSurface Sound = EGloamSurface::Stone;
		float Age = 0.f;                    // seconds since it broke off
		float Still = 0.f;                  // seconds without moving
		float Rest = 0.f;                   // seconds it may lie, from now on
		float Size = 20.f;                  // half its length, cm
		float Drop = 0.f;                   // speed downwards in the last frame
		float Sunk = 0.f;
		bool bTapped = false;               // its landing has been heard
		FVector Middle = FVector::ZeroVector;
	};
	struct FOrder
	{
		FName Source;
		FTransform Where;
		FVector Way = FVector::ForwardVector;
		float Strength = 1.f;
		int32 Next = 0;                     // pieces made so far
	};

	// Something of the old furniture that tips round its own origin.
	struct FSway
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Sheet;
		TWeakObjectPtr<UStaticMeshComponent> Part;             // one of the two
		int32 Index = 0;
		FQuat Rest = FQuat::Identity;
		FVector At = FVector::ZeroVector;
		FVector2D Tip = FVector2D::ZeroVector;                 // how far the free end is off, as the tangent of the angle
		FVector2D Speed = FVector2D::ZeroVector;
		float Long = 100.f;                                    // from the origin to the free end; below zero it stands
		float Most = 0.5f;
		float Stiff = 14.f;
		bool bAwake = false;
	};

	// A rope of equal links, each drawn by one instance.
	static constexpr int32 Knots = 8;
	struct FRope
	{
		FVector At[Knots] = {};
		FVector Was[Knots] = {};
		FVector Out = FVector::ForwardVector;                  // from the wall into the room
		int32 Links = 0;                                       // drawn parts; the last one hangs from the last knot
		int32 Kind[Knots] = {};                                // row in Sheets, by link
		int32 Slot[Knots] = {};                                // instance there
		int32 Hook = INDEX_NONE;                               // instance of the bracket
		float Heavy = 1.f;                                     // weight at the end
		float Air = 0.f;                                       // how much wind it catches
		float Phase = 0.f;
		float Still = 0.f;
		float Sunk = 0.f;                                      // with the wall it hangs on
		bool bLamp = false;
		bool bAwake = true;
	};
	struct FFallen
	{
		TWeakObjectPtr<AGloamFoe> Who;
		FVector Speed = FVector::ZeroVector;
		float Age = 0.f;
		float Hop = 0.f;                                       // height above the floor, and its speed
		float HopSpeed = 0.f;
		float Smash = 0.f;
		float Trail = 0.f;
		float Yaw = 0.f;                                       // the way it shall lie
	};
	struct FCrackMark
	{
		float Age = -1.f;                                      // below zero: free
		float Life = 1.f;
		FVector At = FVector::ZeroVector;
	};

	bool Ready();                                              // makes the actor that carries everything
	void FloorCame(AGloamGameMode& Mode);
	void FloorWent();
	void Want(FName Source);                                   // starts loading
	void TickLoads();
	const TArray<TObjectPtr<UStaticMesh>>* Loaded(FName Source) const;

	void TickOrders();
	int32 TakePiece();
	void Release(int32 Index);
	void Launch(int32 Index, UStaticMesh* Mesh, const FTransform& Where, const FVector& Speed, const FVector& Spin, EGloamSurface Sound);
	void Nudge(int32 Index, const FVector& Speed);
	void TickPieces(float DeltaTime, const AGloamWizard* Hero);
	int32 CountLive() const;

	void HangRopes(const AGloamGameMode& Mode);
	void AddRope(int32 Row, const FVector& Hook, const FVector& Out, FRandomStream& Dice);
	int32 SheetFor(const TCHAR* Name);
	void TickRopes(float DeltaTime, const AGloamWizard* Hero, const AGloamGameMode& Mode);
	void DrawRope(const FRope& Rope);
	void TickSways(float DeltaTime, const AGloamWizard* Hero);
	void TickLamps(const AGloamWizard* Hero);
	void GatherBodies(const AGloamWizard* Hero, const AGloamGameMode& Mode);
	void Stir(const FVector& From, const FVector& To, float Radius, float Strength);

	void TickFallen(float DeltaTime, AGloamGameMode& Mode);
	void TickCracks(float DeltaTime);

	UPROPERTY() TObjectPtr<AActor> Carrier;
	UPROPERTY() TMap<FName, FGloamShardSet> Sets;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bodies;        // in step with Pieces
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sheets;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;
	UPROPERTY() TArray<TObjectPtr<UDecalComponent>> Marks;              // in step with MarkSkins and Cracks
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> MarkSkins;
	UPROPERTY() TObjectPtr<UMaterialInterface> CrackSkin;

	TMap<FName, TSharedPtr<FStreamableHandle>> Loads;
	TMap<FName, TArray<FSoftObjectPath>> LoadPaths;
	TSet<FName> Absent;                                                 // looked for, not there
	TArray<FPiece> Pieces;
	TArray<FOrder> Orders;
	TArray<FSway> Swaying;
	TArray<FRope> Ropes;
	TArray<FName> SheetNames;
	TArray<FFallen> Fallen;
	TArray<FCrackMark> Cracks;
	struct FMover { FVector At; FVector Speed; float Radius; };
	TArray<FMover> Movers;                                              // who may brush against something now
	TArray<FVector> Loot;                                               // where it lies
	float LootClock = 0.f;
	float Clock = 0.f;
	float RopeStep = 0.f;
	float TapRest = 0.f;
	float CreakRest = 0.f;
	float CrackRest = 0.f;
	int32 Broken = 0;                                                   // for the report
	int32 Cracked = 0;
	float BlowStrength = 1.f;                                           // of the blow in the frame below
	uint64 BlowFrame = 0;
	FVector HeroWas = FVector::ZeroVector;
	EGloamBiome Biome = EGloamBiome::DrownedHalls;
	int32 FloorSeed = 0;
	bool bFloor = false;
	bool bCrackSkinSought = false;
	bool bRopesHung = false;
};
