// One very large thing on each floor from the third on, to steer by and to remember the floor by (5-E5). Pure: which there are, and in
// which room and where one stands. The actor is in GloamGreatSights. Not to be taken for GloamLandmark: that is the one thing of a
// region, in the dark behind a wall; this stands in the middle of a room and is another one on each floor.
#pragma once

#include "GloamTypes.h"

struct FGloamLayout;
struct FGloamRoomRecipe;
namespace GloamSetPieces { struct FScene; }

struct FGloamSightRow
{
	const TCHAR* Id;
	const TCHAR* Mesh;          // used now
	const TCHAR* Wanted;        // to be made, see Tables/room_piece_meshes.txt
	float Scale;                // of the stand-in, so that it is three times as large as what else stands in rooms
	FVector Foot;               // cm, what blocks; zero for one that hangs
	float High;                 // cm, the top above the floor
	float Hangs;                // cm, the height its underside hangs at; 0: it stands
	FGloamBiomeMask Regions;             // one bit per EGloamBiome, three or more
	FLinearColor Light;
};

struct FGloamSightWork
{
	FName Id;                   // None: there is none on this floor
	int32 Room = INDEX_NONE;
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f;
};

namespace GloamSightRules
{
	inline constexpr int32 FromFloor = 3;
	inline constexpr int32 RoomCells = 5;           // the room has to hold a square of this many cells each way
	inline constexpr float LightReach = 3200.f;     // its own room and the one behind the next wall

	const TArray<FGloamSightRow>& Rows();
	const FGloamSightRow* Find(FName Id);
	bool LivesIn(const FGloamSightRow& Row, EGloamBiome Biome);
	// What this number shows, before anything is laid out. For the book against repeats.
	FName Preview(int32 Seed, EGloamBiome Biome, int32 Floor);

	// After GloamRecipes::Deal: chooses the room and clears its middle. False when no room of the floor is large enough.
	bool Pick(FGloamLayout& Layout, EGloamBiome Biome, TArray<FGloamRoomRecipe>& Recipes, FGloamSightWork& Out, int32 KeepRoom = INDEX_NONE, FName Forced = NAME_None);
	// Before the rooms are dressed: takes the ground. False when it cannot stand there; then the floor has none.
	bool Dress(GloamSetPieces::FScene& Scene, FGloamSightWork& Work);
}
