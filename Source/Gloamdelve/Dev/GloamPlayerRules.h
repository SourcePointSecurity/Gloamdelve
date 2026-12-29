// The plain rules of the player that plays by itself (Dev/GloamPlayer): what was asked for on the command line, when somebody is
// stuck, what a floor has cost, how its table is written, and which way leads to a box of a page. No world in here, so that all of
// it can be tested. Nothing of this is in a shipped game.
#pragma once

#include "GloamTypes.h"
#include "Ui/GloamWidgets.h"

#if !UE_BUILD_SHIPPING

namespace GloamPlayerRules
{
	// ---------------------------------------------------------------- What was asked for
	enum class ESkill : uint8 { New, Fair, Sharp, Count };
	inline constexpr float MostSpeed = 4.f;

	struct FPlan
	{
		TArray<EGloamHeroClass> Classes;
		int32 Floors = 5;                               // to be left behind by each class; 0: only the time counts
		float Minutes = 20.f;                           // on the wall, for each class
		int32 From = 1;
		float Speed = 1.f;
		ESkill Skill = ESkill::Fair;
		int32 Seed = 1;                                 // of its own choices, not of the floors: -GloamSeed is for those
		FString Folder;                                 // for the table; empty: Saved/Player
	};
	// Classes: "all", or names with commas between them. False, and why, when a name is wrong.
	bool ReadClasses(const FString& Words, TArray<EGloamHeroClass>& Out, FString& OutWhy);
	// A whole command line. False without -GloamPlayer; then OutWhy is empty. False with a reason when it cannot be understood.
	bool ReadPlan(const TCHAR* Line, FPlan& Out, FString& OutWhy);

	// How much faster the world may run now. One step of the world never gets longer than LongestStep, or a dodge, a blow and a body
	// that walks would jump over each other and the rules would not be the same any more.
	inline constexpr float LongestStep = 0.04f;         // seconds: a game at 25 frames
	float SpeedFor(float Wanted, float RealFrame);

	// Rank the unseen cells separately on each decision. If the current cell is
	// still eligible, keep its route even when a detour makes another look closer.
	// Compete against loot, enemies and other tasks at the actual cost.
	class FFrontierChoice
	{
	public:
		bool Offer(double Cost, bool bCurrent)
		{
			if (bKept || (!bCurrent && Cost >= Least)) { return false; }
			Least = Cost;
			bKept = bCurrent;
			return true;
		}
		bool Beats(double OtherCost) const { return Least < OtherCost; }
	private:
		double Least = TNumericLimits<double>::Max();
		bool bKept = false;
	};

	// ---------------------------------------------------------------- Stuck
	inline constexpr float StuckAfter = 40.f;           // seconds of play without any progress
	inline constexpr float HelpEvery = 20.f;            // and again after each kind of help that did not help
	enum class EHelp : uint8 { None, Wander, Carry, NextFloor };
	class FWatch
	{
	public:
		void Moved() { Since = 0.f; Helped = 0; }
		void Begin(float InLimit = StuckAfter) { Limit = InLimit; Moved(); }
		EHelp Step(float DeltaTime);                    // not None once for each step of help
		float Idle() const { return Since; }
	private:
		float Limit = StuckAfter;
		float Since = 0.f;
		int32 Helped = 0;
	};

	// Closer to a goal than ever before counts as progress, but only in steps, so that running to and fro counts for nothing.
	class FNearer
	{
	public:
		inline static constexpr float Step = 150.f;     // cm
		void Clear() { Best.Reset(); }
		bool Note(const FString& Goal, float Away);     // true: this is progress
	private:
		TMap<FString, float> Best;
	};

	// ---------------------------------------------------------------- What a floor has cost
	class FFrames
	{
	public:
		void Clear() { *this = FFrames(); }
		void Add(float Seconds);
		void Add(const FFrames& Other);
		int32 Num() const { return Count; }
		float Average() const { return Count > 0 ? static_cast<float>(Sum / Count) : 0.f; }      // milliseconds, all three
		float Slow() const;                             // one frame in a hundred takes longer than this
		float Worst() const { return Longest; }
	private:
		static constexpr int32 Buckets = 256;           // of one millisecond; the last one takes the rest
		int32 In[Buckets] = {};
		double Sum = 0.0;
		float Longest = 0.f;
		int32 Count = 0;
	};

	struct FTally
	{
		float Seconds = 0.f;                            // of play: pages and loading do not count
		float FightSeconds = 0.f;
		int32 Deaths = 0;
		int32 Blows = 0;
		float Lost = 0.f;                               // health, in whole hero lives
		double Damage = 0.0;
		int32 Foes = 0;
		int32 LivesTimed = 0;
		float LivesSum = 0.f;                           // seconds from the first blow to the last
		int32 Found[static_cast<int32>(EGloamRarity::Count)] = {};
		int32 Tonics = 0;
		int32 Stuck = 0;
		FFrames Frames;

		float PerSecond() const { return FightSeconds >= 1.f ? static_cast<float>(Damage / FightSeconds) : 0.f; }
		float FoeLife() const { return LivesTimed > 0 ? LivesSum / LivesTimed : 0.f; }
		int32 Items() const;
		void Add(const FTally& Other);                  // for the line at the end of a run
		FString Best() const;                           // name of the rarest rarity found, "-" for none
		FString FoundLine() const;                      // "Plain 3 Etched 1"
	};

	// ---------------------------------------------------------------- The table
	FString Cell(const FString& Text);                  // quoted where it has to be; never more than one line
	FString Row(const TArray<FString>& Cells);
	const TArray<FString>& Heads();                     // every row has as many cells as this
	// The same trouble with other numbers in it is one trouble: digits and long hex values become #.
	FString Kind(const FString& Line);

	// ---------------------------------------------------------------- Pages
	// First press of the shortest way from one box to another by the d-pad, as GloamNav walks. None: there is no way, or it stands there.
	// OutSteps: how many presses it takes.
	EGloamKey WayTo(const TArray<FGloamHot>& Hots, const FSlateRect& From, int32 FromId, int32 WantedId, int32& OutSteps);

	// ---------------------------------------------------------------- A hero for a deeper beginning
	int32 LevelFor(int32 Floor);
}

#endif
