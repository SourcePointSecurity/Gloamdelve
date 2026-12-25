// A life at play: what origins, habits, marks and scars do in a fight and below, and the counting of what the hero does.
// Every figure comes from Rules/GloamLife. This side knows the world: it fills in the moment of a blow, and it does the gifts that need
// a place of their own. It counts in its own map and writes it into the hero at the end of a floor, so that counting never makes a new sheet.
//
// Namespace GloamLifeWorld is what other files call, one line each. Everything there answers "nothing changes" without a hero, and for a
// lent hero it counts nothing.
#pragma once

#include "GloamTypes.h"
#include "Rules/GloamLife.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamLifeHand.generated.h"

class AGloamCreature;
class AGloamFoe;
class AGloamGameMode;
class AGloamWizard;
class UGloamHero;
class UGloamLifeHand;
struct FGloamDeed;
struct FGloamHit;
namespace GloamReactions { struct FRow; }

namespace GloamLifeWorld
{
	// ---- From the caster
	float Strike(const UObject* From, const AGloamCreature& Victim, EGloamSpell Which, FGloamHit& Hit);       // factor; may change the element of a basic attack
	void Struck(const UObject* From, AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit);
	void SkillWentOff(const UObject* From, EGloamSpell Which);
	bool IsFree(const UObject* From, EGloamSpell Which);                         // this one costs nothing. Uses the gift up

	// ---- From the hero
	float HurtShare(const AGloamWizard& Hero, FGloamHit& Hit, const AActor* Causer);        // of the harm to him; small foes lose their push here
	float LastWord(AGloamWizard& Hero, const FGloamHit& Hit, const AActor* Causer, float Amount);     // what is left of the harm, at the very end
	float HealShare(const AGloamCreature& Who);
	float TonicShare(const AGloamWizard& Hero);
	float TonicMore(const AGloamWizard& Hero);                                   // seconds
	float GaugeShare(const AGloamWizard& Hero);
	float SpeedShare(const AGloamWizard& Hero);
	bool KeepsHeld(const AGloamWizard& Hero);                                    // a dodge does not end the skill he holds
	bool SecondDodge(const AGloamWizard& Hero);                                  // one more is ready. Uses it up
	bool WalksThrough(const AGloamWizard& Hero);
	float LateWindow(const UObject* From);                                       // seconds more

	// ---- From foes and the ground
	float HazardShare(const AGloamFoe& Foe, const FGloamHit& Hit, const AActor* Causer);    // 1 for everything that is no hazard
	float SongWait(const AGloamFoe& Foe);                                        // seconds more before those who sing strike
	void StoodOpen(AGloamFoe& Foe);                                              // its stagger bar is full
	void Widen(const UObject* From, GloamReactions::FRow& Row);

	// ---- From the game mode
	void Fell(UGloamHero& Hero, const UObject* From, float XpBefore);            // right after CountDeath
	void FoeFell(AGloamGameMode& Mode, AGloamFoe& Foe, const AActor* Causer);
	EGloamEvent WantsEvent(const UObject* From, int32 Floor);                    // None: whatever the dice say
	void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& OutAt);
	float WakeShare(const UObject* From);
	float XpShare(const UObject* From);
	float FilingsShare(const UObject* From);
	float SmashShare(const UObject* From);
	float ShrineShare(const UObject* From);
	int32 ChestItems(const UObject* From);
}

UCLASS()
class UGloamLifeHand : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamLifeHand* Get(const UObject* WorldContext);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Count(FName What, int32 By = 1);                       // written at the next Flush
	void Flush();                                               // before the hero is saved, shown or left
	const FGloamLifeNow& Now() const { return Works; }
	FGloamLifeMoment Moment() const;                            // how things stand, without a foe or a blow
	FGloamLifeMoment MomentWith(const AGloamCreature& Foe) const;
	FString Describe() const;                                   // for the console

	float Strike(const AGloamCreature& Victim, EGloamSpell Which, FGloamHit& Hit);
	void Struck(AGloamCreature& Victim, EGloamSpell Which, const FGloamHit& Hit);
	void SkillWentOff(EGloamSpell Which);
	bool IsFree(EGloamSpell Which);
	float HurtShare(FGloamHit& Hit, const AActor* Causer);
	float LastWord(AGloamWizard& Hero, const FGloamHit& Hit, const AActor* Causer, float Amount);
	bool KeepsHeld() const;
	bool SecondDodge();
	bool WalksThrough() const { return WalkLeft > 0.f; }
	void StoodOpen(AGloamFoe& Foe);
	void Fell(UGloamHero& Hero, float XpBefore);
	void FoeFell(AGloamGameMode& Mode, AGloamFoe& Foe, const AActor* Causer);
	EGloamEvent WantsEvent(int32 Floor) const;
	void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& OutAt) const;
	void NoteHazard(const AGloamFoe& Foe);
	float WakeShare() const { return Wake; }
	void OpenCards() { bCardsShown = false; }                   // the console: the cards of a new hero open by themselves again

private:
	// What the hand remembers of a foe that the hero has touched.
	struct FMet
	{
		TWeakObjectPtr<const AGloamCreature> Whom;
		uint64 Blow = 0;
		int32 Blows = 0;
		bool bSlept = false;
		double HazardAt = -100.0;
	};

	void Heard(const UWorld* World, const FGloamDeed& Deed);
	void HeroChanged();
	void Bind(UGloamHero* Hero);
	void Look(float Each);                                      // four times a second
	void CountTime(float Each);
	void NewFloor(const AGloamGameMode& Mode);
	void CallOut(AGloamGameMode& Mode, const AGloamWizard& Wizard);
	void OpenDoor(AGloamGameMode& Mode, const AGloamWizard& Wizard);
	void Listen(const AGloamGameMode& Mode, const AGloamWizard& Wizard);
	void Tinker(AGloamGameMode& Mode, const AGloamWizard& Wizard);
	void Steal(AGloamGameMode& Mode, const AGloamWizard& Wizard);
	void Burst(const AGloamCreature& At);
	void AtHome(AGloamGameMode& Mode);
	void Say(const FText& Line, const FLinearColor& Colour) const;
	FMet& Met(const AGloamCreature& Foe);
	const FMet* Known(const AGloamCreature& Foe) const;
	UGloamHero* OwnHero() const;                                // null for a lent hero: nothing is counted or used up then
	bool HasGift(EGloamLifeGift Gift) const { return Works.Has(Gift); }

	FGloamLifeNow Works;
	FGloamLifeFight Fight;
	TMap<FName, int32> Tally;                                   // not yet written
	TMap<FName, float> Seconds;                                 // parts of a second that are not yet a whole one
	TArray<FMet> List;                                          // a ring: the oldest makes room
	int32 NextMet = 0;
	TSet<EGloamSpell> SkillsHere;                               // of this floor
	TArray<TWeakObjectPtr<const AGloamFoe>> Shown;              // elites that have seen five skills
	TArray<TWeakObjectPtr<const AGloamFoe>> Robbed;
	TWeakObjectPtr<const AGloamFoe> Caller;                     // the elite that calls the hero out
	TWeakObjectPtr<UGloamHero> Bound;
	FDelegateHandle Ear;
	FDelegateHandle Change;

	float Wake = 1.f;
	float LookRest = 0.f;
	float StoodStill = 0.f;
	float WalkLeft = 0.f;
	float HomeFor = 0.f;
	double Clock = 0.0;
	int32 AwakeNear = 0;
	int32 PackThings = 0;
	int32 FloorsAway = 0;
	int32 FloorNow = -1;                                        // the seed too: a floor may come twice
	int32 SeedNow = 0;
	int32 LevelNow = 0;
	int32 RoomHeard = INDEX_NONE;                               // told already
	int32 SpotDone = 0;                                         // where the hero stands he has already put a trap out of order
	bool bFriend = false;
	bool bDark = false;
	bool bWasOn = false;                                        // a fight
	bool bCalled = false;                                       // the caller has spoken
	bool bCardsShown = false;

	// One blow strikes many at once: what was asked for the first of them counts for all.
	uint64 BlowSeen = 0;
	float BlowShare = 1.f;
	bool bBlowOpens = false;
	bool bBursting = false;

	// What the hero was struck by last, for the scars.
	EGloamElement HurtElement = EGloamElement::Force;
	uint32 HurtBy = 0;
	FString HurtName;
};
