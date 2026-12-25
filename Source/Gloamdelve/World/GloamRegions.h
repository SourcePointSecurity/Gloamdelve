// Bellglass Town and The Sleeper: the rules of both regions that need no world, and the air of the Sleeper, which carries whoever
// walks with it. What hurts stands in GloamRegionHazards, the rooms in GloamRegionRooms. Docs/DESIGN_REGIONS.md.
#pragma once

#include "GloamTypes.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamRegions.generated.h"

class AGloamCreature;
struct FGloamLayout;
enum class EGloamShape4 : uint8;

// The things to use in the eight rooms. At, Yaw: where it stands. Handle: where the hand reaches for it.
enum class EGloamRegionWork : uint8 { Carousel, ClockTower, PostTube, Orchestra, Heart, Harp, Ferry, DreamPool, Count };

struct FGloamRegionWork
{
	EGloamRegionWork Kind = EGloamRegionWork::Carousel;
	FVector At = FVector::ZeroVector;
	float Yaw = 0.f;
	FVector HandleAt = FVector::ZeroVector;
	float HandleReach = 190.f;
};

// The rails of a night tram: a straight run of open cells, from the middle of the first to the middle of the last.
struct FGloamRail
{
	FIntPoint First = FIntPoint(-1, -1);
	FIntPoint Last = FIntPoint(-1, -1);

	int32 Num() const { return FMath::Max(FMath::Abs(Last.X - First.X), FMath::Abs(Last.Y - First.Y)) + 1; }
	FIntPoint Step() const { return FIntPoint(FMath::Sign(Last.X - First.X), FMath::Sign(Last.Y - First.Y)); }
	bool Holds(const FIntPoint& C) const { return C.X >= FMath::Min(First.X, Last.X) && C.X <= FMath::Max(First.X, Last.X) && C.Y >= FMath::Min(First.Y, Last.Y) && C.Y <= FMath::Max(First.Y, Last.Y); }
};

enum class EGloamRegionHazard : uint8 { Tram, Leak, Gulp, Sour, Count };

namespace GloamRegions
{
	inline constexpr int32 From = 36;                   // the first floor on which a hero can meet them

	// ---- Night Tram
	inline constexpr float TramFirst = 11.f;            // seconds between two trams, by seed
	inline constexpr float TramLast = 16.f;
	inline constexpr float TramWarn = 1.4f;
	inline constexpr float TramSpeed = 1500.f;
	inline constexpr float TramHalf = 80.f;             // half the width of the coral band
	inline constexpr float TramHero = 2.2f;
	inline constexpr float TramFoe = 5.f;
	inline constexpr int32 RailLeast = 4;               // cells
	inline constexpr int32 RailMost = 12;
	// ---- Leak
	inline constexpr float LeakFirst = 7.f;
	inline constexpr float LeakLast = 10.f;
	inline constexpr float LeakWarn = 1.f;
	inline constexpr float LeakReach = 170.f;
	inline constexpr float LeakStands = 0.5f;
	inline constexpr float LeakShare = 1.4f;
	inline constexpr float PuddleSeconds = 8.f;
	// ---- Gulp
	inline constexpr float GulpFeels = 260.f;
	inline constexpr float GulpPull = 140.f;            // cm/s
	inline constexpr float GulpWarn = 1.6f;
	inline constexpr float GulpReach = 150.f;
	inline constexpr float GulpShare = 1.6f;
	inline constexpr float GulpFoe = 5.f;               // times the share of a hero
	inline constexpr float GulpRest = 6.f;
	inline constexpr float SpitWarn = 0.9f;             // a swallowed one is in the air this long, and its landing is shown
	inline constexpr float SpitReach = 100.f;
	// ---- Sour Spring
	inline constexpr float SourLeast = 60.f;
	inline constexpr float SourMost = 220.f;
	inline constexpr float SourGrows = 2.5f;
	inline constexpr float SourStays = 3.f;
	inline constexpr float SourShrinks = 1.5f;
	inline constexpr float SourRests = 5.f;
	inline constexpr float SourShare = 0.35f;
	inline constexpr float SourEvery = 0.5f;
	inline constexpr float SourSoft = 0.2f;             // of the armour
	inline constexpr float SourSeconds = 4.f;
	// ---- The Sleeper's breath
	inline constexpr float BreathEvery = 20.f;          // from one wind to the next: in, then out, then in again
	inline constexpr float BreathLasts = 3.f;
	inline constexpr float BreathCall = 1.f;            // the deep sound comes this long before
	inline constexpr float BreathShare = 0.12f;
	inline constexpr float BreathLight = 1.15f;

	bool IsNew(EGloamBiome Biome);                                  // one of the two
	// The region of a floor for this hero. Down to floor 35 the hero's own order; below that the road of the chart decides, and
	// without a road GloamRules::BiomeFor, in which both regions take their turn.
	EGloamBiome BiomeNow(const FGloamHeroSave& Hero, int32 Floor);
	FText ShapeLine(EGloamShape4 Shape);                            // under the name of the floor; empty for the old shapes
	const TCHAR* WorkName(EGloamRegionWork Kind);
	const TCHAR* HazardName(EGloamRegionHazard Kind);

	// Pure, and always the same for one layout. None in the arena, the harbour, or where no straight run is long enough.
	TArray<FGloamRail> Rails(const FGloamLayout& Layout);
	EGloamRegionHazard HazardAt(EGloamBiome Biome, int32 Seed, int32 Index);     // of the hazard cells, in their order
	float SourSize(float Clock);                                    // radius of the pool, seconds after it began to grow; 0 when it is gone

	float Breath(float Clock, bool bOut = false);                   // 1 in, -1 out, 0 still. Clock runs from 0 to BreathEvery
	float BreathPace(float Breath, const FVector& Velocity, const FVector& Along);
	float SourFactor(float Armour, int32 Floor);                    // how much harder a blow lands on armour that has gone soft

	bool IsClockwork(EGloamFoeKind Kind);                           // stands still when the tower strikes
	bool IsSmall(EGloamFoeKind Kind);                               // a gulp swallows it
	bool AllFair();                                                 // every warning above leaves half a second to look up

	// For AGloamCreature. 1 wherever neither region has a word in it.
	float Pace(const AGloamCreature& Who);
	float Softened(const AGloamCreature& Who);
}

// What hangs in the air for a while: the breath, the stroke of the clock tower, and who stood in a sour spring.
UCLASS()
class UGloamRegionAir : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamRegionAir* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void SlowFoes(float Share, float Seconds, float BossSeconds);
	void Sour(AGloamCreature& Who, float Seconds);
	void BreatheNow();                                              // for the console
	float PaceOf(const AGloamCreature& Who) const;
	float SoftOf(const AGloamCreature& Who) const;
	float BreathNow() const { return Now; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void Forget();
	void Drift(const FVector& Middle, float DeltaTime);
	void Blow(const FVector& Hero);         // tells the air of the floor, for shots, gas and fire
	void Carry(const FVector& Hero) const;  // what lies loose rolls along

	int32 KnownFloor = 0;
	int32 KnownSeed = 0;
	float Clock = 0.f;                      // of the breath
	float Now = 0.f;
	bool bOut = true;                       // the next breath goes the other way than this
	bool bBlows = false;                    // GloamAir has a wind of ours
	bool bCalled = false;
	bool bTold = false;                     // the hint has been shown in this session
	FVector Along = FVector::ForwardVector; // the way in; along the longer side of the floor
	float MoteLeft = 0.f;
	double SlowUntil = 0.0;                 // seconds of the world
	double SlowBossUntil = 0.0;
	float SlowShare = 0.f;
	TMap<TWeakObjectPtr<const AGloamCreature>, double> Soured;
};
