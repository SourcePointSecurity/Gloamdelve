// The five who come along: Wenna, Isolt, Corvin, the hound Biscuit and the crab Old Nan. Docs/DESIGN_V4.md 6.5.
//
// The namespace holds the rules: plain functions on the saved hero, called inside Hero->Change (Foes/GloamCompanionRules.cpp).
// AGloamCompanion is the body on the floor (Foes/GloamCompanion.cpp, the skills in Foes/GloamCompanionSkills.cpp).
// UGloamCompanionKeeper (Foes/GloamCompanionKeeper.h) brings it to every floor, counts liking, and lets the hero meet them.
//
// A companion is a help and never in the way: everybody walks through it, it never stops an aim or a shot of the hero, it
// strikes only foes that are awake already, and what it loses is never more than forty seconds.
#pragma once

#include "GloamCreature.h"
#include "Math/RandomStream.h"
#include "Rules/GloamManner.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamYoung.h"
#include "GloamCompanion.generated.h"

class AGloamCompanionThrow;
class AGloamFoe;
class AGloamWizard;
class UGloamBody;
class UGloamSpellCaster;
class UStaticMeshComponent;
enum class EGloamAct : uint8;
enum class EGloamStance : uint8;

// What moves the liking of one of them.
enum class EGloamCompanionLikes : uint8
{
	None,
	FinishingMove, TradersRoad, HarbourThingBroken, EliteLeft,             // Wenna
	Secret, WaterReaction, BoilerDeeps, StoodStill,                        // Isolt
	Shrine, ErrandEnded, ManyTonics, Omens,                                // Corvin
	LongStreak, Smashing, LeftDown, VoltStorm,                             // Biscuit
	Chest, NoHarmTaken, Fire, ManyDodges,                                  // Old Nan
	Count
};

// When somebody may say something.
enum class EGloamCompanionTalk : uint8
{
	Met, Comes, Stays, Leaves, Floor, Boss, Quiet, Liked, Disliked, SkillTwo, SkillThree, Keepsake, Down, Up, HeroLow, Count
};

struct FGloamCompanionSkill
{
	FText Name;
	FText Blurb;
	float Every = 12.f;                                                    // seconds; 0: it always works
};

struct FGloamCompanionLike
{
	EGloamCompanionLikes What = EGloamCompanionLikes::None;
	float By = 1.f;                                                        // below zero: a dislike
	FText Words;                                                           // "finishing moves"
};

struct FGloamCompanionRow
{
	EGloamCompanion Who = EGloamCompanion::None;
	bool bAnimal = false;
	FText Name;                                                            // "Wenna Tarrow"
	FText Short;                                                           // "Wenna"
	FText Trade;                                                           // "bailiff without a badge"
	FText Story;
	FText MeetWhere;                                                       // where to look for one that is not known yet
	float Health = 1.f;                                                    // share of the hero's
	float Blow = 0.3f;                                                     // multiples of weapon damage
	float Every = 1.2f;                                                    // seconds between two blows
	float Reach = 120.f;                                                   // from side to side
	EGloamElement Element = EGloamElement::Force;
	FGloamCompanionSkill Skills[3];
	FGloamCompanionLike Likes[4];                                          // two likes, then two dislikes
	FText GiftName;
	FText Gift;                                                            // what it does
};

// What gear and level make of one.
struct FGloamCompanionStrength
{
	float Damage = 1.f;                                                    // factors
	float Health = 1.f;
	float Pace = 1.f;                                                      // of blows
	float Armour = 0.f;                                                    // points, on top of the hero's
	float CritChance = 0.f;                                                // on top of the hero's
};

namespace GloamCompanions
{
	inline constexpr float FoeHealth = 1.12f;                              // while one is along
	inline constexpr float SkillAt[3] = { 0.f, 30.f, 70.f };               // liking
	inline constexpr float GiftAt = 100.f;
	inline constexpr float MostAFloor = 12.f;
	inline constexpr float DownSeconds = 40.f;
	inline constexpr float StandBySeconds = 2.f;
	inline constexpr float StandByReach = 190.f;
	inline constexpr float LineShare = 0.5f;                               // lines of what they wear count this much
	inline constexpr float TalkEvery = 45.f;
	inline constexpr int32 WennaFrom = 7;                                  // floors
	inline constexpr int32 IsoltFrom = 11;
	inline constexpr int32 IsoltAnywhereFrom = 15;                         // dry floors too: she brings her own puddle
	inline constexpr int32 CorvinFrom = 16;
	inline constexpr float WennaShotShare = 0.95f;                         // the keepsakes
	inline constexpr float IsoltRangeShare = 1.05f;
	inline constexpr float CorvinMend = 0.01f;
	inline constexpr float CorvinEvery = 5.f;

	// ---- The table.
	bool IsReal(EGloamCompanion Who);
	const FGloamCompanionRow& Row(EGloamCompanion Who);                    // an empty row for None and bad values
	EGloamCompanion FromName(const FString& Word);                         // for the console: None when nobody is called that

	// ---- The hero's side. All but the first few change the save: call them in Hero->Change.
	bool Known(const FGloamHeroSave& Hero, EGloamCompanion Who);
	float Liking(const FGloamHeroSave& Hero, EGloamCompanion Who);
	int32 SkillsOpen(const FGloamHeroSave& Hero, EGloamCompanion Who);     // 1..3
	bool HasGift(const FGloamHeroSave& Hero, EGloamCompanion Who);         // works at home too
	bool Meet(FGloamHeroSave& Hero, EGloamCompanion Who);                  // false when they know each other already
	bool Come(FGloamHeroSave& Hero, EGloamCompanion Who);                  // this one comes along now, whoever was with the hero stays
	bool Stay(FGloamHeroSave& Hero);
	// Returns how much the liking really moved. A dislike never takes back a skill that has been opened, and at 100 the keepsake is given.
	float Like(FGloamHeroSave& Hero, EGloamCompanion Who, float By);
	const FGloamCompanionLike* Judge(EGloamCompanion Who, EGloamCompanionLikes What);        // null when this one does not care
	// The same with the limit of one floor. Spent is the sum of the floor so far, both ways, kept by the caller.
	float LikeOnFloor(FGloamHeroSave& Hero, EGloamCompanion Who, float By, float AnimalFactor, float& InOutSpent);
	bool KnowsLike(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Index);            // whether the hero has noticed Likes[Index] yet

	// ---- Gear. People have a weapon place and a ring place, animals a collar.
	int32 Places(EGloamCompanion Who);
	EGloamSlot SlotOf(EGloamCompanion Who, int32 Place);
	const FGloamItem& GearAt(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place);  // an empty item for nothing
	bool MayGive(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place, const FGloamItem& Item, FText* OutWhy = nullptr);
	bool Give(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place, int32 PackIndex);      // what was there goes back into that cell
	bool TakeBack(FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place);                   // false when the pack is full
	FGloamCompanionStrength Strength(const FGloamHeroSave& Hero, EGloamCompanion Who);
	FGloamCompanionStrength StrengthWith(const FGloamHeroSave& Hero, EGloamCompanion Who, int32 Place, const FGloamItem& Item);

	// ---- What the rest of the game asks, one line each.
	float FoeHealthShare(const UObject* WorldContext);                     // AGloamGameMode::FoeHealthShare
	float RangeShare(const FGloamHeroSave& Hero);                          // Isolt's keepsake: GloamRules::Tuned
	bool IsShot(const AGloamCreature& Victim, const FGloamHit& Hit, const AActor* Causer);   // a hit does not say what dealt it
	float HeroHarmShare(AGloamWizard& Me, const FGloamHit& Hit, const AActor* Causer, float Amount);     // AGloamWizard::FilterHit
	void Repair(FGloamHeroSave& Hero);                                     // UGloamHero::Repair, after the items

	// ---- Words.
	int32 LineCount(EGloamCompanion Who, EGloamCompanionTalk When);
	FText Line(EGloamCompanion Who, EGloamCompanionTalk When, int32 Pick); // empty when there is none
}

UCLASS()
class AGloamCompanion : public AGloamCreature
{
	GENERATED_BODY()

public:
	// Along: chosen at the Mooring. Guest: goes with the hero to the end of the floor they met on. Waits: stands there until spoken
	// to. Home: at its place of the Mooring. Model: for the page only.
	enum class EPost : uint8 { Along, Guest, Waits, Home, Model };

	AGloamCompanion(const FObjectInitializer& Init = FObjectInitializer::Get());
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	static AGloamCompanion* With(const UObject* WorldContext);             // the one that fights beside the hero, standing or down; null when there is none
	static AGloamCompanion* Bring(UWorld* World, EGloamCompanion InWho, EPost InPost, const FVector& Floor, float Yaw);
	static float HalfHeight(EGloamCompanion InWho);                        // of its capsule

	EGloamCompanion GetWho() const { return Who; }
	EPost GetPost() const { return Post; }
	bool IsAlong() const { return Post == EPost::Along || Post == EPost::Guest; }
	void BecomeGuest();                                                    // from Waits
	void Sit(bool bOn) { bSits = bOn; }                                    // at the fire
	void Face(float Yaw) { WantedYaw = Yaw; bHasWantedYaw = true; }
	void Speak(float Seconds) { TalkLeft = Seconds; }                      // the look of it only
	void Say(EGloamVoice What) const;                                      // barks, clicks, or the tune of speech
	double GetDealt() const { return DealtAll; }
	int32 GetSinged() const { return Singed; }                             // blows of ember taken on this floor
	int32 GetJolted() const { return Jolted; }                             // and of volt
	float DownLeft() const { return bFallen ? RiseLeft : 0.f; }
	float HelpShare() const { return HelpFor / GloamCompanions::StandBySeconds; }
	void Fetch();                                                          // comes back to the hero, out of the picture if it can
	void GetUp();
	bool Use(int32 Skill, bool bForce);                                    // 0..2. bForce: for the console, whatever its clock says
	float SkillLeft(int32 Skill) const { return SkillClock[FMath::Clamp(Skill, 0, 2)]; }
	bool SkillReady(int32 Skill) const { return Skill < SkillsOpen && SkillLeft(Skill) <= 0.f; }
	void Regear();                                                         // the hero's sheet, its gear or its liking has changed
	float HarmShare(AGloamWizard& Me, const FGloamHit& Hit, float Amount); // Old Nan's Shell
	bool StopsShots() const { return ShieldLeft > 0.f && IsUp(); }
	// Round six, in Foes/GloamCompanionManners.cpp. An order shows in the next thought, at once.
	void SetManner(EGloamManner InManner);
	EGloamManner GetManner() const { return Manner; }
	void LeaveInDust();                                                    // they have had enough: gone from this floor
	const FGloamYoungOne& GetYoung() const { return Young; }               // Id 0 for one of the five
	static AGloamCompanion* BringYoung(UWorld* World, const FGloamYoungOne& One, const FVector& Floor, float Yaw);       // stands in the kennel
	FString Report() const;                                                // for the console and the tours

	// For what it throws. The multiple is of the hero's weapon damage. Wakes nobody: sleepers are left out.
	float Hurt(AGloamFoe* Foe, float Multiple, EGloamElement Element, float Push = 0.f, bool bStagger = false, float StaggerPoints = 0.f);
	int32 HurtRound(const FVector& At, float Radius, float Multiple, EGloamElement Element, float Push, bool bStagger, float StaggerPoints);
	static bool MayStrike(const AGloamFoe* Foe);

	TMulticastDelegate<void(AGloamCompanion&, bool /*bDown*/)> OnDown;     // down, or up again

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	// The body
	void BuildBody();
	bool TryDress(FName MeshName, EGloamStance Stance);
	void BuildHound();
	void BuildCrab();
	void Play(EGloamAct What, float Seconds, float Lands);
	void Animate(float DeltaTime);

	// The mind
	AGloamWizard* Master() const;
	void Think();
	void Follow(float DeltaTime);
	void Fight(float DeltaTime);
	void Strike(AGloamFoe* Foe);
	void StepBlow(float DeltaTime);
	void Go(const FVector& Goal, float Speed, float DeltaTime);            // around what stands in the way, or along the floor grid
	void Turn(const FVector& Way, float DeltaTime);
	void Settle(float DeltaTime);                                          // stands or sits where it was put
	void StepDown(float DeltaTime);
	bool Sees(const FVector& Point) const;
	float RoomTo(const AGloamCreature* Other) const;
	bool IsRanged() const;
	float RunSpeed() const;
	FVector HandAt() const;

	// The skills, in Foes/GloamCompanionSkills.cpp
	bool TrySkills();                                                      // true: one has begun
	void StepSkills(float DeltaTime);
	bool Begin(int32 Skill, bool bForce);
	void Began(int32 Skill);
	void EndSkills();
	bool HoldTheDoor(bool bForce);
	bool NotToday(bool bForce);
	bool OpenHouse(bool bForce);
	bool LineOut(bool bForce);
	bool WetWork(bool bForce);
	bool HighTide(bool bForce);
	bool BorrowedLight(bool bForce);
	bool Unlinking(bool bForce);
	bool GoodNight(bool bForce);
	bool FetchThings(bool bForce);
	bool Herd(bool bForce);
	bool Howl(bool bForce);
	bool Snip(bool bForce);
	void StepShield(float DeltaTime);
	void StepHarpoons(float DeltaTime);
	void StepFetch(float DeltaTime);
	void StepHerd(float DeltaTime);
	void StepLamp(float DeltaTime);
	void EndHowl();
	AGloamCompanionThrow* ThrowHarpoon(const FVector& Way, float Multiple, bool bWet, bool bThroughAll);
	AGloamFoe* Nearest(const FVector& At, float Reach, TFunctionRef<bool(const AGloamFoe&)> Fits) const;
	int32 CountNear(const FVector& At, float Reach) const;
	FVector MiddleOfFoes(const FVector& At, float Reach) const;

	// How it keeps itself, in Foes/GloamCompanionManners.cpp
	void ReadBond(const FGloamHeroSave& Hero);                             // manner, ending, and which raised animal it is
	void ThinkManners();                                                   // five times a second, with the mind
	bool StepManners(float DeltaTime);                                     // true: it leaves a warning or a doorway, and does nothing else
	bool HoldsBack(const FVector& From, const FVector& Way) const;         // a warning lies right before it, and it stands well
	bool MayStandAt(const FVector& At) const;
	bool MayWalkTo(const FVector& From, const FVector& To) const;
	bool FightIsOver() const;

	// A raised animal, in Foes/GloamYoungBody.cpp
	const GloamYoung::FKind& YoungKind() const;
	float HalfNow() const;                                                 // of its capsule; HalfHeight answers for whoever is along
	void BuildYoung();
	bool YoungSkill(int32 Skill, bool bForce);
	bool YoungRush(int32 Skill, bool bForce);
	bool YoungRound(const GloamYoung::FSkill& Row, bool bForce);
	bool YoungBolts(const GloamYoung::FSkill& Row, bool bForce);
	void YoungBoon(float Speed, float Harm, float Seconds);
	void StrikeYoung(AGloamFoe* Foe, const FVector& Way);
	void StepYoung(float DeltaTime);
	void StepRush(float DeltaTime);
	float YoungHarmShare(AGloamWizard& Me, float Amount);
	float TakesShare() const;                                              // of the harm that finds it
	bool StandsOnce(float Harm);                                           // the stubborn ones, once a floor
	uint8 LampShows() const;                                               // bits of UGloamCompanionKeeper::EGlimpse

	UPROPERTY() TObjectPtr<UGloamBody> Figure;                             // null while it is made of parts
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Stool;                    // whoever is down sits on it

	EGloamCompanion Who = EGloamCompanion::None;
	EPost Post = EPost::Along;
	FGloamCompanionStrength Power;
	FRandomStream Dice;
	int32 SkillsOpen = 1;
	bool bSits = false;
	bool bHasWantedYaw = false;
	float WantedYaw = 0.f;
	float TalkLeft = 0.f;
	float ActRest = 0.f;                                                   // until the next small act of somebody who stands about

	TWeakObjectPtr<AGloamFoe> Prey;
	bool bMarked = false;                                                  // the hero has pointed it out
	float ThinkLeft = 0.f;
	float UnseenFor = 0.f;
	float StuckFor = 0.f;
	float LostFor = 0.f;
	float BlowRest = 0.f;                                                  // until the next plain blow
	float BlowLeft = 0.f;                                                  // until the one under way lands
	bool bBlowOn = false;
	float BusyLeft = 0.f;                                                  // stands still for a throw or a skill
	float SinceFight = 10.f;
	float VoiceRest = 0.f;
	float IdleFor = 0.f;
	float Side = -1.f;                                                     // of the hero: the hound has the other one
	float SideRest = 0.f;

	float RiseLeft = 0.f;                                                  // down: seconds until it gets up by itself
	float HelpFor = 0.f;                                                   // seconds the hero has stood by
	float HelpShown = 0.f;
	float Seated = 0.f;                                                    // 0..1, blended
	bool bRests = false;                                                   // shown sitting now

	float SkillClock[3] = {};
	// Wenna
	float ShieldLeft = 0.f;
	FVector ShieldWay = FVector::ForwardVector;
	float DoorAway = 0.f;                                                  // until she has the next door on her arm
	float DoorDelay = -1.f;                                                // until the throw lets go
	FVector DoorGoal = FVector::ZeroVector;
	// Isolt
	int32 WetShots = 0;
	int32 HarpoonsLeft = 0;
	float HarpoonRest = 0.f;
	FVector HarpoonWay = FVector::ForwardVector;
	int32 RopeHandle = 0;
	float RopeLeft = 0.f;
	// Biscuit
	bool bFetching = false;
	FVector FetchAt = FVector::ZeroVector;
	float FetchTime = 0.f;
	float HerdLeft = 0.f;
	FVector HerdAt = FVector::ZeroVector;
	float HerdAngle = 0.f;
	float HowlLeft = 0.f;
	FGloamAffix HowlSpeed;
	FGloamAffix HowlHarm;
	// Old Nan
	float ShellOwed = 0.f;                                                 // what she took over; she feels it a moment later
	float LampLeft = 0.f;

	// Round six
	GloamTrust::FTuned Trained;                                            // what an ending has made of the skills
	GloamManner::FNumbers Keeps;
	EGloamManner Manner = EGloamManner::Near;
	FVector PlaceOff = FVector(-175.0, 0.0, 0.0);                          // its place, from the hero
	FVector WalkWay = FVector::ZeroVector;                                 // where the hero walked last: turning on the spot moves nobody
	TArray<GloamManner::FMark, TInlineAllocator<12>> Warnings;
	FVector LeaveGoal = FVector::ZeroVector;
	float LeaveFor = 0.f;
	bool bLeavesMark = false;                                              // else it is a doorway
	float DownFor = 0.f;
	FGloamYoungOne Young;
	GloamYoung::FPower YoungPower;
	int32 FetchSlot = 0;                                                   // the skill that fetches; below zero: a trait does it
	float MagpieRest = 6.f;
	float WarmRest = 0.f;
	float BroadRest = 0.f;
	float LureLeft = 0.f;
	float LureShare = 1.f;
	int32 YoungBlows = 0;
	bool bStoodOnce = false;
	float RushLeft = 0.f;
	FVector RushWay = FVector::ForwardVector;
	float RushSpeed = 0.f;
	int32 RushSkill = 0;
	TArray<TWeakObjectPtr<AGloamFoe>, TInlineAllocator<8>> Rushed;

	// For the console: how much of the work it does.
	double DealtAll = 0.0;
	double HeroHeld = 0.0;
	int32 Blows = 0;
	int32 Singed = 0;
	int32 Jolted = 0;
	int32 SkillsUsed[3] = {};
	float AlongFor = 0.f;
};
