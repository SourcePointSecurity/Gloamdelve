// The field book: a page for every kind of foe, every region, the room pieces and the harbour's animals, and the goals.
// One book for all heroes, kept in the harbour's file; the goals belong to the hero. It fills by listening to deeds.
// Docs/DESIGN_V4.md 6.7.
//
// Everything here is arithmetic and words and needs no world. World/GloamBookWatch.* hears the deeds and writes the pages.
#pragma once

#include "GloamTypes.h"
#include "GloamFieldBook.generated.h"

struct FGloamHarbourSave;

// One page of the book. (FGloamPage is a page of the menus.) What the two counts mean depends on the kind of page, see GloamFieldBook::EPage.
USTRUCT()
struct FGloamFieldPage
{
	GENERATED_BODY()

	UPROPERTY() int32 Step = 0;             // 0 unknown .. 3 full. Never goes down
	UPROPERTY() int32 Count = 0;            // foes: felled. Regions: floors. Places: uses. Animals: petted
	UPROPERTY() int32 Second = 0;           // foes: felled as leader or elite. Regions: secrets. Places: foes struck. Animals: followed
	UPROPERTY() int32 Signs = 0;            // foes: signs found on the floors, before or after the first meeting
};

// The best dive of one day with one class. Written by GloamDaily.
USTRUCT()
struct FGloamDay
{
	GENERATED_BODY()

	UPROPERTY() int32 Date = 0;             // whole days since year 1, by the clock of the computer
	UPROPERTY() int32 Best = 0;
	UPROPERTY() float Seconds = 0.f;        // of the best dive
	UPROPERTY() EGloamHeroClass Class = EGloamHeroClass::Wizard;
	UPROPERTY() bool bBox = false;          // the small box of this day has been opened, with whatever class
};

namespace GloamFieldBook
{
	// ---------------------------------------------------------------- Pages

	enum class EPage : uint8 { Foe, Region, Place, Animal, Count };

	inline constexpr int32 Full = 3;
	inline constexpr float FoeDamage = 0.02f;               // a full page of a foe: this much more harm to its kind,
	inline constexpr float FoeWarning = 0.05f;              // and it warns this many seconds longer
	inline constexpr float RegionLuck = 0.02f;
	inline constexpr float PlaceShare = 0.15f;              // doubled by the museum's first stage
	inline constexpr float AnimalGauge = 1.f;               // points

	struct FEntry
	{
		FName Id;                                           // saved: never rename
		EPage Kind = EPage::Foe;
		EGloamFoeKind Foe = EGloamFoeKind::Count;           // only for its own kind of page
		EGloamBiome Region = EGloamBiome::Count;
		const TCHAR* Sign = TEXT("");                       // a small drawing in lines, see FStroke
		FText Name;
		FText First;                                        // step 1: how it fights, what it is
		FText Next;                                         // step 2: what it fears, what it is good for
		FText Voice;                                        // step 3: somebody of the harbour has a word on it
		EGloamFolk Speaker = EGloamFolk::Orla;
		int32 Two = 1;                                      // Count for the second step
		int32 Three = 1;                                    // Count for the third
		int32 ThreeSecond = 0;                              // Second for the third; with bEither one of the two is enough
		bool bEither = false;
		bool bBoss = false;
	};

	// Rules/GloamFieldBookTexts.cpp: the rows in words and lines, without their counts.
	TArray<FEntry> WriteRows();

	// The drawings are written as text: strokes between bars, points from -10 to 10, y downwards. "-6,4 0,-6 6,4" is an open line,
	// "o0,0,4" a ring and "d0,0,2" a dot.
	struct FStroke
	{
		TArray<FVector2f> Points;                           // one point: a ring or a dot
		float Radius = 0.f;
		bool bDot = false;
	};
	TArray<FStroke> ReadSign(const TCHAR* Sign);            // skips whatever it cannot read

	const TArray<FEntry>& All();                            // foes, regions, places, animals, each in a fixed order
	TArray<const FEntry*> Of(EPage Kind);
	const FEntry* Find(FName Id);
	FName IdOf(EGloamFoeKind Kind);                         // None for a bad value
	FName IdOf(EGloamBiome Region);

	// The places. The world names them by these.
	namespace Place
	{
		extern const FName OilBarrel, RollBarrel, BookTower, InkVat, IceBlock, Chandelier, VoltCoil, Vent, Lift, TurnLight, Fountain, Organ, Globe;
		extern const FName Snare, Shards, Rift, InkHand, Icicles, Shrine, Crate;
		extern const FName TapRoot;                         // round five, the Rootwell
		extern const FName ThinCrust, Boom, Hulk;           // round five, the Salt Stair
		extern const FName FallingPane, WarmSpring;         // round five, Bellglass Town and The Sleeper
	}
	// And the six animals.
	inline constexpr int32 AnimalCount = 6;
	enum class EAnimal : uint8 { CatOne, CatTwo, Gull, Crab, Rat, Moth };
	FName IdOf(EAnimal Which);

	// ---- Steps
	int32 StepFor(const FEntry& Entry, const FGloamFieldPage& Page);        // from the counts alone; never below what it has
	int32 StepOf(const FGloamHarbourSave& Harbour, FName Id);
	bool IsFull(const FGloamHarbourSave& Harbour, FName Id);
	// Adds to a page and opens it when it was unknown. Returns the new step when it rose, else 0.
	int32 Note(FGloamHarbourSave& Harbour, FName Id, int32 Count, int32 Second = 0);
	int32 Raise(FGloamHarbourSave& Harbour, FName Id);      // one step more, whatever the counts say: the gift at the end of a road. Returns the new step, 0 on a full page
	FText NextStep(const FEntry& Entry, const FGloamFieldPage& Page);       // "Fell 25: 12", empty on a full page
	FText Gift(const FEntry& Entry, float PlaceFactor = 1.f);               // what the full page gives, in plain figures
	int32 CountFull(const FGloamHarbourSave& Harbour, EPage Kind);

	// ---- What the pages give. Each goes through one function, here.
	float DamageTo(const FGloamHarbourSave& Harbour, EGloamFoeKind Kind);   // factor on harm done to this kind
	float WarnsLonger(const FGloamHarbourSave& Harbour, EGloamFoeKind Kind);         // seconds
	float LuckIn(const FGloamHarbourSave& Harbour, EGloamBiome Region);     // to be added, by GloamHarbour::Lasting
	float GaugeMore(const FGloamHarbourSave& Harbour);                      // points, by GloamHarbour::Lasting
	float PlaceStrength(const FGloamHarbourSave& Harbour, FName PlaceId);   // factor on what a room piece does to foes or for the hero

	// ---- Old heroes
	void Repair(FGloamHarbourSave& Harbour);                // pages and days
	// Kills and floors from before there was a book, once for each hero, never past the second step. True: something was written.
	bool SpreadOld(FGloamHeroSave& Hero, FGloamHarbourSave& Harbour);

	// ---------------------------------------------------------------- Goals

	enum class EReward : uint8 { Dye, Lamp, Frame };
	inline constexpr int32 GoalCount = 8 + 4 * static_cast<int32>(EGloamHeroClass::Count);

	struct FGoal
	{
		FName Id;                                           // saved: never rename
		EGloamHeroClass Class = EGloamHeroClass::Count;     // Count: for everybody
		FText Name;
		FText How;
		int32 Need = 1;
		EReward Reward = EReward::Dye;
		int32 Which = 1;                                    // dye 1..DyeCount, lamp 1..LampCount, frame 1..FrameCount: each stands once in the table
	};

	const TArray<FGoal>& Goals();
	const FGoal* FindGoal(FName Id);
	bool IsFor(const FGoal& Goal, EGloamHeroClass Class);
	int32 Have(const FGloamHeroSave& Hero, FName Goal);
	bool IsDone(const FGloamHeroSave& Hero, FName Goal);
	// Adds to a goal. True once, when this has finished it. A goal of another class is left alone.
	bool AddTo(FGloamHeroSave& Hero, FName Goal, int32 By = 1);
	// The goals that the save itself answers: roads, companions, skills, depth. True when anything has moved; OutDone: finished just now.
	bool Look(FGloamHeroSave& Hero, TArray<FName>& OutDone);
	void Repair(FGloamHeroSave& Hero);                      // from UGloamHero::Repair

	// ---- Rewards to look at. Dye and frame are worn, one at a time; lamps burn at the harbour by themselves.
	inline constexpr int32 DyeCount = 120;
	inline constexpr int32 LampCount = 64;
	inline constexpr int32 FrameCount = 64;
	bool Owns(const FGloamHeroSave& Hero, EReward Kind, int32 Which);
	int32 Worn(const FGloamHeroSave& Hero, EReward Kind);   // 0: none. Lamps are never worn
	bool Wear(FGloamHeroSave& Hero, EReward Kind, int32 Which);              // 0 takes it off; false when it is not owned
	FText RewardName(EReward Kind, int32 Which);
	FText RewardKind(EReward Kind);                         // "Dye"
	FLinearColor RewardColour(EReward Kind, int32 Which);
}
