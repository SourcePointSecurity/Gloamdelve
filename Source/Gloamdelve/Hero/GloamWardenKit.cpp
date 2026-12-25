#include "Hero/GloamWardenKit.h"

#include "Hero/GloamCrossHand.h"

#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathsWarden.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "World/GloamBookWatch.h"
#include "GloamWizard.h"

namespace GloamWardenLocal
{
	constexpr float SlamHead = 120.f;          // the third blow comes down this far ahead
	constexpr float ComboMemory = 1.3f;
	constexpr float GuardCut = 0.6f;
	constexpr float GuardMost = 6.f;           // of weapon damage, for the burst at the end
	constexpr float GuardBurst = 340.f;
	constexpr float ChargeBurst = 300.f;
	constexpr float DebtEvery = 0.5f;
	constexpr int32 DebtParts = 6;             // over three seconds, after the part that lands at once
	constexpr float HighMark = 80.f;
	constexpr float PressureMost = 18.f;       // of one blow of the maul

	constexpr float SwingDegrees = 120.f;
	constexpr float AnchorSpread = 22.f;       // degrees between two anchors
	constexpr float Chime = 0.22f;             // Drowned Choir: the toll comes this long after the slam
	constexpr float ChimeShare = 0.4f;
	constexpr float TollWeaken = 0.3f;
	constexpr float WideSpin = 330.f;
	constexpr float PealReach = 220.f;
	constexpr int32 MostCracks = 7;

	struct FTiming
	{
		float Lead;                            // from the press to the blow
		float Whole;                           // until the same button may start again; anything else, walking too, ends it sooner
		float Act;                             // length of the move; longer than Whole, so it can ring out
	};

	FTiming Timing(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::AnchorToss:    return { 0.22f, 0.44f, 0.56f };
		case EGloamSpell::BellSlam:      return { 0.32f, 0.60f, 0.76f };
		case EGloamSpell::BreakerCharge: return { 0.10f, 0.20f, 0.62f };      // the caster waits while the hero is rushing
		case EGloamSpell::BrassGuard:    return { 0.05f, 0.16f, 0.22f };
		case EGloamSpell::Riptide:       return { 0.10f, 0.22f, 0.60f };
		case EGloamSpell::DeepToll:      return { 0.24f, 0.46f, 0.66f };
		case EGloamSpell::FaultLine:     return { 0.40f, 0.70f, 0.92f };
		default:                         return { 0.18f, 0.44f, 0.50f };
		}
	}

	// Rings and glints in a second colour: brass with a spark of volt, or all in the colour that a lens gives the skill.
	EGloamElement Shine(EGloamElement Element)
	{
		return Element == EGloamElement::Force ? EGloamElement::Volt : Element;
	}
}

// ---------------------------------------------------------------- Small tools

void UGloamWardenKit::Setup(UGloamSpellCaster* InCaster)
{
	Super::Setup(InCaster);
	Reset();
}

void UGloamWardenKit::Soon(float Seconds, TFunction<void()> Do)
{
	if (Caster)
	{
		TWeakObjectPtr<UGloamWardenKit> Weak(this);
		Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
		{
			if (Weak.IsValid())
			{
				Todo();
			}
		});
	}
}

float UGloamWardenKit::Pace() const
{
	return FMath::Max(GloamKitLib::SheetOf(this).CastRate, 0.1f);
}

void UGloamWardenKit::Pose(EGloamAct Act, float Lead, float Whole)
{
	if (AGloamWizard* Me = Hero())
	{
		Me->Perform(Act, Whole / Pace(), Lead / FMath::Max(Whole, 0.05f));
	}
}

bool UGloamWardenKit::IsHighWater() const
{
	const AGloamWizard* Me = Hero();
	return Me && Me->GetMana() > GloamWardenLocal::HighMark && GloamKitLib::HasStone(this, EGloamKeystone::HighWater);
}

float UGloamWardenKit::DamageFactor(EGloamSpell Spell) const
{
	return IsHighWater() ? 1.25f : 1.f;
}

void UGloamWardenKit::Weight(const FVector& Way, float Stop, float Kick) const
{
	if (AGloamWizard* Me = Hero())
	{
		if (Stop > 0.f)
		{
			Me->HitStop(Stop, nullptr);                         // the ones that were struck are held by the caster
		}
		Me->KickCamera(Way, Kick);
	}
}

void UGloamWardenKit::Join(UGloamWardenPath* Path)
{
	if (Path && !Joined.Contains(Path))
	{
		Joined.RemoveAll([](const TWeakObjectPtr<UGloamWardenPath>& Entry) { return !Entry.IsValid(); });
		Joined.Add(Path);
	}
}

TArray<UGloamWardenPath*, TInlineAllocator<8>> UGloamWardenKit::OpenPaths() const
{
	TArray<UGloamWardenPath*, TInlineAllocator<8>> Those;
	for (const TWeakObjectPtr<UGloamWardenPath>& Entry : Joined)
	{
		UGloamWardenPath* Each = Entry.Get();
		if (Each && Each->IsOpen())
		{
			Those.Add(Each);
		}
	}
	return Those;
}

UGloamWardenPath* UGloamWardenKit::PathOf(EGloamSpell Spell) const
{
	for (UGloamWardenPath* Each : OpenPaths())
	{
		if (Each->GetRow().Spell == Spell)
		{
			return Each;
		}
	}
	return nullptr;
}

bool UGloamWardenKit::TurnsShots() const
{
	bool bTurns = GuardLeft > 0.f && GuardRank >= 5;
	for (const UGloamWardenPath* Each : OpenPaths())
	{
		bTurns |= Each->TurnsShots();
	}
	return bTurns;
}

bool UGloamWardenKit::SpendSpareCharge(float Cooldown)
{
	if (SpareCharges <= 0 || !Caster || !Caster->HasPower(EGloamPower::RollingThunder))
	{
		return false;
	}
	SpareCharges = 0;
	SpareClock = Cooldown / Caster->PowerShare(EGloamPower::RollingThunder);
	return true;
}

float UGloamWardenKit::WalkWhileCasting(EGloamSpell Spell) const
{
	if (const UGloamWardenPath* Path = PathOf(Spell))
	{
		return Path->WalkWinding();
	}
	switch (Spell)
	{
	case EGloamSpell::MaulSwing:     return bHeavyNow ? 0.6f : 0.8f;
	case EGloamSpell::AnchorToss:    return 0.6f;
	case EGloamSpell::DeepToll:      return 0.5f;
	case EGloamSpell::BrassGuard:
	case EGloamSpell::Riptide:       return 1.f;
	case EGloamSpell::BellSlam:
	case EGloamSpell::BreakerCharge:
	case EGloamSpell::FaultLine:     return 0.f;
	default:                         return Super::WalkWhileCasting(Spell);
	}
}

void UGloamWardenKit::Thump(float Shake, float Rumble, float Seconds) const
{
	if (AGloamWizard* Me = Hero())
	{
		Me->Shake(Shake);
	}
	GloamKitLib::Buzz(this, Rumble, Seconds);
}

// ---------------------------------------------------------------- From press to blow

void UGloamWardenKit::Begin(EGloamSpell Spell, float& OutLead, float& OutWhole)
{
	using namespace GloamWardenLocal;
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return;
	}
	const FTiming Times = Timing(Spell);
	OutLead = Times.Lead;
	OutWhole = Times.Whole;
	const FVector Feet = GloamKitLib::FeetOf(Me);
	if (UGloamWardenPath* Path = PathOf(Spell))
	{
		Path->Wind(OutLead, OutWhole);
		return;
	}

	switch (Spell)
	{
	case EGloamSpell::MaulSwing:
	{
		// Second Stroke leaves out the middle blow.
		const int32 Blows = Caster->HasPower(EGloamPower::SecondStroke) ? 2 : UGloamPowers4::Combo(Caster, 3);
		Combo = ComboLeft > 0.f ? Combo % Blows : 0;
		bHeavyNow = Combo == Blows - 1;
		if (bHeavyNow)
		{
			OutLead = 0.28f;
			OutWhole = 0.54f;
		}
		float Act = bHeavyNow ? 0.64f : Times.Act;
		UGloamPowers4::Pace(Caster, Spell, OutLead, OutWhole, Act);
		Pose(bHeavyNow ? EGloamAct::HeavySwing : (Combo % 2 == 0 ? EGloamAct::SwingA : EGloamAct::SwingB), OutLead, Act);
		LungeLeft = OutLead / Pace();
		GloamKitLib::Say(this, EGloamCue::MaulSwing, Feet, (bHeavyNow ? 0.8f : 1.f) * FMath::FRandRange(0.95f, 1.06f));
		break;
	}
	case EGloamSpell::AnchorToss:
		Pose(EGloamAct::Throw, OutLead, Times.Act);
		break;
	case EGloamSpell::BellSlam:
		Pose(EGloamAct::Slam, OutLead, Times.Act);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Feet) + FVector(0.0, 0.0, 110.0), -FVector::UpVector, 12, 220.f, 0.9f);
		}
		break;
	case EGloamSpell::BreakerCharge:
		Pose(EGloamAct::Dash, OutLead, Times.Act);
		break;
	case EGloamSpell::BrassGuard:
		break;                                                  // posed at Cast, because it lasts as long as the guard
	case EGloamSpell::Riptide:
		Pose(EGloamAct::Spin, OutLead, Times.Act);
		break;
	case EGloamSpell::DeepToll:
		Pose(EGloamAct::Shout, OutLead, Times.Act);
		break;
	case EGloamSpell::FaultLine:
		Pose(EGloamAct::Slam, OutLead, Times.Act);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(UGloamSpellCaster::MoteOf(Caster->ElementOf(Spell)), Feet + FVector(0.0, 0.0, 20.0), FVector::UpVector, 18, 260.f, 0.8f);
		}
		break;
	default:
		break;
	}
}

bool UGloamWardenKit::Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return false;
	}
	switch (Spell)
	{
	case EGloamSpell::MaulSwing:     Swing(Numbers, Rank); return true;
	case EGloamSpell::AnchorToss:    Toss(Numbers, Rank); return true;
	case EGloamSpell::BellSlam:      Slam(Numbers, Rank); return true;
	case EGloamSpell::BreakerCharge: return Charge(Numbers, Rank);
	case EGloamSpell::BrassGuard:    Guard(Numbers, Rank); return true;
	case EGloamSpell::Riptide:
		if (!bSpinning)
		{
			bSpinning = true;
			SpinTime = 0.f;
			SpinBeat = 0.f;
			SpinAct = 0.f;
			SpinTurns = 0;
			SpinRank = Rank;
			SpinRadius = Numbers.Radius > 0.f ? Numbers.Radius : 230.f;
			SpinEvery = Numbers.Seconds > 0.02f ? Numbers.Seconds : 0.25f;
		}
		return true;
	case EGloamSpell::DeepToll:      Toll(Numbers, Rank); return true;
	case EGloamSpell::FaultLine:     Crack(Numbers, Rank); return true;
	default:                         return false;
	}
}

void UGloamWardenKit::Interrupted(EGloamSpell Spell)
{
	if (Spell == EGloamSpell::Riptide)
	{
		EndSpin();
	}
	LungeLeft = 0.f;
}

void UGloamWardenKit::Dodged(const FVector& From)
{
	EndSpin();
	LungeLeft = 0.f;
}

// ---------------------------------------------------------------- Each frame

void UGloamWardenKit::Step(float DeltaTime, uint32 Held)
{
	AGloamWizard* Me = Hero();
	if (!Me || !Caster || !Me->IsUp())
	{
		return;
	}
	ComboLeft -= DeltaTime;
	RousedLeft = FMath::Max(RousedLeft - DeltaTime, 0.f);
	CounterLeft -= DeltaTime;

	// A step into the blow, when the foe is just out of reach. The stick still leads.
	if (LungeLeft > 0.f)
	{
		LungeLeft -= DeltaTime;
		const FVector Way = GloamKitLib::MeleeAim(Caster, 330.f);
		const FVector Feet = GloamKitLib::FeetOf(Me);
		const AGloamCreature* Close = GloamKitLib::BestFoe(Caster, Feet, Way, 420.f, 25.f);
		if (Close && FVector::Dist2D(Feet, Close->GetActorLocation()) - GloamKitLib::RadiusOf(Close) > 130.f)
		{
			Me->AddMovementInput(Way, 1.f);
		}
	}

	if (GuardLeft > 0.f)
	{
		GuardLeft -= DeltaTime;
		if (GuardLeft <= 0.f)
		{
			EndGuard(true);
		}
	}
	if (SpareClock > 0.f)
	{
		SpareClock -= DeltaTime;
		if (SpareClock <= 0.f)
		{
			SpareCharges = 1;
		}
	}
	StepCharge(DeltaTime);
	StepSpin(DeltaTime);
	PayDebts(DeltaTime);
}

void UGloamWardenKit::Reset()
{
	bSpinning = false;
	bCharging = false;
	Carried.Reset();
	Debts.Reset();
	EndGuard(false);
	Combo = 0;
	ComboLeft = 0.f;
	LungeLeft = 0.f;
	RousedLeft = 0.f;
	HitCount = 0;
	SpareCharges = 1;
	SpareClock = 0.f;
}

float UGloamWardenKit::MoveFactor() const
{
	float Factor = 1.f;
	if (GuardLeft > 0.f)
	{
		Factor *= 0.7f;
	}
	if (bSpinning)
	{
		Factor *= 0.85f;
	}
	if (RousedLeft > 0.f)
	{
		Factor *= 1.25f;
	}
	if (IsHighWater())
	{
		Factor *= 1.25f;
	}
	for (const UGloamWardenPath* Each : OpenPaths())
	{
		Factor *= Each->Haste();
	}
	return Factor;
}

// ---------------------------------------------------------------- Maul Swing

void UGloamWardenKit::Swing(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FVector Way = GloamKitLib::MeleeAim(Caster, Numbers.Range > 0.f ? Numbers.Range : 200.f);
	if (!Caster->IsEcho())
	{
		// The echo of a lens strikes the same blow again and leaves the combo alone.
		bHeavyLast = bHeavyNow;
		++Combo;
		ComboLeft = GloamWardenLocal::ComboMemory;
	}
	const bool bHeavy = bHeavyLast;
	Blow(Way, bHeavy, false, Numbers, Rank);
	if (Rank >= 10)
	{
		const FGloamSpellNumbers Copy = Numbers;
		Soon(0.25f, [this, Way, bHeavy, Copy, Rank]() { Blow(Way, bHeavy, true, Copy, Rank); });
	}
}

void UGloamWardenKit::Blow(const FVector& Way, bool bHeavy, bool bEcho, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWardenLocal;
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float Reach = Numbers.Range > 0.f ? Numbers.Range : 200.f;
	const float Round = Numbers.Radius > 0.f ? Numbers.Radius : 220.f;
	const float Sweep = UGloamPowers4::Arc(Caster, GloamKitLib::ArcOf(Caster, EGloamSpell::MaulSwing, SwingDegrees));
	UGloamSecondHand::MaulMet(Caster, bHeavy ? Feet + Way * SlamHead : Feet, Way, bHeavy ? Round : Reach, bHeavy ? 360.f : Sweep);
	const float Share = (bHeavy ? 1.6f * UGloamPowers4::LastBlow(Caster) * Caster->PowerSkill(EGloamPower::SecondStroke) : 1.f) * (bEcho ? 0.35f : 1.f);     // 2.0 on the third blow where the others deal 1.25
	FGloamHit Hit = Caster->HitOf(EGloamSpell::MaulSwing, Share);
	Hit.PushSpeed = bEcho ? 0.f : UGloamPowers4::Push(Caster, bHeavy ? 480.f : 240.f);
	Hit.bStagger = bHeavy && Rank >= 5 && !bEcho;

	UGloamFx* Fx = UGloamFx::Get(this);
	TArray<AGloamCreature*> Victims;
	const FVector Spot = GloamKitLib::StopAtWall(Caster, Feet, Feet + Way * SlamHead);
	if (bHeavy)
	{
		if (Fx)
		{
			Fx->Burst(Spot + FVector(0.0, 0.0, 30.0), Round, Hit.Element, bEcho ? 0.5f : 1.1f);
			Fx->Ring(Spot, Round, bEcho ? 0.3f : 0.18f, Hit.Element);
			if (!bEcho)
			{
				Fx->Scar(Spot, Round * 0.8f, Hit.Element);
				Fx->Motes(EGloamMote::Chip, Spot, FVector::UpVector, 16, 520.f, 0.6f, 1.3f);
				Fx->Motes(EGloamMote::Dust, Spot, FVector::UpVector, 18, 260.f, 1.f, 1.8f);
			}
		}
		Victims = GloamKitLib::StrikeRound(Caster, Spot, Round, Hit);
	}
	else
	{
		if (Fx)
		{
			Fx->Arc(Feet + FVector(0.0, 0.0, 75.0), Way, Reach + 20.f, Sweep, bEcho ? 0.26f : 0.16f, Hit.Element);
		}
		Victims = GloamKitLib::StrikeArc(Caster, Feet, Way, Reach, Sweep, Hit);
	}

	if (bEcho)
	{
		if (Victims.Num() > 0)
		{
			GloamKitLib::Say(this, EGloamCue::MaulHit, Spot, 1.5f);
		}
		return;
	}
	if (Victims.Num() > 0)
	{
		const float PerFoe = Numbers.Mana < 0.f ? -Numbers.Mana : 6.f;
		Caster->GainMana(FMath::Min(PerFoe * Victims.Num(), PressureMost));
		if (Fx)
		{
			for (int32 Index = 0; Index < FMath::Min(Victims.Num(), 5); ++Index)
			{
				if (IsValid(Victims[Index]))
				{
					Fx->Motes(EGloamMote::Spark, Victims[Index]->GetActorLocation(), Way, 8, 520.f, 0.6f);
				}
			}
		}
		GloamKitLib::Say(this, EGloamCue::MaulHit, Spot, (bHeavy ? 0.8f : 1.f) * FMath::FRandRange(0.94f, 1.06f));
		// The first two are felt a little, the third in full.
		Weight(Way, bHeavy ? 0.05f : 0.f, bHeavy ? 0.5f : 0.15f);
	}
	if (bHeavy)
	{
		Thump(Victims.Num() > 0 ? 0.38f : 0.2f, 0.7f, 0.14f);
	}
	else if (Victims.Num() > 0)
	{
		Thump(0.16f, 0.4f, 0.07f);
	}
}

// ---------------------------------------------------------------- Anchor Toss

void UGloamWardenKit::Toss(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	const FVector Way = Me->GetAim();
	FGloamAnchorPlan Plan;
	Plan.Length = Numbers.Range > 0.f ? Numbers.Range : 900.f;
	Plan.HalfWidth = Numbers.Radius > 0.f ? Numbers.Radius : 60.f;
	Plan.RootSeconds = Rank >= 5 ? (Numbers.Seconds > 0.f ? Numbers.Seconds : 1.5f) : 0.f;
	Plan.Hops = Caster->PowerCount(EGloamPower::ChainedAnchor, 3);
	Plan.Hit = Caster->HitOf(EGloamSpell::AnchorToss);

	// The second anchor of rank 10 goes backwards. What a Split lens adds goes forward, side by side.
	const int32 Anchors = FMath::Clamp(Numbers.Count, 1, 6);
	const bool bBehind = Rank >= 10 && Anchors > 1;
	const int32 Front = bBehind ? Anchors - 1 : Anchors;
	for (int32 Index = 0; Index < Front; ++Index)
	{
		Plan.Direction = FRotator(0.f, (Index - 0.5f * (Front - 1)) * GloamWardenLocal::AnchorSpread, 0.f).RotateVector(Way);
		AGloamAnchor::Throw(Caster, Plan);
	}
	if (bBehind)
	{
		Plan.Direction = -Way;
		AGloamAnchor::Throw(Caster, Plan);
	}
	GloamKitLib::Say(this, EGloamCue::AnchorThrow, GloamKitLib::FeetOf(Me), FMath::FRandRange(0.95f, 1.05f));
	Weight(Way, 0.f, 0.2f);
	Thump(0.14f, 0.35f, 0.1f);
}

// ---------------------------------------------------------------- Bell Slam

void UGloamWardenKit::Slam(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWardenLocal;
	const AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float Radius = Numbers.Radius > 0.f ? Numbers.Radius : 340.f;
	const FVector Way = Me->GetAim();
	Ring(Feet, Radius, 1.f);
	Weight(Way, 0.06f, 0.8f);
	const int32 Rings = FMath::Clamp(Numbers.Count, Rank >= 10 ? 2 : 1, 4);
	for (int32 Index = 1; Index < Rings; ++Index)
	{
		Soon(0.6f * Index, [this, Feet, Radius]() { Ring(Feet, Radius, 0.5f); });
	}
	TollAfterSlam();
}

void UGloamWardenKit::TollAfterSlam()
{
	using namespace GloamWardenLocal;
	if (Caster->HasSet(EGloamSetPower::DrownedChoir) && !Caster->IsEcho())
	{
		// The slam and then the toll, close enough to be one movement and far enough apart to be two sounds.
		Soon(Chime, [this]()
		{
			const AGloamWizard* Self = Hero();
			if (Self && Self->IsUp() && Caster)
			{
				const FGloamCredit Credit(Caster, EGloamSpell::DeepToll);
				Toll(GloamKitLib::NumbersOf(this, EGloamSpell::DeepToll), Caster->RankOf(EGloamSpell::DeepToll), ChimeShare);
			}
		});
	}
}

void UGloamWardenKit::Ring(const FVector& At, float Radius, float Share)
{
	if (!Caster)
	{
		return;
	}
	const bool bFull = Share >= 1.f;
	FGloamHit Hit = Caster->HitOf(EGloamSpell::BellSlam, Share);
	Hit.bStagger = true;
	Hit.PushSpeed = 500.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 40.0), Radius * 0.6f, Hit.Element, bFull ? 1.6f : 0.8f);
		Fx->Ring(At, Radius, 0.16f, Hit.Element);
		Fx->Ring(At, Radius * 0.7f, 0.34f, GloamWardenLocal::Shine(Hit.Element));
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, bFull ? 34 : 14, 420.f, 1.f, 2.f);
		if (bFull)
		{
			Fx->Scar(At, Radius * 0.75f, Hit.Element);
			Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 26, 620.f, 0.7f, 1.4f);
		}
	}
	GloamKitLib::Say(this, EGloamCue::BellSlam, At, bFull ? FMath::FRandRange(0.96f, 1.03f) : 1.26f);
	Thump(bFull ? 0.6f : 0.25f, bFull ? 0.9f : 0.4f, bFull ? 0.22f : 0.12f);
	if (bFull) { UGloamCrossHand::BellRang(Caster, At, Radius); }
	GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
}

// ---------------------------------------------------------------- Breaker Charge

bool UGloamWardenKit::Charge(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	const float Length = Numbers.Range > 0.f ? Numbers.Range : 900.f;
	const float Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 0.45f;
	const FVector Way = Me->GetAim();
	if (!Me->Rush(Way, Length, Seconds, true))
	{
		return false;
	}
	bCharging = true;
	bChargeKilled = false;
	ChargeTime = 0.f;
	ChargeRank = Rank;
	ChargeSeconds = Seconds;
	ChargeWidth = Numbers.Radius > 0.f ? Numbers.Radius : 90.f;
	ChargeWay = Way;
	ChargeSpot = GloamKitLib::FeetOf(Me);
	Carried.Reset();

	// Rolling Thunder: the first use of two does not start the cooldown.
	if (SpareCharges > 0 && Caster->HasPower(EGloamPower::RollingThunder))
	{
		SpareCharges = 0;
		SpareClock = Numbers.Cooldown * GloamKitLib::SheetOf(this).CooldownScale / Caster->PowerShare(EGloamPower::RollingThunder);
		Caster->ClearCooldown(EGloamSpell::BreakerCharge);
	}
	GloamKitLib::Say(this, EGloamCue::ChargeRush, ChargeSpot, FMath::FRandRange(0.95f, 1.05f));
	Thump(0.15f, 0.45f, Seconds);
	return true;
}

void UGloamWardenKit::StepCharge(float DeltaTime)
{
	if (!bCharging)
	{
		return;
	}
	AGloamWizard* Me = Hero();
	const FGloamCredit Credit(Caster, EGloamSpell::BreakerCharge);
	ChargeTime += DeltaTime;
	const FVector Now = GloamKitLib::FeetOf(Me);
	const FVector Moved = Now - ChargeSpot;
	const FVector Before = ChargeSpot;
	ChargeSpot = Now;

	// The ones already on the shoulder go first, so there is room for the next.
	const FVector Side(-ChargeWay.Y, ChargeWay.X, 0.0);
	for (int32 Index = 0; Index < Carried.Num(); ++Index)
	{
		AGloamCreature* Each = Carried[Index].Get();
		if (!Each || !Each->IsUp() || !GloamKitLib::CanBeMoved(Each))
		{
			continue;
		}
		const float Off = static_cast<float>((GloamKitLib::FeetOf(Each) - Now) | Side);
		const FVector Place = Now + ChargeWay * (62.f + GloamKitLib::RadiusOf(Each)) + Side * FMath::Clamp(Off, -80.f, 80.f);
		GloamKitLib::Carry(Each, (Place - GloamKitLib::FeetOf(Each)).GetClampedToMaxSize(static_cast<float>(Moved.Size()) + 40.f));
	}

	GloamKitLib::SmashAlong(Caster, Before, Now + ChargeWay * 70.f, ChargeWidth);
	const TArray<AGloamCreature*> Found = GloamKitLib::FoesOnLine(Caster, Before, Now + ChargeWay * 60.f, ChargeWidth);
	UGloamFx* Fx = UGloamFx::Get(this);
	for (AGloamCreature* Each : Found)
	{
		if (!bCharging || !IsValid(Each) || !Each->IsUp() || Carried.Contains(Each))
		{
			continue;
		}
		Carried.Add(Each);
		FGloamHit Hit = Caster->HitOf(EGloamSpell::BreakerCharge);
		Hit.Origin = Now;
		if (Fx)
		{
			Fx->Motes(EGloamMote::Spark, Each->GetActorLocation(), ChargeWay, 10, 600.f, 0.5f);
		}
		GloamKitLib::Say(this, EGloamCue::MaulHit, Each->GetActorLocation(), 1.1f);
		Thump(0.25f, 0.6f, 0.08f);
		Weight(ChargeWay, 0.f, 0.2f);
		Caster->Strike(Each, Hit);
		if (!IsValid(Each) || !Each->IsUp())
		{
			bChargeKilled = true;
		}
	}
	if (Fx && bCharging)
	{
		Fx->Motes(EGloamMote::Dust, Now, -ChargeWay, 3, 220.f, 0.6f, 1.6f);
	}
	if (bCharging && ((ChargeTime > 0.05f && !Me->IsRushing()) || ChargeTime > ChargeSeconds + 0.4f))
	{
		EndCharge();
	}
}

void UGloamWardenKit::EndCharge()
{
	bCharging = false;
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return;
	}
	const FVector At = GloamKitLib::FeetOf(Me) + ChargeWay * 60.f;
	const bool bBurst = ChargeRank >= 10;
	const float Reach = GloamWardenLocal::ChargeBurst * GloamKitLib::AreaOf(Caster, EGloamSpell::BreakerCharge);
	const EGloamElement Look = Caster->ElementOf(EGloamSpell::BreakerCharge);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Arc(At + FVector(0.0, 0.0, 70.0), ChargeWay, 170.f, 150.f, 0.18f, Look);
		Fx->Motes(EGloamMote::Dust, At, ChargeWay, 16, 420.f, 0.8f, 1.6f);
		if (bBurst)
		{
			Fx->Burst(At + FVector(0.0, 0.0, 40.0), Reach, Look, 1.3f);
			Fx->Ring(At, Reach, 0.18f, Look);
			Fx->Scar(At, Reach * 0.6f, Look);
		}
	}
	GloamBook::Carried(this, Carried.Num());
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Carried)
	{
		AGloamCreature* Each = Entry.Get();
		if (Each && Each->IsUp())
		{
			FGloamHit Reel;                                     // no harm, only the stagger and a last shove
			Reel.bStagger = true;
			Reel.PushSpeed = 380.f;
			Reel.Origin = GloamKitLib::FeetOf(Me);
			Each->TakeHit(Reel, Hero());
		}
	}
	if (bBurst)
	{
		FGloamHit Hit = Caster->HitOf(EGloamSpell::BreakerCharge);
		Hit.PushSpeed = 300.f;
		for (AGloamCreature* Each : GloamKitLib::StrikeRound(Caster, At, Reach, Hit))
		{
			bChargeKilled |= !IsValid(Each) || !Each->IsUp();
		}
		GloamKitLib::Say(this, EGloamCue::BellSlam, At, 1.3f);
	}
	Thump(bBurst ? 0.5f : 0.3f, 0.8f, 0.16f);
	Weight(ChargeWay, Carried.Num() > 0 ? 0.05f : 0.f, bBurst ? 0.7f : 0.45f);
	if (bChargeKilled && ChargeRank >= 5)
	{
		Caster->ClearCooldown(EGloamSpell::BreakerCharge);
		SpareCharges = 1;
	}
	Carried.Reset();
}

// ---------------------------------------------------------------- Brass Guard

void UGloamWardenKit::Guard(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	EndGuard(false);
	GuardLeft = Numbers.Seconds > 0.f ? Numbers.Seconds : 4.f;
	GuardRank = Rank;
	Stopped = 0.f;
	CounterLeft = 0.f;
	Me->Perform(EGloamAct::Guard, GuardLeft, 0.05f);           // any other act takes over and leaves the plates turning
	const FVector Feet = GloamKitLib::FeetOf(Me);
	if (AGloamGuardPlates* Set = GloamKitLib::Spawn<AGloamGuardPlates>(Me->GetWorld(), Feet))
	{
		Set->Raise(Caster);
		Caster->Remember(Set);
		Plates = Set;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet, 130.f, 0.25f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Feet), FVector::UpVector, 16, 200.f, 1.f, 1.f, FLinearColor(1.f, 0.75f, 0.35f));
	}
	GloamKitLib::Say(this, EGloamCue::GuardUp, Feet);
	Thump(0.1f, 0.35f, 0.1f);
}

void UGloamWardenKit::EndGuard(bool bBurst)
{
	if (AGloamGuardPlates* Set = Plates.Get())
	{
		Set->Drop();
	}
	Plates.Reset();
	const float Held = Stopped;
	GuardLeft = 0.f;
	Stopped = 0.f;
	const AGloamWizard* Me = Hero();
	if (!bBurst || GuardRank < 10 || Held <= 0.f || !Me || !Caster)
	{
		return;
	}
	const FGloamCredit Credit(Caster, EGloamSpell::BrassGuard);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float Reach = GloamWardenLocal::GuardBurst * GloamKitLib::AreaOf(Caster, EGloamSpell::BrassGuard);
	FGloamHit Hit;
	Hit.Element = Caster->ElementOf(EGloamSpell::BrassGuard);
	Hit.Amount = FMath::Min(Held, Caster->PowerDamage(GloamWardenLocal::GuardMost, Hit.Element))
		* GloamKitLib::LensOf(Caster, EGloamSpell::BrassGuard).DamageScale;
	Hit.PushSpeed = 420.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Feet), Reach, Hit.Element, 1.4f);
		Fx->Ring(Feet, Reach, 0.18f, Hit.Element);
		Fx->Motes(EGloamMote::Spark, UGloamSpellCaster::Raised(Feet), FVector::UpVector, 40, 700.f, 1.f);
	}
	GloamKitLib::Say(this, EGloamCue::GuardHit, Feet, 0.7f);
	Thump(0.45f, 0.8f, 0.18f);
	GloamKitLib::StrikeRound(Caster, Feet, Reach, Hit);
}

float UGloamWardenKit::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	using namespace GloamWardenLocal;
	float Amount = Hit.Amount;
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster || bPaying || Amount <= 0.f)
	{
		return Amount;                                          // harm that was put off has been through all this already
	}
	for (UGloamWardenPath* Each : OpenPaths())
	{
		Amount = Each->Filter(Hit, Causer, Amount);
	}
	if (Amount <= 0.f)
	{
		return 0.f;
	}

	if (GuardLeft > 0.f)
	{
		const float Saved = Amount * GuardCut;
		Amount -= Saved;
		Stopped += Saved;
		Hit.PushSpeed = 0.f;                                    // nothing moves a warden who has set the feet
		Hit.bStagger = false;
		if (Caster->HasPower(EGloamPower::LivingBrass))
		{
			// After the hit, because this runs in the middle of it and a full bar has no room yet.
			Soon(0.f, [this, Saved]()
			{
				if (AGloamWizard* Self = Hero())
				{
					Self->Heal(Saved * 0.25f * Caster->PowerShare(EGloamPower::LivingBrass));
				}
			});
		}
		if (Hit.bStatus)
		{
			GloamBook::ShieldTook(this);
			UGloamCrossHand::GuardStruck(Caster);
			if (AGloamGuardPlates* Set = Plates.Get())
			{
				Set->Rattle();
			}
			GloamKitLib::Say(this, EGloamCue::GuardHit, GloamKitLib::FeetOf(Me), FMath::FRandRange(0.92f, 1.08f));
			AGloamCreature* Striker = ::Cast<AGloamCreature>(Causer);
			const bool bNear = Striker && Striker->IsUp() && GloamSides::IsFoe(Striker)
				&& FVector::Dist2D(Striker->GetActorLocation(), Me->GetActorLocation())
					< 260.f + GloamKitLib::RadiusOf(Striker);
			if (bNear && CounterLeft <= 0.f)
			{
				CounterLeft = 0.1f;
				TWeakObjectPtr<AGloamCreature> Weak(Striker);
				Soon(0.f, [this, Weak]()
				{
					AGloamCreature* Foe = Weak.Get();
					if (!Foe || !Foe->IsUp() || !Caster)
					{
						return;
					}
					if (UGloamFx* Fx = UGloamFx::Get(this))
					{
						Fx->Motes(EGloamMote::Spark, Foe->GetActorLocation(), FVector::UpVector, 10, 480.f, 0.8f);
					}
					const FGloamCredit Credit(Caster, EGloamSpell::BrassGuard);
					FGloamHit Back = Caster->HitOf(EGloamSpell::BrassGuard);
					Back.PushSpeed = 200.f;
					Caster->Strike(Foe, Back);
				});
			}
		}
	}

	if (Hit.bStatus && GloamKitLib::HasStone(this, EGloamKeystone::Unmoved))
	{
		// One part lands now, so that a blow is still felt. The rest comes in beats over three seconds.
		FDebt& Debt = Debts.AddDefaulted_GetRef();
		Debt.PerBeat = Amount / (DebtParts + 1);
		Debt.Beats = DebtParts;
		Debt.Causer = Causer;
		Amount = Debt.PerBeat;
	}
	return Amount;
}

void UGloamWardenKit::PayDebts(float DeltaTime)
{
	if (Debts.Num() == 0)
	{
		DebtBeat = GloamWardenLocal::DebtEvery;
		return;
	}
	DebtBeat -= DeltaTime;
	if (DebtBeat > 0.f)
	{
		return;
	}
	DebtBeat += GloamWardenLocal::DebtEvery;
	float Due = 0.f;
	TWeakObjectPtr<AActor> Who;
	for (int32 Index = Debts.Num() - 1; Index >= 0; --Index)
	{
		FDebt& Each = Debts[Index];
		Due += Each.PerBeat;
		if (Each.Causer.IsValid())
		{
			Who = Each.Causer;
		}
		if (--Each.Beats <= 0)
		{
			Debts.RemoveAt(Index);
		}
	}
	AGloamWizard* Me = Hero();
	if (Me && Due > 0.f)
	{
		FGloamHit Part;
		Part.Amount = Due;
		Part.bStatus = false;
		Part.Origin = Me->GetActorLocation();
		bPaying = true;
		const float Taken = Me->TakeHit(Part, Who.Get());
		bPaying = false;
		if (Taken <= 0.f && Me->IsUp())
		{
			// A dodge puts it off, but does not wipe it out.
			FDebt& Again = Debts.AddDefaulted_GetRef();
			Again.PerBeat = Due;
			Again.Beats = 1;
			Again.Causer = Who;
		}
	}
}

// ---------------------------------------------------------------- Riptide

void UGloamWardenKit::StepSpin(float DeltaTime)
{
	if (!bSpinning)
	{
		return;
	}
	const AGloamWizard* Me = Hero();
	// The caster calls Interrupted when the button is let go. This covers a cast that never became a held skill.
	if (Caster->HeldSkill() != EGloamSpell::Riptide && SpinTime > 0.3f)
	{
		EndSpin();
		return;
	}
	SpinTime += DeltaTime;
	SpinAct -= DeltaTime;
	if (SpinAct <= 0.f)
	{
		SpinAct = 0.6f;
		Pose(EGloamAct::Spin, 0.1f, 0.62f * Pace());            // one act after another, for as long as it turns
	}
	SpinBeat -= DeltaTime;
	if (SpinBeat > 0.f)
	{
		return;
	}
	SpinBeat += SpinEvery;
	++SpinTurns;
	const FGloamCredit Credit(Caster, EGloamSpell::Riptide);
	FGloamHit Hit = Caster->HitOf(EGloamSpell::Riptide);
	Hit.PushSpeed = SpinRank >= 5 ? -320.f : 0.f;
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const bool bWide = SpinRank >= 10 && SpinTime >= 3.f;
	const float Reach = bWide ? FMath::Max(SpinRadius, GloamWardenLocal::WideSpin * GloamKitLib::AreaOf(Caster, EGloamSpell::Riptide)) : SpinRadius;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Way = FRotator(0.f, SpinTurns * 137.f, 0.f).Vector();
		Fx->Arc(Feet + FVector(0.0, 0.0, 70.0), Way, Reach, 300.f, SpinEvery + 0.08f, Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), Feet + Way * Reach * 0.8f + FVector(0.0, 0.0, 25.0), FVector(-Way.Y, Way.X, 0.35), 10, 480.f, 0.5f);
		if (bWide && SpinTurns % 2 == 0)
		{
			Fx->Ring(Feet, Reach, 0.3f, Hit.Element);
		}
	}
	if (SpinTurns % 2 == 1)
	{
		GloamKitLib::Say(this, EGloamCue::RiptideSpin, Feet, bWide ? 0.85f : 1.f);
	}
	if (GloamKitLib::StrikeRound(Caster, Feet, Reach, Hit).Num() > 0)
	{
		Thump(0.1f, 0.3f, 0.06f);
	}
}

void UGloamWardenKit::EndSpin()
{
	if (!bSpinning)
	{
		return;
	}
	bSpinning = false;
	const AGloamWizard* Me = Hero();
	UGloamBody* Body = Me ? Me->GetBody() : nullptr;
	if (Body && Body->Acting() == EGloamAct::Spin)
	{
		Body->StopAct(0.2f);
	}
}

// ---------------------------------------------------------------- Deep Toll

void UGloamWardenKit::Toll(const FGloamSpellNumbers& Numbers, int32 Rank, float Part)
{
	AGloamWizard* Me = Hero();
	const bool bFull = Part >= 1.f;
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const float Radius = Numbers.Radius > 0.f ? Numbers.Radius : 700.f;
	const float Seconds = (Numbers.Seconds > 0.f ? Numbers.Seconds : 6.f) * Part;
	const FGloamHit Hit = Caster->HitOf(EGloamSpell::DeepToll, Part);
	const EGloamElement Look = Hit.Element;
	Caster->GainMana((Numbers.Mana < 0.f ? -Numbers.Mana : 30.f) * Part);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet, Radius, 0.35f, Look);
		if (bFull)
		{
			Fx->Ring(Feet, Radius * 0.8f, 0.5f, Look == EGloamElement::Volt ? EGloamElement::Force : Look);
			Fx->Burst(UGloamSpellCaster::Raised(Feet), 180.f, Look, 1.4f);
		}
		Fx->Motes(EGloamMote::Dust, Feet, FVector::UpVector, bFull ? 26 : 10, 520.f, 1.f, 1.5f);
	}
	GloamKitLib::Say(this, EGloamCue::DeepToll, Feet, bFull ? 1.f : 1.18f);
	Thump(bFull ? 0.5f : 0.2f, bFull ? 0.8f : 0.4f, bFull ? 0.4f : 0.2f);
	if (bFull)
	{
		Weight(Me->GetAim(), 0.03f, 0.3f);
	}

	const TArray<AGloamCreature*> Victims = GloamKitLib::StrikeRound(Caster, Feet, Radius, Hit);
	if (!Me->IsUp())
	{
		return;                                                 // something that burst when it fell took the hero with it
	}
	for (AGloamCreature* Each : Victims)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		Each->Weaken(GloamWardenLocal::TollWeaken, Seconds);
		if (bFull && Rank >= 10 && Each->HealthFraction() < 0.15f && GloamKitLib::IsCommon(Each))
		{
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Beam(Each->GetActorLocation() + FVector(0.0, 0.0, 420.0), Each->GetActorLocation(), 26.f, 0.25f, Look);
			}
			FGloamHit Last;
			Last.Amount = Each->GetMaxHealth() * 20.f;          // enough through any plating
			Last.Element = Look;
			Last.bStatus = false;
			Last.Origin = Feet;
			Caster->Strike(Each, Last);
		}
	}
	if (Me->IsUp())
	{
		Me->Heal(Me->GetMaxHealth() * 0.03f * Part * Victims.Num());
	}
	if (Rank >= 5)
	{
		RousedLeft = FMath::Max(RousedLeft, Seconds);
	}
}

// ---------------------------------------------------------------- Fault Line

void UGloamWardenKit::Crack(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Way = Me->GetAim();
	const float Length = Numbers.Range > 0.f ? Numbers.Range : 1200.f;

	FGloamFaultPlan Plan;
	Plan.HalfWidth = Numbers.Radius > 0.f ? Numbers.Radius : 110.f;
	Plan.Hit = Caster->HitOf(EGloamSpell::FaultLine);
	Plan.Hit.PushSpeed = 160.f;
	if (Rank >= 5)
	{
		Plan.BurnDamage = Caster->PowerDamage(0.5f * GloamKitLib::LensOf(Caster, EGloamSpell::FaultLine).DamageScale, Plan.Hit.Element);
		Plan.BurnSeconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 3.f;
	}
	FGloamCrack Trunk;
	Trunk.From = Feet;
	Trunk.Direction = Way;
	Trunk.Length = Length;
	Plan.Cracks.Add(Trunk);
	const int32 Cracks = FMath::Clamp(Numbers.Count, Rank >= 10 ? 3 : 1, GloamWardenLocal::MostCracks);
	if (Cracks > 1)
	{
		// The side cracks leave the first one a little way out, so they do not lie on top of each other.
		const float Fork = 260.f;
		const FVector Knot = GloamKitLib::StopAtWall(Caster, Feet, Feet + Way * Fork);
		const bool bRoom = FVector::Dist2D(Feet, Knot) > Fork * 0.9f;       // else they start at the hero's feet
		for (int32 Index = 0; Index < Cracks - 1; ++Index)
		{
			FGloamCrack Branch;
			Branch.From = bRoom ? Knot : Feet;
			Branch.Direction = FRotator(0.f, (Index % 2 == 0 ? -27.f : 27.f) * (Index / 2 + 1), 0.f).RotateVector(Way);
			Branch.Length = bRoom ? Length - Fork : Length;
			Branch.Delay = bRoom ? Fork / Plan.Speed : 0.f;
			Plan.Cracks.Add(Branch);
		}
	}
	if (AGloamFault* Rift = GloamKitLib::Spawn<AGloamFault>(Me->GetWorld(), Feet))
	{
		Rift->Open(Caster, Plan);
		Caster->Remember(Rift);
	}
	Weight(Way, 0.06f, 1.f);
	Thump(0.7f, 1.f, 0.3f);
}

// ---------------------------------------------------------------- Keystones

void UGloamWardenKit::Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt)
{
	if (bRinging || Dealt <= 0.f || !Victim || !GloamKitLib::HasStone(this, EGloamKeystone::Resonance))
	{
		return;
	}
	if (++HitCount < 5)
	{
		return;
	}
	HitCount = 0;
	const FVector At = GloamKitLib::FeetOf(Victim);
	Soon(0.05f, [this, At]()
	{
		if (!Caster)
		{
			return;
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(At, GloamWardenLocal::PealReach, 0.2f, EGloamElement::Volt);
			Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(At), FVector::UpVector, 8, 240.f, 1.f);
		}
		GloamKitLib::Say(this, EGloamCue::Bell, At, FMath::FRandRange(1.25f, 1.4f));
		const FGloamCredit Nobody(Caster, EGloamSpell::None);   // the ring is the keystone's, not the skill's
		FGloamHit Peal;
		Peal.Amount = Caster->PowerDamage(1.f, EGloamElement::Force);
		Peal.Element = EGloamElement::Force;
		bRinging = true;                                        // the ring does not count towards the next one
		GloamKitLib::StrikeRound(Caster, At, GloamWardenLocal::PealReach, Peal);
		bRinging = false;
	});
}

void UGloamWardenKit::FoeFell(AGloamCreature* Who)
{
	for (UGloamWardenPath* Each : OpenPaths())
	{
		Each->FoeFell(Who);
	}
	for (FDebt& Each : Debts)
	{
		Each.PerBeat *= 0.5f;
	}
}
