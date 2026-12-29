// Runs every spell and every Storied power of the wizard: queueing, cooldowns, costs, delayed parts and damage.
#pragma once

#include "GloamTypes.h"
#include "Components/ActorComponent.h"
#include "GloamKit.h"
#include "Hero/GloamFeel.h"
#include "GloamSpellCaster.generated.h"

class AGloamCreature;
class AGloamWizard;
class UStaticMeshComponent;
class UGloamHero;
class UGloamPathBook;
class UGloamPathSkill;
class UGloamForgeHand;
class UGloamPowers4;
class UGloamSecondHand;
class UGloamSpellCaster;
struct FGloamDartPlan;

// Says which skill the strikes inside a scope belong to, so that its lenses and UGloamKit::Struck work.
// The caster does this by itself for Begin, Cast, Later, Blast and its own actors. An actor or a machine of a kit that
// strikes in its Tick puts one line at the top of it, and it is enough that Remember was called for it inside Cast:
//     const FGloamCredit Credit(Source(), this);
// Without it the caster finds the skill by the amount that HitOf gave out, which works as long as nobody changed the amount.
struct FGloamCredit
{
	FGloamCredit(UGloamSpellCaster* InCaster, EGloamSpell Spell);         // None: a blow that belongs to no skill
	FGloamCredit(UGloamSpellCaster* InCaster, const AActor* Thing);       // the skill that made it
	~FGloamCredit();
	FGloamCredit(const FGloamCredit&) = delete;
	FGloamCredit& operator=(const FGloamCredit&) = delete;

private:
	TWeakObjectPtr<UGloamSpellCaster> Caster;
	EGloamSpell Before = EGloamSpell::None;
	int32 DepthBefore = 0;
	bool bKnownBefore = false;
};

UCLASS()
class UGloamSpellCaster : public UActorComponent
{
	GENERATED_BODY()

public:
	UGloamSpellCaster();

	// The wizard drives this by hand, after it has worked out the aim.
	void Step(float DeltaTime, uint32 Held, bool bMayCast);
	void Press(int32 Bit);                                      // 0 is Lamp Dart, 1..5 the spell buttons
	void Interrupt();                                           // Slipstep: drops a cast that has not gone off yet
	void Reset();                                               // removes everything in flight and all cooldowns
	void WardSpent();                                           // the ward broke under a hit
	void SlipstepBegan(const FVector& From);

	float CooldownLeft(EGloamSpell Spell) const;
	float CooldownFraction(EGloamSpell Spell) const;
	bool CanAfford(EGloamSpell Spell) const;
	bool HasPower(EGloamPower Power) const;
	// How strong a power is: 1.15 on a thing improved to the end, 0.6 when it is only lent, 0.5 from the museum wall. One in all
	// other cases, also when the hero does not have it, so ask HasPower first. See Rules/GloamCraft.h.
	float PowerShare(EGloamPower Power) const;
	float PowerSkill(EGloamPower Power) const;                  // factor on the harm of a skill that such a power changes as a whole
	int32 PowerCount(EGloamPower Power, int32 Full) const;      // as many things as it adds, at least one
	bool CastRecently() const { return SinceCast < 0.45f || Current != EGloamSpell::None || Channel != EGloamSpell::None; }
	bool IsWindingUp() const { return Current != EGloamSpell::None && !Casting.HasStruck(); }
	void NoteFight() { SinceFight = 0.f; }
	bool HasStone(EGloamKeystone Stone) const;
	bool HasSet(EGloamSetPower Power) const;
	const FGloamLensEffect& LensOn(EGloamSpell Spell) const;    // kept until the hero changes
	EGloamSpell CastingNow() const { return Current; }
	EGloamElement ElementOf(EGloamSpell Spell) const;           // its own, or the one a lens gives it
	float WalkShare() const;                                    // share of full speed that the cast in progress leaves
	float SinceLanded() const { return SinceHit; }              // seconds since a blow of the hero took health
	bool IsEcho() const { return bEchoing; }                    // inside the Cast of an echo: free, no cooldown
	uint64 BlowNow() const;                                     // the same number for all that one blow strikes, for the hit stop
	void ForceCast(EGloamSpell Spell);                          // for the console: fills the gauge and clears the cooldown first
	static EGloamMote MoteOf(EGloamElement Element);            // the particle that suits an element
	bool WardTurnsShots() const { return WardLeft > 0.f && WardRank >= 5; }
	int32 RankOf(EGloamSpell Spell) const;

	// Damage. Each victim rolls its own crit.
	float Strike(AGloamCreature* Victim, FGloamHit Hit, bool bForceCrit = false);
	TArray<AGloamCreature*> StrikeCircle(const FVector& Centre, float Radius, const FGloamHit& Hit,
		const AGloamCreature* Skip = nullptr, float CritInside = 0.f);
	float PowerDamage(float Multiple, EGloamElement Element) const;
	void Gather(const FVector& Centre, float Radius, TArray<AGloamCreature*>& Out) const;   // standing foes, no wall check
	bool CanSee(const FVector& From, const AGloamCreature* Foe) const;
	void GainMana(float Amount);
	void TimedWard(float Share, float Seconds);                 // temporary ward, shared with Guard lenses
	void LaunchDart(const FGloamDartPlan& Plan);
	void Remember(AActor* Actor);                               // so that Reset can remove it
	AGloamWizard* GetWizard() const;

	// For class kits.
	UGloamKit* GetKit() const { return Kit; }                   // null for the Wizard
	void SetHeroClass(EGloamHeroClass Which);                       // makes the kit; the wizard calls it when the hero changes

	// The second calling. These are in GloamSecondHand.cpp.
	UGloamKit* GetSecondKit() const { return SecondKit; }       // of the class that lends; null without one, and for the Wizard's spells
	EGloamHeroClass GetSecondClass() const { return SecondClass; }     // Count: none
	void SetSecondClass(EGloamHeroClass Which);
	UGloamKit* KitOf(EGloamSpell Spell) const;                  // whose skill it is; null: a spell of the Wizard, which this caster does itself
	bool IsLent(EGloamSpell Spell) const;
	float GiftScale(EGloamSpell Spell) const;                   // for what a skill gives outside its own numbers: 0.7 when it is borrowed
	float PriceScale(EGloamSpell Spell) const;                  // and for what it costs outside of them: the factor of the pair
	template <typename T> T* FindKit() const                    // of that class, whichever hand it belongs to
	{
		T* Own = ::Cast<T>(Kit.Get());
		return Own ? Own : ::Cast<T>(SecondKit.Get());
	}
	UGloamSecondHand* Hand() const;                             // null for a caster that has no hero
	void Later(float Seconds, TFunction<void()> Do) { After(Seconds, MoveTemp(Do)); }   // dropped by Reset
	FVector PickGround(float Range, float Delay = 0.f) const { return GroundTarget(Range, Delay); }
	FGloamHit HitOf(EGloamSpell Spell, float Share = 1.f) const;    // lenses, DamageFactor and BuildFactor are inside
	void Blast(const FVector& Centre, float Radius, float Seconds, const FGloamHit& Hit);  // a ring that hits as it passes
	void ClearCooldown(EGloamSpell Spell);                      // ready at once; inside Cast it means "do not start one"
	bool IsHeldDown(EGloamSpell Spell) const;                   // its button is down right now
	EGloamSpell HeldSkill() const { return Channel; }           // Riptide while it runs, else None
	bool InFight() const { return SinceFight < 4.f; }           // dealt or took a blow in the last four seconds

	static FVector Raised(const FVector& At);                   // the height at which spells travel
	static void Tint(UStaticMeshComponent* Part, const FLinearColor& Colour, float Glow);

	FGloamPowerMask DebugPowers;                                     // set by the console command Gloam.Power only
	TSet<EGloamKeystone> DebugStones;                                     // and Gloam.Keystone
	TSet<EGloamSetPower> DebugSets;                                       // and Gloam.SetPower

private:
	friend struct FGloamFloorHand;                             // a floor that is kept: World/GloamFloorKeeper.h
	friend class AGloamWizard;
	friend class UGloamPathBook;
	friend class UGloamPathSkill;
	friend class UGloamSecondHand;
	friend class UGloamWizardPath;
	friend class UGloamForgeHand;
	friend class UGloamPowers4;
	friend class UGloamLifeHand;
	friend struct FGloamCredit;
	friend struct FGloamPracticeHand;                          // whose blow is landing on a dummy: World/GloamPractice.h
	friend struct FGloamWizardCommands;

	// Whose blow it is, and how many bursts of a Shatter lens lie before it.
	struct FBy
	{
		EGloamSpell Spell = EGloamSpell::None;
		int32 Depth = 0;
		bool bKnown = false;
	};
	struct FLater
	{
		float Left = 0.f;
		TFunction<void()> Do;
		FBy By;
	};
	struct FMade
	{
		TWeakObjectPtr<AActor> Actor;
		FBy By;
	};
	struct FFate                                                // a foe that burns from a skill with a Shatter lens
	{
		FBy By;
		float Until = 0.f;
	};
	struct FGiven                                               // what HitOf handed out lately
	{
		float Amount = 0.f;
		EGloamElement Element = EGloamElement::Force;
		EGloamSpell Spell = EGloamSpell::None;
		float When = -100.f;
	};
	struct FTuned                                               // numbers with lenses, kept until the hero changes
	{
		FGloamSpellNumbers Numbers;
		FGloamLensEffect Effect;
		float DamageShare = 1.f;                                // against the same skill without lenses
		bool bSet = false;
	};
	struct FWave                                                // a ring that hits as it passes
	{
		FVector Centre = FVector::ZeroVector;
		float Radius = 0.f;
		float Time = 0.f;
		float Seconds = 0.2f;
		FGloamHit Hit;
		TArray<TWeakObjectPtr<AGloamCreature>> Struck;
		FBy By;
		uint64 Blow = 0;                                        // all that it passes are struck by one blow
	};
	struct FChain
	{
		FVector At = FVector::ZeroVector;
		TArray<TWeakObjectPtr<AGloamCreature>> Trail;
		int32 JumpsLeft = 0;
		float Reach = 500.f;
		float Wait = 0.f;
		FGloamHit Hit;
		bool bMayReturn = false;
		bool bLongJolt = false;
		FBy By;
	};

	struct FBurn                                                // what a foe burns with, for Everburning
	{
		float Raw = 0.f;                                        // the hit that lit it
		float Until = 0.f;
	};

	EGloamSpell SpellOnBit(int32 Bit) const;
	bool IsBasic(EGloamSpell Spell) const { return Spell != EGloamSpell::None && Spell == BasicSpell; }
	float StoneFactor(bool bForWard) const;                     // Glass Mind, Lens Ward at rank 10 and the Night Watch
	void ForgetTuned();
	const FTuned& TunedOf(EGloamSpell Spell) const;
	FBy ByNow() const;
	void SetCredit(const FBy& By);
	FBy MakerOf(const AActor* Thing) const;
	FBy Trace(const FGloamHit& Hit) const;                      // finds the skill of a blow that nobody claimed
	void EndCast();
	bool GoOff(EGloamSpell Spell);                              // what a cast does, without cost and cooldown
	void EchoCast(EGloamSpell Spell);
	void LendWard(float Share);
	void Burst(const FVector& At, const FBy& By, float Multiple);
	void Feel(AGloamCreature* Victim, const FGloamHit& Hit, float Share, bool bHeavy, EGloamSpell Which);   // hit stop, kick and rumble
	void AnswerKelp(AActor* Causer, float Amount, EGloamElement Element, bool bLoud);
	bool MayStart(EGloamSpell Spell) const;
	void EndChannel();
	void StepChannel(float DeltaTime);
	void Watch(AGloamCreature* Who);
	void FoeFell(AGloamCreature* Who, AActor* Causer);
	void SpreadFire(const FVector& From, float Raw);
	void Bolt(const FVector& From, const FVector& To, float Width, EGloamElement Element) const;   // a crooked line
	int32 Smash(const FVector& Centre, float Radius) const;
	void WindUp(EGloamSpell Spell);                             // light, motes and act of a Wizard spell
	FGloamSpellNumbers Numbers(EGloamSpell Spell) const;
	float FullCooldown(EGloamSpell Spell) const;
	float SpellDamage(EGloamSpell Spell) const;
	FGloamHit MakeHit(EGloamSpell Spell, float Amount) const;
	bool Ready(EGloamSpell Spell) const;
	bool Begin(EGloamSpell Spell, bool bQuiet = false);         // quiet: a held button, which must not grumble
	bool Release(EGloamSpell Spell);
	void After(float Seconds, TFunction<void()> Do);
	void StepWaves(float DeltaTime);
	void StepChains(float DeltaTime);
	void EndWard(bool bBroken);
	void Refuse();
	void Jolt(AGloamCreature* Victim);
	FVector GroundTarget(float Range, float FallDelay) const;
	AGloamCreature* TetherTarget(float Range) const;

	void CastDart();
	void CastLance();
	void LanceLine(const FVector& From, const FVector& To, float HalfWidth, float Amount, bool bJolts);
	void CastRing();
	void RingWave(float Radius, float Amount);
	bool CastTether();
	void CastPool();
	void CastWard();
	void CastLodestar();
	void DropStar(const FVector& At, float Delay, float Scale);
	void CastOrrery();

	float Left[GloamCount<EGloamSpell>()] = {};
	float Total[GloamCount<EGloamSpell>()] = {};

	EGloamSpell Current = EGloamSpell::None;                    // the cast in progress
	FGloamCastClock Casting;
	FGloamPressMemory Memory;                                   // the newest press, dodge or skill; the wizard writes the dodges
	float SinceCast = 10.f;
	float SinceHit = 10.f;
	float RefuseLeft = 0.f;

	mutable FTuned Tuned[GloamCount<EGloamSpell>()];
	mutable TWeakObjectPtr<const UGloamHero> TunedFor;

	static constexpr int32 GivenRoom = 48;
	mutable FGiven Given[GivenRoom];
	mutable int32 GivenNext = 0;

	EGloamSpell Credited = EGloamSpell::None;                   // whose blows these are, while bCredited
	bool bCredited = false;
	int32 ShatterDepth = 0;
	TWeakObjectPtr<AGloamCreature> Felling;                     // under the blow right now
	FBy FellingBy;
	TMap<TWeakObjectPtr<AGloamCreature>, FFate> Fated;
	int32 BurstsDue = 0;
	bool bEchoing = false;
	float LentLeft = 0.f;                                       // ward of a Guard lens
	float LentAmount = 0.f;
	float NightLeft = 0.f;
	uint64 WaveBlow = 0;                                        // while a ring strikes: the blow that sent it out
	float KickRest = 0.f;
	float RumbleRest = 0.f;

	int32 DartCount = 0;
	float WardLeft = 0.f;
	int32 WardRank = 0;

	TArray<FLater> Laters;
	TArray<FWave> Waves;
	TArray<FChain> Chains;
	TArray<FMade> Made;
	TWeakObjectPtr<AActor> Orrery;

	EGloamSpell BasicSpell = EGloamSpell::LampDart;
	EGloamHeroClass ClassNow = EGloamHeroClass::Wizard;
	EGloamSpell Channel = EGloamSpell::None;                    // the held skill that is running
	float ChannelTime = 0.f;
	uint32 HeldNow = 0;
	bool bInCast = false;                                       // inside the kit's Cast
	bool bWaived = false;                                       // the kit wants no cooldown this time
	float SinceFight = 10.f;
	float Clock = 0.f;
	float WatchLeft = 0.f;
	int32 HitDepth = 0;
	float ManaSpent = 0.f;                                      // Deep Current: towards the next free spell
	bool bSurge = false;                                        // Deep Current: the next spell is free and larger
	float SurgeSize = 1.f;                                      // above 1 only while that spell goes off
	float SurgePulse = 0.f;
	TMap<TWeakObjectPtr<AGloamCreature>, FBurn> Burning;
	EGloamHeroClass SecondClass = EGloamHeroClass::Count;
	mutable TWeakObjectPtr<UGloamSecondHand> HandNow;
	UPROPERTY() TObjectPtr<UGloamKit> SecondKit;
	UPROPERTY() TObjectPtr<UGloamKit> Kit;
	UPROPERTY() TObjectPtr<UGloamPathBook> Paths;               // skills that took a path; made by SetHeroClass
	UPROPERTY() TObjectPtr<UGloamPowers4> Powers4;              // the arsenal of round four; made there too
	UPROPERTY() TObjectPtr<UGloamForgeHand> Forge;              // rows of the weapon families, and what single pieces do; made there too
};
