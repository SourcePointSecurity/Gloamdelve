// Round five, 5-A3: arriving without a stutter. The part that needs no world: what a region was seen to need, how much may be read
// ahead, which hatch is meant, from where everything on a floor is seen once, and the book of the longest pieces of work.
// World/GloamArrival.h does it.
#pragma once

#include "CoreMinimal.h"

namespace GloamArrivalRules
{
	// ---- Limits
	inline constexpr double HatchReach = 2000.0;        // cm: this near to a hatch the art behind it is read
	inline constexpr double HatchLeave = 3200.0;        // cm: so far away nobody means it any more
	inline constexpr float AwayMost = 60.f;             // seconds away until what was read ahead is let go
	inline constexpr int32 MostSteps = 12;              // cells to walk: a hatch behind the next wall is not near
	inline constexpr int32 AheadThings = 260;
	inline constexpr double AheadMb = 140.0;            // of shapes. Their pictures come in sizes that the engine keeps small until they are seen
	inline constexpr int32 HeldThings = 420;            // of the floor that is played
	inline constexpr double HeldMb = 240.0;
	inline constexpr double LeastFreeMb = 1200.0;       // memory that stays free for everybody else on this computer
	inline constexpr double LeastCommitMb = 1800.0;     // the same for what the system may still promise; the owner's PC runs out of that first
	inline constexpr double ReadyGoal = 2.5;            // seconds until a floor is ready
	inline constexpr float PictureGoal = 50.f;          // ms, the longest picture in the first minute
	inline constexpr float FirstMinute = 60.f;

	// Whether more may be read: free memory in MB, and what is held already.
	bool HasRoom(double FreeMb, double CommitMb, double Mb, int32 Things, bool bAhead);

	// ---- What a region needs: Saved/Gloam/Arrivals.txt. Learned from the floors themselves, so new art needs no list.
	inline constexpr int32 AgeMost = 12;                // visits of a region without a thing, until it is forgotten
	inline constexpr int32 RowsPerPlace = 260;
	inline constexpr int32 RowsMost = 9000;

	struct FNeed
	{
		FName Place;                                    // the name of the region, or Mooring
		int32 Level = 0;                                // of the picture: rich and simple shapes are other files
		int32 Age = 0;                                  // visits since it was seen last
		FName Package;
	};
	bool IsOurs(const FString& Package);
	bool ReadNeed(const FString& Line, FNeed& Out);     // false for a line that makes no sense
	FString WriteNeed(const FNeed& Need);
	// One more visit of the place: what was seen is young again, the rest grows older, and the oldest are left out.
	void Learn(TArray<FNeed>& Book, FName Place, int32 Level, const TSet<FName>& Seen);
	// Rows of places the book knows nothing about, at a picture level, are taken over from another one.
	void AddUnknown(TArray<FNeed>& Book, const TArray<FNeed>& Other);
	// The youngest first; equals by name, so that the order never depends on the file.
	TArray<FName> Known(const TArray<FNeed>& Book, FName Place, int32 Level, int32 Most);

	// ---- Which hatch is meant
	struct FDoor
	{
		double Far = 0.0;                               // cm
		int32 Steps = MAX_int32;                        // cells to walk
		FName Place;                                    // behind it
	};
	// INDEX_NONE: none is near. The place that is being read already stays until another hatch is clearly nearer.
	int32 PickDoor(TConstArrayView<FDoor> Doors, FName Now);

	// ---- Everything seen once
	struct FStood
	{
		uint32 Key = 0;                                 // a shape and how it is drawn
		FVector2D At = FVector2D::ZeroVector;
	};
	// Few places from which every key that is not in Seen yet lies within Reach. Seen grows by what they show.
	TArray<FVector2D> PickViews(const TArray<FStood>& Things, double Reach, int32 Most, TSet<uint32>& Seen);
}

// The longest pieces of work, by name. No allocation: names are literals that live as long as the program.
class FGloamWorkBook
{
public:
	struct FRow
	{
		const ANSICHAR* Name = nullptr;
		int32 Count = 0;
		double Sum = 0.0;                               // ms
		double Worst = 0.0;
	};
	static constexpr int32 Room = 64;

	void Add(const ANSICHAR* Name, double Ms, bool bPlay);
	void BeginFrame() { Top = nullptr; TopMs = 0.0; }
	void Reset();
	TArray<FRow> Longest(bool bPlay, int32 Most) const;  // for the report
	const ANSICHAR* TopName() const { return Top; }      // the longest of this frame, null for none
	double TopTime() const { return TopMs; }

private:
	FRow Rows[2][Room];
	const ANSICHAR* Top = nullptr;
	double TopMs = 0.0;
};
