#include "Hero/GloamHarrierKit.h"

#include "Hero/GloamHound.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathsHarrier.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamWizard.h"

namespace GloamHarrierLocal
{
	constexpr float BarbSpeed = 2200.f;
	constexpr float VolleySpeed = 1900.f;
	constexpr float VolleyDegrees = 50.f;
	constexpr float SplitShare = 0.4f;
	constexpr float PatienceSeconds = 0.7f;
	constexpr float PatienceScale = 2.5f;
	constexpr float SmokeShotScale = 2.f;
	constexpr float SmokeSpeed = 1.25f;
	constexpr float PackShare = 0.35f;
	constexpr float SlipSmokeRadius = 240.f;
	constexpr float SlipSmokeSeconds = 2.f;
	constexpr float SnarePull = 400.f;
	constexpr float SnareRoot = 2.5f;
	constexpr float JoltReach = 450.f;
	constexpr float BarbSpread = 7.f;          // degrees between two barbs of a Split lens
	constexpr float SpearSpread = 9.f;
	constexpr float PackRange = 1000.f;        // Old Huntress: how far away the hound still answers a volley

	struct FTiming
	{
		float Lead;                            // from the press to the moment it happens
		float Whole;                           // until the next skill may begin
		float Act;                             // length of the move; longer than Whole, so it can ring out
		EGloamAct Move;
	};

	FTiming Timing(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::BarbShot:       return { 0.06f, 0.20f, 0.34f, EGloamAct::Shoot };
		case EGloamSpell::FanVolley:      return { 0.10f, 0.32f, 0.50f, EGloamAct::Volley };
		case EGloamSpell::ReelSnare:      return { 0.14f, 0.35f, 0.55f, EGloamAct::Place };
		case EGloamSpell::HoundCall:      return { 0.05f, 0.25f, 0.55f, EGloamAct::Shout };
		case EGloamSpell::SmokeLamp:      return { 0.05f, 0.30f, 0.55f, EGloamAct::Place };
		case EGloamSpell::PinningHarpoon: return { 0.20f, 0.50f, 0.70f, EGloamAct::Shoot };
		case EGloamSpell::GullFlock:      return { 0.15f, 0.40f, 0.70f, EGloamAct::CastUp };
		case EGloamSpell::BarbRain:       return { 0.22f, 0.50f, 0.80f, EGloamAct::CastUp };
		default:                          return { 0.12f, 0.35f, 0.40f, EGloamAct::CastOne };
		}
	}
}

// ---------------------------------------------------------------- Small tools

void UGloamHarrierKit::Soon(float Seconds, TFunction<void()> Do)
{
	if (Caster)
	{
		TWeakObjectPtr<UGloamHarrierKit> Weak(this);
		Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
		{
			if (Weak.IsValid())
			{
				Todo();
			}
		});
	}
}

bool UGloamHarrierKit::InSmoke() const
{
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	if (bVeiled)
	{
		return true;
	}
	for (const TWeakObjectPtr<AGloamSmoke>& Entry : Smokes)
	{
		const AGloamSmoke* Each = Entry.Get();
		if (Each && Each->Covers(Me->GetActorLocation()))
		{
			return true;
		}
	}
	return false;
}

float UGloamHarrierKit::DamageFactor(EGloamSpell Spell) const
{
	const bool bShot = Spell == EGloamSpell::BarbShot || Spell == EGloamSpell::FanVolley || Spell == EGloamSpell::PinningHarpoon;
	return bShot ? ShotBoost : 1.f;
}

void UGloamHarrierKit::ReadyShot(int32 Rank)
{
	using namespace GloamHarrierLocal;
	ShotBoost = 1.f;
	SinceShot = 0.f;
	const AGloamWizard* Me = Hero();
	if (!Me || Caster->IsEcho())
	{
		return;                                                // an echo neither gets the held breath nor uses it up
	}
	if (StillFor >= PatienceSeconds && GloamKitLib::HasStone(this, EGloamKeystone::ColdPatience))
	{
		ShotBoost *= PatienceScale;
	}
	if (bSmokeShot && InSmoke())
	{
		bSmokeShot = false;
		ShotBoost *= SmokeBonus;
	}
	StillFor = 0.f;
	bPatient = false;
	if (ShotBoost > 1.f)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Ember, Me->HandAt(true), Me->GetAim(), 14, 420.f, 0.4f);
		}
		GloamKitLib::Buzz(this, 0.35f, 0.07f);
	}
}

// ---------------------------------------------------------------- From press to shot

void UGloamHarrierKit::Begin(EGloamSpell Spell, float& OutLead, float& OutWhole)
{
	AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return;
	}
	GloamHarrierLocal::FTiming Times = GloamHarrierLocal::Timing(Spell);
	UGloamPowers4::Pace(Caster, Spell, Times.Lead, Times.Whole, Times.Act);
	OutLead = Times.Lead;
	OutWhole = Times.Whole;
	const float Rate = FMath::Max(GloamKitLib::SheetOf(this).CastRate, 0.1f);
	Me->Perform(Times.Move, Times.Act / Rate, Times.Lead / Times.Act);
	if (Spell == EGloamSpell::PinningHarpoon)
	{
		Me->GlowHand(Caster->ElementOf(Spell), 0.7f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(UGloamSpellCaster::MoteOf(Caster->ElementOf(Spell)), Me->HandAt(true), FVector::UpVector, 10, 160.f, 1.f, 0.7f);
		}
	}
	else if (Spell == EGloamSpell::BarbRain)
	{
		Me->GlowHand(Caster->ElementOf(Spell), 0.7f);
	}
}

float UGloamHarrierKit::WalkWhileCasting(EGloamSpell Spell) const
{
	switch (Spell)
	{
	case EGloamSpell::BarbShot:       return 0.95f;             // the class of speed: shoots on the run
	case EGloamSpell::HoundCall:
	case EGloamSpell::SmokeLamp:      return 1.f;
	case EGloamSpell::FanVolley:
	case EGloamSpell::ReelSnare:      return 0.85f;
	case EGloamSpell::PinningHarpoon: return 0.5f;
	default:                          return Super::WalkWhileCasting(Spell);
	}
}

bool UGloamHarrierKit::Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (!Hero() || !Caster)
	{
		return false;
	}
	switch (Spell)
	{
	case EGloamSpell::BarbShot:       Shoot(Numbers, Rank); return true;
	case EGloamSpell::FanVolley:      Volley(Numbers, Rank); return true;
	case EGloamSpell::ReelSnare:      Snare(Numbers, Rank); return true;
	case EGloamSpell::HoundCall:      return CallHound(Numbers, Rank);
	case EGloamSpell::SmokeLamp:      Lamp(Numbers, Rank); return true;
	case EGloamSpell::PinningHarpoon: Harpoon(Numbers, Rank); return true;
	case EGloamSpell::GullFlock:      Flock(Numbers, Rank); return true;
	case EGloamSpell::BarbRain:       Rain(Numbers, Rank); return true;
	default:                          return false;
	}
}

void UGloamHarrierKit::Interrupted(EGloamSpell Spell)
{
	ShotBoost = 1.f;
}

// ---------------------------------------------------------------- Each frame

void UGloamHarrierKit::Step(float DeltaTime, uint32 Held)
{
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return;
	}
	Smokes.RemoveAll([](const TWeakObjectPtr<AGloamSmoke>& Each) { return !Each.IsValid(); });

	SinceShot += DeltaTime;
	StillFor = Me->GetVelocity().Size2D() < 20.0 && !Me->IsRushing() ? StillFor + DeltaTime : 0.f;
	const bool bNow = StillFor >= GloamHarrierLocal::PatienceSeconds && GloamKitLib::HasStone(this, EGloamKeystone::ColdPatience);
	if (bNow && !bPatient)
	{
		// The breath is held: one quiet sign, so the player knows without a number.
		const FVector Feet = GloamKitLib::FeetOf(Me);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(Feet, 85.f, 0.25f, EGloamElement::Ember);
			Fx->Cue(EGloamCue::LockOn, Feet, 0.8f);                    // also for who plays without a pad that shakes
			Fx->Motes(EGloamMote::Glint, Me->HandAt(true), FVector::UpVector, 6, 70.f, 1.f, 0.8f, FLinearColor(1.f, 0.7f, 0.35f));
		}
		GloamKitLib::Buzz(this, 0.12f, 0.05f);
	}
	bPatient = bNow;
	KeepHounds(DeltaTime);
}

void UGloamHarrierKit::LendHound(float Seconds)
{
	HoundStays = FMath::Max(HoundStays, Seconds + GloamSecondHandRules::HoundAfter);
	Hounds.RemoveAll([](const TWeakObjectPtr<AGloamHound>& Each) { return !Each.IsValid(); });
	const int32 Wanted = Caster && Caster->HasPower(EGloamPower::TwinHounds) ? 2 : 1;
	while (Hounds.Num() < Wanted)                              // both at once: the call that brings them needs them
	{
		AGloamHound* Pup = Caster ? AGloamHound::Whelp(Caster, Hounds.Num()) : nullptr;
		if (!Pup)
		{
			break;
		}
		Hounds.Add(Pup);
	}
}

void UGloamHarrierKit::KeepHounds(float DeltaTime)
{
	if (IsSecond() && HoundStays > 0.f)
	{
		// While a path leads it, its last seconds do not begin.
		const bool bLed = Hounds.ContainsByPredicate([](const TWeakObjectPtr<AGloamHound>& Each) { return Each.IsValid() && Each->IsLed(); });
		HoundStays = bLed ? FMath::Max(HoundStays - DeltaTime, GloamSecondHandRules::HoundAfter) : HoundStays - DeltaTime;
	}
	HoundCheck -= DeltaTime;
	if (HoundCheck > 0.f)
	{
		return;
	}
	HoundCheck = 0.4f;
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Mode && !Mode->IsFloorReady())
	{
		return;
	}
	Hounds.RemoveAll([](const TWeakObjectPtr<AGloamHound>& Each) { return !Each.IsValid(); });
	const int32 Wanted = IsSecond() && HoundStays <= 0.f ? 0 : (Caster->HasPower(EGloamPower::TwinHounds) ? 2 : 1);
	while (Hounds.Num() > Wanted)
	{
		if (AGloamHound* Extra = Hounds.Pop().Get())
		{
			Extra->Vanish();
		}
	}
	if (Hounds.Num() < Wanted)
	{
		if (AGloamHound* Pup = AGloamHound::Whelp(Caster, Hounds.Num()))
		{
			Hounds.Add(Pup);
		}
	}
}

void UGloamHarrierKit::Reset()
{
	for (const TWeakObjectPtr<AGloamHound>& Entry : Hounds)
	{
		if (AGloamHound* Each = Entry.Get())
		{
			Each->Destroy();
		}
	}
	Hounds.Reset();
	Snares.Reset();                                             // the caster removes these two itself
	Smokes.Reset();
	HoundCheck = 0.f;
	HoundStays = 0.f;
	Shots = 0;
	ShotBoost = 1.f;
	bSmokeShot = false;
	StillFor = 0.f;
	bPatient = false;
	bVeiled = false;
}

void UGloamHarrierKit::SheetChanged()
{
	for (const TWeakObjectPtr<AGloamHound>& Entry : Hounds)
	{
		if (AGloamHound* Each = Entry.Get())
		{
			Each->Grow(false);
		}
	}
	HoundCheck = 0.f;                                           // the second hound may have come or gone with an item
}

float UGloamHarrierKit::MoveFactor() const
{
	float Pace = InSmoke() ? GloamHarrierLocal::SmokeSpeed : 1.f;
	for (const TWeakObjectPtr<UGloamHarrierPath>& Entry : Ways)
	{
		const UGloamHarrierPath* Each = Entry.Get();
		Pace = Each ? FMath::Max(Pace, Each->Pace()) : Pace;    // the fastest counts; they do not add up
	}
	return Pace;
}

// ---------------------------------------------------------------- Barb Shot

void UGloamHarrierKit::Shoot(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamHarrierLocal;
	ReadyShot(Rank);
	const FVector Way = GloamKitLib::ShotAim(Caster, BarbSpeed);
	FGloamBarbPlan Plan;
	Plan.From = GloamKitLib::Muzzle(Caster, Way);
	Plan.Speed = BarbSpeed;
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 1500.f;
	Plan.Pierce = Rank >= 5 ? 1 : 0;
	Plan.FocusPerHit = Numbers.Mana < 0.f ? -Numbers.Mana : 3.f;
	Plan.SplitShare = Caster->HasPower(EGloamPower::SplitBarb) ? SplitShare * Caster->PowerShare(EGloamPower::SplitBarb) : 0.f;
	Shots += Caster->IsEcho() ? 0 : 1;
	Plan.bSureCrit = Rank >= 10 && Shots % 5 == 0;
	Plan.Size = ShotBoost > 1.f ? 1.5f : 1.f;
	Plan.Hit = Caster->HitOf(EGloamSpell::BarbShot);
	Plan.Hit.PushSpeed = 40.f;
	UGloamPowers4::DressBolt(Caster, Plan);
	ShotBoost = 1.f;
	const int32 Bolts = FMath::Clamp(Numbers.Count, 1, 7);
	const float Apart = UGloamPowers4::Spread(Caster, BarbSpread);
	for (int32 Index = 0; Index < Bolts; ++Index)
	{
		Plan.Direction = FRotator(0.f, (Index - 0.5f * (Bolts - 1)) * Apart, 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Plan);
	}

	const FVector Bow = Hero()->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Splinter, Bow, Way, 2, 260.f, 0.3f, 0.5f);
	}
	GloamKitLib::Say(this, EGloamCue::BowShot, Bow, (Plan.bSureCrit || Plan.Size > 1.f ? 0.82f : 1.f) * FMath::FRandRange(0.95f, 1.06f));
	GloamKitLib::Buzz(this, 0.08f, 0.03f);
}

// ---------------------------------------------------------------- Fan Volley

void UGloamHarrierKit::Volley(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamHarrierLocal;
	ReadyShot(Rank);
	const FVector Way = GloamKitLib::ShotAim(Caster, VolleySpeed);
	const int32 Bolts = FMath::Clamp(Numbers.Count > 0 ? Numbers.Count : (Rank >= 5 ? 9 : 7), 1, 24);
	FGloamBarbPlan Plan;
	Plan.From = GloamKitLib::Muzzle(Caster, Way);
	Plan.Speed = VolleySpeed;
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 1100.f;
	Plan.bReturns = Rank >= 10;
	Plan.Size = ShotBoost > 1.f ? 1.4f : 0.9f;
	Plan.Hit = Caster->HitOf(EGloamSpell::FanVolley);
	Plan.Hit.PushSpeed = 160.f;
	ShotBoost = 1.f;
	for (int32 Index = 0; Index < Bolts; ++Index)
	{
		const float Part = Bolts > 1 ? static_cast<float>(Index) / static_cast<float>(Bolts - 1) - 0.5f : 0.f;
		Plan.Direction = FRotator(0.f, Part * VolleyDegrees, 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Plan);
	}
	AGloamWizard* Me = Hero();
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(GloamKitLib::FeetOf(Me) + FVector(0.0, 0.0, 85.0), Way, 150.f, VolleyDegrees + 20.f, 0.14f, Plan.Hit.Element);
		Fx->Motes(EGloamMote::Splinter, Bow, Way, 9, 420.f, 0.5f, 0.6f);
	}
	GloamKitLib::Say(this, EGloamCue::BowVolley, Bow, FMath::FRandRange(0.95f, 1.05f));
	Me->Shake(0.1f);
	Me->KickCamera(-Way, 0.18f);                                // the bow pushes back
	GloamKitLib::Buzz(this, 0.25f, 0.07f);

	if (Caster->HasSet(EGloamSetPower::OldHuntress))
	{
		if (AGloamCreature* Victim = GloamKitLib::Quarry(Caster, PackRange, 0.5f * VolleyDegrees + 10.f))
		{
			for (const TWeakObjectPtr<AGloamHound>& Entry : Hounds)
			{
				if (AGloamHound* Each = Entry.Get())
				{
					Each->Pounce(Victim);
				}
			}
		}
	}
}

// ---------------------------------------------------------------- Reel Snare

void UGloamHarrierKit::Snare(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamHarrierLocal;
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(Numbers.Range > 0.f ? Numbers.Range : 900.f, 0.3f));

	Snares.RemoveAll([](const TWeakObjectPtr<AGloamSnare>& Each) { return !Each.IsValid() || !Each->IsOpen(); });
	const int32 Most = FMath::Max(Numbers.Count, 1);
	UGloamFx* Fx = UGloamFx::Get(this);
	while (Snares.Num() >= Most)
	{
		if (AGloamSnare* Oldest = Snares[0].Get())
		{
			if (Fx)
			{
				Fx->Motes(EGloamMote::Chip, Oldest->GetActorLocation(), FVector::UpVector, 6, 160.f, 0.7f, 0.7f);
			}
			Oldest->Destroy();
		}
		Snares.RemoveAt(0);
	}

	FGloamSnarePlan Plan;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 180.f;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 20.f;
	Plan.RootSeconds = SnareRoot;
	Plan.PullRadius = Rank >= 10 ? SnarePull * GloamKitLib::AreaOf(Caster, EGloamSpell::ReelSnare) : 0.f;
	Plan.WeakenShare = Rank >= 5 ? 0.25f : 0.f;
	Plan.Hit = Caster->HitOf(EGloamSpell::ReelSnare);
	// The chill of its brine is what rank 5 adds. An element that a lens gives works from the start.
	Plan.Hit.bStatus = Rank >= 5 || GloamKitLib::LensOf(Caster, EGloamSpell::ReelSnare).Element != EGloamElement::Count;
	if (AGloamSnare* Trap = GloamKitLib::Spawn<AGloamSnare>(GetWorld(), Spot))
	{
		Trap->Set(Caster, Plan);
		Caster->Remember(Trap);
		Snares.Add(Trap);
	}
	if (Fx)
	{
		Fx->Beam(Hero()->HandAt(false), Spot + FVector(0.0, 0.0, 12.0), 5.f, 0.14f, Plan.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Spot + FVector(0.0, 0.0, 10.0), FVector::UpVector, 8, 200.f, 0.8f);
	}
	GloamKitLib::Say(this, EGloamCue::SnareSet, Spot, FMath::FRandRange(0.95f, 1.05f));
}

// ---------------------------------------------------------------- Hound Call

bool UGloamHarrierKit::CallHound(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamHound* Leader = nullptr;
	for (const TWeakObjectPtr<AGloamHound>& Entry : Hounds)
	{
		AGloamHound* Each = Entry.Get();
		if (Each && Each->IsUp())
		{
			Leader = Each;
			break;
		}
	}
	const AGloamWizard* Me = Hero();
	if (!Leader || !Me)
	{
		return false;                                           // it is lying down: keep the focus
	}

	const float Range = Numbers.Range > 0.f ? Numbers.Range : 1200.f;
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const TWeakObjectPtr<AGloamCreature> Victim = GloamKitLib::Quarry(Caster, Range, 40.f);
	const FVector Ground = GloamKitLib::StopAtWall(Caster, Feet, Feet + Me->GetAim() * FMath::Min(Range, 520.f));
	const float Roused = Numbers.Seconds > 0.f ? Numbers.Seconds : 6.f;
	const bool bScorch = Rank >= 5;
	GloamKitLib::Say(this, EGloamCue::HoundBark, Feet, 1.25f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (const AGloamCreature* Marked = Victim.Get())
		{
			Fx->Ring(GloamKitLib::FeetOf(Marked), GloamKitLib::RadiusOf(Marked) + 60.f, 0.3f, Caster->ElementOf(EGloamSpell::HoundCall));
		}
	}

	float Wait = 0.f;
	if (Rank >= 10)
	{
		Wait = 0.28f;                                           // the howl first
		const float Reach = Numbers.Radius > 0.f ? Numbers.Radius : 600.f;
		const FVector At = GloamKitLib::FeetOf(Leader);
		GloamKitLib::Say(this, EGloamCue::HoundBark, At, 0.5f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(At, Reach, 0.4f, EGloamElement::Force);
			Fx->Ring(At, Reach * 0.6f, 0.5f, EGloamElement::Volt);
			Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 16, 320.f, 1.f, 1.4f);
		}
		TArray<AGloamCreature*> Around;
		Caster->Gather(At, Reach, Around);
		for (AGloamCreature* Each : Around)
		{
			Each->Weaken(0.25f, Roused);
		}
	}
	for (const TWeakObjectPtr<AGloamHound>& Entry : Hounds)
	{
		AGloamHound* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		if (Wait <= 0.f)
		{
			Each->Send(Victim.Get(), Ground, Roused, bScorch);
			continue;
		}
		Each->Howl();
		Soon(Wait, [Entry, Victim, Ground, Roused, bScorch]()
		{
			if (AGloamHound* Pup = Entry.Get())
			{
				Pup->Send(Victim.Get(), Ground, Roused, bScorch);
			}
		});
	}
	return true;
}

// ---------------------------------------------------------------- Smoke Lamp

void UGloamHarrierKit::PuffSmoke(const FVector& At, float Radius, float Seconds, float Scorch, EGloamElement Look)
{
	if (AGloamSmoke* Cloud = GloamKitLib::Spawn<AGloamSmoke>(GetWorld(), GloamKitLib::Flat(At)))
	{
		Cloud->Puff(Caster, Radius, Seconds, Scorch, Look);
		Caster->Remember(Cloud);
		Smokes.Add(Cloud);
	}
}

void UGloamHarrierKit::Lamp(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FVector Feet = GloamKitLib::FeetOf(Hero());
	const float Scorch = Rank >= 10 && Numbers.Damage > 0.f ? Caster->HitOf(EGloamSpell::SmokeLamp).Amount : 0.f;
	const EGloamElement Ground = GloamKitLib::LensOf(Caster, EGloamSpell::SmokeLamp).Element;
	PuffSmoke(Feet, Numbers.Radius > 0.f ? Numbers.Radius : 320.f, Numbers.Seconds > 0.f ? Numbers.Seconds : 5.f, Scorch,
		Ground != EGloamElement::Count ? Ground : EGloamElement::Ember);
	bSmokeShot = Rank >= 5;
	SmokeBonus = GloamHarrierLocal::SmokeShotScale;
	GloamKitLib::Say(this, EGloamCue::SmokePuff, Feet, FMath::FRandRange(0.95f, 1.05f));
	GloamKitLib::Buzz(this, 0.2f, 0.12f);
}

// ---------------------------------------------------------------- Pinning Harpoon

void UGloamHarrierKit::Harpoon(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamHarrierLocal;
	ReadyShot(Rank);
	const bool bBoosted = ShotBoost > 1.f;
	FGloamHit Hit = Caster->HitOf(EGloamSpell::PinningHarpoon);
	ShotBoost = 1.f;
	Hit.bStagger = true;

	AGloamWizard* Me = Hero();
	const FVector Way = Me->GetAim();                           // it is there at once, so there is nothing to lead
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), Bow, Way, 18, 700.f, 0.35f);
	}
	GloamKitLib::Say(this, EGloamCue::BowShot, Bow, 0.66f);
	Me->Shake(0.26f);
	Me->KickCamera(-Way, 0.5f);
	GloamKitLib::Buzz(this, 0.55f, 0.12f);

	// The one in the middle first. The others of a Split lens lie to both sides of it.
	const int32 Lines = 1 + FMath::Clamp(GloamKitLib::LensOf(Caster, EGloamSpell::PinningHarpoon).Extra, 0, 6);
	for (int32 Index = 0; Index < Lines; ++Index)
	{
		const float Turn = (Index % 2 == 0 ? 1.f : -1.f) * ((Index + 1) / 2) * SpearSpread;
		Spear(FRotator(0.f, Turn, 0.f).RotateVector(Way), Hit, Numbers, Rank, Index == 0, bBoosted);
		if (!Me->IsUp())
		{
			return;
		}
	}
}

void UGloamHarrierKit::Spear(const FVector& Way, const FGloamHit& Hit, const FGloamSpellNumbers& Numbers, int32 Rank, bool bMain, bool bBoosted)
{
	using namespace GloamHarrierLocal;
	AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float Range = Numbers.Range > 0.f ? Numbers.Range : 1300.f;
	const float HalfWidth = Numbers.Radius > 0.f ? Numbers.Radius : 50.f;
	const float Pin = Numbers.Seconds > 0.f ? Numbers.Seconds : 2.f;
	FVector End = GloamKitLib::StopAtWall(Caster, Feet, Feet + Way * Range);
	TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(Caster, Feet, End, HalfWidth);
	if (Rank < 5 && Found.Num() > 0)
	{
		Found.SetNum(1);
		End = Feet + Way * FVector::Dist2D(Feet, Found[0]->GetActorLocation());
	}
	FGloamHit Own = Hit;
	Own.Origin = Feet;

	AGloamHarpoon::Show(Caster, Feet, End, Found.Num() > 0 ? Found[0] : nullptr, Pin, Own.Element);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Beam(Me->HandAt(true), UGloamSpellCaster::Raised(End), bBoosted ? 34.f : 22.f, 0.18f, Own.Element);
		Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(End), -Way, 8, 300.f, 0.6f);
	}
	GloamKitLib::SmashAlong(Caster, Feet, End, HalfWidth);

	const FVector FirstSpot = Found.Num() > 0 && IsValid(Found[0]) ? GloamKitLib::FeetOf(Found[0]) : End;
	const TWeakObjectPtr<AGloamCreature> First = Found.Num() > 0 ? Found[0] : nullptr;
	const bool bAny = Found.Num() > 0;
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		if (Fx)
		{
			Fx->Burst(UGloamSpellCaster::Raised(Each->GetActorLocation()), 90.f, Own.Element, 0.7f);
		}
		GloamKitLib::Say(this, EGloamCue::HarpoonHit, Each->GetActorLocation(), FMath::FRandRange(0.94f, 1.06f));
		const bool bPinned = First.Get() == Each;
		Caster->Strike(Each, Own);
		if (bPinned && IsValid(Each) && Each->IsUp())
		{
			Each->Root(Pin);
		}
	}
	if (Rank < 10 || !bAny || !bMain)
	{
		return;
	}

	// The jolt leaps on from the first one. It carries no harm of its own, only the status.
	TArray<AGloamCreature*> Near;
	Caster->Gather(FirstSpot, JoltReach * GloamKitLib::AreaOf(Caster, EGloamSpell::PinningHarpoon), Near);
	Near.Sort([&FirstSpot](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), FirstSpot) < FVector::DistSquared2D(B.GetActorLocation(), FirstSpot);
	});
	int32 Left = Numbers.Count > 0 ? Numbers.Count : 3;
	FGloamHit Jolt;
	Jolt.Element = Own.Element;
	Jolt.Origin = FirstSpot;
	for (AGloamCreature* Each : Near)
	{
		if (Left <= 0)
		{
			break;
		}
		if (!IsValid(Each) || !Each->IsUp() || Each == First.Get() || !Caster->CanSee(FirstSpot, Each))
		{
			continue;
		}
		--Left;
		if (Fx)
		{
			Fx->Beam(UGloamSpellCaster::Raised(FirstSpot), UGloamSpellCaster::Raised(Each->GetActorLocation()), 9.f, 0.2f, Jolt.Element);
			Fx->Motes(UGloamSpellCaster::MoteOf(Jolt.Element), UGloamSpellCaster::Raised(Each->GetActorLocation()), FVector::UpVector, 8, 320.f, 0.8f);
		}
		Each->TakeHit(Jolt, Me);
	}
}

// ---------------------------------------------------------------- Gull Flock

void UGloamHarrierKit::Flock(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FVector Feet = GloamKitLib::FeetOf(Hero());
	FGloamFlockPlan Plan;
	Plan.Birds = Numbers.Count > 0 ? Numbers.Count : 6;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 10.f;
	Plan.Reach = Numbers.Range > 0.f ? Numbers.Range : 1000.f;
	Plan.bLonger = Rank >= 10;
	Plan.bStorm = Caster->HasPower(EGloamPower::StormGulls);
	Plan.Hit = Caster->HitOf(EGloamSpell::GullFlock);
	Plan.Hit.Amount *= GloamKitLib::SheetOf(this).CompanionScale;
	if (Plan.bStorm && GloamKitLib::LensOf(Caster, EGloamSpell::GullFlock).Element == EGloamElement::Count)
	{
		Plan.Hit.Element = EGloamElement::Volt;
	}
	if (AGloamGullFlock* Birds = GloamKitLib::Spawn<AGloamGullFlock>(GetWorld(), Feet))
	{
		Birds->Release(Caster, Plan);
		Caster->Remember(Birds);
	}
	GloamKitLib::Say(this, EGloamCue::GullCry, Feet);
	GloamKitLib::Buzz(this, 0.2f, 0.12f);
}

// ---------------------------------------------------------------- Barb Rain

void UGloamHarrierKit::Rain(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FVector Spot = GloamKitLib::Flat(Caster->PickGround(Numbers.Range > 0.f ? Numbers.Range : 900.f, 0.3f));
	FGloamRainPlan Plan;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 380.f;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 4.f;
	Plan.bSlows = Rank >= 5;
	Plan.bFollows = Rank >= 10;
	Plan.Hit = Caster->HitOf(EGloamSpell::BarbRain);
	if (AGloamBarbRain* Cloud = GloamKitLib::Spawn<AGloamBarbRain>(GetWorld(), Spot))
	{
		Cloud->Pour(Caster, Plan);
		Caster->Remember(Cloud);
	}
	AGloamWizard* Me = Hero();
	const FVector Bow = Me->HandAt(true);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Bow, FVector::UpVector, 26, 1400.f, 0.18f, 1.2f);
	}
	GloamKitLib::Say(this, EGloamCue::BowVolley, Bow, 0.8f);
	Me->Shake(0.18f);
	Me->KickCamera(-Me->GetAim(), 0.3f);
	GloamKitLib::Buzz(this, 0.35f, 0.15f);
}

// ---------------------------------------------------------------- What the caster tells

void UGloamHarrierKit::Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt)
{
	if (!Victim)
	{
		return;
	}
	const TArray<TWeakObjectPtr<UGloamHarrierPath>> Told = Ways;
	for (const TWeakObjectPtr<UGloamHarrierPath>& Entry : Told)
	{
		UGloamHarrierPath* Each = Entry.Get();
		if (Each && IsValid(Victim))
		{
			Each->BlowLanded(Victim, Hit, Dealt);
		}
	}
	const bool bBond = GloamKitLib::HasStone(this, EGloamKeystone::PackBond);
	// A copy, because a felled foe may burst, fell the hero, and so empty the list.
	const TArray<TWeakObjectPtr<AGloamHound>> Pack = Hounds;
	for (const TWeakObjectPtr<AGloamHound>& Entry : Pack)
	{
		AGloamHound* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		if (bBond && Each->GetPrey() == Victim && IsValid(Victim) && Victim->IsUp())
		{
			FGloamHit Echo;
			Echo.Amount = Dealt * GloamHarrierLocal::PackShare;
			Echo.Element = Hit.Element;
			Echo.bStatus = false;
			Echo.Origin = Each->GetActorLocation();
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Sparks(Victim->GetActorLocation(), FVector::UpVector, 2, Hit.Element);
			}
			Victim->TakeHit(Echo, Each);
		}
		if (IsValid(Each) && IsValid(Victim) && Victim->IsUp())
		{
			Each->Notice(Victim);
		}
	}
}

float UGloamHarrierKit::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	const TArray<TWeakObjectPtr<UGloamHarrierPath>> Asked = Ways;
	for (const TWeakObjectPtr<UGloamHarrierPath>& Entry : Asked)
	{
		if (UGloamHarrierPath* Each = Entry.Get())
		{
			Hit.Amount = Each->TakeBlow(Hit, Causer);
		}
	}
	return Hit.Amount;
}

void UGloamHarrierKit::Struck(AGloamCreature* Victim, EGloamSpell Which)
{
	const TArray<TWeakObjectPtr<UGloamHarrierPath>> Told = Ways;
	for (const TWeakObjectPtr<UGloamHarrierPath>& Entry : Told)
	{
		UGloamHarrierPath* Each = Entry.Get();
		if (Each && IsValid(Victim))
		{
			Each->BlowStruck(Victim, Which);
		}
	}
}

void UGloamHarrierKit::Dodged(const FVector& From)
{
	StillFor = 0.f;
	if (!Caster)
	{
		return;
	}
	if (Caster->HasPower(EGloamPower::LingeringSmoke))
	{
		PuffSmoke(From, GloamHarrierLocal::SlipSmokeRadius, GloamHarrierLocal::SlipSmokeSeconds * Caster->PowerShare(EGloamPower::LingeringSmoke), 0.f);
		GloamKitLib::Say(this, EGloamCue::SmokePuff, From, 1.3f);
	}
	if (GloamKitLib::HasStone(this, EGloamKeystone::QuickReel))
	{
		Caster->ClearCooldown(EGloamSpell::FanVolley);          // the wizard itself counts the two charges
	}
}
