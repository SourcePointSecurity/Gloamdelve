// What a life leaves on a hero: where it came from (origins), what it does without thinking (habits), what its attributes are for
// (marks) and what its falls cost (scars). Docs/Roadmap/ROUND_6.md, A1, A2, A3, A5 and H1.
//
// Here are the tables and the rules, on the save alone; no world. Whoever changes a hero does it through UGloamHero::Change.
// What happens in a fight is done by Hero/GloamLifeHand, which asks here for every figure.
//
// A row of a table is made of EFFECTS: one figure, and when it counts. "Locked foes take 12% more from you" is { Strike, +0.12, Locked }.
// Whatever cannot be said that way is a GIFT, and the hand has a place for each of them. A new row needs no new code unless it needs a
// new gift. Effects and gifts are never saved: only the names of the rows are.
#pragma once

#include "GloamTypes.h"

enum class EGloamLifeWhat : uint8
{
	// Shares: 0.12 is twelve percent more. Several of them multiply.
	Strike,             // harm the hero does
	Hurt,               // harm that foes do to him
	HazardFoe,          // harm of traps and hazards to foes
	HazardHero,         // and to him
	Speed,
	Heal,               // everything that heals him
	Tonic,              // what a tonic gives
	Wake,               // distance at which foes notice him
	Gauge,              // what fills the gauge, whatever its name
	Filings,
	Xp,
	Price,              // at the Mooring
	Smash,              // chance that something lies in a broken thing
	Push,               // how far blows push him
	React,              // reach of reactions
	Shrine,             // how long a shrine lasts
	// These four stand on the sheet, so they may only count Always.
	Cast,
	Cooldown,           // above 0: skills come back later
	DodgeRest,          // above 0: the dodge comes back later
	Luck,               // added
	// Added up, not multiplied.
	TonicSeconds,
	Tonics,
	ChestItems,
	LateWindow,         // seconds in which a dodge counts as one at the last moment
	Count
};

enum class EGloamLifeWhen : uint8
{
	Always,
	// The hero
	LowHealth,          // under 30%
	FullHealth,         // over 90%
	FullGauge,          // over 90%
	LowGauge,           // under 25%
	Still,              // has not walked for 0.6 s
	AfterHurt,          // hurt in the last 3 s
	HeavyPack,          // more than 30 things in the pack
	WithFriend, NoFriend,
	LongAway,           // the third floor since the Mooring, or later
	DarkFloor,          // Lampfail, the omen Dim Lanterns, or a dark road
	// The fight
	Early,              // its first 8 s
	Late,               // after 20 s
	Calm,               // nobody is awake nearby
	Alone,              // one foe awake nearby
	Crowd,              // four or more
	// The foe
	Locked,             // the one the hero holds his eye on
	NotLocked,          // he holds it on another one
	Common, Elite, Boss,
	Named,              // the elite that has called the hero out
	Near,               // within 350
	Far,                // over 900
	Fresh,              // not a scratch yet
	Ailing, Sound,      // with or without a status
	// The blow
	Opening,            // the first of the fight
	Basic,
	SameSkill,          // the same as the last one
	OtherSkill,
	Force, Ember, Brine, Volt,
	Count
};

struct FGloamLifeEffect
{
	EGloamLifeWhat What = EGloamLifeWhat::Count;
	float Value = 0.f;
	EGloamLifeWhen When = EGloamLifeWhen::Always;
	EGloamLifeWhen And = EGloamLifeWhen::Always;
};

// What needs a place of its own in the world. At most 64.
enum class EGloamLifeGift : uint8
{
	None,
	// Origins
	LastBreath,         // once in a descent a deadly blow leaves 1 health
	OneDoor,            // opens the vault of one floor in each descent without its key
	SingersWait,        // those who sing begin a second later
	MoreTraders,        // a trader on one more floor of each descent
	SecretsNear,        // hidden rooms glow from two rooms away
	CalledOut,          // trouble: one elite in each descent calls the hero out
	Memories,
	OneMoreBed, YoungAnimal, EarlyForge, FiveDishes, GildedStart, // these wait for later parts
	// Habits
	FiveSkills,         // five skills on one elite: one thing more
	FinisherFills,      // a finishing move gives 12 of the gauge
	OneSecret,          // one hidden room of each floor stands on the map
	// Marks
	ThirdElement, BasicElement, ForgeTells, Redraw,
	SmallCannotPush, StrikeBack, StaggerBurst, ForceLids, CampAct,
	EliteFills, FreeSkill, HeldDodge, HearRoom, SecondTry, FourthBuild,
	WalkThrough, SecondDodge, StopTraps, Thief,
	Count
};

// Parts of the game that some rows need. Whoever joins such a part calls GloamLife::Arrived for it once, at the start of the module.
enum class EGloamLifeNeed : uint8 { None, Trades, Beds, Echoes, Powers, Beasts, Forge, Dishes, Debt, Camps, Count };

struct FGloamLifeRow
{
	FName Id;                               // never rename: heroes and icons know it. Icon: T_Icon_Life_<Id>
	FText Name;
	FText Gift;                             // one line
	FText Price;                            // one line; empty for marks
	TArray<FGloamLifeEffect> Effects;
	EGloamLifeGift Special = EGloamLifeGift::None;
	EGloamLifeNeed Needs = EGloamLifeNeed::None;       // of the gift: the row is not dealt before
	EGloamLifeNeed PriceNeeds = EGloamLifeNeed::None;  // of the price: the row is dealt, and says that this comes later
};

// Everything that works on a hero now, put together once whenever he changes.
struct FGloamLifeNow
{
	TArray<FGloamLifeEffect> Effects;
	uint64 Gifts = 0;

	bool Has(EGloamLifeGift Gift) const { return Gift != EGloamLifeGift::None && (Gifts & (1ull << static_cast<uint32>(Gift))) != 0; }
};

// How things stand at the moment of a blow. The hand fills it in; a test does it by hand.
struct FGloamLifeMoment
{
	float Health = 1.f;                     // shares
	float Gauge = 0.5f;
	float StoodStill = 0.f;                 // seconds
	float SinceHurt = 100.f;
	float Fight = 0.f;                      // seconds since it began
	float Distance = 500.f;
	int32 AwakeNear = 1;                    // foes within 900
	int32 PackThings = 0;
	int32 FloorsAway = 0;                   // since the Mooring
	EGloamElement Element = EGloamElement::Force;
	bool bFriend = false;
	bool bDark = false;
	bool bLocks = false;                    // he holds his eye on somebody
	bool bLocked = false;                   // and it is this one
	bool bFoe = false;                      // there is a foe: without one nothing counts that asks about it
	bool bElite = false;
	bool bBoss = false;
	bool bNamed = false;
	bool bFresh = false;
	bool bAiling = false;
	bool bBlow = false;                     // there is a blow of the hero, or of a foe
	bool bOpening = false;
	bool bBasic = false;
	bool bSkill = false;                    // a skill is known
	bool bSame = false;
};

namespace GloamLife
{
	inline constexpr int32 HabitLevels[] = { 5, 15, 25, 35 };
	inline constexpr int32 MarkPoints[] = { 20, 40, 70 };
	inline constexpr int32 MemoryDescents[] = { 2, 4, 6 };
	inline constexpr int32 MostScars = 5;
	inline constexpr int32 Fighting = 1;            // sides of a mark, as they are saved
	inline constexpr int32 Outside = 2;
	inline constexpr float ScarCost = 0.10f;        // of the level: what a fall takes when no scar is taken

	int32 DescentOf(int32 Floor);                   // 1 for floors 1 to 5

	// ---- What there is
	void Arrived(EGloamLifeNeed Part);              // a later part of the game is there now
	bool IsThere(EGloamLifeNeed Part);
	void Forget(EGloamLifeNeed Part);               // only for tests

	// ---- What works on this hero
	FGloamLifeNow Of(const FGloamHeroSave& Hero);
	bool Holds(EGloamLifeWhen When, const FGloamLifeMoment& Moment);
	float Share(const FGloamLifeNow& Now, EGloamLifeWhat What, const FGloamLifeMoment& Moment = FGloamLifeMoment());    // 1: nothing changes
	float Sum(const FGloamLifeNow& Now, EGloamLifeWhat What, const FGloamLifeMoment& Moment = FGloamLifeMoment());      // 0: nothing changes
	TArray<FGloamAffix> Lines(const FGloamHeroSave& Hero);             // what stands on the sheet. Only GloamRules::BuildSheet calls it
	float PriceShare(const FGloamHeroSave& Hero);
	int32 MoreTonics(const FGloamHeroSave& Hero);
	bool Has(const FGloamHeroSave& Hero, EGloamLifeGift Gift);
	// The gifts that work once in a descent. Use is false when it is spent.
	bool MayUse(const FGloamHeroSave& Hero, EGloamLifeGift Gift, int32 Descent);
	bool Use(FGloamHeroSave& Hero, EGloamLifeGift Gift, int32 Descent);
	bool IsExtraTrader(const FGloamHeroSave& Hero, int32 Floor);       // Smuggler's hand: on this floor stands the one more of the descent
	bool IsVaultFloor(const FGloamHeroSave& Hero, int32 Floor);        // Runaway clerk: here a vault waits for his key
	bool IsCallFloor(const FGloamHeroSave& Hero, int32 Floor);         // Hall duelist: here an elite calls him out
	bool ForgeTells(const FGloamHeroSave& Hero, int32 PackIndex, FGloamAffix& OutFirst);        // the first line that UGloamHero::Reforge would give now

	// ---- Counting (what habits and scars go by, and many later parts)
	FName FoeName(EGloamFoeKind Kind);              // "Foe.Siltling"
	void Count(FGloamHeroSave& Hero, FName What, int32 By = 1);
	int32 Counted(const FGloamHeroSave& Hero, FName What);
	int32 Lately(const FGloamHeroSave& Hero, FName What);              // in the last ten levels, as near as the notes know
	void NoteLevel(FGloamHeroSave& Hero);           // after a new level: writes a note at every fifth

	// ---- Origins
	const TArray<FGloamLifeRow>& Origins();
	const FGloamLifeRow* Origin(FName Id);
	bool MayChooseOrigin(const FGloamHeroSave& Hero);
	TArray<FName> OriginCards(FGloamHeroSave& Hero);                   // deals them the first time, then always gives the same
	bool MayAskAgain(const FGloamHeroSave& Hero);                      // three others, once
	bool AskAgain(FGloamHeroSave& Hero);
	bool ChooseOrigin(FGloamHeroSave& Hero, FName Id);
	TArray<FName> OwnTrades(const FGloamHeroSave& Hero);               // Wayfinding, Fieldcraft, Salvaging, Locks, Bargaining, Listening
	TArray<FName> TradesOf(FName Origin);                              // the same, for a card that is not taken yet
	float LearnShare(const FGloamHeroSave& Hero);                      // how quickly trades are learned: 1, or 1.25 for Nobody in particular
	FName EchoOf(FName Origin);                                        // the trouble that comes back on floors 3 to 10; None: it has none. C2 plants it
	FName PowerAgainst(FName Origin);                                  // which of the three powers starts at -20; None

	const TArray<FGloamLifeRow>& Memories();
	int32 MemoryDue(const FGloamHeroSave& Hero);                       // the descent whose memory waits, or 0
	TArray<FName> MemoryCards(FGloamHeroSave& Hero);
	bool ChooseMemory(FGloamHeroSave& Hero, FName Id);

	// ---- Habits
	// What of the last ten levels a habit goes by: Count for each one of Per is more (or less) than Than.
	struct FCue
	{
		const TCHAR* Count = nullptr;
		const TCHAR* Per = nullptr;
		float Than = 0.f;
		bool bLess = false;
		FText Why;                                                     // "Many of your foes fell to traps"
	};
	struct FHabit : FGloamLifeRow
	{
		FCue Cue;
	};
	const TArray<FHabit>& Habits();
	const FHabit* Habit(FName Id);
	bool Fits(const FGloamHeroSave& Hero, const FHabit& Row);           // the last ten levels speak for it
	int32 HabitDue(const FGloamHeroSave& Hero);                         // the level whose habit waits, or 0
	TArray<FName> HabitCards(FGloamHeroSave& Hero);                     // the cards on the table; deals them when a habit is due
	bool ChooseHabit(FGloamHeroSave& Hero, FName Id);                   // None: no thank you
	FName HabitAt(const FGloamHeroSave& Hero, int32 Level);
	int32 ChangePrice(const FGloamHeroSave& Hero);
	bool ChangeHabit(FGloamHeroSave& Hero, int32 Level, bool bFree = false);     // pays, and deals three new cards for that place. The old one stays until another is taken. bFree: three knots in the cord have paid

	// ---- Marks
	struct FMark
	{
		EGloamAttribute Attribute = EGloamAttribute::Insight;
		int32 Points = 20;
		FName Id;                                                       // "Insight20"
		FGloamLifeRow Sides[2];                                         // fighting, outside
	};
	const TArray<FMark>& Marks();                                       // twelve, by attribute and then by points
	const FMark* Mark(FName Id);
	int32 Spent(const FGloamHeroSave& Hero, EGloamAttribute Attribute); // with the five everybody has
	bool IsOpen(const FGloamHeroSave& Hero, const FMark& Row);
	int32 SideOf(const FGloamHeroSave& Hero, FName Id);                 // 0: none chosen, or asleep
	FText WhyNot(const FGloamHeroSave& Hero, FName Id, int32 Side, bool bAtMooring);           // empty: Turn will do it
	bool Turn(FGloamHeroSave& Hero, FName Id, int32 Side, bool bAtMooring);

	// ---- Falls and scars
	enum ECause : uint32 { NoCause = 0, ByForce = 1, ByEmber = 2, ByBrine = 4, ByVolt = 8, ByHazard = 16, ByElite = 32, ByBoss = 64, ByCrowd = 128, ByShot = 256 };
	struct FScar : FGloamLifeRow
	{
		uint32 Causes = 0;
	};
	const TArray<FScar>& Scars();
	const FScar* Scar(FName Id);
	FName CauseName(uint32 One);                                        // "Fall.Ember"
	// Right after UGloamHero::CountDeath. Lost: what it took. Deals the two scars, or none when there are five already.
	void Fell(FGloamHeroSave& Hero, uint32 Causes, const FString& From, float Lost);
	bool MayTakeScar(const FGloamHeroSave& Hero);
	bool TakeScar(FGloamHeroSave& Hero, FName Id);                      // gives back what the fall took
	void LetGo(FGloamHeroSave& Hero);                                   // the tenth is gone, no scar
	bool HealScar(FGloamHeroSave& Hero, FName Id);                      // the doctor of the harbour; once in a descent, she says when
	inline constexpr float DeepScar = 1.5f;                             // both sides of a scar that she has opened again
	bool DeepenScar(FGloamHeroSave& Hero, FName Id);                    // it means more, for good and for bad; once for each scar
	bool IsDeep(const FGloamHeroSave& Hero, FName Id);

	// ---- The Life page
	struct FMatter
	{
		FText Line;
		FText Where;                                                    // where one goes for it
	};
	TArray<FMatter> Matters(const FGloamHeroSave& Hero, int32 Most = 5);
	using FAddMatters = void (*)(const FGloamHeroSave&, TArray<FMatter>&);
	void AlsoAsk(FAddMatters Who);                                      // vows, echoes, debts and others put their open matters in here
	const FGloamLifeRow* Find(FName Id);                                // any row of any table by its name
	FText Tells(const FGloamLifeRow& Row);                              // what still waits for a later part, or empty

	void Repair(FGloamHeroSave& Hero);                                  // after the level and the attributes
}

// One fight, as far as marks and habits go by it. No world: the hand tells it what happens.
struct FGloamLifeFight
{
	static constexpr float QuietAfter = 6.f;        // so long after the last foe has fallen or lost sight it is another fight

	void Step(float DeltaTime, bool bAnyAwake);
	bool IsOn() const { return Seconds >= 0.f; }
	float Length() const { return Seconds > 0.f ? Seconds : 0.f; }
	bool IsOpening() const { return !bStruck; }

	// Before a blow lands: the share of the third element. After it: what it brings.
	float ElementShare(const FGloamLifeNow& Now, EGloamElement Element) const;
	struct FYield
	{
		float Heal = 0.f;                           // health
		bool bFifthSkill = false;                   // on this elite, for the first time
		bool bBurst = false;                        // set off the burst at the foe
	};
	FYield Landed(const FGloamLifeNow& Now, EGloamElement Element, EGloamSpell Skill, bool bStagger, bool bElite, uint32 Foe);
	bool TakeBurst(const FGloamLifeNow& Now);       // a foe has been staggered: true once in each fight
	void Hurt(float Amount, float MaxHealth);       // the hero was struck for so much health
	bool IsSame(EGloamSpell Skill) const { return Skill != EGloamSpell::None && Skill == LastSkill; }
	EGloamElement LastElement() const { return Carried; }
	bool HasElement() const { return bCarried; }
	void SkillWentOff(EGloamSpell Skill, EGloamElement Element, bool bBasic);

	bool FreeSkill(const FGloamLifeNow& Now, float GaugeShare);      // true: this one costs nothing. Uses it up
	bool SecondDodge(const FGloamLifeNow& Now);                      // true once every ten seconds. Uses it up
	bool MayDodgeAgain(const FGloamLifeNow& Now) const;

	float SinceHurt = 100.f;

private:
	struct FOnElite
	{
		uint32 Foe = 0;
		TArray<EGloamSpell> Skills;
	};
	float Seconds = -1.f;
	float Quiet = 0.f;
	float ElementAge[static_cast<int32>(EGloamElement::Count)] = { 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f, 100.f };
	float FreeRest = 0.f;
	float DodgeRest = 0.f;
	float Owed = 0.f;                               // health to win back
	float OwedLeft = 0.f;
	float OwedRest = 0.f;
	EGloamSpell LastSkill = EGloamSpell::None;
	EGloamElement Carried = EGloamElement::Force;
	bool bCarried = false;
	bool bStruck = false;
	bool bBurstUsed = false;
	TArray<FOnElite> Elites;
};
