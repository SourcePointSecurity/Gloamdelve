// One enemy. Spawn it only through AGloamGameMode::SpawnFoe.
// OWNER: package 4 (Creatures). Public section is frozen; the owner may add private members and subclasses.
#pragma once

#include "GloamCreature.h"
#include "Foes/GloamDuty.h"
#include "Math/RandomStream.h"
#include "Templates/SubclassOf.h"
#include "GloamFoe.generated.h"

class AGloamBrain;
class AGloamWizard;
class UGloamBody;
class UGloamTraits;
class UMaterialInterface;
class UGloamWild;
class UGloamPowers;
class UGloamHunters;
enum class EGloamAct : uint8;
enum class EGloamStance : uint8;

// One attack, filled in by a foe's PickMove and timed by its brain.
struct FGloamFoeMove
{
	int32 Id = 0;
	float Windup = 0.5f;
	float Strike = 0.2f;
	float Recover = 0.6f;
	float Cooldown = 1.5f;                  // rest after recovering
	float TurnRate = 0.f;                   // degrees per second towards AimPoint during the wind-up; 0 holds still
	bool bTrack = false;                    // AimPoint follows the target until just before the wind-up ends
	bool bToken = false;                    // melee: needs one of the game mode's attack tokens
};

// How a foe wants to move while it has no attack to start. Filled in by AGloamFoe::Prowl.
struct FGloamProwl
{
	FVector Way = FVector::ZeroVector;      // zero: stand still
	float Pace = 1.f;
	bool bFaceTravel = true;                // else it keeps its eyes on the target
	bool bPath = false;                     // walk up by the navmesh instead, as any other foe does
};

UCLASS()
class AGloamFoe : public AGloamCreature
{
	GENERATED_BODY()

public:
	AGloamFoe(const FObjectInitializer& Init = FObjectInitializer::Get());

	static TSubclassOf<AGloamFoe> ClassFor(EGloamFoeKind Kind);

	// The game mode calls this between SpawnActorDeferred and FinishSpawning.
	virtual void Setup(const FGloamFoeSpawn& InSpawn);
	virtual void BeginPlay() override;

	const FGloamFoeSpawn& GetSpawn() const { return Spawn; }
	EGloamFoeKind GetKind() const { return Spawn.Kind; }
	bool IsElite() const { return Spawn.Traits.Num() > 0 && !IsBoss(); }  // a boss with traits stays a boss
	bool IsBoss() const;
	FText GetFoeName() const { return FoeName; }               // elites and bosses get a rolled name
	bool IsAwake() const;
	void Wake();                                               // start hunting the hero
	void DrawTo(AActor* Lure, float Seconds);                  // hunt this instead for a while (Echo Step); bosses ignore it

	// ---- Version two.
	static constexpr int32 MostAwake = 45;                     // more than this at once costs too much; the rest wait their turn
	static int32 CountAwake(const UObject* WorldContext);
	bool Rouse(bool bForce);                                   // false when too many are up already; force makes room
	void Doze(bool bWantsBack);                                   // back to sleep; eager ones return as soon as there is room
	bool IsBuried() const { return bBuried; }                  // under the floor: nothing touches it
	void Unearth() { Bury(false); }
	// Siltlings, hounds and divers leave a grave for half a minute, from which a Tide Cantor can call them back.
	static int32 CountGraves(const UObject* WorldContext, const FVector& Near, float Radius);
	static bool TakeGrave(const UObject* WorldContext, const FVector& Near, float Radius, EGloamFoeKind& OutKind, FVector& OutAt);
	void MarkRaised() { bRaised = true; }                      // called back once; it stays down the next time
	void ShowGlow(const FLinearColor& Colour, float Amount);   // on whichever body it wears
	void ShowGlass(bool bOn);                                  // nearly invisible

	// ---- Version three.
	virtual bool IsEntering() const { return false; }          // a boss that makes its entrance: it does nothing yet
	virtual bool TurnsShots() const override;                  // Mirrored, while it shines
	bool IsThrown(const FGloamHit& Hit, const AActor* Causer) const;   // a blow of the hero's side from further away than any blade
	void SetKeeper(AGloamFoe* Priest) { Keeper = Priest; }     // a Wick Priest's link: blows do much less while it holds
	bool HasKeeper() const { return Keeper.IsValid(); }
	bool IsKept() const;
	virtual bool KeepsOthers() const { return false; }
	EGloamElement LastStruckBy() const { return LastElement; }

	// ---- Round four.
	virtual bool MayBeLocked() const { return !bBuried; }      // lock-on and aim help find it; false while it only looks like a part of the room
	virtual bool IsUnaware() const { return KeepsToItself(); } // awake, but it has not noticed the hero: no danger yet
	// Busy with something else than the hero: an animal with its life, one of the powers with a war, a truce or a favour.
	bool KeepsToItself() const { return bLiving || GloamDuty::IsOwn(Duty); }
	EGloamDuty GetDuty() const { return Duty; }

protected:
	virtual float FilterHit(FGloamHit& Hit, AActor* Causer) override;
	virtual void Fall(AActor* Causer) override;                // also releases its attack token
	virtual void HurtShown(const FGloamHit& Hit, float Amount) override;

	FGloamFoeSpawn Spawn;
	FText FoeName;

	// ---- Everything below is internal to package 4.
	friend class AGloamBrain;
	friend class AGloamFoePatch;
	friend class AGloamFoeShot;
	friend class UGloamTraits;
	friend class UGloamPacks;                                  // trials of round four: Foes/GloamPack, Hero/GloamGuard
	friend class UGloamWild;                                   // animals that live for themselves: Foes/GloamWild
	friend class UGloamPowers;                                 // the three powers: World/GloamPowers, Foes/GloamHunters
	friend class UGloamHunters;
	friend class UGloamHireKeeper;                             // hired hands: World/GloamHireKeeper.h
	friend class UGloamGuard;
	friend struct FGloamTradesHand;                            // round six: World/GloamTradesHand.h
	friend struct FGloamFoeHand;                               // round four: Foes/GloamFoeHand.h
	friend struct FGloamChoicesHand;                           // names whoever comes back: World/GloamChoicesHand.h
	friend class AGloamRegionHazards;                          // a gulp swallows them, a clock tower holds them
	friend class AGloamRegionRooms;

	virtual void Tick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// What a kind of foe fills in.
	virtual void BuildBody() {}
	virtual bool CanAct() const { return true; }               // false: stand still and pick nothing
	virtual bool PickMove(float Distance, bool bClear, FGloamFoeMove& Out) { return false; }
	virtual void WindupBegan(const FGloamFoeMove& Move) {}
	virtual void StrikeBegan(const FGloamFoeMove& Move) {}
	virtual void StrikeTick(const FGloamFoeMove& Move, float Elapsed, float DeltaTime) {}
	virtual void MoveEnded(const FGloamFoeMove& Move, bool bCut) {}   // bCut: interrupted, so no blow
	virtual void AwakeTick(float DeltaTime) {}
	virtual bool Prowl(const AActor* Target, float Distance, bool bClear, FGloamProwl& Out) { return false; }  // true: Out is used
	virtual void FallShown();                                  // what flies about when it dies
	virtual void WokeUp();
	virtual void DozedOff() {}                                 // back to sleep: let go of whatever is tied to others
	virtual float TurnSpeed() const { return IsRooted() ? 40.f : 360.f; }  // degrees per second, towards what it watches
	virtual bool StrikesTogether() const { return false; }     // true: does not wait for others to finish their blow
	virtual bool MayFlank() const { return true; }             // comes in from a free side instead of queueing

	// Tools for them.
	AGloamBrain* GetBrain() const;
	AGloamWizard* GetHeroUp() const;                           // null when absent or fallen
	AActor* TargetActor() const;                               // a lure first, else the hero, else null
	FVector Feet() const;                                      // on the floor plane
	FVector FeetOf(const AActor* Actor) const;
	FVector FacingTo(const FVector& Point) const;              // unit vector on the floor plane, never zero
	FVector StopAtWall(const FVector& From, const FVector& Direction, float Length) const;
	bool SeesPoint(const FVector& Point) const;
	float GapTo(const AGloamCreature* Other) const;            // between the two bodies' sides
	bool Glide(AGloamCreature* Who, const FVector& Delta, bool bSlide) const;  // false when something stopped it

	FGloamHit MakeHit(float Share, EGloamElement Element, float Push = 0.f) const;
	AGloamCreature* Quarry() const;                            // what it hunts, when that can be hurt; else the hero
	float StrikeOne(AGloamCreature* Who, const FGloamHit& Hit);
	float StrikeHero(const FGloamHit& Hit);                    // each returns the health it took
	float StrikeCircle(const FVector& At, float Radius, const FGloamHit& Hit, bool bNeedSight = true);
	float StrikeLine(const FVector& From, const FVector& To, float HalfWidth, const FGloamHit& Hit);
	void NoteDealt(float Amount);                              // for traits that feed on damage

	void WarnCircle(const FVector& At, float Radius, float Seconds);
	void WarnLine(const FVector& From, const FVector& To, float Width, float Seconds);
	void CancelWarnings();

	void Stagger(float Seconds, bool bForce = false);          // bosses only when forced
	bool TakeToken();
	void DropToken();
	void Hasten(float Share, float Seconds);
	int32 CheerNearby(float Radius, float HealShare, float Haste, float Seconds);  // other foes, never bosses; returns count
	float TravelPace() const;                                  // chill, haste and traits
	float AttackPace() const;
	float Unhurried(float Seconds, float Least) const;         // for a PickMove: no trait shortens it to less than Least
	bool IsRooted() const { return Row.Speed <= 0.f; }
	float EventHealthShare() const;                            // what SpawnFoe multiplies in by itself on this floor
	AGloamFoe* Summon(EGloamFoeKind Kind, const FVector& At, float HealthShare = 1.f);

	// People wear a skinned body when package 8's mesh is there. False: build a puppet instead.
	bool TryDress(FName MeshName, EGloamStance Stance, float Height = 1.f);
	void Perform(EGloamAct What, const FGloamFoeMove& Move, float After = 0.35f);   // from the wind-up on; lands with the strike
	void Act(EGloamAct What, float Seconds, float Strike = 0.45f);                  // skinned bodies only, nothing on a puppet
	void StopActing();
	void Say(EGloamVoice What);
	void Bury(bool bOn);
	int32 PackPlace(int32& OutCount, float Radius) const;      // its place among awake foes of its kind nearby

	static TSubclassOf<AGloamFoe> SummonClass;                 // while set, ClassFor returns it; see AGloamUnderbloom

	UPROPERTY() TObjectPtr<UGloamTraits> TraitPart;
	UPROPERTY() TObjectPtr<UGloamBody> Figure;                 // null when it is a puppet
	FGloamFoeInfo Row;
	FRandomStream Dice;
	FVector AimPoint = FVector::ZeroVector;
	float BaseHit = 1.f;                                       // damage of a hit with share 1
	float NearLimit = 0.f;                                     // steps back when the target is closer
	float FarLimit = 120.f;                                    // walks up when it is further away

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	void WakeNeighbours();
	void RollName();
	bool MakeRoom();
	void SetAsleep(bool bOn);
	void WatchPrey(float DeltaTime);
	void Hunt(AGloamCreature* Who, float Seconds);

	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> FigureClothes;
	TWeakObjectPtr<AActor> LureActor;
	TArray<int32> Warnings;
	float LureLeft = 0.f;
	float HasteLeft = 0.f;
	float HasteShare = 0.f;
	float CallLeft = 0.f;                                      // time until it wakes its neighbours
	TWeakObjectPtr<AGloamCreature> Prey;                       // a companion of the hero that annoyed it
	float PreyLeft = 0.f;
	float PreyRest = 0.f;
	float PreyLook = 0.f;
	float VoiceRest = 0.f;
	float IdleVoice = 6.f;
	float FarFor = 0.f;                                        // seconds spent too far from the hero to matter
	FVector LastBlow = FVector::ZeroVector;
	EGloamElement LastElement = EGloamElement::Force;
	TWeakObjectPtr<AGloamFoe> Keeper;
	bool bAwake = false;
	bool bEager = false;
	bool bBuried = false;
	bool bGlass = false;
	bool bRaised = false;
	bool bHasToken = false;
	int32 WildPlace = INDEX_NONE;                              // its place in UGloamWild, none for all but animals
	bool bLiving = false;                                      // it lives for itself, the hero is none of its business
	EGloamDuty Duty = EGloamDuty::None;                        // what it does for its power
	float WarBite = 0.f;                                       // what its blows are worth between two powers
	TWeakObjectPtr<AGloamFoe> Opponent;                        // with a duty of its own: whom it goes for
};
