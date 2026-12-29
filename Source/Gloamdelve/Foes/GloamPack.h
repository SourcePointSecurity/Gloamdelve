// Foes that fight as one group with a leader (plan 3.4, and part 5 of Docs/DESIGN_V4.md).
//   Ten groups. The leader carries a banner light and gives the word; every word has one sound and one sign, so that it can be
//   learned. Runners wait on the sides until they are called, shields go in front, shooters keep a far ring and never shoot
//   through a friend, a mender stays behind the leader.
//   At half strength they fall back once and gather. When the leader falls, the others lose heart for two seconds, strike more
//   softly for a while and then fight as any foe does.
// Gloam.Trial.Pack puts the Serjeant's Watch in front of the hero, Gloam.Foes.Pack any of them. Gloam.Trial.Packs 0 keeps them off floors.
// A foe belongs to a group when FGloamFoeSpawn::Pack is above zero. For all others UGloamPacks::Ask says no at once.
#pragma once

#include "GloamFoe.h"
#include "Foes/GloamFoeHand.h"
#include "Subsystems/WorldSubsystem.h"
#include "GloamPack.generated.h"

class AGloamGameMode;
class UPointLightComponent;
class USceneComponent;
class UStaticMeshComponent;

enum class EGloamPackPhase : uint8 { Fight, Regroup, Shaken, Done };
enum class EGloamPackRole : uint8 { Leader, Healer, Runner, Shield, Shooter, Free };     // Free: fights as it always does, near the others
enum class EGloamPackWord : uint8 { None, Now, Back, CloseUp, Help, There, Count };
enum class EGloamGroup : uint8
{
	KelpHunt, SerjeantsWatch, BoarDrive, SunkenChoir, SalvageCrew, WickVigil, ReefNursery, SilentCourt,
	TinBeat, PearlDiggers,                  // Bellglass Town, the Sleeper
	Count
};

// What the group wants of one foe right now. Filled in by UGloamPacks::Ask, carried out by its brain.
struct FGloamPackOrder
{
	bool bHoldFire = false;                 // start no attack
	bool bMove = false;                     // walk as Walk or Goal says, not as it likes
	FGloamProwl Walk;
	AActor* Goal = nullptr;                 // walk up to this by the navmesh; before Walk
};

// ---------------------------------------------------------------- Rules, without a world

struct FGloamGroupMember
{
	EGloamFoeKind Kind = EGloamFoeKind::Siltling;
	EGloamPackRole Role = EGloamPackRole::Free;
	int32 Least = 1;
	int32 Most = 1;
};

struct FGloamGroupRow
{
	EGloamGroup Group = EGloamGroup::SerjeantsWatch;
	int32 FromFloor = 5;
	FGloamBiomeMask Homes = FGloamBiomeMask::Full();                     // bits of EGloamBiome
	bool bOnlyHome = false;                 // never met elsewhere, however deep
	EGloamFoeKind Leader = EGloamFoeKind::ShieldBailiff;
	float LeaderHealth = 1.5f;
	float LeaderSize = 1.f;                 // of its body, not of what it hits
	bool bStays = false;                    // guards its place and does not follow far
	FText LeaderName;
	TArray<FGloamGroupMember> Members;      // without the leader
};

namespace GloamPackRules
{
	inline constexpr float HalfStrength = 0.5f;
	inline constexpr float RegroupLeast = 1.5f;         // seconds
	inline constexpr float RegroupMost = 4.f;
	inline constexpr float ShakenSeconds = 2.f;
	inline constexpr float FrontReach = 420.f;          // a hero this near to the leader is busy with him
	inline constexpr float FrontMemory = 2.5f;          // seconds after a blow against the leader or his door
	inline constexpr float RushSeconds = 3.f;           // how long a runner stays let loose
	inline constexpr float Patience = 6.f;              // they do not wait for ever
	inline constexpr float HealerBehind = 230.f;
	inline constexpr float RunnerRing = 620.f;          // around the hero
	inline constexpr float RunnerTurn = 110.f;          // degrees off the leader, left and right
	inline constexpr float ShooterRing = 760.f;
	inline constexpr float ShooterTurn = 34.f;          // degrees between two of them
	inline constexpr float ShotLane = 60.f;             // a friend this near to the line of fire: no shot
	inline constexpr float ShieldAhead = 170.f;         // of whom they guard
	inline constexpr float ShieldFree = 260.f;          // a hero this near: they fight as they like
	inline constexpr float Cost = 6.2f;                 // of a floor's foe budget for the Serjeant's Watch: 2.2 + 2.0 + 2 x 1.0
	inline constexpr int32 FirstFloor = 3;
	inline constexpr int32 FromFloor = 5;               // the Serjeant's Watch, which fits everywhere
	inline constexpr int32 TwoFromFloor = 14;
	inline constexpr int32 ThreeFromFloor = 25;
	inline constexpr int32 EveryoneFrom = 35;           // from here on groups leave their homes

	inline constexpr float WordRest = 4.f;              // between two words of one leader
	inline constexpr float NowGap = 0.5f;               // between the first and the second runner
	inline constexpr float CloseSeconds = 3.f;
	inline constexpr float HelpSeconds = 1.6f;          // he calls this long, and can be stopped
	inline constexpr float HelpStop = 0.08f;            // of his health
	inline constexpr float HelpReach = 1800.f;
	inline constexpr float FireReach = 900.f;           // how far a runner goes to light a barrel
	inline constexpr float FireRadius = 230.f;          // of an oil barrel
	inline constexpr float FireWarning = 1.f;           // before its own fuse of half a second
	inline constexpr float LostShare = 0.2f;            // softer blows once the leader is gone
	inline constexpr float LostSeconds = 7.f;
	inline constexpr float AlarmReach = 350.f;          // nearer than this a member wakes although the leader has seen nothing

	// The way to a place on a ring around a point: round it and never straight through. Zero when it is there.
	FVector WayRound(const FVector& Here, const FVector& Centre, const FVector& Wanted, float Ring, float& OutLeft);
	FVector Turned(const FVector& Way, float Degrees);
	float Strength(TConstArrayView<FVector2f> HealthOfMost);        // X of Y for each one that set out, the fallen with 0
	TArray<FGloamFoeSpawn> Group(int32 Floor, const FVector& Middle, const FVector& ToHero, int32 Id);     // the Serjeant's Watch, the leader first

	const FGloamGroupRow& Row(EGloamGroup Which);
	EGloamPackRole RoleOf(EGloamGroup Which, EGloamFoeKind Kind);
	TArray<FGloamFoeSpawn> Muster(EGloamGroup Which, int32 Floor, const FVector& Middle, const FVector& ToHero, int32 Id, FRandomStream& Rng);   // the leader first
	float Price(TConstArrayView<FGloamFoeSpawn> Spawns);            // of a floor's foe budget
	EGloamGroup Pick(int32 Floor, EGloamBiome Biome, uint32 Without, FRandomStream& Rng);     // Count: none fits here yet
	int32 HowMany(int32 Floor, int32 Rooms);
	bool Knows(EGloamPackWord Word, int32 Floor, EGloamGroup Which, bool bAhead);   // bAhead: the Hunting Ground is one lesson further
	bool LaneClear(const FVector& From, const FVector& To, const FVector& Friend);
	FText GroupName(EGloamGroup Which);
}

struct FGloamPackMind
{
	EGloamPackPhase Phase = EGloamPackPhase::Fight;
	float Clock = 0.f;                                  // seconds in this phase
	bool bRegrouped = false;                            // once only

	bool Step(bool bLeaderUp, float Strength, bool bGathered, float DeltaTime);      // true: a new phase has begun
};

struct FGloamRunnerMind
{
	float Waited = 0.f;
	float RushLeft = 0.f;
	float SentIn = 0.f;                                 // above zero: called, and off in a moment

	void Step(bool bFrontBusy, bool bStruck, float DeltaTime);
	bool MayRush() const { return RushLeft > 0.f; }
	void Send(float Seconds) { SentIn = FMath::Max(Seconds, 0.001f); }
	void CallBack() { Waited = 0.f; RushLeft = 0.f; SentIn = 0.f; }
};

// ---------------------------------------------------------------- In the world

UCLASS()
class UGloamPacks : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UGloamPacks* Get(const UObject* WorldContext);
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	void Join(AGloamFoe& Foe);                          // SpawnAs calls this for a foe with a group
	static bool Ask(AGloamFoe& Foe, const AActor& Target, float Distance, bool bClear, FGloamPackOrder& Out);     // the brain, before it decides
	static void DoorStruck(const AGloamFoe& Holder);    // a blow that the leader's door has taken
	static bool IsLeader(const AGloamFoe& Foe);         // of its group, also in the moment it falls
	static bool Holds(const AGloamFoe& Foe, double FarSquared);     // a sleeper stays down: its leader has not seen the hero yet
	static bool IsRoused(const AGloamFoe& Foe);         // somebody of its group is up and knows of the hero

	// Adds groups to the foes of a floor and takes the rooms they stand in. Returns what they cost; 0 while the switch is off.
	static float Plan(const FGloamFloorInfo& Info, TArray<TArray<FIntPoint>>& Homes, TArray<FGloamFoeSpawn>& Waiting);
	static int32 NextId(EGloamGroup Which = EGloamGroup::SerjeantsWatch);     // the number also says which group it is
	static EGloamGroup GroupOf(int32 Id);

	bool Prompt(EGloamPackWord Word);                   // for the console: the nearest awake leader says this now

private:
	struct FMember
	{
		TWeakObjectPtr<AGloamFoe> Foe;
		EGloamPackRole Role = EGloamPackRole::Runner;
		FGloamRunnerMind Rush;
		int32 Place = 0;                                // among those of its role
		float Side = 1.f;
		float StruckLeft = 0.f;
		float FleeLeft = 0.f;
		float MaxHealth = 1.f;
	};

	struct FPack
	{
		int32 Id = 0;
		EGloamGroup Which = EGloamGroup::SerjeantsWatch;
		TArray<FMember> Members;
		FGloamPackMind Mind;
		FVector Rally = FVector::ZeroVector;
		FVector Home = FVector::ZeroVector;
		float FrontLeft = 0.f;                          // above zero: the front was struck a moment ago
		float HealLeft = 4.f;
		float WakeLeft = 0.f;
		float WordRest = 3.f;
		float NowRest = 0.f;
		float FlareLeft = 0.f;
		float CloseLeft = 0.f;
		float HelpLeft = 0.f;
		float HelpHealth = 0.f;
		float HeartLeft = 0.f;                          // led by a boss: it staggers, and they stand and look
		float FireLeft = 0.f;
		float FireLook = 0.f;
		FVector FireAt = FVector::ZeroVector;
		TWeakObjectPtr<AGloamFoe> FireRunner;
		FGloamOwnMark FireMark;
		TWeakObjectPtr<UPointLightComponent> Light;
		TWeakObjectPtr<UStaticMeshComponent> Lamp;
		int32 Pole = 0;
		int32 Embers = 0;
		bool bHelped = false;
		bool bBossLed = false;
		bool bBossDown = false;                         // it was staggered a moment ago
	};

	bool Order(FPack& Pack, FMember& Me, const AActor& Target, float Distance, bool bClear, FGloamPackOrder& Out);
	void StepPack(FPack& Pack, float DeltaTime);
	void StepWords(FPack& Pack, AGloamFoe& Leader, const AGloamWizard* Hero, float DeltaTime);
	bool TryWord(FPack& Pack, AGloamFoe& Leader, const AGloamWizard& Hero, EGloamPackWord Word);      // false: not the moment for it
	void Say(FPack& Pack, AGloamFoe& Leader, EGloamPackWord Word);
	void StepFire(FPack& Pack, float DeltaTime);
	void Answer(FPack& Pack, const AGloamFoe& Leader);  // the call for help was heard
	void PhaseBegan(FPack& Pack);
	void Heal(FPack& Pack, float Share);
	void RaiseBanner(FPack& Pack, AGloamFoe& Leader);
	void LowerBanner(FPack& Pack);
	void MemberHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit);
	void WatchBoss();                                   // from floor 20 two of them call a group of their own
	FVector RallyPoint(const AGloamFoe& Leader, const FVector& Hero) const;
	static void Walk(const AGloamFoe& Foe, const FVector& Centre, const FVector& Wanted, float Ring, float Pace, FGloamPackOrder& Out);
	static FMember* FindRole(FPack& Pack, EGloamPackRole Role);     // the first one that still stands
	static AGloamFoe* Guarded(FPack& Pack);             // the mender, else the leader
	static int32 NumOf(const FPack& Pack, EGloamPackRole Role);
	FPack* PackOf(int32 Id);

	TArray<FPack> Packs;
	TWeakObjectPtr<AGloamFoe> BossWatched;
	float BossLook = 0.f;
	bool bBossCalled = false;
};
