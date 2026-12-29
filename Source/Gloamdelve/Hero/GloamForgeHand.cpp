// The rows of the weapon families in the hand. What gear does besides stands in GloamForgeHandGear.cpp.
#include "Hero/GloamForgeHand.h"

#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathSkills.h"
#include "Hero/GloamSpellActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWrightKit.h"
#include "GloamCreature.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamKit.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "HAL/IConsoleManager.h"

namespace GloamForgeHandLocal
{
	TAutoConsoleVariable<bool> FamiliesSwitch(TEXT("Gloam.Trial.Families"), true,
		TEXT("1: every weapon has its own row of blows and one habit (round six). 0: only their numbers differ, as before"));

	constexpr float PushFade = 0.18f;           // a push of speed v carries a foe v x this, see GloamCreature.cpp
	constexpr float HeroBody = 34.f;
	constexpr float LineWidth = 38.f;           // half, of a thrust
	constexpr float ThrowWidth = 48.f;
	constexpr float EchoShare = 0.35f;          // rank 10 of the two melee classes, as their kits have it
	constexpr float EchoAfter = 0.25f;
	constexpr float JerkLength = 300.f;
	constexpr float JerkShare = 0.5f;
	constexpr float LeapLength = 220.f;
	constexpr float LeapShare = 0.6f;
	constexpr int32 MostPaid = 3;               // foes of one blow that feed the gauge
}

// ---------------------------------------------------------------- Being there

bool UGloamForgeHand::WantsFamilies() { return GloamForgeHandLocal::FamiliesSwitch.GetValueOnGameThread(); }

UGloamForgeHand* UGloamForgeHand::Of(const UGloamSpellCaster* From)
{
	return From ? From->Forge.Get() : nullptr;
}

AGloamWizard* UGloamForgeHand::Hero() const
{
	return Caster ? Caster->GetWizard() : nullptr;
}

void UGloamForgeHand::HeroChanged()
{
	const UGloamHero* Who = Caster ? UGloamGameInstance::HeroOf(Caster) : nullptr;
	if (!Who)
	{
		return;
	}
	GloamFamilies::SetOn(WantsFamilies());
	const FGloamHeroSave& Data = Who->Data();
	Class = Data.HeroClass;
	Basic = GloamRules::Class(Class).Spells[0];
	static const FGloamItem Nothing;
	const FGloamItem* Weapon = Data.Worn.Find(EGloamSlot::Weapon);
	Row.Take(Weapon ? *Weapon : Nothing, Class);
	if (!Row.KeepsLine())
	{
		DropLine();
	}
	Gear.Clear();
	GloamForge::WornRules(Data, [this](FName Source, const TArray<FGloamGearRule>& List) { Gear.Add(Source, List); });
	Gear.Settle();
	bListens = GloamForge::Listens(Data);
	SeenIn = MAX_uint64;
}

// ---------------------------------------------------------------- The basic attack: when, how far, how strong

bool UGloamForgeHand::IsKitShot(EGloamMove Shape) const
{
	return (Shape == EGloamMove::Shot || Shape == EGloamMove::Fan)
		&& (Class == EGloamHeroClass::Wizard || Class == EGloamHeroClass::Harrier || Class == EGloamHeroClass::Clockwright
			|| Class == EGloamHeroClass::Tidecaller || Class == EGloamHeroClass::Thornkeeper || Class == EGloamHeroClass::Gravebinder);
}

bool UGloamForgeHand::Begins(EGloamSpell Spell, float& OutLead, float& OutWhole)
{
	if (!IsBasic(Spell))
	{
		return false;
	}
	bOwn = false;
	AGloamWizard* Me = Hero();
	if (!Me || !Row.IsOn())
	{
		return false;
	}
	Row.Begin(Clock);
	const FGloamMove& Move = Row.Move();
	if (IsKitShot(Move.Shape) || (Caster->Paths && Caster->Paths->Takes(Spell)))
	{
		return false;                                          // the kit or the path moves the body and strikes; Pace, Dress and BlowShare fit it to the row
	}
	bOwn = true;
	const float Quick = Gear.Haste(Now());
	OutLead = GloamFamilies::LeadOf(Move) / Quick;
	OutWhole = FMath::Max(0.92f * Move.Seconds / Quick, OutLead + 0.04f);

	// The clip may run on a little into the next blow, as those of the kits do.
	const float Rate = FMath::Max(Me->SheetNow().CastRate, 0.1f);
	const float Act = FMath::Max(OutWhole * 1.2f, OutLead + 0.1f);
	Me->Perform(ActFor(Move, Row.Place()), Act / Rate, OutLead / Act);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const bool bThrows = GloamFamilies::IsShot(Move.Shape);
	if (!bThrows)
	{
		const EGloamCue Swing = Class == EGloamHeroClass::Wickblade ? EGloamCue::KnifeCut : EGloamCue::MaulSwing;
		// Quick blows sound light, slow ones heavy.
		GloamKitLib::Say(this, Swing, Feet, FMath::Clamp(1.35f - 0.6f * Move.Seconds, 0.75f, 1.3f) * FMath::FRandRange(0.95f, 1.06f));
	}
	if (Move.Shape == EGloamMove::Lunge)
	{
		// A step into the blow, never through somebody.
		const float Reach = Caster->Numbers(Spell).Range;
		const FVector Way = GloamKitLib::MeleeAim(Caster, Reach);
		const AGloamCreature* Foe = GloamKitLib::BestFoe(Caster, Feet, Way, Reach + 200.f, 40.f);
		const float Free = Foe ? static_cast<float>(FVector::Dist2D(Foe->GetActorLocation(), Feet)) - GloamKitLib::RadiusOf(Foe) - GloamForgeHandLocal::HeroBody - 50.f : 120.f;
		if (const float Step = FMath::Clamp(Free, 0.f, 160.f); Step > 20.f)
		{
			Me->Rush(Way, Step, FMath::Max(OutLead / Rate, 0.05f), false);
		}
	}
	return true;
}

bool UGloamForgeHand::Pace(const UGloamSpellCaster* From, EGloamSpell Spell, float& Lead, float& Whole, float& Act)
{
	UGloamForgeHand* Mine = Of(From);
	if (!Mine || !Mine->IsBasic(Spell))
	{
		return false;
	}
	const float Quick = Mine->Gear.Haste(Mine->Now());
	if (!Mine->Row.IsOn())
	{
		Lead /= Quick;
		Whole /= Quick;
		Act /= Quick;
		return false;                                          // the arsenal of round four has its say as well
	}
	// The Wizard's clock counts what comes after the blow, that of the kits the whole cast.
	const bool bRest = !From->KitOf(Spell);
	const FGloamMove& Move = Mine->Row.Move();
	const float Was = FMath::Max(bRest ? Lead + Whole : Whole, 0.05f);
	Lead = GloamFamilies::LeadOf(Move) / Quick;
	const float Full = FMath::Max(0.92f * Move.Seconds / Quick, Lead + 0.03f);
	Whole = bRest ? Full - Lead : Full;
	Act = FMath::Max(Act * Full / Was, Lead + 0.05f);
	return true;
}

void UGloamForgeHand::Dress(EGloamSpell Spell, FGloamSpellNumbers& Numbers) const
{
	if (!IsBasic(Spell))
	{
		if (Spell != EGloamSpell::None && !Gear.IsEmpty())
		{
			// Skills only. Lengths of thrown things stay as they are; it is what they do around themselves that grows.
			Numbers.Radius *= Gear.Size(Now());
		}
		return;
	}
	if (Row.IsOn())
	{
		// What lenses and ranks make of the numbers of the skill, they make of the numbers of the row.
		const FGloamSpellNumbers Plain = GloamRules::SpellNumbers(Spell, FMath::Max(Caster->RankOf(Spell), 1));
		const FGloamMove& Move = Row.Move();
		const float Longer = Plain.Range > 1.f && Numbers.Range > 1.f ? Numbers.Range / Plain.Range : GloamKitLib::AreaOf(Caster, Spell);
		const float Slower = Plain.Cooldown > 0.01f ? Numbers.Cooldown / Plain.Cooldown : 1.f;
		Numbers.Range = Move.Reach * Longer;
		Numbers.Cooldown = Row.Seconds() * Slower;
		Numbers.Mana *= Row.Gauge();
		const int32 Extra = FMath::Max(Numbers.Count, 1) - FMath::Max(Plain.Count, 1);
		if (Extra > 0 || Move.Shape == EGloamMove::Fan)
		{
			Numbers.Count = FMath::Max((Move.Shape == EGloamMove::Fan ? Move.Shots : 1) + Extra, 1);
		}
	}
	Numbers.Cooldown /= Gear.Haste(Now());
}

float UGloamForgeHand::BlowShare(EGloamSpell Spell) const
{
	if (bListed || !RowFor(Spell))
	{
		return 1.f;
	}
	const FGloamMove& Move = Row.Move();
	return Row.Share() / (Move.Shape == EGloamMove::Fan ? static_cast<float>(FMath::Max(Move.Shots, 1)) : 1.f);
}

void UGloamForgeHand::WentOff(EGloamSpell Spell)
{
	if (Spell == EGloamSpell::None)
	{
		return;
	}
	if (IsBasic(Spell))
	{
		Row.WentOff(Clock);
		return;
	}
	StrongerBy = Row.TakeNextSkill(Clock);
	Stronger = StrongerBy > 1.f ? Spell : EGloamSpell::None;
	SkillAt = Clock;
	SeenIn = MAX_uint64;
	Tell(EGloamWhen::Used);
	if (Stronger != EGloamSpell::None)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Ring(GloamKitLib::FeetOf(Hero()), 120.f, 0.25f, EGloamElement::Volt);
			Fx->Cue(EGloamCue::WispChime, GloamKitLib::FeetOf(Hero()), 1.4f);
		}
	}
}

void UGloamForgeHand::DressBolt(const UGloamSpellCaster* From, FGloamBarbPlan& Plan)
{
	const UGloamForgeHand* Mine = Of(From);
	if (!Mine || !Mine->Row.IsOn())
	{
		return;
	}
	Plan.Pierce += Mine->Row.Through();
	if (const float Shove = Mine->Row.Shove(); Shove != 0.f)
	{
		Plan.Hit.PushSpeed = Shove / GloamForgeHandLocal::PushFade;
	}
	// A slow gun throws a heavy bolt, a quick one a splinter.
	const float Heavy = FMath::Clamp(Mine->Row.Move().Seconds / 0.4f, 0.75f, 1.6f);
	Plan.Size *= Heavy;
	Plan.Width *= FMath::Max(Heavy, 1.f);
}

void UGloamForgeHand::DressDart(const UGloamSpellCaster* From, FGloamDartPlan& Plan)
{
	const UGloamForgeHand* Mine = Of(From);
	if (!Mine || !Mine->Row.IsOn())
	{
		return;
	}
	Plan.Pierce += Mine->Row.Through();
	if (const float Shove = Mine->Row.Shove(); Shove != 0.f)
	{
		Plan.Hit.PushSpeed = Shove / GloamForgeHandLocal::PushFade;
	}
	if (Mine->Row.IsSlowShot())
	{
		// Orbs that drift: large and easy to see, slow enough for the next one to come after them.
		Plan.Speed *= 0.55f;
		Plan.MeshScale *= 1.6f;
		Plan.Width *= 1.4f;
	}
}

// ---------------------------------------------------------------- The blows that the kits do not have

EGloamAct UGloamForgeHand::ActFor(const FGloamMove& Move, int32 Place) const
{
	const bool bKnives = Class == EGloamHeroClass::Wickblade || Class == EGloamHeroClass::Stormrunner;
	const bool bWright = Class == EGloamHeroClass::Clockwright;
	switch (Move.Shape)
	{
	case EGloamMove::Cut:
		if (bKnives) { return Place % 3 == 0 ? EGloamAct::CutA : Place % 3 == 1 ? EGloamAct::CutB : EGloamAct::CutC; }
		return bWright ? EGloamAct::KeySwing : Place % 2 == 0 ? EGloamAct::SwingA : EGloamAct::SwingB;
	case EGloamMove::Cone:  return bKnives ? EGloamAct::KnifeFan : EGloamAct::CastBoth;
	case EGloamMove::Jab:
	case EGloamMove::Lunge: return bKnives ? EGloamAct::CutC : EGloamAct::Thrust;
	case EGloamMove::Pull:  return EGloamAct::Hook;
	case EGloamMove::Slam:
	case EGloamMove::Spot:  return bKnives ? EGloamAct::CrossCut : EGloamAct::HeavySwing;
	case EGloamMove::Ring:  return bKnives ? EGloamAct::CrossCut : EGloamAct::Spin;
	case EGloamMove::Toss:  return EGloamAct::Throw;
	case EGloamMove::Shot:  return EGloamAct::Shoot;
	case EGloamMove::Fan:   return EGloamAct::Volley;
	default:                return EGloamAct::SwingA;
	}
}

bool UGloamForgeHand::GoesOff(EGloamSpell Spell)
{
	const AGloamWizard* Me = Hero();
	if (!bOwn || !Me || !RowFor(Spell))
	{
		return false;
	}
	const FGloamMove Move = Row.Move();                        // a copy: the echo comes when the next blow may have begun
	const float Reach = Caster->Numbers(Spell).Range;
	if (Move.Shape == EGloamMove::Shot || Move.Shape == EGloamMove::Fan || Move.Shape == EGloamMove::Toss)
	{
		ShootOwn(Move, GloamKitLib::ShotAim(Caster, 1900.f), Reach);
		return true;
	}
	const FVector Way = GloamKitLib::MeleeAim(Caster, Reach);
	const bool bLast = Row.IsLast();
	StrikeRow(Move, Way, Reach, bLast, false);
	if (bLast && Caster->RankOf(Spell) >= 10)
	{
		const TWeakObjectPtr<UGloamForgeHand> Weak(this);
		Caster->Later(GloamForgeHandLocal::EchoAfter, [Weak, Move, Way, Reach]()
		{
			if (UGloamForgeHand* Self = Weak.Get()) { Self->StrikeRow(Move, Way, Reach, false, true); }
		});
	}
	return true;
}

void UGloamForgeHand::StrikeRow(const FGloamMove& Move, const FVector& Way, float Reach, bool bLast, bool bEcho)
{
	using namespace GloamForgeHandLocal;
	AGloamWizard* Me = Hero();
	if (!Me || !Me->IsUp())
	{
		return;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const int32 Rank = Caster->RankOf(Basic);
	FGloamHit Hit = Caster->HitOf(Basic, bEcho ? EchoShare : 1.f);
	Hit.Origin = Feet;
	Hit.bStagger = bLast && Rank >= 5 && !bEcho;
	if (Class == EGloamHeroClass::Wickblade && !(bLast && Rank >= 5) && GloamKitLib::LensOf(Caster, Basic).Element == EGloamElement::Count)
	{
		Hit.Element = EGloamElement::Force;                     // as the Wick Cut has it: only the last one of a row sets things alight
	}
	const float Shove = bEcho ? 0.f : Row.Shove();
	Hit.PushSpeed = Shove != 0.f ? Shove / PushFade : bEcho ? 0.f : 60.f + 260.f * FMath::Clamp(Move.Seconds - 0.2f, 0.f, 0.8f);

	UGloamFx* Fx = UGloamFx::Get(Caster);
	const float Glow = bEcho ? 0.28f : FMath::Clamp(Move.Seconds * 0.35f, 0.1f, 0.2f);
	const FVector Air = Feet + FVector(0.0, 0.0, 70.0 + 12.0 * (Row.Place() % 3));
	TArray<AGloamCreature*> Victims;
	FVector Spot = Feet + Way * Reach * 0.6f;
	float Degrees = 0.f;
	switch (Move.Shape)
	{
	case EGloamMove::Cut:
	case EGloamMove::Cone:
		Degrees = GloamKitLib::ArcOf(Caster, Basic, FMath::Min(Move.Arc * (bEcho ? 1.f : Row.Wider()), 360.f));
		if (Fx)
		{
			const float Lean = Row.Place() % 2 == 0 ? 9.f : -9.f;
			Fx->Arc(Air, FRotator(0.f, Lean, 0.f).RotateVector(Way), Reach + 16.f, Degrees, Glow, Hit.Element);
			if (Move.Shape == EGloamMove::Cone) { Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), Air, Way, 16, 2.2f * Reach, 0.4f, 0.9f, GloamElementColour(Hit.Element)); }
		}
		GloamKitLib::SmashAround(Caster, Feet + Way * Reach * 0.55f, Reach * 0.55f);
		Victims = FoesInArc(Feet, Way, Reach, Degrees);
		StrikeAll(Victims, Hit);
		break;

	case EGloamMove::Jab:
	case EGloamMove::Lunge:
	case EGloamMove::Pull:
	{
		const FVector End = GloamKitLib::StopAtWall(Caster, Feet, Feet + Way * Reach);
		if (Fx)
		{
			Fx->Beam(Air + Way * 30.f, FVector(End.X, End.Y, Air.Z), Move.Shape == EGloamMove::Pull ? 10.f : 18.f, Glow, Hit.Element);
			Fx->Motes(EGloamMote::Glint, FVector(End.X, End.Y, Air.Z), Move.Shape == EGloamMove::Pull ? -Way : Way, 5, 260.f, 0.4f, 0.7f);
		}
		GloamKitLib::SmashAlong(Caster, Feet, End, LineWidth);
		Victims = GloamKitLib::FoesOnLine(Caster, Feet, End, LineWidth);
		StrikeAll(Victims, Hit);
		break;
	}

	case EGloamMove::Spot:
	case EGloamMove::Slam:
	case EGloamMove::Ring:
	{
		const float Area = GloamKitLib::AreaOf(Caster, Basic);
		const bool bSpot = Move.Shape == EGloamMove::Spot;
		const float Round = bSpot ? Move.Arc * Area : Reach;
		if (bSpot)
		{
			const AGloamCreature* Prey = GloamKitLib::Quarry(Caster, Reach, 30.f);
			Spot = Prey ? GloamKitLib::FeetOf(Prey) : Feet + Way * Reach * 0.8f;
		}
		else
		{
			Spot = Move.Shape == EGloamMove::Slam ? Feet + Way * 0.45f * Reach : Feet;
		}
		Spot = GloamKitLib::StopAtWall(Caster, Feet, Spot);
		if (Fx)
		{
			Fx->Ring(Spot, Round, Glow + 0.05f, Hit.Element);
			if (Move.Shape != EGloamMove::Ring)
			{
				Fx->Burst(Spot + FVector(0.0, 0.0, 30.0), Round, Hit.Element, bEcho ? 0.4f : 0.8f);
				Fx->Motes(EGloamMote::Dust, Spot, FVector::UpVector, bEcho ? 4 : 12, 260.f, 1.f, 1.4f);
			}
			else { Fx->Arc(Air, Way, Round, 360.f, Glow, Hit.Element); }
		}
		GloamKitLib::SmashAround(Caster, Spot, Round);
		Victims = FoesAround(Spot, Round);
		FGloamHit Own = Hit;
		Own.Origin = Spot;
		StrikeAll(Victims, Own);
		if (const float Back = bEcho ? 0.f : Row.Echoes(); Back > 0.f) { RingBack(Feet, Round, Hit, Back); }
		break;
	}
	default:
		break;
	}
	if (bEcho || !Me->IsUp())
	{
		return;
	}

	// A Spring Hammer also meets the hero's own machines.
	if (Row.MendsMachine() > 0.f)
	{
		if (UGloamWrightKit* Wright = Caster->FindKit<UGloamWrightKit>())
		{
			const TArray<AActor*> Met = Wright->Hammered(Feet, Way, Reach, Degrees > 0.f ? Degrees : 90.f, Row.MendsMachine());
			if (Met.Num() > 0 && LeapRest <= 0.f)
			{
				LeapRest = 0.9f;
				AActor* Thing = Met[0];
				const FVector From = GloamKitLib::FeetOf(Thing);
				const FVector To = GloamKitLib::Footing(Caster, From, From + Way * LeapLength);
				Thing->SetActorLocation(FVector(To.X, To.Y, Thing->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
				Ring(To, 170.f, Listed(LeapShare));
				if (Fx)
				{
					Fx->Beam(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(To), 14.f, 0.2f, EGloamElement::Volt);
					Fx->Motes(EGloamMote::Spark, UGloamSpellCaster::Raised(From), FVector::UpVector, 12, 380.f, 0.6f);
				}
			}
			if (Met.Num() > 0) { GloamKitLib::Say(this, EGloamCue::MaulHit, Feet, 1.4f); }
		}
	}

	Victims.RemoveAll([](const AGloamCreature* Each) { return !IsValid(Each); });
	if (Victims.Num() == 0)
	{
		return;
	}
	const FGloamSpellNumbers Numbers = Caster->Numbers(Basic);
	if (Class == EGloamHeroClass::Wickblade)
	{
		// The kit has already given the usual Flow for every hit. A blow of this row is worth a little more or less than that.
		const float Usual = GloamRules::SpellNumbers(Basic, FMath::Max(Rank, 1)).Mana;
		if (Usual < 0.f) { Caster->GainMana(-Usual * (Row.Gauge() - 1.f) * FMath::Min(Victims.Num(), MostPaid)); }
	}
	else if (Numbers.Mana < 0.f)
	{
		Caster->GainMana(-Numbers.Mana * FMath::Min(Victims.Num(), MostPaid));
	}
	const float Weight = FMath::Clamp((Move.Seconds - 0.25f) * 1.6f, 0.f, 1.f);
	GloamKitLib::Say(this, Class == EGloamHeroClass::Wickblade ? EGloamCue::KnifeCross : EGloamCue::MaulHit, Spot, (1.25f - 0.4f * Weight) * FMath::FRandRange(0.94f, 1.06f));
	Me->KickCamera(Way, 0.12f + 0.35f * Weight);
	if (Weight > 0.3f) { Me->HitStop(0.02f + 0.03f * Weight, nullptr); }
	GloamKitLib::Buzz(this, 0.18f + 0.3f * Weight, 0.05f + 0.06f * Weight);
}

// Shots in the hands of a class that has none, and everything that is thrown.
void UGloamForgeHand::ShootOwn(const FGloamMove& Move, const FVector& Way, float Reach)
{
	const AGloamWizard* Me = Hero();
	const bool bToss = Move.Shape == EGloamMove::Toss;
	const FGloamSpellNumbers Numbers = Caster->Numbers(Basic);
	FGloamBarbPlan Plan;
	Plan.From = GloamKitLib::Muzzle(Caster, Way);
	Plan.Speed = bToss ? 1300.f : 2200.f;
	Plan.Range = Reach;
	Plan.Pierce = bToss ? 99 : 0;
	Plan.FocusPerHit = Class == EGloamHeroClass::Wickblade ? 0.f : FMath::Max(-Numbers.Mana, 0.f);
	Plan.Hit = Caster->HitOf(Basic);
	Plan.Hit.PushSpeed = bToss ? 160.f : 60.f;
	if (bToss)
	{
		Plan.Width = GloamForgeHandLocal::ThrowWidth;
		Plan.Roll = 900.f;
		Plan.Size = 1.3f;
		Plan.bTrail = true;
	}
	DressBolt(Caster, Plan);
	if (bToss) { DressThrow(Plan); }
	const int32 Shots = FMath::Clamp(FMath::Max(Numbers.Count, 1), 1, 7);
	const float Apart = FMath::Min(10.f, 60.f / static_cast<float>(FMath::Max(Shots - 1, 1)));
	for (int32 Index = 0; Index < Shots; ++Index)
	{
		Plan.Direction = FRotator(0.f, (Index - 0.5f * (Shots - 1)) * Apart, 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Plan);
	}
	GloamKitLib::Say(this, bToss ? EGloamCue::HookThrow : Shots > 1 ? EGloamCue::BowVolley : EGloamCue::RivetShot, GloamKitLib::FeetOf(Me), FMath::FRandRange(0.95f, 1.08f));
	GloamKitLib::Buzz(this, 0.12f, 0.04f);
}

// ---------------------------------------------------------------- What a habit sets going

FGloamRowSeen UGloamForgeHand::SeenBy(const AGloamCreature& Foe) const
{
	FGloamRowSeen Out;
	Out.Key = Foe.GetUniqueID();
	Out.Health = Foe.HealthFraction();
	Out.bLarge = !GloamKitLib::IsCommon(&Foe);
	if (const AGloamWizard* Me = Hero())
	{
		const FVector Toward = (Me->GetActorLocation() - Foe.GetActorLocation()).GetSafeNormal2D();
		Out.Gap = FMath::Max(static_cast<float>(FVector::Dist2D(Me->GetActorLocation(), Foe.GetActorLocation())) - GloamKitLib::RadiusOf(&Foe) - GloamForgeHandLocal::HeroBody, 0.f);
		Out.bBehind = (Foe.GetActorForwardVector() | Toward) < -0.25;
		Out.Bearing = static_cast<float>(Toward.Rotation().Yaw);
	}
	return Out;
}

FGloamHit UGloamForgeHand::Listed(float Share)
{
	const TGuardValue<bool> Inside(bListed, true);
	return Caster->HitOf(Basic, Share);
}

void UGloamForgeHand::Ring(const FVector& At, float Reach, const FGloamHit& Hit)
{
	const FVector Spot = GloamKitLib::Flat(At);
	FGloamHit Own = Hit;
	Own.Origin = Spot;
	Soon(0.03f, [this, Spot, Reach, Own]()
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Burst(Spot + FVector(0.0, 0.0, 45.0), Reach, Own.Element, 0.6f);
			Fx->Cue(EGloamCue::BlastSmall, Spot);
			Fx->Ring(Spot, Reach, 0.2f, Own.Element);
			Fx->Motes(UGloamSpellCaster::MoteOf(Own.Element), Spot + FVector(0.0, 0.0, 40.0), FVector::UpVector, 8, 300.f, 0.8f, 0.8f, GloamElementColour(Own.Element));
		}
		Caster->StrikeCircle(Spot, Reach, Own);
	});
}

void UGloamForgeHand::RowDeeds(AGloamCreature* Victim, const TArray<FGloamRowDeed>& Deeds)
{
	UGloamFx* Fx = UGloamFx::Get(Caster);
	for (const FGloamRowDeed& Deed : Deeds)
	{
		switch (Deed.What)
		{
		case FGloamRowDeed::EWhat::RingAt:
			Ring(Victim->GetActorLocation(), Deed.Reach, Listed(Deed.Share));
			if (Fx) { Fx->Cue(EGloamCue::WispChime, Victim->GetActorLocation(), FMath::FRandRange(1.1f, 1.25f)); }
			break;
		case FGloamRowDeed::EWhat::RingHere:
			Ring(GloamKitLib::FeetOf(Hero()), Deed.Reach, Listed(Deed.Share));
			if (Fx) { Fx->Cue(EGloamCue::Bell, GloamKitLib::FeetOf(Hero()), 1.15f); }
			break;
		case FGloamRowDeed::EWhat::Turn:
			// It looks the other way for as long as its legs need to come round again.
			if (GloamKitLib::CanBeMoved(Victim) && GloamKitLib::IsCommon(Victim))
			{
				const FVector Off = (Victim->GetActorLocation() - Hero()->GetActorLocation()).GetSafeNormal2D();
				if (!Off.IsNearlyZero()) { Victim->SetActorRotation(FRotator(0.f, static_cast<float>(Off.Rotation().Yaw), 0.f)); }
			}
			if (Fx) { Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Victim->GetActorLocation()), FVector::UpVector, 10, 220.f, 0.9f, 1.f, FLinearColor(1.f, 0.55f, 0.3f)); }
			break;
		case FGloamRowDeed::EWhat::Shown:
			if (Fx) { Fx->Ring(GloamKitLib::FeetOf(Victim), GloamKitLib::RadiusOf(Victim) + 35.f, 0.3f, EGloamElement::Volt); }
			break;
		default:
			HabitDeed(Victim, Deed);
			break;
		}
	}
}

// ---------------------------------------------------------------- The harpoon's line

void UGloamForgeHand::HoldLine(AGloamCreature* Foe)
{
	const AGloamWizard* Me = Hero();
	if (!Me || !GloamKitLib::CanBeMoved(Foe))
	{
		return;
	}
	if (OnLine.Get() != Foe)
	{
		DropLine();
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			LineLook = Fx->Chain(Me->GetRootComponent(), Foe->GetRootComponent(), EGloamElement::Force, 0.f);
			Fx->Cue(EGloamCue::HarpoonHit, Foe->GetActorLocation(), 1.2f);
		}
	}
	OnLine = Foe;
	LineUntil = Clock + GloamFamilies::LineHolds;
}

void UGloamForgeHand::DropLine()
{
	if (LineLook != 0)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->EndPool(LineLook); }
		LineLook = 0;
	}
	OnLine.Reset();
	LineUntil = -100.f;
}

void UGloamForgeHand::JerkLine()
{
	AGloamCreature* Foe = OnLine.Get();
	if (!Foe || !Foe->IsUp() || LineUntil < Clock)
	{
		return;
	}
	const TWeakObjectPtr<AGloamCreature> Weak(Foe);
	// When the dodge is under way, so that it is pulled to where the hero goes.
	Soon(0.12f, [this, Weak]()
	{
		AGloamCreature* Prey = Weak.Get();
		const AGloamWizard* Me = Hero();
		if (!Prey || !Prey->IsUp() || !Me)
		{
			return;
		}
		FGloamHit Hit = Listed(GloamForgeHandLocal::JerkShare);
		Hit.Origin = GloamKitLib::FeetOf(Me);
		Hit.PushSpeed = -GloamForgeHandLocal::JerkLength / GloamForgeHandLocal::PushFade;
		Hit.bStagger = true;
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Beam(UGloamSpellCaster::Raised(Hit.Origin), UGloamSpellCaster::Raised(Prey->GetActorLocation()), 8.f, 0.18f, EGloamElement::Force);
			Fx->Cue(EGloamCue::HookThrow, Prey->GetActorLocation(), 0.9f);
		}
		Caster->Strike(Prey, Hit);
	});
	DropLine();
}

// The machines that a swing of the hero meets. Belongs to the kit, because only it knows them.
TArray<AActor*> UGloamWrightKit::Hammered(const FVector& Feet, const FVector& Way, float Reach, float Degrees, float Share)
{
	TArray<AActor*> Met;
	const double Least = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(Degrees, 10.f, 360.f) * 0.5));
	for (const FSlot& Each : Machines)
	{
		AActor* Thing = Each.Thing.Get();
		if (!IsWorking(Thing)) { continue; }
		const FVector Off = GloamKitLib::FeetOf(Thing) - Feet;
		if (Off.SizeSquared2D() > FMath::Square(Reach + 45.0) || (Off.SizeSquared2D() > 3600.0 && (Off.GetSafeNormal2D() | Way) < Least)) { continue; }
		MendThing(Thing, Share);
		Met.Add(Thing);
	}
	return Met;
}

FString UGloamForgeHand::Describe() const
{
	const FGloamKindRow* Kind = Row.Kind();
	return FString::Printf(TEXT("%s: blow %d of %.2f s, share %.2f, near %d, dark %d, dry %d, harm %.2f basic %.2f skill, taken %.2f, pace %.2f, haste %.2f"),
		Kind ? *Kind->Base.ToString() : TEXT("as before"), Row.Place(), Row.IsOn() ? Row.Seconds() : 0.f, Row.Share(), NearFoes, bDark ? 1 : 0, bDry ? 1 : 0,
		Gear.Harm(Now(), FGloamGearFoe(), EGloamWhen::Basic), Gear.Harm(Now(), FGloamGearFoe(), EGloamWhen::Skill), Gear.Taken(Now()), Gear.Pace(Now()), Gear.Haste(Now()));
}
