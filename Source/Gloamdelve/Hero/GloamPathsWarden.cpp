#include "Hero/GloamPathsWarden.h"

#include "GloamBody.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWardenKit.h"
#include "Rules/GloamWardenPathRules.h"
#include "World/GloamBookWatch.h"
#include "World/GloamGround.h"

namespace GloamPathsWardenLocal
{
	const FLinearColor DarkIron(0.16f, 0.18f, 0.20f);
	const FLinearColor PaleBrass(1.f, 0.72f, 0.34f);
	constexpr float SmallHealth = 80.f;        // base health under which a foe counts as small
	constexpr float TapFor = 0.25f;            // the caster holds a held skill at least this long
	constexpr float ComboLasts = 1.3f;
	constexpr float Arrives = -7000.f;         // TakeHit cuts this pull to what is needed to arrive
	constexpr float ChainedReach = 550.f;      // Chained Anchor: how far beyond the ring

	// Standing Bells that are up, in every world.
	TArray<TWeakObjectPtr<AGloamSetBell>> SetBells;

	FVector Turned(const FVector& Way, float Degrees)
	{
		return FRotator(0.f, Degrees, 0.f).RotateVector(Way);
	}

	// Rings and glints in a second colour, as in the kit.
	EGloamElement Glint(EGloamElement Element)
	{
		return Element == EGloamElement::Force ? EGloamElement::Volt : Element;
	}

	bool IsGone(const TWeakObjectPtr<AGloamCreature>& Entry)
	{
		const AGloamCreature* Who = Entry.Get();
		return !Who || !Who->IsUp();
	}
}

// ---------------------------------------------------------------- What all sixteen share

void UGloamWardenPath::Step(float DeltaTime)
{
	UGloamWardenKit* Mine = Kit();
	if (!Mine || !Hero())
	{
		return;
	}
	bOpen = true;
	Mine->Join(this);
	const FGloamCredit Credit(Caster, Row.Spell);
	Run(DeltaTime);
}

void UGloamWardenPath::Clear()
{
	bOpen = false;
	Drop();
}

UGloamWardenKit* UGloamWardenPath::Kit() const
{
	return Caster ? Caster->FindKit<UGloamWardenKit>() : nullptr;
}

int32 UGloamWardenPath::Learned() const
{
	const UGloamHero* Who = UGloamGameInstance::HeroOf(Caster);
	return Who ? Who->Data().SpellRanks.FindRef(Row.Spell) : GloamPaths::FirstRank;
}

int32 UGloamWardenPath::Beyond() const
{
	return GloamWardenWays::Beyond(Learned());
}

float UGloamWardenPath::Pace() const
{
	return FMath::Max(GloamKitLib::SheetOf(Caster).CastRate, 0.1f);
}

float UGloamWardenPath::Swiftness() const
{
	const float Plain = GloamRules::SpellNumbers(Row.Spell, FMath::Max(RankNow(), 1)).Cooldown * Row.Numbers.Cooldown;
	return Plain > 0.f ? FMath::Clamp(NumbersNow().Cooldown / Plain, 0.4f, 1.f) : 1.f;
}

float UGloamWardenPath::Area() const
{
	return Caster->LensOn(Row.Spell).AreaScale;
}

float UGloamWardenPath::Long() const
{
	return Caster->LensOn(Row.Spell).LengthScale;
}

bool UGloamWardenPath::RollsEcho() const
{
	const float Chance = Caster->LensOn(Row.Spell).EchoChance;
	return Chance > 0.f && FMath::FRand() < Chance;
}

FGloamHit UGloamWardenPath::Blow(float Share, float Push, bool bStagger) const
{
	FGloamHit Hit = Caster->HitOf(Row.Spell, Share);
	Hit.PushSpeed = Push;
	Hit.bStagger = bStagger;
	return Hit;
}

void UGloamWardenPath::Pose(EGloamAct Act, float Lead, float Whole) const
{
	if (AGloamWizard* Me = Hero())
	{
		Me->Perform(Act, Whole / Pace(), Lead / FMath::Max(Whole, 0.05f));
	}
}

void UGloamWardenPath::EndPose(EGloamAct Act) const
{
	const AGloamWizard* Me = Hero();
	UGloamBody* Body = Me ? Me->GetBody() : nullptr;
	if (Body && Body->Acting() == Act)
	{
		Body->StopAct(0.2f);
	}
}

void UGloamWardenPath::Feel(const FVector& Way, float Stop, float Kick, float Shake, float Rumble) const
{
	if (AGloamWizard* Me = Hero())
	{
		if (Stop > 0.f)
		{
			Me->HitStop(Stop, nullptr);                         // the ones that were struck are held by the caster
		}
		if (Kick > 0.f)
		{
			Me->KickCamera(Way, Kick);
		}
		Me->Shake(Shake);
		GloamKitLib::Buzz(Caster, Rumble, 0.08f + 0.12f * Rumble);
	}
}

void UGloamWardenPath::Soon(float Seconds, TFunction<void()> Do)
{
	TWeakObjectPtr<UGloamWardenPath> Weak(this);
	Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
	{
		const UGloamWardenPath* Self = Weak.Get();
		const AGloamWizard* Me = Self && Self->IsOpen() ? Self->Hero() : nullptr;
		if (Me && Me->IsUp())
		{
			Todo();
		}
	});
}

bool UGloamWardenPath::IsSmall(const AGloamCreature* Who)
{
	const AGloamFoe* Foe = ::Cast<AGloamFoe>(Who);
	return Foe && GloamKitLib::IsCommon(Foe) && GloamRules::Foe(Foe->GetKind()).Health < GloamPathsWardenLocal::SmallHealth;
}

void UGloamWardenPath::Slow(AGloamCreature* Who, float Share, float DeltaTime)
{
	if (Who && Who->IsUp())
	{
		const FVector Walk = Who->GetVelocity();
		GloamKitLib::Carry(Who, FVector(Walk.X, Walk.Y, 0.0) * (-Share * DeltaTime));
	}
}

TArray<TWeakObjectPtr<AGloamCreature>> UGloamWardenPath::StrikeAll(const FVector& Centre, float Radius, const FGloamHit& Hit,
	bool bStaggersSmall, float Rim)
{
	TArray<TWeakObjectPtr<AGloamCreature>> Victims;
	const FVector Middle = GloamKitLib::Flat(Centre);
	GloamKitLib::SmashAround(Caster, Middle, Radius);
	TArray<AGloamCreature*> Found;
	Caster->Gather(Middle, Radius, Found);
	Found.RemoveAll([this, &Middle](const AGloamCreature* Each) { return !Caster->CanSee(Middle, Each); });
	Found.Sort([&Middle](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Middle) < FVector::DistSquared2D(B.GetActorLocation(), Middle);
	});
	for (AGloamCreature* Each : Found)
	{
		Victims.Add(Each);
	}
	int32 Order = 0;
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Victims)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		FGloamHit One = Hit;
		One.Origin = Middle;
		One.Amount *= Order++ == 0 ? 1.f : Rim;
		One.bStagger |= bStaggersSmall && IsSmall(Each);
		Caster->Strike(Each, One);
	}
	return Victims;
}

// ---------------------------------------------------------------- Slow Iron

float UGloamSlowIron::FullAfter() const
{
	// Second Stroke gathers a third quicker. A Swift lens gives half of its share.
	const float Quick = Caster->HasPower(EGloamPower::SecondStroke) ? 1.f - 0.33f * Caster->PowerShare(EGloamPower::SecondStroke) : 1.f;
	return GloamWardenWays::SlowIron::Gather * Quick * (0.5f + 0.5f * Swiftness()) / Pace();
}

void UGloamSlowIron::Wind(float& OutLead, float& OutWhole)
{
	namespace Iron = GloamWardenWays::SlowIron;
	OutLead = Iron::Lead;
	OutWhole = Iron::Lead + 0.1f;
	if (AGloamWizard* Me = Hero())
	{
		// The arms go up slowly and stay there: the blow of this move would only fall when the iron falls by itself.
		const float Up = Iron::Lead + FullAfter() + Iron::Waits;
		Me->Perform(EGloamAct::HeavySwing, Up + 0.25f, Up / (Up + 0.25f));
	}
}

bool UGloamSlowIron::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	bUp = true;
	bOver = false;
	bShone = false;
	RaisedFor = 0.f;
	NextMote = 0.f;
	return true;
}

void UGloamSlowIron::Hold(float DeltaTime)
{
	if (!bUp)
	{
		return;
	}
	RaisedFor += DeltaTime;
	NextMote -= DeltaTime;
	const float Full = FullAfter();
	const AGloamWizard* Me = Hero();
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	if (Fx && NextMote <= 0.f)
	{
		NextMote = 0.07f;
		Fx->Motes(EGloamMote::Glint, Me->HandAt(), FVector::UpVector, bShone ? 3 : 1, 90.f, 0.9f, bShone ? 1.2f : 0.8f, GloamPathsWardenLocal::PaleBrass);
	}
	if (!bShone && RaisedFor >= Full)
	{
		bShone = true;
		if (Fx)
		{
			Fx->Sparks(Me->HandAt(), FVector::UpVector, 10, GloamPathsWardenLocal::Glint(Element));
			Fx->Ring(Feet(), 120.f, 0.2f, Element);
		}
		GloamKitLib::Say(Caster, EGloamCue::Bell, Feet(), 1.6f);
		GloamKitLib::Buzz(Caster, 0.35f, 0.08f);
	}
	bOver = RaisedFor >= Full + GloamWardenWays::SlowIron::Waits;
}

void UGloamSlowIron::Released()
{
	namespace Iron = GloamWardenWays::SlowIron;
	if (!bUp)
	{
		return;
	}
	bUp = false;
	const FGloamCredit Credit(Caster, Row.Spell);
	if (!bOver && Caster->IsHeldDown(Row.Spell))
	{
		// A dodge or another skill: the charge is lost and costs nothing.
		Caster->ClearCooldown(Row.Spell);
		EndPose(EGloamAct::HeavySwing);
		return;
	}
	const float Full = FullAfter();
	const float Raised = FMath::Clamp((RaisedFor - GloamPathsWardenLocal::TapFor) / FMath::Max(Full - GloamPathsWardenLocal::TapFor, 0.05f), 0.f, 1.f);
	if (AGloamWizard* Me = Hero())
	{
		Me->Perform(EGloamAct::HeavySwing, Iron::Fall + 0.38f, Iron::Fall / (Iron::Fall + 0.38f));
	}
	GloamKitLib::Say(Caster, EGloamCue::MaulSwing, Feet(), FMath::Lerp(1.05f, 0.7f, Raised));
	Soon(Iron::Fall, [this, Raised]() { Fall(Raised, 1.f); });
	if (RankNow() >= 10)
	{
		Soon(Iron::Fall + 0.25f, [this, Raised]() { Fall(Raised, GloamWardenWays::SlowIron::Again); });
	}
	if (RollsEcho())
	{
		Soon(Iron::Fall + 0.4f, [this, Raised]() { Fall(Raised, 1.f); });
	}
}

void UGloamSlowIron::Fall(float Raised, float Part)
{
	namespace Iron = GloamWardenWays::SlowIron;
	const FVector Here = Feet();
	const FVector Aim = GloamKitLib::MeleeAim(Caster, 330.f);
	const FVector At = GloamKitLib::StopAtWall(Caster, Here, Here + Aim * (130.f * Long()));
	const float Radius = FMath::Lerp(Iron::TapRadius, Iron::Radius, Raised) * Area();
	const bool bFirst = Part >= 1.f;
	const bool bFull = Raised >= 1.f;
	const FGloamHit Hit = Blow(GloamWardenWays::IronShare(Learned(), Raised) * Part, bFirst ? FMath::Lerp(240.f, 480.f, Raised) : 0.f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 30.0), Radius, Hit.Element, bFirst ? 0.7f + 0.9f * Raised : 0.5f);
		Fx->Ring(At, Radius, bFirst ? 0.18f : 0.3f, Hit.Element);
		if (bFirst)
		{
			Fx->Scar(At, Radius * 0.8f, Hit.Element);
			Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 10 + FMath::RoundToInt32(18.f * Raised), 560.f, 0.6f, 1.4f);
			Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 12 + FMath::RoundToInt32(14.f * Raised), 280.f, 1.f, 1.8f);
		}
	}
	UGloamSecondHand::MaulMet(Caster, At, Aim, Radius, 360.f);
	const int32 Victims = StrikeAll(At, Radius, Hit, bFirst && bFull, Iron::Rim).Num();
	if (!bFirst)
	{
		return;
	}
	if (Victims > 0)
	{
		const float Back = -NumbersNow().Mana;
		Caster->GainMana(FMath::Min((Back > 0.f ? Back : Iron::Pressure) * Victims, Iron::PressureMost));
		GloamKitLib::Say(Caster, EGloamCue::MaulHit, At, FMath::Lerp(1.f, 0.72f, Raised));
	}
	if (bFull)
	{
		GloamKitLib::Say(Caster, EGloamCue::BellSlam, At, 1.15f);
	}
	Feel(Aim, Victims > 0 ? 0.03f + 0.05f * Raised : 0.f, 0.3f + 0.6f * Raised, 0.2f + 0.35f * Raised, 0.4f + 0.5f * Raised);
}

float UGloamSlowIron::Filter(FGloamHit& Hit, AActor* Causer, float Amount)
{
	if (!bUp)
	{
		return Amount;
	}
	Hit.bStagger = false;
	Hit.PushSpeed = 0.f;
	return Amount * (1.f - GloamWardenWays::SlowIron::Cut);
}

// ---------------------------------------------------------------- Marching Blows

void UGloamMarchingBlows::Wind(float& OutLead, float& OutWhole)
{
	namespace March = GloamWardenWays::Marching;
	// Second Stroke leaves out one of the light blows.
	BlowsNow = March::Blows - (Caster->HasPower(EGloamPower::SecondStroke) ? 1 : 0);
	Next = Memory > 0.f ? Next % BlowsNow : 0;
	bLastNow = Next == BlowsNow - 1;
	OutWhole = GloamWardenWays::BlowSeconds(bLastNow ? March::Blows - 1 : Next) * Swiftness();
	OutLead = OutWhole * (bLastNow ? 0.55f : 0.45f);
	Pose(bLastNow ? EGloamAct::HeavySwing : (Next % 2 == 0 ? EGloamAct::SwingA : EGloamAct::SwingB), OutLead, OutWhole + 0.08f);

	// The step: up to the next foe, never through it and never through a wall.
	const FVector Here = Feet();
	const FVector Aim = GloamKitLib::MeleeAim(Caster, 420.f);
	float Stride = March::Stride;
	if (const AGloamCreature* Close = GloamKitLib::BestFoe(Caster, Here, Aim, 480.f, 40.f))
	{
		Stride = FMath::Clamp(static_cast<float>(FVector::Dist2D(Here, Close->GetActorLocation())) - GloamKitLib::RadiusOf(Close) - 95.f, 0.f, Stride);
	}
	StrideLeft = FMath::Max(OutLead / Pace(), 0.05f);
	StrideSpeed = Stride > 5.f ? (GloamKitLib::Footing(Caster, Here, Here + Aim * Stride) - Here) / StrideLeft : FVector::ZeroVector;
	StrideSpeed.Z = 0.0;
	GloamKitLib::Say(Caster, EGloamCue::MaulSwing, Here, (bLastNow ? 0.82f : 1.02f + 0.04f * Next) * FMath::FRandRange(0.96f, 1.05f));
}

void UGloamMarchingBlows::Run(float DeltaTime)
{
	Memory -= DeltaTime;
	if (StrideLeft <= 0.f)
	{
		return;
	}
	AGloamWizard* Me = Hero();
	const float Now = FMath::Min(DeltaTime, StrideLeft);
	StrideLeft -= DeltaTime;
	if (Me->IsUp() && !Me->IsRushing() && !Me->IsRootedNow() && Caster->CastingNow() == Row.Spell && !StrideSpeed.IsNearlyZero())
	{
		Me->AddActorWorldOffset(StrideSpeed * Now, true);
	}
}

void UGloamMarchingBlows::Drop()
{
	Next = 0;
	Memory = 0.f;
	StrideLeft = 0.f;
}

bool UGloamMarchingBlows::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const FVector Aim = GloamKitLib::MeleeAim(Caster, Numbers.Range > 0.f ? Numbers.Range : 200.f);
	if (!Caster->IsEcho())
	{
		bLastFell = bLastNow;
		++Next;
		Memory = GloamPathsWardenLocal::ComboLasts;
	}
	const bool bLast = bLastFell;
	Fall(Aim, bLast, 1.f);
	if (Rank >= 10)
	{
		Soon(0.14f, [this, Aim, bLast]() { Fall(Aim, bLast, GloamWardenWays::Marching::Again); });
	}
	return true;
}

void UGloamMarchingBlows::Fall(const FVector& Way, bool bLast, float Part)
{
	namespace March = GloamWardenWays::Marching;
	const bool bFirst = Part >= 1.f;
	const FVector Here = Feet();
	const FGloamSpellNumbers Mine = NumbersNow();
	const float Reach = Mine.Range > 0.f ? Mine.Range : 200.f;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const FGloamHit Hit = Blow((bLast ? March::Last.At(Beyond()) * Caster->PowerSkill(EGloamPower::SecondStroke) : March::Each) * Part, bFirst ? (bLast ? 480.f : March::Push) : 0.f);
	int32 Victims = 0;
	FVector At = Here + Way * 110.f;
	UGloamSecondHand::MaulMet(Caster, bLast ? At : Here, Way, bLast ? March::LastRadius * Area() : Reach, bLast ? 360.f : March::Degrees);
	if (bLast)
	{
		const float Round = March::LastRadius * Area();
		At = GloamKitLib::StopAtWall(Caster, Here, At);
		if (Fx)
		{
			Fx->Burst(At + FVector(0.0, 0.0, 30.0), Round, Hit.Element, bFirst ? 1.f : 0.45f);
			Fx->Ring(At, Round, bFirst ? 0.17f : 0.28f, Hit.Element);
			if (bFirst)
			{
				Fx->Motes(EGloamMote::Dust, At, Way, 18, 320.f, 0.8f, 1.7f);
			}
		}
		Victims = StrikeAll(At, Round, Hit, bFirst).Num();
	}
	else
	{
		const float Sweep = GloamKitLib::ArcOf(Caster, Row.Spell, March::Degrees);
		if (Fx)
		{
			Fx->Arc(Here + FVector(0.0, 0.0, 75.0), Way, Reach + 20.f, Sweep, bFirst ? 0.14f : 0.24f, Hit.Element);
		}
		Victims = GloamKitLib::StrikeArc(Caster, Here, Way, Reach, Sweep, Hit).Num();
	}
	if (!bFirst)
	{
		return;
	}
	if (Victims > 0)
	{
		const float Share = Mine.Mana < 0.f ? -Mine.Mana / 6.f : 1.f;
		Caster->GainMana(FMath::Min(March::Pressure * Share * Victims, March::PressureMost));
		GloamKitLib::Say(Caster, EGloamCue::MaulHit, At, (bLast ? 0.82f : 1.08f) * FMath::FRandRange(0.95f, 1.05f));
	}
	if (Victims > 0 || bLast)
	{
		Feel(Way, bLast && Victims > 0 ? 0.05f : 0.f, bLast ? 0.5f : 0.18f, bLast ? 0.34f : 0.12f, bLast ? 0.6f : 0.3f);
	}
}

// ---------------------------------------------------------------- Dropped Anchor

void AGloamAnchorStuck::Let(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, int32 InMost, int32 InLearned)
{
	SourceCaster = InCaster;
	Radius = InRadius;
	Seconds = InSeconds;
	Most = InMost;
	LearnedRank = InLearned;
	AddBody(GloamKitLib::MeshOr(InCaster, TEXT("SM_AnchorFallen"), TEXT("SM_FxLodestar")), GloamPathsWardenLocal::DarkIron, -1.f, FVector(0.55));
	BodyJoints[0]->SetWorldRotation(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f));
	BodyJoints[0]->SetRelativeLocation(FVector(0.0, 0.0, 700.0));
}

void AGloamAnchorStuck::EndPlay(const EEndPlayReason::Type Reason)
{
	Loosen();
	Super::EndPlay(Reason);
}

void AGloamAnchorStuck::Loosen()
{
	if (UGloamFx* Fx = Links.Num() > 0 ? UGloamFx::Get(this) : nullptr)
	{
		for (const int32 Link : Links)
		{
			Fx->EndPool(Link);
		}
	}
	Links.Reset();
}

void AGloamAnchorStuck::Land()
{
	UGloamSpellCaster* From = Source();
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	FGloamHit Hit = From->HitOf(EGloamSpell::AnchorToss, GloamWardenWays::DroppedAnchor::Landing);
	Hit.bStagger = true;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx)
	{
		Fx->Burst(At + FVector(0.0, 0.0, 30.0), Radius * 0.7f, Hit.Element, 1.1f);
		Fx->Ring(At, Radius, 0.2f, Hit.Element);
		Fx->Scar(At, Radius * 0.6f, Hit.Element);
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 24, 340.f, 1.f, 1.8f);
		Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 14, 520.f, 0.6f, 1.3f);
	}
	GloamKitLib::Say(this, EGloamCue::AnchorHit, At, 0.75f);
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.35f);
	}
	GloamKitLib::Buzz(this, 0.6f, 0.12f);
	GloamKitLib::StrikeRound(From, At, Radius, Hit);
	if (IsActorBeingDestroyed())
	{
		return;
	}

	// The nearest are chained, but never a boss.
	TArray<AGloamCreature*> Found;
	From->Gather(At, Radius, Found);
	Found.RemoveAll([From, &At](const AGloamCreature* Each) { return !GloamKitLib::CanBeMoved(Each) || !From->CanSee(At, Each); });
	Found.Sort([&At](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), At) < FVector::DistSquared2D(B.GetActorLocation(), At);
	});
	for (int32 Index = 0; Index < FMath::Min(Found.Num(), Most); ++Index)
	{
		Chained.Add(Found[Index]);
		if (Fx)
		{
			Links.Add(Fx->Chain(BodyJoints[0], Found[Index]->GetRootComponent(), Hit.Element));
		}
	}
}

void AGloamAnchorStuck::Haul()
{
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	Chained.RemoveAll([](const TWeakObjectPtr<AGloamCreature>& Entry) { return GloamPathsWardenLocal::IsGone(Entry); });
	const FVector Home = GloamKitLib::FeetOf(Me);
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	GloamKitLib::Say(this, EGloamCue::AnchorThrow, At, 0.8f);
	Loosen();
	const TArray<TWeakObjectPtr<AGloamCreature>> Those = Chained;
	const FGloamHit Pull = From->HitOf(EGloamSpell::AnchorToss, GloamWardenWays::HaulEach(LearnedRank, Those.Num()));
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		const FVector Side = (GloamKitLib::FeetOf(Each) - Home).GetSafeNormal2D();
		FGloamHit Hit = Pull;
		Hit.Origin = Home + Side * 60.f;                        // it stops in front of the hero, not on top
		Hit.PushSpeed = GloamPathsWardenLocal::Arrives;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Beam(UGloamSpellCaster::Raised(Each->GetActorLocation()), UGloamSpellCaster::Raised(Home), 10.f, 0.22f, Hit.Element);
			Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), Each->GetActorLocation(), -Side, 9, 420.f, 0.5f);
		}
		From->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
		if (Entry.IsValid() && Each->IsUp())
		{
			Each->Root(GloamWardenWays::DroppedAnchor::Roots);
		}
	}
	if (Those.Num() > 0)
	{
		GloamKitLib::Say(this, EGloamCue::AnchorHit, Home, 1.f);
		GloamKitLib::Buzz(this, 0.6f, 0.14f);
	}
}

void AGloamAnchorStuck::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	namespace Way = GloamWardenWays::DroppedAnchor;
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	if (!From || !Me || !BodyJoints.IsValidIndex(0) || !BodyJoints[0])
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	StageTime += DeltaTime;
	const FVector At = GloamKitLib::Flat(GetActorLocation());

	if (Stage == 0)
	{
		const float Part = FMath::Clamp(StageTime / Way::Falls, 0.f, 1.f);
		BodyJoints[0]->SetRelativeLocation(FVector(0.0, 0.0, 700.0 * (1.0 - Part * Part)));
		if (Part >= 1.f)
		{
			Stage = 1;
			StageTime = 0.f;
			Land();
		}
		return;
	}
	if (Stage == 1)
	{
		bKept = bKept && From->IsHeldDown(EGloamSpell::AnchorToss);
		const float Pulls = From->LensOn(EGloamSpell::AnchorToss).Gather;
		for (const TWeakObjectPtr<AGloamCreature>& Entry : Chained)
		{
			AGloamCreature* Each = Entry.Get();
			if (!Each || !Each->IsUp())
			{
				continue;
			}
			const FVector Gap = At - GloamKitLib::FeetOf(Each);
			const float Far = static_cast<float>(Gap.Size2D());
			if (Far > Radius)
			{
				GloamKitLib::Carry(Each, Gap.GetSafeNormal2D() * FMath::Min(Far - Radius, 1500.f * DeltaTime));
			}
			else if (Pulls > 0.f && Far > 110.f)
			{
				GloamKitLib::Carry(Each, Gap.GetSafeNormal2D() * (Pulls * 1.5f * DeltaTime));      // a Gather lens
			}
		}
		TArray<AGloamCreature*> Near;
		From->Gather(At, Radius, Near);
		for (AGloamCreature* Each : Near)
		{
			if (GloamKitLib::IsBoss(Each))
			{
				UGloamWardenPath::Slow(Each, Way::Slows, DeltaTime);
			}
		}
		if (StageTime >= Seconds || (bWanted && StageTime >= 0.12f) || (bKept && StageTime >= 1.f))
		{
			Stage = 2;
			StageTime = 0.f;
			Haul();
		}
		return;
	}

	// Home on its chain. An echo hauls once more.
	if (bTwice && StageTime >= 0.3f)
	{
		bTwice = false;
		StageTime = 0.f;
		Haul();
		return;
	}
	const float Part = FMath::Clamp(StageTime / 0.25f, 0.f, 1.f);
	BodyJoints[0]->SetWorldLocation(FMath::Lerp(At, Me->HandAt(), Part * Part));
	BodyJoints[0]->SetRelativeScale3D(FVector(FMath::Lerp(0.55, 0.12, Part)));
	if (Part >= 1.f && !bTwice)
	{
		Destroy();
	}
}

void UGloamDroppedAnchor::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.22f;
	OutWhole = 0.44f;
	Pose(EGloamAct::Throw, OutLead, 0.56f);
}

bool UGloamDroppedAnchor::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::DroppedAnchor;
	if (Caster->IsEcho() || IsBusy())
	{
		// The echo hauls twice. A second cast while it stands (from the console) is the second press.
		for (const TWeakObjectPtr<AGloamAnchorStuck>& Entry : Standing)
		{
			if (AGloamAnchorStuck* Each = Entry.Get())
			{
				(Caster->IsEcho() ? Each->bTwice : Each->bWanted) = true;
			}
		}
		return true;
	}
	const FVector Here = Feet();
	const FVector Spot = Caster->PickGround(Numbers.Range > 0.f ? Numbers.Range : 900.f, Way::Falls);
	const FVector Gap = Spot - Here;
	const float Far = static_cast<float>(FMath::Max(Gap.Size2D(), 160.0));
	const FVector Aim = Gap.GetSafeNormal2D(1.0, Hero()->GetAim());
	const int32 Chains = Way::Chains + (Beyond() >= 7 ? 1 : 0) + Caster->PowerCount(EGloamPower::ChainedAnchor, 3);

	TArray<FVector, TInlineAllocator<6>> Spots;
	Spots.Add(Spot);
	for (int32 Index = 0; Index < FMath::Clamp(Caster->LensOn(Row.Spell).Extra, 0, 3); ++Index)
	{
		Spots.Add(Here + GloamPathsWardenLocal::Turned(Aim, (Index % 2 == 0 ? 45.f : -45.f) * (Index / 2 + 1)) * Far);
	}
	if (Rank >= 10)
	{
		Spots.Add(Here - Aim * FMath::Min(Far, 350.f));
	}
	Standing.Reset();
	for (const FVector& Each : Spots)
	{
		const FVector At = GloamKitLib::Footing(Caster, Here, Each);
		if (AGloamAnchorStuck* Iron = GloamKitLib::Spawn<AGloamAnchorStuck>(Hero()->GetWorld(), GloamKitLib::Flat(At)))
		{
			Iron->Let(Caster, Way::Radius * Area(), Way::Seconds * Long(), Chains, Learned());
			Iron->bKept = Caster->IsHeldDown(Row.Spell);
			Iron->bWanted = bSoon;
			Caster->Remember(Iron);
			Standing.Add(Iron);
		}
	}
	bSoon = false;
	GloamKitLib::Say(Caster, EGloamCue::AnchorThrow, Here, FMath::FRandRange(0.9f, 1.f));
	Feel(Aim, 0.f, 0.2f, 0.14f, 0.35f);
	return true;
}

bool UGloamDroppedAnchor::Press()
{
	if (Caster->CastingNow() == Row.Spell && Caster->IsWindingUp())
	{
		bSoon = true;
		return true;
	}
	bool bAny = false;
	for (const TWeakObjectPtr<AGloamAnchorStuck>& Entry : Standing)
	{
		AGloamAnchorStuck* Each = Entry.Get();
		if (Each && Each->Stands())
		{
			Each->bWanted = true;
			bAny = true;
		}
	}
	return bAny;
}

bool UGloamDroppedAnchor::IsBusy() const
{
	return Standing.ContainsByPredicate([](const TWeakObjectPtr<AGloamAnchorStuck>& Entry) { return Entry.IsValid() && Entry->Stands(); });
}

void UGloamDroppedAnchor::Run(float DeltaTime)
{
	if (bSoon && Caster->CastingNow() != Row.Spell)
	{
		bSoon = false;                                          // the throw never came
	}
}

void UGloamDroppedAnchor::Drop()
{
	for (const TWeakObjectPtr<AGloamAnchorStuck>& Entry : Standing)
	{
		if (AGloamAnchorStuck* Each = Entry.Get())
		{
			Each->Destroy();
		}
	}
	Standing.Reset();
	bSoon = false;
}

// ---------------------------------------------------------------- Swung Anchor

void AGloamAnchorOnChain::Show()
{
	AddBody(GloamKitLib::MeshOr(this, TEXT("SM_HeldAnchorHook"), TEXT("SM_FxLodestar")), GloamPathsWardenLocal::DarkIron, -1.f, FVector(1.1));
	for (int32 Index = 0; Index < 12; ++Index)
	{
		AddBody(TEXT("SM_FxShard"), GloamPathsWardenLocal::PaleBrass, 0.5f, FVector(1.5, 1.7, 0.7));
	}
}

void AGloamAnchorOnChain::Follow(const FVector& Hand, const FVector& Head, const FVector& Along)
{
	if (!BodyJoints.IsValidIndex(0) || !BodyJoints[0])
	{
		return;
	}
	const FVector Nose = (Head - Hand).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	BodyJoints[0]->SetWorldLocationAndRotation(Head, FRotationMatrix::MakeFromZX(-Nose, Along).ToQuat());
	LayChain(1, Hand, Head, 12.f);
}

void UGloamSwungAnchor::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.22f;
	OutWhole = 0.40f;
	Pose(EGloamAct::Throw, OutLead, 0.56f);
}

float UGloamSwungAnchor::Haste() const
{
	return Left > 0.f ? GloamWardenWays::SwungAnchor::Walk : 1.f;
}

bool UGloamSwungAnchor::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::SwungAnchor;
	if (Caster->IsEcho())
	{
		Left += Left > 0.f ? 2.f * Way::Turn : 0.f;             // two more turns
		return true;
	}
	Drop();
	Anchors = FMath::Clamp(1 + (Rank >= 10 ? 1 : 0) + Caster->LensOn(Row.Spell).Extra, 1, 4);
	Left = Way::Seconds * Long();
	Age = 0.f;
	Turns = -1;
	Yaw = static_cast<float>(Hero()->GetAim().Rotation().Yaw) - 90.f;
	for (int32 Index = 0; Index < Anchors; ++Index)
	{
		if (AGloamAnchorOnChain* Iron = GloamKitLib::Spawn<AGloamAnchorOnChain>(Hero()->GetWorld(), Feet()))
		{
			Iron->Show();
			Caster->Remember(Iron);
			Irons.Add(Iron);
		}
	}
	GloamKitLib::Say(Caster, EGloamCue::AnchorThrow, Feet(), 0.85f);
	Feel(Hero()->GetAim(), 0.f, 0.2f, 0.15f, 0.4f);
	return true;
}

void UGloamSwungAnchor::NewTurn()
{
	namespace Way = GloamWardenWays::SwungAnchor;
	Struck.Reset();
	Struck.SetNum(Anchors);
	const FVector Here = Feet();
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Here, Way::Outer * Area(), 0.3f, Element);
	}
	GloamKitLib::Say(Caster, EGloamCue::RiptideSpin, Here, 0.8f);
	if (Caster->CastingNow() == EGloamSpell::None)
	{
		Pose(EGloamAct::HeavySwing, Way::Turn * 0.45f * Pace(), Way::Turn * Pace());
	}
	if (!Caster->HasPower(EGloamPower::ChainedAnchor))
	{
		return;
	}
	// Chained Anchor: the hook leaps out to one more foe beyond the ring.
	const float Rim = Way::Outer * Area();
	TArray<AGloamCreature*> Found;
	Caster->Gather(Here, Rim + GloamPathsWardenLocal::ChainedReach, Found);
	AGloamCreature* Best = nullptr;
	double Closest = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		const double Gap = FVector::Dist2D(Each->GetActorLocation(), Here);
		if (Gap - GloamKitLib::RadiusOf(Each) > Rim && Gap < Closest && Caster->CanSee(Here, Each))
		{
			Closest = Gap;
			Best = Each;
		}
	}
	if (Best)
	{
		FGloamHit Hit = Blow(GloamWardenWays::SwingShare(Learned(), 1, 0) * Caster->PowerShare(EGloamPower::ChainedAnchor));
		Hit.Origin = Here;
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Beam(Hero()->HandAt(), UGloamSpellCaster::Raised(Best->GetActorLocation()), 10.f, 0.2f, Element);
		}
		Caster->Strike(Best, Hit);
	}
}

void UGloamSwungAnchor::Run(float DeltaTime)
{
	namespace Way = GloamWardenWays::SwungAnchor;
	if (Left <= 0.f)
	{
		return;
	}
	Age += DeltaTime;
	Left -= DeltaTime;
	const int32 TurnNow = FMath::FloorToInt32(Age / Way::Turn);
	if (Left <= 0.f || !Hero()->IsUp())
	{
		Drop();
		return;
	}
	if (TurnNow != Turns)
	{
		Turns = TurnNow;
		NewTurn();
		if (Left <= 0.f)
		{
			return;
		}
	}

	const float Sweep = 360.f * DeltaTime / Way::Turn;
	const float Before = Yaw;
	Yaw = FRotator::ClampAxis(Yaw + Sweep);
	NextSmash -= DeltaTime;
	const bool bSmash = NextSmash <= 0.f;
	if (bSmash)
	{
		NextSmash = 0.06f;
	}
	const FVector Here = Feet();
	const FVector Hand = Hero()->HandAt();
	const float Rim = Way::Outer * Area();
	const bool bLastTurn = Left <= Way::Turn;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	TArray<AGloamCreature*> Found;
	Caster->Gather(Here, Rim, Found);
	TArray<TWeakObjectPtr<AGloamCreature>> Those;
	for (AGloamCreature* Each : Found)
	{
		if (FVector::Dist2D(Each->GetActorLocation(), Here) + GloamKitLib::RadiusOf(Each) >= Way::Inner)
		{
			Those.Add(Each);
		}
	}
	for (int32 Index = 0; Index < Anchors; ++Index)
	{
		const float From = Before + 360.f * Index / Anchors;
		const FVector Out = FRotator(0.f, From + Sweep, 0.f).Vector();
		const FVector End = GloamKitLib::StopAtWall(Caster, Here, Here + Out * (Rim - 40.f));
		const FVector Along(-Out.Y, Out.X, 0.0);
		if (AGloamAnchorOnChain* Iron = Irons.IsValidIndex(Index) ? Irons[Index].Get() : nullptr)
		{
			Iron->Follow(Hand, End + FVector(0.0, 0.0, 85.0), Along);
		}
		if (bSmash)
		{
			GloamKitLib::SmashAlong(Caster, Here + (End - Here) * 0.55, End, 45.f);
			if (Fx)
			{
				Fx->Arc(Here + FVector(0.0, 0.0, 80.0), Out, Rim, 40.f, 0.12f, Element);
				Fx->Motes(UGloamSpellCaster::MoteOf(Element), End + FVector(0.0, 0.0, 70.0), Along, 3, 300.f, 0.4f);
			}
		}
		for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
		{
			AGloamCreature* Each = Entry.Get();
			if (!Each || !Each->IsUp() || !Struck.IsValidIndex(Index) || Struck[Index].Contains(Entry))
			{
				continue;
			}
			const FVector Gap = GloamKitLib::FeetOf(Each) - Here;
			const float Wide = FMath::RadiansToDegrees(FMath::Atan2(GloamKitLib::RadiusOf(Each) + 20.f, FMath::Max(static_cast<float>(Gap.Size2D()), 60.f)));
			const float Off = FMath::FindDeltaAngleDegrees(From, static_cast<float>(Gap.Rotation().Yaw));
			if (Off < -Wide || Off > Sweep + Wide || !Caster->CanSee(Here, Each))
			{
				continue;
			}
			FGloamHit Hit = Blow(GloamWardenWays::SwingShare(Learned(), Anchors, Struck[Index].Num()), bLastTurn ? Way::Throw : 0.f);
			Hit.Origin = Here;
			Struck[Index].Add(Entry);
			if (Fx)
			{
				Fx->Sparks(UGloamSpellCaster::Raised(Each->GetActorLocation()), Along, 7, Hit.Element);
			}
			GloamKitLib::Say(Caster, EGloamCue::AnchorHit, Each->GetActorLocation(), FMath::FRandRange(1.f, 1.12f));
			GloamKitLib::Buzz(Caster, 0.35f, 0.06f);
			Caster->Strike(Each, Hit);
			if (Left <= 0.f)
			{
				return;                                         // the blow ended the fight, and Clear came in the middle of it
			}
		}
	}
}

void UGloamSwungAnchor::Drop()
{
	Left = 0.f;
	Struck.Reset();
	for (const TWeakObjectPtr<AGloamAnchorOnChain>& Entry : Irons)
	{
		if (AGloamAnchorOnChain* Each = Entry.Get())
		{
			Each->Destroy();
		}
	}
	Irons.Reset();
}

// ---------------------------------------------------------------- Returning Toll

void AGloamReturningRing::Start(UGloamSpellCaster* InCaster, float InWay, float InThick, int32 InLearned, float InAgainRadius)
{
	SourceCaster = InCaster;
	Middle = GloamKitLib::Flat(GetActorLocation());
	Thick = InThick;
	LearnedRank = InLearned;
	AgainRadius = InAgainRadius;
	const FLinearColor Colour = GloamElementColour(InCaster->ElementOf(EGloamSpell::BellSlam));
	for (int32 Index = 0; Index < Sides; ++Index)
	{
		const FVector Ray = FRotator(0.f, Index * 360.f / Sides, 0.f).Vector();
		const float Far = static_cast<float>(FVector::Dist2D(Middle, GloamKitLib::StopAtWall(InCaster, Middle, Middle + Ray * InWay)));
		Reach.Add(FMath::Max(Far, 40.f));
		Farthest = FMath::Max(Farthest, Reach.Last());
		AddBody(TEXT("SM_FxShard"), Colour, 4.f, FVector(1.0, 1.0, 1.0));
	}
}

int32 AGloamReturningRing::SideOf(const FVector& Gap) const
{
	const float Turn = FRotator::ClampAxis(static_cast<float>(Gap.Rotation().Yaw));
	return FMath::RoundToInt32(Turn * Sides / 360.f) % Sides;
}

void AGloamReturningRing::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	namespace Way = GloamWardenWays::ReturningToll;
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	if (!From || !Me)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	Age += DeltaTime;
	const float Run = Age * Way::Speed;
	if (Run > Farthest)
	{
		// It comes home to the hero, wherever that is now.
		if (!bTurned)
		{
			bTurned = true;
			GloamKitLib::Say(this, EGloamCue::Bell, Middle, 0.8f);
		}
		const FVector Home = GloamKitLib::FeetOf(Me);
		const float Rest = FMath::Max((2.f * Farthest - Run) / Way::Speed, DeltaTime);
		Middle += (Home - Middle) * FMath::Min(DeltaTime / Rest, 1.f);
	}

	NextSmash -= DeltaTime;
	if (NextSmash <= 0.f && Run <= Farthest)
	{
		NextSmash = 0.08f;
		GloamKitLib::SmashAround(From, Middle, Run);
	}

	const EGloamElement Element = From->ElementOf(EGloamSpell::BellSlam);
	UGloamFx* Fx = UGloamFx::Get(this);
	for (int32 Index = 0; Index < BodyJoints.Num() && Index < Sides; ++Index)
	{
		if (!BodyJoints[Index])
		{
			continue;
		}
		const float Far = GloamWardenWays::RingAt(Age, Reach[Index]);
		const FRotator Turn(0.f, Index * 360.f / Sides, 0.f);
		const FVector Spot = Middle + Turn.Vector() * FMath::Max(Far, 1.f) + FVector(0.0, 0.0, 45.0);
		const float Piece = Far > 0.f ? 2.f * UE_PI * Far / Sides / 20.f * 1.05f : 0.01f;
		BodyJoints[Index]->SetWorldLocationAndRotation(Spot, FRotator(0.f, Turn.Yaw + 90.f, 0.f));
		BodyJoints[Index]->SetWorldScale3D(FVector(FMath::Max(Piece, 0.01f), Far > 0.f ? Thick / 60.f * 1.6f : 0.01f, Far > 0.f ? 1.6f : 0.01f));
		if (Fx && Far > 0.f && FMath::FRand() < DeltaTime * 5.f)
		{
			Fx->Motes(EGloamMote::Glint, Spot, FVector::UpVector, 1, 120.f, 0.8f, 1.f, GloamPathsWardenLocal::PaleBrass);
		}
	}

	TArray<AGloamCreature*> Found;
	From->Gather(Middle, Farthest + 60.f, Found);
	TArray<TWeakObjectPtr<AGloamCreature>> Those;
	for (AGloamCreature* Each : Found)
	{
		Those.Add(Each);
	}
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		const FVector Gap = GloamKitLib::FeetOf(Each) - Middle;
		const float Side = Reach[SideOf(Gap)];
		const float Wide = GloamKitLib::RadiusOf(Each) + Thick * 0.5f;
		const float Far = static_cast<float>(Gap.Size2D());
		const float Now = GloamWardenWays::RingAt(Age, Side);
		if (Far - Wide > Side)
		{
			continue;                                           // the ring turned before it
		}
		const bool bOutward = Run <= Side;
		if (bOutward ? (Now < Far - Wide || Out.Contains(Entry)) : (Now > Far + Wide || Back.Contains(Entry)))
		{
			continue;
		}
		if (!From->CanSee(Middle, Each))
		{
			continue;
		}
		(bOutward ? Out : Back).Add(Entry);
		FGloamHit Hit = From->HitOf(EGloamSpell::BellSlam, bOutward ? Way::Out : Way::Back.At(GloamWardenWays::Beyond(LearnedRank)));
		Hit.PushSpeed = bOutward ? Way::Push : -Way::Pull;
		Hit.bStagger = !bOutward;
		Hit.Origin = Middle;
		From->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}

	if (Run >= 2.f * Farthest)
	{
		const FVector Home = GloamKitLib::FeetOf(Me);
		if (Fx)
		{
			Fx->Ring(Home, AgainRadius > 0.f ? AgainRadius : 160.f, 0.18f, Element);
		}
		if (AgainRadius > 0.f)
		{
			if (Fx)
			{
				Fx->Burst(Home + FVector(0.0, 0.0, 40.0), AgainRadius * 0.6f, Element, 1.f);
				Fx->Motes(EGloamMote::Dust, Home, FVector::UpVector, 22, 400.f, 1.f, 1.9f);
			}
			GloamKitLib::Say(this, EGloamCue::BellSlam, Home, 1.2f);
			GloamKitLib::Buzz(this, 0.6f, 0.14f);
			FGloamHit Hit = From->HitOf(EGloamSpell::BellSlam, Way::Again);
			Hit.PushSpeed = Way::Push;
			Hit.bStagger = true;
			GloamKitLib::StrikeRound(From, Home, AgainRadius, Hit);
		}
		Destroy();
	}
}

void UGloamReturningToll::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.32f;
	OutWhole = 0.60f;
	Pose(EGloamAct::Slam, OutLead, 0.76f);
}

bool UGloamReturningToll::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::ReturningToll;
	const FVector Here = Feet();
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	if (AGloamReturningRing* Ring = GloamKitLib::Spawn<AGloamReturningRing>(Hero()->GetWorld(), Here))
	{
		// Broad makes the ring thicker, and half of it goes into the way.
		Ring->Start(Caster, Way::Way * Long() * (0.5f + 0.5f * Area()), Way::Thick * Area(), Learned(), Rank >= 10 ? Way::AgainRadius * Area() : 0.f);
		Caster->Remember(Ring);
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(Here + FVector(0.0, 0.0, 40.0), 200.f, Element, 1.3f);
		Fx->Scar(Here, 220.f, Element);
		Fx->Motes(EGloamMote::Dust, Here, FVector::UpVector, 28, 420.f, 1.f, 2.f);
		Fx->Motes(EGloamMote::Chip, Here, FVector::UpVector, 18, 580.f, 0.7f, 1.4f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BellSlam, Here, FMath::FRandRange(0.94f, 1.02f));
	Feel(Hero()->GetAim(), 0.05f, 0.7f, 0.5f, 0.8f);
	if (!Caster->IsEcho())
	{
		Kit()->TollAfterSlam();
	}
	return true;
}

// ---------------------------------------------------------------- Standing Bell

void GloamWardenBells::Blow(const UObject* Context, const FVector& From, const FVector& To, float HalfWidth)
{
	const UWorld* World = GloamPathsWardenLocal::SetBells.Num() > 0 && Context ? Context->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (const TWeakObjectPtr<AGloamSetBell>& Entry : GloamPathsWardenLocal::SetBells)
	{
		AGloamSetBell* Each = Entry.Get();
		if (Each && Each->GetWorld() == World)
		{
			Each->Hear(From, To, HalfWidth);
		}
	}
}

void AGloamSetBell::Set(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, int32 InLearned, bool bInLast, float InEcho)
{
	SourceCaster = InCaster;
	Radius = InRadius;
	Life = InSeconds;
	LearnedRank = InLearned;
	bLast = bInLast;
	Echo = InEcho;
	AddBody(GloamKitLib::MeshOr(InCaster, TEXT("SM_ChoirBell"), TEXT("SM_ChimeBell")), GloamPathsWardenLocal::PaleBrass, -1.f, FVector(0.8));
	GloamPathsWardenLocal::SetBells.Add(this);
	Rest = GloamWardenWays::StandingBell::Rest;
}

void AGloamSetBell::EndPlay(const EEndPlayReason::Type Reason)
{
	GloamPathsWardenLocal::SetBells.RemoveAll([this](const TWeakObjectPtr<AGloamSetBell>& Entry) { return !Entry.IsValid() || Entry.Get() == this; });
	Super::EndPlay(Reason);
}

void AGloamSetBell::Hear(const FVector& From, const FVector& To, float HalfWidth)
{
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	const FVector Near = FMath::ClosestPointOnSegment(At, GloamKitLib::Flat(From), GloamKitLib::Flat(To));
	if (!bRinging && Life > 0.f && FVector::Dist2D(At, Near) <= HalfWidth + 60.f)
	{
		bStruck = bStruck || Rest <= 0.1f;                      // it rings in its own time, not in the middle of somebody's blow
	}
}

void AGloamSetBell::Ring(float Share, bool bFull)
{
	UGloamSpellCaster* From = Source();
	const FVector At = GloamKitLib::Flat(GetActorLocation());
	FGloamHit Hit = From->HitOf(EGloamSpell::BellSlam, Share);
	Hit.bStagger = bFull;
	Hit.PushSpeed = bFull ? 500.f : 0.f;
	Swing = 1.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(At, Radius, bFull ? 0.18f : 0.28f, Hit.Element);
		Fx->Motes(EGloamMote::Glint, At + FVector(0.0, 0.0, 130.0), FVector::UpVector, 8, 200.f, 1.f, 1.f, GloamPathsWardenLocal::PaleBrass);
		if (bFull)
		{
			Fx->Burst(At + FVector(0.0, 0.0, 60.0), Radius * 0.6f, Hit.Element, 1.5f);
			Fx->Ring(At, Radius * 0.7f, 0.34f, GloamPathsWardenLocal::Glint(Hit.Element));
			Fx->Scar(At, Radius * 0.7f, Hit.Element);
		}
	}
	GloamKitLib::Say(this, bFull ? EGloamCue::BellSlam : EGloamCue::Bell, At, bFull ? 0.95f : FMath::FRandRange(0.72f, 0.8f));
	GloamKitLib::Buzz(this, bFull ? 0.7f : 0.2f, bFull ? 0.18f : 0.06f);
	TGuardValue<bool> Mine(bRinging, true);
	GloamKitLib::StrikeRound(From, At, Radius, Hit);
}

void AGloamSetBell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	namespace Way = GloamWardenWays::StandingBell;
	UGloamSpellCaster* From = Source();
	if (!From || !BodyJoints.IsValidIndex(0) || !BodyJoints[0])
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	Age += DeltaTime;
	Rest -= DeltaTime;
	Life -= DeltaTime;
	Swing = FMath::Max(Swing - DeltaTime * 1.6f, 0.f);
	const float Up = FMath::Clamp(Age / 0.12f, 0.f, 1.f);
	BodyJoints[0]->SetRelativeLocation(FVector(0.0, 0.0, 260.0 * (1.0 - Up)));
	BodyJoints[0]->SetRelativeRotation(FRotator(FMath::Sin(Age * 17.f) * 7.f * Swing, 0.f, FMath::Cos(Age * 13.f) * 4.f * Swing));

	if (Life > 0.f && bStruck && Rest <= 0.f)
	{
		bStruck = false;
		Rest = Way::Rest;
		++Rings;
		GloamBook::BellRang(this, Rings);
		Ring(Way::Ring.At(GloamWardenWays::Beyond(LearnedRank)), false);
		if (IsActorBeingDestroyed())
		{
			return;
		}
		bStruck = Echo > 0.f && FMath::FRand() < Echo;          // an Echo lens: this one may ring once more
		if (Rings >= Way::Most)
		{
			Life = 0.f;
		}
	}
	if (Life > 0.f)
	{
		return;
	}
	if (bLast)
	{
		bLast = false;
		Ring(Way::Last, true);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Dust, GetActorLocation(), FVector::UpVector, 16, 200.f, 1.f, 1.6f);
	}
	Destroy();
}

void UGloamStandingBell::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.32f;
	OutWhole = 0.60f;
	Pose(EGloamAct::Slam, OutLead, 0.76f);
}

bool UGloamStandingBell::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::StandingBell;
	if (Caster->IsEcho())
	{
		return true;                                            // the echoes are in its rings
	}
	if (AGloamSetBell* Old = Bell.Get())
	{
		Old->Leave();
	}
	const FVector Here = Feet();
	const FVector Aim = Hero()->GetAim();
	const FVector At = GloamKitLib::Flat(GloamKitLib::Footing(Caster, Here, Here + Aim * 140.f));
	const float Radius = Way::Radius * Area();
	const FGloamHit Hit = Blow(Way::Set, 300.f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 40.0), Radius * 0.5f, Hit.Element, 1.2f);
		Fx->Ring(At, Radius, 0.2f, Hit.Element);
		Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 26, 400.f, 1.f, 1.9f);
	}
	GloamKitLib::Say(Caster, EGloamCue::BellSlam, At, 1.05f);
	Feel(Aim, 0.05f, 0.6f, 0.45f, 0.75f);
	GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
	if (!IsOpen() || !Hero()->IsUp())
	{
		return true;
	}
	if (AGloamSetBell* Fresh = GloamKitLib::Spawn<AGloamSetBell>(Hero()->GetWorld(), At))
	{
		Fresh->Set(Caster, Radius, Way::Seconds * Long(), Learned(), Rank >= 10, Caster->LensOn(Row.Spell).EchoChance);
		Caster->Remember(Fresh);
		Bell = Fresh;
	}
	Kit()->TollAfterSlam();
	return true;
}

void UGloamStandingBell::Drop()
{
	if (AGloamSetBell* Old = Bell.Get())
	{
		Old->Destroy();
	}
	Bell.Reset();
}

// ---------------------------------------------------------------- Long Haul

void UGloamLongHaul::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.10f;
	OutWhole = 0.20f;
	Pose(EGloamAct::Dash, OutLead, 0.62f);
}

float UGloamLongHaul::HoldCost(float DeltaTime)
{
	return FMath::Max(NumbersNow().Mana, 0.f) * DeltaTime;
}

bool UGloamLongHaul::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Haul = GloamWardenWays::LongHaul;
	AGloamWizard* Me = Hero();
	Way = Me->GetAim();
	if (!Me->Rush(Way, Haul::Speed * 0.1f, 0.1f, true))
	{
		return false;
	}
	bRunning = true;
	bOver = false;
	bWall = false;
	RunFor = 0.f;
	NextAct = 0.5f;
	Width = Numbers.Radius > 0.f ? Numbers.Radius : 90.f;
	Spot = Feet();
	Touched.Reset();
	Load.Reset();
	GloamKitLib::Say(Caster, EGloamCue::ChargeRush, Spot, FMath::FRandRange(0.88f, 0.96f));
	Feel(Way, 0.f, 0.f, 0.15f, 0.45f);
	return true;
}

void UGloamLongHaul::Hold(float DeltaTime)
{
	namespace Haul = GloamWardenWays::LongHaul;
	if (!bRunning)
	{
		bOver = true;
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	AGloamWizard* Me = Hero();
	const FVector Now = Feet();
	const FVector Before = Spot;
	const float Moved = static_cast<float>(FVector::Dist2D(Now, Before));
	Spot = Now;

	// Each frame asks for a short run again, so it can bend. When the last one ended too soon there is a wall.
	bWall = RunFor > 0.04f && DeltaTime < 0.09f && !Me->IsRushing() && !Me->IsRootedNow();
	RunFor += DeltaTime;
	if (bWall || RunFor >= Haul::Seconds * Long())
	{
		bOver = true;
		return;                                                 // PayHold ends it in the next frame
	}
	const float Turn = Haul::Turns * DeltaTime;
	const float Yaw = static_cast<float>(Way.Rotation().Yaw);
	const float Goal = static_cast<float>(Me->GetAim().Rotation().Yaw);
	Way = FRotator(0.f, Yaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw, Goal), -Turn, Turn), 0.f).Vector();
	Me->Rush(Way, Haul::Speed * 0.1f, 0.1f, true);
	Me->FaceFor(Way, 0.15f);
	NextAct -= DeltaTime;
	if (NextAct <= 0.f)
	{
		NextAct = 0.55f;
		Me->Perform(EGloamAct::Dash, 0.62f, 0.16f);
		GloamKitLib::Say(Caster, EGloamCue::ChargeRush, Now, 1.1f);
	}

	// The ones already on the shoulder go first, so there is room for the next.
	const FVector Side(-Way.Y, Way.X, 0.0);
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Load)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		const float Off = static_cast<float>((GloamKitLib::FeetOf(Each) - Now) | Side);
		const FVector Place = Now + Way * (62.f + GloamKitLib::RadiusOf(Each)) + Side * FMath::Clamp(Off, -90.f, 90.f);
		GloamKitLib::Carry(Each, (Place - GloamKitLib::FeetOf(Each)).GetClampedToMaxSize(Moved + 45.f));
	}
	GloamKitLib::SmashAlong(Caster, Before, Now + Way * 70.f, Width);
	TArray<TWeakObjectPtr<AGloamCreature>> Those;
	for (AGloamCreature* Each : GloamKitLib::FoesOnLine(Caster, Before, Now + Way * 60.f, Width))
	{
		Those.Add(Each);
	}
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp() || Touched.Contains(Entry))
		{
			continue;
		}
		Touched.Add(Entry);
		const bool bTaken = GloamKitLib::CanBeMoved(Each) && Load.Num() < Haul::Carries;
		if (bTaken)
		{
			Load.Add(Entry);
		}
		FGloamHit Hit = Blow(Haul::Touch, bTaken ? 0.f : 380.f, bTaken);
		Hit.Origin = Now;
		if (Fx)
		{
			Fx->Motes(EGloamMote::Spark, Each->GetActorLocation(), Way, 10, 600.f, 0.5f);
		}
		GloamKitLib::Say(Caster, EGloamCue::MaulHit, Each->GetActorLocation(), 1.1f);
		Feel(Way, 0.f, 0.2f, 0.2f, 0.5f);
		Caster->Strike(Each, Hit);
		if (!bRunning)
		{
			return;
		}
	}
	if (Fx)
	{
		Fx->Motes(EGloamMote::Dust, Now, -Way, 3, 220.f, 0.6f, 1.6f);
	}
}

void UGloamLongHaul::Released()
{
	namespace Haul = GloamWardenWays::LongHaul;
	if (!bRunning)
	{
		return;
	}
	bRunning = false;
	if (!bOver && Caster->IsHeldDown(Row.Spell) && Hero()->GetMana() > 1.5f)
	{
		Load.Reset();                                           // a dodge or another skill: they are dropped, and nothing bursts
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FVector Here = Feet();
	const FVector At = Here + Way * 70.f;
	const bool bCrash = bWall;
	if (Kit()->SpendSpareCharge(NumbersNow().Cooldown * GloamKitLib::SheetOf(Caster).CooldownScale))
	{
		Caster->ClearCooldown(Row.Spell);                      // Rolling Thunder: the first of two
	}
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	if (Fx)
	{
		Fx->Arc(At + FVector(0.0, 0.0, 70.0), Way, 180.f, 150.f, 0.18f, Element);
		Fx->Motes(EGloamMote::Dust, At, bCrash ? -Way : Way, 22, 460.f, 0.8f, 1.7f);
	}
	const TArray<TWeakObjectPtr<AGloamCreature>> Those = Load;
	Load.Reset();
	const FGloamHit Crash = Blow(Haul::Wall.At(Beyond()), 0.f, true);
	bool bFelled = false;
	int32 Victims = 0;
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		++Victims;
		if (bCrash)
		{
			FGloamHit Hit = Crash;
			Hit.Origin = Here;
			if (Fx)
			{
				Fx->Burst(UGloamSpellCaster::Raised(Each->GetActorLocation()), 90.f, Hit.Element, 0.8f);
			}
			Caster->Strike(Each, Hit);
			bFelled |= GloamPathsWardenLocal::IsGone(Entry);
		}
		else
		{
			FGloamHit Reel;                                     // no harm, only the stagger and a last shove
			Reel.bStagger = true;
			Reel.PushSpeed = 380.f;
			Reel.Origin = Here;
			Each->TakeHit(Reel, Hero());
		}
	}
	if (!Hero()->IsUp() || !IsOpen())
	{
		return;
	}
	if (RankNow() >= 10)
	{
		const float Radius = Haul::BurstRadius * Area();
		if (Fx)
		{
			Fx->Burst(At + FVector(0.0, 0.0, 40.0), Radius, Element, 1.3f);
			Fx->Ring(At, Radius, 0.18f, Element);
			Fx->Scar(At, Radius * 0.6f, Element);
		}
		GloamKitLib::Say(Caster, EGloamCue::BellSlam, At, 1.3f);
		for (const TWeakObjectPtr<AGloamCreature>& Entry : StrikeAll(At, Radius, Blow(Haul::Burst, 300.f), false))
		{
			bFelled |= bCrash && GloamPathsWardenLocal::IsGone(Entry);
		}
	}
	if (bCrash)
	{
		GloamKitLib::Say(Caster, EGloamCue::MaulHit, At, 0.7f);
	}
	Feel(Way, Victims > 0 ? 0.06f : 0.f, bCrash ? 0.9f : 0.45f, bCrash ? 0.55f : 0.3f, 0.8f);
	if (bFelled)
	{
		Caster->ClearCooldown(Row.Spell);
	}
}

void UGloamLongHaul::Drop()
{
	bRunning = false;
	Load.Reset();
	Touched.Reset();
}

// ---------------------------------------------------------------- Three Short Steps

void UGloamShortSteps::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.08f;
	OutWhole = 0.18f;
	Pose(EGloamAct::Dash, OutLead, 0.42f);
}

bool UGloamShortSteps::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Short = GloamWardenWays::ShortSteps;
	if (Caster->IsEcho())
	{
		++Steps;                                                // one free step
		Window = FMath::Max(Window, 1.5f);
		return true;
	}
	if (IsBusy())
	{
		bWanted = true;
		return true;
	}
	Steps = Short::Steps;
	Gifts = 0;
	Window = Short::Window;
	bWanted = false;
	if (!Go())
	{
		Steps = 0;
		return false;
	}
	if (Kit()->SpendSpareCharge(Numbers.Cooldown * GloamKitLib::SheetOf(Caster).CooldownScale))
	{
		Caster->ClearCooldown(Row.Spell);                      // Rolling Thunder: the first of two
	}
	return true;
}

bool UGloamShortSteps::Press()
{
	if (!IsBusy())
	{
		return false;
	}
	// A second finger-slip right after the first one is not a wish.
	bWanted = bWanted || Since > 0.12f;
	return true;
}

bool UGloamShortSteps::Go()
{
	namespace Short = GloamWardenWays::ShortSteps;
	AGloamWizard* Me = Hero();
	Way = Me->GetAim();
	if (!Me->Rush(Way, Short::Length * Long(), Short::Seconds, true))
	{
		return false;
	}
	--Steps;
	bStepping = true;
	bWanted = false;
	Since = 0.f;
	Spot = Feet();
	Struck.Reset();
	Me->Perform(EGloamAct::Dash, 0.32f, 0.2f);
	GloamKitLib::Say(Caster, EGloamCue::ChargeRush, Spot, 1.35f - 0.1f * Steps);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Dust, Spot, -Way, 10, 300.f, 0.6f, 1.5f);
	}
	GloamKitLib::Buzz(Caster, 0.35f, 0.1f);
	return true;
}

void UGloamShortSteps::Run(float DeltaTime)
{
	namespace Short = GloamWardenWays::ShortSteps;
	Since += DeltaTime;
	Window -= DeltaTime;
	AGloamWizard* Me = Hero();
	if (!Me->IsUp())
	{
		Drop();
		return;
	}
	if (bStepping)
	{
		const FVector Now = Feet();
		const FVector Before = Spot;
		Spot = Now;
		const FGloamSpellNumbers Mine = NumbersNow();
		const float Half = Mine.Radius > 0.f ? Mine.Radius : 90.f;
		GloamKitLib::SmashAlong(Caster, Before, Now + Way * 60.f, Half);
		TArray<TWeakObjectPtr<AGloamCreature>> Those;
		for (AGloamCreature* Each : GloamKitLib::FoesOnLine(Caster, Before, Now + Way * 60.f, Half))
		{
			Those.Add(Each);
		}
		for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
		{
			AGloamCreature* Each = Entry.Get();
			if (!Each || !Each->IsUp() || Struck.Contains(Entry))
			{
				continue;
			}
			Struck.Add(Entry);
			FGloamHit Hit = Blow(Short::Each.At(Beyond()), 160.f, IsSmall(Each));
			Hit.Origin = Now;
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Motes(EGloamMote::Spark, Each->GetActorLocation(), Way, 9, 560.f, 0.5f);
			}
			GloamKitLib::Say(Caster, EGloamCue::MaulHit, Each->GetActorLocation(), 1.2f);
			Feel(Way, 0.f, 0.15f, 0.18f, 0.45f);
			Caster->Strike(Each, Hit);
			if (!bStepping)
			{
				return;
			}
			if (GloamPathsWardenLocal::IsGone(Entry) && Gifts < Short::Gifts)
			{
				++Gifts;
				++Steps;
				Window = FMath::Max(Window, 1.5f);
			}
		}
		if (Since > 0.05f && !Me->IsRushing())
		{
			Arrive();
		}
		return;
	}
	if (Steps > 0 && Window > 0.f && !Caster->IsWindingUp() && Since >= 0.24f
		&& (bWanted || (Caster->IsHeldDown(Row.Spell) && Since >= 0.45f)))
	{
		Go();
	}
	if (Window <= 0.f)
	{
		Steps = 0;
		bWanted = false;
	}
}

void UGloamShortSteps::Arrive()
{
	namespace Short = GloamWardenWays::ShortSteps;
	bStepping = false;
	if (Steps > 0)
	{
		return;
	}
	Window = 0.f;
	if (RankNow() < 10)
	{
		return;
	}
	const FVector At = Feet() + Way * 60.f;
	const float Radius = Short::BurstRadius * Area();
	const FGloamHit Hit = Blow(Short::Burst, 300.f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 40.0), Radius, Hit.Element, 1.2f);
		Fx->Ring(At, Radius, 0.18f, Hit.Element);
		Fx->Scar(At, Radius * 0.6f, Hit.Element);
	}
	GloamKitLib::Say(Caster, EGloamCue::BellSlam, At, 1.35f);
	Feel(Way, 0.05f, 0.6f, 0.45f, 0.7f);
	StrikeAll(At, Radius, Hit, false);
}

void UGloamShortSteps::Drop()
{
	Steps = 0;
	Window = 0.f;
	bWanted = false;
	bStepping = false;
	Struck.Reset();
}

// ---------------------------------------------------------------- Ringing Answer

void UGloamRingingAnswer::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.02f;                                            // it is raised for one moment, so it has to be there at once
	OutWhole = 0.14f;
}

bool UGloamRingingAnswer::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::RingingAnswer;
	Lower();
	AGloamWizard* Me = Hero();
	const float More = Long() > 1.f ? FMath::Min(0.05f + (Long() - 1.2f) * 0.2f, 0.09f) : 0.f;     // Long: 0.05 at quality one, 0.09 at five
	Window = Way::Window + FMath::Max(More, 0.f);
	Stopped = 0.f;
	bAnswered = false;
	bMet = false;
	Striker.Reset();
	Me->Perform(EGloamAct::Guard, Window + 0.1f, 0.05f);
	const FVector Here = Feet();
	if (AGloamGuardPlates* Shown = GloamKitLib::Spawn<AGloamGuardPlates>(Me->GetWorld(), Here))
	{
		Shown->Raise(Caster);
		Caster->Remember(Shown);
		Plates = Shown;
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Here, 120.f, 0.14f, EGloamElement::Force);
	}
	GloamKitLib::Say(Caster, EGloamCue::GuardUp, Here, 1.3f);
	return true;
}

bool UGloamRingingAnswer::TurnsShots() const
{
	if (Window <= 0.f)
	{
		return false;
	}
	bMet = true;                                                // the shot goes back, and the answer rings as for a blow
	return true;
}

float UGloamRingingAnswer::Filter(FGloamHit& Hit, AActor* Causer, float Amount)
{
	if (Window <= 0.f)
	{
		return Amount;
	}
	if (Hit.bStatus)
	{
		bMet = true;
		if (AGloamCreature* Foe = ::Cast<AGloamCreature>(Causer))
		{
			Striker = Foe;
		}
	}
	Stopped += Amount;
	Hit.bStatus = false;
	Hit.bStagger = false;
	Hit.PushSpeed = 0.f;
	return 0.f;
}

void UGloamRingingAnswer::Run(float DeltaTime)
{
	if (bMet)
	{
		bMet = false;
		if (!bAnswered)
		{
			bAnswered = true;
			Window = FMath::Max(Window, 0.2f);                  // blows of the same moment are stopped as well
			Answer();
			return;
		}
	}
	if (Window > 0.f)
	{
		Window -= DeltaTime;
		if (Window <= 0.f)
		{
			Lower();
		}
	}
}

void UGloamRingingAnswer::Answer()
{
	namespace Way = GloamWardenWays::RingingAnswer;
	AGloamWizard* Me = Hero();
	const FVector Here = Feet();
	CooldownTo(Way::Hit / Way::Miss);
	if (Caster->HasPower(EGloamPower::LivingBrass) && Stopped > 0.f)
	{
		Me->Heal(Stopped * 0.25f * Caster->PowerShare(EGloamPower::LivingBrass));
	}
	if (RankNow() >= 10)
	{
		Caster->ClearCooldown(EGloamSpell::BellSlam);
	}
	const FGloamHit Hit = Blow(Way::Answer.At(Beyond()), 560.f, true);
	Me->Perform(EGloamAct::ShieldBash, 0.42f, 0.2f);
	if (AGloamGuardPlates* Shown = Plates.Get())
	{
		Shown->Rattle();
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Here), Way::Radius, Hit.Element, 1.6f);
		Fx->Ring(Here, Way::Radius, 0.15f, Hit.Element);
		Fx->Ring(Here, Way::Radius * 0.7f, 0.32f, GloamPathsWardenLocal::Glint(Hit.Element));
		Fx->Motes(EGloamMote::Spark, UGloamSpellCaster::Raised(Here), FVector::UpVector, 36, 700.f, 1.f, 1.f, GloamPathsWardenLocal::PaleBrass);
	}
	GloamKitLib::Say(Caster, EGloamCue::GuardHit, Here, 0.7f);
	GloamKitLib::Say(Caster, EGloamCue::Bell, Here, 1.2f);

	// The one who struck takes the whole answer, the others are thrown back by what is left of it.
	AGloamCreature* First = Striker.Get();
	FVector Aim = Me->GetAim();
	bool bWhole = false;
	if (First && First->IsUp() && GloamSides::IsFoe(First)
		&& FVector::Dist2D(First->GetActorLocation(), Here) <= Way::Radius + GloamKitLib::RadiusOf(First) + 60.f)
	{
		bWhole = true;
		Aim = (GloamKitLib::FeetOf(First) - Here).GetSafeNormal2D(1.0, Aim);
		FGloamHit Back = Hit;
		Back.Origin = Here;
		Caster->Strike(First, Back);
	}
	Feel(Aim, 0.09f, 0.7f, 0.5f, 0.9f);
	if (!IsOpen() || !Me->IsUp())
	{
		return;
	}
	if (bWhole)
	{
		FGloamHit Others = Hit;
		Others.Amount *= Way::Rim;
		Caster->StrikeCircle(Here, Way::Radius, Others, First);
	}
	else
	{
		StrikeAll(Here, Way::Radius, Hit, false, Way::Rim);
	}
}

void UGloamRingingAnswer::Lower()
{
	Window = 0.f;
	if (AGloamGuardPlates* Shown = Plates.Get())
	{
		Shown->Drop();
	}
	Plates.Reset();
}

void UGloamRingingAnswer::Drop()
{
	Lower();
	bMet = false;
}

// ---------------------------------------------------------------- Call to Arms

void UGloamCallToArms::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.08f;
	OutWhole = 0.22f;
	Pose(EGloamAct::Shout, OutLead, 0.5f);
}

bool UGloamCallToArms::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::CallToArms;
	Drop();
	AGloamWizard* Me = Hero();
	Left = Way::Seconds.At(Beyond()) * Long();
	NextCall = 0.f;
	Stopped = 0.f;
	PressureRest = 0.f;
	BackRest = 0.f;
	const FVector Here = Feet();
	if (AGloamGuardPlates* Shown = GloamKitLib::Spawn<AGloamGuardPlates>(Me->GetWorld(), Here))
	{
		Shown->Raise(Caster);
		Caster->Remember(Shown);
		Plates = Shown;
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Here, Way::Radius, 0.45f, EGloamElement::Force);
		Fx->Ring(Here, 240.f, 0.2f, Caster->ElementOf(Row.Spell));
		Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Here), FVector::UpVector, 26, 280.f, 1.f, 1.1f, GloamPathsWardenLocal::PaleBrass);
	}
	GloamKitLib::Say(Caster, EGloamCue::GuardUp, Here, 0.8f);
	GloamKitLib::Say(Caster, EGloamCue::Bell, Here, 0.9f);
	Feel(Me->GetAim(), 0.f, 0.f, 0.2f, 0.5f);
	return true;
}

void UGloamCallToArms::Call()
{
	// Everyone near looks this way: at the hero, not at the hound or an engine.
	TArray<AGloamCreature*> Found;
	Caster->Gather(Feet(), GloamWardenWays::CallToArms::Radius, Found);
	for (AGloamCreature* Each : Found)
	{
		if (AGloamFoe* Foe = ::Cast<AGloamFoe>(Each))
		{
			Foe->DrawTo(Hero(), 1.2f);
		}
	}
}

float UGloamCallToArms::Filter(FGloamHit& Hit, AActor* Causer, float Amount)
{
	namespace Way = GloamWardenWays::CallToArms;
	if (Left <= 0.f)
	{
		return Amount;
	}
	const float Saved = Amount * Way::Cut;
	Stopped += Saved;
	Hit.bStagger = false;
	Hit.PushSpeed = 0.f;
	if (Caster->HasPower(EGloamPower::LivingBrass))
	{
		Soon(0.f, [this, Saved]() { Hero()->Heal(Saved * 0.25f * Caster->PowerShare(EGloamPower::LivingBrass)); });
	}
	if (Hit.bStatus)
	{
		if (AGloamGuardPlates* Shown = Plates.Get())
		{
			Shown->Rattle();
		}
		GloamKitLib::Say(Caster, EGloamCue::GuardHit, Feet(), FMath::FRandRange(0.9f, 1.05f));
		if (PressureRest <= 0.f)
		{
			PressureRest = Way::PressureEvery;
			Caster->GainMana(Way::Pressure * Caster->GiftScale(Row.Spell));
		}
		AGloamCreature* Foe = ::Cast<AGloamCreature>(Causer);
		if (Foe && Foe->IsUp() && GloamSides::IsFoe(Foe) && BackRest <= 0.f
			&& FVector::Dist2D(Foe->GetActorLocation(), Feet()) < 260.f + GloamKitLib::RadiusOf(Foe))
		{
			BackRest = 0.1f;
			TWeakObjectPtr<AGloamCreature> Weak(Foe);
			Soon(0.f, [this, Weak]()
			{
				AGloamCreature* Each = Weak.Get();
				if (Each && Each->IsUp())
				{
					const FGloamCredit Credit(Caster, Row.Spell);
					FGloamHit Back = Blow(GloamWardenWays::CallToArms::Back, 0.f);
					Back.Origin = Feet();
					if (UGloamFx* Fx = UGloamFx::Get(Caster))
					{
						Fx->Motes(EGloamMote::Spark, Each->GetActorLocation(), FVector::UpVector, 10, 480.f, 0.8f);
					}
					Caster->Strike(Each, Back);
				}
			});
		}
	}
	return Amount - Saved;
}

void UGloamCallToArms::Run(float DeltaTime)
{
	PressureRest -= DeltaTime;
	BackRest -= DeltaTime;
	if (Left <= 0.f)
	{
		return;
	}
	NextCall -= DeltaTime;
	if (NextCall <= 0.f)
	{
		NextCall = 0.5f;
		Call();
	}
	Left -= DeltaTime;
	if (Left <= 0.f)
	{
		Finish();
	}
}

void UGloamCallToArms::Finish()
{
	namespace Way = GloamWardenWays::CallToArms;
	const float Held = Stopped;
	Drop();
	if (RankNow() < 10 || Held <= 0.f)
	{
		return;
	}
	const FVector Here = Feet();
	const float Radius = Way::BurstRadius * Area();
	FGloamHit Hit;
	Hit.Element = Caster->ElementOf(Row.Spell);
	Hit.Amount = FMath::Min(Held, Caster->PowerDamage(Way::Most, Hit.Element)) * Caster->LensOn(Row.Spell).DamageScale;
	Hit.PushSpeed = 420.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(UGloamSpellCaster::Raised(Here), Radius, Hit.Element, 1.4f);
		Fx->Ring(Here, Radius, 0.18f, Hit.Element);
		Fx->Motes(EGloamMote::Spark, UGloamSpellCaster::Raised(Here), FVector::UpVector, 40, 700.f, 1.f);
	}
	GloamKitLib::Say(Caster, EGloamCue::GuardHit, Here, 0.7f);
	Feel(Hero()->GetAim(), 0.04f, 0.4f, 0.45f, 0.8f);
	GloamKitLib::StrikeRound(Caster, Here, Radius, Hit);
}

void UGloamCallToArms::Drop()
{
	Left = 0.f;
	Stopped = 0.f;
	if (AGloamGuardPlates* Shown = Plates.Get())
	{
		Shown->Drop();
	}
	Plates.Reset();
}

// ---------------------------------------------------------------- Rising Water

void UGloamRisingWater::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.10f;
	OutWhole = 0.22f;
	Pose(EGloamAct::Spin, OutLead, 0.60f);
}

bool UGloamRisingWater::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	TurnFor = 0.f;
	NextBeat = 0.f;
	NextAct = 0.f;
	Beats = 0;
	return true;
}

float UGloamRisingWater::HoldCost(float DeltaTime)
{
	return FMath::Max(NumbersNow().Mana, 0.f) * DeltaTime;
}

void UGloamRisingWater::Hold(float DeltaTime)
{
	namespace Way = GloamWardenWays::RisingWater;
	const FGloamCredit Credit(Caster, Row.Spell);
	AGloamWizard* Me = Hero();
	TurnFor += DeltaTime;
	NextAct -= DeltaTime;
	NextBeat -= DeltaTime;
	if (NextAct <= 0.f)
	{
		NextAct = 0.6f;
		Me->Perform(EGloamAct::Spin, 0.62f, 0.16f);
	}
	if (NextBeat > 0.f)
	{
		return;
	}
	const FGloamSpellNumbers Mine = NumbersNow();
	const float Every = (Mine.Seconds > 0.02f ? Mine.Seconds : 0.25f) * (0.5f + 0.5f * Swiftness());
	NextBeat += Every;
	++Beats;
	const float Risen = FMath::Clamp(TurnFor / Way::Rises, 0.f, 1.f);
	const float Radius = FMath::Lerp(Way::Inner, Way::Outer, Risen) * Area();
	const FVector Here = Feet();
	const FGloamHit Hit = Blow(Way::Beat.At(Beyond()), -Way::Pull);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		const FVector Side = FRotator(0.f, Beats * 137.f, 0.f).Vector();
		Fx->Arc(Here + FVector(0.0, 0.0, 55.0 + 40.0 * Risen), Side, Radius, 300.f, Every + 0.08f, Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), Here + Side * Radius * 0.85f + FVector(0.0, 0.0, 25.0), FVector(-Side.Y, Side.X, 0.5), 9 + FMath::RoundToInt32(9.f * Risen), 520.f, 0.5f);
		if (Beats % 2 == 0)
		{
			Fx->Ring(Here, Radius, 0.3f, Hit.Element);
		}
	}
	if (Beats % 2 == 1)
	{
		GloamKitLib::Say(Caster, EGloamCue::RiptideSpin, Here, FMath::Lerp(1.05f, 0.75f, Risen));
	}
	const bool bWave = Risen >= 1.f && Beats % 4 == 0 && RankNow() >= 10;
	if (StrikeAll(Here, Radius, Hit, bWave).Num() > 0)
	{
		Feel(FVector::ZeroVector, 0.f, 0.f, bWave ? 0.22f : 0.08f, bWave ? 0.5f : 0.25f);
	}
}

void UGloamRisingWater::Released()
{
	EndPose(EGloamAct::Spin);
}

// ---------------------------------------------------------------- Skimming

void UGloamSkimming::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.08f;
	OutWhole = 0.20f;
	Pose(EGloamAct::Dash, OutLead, 0.60f);
}

float UGloamSkimming::Haste() const
{
	return bOn ? GloamWardenWays::Skimming::Walk : 1.f;
}

bool UGloamSkimming::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	bOn = true;
	NextBeat = 0.f;
	NextAct = 0.f;
	Beats = 0;
	LastWet = Feet() - Hero()->GetAim() * 1000.f;
	return true;
}

float UGloamSkimming::HoldCost(float DeltaTime)
{
	return FMath::Max(NumbersNow().Mana, 0.f) * DeltaTime;
}

void UGloamSkimming::Hold(float DeltaTime)
{
	namespace Way = GloamWardenWays::Skimming;
	const FGloamCredit Credit(Caster, Row.Spell);
	AGloamWizard* Me = Hero();
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const FVector Here = Feet();
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	NextAct -= DeltaTime;
	if (NextAct <= 0.f)
	{
		NextAct = 0.6f;
		Me->Perform(EGloamAct::Dash, 0.64f, 0.12f);
	}
	const float Track = Way::Track * Area();
	if (FVector::Dist2D(Here, LastWet) > Track * 1.6f)
	{
		LastWet = Here;
		const float Stays = Way::TrackSeconds * Long();
		UGloamWetGround::PuddleLaidAt(Me, Here, Track, Stays, Element, true);
		if (Fx)
		{
			Fx->Pool(Here, Track, Stays, Element);
			Fx->Motes(UGloamSpellCaster::MoteOf(Element), Here, -Me->GetVelocity().GetSafeNormal2D(), 8, 300.f, 0.6f);
		}
	}
	NextBeat -= DeltaTime;
	if (NextBeat > 0.f)
	{
		return;
	}
	const FGloamSpellNumbers Mine = NumbersNow();
	const float Every = (Mine.Seconds > 0.02f ? Mine.Seconds : 0.25f) * (0.5f + 0.5f * Swiftness());
	NextBeat += Every;
	++Beats;
	const float Radius = Way::Radius * Area();
	const FGloamHit Hit = Blow(Way::Beat.At(Beyond()));
	if (Fx)
	{
		Fx->Arc(Here + FVector(0.0, 0.0, 60.0), FRotator(0.f, Beats * 137.f, 0.f).Vector(), Radius, 260.f, Every + 0.06f, Hit.Element);
	}
	if (Beats % 2 == 1)
	{
		GloamKitLib::Say(Caster, EGloamCue::RiptideSpin, Here, 1.25f);
	}
	if (GloamKitLib::StrikeRound(Caster, Here, Radius, Hit).Num() > 0)
	{
		Feel(FVector::ZeroVector, 0.f, 0.f, 0.08f, 0.25f);
	}
}

void UGloamSkimming::Released()
{
	namespace Way = GloamWardenWays::Skimming;
	if (!bOn)
	{
		return;
	}
	bOn = false;
	EndPose(EGloamAct::Dash);
	AGloamWizard* Me = Hero();
	if (RankNow() < 10 || !Me->IsUp())
	{
		return;
	}
	// The water runs on without the hero.
	const FGloamCredit Credit(Caster, Row.Spell);
	const FVector Here = Feet();
	const FVector Aim = Me->GetVelocity().Size2D() > 120.0 ? Me->GetVelocity().GetSafeNormal2D() : Me->GetAim();
	const float Half = Way::Track * Area();
	bool bStopped = false;
	const FVector End = StopAt(Here, Here + Aim * Way::ThrowLength, bStopped);
	FGloamHit Hit = Blow(Way::Throw, 320.f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		for (int32 Index = 1; Index <= 4; ++Index)
		{
			const FVector At = FMath::Lerp(Here, End, Index * 0.25);
			Fx->Burst(At + FVector(0.0, 0.0, 20.0), Half, Hit.Element, 0.7f);
			Fx->Motes(EGloamMote::Splash, At, Aim, 9, 520.f, 0.5f, 1.2f);
		}
	}
	UGloamWetGround::PuddleLaidAt(Me, End, Half, Way::TrackSeconds * Long(), Hit.Element, true);
	GloamKitLib::Say(Caster, EGloamCue::RiptideSpin, Here, 0.7f);
	Smash(Here, End, Half);
	TArray<FVector> Line2;
	Line2.Add(Here);
	Line2.Add(End);
	StrikeAlong(Line2, Half, Hit, false);
}

// ---------------------------------------------------------------- For the Living

void AGloamLivingBell::Hang(UGloamSpellCaster* InCaster, float InRadius, float InSeconds, int32 InLearned)
{
	SourceCaster = InCaster;
	Radius = InRadius;
	Life = InSeconds;
	LearnedRank = InLearned;
	AddBody(GloamKitLib::MeshOr(InCaster, TEXT("SM_ChoirBell"), TEXT("SM_ChimeBell")), GloamPathsWardenLocal::PaleBrass, -1.f, FVector(0.6));
	BodyJoints[0]->SetRelativeLocation(FVector(0.0, 0.0, 330.0));
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Mark = Fx->Pool(GetActorLocation(), Radius, InSeconds, InCaster->ElementOf(EGloamSpell::DeepToll));
	}
}

void AGloamLivingBell::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Mark != 0 ? UGloamFx::Get(this) : nullptr)
	{
		Fx->EndPool(Mark);
	}
	Super::EndPlay(Reason);
}

void AGloamLivingBell::Mend(float Percent)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	for (const TWeakObjectPtr<AGloamCreature>& Entry : AGloamCreature::HeroSide(GetWorld()))
	{
		AGloamCreature* Each = Entry.Get();
		if (Each && Each->IsUp() && Covers(Each->GetActorLocation()))
		{
			const bool bHurt = Each->GetHealth() < Each->GetMaxHealth();
			Each->Heal(Each->GetMaxHealth() * Percent * 0.01f);
			if (Fx && bHurt)
			{
				Fx->Motes(EGloamMote::Glint, Each->GetActorLocation(), FVector::UpVector, 5, 150.f, 0.7f, 1.f, FLinearColor(0.55f, 1.f, 0.7f));
			}
		}
	}
}

void AGloamLivingBell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	namespace Way = GloamWardenWays::ForTheLiving;
	UGloamSpellCaster* From = Source();
	Age += DeltaTime;
	Life -= DeltaTime;
	if (!From || Life <= 0.f || !BodyJoints.IsValidIndex(0) || !BodyJoints[0])
	{
		Destroy();
		return;
	}
	const float In = FMath::Clamp(FMath::Min(Age, Life) / 0.3f, 0.05f, 1.f);
	BodyJoints[0]->SetRelativeScale3D(FVector(0.6 * In));
	BodyJoints[0]->SetRelativeRotation(FRotator(FMath::Sin(Age * 2.6f) * 11.f, 0.f, 0.f));
	NextMend -= DeltaTime;
	if (NextMend > 0.f)
	{
		return;
	}
	NextMend += 0.5f;
	TArray<AGloamCreature*> Near;
	From->Gather(GetActorLocation(), Radius, Near);
	Mend(0.5f * (Way::Mends.At(GloamWardenWays::Beyond(LearnedRank)) + Way::EachFoe * FMath::Min(Near.Num(), Way::FoesMost)));
	if (++Beats % 2 == 1)
	{
		GloamKitLib::Say(this, EGloamCue::Bell, GetActorLocation(), 0.62f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(GetActorLocation(), Radius, 0.7f, From->ElementOf(EGloamSpell::DeepToll));
		}
	}
}

void UGloamForTheLiving::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.24f;
	OutWhole = 0.46f;
	Pose(EGloamAct::Shout, OutLead, 0.66f);
}

bool UGloamForTheLiving::IsInside() const
{
	const AGloamLivingBell* Hung = Bell.Get();
	return Hung && Hung->Covers(Feet());
}

float UGloamForTheLiving::Haste() const
{
	return IsInside() ? GloamWardenWays::ForTheLiving::Haste : 1.f;
}

bool UGloamForTheLiving::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::ForTheLiving;
	if (Caster->IsEcho())
	{
		if (AGloamLivingBell* Hung = Bell.Get())
		{
			Hung->Mend(Way::Echo);
		}
		return true;
	}
	Drop();
	const FVector Here = Feet();
	if (AGloamLivingBell* Fresh = GloamKitLib::Spawn<AGloamLivingBell>(Hero()->GetWorld(), Here))
	{
		Fresh->Hang(Caster, Numbers.Radius > 0.f ? Numbers.Radius : Way::Radius, Way::Seconds * Long(), Learned());
		Caster->Remember(Fresh);
		Bell = Fresh;
	}
	Caster->GainMana(Way::Pressure * (Numbers.Mana < 0.f ? -Numbers.Mana / 30.f : 1.f));
	GloamKitLib::Say(Caster, EGloamCue::DeepToll, Here, 1.15f);
	Feel(Hero()->GetAim(), 0.f, 0.2f, 0.25f, 0.5f);
	return true;
}

float UGloamForTheLiving::Filter(FGloamHit& Hit, AActor* Causer, float Amount)
{
	namespace Way = GloamWardenWays::ForTheLiving;
	if (!IsInside())
	{
		return Amount;
	}
	AGloamWizard* Me = Hero();
	Amount *= 1.f - Way::Cut;
	// Armour and ward come after this, so it may stop a blow that they would have stopped. Then it was close enough.
	if (RankNow() >= 10 && SaveRest <= 0.f && Me->GetHealth() > 1.f)
	{
		const FGloamSheet& Sheet = GloamKitLib::SheetOf(Caster);
		const AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
		const int32 Floor = Mode ? FMath::Max(Mode->GetFloorInfo().Floor, 1) : 1;
		const float Through = (1.f - FMath::Clamp(Sheet.DamageCut, 0.f, 0.5f)) * (1.f - GloamRules::ArmourCut(Sheet.Armour, Floor));
		if (Amount * Through >= Me->GetHealth() + Me->GetWard())
		{
			SaveRest = Way::SavesEvery;
			Amount = (Me->GetHealth() + Me->GetWard() - 1.f) / FMath::Max(Through, 0.05f);
			Hit.bStatus = false;                                // nor may it burn on
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Burst(UGloamSpellCaster::Raised(Feet()), 260.f, EGloamElement::Force, 1.6f);
				Fx->Beam(Feet() + FVector(0.0, 0.0, 420.0), Feet(), 60.f, 0.5f, EGloamElement::Force);
			}
			GloamKitLib::Say(Caster, EGloamCue::DeepToll, Feet(), 0.7f);
			GloamKitLib::Buzz(Caster, 1.f, 0.4f);
		}
	}
	return Amount;
}

void UGloamForTheLiving::Drop()
{
	if (AGloamLivingBell* Hung = Bell.Get())
	{
		Hung->Destroy();
	}
	Bell.Reset();
}

// ---------------------------------------------------------------- For the Dead

void UGloamForTheDead::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.24f;
	OutWhole = 0.46f;
	Pose(EGloamAct::Shout, OutLead, 0.66f);
}

float UGloamForTheDead::Haste() const
{
	return Left > 0.f ? GloamWardenWays::ForTheDead::Haste : 1.f;
}

bool UGloamForTheDead::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::ForTheDead;
	const bool bEcho = Caster->IsEcho();
	const FVector Here = Feet();
	const float Radius = Numbers.Radius > 0.f ? Numbers.Radius : 700.f;
	const FGloamHit Hit = Blow(Way::First);
	if (!bEcho)
	{
		Marked.Reset();
		Tolls = 0;
		Caster->GainMana(Numbers.Mana < 0.f ? -Numbers.Mana : 30.f);
	}
	Left = Way::Seconds * Long();
	NextLook = 0.f;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Here, Radius, 0.4f, Hit.Element);
		Fx->Ring(Here, Radius * 0.8f, 0.55f, GloamPathsWardenLocal::Glint(Hit.Element));
		Fx->Burst(UGloamSpellCaster::Raised(Here), 180.f, Hit.Element, 1.2f);
		Fx->Motes(EGloamMote::Ash, Here, FVector::UpVector, 26, 420.f, 1.f, 1.4f);
	}
	GloamKitLib::Say(Caster, EGloamCue::DeepToll, Here, bEcho ? 1.f : 0.82f);
	Feel(Hero()->GetAim(), 0.03f, 0.3f, 0.45f, 0.8f);

	// Marked first, so that whoever falls to the note itself tolls as well.
	TArray<AGloamCreature*> Found;
	Caster->Gather(Here, Radius, Found);
	for (AGloamCreature* Each : Found)
	{
		if (Caster->CanSee(Here, Each))
		{
			Mark(Each);
		}
	}
	GloamKitLib::StrikeRound(Caster, Here, Radius, Hit);
	return true;
}

void UGloamForTheDead::Mark(AGloamCreature* Who)
{
	if (!Who || !Who->IsUp())
	{
		return;
	}
	Who->Weaken(GloamWardenWays::ForTheDead::Weakens, Left);
	if (!Marked.Contains(Who))
	{
		Marked.Add(Who);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Motes(EGloamMote::Ash, Who->GetActorLocation() + FVector(0.0, 0.0, 90.0), FVector::UpVector, 6, 90.f, 0.7f, 1.2f);
		}
	}
}

void UGloamForTheDead::FoeFell(AGloamCreature* Who)
{
	namespace Way = GloamWardenWays::ForTheDead;
	if (Left <= 0.f || !Who || Marked.Remove(Who) == 0 || Tolls >= Way::Most)
	{
		return;
	}
	++Tolls;
	const FVector At = GloamKitLib::FeetOf(Who);
	Soon(0.16f, [this, At]() { Toll(At); });                    // one after the other, so that the run can be heard
}

void UGloamForTheDead::Toll(const FVector& At)
{
	namespace Way = GloamWardenWays::ForTheDead;
	const FGloamCredit Credit(Caster, Row.Spell);
	const float Radius = Way::Radius * Area();
	const FGloamHit Hit = Blow(Way::Toll.At(Beyond()));
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(At + FVector(0.0, 0.0, 50.0), Radius * 0.6f, Hit.Element, 0.9f);
		Fx->Ring(At, Radius, 0.22f, Hit.Element);
		Fx->Motes(EGloamMote::Ash, At, FVector::UpVector, 14, 320.f, 0.9f, 1.3f);
	}
	GloamKitLib::Say(Caster, EGloamCue::Bell, At, FMath::Min(0.7f + 0.06f * Tolls, 1.5f));
	Feel(FVector::ZeroVector, 0.f, 0.f, 0.15f, 0.35f);
	TArray<AGloamCreature*> Found;
	Caster->Gather(At, Radius, Found);
	for (AGloamCreature* Each : Found)
	{
		if (Left > 0.f && Caster->CanSee(At, Each))
		{
			Mark(Each);
		}
	}
	GloamKitLib::StrikeRound(Caster, At, Radius, Hit);
}

void UGloamForTheDead::Run(float DeltaTime)
{
	namespace Way = GloamWardenWays::ForTheDead;
	if (Left <= 0.f)
	{
		return;
	}
	Left -= DeltaTime;
	if (Left <= 0.f)
	{
		Marked.Reset();
		return;
	}
	NextLook -= DeltaTime;
	if (NextLook > 0.f)
	{
		return;
	}
	NextLook = 0.25f;
	Marked.RemoveAll([](const TWeakObjectPtr<AGloamCreature>& Entry) { return GloamPathsWardenLocal::IsGone(Entry); });
	const bool bFells = RankNow() >= 10;
	const TArray<TWeakObjectPtr<AGloamCreature>> Those = Marked;
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		if (Fx)
		{
			Fx->Motes(EGloamMote::Glint, Each->GetActorLocation() + FVector(0.0, 0.0, 95.0), FVector::UpVector, 1, 40.f, 0.5f, 1.3f, GloamPathsWardenLocal::PaleBrass);
		}
		if (bFells && Each->HealthFraction() < Way::Fells && GloamKitLib::IsCommon(Each))
		{
			FGloamHit Last;
			Last.Amount = Each->GetMaxHealth() * 20.f;          // enough through any plating
			Last.Element = Caster->ElementOf(Row.Spell);
			Last.bStatus = false;
			Last.Origin = Each->GetActorLocation();
			if (Fx)
			{
				Fx->Beam(Each->GetActorLocation() + FVector(0.0, 0.0, 420.0), Each->GetActorLocation(), 26.f, 0.25f, Last.Element);
			}
			Caster->Strike(Each, Last);
			if (Left <= 0.f)
			{
				return;
			}
		}
	}
}

void UGloamForTheDead::Drop()
{
	Left = 0.f;
	Marked.Reset();
	Tolls = 0;
}

// ---------------------------------------------------------------- Open Seam

void AGloamSeamRift::Open(UGloamSpellCaster* InCaster, const TArray<FVector>& Ends, float InHalfWidth, float InSeconds)
{
	SourceCaster = InCaster;
	Tips = Ends;
	HalfWidth = InHalfWidth;
	Life = InSeconds;
	const FVector Root = GloamKitLib::Flat(GetActorLocation());
	UGloamFx* Fx = UGloamFx::Get(this);
	const EGloamElement Element = InCaster->ElementOf(EGloamSpell::FaultLine);
	for (const FVector& Tip : Tips)
	{
		const FVector Along = (Tip - Root).GetSafeNormal2D(1.0, FVector::ForwardVector);
		const FVector Side(-Along.Y, Along.X, 0.0);
		const float Far = static_cast<float>(FVector::Dist2D(Root, Tip));
		int32 Piece = 0;
		for (float At = 90.f; At <= Far; At += 150.f, ++Piece)
		{
			const FVector Spot = Root + Along * At;
			for (int32 Index = -1; Index <= 1; Index += 2)
			{
				USceneComponent* Rock = AddBody(TEXT("SM_BitStone"), FLinearColor(0.13f, 0.14f, 0.16f), -1.f, FVector(FMath::FRandRange(1.8f, 3.f)));
				Rock->SetWorldLocationAndRotation(Spot + Side * (Index * HalfWidth * FMath::FRandRange(0.75f, 0.95f)) + FVector(0.0, 0.0, 12.0),
					FRotator(FMath::FRandRange(15.f, 45.f), Side.Rotation().Yaw + (Index > 0 ? 0.0 : 180.0) + FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-20.f, 20.f)));
			}
			if (Fx)
			{
				Fx->Burst(Spot + FVector(0.0, 0.0, 15.0), HalfWidth, Element, 0.6f);
				Fx->Motes(EGloamMote::Chip, Spot, FVector::UpVector, 7, 540.f, 0.5f, 1.3f);
				if (Piece % 2 == 0)
				{
					Marks.Add(Fx->Pool(Spot, HalfWidth, Life, Element));
				}
			}
		}
	}
	GloamKitLib::Say(this, EGloamCue::FaultLine, Root, 0.92f);
}

void AGloamSeamRift::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Marks.Num() > 0 ? UGloamFx::Get(this) : nullptr)
	{
		for (const int32 Each : Marks)
		{
			Fx->EndPool(Each);
		}
	}
	Super::EndPlay(Reason);
}

float AGloamSeamRift::Across(const AGloamCreature* Who, FVector& OutNear) const
{
	const FVector Root = GloamKitLib::Flat(GetActorLocation());
	const FVector At = GloamKitLib::FeetOf(Who);
	const float Body = GloamKitLib::RadiusOf(Who);
	float Best = 100.f;
	for (const FVector& Tip : Tips)
	{
		const FVector Near = FMath::ClosestPointOnSegment(At, Root, Tip);
		const float Gap = static_cast<float>(FVector::Dist2D(At, Near));
		const float Part = Gap <= HalfWidth ? Gap / HalfWidth : (Gap <= HalfWidth + Body ? 1.f : 100.f);
		if (Part < Best)
		{
			Best = Part;
			OutNear = Near;
		}
	}
	return Best;
}

void AGloamSeamRift::Cut()
{
	UGloamSpellCaster* From = Source();
	if (!From)
	{
		return;
	}
	const FGloamCredit Credit(From, EGloamSpell::FaultLine);
	const FVector Root = GloamKitLib::Flat(GetActorLocation());
	TArray<TWeakObjectPtr<AGloamCreature>> Those;
	for (const FVector& Tip : Tips)
	{
		GloamKitLib::SmashAlong(From, Root, Tip, HalfWidth);
		for (AGloamCreature* Each : GloamKitLib::FoesOnLine(From, Root, Tip, HalfWidth))
		{
			Those.AddUnique(Each);
		}
	}
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		FVector Near = Root;
		Across(Each, Near);
		FGloamHit Hit = From->HitOf(EGloamSpell::FaultLine, GloamWardenWays::OpenSeam::Cut);
		Hit.Origin = Near;
		From->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

void AGloamSeamRift::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	namespace Way = GloamWardenWays::OpenSeam;
	UGloamSpellCaster* From = Source();
	Life -= DeltaTime;
	if (!From || Life <= 0.f)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	if (Life < 0.5f)
	{
		for (USceneComponent* Rock : BodyJoints)
		{
			if (Rock)
			{
				Rock->AddWorldOffset(FVector(0.0, 0.0, -90.f * DeltaTime));
			}
		}
	}
	const FVector Root = GloamKitLib::Flat(GetActorLocation());
	Beat -= DeltaTime;
	const bool bBeat = Beat <= 0.f;
	if (bBeat)
	{
		Beat += 0.5f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (const FVector& Tip : Tips)
			{
				Fx->Motes(UGloamSpellCaster::MoteOf(From->ElementOf(EGloamSpell::FaultLine)), FMath::Lerp(Root, Tip, static_cast<double>(FMath::FRand())), FVector::UpVector, 7, 240.f, 0.5f);
			}
		}
	}
	double Far = 0.0;
	for (const FVector& Tip : Tips)
	{
		Far = FMath::Max(Far, FVector::Dist2D(Root, Tip));
	}
	TArray<AGloamCreature*> Found;
	From->Gather(Root, static_cast<float>(Far) + HalfWidth, Found);
	TArray<TWeakObjectPtr<AGloamCreature>> Those;
	for (AGloamCreature* Each : Found)
	{
		Those.Add(Each);
	}
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		FVector Near = Root;
		const float Part = Each && Each->IsUp() ? Across(Each, Near) : 100.f;
		if (Part > 1.f)
		{
			continue;
		}
		if (!Stumbled.Contains(Entry))
		{
			Stumbled.Add(Entry);
			if (!GloamKitLib::IsBoss(Each))
			{
				FGloamHit Trip;                                 // no harm, only the stumble
				Trip.bStagger = true;
				Trip.Origin = Near;
				Each->TakeHit(Trip, Wielder());
				GloamKitLib::Say(this, EGloamCue::MaulHit, Near, 1.4f);
			}
		}
		if (GloamKitLib::CanBeMoved(Each))
		{
			UGloamWardenPath::Slow(Each, Way::Slows, DeltaTime);
		}
		if (bBeat)
		{
			FGloamHit Burn = From->HitOf(EGloamSpell::FaultLine, Way::Tick * (Part >= Way::RimFrom ? 2.f : 1.f));
			Burn.Origin = Near;
			Burn.bStatus = false;
			From->Strike(Each, Burn);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}
}

void UGloamOpenSeam::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.40f;
	OutWhole = 0.70f;
	Pose(EGloamAct::Slam, OutLead, 0.92f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(UGloamSpellCaster::MoteOf(Caster->ElementOf(Row.Spell)), Feet() + FVector(0.0, 0.0, 20.0), FVector::UpVector, 18, 260.f, 0.8f);
	}
}

bool UGloamOpenSeam::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Way = GloamWardenWays::OpenSeam;
	if (Caster->IsEcho())
	{
		if (AGloamSeamRift* Old = Seam.Get())
		{
			Old->Cut();
		}
		return true;
	}
	const FVector Here = Feet();
	const FVector Aim = Hero()->GetAim();
	const float Far = Numbers.Range > 0.f ? Numbers.Range : 1200.f;
	const int32 Cracks = FMath::Clamp((Rank >= 10 ? 3 : 1) + Caster->LensOn(Row.Spell).Extra, 1, 6);
	TArray<FVector> Tips;
	for (int32 Index = 0; Index < Cracks; ++Index)
	{
		const FVector Ray = GloamPathsWardenLocal::Turned(Aim, (Index - 0.5f * (Cracks - 1)) * 27.f);
		Tips.Add(GloamKitLib::StopAtWall(Caster, Here, Here + Ray * Far));
	}
	if (AGloamSeamRift* Fresh = GloamKitLib::Spawn<AGloamSeamRift>(Hero()->GetWorld(), Here))
	{
		Fresh->Open(Caster, Tips, Numbers.Radius > 0.f ? Numbers.Radius : 110.f, Way::Seconds.At(Beyond()) * Long());
		Caster->Remember(Fresh);
		Seam = Fresh;
		Fresh->Cut();
	}
	Feel(Aim, 0.06f, 1.f, 0.7f, 1.f);
	return true;
}

// ---------------------------------------------------------------- Closing Walls

void AGloamWallPair::Rise(UGloamSpellCaster* InCaster, const FVector& InWay, float InLength, float InApart, float InThick, float InPart, int32 InLearned, float InBurn)
{
	SourceCaster = InCaster;
	Way = InWay;
	Length = InLength;
	Apart = InApart;
	Thick = InThick;
	Part = InPart;
	LearnedRank = InLearned;
	Burn = InBurn;
	const FVector Side(-Way.Y, Way.X, 0.0);
	for (int32 Index = -1; Index <= 1; Index += 2)
	{
		// The mesh is 40 wide, 400 long and 320 high.
		USceneComponent* Slab = AddBody(TEXT("SM_WallSlate"), FLinearColor(0.13f, 0.14f, 0.16f), -1.f, FVector(1.3 * Thick, Length / 400.0, 0.55));
		Slab->SetWorldLocationAndRotation(GetActorLocation() + Side * (Index * Apart * 0.5) - FVector(0.0, 0.0, 190.0), FRotator(0.f, Way.Rotation().Yaw - 90.0, 0.f));
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (int32 Piece = -1; Piece <= 1; ++Piece)
			{
				Fx->Motes(EGloamMote::Dust, GetActorLocation() + Side * (Index * Apart * 0.5) + Way * (Piece * Length * 0.33), FVector::UpVector, 9, 240.f, 0.8f, 1.8f);
			}
		}
	}
	GloamKitLib::Say(this, EGloamCue::DoorGrind, GetActorLocation(), 1.f);
}

void AGloamWallPair::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Marks.Num() > 0 ? UGloamFx::Get(this) : nullptr)
	{
		for (const int32 Each : Marks)
		{
			Fx->EndPool(Each);
		}
	}
	Super::EndPlay(Reason);
}

void AGloamWallPair::Between(float Half, TArray<AGloamCreature*>& Out) const
{
	const FVector Middle = GloamKitLib::Flat(GetActorLocation());
	const UGloamSpellCaster* From = Source();
	From->Gather(Middle, Length * 0.5f + Half, Out);
	const FVector Side(-Way.Y, Way.X, 0.0);
	Out.RemoveAll([this, From, &Middle, &Side, Half](const AGloamCreature* Each)
	{
		const FVector Gap = GloamKitLib::FeetOf(Each) - Middle;
		const double Body = GloamKitLib::RadiusOf(Each);
		return FMath::Abs(Gap | Way) > Length * 0.5 + Body || FMath::Abs(Gap | Side) > Half + Body || !From->CanSee(Middle, Each);
	});
}

void AGloamWallPair::Crush()
{
	namespace Walls = GloamWardenWays::ClosingWalls;
	UGloamSpellCaster* From = Source();
	const FVector Middle = GloamKitLib::Flat(GetActorLocation());
	const FVector Half = Way * (Length * 0.5f);
	TArray<AGloamCreature*> Found;
	Between(Apart * 0.5f, Found);
	TArray<TWeakObjectPtr<AGloamCreature>> Those;
	for (AGloamCreature* Each : Found)
	{
		Those.Add(Each);
	}
	const float Share = (Walls::Crush.At(GloamWardenWays::Beyond(LearnedRank)) + Walls::EachMore * FMath::Clamp(Those.Num() - 1, 0, 2)) * Part;
	const EGloamElement Element = From->ElementOf(EGloamSpell::FaultLine);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (int32 Piece = -2; Piece <= 2; ++Piece)
		{
			const FVector At = Middle + Way * (Piece * Length * 0.2f);
			Fx->Burst(At + FVector(0.0, 0.0, 60.0), 130.f, Element, 1.f);
			Fx->Motes(EGloamMote::Chip, At, FVector::UpVector, 9, 620.f, 0.7f, 1.4f);
			Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 7, 360.f, 1.f, 1.9f);
			if (Burn > 0.f)
			{
				Marks.Add(Fx->Pool(At, 95.f * Thick, 3.f, Element));
			}
		}
	}
	GloamKitLib::Say(this, EGloamCue::FaultLine, Middle, 0.8f);
	GloamKitLib::Say(this, EGloamCue::BellSlam, Middle, 0.7f);
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.75f * FMath::Clamp(Part + 0.2f, 0.f, 1.f));
	}
	GloamKitLib::Buzz(this, 0.9f * FMath::Clamp(Part + 0.2f, 0.f, 1.f), 0.25f);
	GloamKitLib::SmashAlong(From, Middle - Half, Middle + Half, Apart * 0.5f);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
	{
		AGloamCreature* Each = Entry.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		FGloamHit Hit = From->HitOf(EGloamSpell::FaultLine, Share);
		Hit.bStagger = true;
		Hit.Origin = FMath::ClosestPointOnSegment(GloamKitLib::FeetOf(Each), Middle - Half, Middle + Half);
		From->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

void AGloamWallPair::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	namespace Walls = GloamWardenWays::ClosingWalls;
	UGloamSpellCaster* From = Source();
	if (!From || BodyJoints.Num() < 2 || !BodyJoints[0] || !BodyJoints[1])
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	Age += DeltaTime;
	constexpr float Slides = 0.14f;
	const FVector Middle = GloamKitLib::Flat(GetActorLocation());
	const FVector Side(-Way.Y, Way.X, 0.0);
	const float Up = FMath::SmoothStep(0.f, 0.3f, Age) * (1.f - FMath::SmoothStep(Walls::Closes + 0.35f, Walls::Closes + 0.8f, Age));
	const float Shut = FMath::Clamp((Age - (Walls::Closes - Slides)) / Slides, 0.f, 1.f);
	const float Half = FMath::Lerp(Apart * 0.5f, 26.f * Thick, Shut * Shut);
	for (int32 Index = 0; Index < 2; ++Index)
	{
		BodyJoints[Index]->SetWorldLocation(Middle + Side * ((Index == 0 ? -1.f : 1.f) * Half) + FVector(0.0, 0.0, FMath::Lerp(-190.f, 0.f, Up)));
	}
	if (!bShut && Shut > 0.f)
	{
		// What stands between them goes with them.
		TArray<AGloamCreature*> Found;
		Between(Apart * 0.5f, Found);
		for (AGloamCreature* Each : Found)
		{
			const double Off = (GloamKitLib::FeetOf(Each) - Middle) | Side;
			if (GloamKitLib::CanBeMoved(Each) && FMath::Abs(Off) > Half)
			{
				GloamKitLib::Carry(Each, Side * (FMath::Sign(Off) * Half - Off));
			}
		}
	}
	if (!bShut && Age >= Walls::Closes)
	{
		bShut = true;
		Crush();
		return;
	}
	if (!bShut)
	{
		return;
	}
	if (Burn > 0.f && Age < Walls::Closes + 3.f)
	{
		Beat -= DeltaTime;
		if (Beat <= 0.f)
		{
			Beat += 0.5f;
			TArray<AGloamCreature*> Found;
			Between(95.f * Thick, Found);
			TArray<TWeakObjectPtr<AGloamCreature>> Those;
			for (AGloamCreature* Each : Found)
			{
				Those.Add(Each);
			}
			FGloamHit Hit;
			Hit.Amount = Burn;
			Hit.Element = From->ElementOf(EGloamSpell::FaultLine);
			for (const TWeakObjectPtr<AGloamCreature>& Entry : Those)
			{
				if (AGloamCreature* Each = Entry.Get())
				{
					Hit.Origin = Each->GetActorLocation();
					From->Strike(Each, Hit);
					if (IsActorBeingDestroyed())
					{
						return;
					}
				}
			}
		}
	}
	else if (Age > Walls::Closes + 0.8f)
	{
		Destroy();
	}
}

void UGloamClosingWalls::Wind(float& OutLead, float& OutWhole)
{
	OutLead = 0.40f;
	OutWhole = 0.70f;
	Pose(EGloamAct::Slam, OutLead, 0.92f);
}

void UGloamClosingWalls::Raise(const FVector& At, const FVector& Along, float Length, float Part)
{
	namespace Walls = GloamWardenWays::ClosingWalls;
	if (AGloamWallPair* Pair = GloamKitLib::Spawn<AGloamWallPair>(Hero()->GetWorld(), At))
	{
		const EGloamElement Element = Caster->ElementOf(Row.Spell);
		const float Burns = Part >= 1.f ? Caster->PowerDamage(Walls::Burn * Caster->LensOn(Row.Spell).DamageScale, Element) : 0.f;
		Pair->Rise(Caster, Along, Length, Walls::Apart * Area(), Area(), Part, Learned(), Burns);
		Caster->Remember(Pair);
	}
}

bool UGloamClosingWalls::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	namespace Walls = GloamWardenWays::ClosingWalls;
	if (Caster->IsEcho())
	{
		Raise(LastAt, LastWay, LastLength, 0.99f);              // they close twice; the second time nothing burns
		return true;
	}
	const FVector Here = Feet();
	LastWay = Hero()->GetAim();
	const float Far = Numbers.Range > 0.f ? Numbers.Range : 900.f;
	const FVector End = GloamKitLib::StopAtWall(Caster, Here, Here + LastWay * (Far + 60.f));
	LastLength = FMath::Max(static_cast<float>(FVector::Dist2D(Here, End)) - 60.f, 240.f);
	LastAt = Here + LastWay * (60.f + LastLength * 0.5f);
	Raise(LastAt, LastWay, LastLength, 1.f);
	if (Rank >= 10)
	{
		Soon(Walls::SecondAfter, [this]()
		{
			const FGloamCredit Credit(Caster, Row.Spell);
			Raise(LastAt, FVector(-LastWay.Y, LastWay.X, 0.0), LastLength, GloamWardenWays::ClosingWalls::Second);
		});
	}
	GloamKitLib::Say(Caster, EGloamCue::FaultLine, Here, 1.1f);
	Feel(LastWay, 0.04f, 0.6f, 0.4f, 0.7f);
	return true;
}

// ---------------------------------------------------------------- Ids

UClass* GloamWardenPathClass(FName Id)
{
	static const TMap<FName, UClass*> Known =
	{
		{ TEXT("SlowIron"), UGloamSlowIron::StaticClass() },
		{ TEXT("MarchingBlows"), UGloamMarchingBlows::StaticClass() },
		{ TEXT("DroppedAnchor"), UGloamDroppedAnchor::StaticClass() },
		{ TEXT("SwungAnchor"), UGloamSwungAnchor::StaticClass() },
		{ TEXT("ReturningToll"), UGloamReturningToll::StaticClass() },
		{ TEXT("StandingBell"), UGloamStandingBell::StaticClass() },
		{ TEXT("LongHaul"), UGloamLongHaul::StaticClass() },
		{ TEXT("ShortSteps"), UGloamShortSteps::StaticClass() },
		{ TEXT("RingingAnswer"), UGloamRingingAnswer::StaticClass() },
		{ TEXT("CallToArms"), UGloamCallToArms::StaticClass() },
		{ TEXT("RisingWater"), UGloamRisingWater::StaticClass() },
		{ TEXT("Skimming"), UGloamSkimming::StaticClass() },
		{ TEXT("ForTheLiving"), UGloamForTheLiving::StaticClass() },
		{ TEXT("ForTheDead"), UGloamForTheDead::StaticClass() },
		{ TEXT("OpenSeam"), UGloamOpenSeam::StaticClass() },
		{ TEXT("ClosingWalls"), UGloamClosingWalls::StaticClass() },
	};
	return Known.FindRef(Id);
}
