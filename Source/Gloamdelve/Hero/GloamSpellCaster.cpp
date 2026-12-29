#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamWeaponMatch.h"
#include "Rules/GloamSkillHits.h"
#include "Hero/GloamVigilKit.h"
#include "Rules/GloamElements.h"
#include "Gloamdelve.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

#include "Hero/GloamFlow4.h"
#include "Hero/GloamCrossHand.h"
#include "Hero/GloamPathSkills.h"
#include "Fx/GloamSparks.h"
#include "Hero/GloamPathsWizard.h"
#include "Hero/GloamForgeHand.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamLifeHand.h"
#include "Hero/GloamVowHand.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellActors.h"
#include "GloamController.h"
#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "World/GloamBookWatch.h"
#include "World/GloamTell.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GloamAssets.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeExit.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamHarbour.h"

namespace GloamCasterLocal
{
	constexpr float ShortestHold = 0.25f;     // a tap on a held skill still gives this much of it
	constexpr float SurgeAfter = 100.f;       // mana to spend for Deep Current
	constexpr float SurgeScale = 1.4f;
	constexpr float FireReach = 250.f;
	constexpr float TravelHeight = 75.f;      // over the 60 cm rim of the well; every other wall blocks at full height
	constexpr float PadReach = 600.f;        // where a ground spell lands on the pad without a target
	constexpr float PushFade = 0.18f;         // a push of speed v carries a foe v x this, see GloamCreature.cpp
	constexpr float TraceSeconds = 25.f;      // how long a given-out amount can be traced back to its skill
	constexpr float GuessSeconds = 3.f;       // and how long the last skill of the same element is taken for it
	constexpr float FateSeconds = 3.2f;       // a scorch and a little more
	constexpr float VigilReach = 700.f;       // Astronomer's Vigil looks this far for a second place to land

	struct FTiming
	{
		float Lead;                           // press to effect
		float Rest;                           // effect to the next cast
	};

	// Long enough to see the staff move, short enough to feel like the button did it.
	FTiming Timing(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::LampDart:     return { 0.08f, 0.07f };
		case EGloamSpell::GlassLance:   return { 0.14f, 0.13f };
		case EGloamSpell::TidalRing:    return { 0.15f, 0.14f };
		case EGloamSpell::VoltTether:   return { 0.10f, 0.13f };
		case EGloamSpell::StillPool:    return { 0.16f, 0.13f };
		case EGloamSpell::LensWard:     return { 0.05f, 0.12f };
		case EGloamSpell::Lodestar:     return { 0.22f, 0.16f };
		case EGloamSpell::LittleOrrery: return { 0.18f, 0.14f };
		default:                        return { 0.08f, 0.12f };
		}
	}

	// How the body shows a spell. Whole is longer than the cast, because the follow-through runs on while the next may start.
	struct FGesture
	{
		EGloamAct Act;
		float Whole;
	};

	FGesture Gesture(EGloamSpell Spell, bool bWalking)
	{
		switch (Spell)
		{
		case EGloamSpell::LampDart:     return { EGloamAct::CastOne, 0.36f };
		case EGloamSpell::GlassLance:   return { EGloamAct::Thrust, 0.52f };
		// The staff on the floor holds the legs, which would slide on the run.
		case EGloamSpell::TidalRing:    return { bWalking ? EGloamAct::CastBoth : EGloamAct::Slam, 0.58f };
		case EGloamSpell::VoltTether:   return { EGloamAct::Throw, 0.45f };
		case EGloamSpell::StillPool:    return { EGloamAct::Place, 0.55f };
		case EGloamSpell::LensWard:     return { EGloamAct::Guard, 0.45f };
		case EGloamSpell::Lodestar:     return { EGloamAct::CastUp, 0.72f };
		default:                        return { EGloamAct::CastBoth, 0.6f };
		}
	}

	// A place beside a spell that is walkable.
	FVector Beside(const UObject* Context, const FVector& At, float Degrees, float Distance)
	{
		FVector Spot = At + FRotator(0.f, Degrees, 0.f).Vector() * Distance;
		const AGloamGameMode* Mode = AGloamGameMode::Get(Context);
		if (Mode && Mode->IsFloorReady())
		{
			Spot = Mode->ClampToFloor(At, Spot);
		}
		return FVector(Spot.X, Spot.Y, 0.0);
	}

	template <typename T>
	T* Spawn(UWorld* World, const FVector& At, const FRotator& Facing = FRotator::ZeroRotator)
	{
		if (!World)
		{
			return nullptr;
		}
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		return World->SpawnActor<T>(T::StaticClass(), At, Facing, Params);
	}

	float RadiusOf(const AGloamCreature* Foe)
	{
		return Foe->GetCapsuleComponent() ? Foe->GetCapsuleComponent()->GetScaledCapsuleRadius() : 30.f;
	}

	void Say(const UObject* Context, EGloamCue Cue, const FVector& At, float Pitch = 1.f)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Context))
		{
			Fx->Cue(Cue, At, Pitch);
		}
	}

	// What a machine does by itself is no blow of the hero's hands.
	bool IsMachineWork(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::SpitterTurret:
		case EGloamSpell::ClockworkMice:
		case EGloamSpell::CoilPost:
		case EGloamSpell::WalkingEngine:
		case EGloamSpell::MagnetCrank:
		case EGloamSpell::GreatOrrery: return true;
		default:                       return false;
		}
	}

	void Buzz(const UObject* Context, float Strength, float Seconds)
	{
		if (AGloamController* Pad = AGloamController::Find(Context))
		{
			Pad->Rumble(Strength, Seconds);
		}
	}
}

UGloamSpellCaster::UGloamSpellCaster()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// ---------------------------------------------------------------- Whose blow it is

FGloamCredit::FGloamCredit(UGloamSpellCaster* InCaster, EGloamSpell Spell)
	: Caster(InCaster)
{
	if (InCaster)
	{
		const UGloamSpellCaster::FBy Old = InCaster->ByNow();
		Before = Old.Spell;
		DepthBefore = Old.Depth;
		bKnownBefore = Old.bKnown;
		UGloamSpellCaster::FBy Now;
		Now.Spell = Spell;
		Now.bKnown = true;
		InCaster->SetCredit(Now);
	}
}

FGloamCredit::FGloamCredit(UGloamSpellCaster* InCaster, const AActor* Thing)
	: Caster(InCaster)
{
	if (InCaster)
	{
		const UGloamSpellCaster::FBy Old = InCaster->ByNow();
		Before = Old.Spell;
		DepthBefore = Old.Depth;
		bKnownBefore = Old.bKnown;
		InCaster->SetCredit(InCaster->MakerOf(Thing));
	}
}

FGloamCredit::~FGloamCredit()
{
	if (UGloamSpellCaster* Who = Caster.Get())
	{
		UGloamSpellCaster::FBy Old;
		Old.Spell = Before;
		Old.Depth = DepthBefore;
		Old.bKnown = bKnownBefore;
		Who->SetCredit(Old);
	}
}

UGloamSpellCaster::FBy UGloamSpellCaster::ByNow() const
{
	FBy Out;
	Out.Spell = bCredited ? Credited : EGloamSpell::None;
	Out.Depth = ShatterDepth;
	Out.bKnown = bCredited;
	return Out;
}

void UGloamSpellCaster::SetCredit(const FBy& By)
{
	Credited = By.Spell;
	ShatterDepth = By.Depth;
	bCredited = By.bKnown;
}

UGloamSpellCaster::FBy UGloamSpellCaster::MakerOf(const AActor* Thing) const
{
	for (const FMade& Each : Made)
	{
		if (Each.Actor.Get() == Thing)
		{
			return Each.By;
		}
	}
	return FBy();
}

UGloamSpellCaster::FBy UGloamSpellCaster::Trace(const FGloamHit& Hit) const
{
	FBy Out;
	if ((!Kit && !SecondKit) || Hit.Amount <= 0.f)
	{
		return Out;                                            // the Wizard's own spells always say who they are
	}
	const FGiven* Likely = nullptr;
	for (const FGiven& Each : Given)
	{
		const float Age = Clock - Each.When;
		if (Each.Spell == EGloamSpell::None || Each.Element != Hit.Element || Age > GloamCasterLocal::TraceSeconds)
		{
			continue;
		}
		if (Each.Amount == Hit.Amount)
		{
			Out.Spell = Each.Spell;
			Out.bKnown = true;
			return Out;
		}
		if (Age < GloamCasterLocal::GuessSeconds && (!Likely || Each.When > Likely->When))
		{
			Likely = &Each;
		}
	}
	if (Likely)
	{
		Out.Spell = Likely->Spell;                             // a guess: good enough for a lens, not for a rule that counts blows
	}
	return Out;
}

FGloamHit UGloamSpellCaster::HitOf(EGloamSpell Spell, float Share) const
{
	const FGloamHit Hit = MakeHit(Spell, SpellDamage(Spell) * Share);
	for (FGiven& Each : Given)
	{
		if (Each.Spell == Spell && Each.Amount == Hit.Amount && Each.Element == Hit.Element)
		{
			Each.When = Clock;
			return Hit;
		}
	}
	FGiven& Slot = Given[GivenNext];
	GivenNext = (GivenNext + 1) % GivenRoom;
	Slot.Amount = Hit.Amount;
	Slot.Element = Hit.Element;
	Slot.Spell = Spell;
	Slot.When = Clock;
	return Hit;
}

AGloamWizard* UGloamKit::Hero() const
{
	return Caster ? Caster->GetWizard() : nullptr;
}

AGloamWizard* UGloamSpellCaster::GetWizard() const
{
	return Cast<AGloamWizard>(GetOwner());
}

FVector UGloamSpellCaster::Raised(const FVector& At)
{
	return FVector(At.X, At.Y, GloamCasterLocal::TravelHeight);
}

void UGloamSpellCaster::Tint(UStaticMeshComponent* Part, const FLinearColor& Colour, float Glow)
{
	if (!Part)
	{
		return;
	}
	for (int32 Index = 0; Index < Part->GetNumMaterials(); ++Index)
	{
		if (UMaterialInstanceDynamic* Mid = Part->CreateDynamicMaterialInstance(Index))
		{
			UGloamAssets::Paint(Mid, Colour, Glow);
		}
	}
}

EGloamMote UGloamSpellCaster::MoteOf(EGloamElement Element)
{
	return GloamElements::Primary(Element);
}

// ---------------------------------------------------------------- Class

void UGloamSpellCaster::SetHeroClass(EGloamHeroClass Which)
{
	if (!Paths)
	{
		Paths = NewObject<UGloamPathBook>(this);
		Paths->Setup(this);
	}
	ForgetTuned();                                             // the wizard comes here after every change of the hero
	if (!Powers4) { Powers4 = NewObject<UGloamPowers4>(this); Powers4->Setup(this); }
	Powers4->HeroChanged();
	if (!Forge) { Forge = NewObject<UGloamForgeHand>(this); Forge->Setup(this); }
	Forge->HeroChanged();
	const EGloamSpell First = GloamRules::Class(Which).Spells[0];
	BasicSpell = First != EGloamSpell::None ? First : EGloamSpell::LampDart;
	if (Which == ClassNow)
	{
		return;
	}
	Reset();
	ClassNow = Which;
	Kit = UGloamKit::Make(Which, this);                        // null for the Wizard; Make also sets it up
}

// ---------------------------------------------------------------- Numbers

int32 UGloamSpellCaster::RankOf(EGloamSpell Spell) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	return Hero && Spell != EGloamSpell::None ? Hero->RankOf(Spell) : 0;
}

EGloamSpell UGloamSpellCaster::SpellOnBit(int32 Bit) const
{
	if (Bit == FGloamIntent::BasicBit)
	{
		return BasicSpell;
	}
	const UGloamSecondHand* Other = Hand();
	const EGloamSpell Lent = Other ? Other->OnBit(Bit) : EGloamSpell::None;
	if (Lent != EGloamSpell::None)
	{
		return Lent;                                           // the second hand is up
	}
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	return Hero && Bit <= GloamConst::SpellButtons ? Hero->SpellOn(Bit - 1) : EGloamSpell::None;
}

FGloamSpellNumbers UGloamSpellCaster::Numbers(EGloamSpell Spell) const
{
	FGloamSpellNumbers Out = TunedOf(Spell).Numbers;
	Out.Radius *= SurgeSize;
	if (Forge) { Forge->Dress(Spell, Out); }
	return Out;
}

void UGloamSpellCaster::ForgetTuned()
{
	for (FTuned& Each : Tuned)
	{
		Each.bSet = false;
	}
}

const UGloamSpellCaster::FTuned& UGloamSpellCaster::TunedOf(EGloamSpell Spell) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (TunedFor.Get() != Hero)
	{
		for (FTuned& Each : Tuned)
		{
			Each.bSet = false;
		}
		TunedFor = Hero;
	}
	FTuned& One = Tuned[FMath::Clamp(GloamIndex(Spell), 0, GloamCount<EGloamSpell>() - 1)];
	if (!One.bSet)
	{
		const int32 Rank = FMath::Max(RankOf(Spell), 1);
		const FGloamSpellNumbers Plain = GloamRules::SpellNumbers(Spell, Rank);
		One.Effect = FGloamLensEffect();
		One.Numbers = Hero ? GloamRules::Tuned(Hero->Data(), Spell, Rank, &One.Effect) : Plain;
		if (Paths)
		{
			Paths->Shape(Spell, One.Numbers);
		}
		One.DamageShare = Plain.Damage > UE_KINDA_SMALL_NUMBER ? One.Numbers.Damage / Plain.Damage : 1.f;
		One.bSet = true;
	}
	return One;
}

const FGloamLensEffect& UGloamSpellCaster::LensOn(EGloamSpell Spell) const
{
	return TunedOf(Spell).Effect;
}

EGloamElement UGloamSpellCaster::ElementOf(EGloamSpell Spell) const
{
	const EGloamElement Ground = LensOn(Spell).Element;
	if (Ground != EGloamElement::Count) { return Ground; }
	using S = EGloamSpell;
	const bool bCombo = Spell == S::ArcKnife || Spell == S::ForgeBlow;
	if (!bCombo && Spell != S::SeedBurst && Spell != S::HoundCall) { return GloamRules::Spell(Spell).Element; }
	// This is called before the weapon increments the combo. Echoes reuse the current cadence.
	const UGloamVigilKit* Weapon = bCombo ? Cast<UGloamVigilKit>(KitOf(Spell)) : nullptr;
	return GloamRules::HitElement(Spell, RankOf(Spell), Ground, Weapon && Weapon->NextIsThird(IsEcho()));
}

bool UGloamSpellCaster::HasSet(EGloamSetPower Power) const
{
	const AGloamWizard* Wizard = GetWizard();
	return DebugSets.Contains(Power) || (Wizard && Wizard->SheetNow().Has(Power));
}

float UGloamSpellCaster::WalkShare() const
{
	const float Most = Paths ? Paths->WalkShare() : 1.f;
	if (!IsWindingUp())
	{
		return Most;
	}
	const UGloamKit* Whose = KitOf(Current);
	return FMath::Min(Most, Whose ? FMath::Clamp(Whose->WalkWhileCasting(Current), 0.f, 1.f) : (IsBasic(Current) ? GloamFeel::ShotWalk : GloamFeel::CastWalk));
}

bool UGloamSpellCaster::HasStone(EGloamKeystone Stone) const
{
	const AGloamWizard* Wizard = GetWizard();
	return DebugStones.Contains(Stone) || (Wizard && Wizard->SheetNow().Has(Stone));
}

float UGloamSpellCaster::StoneFactor(bool bForWard) const
{
	if (bForWard)
	{
		return 1.f;                                            // neither makes a ward stronger
	}
	const AGloamWizard* Wizard = GetWizard();
	float Factor = WardLeft > 0.f && WardRank >= 10 ? 1.2f : 1.f;
	Factor *= NightLeft > 0.f ? GloamFeel::NightScale : 1.f;
	if (Wizard && HasStone(EGloamKeystone::GlassMind) && (Wizard->Ward > 0.f || Wizard->HealthFraction() >= 0.999f))
	{
		Factor *= 1.35f;
	}
	return Factor;
}

bool UGloamSpellCaster::IsHeldDown(EGloamSpell Spell) const
{
	for (int32 Bit = 0; Bit <= GloamConst::SpellButtons && Spell != EGloamSpell::None; ++Bit)
	{
		if ((HeldNow & (1u << Bit)) != 0 && SpellOnBit(Bit) == Spell)
		{
			return true;
		}
	}
	return false;
}

void UGloamSpellCaster::ClearCooldown(EGloamSpell Spell)
{
	const int32 Index = GloamIndex(Spell);
	if (Index > 0 && Index < GloamCount<EGloamSpell>())
	{
		Left[Index] = 0.f;
		Total[Index] = 0.f;
		bWaived |= bInCast && Spell == Current;
	}
}

float UGloamSpellCaster::FullCooldown(EGloamSpell Spell) const
{
	const AGloamWizard* Wizard = GetWizard();
	const float Base = Numbers(Spell).Cooldown;
	if (!Wizard)
	{
		return Base;
	}
	const FGloamSheet& Sheet = Wizard->SheetNow();
	return IsBasic(Spell) ? Base / FMath::Max(Sheet.CastRate, 0.1f) : Base * Sheet.CooldownScale;
}

float UGloamSpellCaster::SpellDamage(EGloamSpell Spell) const
{
	const AGloamWizard* Wizard = GetWizard();
	if (!Wizard)
	{
		return 0.f;
	}
	const FGloamSheet& Sheet = Wizard->SheetNow();
	float Amount = GloamRules::SpellDamage(Sheet, Spell, FMath::Max(RankOf(Spell), 1)) * TunedOf(Spell).DamageShare;
	if (Spell == EGloamSpell::LensWard)
	{
		return Amount * StoneFactor(true);
	}
	const EGloamElement Own = GloamRules::Spell(Spell).Element;
	const EGloamElement Now = ElementOf(Spell);
	if (Now != Own)
	{
		Amount *= Sheet.ElementScale[GloamIndex(Now)] / FMath::Max(Sheet.ElementScale[GloamIndex(Own)], 0.01f);
	}
	Amount *= UGloamWizardPath::DamageShare(this, Spell);      // the charge of Homeward
	const UGloamSecondHand* Other = Hand();
	Amount *= (SecondKit ? SecondKit->DamageFactor(Spell) : 1.f) * (Other ? Other->LoadOf(Spell) : 1.f);
	Amount *= Forge ? Forge->BlowShare(Spell) : 1.f;
	return Amount * StoneFactor(false) * (Kit ? Kit->DamageFactor(Spell) * Kit->BuildFactor() : 1.f);
}

float UGloamSpellCaster::PowerDamage(float Multiple, EGloamElement Element) const
{
	const AGloamWizard* Wizard = GetWizard();
	if (!Wizard)
	{
		return 0.f;
	}
	const FGloamSheet& Sheet = Wizard->SheetNow();
	const float Bonus = StoneFactor(false) * (Kit ? Kit->DamageFactor(EGloamSpell::None) * Kit->BuildFactor() : 1.f)
		* (SecondKit ? SecondKit->DamageFactor(EGloamSpell::None) : 1.f);
	return Sheet.WeaponDamage * Multiple * Sheet.ElementScale[GloamIndex(Element)] * Bonus;
}

FGloamHit UGloamSpellCaster::MakeHit(EGloamSpell Spell, float Amount) const
{
	FGloamHit Hit;
	Hit.Amount = Amount;
	Hit.Element = ElementOf(Spell);
	if (IsBasic(Spell))
	{
		if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(this))
		{
			Hit.BasicHurt = GloamWeaponMatch::Profile(Hero->Worn(EGloamSlot::Weapon).Base);
		}
	}
	if (const AGloamWizard* Wizard = GetWizard())
	{
		Hit.Origin = Wizard->FloorPoint();
	}
	return Hit;
}

bool UGloamSpellCaster::HasPower(EGloamPower Power) const
{
	const AGloamWizard* Wizard = GetWizard();
	return DebugPowers.Has(Power) || (Wizard && Wizard->SheetNow().Has(Power));
}

float UGloamSpellCaster::PowerShare(EGloamPower Power) const
{
	if (!HasPower(Power))
	{
		return 1.f;
	}
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const float Worn = Hero ? GloamCraft::PowerShare(Hero->Data(), Power) : 0.f;
	if (DebugPowers.Has(Power))
	{
		return FMath::Max(Worn, 1.f);
	}
	return Worn > 0.f ? Worn : GloamHarbour::HungShare;         // the sheet has it and nothing worn does: it hangs in the museum
}

float UGloamSpellCaster::PowerSkill(EGloamPower Power) const
{
	return GloamCraft::SkillShare(PowerShare(Power));
}

int32 UGloamSpellCaster::PowerCount(EGloamPower Power, int32 Full) const
{
	return HasPower(Power) ? GloamCraft::HowMany(Full, PowerShare(Power)) : 0;
}

float UGloamSpellCaster::CooldownLeft(EGloamSpell Spell) const
{
	const int32 Index = GloamIndex(Spell);
	return Index > 0 && Index < GloamCount<EGloamSpell>() ? FMath::Max(Left[Index], 0.f) : 0.f;
}

float UGloamSpellCaster::CooldownFraction(EGloamSpell Spell) const
{
	const int32 Index = GloamIndex(Spell);
	const bool bKnown = Index > 0 && Index < GloamCount<EGloamSpell>();
	return bKnown && Total[Index] > 0.f ? FMath::Clamp(Left[Index] / Total[Index], 0.f, 1.f) : 0.f;
}

bool UGloamSpellCaster::CanAfford(EGloamSpell Spell) const
{
	const AGloamWizard* Wizard = GetWizard();
	return Wizard && (Wizard->bFreeMana || bSurge || (Kit && Kit->IsFree(Spell)) || Wizard->Mana + 0.01f >= Numbers(Spell).Mana);
}

bool UGloamSpellCaster::Ready(EGloamSpell Spell) const
{
	return Spell != EGloamSpell::None && RankOf(Spell) > 0 && Left[GloamIndex(Spell)] <= 0.f && CanAfford(Spell)
		&& !(Paths && Paths->IsBusy(Spell));
}

void UGloamSpellCaster::GainMana(float Amount)
{
	if (AGloamWizard* Wizard = GetWizard())
	{
		Wizard->GainMana(Amount);
	}
}

// ---------------------------------------------------------------- Casting

void UGloamSpellCaster::Press(int32 Bit)
{
	if (UGloamSecondHand* Other = Hand(); Other && Other->PressAgain(Bit))
	{
		return;                                                // a skill of the hidden hand waited for this
	}
	const EGloamSpell Spell = SpellOnBit(Bit);
	if (Spell == EGloamSpell::None || RankOf(Spell) <= 0)
	{
		return;
	}
	if (Spell == Channel)
	{
		return;                                                // it is running already
	}
	if (Paths && Paths->Press(Spell))
	{
		return;                                                // the second press of a path
	}
	GloamFlow4::Pressed(this, EGloamHand::Skill);
	// A press during a cast waits until it may break in, however slow the blow is.
	const float Wait = Current == EGloamSpell::None ? 0.f
		: (Spell == Current ? FMath::Max(Casting.End - Casting.Time, 0.f) : Casting.UntilOpen());
	const float Keep = GloamFeel::PressSeconds + Wait;
	const bool bTooEarly = !IsBasic(Spell) && Left[GloamIndex(Spell)] > Keep;
	const AGloamWizard* Payer = GetWizard();
	const bool bPaid = CanAfford(Spell)                        // or the gauge fills while the press is kept
		|| (Payer && GloamFlow4::NearlyPaid(Payer->Mana, Numbers(Spell).Mana, Payer->SheetNow().ManaPerSecond, Payer->GetMaxMana()));
	if (bTooEarly || !bPaid)
	{
		Refuse();
		return;
	}
	Memory.NoteSkill(Spell, Keep);
}

bool UGloamSpellCaster::MayStart(EGloamSpell Spell) const
{
	return Casting.Allows(Spell == Current ? EGloamWish::SameSkill : EGloamWish::OtherSkill);
}

void UGloamSpellCaster::EndCast()
{
	Current = EGloamSpell::None;
	Casting.Stop();
}

void UGloamSpellCaster::Refuse()
{
	GloamFlow4::Refused(this, EGloamHand::Skill);
	if (RefuseLeft > 0.f)
	{
		return;
	}
	RefuseLeft = 0.35f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->CueUi(EGloamCue::Denied);
	}
}

void UGloamSpellCaster::Interrupt()
{
	const EGloamSpell Dropped = IsWindingUp() ? Current : EGloamSpell::None;
	if (IsBasic(Dropped))
	{
		Left[GloamIndex(Dropped)] = 0.f;                       // the shot never left, so it is not paid for
	}
	EndCast();
	if (UGloamKit* Whose = Dropped != EGloamSpell::None ? KitOf(Dropped) : nullptr)
	{
		Whose->Interrupted(Dropped);
	}
	EndChannel();
}

// ---------------------------------------------------------------- Held skills

void UGloamSpellCaster::EndChannel()
{
	const EGloamSpell Done = Channel;
	if (Done == EGloamSpell::None)
	{
		return;
	}
	Channel = EGloamSpell::None;
	Total[GloamIndex(Done)] = FullCooldown(Done);
	Left[GloamIndex(Done)] = Total[GloamIndex(Done)];
	if (UGloamKit* Whose = KitOf(Done))
	{
		Whose->Interrupted(Done);
	}
	if (Paths)
	{
		Paths->Ended(Done);
	}
}

void UGloamSpellCaster::StepChannel(float DeltaTime)
{
	if (Channel == EGloamSpell::None)
	{
		return;
	}
	AGloamWizard* Wizard = GetWizard();
	ChannelTime += DeltaTime;
	const bool bLetGo = !IsHeldDown(Channel) && ChannelTime > GloamCasterLocal::ShortestHold;
	const bool bPath = Paths && Paths->IsHeld(Channel);
	if (bLetGo || !(bPath ? Paths->PayHold(DeltaTime) : Wizard->PayMana(Numbers(Channel).Mana * DeltaTime)))
	{
		EndChannel();
	}
	else if (bPath)
	{
		Paths->Hold(DeltaTime);
	}
}

void UGloamSpellCaster::ForceCast(EGloamSpell Spell)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard || !Wizard->IsUp() || (GloamRules::Spell(Spell).HeroClass != ClassNow && !IsLent(Spell)))
	{
		return;
	}
	Interrupt();
	Wizard->GainMana(Wizard->GetMaxMana());                    // so that it can pay
	ClearCooldown(Spell);
	Begin(Spell);
}

void UGloamSpellCaster::Step(float DeltaTime, uint32 Held, bool bMayCast)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard || !Wizard->IsUp())
	{
		return;
	}

	// The small negative remainder keeps a held button at its true rate at any frame rate.
	for (float& Each : Left)
	{
		Each = FMath::Max(Each - DeltaTime, -DeltaTime);
	}
	SinceCast += DeltaTime;
	SinceFight += DeltaTime;
	SinceHit += DeltaTime;
	KickRest -= DeltaTime;
	RumbleRest -= DeltaTime;
	NightLeft = FMath::Max(NightLeft - DeltaTime, 0.f);
	Clock += DeltaTime;
	if (Powers4) { Powers4->Step(DeltaTime); }
	if (Forge) { Forge->Step(DeltaTime); }
	RefuseLeft -= DeltaTime;
	if (UGloamSecondHand* Other = Hand()) { Held = Other->Sift(Held); }        // a button that was down when the hand turned starts nothing
	HeldNow = Held;
	if (Memory.WantsDodge())
	{
		Memory.Age(DeltaTime);                                 // a skill ages below, and not while a dodge or a rush holds it up
	}

	// Foes that the hero never touches can still fall to its animals or its fire, so all of them are watched.
	WatchLeft -= DeltaTime;
	if (WatchLeft <= 0.f)
	{
		WatchLeft = 0.5f;
		if (const AGloamGameMode* Mode = AGloamGameMode::Get(this))
		{
			for (const TWeakObjectPtr<AGloamFoe>& Each : Mode->GetFoes())
			{
				Watch(Each.Get());
			}
		}
		for (auto It = Burning.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value().Until < Clock)
			{
				It.RemoveCurrent();
			}
		}
		for (auto It = Fated.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || It.Value().Until < Clock)
			{
				It.RemoveCurrent();
			}
		}
	}

	// Deep Current is ready: water beads around the hand until it is used.
	if (bSurge)
	{
		SurgePulse -= DeltaTime;
		if (SurgePulse <= 0.f)
		{
			SurgePulse = 0.22f;
			Wizard->GlowHand(EGloamElement::Brine, 0.45f);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Bubble, Wizard->HandAt(), FVector::UpVector, 3, 60.f, 0.9f, 0.8f, GloamElementColour(EGloamElement::Brine));
			}
		}
	}

	if (WardLeft > 0.f)
	{
		WardLeft -= DeltaTime;
		if (WardLeft <= 0.f)
		{
			EndWard(false);
		}
	}

	if (LentLeft > 0.f)
	{
		LentLeft -= DeltaTime;
		if (LentLeft <= 0.f && WardLeft <= 0.f && Wizard->Ward <= LentAmount + 0.01f)
		{
			Wizard->DropWard();
		}
	}

	// Take the due ones out first, because running one may add more.
	TArray<FLater> Due;
	for (int32 Index = 0; Index < Laters.Num();)
	{
		Laters[Index].Left -= DeltaTime;
		if (Laters[Index].Left <= 0.f)
		{
			Due.Add(MoveTemp(Laters[Index]));
			Laters.RemoveAt(Index);
		}
		else
		{
			++Index;
		}
	}
	for (FLater& Each : Due)
	{
		if (Wizard->IsUp())
		{
			const FBy Before = ByNow();
			SetCredit(Each.By);
			Each.Do();
			SetCredit(Before);
		}
	}
	StepWaves(DeltaTime);
	StepChains(DeltaTime);
	StepChannel(DeltaTime);
	if (Paths && Wizard->IsUp())
	{
		Paths->Step(DeltaTime);
	}
	if (Kit && Wizard->IsUp())
	{
		Kit->Step(DeltaTime, Held);
	}
	if (SecondKit && Wizard->IsUp())
	{
		SecondKit->Step(DeltaTime, Held);
	}
	if (UGloamSecondHand* Other = Wizard->IsUp() ? Hand() : nullptr)
	{
		Other->Step(DeltaTime);
	}

	// A foe that bursts when it falls can take the hero with it, in the middle of the calls above.
	if (!bMayCast || !Wizard->IsUp())
	{
		return;
	}

	if (Current != EGloamSpell::None)
	{
		Casting.Time += DeltaTime;
		if (Casting.IsDue())
		{
			Casting.StruckAt = Casting.Time;
			if (!Release(Current))
			{
				Refuse();
				EndCast();
			}
			if (!Wizard->IsUp())
			{
				return;
			}
		}
		if (Casting.HasStruck() && Casting.Allows(EGloamWish::Walk) && !Wizard->Intent.Move.IsNearlyZero(0.05) && !Wizard->HoldsStill())
		{
			// Walking on ends the recovery. Arms may finish over moving legs; only the one act that holds the legs is cut.
			UGloamBody* Figure = Wizard->GetBody();
			if (Figure && Figure->Acting() == EGloamAct::Slam)
			{
				Figure->StopAct(0.15f);
			}
			if (!IsBasic(Current))
			{
				EndCast();
			}
		}
		if (Current != EGloamSpell::None && Casting.Time >= Casting.End)
		{
			EndCast();
		}
	}

	bool bStarted = false;
	const EGloamSpell Wanted = Memory.WantsSkill();
	if (Wanted != EGloamSpell::None)
	{
		if (MayStart(Wanted) && Ready(Wanted))
		{
			Memory.Forget();
			bStarted = Begin(Wanted);
		}
		else
		{
			Memory.Age(DeltaTime);
			if (Memory.WantsSkill() == EGloamSpell::None && !IsBasic(Wanted) && GloamFlow4::IsOn()) { Refuse(); }      // never without a word
		}
	}

	// Then whatever is held down, the basic attack last. While a held skill runs only a fresh press ends it, not a button
	// that happens to be down as well. A dodge that waits for the blow to land must not find a new cast in its way.
	// The basic attack goes on beside a held path.
	const bool bOnlyBasic = Channel != EGloamSpell::None && Paths && Paths->LetsRun(BasicSpell);
	if (bStarted || (Channel != EGloamSpell::None && !bOnlyBasic) || (Memory.WantsDodge() && Wizard->DodgesReady > 0))
	{
		return;
	}
	for (int32 Turn = 1; Turn <= GloamConst::SpellButtons + 1 && !bStarted; ++Turn)
	{
		const int32 Bit = Turn <= GloamConst::SpellButtons ? Turn : FGloamIntent::BasicBit;
		if ((Held & (1u << Bit)) != 0)
		{
			const EGloamSpell Spell = SpellOnBit(Bit);
			bStarted = (!bOnlyBasic || IsBasic(Spell)) && Ready(Spell) && MayStart(Spell) && Begin(Spell, true);
		}
	}
}

bool UGloamSpellCaster::Begin(EGloamSpell Spell, bool bQuiet)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard)
	{
		return false;
	}
	if (Spell == EGloamSpell::VoltTether && !TetherTarget(Numbers(Spell).Range))
	{
		if (!bQuiet)
		{
			Refuse();                                          // nothing in reach: keep the mana
		}
		return false;
	}

	if (!Paths || !Paths->LetsRun(Spell))
	{
		EndChannel();
	}
	const FGloamCredit Credit(this, Spell);
	UGloamSecondHand* Other = Hand();
	const float Rate = FMath::Max(Wizard->SheetNow().CastRate, 0.1f) * (Other ? Other->RateOf(Spell) : 1.f);
	Current = Spell;
	GloamFlow4::Acted(this, EGloamHand::Skill);
	SinceCast = 0.f;
	float RowLead = 0.12f;
	float RowWhole = 0.35f;
	if (Forge && Forge->Begins(Spell, RowLead, RowWhole))
	{
		Casting.Start(RowLead / Rate, RowWhole / Rate);
	}
	else if (UGloamKit* Whose = KitOf(Spell))
	{
		float Lead = 0.12f;
		float Whole = 0.35f;
		Casting.Start(Lead, Whole);
		Whose->Begin(Spell, Lead, Whole);                      // the kit moves the body itself
		Casting.Start(Lead / Rate, Whole / Rate);
	}
	else
	{
		GloamCasterLocal::FTiming Times = GloamCasterLocal::Timing(Spell);
		float Act = 1.f;                                       // the move of a spell fits itself to the clock
		UGloamPowers4::Pace(this, Spell, Times.Lead, Times.Rest, Act);
		Casting.Start(Times.Lead / Rate, (Times.Lead + Times.Rest) / Rate);
		WindUp(Spell);
	}
	if (Other)
	{
		Other->Began(Spell);
	}
	if (IsBasic(Spell))
	{
		const int32 Index = GloamIndex(Spell);
		Total[Index] = FullCooldown(Spell);
		Left[Index] = Total[Index] + FMath::Min(Left[Index], 0.f);
	}
	if (Casting.Lead <= 0.f)
	{
		Casting.StruckAt = 0.f;
		if (!Release(Spell))
		{
			EndCast();
			return false;
		}
	}
	return true;
}

void UGloamSpellCaster::WindUp(EGloamSpell Spell)
{
	if (Paths && Paths->LetsRun(Spell))
	{
		return;                                                // the arms hold the beam meanwhile
	}
	AGloamWizard* Wizard = GetWizard();
	const EGloamElement Element = ElementOf(Spell);
	const UGloamSecondHand* Other = Hand();
	const float Rate = FMath::Max(Wizard->SheetNow().CastRate, 0.1f) * (Other ? Other->RateOf(Spell) : 1.f);

	// The blow of the clip falls exactly when the spell goes off.
	const GloamCasterLocal::FGesture Move = GloamCasterLocal::Gesture(Spell, Wizard->GetVelocity().Size2D() > 60.0);
	const float Plain = FMath::Max(Move.Whole / Rate, Casting.Lead + 0.1f);
	const float Whole = Paths ? Paths->ActSeconds(Spell, Plain) : Plain;
	if (Wizard->GetBody())
	{
		Wizard->Perform(Move.Act, Whole, Casting.Lead / Whole);
	}
	else if (UGloamPuppet* Doll = Wizard->GetPuppet())
	{
		Doll->Play(EGloamPose::Cast, FMath::Max(Casting.End * 1.3f, 0.2f));
	}

	if (IsBasic(Spell))
	{
		return;                                                // it repeats too fast for a wind-up of its own
	}
	Wizard->GlowHand(Element, 0.55f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, Wizard->HandAt(), FVector::UpVector, 6, 70.f, 1.f, 0.7f, GloamElementColour(Element));
	}
}

bool UGloamSpellCaster::GoOff(EGloamSpell Spell)
{
	const FGloamCredit Credit(this, Spell);
	if (UGloamGuard* Guard = UGloamGuard::Get(this)) { Guard->SkillWentOff(Spell); }
	UGloamWizardPath::SpellOff(this, Spell);
	if (Paths && Paths->Takes(Spell))
	{
		return Paths->GoOff(Spell, Numbers(Spell), RankOf(Spell));
	}
	if (Forge && Forge->GoesOff(Spell)) { return true; }
	if (UGloamKit* Whose = KitOf(Spell))
	{
		return Whose->Cast(Spell, Numbers(Spell), RankOf(Spell));
	}
	switch (Spell)
	{
	case EGloamSpell::LampDart:     CastDart(); return true;
	case EGloamSpell::GlassLance:   CastLance(); return true;
	case EGloamSpell::TidalRing:    CastRing(); return true;
	case EGloamSpell::VoltTether:   return CastTether();
	case EGloamSpell::StillPool:    CastPool(); return true;
	case EGloamSpell::LensWard:     CastWard(); return true;
	case EGloamSpell::Lodestar:     CastLodestar(); return true;
	case EGloamSpell::LittleOrrery: CastOrrery(); return true;
	default:                        return false;
	}
}

bool UGloamSpellCaster::Release(EGloamSpell Spell)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard || !CanAfford(Spell))
	{
		return false;
	}
	if (!IsBasic(Spell) && GloamVowWorld::Stops(this, Spell)) { return false; }

	// Deep Current: this one is free and larger. Everything a spell measures is read while it goes off.
	const bool bFreeNow = !Kit && bSurge && !IsBasic(Spell) && Spell != EGloamSpell::Riptide;
	const bool bGift = Kit && Kit->IsFree(Spell);              // asked before the cast, because the cast uses it up
	UGloamSecondHand* Other = Hand();
	if (Other)
	{
		Other->Opens(Spell);
	}
	if (Powers4) { Powers4->SkillWentOff(Spell); }
	if (Forge) { Forge->WentOff(Spell); }
	{
		TGuardValue<float> Size(SurgeSize, bFreeNow ? GloamCasterLocal::SurgeScale : 1.f);
		TGuardValue<bool> Inside(bInCast, true);
		bWaived = false;
		GloamTell::SkillBegan(this, Spell);
		GloamFlow4::Acted(this, EGloamHand::Blow);
		const bool bWentOff = GoOff(Spell);
#if !UE_BUILD_SHIPPING
		static const bool bTraceCasts = FParse::Param(FCommandLine::Get(),TEXT("GloamTraceCasts"));
		if (bTraceCasts)
		{
			const UGloamHero* TracedHero=UGloamGameInstance::HeroOf(this);
			UE_LOG(LogGloam,Display,TEXT("CAST %s %s rank %d %s path %d"), *StaticEnum<EGloamHeroClass>()->GetNameStringByValue(GloamIndex(Wizard->HeroClass())),
				*StaticEnum<EGloamSpell>()->GetNameStringByValue(GloamIndex(Spell)), RankOf(Spell), bWentOff ? TEXT("released") : TEXT("missed"), TracedHero?TracedHero->PathOf(Spell):0);
		}
#endif
		if (Other)
		{
			Other->Closes(Spell, bWentOff, bFreeNow || bGift ? 0.f : Numbers(Spell).Mana);
		}
		if (!bWentOff)
		{
			GloamTell::SkillFailed(this, Spell);
			return false;
		}
		// Only a successful release can earn a set benefit. Free delayed echoes do not loop through Release.
		const auto Shorten = [this](EGloamSpell OtherSpell)
		{
			float& Wait = Left[GloamIndex(OtherSpell)];
			Wait = FMath::Max(0.f,Wait - 3.f);
		};
		switch (Spell)
		{
		case EGloamSpell::SoundingBell:
			if (HasSet(EGloamSetPower::MoonSound)) { Shorten(EGloamSpell::Moonwell); Shorten(EGloamSpell::DrowningSky); }
			break;
		case EGloamSpell::Quench:
			if (HasSet(EGloamSetPower::ColdAnvil)) { ClearCooldown(EGloamSpell::AnvilDrop); GainMana(12.f); }
			break;
		case EGloamSpell::SeedBurst:
			if (HasSet(EGloamSetPower::SeedBank)) { TimedWard(.10f,3.f); }
			break;
		case EGloamSpell::Thunderclap:
			if (HasSet(EGloamSetPower::SwiftCircuit)) { ClearCooldown(EGloamSpell::FlashLine); }
			break;
		case EGloamSpell::FlashLine:
			if (HasSet(EGloamSetPower::SwiftCircuit)) { Shorten(EGloamSpell::StaticVeil); }
			break;
		case EGloamSpell::LastRites:
		case EGloamSpell::FuneralPyre:
			if (HasSet(EGloamSetPower::PaleTithe)) { TimedWard(.14f,5.f); ClearCooldown(EGloamSpell::BoneChime); }
			break;
		default: break;
		}
		UGloamCrossHand::Released(this,Spell);
		GloamBook::SkillBegan(this, Spell);
		GloamLifeWorld::SkillWentOff(this, Spell);
		if (!IsBasic(Spell)) { GloamVowWorld::WentOff(this, Spell); }
	}
	if (UGloamSparks* Real = UGloamSparks::Get(Wizard))
	{
		Real->Cast(Wizard->HeroClass(), ElementOf(Spell), Wizard->HandAt(), Wizard->GetActorForwardVector(), Wizard->GetActorLocation(), IsBasic(Spell));
	}

	const FGloamLensEffect Lens = LensOn(Spell);
	if (Lens.Ward > 0.f)
	{
		LendWard(Lens.Ward);
	}
	if (Spell == EGloamSpell::Riptide)
	{
		// Paid for by the second while its button is down; see StepChannel. It cannot echo: nobody holds the echo's button.
		Channel = Spell;
		ChannelTime = 0.f;
		return true;
	}
	if (Paths && Paths->IsHeld(Spell))
	{
		// The same for a held path, which also rolls for its echoes by itself.
		Channel = Spell;
		ChannelTime = 0.f;
		bSurge = bSurge && !bFreeNow;
		return true;
	}
	if (Lens.EchoChance > 0.f && FMath::FRand() < Lens.EchoChance)
	{
		After(GloamFeel::EchoAfter, [this, Spell]() { EchoCast(Spell); });
	}

	const float Cost = bGift ? 0.f : Numbers(Spell).Mana;
	if (bFreeNow)
	{
		bSurge = false;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Ring(Wizard->FloorPoint(), 170.f, 0.3f, EGloamElement::Brine);
			Fx->Motes(EGloamMote::Splash, Wizard->FloorPoint(), FVector::UpVector, 16, 260.f, 0.6f);
		}
	}
	else
	{
		if (Cost <= 0.f || !GloamLifeWorld::IsFree(this, Spell)) { Wizard->PayMana(Cost); }
		if (!IsBasic(Spell) && HasStone(EGloamKeystone::DeepCurrent))
		{
			ManaSpent += FMath::Max(Cost, 0.f);
			if (ManaSpent >= GloamCasterLocal::SurgeAfter)
			{
				ManaSpent -= GloamCasterLocal::SurgeAfter;
				bSurge = !Kit;
				GloamCasterLocal::Say(this, EGloamCue::RingCast, Wizard->FloorPoint(), 1.5f);
			}
		}
	}
	if (!IsBasic(Spell) && !bWaived)                           // the interval of a basic attack runs since its wind-up
	{
		Total[GloamIndex(Spell)] = FullCooldown(Spell);
		Left[GloamIndex(Spell)] = Total[GloamIndex(Spell)];
	}
	return true;
}

// The same skill once more, for nothing. It goes through GoOff and never through Release, so an echo cannot echo.
void UGloamSpellCaster::EchoCast(EGloamSpell Spell)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard || !Wizard->IsUp() || (GloamRules::Spell(Spell).HeroClass != ClassNow && !IsLent(Spell)))
	{
		return;
	}
	const int32 Index = GloamIndex(Spell);
	const float LeftBefore = Left[Index];
	const float TotalBefore = Total[Index];
	const bool bWaivedBefore = bWaived;
	bool bDone = false;
	{
		TGuardValue<bool> Again(bEchoing, true);
		TGuardValue<bool> Inside(bInCast, true);
		bDone = GoOff(Spell);
	}
	Left[Index] = LeftBefore;
	Total[Index] = TotalBefore;
	bWaived = bWaivedBefore;
	if (UGloamFx* Fx = bDone ? UGloamFx::Get(this) : nullptr)
	{
		// Two thin rings one after the other, in the colour of the skill: it is seen to have come twice.
		const EGloamElement Element = ElementOf(Spell);
		Fx->Ring(Wizard->FloorPoint(), 95.f, 0.22f, Element);
		Fx->Ring(Wizard->FloorPoint(), 125.f, 0.4f, Element);
		Fx->Motes(EGloamMote::Glint, Wizard->HandAt(), FVector::UpVector, 7, 130.f, 1.f, 0.8f, GloamElementColour(Element));
		Wizard->GlowHand(Element, 0.7f);
	}
}

// A Guard lens. It never makes a stronger ward weaker, and it does not add up.
void UGloamSpellCaster::LendWard(float Share)
{
	TimedWard(Share, GloamFeel::WardSeconds);
}

void UGloamSpellCaster::TimedWard(float Share, float Seconds)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard || Seconds <= 0.f) { return; }
	const float Amount = Wizard->GetMaxHealth() * Share;
	if (Amount <= 0.f)
	{
		return;
	}
	// Do not shorten a stronger ward or leave it permanent when a weaker lens fires after it.
	if (LentLeft > 0.f && Wizard->Ward > Amount + 0.01f && LentAmount > Amount) { return; }
	LentLeft = Seconds;
	LentAmount = Amount;
	if (Wizard->Ward < Amount - 0.5f)
	{
		Wizard->RaiseWard(Amount);
	}
}

void UGloamSpellCaster::Reset()
{
	if (Kit)
	{
		Kit->Reset();
	}
	if (SecondKit)
	{
		SecondKit->Reset();
	}
	if (UGloamSecondHand* Other = Hand())
	{
		Other->Reset();
	}
	Channel = EGloamSpell::None;
	if (Paths)
	{
		Paths->Reset();
	}
	if (Powers4) { Powers4->Reset(); }
	if (Forge) { Forge->Reset(); }
	Burning.Reset();
	Fated.Reset();
	BurstsDue = 0;
	NightLeft = 0.f;
	LentLeft = 0.f;
	SinceHit = 10.f;
	bSurge = false;
	ManaSpent = 0.f;
	SinceFight = 10.f;
	Laters.Reset();
	Waves.Reset();
	Chains.Reset();
	const TArray<FMade> Old = MoveTemp(Made);
	Made.Reset();
	for (const FMade& Each : Old)
	{
		if (AActor* Actor = Each.Actor.Get())
		{
			Actor->Destroy();
		}
	}
	Orrery.Reset();
	for (int32 Index = 0; Index < GloamCount<EGloamSpell>(); ++Index)
	{
		Left[Index] = 0.f;
		Total[Index] = 0.f;
	}
	EndCast();
	Memory.Forget();
	WardLeft = 0.f;
	WardRank = 0;
	DartCount = 0;
	if (AGloamWizard* Wizard = GetWizard())
	{
		Wizard->DropWard();
	}
}

void UGloamSpellCaster::After(float Seconds, TFunction<void()> Do)
{
	FLater& Each = Laters.AddDefaulted_GetRef();
	Each.Left = Seconds;
	Each.Do = MoveTemp(Do);
	Each.By = ByNow();
}

void UGloamSpellCaster::Remember(AActor* Actor)
{
	Made.RemoveAllSwap([](const FMade& Each) { return !Each.Actor.IsValid(); });
	if (Actor)
	{
		FMade& One = Made.AddDefaulted_GetRef();
		One.Actor = Actor;
		One.By = ByNow();
	}
}

// ---------------------------------------------------------------- Damage

void UGloamSpellCaster::Gather(const FVector& Centre, float Radius, TArray<AGloamCreature*>& Out) const
{
	Out.Reset();
	const UWorld* World = GetWorld();
	if (!World || GloamFlow4::Gather(World, Centre, Radius, Out))
	{
		return;
	}
	for (TActorIterator<AGloamCreature> It(World); It; ++It)
	{
		AGloamCreature* Each = *It;
		if (GloamSides::IsFoe(Each) && Each->IsUp()
			&& FVector::Dist2D(Each->GetActorLocation(), Centre) <= Radius + GloamCasterLocal::RadiusOf(Each))
		{
			Out.Add(Each);
		}
	}
}

bool UGloamSpellCaster::CanSee(const FVector& From, const AGloamCreature* Foe) const
{
	const UWorld* World = GetWorld();
	if (!World || !Foe)
	{
		return false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamSpellSight), false, GetOwner());
	Params.AddIgnoredActor(Foe);
	FHitResult Block;
	return !World->LineTraceSingleByChannel(Block, Raised(From), Raised(Foe->GetActorLocation()), ECC_Visibility, Params)
		|| Block.bStartPenetrating;                            // a pool laid over a prop still works
}

float UGloamSpellCaster::Strike(AGloamCreature* Victim, FGloamHit Hit, bool bForceCrit)
{
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard || !IsValid(Victim) || !Victim->IsUp())
	{
		return 0.f;
	}
	const FBy By = bCredited ? ByNow() : Trace(Hit);
	const FGloamLensEffect Lens = By.Spell != EGloamSpell::None ? LensOn(By.Spell) : FGloamLensEffect();
	const FGloamSheet& Sheet = Wizard->SheetNow();
	Hit.Amount *= Wizard->DealtScale();
	if (Hit.BasicHurt != EGloamHurt::Count)
	{
		if (const AGloamFoe* Mark = ::Cast<AGloamFoe>(Victim))
		{
			const EGloamHide Hide = GloamArmoury::HideOf(Mark->GetKind());
			const float Scale = GloamWeaponMatch::Scale(Hit, IsBasic(By.Spell), By.bKnown, By.Depth + HitDepth, Hide);
#if !UE_BUILD_SHIPPING
			static const bool bTraceMatches = FParse::Param(FCommandLine::Get(), TEXT("GloamTraceWeapons"));
			if (bTraceMatches)
			{
				UE_LOG(LogGloam, Display, TEXT("WEAPON %s %s on %s %s basic %d direct %d scale %.3f in %.5f out %.5f"),
					*StaticEnum<EGloamHeroClass>()->GetNameStringByValue(GloamIndex(Wizard->HeroClass())), GloamWeaponMatch::Name(Hit.BasicHurt),
					*StaticEnum<EGloamFoeKind>()->GetNameStringByValue(GloamIndex(Mark->GetKind())), GloamWeaponMatch::Name(Hide),
					IsBasic(By.Spell), By.bKnown && By.Depth == 0 && HitDepth == 0 && Hit.bStatus, Scale, Hit.Amount, Hit.Amount * Scale);
			}
#endif
			Hit.Amount *= Scale;
		}
	}
	UGloamSecondHand* Other = Hand();
	if (Other) { bForceCrit |= Other->Sharpen(*Victim, Hit, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None); }
	Hit.bCrit = bForceCrit || FMath::FRand() < Sheet.CritChance;
	if (Hit.bCrit)
	{
		Hit.Amount *= 1.f + Sheet.CritDamage;
	}
	if (UGloamGuard* Guard = UGloamGuard::Get(this)) { Hit.Amount *= Guard->AnswerFor(By.Spell, Hit, *Victim); }
	Hit.Amount *= UGloamWizardPath::StrikeShare(this, *Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None);
	if (Kit) { Hit.Amount *= Kit->HarmFactor(Victim, By.Spell); }
	if (SecondKit) { Hit.Amount *= SecondKit->HarmFactor(Victim, By.Spell); }
	if (Powers4) { Hit.Amount *= Powers4->StrikeShare(*Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit); }
	Hit.Amount *= UGloamCrossHand::StrikeShare(this, *Victim);
	Hit.Amount *= GloamLifeWorld::Strike(this, *Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit);
	if (Forge) { Hit.Amount *= Forge->StrikeShare(*Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit); }
	const bool bHeavy = Hit.bStagger || FMath::Abs(Hit.PushSpeed) >= GloamFeel::HeavyPush;
	if (Lens.Gather > 0.f && By.Depth == 0)
	{
		// Every hit knows its middle. Pools and other things that beat pull a little each time.
		const float Share = !Hit.bStatus || By.Spell == EGloamSpell::StillPool ? GloamFeel::GatherTick : 1.f;
		Hit.PushSpeed -= Lens.Gather * Share / GloamCasterLocal::PushFade;
	}

	Watch(Victim);
	NoteFight();
	if (Hit.Element == EGloamElement::Ember && Hit.bStatus && Hit.Amount > 0.f)
	{
		if (HasStone(EGloamKeystone::Everburning))
		{
			FBurn& Burn = Burning.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Victim));
			Burn.Raw = Burn.Until > Clock ? FMath::Max(Burn.Raw, Hit.Amount) : Hit.Amount;
			Burn.Until = Clock + 3.f;                          // as long as a scorch
		}
		if (Lens.Shatter > 0.f)
		{
			FFate& Fate = Fated.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Victim));     // the scorch may finish it
			Fate.By = By;
			Fate.Until = Clock + GloamCasterLocal::FateSeconds;
		}
	}
	if (UGloamFx* Fx = Hit.bStatus && Hit.Amount > 0.f ? UGloamFx::Get(this) : nullptr)
	{
		const FVector Out = (Victim->GetActorLocation() - Hit.Origin).GetSafeNormal2D() + FVector(0.0, 0.0, 0.45);
		Fx->Motes(MoteOf(Hit.Element), Victim->GetActorLocation(), Out, Hit.bCrit ? 12 : 5, Hit.bCrit ? 340.f : 220.f, 0.55f,
			Hit.bCrit ? 1.15f : 0.8f, GloamElementColour(Hit.Element));
	}

	const float Before = Victim->GetHealth();
	float Dealt = 0.f;
	{
		// FoeFell runs inside TakeHit and asks these two whose blow it was.
		TGuardValue<TWeakObjectPtr<AGloamCreature>> Whom(Felling, TWeakObjectPtr<AGloamCreature>(Victim));
		TGuardValue<FBy> Whose(FellingBy, By);
		Dealt = Victim->TakeHit(Hit, Wizard);
	}
	if (Dealt <= 0.f)
	{
		return Dealt;
	}
	SinceHit = 0.f;
	if (Powers4) { Powers4->Struck(Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit); }
	UGloamCrossHand::Struck(this, Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit);
	GloamLifeWorld::Struck(this, Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit);
	if (Forge) { Forge->Struck(Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None, Hit); }
	if (By.bKnown) { GloamBook::Struck(this, Victim, By.Spell, BlowNow(), Hit.Origin); }
	if (By.Depth == 0) { GloamTell::SkillStruck(this, By.Spell, Victim); }      // not what the burst of a lens reached
	if (Lens.Leech > 0.f)
	{
		Wizard->Heal(FMath::Min(Dealt, Before) * Lens.Leech);  // not for what goes past the last point of health
	}
	if (Hit.bStatus && IsValid(Victim))
	{
		Feel(Victim, Hit, Dealt / FMath::Max(Victim->GetMaxHealth(), 1.f), bHeavy, By.Spell);
	}

	// Landed may strike again (a ring on every fifth hit), and that one may as well. The depth stops it for good.
	if (Kit && HitDepth < 4 && IsValid(Victim))
	{
		TGuardValue<int32> Deeper(HitDepth, HitDepth + 1);
		Kit->Landed(Victim, Hit, Dealt);
		if (Kit && IsValid(Victim))
		{
			// None when the skill is only a guess, or when it is the burst of a lens and not the skill itself.
			Kit->Struck(Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None);
		}
	}
	if (SecondKit && HitDepth < 4 && IsValid(Victim))
	{
		TGuardValue<int32> Deeper(HitDepth, HitDepth + 1);
		SecondKit->Landed(Victim, Hit, Dealt);
		if (SecondKit && IsValid(Victim))
		{
			SecondKit->Struck(Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None);
		}
	}
	UGloamWizardPath::Struck(this, Victim, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None);
	if (Other && HitDepth < 4 && IsValid(Victim))
	{
		TGuardValue<int32> Deeper(HitDepth, HitDepth + 1);
		Other->Struck(*Victim, Hit, By.bKnown && By.Depth == 0 ? By.Spell : EGloamSpell::None);
	}
	return Dealt;
}

uint64 UGloamSpellCaster::BlowNow() const
{
	return WaveBlow != 0 ? WaveBlow : GFrameCounter;           // everything struck in one frame counts as one blow
}

void UGloamSpellCaster::Feel(AGloamCreature* Victim, const FGloamHit& Hit, float Share, bool bHeavy, EGloamSpell Which)
{
	const AGloamFoe* Foe = Cast<AGloamFoe>(Victim);
	const bool bGreat = Foe && !Foe->IsUp() && (Foe->IsElite() || Foe->IsBoss());
	if (GloamImpact::Landed(*GetWizard(), *Victim, Hit, Share, bHeavy, bGreat, !GloamCasterLocal::IsMachineWork(Which)))
	{
		return;
	}
	if (!Hit.bCrit && !bHeavy && !bGreat)
	{
		return;                                                // most blows are light; if all of them shook nothing would
	}
	AGloamWizard* Wizard = GetWizard();
	const float Weight = GloamFeel::WeightOf(Share, Hit.bCrit, bHeavy, bGreat);
	const bool bOwnHands = !GloamCasterLocal::IsMachineWork(Which);
	if (bOwnHands)
	{
		Wizard->HitStop(bGreat ? GloamFeel::StopGreat : GloamFeel::StopHeavy, Victim);
	}
	if (bOwnHands && (KickRest <= 0.f || bGreat))
	{
		KickRest = GloamFeel::KickEvery;
		Wizard->KickCamera(Victim->GetActorLocation() - Wizard->GetActorLocation(), Weight);
	}
	if (RumbleRest <= 0.f || bGreat)
	{
		RumbleRest = GloamFeel::RumbleEvery;
		GloamCasterLocal::Buzz(this, 0.15f + 0.75f * Weight, 0.06f + 0.16f * Weight);
	}
}

// The Shatter lens: a foe that fell to the skill goes off where it stood.
void UGloamSpellCaster::Burst(const FVector& At, const FBy& By, float Multiple)
{
	BurstsDue = FMath::Max(BurstsDue - 1, 0);
	const FBy Before = ByNow();
	FBy Mine = By;
	Mine.Depth = By.Depth + 1;
	Mine.bKnown = true;
	SetCredit(Mine);
	FGloamHit Hit;
	Hit.Element = ElementOf(By.Spell);
	Hit.Amount = PowerDamage(Multiple, Hit.Element);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Raised(At), GloamFeel::ShatterReach, Hit.Element, 0.8f);
		Fx->Motes(EGloamMote::Splinter, Raised(At), FVector::UpVector, 16, 460.f, 1.f, 1.f, GloamElementColour(Hit.Element));
		Fx->Scar(At, GloamFeel::ShatterReach * 0.6f, Hit.Element);
		Fx->Cue(EGloamCue::WardBreak, At, FMath::FRandRange(1.25f, 1.45f));
	}
	StrikeCircle(At, GloamFeel::ShatterReach, Hit);
	SetCredit(Before);
}

// Kelp King's Court. A step later, because this is asked in the middle of the blow that hurt the hero.
void UGloamSpellCaster::AnswerKelp(AActor* Causer, float Amount, EGloamElement Element, bool bLoud)
{
	if (Powers4 && Amount > 0.f) { Powers4->HurtBy(Causer, bLoud); }
	if (Forge && Amount > 0.f) { Forge->HurtBy(bLoud); }
	if (Element == EGloamElement::Force || Amount <= 0.f || !HasSet(EGloamSetPower::KelpKing))
	{
		return;
	}
	TWeakObjectPtr<AGloamCreature> Whom(Cast<AGloamCreature>(Causer));
	if (!GloamSides::IsFoe(Whom.Get()))
	{
		return;
	}
	After(0.f, [this, Whom, Amount, Element, bLoud]()
	{
		AGloamCreature* Foe = Whom.Get();
		if (!Foe || !Foe->IsUp())
		{
			return;
		}
		if (UGloamFx* Fx = bLoud ? UGloamFx::Get(this) : nullptr)
		{
			Fx->Beam(Raised(GetWizard()->GetActorLocation()), Raised(Foe->GetActorLocation()), 8.f, 0.2f, Element);
			Fx->Motes(EGloamMote::Leaf, Raised(Foe->GetActorLocation()), FVector::UpVector, 5, 220.f, 0.8f, 0.8f);
		}
		Watch(Foe);
		FGloamHit Hit;
		Hit.Amount = Amount * GloamFeel::KelpShare;
		Hit.Element = Element;
		Hit.Origin = GetWizard()->GetActorLocation();
		Hit.bStatus = false;                                   // a share given back, not a blow: no status and no crit
		Foe->TakeHit(Hit, GetWizard());
	});
}

void UGloamSpellCaster::Watch(AGloamCreature* Who)
{
	if (IsValid(Who) && Who->IsUp() && GloamSides::IsFoe(Who) && !Who->OnFallen.IsBoundToObject(this))
	{
		Who->OnFallen.AddUObject(this, &UGloamSpellCaster::FoeFell);
	}
}

void UGloamSpellCaster::FoeFell(AGloamCreature* Who, AActor* Causer)
{
	const AGloamWizard* Wizard = GetWizard();
	const AGloamCreature* By = Cast<AGloamCreature>(Causer);
	if (!Wizard || !Wizard->IsUp() || !Who || !GloamSides::IsHeroSide(By))
	{
		return;
	}
	FBurn Burn;
	if (Burning.RemoveAndCopyValue(TWeakObjectPtr<AGloamCreature>(Who), Burn) && Burn.Until >= Clock && HasStone(EGloamKeystone::Everburning))
	{
		// A moment later: this runs in the middle of the hit that felled the foe.
		const FVector From = Who->GetActorLocation();
		const float Raw = Burn.Raw;
		After(0.12f, [this, From, Raw]() { SpreadFire(From, Raw); });
	}

	// Whose blow was it: the strike that runs right now, or an older one whose scorch did it.
	FBy Mine;
	FFate Fate;
	const bool bFated = Fated.RemoveAndCopyValue(TWeakObjectPtr<AGloamCreature>(Who), Fate) && Fate.Until >= Clock;
	if (Felling.Get() == Who)
	{
		Mine = FellingBy;
	}
	else if (bFated)
	{
		Mine = Fate.By;
	}
	else
	{
		Mine = ByNow();                                        // a kit that hurt it without Strike, but inside its own skill
	}
	if (Mine.Spell != EGloamSpell::None && Mine.Depth < GloamFeel::ShatterDeep && BurstsDue < GloamFeel::ShatterMost)
	{
		const float Multiple = LensOn(Mine.Spell).Shatter;
		if (Multiple > 0.f)
		{
			++BurstsDue;
			const FVector At(Who->GetActorLocation().X, Who->GetActorLocation().Y, 0.0);
			After(0.1f, [this, At, Mine, Multiple]() { Burst(At, Mine, Multiple); });
		}
	}

	if (HasSet(EGloamSetPower::NightWatch) && Wizard->HealthFraction() >= 0.999f)
	{
		if (NightLeft <= 0.f)
		{
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(Wizard->FloorPoint(), 150.f, 0.35f, EGloamElement::Ember);
				Fx->Motes(EGloamMote::Ember, Wizard->FloorPoint(), FVector::UpVector, 14, 260.f, 0.35f, 0.9f);
			}
		}
		NightLeft = GloamFeel::NightSeconds;
	}
	if (Powers4) { Powers4->FoeFell(Who, Mine.Spell); }
	if (Forge) { Forge->FoeFell(Who, Mine.Spell); }
	if (Kit)
	{
		Kit->FoeFell(Who);
	}
	if (SecondKit) { SecondKit->FoeFell(Who); }
}

void UGloamSpellCaster::SpreadFire(const FVector& From, float Raw)
{
	const FGloamCredit Nobody(this, EGloamSpell::None);        // the fire is the keystone's, not the skill's
	TArray<AGloamCreature*> Found;
	Gather(From, GloamCasterLocal::FireReach, Found);
	Found.RemoveAll([this, &From](const AGloamCreature* Each) { return Each->IsScorched() || !CanSee(From, Each); });
	UGloamFx* Fx = UGloamFx::Get(this);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each))
		{
			continue;
		}
		// Half as hot each time, so a crowd burns down in a wave and does not feed on itself.
		FGloamHit Hit;
		Hit.Amount = Raw * 0.5f;
		Hit.Element = EGloamElement::Ember;
		Hit.Origin = From;
		if (Fx)
		{
			Fx->Beam(Raised(From), Raised(Each->GetActorLocation()), 9.f, 0.2f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Ember, Raised(From), (Each->GetActorLocation() - From).GetSafeNormal2D(), 8, 520.f, 0.2f);
		}
		Strike(Each, Hit);
	}
}

int32 UGloamSpellCaster::Smash(const FVector& Centre, float Radius) const
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	return Mode && Mode->IsFloorReady() ? Mode->SmashCircle(Centre, Radius, GetOwner()) : 0;
}

void UGloamSpellCaster::Bolt(const FVector& From, const FVector& To, float Width, EGloamElement Element) const
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx)
	{
		return;
	}
	const FVector Along = To - From;
	const FVector Side = FVector::CrossProduct(Along.GetSafeNormal(), FVector::UpVector);
	const float Bend = FMath::Min(static_cast<float>(Along.Size()) * 0.12f, 60.f);
	const FVector Knee = From + Along * FMath::FRandRange(0.35f, 0.65f)
		+ Side * FMath::FRandRange(-Bend, Bend) + FVector(0.0, 0.0, FMath::FRandRange(-0.3f, 0.6f) * Bend);
	const FLinearColor Colour = GloamElementColour(Element);
	Fx->Beam(From, Knee, Width, 0.17f, Element);
	Fx->Beam(Knee, To, Width, 0.17f, Element);
	Fx->Motes(EGloamMote::Spark, Knee, FVector::UpVector, 4, 200.f, 1.f, 0.7f, Colour);
	Fx->Motes(EGloamMote::Spark, To, -Along.GetSafeNormal() + FVector(0.0, 0.0, 0.5), 10, 380.f, 0.7f, 0.9f, Colour);
}

TArray<AGloamCreature*> UGloamSpellCaster::StrikeCircle(const FVector& Centre, float Radius, const FGloamHit& Hit,
	const AGloamCreature* Skip, float CritInside)
{
	Smash(Centre, Radius);
	TArray<AGloamCreature*> Found;
	Gather(Centre, Radius, Found);
	Found.RemoveAll([this, &Centre, Skip](const AGloamCreature* Each) { return Each == Skip || !CanSee(Centre, Each); });

	FGloamHit Own = Hit;
	Own.Origin = Centre;
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each))
		{
			continue;
		}
		const float Gap = static_cast<float>(FVector::Dist2D(Each->GetActorLocation(), Centre)) - GloamCasterLocal::RadiusOf(Each);
		Strike(Each, Own, CritInside > 0.f && Gap <= CritInside);
	}
	return Found;
}

void UGloamSpellCaster::Jolt(AGloamCreature* Victim)
{
	// TakeHit lets a hit of zero through, so that it carries only its status.
	if (IsValid(Victim) && Victim->IsUp())
	{
		FGloamHit Hit;
		Hit.Element = EGloamElement::Volt;
		Hit.Origin = Victim->GetActorLocation();
		Victim->TakeHit(Hit, GetWizard());
	}
}

// ---------------------------------------------------------------- Lamp Dart

void UGloamSpellCaster::LaunchDart(const FGloamDartPlan& Plan)
{
	if (AGloamDart* Dart = GloamCasterLocal::Spawn<AGloamDart>(GetWorld(), Raised(Plan.From), Plan.Direction.Rotation()))
	{
		Dart->Launch(this, Plan);
		Remember(Dart);
	}
}

void UGloamSpellCaster::CastDart()
{
	AGloamWizard* Wizard = GetWizard();
	const FGloamSpellNumbers Info = Numbers(EGloamSpell::LampDart);
	const int32 Rank = RankOf(EGloamSpell::LampDart);
	const bool bSplit = HasPower(EGloamPower::SplitWick);
	const float Wick = PowerShare(EGloamPower::SplitWick);
	const FVector Feet = Wizard->FloorPoint();

	FVector Direction = Wizard->GetAim();
	const AActor* Target = Wizard->GetAimTarget();
	if (Target && Wizard->UsingPad())
	{
		// Help the pad with moving foes: throw at where the foe will be, by the share the player chose.
		const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
		const float Help = Game ? FMath::Clamp(Game->GetOptions().AimAssist, 0.f, 1.f) : 1.f;
		const FVector Gap = Target->GetActorLocation() - Feet;
		const float Flight = static_cast<float>(Gap.Size2D()) / 1600.f;
		const FVector Ahead = (Gap + Target->GetVelocity() * Flight * Help).GetSafeNormal2D();
		if (Help > 0.f && (Ahead | Direction) > 0.9)
		{
			Direction = Ahead;
		}
	}

	const EGloamElement Element = ElementOf(EGloamSpell::LampDart);
	const int32 Darts = FMath::Clamp((bSplit ? 2 : 0) + FMath::Max(Info.Count, 1), 1, 7);
	const float Apart = UGloamPowers4::Spread(this, Darts > 2 ? 9.f : 6.f);     // two fly close together, so that both can meet one foe
	for (int32 Index = 0; Index < Darts; ++Index)
	{
		++DartCount;
		FGloamDartPlan Plan;
		Plan.Direction = FRotator(0.f, (Index - (Darts - 1) * 0.5f) * Apart, 0.f).RotateVector(Direction);
		Plan.From = Feet + Direction * 20.f;
		Plan.Range = Info.Range > 0.f ? Info.Range : 1400.f;
		Plan.Pierce = Rank >= 5 ? 1 : 0;
		Plan.BurstRadius = Rank >= 10 && DartCount % 4 == 0 ? Info.Radius : 0.f;
		Plan.ManaPerFoe = bSplit ? 2.f * Wick : FMath::Max(-Info.Mana, 0.f) / Darts;
		Plan.Hit = MakeHit(EGloamSpell::LampDart, SpellDamage(EGloamSpell::LampDart) * (bSplit ? (1.f + 0.35f * Wick) / 3.f : 1.f));         // 0.45 with the whole power
		Plan.HandAt = Wizard->HandAt();
		Plan.bGlows = Index == Darts / 2;
		UGloamPowers4::DressDart(this, Plan);
		LaunchDart(Plan);
	}
	Wizard->GlowHand(Element, 0.4f);
	GloamCasterLocal::Buzz(this, 0.07f, 0.05f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Spark, Wizard->HandAt(), Direction, 4, 260.f, 0.45f, 0.6f, GloamElementColour(Element));
	}
	GloamCasterLocal::Say(this, EGloamCue::DartCast, Feet, FMath::FRandRange(0.95f, 1.06f));
}

// ---------------------------------------------------------------- Glass Lance

void UGloamSpellCaster::CastLance()
{
	AGloamWizard* Wizard = GetWizard();
	const FGloamSpellNumbers Info = Numbers(EGloamSpell::GlassLance);
	const bool bJolts = RankOf(EGloamSpell::GlassLance) >= 10;
	const float Amount = SpellDamage(EGloamSpell::GlassLance);
	const FVector From = Wizard->FloorPoint();
	FVector To = From + Wizard->GetAim() * Info.Range;

	// Glass goes through crates and urns: break what stopped it, then look again.
	const FVector Far = To;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamLance), false, Wizard);
	bool bWall = false;
	for (int32 Try = 0; Try < 5; ++Try)
	{
		FHitResult Wall;
		bWall = GetWorld()->LineTraceSingleByChannel(Wall, Raised(From), Raised(Far), ECC_Visibility, Params);
		To = bWall ? FVector(Wall.ImpactPoint.X, Wall.ImpactPoint.Y, 0.0) : Far;
		const int32 Broken = Mode && Mode->IsFloorReady()
			? Mode->SmashLine(From, To + Wizard->GetAim() * (bWall ? 40.0 : 0.0), Info.Radius, Wizard) : 0;
		if (Broken == 0 || !bWall)
		{
			break;
		}
	}
	Wizard->GlowHand(ElementOf(EGloamSpell::GlassLance), 1.f);
	if (UGloamFx* Fx = bWall ? UGloamFx::Get(this) : nullptr)
	{
		Fx->Motes(EGloamMote::Splinter, Raised(To), -Wizard->GetAim() + FVector(0.0, 0.0, 0.4), 12, 330.f, 0.6f);
		Fx->Motes(EGloamMote::Dust, Raised(To), -Wizard->GetAim(), 6, 110.f, 0.7f, 1.2f);
	}

	GloamCasterLocal::Say(this, EGloamCue::LanceCast, From);
	GloamCasterLocal::Buzz(this, 0.3f, 0.08f);
	Wizard->Shake(0.12f);
	LanceLine(From, To, Info.Radius, Amount, bJolts);
	if (HasPower(EGloamPower::ReturningGlass))
	{
		const float HalfWidth = Info.Radius;
		const float Again = Amount * 0.6f * PowerShare(EGloamPower::ReturningGlass);
		After(0.22f, [this, From, To, HalfWidth, Again, bJolts]() { LanceLine(To, From, HalfWidth, Again, bJolts); });
	}
}

void UGloamSpellCaster::LanceLine(const FVector& From, const FVector& To, float HalfWidth, float Amount, bool bJolts)
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		// A wide pale sheet with a hard bright line inside it, and slivers that hang along the way.
		const EGloamElement Element = ElementOf(EGloamSpell::GlassLance);
		Fx->Beam(Raised(From), Raised(To), HalfWidth * 1.4f, 0.2f, Element);
		Fx->Beam(Raised(From), Raised(To), HalfWidth * 0.35f, 0.3f, Element);
		const FVector Along = (To - From).GetSafeNormal2D();
		const float Length = static_cast<float>(FVector::Dist2D(From, To));
		for (float At = 60.f; At < Length; At += 130.f)
		{
			Fx->Motes(EGloamMote::Glint, Raised(From + Along * At), Along + FVector(0.0, 0.0, 0.3), 3, 150.f, 0.9f, 0.9f, GloamElementColour(Element));
		}
	}

	TArray<AGloamCreature*> Found;
	Gather((From + To) * 0.5, static_cast<float>(FVector::Dist2D(From, To)) * 0.5f + HalfWidth, Found);
	const FVector Start(From.X, From.Y, 0.0);
	const FVector End(To.X, To.Y, 0.0);
	const bool bBurns = UGloamCrossHand::LanceBurns(this, From, To, HalfWidth);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each))
		{
			continue;
		}
		const FVector Spot(Each->GetActorLocation().X, Each->GetActorLocation().Y, 0.0);
		const FVector Near = FMath::ClosestPointOnSegment(Spot, Start, End);
		if (FVector::Dist(Spot, Near) > HalfWidth + GloamCasterLocal::RadiusOf(Each) || !CanSee(Near, Each))
		{
			continue;
		}
		FGloamHit Hit = MakeHit(EGloamSpell::GlassLance, Amount);
		Hit.Origin = From;
		Strike(Each, Hit);
		if (bBurns) { UGloamCrossHand::Scorch(this, Each); }
		if (bJolts)
		{
			Jolt(Each);
		}
	}
}

// ---------------------------------------------------------------- Tidal Ring

void UGloamSpellCaster::CastRing()
{
	const float Radius = Numbers(EGloamSpell::TidalRing).Radius;
	const float Amount = SpellDamage(EGloamSpell::TidalRing);
	RingWave(Radius, Amount);
	GetWizard()->GlowHand(ElementOf(EGloamSpell::TidalRing), 1.f);
	GetWizard()->Shake(0.16f);
	GloamCasterLocal::Buzz(this, 0.35f, 0.12f);
	if (RankOf(EGloamSpell::TidalRing) >= 10)
	{
		After(0.5f, [this, Radius, Amount]() { RingWave(Radius, Amount * 0.5f); });
	}
}

void UGloamSpellCaster::RingWave(float Radius, float Amount)
{
	const AGloamWizard* Wizard = GetWizard();
	const bool bPull = HasPower(EGloamPower::UndertowKnot);
	FWave& Wave = Waves.AddDefaulted_GetRef();
	Wave.Centre = Wizard->FloorPoint();
	Wave.Radius = Radius;
	Wave.Hit = MakeHit(EGloamSpell::TidalRing, Amount);
	Wave.Hit.PushSpeed = bPull ? -700.f : 700.f;
	Wave.Hit.bStagger = true;
	Wave.By = ByNow();
	Wave.Blow = BlowNow();

	const EGloamElement Element = Wave.Hit.Element;
	const EGloamMote Spray = MoteOf(Element);
	const FLinearColor Colour = GloamElementColour(Element);
	const FVector Centre = Wave.Centre;
	const float Seconds = Wave.Seconds;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Centre, Radius, Seconds + 0.08f, Element);
		Fx->Ring(Centre, Radius * 0.8f, Seconds + 0.22f, Element);
		Fx->Scar(Centre, Radius * 0.75f, Element);
		for (int32 Index = 0; Index < 14; ++Index)
		{
			// Spray that runs outward with the wave, or inward when it pulls.
			const FVector Way = FRotator(0.f, Index * 360.f / 14.f, 0.f).Vector();
			const FVector At = Centre + Way * (bPull ? Radius * 0.8f : 60.f);
			Fx->Motes(Spray, At, (bPull ? -Way : Way) + FVector(0.0, 0.0, 0.45), 5, Radius * 1.7f, 0.25f, 1.1f, Colour);
		}
	}
	GloamCasterLocal::Say(this, EGloamCue::RingCast, Centre);

	if (bPull)
	{
		// Once the pull has done its work, whatever ended up close takes half as much again.
		After(0.45f, [this, Centre, Amount, Element, Spray, Colour]()
		{
			StrikeCircle(Centre, 200.f, MakeHit(EGloamSpell::TidalRing, Amount * 0.5f * PowerShare(EGloamPower::UndertowKnot)));
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Burst(Raised(Centre), 200.f, Element, 0.8f);
				Fx->Motes(Spray, Centre, FVector::UpVector, 24, 480.f, 0.35f, 1.2f, Colour);
			}
		});
	}
}

void UGloamSpellCaster::Blast(const FVector& Centre, float Radius, float Seconds, const FGloamHit& Hit)
{
	FWave& Wave = Waves.AddDefaulted_GetRef();
	Wave.Centre = FVector(Centre.X, Centre.Y, 0.0);
	Wave.Radius = Radius;
	Wave.Seconds = FMath::Max(Seconds, 0.02f);
	Wave.Hit = Hit;
	Wave.By = bCredited ? ByNow() : Trace(Hit);
	Wave.Blow = BlowNow();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Wave.Centre, Radius, Wave.Seconds + 0.08f, Hit.Element);
	}
}

void UGloamSpellCaster::StepWaves(float DeltaTime)
{
	for (int32 Index = Waves.Num() - 1; Index >= 0; --Index)
	{
		if (!Waves.IsValidIndex(Index))
		{
			continue;                                          // Reset ran inside a hit
		}
		FWave& Wave = Waves[Index];
		Wave.Time += DeltaTime;
		const float Reach = Wave.Radius * FMath::Min(Wave.Time / Wave.Seconds, 1.f);
		const bool bDone = Wave.Time >= Wave.Seconds;

		TArray<AGloamCreature*> Found;
		Gather(Wave.Centre, Reach, Found);
		TArray<AGloamCreature*> Fresh;
		for (AGloamCreature* Each : Found)
		{
			if (!Wave.Struck.Contains(Each))
			{
				Wave.Struck.Add(Each);
				if (CanSee(Wave.Centre, Each))
				{
					Fresh.Add(Each);
				}
			}
		}
		FGloamHit Hit = Wave.Hit;
		const FVector Middle = Wave.Centre;
		const FBy By = Wave.By;
		const uint64 Blow = Wave.Blow;
		Hit.Origin = Middle;
		if (bDone)
		{
			Waves.RemoveAt(Index);
		}
		// The wave is not used below this line: breaking a thing can run other code.
		Smash(Middle, Reach);
		const FBy Before = ByNow();
		SetCredit(By);
		{
			TGuardValue<uint64> OneBlow(WaveBlow, Blow);
			for (AGloamCreature* Each : Fresh)
			{
				Strike(Each, Hit);
			}
		}
		SetCredit(Before);
	}
}

// ---------------------------------------------------------------- Volt Tether

AGloamCreature* UGloamSpellCaster::TetherTarget(float Range) const
{
	const AGloamWizard* Wizard = GetWizard();
	const FVector From = Wizard->FloorPoint();
	TArray<AGloamCreature*> Found;
	Gather(From, Range, Found);
	if (AGloamCreature* Chosen = Cast<AGloamCreature>(Wizard->GetAimTarget()))
	{
		if (Found.Contains(Chosen) && CanSee(From, Chosen))
		{
			return Chosen;
		}
	}

	AGloamCreature* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	for (AGloamCreature* Each : Found)
	{
		const FVector Gap = Each->GetActorLocation() - From;
		const float Facing = static_cast<float>(Gap.GetSafeNormal2D() | Wizard->GetAim());
		const float Score = static_cast<float>(Gap.Size2D()) / Range + (1.f - Facing) * 1.5f;
		if (Score < BestScore && CanSee(From, Each))
		{
			BestScore = Score;
			Best = Each;
		}
	}
	return Best;
}

bool UGloamSpellCaster::CastTether()
{
	const FGloamSpellNumbers Info = Numbers(EGloamSpell::VoltTether);
	AGloamCreature* First = TetherTarget(Info.Range);
	if (!First)
	{
		return false;
	}
	const FVector From = GetWizard()->FloorPoint();
	FChain Chain;
	Chain.At = First->GetActorLocation();
	Chain.Trail.Add(First);
	Chain.JumpsLeft = Info.Count;
	Chain.Reach = Info.Radius > 0.f ? Info.Radius : 500.f;
	Chain.Wait = 0.07f;
	Chain.Hit = MakeHit(EGloamSpell::VoltTether, SpellDamage(EGloamSpell::VoltTether));
	Chain.bMayReturn = HasPower(EGloamPower::LongCircuit);
	Chain.bLongJolt = RankOf(EGloamSpell::VoltTether) >= 10;
	Chain.By = ByNow();

	const EGloamElement Element = Chain.Hit.Element;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Sparks(Raised(Chain.At), FVector::UpVector, 6, Element);
		Fx->Scar(Chain.At, 60.f, Element);
	}
	Bolt(GetWizard()->HandAt(), Raised(Chain.At), 13.f, Element);
	GetWizard()->GlowHand(Element, 1.f);
	GetWizard()->Shake(0.1f);
	GloamCasterLocal::Say(this, EGloamCue::TetherCast, From);
	GloamCasterLocal::Buzz(this, 0.25f, 0.1f);

	const bool bLongJolt = Chain.bLongJolt;
	const FGloamHit Hit = Chain.Hit;
	Chains.Add(MoveTemp(Chain));
	Strike(First, Hit);
	if (bLongJolt)
	{
		// A status lasts 3 s and the contract cannot ask for longer, so a second jolt renews it just before the end.
		TWeakObjectPtr<AGloamCreature> Weak(First);
		After(2.95f, [this, Weak]() { Jolt(Weak.Get()); });
	}
	return true;
}

void UGloamSpellCaster::StepChains(float DeltaTime)
{
	for (int32 Index = Chains.Num() - 1; Index >= 0; --Index)
	{
		if (!Chains.IsValidIndex(Index))
		{
			continue;                                          // Reset ran inside a hit
		}
		FChain& Chain = Chains[Index];
		Chain.Wait -= DeltaTime;
		if (Chain.Wait > 0.f)
		{
			continue;
		}
		if (AGloamCreature* Last = Chain.Trail.Last().Get())
		{
			Chain.At = Last->GetActorLocation();
		}

		// A foe not struck yet is always better. The Long Circuit may go back after two jumps.
		AGloamCreature* Next = nullptr;
		float BestScore = TNumericLimits<float>::Max();
		TArray<AGloamCreature*> Found;
		if (Chain.JumpsLeft > 0)
		{
			Gather(Chain.At, Chain.Reach, Found);
		}
		for (AGloamCreature* Each : Found)
		{
			const int32 LastStruck = Chain.Trail.FindLast(TWeakObjectPtr<AGloamCreature>(Each));
			if (LastStruck != INDEX_NONE && (!Chain.bMayReturn || Chain.Trail.Num() - LastStruck < 2))
			{
				continue;
			}
			const float Score = static_cast<float>(FVector::Dist2D(Each->GetActorLocation(), Chain.At))
				+ (LastStruck != INDEX_NONE ? 10000.f : 0.f);
			if (Score < BestScore && CanSee(Chain.At, Each))
			{
				BestScore = Score;
				Next = Each;
			}
		}
		if (!Next)
		{
			Chains.RemoveAt(Index);
			continue;
		}

		const FVector From = Chain.At;
		Chain.At = Next->GetActorLocation();
		Chain.Trail.Add(Next);
		Chain.JumpsLeft--;
		Chain.Wait = 0.07f;
		Chain.Hit.Amount *= 0.92f;
		Chain.Hit.Origin = From;
		const FVector To = Chain.At;
		const FGloamHit Hit = Chain.Hit;
		const bool bLongJolt = Chain.bLongJolt;
		const FBy By = Chain.By;
		if (Chain.bMayReturn)
		{
			GainMana(3.f * GiftScale(EGloamSpell::VoltTether) * PowerShare(EGloamPower::LongCircuit));
		}

		// The chain may move in memory once a hit runs other code, so it is not used below this line.
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(Raised(To), FVector::UpVector, 4, Hit.Element);
			Fx->Scar(To, 45.f, Hit.Element);
		}
		Bolt(Raised(From), Raised(To), 10.f, Hit.Element);
		const FBy Before = ByNow();
		SetCredit(By);
		Strike(Next, Hit);
		SetCredit(Before);
		if (bLongJolt)
		{
			TWeakObjectPtr<AGloamCreature> Weak(Next);
			After(2.95f, [this, Weak]() { Jolt(Weak.Get()); });
		}
	}
}

// ---------------------------------------------------------------- Ground spells

FVector UGloamSpellCaster::GroundTarget(float Range, float FallDelay) const
{
	const AGloamWizard* Wizard = GetWizard();
	const FVector From = Wizard->FloorPoint();
	FVector To = Wizard->UsingPad() ? From + Wizard->GetAim() * GloamCasterLocal::PadReach : Wizard->CursorPoint;
	if (const AActor* Target = Wizard->GetAimTarget())
	{
		To = Target->GetActorLocation() + Target->GetVelocity() * FallDelay * 0.6f;
	}
	To.Z = 0.0;
	To = From + (To - From).GetClampedToMaxSize2D(Range > 0.f ? Range : 900.f);
	if (const AGloamGameMode* Mode = AGloamGameMode::Get(this))
	{
		To = Mode->ClampToFloor(From, To);
	}
	return FVector(To.X, To.Y, 0.0);
}

void UGloamSpellCaster::CastPool()
{
	const FGloamSpellNumbers Info = Numbers(EGloamSpell::StillPool);
	FGloamGroundPlan Plan;
	Plan.Element = ElementOf(EGloamSpell::StillPool);
	Plan.Radius = Info.Radius;
	Plan.Seconds = Info.Seconds;
	Plan.TickDamage = SpellDamage(EGloamSpell::StillPool) * PowerSkill(EGloamPower::WalkingPool);
	Plan.bStatus = true;                                       // the chill is the point of it
	Plan.bFollow = HasPower(EGloamPower::WalkingPool);
	Plan.MaxExtra = RankOf(EGloamSpell::StillPool) >= 10 ? 4.f : 0.f;

	const FVector At = Plan.bFollow ? GetWizard()->FloorPoint() : GroundTarget(Info.Range, 0.f);
	if (AGloamGround* Pool = GloamCasterLocal::Spawn<AGloamGround>(GetWorld(), At))
	{
		Pool->Lay(this, Plan);
		Remember(Pool);
	}
	GloamCasterLocal::Say(this, EGloamCue::PoolCast, At);
	GetWizard()->GlowHand(Plan.Element, 0.8f);
	GloamCasterLocal::Buzz(this, 0.2f, 0.14f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(At, Plan.Radius, 0.4f, Plan.Element);
		Fx->Motes(MoteOf(Plan.Element), At, FVector::UpVector, 26, 420.f, 0.6f, 1.2f, GloamElementColour(Plan.Element));
	}
}

void UGloamSpellCaster::CastLodestar()
{
	const FGloamSpellNumbers Info = Numbers(EGloamSpell::Lodestar);
	const float Delay = Info.Seconds > 0.f ? Info.Seconds : 0.8f;
	const FVector At = GroundTarget(Info.Range, Delay);
	const EGloamElement Element = ElementOf(EGloamSpell::Lodestar);
	DropStar(At, Delay, 1.f);
	GloamCasterLocal::Say(this, EGloamCue::LodestarCall, At);
	GetWizard()->GlowHand(Element, 1.f);
	GloamCasterLocal::Buzz(this, 0.18f, Delay * 0.8f);         // a low growl while it falls
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(MoteOf(Element), GetWizard()->HandAt(), FVector::UpVector, 16, 620.f, 0.2f, 1.1f, GloamElementColour(Element));
	}

	if (HasSet(EGloamSetPower::AstronomersVigil))
	{
		// The second one looks for a foe that the first will miss. With none about it falls beside the first.
		FVector Second = GloamCasterLocal::Beside(this, At, FMath::FRandRange(0.f, 360.f), Info.Radius * 0.8f);
		TArray<AGloamCreature*> Near;
		Gather(At, GloamCasterLocal::VigilReach, Near);
		double Closest = TNumericLimits<double>::Max();
		for (const AGloamCreature* Each : Near)
		{
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), At);
			if (Gap > Info.Radius && Gap < Closest && CanSee(At, Each))
			{
				Closest = Gap;
				Second = FVector(Each->GetActorLocation().X, Each->GetActorLocation().Y, 0.0);
			}
		}
		DropStar(Second, Delay + 0.3f, 1.f);
	}

	if (HasPower(EGloamPower::SecondSky))
	{
		const float Start = FMath::FRandRange(0.f, 360.f);
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const FVector Spot = GloamCasterLocal::Beside(this, At, Start + Index * 180.f + FMath::FRandRange(-35.f, 35.f), 230.f);
			DropStar(Spot, Delay + 0.18f * (Index + 1), 0.5f * PowerShare(EGloamPower::SecondSky));
		}
	}
}

void UGloamSpellCaster::DropStar(const FVector& At, float Delay, float Scale)
{
	const int32 Rank = RankOf(EGloamSpell::Lodestar);
	FGloamStarPlan Plan;
	Plan.Delay = Delay;
	Plan.Scale = Scale;
	Plan.Radius = Numbers(EGloamSpell::Lodestar).Radius * Scale;
	Plan.CritInside = Rank >= 10 ? 120.f * Scale : 0.f;
	Plan.BurnDamage = Rank >= 5 ? PowerDamage(0.5f * Scale, ElementOf(EGloamSpell::Lodestar)) : 0.f;
	Plan.Hit = MakeHit(EGloamSpell::Lodestar, SpellDamage(EGloamSpell::Lodestar) * Scale);
	Plan.Hit.bStagger = true;
	if (AGloamStar* Star = GloamCasterLocal::Spawn<AGloamStar>(GetWorld(), At))
	{
		Star->Call(this, Plan);
		Remember(Star);
	}
}

// ---------------------------------------------------------------- Lens Ward

void UGloamSpellCaster::CastWard()
{
	AGloamWizard* Wizard = GetWizard();
	WardRank = RankOf(EGloamSpell::LensWard);
	WardLeft = Numbers(EGloamSpell::LensWard).Seconds;
	Wizard->RaiseWard(SpellDamage(EGloamSpell::LensWard) * SurgeSize);     // for this spell the rules return what it absorbs
	GloamCasterLocal::Say(this, EGloamCue::WardCast, Wizard->FloorPoint());
	GloamCasterLocal::Buzz(this, 0.22f, 0.12f);
	Wizard->GlowHand(EGloamElement::Force, 0.9f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Wizard->FloorPoint(), 150.f, 0.28f, EGloamElement::Force);
		for (int32 Index = 0; Index < 8; ++Index)
		{
			const FVector Way = FRotator(0.f, Index * 45.f, 0.f).Vector();
			Fx->Motes(EGloamMote::Glint, Wizard->FloorPoint() + Way * 95.0, FVector::UpVector, 3, 260.f, 0.1f, 1.f);
		}
	}
}

void UGloamSpellCaster::WardSpent()
{
	LentLeft = 0.f;
	if (WardLeft > 0.f)
	{
		EndWard(true);
	}
	else if (AGloamWizard* Wizard = GetWizard())
	{
		Wizard->DropWard();                                    // one that a lens or a kit lent: only the shell has to go
	}
}

void UGloamSpellCaster::EndWard(bool bBroken)
{
	WardLeft = 0.f;
	AGloamWizard* Wizard = GetWizard();
	if (!Wizard)
	{
		return;
	}
	const float Keep = !bBroken && LentLeft > 0.f ? FMath::Min(Wizard->Ward, LentAmount) : 0.f;
	Wizard->DropWard();
	if (Keep > 0.5f)
	{
		Wizard->RaiseWard(Keep);                               // the ward of a Guard lens runs on under it
	}
	if (bBroken)
	{
		GloamCasterLocal::Say(this, EGloamCue::WardBreak, Wizard->FloorPoint());
		GloamCasterLocal::Buzz(this, 0.5f, 0.15f);
		Wizard->Shake(0.22f);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Splinter, Wizard->GetActorLocation(), FVector::UpVector, 30, 420.f, 1.f, 1.1f, GloamElementColour(EGloamElement::Force));
		}
	}
	if (HasPower(EGloamPower::BrokenMirror))
	{
		// Delayed to the next step, because this can run in the middle of a hit on the hero.
		After(0.f, [this]()
		{
			const FGloamCredit Nobody(this, EGloamSpell::None);
			const FVector At = GetWizard()->FloorPoint();
			FGloamHit Hit;
			Hit.Amount = PowerDamage(3.f * PowerShare(EGloamPower::BrokenMirror), EGloamElement::Force);
			Hit.Element = EGloamElement::Force;
			StrikeCircle(At, 350.f, Hit);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Burst(Raised(At), 350.f, EGloamElement::Force, 1.2f);
				Fx->Ring(At, 350.f, 0.22f, EGloamElement::Force);
				Fx->Motes(EGloamMote::Splinter, Raised(At), FVector::UpVector, 40, 700.f, 1.f, 1.3f);
			}
			GetWizard()->Shake(0.3f);
		});
	}
}

// ---------------------------------------------------------------- Little Orrery

void UGloamSpellCaster::CastOrrery()
{
	AGloamWizard* Wizard = GetWizard();
	const FGloamSpellNumbers Info = Numbers(EGloamSpell::LittleOrrery);
	const bool bMoon = HasPower(EGloamPower::BorrowedMoon);
	FGloamOrreryPlan Plan;
	Plan.Bodies = FMath::Max(Info.Count, 1) + (bMoon ? 2 : 0);
	Plan.Orbit = Info.Radius;
	Plan.Seconds = Info.Seconds;
	const EGloamElement Element = ElementOf(EGloamSpell::LittleOrrery);
	Plan.FlyOut = RankOf(EGloamSpell::LittleOrrery) >= 10 ? PowerDamage(2.f, Element) : 0.f;
	Plan.DartDamage = bMoon ? PowerDamage(0.5f * PowerShare(EGloamPower::BorrowedMoon), Element) : 0.f;
	Plan.Hit = MakeHit(EGloamSpell::LittleOrrery, SpellDamage(EGloamSpell::LittleOrrery));

	if (AActor* Old = Orrery.Get())
	{
		Old->Destroy();                                        // only one set at a time
	}
	if (AGloamOrrery* Set = GloamCasterLocal::Spawn<AGloamOrrery>(GetWorld(), Wizard->FloorPoint()))
	{
		Set->Assemble(this, Plan);
		Orrery = Set;
		Remember(Set);
	}
	GloamCasterLocal::Say(this, EGloamCue::OrreryCast, Wizard->FloorPoint());
	GloamCasterLocal::Buzz(this, 0.3f, 0.18f);
	Wizard->GlowHand(Element, 1.f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Wizard->FloorPoint(), Plan.Orbit + 40.f, 0.35f, Element);
		Fx->Motes(EGloamMote::Glint, Wizard->GetActorLocation(), FVector::UpVector, 22, 300.f, 1.f, 1.f, FLinearColor(1.f, 0.74f, 0.34f));
	}
}

// ---------------------------------------------------------------- Echo Step

void UGloamSpellCaster::SlipstepBegan(const FVector& From)
{
	if (Kit)
	{
		Kit->Dodged(From);
	}
	if (SecondKit) { SecondKit->Dodged(From); }
	if (Powers4) { Powers4->Dodged(From); }
	if (Forge) { Forge->Dodged(From); }
	if (!HasPower(EGloamPower::EchoStep))
	{
		return;
	}
	if (AGloamEchoLantern* Lantern = GloamCasterLocal::Spawn<AGloamEchoLantern>(GetWorld(), FVector(From.X, From.Y, 0.0)))
	{
		Lantern->Light(this, PowerDamage(2.f * PowerShare(EGloamPower::EchoStep), EGloamElement::Ember));
		Remember(Lantern);
	}
}
