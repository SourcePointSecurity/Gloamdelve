// The six trades (6-B1): locks, salvaging, fieldcraft, listening, bargaining, wayfinding. A floor has two to four places where
// one of them helps. A trade is learned by using it and is never needed to reach the hatch.
//
// These are the rules and the table of the thirty kinds of places: no world, no actors, so a console program can run them.
// World/GloamTradePlaces puts the places on the floor and does what they do.
#pragma once

#include "CoreMinimal.h"
#include "GloamTradesSave.h"
#include "Rules/GloamBiomeMask.h"

struct FGloamLayout;

namespace GloamTrades
{
	// Saved. Never rename.
	inline const FName Locks(TEXT("Locks"));
	inline const FName Salvaging(TEXT("Salvaging"));
	inline const FName Fieldcraft(TEXT("Fieldcraft"));
	inline const FName Listening(TEXT("Listening"));
	inline const FName Bargaining(TEXT("Bargaining"));
	inline const FName Wayfinding(TEXT("Wayfinding"));

	struct FTrade
	{
		FName Id;
		FText Name;
		FText Line;                                     // what it is for
		FText At1, At3, At5;                            // what these grades bring
	};
	const TArray<FTrade>& All();                        // six
	const FTrade* Find(FName Id);

	// ---- Learning.
	inline constexpr int32 TopGrade = 5;
	inline constexpr int32 TopOfOthers = 3;
	inline constexpr int32 GradePoints[TopGrade + 1] = { 0, 10, 30, 70, 140, 260 };
	inline constexpr int32 StartOfOwn = 10;             // points an own trade begins with: grade 1
	inline constexpr int32 MostAside = 2;               // points a floor gives beside its places, for each trade

	bool IsOwn(const FGloamTradesSave& Save, FName Trade);
	int32 PointsOf(const FGloamTradesSave& Save, FName Trade);
	int32 CapOf(const FGloamTradesSave& Save, FName Trade);          // 5 or 3
	int32 GradeOf(const FGloamTradesSave& Save, FName Trade);
	int32 NextAt(const FGloamTradesSave& Save, FName Trade);         // points of the next grade; 0: there is none
	// Returns the new grade when one was reached, else 0. A hero who has fewer than two trades of his own makes the first ones
	// his own that he brings to grade 3: so old heroes and people from nowhere in particular find theirs by playing.
	int32 Learn(FGloamTradesSave& Save, FName Trade, int32 Points);
	int32 LearnAside(FGloamTradesSave& Save, FName Trade, int32 FloorSeed);       // one point, as long as the floor has some left
	// For the origins (6-A1), when a hero is made. None leaves that place open. bQuick: all trades a quarter faster.
	void SetOwn(FGloamTradesSave& Save, FName First, FName Second, bool bQuick);
	// The origin gives its trades, once: a new hero on his first floor, an older one when he finds out where he comes from. What an
	// older one has learned beyond grade 3 in a trade that is no longer his own goes to the first of the new ones. False: done before.
	bool Born(FGloamTradesSave& Save, FName Origin, const TArray<FName>& Trades, bool bQuick);

	// ---- The places.
	enum class EStand : uint8
	{
		Wall,                                           // leans on a wall
		Free,                                           // stands in a room, with open ground round it
		Crack,                                          // before the wall of a hidden room
		Rope                                            // two ends in two rooms
	};
	struct FKind
	{
		FName Id;                                       // saved. Never rename
		FName Trade;
		int32 Grade = 0;                                // that it needs
		int32 Points = 1;                               // 1 to 3
		float Seconds = 1.f;                            // to be held; with a lock the hands decide
		bool bLock = false;                             // it is opened by feel, see GloamLockFeel.h
		bool bAlarm = false;                            // three misses wake a group. Else the lock jams
		EStand Stand = EStand::Wall;
		FText Name;
		FText Verb;                                     // on the button
		FText Gives;                                    // the price and the gain, before he touches it
		FName Mesh;                                     // of today's lists; its own art is asked for in Join/r6-trades.md
		FVector Scale = FVector(1.f, 1.f, 1.f);
		FGloamBiomeMask Likes = 0;                               // regions where it comes twice as often, one bit for each EGloamBiome
	};
	const TArray<FKind>& Kinds();                       // thirty
	const FKind* FindKind(FName Id);
	bool MayWork(const FGloamTradesSave& Save, const FKind& Kind);

	// What a floor can hold at all.
	struct FGround
	{
		int32 Floor = 1;
		int32 Seed = 0;
		int32 Biome = 0;                                // EGloamBiome
		bool bBoss = false;
		bool bSecret = false;                           // it has a hidden room
		bool bWide = true;                              // two rooms far enough apart for a rope
	};
	int32 HowMany(const FGround& Ground);               // 2 to 4; about fifteen in a descent, one on the floor of a boss
	// Which ones. At most one of them is more than the hero can do today, at most two are of one trade, and what he met on the last
	// floors stays away. The same seed and save always give the same.
	TArray<FName> Deal(const FGround& Ground, const FGloamTradesSave& Save);
	// The same, and written down. A floor that was dealt already keeps its places. True when it is a new one.
	bool Arrive(FGloamTradesSave& Save, const FGround& Ground);

	struct FSpot
	{
		FName Kind;
		FIntPoint Cell = FIntPoint(-1, -1);
		FIntPoint Wall = FIntPoint(0, 0);               // towards the wall it leans on; 0,0 when it stands free
		FIntPoint Other = FIntPoint(-1, -1);            // the far end of a rope
		FIntPoint OtherWall = FIntPoint(0, 0);
		int32 Secret = INDEX_NONE;                      // of a crack
		bool IsValid() const { return Cell.X >= 0; }
	};
	// Where they stand, one for each kind in the same order; a kind that finds no place has none. Avoid: cells of others, and
	// rooms behind a lock when Far is asked for (a rope must not lead past a lock). Never on a cell that closes a way: walls and
	// corners only.
	TArray<FSpot> Lay(const FGloamLayout& Layout, const TArray<FName>& Which, int32 Seed, const TSet<FIntPoint>& Avoid, const TSet<FIntPoint>& Locked);
	bool HasFarRooms(const FGloamLayout& Layout, const TSet<FIntPoint>& Locked);

	// ---- What a trade changes elsewhere, one line each.
	float PriceShare(const FGloamTradesSave& Save);     // 1, 0.95, 0.93, 0.90, 0.88, 0.85
	int32 MoreHatches(const FGloamTradesSave& Save);    // Wayfinding 5: one
	int32 MoreAnswers(const FGloamTradesSave& Save);    // in talks, Listening 3: one (6-C)
	bool SeesCracks(const FGloamTradesSave& Save);      // Wayfinding 1: cracked walls show on the map when their room was seen
}
