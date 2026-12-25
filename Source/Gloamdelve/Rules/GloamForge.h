// The forge of round six (E2) and what a single piece can carry: an oddity from its core, the ending of a piece that remembers (E3),
// a curse with a way out (E4) and the pieces with a story (E5). Design: ROUND_6.md, part E.
//
// The forge grows out of GloamCraft: same bench, same bag, same level, and Storied things are never made. What a piece carries stands
// in its remarks (FGloamItem::Notes, Rules/GloamArmourySave.h), so it goes with it into the stash and to another hero.
// Everything here is a plain rule on the saved hero or on an item: call what changes a hero inside Hero->Change.
#pragma once

#include "GloamTypes.h"
#include "Math/RandomStream.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamGearRules.h"
#include "Templates/Function.h"

// What gear can remember and what turns a curse. Told by Hero/GloamForgeHand. Not saved by number, only the rows that ask for it.
enum class EGloamFeat : uint8
{
	Falls, FallsDark, FallsFire, FallsWater, FallsStorm, FallsAiling, FallsFar, FallsNear, FallsBehind, FallsCrit, FallsHurting, FallsHale,
	FallsBasic, FallsSkill, FallsCrowd, FallsDodged,        // Storm: water or lightning. Dodged: within two seconds of a dodge
	Elites, Leaders, Beasts, Finishers,
	Bosses, BossDry, BossClean, BossHurting,                // no tonic; at most three blows taken; won with less than 30% health
	LateDodges, Reactions, Places, Secrets, Chests, Shrines, Smashed, Tonics, Skills, Errands,
	FloorsDry, FloorsCalm,                                  // done without a tonic; done without ever falling below half health
	Count
};

enum class EGloamTemper : uint8 { Quick, Slow, Over, Count };

// The one way to a piece with a story. The first six are there today; the others wait for the parts of round six that have them.
enum class EGloamStoryWay : uint8
{
	Nest, Mirror, Mapmaker, Smuggler, Choir, OldBoss,       // floor events that were won; a boss that was beaten before
	Den, Debt, Spared, Errand,                              // a rare beast's den, the end of a debt, someone who was let go, a long errand
	Count
};

struct FGloamCoreRow
{
	FName Id;                                               // never rename: saved
	EGloamPart Part = EGloamPart::None;                     // from the bag; None: from the drawer
	EGloamStat Stats[4] = {};                               // the first one that the frame can carry; the last fits everything
	TArray<FGloamGearRule> Oddity;
	FText Name;
	FText OddName;
	FText Where;                                            // for those of the drawer
};

struct FGloamFeatRow
{
	FName Id;                                               // never rename: saved
	EGloamFeat What = EGloamFeat::Falls;
	int32 Need = 1;
	FText Text;                                             // "100 foes felled by water or lightning"
	FText Titles[2];                                        // stand behind the name
	TArray<FGloamGearRule> Endings[2];
};

struct FGloamCurseRow
{
	FName Id;                                               // never rename: saved
	TArray<FGloamGearRule> Price;
	EGloamFeat Turn = EGloamFeat::Falls;
	int32 Need = 1;
	TArray<FGloamGearRule> Turned;                          // in place of the price
	FText Name;
	FText TurnText;
	FText TurnedName;
};

struct FGloamStoryRow
{
	FName Id;                                               // never rename: saved
	FName Base;
	EGloamStoryWay Way = EGloamStoryWay::Nest;
	TArray<FGloamGearRule> Rule;
	FText Name;
	FText Tale;
};

namespace GloamForge
{
	namespace Notes                                         // kinds of FGloamItemNote
	{
		extern const FName Core;                            // Row: core
		extern const FName Feat;                            // Row: deed, Count: how far it is
		extern const FName Ending;                          // Row: deed, Count: 0 or 1, which ending
		extern const FName Curse;                           // Row: curse, Count: how far it is towards its way out
		extern const FName Turned;                          // Row: curse
		extern const FName Story;                           // Row: story
		extern const FName Speaks;                          // Row: core or deed, the voice of this piece that its hero wants to hear
	}

	inline constexpr int32 CursedLevel = 8;                 // no cursed find below
	inline constexpr float CursedShare = 0.03f;             // of finds from Etched on
	inline constexpr int32 OverCursedOneIn = 4;
	inline constexpr int32 StoriesHeard = 2;                // of all that is worn: up to 11 points of strength each
	inline constexpr int32 TurnedHeard = 1;                 // up to 8
	inline constexpr int32 FeatsHeard = 3;                  // deeds that one piece listens for
	inline constexpr int32 StoriesOwn = 12;                 // of the twenty, for one hero
	inline constexpr int32 StoryPause = 10;                 // floors between two of them: two descents
	inline constexpr int32 DrawerMost = 99;

	// ---- Tables, in GloamForgeRows.cpp. A name that is not there gives nullptr.
	const TArray<FGloamCoreRow>& Cores();
	const TArray<FGloamFeatRow>& Feats();
	const TArray<FGloamCurseRow>& Curses();
	const TArray<FGloamStoryRow>& Stories();
	const FGloamCoreRow* Core(FName Id);
	const FGloamFeatRow* Feat(FName Id);
	const FGloamCurseRow* Curse(FName Id);
	const FGloamStoryRow* Story(FName Id);

	// ---- The forge.
	struct FPlan
	{
		FName Frame;                                        // a base that this hero can wear
		FName Core;
		EGloamTemper Temper = EGloamTemper::Quick;
	};
	struct FCost
	{
		int32 Filings = 0;
		int32 Cores = 0;
	};
	FText TemperName(EGloamTemper Temper);
	FText TemperText(EGloamTemper Temper);
	int32 LinesOf(EGloamTemper Temper);
	EGloamRarity RarityOf(EGloamTemper Temper);
	FName CoreIcon(const FGloamCoreRow& Row);               // T_Icon_Part_* or T_Icon_Core_*
	int32 HaveCore(const FGloamHeroSave& Hero, const FGloamCoreRow& Row);
	void AddCore(FGloamHeroSave& Hero, FName Id, int32 Count);                // drawer or bag, whichever it belongs to
	FCost Price(const FGloamHeroSave& Hero, const FPlan& Plan);
	EGloamStat SureStat(FName Frame, const FGloamCoreRow& Row, EGloamHeroClass Who);          // Count: none
	void SureRange(EGloamTemper Temper, EGloamStat Stat, int32 ItemLevel, float& Low, float& High);
	bool OpenAt(const FGloamHeroSave& Hero, bool bAtMooring);                 // at home for everybody; a failed apprentice does it at any bench
	bool MayForge(const FGloamHeroSave& Hero, const FPlan& Plan, FText* OutWhy = nullptr);
	FGloamItem Forge(FGloamHeroSave& Hero, const FPlan& Plan);                // pays, puts it into the pack, returns a copy; empty when it may not

	// ---- What a piece carries.
	const FGloamItemNote* NoteOf(const FGloamItem& Item, FName Kind, int32 Nth = 0);
	const FGloamCoreRow* CoreOf(const FGloamItem& Item);
	const FGloamStoryRow* StoryOf(const FGloamItem& Item);
	void Rules(const FGloamItem& Item, TFunctionRef<void(FName, const TArray<FGloamGearRule>&)> Each);        // everything it can do
	// What works of all that is worn: the price of every curse, but only one oddity, one ending, two stories and one turned curse. Nine of
	// each would be five times what gear may give (ROUND_6.md, Strength), or each would be too small to feel. Its hero chooses which;
	// without a choice it is the first one from the weapon on.
	void WornRules(const FGloamHeroSave& Hero, TFunctionRef<void(FName, const TArray<FGloamGearRule>&)> Each);
	struct FVoice { int32 Has = 0; int32 Works = 0; };      // oddity, endings, story and turned curse of one worn piece
	FVoice VoiceOf(const FGloamHeroSave& Hero, EGloamSlot Slot);
	int32 VoicesIn(const FGloamItem& Item);                 // how many it has, worn or not
	bool Speak(FGloamHeroSave& Hero, EGloamSlot Slot, FName Row);             // this row of that piece, in place of one of its sort that spoke
	FName SpeakNext(FGloamHeroSave& Hero, EGloamSlot Slot);                   // the first voice of the piece that does not work now. None: all do
	struct FLine                                            // for the card
	{
		enum class ELook : uint8 { Title, Rule, Price, Way, Done } Look = ELook::Rule;
		FText Text;
	};
	TArray<FLine> Card(const FGloamItem& Item);
	void MarkName(FGloamItem& Item);                        // from GloamRulesInner::NameItem, before the mark of its steps
	EGloamRarity StrengthOf(const FGloamItem& Item);        // a cursed piece is as strong as the next rarity, also when it is turned
	TArray<FGloamAffix> SheetLines(const FGloamHeroSave& Hero);               // what a rule gives as a plain line: luck
	float LifeShare(const FGloamHeroSave& Hero);            // factor on full health
	float FilingsShare(const FGloamHeroSave& Hero);         // factor on filings that fall
	void RepairItem(FGloamItem& Item);                      // from GloamRulesInner::RepairItem
	void RepairHero(FGloamHeroSave& Hero);                  // from UGloamHero::Repair, behind the items

	// ---- Gear that remembers.
	bool Remembers(const FGloamItem& Item);                 // Gilded or better
	int32 EndingsFor(const FGloamItem& Item);               // 0, 1, or 2 for Storied and Abyssal things
	TArray<const FGloamFeatRow*> Hears(const FGloamItem& Item);               // always the same three for one piece
	int32 Progress(const FGloamItem& Item, const FGloamFeatRow& Row);
	bool IsRipe(const FGloamItem& Item, const FGloamFeatRow& Row);            // done, and an ending may be chosen now
	const FGloamFeatRow* RipeFeat(const FGloamItem& Item);                    // the first of them, or nullptr
	bool TakeEnding(FGloamItem& Item, FName FeatId, int32 Which);

	// ---- Curses.
	bool IsCursed(const FGloamItem& Item);
	const FGloamCurseRow* CurseOf(const FGloamItem& Item, bool& bOutTurned);
	void PutCurse(FGloamItem& Item, FRandomStream& Rng, EGloamHeroClass Who);  // the curse, one line more, and the name
	void Found(FGloamItem& Item, EGloamHeroClass Who);      // from GloamRules::RollItem: a few come cursed. Asks the item itself, not the stream

	// ---- What was done, for everything that is worn. True when something became ripe or turned. Tells who in OutNews.
	bool Count(FGloamHeroSave& Hero, const int32 (&Times)[GloamCount<EGloamFeat>()], TArray<FText>* OutNews = nullptr);
	bool Listens(const FGloamHeroSave& Hero);               // false: nothing worn has anything to count

	// ---- Pieces with a story.
	TArray<FName> OwnStories(const FGloamHeroSave& Hero);   // the twelve of this hero, from birth on
	FGloamItem StoryPiece(const FGloamStoryRow& Row, int32 ItemLevel, int32 HeroSeed);
	// The end of such a way was reached: the piece, or an empty item when none is due. Notes it, so it cannot come twice. Whoever asks lays
	// it down or puts it into the pack. Roll is a number of the place, so that loading again gives the same.
	FGloamItem Offer(FGloamHeroSave& Hero, EGloamStoryWay Way, int32 ItemLevel, int32 Roll);
	bool IsOpen(const FGloamHeroSave& Hero, EGloamStoryWay Way);              // a piece could come from there now
	FText WayText(EGloamStoryWay Way);

	// ---- Darkness, as gear understands it.
	bool IsDark(const FGloamFloorInfo& Info);
	inline const TCHAR* DarkText() { return TEXT("Dark: the Ink Archive, the Maw, a Long Night, a Hungry Dark and failed lamps."); }
}
