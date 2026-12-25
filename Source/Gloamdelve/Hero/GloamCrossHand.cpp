#include "Hero/GloamCrossHand.h"

#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Hero/GloamHarrierKit.h"
#include "Hero/GloamHound.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamMachine.h"
#include "Hero/GloamSpellActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWickKit.h"
#include "Hero/GloamWrightKit.h"
#include "Rules/GloamCrossroads.h"
#include "World/GloamGround.h"

#include "Engine/World.h"
#include "EngineUtils.h"

namespace GloamCrossHandLocal
{
	constexpr float LookEvery = 0.25f;
	// The figures of the rows' texts.
	constexpr float PreyGain = 0.10f;
	constexpr float SnareGain = 0.30f;
	constexpr float SnareLain = 5.f;
	constexpr float RingShare = 0.40f;
	constexpr float RingRadius = 260.f;
	constexpr float RingEvery = 1.f;
	constexpr float WaterSeconds = 3.f;
	constexpr float WaterMost = 300.f;              // cm, however wide a lens makes the bell
	constexpr float TanksAbove = 0.60f;
	constexpr float TanksMend = 0.005f;             // of all health, a second
	constexpr float KnifeShare = 0.80f;
	constexpr float KnifeRange = 1000.f;
	constexpr float SparkShare = 0.40f;
	constexpr float WoundReach = 300.f;
	constexpr float WoundRate = 1.10f;
	constexpr float OrbitReach = 1.25f;
	// These are not in the texts.
	constexpr float SparkEvery = 1.f;               // a quick hand would light a coil ten times a second
	constexpr float DragEvery = 1.f;
	constexpr float DragFrom = 1100.f;              // a snare further away pulls nobody
	constexpr float DragSpeed = 480.f;
	constexpr float WardEvery = 0.4f;               // for each hero, or a crowd would hiss without end
	constexpr float CutEvery = 0.5f;                // a second hand of blades must not bleed a boss dry in one dark
	constexpr float BleedShare = 0.10f;             // of weapon damage, a beat
	constexpr int32 BleedBeats = 6;
	constexpr float ScorchShare = 0.25f;            // of weapon damage. A scorch takes its strength from the blow that sets it
}

UGloamCrossHand* UGloamCrossHand::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamCrossHand>() : nullptr;
}

TStatId UGloamCrossHand::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamCrossHand, STATGROUP_Tickables); }

// A crossroad belongs to the class of the hero, never to the one whose skills are borrowed.
bool UGloamCrossHand::Has(const UGloamSpellCaster* Caster, EGloamHeroClass Which, int32 Index)
{
	const UGloamCrossHand* Hand = Get(Caster);
	return Hand && Hand->ClassNow == Which && (Hand->LitNow & (1 << Index)) != 0;
}

void UGloamCrossHand::Look()
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	LitNow = Hero ? GloamCrossroads::Lit(Hero->Data()) : 0;
	ClassNow = Hero ? Hero->HeroClass() : EGloamHeroClass::Count;
}

void UGloamCrossHand::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f) { LookLeft = GloamCrossHandLocal::LookEvery; Look(); }
	if (LitNow == 0) { return; }
	RingRest -= DeltaTime;
	SparkRest -= DeltaTime;
	DragRest -= DeltaTime;
	Rest -= DeltaTime;
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	UGloamSpellCaster* Caster = Wizard && Wizard->IsUp() ? Wizard->GetCaster() : nullptr;
	const bool bRing = bRings;
	const bool bKnife = bThrows;
	AGloamCreature* Victim = Sparks.Get();
	bRings = bThrows = false;
	Sparks.Reset();
	if (!Caster) { return; }
	Mend(DeltaTime);
	const TGuardValue<bool> Own(bOwnBlow, true);
	if (bRing) { Ring(*Caster); }
	if (bKnife) { Knife(*Caster); }
	if (Victim && Victim->IsUp()) { Spark(*Caster, *Victim); }
}

// ---------------------------------------------------------------- Every blow

float UGloamCrossHand::StrikeShare(const UGloamSpellCaster* Caster, const AGloamCreature& Victim)
{
	if (!Has(Caster, EGloamHeroClass::Harrier, 0)) { return 1.f; }
	const UGloamHarrierKit* Kit = Caster->FindKit<UGloamHarrierKit>();
	if (!Kit) { return 1.f; }
	for (const TWeakObjectPtr<AGloamHound>& Each : Kit->GetHounds())
	{
		const AGloamHound* Hound = Each.Get();
		if (Hound && Hound->IsUp() && Hound->GetPrey() == &Victim) { return 1.f + GloamCrossHandLocal::PreyGain; }
	}
	return 1.f;
}

void UGloamCrossHand::Struck(UGloamSpellCaster* Caster, AGloamCreature* Victim, EGloamSpell Which, const FGloamHit& Hit)
{
	using namespace GloamCrossHandLocal;
	UGloamCrossHand* Hand = Get(Caster);
	if (!Hand || Hand->LitNow == 0 || Hand->bOwnBlow || !Hit.bStatus || !IsValid(Victim) || !Victim->IsUp()) { return; }
	if (Which == EGloamSpell::WickCut && Has(Caster, EGloamHeroClass::Wickblade, 0))
	{
		UGloamWickKit* Kit = Caster->FindKit<UGloamWickKit>();
		if (Kit && Kit->IsUnseen() && Hand->Rest <= 0.f)
		{
			Hand->Rest = CutEvery;
			Kit->Bleed(Victim, Caster->PowerDamage(BleedShare, EGloamElement::Force), BleedBeats);
			Scorch(Caster, Victim);                         // last: it may end the fight
			return;
		}
	}
	if (Hit.bCrit && Hand->SparkRest <= 0.f && Has(Caster, EGloamHeroClass::Clockwright, 1)) { Hand->Sparks = Victim; }
}

void UGloamCrossHand::Scorch(UGloamSpellCaster* Caster, AGloamCreature* Victim)
{
	if (!Caster || !IsValid(Victim) || !Victim->IsUp()) { return; }
	FGloamHit Burn;
	Burn.Element = EGloamElement::Ember;
	Burn.Amount = Caster->PowerDamage(GloamCrossHandLocal::ScorchShare, EGloamElement::Ember);
	Burn.Origin = GloamKitLib::FeetOf(Caster->GetWizard());
	Victim->TakeHit(Burn, Caster->GetWizard());
}

// ---------------------------------------------------------------- Wizard

void UGloamCrossHand::WardStruck(const AGloamWizard& Wizard, AActor* By)
{
	using namespace GloamCrossHandLocal;
	UGloamCrossHand* Hand = Get(&Wizard);
	AGloamFoe* Foe = Cast<AGloamFoe>(By);
	if (!Hand || !Foe || !Foe->IsUp() || Hand->Rest > 0.f || !Has(Wizard.GetCaster(), EGloamHeroClass::Wizard, 1)) { return; }
	Hand->Rest = WardEvery;
	FGloamHit Cold;                                         // no harm, only the chill; brine makes wet by itself
	Cold.Element = EGloamElement::Brine;
	Cold.Origin = Wizard.GetActorLocation();
	Foe->TakeHit(Cold, const_cast<AGloamWizard*>(&Wizard));
	if (UGloamFx* Fx = UGloamFx::Get(&Wizard)) { Fx->Motes(EGloamMote::Splash, Foe->GetActorLocation(), FVector::UpVector, 8, 240.f, 0.8f, 1.f, GloamElementColour(EGloamElement::Brine)); }
}

bool UGloamCrossHand::LanceBurns(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To, float HalfWidth)
{
	if (!Has(Caster, EGloamHeroClass::Wizard, 2)) { return false; }
	const FVector A = GloamKitLib::Flat(From);
	const FVector B = GloamKitLib::Flat(To);
	for (TActorIterator<AGloamGround> It(Caster->GetWorld()); It; ++It)
	{
		if (!It->IsBurning()) { continue; }
		const FVector At = GloamKitLib::Flat(It->GetActorLocation());
		if (FVector::Dist(At, FMath::ClosestPointOnSegment(At, A, B)) <= It->GetReach() + HalfWidth) { return true; }
	}
	return false;
}

// ---------------------------------------------------------------- Bellwarden

void UGloamCrossHand::GuardStruck(UGloamSpellCaster* Caster)
{
	UGloamCrossHand* Hand = Get(Caster);
	if (Hand && Hand->RingRest <= 0.f && Has(Caster, EGloamHeroClass::Bellwarden, 0)) { Hand->bRings = true; }
}

void UGloamCrossHand::Ring(UGloamSpellCaster& Caster)
{
	using namespace GloamCrossHandLocal;
	RingRest = RingEvery;
	const FVector Feet = GloamKitLib::FeetOf(Caster.GetWizard());
	FGloamHit Hit;
	Hit.Amount = Caster.PowerDamage(RingShare, EGloamElement::Force);
	Hit.Origin = Feet;
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Feet, RingRadius, 0.22f, EGloamElement::Force); }
	GloamKitLib::Say(this, EGloamCue::GuardHit, Feet, 1.35f);
	const FGloamCredit Credit(&Caster, EGloamSpell::None);
	Caster.StrikeCircle(Feet, RingRadius, Hit);
}

void UGloamCrossHand::BellRang(const UGloamSpellCaster* Caster, const FVector& At, float Radius)
{
	using namespace GloamCrossHandLocal;
	if (!Has(Caster, EGloamHeroClass::Bellwarden, 1)) { return; }
	const float Wide = FMath::Min(Radius, WaterMost);
	UGloamWetGround::PuddleLaidAt(Caster, At, Wide, WaterSeconds, EGloamElement::Brine, true);
	if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Pool(At, Wide, WaterSeconds, EGloamElement::Brine); }
}

void UGloamCrossHand::Mend(float DeltaTime)
{
	using namespace GloamCrossHandLocal;
	if (ClassNow != EGloamHeroClass::Bellwarden || (LitNow & (1 << 2)) == 0) { return; }
	MendLeft -= DeltaTime;
	if (MendLeft > 0.f) { return; }
	MendLeft += 1.f;                                        // in whole seconds, as the text says
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (Wizard && Wizard->GetHealth() < Wizard->GetMaxHealth() && Wizard->GetMana() > TanksAbove * Wizard->GetMaxMana())
	{
		Wizard->Heal(Wizard->GetMaxHealth() * TanksMend);
	}
}

// ---------------------------------------------------------------- Harrier

float UGloamCrossHand::SnareShare(const UGloamSpellCaster* Caster, float Lain)
{
	return Lain >= GloamCrossHandLocal::SnareLain && Has(Caster, EGloamHeroClass::Harrier, 1) ? 1.f + GloamCrossHandLocal::SnareGain : 1.f;
}

void UGloamCrossHand::HoundBit(UGloamSpellCaster* Caster, AGloamCreature* Victim)
{
	using namespace GloamCrossHandLocal;
	UGloamCrossHand* Hand = Get(Caster);
	if (!Hand || Hand->DragRest > 0.f || !IsValid(Victim) || !Victim->IsUp() || !Has(Caster, EGloamHeroClass::Harrier, 2) || !GloamKitLib::CanBeMoved(Victim)) { return; }
	const FVector Here = GloamKitLib::FeetOf(Victim);
	const AGloamSnare* Best = nullptr;
	double Nearest = FMath::Square(static_cast<double>(DragFrom));
	for (TActorIterator<AGloamSnare> It(Caster->GetWorld()); It; ++It)
	{
		const double Far = FVector::DistSquared2D(It->GetActorLocation(), Here);
		if (It->IsOpen() && Far < Nearest && GloamKitLib::OpenBetween(Caster, Here, It->GetActorLocation())) { Nearest = Far; Best = *It; }
	}
	if (!Best) { return; }
	Hand->DragRest = DragEvery;
	FGloamHit Drag;                                         // no harm. A pull never carries it past the snare: AGloamCreature::ApplyPush
	Drag.bStatus = false;
	Drag.PushSpeed = -DragSpeed;
	Drag.Origin = GloamKitLib::Flat(Best->GetActorLocation());
	Victim->TakeHit(Drag, Caster->GetWizard());
}

// ---------------------------------------------------------------- Wickblade

float UGloamCrossHand::DrainShare(const UGloamSpellCaster* Caster)
{
	if (!Has(Caster, EGloamHeroClass::Wickblade, 1)) { return 1.f; }
	const UGloamWickKit* Kit = Caster->FindKit<UGloamWickKit>();
	return Kit && Kit->IsUnseen() ? 0.f : 1.f;
}

// The kit's own row stays full until a stone spends it, so this one counts for itself.
void UGloamCrossHand::OtherSkill(UGloamSpellCaster* Caster, EGloamSpell Spell)
{
	UGloamCrossHand* Hand = Get(Caster);
	if (!Hand || !Has(Caster, EGloamHeroClass::Wickblade, 2)) { return; }
	const int32 Before = Hand->Row.Find(Spell);
	if (Before != INDEX_NONE) { Hand->Row.RemoveAt(0, Before + 1); }
	Hand->Row.Add(Spell);
	if (Hand->Row.Num() < FGloamSkillRow::Needed) { return; }
	Hand->Row.Reset();
	Hand->bThrows = true;
}

void UGloamCrossHand::Knife(UGloamSpellCaster& Caster)
{
	using namespace GloamCrossHandLocal;
	AGloamCreature* Victim = GloamKitLib::Quarry(&Caster, KnifeRange, 70.f);
	if (!Victim) { return; }
	const FVector From = Caster.GetWizard()->HandAt(true);
	const FVector To = UGloamSpellCaster::Raised(Victim->GetActorLocation());
	FGloamHit Hit;
	Hit.Amount = Caster.PowerDamage(KnifeShare, EGloamElement::Force);
	Hit.Origin = Caster.GetWizard()->GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(From, To, 7.f, 0.12f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Glint, To, (To - From).GetSafeNormal(), 8, 320.f, 0.4f, 0.8f);
	}
	GloamKitLib::Say(this, EGloamCue::BowShot, From, 1.5f);
	const FGloamCredit Credit(&Caster, EGloamSpell::None);
	Caster.Strike(Victim, Hit);
}

// ---------------------------------------------------------------- Clockwright

void UGloamCrossHand::Built(const UGloamSpellCaster* Caster, AGloamMachine* Machine)
{
	using namespace GloamCrossHandLocal;
	if (!Machine || !Has(Caster, EGloamHeroClass::Clockwright, 0)) { return; }
	UGloamWrightKit* Kit = Caster->FindKit<UGloamWrightKit>();
	if (!Kit) { return; }
	for (TActorIterator<AGloamMachine> It(Caster->GetWorld()); It; ++It)
	{
		if (*It == Machine || !It->IsWorking() || FVector::Dist2D(It->GetActorLocation(), Machine->GetActorLocation()) > WoundReach) { continue; }
		Kit->Works.Wind(Machine, WoundRate, 3600.f);        // as long as it stands
		if (UGloamFx* Fx = UGloamFx::Get(Caster)) { Fx->Ring(GloamKitLib::FeetOf(Machine), 90.f, 0.3f, EGloamElement::Ember); }
		return;
	}
}

float UGloamCrossHand::TurretReach(const UGloamSpellCaster* Caster)
{
	if (!Has(Caster, EGloamHeroClass::Clockwright, 2)) { return 1.f; }
	const TActorIterator<AGloamPlanets> Sky(Caster->GetWorld());
	return Sky ? GloamCrossHandLocal::OrbitReach : 1.f;
}

void UGloamCrossHand::Spark(UGloamSpellCaster& Caster, AGloamCreature& Victim)
{
	using namespace GloamCrossHandLocal;
	const AGloamCoil* Best = nullptr;
	double Nearest = MAX_dbl;
	for (TActorIterator<AGloamCoil> It(GetWorld()); It; ++It)
	{
		const double Far = FVector::Dist2D(It->GetActorLocation(), Victim.GetActorLocation());
		if (It->IsWorking() && Far < Nearest && Far <= It->GetPlan().Range && GloamKitLib::OpenBetween(this, It->GetActorLocation(), Victim.GetActorLocation())) { Nearest = Far; Best = *It; }
	}
	if (!Best) { return; }
	SparkRest = SparkEvery;
	const FVector Chest = UGloamSpellCaster::Raised(Victim.GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(Best->Tip() ? Best->Tip()->GetComponentLocation() : UGloamSpellCaster::Raised(Best->GetActorLocation()), Chest, 8.f, 0.15f, EGloamElement::Volt);
		Fx->Sparks(Chest, FVector::UpVector, 6, EGloamElement::Volt);
	}
	FGloamHit Hit;
	Hit.Amount = Caster.PowerDamage(SparkShare, EGloamElement::Volt);
	Hit.Element = EGloamElement::Volt;
	Hit.Origin = Best->GetActorLocation();
	const FGloamCredit Credit(&Caster, EGloamSpell::None);
	Caster.Strike(&Victim, Hit);
}
