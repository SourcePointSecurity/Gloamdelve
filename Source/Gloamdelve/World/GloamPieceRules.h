// The twenty-four room pieces of round five: their numbers, their footprint in a room, and the clock that every one of them runs by.
// Pure: no world, no actors. What they look like and what they do to a body is in GloamRoomPieces.
//
// A piece is known by its name, in the recipes, in a save and at the console. A new one gets a row here, a row in GloamRecipes and a
// case in GloamRoomPieces.
#pragma once

#include "GloamTypes.h"

namespace GloamSetPieces { struct FScene; }
struct FGloamSetPlan;

enum class EGloamPieceShape : uint8
{
	None,           // strikes nobody by itself
	Circle,         // Reach around a point
	Line,           // Reach to both sides of a line
	Spots           // circles of Reach one after the other
};

struct FGloamPieceRow
{
	const TCHAR* Id;
	EGloamPieceShape Shape;
	// The clock, in seconds. Warn: from the hand to the blow. Act: how long it lasts. Rest: until it can be used again.
	float Warn;
	float Act;
	float Rest;
	int32 Uses;                   // 0: as often as one likes
	// The blow. Shares of a weapon blow, as in GloamSetPieces: foes have far more health than the hero deals with, so they get more.
	float FoeShare;
	float HeroShare;
	float Reach;                  // cm
	float Length;                 // cm; the longest, a small room makes it shorter
	float Push;                   // cm/s
	EGloamElement Element;
	bool bStrikes;                // a push, fall or pour: 2 to 4 times the weapon, with 1.0 to 1.5 s of warning
	// What stands there.
	const TCHAR* Mesh;            // used now
	const TCHAR* Wanted;          // to be made, see Tables/room_piece_meshes.txt; it takes the place of the one before when it is there
	FVector Size;                 // of the body that blocks; zero: nothing does
};

// Where one stands in a room, and everything about the room that it needs to know later.
struct FGloamPieceWork
{
	FName Id;
	int32 Number = 0;                       // counts through the floor: what a save remembers it by
	int32 Room = INDEX_NONE;
	FVector At = FVector::ZeroVector;       // the body
	float Yaw = 0.f;
	FVector To = FVector::ZeroVector;       // where a line ends, a load swings to, a kite lands
	FVector HandleAt = FVector::ZeroVector;
	float HandleYaw = 0.f;
	bool bHandle = false;
	float Reach = 0.f;                      // cm; that of the row, made smaller by a small room
	TArray<FVector> Spots;                  // pans, weights, figures, candles, cells of water
	FIntPoint Cell = FIntPoint(-1, -1);     // the crossing that goes
};

enum class EGloamPieceState : uint8 { Ready, Warned, Acting, Resting, Spent };

// What happened in one step of the clock.
namespace GloamPieceEvent { enum EBits : uint8 { None = 0, Warns = 1, Strikes = 2, Ends = 4, IsBack = 8 }; }

struct FGloamPieceClock
{
	EGloamPieceState State = EGloamPieceState::Ready;
	float Clock = 0.f;                      // in this state
	int32 Used = 0;

	bool IsReady() const { return State == EGloamPieceState::Ready; }
	bool Start(const FGloamPieceRow& Row);                      // false when it is busy or used up
	uint8 Step(const FGloamPieceRow& Row, float DeltaTime);     // GloamPieceEvent bits; a long frame skips nothing
};

namespace GloamPieceRules
{
	inline constexpr int32 Count = 24;
	inline constexpr float WalkSpeed = 500.f;                   // the same promise as GloamFair: the slowest hero, half a second to look up
	inline constexpr float LookUp = 0.5f;
	inline constexpr float HeroRadius = 32.f;

	const TArray<FGloamPieceRow>& Rows();
	const FGloamPieceRow* Find(FName Id);
	// Seconds the slowest hero needs from the worst place to be out of it.
	float NeedsWarning(const FGloamPieceRow& Row, float Reach);
	// Open for 20 s in each minute, by the floor's number, so that two on one floor do not open together.
	bool IsFlowerOpen(int32 Number, float FloorSeconds);
	inline constexpr float FlowerMinute = 60.f;
	inline constexpr float FlowerOpen = 20.f;
	inline constexpr float NetHolds = 3.f;
	inline constexpr float EchoShare = 0.2f;
	inline constexpr float EchoAfter = 0.7f;
	inline constexpr float EchoReach = 260.f;                   // around the middle of the dome
	inline constexpr float Current = 120.f;                     // cm/s, of water that rises or runs off
	inline constexpr float HeapSlow = 0.45f;                    // of the way walked, in a heap of grain
	inline constexpr int32 Candles = 5;

	// Lays the piece out in its room. Things that only stand there go to Out, which the builder places; the piece itself goes to Works.
	// False, with the ground untouched, when the room has no place for it: then the room is dressed as one without a middle.
	bool Dress(GloamSetPieces::FScene& Scene, int32 Room, FName Id, FGloamSetPlan& Out, TArray<FGloamPieceWork>& Works);
}
