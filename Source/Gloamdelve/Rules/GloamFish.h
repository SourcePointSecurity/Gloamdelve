// Fishing (5-G6): thirty kinds of fish, what bites in which pool, and the line that must not break. A pool has three catches.
// What each of them is stands fast from the first look: it is thrown from the number of the floor, so loading again rolls nothing anew.
// Only the hour and the weather can still change what bites. One kind in each pool lives in no other pool of the same five floors.
//
// Pure: no world, no actors. The pool itself is World/GloamFishing, its leaf in the travel book Ui/GloamFishPage.
#pragma once

#include "GloamTypes.h"

namespace GloamFish
{
	inline constexpr int32 NumKinds = 30;
	inline constexpr int32 CatchesEach = 3;             // in a pool
	inline constexpr int32 OddOneIn = 12;               // casts that bring up something else
	inline constexpr FGloamBiomeMask Sea = FGloamBiomeMask::Bit(127);             // the water outside the harbour, as a region
	inline constexpr float MostWeight = 60.f;           // kg; nothing here is heavier

	struct FKind
	{
		FName Id;                                       // saved: never rename
		FText Name;
		FText Words;
		FGloamBiomeMask Regions = 0;                             // bits of EGloamBiome, and Sea
		uint32 Watches = 0;                             // bits of EGloamWatch
		uint32 Weathers = 0;                            // bits of EGloamWeather
		float Often = 1.f;                              // weight among those that may bite
		float Least = 0.1f;                             // kg
		float Most = 1.f;
		float Fight = 0.1f;                             // 0 a leaf, 1 a barrel in a storm
		uint32 Draws = 0;                               // bits of GloamWildRules::EDraw: whom it brings as bait, besides all that eat meat
		FName Food;                                     // what the kitchen of round six calls it
		FLinearColor Colour = FLinearColor::White;
		float Long = 1.f;                               // of the body, against the common fish
	};
	const TArray<FKind>& Kinds();                       // the order is not saved, but the decks are dealt from it: new kinds go to the end
	const FKind* Find(FName Id);

	struct FPlace
	{
		bool bHarbour = false;
		EGloamBiome Biome = EGloamBiome::DrownedHalls;
		EGloamWatch Watch = EGloamWatch::Still;
		EGloamWeather Weather = EGloamWeather::None;
		int32 Seed = 0;                                 // of the floor; at the harbour SeedOfHarbour
		int32 HeroSeed = 0;
		int32 Floor = 1;
	};
	FGloamBiomeMask RegionBit(const FPlace& Place);
	int32 SeedOfHarbour(int32 HeroSeed, int32 FloorVisits);

	// The kind that only this pool has, among the five floors of a road. None at the harbour and on a floor with a boss.
	FName OwnOf(int32 HeroSeed, int32 Floor);
	bool Bites(const FKind& Kind, const FPlace& Place);
	// Whoever may bite now, without the fish that belong to the pools of this road. Never empty: weather is forgotten first, then the hour.
	TArray<const FKind*> BitesAt(const FPlace& Place);

	enum class EOdd : uint8 { None, Lens, Chest, Eel, Purse };
	struct FCatch
	{
		EOdd Odd = EOdd::None;
		FName Fish;                                     // None with something odd
		float Weight = 0.f;                             // kg
		float Wait = 4.f;                               // seconds until the bite
		int32 Nibbles = 1;                              // before it
		float Fight = 0.2f;
		FVector2D Stir = FVector2D::ZeroVector;         // where something moves, -1..1 of the pool: a cast near it does not wait long
		bool bOwn = false;                              // the pool's own kind
	};
	FCatch CatchOf(const FPlace& Place, int32 Index);
	float FightOf(const FKind& Kind, float Weight);
	float WaitFor(const FCatch& Catch, const FVector2D& Cast);     // Cast: -1..1 of the pool

	// ---- The line. Pull until it hums, let go until it is quiet. When the fish runs, let it.
	class FLine
	{
	public:
		enum class ETell : uint8 { Nothing, RunSoon, Run, Snapped, Slipped, Landed };

		static constexpr float Hums = 0.7f;             // strain from which one hears and feels it
		static constexpr float MostRise = 0.5f;         // strain a second at the very worst, so the hum lasts 0.6 s before the line parts
		static constexpr float Eases = 0.75f;
		static constexpr float RunWarning = 0.6f;       // seconds before a run
		static constexpr float SlackSeconds = 6.f;      // a line that hangs that long lets the fish go

		void Begin(float InFight, int32 Seed);
		ETell Step(float DeltaTime, bool bPull);
		float Strain() const { return Pull; }           // 0 to 1
		float Far() const { return Away; }              // 1 to 0, at 0 it lies on the shore
		bool Runs() const { return RunLeft > 0.f; }
		bool IsHumming() const { return Pull >= Hums; }

	private:
		FRandomStream Dice;
		float Fight = 0.f;
		float Pull = 0.f;
		float Away = 1.f;
		float Slack = 0.f;
		float RunIn = 3.f;
		float RunLeft = 0.f;
		bool bWarned = false;
	};

	// ---- The save.
	struct FNews { bool bNew = false; bool bBest = false; };
	FNews Note(FGloamBelowSave& Save, FName Fish, float Weight);
	int32 LeftAtHarbour(const FGloamHeroSave& Hero);     // three for every floor he has walked
	void UseAtHarbour(FGloamHeroSave& Hero);
	int32 Known(const FGloamBelowSave& Save);           // kinds caught at least once
	void Repair(FGloamBelowSave& Save);                 // the two numbers of the harbour pool; from GloamBelow::Repair

	// ---- The wall at the museum. All heroes hang their fish on it.
	inline constexpr float LuckEach = 0.001f;           // each kind that hangs there, within the cap of GloamHarbour
	bool MayHang(const FGloamHeroSave& Hero, const TMap<FName, float>& Wall, FName Fish);
	int32 Hang(FGloamHeroSave& Hero, TMap<FName, float>& Wall);        // every held kind the wall lacks: one fish of each
	void RepairWall(TMap<FName, float>& Wall);
	float LuckOf(const TMap<FName, float>& Wall);

	FText WeightWords(float Weight);
	FText PlaceWords(const FKind& Kind);                // "Kelp Gardens, the sea"
	FText TimeWords(const FKind& Kind);                 // "The Dark Watch, in fog"; empty: always
}
