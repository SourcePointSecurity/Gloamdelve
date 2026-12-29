#include "Hero/GloamPowers4.h"

#include "Hero/GloamForgeHand.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSpellActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Gloamdelve.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamKit.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

namespace GloamPowers4Local
{
	using GloamArsenal::EKnack;

	constexpr float NearReach = 400.f;
	constexpr float WideReach = 600.f;
	constexpr int32 MostNear = 5;
	constexpr float FarFrom = 700.f;
	constexpr float CloseTo = 250.f;
	constexpr float DodgeHolds = 2.f;
	constexpr float StillAfter = 0.5f;
	constexpr float WeaveHolds = 1.5f;
	constexpr float MostMore = 1.5f;            // all lines that ask for something, together
	constexpr float LeastHarm = 0.5f;           // what is left of a blow after all of this, at the least

	bool IsMachineSkill(EGloamSpell Spell)
	{
		return Spell == EGloamSpell::SpitterTurret || Spell == EGloamSpell::ClockworkMice || Spell == EGloamSpell::CoilPost
			|| Spell == EGloamSpell::WalkingEngine || Spell == EGloamSpell::MagnetCrank || Spell == EGloamSpell::GreatOrrery;
	}
}

// ---------------------------------------------------------------- Being there

UGloamPowers4* UGloamPowers4::Of(const UGloamSpellCaster* From)
{
	return From ? From->Powers4.Get() : nullptr;
}

const GloamArsenal::FWeapon& UGloamPowers4::WeaponIn(const UGloamSpellCaster* From)
{
	const UGloamPowers4* Mine = Of(From);
	return Mine && Mine->Weapon ? *Mine->Weapon : GloamArsenal::WeaponOf(FName());
}

AGloamWizard* UGloamPowers4::Hero() const
{
	return Caster ? Caster->GetWizard() : nullptr;
}

void UGloamPowers4::Setup(UGloamSpellCaster* InCaster)
{
	Caster = InCaster;
	Reset();
}

void UGloamPowers4::HeroChanged()
{
	Weapon = &GloamArsenal::WeaponOf(FName());
	Knacks = 0;
	bLight = false;
	if (const UGloamHero* Who = Caster ? UGloamGameInstance::HeroOf(Caster) : nullptr)
	{
		const FGloamHeroSave& Data = Who->Data();
		Weapon = &GloamArsenal::WeaponWorn(Data);
		Knacks = GloamArsenal::KnacksWorn(Data);
		bLight = GloamArsenal::CountWeight(Data, GloamArsenal::EWeight::Light) >= GloamArsenal::PiecesForWeight;
		Basic = GloamRules::Class(Data.HeroClass).Spells[0];
	}
}

void UGloamPowers4::Reset()
{
	DodgedAt = -100.f;
	SkillAt = -100.f;
	Clock = 0.f;
	StillFor = 0.f;
	Stride = 0.f;
	LookLeft = 0.f;
	SwellRest = NetRest = SnareRest = SplashRest = 0.f;
	Around.Reset();
	NearFoes = WideFoes = 0;
	RowFoe.Reset();
	RowHits = 0;
	bSurprise = bAfterSkill = false;
	BasicHits = 0;
	WeaveUntil = GateUntil = WarmUntil = SplashUntil = -100.f;
	Splashes = 0;
	Basics = Skills = Tolls = SurfHits = GullHits = TideHits = BellHits = Shatters = HoursLeft = 0;
	OrbitLeft = 1.f;
	LastSkill = EGloamSpell::None;
	Reckoning = 0;
	ChalkFoe.Reset();
	ForemanFoe.Reset();
	ChalkUntil = ForemanUntil = -100.f;
	RainMarks.Reset();
	Cranked.Reset();
}

void UGloamPowers4::Step(float DeltaTime)
{
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return;
	}
	Clock += DeltaTime;
	SwellRest -= DeltaTime;
	NetRest -= DeltaTime;
	SnareRest -= DeltaTime;
	SplashRest -= DeltaTime;
	OrbitLeft = FMath::Min(OrbitLeft + DeltaTime, 1.f);
	const bool bMoves = Me->GetVelocity().SizeSquared2D() > FMath::Square(40.0);
	StillFor = bMoves ? 0.f : StillFor + DeltaTime;
	Stride = FMath::Clamp(Stride + (bMoves ? DeltaTime : -4.f * DeltaTime), 0.f, 8.f);

	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f)
	{
		LookLeft = 0.25f;
		const FVector Feet = GloamKitLib::FeetOf(Me);
		Caster->Gather(Feet, GloamPowers4Local::WideReach, Around);      // keeps its room from one look to the next
		WideFoes = Around.Num();
		NearFoes = 0;
		for (const AGloamCreature* Each : Around)
		{
			NearFoes += FVector::Dist2D(Feet, Each->GetActorLocation()) - GloamKitLib::RadiusOf(Each) <= GloamPowers4Local::NearReach ? 1 : 0;
		}
		Around.Reset();
		for (auto It = RainMarks.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value() < Clock)
			{
				It.RemoveCurrent();
			}
		}
	}
}

// ---------------------------------------------------------------- Small tools

bool UGloamPowers4::HasPower(EGloamPower Power) const
{
	return Caster && Caster->HasPower(Power);
}

// A power that an improvement lends is weaker, one at the last step stronger.
float UGloamPowers4::Part(EGloamPower Power) const
{
	return Caster ? Caster->PowerShare(Power) : 1.f;
}

bool UGloamPowers4::HasSet(EGloamSetPower Power) const
{
	return Caster && Caster->HasSet(Power);
}

bool UGloamPowers4::IsBasic(EGloamSpell Which) const
{
	return Which != EGloamSpell::None && Which == Basic;
}

bool UGloamPowers4::HasKnack(GloamArsenal::EKnack Knack, EGloamSpell Which) const
{
	return (Knacks & (1u << static_cast<uint32>(Knack))) != 0 || (IsBasic(Which) && Weapon && Weapon->Knack == Knack);
}

int32 UGloamPowers4::MachinesNow() const
{
	const UGloamKit* Kit = Caster ? Caster->GetKit() : nullptr;
	const UGloamKit* Lent = Caster ? Caster->GetSecondKit() : nullptr;     // of the second calling
	return (Kit ? Kit->CountMachines() : 0) + (Lent ? Lent->CountMachines() : 0);
}

void UGloamPowers4::Soon(float Seconds, TFunction<void()> Do)
{
	if (!Caster)
	{
		return;
	}
	const FGloamCredit Nobody(Caster, EGloamSpell::None);
	TWeakObjectPtr<UGloamPowers4> Weak(this);
	Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
	{
		const UGloamPowers4* Self = Weak.Get();
		const AGloamWizard* Me = Self ? Self->Hero() : nullptr;
		if (Me && Me->IsUp())
		{
			Todo();
		}
	});
}

void UGloamPowers4::Round(const FVector& At, float Radius, float Multiple, EGloamElement Element, AGloamCreature* Skip, bool bStagger)
{
	if (!Caster)
	{
		return;
	}
	const FGloamCredit Nobody(Caster, EGloamSpell::None);
	const FVector Spot = GloamKitLib::Flat(At);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(Spot + FVector(0.0, 0.0, 45.0), Radius, Element, 0.8f);
		Fx->Cue(EGloamCue::BlastSmall, Spot, FMath::Clamp(240.f / FMath::Max(Radius, 60.f), 0.75f, 1.2f));
		Fx->Ring(Spot, Radius, 0.22f, Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Element), Spot + FVector(0.0, 0.0, 40.0), FVector::UpVector, 10, 320.f, 0.8f, 0.9f, GloamElementColour(Element));
	}
	FGloamHit Hit;
	Hit.Amount = Caster->PowerDamage(Multiple, Element);
	Hit.Element = Element;
	Hit.Origin = Spot;
	Hit.PushSpeed = bStagger ? 260.f : 90.f;
	Hit.bStagger = bStagger;
	Caster->StrikeCircle(Spot, Radius, Hit, Skip);
}

void UGloamPowers4::RoundSoon(float Seconds, const FVector& At, float Radius, float Multiple, EGloamElement Element)
{
	Soon(Seconds, [this, At, Radius, Multiple, Element]() { Round(At, Radius, Multiple, Element); });
}

void UGloamPowers4::One(AGloamCreature* Victim, float Multiple, EGloamElement Element, bool bLoud, float PushSpeed, bool bStagger)
{
	const AGloamWizard* Me = Hero();
	if (!Me || !IsValid(Victim) || !Victim->IsUp())
	{
		return;
	}
	const FGloamCredit Nobody(Caster, EGloamSpell::None);
	FGloamHit Hit;
	Hit.Amount = Caster->PowerDamage(Multiple, Element);
	Hit.Element = Element;
	Hit.Origin = GloamKitLib::FeetOf(Me);
	Hit.bStatus = bLoud;
	Hit.PushSpeed = PushSpeed;
	Hit.bStagger = bStagger;
	Caster->Strike(Victim, Hit);
}

void UGloamPowers4::Shave(EGloamSpell Spell, float Seconds)
{
	const int32 Index = GloamIndex(Spell);
	if (Caster && Index > 0 && Index < GloamCount<EGloamSpell>() && Caster->Left[Index] > 0.f)
	{
		Caster->Left[Index] = FMath::Max(Caster->Left[Index] - Seconds, 0.f);
	}
}

AGloamCreature* UGloamPowers4::NearestOther(const FVector& At, float Reach, const AGloamCreature* Not) const
{
	TArray<AGloamCreature*> Found;
	Caster->Gather(At, Reach, Found);
	AGloamCreature* Best = nullptr;
	double Least = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		const double Gap = FVector::DistSquared2D(At, Each->GetActorLocation());
		if (Each != Not && Gap < Least && Caster->CanSee(At, Each))
		{
			Best = Each;
			Least = Gap;
		}
	}
	return Best;
}

// ---------------------------------------------------------------- Casts and dodges

void UGloamPowers4::SkillWentOff(EGloamSpell Spell)
{
	using namespace GloamPowers4Local;
	AGloamWizard* Me = Hero();
	if (!Me || Spell == EGloamSpell::None)
	{
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);

	if (IsBasic(Spell))
	{
		++Basics;
		if (HasKnack(EKnack::Shockline, Spell) && Basics % 3 == 0)
		{
			const FVector Way = GloamKitLib::MeleeAim(Caster, 400.f);
			Soon(0.06f, [this, Way]()
			{
				const FVector From = GloamKitLib::FeetOf(Hero());
				const FVector To = GloamKitLib::StopAtWall(Caster, From, From + Way * 650.f);
				if (UGloamFx* Fx = UGloamFx::Get(Caster))
				{
					Fx->Beam(From + FVector(0.0, 0.0, 14.0), To + FVector(0.0, 0.0, 14.0), 60.f, 0.3f, EGloamElement::Force);
					for (int32 Index = 1; Index <= 4; ++Index)
					{
						Fx->Motes(EGloamMote::Chip, FMath::Lerp(From, To, 0.25 * Index), FVector::UpVector, 5, 380.f, 0.5f, 1.1f);
					}
				}
				GloamKitLib::Say(Caster, EGloamCue::MaulHit, From, 0.7f);
				for (AGloamCreature* Each : GloamKitLib::FoesOnLine(Caster, From, To, 70.f))
				{
					One(Each, 0.7f, EGloamElement::Force, true, 160.f);
				}
			});
		}
		if (HasKnack(EKnack::Salvo, Spell) && Basics % 6 == 0)
		{
			Soon(0.12f, [this, Spell]() { Caster->EchoCast(Spell); });
		}
		if (Spell == EGloamSpell::MaulSwing && Clock < GateUntil)
		{
			GateUntil = -100.f;
			Round(Feet, 320.f, 2.5f * Part(EGloamPower::ClosedGate), EGloamElement::Force, nullptr, true);
			GloamKitLib::Say(Caster, EGloamCue::BellSlam, Feet, 0.9f);
		}
		return;
	}

	// ---- A real skill.
	SkillAt = Clock;
	bAfterSkill = true;
	WeaveUntil = BasicHits >= 3 ? Clock + WeaveHolds : -100.f;
	BasicHits = 0;
	Reckoning = Spell == LastSkill || LastSkill == EGloamSpell::None ? 0 : FMath::Min(Reckoning + 1, 4);
	LastSkill = Spell;
	if (HasKnack(EKnack::Vent, Spell) && ++Skills % 5 == 0)
	{
		Round(Feet, 260.f, 1.3f, EGloamElement::Ember);
	}
	if (HasSet(EGloamSetPower::IronTide) && ++Tolls % 3 == 0)
	{
		Round(Feet, 450.f, 1.4f, EGloamElement::Force, nullptr, true);
		GloamKitLib::Say(Caster, EGloamCue::DeepToll, Feet, 1.2f);
	}

	switch (Spell)
	{
	case EGloamSpell::GlassLance:   Shatters = 0; break;
	case EGloamSpell::TidalRing:    TideHits = 0; break;
	case EGloamSpell::Lodestar:     HoursLeft = 5; break;
	case EGloamSpell::BellSlam:     BellHits = 0; break;
	case EGloamSpell::MagnetCrank:  Cranked.Reset(); break;
	case EGloamSpell::BrassGuard:
		GateUntil = HasPower(EGloamPower::ClosedGate) ? Clock + 6.f : -100.f;
		break;
	case EGloamSpell::Overwind:
		WarmUntil = HasPower(EGloamPower::WarmGears) ? Clock + 6.f : -100.f;
		break;
	case EGloamSpell::GutterOut:
		Splashes = HasPower(EGloamPower::EmptyRoom) ? 3 : 0;
		SplashUntil = Clock + 6.f;
		break;
	case EGloamSpell::FlickerStep:
		if (HasPower(EGloamPower::BurntShadow))
		{
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Motes(EGloamMote::Smoke, Feet + FVector(0.0, 0.0, 60.0), FVector::UpVector, 12, 70.f, 0.7f, 1.4f, FLinearColor(0.1f, 0.05f, 0.05f));
			}
			RoundSoon(0.6f, Feet, 220.f, 1.5f * Part(EGloamPower::BurntShadow), EGloamElement::Ember);
		}
		break;
	case EGloamSpell::FanVolley:
		if (HasPower(EGloamPower::BackwardQuiver) && Clock - DodgedAt < 1.5f)
		{
			const FGloamCredit Credit(Caster, EGloamSpell::FanVolley);
			const FVector Back = -Me->GetAim();
			FGloamBarbPlan Plan;
			Plan.From = GloamKitLib::Muzzle(Caster, Back);
			Plan.Range = 1100.f;
			Plan.Hit = Caster->HitOf(EGloamSpell::FanVolley, 0.6f * Part(EGloamPower::BackwardQuiver));
			Plan.Hit.PushSpeed = 120.f;
			for (int32 Index = -2; Index <= 2; ++Index)
			{
				Plan.Direction = FRotator(0.f, Index * 12.f, 0.f).RotateVector(Back);
				AGloamBarb::Shoot(Caster, Plan);
			}
		}
		break;
	default:
		break;
	}
}

void UGloamPowers4::Dodged(const FVector& From)
{
	DodgedAt = Clock;
	bSurprise = true;
	if (HasKnack(GloamArsenal::EKnack::Wake, EGloamSpell::None))
	{
		RoundSoon(0.08f, From, 200.f, 0.9f, EGloamElement::Ember);
	}
}

// ---------------------------------------------------------------- The strength of a blow

float UGloamPowers4::AffixShare(const AGloamCreature& Victim, EGloamSpell Which, float Gap) const
{
	using namespace GloamPowers4Local;
	const AGloamWizard* Me = Hero();
	const FGloamSheet& Sheet = GloamKitLib::SheetOf(Caster);
	const auto Line = [&Sheet](EGloamStat Stat) { return FMath::Max(Sheet.Totals[GloamIndex(Stat)], 0.f); };
	float More = 0.f;
	if (Line(EGloamStat::VersusOpen) > 0.f)
	{
		const UGloamGuard* Guard = UGloamGuard::Get(Caster);
		const AGloamFoe* Foe = Guard ? ::Cast<AGloamFoe>(&Victim) : nullptr;
		const FGloamStaggerBar* Bar = Foe ? Guard->BarOf(*Foe) : nullptr;
		More += Victim.IsRootedNow() || Victim.IsExposed() || (Bar && Bar->IsOpen()) ? Line(EGloamStat::VersusOpen) : 0.f;
	}
	More += Clock - DodgedAt < DodgeHolds ? Line(EGloamStat::AfterDodge) : 0.f;
	More += Line(EGloamStat::PerFoeNear) * static_cast<float>(FMath::Min(NearFoes, MostNear));
	const float Gauge = Me->GetMana() / FMath::Max(Me->GetMaxMana(), 1.f);
	More += Gauge < 1.f / 3.f ? Line(EGloamStat::LowGauge) : Gauge > 2.f / 3.f ? Line(EGloamStat::FullGauge) : 0.f;
	More += WideFoes <= 1 ? Line(EGloamStat::VersusLone) : 0.f;
	More += Gap > FarFrom ? Line(EGloamStat::VersusFar) : Gap < CloseTo ? Line(EGloamStat::VersusClose) : 0.f;
	More += Line(EGloamStat::VersusAiling) * static_cast<float>((Victim.IsChilled() ? 1 : 0) + (Victim.IsScorched() ? 1 : 0) + (Victim.IsJolted() ? 1 : 0));
	More += Me->HealthFraction() < 0.4f ? Line(EGloamStat::LowHealth) : 0.f;
	More += !IsBasic(Which) && Which != EGloamSpell::None && Clock < WeaveUntil ? Line(EGloamStat::Weave) : 0.f;
	return 1.f + FMath::Min(More, MostMore);
}

float UGloamPowers4::StrikeShare(AGloamCreature& Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	using namespace GloamPowers4Local;
	const AGloamWizard* Me = Hero();
	bWasChilled = Victim.IsChilled();
	bWasScorched = Victim.IsScorched();
	if (!Me)
	{
		return 1.f;
	}
	const float Gap = static_cast<float>(FVector::Dist2D(Me->GetActorLocation(), Victim.GetActorLocation())) - GloamKitLib::RadiusOf(&Victim);
	float Share = AffixShare(Victim, Which, Gap);
	if (HasSet(EGloamSetPower::MarshWalker))
	{
		Share *= 1.f + 0.04f * Stride;
	}
	if (HasSet(EGloamSetPower::NightShift))
	{
		Share *= 1.f + 0.04f * static_cast<float>(FMath::Min(MachinesNow(), 6));
	}
	if (Which == EGloamSpell::None)
	{
		return Share;                                           // a blow of a power: knacks and powers leave it alone
	}

	// ---- Knacks.
	Share *= HasKnack(EKnack::Near, Which) && Gap <= 300.f ? 1.35f : 1.f;
	Share *= HasKnack(EKnack::Tip, Which) && Gap > 200.f ? 1.3f : 1.f;
	Share *= HasKnack(EKnack::Far, Which) ? 1.f + 0.4f * FMath::Clamp((Gap - 200.f) / 800.f, 0.f, 1.f) : 1.f;
	Share *= HasKnack(EKnack::Opener, Which) && Victim.HealthFraction() > 0.9f ? 1.5f : 1.f;
	Share *= HasKnack(EKnack::Finisher, Which) && Victim.HealthFraction() < 0.3f ? 1.2f : 1.f;
	if (Hit.bStatus && bSurprise && HasKnack(EKnack::Surprise, Which))
	{
		Share *= Clock - DodgedAt < DodgeHolds ? 1.8f : 1.f;
		bSurprise = false;
	}
	if (IsBasic(Which) && bAfterSkill && HasKnack(EKnack::AfterSkill, Which))
	{
		Share *= Clock - SkillAt < 4.f ? 1.6f : 1.f;
		bAfterSkill = false;
	}
	if (IsMachineSkill(Which))
	{
		const float Chalk = ChalkFoe.Get() == &Victim && Clock < ChalkUntil ? 0.3f * Part(EGloamPower::ForemansChalk) : 0.f;
		const float Mark = ForemanFoe.Get() == &Victim && Clock < ForemanUntil ? 0.25f : 0.f;
		Share *= 1.f + Chalk + Mark;
	}

	// ---- Powers and sets that change one skill.
	if (Which == EGloamSpell::RivetShot && Clock < WarmUntil)
	{
		Share *= 1.f + 0.4f * Part(EGloamPower::WarmGears);
	}
	if (Which == EGloamSpell::BarbShot && RainMarks.Num() > 0)
	{
		float Until = 0.f;
		if (RainMarks.RemoveAndCopyValue(TWeakObjectPtr<AGloamCreature>(&Victim), Until) && Until >= Clock)
		{
			Share *= 1.f + 0.6f * Part(EGloamPower::RainMark);
		}
	}
	if (!IsBasic(Which) && HasSet(EGloamSetPower::LongReckoning))
	{
		Share *= 1.f + 0.12f * static_cast<float>(Reckoning);
	}
	return Share;
}

// ---------------------------------------------------------------- After a blow

void UGloamPowers4::Struck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	if (Which == EGloamSpell::None || !IsValid(Victim) || !Hero())
	{
		return;
	}
	const bool bChilled = bWasChilled;
	const bool bScorched = bWasScorched;                        // the blows below write these anew
	if (Hit.bStatus)
	{
		KnacksStruck(Victim, Which, Hit);
	}
	bWasChilled = bChilled;
	bWasScorched = bScorched;
	if (IsValid(Victim))
	{
		PowersStruck(Victim, Which);
	}
}

void UGloamPowers4::KnacksStruck(AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	using namespace GloamPowers4Local;
	const FVector At = Victim->GetActorLocation();
	RowHits = RowFoe.Get() == Victim ? RowHits + 1 : 1;
	RowFoe = Victim;
	const bool bBasic = IsBasic(Which);
	BasicHits += bBasic ? 1 : 0;

	if (HasKnack(EKnack::Swell, Which) && SwellRest <= 0.f)
	{
		SwellRest = 0.15f;                                      // one burst for a blow, however many it meets
		Round(At, 150.f, 0.45f, Hit.Element, Victim);
	}
	if (HasKnack(EKnack::Ricochet, Which))
	{
		if (AGloamCreature* Next = NearestOther(At, 450.f, Victim))
		{
			const FGloamCredit Nobody(Caster, EGloamSpell::None);
			FGloamHit Leap = Hit;
			Leap.Amount = Caster->HitOf(Which, 0.6f).Amount;    // from the plain blow, so that a crit rolls anew
			Leap.bCrit = false;
			Leap.Origin = At;
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(Next->GetActorLocation()), 7.f, 0.16f, Hit.Element);
			}
			Caster->Strike(Next, Leap);
		}
	}
	if (RowHits % 5 == 0 && HasKnack(EKnack::Stitch, Which))
	{
		One(Victim, 1.f, Hit.Element);
	}
	if (RowHits % 4 == 0 && HasKnack(EKnack::Drum, Which))
	{
		One(Victim, 0.6f, EGloamElement::Force, true, 0.f, true);
	}
	if (RowHits % 4 == 0 && HasKnack(EKnack::Bleed, Which) && IsValid(Victim))
	{
		const TWeakObjectPtr<AGloamCreature> Weak(Victim);
		for (int32 Beat = 1; Beat <= 6; ++Beat)
		{
			Soon(0.5f * Beat, [this, Weak]() { One(Weak.Get(), 0.15f, EGloamElement::Force, false); });
		}
	}
	if (bBasic && HasKnack(EKnack::Foreman, Which))
	{
		ForemanFoe = Victim;
		ForemanUntil = Clock + 4.f;
	}
}

void UGloamPowers4::PowersStruck(AGloamCreature* Victim, EGloamSpell Which)
{
	using P = EGloamPower;
	AGloamWizard* Me = Hero();
	const FVector At = Victim->GetActorLocation();
	const TWeakObjectPtr<AGloamCreature> Weak(Victim);
	const bool bChilled = bWasChilled;
	const bool bScorched = bWasScorched;

	if (Splashes > 0 && Clock < SplashUntil && SplashRest <= 0.f)
	{
		--Splashes;
		SplashRest = 0.1f;
		Round(At, 200.f, 0.9f * Part(P::EmptyRoom), EGloamElement::Volt, Victim);
	}

	switch (Which)
	{
	// ---- Wizard
	case EGloamSpell::LampDart:
		if (bChilled && HasPower(P::ThawingDart))
		{
			Shave(EGloamSpell::GlassLance, 0.5f * Part(P::ThawingDart));
		}
		break;
	case EGloamSpell::GlassLance:
		if (bChilled && Shatters < 4 && HasPower(P::ShatterLine))
		{
			++Shatters;
			Round(At, 200.f, 1.2f * Part(P::ShatterLine), EGloamElement::Brine, Victim);
		}
		break;
	case EGloamSpell::TidalRing:
		if (++TideHits == 4 && HasPower(P::TurningTide))
		{
			Caster->ClearCooldown(EGloamSpell::VoltTether);
			Me->GlowHand(EGloamElement::Volt, 0.9f);
		}
		break;
	case EGloamSpell::VoltTether:
		if (HasPower(P::KiteSparks))
		{
			if (const AGloamCreature* Next = NearestOther(At, 700.f, Victim))
			{
				const FGloamCredit Nobody(Caster, EGloamSpell::None);
				FGloamDartPlan Plan;
				Plan.Direction = (Next->GetActorLocation() - At).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
				Plan.From = GloamKitLib::Flat(At) + Plan.Direction * (GloamKitLib::RadiusOf(Victim) + 30.f);
				Plan.Range = 800.f;
				Plan.MeshScale = 0.7f;
				Plan.Hit.Amount = Caster->PowerDamage(0.5f * Part(P::KiteSparks), EGloamElement::Volt);
				Plan.Hit.Element = EGloamElement::Volt;
				Plan.Hit.Origin = Plan.From;
				Caster->LaunchDart(Plan);
			}
		}
		break;
	case EGloamSpell::Lodestar:
		if (HoursLeft > 0 && HasPower(P::FallingHour))
		{
			--HoursLeft;
			Shave(EGloamSpell::Lodestar, Part(P::FallingHour));
		}
		break;

	// ---- Bellwarden
	case EGloamSpell::AnchorToss:
		if (HasPower(P::TollingAnchor))
		{
			Soon(0.5f, [this, Weak, At]()
			{
				const FVector Where = Weak.IsValid() ? Weak->GetActorLocation() : At;
				Round(Where, 220.f, 1.5f * Part(P::TollingAnchor), EGloamElement::Brine);
				GloamKitLib::Say(Caster, EGloamCue::Bell, Where, 1.3f);
			});
		}
		break;
	case EGloamSpell::Riptide:
		if (HasPower(P::SurfBreaker) && ++SurfHits % 8 == 0)
		{
			const FGloamCredit Nobody(Caster, EGloamSpell::None);
			FGloamHit Wave;
			Wave.Amount = Caster->PowerDamage(1.2f * Part(P::SurfBreaker), EGloamElement::Brine);
			Wave.Element = EGloamElement::Brine;
			Wave.Origin = GloamKitLib::FeetOf(Me);
			Wave.PushSpeed = 220.f;
			Caster->Blast(Wave.Origin, 400.f, 0.25f, Wave);
		}
		break;
	case EGloamSpell::BellSlam:
		if (++BellHits == 3 && HasPower(P::ReliefBell))
		{
			Me->Heal(Me->GetMaxHealth() * 0.06f * Part(P::ReliefBell));
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Motes(EGloamMote::Glint, Me->GetActorLocation(), FVector::UpVector, 14, 180.f, 0.8f);
			}
		}
		break;

	// ---- Harrier
	case EGloamSpell::PinningHarpoon:
		if (HasPower(P::HarpoonersDebt))
		{
			Soon(3.f, [this, Weak, At]() { Round(Weak.IsValid() ? Weak->GetActorLocation() : At, 220.f, 2.f * Part(P::HarpoonersDebt), EGloamElement::Volt); });
		}
		break;
	case EGloamSpell::BarbShot:
		if (HasPower(P::StrayGull) && ++GullHits % 5 == 0)
		{
			GloamKitLib::Say(Caster, EGloamCue::GullCry, At, 1.1f);
			Soon(0.25f, [this, Weak]()
			{
				AGloamCreature* Prey = Weak.Get();
				if (!IsValid(Prey) || !Prey->IsUp())
				{
					return;
				}
				const FVector Head = Prey->GetActorLocation();
				if (UGloamFx* Fx = UGloamFx::Get(Caster))
				{
					Fx->Beam(Head + FVector(-160.0, 90.0, 420.0), Head, 12.f, 0.18f, EGloamElement::Volt);
					Fx->Motes(EGloamMote::Feather, Head, FVector::UpVector, 8, 200.f, 0.8f);
				}
				One(Prey, 1.3f * Part(P::StrayGull), EGloamElement::Volt);
			});
		}
		break;
	case EGloamSpell::ReelSnare:
		if (SnareRest <= 0.f && HasPower(P::ThornSnare))
		{
			SnareRest = 1.f;
			Soon(0.15f, [this, At]()
			{
				if (AGloamBarbRain* Cloud = GloamKitLib::Spawn<AGloamBarbRain>(Caster->GetWorld(), GloamKitLib::Flat(At)))
				{
					FGloamRainPlan Plan;
					Plan.Radius = 220.f;
					Plan.Seconds = 2.f;
					Plan.Hit.Amount = Caster->PowerDamage(0.4f * Part(P::ThornSnare), EGloamElement::Force);
					Plan.Hit.Origin = GloamKitLib::Flat(At);
					Cloud->Pour(Caster, Plan);
					Caster->Remember(Cloud);
				}
			});
		}
		break;
	case EGloamSpell::BarbRain:
		if (HasPower(P::RainMark))
		{
			RainMarks.Add(Weak, Clock + 4.f);
		}
		break;

	// ---- Wickblade
	case EGloamSpell::HookAndPull:
		if (NetRest <= 0.f && HasPower(P::WideNet))
		{
			NetRest = 0.4f;
			TArray<AGloamCreature*> Others;
			Caster->Gather(At, 300.f, Others);
			for (AGloamCreature* Each : Others)
			{
				if (Each != Victim && IsValid(Each))
				{
					One(Each, 1.1f * Part(P::WideNet), EGloamElement::Brine, true, -700.f);
				}
			}
		}
		break;
	case EGloamSpell::WickCut:
		if (bScorched && HasPower(P::ShortFuse))
		{
			Shave(EGloamSpell::ThousandWicks, 0.4f * Part(P::ShortFuse));
		}
		break;

	// ---- Clockwright
	case EGloamSpell::RivetShot:
		if (HasPower(P::ForemansChalk))
		{
			ChalkFoe = Victim;
			ChalkUntil = Clock + 3.f;
		}
		break;
	case EGloamSpell::MagnetCrank:
		if (HasPower(P::SalvageCrank) && !Cranked.Contains(Weak))
		{
			Cranked.Add(Weak);
			Caster->GainMana(4.f * Part(P::SalvageCrank));
			One(Victim, 0.3f, EGloamElement::Ember);
		}
		break;
	case EGloamSpell::GreatOrrery:
		if (OrbitLeft >= 0.15f && HasPower(P::PocketOrbit))
		{
			OrbitLeft -= 0.15f;
			for (int32 Index = 1; Index < GloamCount<EGloamSpell>(); ++Index)
			{
				const EGloamSpell Each = static_cast<EGloamSpell>(Index);
				if (Each != EGloamSpell::GreatOrrery && !IsBasic(Each))
				{
					Shave(Each, 0.15f * Part(P::PocketOrbit));
				}
			}
		}
		break;
	default:
		break;
	}
}

// This runs in the middle of the blow that felled the foe, so everything that strikes waits a moment.
void UGloamPowers4::FoeFell(AGloamCreature* Who, EGloamSpell Which)
{
	using P = EGloamPower;
	AGloamWizard* Me = Hero();
	if (!Me || !Who)
	{
		return;
	}
	if (HasKnack(GloamArsenal::EKnack::Alms, EGloamSpell::None))
	{
		Caster->GainMana(4.f);
	}
	if (HasSet(EGloamSetPower::MothsGarb) && (Clock - DodgedAt < 2.f || (LastSkill == EGloamSpell::FlickerStep && Clock - SkillAt < 2.f)))
	{
		Me->Heal(Me->GetMaxHealth() * 0.08f);
		Me->DodgesReady = FMath::Max(Me->DodgesReady, 1);
		Me->DodgeLeft = 0.f;
		Me->GlowHand(EGloamElement::Ember, 0.8f);
	}
	if (Which == EGloamSpell::FaultLine && HasPower(P::HungryFault))
	{
		Caster->GainMana(15.f * Part(P::HungryFault));
		Shave(EGloamSpell::FaultLine, 1.5f * Part(P::HungryFault));
	}
	if (Which == EGloamSpell::ThousandWicks && HasPower(P::OpenCurtain))
	{
		Caster->ClearCooldown(EGloamSpell::FlickerStep);
		Caster->ClearCooldown(EGloamSpell::HeelTurn);
	}
	if (Which == EGloamSpell::ClockworkMice && HasPower(P::MouseKing))
	{
		RoundSoon(0.12f, Who->GetActorLocation(), 200.f, Part(P::MouseKing), EGloamElement::Ember);
	}
}

// ---------------------------------------------------------------- Harm to the hero, and walking

void UGloamPowers4::HurtBy(AActor* Causer, bool bLoud)
{
	const AGloamWizard* Me = Hero();
	AGloamCreature* Foe = ::Cast<AGloamCreature>(Causer);
	if (!bLoud || !Me || !GloamSides::IsFoe(Foe) || !HasKnack(GloamArsenal::EKnack::Thorns, EGloamSpell::None)
		|| FVector::Dist2D(Me->GetActorLocation(), Foe->GetActorLocation()) - GloamKitLib::RadiusOf(Foe) > 350.f)
	{
		return;
	}
	const TWeakObjectPtr<AGloamCreature> Weak(Foe);
	Soon(0.05f, [this, Weak]() { One(Weak.Get(), 0.8f, EGloamElement::Force, true, 120.f); });
}

float UGloamPowers4::HurtShare(const UGloamSpellCaster* From)
{
	using namespace GloamPowers4Local;
	const UGloamPowers4* Mine = Of(From);
	const AGloamWizard* Me = Mine ? Mine->Hero() : nullptr;
	if (!Me)
	{
		return 1.f;
	}
	float Share = 1.f;
	const int32 Machines = Mine->MachinesNow();
	if (Mine->StillFor >= StillAfter)
	{
		Share *= 1.f - FMath::Clamp(GloamKitLib::SheetOf(From).Totals[GloamIndex(EGloamStat::StillGuard)], 0.f, 0.3f);
		Share *= Mine->HasKnack(EKnack::Bulwark, EGloamSpell::None) ? 0.85f : 1.f;
	}
	Share *= Me->HealthFraction() < 0.35f && Mine->HasKnack(EKnack::Brace, EGloamSpell::None) ? 0.85f : 1.f;
	Share *= Mine->HasKnack(EKnack::Crew, EGloamSpell::None) ? 1.f - 0.02f * static_cast<float>(FMath::Min(Machines, 5)) : 1.f;
	Share *= Mine->HasSet(EGloamSetPower::NightShift) ? 1.f - 0.03f * static_cast<float>(FMath::Min(Machines, 6)) : 1.f;
	return FMath::Max(Share, LeastHarm);
}

float UGloamPowers4::MoveShare(const UGloamSpellCaster* From)
{
	const UGloamPowers4* Mine = Of(From);
	return Mine && Mine->bLight && Mine->Clock - Mine->DodgedAt < GloamArsenal::LightSeconds ? GloamArsenal::LightMove : 1.f;
}

// ---------------------------------------------------------------- The basic attack

void UGloamPowers4::Pace(const UGloamSpellCaster* From, EGloamSpell Spell, float& Lead, float& Whole, float& Act)
{
	if (UGloamForgeHand::Pace(From, Spell, Lead, Whole, Act)) { return; }
	const UGloamPowers4* Mine = Of(From);
	if (!Mine || !Mine->IsBasic(Spell))
	{
		return;
	}
	const float Every = WeaponIn(From).Every;
	Lead *= Every;
	Whole *= Every;
	Act *= Every;
}

int32 UGloamPowers4::Combo(const UGloamSpellCaster* From, int32 Plain)
{
	const int32 Own = WeaponIn(From).Combo;
	return Own > 0 ? Own : Plain;
}

float UGloamPowers4::LastBlow(const UGloamSpellCaster* From)
{
	return WeaponIn(From).Last;
}

float UGloamPowers4::Arc(const UGloamSpellCaster* From, float Degrees)
{
	return FMath::Min(Degrees * WeaponIn(From).Arc, 360.f);
}

float UGloamPowers4::Push(const UGloamSpellCaster* From, float Plain)
{
	return Plain * WeaponIn(From).Push;
}

float UGloamPowers4::Spread(const UGloamSpellCaster* From, float Plain)
{
	const float Own = WeaponIn(From).Spread;
	return Own > 0.f ? Own : Plain;
}

void UGloamPowers4::DressBolt(const UGloamSpellCaster* From, FGloamBarbPlan& Plan)
{
	const GloamArsenal::FWeapon& Row = WeaponIn(From);
	Plan.Speed *= Row.Speed;
	Plan.Size *= Row.Size;
	Plan.Width *= FMath::Max(Row.Size, 1.f);                    // a small shot must not be harder to hit with
	Plan.Pierce += Row.Pierce;
	Plan.bReturns |= Row.bReturns;
	Plan.Hit.PushSpeed *= Row.Push;
	UGloamForgeHand::DressBolt(From, Plan);
}

void UGloamPowers4::DressDart(const UGloamSpellCaster* From, FGloamDartPlan& Plan)
{
	const GloamArsenal::FWeapon& Row = WeaponIn(From);
	Plan.Speed *= Row.Speed;
	Plan.MeshScale *= Row.Size;
	Plan.Width *= FMath::Max(Row.Size, 1.f);
	Plan.Pierce += Row.Pierce;
	UGloamForgeHand::DressDart(From, Plan);
}

FString UGloamPowers4::Describe() const
{
	const GloamArsenal::FWeapon& Row = Weapon ? *Weapon : GloamArsenal::WeaponOf(FName());
	return FString::Printf(TEXT("weapon %s (damage %.2f, every %.2f, reach %.2f), knacks %x, foes near %d of %d, still %.1f, stride %.1f, reckoning %d, row %d, machines %d"),
		*Row.Base.ToString(), Row.Damage, Row.Every, Row.Reach, Knacks, NearFoes, WideFoes, StillFor, Stride, Reckoning, RowHits, MachinesNow());
}

// ---------------------------------------------------------------- Console commands

#if !UE_BUILD_SHIPPING

namespace GloamArsenalConsole
{
	UGloamHero* HeroFor(UWorld* World)
	{
		UGloamHero* Who = UGloamGameInstance::HeroOf(World);
		if (!Who)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal needs a hero."));
		}
		return Who;
	}

	int32 LevelOf(const TArray<FString>& Args, int32 Index, const UGloamHero& Who)
	{
		return Args.IsValidIndex(Index) ? FMath::Clamp(FCString::Atoi(*Args[Index]), 1, 200) : FMath::Max(Who.Data().Level, 1);
	}

	// Puts a piece on the body. The pack must have a free cell, because every item goes that way.
	bool Wear(UGloamHero& Who, const FGloamItem& Item)
	{
		if (!Who.CanWear(Item) || !Who.AddItem(Item))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal: %s does not fit this hero, or the pack is full."), *Item.Base.ToString());
			return false;
		}
		const int32 Cell = Who.Data().Pack.IndexOfByPredicate([&Item](const FGloamItem& Each) { return Each.Id == Item.Id; });
		return Who.EquipFromPack(Cell);
	}

	void Name(FGloamItem& Item)
	{
		GloamRulesInner::NameItem(Item);
	}

	void List(const TArray<FString>& Args, UWorld* World)
	{
		TArray<FGloamItemBase> New;
		GloamArsenal::AddBases(New);
		for (const FGloamItemBase& Base : New)
		{
			UE_LOG(LogGloam, Display, TEXT("  %-16s %-18s %s"), *Base.Id.ToString(), *GloamRules::SlotName(Base.Slot).ToString(), *GloamArsenal::TraitText(Base.Id).ToString());
		}
	}

	void WearBase(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		const FGloamItemBase* Base = Args.Num() > 0 ? GloamRules::FindBase(FName(*Args[0])) : nullptr;
		if (!Who || !Base)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Wear <base> [level]: see Gloam.Arsenal.List."));
			return;
		}
		Wear(*Who, GloamRulesInner::PlainItem(Base->Id, LevelOf(Args, 1, *Who)));
	}

	// The next new weapon of this class, so that one line of a tour after another shows all of them.
	void NextWeapon(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		if (!Who)
		{
			return;
		}
		TArray<FName> Mine;
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			if (Base.Slot == EGloamSlot::Weapon && GloamArsenal::WeaponOf(Base.Id).Who == Who->HeroClass())
			{
				Mine.Add(Base.Id);
			}
		}
		if (Mine.Num() > 0)
		{
			const FName Next = Mine[(Mine.Find(Who->Worn(EGloamSlot::Weapon).Base) + 1) % Mine.Num()];
			Wear(*Who, GloamRulesInner::PlainItem(Next, LevelOf(Args, 0, *Who)));
			UE_LOG(LogGloam, Display, TEXT("Gloam.Arsenal.Next: %s. %s"), *Next.ToString(), *GloamArsenal::TraitText(Next).ToString());
		}
	}

	// A Storied piece with this power, on a base that can carry it.
	void WearPower(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		const int64 Value = Args.Num() > 0 ? StaticEnum<EGloamPower>()->GetValueByNameString(Args[0]) : INDEX_NONE;
		if (!Who || Value <= 0 || Value >= GloamCount<EGloamPower>())
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Power <power> [level]: the names are those of Gloam.Power."));
			return;
		}
		const EGloamPower Power = static_cast<EGloamPower>(Value);
		const GloamRulesInner::FPowerRow& Row = GloamRulesInner::Power(Power);
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			if ((Row.Slots & GloamRulesInner::SlotBit(Base.Slot)) != 0 && Base.ForClass(Who->HeroClass())
				&& (Row.ClassMask & GloamRulesInner::ClassBit(Who->HeroClass())) != 0)
			{
				FGloamItem Item = GloamRulesInner::PlainItem(Base.Id, LevelOf(Args, 1, *Who));
				Item.Rarity = EGloamRarity::Storied;
				Item.Power = Power;
				Name(Item);
				Wear(*Who, Item);
				return;
			}
		}
		UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Power: this power is for another class."));
	}

	void WearSet(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		const FGloamSetInfo* Set = Args.Num() > 0 ? GloamRules::FindSet(FName(*Args[0])) : nullptr;
		if (!Who || !Set)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Set <LongReckoning|IronTide|MarshWalker|MothsGarb|NightShift> [level]"));
			return;
		}
		for (const FName Piece : Set->Pieces)
		{
			FGloamItem Item = GloamRulesInner::PlainItem(Piece, LevelOf(Args, 1, *Who));
			Item.Rarity = EGloamRarity::Matched;
			Item.Set = Set->Id;
			Name(Item);
			Wear(*Who, Item);
		}
	}

	// Three pieces of one weight.
	void WearWeight(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		const FString Word = Args.Num() > 0 ? Args[0] : FString();
		const GloamArsenal::EWeight Wanted = Word.Equals(TEXT("light"), ESearchCase::IgnoreCase) ? GloamArsenal::EWeight::Light
			: Word.Equals(TEXT("middle"), ESearchCase::IgnoreCase) ? GloamArsenal::EWeight::Middle
			: Word.Equals(TEXT("heavy"), ESearchCase::IgnoreCase) ? GloamArsenal::EWeight::Heavy : GloamArsenal::EWeight::None;
		if (!Who || Wanted == GloamArsenal::EWeight::None)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Weight <light|middle|heavy> [level]"));
			return;
		}
		for (const FGloamItemBase& Base : GloamRules::ItemBases())
		{
			if (GloamArsenal::WeightOf(Base.Id) == Wanted)
			{
				Wear(*Who, GloamRulesInner::PlainItem(Base.Id, LevelOf(Args, 1, *Who)));
			}
		}
	}

	// A piece with chosen lines at their best: Gloam.Arsenal.Lines <base> <stat> [stat] ...
	void WearLines(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Who = HeroFor(World);
		const FGloamItemBase* Base = Args.Num() > 1 ? GloamRules::FindBase(FName(*Args[0])) : nullptr;
		if (!Who || !Base)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Lines <base> <stat> [stat] ...: such as BrokenCompass AfterDodge VersusLone"));
			return;
		}
		FGloamItem Item = GloamRulesInner::PlainItem(Base->Id, FMath::Max(Who->Data().Level, 1));
		Item.Rarity = EGloamRarity::Gilded;
		for (int32 Index = 1; Index < Args.Num(); ++Index)
		{
			const int64 Value = StaticEnum<EGloamStat>()->GetValueByNameString(Args[Index]);
			const EGloamStat Stat = Value >= 0 && Value < GloamCount<EGloamStat>() ? static_cast<EGloamStat>(Value) : EGloamStat::Count;
			if (Stat == EGloamStat::Count || (GloamRulesInner::Affix(Stat).Slots & GloamRulesInner::SlotBit(Base->Slot)) == 0)
			{
				UE_LOG(LogGloam, Warning, TEXT("Gloam.Arsenal.Lines: %s cannot stand on %s."), *Args[Index], *Args[0]);
				continue;
			}
			FGloamAffix& Line = Item.Affixes.AddDefaulted_GetRef();
			Line.Stat = Stat;
			Line.Value = GloamRulesInner::AffixAt(Stat, Item.ItemLevel, 1.f);
		}
		Name(Item);
		Wear(*Who, Item);
	}

	void Report(const TArray<FString>& Args, UWorld* World)
	{
		const AGloamWizard* Me = AGloamWizard::Find(World);
		const UGloamPowers4* Mine = Me ? UGloamPowers4::Of(Me->GetCaster()) : nullptr;
		UE_LOG(LogGloam, Display, TEXT("Gloam.Arsenal: %s"), Mine ? *Mine->Describe() : TEXT("nobody is there"));
		if (Me)
		{
			UE_LOG(LogGloam, Display, TEXT("  harm taken %.2f, speed %.2f"), UGloamPowers4::HurtShare(Me->GetCaster()), UGloamPowers4::MoveShare(Me->GetCaster()));
		}
	}

	using FArsenalCall = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs ListConsole(TEXT("Gloam.Arsenal.List"), TEXT("Every new item base with its trait"), FArsenalCall::CreateStatic(&List));
	FAutoConsoleCommandWithWorldAndArgs WearConsole(TEXT("Gloam.Arsenal.Wear"), TEXT("Gloam.Arsenal.Wear <base> [level]"), FArsenalCall::CreateStatic(&WearBase));
	FAutoConsoleCommandWithWorldAndArgs NextConsole(TEXT("Gloam.Arsenal.Next"), TEXT("Gloam.Arsenal.Next [level]: the next new weapon of this class"), FArsenalCall::CreateStatic(&NextWeapon));
	FAutoConsoleCommandWithWorldAndArgs PowerConsole(TEXT("Gloam.Arsenal.Power"), TEXT("Gloam.Arsenal.Power <power> [level]: wears a Storied piece with it"), FArsenalCall::CreateStatic(&WearPower));
	FAutoConsoleCommandWithWorldAndArgs SetConsole(TEXT("Gloam.Arsenal.Set"), TEXT("Gloam.Arsenal.Set <set> [level]: wears all four pieces"), FArsenalCall::CreateStatic(&WearSet));
	FAutoConsoleCommandWithWorldAndArgs WeightConsole(TEXT("Gloam.Arsenal.Weight"), TEXT("Gloam.Arsenal.Weight <light|middle|heavy> [level]"), FArsenalCall::CreateStatic(&WearWeight));
	FAutoConsoleCommandWithWorldAndArgs LinesConsole(TEXT("Gloam.Arsenal.Lines"), TEXT("Gloam.Arsenal.Lines <base> <stat> [stat] ..."), FArsenalCall::CreateStatic(&WearLines));
	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Arsenal.Report"), TEXT("What the worn arsenal does right now"), FArsenalCall::CreateStatic(&Report));
}

#endif
