// Trust: what the five companions think of what the hero does, what they tell, whether they stay, and who they become (6-F1).
//
// Trust is round four's liking, the same saved number, now from -20 to 100. What it once opened stays open. Each of them keeps
// round four's two likes and two dislikes; two more likes and one more dislike out of twelve deeds are dealt when the hero is
// born, forty temperaments for each companion. So is their secret, one of three, which they tell from 40 on; from then on one
// wish follows from it. At -20 they go, and come back after three floors when the hero has done something for it, after ten
// anyway. At 100 they choose one of two endings. The hero may talk them into the other one only if it was close.
//
// Pure: plain functions on the save, called in Hero->Change. Foes/GloamCompanyKeeper hears the deeds and says the words.
#pragma once

#include "GloamTypes.h"

namespace GloamTrust
{
	inline constexpr float Least = -20.f;
	inline constexpr float Most = 100.f;
	inline constexpr float WarnAt = -10.f;
	inline constexpr float SecretAt = 40.f;
	inline constexpr float WishGift = 8.f;                  // no deed gives more
	inline constexpr int32 WishLean = 7;                    // towards the ending their secret speaks for, when it is told and when the wish is done
	inline constexpr float WishBeat = 2.f;                  // each time something is done towards the wish
	inline constexpr int32 AwayLeast = 3;                   // floors
	inline constexpr int32 AwayMost = 10;                   // nobody is lost for good
	inline constexpr float AmendsNeed = 6.f;
	inline constexpr float BackAt = 0.f;                    // trust of one who has been won back, and
	inline constexpr float BackAnyway = -8.f;               // of one who came by themselves
	inline constexpr float AfterEnding = 40.f;              // whoever has chosen never falls below this again
	inline constexpr float MostPoints = 4.f;                // of strength that an ending may give

	// The twelve deeds that everybody can have an opinion about. Names, because the dealt ones may be looked up in a save.
	struct FDeed
	{
		FName Id;
		float By = 2.f;                                     // for whoever likes it; a dislike takes one less, at least one
		FText Good;                                         // "felling the one who gives the orders"
		FText Bad;                                          // the same, said by whoever dislikes it
	};
	const TArray<FDeed>& Deeds();
	const FDeed* Deed(FName Id);

	struct FSecret
	{
		FName Id;
		FText Title;
		TArray<FText> Lines;                                // two to four, each one breath
		FName Wish;                                         // the deed that follows from it
		int32 Need = 5;                                     // times
		FText WishWords;                                    // "Fell five elites with her"
		FText Close;                                        // said when it is done
		int32 Lean = 0;                                     // which ending it speaks for
	};
	struct FEnding
	{
		FName Id;
		FText Name;                                         // "Door"
		FText Title;                                        // "Wenna, Keeper of the Door"
		FText Does;                                         // what changes, with its numbers
		TArray<FText> Lines;                                // said when it is chosen
		TArray<FName> For;                                  // deeds that speak for it
	};

	// ---- Who is who. Young has a name too: it can be disliked and talked to, but it neither tells nor leaves nor ends.
	FName IdOf(EGloamCompanion Who);                        // None for nobody
	EGloamCompanion WhoIs(FName Id);
	bool IsOneOfFive(EGloamCompanion Who);
	const FGloamBond& Bond(const FGloamHeroSave& Hero, EGloamCompanion Who);    // an empty one when there is none yet
	FGloamBond& BondFor(FGloamHeroSave& Hero, EGloamCompanion Who);
	float Now(const FGloamHeroSave& Hero, EGloamCompanion Who);
	float Best(const FGloamHeroSave& Hero, EGloamCompanion Who);                // for the skills

	// ---- Opinions. Worth is what a deed moves for this companion of this hero; 0: they do not care.
	void Temper(const FGloamHeroSave& Hero, EGloamCompanion Who, FName OutLikes[2], FName& OutDislike);
	float Worth(const FGloamHeroSave& Hero, EGloamCompanion Who, FName DeedId);
	int32 Tempers();                                        // how many different ones each of them can have

	struct FMoved
	{
		float By = 0.f;
		bool bWishStep = false;
		bool bWishDone = false;
		bool bSkill = false;                                // something new is open
		bool bFull = false;                                 // reached 100 just now
	};
	// Moves trust and what hangs on it. Spent: the sum of this floor, kept by the caller; nobody is won or lost on one floor.
	FMoved Move(FGloamHeroSave& Hero, EGloamCompanion Who, float By, float& InOutSpent, float MostAFloor = 12.f);
	FMoved Did(FGloamHeroSave& Hero, EGloamCompanion Who, FName DeedId, float& InOutSpent, float AnimalFactor = 1.f);
	// Moves the tally of the endings by itself, for an answer in a story. Which: 0 or 1.
	void Lean(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Which, int32 By = 1);

	// ---- Leaving and coming back.
	bool IsHere(const FGloamHeroSave& Hero, EGloamCompanion Who);               // known, not gone and not at work: may be asked to come
	bool MayWarn(const FGloamHeroSave& Hero, EGloamCompanion Who);              // they think of leaving and have not said so
	bool Warn(FGloamHeroSave& Hero, EGloamCompanion Who);
	bool WantsAway(const FGloamHeroSave& Hero, EGloamCompanion Who);            // at -20. The caller lets them go when the fight is over
	bool GoAway(FGloamHeroSave& Hero, EGloamCompanion Who);                     // false when they would not
	void Amend(FGloamHeroSave& Hero, EGloamCompanion Who, FName DeedId);        // something done while they are away
	// A floor lies behind the hero. Whoever comes home now is added to OutBack; they wait at the Mooring.
	void FloorDone(FGloamHeroSave& Hero, TArray<EGloamCompanion>& OutBack);
	FText AwayWords(const FGloamHeroSave& Hero, EGloamCompanion Who);           // what would bring them back

	// ---- The secret.
	const TArray<FSecret>& Secrets(EGloamCompanion Who);
	const FSecret* SecretOf(const FGloamHeroSave& Hero, EGloamCompanion Who);   // the one this hero will hear
	bool MayTell(const FGloamHeroSave& Hero, EGloamCompanion Who);
	bool Tell(FGloamHeroSave& Hero, EGloamCompanion Who);

	// ---- Who they become.
	const FEnding* Endings(EGloamCompanion Who);                                // two, or null
	const FEnding* EndingOf(const FGloamHeroSave& Hero, EGloamCompanion Who);   // null while it is open
	bool MayEnd(const FGloamHeroSave& Hero, EGloamCompanion Who);
	int32 OwnWish(const FGloamHeroSave& Hero, EGloamCompanion Who);             // 0 or 1
	bool MayTurn(const FGloamHeroSave& Hero, EGloamCompanion Who);              // whether the other one can be had
	bool End(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Which);

	// ---- What an ending does to the skills. The values here are those of round four.
	struct FTuned
	{
		float Blow = 1.f;                                   // factor on plain blows
		float Every[3] = { 1.f, 1.f, 1.f };                 // factors on the time between two uses
		float HoldSeconds = 3.f;                            // Wenna
		float DoorWidth = 110.f;
		float NotTodayHarm = 0.4f;
		float NotTodayStun = 0.9f;
		float PinSeconds = 1.5f;                            // Isolt
		int32 PinCount = 1;
		int32 TideShots = 5;
		float LightMend = 0.06f;                            // Corvin
		float LightBelow = 0.5f;
		float NightSeconds = 2.f;
		float FetchReach = 1200.f;                          // Biscuit
		float HowlSeconds = 5.f;
		float ShellFrom = 0.12f;                            // Old Nan
		float SnipHarm = 2.f;
	};
	FTuned Tuned(FName Ending);
	inline FTuned Tuned(const FGloamHeroSave& Hero, EGloamCompanion Who) { return Tuned(Bond(Hero, Who).Ending); }
	float PointsOf(EGloamCompanion Who, FName Ending);      // strength over round four, in points of one per cent, on paper

	void Repair(FGloamHeroSave& Hero);                      // after GloamCompanions::Repair
}
