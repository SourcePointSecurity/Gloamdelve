// Vows (Docs/Roadmap/ROUND_6.md, A6). At the bell a hero may swear one of three until the next boss falls: a promise not to do something,
// and as long as it holds he gets something for it. Who keeps his word has a gift to choose and a knot in his cord; three knots change one
// habit for nothing. Who breaks it loses nothing he owns, but those who heard it think less of him.
//
// Here are the table and the rules, on the save alone; no world. Whoever changes a hero does it through UGloamHero::Change. What happens on
// a floor is watched by Hero/GloamVowHand.
//
// A vow is one more FGloamLifeRow: what it gives works wherever habits work, through GloamLife::Of. Only what cannot be said as an effect
// has a question of its own below. Nobody breaks a vow by accident: whatever is done with a button is stopped once and asked for again.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamLife.h"

// What a vow forbids. Never saved.
enum class EGloamVowAct : uint8
{
	None,
	Filings,        // Open hand. They stay where they lie: this one cannot happen
	Skill,          // a fourth one
	Camp, Tonic, Home, Chest,
	Dodge,          // more than so many on one floor
	Time,           // longer than so many seconds on one floor
	Leave,          // before most of its foes have fallen
	Friend,         // to go down with somebody
	Change,         // of what he wears
	Deal,           // shrines, traders, fonts
	Sleeper,        // the first blow at somebody who has not seen him: more than so many on one floor
	Map,
	Count
};

namespace GloamVows
{
	inline constexpr int32 HowMany = 14;
	inline constexpr int32 CardCount = 3;
	inline constexpr int32 LeastFloors = 3;             // the floor of the boss is one of them. Who swears at his door has not earned much
	inline constexpr int32 KnotsForHabit = 3;
	inline constexpr int32 NotBelow = 10;               // floors so far above the deepest one do not count, and no boss there ends a vow
	inline constexpr int32 LensQuality = 3;
	inline constexpr float TrustLost = 5.f;             // of the companion who heard it
	inline constexpr float RarerChance = 0.3f;          // Open hand
	inline constexpr float MendShare = 0.25f;           // Dry throat: health, when an elite falls
	inline constexpr int32 BossItems = 4;               // Shut lids: more from the boss
	inline constexpr float MostStand = 0.30f;           // None left: so many of the foes may still stand

	struct FVow : FGloamLifeRow                         // Gift: what it gives. Price: what he promises
	{
		EGloamVowAct Act = EGloamVowAct::None;
		int32 Limit = 0;                                // how often it may be done on one floor all the same; Time: seconds
		FText Warns;                                    // said when he is about to break it
	};
	const TArray<FVow>& Vows();
	const FVow* Vow(FName Id);

	// ---- Swearing. At the harbour only: the page sees to that.
	int32 Most(const FGloamHeroSave& Hero);             // 1, or 2
	bool Fits(const FGloamHeroSave& Hero, const FVow& Row);         // a promise that costs this hero nothing is not offered
	TArray<FName> Cards(FGloamHeroSave& Hero);          // deals them once for each descent, then always gives the same
	FText WhyNot(const FGloamHeroSave& Hero, FName Id); // empty: Swear will do it
	bool Swear(FGloamHeroSave& Hero, FName Id);

	// ---- While it holds
	const FGloamVowOath* Oath(const FGloamHeroSave& Hero, FName Id);
	const FVow* Against(const FGloamHeroSave& Hero, EGloamVowAct Act);      // the vow that forbids this; null: he is free to
	int32 Done(const FGloamHeroSave& Hero, EGloamVowAct Act);               // so often on this floor
	int32 Left(const FGloamHeroSave& Hero, EGloamVowAct Act);               // so often yet; 0: the next one breaks it. A lot when nothing forbids it
	void Note(FGloamHeroSave& Hero, EGloamVowAct Act);
	float SecondsLeft(const FGloamHeroSave& Hero);                          // The short candle; below zero: nothing burns
	bool IsVoice(const FGloamHeroSave& Hero, EGloamSpell Skill);            // One voice: may be used
	void Speak(FGloamHeroSave& Hero, EGloamSpell Skill);                    // it was used
	bool WearsTheSame(const FGloamHeroSave& Hero);                          // The old coat; true without that vow
	// Open hand: what a find becomes. The same number gives the same answer.
	EGloamRarity Rarer(const FGloamHeroSave& Hero, EGloamRarity Was, int32 Dice, int32 Floor);
	bool MayLeave(const FGloamHeroSave& Hero, int32 Fell, int32 Stand);     // None left

	// ---- Floors
	void Enter(FGloamHeroSave& Hero, int32 Seed);       // the same floor again changes nothing
	void FoeFell(FGloamHeroSave& Hero);
	bool Counts(const FGloamHeroSave& Hero, int32 Floor);
	void FloorDone(FGloamHeroSave& Hero, int32 Floor, bool bBossFloor);
	int32 FloorsLeft(const FGloamVowOath& Sworn);       // before a boss counts: 0, the next one ends it

	// ---- How it ends
	struct FEnd
	{
		FName Vow;
		bool bKept = false;
		TArray<FName> Heard;                            // who thinks less of him now
	};
	TArray<FEnd> BossFell(FGloamHeroSave& Hero, int32 Floor);
	bool Break(FGloamHeroSave& Hero, FName Id, FEnd* Out = nullptr);
	FText NamesOf(const TArray<FName>& Heard);          // "Hanne, Pell and Wenna"

	// ---- Thanks
	FGloamLens LensOf(const FGloamHeroSave& Hero, const FGloamVowGift& Gift);
	FGloamItem ItemOf(const FGloamHeroSave& Hero, const FGloamVowGift& Gift);           // not valid above floor 10: there are no sets yet
	FText WhyNoGift(const FGloamHeroSave& Hero, bool bItem);                            // empty: TakeGift will do it
	bool TakeGift(FGloamHeroSave& Hero, bool bItem);    // the oldest one
	int32 KeptInAll(const FGloamHeroSave& Hero);
	bool MayPayHabit(const FGloamHeroSave& Hero);
	bool PayHabit(FGloamHeroSave& Hero, int32 Level);   // three knots instead of filings

	// ---- Words for the pages
	FText Progress(const FGloamHeroSave& Hero, const FGloamVowOath& Sworn);
	FText CordLine(const FGloamHeroSave& Hero);         // empty before the first knot
	FText HeardLine(const FGloamHeroSave& Hero, const FGloamVowOath& Sworn);
	void Introduce();                                   // once, at the start of the program: the house and the Life page know of vows from then on
}
