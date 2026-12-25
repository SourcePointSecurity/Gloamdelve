// Today's Dive: one short delve that is the same all day, with a lent hero, one twist and a score. Docs/DESIGN_V4.md 6.9.
// Pure rules: the day, the lent hero, the points, the results in the harbour's file. World/GloamDailyDive.* plays it.
// No network anywhere: the day comes from the clock of the computer and the numbers stay on it.
#pragma once

#include "GloamTypes.h"

struct FGloamHarbourSave;
struct FGloamDay;

// The order is not saved, but the day's deck is made from it: a new one changes which day gets what.
enum class EGloamTwist : uint8
{
	Leaders,            // every foe is an elite, and there are fewer of them
	OneTonic,           // one, and it does not come back
	DoubleReactions,    // twice the harm
	NoHazards,          // the floor leaves everybody in peace
	AllSmashes,         // twice as many things to break, and what breaks throws splinters at foes
	Dark,               // the long night, whatever else the day brings
	TwoBeasts,          // two marked beasts on each floor
	Barrels,            // oil barrels everywhere
	HalfTime,           // the dive ends when the time is up
	BothCallings,       // everybody has a second calling, and its skills at rank 10
	Count
};

namespace GloamDaily
{
	inline constexpr int32 FromLevel = 10;
	inline constexpr int32 LentLevel = 30;
	inline constexpr int32 LentRank = 8;
	inline constexpr int32 TwistRank = 10;                  // of the borrowed skills on a BothCallings day
	inline constexpr int32 GearFloor = 25;
	inline constexpr int32 LongestList = 60;                // days the page looks back
	inline constexpr int32 MostDays = 400;                  // saved

	struct FPlan
	{
		int32 Date = 0;                                     // whole days since year 1
		int32 Seed = 1;
		EGloamTwist Twist = EGloamTwist::Leaders;
		EGloamBiome Region = EGloamBiome::DrownedHalls;
		EGloamOmen Omen = EGloamOmen::None;
		bool bBoss = false;
		int32 FirstFloor = 23;
		int32 LastFloor = 24;                               // 25 on a day with a boss
		float Par = 480.f;                                  // seconds for a good dive
		float Limit = 0.f;                                  // seconds until it ends by itself; 0: never
	};

	int32 Today();                                          // by the clock on the wall, not UTC: a day ends at midnight here
	FPlan PlanOf(int32 Date);                               // the same for the same date, on every computer
	FText DateLine(int32 Date);                             // "Thursday, 6 August"
	FText TwistName(EGloamTwist Twist);
	FText TwistBlurb(EGloamTwist Twist);
	const TCHAR* TwistSign(EGloamTwist Twist);              // a small drawing, see GloamFieldBook::ReadSign
	FText Preview(const FPlan& Plan);                       // "Two floors of the Glass Reef, then a boss. Omen: ..."

	// ---- The lent hero. In memory only: UGloamGameInstance::LendHero has the flag that keeps it off the disk.
	bool MayDive(const FGloamHeroSave& Own);
	// Same name, class, paths, callings, lenses. Its own id, level 30, gear of the day. Goes through UGloamHero::LoadFrom like any other.
	FGloamHeroSave Lend(const FGloamHeroSave& Own, const FPlan& Plan);
	// After loading, because ranks and lenses that nobody paid for would not get through the repair. In one UGloamHero::Change.
	void Furnish(FGloamHeroSave& Lent, const FGloamHeroSave& Own, const FPlan& Plan);
	EGloamHeroClass CallingOf(const FPlan& Plan, EGloamHeroClass Own);       // the second calling the day lends

	// ---- Points.
	struct FRun
	{
		bool bReached = false;                              // the last hatch
		bool bFell = false;
		float Seconds = 0.f;
		int32 Blows = 0;
		TArray<FName, TInlineAllocator<8>> Reactions;       // kinds, each once
	};
	struct FPoints
	{
		int32 Reached = 0;                                  // 1000
		int32 Time = 0;                                     // up to 600
		int32 Reactions = 0;                                // 40 for each kind
		int32 Standing = 0;                                 // 100 for not falling
		int32 Blows = 0;                                    // -5 each
		int32 Sum = 0;                                      // never below 0
	};
	FPoints PointsFor(const FRun& Run, const FPlan& Plan);

	// ---- Results.
	const FGloamDay* Best(const FGloamHarbourSave& Harbour, int32 Date, EGloamHeroClass Class);
	const FGloamDay* BestOfDay(const FGloamHarbourSave& Harbour, int32 Date);         // with whatever class
	bool HasDived(const FGloamHarbourSave& Harbour, int32 Date);
	int32 DaysInRow(const FGloamHarbourSave& Harbour, int32 Date);           // up to this day; a day that is still open does not break the row
	// Notes a dive. True when it is a new best for that day and class.
	bool Note(FGloamHarbourSave& Harbour, int32 Date, EGloamHeroClass Class, int32 Points, float Seconds);

	// ---- The small box: once for each day that has been dived.
	inline constexpr int32 BoxParts = 5;
	inline constexpr int32 BoxWaits = 7;                    // days
	int32 BoxOf(const FGloamHarbourSave& Harbour, int32 Date);               // the day whose box waits, the oldest first; 0: none
	TArray<EGloamPart> BoxChoices(const FGloamHeroSave& Own);                // parts of regions the hero has seen
	FGloamLens BoxLens(const FGloamHeroSave& Own, int32 Date);               // the same however often it is asked
	bool OpenBox(FGloamHeroSave& Own, FGloamHarbourSave& Harbour, int32 Date, EGloamPart Part);      // all or nothing
}
