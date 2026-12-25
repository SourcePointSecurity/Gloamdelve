// The Salt Stair, 5-B3: the rules and the plan of a floor there, pure, without a world. What moves is AGloamSaltStair
// (GloamSaltStairLand.h).
//   Crust:  thin salt over brine. It cracks at the first step, sinks at the third, and a second lies between the mark and the hole.
//           Foes break it as well, large ones twice as fast, so a hero can lead them over it. When all of it has gone, every other
//           cell of the floor can still be walked to.
//   Ships:  one to three hulls out of five, open at both ends. Each has a thing of its own to use.
//   Finds:  under the crust, in mounds, in the hold of the bare ribs. Each kind once before any comes again.
//   Wind:   out of one of eight sides. A gust announces itself, then it swings the booms.
#pragma once

#include "GloamTypes.h"

struct FGloamLayout;

namespace GloamSaltStair
{
	// ---------------------------------------------------------------- The crust
	inline constexpr int32 Holds = 3;                   // steps; twice as many after a night of frost (GloamConditions::CrustHolds)
	inline constexpr float StepEvery = 150.f;           // cm walked on one cell count as another step
	inline constexpr float SinkWarn = 1.f;              // seconds between the mark and the hole
	inline constexpr float CellHalf = 200.f;
	inline constexpr float HoleHalf = 160.f;            // nobody walks there any more; a hand still reaches the middle
	inline constexpr float SinkHero = 0.8f;             // of a hazard's blow
	inline constexpr float SinkFoe = 2.2f;
	inline constexpr float SinkRoot = 1.5f;             // seconds a foe needs to climb out
	inline constexpr float CrustShare = 0.1f;           // of the room cells
	inline constexpr int32 LeastCrust = 5;
	inline constexpr int32 MostCrust = 40;
	inline constexpr int32 MostPatch = 5;
	inline constexpr int32 FromStart = 3;               // cells
	inline constexpr float LightBody = 30.f;            // a foe of this radius or less is too light for the crust
	int32 StepsOf(float BodyRadius, bool bHero);        // what one step of somebody counts for: 0, 1 or 2
	int32 HoldsNow(bool bFrost);

	// ---------------------------------------------------------------- The wind
	inline constexpr int32 Sides = 8;
	inline constexpr float GustFirst = 7.f;             // seconds between two gusts
	inline constexpr float GustLast = 15.f;
	inline constexpr float GustWarn = 1.5f;
	inline constexpr float GustSeconds = 3.5f;
	inline constexpr float CalmSeconds = 20.f;          // the bell of the ferry
	inline constexpr float HallShare = 0.5f;            // before a boss
	FVector WayOf(int32 Side);                          // where it blows to
	int32 SideOf(int32 Seed);                           // the floors of one road have different ones
	struct FWind { float Steady; float Gust; };         // cm a second
	FWind WindIn(FName Condition);

	// ---------------------------------------------------------------- The boom: a spar on a mast that a gust swings round once
	inline constexpr float BoomReach = 350.f;
	inline constexpr float BoomWarn = 1.35f;
	inline constexpr float BoomSwing = 0.6f;
	inline constexpr float BoomHero = 1.1f;
	inline constexpr float BoomFoe = 2.6f;
	inline constexpr float BoomPush = 900.f;

	// ---------------------------------------------------------------- The ships
	enum class EHull : uint8
	{
		Ribs,           // bare ribs, and something in the hold
		Ferry,          // its bell makes the wind hold its breath
		Netter,         // two nets that fall before bow and stern
		Tender,         // its chart shows whatever is buried on the floor
		Gunboat,        // three shots along the keel
		Count
	};
	struct FHull
	{
		EHull Hull;
		const TCHAR* Id;                                // for the console
		int32 Uses;                                     // 0: nothing to use
		float Rest;                                     // seconds between two uses
		uint8 Tall;                                     // sides away from the camera, one bit for each of the three cells from stern to bow
		uint8 Low;                                      // sides towards it, knee high
	};
	const FHull& Of(EHull Hull);
	FText HullName(EHull Hull);
	FText HullVerb(EHull Hull);
	FText HullLine(EHull Hull);                         // said once it has been used

	// What a hull is made of, besides its sides. X along the keel towards the bow, Y towards the tall side; the middle is 0.
	struct FHullPart
	{
		EHull Hull;
		const TCHAR* Mesh;
		float X;
		float Y;
		float Z;
		float Yaw;
		float Scale;
		float High;                                     // more than nothing: it sinks when it hides the hero
		float BlockX;                                   // cm, 0: nobody runs against it
		float BlockY;
		float BlockZ;
	};
	TConstArrayView<FHullPart> HullParts();

	inline constexpr float NetReach = 230.f;
	inline constexpr float NetWarn = 1.1f;
	inline constexpr float NetHolds = 4.f;
	inline constexpr float NetOut = 640.f;              // from the middle of the ship
	inline constexpr float ShotHalf = 75.f;
	inline constexpr float ShotLong = 1800.f;
	inline constexpr float ShotWarn = 1.2f;
	inline constexpr float ShotHero = 1.8f;
	inline constexpr float ShotFoe = 6.f;

	// ---------------------------------------------------------------- What lies buried
	enum class EFind : uint8 { SeaChest, Purse, SaltBlock, Medicine, Officer, Holdfast, Logbook, Calm, Powder, Bones, Count };
	struct FFindRow
	{
		EFind What;
		const char* Id;                                 // saved
		int32 Weight;
		int32 Pulls;                                    // presses until it is out
	};
	const FFindRow& Of(EFind What);
	FText FindName(EFind What);
	EFind FindOf(const char* Id);                       // Count for a word nobody knows
	FText LogLine(int32 Seed);
	inline constexpr float PowderReach = 230.f;
	inline constexpr float PowderWarn = 1.1f;
	inline constexpr float PowderHero = 1.4f;
	inline constexpr float PowderFoe = 5.f;
	inline constexpr float GripWarn = 1.2f;             // before somebody comes up who holds the other end
	inline constexpr float PullEvery = 0.35f;

	// ---------------------------------------------------------------- The rooms
	inline constexpr float FloodReach = 520.f;          // the sluice of the pans
	inline constexpr float FloodHolds = 2.5f;
	inline constexpr float FloodRest = 45.f;
	inline constexpr float BrakeRest = 9.f;             // of the mill
	inline constexpr int32 RigCranks = 4;
	inline constexpr float CrankEvery = 0.9f;

	bool AllFair();                                     // every warning above against 500 cm/s and half a second

	// ---------------------------------------------------------------- The plan of a floor
	struct FShip
	{
		EHull Hull = EHull::Ribs;
		FIntPoint Middle = FIntPoint(-1, -1);           // it lies on this cell and on both neighbours along the keel
		FIntPoint Along = FIntPoint(1, 0);              // (1, 0) or (0, 1)
		bool bTurned = false;                           // the bow points the other way

		FIntPoint Cell(int32 Index) const { return Middle + Along * Index; }          // -1, 0, 1; -2 and 2 are the cells before its ends
		FIntPoint KeelCell(int32 FromStern) const { return Cell(bTurned == (Along.X != 0) ? -FromStern : FromStern); }     // the same, but -1 is the stern
		FIntPoint TallWay() const { return FIntPoint(Along.Y, Along.X); }             // away from the camera
		bool Lies(const FIntPoint& C) const { return C == Middle || C == Cell(-1) || C == Cell(1); }
		FVector ToWorld(const FVector& Heart, const FVector& Local) const;            // of HullParts
		float YawOf(float Local) const;
	};
	struct FBuried
	{
		EFind What = EFind::Purse;
		FIntPoint Cell = FIntPoint(-1, -1);
		int32 Crust = INDEX_NONE;                       // under this piece of crust
		int32 Ship = INDEX_NONE;                        // in this hold; neither: a mound
		FIntPoint Rim = FIntPoint(-1, -1);              // firm ground beside it: that is where things fall
	};
	struct FPlan
	{
		int32 Seed = 0;
		int32 Side = 0;                                 // of the wind
		TArray<FShip> Ships;
		TArray<FIntPoint> Crust;
		TArray<FBuried> Buried;
		TArray<FIntPoint> Vanes;
		TArray<FIntPoint> VaneWalls;                    // the way to the wall beside each
	};
	struct FAsk
	{
		const FGloamLayout& Layout;
		int32 Seed = 0;
		const TSet<FIntPoint>& Taken;                   // no furniture there: nor anything of ours
		const TSet<FIntPoint>& KeepOpen;                // the way round something
		TArray<FIntPoint> Solid;                        // cells on which something stands for good
		int32 NoRoom = INDEX_NONE;                      // the room of the great sight
	};
	FPlan Make(const FAsk& Ask);                        // the same answer for the same question
	FString Check(const FAsk& Ask, const FPlan& Plan);  // empty: it keeps its promises

	// Builder's question for every tile: does the crust lie there? Then the land itself lays it. Set and forgotten by the land.
	bool OwnsTile(const FIntPoint& Cell);
	void SetTiles(const TArray<FIntPoint>& Cells);
}
