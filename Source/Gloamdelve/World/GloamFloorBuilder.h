// Turns a layout into a place: tiles, walls, set pieces, water, lights, fog and gates, in the pieces of the floor's biome.
// One actor at the world origin, kept for the whole session and refilled for every floor. Private to package 5.
#pragma once

#include "GloamTypes.h"
#include "GloamLayout.h"
#include "GloamSetPieces.h"
#include "GloamPieceRules.h"
#include "GloamRecipes.h"
#include "GloamSightRules.h"
#include "GameFramework/Actor.h"
#include "GloamFloorBuilder.generated.h"

class FGloamFlowGrid;
class UBoxComponent;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UGloamGroundSkin;
class UGloamRoomLight;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class UPostProcessComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
namespace GloamRoomLights { struct FRoom; }

enum class EGloamBreakable : uint8 { Crate, Urn, Native, Count };    // Native: whatever the biome grows or builds

struct FGloamBreakSpot
{
	EGloamBreakable Kind = EGloamBreakable::Crate;
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f;
	float Scale = 1.f;
};

UCLASS(NotPlaceable, Transient)
class AGloamFloorBuilder : public AActor
{
	GENERATED_BODY()

public:
	AGloamFloorBuilder();
	virtual void Tick(float DeltaTime) override;

	// Building is cut into short steps, so that a large floor does not hold up a frame. Call Begin once, then Step until it
	// returns true. Info must describe the same grid as Layout. Solid things are reported to Grid.
	void Begin(const FGloamLayout& Layout, const FGloamFloorInfo& Info, bool bWithVault);
	void SetRecipes(const TArray<FGloamRoomRecipe>& InRecipes, const FGloamSightWork& InSight) { Recipes = InRecipes; Sight = InSight; }     // right after Begin
	const TArray<FGloamPieceWork>& GetPieceWorks() const { return PieceWorks; }     // for AGloamRoomPieces
	const FGloamSightWork& GetSight() const { return Sight; }                       // None when it found no place
	bool Step(FGloamFlowGrid& Grid, double Seconds);
	void Clear();
	void SetLook(EGloamBiome Which);            // light, fog and colour grade
	void SetRoomLight(float Scale);             // 1 normal, 0.45 during Lampfail
	void Dim(float Scale, float Seconds);       // for a while, on top of the room light
	void SetHour(float Share);                  // of the watch, on top of both; at the harbour its colours too (GloamWatchesBelow.cpp)
	void Tune(float InFill, float InKey, float InLamp, float InBias);   // console only
	void SetGate(bool bShut);                   // arena only
	FBox GetFloorBox() const { return FloorBox; }
	void Tide(const TArray<FIntPoint>& Cells, bool bHigh);                     // 5-F2: they count as shallow water, and later as what they were. The look is not ours
	void Flood(const TArray<FIntPoint>& Cells);                                // shallow water comes over them while one plays: a cracked bell

	// Shut side rooms. Secrets come first, in the layout's order; the vault, when built, is the last.
	int32 NumNooks() const { return Nooks.Num(); }
	const FGloamNook& NookPlan(int32 Index) const { return Nooks[Index].Plan; }
	bool IsNookOpen(int32 Index) const { return Nooks[Index].bOpen; }
	bool IsVault(int32 Index) const { return Nooks[Index].bVault; }
	FVector NookWall(int32 Index) const { return Nooks[Index].Wall; }          // middle of the wall to break, on the floor
	FVector NookOutward(int32 Index) const { return Nooks[Index].Outward; }    // from that wall into the room before it
	void OpenNook(int32 Index);

	EGloamSurface SurfaceAt(const FVector& At) const;
	bool IsWet(const FIntPoint& Cell) const;
	// The halls came first and their pieces have names of their own. Turn: which of several, for variety.
	static FName HallsPart(const TCHAR* Name, int32 Turn);
	const TArray<FVector>& LampSpots() const { return Flames; }
	const TArray<FGloamBreakSpot>& BreakSpots() const { return Breaks; }
	const TArray<FGloamWork>& SetWorks() const { return SetPlan.Works; }           // the working parts of the set pieces, for AGloamSetPieces
	const FGloamSetPlan& GetSetPlan() const { return SetPlan; }                    // all of it, for AGloamRegionRooms
	const UGloamGroundSkin* GetSkin() const { return Skin; }                       // trial of round four; may be null
	const UGloamRoomLight* GetRoomLights() const { return RoomLights; }            // the same

private:
	friend struct FGloamTradesHand;                            // round six: World/GloamTradesHand.h
	friend struct FGloamExtrasHand;                         // keeps cells free of furniture
	struct FPiece
	{
		FName Mesh;
		FVector Size = FVector(100.0);          // +X is its front
		bool bSolid = true;
	};
	struct FSpot { FIntPoint Cell; int32 Side; };                              // a cell and the wall it leans on

	// All instances of one mesh that belong together.
	struct FBatch
	{
		FName Mesh;
		int32 Nook = INDEX_NONE;                // hidden with this nook
		bool bMoves = false;                    // may sink out of the way of the camera
		int32 Kind = 0;                         // which detailed version is shown: Rules/GloamHdStone.h. Mesh stays the simple name
		TArray<FTransform> Spots;
		TArray<int32> Talls;                    // the matching rows of TallThings, in step with Spots when bMoves
	};
	struct FTall
	{
		FVector2D Face = FVector2D::ZeroVector;   // walls only: the way they face; everything else is round
		UInstancedStaticMeshComponent* Sheet = nullptr;
		int32 Index = 0;
		FTransform Fix;
		FTransform Full;
		float Radius = 50.f;
		float Height = 200.f;
		float Sunk = 0.f;                       // cm
	};
	struct FNookState
	{
		FGloamNook Plan;
		bool bVault = false;
		bool bOpen = false;
		FVector Wall = FVector::ZeroVector;
		FVector Outward = FVector::ForwardVector;
		TArray<USceneComponent*> Shut;          // gone once it is open
		TArray<USceneComponent*> Hidden;        // seen once it is open
		USceneComponent* Seat = nullptr;        // the vault's door, which sinks
	};
	enum class EStage : uint8 { Ground, Walls, Corners, Gate, Nooks, Deep, Rooms, Ends, Landmark, Lights, Flush, Air, Done };       // each may have a picture of its own

	struct FLaidTile { FIntPoint Cell; FName Tile; float Yaw; };                // what BuildGround chose

	// Trials of round four: one ground for the whole floor, and light with a purpose. The first two are in GloamGroundSkin.cpp,
	// the third is in GloamRoomLight.cpp.
	void LayTiles();
	void WatchTrials();
	void GatherLights(TArray<GloamRoomLights::FRoom>& Out) const;
	void PlanLights();

	FBatch& BatchFor(FName Mesh, int32 Nook, bool bMoves, int32 Kind = 0);
	void Place(FName Mesh, const FVector& At, float Yaw, const FVector& Scale = FVector::OneVector, float TallHeight = 0.f, float TallRadius = 0.f);
	void FlushOne(FBatch& Batch);
	UBoxComponent* AddBlock(const FVector& Centre, const FVector& Extent, float Yaw = 0.f);
	int32 AddLamp(const FVector& At, const FLinearColor& Colour, float Candela, float Radius, bool bShadow);
	void AddWater(const TArray<FIntPoint>& Cells, float Height, float TileCells);
	void SendLamps();

	FName Part(const TCHAR* Name) const;                                       // SM_<Set>_<Name>
	FPiece PickBig(FRandomStream& Dice) const;
	FPiece PickTall(FRandomStream& Dice) const;
	FPiece PickLow(FRandomStream& Dice) const;
	FPiece PickClutter(FRandomStream& Dice) const;
	FPiece Partition(float Height) const;                                      // a piece of inner wall, 340 long
	bool TryPiece(FGloamFlowGrid& Grid, const FPiece& Piece, const FVector& At, float Yaw, float Scale = 1.f);
	bool TryEdge(FGloamFlowGrid& Grid, const FPiece& Piece, const FIntPoint& A, const FIntPoint& B);
	bool TryPillar(FGloamFlowGrid& Grid, const FIntPoint& Corner);
	FVector StandAt(const FSpot& Spot, float Depth, float Aside = 0.f) const;
	bool PutAtlasStand(FGloamFlowGrid& Grid, const FGloamRoom& Room, const TArray<FSpot>& Far);
	void TickAtlasLamps(const FVector& Here, float DeltaTime);
	void PutLantern(FGloamFlowGrid& Grid, const FSpot& Spot);
	double NearestLamp(const FVector& At) const;
	bool TouchesPassage(const FIntPoint& Cell) const;
	void PutBreaks(const FSpot& Spot, int32 Count);

	void BuildGround();
	void BuildWalls();
	void BuildCorners();
	void BuildGate();
	void BuildNooks();
	void BuildDeep();
	void BuildLandmark();
	void BuildMooring(FGloamFlowGrid& Grid);                                   // rails, water and everything that stands on the raft
	void PlaceSet(int32 FirstThing, int32 FirstGlow);                          // what a set piece planned, from these rows on
	void LineWalls(FGloamFlowGrid& Grid, const FGloamRoom& Room, const TArray<FSpot>& Far, const TArray<FSpot>& Near);
	void ListSpots(const FGloamRoom& Room, TArray<FSpot>& OutFar, TArray<FSpot>& OutNear) const;
	void FurnishRoom(FGloamFlowGrid& Grid, int32 RoomIndex);
	void DressSet(FGloamFlowGrid& Grid, const FGloamRoom& Room, const TArray<FSpot>& Far, const TArray<FSpot>& Near);
	void FurnishRest(FGloamFlowGrid& Grid);
	FVector CornerAt(const FIntPoint& Corner) const;                           // world place of the grid corner before this cell
	int32 NookOf(const FIntPoint& Cell) const;
	void TickTall(float DeltaTime);

	UPROPERTY() TObjectPtr<USceneComponent> Base;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> FillLight;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> KeyLight;
	UPROPERTY() TObjectPtr<UStaticMesh> WaterSquare;                           // a flat square for water
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Pieces;                    // everything that belongs to this floor
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lamps;                // also in Pieces
	UPROPERTY() TObjectPtr<USceneComponent> GateSeat;
	UPROPERTY() TObjectPtr<UBoxComponent> GateBlock;
	UPROPERTY() TObjectPtr<UGloamGroundSkin> Skin;                             // trial
	UPROPERTY() TObjectPtr<UGloamRoomLight> RoomLights;                        // trial
	UPROPERTY() TArray<TObjectPtr<USceneComponent>> GroundSets;                // tiles and shallow water; also in Pieces

	TArray<float> LampStrength;                 // full intensity of each lamp
	FName AtlasLamp;
	TArray<FVector> AtlasWicks;
	float AtlasBeat = 0.f;
	TArray<FVector> Flames;                     // wall lamps only
	TArray<FBatch> Batches;
	TArray<FTall> TallThings;
	TArray<FNookState> Nooks;
	TArray<FGloamBreakSpot> Breaks;
	TArray<EGloamSurface> Ground;               // by cell
	TArray<bool> Wet;                           // by cell
	TArray<FLaidTile> Laid;
	bool bSkinnedFor = false;                   // how the switch stood when the tiles were laid
	TSet<FIntPoint> Taken;                      // nothing more goes here
	TSet<FIntPoint> KeepOpen;                     // nothing solid goes here: the way round a hazard
	FRandomStream Rng;
	FGloamSetPlan SetPlan;
	TArray<FGloamRoomRecipe> Recipes;           // round five: what each room is put together from
	TArray<FGloamPieceWork> PieceWorks;
	FGloamSightWork Sight;
	FGloamLayout Plan;                          // with the nooks open
	FGloamFloorInfo Facts;
	FBox FloorBox = FBox(ForceInit);
	EStage Stage = EStage::Done;
	int32 NextRoom = 0;
	int32 NextBatch = 0;
	int32 PlaceNook = INDEX_NONE;               // Place and AddLamp work for this nook
	int32 BreaksWanted = 0;
	int32 GlowLights = 0;
	float RoomLight = 1.f;
	float DimScale = 1.f;
	float DimLeft = 0.f;
	float DimNow = 1.f;
	float HourLight = 1.f;                      // of the watch
	TMap<int32, EGloamSurface> TideBefore;      // what the cells of the tide were, by cell
	float TuneFill = 1.f;
	float TuneKey = 1.f;
	float TuneLamp = 1.f;
	float TuneBias = 0.f;
	float Clock = 0.f;
	EGloamBiome Biome = EGloamBiome::DrownedHalls;
	bool bGateShut = false;
	bool bHome = false;                         // the Mooring: open air, a moon, water all round
};
