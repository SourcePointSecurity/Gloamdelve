// How a room is met: what its foes were doing before the hero came (5-E4). Pure: which ways there are, and where everybody stands for
// each. Shares and the rooms they fit are in GloamRecipes; signs, walking and waking are in GloamMeetings. Groups, leaders and the number
// of foes stay as the floor has rolled them.
//
// A new way gets a row in GloamRecipes, a row here, and a case in Place if it stands in no known figure.
#pragma once

#include "GloamTypes.h"

struct FGloamLayout;
class FGloamFlowGrid;

enum class EGloamMeetFigure : uint8
{
	Scattered,      // each where the floor has put it, a little closer together
	Busy,           // at the walls and the furniture, backs to the room
	Ring,           // around a point, looking at it
	Watch,          // around a point, looking away from it
	Lines,          // two sides that face each other
	Corners,        // beside the doors, out of sight from there
	File,           // one behind the other, along a way through three rooms
	Chase           // small ones in front, the largest behind them
};

struct FGloamMeetRow
{
	const TCHAR* Id;
	EGloamMeetFigure Figure;
	float Wake;             // multiplies the distance at which they notice the hero
	float Pace;             // share of their walking speed, for those that walk
	float SignEvery;        // seconds; every way shows something to who looks
	float Health;           // share of full health they start with: those that quarrel have been at it for a while
};

struct FGloamMeetFoe
{
	int32 Index = INDEX_NONE;                   // the caller's
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	FVector At = FVector::ZeroVector;
	float Cost = 1.f;
	float Radius = 34.f;
	bool bStays = false;                        // elites and members of a group: they keep their kind
};

struct FGloamMeetPost
{
	int32 Foe = INDEX_NONE;                     // FGloamMeetFoe::Index
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f;
	int32 Side = 0;                             // of a quarrel; 1 for the hunter of a chase
	float Lag = 0.f;                            // cm behind the first, on the way
};

struct FGloamMeeting
{
	FName Id;                                   // as it was done, which may be another one than was wished
	int32 Room = INDEX_NONE;
	FVector Heart = FVector::ZeroVector;
	TArray<FGloamMeetPost> Posts;
	TArray<FVector> Way;                        // corners of the way through the rooms
	float Length = 0.f;
};

namespace GloamMeetRules
{
	inline constexpr float LongestWay = 9000.f;             // cm, one way
	inline constexpr float FileGap = 150.f;
	inline constexpr float HunterGap = 700.f;               // behind the last of those that flee
	inline constexpr float SafeFromStart = 1700.f;          // nobody is put, and nobody walks, closer to the start than this
	inline constexpr float WaitersWarn = 0.9f;              // seconds from the first move of somebody who lay in wait to his first step

	const TArray<FGloamMeetRow>& Rows();
	const FGloamMeetRow* Find(FName Id);

	// Where everybody of one room stands. Nobody is added or taken away. A way that does not fit (a quarrel of one, a patrol with no
	// second room) becomes one that does: Watch for few, else Asleep. False only for a room without foes.
	bool Place(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FGloamFlowGrid& Grid, int32 Room, FName Wish,
		const TArray<FGloamMeetFoe>& Foes, FRandomStream& Dice, FGloamMeeting& Out);

	// For a quarrel both sides have to be there. When a room holds one kind only, some of its foes are exchanged for as many of another
	// kind and about the same cost out of All, so the floor as a whole keeps what it has rolled. Returns pairs of FGloamMeetFoe::Index.
	// In the same way a chase gets its hunter when nobody in the room is larger than the rest.
	TArray<TPair<int32, int32>> Mix(EGloamMeetFigure Figure, const TArray<FGloamMeetFoe>& Here, const TArray<FGloamMeetFoe>& All);
	inline constexpr float Larger = 1.25f;                  // times the cost of the next, for what others run from

	// Where somebody is who has gone this far, to and fro.
	FVector Along(const FGloamMeeting& Meeting, float Gone, float& OutYaw, bool bBackAgain);
}
