// The Sleeper, round five: four parts of one body (throat, ribs, belly, gills), a noise bar that wakes it up to the point where it
// turns over, gill slits that open meanwhile, warm springs, and the choice to stroke it back to sleep or to wake it on purpose.
//
// What stands here is pure: the plan of a floor comes from its number, the noise from what is told. The body that lies on the floor
// is AGloamSleeperBody (GloamSleeperBody.h). The breath itself stays where it was, in UGloamRegionAir; it asks here how strong it is.
#pragma once

#include "GloamTypes.h"

class AGloamGameMode;
struct FGloamLayout;

namespace GloamSleeper
{
	enum class EPart : uint8 { Throat, Ribs, Belly, Gills, Count };

	// What somebody did. The numbers stand in NoiseOf.
	enum class ENoise : uint8 { Barrel, Crate, Urn, Sac, Burst, Elite, Horn, EyeStruck, KnotStruck, Count };

	// ---- Breath.
	inline constexpr float BreathPush = 260.f;          // cm a second, for loose things, gas and shots. Whoever walks feels only GloamRegions::BreathShare
	inline constexpr float BreathCarries = 220.f;       // cm a loose thing rolls with one breath

	// ---- Noise.
	inline constexpr float NoiseFull = 100.f;
	inline constexpr float NoiseFades = 2.f;            // a second
	inline constexpr float BurstEvery = 0.8f;           // seconds: one skill with ten small blows is one burst
	inline constexpr float BurstReach = 150.f;          // cm: smaller blows nobody hears
	inline constexpr float QuietAfter = 12.f;           // seconds after a turn in which it hears nothing
	inline constexpr float NoiseShown = 15.f;           // below that the bar would only be in the way
	inline constexpr float NoiseUrgent = 50.f;          // from here on it goes before the bar of an event
	inline constexpr float EyeSoothes = 45.f;
	inline constexpr float KnotSoothes = 25.f;
	inline constexpr float SootheRest = 25.f;           // seconds until the same place helps again
	inline constexpr float SootheCalm = 8.f;            // seconds in which every noise counts half

	// ---- Turning over.
	inline constexpr float TurnWarn = 1.5f;
	inline constexpr float TurnSlide = 2.5f;
	inline constexpr float TurnSpeed = 260.f;           // cm a second at most; the slowest hero walks 500 against it
	inline constexpr float TurnRamp = 0.35f;            // seconds to swell and to die away
	inline constexpr float TurnReach = 2600.f;          // from the hero
	inline constexpr float HoldReach = 180.f;           // from the middle of a rib arch or another great thing: here one holds on
	inline constexpr float CrashShare = 1.1f;           // of a hazard's blow, for a foe that is thrown against a wall
	inline constexpr float WakesNear = 1500.f;          // sleepers this near wake up afterwards
	inline constexpr int32 MostWakeGifts = 2;           // the first turns shake something loose; after that it is only noise

	// ---- Gill slits. Shut they are a seam one walks over.
	inline constexpr float SlitLong = 700.f;
	inline constexpr float SlitHalf = 70.f;             // half the width while it is open
	inline constexpr float SlitElite = 0.35f;           // of the whole health of an elite; smaller ones fall in
	inline constexpr float SlitHero = 1.6f;             // of a hazard's blow, once for each turn

	// ---- Warm springs.
	inline constexpr float SpringWarn = 1.f;
	inline constexpr float SpringReach = 170.f;
	inline constexpr float SpringShare = 1.1f;
	inline constexpr float SpringFirst = 9.f;           // seconds of rest, by dice
	inline constexpr float SpringLast = 15.f;
	inline constexpr float SpringPool = 6.f;            // seconds the warm water stays
	inline constexpr float SpringPoolReach = 150.f;
	inline constexpr float SpringHeals = 0.015f;        // of the whole health, a second
	inline constexpr int32 SpringGives = 2;             // times; after that the water is only warm, or one would stand there all evening

	const TCHAR* PartName(EPart Part);                  // for the console
	FText PartTitle(EPart Part);
	FText PartHint(EPart Part);
	float WindShare(EPart Part);                        // of the breath: strongest in the throat
	float NoiseShare(EPart Part);                       // bones carry it further
	int32 WallKind(EPart Part, FName Simple);           // 1 to 3: which version of a wall, pillar or floor grows here; 0: any

	float NoiseOf(ENoise What);
	float SlideAt(float Clock);                         // 0 to 1, seconds after the warning ended
	float SlideWay();                                   // cm a thing without feet comes along in one turn
	bool AllFair();

	// The bar. No world: the body feeds it, the tests as well.
	struct FNoise
	{
		float Level = 0.f;
		float Deaf = 0.f;                               // seconds in which nothing is heard
		float Calm = 0.f;                               // seconds in which everything counts half
		float BurstLeft = 0.f;
		bool Hear(ENoise What, float Share);            // Share: of the part and the state. True: that was one too many, turn over
		void Soothe(float By);
		void Tick(float DeltaTime);
		void Turned();
		void Repair();                                  // after reading: whatever stood there, it is a level now
	};

	// ---- The plan of a floor.
	enum class EPiece : uint8 { Gate, Curtain, Arch, Stairs, Cart, Tower, Pearls, Knot, Pods, Eye, Count };

	struct FPiece
	{
		EPiece Kind = EPiece::Arch;
		FIntPoint Cell = FIntPoint(-1, -1);
		float Yaw = 0.f;
	};

	struct FSlit
	{
		FIntPoint Cells[2] = { FIntPoint(-1, -1), FIntPoint(-1, -1) };      // side by side, across the way things slide
		bool bAlongY = false;                           // the long side
	};

	struct FPlan
	{
		int32 Seed = 0;
		int32 Width = 0;
		int32 Height = 0;
		TArray<EPart> Rooms;                            // by room
		TArray<uint8> Cells;                            // by cell; EPart::Count where nothing is open
		TArray<EPart, TInlineAllocator<4>> Order;       // from the start inwards
		TArray<FPiece> Pieces;
		TArray<FSlit> Slits;
		TArray<FIntPoint> Springs;
		bool bAlongX = true;                            // it turns along this axis, one way and then the other
		int32 FirstWay = 1;                             // or -1

		bool IsOn() const { return Rooms.Num() > 0; }
		EPart At(const FIntPoint& Cell) const;          // the cell or one beside it; Count when there is none
		FVector WayOf(int32 Turn) const;                // of the turn with this number, from 0
		int32 Count(EPiece Kind) const;
	};

	// Where others have settled already, besides what the layout says itself.
	struct FOthers
	{
		TArray<FIntPoint> Cells;                        // the fire, the door of a side delve, keys
		TArray<int32> Rooms;                            // with a room piece, a machine at work, the great sight, or a fire
		TArray<int32> Middles;                          // of these: only the middle is taken, beside it there may be ground to spare
	};

	// After doors and recipes are dealt, so that the sets of the rooms are final. The same floor always gives the same plan; an empty
	// one for boss floors, journeys and every other region.
	FPlan Make(const FGloamLayout& Layout, const FGloamFloorInfo& Info, const FOthers& Others = FOthers());
	bool IsGreat(EPiece Kind);                          // fills its cell: nobody walks there
	bool Spans(EPiece Kind);                            // stands across a way, with 220 cm to walk through
	FIntPoint FrontOf(const FPiece& Piece);             // the cell a great thing looks at: there one stands to reach it
	void AddCells(const FPlan& Plan, TArray<FIntPoint>& Out);              // where no furniture may stand
	FString Check(const FGloamLayout& Layout, const FPlan& Plan);          // empty when it keeps its promises

	// ---- Told and asked by others: one line each. All are free of cost on every other floor.
	void Heard(const UObject* WorldContext, ENoise What, const FVector& At);
	void ThingBroke(const UObject* WorldContext, const FVector& At, int32 Breakable, bool bOpened, bool bEmpty);     // EGloamBreakable
	void BlowLanded(const UObject* WorldContext, const FVector& At, float Reach, const FGloamHit& Hit);
	int32 Struck(const UObject* WorldContext, const FVector& From, const FVector& To, float Reach);                 // a blow of the hero's side
	int32 KindAt(FName Simple, const FVector& At, int32 Usual);            // for the builder: which version of a wall stands here
	float WindAt(const FVector& At);                    // for the breath: share of the part he stands in, 1 without a plan
	const FPlan& Now();                                 // of the floor that is loaded
	void SetNow(FPlan&& Plan);                          // for the part of the floor and the tests only
}
