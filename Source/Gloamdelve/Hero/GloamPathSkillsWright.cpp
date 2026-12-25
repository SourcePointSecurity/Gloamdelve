#include "Hero/GloamPathSkillsWright.h"

#include "Foes/GloamFoeShot.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Hero/GloamSpellActors.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWrightKit.h"
#include "Hero/GloamWrightWorks.h"
#include "Rules/GloamPathsWright.h"

#include "Engine/World.h"
#include "EngineUtils.h"

namespace GloamPathSkillsWrightLocal
{
	namespace Num = GloamPathsWright;

	const FLinearColor Brass(0.72f, 0.48f, 0.18f);
	const FLinearColor SteamTint(0.80f, 0.80f, 0.78f);

	constexpr float RivetSpeed = 2000.f;                        // these are those of the old skills
	constexpr float TurretSpeed = 1900.f;
	constexpr float MouseSpeed = 660.f;
	constexpr float OverRate = 1.6f;                            // what Overwind does to things that are no machines
	constexpr float Rings[3] = { 0.38f, 0.69f, 1.f };
	constexpr float RingTurns[3] = { 235.f, -175.f, 130.f };
	constexpr float BallTouch = 46.f;
	constexpr float BallRest = 0.45f;
	constexpr float PressGuard = 0.18f;                         // a second press this soon is a slip of the thumb
	constexpr float ShotFalls = 0.35f;                          // seconds a slowed shot stays in the air

	UGloamWrightKit* KitOf(const UGloamSpellCaster* From)
	{
		return From ? From->FindKit<UGloamWrightKit>() : nullptr;
	}

	void Steam(const UObject* Context, const FVector& At, int32 Count)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Context))
		{
			Fx->Motes(EGloamMote::Steam, At, FVector::UpVector, Count, 150.f, 0.8f, 1.1f, SteamTint);
		}
	}

	bool IsWakeful(const AGloamCreature* Who)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Who);
		return Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsUnaware();
	}

	// The nearest foe that is awake and can be reached. Nothing here starts a fight that the hero may want to avoid.
	AGloamCreature* NearestTo(const UGloamSpellCaster* Caster, const FVector& From, float Range, const AGloamCreature* Not = nullptr)
	{
		TArray<AGloamCreature*> Found;
		Caster->Gather(From, Range, Found);
		AGloamCreature* Best = nullptr;
		double Closest = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Found)
		{
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), From);
			if (Each != Not && Gap < Closest && IsWakeful(Each) && Caster->CanSee(From, Each))
			{
				Closest = Gap;
				Best = Each;
			}
		}
		return Best;
	}

	// Takes a share of a walk away. A rush or a leap is left alone: it has to end where its warning said.
	void Drag(AGloamCreature* Who, float Share, float DeltaTime)
	{
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Who);
		if (!Foe)
		{
			return;
		}
		const FVector Speed = GloamKitLib::Flat(Who->GetVelocity());
		const double Fast = Speed.Size2D();
		if (Fast > 5.0 && Fast <= GloamRules::Foe(Foe->GetKind()).Speed * 1.15)
		{
			GloamKitLib::Carry(Who, Speed * (-Share * DeltaTime));
		}
	}

	FGloamHit Scaled(const FGloamHit& Hit, float Share)
	{
		FGloamHit Out = Hit;
		Out.Amount *= Share;
		return Out;
	}

	void Boom(const UObject* Context, const FVector& At, float Size, EGloamElement Element, float Strength, EGloamCue Cue, float Pitch)
	{
		if (UGloamFx* Fx = UGloamFx::Get(Context))
		{
			Fx->Burst(UGloamSpellCaster::Raised(At), Size, Element, Strength);
			Fx->Ring(At, Size, 0.18f, Element);
			Fx->Scar(At, Size * 0.45f, Element);
			Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(At), FVector::UpVector, 14, 500.f, 0.9f, 1.f, Brass);
		}
		GloamKitLib::Say(Context, Cue, At, Pitch);
	}

	// What a rivet looks like, whichever path shoots it.
	FGloamBarbPlan RivetPlan(const UGloamSpellCaster* Caster, const FVector& Way, float Range, float Share)
	{
		FGloamBarbPlan Shot;
		Shot.From = GloamKitLib::Muzzle(Caster, Way);
		Shot.Direction = Way;
		Shot.Speed = RivetSpeed;
		Shot.Range = Range;
		Shot.Size = 0.85f;
		Shot.MeshScale = FVector(1.7, 1.0, 1.0);
		Shot.Colour = GloamElementColour(EGloamElement::Ember);
		Shot.Glow = 5.f;
		Shot.bTrail = true;
		Shot.Hit = Caster->HitOf(EGloamSpell::RivetShot, Share);
		Shot.Hit.PushSpeed = 60.f;
		return Shot;
	}

	void RivetLook(const UGloamSpellCaster* Caster, const FVector& Way, int32 Sparks, float Pitch)
	{
		const AGloamWizard* Me = Caster->GetWizard();
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			const FVector Hand = Me->HandAt(true);
			Fx->Motes(EGloamMote::Spark, Hand, Way, Sparks, 460.f, 0.3f, 0.7f, GloamElementColour(EGloamElement::Ember));
			Fx->Motes(EGloamMote::Steam, Hand, FVector::UpVector, 2, 80.f, 0.8f, 0.6f, SteamTint);
		}
		GloamKitLib::Say(Caster, EGloamCue::RivetShot, GloamKitLib::FeetOf(Me), Pitch * FMath::FRandRange(0.94f, 1.07f));
	}
}

// ---------------------------------------------------------------- What the kit asks

void FGloamWrightWorks::Wind(const AActor* Thing, float Share, float Seconds)
{
	const UWorld* World = Thing ? Thing->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	Windings.RemoveAll([Now](const FWinding& Each) { return !Each.Thing.IsValid() || Each.Until <= Now; });
	for (FWinding& Each : Windings)
	{
		if (Each.Thing.Get() == Thing && FMath::IsNearlyEqual(Each.Share, Share))
		{
			Each.Until = FMath::Max(Each.Until, Now + Seconds);
			return;
		}
	}
	FWinding& One = Windings.AddDefaulted_GetRef();
	One.Thing = Thing;
	One.Share = Share;
	One.Until = Now + Seconds;
}

void FGloamWrightWorks::Unwind(const AActor* Thing)
{
	Windings.RemoveAll([Thing](const FWinding& Each) { return Each.Thing.Get() == Thing; });
}

float FGloamWrightWorks::PaceOf(const AActor* Thing) const
{
	const UWorld* World = Thing ? Thing->GetWorld() : nullptr;
	if (!World)
	{
		return 1.f;
	}
	for (const TWeakObjectPtr<const AActor>& Each : Resting)
	{
		if (Each.Get() == Thing)
		{
			return 0.f;
		}
	}
	float Best = 1.f;
	const double Now = World->GetTimeSeconds();
	for (const FWinding& Each : Windings)
	{
		if (Each.Thing.Get() == Thing && Each.Until > Now)
		{
			Best = FMath::Max(Best, Each.Share);
		}
	}
	return SkyRadius > 0.f && FVector::Dist2D(Thing->GetActorLocation(), SkyAt) <= SkyRadius ? Best * SkyShare : Best;
}

AGloamCreature* FGloamWrightWorks::MarkedFrom(const UGloamSpellCaster* Caster, const FVector& From, float Range) const
{
	if (!Caster)
	{
		return nullptr;
	}
	const auto Good = [Caster, &From](AGloamCreature* Each, float Reach)
	{
		return Each && Each->IsUp() && FVector::Dist2D(Each->GetActorLocation(), From) < Reach + GloamKitLib::RadiusOf(Each) && Caster->CanSee(From, Each);
	};
	if (Good(Signal.Get(), Range + GloamPathsWright::SignalReach))
	{
		return Signal.Get();
	}
	return Good(Iron.Get(), Range) ? Iron.Get() : nullptr;
}

float FGloamWrightWorks::HarmTo(const AGloamCreature* Victim, EGloamSpell Which) const
{
	const bool bBuilt = Which == EGloamSpell::SpitterTurret || Which == EGloamSpell::ClockworkMice || Which == EGloamSpell::CoilPost
		|| Which == EGloamSpell::WalkingEngine || Which == EGloamSpell::MagnetCrank || Which == EGloamSpell::GreatOrrery;
	if (!Victim || !bBuilt)
	{
		return 1.f;
	}
	float Factor = 1.f;
	Factor += Signal.Get() == Victim ? SignalHarm : 0.f;
	Factor += Iron.Get() == Victim && Which != EGloamSpell::MagnetCrank ? IronHarm : 0.f;      // not for the magnet's own beats
	return Factor;
}

FVector FGloamWrightWorks::Bend(const UGloamSpellCaster* Caster, const FVector& Way, float Range) const
{
	const AGloamWizard* Me = Caster ? Caster->GetWizard() : nullptr;
	const AGloamCreature* Heart = Iron.Get();
	if (!Me || !Heart || !Heart->IsUp())
	{
		return Way;
	}
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Gap = GloamKitLib::FeetOf(Heart) - Feet;
	const FVector There = Gap.GetSafeNormal2D();
	const bool bNear = !There.IsNearlyZero() && Gap.Size2D() < Range + GloamKitLib::RadiusOf(Heart);
	return bNear && (There | Way) > 0.64 && Caster->CanSee(Feet, Heart) ? There : Way;         // within 50 degrees of the aim
}

float UGloamWrightKit::FilterHit(FGloamHit& Hit, AActor* Causer)
{
	float Amount = Hit.Amount * (1.f - Works.BeltCut);
	if (Works.Guards.Num() == 0 || Amount <= 0.f)
	{
		return Amount;
	}
	const FVector Feet = GloamKitLib::FeetOf(Hero());
	AGloamEngine* Shield = nullptr;
	double Closest = GloamPathsWright::GuardReach;
	for (const TWeakObjectPtr<AGloamEngine>& Entry : Works.Guards)
	{
		AGloamEngine* Each = Entry.Get();
		const double Gap = Each && Each->IsWorking() ? FVector::Dist2D(Each->GetActorLocation(), Feet) : TNumericLimits<double>::Max();
		if (Gap <= Closest)
		{
			Closest = Gap;
			Shield = Each;
		}
	}
	if (Shield)
	{
		// It has the hero's armour, and its own FilterHit counts it: what goes there is the blow as it came.
		FGloamHit Part = Hit;
		Part.Amount = Amount * GloamPathsWright::GuardCut;
		Part.PushSpeed = 0.f;
		Amount -= Part.Amount;
		if (UGloamFx* Fx = Hit.bStatus ? UGloamFx::Get(this) : nullptr)
		{
			Fx->Beam(UGloamSpellCaster::Raised(Feet), Shield->GetActorLocation(), 5.f, 0.12f, EGloamElement::Force);
		}
		Shield->TakeHit(Part, Causer);
	}
	return Amount;
}

float UGloamWrightKit::MoveFactor() const
{
	return Works.MakerWalk;
}

// Only what the hero's own hands do. A machine keeps the hit it was built with, so one built now would be stronger for all its life.
float UGloamWrightKit::DamageFactor(EGloamSpell Spell) const
{
	const bool bHands = Spell == EGloamSpell::None || Spell == EGloamSpell::RivetShot || Spell == EGloamSpell::ClockworkMice;
	return bHands ? 1.f + Works.MakerHarm : 1.f;
}

float UGloamWrightKit::HarmFactor(const AGloamCreature* Victim, EGloamSpell Which) const
{
	return Works.HarmTo(Victim, Which);
}

void UGloamWrightKit::Landed(AGloamCreature* Victim, const FGloamHit& Hit, float Dealt)
{
	Super::Landed(Victim, Hit, Dealt);
	if (Works.bHearsVolt && Hit.Element == EGloamElement::Volt && Works.Volts.Num() < 8 && Victim)
	{
		Works.Volts.Add(GloamKitLib::FeetOf(Victim));
	}
}

// ---------------------------------------------------------------- What all paths share

UClass* UGloamWrightPath::ClassOf(FName Id)
{
	if (Id == FName(TEXT("SignalRivet"))) { return UGloamSignalRivet::StaticClass(); }
	if (Id == FName(TEXT("HotHandful"))) { return UGloamHotHandful::StaticClass(); }
	if (Id == FName(TEXT("ShoulderTurret"))) { return UGloamShoulderTurretPath::StaticClass(); }
	if (Id == FName(TEXT("Mortar"))) { return UGloamMortarPath::StaticClass(); }
	if (Id == FName(TEXT("Gnawers"))) { return UGloamGnawersPath::StaticClass(); }
	if (Id == FName(TEXT("Parade"))) { return UGloamParadePath::StaticClass(); }
	if (Id == FName(TEXT("LiveBelt"))) { return UGloamLiveBelt::StaticClass(); }
	if (Id == FName(TEXT("StormJar"))) { return UGloamStormJar::StaticClass(); }
	if (Id == FName(TEXT("GreatTurn"))) { return UGloamGreatTurn::StaticClass(); }
	if (Id == FName(TEXT("WindTheMaker"))) { return UGloamWindTheMaker::StaticClass(); }
	if (Id == FName(TEXT("StandingGuard"))) { return UGloamStandingGuard::StaticClass(); }
	if (Id == FName(TEXT("WoundToRun"))) { return UGloamWoundToRun::StaticClass(); }
	if (Id == FName(TEXT("TurnedPole"))) { return UGloamTurnedPolePath::StaticClass(); }
	if (Id == FName(TEXT("HeartOfIron"))) { return UGloamHeartOfIron::StaticClass(); }
	if (Id == FName(TEXT("FixedSky"))) { return UGloamFixedSky::StaticClass(); }
	if (Id == FName(TEXT("ThrownPlanets"))) { return UGloamThrownPlanets::StaticClass(); }
	return nullptr;
}

int32 UGloamWrightPath::GrowthOf(const UObject* Context, EGloamSpell Spell)
{
	const UGloamHero* Who = UGloamGameInstance::HeroOf(Context);
	const int32* Rank = Who ? Who->Data().SpellRanks.Find(Spell) : nullptr;
	return Rank ? FMath::Clamp(*Rank - GloamPaths::FirstRank, 0, GloamPathsWright::MostGrowth) : 0;
}

UGloamWrightKit* UGloamWrightPath::Kit() const
{
	return GloamPathSkillsWrightLocal::KitOf(Caster);
}

FGloamWrightWorks* UGloamWrightPath::Works() const
{
	UGloamWrightKit* Own = Kit();
	return Own ? &Own->Works : nullptr;
}

FGloamHit UGloamWrightPath::MachineHit(float Share) const
{
	const UGloamWrightKit* Own = Kit();
	return Own ? Own->MachineHit(Row.Spell, Share) : FGloamHit();
}

void UGloamWrightPath::Add(AActor* Thing, EGloamMachine Kind) const
{
	if (UGloamWrightKit* Own = Kit())
	{
		Own->Add(Thing, Kind);
	}
}

bool UGloamWrightPath::SpendTight() const
{
	UGloamWrightKit* Own = Kit();
	return Own && Own->SpendTight();
}

void UGloamWrightPath::RivetHit(AGloamCreature* Victim, const FVector& At, int32 Rank) const
{
	if (UGloamWrightKit* Own = Kit())
	{
		Own->RivetHit(Victim, At, Rank);
	}
}

TArray<AActor*> UGloamWrightPath::Working() const
{
	TArray<AActor*> Out;
	if (const UGloamWrightKit* Own = Kit())
	{
		for (const UGloamWrightKit::FSlot& Each : Own->Machines)
		{
			if (UGloamWrightKit::IsWorking(Each.Thing.Get()))
			{
				Out.Add(Each.Thing.Get());
			}
		}
	}
	return Out;
}

void UGloamWrightPath::MakeNewest(AActor* Thing) const
{
	UGloamWrightKit* Own = Kit();
	const int32 At = Own ? Own->Machines.IndexOfByPredicate([Thing](const UGloamWrightKit::FSlot& Each) { return Each.Thing.Get() == Thing; }) : INDEX_NONE;
	if (At != INDEX_NONE)
	{
		const UGloamWrightKit::FSlot Slot = Own->Machines[At];
		Own->Machines.RemoveAt(At);
		Own->Machines.Add(Slot);
	}
}

bool UGloamWrightPath::IsWorking(const AActor* Thing)
{
	return UGloamWrightKit::IsWorking(Thing);
}

void UGloamWrightPath::FoldThing(AActor* Thing)
{
	UGloamWrightKit::FoldThing(Thing);
}

void UGloamWrightPath::MendThing(AActor* Thing, float AtLeast)
{
	if (AGloamMachine* Stands = ::Cast<AGloamMachine>(Thing))
	{
		Stands->Mend();
		Stands->Spring.Left = FMath::Max(Stands->Spring.Left, AtLeast);
	}
	else if (AGloamEngine* Walks = ::Cast<AGloamEngine>(Thing))
	{
		Walks->Mend();
		Walks->Spring.Left = FMath::Max(Walks->Spring.Left, AtLeast);
	}
}

void UGloamWrightPath::GiveTime(AGloamMachine* Thing, float Seconds)
{
	if (Thing)
	{
		Thing->Spring.Left += Seconds;
	}
}

AActor* UGloamWrightPath::MakeAnother(const AActor* Like, const FVector& At, float Seconds) const
{
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	if (const AGloamMachine* Stood = ::Cast<AGloamMachine>(Like))
	{
		FGloamMachinePlan Plan = Stood->Plan;
		Plan.At = At;
		Plan.Seconds = Seconds;
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AGloamMachine* Made = World->SpawnActor<AGloamMachine>(Stood->GetClass(), At, FRotator::ZeroRotator, Params);
		if (Made)
		{
			Made->Set(Caster, Plan);
			Add(Made, Plan.Kind);
		}
		return Made;
	}
	if (const AGloamEngine* Walked = ::Cast<AGloamEngine>(Like))
	{
		FGloamEnginePlan Plan = Walked->Plan;
		Plan.Seconds = Seconds;
		Plan.bEndless = false;
		AGloamEngine* Made = AGloamEngine::Start(Caster, Plan);
		Add(Made, EGloamMachine::Engine);
		return Made;
	}
	return nullptr;
}

void UGloamWrightPath::Lead(AGloamEngine* Boiler, AGloamCreature* Prey)
{
	if (Boiler)
	{
		Boiler->Prey = Prey;
	}
}

void UGloamWrightPath::Halt(AGloamEngine* Boiler, bool bHeld)
{
	if (Boiler)
	{
		// Rest ends by itself after a quarter of a second, counted from here.
		Boiler->Doing = bHeld ? AGloamEngine::EDoing::Rest : AGloamEngine::EDoing::Walk;
		Boiler->DoingTime = bHeld ? -5.f : 0.f;
		Boiler->bStruck = false;
		Boiler->StuckFor = 0.f;
	}
}

const FGloamLensEffect& UGloamWrightPath::Lens() const
{
	return GloamKitLib::LensOf(Caster, Row.Spell);
}

FGloamMachinePlan UGloamWrightPath::PlanOf(EGloamMachine Kind, const FGloamSpellNumbers& Numbers, int32 Rank) const
{
	FGloamMachinePlan Plan;
	Plan.Kind = Kind;
	Plan.Seconds = Numbers.Seconds;
	Plan.Range = Numbers.Range;
	Plan.Radius = Numbers.Radius;
	Plan.Rank = Rank;
	Plan.Hit = MachineHit();
	if (const AGloamWizard* Me = Hero())
	{
		Plan.Facing = Me->GetAim();
		Plan.At = Feet();
	}
	return Plan;
}

void UGloamWrightPath::Stand(UClass* Kind, FGloamMachinePlan Plan, int32 Count, float Apart) const
{
	const UGloamWrightKit* Own = Kit();
	UWorld* World = Caster ? Caster->GetWorld() : nullptr;
	if (!Own || !World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Plan.At = Own->PlaceFor(Index, Count, Apart);
		if (AGloamMachine* Thing = World->SpawnActor<AGloamMachine>(Kind, Plan.At, FRotator::ZeroRotator, Params))
		{
			Thing->Set(Caster, Plan);
			Add(Thing, Plan.Kind);
		}
	}
	GloamKitLib::Buzz(Caster, 0.3f, 0.09f);
}

template <typename T>
TArray<T*> UGloamWrightPath::Those() const
{
	TArray<T*> Out;
	for (AActor* Each : Working())
	{
		if (T* One = ::Cast<T>(Each))
		{
			Out.Add(One);
		}
	}
	return Out;
}

// ---------------------------------------------------------------- Rivet Shot: Signal Rivet

bool UGloamSignalRivet::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathSkillsWrightLocal;
	const FGloamWrightWorks* Told = Works();
	if (!Hero() || !Told)
	{
		return false;
	}
	const float Range = Numbers.Range > 0.f ? Numbers.Range : 1300.f;
	const FVector Way = Told->Bend(Caster, GloamKitLib::ShotAim(Caster, RivetSpeed), Range);
	FGloamBarbPlan Shot = RivetPlan(Caster, Way, Range, Num::SignalShare);
	Shot.FocusPerHit = FMath::Max(-Numbers.Mana, 0.f);
	const TWeakObjectPtr<UGloamSignalRivet> Weak(this);
	Shot.OnHit = [Weak, Rank](AGloamCreature* Victim, const FVector& At)
	{
		if (UGloamSignalRivet* Self = Weak.Get())
		{
			Self->Strike(Victim, At, Rank);
		}
	};
	const int32 Count = FMath::Max(Numbers.Count, 1);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Shot.Direction = FRotator(0.f, (Index - (Count - 1) * 0.5f) * 7.f, 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Shot);
	}
	RivetLook(Caster, Way, 6, 1.08f);
	GloamKitLib::Buzz(Caster, 0.14f, 0.04f);
	return true;
}

void UGloamSignalRivet::Strike(AGloamCreature* Victim, const FVector& At, int32 Rank)
{
	if (IsValid(Victim) && Victim->IsUp())
	{
		Mark(Victim, GloamPathsWright::SignalSeconds * Lens().LengthScale);
	}
	RivetHit(Victim, At, Rank);                                 // the third bursts, and from rank 10 every fourth winds a machine. Last: it may end the fight
}

void UGloamSignalRivet::Mark(AGloamCreature* Foe, float Seconds)
{
	FGloamWrightWorks* Told = Works();
	if (!Told || !Foe)
	{
		return;
	}
	Left = Seconds;
	LastAt = GloamKitLib::FeetOf(Foe);
	Told->Signal = Foe;
	Told->SignalHarm = GloamPathsWright::SignalHarm(K());
	if (Marked.Get() == Foe)
	{
		return;
	}
	Marked = Foe;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		if (Look != 0)
		{
			Fx->EndPool(Look);
		}
		Look = Fx->LockMark(Foe->GetRootComponent(), GloamKitLib::RadiusOf(Foe) + 26.f);
		Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(LastAt), FVector::UpVector, 8, 160.f, 0.8f, 0.9f, GloamPathSkillsWrightLocal::Brass);
	}
	GloamKitLib::Say(Caster, EGloamCue::MarkSet, LastAt, 1.2f);
}

void UGloamSignalRivet::Step(float DeltaTime)
{
	if (Left <= 0.f)
	{
		return;
	}
	Left -= DeltaTime;
	const AGloamCreature* Foe = Marked.Get();
	if (Foe && Foe->IsUp() && Left > 0.f)
	{
		LastAt = GloamKitLib::FeetOf(Foe);
		return;
	}
	const bool bFell = !Foe || !Foe->IsUp();
	const float Rest = Left;
	Clear();
	if (bFell && Rest > 0.f && RankNow() >= 10)
	{
		if (AGloamCreature* Next = GloamPathSkillsWrightLocal::NearestTo(Caster, LastAt, GloamPathsWright::PassReach))
		{
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Beam(UGloamSpellCaster::Raised(LastAt), UGloamSpellCaster::Raised(Next->GetActorLocation()), 5.f, 0.18f, EGloamElement::Force);
			}
			Mark(Next, FMath::Max(Rest, 1.5f));
		}
	}
}

void UGloamSignalRivet::Clear()
{
	if (UGloamFx* Fx = Look != 0 ? UGloamFx::Get(Caster) : nullptr)
	{
		Fx->EndPool(Look);
	}
	Look = 0;
	Left = 0.f;
	Marked.Reset();
	if (FGloamWrightWorks* Told = Works())
	{
		Told->Signal.Reset();
		Told->SignalHarm = 0.f;
	}
}

// ---------------------------------------------------------------- Rivet Shot: Hot Handful

bool UGloamHotHandful::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathSkillsWrightLocal;
	FGloamWrightWorks* Told = Works();
	if (!Hero() || !Told)
	{
		return false;
	}
	const float Range = (Numbers.Range > 0.f ? Numbers.Range : 1300.f) * Num::HandfulRange;
	const FVector From = Feet();
	const FVector Way = Told->Bend(Caster, GloamKitLib::ShotAim(Caster, RivetSpeed), Range);
	const int32 Count = Num::HandfulRivets + FMath::Max(Lens().Extra, 0);

	struct FHandful                                             // what the rivets of one handful know together
	{
		TMap<TWeakObjectPtr<AGloamCreature>, int32> Hits;
		int32 Paid = 0;
	};
	const TSharedRef<FHandful> Shared = MakeShared<FHandful>();
	const float Each = FMath::Max(-Numbers.Mana, 0.f) / 3.f;    // one Tension without lenses
	const TWeakObjectPtr<UGloamHotHandful> Weak(this);
	FGloamBarbPlan Shot = RivetPlan(Caster, Way, Range, Num::HandfulShare(K()));
	Shot.Size = 0.7f;
	Shot.Hit.PushSpeed = 0.f;
	Shot.OnHit = [Weak, Shared, Each, From, Rank](AGloamCreature* Victim, const FVector& At)
	{
		UGloamHotHandful* Self = Weak.Get();
		if (!Self)
		{
			return;
		}
		if (Shared->Paid < GloamPathsWright::HandfulTension)
		{
			++Shared->Paid;
			Self->Caster->GainMana(Each);
		}
		const int32 Struck = ++Shared->Hits.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Victim));
		Self->RivetHit(Victim, At, 1);                          // only so that the machines favour it: these rivets do not stick
		if (Rank >= 10 && Struck == GloamPathsWright::HandfulPushAt && IsValid(Victim) && Victim->IsUp()
			&& GloamKitLib::IsCommon(Victim) && GloamKitLib::CanBeMoved(Victim))
		{
			FGloamHit Shove;                                    // no harm, only the push
			Shove.bStatus = false;
			Shove.PushSpeed = GloamPathsWright::HandfulPush;
			Shove.Origin = From;
			Victim->TakeHit(Shove, Self->Hero());
		}
	};
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Off = (static_cast<float>(Index) / FMath::Max(Count - 1, 1) - 0.5f) * Num::HandfulDegrees;
		Shot.Direction = FRotator(0.f, Off, 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Shot);
	}

	// The rivets fly over a machine and wind it on their way.
	for (AActor* Thing : Working())
	{
		const FVector Gap = GloamKitLib::FeetOf(Thing) - From;
		const double Far = Gap.Size2D();
		const bool bMet = Far < Range && (Far < 60.0 || (Gap.GetSafeNormal2D() | Way) > FMath::Cos(FMath::DegreesToRadians(Num::HandfulDegrees * 0.5f + 5.f)));
		if (bMet && GloamKitLib::OpenBetween(Caster, From, GloamKitLib::FeetOf(Thing)))
		{
			Told->Wind(Thing, Num::HandfulWind, Num::HandfulWindSeconds);
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Sparks(GloamKitLib::FeetOf(Thing) + FVector(0.0, 0.0, 60.0), -Way, 6, EGloamElement::Ember);
			}
		}
	}
	RivetLook(Caster, Way, 16, 0.85f);
	GloamKitLib::Buzz(Caster, 0.22f, 0.05f);
	return true;
}

// ---------------------------------------------------------------- Things in a high arc

void AGloamWrightShell::Lob(UGloamSpellCaster* InCaster, const FVector& From, const FVector& To, float Seconds, float Height, FName Mesh, float Size,
	EGloamElement Element, TFunction<void(const FVector&)> InLand)
{
	AGloamWrightShell* Shell = InCaster ? GloamKitLib::Spawn<AGloamWrightShell>(InCaster->GetWorld(), From) : nullptr;
	if (!Shell)
	{
		return;
	}
	Shell->SourceCaster = InCaster;
	Shell->Land = MoveTemp(InLand);
	Shell->Start = From;
	Shell->Goal = GloamKitLib::Flat(To);
	Shell->Whole = FMath::Max(Seconds, 0.05f);
	Shell->High = Height;
	USceneComponent* Body = Shell->AddBody(Mesh, GloamElementColour(EGloamElement::Ember), Mesh == FName(TEXT("SM_FxShell")) ? 4.f : -1.f, FVector(Size));
	if (UGloamFx* Fx = UGloamFx::Get(Shell))
	{
		Fx->Trail(UGloamSpellCaster::MoteOf(Element), Body, 40.f, 0.8f, GloamElementColour(Element));
	}
	InCaster->Remember(Shell);
}

void AGloamWrightShell::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Source() || !Wielder())
	{
		Destroy();
		return;
	}
	if (bDown)
	{
		return;
	}
	Time += DeltaTime;
	const float Share = FMath::Clamp(Time / Whole, 0.f, 1.f);
	FVector At = FMath::Lerp(Start, Goal, static_cast<double>(Share));
	At.Z += FMath::Sin(Share * UE_PI) * High;
	SetActorLocationAndRotation(At, FRotator(-70.f + 140.f * Share, static_cast<float>((Goal - Start).Rotation().Yaw), Time * 300.f));
	if (Share < 1.f)
	{
		return;
	}
	bDown = true;
	SetActorHiddenInGame(true);
	const FGloamCredit Credit(Source(), this);
	const TFunction<void(const FVector&)> Do = MoveTemp(Land);
	if (Do)
	{
		Do(Goal);                                               // may end the fight, and this shell with it
	}
	if (!IsActorBeingDestroyed())
	{
		Destroy();
	}
}

// ---------------------------------------------------------------- Spitter Turret: Shoulder Turret

void AGloamShoulderTurret::Build()
{
	using namespace GloamPathSkillsWrightLocal;
	AddBody(TEXT("SM_MachTurretHead"), Brass, -1.f, FVector(0.55));
	BodyJoints[0]->SetRelativeLocation(FVector(-16.0, 24.0, 132.0));
}

AGloamCreature* AGloamShoulderTurret::Pick() const
{
	const UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	const UGloamWrightKit* Own = Kit();
	const FVector Here = GloamKitLib::FeetOf(Me);
	// Where the hero looks comes first. What sleeps is only shot at when the hero means it.
	AGloamCreature* Seen = GloamKitLib::Quarry(From, Plan.Range, 30.f);
	if (Seen && (GloamPathSkillsWrightLocal::IsWakeful(Seen) || Seen == Me->GetLocked()))
	{
		return Seen;
	}
	return bSteered ? nullptr : Own->PreyFor(Here, Plan.Range); // nobody has to steer with the right stick
}

void AGloamShoulderTurret::Work(float DeltaTime, float Rate)
{
	const AGloamWizard* Me = Wielder();
	if (!Me || !Source() || !Kit())
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(Me);
	SetActorLocation(Here);
	Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaTime, 13.f);
	ShotLeft -= DeltaTime * Rate;
	FVector Way = Me->GetAim();
	const bool bLoaded = ShotLeft <= 0.f && Risen() >= 1.f;
	const AGloamCreature* Victim = bLoaded ? Pick() : nullptr;
	if (Victim)
	{
		const FVector There = GloamKitLib::FeetOf(Victim);
		const double Flight = FVector::Dist2D(There, Here) / GloamPathSkillsWrightLocal::TurretSpeed;
		Way = (There + GloamKitLib::Flat(Victim->GetVelocity()) * Flight - Here).GetSafeNormal2D(UE_SMALL_NUMBER, Way);
	}
	const float Goal = static_cast<float>(Way.Rotation().Yaw);
	const float Yaw = Victim ? Goal : FMath::FixedTurn(static_cast<float>(GetActorRotation().Yaw), Goal, 540.f * DeltaTime);
	SetActorRotation(FRotator(0.f, Yaw, 0.f));
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		BodyJoints[0]->SetRelativeLocation(FVector(-16.f - 7.f * Recoil, 24.f, 132.f));
		BodyJoints[0]->SetRelativeRotation(FRotator(7.f * Recoil, 0.f, 0.f));
	}
	if (ShotLeft > 0.f)
	{
		return;
	}
	if (!Victim)
	{
		ShotLeft = 0.f;                                         // loaded: shoots as soon as somebody is there
		return;
	}
	ShotLeft += GloamPathsWright::ShoulderEvery;
	Shoot(Way);
}

void AGloamShoulderTurret::Shoot(const FVector& Way)
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamSpellCaster* From = Source();
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Side(-Way.Y, Way.X, 0.0);
	++Shots;
	const int32 Barrels = (Shots % 2 == 0 ? 2 : 1) + FMath::Max(GloamKitLib::LensOf(From, EGloamSpell::SpitterTurret).Extra, 0);
	FGloamBarbPlan Shot;
	Shot.Direction = Way;
	Shot.Speed = TurretSpeed;
	Shot.Range = Plan.Range + 80.f + Num::SignalReach;
	Shot.Size = 0.85f;
	Shot.Colour = Brass;
	Shot.Hit = Scaled(Plan.Hit, Num::ShoulderShare(UGloamWrightPath::GrowthOf(From, EGloamSpell::SpitterTurret)));
	Shot.Hit.PushSpeed = 35.f;
	const TWeakObjectPtr<UGloamWrightKit> Weak(Kit());
	Shot.OnHit = [Weak](AGloamCreature* Struck, const FVector& At)
	{
		if (UGloamWrightKit* Own = Weak.Get())
		{
			Own->NoteKill(Struck);
		}
	};
	for (int32 Index = 0; Index < Barrels; ++Index)
	{
		Shot.From = Here + Way * 30.f + Side * ((Index - (Barrels - 1) * 0.5f) * 22.f);
		AGloamBarb::Shoot(From, Shot);
	}
	Recoil = 1.f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Spark, Here + Way * 44.f + FVector(0.0, 0.0, 128.0), Way, 4 + 2 * Barrels, 420.f, 0.3f, 0.7f, GloamElementColour(EGloamElement::Ember));
	}
	GloamKitLib::Say(this, EGloamCue::TurretShot, Here, FMath::FRandRange(1.05f, 1.2f));
}

void AGloamShoulderTurret::Farewell()
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamSpellCaster* From = Source();
	UGloamWrightKit* Own = Kit();
	if (!From || !Own)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	if (From->HasPower(EGloamPower::SpareParts))
	{
		Own->DropMouse(Here);
	}
	if (Plan.Rank < 10)
	{
		return;
	}
	const AGloamCreature* Victim = Own->PreyFor(Here, 700.f);
	const FVector Goal = Victim ? GloamKitLib::FeetOf(Victim) : GloamKitLib::Footing(this, Here, Here + GetActorForwardVector() * 350.f);
	const float Size = Num::ShoulderSize * GloamKitLib::AreaOf(From, EGloamSpell::SpitterTurret);
	FGloamHit Blow = Scaled(Plan.Hit, Num::ShoulderBurst);
	Blow.PushSpeed = 300.f;
	const TWeakObjectPtr<UGloamWrightKit> Weak(Own);
	AGloamWrightShell::Lob(From, Here + FVector(0.0, 0.0, 130.0), Goal, 0.45f, 160.f, TEXT("SM_MachTurretHead"), 0.55f, EGloamElement::Ember,
		[Weak, Size, Blow](const FVector& At)
		{
			if (UGloamWrightKit* Hand = Weak.Get())
			{
				Boom(Hand, At, Size, EGloamElement::Ember, 1.3f, EGloamCue::MouseBurst, 0.75f);
				Hand->HurtRound(At, Size, Blow);
			}
		});
}

bool UGloamShoulderTurretPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const TArray<AGloamShoulderTurret*> Before = Those<AGloamShoulderTurret>();
	if (Caster->IsEcho())
	{
		for (AGloamShoulderTurret* Each : Before)
		{
			GiveTime(Each, 5.f);
		}
		return Before.Num() > 0;
	}
	if (!Hero())
	{
		return false;
	}
	for (AGloamShoulderTurret* Each : Before)
	{
		Each->Fold();                                           // there is only one
	}
	Stand(AGloamShoulderTurret::StaticClass(), PlanOf(EGloamMachine::Turret, Numbers, Rank), 1, 0.f);
	return true;
}

void UGloamShoulderTurretPath::Step(float DeltaTime)
{
	for (AGloamShoulderTurret* Each : Those<AGloamShoulderTurret>())
	{
		Each->bSteered = IsSteered();
	}
}

// ---------------------------------------------------------------- Spitter Turret: Mortar

void AGloamMortar::Build()
{
	using namespace GloamPathSkillsWrightLocal;
	AddBody(TEXT("SM_MachTurretBase"), Brass, -1.f, FVector(1.05, 1.05, 0.6));
	USceneComponent* Pipe = AddBody(TEXT("SM_MachTurretHead"), Brass, -1.f, FVector(0.9, 1.25, 1.25));
	Pipe->SetRelativeLocationAndRotation(FVector(0.0, 0.0, 48.0), FRotator(58.f, 0.f, 0.f));
}

AGloamCreature* AGloamMortar::Pick() const
{
	const UGloamSpellCaster* From = Source();
	const UGloamWrightKit* Own = Kit();
	const FVector Here = GloamKitLib::FeetOf(this);
	const auto Fits = [this, &Here](const AGloamCreature* Each)
	{
		const double Gap = FVector::Dist2D(Each->GetActorLocation(), Here);
		return Gap >= GloamPathsWright::MortarNear && Gap <= Plan.Range + GloamKitLib::RadiusOf(Each);
	};
	AGloamCreature* Known = Own->Favourite(Here, Plan.Range);
	if (Known && Fits(Known))
	{
		return Known;
	}
	// Over everything: walls do not matter. It takes the foe with the most company.
	TArray<AGloamCreature*> Found;
	From->Gather(Here, Plan.Range, Found);
	Found.RemoveAll([&Fits](const AGloamCreature* Each) { return !GloamPathSkillsWrightLocal::IsWakeful(Each) || !Fits(Each); });
	AGloamCreature* Best = nullptr;
	int32 Most = -1;
	const double Reach = Plan.Radius;
	for (AGloamCreature* Each : Found)
	{
		int32 Company = 0;
		for (const AGloamCreature* Other : Found)
		{
			Company += FVector::Dist2D(Each->GetActorLocation(), Other->GetActorLocation()) < Reach ? 1 : 0;
		}
		if (Company > Most)
		{
			Most = Company;
			Best = Each;
		}
	}
	return Best;
}

void AGloamMortar::Work(float DeltaTime, float Rate)
{
	Recoil = FMath::FInterpTo(Recoil, 0.f, DeltaTime, 6.f);
	if (BodyJoints.Num() > 1 && BodyJoints[1])
	{
		BodyJoints[1]->SetRelativeLocation(FVector(0.f, 0.f, 48.f - 12.f * Recoil));
	}
	ShotLeft -= DeltaTime * Rate;
	if (ShotLeft > 0.f || Risen() < 1.f || !Source() || !Kit())
	{
		return;
	}
	const AGloamCreature* Victim = Pick();
	if (!Victim)
	{
		ShotLeft = 0.15f;
		return;
	}
	ShotLeft = GloamPathsWright::MortarEvery;
	Fire(GloamKitLib::FeetOf(Victim) + GloamKitLib::Flat(Victim->GetVelocity()) * (GloamPathsWright::MortarFlight * 0.6f));
}

void AGloamMortar::Fire(const FVector& To)
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamSpellCaster* From = Source();
	const FVector Here = GloamKitLib::FeetOf(this);
	const FVector Way = (To - Here).GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
	SetActorRotation(FRotator(0.0, Way.Rotation().Yaw, 0.0));
	Recoil = 1.f;
	const float Size = Plan.Radius;
	FGloamHit Blow = Scaled(Plan.Hit, Num::MortarShare(UGloamWrightPath::GrowthOf(From, EGloamSpell::SpitterTurret)));
	Blow.PushSpeed = 120.f;
	const float Heat = Plan.Hit.Amount * Num::MortarFire;
	const TWeakObjectPtr<UGloamWrightKit> Weak(Kit());
	const TWeakObjectPtr<UGloamSpellCaster> Hand(From);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Smoke, Here + FVector(0.0, 0.0, 90.0), FVector::UpVector, 6, 240.f, 0.4f, 1.4f, FLinearColor(0.16f, 0.14f, 0.13f));
		Fx->Motes(EGloamMote::Spark, Here + Way * 20.f + FVector(0.0, 0.0, 90.0), FVector::UpVector, 8, 520.f, 0.4f, 0.8f, GloamElementColour(EGloamElement::Ember));
		Fx->Ring(GloamKitLib::Flat(To), Size, Num::MortarFlight, Plan.Hit.Element);
	}
	GloamKitLib::Say(this, EGloamCue::TurretShot, Here, 0.55f);
	AGloamWrightShell::Lob(From, Here + FVector(0.0, 0.0, 80.0), To, Num::MortarFlight, 620.f, TEXT("SM_FxShell"), 0.6f, EGloamElement::Ember,
		[Weak, Hand, Size, Blow, Heat](const FVector& At)
		{
			UGloamWrightKit* Own = Weak.Get();
			UGloamSpellCaster* By = Hand.Get();
			if (!Own || !By)
			{
				return;
			}
			Boom(Own, At, Size, EGloamElement::Ember, 1.2f, EGloamCue::MouseBurst, 0.7f);
			if (AGloamGround* Floor = GloamKitLib::Spawn<AGloamGround>(By->GetWorld(), At))
			{
				FGloamGroundPlan Burn;
				Burn.Element = EGloamElement::Ember;
				Burn.Radius = Size * 0.9f;
				Burn.Seconds = GloamPathsWright::MortarFireSeconds;
				Burn.TickDamage = Heat;
				Burn.bStatus = false;
				Floor->Lay(By, Burn);
				By->Remember(Floor);
			}
			Own->HurtRound(At, Size, Blow);                     // last: it may end the fight
		});
}

void AGloamMortar::Farewell()
{
	UGloamSpellCaster* From = Source();
	UGloamWrightKit* Own = Kit();
	if (!From || !Own)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	if (From->HasPower(EGloamPower::SpareParts))
	{
		Own->DropMouse(Here);
	}
	const AGloamCreature* Victim = Plan.Rank >= 10 ? Pick() : nullptr;
	for (int32 Index = 0; Victim && Index < GloamPathsWright::MortarLast; ++Index)
	{
		const FVector Off = FRotator(0.f, 120.f * Index, 0.f).Vector() * (Plan.Radius * 0.5f);
		Fire(GloamKitLib::FeetOf(Victim) + Off);
	}
}

bool UGloamMortarPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	if (Caster->IsEcho())
	{
		const TArray<AGloamMortar*> Now = Those<AGloamMortar>();
		if (Now.Num() > 0)
		{
			GiveTime(Now.Last(), 5.f);
		}
		return Now.Num() > 0;
	}
	if (!Hero())
	{
		return false;
	}
	FGloamMachinePlan Plan = PlanOf(EGloamMachine::Turret, Numbers, Rank);
	Plan.Range = Numbers.Range * MortarRange;
	Plan.Radius = MortarSize * Lens().AreaScale;
	const int32 Count = SpendTight() ? 2 : 1;
	Stand(AGloamMortar::StaticClass(), Plan, Count, 140.f);
	const TArray<AGloamMortar*> Now = Those<AGloamMortar>();
	const int32 Most = MortarMost + FMath::Max(Lens().Extra, 0);
	for (int32 Index = 0; Index < Now.Num() - Most; ++Index)
	{
		Now[Index]->Fold();
	}
	return true;
}

// ---------------------------------------------------------------- Clockwork Mice: Gnawers

AGloamGnawer* AGloamGnawer::Let(UGloamSpellCaster* InCaster, const FGloamMousePlan& InPlan, bool bInBursts)
{
	using namespace GloamPathSkillsWrightLocal;
	const FVector Way = InPlan.Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	AGloamGnawer* Mouse = InCaster ? GloamKitLib::Spawn<AGloamGnawer>(InCaster->GetWorld(), GloamKitLib::Flat(InPlan.At), Way.Rotation()) : nullptr;
	if (!Mouse)
	{
		return nullptr;
	}
	Mouse->SourceCaster = InCaster;
	Mouse->Plan = InPlan;
	Mouse->Heading = Way;
	Mouse->bBursts = bInBursts;
	Mouse->LookLeft = 0.1f;
	Mouse->Beat = 0.08f * InPlan.Number;                        // never all at one time
	Mouse->AddBody(TEXT("SM_MachMouse"), Brass, -1.f, FVector(1.15));
	InCaster->Remember(Mouse);
	return Mouse;
}

void AGloamGnawer::Look()
{
	const AGloamCreature* Known = Prey.Get();
	if (Known && Known->IsUp())
	{
		return;
	}
	bHangs = false;
	const UGloamSpellCaster* From = Source();
	const FVector Here = GloamKitLib::FeetOf(this);
	const UGloamWrightKit* Own = GloamPathSkillsWrightLocal::KitOf(From);
	Prey = Own ? Own->Favourite(Here, Plan.Range) : nullptr;    // all on the one the hero means: that is what they are for
	if (Prey.IsValid())
	{
		return;
	}
	TArray<AGloamCreature*> Found;
	From->Gather(Here, Plan.Range, Found);
	AGloamCreature* Best = nullptr;
	double BestScore = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		// The large ones are worth a longer way.
		const double Score = FVector::Dist2D(Each->GetActorLocation(), Here) * (GloamKitLib::IsCommon(Each) ? 1.0 : 0.4);
		if (Score < BestScore && From->CanSee(Here, Each))
		{
			BestScore = Score;
			Best = Each;
		}
	}
	Prey = Best;
}

void AGloamGnawer::Tick(float DeltaTime)
{
	using namespace GloamPathSkillsWrightLocal;
	Super::Tick(DeltaTime);
	const UGloamWrightKit* Own = KitOf(Source());
	if (!Own || !Wielder())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source(), this);
	Age += DeltaTime * (bHangs ? 1.f : 0.35f);                  // the way there costs little of its time
	if (Age >= Plan.Seconds)
	{
		Burst();
		return;
	}
	LookLeft -= DeltaTime;
	if (LookLeft <= 0.f)
	{
		LookLeft = 0.12f;
		Look();
	}
	const float Pace = Own->IsOverwound() ? OverRate : 1.f;
	const FVector Here = GloamKitLib::FeetOf(this);
	const AGloamCreature* Victim = Prey.Get();
	const bool bLives = Victim && Victim->IsUp();
	bHangs = bHangs && bLives;
	if (bHangs)
	{
		const FVector Out = FRotator(0.f, 72.f * Plan.Number + 20.f * FMath::Sin(Age * 2.f), 0.f).Vector();
		const FVector At = GloamKitLib::FeetOf(Victim) + Out * (GloamKitLib::RadiusOf(Victim) * 0.85f) + FVector(0.0, 0.0, 34.0 + 9.0 * (Plan.Number % 3));
		SetActorLocationAndRotation(At, FRotator(35.f + 9.f * FMath::Sin(Age * 40.f), static_cast<float>((-Out).Rotation().Yaw), 0.f));
		Beat -= DeltaTime * Pace;
		if (Beat <= 0.f)
		{
			Beat += Num::GnawEvery;
			Bite();
		}
		return;
	}
	const FVector Goal = bLives ? GloamKitLib::FeetOf(Victim)
		: GloamKitLib::FeetOf(Wielder()) + FRotator(0.f, Age * 420.f + Plan.Number * 72.f, 0.f).Vector() * 190.0;
	const FVector Way = GloamKitLib::Steer(this, Here, (Goal - Here).GetSafeNormal2D(UE_SMALL_NUMBER, Heading), 60.f, Plan.Number % 2 == 1);
	const float Yaw = FMath::FixedTurn(static_cast<float>(Heading.Rotation().Yaw), static_cast<float>(Way.Rotation().Yaw), 760.f * Pace * DeltaTime);
	Heading = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector Next = GloamKitLib::Footing(this, Here, Here + Heading * (MouseSpeed * Pace * DeltaTime));
	SetActorLocationAndRotation(Next, FRotator(0.f, Yaw, 0.f));
	if (bLives && FVector::Dist2D(Next, Victim->GetActorLocation()) < GloamKitLib::RadiusOf(Victim) + 36.f)
	{
		bHangs = true;
		GloamKitLib::Say(this, EGloamCue::MachineBuild, Next, 1.8f);
	}
}

void AGloamGnawer::Bite()
{
	using namespace GloamPathSkillsWrightLocal;
	AGloamCreature* Victim = Prey.Get();
	UGloamWrightKit* Own = KitOf(Source());
	if (!Victim || !Own)
	{
		return;
	}
	FGloamHit Hit = Scaled(Plan.Hit, Num::GnawShare(UGloamWrightPath::GrowthOf(Source(), EGloamSpell::ClockworkMice)));
	Hit.Origin = GloamKitLib::FeetOf(this);
	Hit.bStatus = Bites++ % 2 == 0;                             // these fill the stagger bar little by little; every bite would only flicker
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Chip, GetActorLocation(), FVector::UpVector, 2, 190.f, 0.8f, 0.6f, Brass);
	}
	Own->Hurt(Victim, Hit);                                     // last: it may end the fight
}

void AGloamGnawer::Burst()
{
	using namespace GloamPathSkillsWrightLocal;
	const FVector Here = GloamKitLib::FeetOf(this);
	UGloamWrightKit* Own = KitOf(Source());
	if (bBursts && Own)
	{
		FGloamHit Blow = Scaled(Plan.Hit, Num::GnawBurst);
		Blow.PushSpeed = 120.f;
		SetActorHiddenInGame(true);
		Boom(this, Here, Plan.Radius, Plan.Hit.Element, 0.9f, EGloamCue::MouseBurst, FMath::FRandRange(1.05f, 1.25f));
		Own->HurtRound(Here, Plan.Radius, Blow);
	}
	else
	{
		Steam(this, Here + FVector(0.0, 0.0, 30.0), 5);
		GloamKitLib::Say(this, EGloamCue::MachineFold, Here, 1.6f);
	}
	if (!IsActorBeingDestroyed())
	{
		Destroy();
	}
}

bool UGloamGnawersPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathSkillsWrightLocal;
	const AGloamWizard* Me = Hero();
	if (!Me)
	{
		return false;
	}
	const FVector From = Feet();
	const FVector Way = Me->GetAim();
	const int32 Count = Caster->IsEcho() ? 1 : FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1);
	FGloamMousePlan Plan;
	Plan.Range = Numbers.Range;
	Plan.Radius = Numbers.Radius;
	Plan.Seconds = Numbers.Seconds * Num::GnawSeconds;
	Plan.Hit = MachineHit();
	Mice.RemoveAll([](const TWeakObjectPtr<AGloamGnawer>& Each) { return !Each.IsValid(); });
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Plan.Number = Index;
		Plan.Way = FRotator(0.f, (Index - (Count - 1) * 0.5f) * FMath::Min(34.f, 200.f / Count), 0.f).RotateVector(Way);
		Plan.At = GloamKitLib::Footing(Caster, From, From + Plan.Way * 55.f);
		Mice.Add(AGloamGnawer::Let(Caster, Plan, Rank >= 10));
	}
	GloamKitLib::Say(Caster, EGloamCue::MachineBuild, From, 1.6f);
	GloamKitLib::Buzz(Caster, 0.2f, 0.07f);
	return true;
}

void UGloamGnawersPath::Step(float DeltaTime)
{
	if (Mice.Num() == 0)
	{
		return;
	}
	TMap<AGloamCreature*, int32> Held;
	for (int32 Index = Mice.Num() - 1; Index >= 0; --Index)
	{
		const AGloamGnawer* Mouse = Mice[Index].Get();
		if (!Mouse)
		{
			Mice.RemoveAtSwap(Index);
			continue;
		}
		if (AGloamCreature* Foe = Mouse->Bitten())
		{
			++Held.FindOrAdd(Foe);
		}
	}
	for (const TPair<AGloamCreature*, int32>& Each : Held)
	{
		if (IsValid(Each.Key) && Each.Key->IsUp())
		{
			GloamPathSkillsWrightLocal::Drag(Each.Key, FMath::Min(GloamPathsWright::GnawSlow * Each.Value, GloamPathsWright::GnawSlowMost), DeltaTime);
		}
	}
}

// ---------------------------------------------------------------- Clockwork Mice: Parade

AGloamWaitingMouse* AGloamWaitingMouse::Sit(UGloamSpellCaster* InCaster, const FVector& At, const FVector& Facing, float Seconds, bool bInReturns)
{
	AGloamWaitingMouse* Mouse = InCaster ? GloamKitLib::Spawn<AGloamWaitingMouse>(InCaster->GetWorld(), GloamKitLib::Flat(At), Facing.Rotation()) : nullptr;
	if (!Mouse)
	{
		return nullptr;
	}
	Mouse->SourceCaster = InCaster;
	Mouse->Stays = Seconds;
	Mouse->bReturns = bInReturns;
	Mouse->Age = FMath::FRandRange(0.f, 0.3f);
	Mouse->AddBody(TEXT("SM_MachMouse"), GloamPathSkillsWrightLocal::Brass, -1.f, FVector(1.15));
	InCaster->Remember(Mouse);
	return Mouse;
}

void AGloamWaitingMouse::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	if (!From || !Me)
	{
		Destroy();
		return;
	}
	Age += DeltaTime;
	const FVector Here = GloamKitLib::FeetOf(this);
	if (!bHome)
	{
		// Sits up now and then and looks about.
		if (BodyJoints.Num() > 0 && BodyJoints[0])
		{
			const float Up = FMath::Max(FMath::Sin(Age * 1.7f + static_cast<float>(Here.X)), 0.f);
			BodyJoints[0]->SetRelativeRotation(FRotator(24.f * Up, 14.f * FMath::Sin(Age * 0.9f), 0.f));
		}
		if (Age < Stays)
		{
			return;
		}
		if (!bReturns)
		{
			GloamPathSkillsWrightLocal::Steam(this, Here + FVector(0.0, 0.0, 30.0), 5);
			Destroy();
			return;
		}
		bHome = true;
	}
	const FVector Goal = GloamKitLib::FeetOf(Me);
	const FVector Way = (Goal - Here).GetSafeNormal2D();
	SetActorLocationAndRotation(Here + Way * (900.f * DeltaTime), Way.Rotation());
	if (FVector::Dist2D(Goal, Here) < 70.0 || Age > Stays + 4.f)
	{
		From->GainMana(GloamPathsWright::ParadeTension * From->GiftScale(EGloamSpell::ClockworkMice));
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Goal), FVector::UpVector, 6, 150.f, 0.8f, 0.9f, GloamPathSkillsWrightLocal::Brass);
		}
		Destroy();
	}
}

bool UGloamParadePath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	if (!Hero())
	{
		return false;
	}
	const FVector Middle = Feet();
	const int32 Count = Caster->IsEcho() ? 1 : FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1);
	const float First = FMath::FRandRange(0.f, 360.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Out = FRotator(0.f, First + 360.f * Index / Count, 0.f).Vector();
		const FVector At = GloamKitLib::Footing(Caster, Middle, Middle + Out * ParadeRing);
		if (AGloamWaitingMouse* Mouse = AGloamWaitingMouse::Sit(Caster, At, Out, Numbers.Seconds * ParadeSeconds, Rank >= 10))
		{
			Waiting.Add(Mouse);
		}
	}
	Waiting.RemoveAll([](const TWeakObjectPtr<AGloamWaitingMouse>& Each) { return !Each.IsValid() || !Each->Waits(); });
	while (Waiting.Num() > ParadeMost)
	{
		AGloamWaitingMouse* Old = Waiting[0].Get();
		Waiting.RemoveAt(0);
		if (Old)
		{
			Old->Destroy();
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Middle, ParadeRing, 0.3f, Caster->ElementOf(Row.Spell));
	}
	GloamKitLib::Say(Caster, EGloamCue::MachineBuild, Middle, 1.4f);
	GloamKitLib::Buzz(Caster, 0.2f, 0.07f);
	return true;
}

void UGloamParadePath::Step(float DeltaTime)
{
	using namespace GloamPathsWright;
	LookLeft -= DeltaTime;
	ForgetLeft -= DeltaTime;
	if (ForgetLeft <= 0.f)
	{
		ForgetLeft = 2.5f;                                      // by now they have burst
		Sent.Reset();
	}
	if (LookLeft > 0.f || Waiting.Num() == 0 || !Hero())
	{
		return;
	}
	LookLeft = 0.08f;
	const float Notice = ParadeNotice * Lens().LengthScale;
	for (int32 Index = 0; Index < Waiting.Num(); ++Index)
	{
		AGloamWaitingMouse* Mouse = Waiting[Index].Get();
		if (!Mouse || !Mouse->Waits())
		{
			Waiting.RemoveAt(Index--);
			continue;
		}
		const FVector Here = GloamKitLib::FeetOf(Mouse);
		TArray<AGloamCreature*> Near;
		Caster->Gather(Here, Notice, Near);
		AGloamCreature* Prey = nullptr;
		double Closest = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Near)
		{
			const int32* Already = Sent.Find(TWeakObjectPtr<AGloamCreature>(Each));
			const int32 Enough = GloamKitLib::IsCommon(Each) ? 2 : ParadeMost;
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), Here);
			if (Gap < Closest && (!Already || *Already < Enough) && GloamPathSkillsWrightLocal::IsWakeful(Each) && Caster->CanSee(Here, Each))
			{
				Closest = Gap;
				Prey = Each;
			}
		}
		if (!Prey)
		{
			continue;
		}
		++Sent.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Prey));
		Waiting.RemoveAt(Index);
		Mouse->Destroy();
		const FGloamSpellNumbers Numbers = NumbersNow();
		const FGloamCredit Credit(Caster, Row.Spell);
		FGloamMousePlan Plan;                                   // from here on it is an ordinary mouse
		Plan.At = Here;
		Plan.Way = GloamKitLib::FeetOf(Prey) - Here;
		Plan.Range = FMath::Max(Notice + 250.f, 500.f);
		Plan.Radius = Numbers.Radius * ParadeSize;
		Plan.Seconds = 6.f;
		Plan.EmberSeconds = RankNow() >= 10 ? 3.f * Lens().LengthScale : 0.f;
		Plan.Hit = MachineHit(ParadeShare(K()));
		AGloamMouse::Let(Caster, Plan);
		GloamKitLib::Say(Caster, EGloamCue::MachineBuild, Here, 1.9f);
		return;                                                 // one at a time, so that they come as a parade
	}
}

void UGloamParadePath::Clear()
{
	const TArray<TWeakObjectPtr<AGloamWaitingMouse>> Before = MoveTemp(Waiting);
	Waiting.Reset();
	Sent.Reset();
	for (const TWeakObjectPtr<AGloamWaitingMouse>& Each : Before)
	{
		if (AGloamWaitingMouse* Mouse = Each.Get())
		{
			Mouse->Destroy();
		}
	}
}

// ---------------------------------------------------------------- Coil Post: Live Belt

void AGloamBeltPost::Build()
{
	AddBody(TEXT("SM_MachCoilPost"), GloamPathSkillsWrightLocal::Brass, -1.f, FVector(0.9, 0.9, 0.8));
	USceneComponent* Tip = AddBody(TEXT("SM_FxOrreryBall"), GloamElementColour(Plan.Hit.Element), 5.f, FVector(0.36));
	Tip->SetRelativeLocation(FVector(0.0, 0.0, 136.0));
}

void AGloamBeltPost::Work(float DeltaTime, float Rate)
{
	Flash = FMath::FInterpTo(Flash, 0.f, DeltaTime, 7.f);
	if (BodyJoints.Num() > 1 && BodyJoints[1])
	{
		BodyJoints[1]->SetRelativeScale3D(FVector(0.36f + 0.04f * FMath::Sin(Age * 9.f * Rate) + 0.3f * Flash));
	}
}

bool UGloamLiveBelt::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	if (Caster->IsEcho())
	{
		Beat();
		return Lines.Num() > 0;
	}
	if (!Hero())
	{
		return false;
	}
	FGloamMachinePlan Plan = PlanOf(EGloamMachine::Post, Numbers, Rank);
	Plan.Range = Numbers.Range * BeltReach;
	Plan.Radius = Numbers.Radius * BeltWidth;
	Stand(AGloamBeltPost::StaticClass(), Plan, FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1), 260.f);
	GloamKitLib::Say(Caster, EGloamCue::CoilHum, Feet(), 1.1f);
	WeaveLeft = 0.f;
	return true;
}

void UGloamLiveBelt::Weave()
{
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const AGloamWizard* Me = Hero();
	const TArray<AGloamBeltPost*> Posts = Those<AGloamBeltPost>();
	const int32 Most = GloamPathsWright::BeltLines(K());
	TArray<AGloamBeltPost*> Wanted;                             // the newest ones that reach the hero
	for (int32 Index = Posts.Num() - 1; Index >= 0 && Wanted.Num() < Most; --Index)
	{
		if (FVector::Dist2D(Posts[Index]->GetActorLocation(), Me->GetActorLocation()) <= Posts[Index]->GetPlan().Range
			&& GloamKitLib::OpenBetween(Caster, Posts[Index]->GetActorLocation(), Me->GetActorLocation()))
		{
			Wanted.Add(Posts[Index]);
		}
	}
	for (int32 Index = Lines.Num() - 1; Index >= 0; --Index)
	{
		if (Wanted.Remove(Lines[Index].Post.Get()) == 0)
		{
			if (Fx)
			{
				Fx->EndPool(Lines[Index].Look);
			}
			Lines.RemoveAt(Index);
		}
	}
	for (AGloamBeltPost* Each : Wanted)
	{
		FLine& Arc = Lines.AddDefaulted_GetRef();
		Arc.Post = Each;
		Arc.Look = Fx ? Fx->Chain(Each->Crown(), Me->GetRootComponent(), Each->GetPlan().Hit.Element) : 0;
	}
	if (FGloamWrightWorks* Told = Works())
	{
		Told->BeltCut = Lines.Num() >= 2 && RankNow() >= 10 ? GloamPathsWright::BeltCut : 0.f;
	}
}

void UGloamLiveBelt::Step(float DeltaTime)
{
	const FGloamWrightWorks* Told = Works();
	if (!Hero() || !Told)
	{
		return;
	}
	WeaveLeft -= DeltaTime;
	if (WeaveLeft <= 0.f || Lines.ContainsByPredicate([](const FLine& Each) { return !IsWorking(Each.Post.Get()); }))
	{
		WeaveLeft = 0.1f;
		Weave();
	}
	if (Lines.Num() == 0)
	{
		BeatLeft = FMath::Min(BeatLeft, 0.1f);
		return;
	}
	const UGloamWrightKit* Own = Kit();
	float Pace = Told->PaceOf(Lines[0].Post.Get()) * (Own->IsOverwound() ? 1.f + FGloamSpring::OverGain : 1.f);
	Pace = FMath::Min(Pace, FGloamWrightWorks::MostRate);
	BeatLeft -= DeltaTime * Pace;
	if (BeatLeft <= 0.f)
	{
		BeatLeft += GloamPathsWright::BeltEvery;
		Beat();
	}
}

// All lines beat together and strike everybody once, however many of them cross there.
void UGloamLiveBelt::Beat()
{
	UGloamWrightKit* Own = Kit();
	AGloamWizard* Me = Hero();
	if (!Own || !Me || Lines.Num() == 0)
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const FVector Home = Feet();
	FGloamHit Hit;
	TArray<AGloamCreature*> Victims;
	int32 Rank = 0;
	for (const FLine& Each : Lines)
	{
		AGloamBeltPost* Post = Each.Post.Get();
		if (!Post || !Post->IsWorking())
		{
			continue;
		}
		Post->Flare();
		Hit = Post->GetPlan().Hit;
		Rank = Post->GetPlan().Rank;
		for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, GloamKitLib::FeetOf(Post), Home, Post->GetPlan().Radius))
		{
			Victims.AddUnique(Foe);
		}
		if (Fx && Post->Crown())
		{
			Fx->Beam(Post->Crown()->GetComponentLocation(), UGloamSpellCaster::Raised(Home), 9.f, 0.14f, Hit.Element);
		}
	}
	if (Victims.Num() == 0)
	{
		return;
	}
	Hit.Amount *= GloamPathsWright::BeltShare(K());
	Hit.bStatus = (Caster->HasPower(EGloamPower::LiveWire) && FMath::FRand() <= Caster->PowerShare(EGloamPower::LiveWire)) || Lens().Element != EGloamElement::Count;       // as with the old arcs
	GloamKitLib::Say(Caster, EGloamCue::CoilHum, Victims[0]->GetActorLocation(), FMath::FRandRange(1.15f, 1.35f));
	for (AGloamCreature* Foe : Victims)
	{
		if (!IsValid(Foe) || !Foe->IsUp())
		{
			continue;
		}
		if (Fx)
		{
			Fx->Sparks(UGloamSpellCaster::Raised(Foe->GetActorLocation()), FVector::UpVector, 5, Hit.Element);
		}
		Hit.Origin = Foe->GetActorLocation();
		Own->Hurt(Foe, Hit);
		if (Rank >= 5 && IsValid(Foe) && Foe->IsUp())
		{
			FGloamHit Slow;                                     // no harm, only the slowness of a chill, as with the old arcs
			Slow.Element = EGloamElement::Brine;
			Slow.Origin = Foe->GetActorLocation();
			Foe->TakeHit(Slow, Me);
		}
	}
}

void UGloamLiveBelt::Clear()
{
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		for (const FLine& Each : Lines)
		{
			Fx->EndPool(Each.Look);
		}
	}
	Lines.Reset();
	if (FGloamWrightWorks* Told = Works())
	{
		Told->BeltCut = 0.f;
	}
}

// ---------------------------------------------------------------- Coil Post: Storm Jar

void AGloamJarPost::Build()
{
	AddBody(TEXT("SM_MachCoilPost"), GloamPathSkillsWrightLocal::Brass, -1.f, FVector(1.15, 1.15, 0.62));
	USceneComponent* Ball = AddBody(TEXT("SM_FxOrreryBall"), GloamElementColour(Plan.Hit.Element), 6.f, FVector(0.2));
	Ball->SetRelativeLocation(FVector(0.0, 0.0, 112.0));
}

float AGloamJarPost::Full() const
{
	// A Long lens of quality 1 gives a second more, each quality above a quarter of one.
	const float Longer = GloamKitLib::LensOf(Source(), EGloamSpell::CoilPost).LengthScale - 1.f;
	return GloamPathsWright::JarFull + FMath::Max(Longer, 0.f) * 5.f;
}

bool AGloamJarPost::IsFull() const
{
	return Stood >= Full();
}

void AGloamJarPost::Work(float DeltaTime, float Rate)
{
	Stood += DeltaTime * Rate;
	const float Share = FMath::Clamp(Stood / Full(), 0.f, 1.f);
	if (BodyJoints.Num() > 1 && BodyJoints[1])
	{
		BodyJoints[1]->SetRelativeScale3D(FVector(0.2f + 0.62f * Share + 0.03f * FMath::Sin(Age * (6.f + 22.f * Share))));
	}
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Fx && FMath::FRand() < DeltaTime * (1.f + 9.f * Share))
	{
		Fx->Sparks(GetActorLocation() + FVector(0.0, 0.0, 112.0), FVector::UpVector, 3, Plan.Hit.Element);
	}
	if (Share >= 1.f && !bShone)
	{
		// It says how far it will reach at the moment it is at its best.
		bShone = true;
		if (Fx)
		{
			Fx->Ring(GetActorLocation(), GloamPathsWright::JarSize * GloamKitLib::AreaOf(Source(), EGloamSpell::CoilPost), 0.45f, Plan.Hit.Element);
		}
		GloamKitLib::Say(this, EGloamCue::CoilHum, GetActorLocation(), 1.6f);
		GloamKitLib::Buzz(this, 0.18f, 0.06f);
	}
}

bool AGloamJarPost::LetGo()
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamSpellCaster* From = Source();
	UGloamWrightKit* Own = Kit();
	if (!From || !Own || !IsWorking())
	{
		return false;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	const float Size = Num::JarSize * GloamKitLib::AreaOf(From, EGloamSpell::CoilPost);
	const float Held = FMath::Min(Stood, Full());
	const bool bFull = IsFull();
	FGloamHit Blow = Scaled(Plan.Hit, Num::JarShare(Held, UGloamWrightPath::GrowthOf(From, EGloamSpell::CoilPost)) * (Bursts > 0 ? Num::JarAgain : 1.f));
	Blow.bStagger = bFull && Bursts == 0;
	Blow.PushSpeed = 140.f;
	++Bursts;
	Stood = 0.f;
	bShone = false;
	const bool bLast = Plan.Rank < 10 || Bursts >= 2;
	const TWeakObjectPtr<UGloamWrightKit> Weak(Own);
	const float Strength = 0.7f + 0.9f * Held / Full();
	const auto Go = [Weak, Here, Size, Blow, Strength]()
	{
		if (UGloamWrightKit* Hand = Weak.Get())
		{
			Boom(Hand, Here, Size, Blow.Element, Strength, EGloamCue::MarkBurst, 1.4f - 0.4f * Strength);
			GloamKitLib::Buzz(Hand, 0.35f * Strength, 0.12f);
			Hand->HurtRound(Here, Size, Blow);
		}
	};
	if (bTwice)
	{
		bTwice = false;
		From->Later(0.3f, Go);
	}
	Go();                                                       // last: it may end the fight
	return bLast;
}

bool UGloamStormJar::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	if (Caster->IsEcho())
	{
		const TArray<AGloamJarPost*> Now = Those<AGloamJarPost>();
		if (Now.Num() > 0)
		{
			Now.Last()->GoTwice();
		}
		return Now.Num() > 0;
	}
	if (!Hero())
	{
		return false;
	}
	Stand(AGloamJarPost::StaticClass(), PlanOf(EGloamMachine::Post, Numbers, Rank), FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1), 260.f);
	GloamKitLib::Say(Caster, EGloamCue::CoilHum, Feet(), 0.8f);
	SinceLaid = 0.f;
	bKept = true;
	return true;
}

// While the skill can be cast, a press lays one more jar. Otherwise it lets all of them go. So two presses always do both.
bool UGloamStormJar::Press()
{
	if (Caster->CastingNow() == Row.Spell && Caster->IsWindingUp())
	{
		return true;
	}
	if (Those<AGloamJarPost>().Num() == 0 || (Caster->CooldownLeft(Row.Spell) <= 0.f && Caster->CanAfford(Row.Spell)))
	{
		return false;
	}
	if (SinceLaid >= GloamPathSkillsWrightLocal::PressGuard)
	{
		bKept = true;
		LetAllGo();
	}
	return true;
}

void UGloamStormJar::LetAllGo()
{
	FGloamWrightWorks* Told = Works();
	if (!Told)
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	Told->bHearsVolt = false;                                   // they must not fill each other
	for (AGloamJarPost* Each : Those<AGloamJarPost>())
	{
		if (IsValid(Each) && Each->LetGo() && IsValid(Each))
		{
			Each->Fold();
		}
	}
	Told->Volts.Reset();
	if (AGloamWizard* Me = Hero())
	{
		Me->Shake(0.3f);
	}
}

void UGloamStormJar::Step(float DeltaTime)
{
	FGloamWrightWorks* Told = Works();
	if (!Told)
	{
		return;
	}
	SinceLaid += DeltaTime;
	HearLeft -= DeltaTime;
	bKept = bKept && Caster->IsHeldDown(Row.Spell);
	const TArray<AGloamJarPost*> Now = Those<AGloamJarPost>();
	Told->bHearsVolt = Now.Num() > 0;
	if (Told->Volts.Num() > 0 && HearLeft <= 0.f)
	{
		for (AGloamJarPost* Each : Now)
		{
			const FVector Here = GloamKitLib::FeetOf(Each);
			if (Told->Volts.ContainsByPredicate([&Here](const FVector& At) { return FVector::Dist2D(At, Here) < GloamPathsWright::JarHears; }))
			{
				Each->Fill(1.f);
				HearLeft = GloamPathsWright::JarHearsEvery;
				if (UGloamFx* Fx = UGloamFx::Get(Caster))
				{
					Fx->Sparks(Here + FVector(0.0, 0.0, 112.0), FVector::UpVector, 10, EGloamElement::Volt);
				}
			}
		}
	}
	Told->Volts.Reset();
	// A button that stays down lets go at their best, as with every other "again".
	if (bKept && Now.Num() > 0 && !Now.ContainsByPredicate([](const AGloamJarPost* Each) { return !Each->IsFull(); }))
	{
		LetAllGo();
	}
}

void UGloamStormJar::Clear()
{
	if (FGloamWrightWorks* Told = Works())
	{
		Told->bHearsVolt = false;
		Told->Volts.Reset();
	}
	bKept = false;
}

// ---------------------------------------------------------------- Overwind: One Great Turn

AActor* UGloamGreatTurn::Meant() const
{
	const AGloamWizard* Me = Hero();
	const FVector From = Feet();
	const FVector Way = Me->GetAim();
	AActor* Best = nullptr;
	double BestScore = TNumericLimits<double>::Max();
	for (AActor* Each : Working())
	{
		const FVector Gap = GloamKitLib::FeetOf(Each) - From;
		const double Far = Gap.Size2D();
		if (Far > GloamPathsWright::TurnReach)
		{
			continue;
		}
		const double Off = Far < 60.0 ? 0.4 : 1.0 - (Gap.GetSafeNormal2D() | Way);
		const double Score = Off * 2.0 + Far / GloamPathsWright::TurnReach;
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Each;
		}
	}
	return Best;
}

bool UGloamGreatTurn::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	FGloamWrightWorks* Told = Works();
	AActor* Thing = Told && Hero() ? Meant() : nullptr;
	if (!Thing || Left > 0.f)
	{
		return false;                                           // nothing to wind: the Tension is kept
	}
	Wound = Thing;
	LastAt = GloamKitLib::FeetOf(Thing);
	Left = (TurnSeconds + TurnEach * K()) * Lens().LengthScale;
	Puff = 0.f;
	MendThing(Thing, Left + 1.f);                               // it must not run down before it breaks
	Told->Wind(Thing, TurnRate, Left);
	Told->Guests = 1;
	MakeNewest(Thing);                                          // so that the next one built does not fold it
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Hero()->HandAt(true), LastAt + FVector(0.0, 0.0, 70.0), 8.f, 0.2f, EGloamElement::Force);
		Fx->Ring(LastAt, 150.f, 0.35f, EGloamElement::Force);
	}
	GloamKitLib::Say(Caster, EGloamCue::Overwind, LastAt, 1.15f);
	GloamKitLib::Buzz(Caster, 0.4f, 0.2f);
	return true;
}

void UGloamGreatTurn::Step(float DeltaTime)
{
	if (Left <= 0.f)
	{
		return;
	}
	Left -= DeltaTime;
	AActor* Thing = Wound.Get();
	const bool bWorks = IsWorking(Thing);
	if (bWorks)
	{
		LastAt = GloamKitLib::FeetOf(Thing);
	}
	if (bWorks && Left > 0.f)
	{
		Puff -= DeltaTime;
		if (Puff <= 0.f)
		{
			Puff = 0.1f + 0.05f * FMath::Min(Left, 4.f);        // quicker towards the end
			GloamPathSkillsWrightLocal::Steam(Caster, LastAt + FVector(0.0, 0.0, 70.0), 5);
			if (UGloamFx* Fx = Left < 1.f ? UGloamFx::Get(Caster) : nullptr)
			{
				Fx->Ring(LastAt, GloamPathsWright::TurnSize * (1.f - Left * 0.4f), 0.2f, EGloamElement::Force);
			}
		}
		return;
	}
	Bang();
}

void UGloamGreatTurn::Bang()
{
	using namespace GloamPathSkillsWrightLocal;
	AActor* Thing = Wound.Get();
	const FVector At = LastAt;
	Clear();
	UGloamWrightKit* Own = Kit();
	if (!Own || !Hero())
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	if (IsValid(Thing) && RankNow() >= 10)
	{
		FoldThing(Thing);
		MakeAnother(Thing, At, Num::TurnAgain);                 // before the bang, which may end the fight and clear the field
	}
	else if (IsValid(Thing))
	{
		FoldThing(Thing);
	}
	FGloamHit Blow;
	Blow.Element = Caster->ElementOf(Row.Spell);
	Blow.Amount = Caster->PowerDamage(Num::TurnBang(K()), Blow.Element) * GloamKitLib::SheetOf(Caster).CompanionScale;
	Blow.PushSpeed = 320.f;
	Blow.bStagger = true;
	Boom(Caster, At, Num::TurnSize, Blow.Element, 1.7f, EGloamCue::CombatHeavy, 0.8f);
	GloamKitLib::Buzz(Caster, 0.6f, 0.18f);
	Hero()->Shake(0.35f);
	Own->HurtRound(At, Num::TurnSize, Blow);
}

void UGloamGreatTurn::Clear()
{
	Left = 0.f;
	if (FGloamWrightWorks* Told = Works())
	{
		Told->Unwind(Wound.Get());
		Told->Guests = 0;
	}
	Wound.Reset();
}

// ---------------------------------------------------------------- Overwind: Wind the Maker

bool UGloamWindTheMaker::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	FGloamWrightWorks* Told = Works();
	if (!Told || !Hero())
	{
		return false;
	}
	Wake(false);
	const TArray<AActor*> All = Working();
	for (int32 Index = FMath::Max(All.Num() - MakerMost, 0); Index < All.Num(); ++Index)
	{
		MendThing(All[Index], 0.f);
		Told->Resting.Add(All[Index]);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Beam(GloamKitLib::FeetOf(All[Index]) + FVector(0.0, 0.0, 70.0), Hero()->HandAt(true), 7.f, 0.3f, EGloamElement::Force);
		}
	}
	Left = (MakerSeconds + MakerEach * K()) * Lens().LengthScale;
	Told->MakerCast = MakerCast;
	Told->MakerWalk = MakerWalk;
	Told->MakerHarm = MakerHarm * Told->Resting.Num();
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Feet(), 180.f, 0.3f, EGloamElement::Force);
	}
	GloamPathSkillsWrightLocal::Steam(Caster, UGloamSpellCaster::Raised(Feet()), 22);
	GloamKitLib::Say(Caster, EGloamCue::Overwind, Feet(), 0.85f);
	GloamKitLib::Buzz(Caster, 0.45f, 0.25f);
	return true;
}

void UGloamWindTheMaker::Step(float DeltaTime)
{
	using namespace GloamPathsWright;
	FGloamWrightWorks* Told = Works();
	if (Left <= 0.f || !Told || !Hero())
	{
		return;
	}
	Left -= DeltaTime;
	Told->Resting.RemoveAll([](const TWeakObjectPtr<const AActor>& Each) { return !IsWorking(Each.Get()); });
	Told->MakerHarm = MakerHarm * Told->Resting.Num();
	// The kit makes the moves quicker. The interval between two rivets belongs to the caster, so its end comes earlier here.
	const float Whole = Caster->CooldownFraction(EGloamSpell::RivetShot);
	if (Whole > 0.f && Whole <= 1.f - 1.f / MakerCast)
	{
		Caster->ClearCooldown(EGloamSpell::RivetShot);
	}
	Puff -= DeltaTime;
	if (Puff <= 0.f)
	{
		Puff = 0.25f;
		GloamPathSkillsWrightLocal::Steam(Caster, Hero()->HandAt(true), 3);
		Hero()->GlowHand(EGloamElement::Ember, 0.4f + 0.1f * Told->Resting.Num());
	}
	if (Left <= 0.f)
	{
		Wake(RankNow() >= 10);
	}
}

void UGloamWindTheMaker::Wake(bool bQuick)
{
	Left = 0.f;
	FGloamWrightWorks* Told = Works();
	if (!Told)
	{
		return;
	}
	const TArray<TWeakObjectPtr<const AActor>> Rested = MoveTemp(Told->Resting);
	Told->Resting.Reset();
	Told->MakerHarm = 0.f;
	Told->MakerWalk = 1.f;
	Told->MakerCast = 1.f;
	for (const TWeakObjectPtr<const AActor>& Each : Rested)
	{
		const AActor* Thing = Each.Get();
		if (!IsWorking(Thing))
		{
			continue;
		}
		if (bQuick)
		{
			Told->Wind(Thing, GloamPathsWright::WakeRate, GloamPathsWright::WakeSeconds);
		}
		GloamPathSkillsWrightLocal::Steam(Caster, GloamKitLib::FeetOf(Thing) + FVector(0.0, 0.0, 60.0), 8);
	}
	if (Rested.Num() > 0)
	{
		GloamKitLib::Say(Caster, EGloamCue::MachineBuild, Feet(), 0.9f);
	}
}

void UGloamWindTheMaker::Clear()
{
	if (Left > 0.f)
	{
		Wake(false);
	}
}

// ---------------------------------------------------------------- Walking Engine: Standing Guard

bool UGloamStandingGuard::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	const UGloamWrightKit* Own = Kit();
	if (!Own || !Hero())
	{
		return false;
	}
	int32 Count = FMath::Max(Numbers.Count, 1) + (Caster->HasPower(EGloamPower::IronNursery) ? 1 : 0);
	Count = FMath::Min(Count * (SpendTight() ? 2 : 1), Own->MachineLimit());
	for (AGloamEngine* Old : Those<AGloamEngine>())
	{
		Old->Fold();
	}
	FGloamEnginePlan Plan;
	Plan.Seconds = Numbers.Seconds;
	Plan.StompRadius = Numbers.Radius > 0.f ? Numbers.Radius * Lens().AreaScale : 220.f;       // the skill takes no Broad lens yet, then this is one
	Plan.bEndless = Rank >= 10;
	Plan.HealthShare = GuardHealth(K()) * (Count > 1 ? TwinHealth : 1.f);
	Plan.bLed = true;
	Plan.Hit = MachineHit(GuardShare);
	Mine.Reset();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Plan.Number = Index;
		Plan.Hit.Amount *= Index > 0 && Index == Count - 1 ? Caster->PowerShare(EGloamPower::IronNursery) : 1.f;      // the one it adds
		AGloamEngine* Boiler = AGloamEngine::Start(Caster, Plan);
		Add(Boiler, EGloamMachine::Engine);
		Mine.Add(Boiler);
	}
	ThinkLeft = 0.f;
	Hero()->Shake(0.12f);
	GloamKitLib::Buzz(Caster, 0.4f, 0.14f);
	return true;
}

void UGloamStandingGuard::Step(float DeltaTime)
{
	using namespace GloamPathsWright;
	FGloamWrightWorks* Told = Works();
	const AGloamGameMode* Mode = AGloamGameMode::Get(Caster);
	ThinkLeft -= DeltaTime;
	if (ThinkLeft > 0.f || !Told || !Mode || !Hero())
	{
		return;
	}
	ThinkLeft = 0.25f;
	Mine.Reset();
	for (AGloamEngine* Each : Those<AGloamEngine>())            // from the kit's list: One Great Turn may have made another one
	{
		Mine.Add(Each);
	}
	Told->Guards = Mine;
	if (Mine.Num() == 0)
	{
		return;
	}

	// The most dangerous one near the hero: great before small, near before far. A second engine takes the next.
	const FVector Home = Feet();
	TArray<TPair<double, AGloamFoe*>> Danger;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		const double Gap = Foe && Foe->IsUp() && Foe->IsAwake() ? FVector::Dist2D(Foe->GetActorLocation(), Home) : 10000.0;
		if (Gap < 900.0 && Caster->CanSee(Home, Foe))
		{
			Danger.Emplace((Foe->IsBoss() ? 3.0 : Foe->IsElite() ? 2.0 : 1.0) * (1.1 - Gap / 900.0), Foe);
		}
	}
	Danger.Sort([](const TPair<double, AGloamFoe*>& A, const TPair<double, AGloamFoe*>& B) { return A.Key > B.Key; });
	for (int32 Index = 0; Index < Mine.Num(); ++Index)
	{
		AGloamEngine* Boiler = Mine[Index].Get();
		AGloamFoe* Prey = Danger.Num() > 0 ? Danger[FMath::Min(Index, Danger.Num() - 1)].Value : nullptr;
		Lead(Boiler, Prey);
		if (Told->Rests(Boiler))
		{
			continue;
		}
		for (const TPair<double, AGloamFoe*>& Each : Danger)
		{
			if (Each.Value == Prey || FVector::Dist2D(Each.Value->GetActorLocation(), Boiler->GetActorLocation()) < GuardLook)
			{
				Each.Value->DrawTo(Boiler, 0.8f);               // bosses do not listen
			}
		}
	}
}

void UGloamStandingGuard::Clear()
{
	for (const TWeakObjectPtr<AGloamEngine>& Each : Mine)
	{
		FoldThing(Each.Get());                                  // without its path nobody would tell it whom to fight
	}
	Mine.Reset();
	if (FGloamWrightWorks* Told = Works())
	{
		Told->Guards.Reset();
	}
}

// ---------------------------------------------------------------- Walking Engine: Wound to Run

bool UGloamWoundToRun::IsBusy() const
{
	return Runs.ContainsByPredicate([](const FRun& Each) { return IsWorking(Each.Boiler.Get()); });
}

bool UGloamWoundToRun::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	const UGloamWrightKit* Own = Kit();
	if (!Own || !Hero())
	{
		return false;
	}
	if (IsBusy())
	{
		if (!Caster->IsEcho())
		{
			return Press();                                     // only the console can come here
		}
		Rest = 0.f;                                             // an echo: the first run is ready at once
		return true;
	}
	int32 Count = FMath::Max(Numbers.Count, 1) + (Caster->HasPower(EGloamPower::IronNursery) ? 1 : 0);
	Count = FMath::Min(Count * (SpendTight() ? 2 : 1), Own->MachineLimit());
	for (AGloamEngine* Old : Those<AGloamEngine>())
	{
		Old->Fold();
	}
	FGloamEnginePlan Plan;
	Plan.Seconds = Numbers.Seconds;
	Plan.bEndless = Rank >= 10;
	Plan.Hit = MachineHit();
	Plan.Hit.Amount *= RunBlow;
	Runs.Reset();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Plan.Number = Index;
		Plan.Hit.Amount *= Index > 0 && Index == Count - 1 ? Caster->PowerShare(EGloamPower::IronNursery) : 1.f;      // the one it adds
		AGloamEngine* Boiler = AGloamEngine::Start(Caster, Plan);
		Add(Boiler, EGloamMachine::Engine);
		Runs.AddDefaulted_GetRef().Boiler = Boiler;
	}
	Rest = 0.4f;                                                // it has to raise steam first
	bSoon = false;
	Hero()->Shake(0.12f);
	GloamKitLib::Buzz(Caster, 0.4f, 0.14f);
	return true;
}

bool UGloamWoundToRun::Press()
{
	if (Caster->CastingNow() == Row.Spell && Caster->IsWindingUp())
	{
		return true;
	}
	if (!IsBusy())
	{
		return false;
	}
	if (Rest > 0.f)
	{
		bSoon = Rest < 0.5f;                                    // a press that came a little too early is remembered
		if (!bSoon)
		{
			GloamKitLib::Say(Caster, EGloamCue::Denied, Feet(), 1.f);
		}
		return true;
	}
	Go();
	return true;
}

void UGloamWoundToRun::Go()
{
	using namespace GloamPathsWright;
	const AGloamWizard* Me = Hero();
	bSoon = false;
	const float Price = RunTension * Caster->PriceScale(EGloamSpell::WalkingEngine);
	if (!Me || Me->GetMana() + 0.01f < Price)
	{
		GloamKitLib::Say(Caster, EGloamCue::Denied, Feet(), 1.f);
		return;
	}
	bool bAny = false;
	const AGloamCreature* Meant = GloamKitLib::Quarry(Caster, 1400.f, 25.f);
	FVector Way = FVector::ZeroVector;                          // one for all: they run side by side
	for (FRun& Each : Runs)
	{
		AGloamEngine* Boiler = Each.Boiler.Get();
		if (!IsWorking(Boiler) || Works()->Rests(Boiler))
		{
			continue;
		}
		if (Way.IsNearlyZero())
		{
			const FVector From = GloamKitLib::FeetOf(Boiler);
			const FVector Gap = Meant ? GloamKitLib::FeetOf(Meant) - From : FVector::ZeroVector;
			Way = Gap.Size2D() > 50.0 ? Gap.GetSafeNormal2D() : Me->GetAim();
		}
		Each.Way = Way;
		Each.Flown = 0.f;
		Each.Length = RunLength * Lens().LengthScale;
		Each.Struck.Reset();
		Each.Carried.Reset();
		Halt(Boiler, true);
		bAny = true;
		GloamPathSkillsWrightLocal::Steam(Caster, Boiler->GetActorLocation(), 12);
		GloamKitLib::Say(Caster, EGloamCue::ChargeRush, Boiler->GetActorLocation(), 0.8f);
	}
	if (bAny)
	{
		Caster->GainMana(-Price);
		Rest = RunEvery;
		GuardAgain();
		GloamKitLib::Buzz(Caster, 0.3f, 0.12f);
	}
}

bool UGloamWoundToRun::StepRun(FRun& Run, float DeltaTime)
{
	using namespace GloamPathsWright;
	AGloamEngine* Boiler = Run.Boiler.Get();
	UGloamWrightKit* Own = Kit();
	if (!IsWorking(Boiler) || !Own)
	{
		return false;
	}
	const float Pace = FMath::Clamp(Works()->PaceOf(Boiler), 0.f, 1.5f);
	const FVector From = GloamKitLib::FeetOf(Boiler);
	const float Stride = FMath::Min(RunSpeed * Pace * DeltaTime, Run.Length - Run.Flown);
	const FVector To = GloamKitLib::Footing(Caster, From, From + Run.Way * Stride);
	const float Went = static_cast<float>(FVector::Dist2D(From, To));
	const bool bWall = Stride > 1.f && Went < Stride * 0.4f;
	Boiler->SetActorLocation(FVector(To.X, To.Y, Boiler->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	Boiler->SetActorRotation(FRotator(0.0, Run.Way.Rotation().Yaw, 0.0));
	Run.Flown += FMath::Max(Went, 1.f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Motes(EGloamMote::Dust, From, -Run.Way, 3, 220.f, 0.8f, 1.3f, FLinearColor(0.42f, 0.38f, 0.32f));
	}
	for (int32 Index = Run.Carried.Num() - 1; Index >= 0; --Index)
	{
		AGloamCreature* Foe = Run.Carried[Index].Get();
		if (!Foe || !Foe->IsUp() || !GloamKitLib::Carry(Foe, Run.Way * Went))
		{
			if (!bWall)
			{
				Run.Carried.RemoveAtSwap(Index);
			}
		}
	}

	const FGloamCredit Credit(Caster, Row.Spell);
	const float Half = RunWidth * Lens().AreaScale;
	GloamKitLib::SmashAlong(Caster, From, To, Half);
	FGloamHit Blow = MachineHit(RunShare(K()));
	Blow.Origin = From;
	Blow.PushSpeed = 120.f;
	for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, From, To + Run.Way * 40.f, Half))
	{
		if (!IsValid(Foe) || !Foe->IsUp() || Run.Struck.Contains(TWeakObjectPtr<AGloamCreature>(Foe)))
		{
			continue;
		}
		Run.Struck.Add(Foe);
		GloamKitLib::Say(Caster, EGloamCue::MaulHit, From, FMath::FRandRange(0.95f, 1.1f));
		Own->Hurt(Foe, Blow);
		if (Runs.Num() == 0)
		{
			return false;                                       // that blow ended the fight, and Clear has been here
		}
		if (IsValid(Foe) && Foe->IsUp() && GloamKitLib::IsCommon(Foe) && GloamKitLib::CanBeMoved(Foe))
		{
			Run.Carried.Add(Foe);
		}
	}
	if (!bWall && Run.Flown < Run.Length - 1.f)
	{
		return true;
	}
	if (bWall)
	{
		// Whoever it carried is staggered. Then it turns round and waits for the next word.
		GloamKitLib::Say(Caster, EGloamCue::EngineStomp, To, 0.9f);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Motes(EGloamMote::Chip, UGloamSpellCaster::Raised(To), -Run.Way, 16, 420.f, 0.8f, 1.2f);
			Fx->Scar(To, 90.f, EGloamElement::Force);
		}
		if (AGloamWizard* Me = Hero())
		{
			Me->Shake(0.2f);
		}
		const TArray<TWeakObjectPtr<AGloamCreature>> Pinned = Run.Carried;
		FGloamHit Slam = MachineHit(0.1f);
		Slam.Origin = From;
		Slam.bStagger = true;
		for (const TWeakObjectPtr<AGloamCreature>& Each : Pinned)
		{
			Own->Hurt(Each.Get(), Slam);
			if (Runs.Num() == 0)
			{
				return false;
			}
		}
		Boiler->SetActorRotation(FRotator(0.0, (-Run.Way).Rotation().Yaw, 0.0));
	}
	return false;
}

void UGloamWoundToRun::Step(float DeltaTime)
{
	Rest = FMath::Max(Rest - DeltaTime, 0.f);
	for (int32 Index = 0; Index < Runs.Num(); ++Index)
	{
		if (Runs[Index].Length <= 0.f)
		{
			continue;
		}
		if (!StepRun(Runs[Index], DeltaTime) && Runs.IsValidIndex(Index))
		{
			Runs[Index].Length = 0.f;
			Runs[Index].Carried.Reset();
			Halt(Runs[Index].Boiler.Get(), false);
		}
	}
	if (bSoon && Rest <= 0.f && IsBusy())
	{
		Go();
	}
}

void UGloamWoundToRun::Clear()
{
	for (const FRun& Each : Runs)
	{
		Halt(Each.Boiler.Get(), false);
	}
	Runs.Reset();
	bSoon = false;
}

// ---------------------------------------------------------------- Magnet Crank: Turned Pole

void AGloamTurnedPole::Build()
{
	AddBody(TEXT("SM_MachMagnet"), GloamPathSkillsWrightLocal::Brass, -1.f, FVector(1.0));
	BodyJoints[0]->SetRelativeLocationAndRotation(FVector(0.0, 0.0, 96.0), FRotator(0.f, 0.f, 180.f));      // upside down: it pushes
}

void AGloamTurnedPole::EndPlay(const EEndPlayReason::Type Reason)
{
	FreeShots();
	Super::EndPlay(Reason);
}

void AGloamTurnedPole::FreeShots()
{
	for (const TPair<TWeakObjectPtr<AGloamFoeShot>, float>& Each : Shots)
	{
		AGloamFoeShot* Shot = Each.Key.Get();
		if (Shot && FMath::IsNearlyEqual(Shot->CustomTimeDilation, GloamPathsWright::PoleShots, 0.001f))
		{
			Shot->CustomTimeDilation = 1.f;                     // a late dodge may have made it slower still: that one frees it itself
		}
	}
	Shots.Reset();
}

void AGloamTurnedPole::SlowShots()
{
	const FVector Here = GloamKitLib::FeetOf(this);
	TArray<AGloamFoeShot*, TInlineAllocator<16>> Falling;
	for (TActorIterator<AGloamFoeShot> It(GetWorld()); It; ++It)
	{
		AGloamFoeShot* Shot = *It;
		if (Shot->bDone || Shot->ShotTeam != EGloamTeam::Foe)
		{
			continue;
		}
		const TWeakObjectPtr<AGloamFoeShot> Key(Shot);
		const bool bInside = FVector::Dist2D(Shot->GetActorLocation(), Here) < Plan.Radius;
		if (const float* Since = Shots.Find(Key))
		{
			if (!bInside)
			{
				Shot->CustomTimeDilation = FMath::IsNearlyEqual(Shot->CustomTimeDilation, GloamPathsWright::PoleShots, 0.001f) ? 1.f : Shot->CustomTimeDilation;
				Shots.Remove(Key);
				continue;
			}
			if (Plan.Rank >= 5 && Age - *Since > GloamPathSkillsWrightLocal::ShotFalls)
			{
				Falling.Add(Shot);
				continue;
			}
		}
		else if (bInside)
		{
			Shots.Add(Key, Age);
		}
		if (bInside && Shot->CustomTimeDilation == 1.f)
		{
			Shot->CustomTimeDilation = GloamPathsWright::PoleShots;
		}
	}
	for (AGloamFoeShot* Shot : Falling)
	{
		Shots.Remove(TWeakObjectPtr<AGloamFoeShot>(Shot));
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Chip, Shot->GetActorLocation(), -FVector::UpVector, 5, 160.f, 0.4f, 0.8f);
		}
		Shot->Finish(true);
	}
}

void AGloamTurnedPole::Work(float DeltaTime, float Rate)
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamWrightKit* Own = Kit();
	UGloamSpellCaster* From = Source();
	if (!Own || !From)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	Turn -= 340.f * Rate * DeltaTime;
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		BodyJoints[0]->SetRelativeRotation(FRotator(0.f, FMath::Fmod(Turn, 360.f), 180.f));
	}
	SlowShots();

	TArray<AGloamCreature*> Near;
	From->Gather(Here, Plan.Radius, Near);
	Near.RemoveAll([From, &Here](const AGloamCreature* Each) { return !From->CanSee(Here, Each); });
	for (AGloamCreature* Each : Near)
	{
		if (!GloamKitLib::CanBeMoved(Each))
		{
			Drag(Each, 0.5f, DeltaTime);                        // bosses walk at half speed; what never walks stays where it is
			continue;
		}
		const FVector Gap = GloamKitLib::FeetOf(Each) - Here;
		const FVector Out = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, GetActorForwardVector());
		if (!GloamKitLib::Carry(Each, Out * (Num::PolePush * FMath::Min(Rate, 1.6f) * DeltaTime)))
		{
			Pressed.Add(TWeakObjectPtr<AGloamCreature>(Each));
		}
	}
	Beat -= DeltaTime * Rate;
	if (Beat > 0.f)
	{
		return;
	}
	Beat += Num::PoleEvery;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Here, Plan.Radius, 0.35f, Plan.Hit.Element);
		for (int32 Index = 0; Index < 10; ++Index)
		{
			const FVector Out = FRotator(0.f, 36.f * Index + Age * 50.f, 0.f).Vector();
			Fx->Motes(EGloamMote::Chip, Here + Out * 40.f + FVector(0.0, 0.0, 35.0), Out, 2, Plan.Radius * 1.7f, 0.1f, 0.8f);
		}
	}
	GloamKitLib::Say(this, EGloamCue::MagnetPull, Here, FMath::FRandRange(1.25f, 1.4f));
	const TSet<TWeakObjectPtr<AGloamCreature>> AtWall = MoveTemp(Pressed);
	Pressed.Reset();
	for (AGloamCreature* Each : Near)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		const bool bWall = AtWall.Contains(TWeakObjectPtr<AGloamCreature>(Each));
		FGloamHit Hit = Scaled(Plan.Hit, bWall ? Num::PoleWall : Num::PoleOpen);
		Hit.Origin = Here;
		if (UGloamFx* Fx = bWall ? UGloamFx::Get(this) : nullptr)
		{
			Fx->Sparks(UGloamSpellCaster::Raised(Each->GetActorLocation()), (Here - Each->GetActorLocation()).GetSafeNormal2D(), 8, Hit.Element);
		}
		Own->Hurt(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;                                             // the hit ended the fight and cleared the field
		}
	}
}

void AGloamTurnedPole::Farewell()
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamWrightKit* Own = Kit();
	if (Plan.Rank < 10 || !Own)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(this);
	FGloamHit Blow = Scaled(Plan.Hit, Num::PoleLast);
	Blow.PushSpeed = 900.f;
	Boom(this, Here, Plan.Radius, Blow.Element, 1.4f, EGloamCue::CombatHeavy, 1.1f);
	GloamKitLib::Buzz(this, 0.5f, 0.15f);
	if (AGloamWizard* Me = Wielder())
	{
		Me->Shake(0.3f);
	}
	Own->HurtRound(Here, Plan.Radius, Blow);
}

bool UGloamTurnedPolePath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	if (Caster->IsEcho())
	{
		const TArray<AGloamTurnedPole*> Now = Those<AGloamTurnedPole>();
		if (Now.Num() > 0)
		{
			GiveTime(Now.Last(), 1.f);
		}
		return Now.Num() > 0;
	}
	if (!Hero())
	{
		return false;
	}
	FGloamMachinePlan Plan = PlanOf(EGloamMachine::Magnet, Numbers, Rank);
	Plan.Seconds = (PoleSeconds + PoleEach * K()) * Lens().LengthScale;
	Plan.Radius = Numbers.Radius * PoleSize;
	// It is a place to stand in. Aimed at a foe it goes down before the foe and not under it, or it would push it to all sides.
	const FVector From = Feet();
	FVector At = Caster->PickGround(Numbers.Range, 0.2f);
	TArray<AGloamCreature*> Under;
	Caster->Gather(At, 110.f, Under);
	const FVector Back = From - At;
	if (Under.Num() > 0 && Back.Size2D() > 60.0)
	{
		At += Back.GetSafeNormal2D() * FMath::Min(Back.Size2D(), 190.0);
	}
	Plan.At = GloamKitLib::Footing(Caster, From, At);
	if (AGloamTurnedPole* Thing = GloamKitLib::Spawn<AGloamTurnedPole>(Caster->GetWorld(), Plan.At))
	{
		Thing->Set(Caster, Plan);
		Add(Thing, EGloamMachine::Magnet);
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Hero()->HandAt(true), Plan.At + FVector(0.0, 0.0, 70.0), 6.f, 0.15f, Plan.Hit.Element);
	}
	GloamKitLib::Buzz(Caster, 0.4f, 0.15f);
	return true;
}

// ---------------------------------------------------------------- Magnet Crank: Heart of Iron

void AGloamIronHeart::Build()
{
	AddBody(TEXT("SM_MachMagnet"), GloamPathSkillsWrightLocal::Brass, -1.f, FVector(0.6));
	BodyJoints[0]->SetRelativeLocation(FVector(0.0, 0.0, 70.0));
}

void AGloamIronHeart::Work(float DeltaTime, float Rate)
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamWrightKit* Own = Kit();
	UGloamSpellCaster* From = Source();
	if (!Own || !From)
	{
		return;
	}
	FVector Here = GloamKitLib::FeetOf(this);
	AGloamCreature* Foe = Host.Get();
	if (!Foe || !Foe->IsUp())
	{
		// One that One Great Turn made has no foe yet, so its first one costs no jump.
		const bool bFirst = Age < 0.2f;
		Foe = bFirst || (Plan.Rank >= 10 && !bJumped) ? NearestTo(From, Here, 600.f) : nullptr;
		bJumped |= !bFirst;
		Host = Foe;
		if (!Foe)
		{
			Fold();
			return;
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Beam(Here + FVector(0.0, 0.0, 70.0), UGloamSpellCaster::Raised(Foe->GetActorLocation()), 7.f, 0.2f, Plan.Hit.Element);
		}
	}
	Here = GloamKitLib::FeetOf(Foe);
	SetActorLocation(Here);
	if (BodyJoints.Num() > 0 && BodyJoints[0])
	{
		BodyJoints[0]->SetRelativeRotation(FRotator(12.f * FMath::Sin(Age * 7.f), FMath::Fmod(Age * 260.f * Rate, 360.f), 0.f));
	}
	TArray<AGloamCreature*> Near;
	From->Gather(Here, Plan.Radius, Near);
	Near.RemoveAll([From, Foe, &Here](const AGloamCreature* Each) { return Each == Foe || !From->CanSee(Here, Each); });
	const float More = GloamKitLib::LensOf(From, EGloamSpell::MagnetCrank).Gather;
	for (AGloamCreature* Each : Near)
	{
		const FVector Gap = Here - GloamKitLib::FeetOf(Each);
		const float Room = static_cast<float>(Gap.Size2D()) - GloamKitLib::RadiusOf(Each) - GloamKitLib::RadiusOf(Foe) - 8.f;
		if (Room > 0.f && GloamKitLib::IsCommon(Each) && GloamKitLib::CanBeMoved(Each))
		{
			GloamKitLib::Carry(Each, Gap.GetSafeNormal2D() * FMath::Min((230.f + More) * FMath::Min(Rate, 1.6f) * DeltaTime, Room));
		}
	}
	Beat -= DeltaTime * Rate;
	if (Beat > 0.f)
	{
		return;
	}
	Beat += Num::HeartEvery;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Here, Plan.Radius, 0.35f, Plan.Hit.Element);
		for (int32 Index = 0; Index < 6; ++Index)
		{
			const FVector Out = FRotator(0.f, 60.f * Index + Age * 40.f, 0.f).Vector();
			Fx->Motes(EGloamMote::Chip, Here + Out * Plan.Radius * 0.85f + FVector(0.0, 0.0, 35.0), -Out, 2, Plan.Radius * 1.7f, 0.1f, 0.8f);
		}
	}
	GloamKitLib::Say(this, EGloamCue::MagnetPull, Here, FMath::FRandRange(0.95f, 1.06f));
	if (const AGloamWizard* Me = Plan.Rank >= 5 ? Wielder() : nullptr)
	{
		GloamKitLib::DrawLoose(this, Here, 1100.f, GloamKitLib::FeetOf(Me));
	}
	FGloamHit Small = Scaled(Plan.Hit, Num::HeartNear);
	Small.Origin = Here;
	Small.bStatus = false;
	for (AGloamCreature* Each : Near)
	{
		if (IsValid(Each) && Each->IsUp() && FVector::Dist2D(Each->GetActorLocation(), Here) < Num::HeartTouch + GloamKitLib::RadiusOf(Each))
		{
			Own->Hurt(Each, Small);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}
	FGloamHit Hit = Scaled(Plan.Hit, Num::HeartShare);
	Hit.Origin = Here;
	Own->Hurt(Foe, Hit);                                        // last: it may end the fight
}

void AGloamIronHeart::Farewell()
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamWrightKit* Own = Kit();
	AGloamCreature* Foe = Host.Get();
	if (Plan.Rank < 10 || !Own || !Foe)
	{
		return;
	}
	const FVector Here = GloamKitLib::FeetOf(Foe);
	Boom(this, Here, 120.f, Plan.Hit.Element, 1.1f, EGloamCue::CombatHeavy, 1.f);
	FGloamHit Blow = Scaled(Plan.Hit, Num::HeartLast);
	Blow.Origin = Here;
	Blow.bStagger = true;
	Own->Hurt(Foe, Blow);
}

bool UGloamHeartOfIron::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	const TArray<AGloamIronHeart*> Before = Those<AGloamIronHeart>();
	if (Caster->IsEcho())
	{
		if (Before.Num() > 0)
		{
			GiveTime(Before.Last(), 1.f);
		}
		return Before.Num() > 0;
	}
	if (!Hero())
	{
		return false;
	}
	AGloamCreature* Foe = GloamKitLib::Quarry(Caster, Numbers.Range, 45.f);
	Foe = Foe ? Foe : GloamPathSkillsWrightLocal::NearestTo(Caster, Feet(), Numbers.Range);
	if (!Foe)
	{
		return false;                                           // it has to sit in somebody: the Tension is kept
	}
	for (AGloamIronHeart* Each : Before)
	{
		Each->Fold();                                           // the machines can mean only one
	}
	FGloamMachinePlan Plan = PlanOf(EGloamMachine::Magnet, Numbers, Rank);
	Plan.Seconds = (HeartSeconds + HeartEach * K()) * Lens().LengthScale;
	Plan.Radius = Numbers.Radius * HeartPull;
	Plan.At = GloamKitLib::FeetOf(Foe);
	if (AGloamIronHeart* Thing = GloamKitLib::Spawn<AGloamIronHeart>(Caster->GetWorld(), Plan.At))
	{
		Thing->Sit(Foe);
		Thing->Set(Caster, Plan);
		Add(Thing, EGloamMachine::Magnet);
	}
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Beam(Hero()->HandAt(true), UGloamSpellCaster::Raised(Plan.At), 6.f, 0.15f, Plan.Hit.Element);
	}
	GloamKitLib::Buzz(Caster, 0.4f, 0.15f);
	return true;
}

void UGloamHeartOfIron::Step(float DeltaTime)
{
	FGloamWrightWorks* Told = Works();
	if (!Told)
	{
		return;
	}
	const TArray<AGloamIronHeart*> Now = Those<AGloamIronHeart>();
	AGloamCreature* Foe = Now.Num() > 0 ? Now.Last()->GetHost() : nullptr;
	Told->Iron = Foe;
	Told->IronHarm = Foe ? GloamPathsWright::HeartHarm : 0.f;
}

void UGloamHeartOfIron::Clear()
{
	if (FGloamWrightWorks* Told = Works())
	{
		Told->Iron.Reset();
		Told->IronHarm = 0.f;
	}
}

// ---------------------------------------------------------------- Great Orrery

AGloamPathSky* AGloamPathSky::Raise(UGloamSpellCaster* InCaster, const FGloamPlanetPlan& InPlan, float InShare, bool bInFixed)
{
	using namespace GloamPathSkillsWrightLocal;
	const AGloamWizard* Me = InCaster ? InCaster->GetWizard() : nullptr;
	AGloamPathSky* Sky = Me ? GloamKitLib::Spawn<AGloamPathSky>(InCaster->GetWorld(), GloamKitLib::FeetOf(Me)) : nullptr;
	if (!Sky)
	{
		return nullptr;
	}
	Sky->SourceCaster = InCaster;
	Sky->Plan = InPlan;
	Sky->Share = InShare;
	Sky->bFixed = bInFixed;
	UGloamFx* Fx = UGloamFx::Get(Sky);
	const int32 Count = FMath::Clamp(InPlan.Count, 1, 12);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const int32 Ring = 2 - Index % 3;
		FBall& One = Sky->Balls.AddDefaulted_GetRef();
		One.Ring = InPlan.Radius * Rings[Ring];
		One.Speed = RingTurns[Ring];
		One.Angle = Index * 137.f;
		One.At = GloamKitLib::FeetOf(Me);
		USceneComponent* Body = Sky->AddBody(TEXT("SM_MachPlanet"), Brass, -1.f, FVector(0.75f + 0.2f * Ring));
		if (Fx)
		{
			Fx->Trail(UGloamSpellCaster::MoteOf(InPlan.Hit.Element), Body, 34.f, 0.8f, GloamElementColour(InPlan.Hit.Element));
		}
	}
	for (const float Part : Rings)
	{
		if (Fx)
		{
			Fx->Ring(GloamKitLib::FeetOf(Me), InPlan.Radius * Part, 0.5f, InPlan.Hit.Element);
		}
	}
	InCaster->Remember(Sky);
	return Sky;
}

int32 AGloamPathSky::Has() const
{
	int32 Count = 0;
	for (const FBall& Each : Balls)
	{
		Count += Each.bGone ? 0 : 1;
	}
	return Count;
}

int32 AGloamPathSky::Take(FVector& OutAt)
{
	const int32 Before = Has();
	for (int32 Index = 0; Index < Balls.Num(); ++Index)
	{
		if (!Balls[Index].bGone)
		{
			Balls[Index].bGone = true;
			OutAt = Balls[Index].At + FVector(0.0, 0.0, 95.0);
			if (BodyJoints.IsValidIndex(Index) && BodyJoints[Index])
			{
				BodyJoints[Index]->SetVisibility(false, true);
			}
			break;
		}
	}
	return Before;
}

void AGloamPathSky::End()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const FBall& Each : Balls)
		{
			if (!Each.bGone)
			{
				Fx->Motes(EGloamMote::Glint, Each.At + FVector(0.0, 0.0, 95.0), FVector::UpVector, 5, 120.f, 1.f, 0.9f, GloamPathSkillsWrightLocal::Brass);
			}
		}
	}
	Destroy();
}

void AGloamPathSky::Fall()
{
	using namespace GloamPathSkillsWrightLocal;
	UGloamSpellCaster* From = Source();
	const FVector Home = GloamKitLib::FeetOf(this);
	TArray<AGloamCreature*> Near;
	From->Gather(Home, Plan.Radius + 100.f, Near);
	Near.RemoveAll([From, &Home](const AGloamCreature* Each) { return !From->CanSee(Home, Each); });
	Near.Sort([&Home](const AGloamCreature& A, const AGloamCreature& B)
	{
		return FVector::DistSquared2D(A.GetActorLocation(), Home) < FVector::DistSquared2D(B.GetActorLocation(), Home);
	});
	const float Size = Plan.FallRadius;
	FGloamHit Blow = Plan.Hit;
	Blow.Amount = Plan.FallAmount;
	Blow.PushSpeed = 300.f;
	const TWeakObjectPtr<UGloamWrightKit> Weak(KitOf(From));
	for (int32 Index = 0; Index < Plan.Falls; ++Index)
	{
		const FVector Out = FRotator(0.f, 90.f * Index + 45.f, 0.f).Vector() * (Plan.Radius * 0.55f);
		const FVector Goal = Near.IsValidIndex(Index) ? GloamKitLib::FeetOf(Near[Index]) : GloamKitLib::Footing(this, Home, Home + Out);
		FVector Start = Home + FVector(0.0, 0.0, 95.0);
		Take(Start);
		AGloamWrightShell::Lob(From, Start, Goal, 0.38f + 0.12f * Index, 230.f, TEXT("SM_MachPlanet"), 0.95f, Plan.Hit.Element,
			[Weak, Size, Blow](const FVector& At)
			{
				if (UGloamWrightKit* Own = Weak.Get())
				{
					Boom(Own, At, Size, Blow.Element, 1.5f, EGloamCue::LodestarLand, 1.25f);
					Own->HurtRound(At, Size, Blow);
				}
			});
	}
}

void AGloamPathSky::Tick(float DeltaTime)
{
	using namespace GloamPathSkillsWrightLocal;
	Super::Tick(DeltaTime);
	UGloamSpellCaster* From = Source();
	const AGloamWizard* Me = Wielder();
	UGloamWrightKit* Own = KitOf(From);
	if (!From || !Me || !Own)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(From, this);
	Age += DeltaTime;
	CueLeft -= DeltaTime;
	if (Age >= Plan.Seconds || Has() == 0)
	{
		if (Plan.FallAmount > 0.f && Has() > 0)
		{
			Fall();
		}
		End();
		return;
	}
	if (!bFixed)
	{
		SetActorLocation(GloamKitLib::FeetOf(Me));
	}
	const float Pace = Own->IsOverwound() ? OverRate : 1.f;
	const float Grown = FMath::InterpEaseOut(0.15f, 1.f, FMath::Clamp(Age / 0.5f, 0.f, 1.f), 2.f);
	const FVector Home = GloamKitLib::FeetOf(this);
	TArray<AGloamCreature*> Near;
	From->Gather(Home, Plan.Radius + BallTouch + 20.f, Near);
	for (int32 Index = 0; Index < Balls.Num(); ++Index)
	{
		if (Balls[Index].bGone)
		{
			continue;
		}
		FBall& One = Balls[Index];
		One.Angle = FMath::Fmod(One.Angle + One.Speed * Pace * DeltaTime, 360.f);
		const FVector Before = One.At;
		One.At = Home + FRotator(0.f, One.Angle, 0.f).Vector() * (One.Ring * Grown);
		const FVector At = One.At;
		if (BodyJoints.IsValidIndex(Index) && BodyJoints[Index])
		{
			BodyJoints[Index]->SetWorldLocationAndRotation(At + FVector(0.0, 0.0, 95.0 + 14.0 * FMath::Sin(Age * 2.3f + Index)),
				FRotator(0.f, FMath::Fmod(Age * 210.f, 360.f), 20.f));
		}
		for (AGloamCreature* Each : Near)
		{
			if (!IsValid(Each) || !Each->IsUp())
			{
				continue;
			}
			const FVector Spot = GloamKitLib::FeetOf(Each);
			if (FMath::PointDistToSegment(Spot, Before, At) > BallTouch + GloamKitLib::RadiusOf(Each) || !From->CanSee(Home, Each))
			{
				continue;
			}
			float& Until = One.Rest.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Each));
			if (Until > Age)
			{
				continue;
			}
			Until = Age + BallRest / Pace;
			FGloamHit Hit = Scaled(Plan.Hit, Share);
			Hit.Origin = Home;
			Hit.PushSpeed = 60.f;
			Hit.Element = Plan.bScorches ? EGloamElement::Ember : Hit.Element;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Sparks(At + FVector(0.0, 0.0, 95.0), (Spot - Before).GetSafeNormal2D(), 7, Hit.Element);
			}
			if (CueLeft <= 0.f)
			{
				CueLeft = 0.09f;
				GloamKitLib::Say(this, EGloamCue::OrreryPass, At, FMath::FRandRange(0.9f, 1.12f));
			}
			Own->Hurt(Each, Hit);
			if (IsActorBeingDestroyed())
			{
				return;                                         // the hit ended the fight and cleared the field
			}
		}
	}
}

bool UGloamFixedSky::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	if (!Hero())
	{
		return false;
	}
	if (AGloamPathSky* Old = Sky.Get())
	{
		Old->End();
	}
	FGloamPlanetPlan Plan;
	Plan.Count = FMath::Max(Numbers.Count, 1);
	Plan.Radius = Numbers.Radius * SkySize;
	Plan.Seconds = (SkySeconds + SkyEach * K()) * Lens().LengthScale;
	Plan.Hit = MachineHit();
	Plan.FallAmount = Rank >= 10 ? Plan.Hit.Amount * SkyFall : 0.f;
	Plan.Falls = SkyFalls;
	Plan.FallRadius = SkyFallSize * Lens().AreaScale;
	Plan.bScorches = Caster->HasPower(EGloamPower::PocketSun);
	Plan.Hit.Amount *= Caster->PowerSkill(EGloamPower::PocketSun);
	Sky = AGloamPathSky::Raise(Caster, Plan, SkyShare, true);
	GloamKitLib::Say(Caster, EGloamCue::OrreryCast, Feet(), 0.75f);
	Hero()->Shake(0.15f);
	GloamKitLib::Buzz(Caster, 0.45f, 0.2f);
	return true;
}

void UGloamFixedSky::Step(float DeltaTime)
{
	const AGloamPathSky* Now = Sky.Get();
	FGloamWrightWorks* Told = Works();
	if (!Told || (!Now && !bShared))
	{
		return;
	}
	bShared = Now != nullptr;
	Told->SkyAt = Now ? GloamKitLib::FeetOf(Now) : FVector::ZeroVector;
	Told->SkyRadius = Now ? Now->Radius() : 0.f;
	Told->SkyShare = GloamPathsWright::SkyRate;
}

void UGloamFixedSky::Clear()
{
	if (AGloamPathSky* Now = Sky.Get())
	{
		Now->Destroy();
	}
	Sky.Reset();
	bShared = false;
	if (FGloamWrightWorks* Told = Works())
	{
		Told->SkyRadius = 0.f;
	}
}

bool UGloamThrownPlanets::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamPathsWright;
	if (!Hero())
	{
		return false;
	}
	if (IsBusy())
	{
		return Press();                                         // only the console can come here
	}
	FGloamPlanetPlan Plan;
	Plan.Count = FMath::Max(Numbers.Count, 1);
	Plan.Radius = Numbers.Radius;
	Plan.Seconds = Numbers.Seconds;
	Plan.Hit = MachineHit();
	Plan.bScorches = Caster->HasPower(EGloamPower::PocketSun);
	Plan.Hit.Amount *= Caster->PowerSkill(EGloamPower::PocketSun);
	Sky = AGloamPathSky::Raise(Caster, Plan, ThrownShare, false);
	Rest = ThrowEvery;
	Wanted = 0;
	bKept = false;
	GloamKitLib::Say(Caster, EGloamCue::OrreryCast, Feet(), 0.95f);
	Hero()->Shake(0.12f);
	GloamKitLib::Buzz(Caster, 0.4f, 0.18f);
	return true;
}

bool UGloamThrownPlanets::Press()
{
	if (Caster->CastingNow() == Row.Spell && Caster->IsWindingUp())
	{
		return true;
	}
	if (!IsBusy())
	{
		return false;
	}
	Wanted = FMath::Min(Wanted + 1, 2);
	bKept = true;
	return true;
}

void UGloamThrownPlanets::Step(float DeltaTime)
{
	Rest = FMath::Max(Rest - DeltaTime, 0.f);
	if (!IsBusy())
	{
		Wanted = 0;
		bKept = false;
		return;
	}
	bKept = bKept && Caster->IsHeldDown(Row.Spell);
	if (Rest <= 0.f && (Wanted > 0 || bKept))
	{
		Wanted = FMath::Max(Wanted - 1, 0);
		Rest = GloamPathsWright::ThrowEvery;
		Throw();
	}
}

void UGloamThrownPlanets::Throw()
{
	using namespace GloamPathSkillsWrightLocal;
	AGloamPathSky* Now = Sky.Get();
	AGloamWizard* Me = Hero();
	if (!Now || !Me)
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FVector Goal = Caster->PickGround(Num::ThrowRange * Lens().LengthScale, Num::ThrowFall);
	FVector Start = UGloamSpellCaster::Raised(Feet());
	const bool bLast = Now->Take(Start) == 1 && RankNow() >= 10;
	const float Size = Num::ThrowSize * Lens().AreaScale;
	FGloamHit Blow = MachineHit(Num::ThrowShare(K()) * (bLast ? Num::ThrowLast : 1.f));
	Blow.PushSpeed = 200.f;
	const TWeakObjectPtr<UGloamThrownPlanets> Weak(this);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Goal, Size, Num::ThrowFall, Blow.Element);
	}
	Me->Perform(EGloamAct::Throw, 0.32f, 0.3f);
	GloamKitLib::Say(Caster, EGloamCue::LodestarCall, Feet(), 1.5f);
	AGloamWrightShell::Lob(Caster, Start, Goal, Num::ThrowFall, 260.f, TEXT("SM_MachPlanet"), bLast ? 1.5f : 1.f, Blow.Element,
		[Weak, Size, Blow, bLast](const FVector& At)
		{
			UGloamThrownPlanets* Self = Weak.Get();
			UGloamWrightKit* Own = Self ? Self->Kit() : nullptr;
			if (!Own)
			{
				return;
			}
			Boom(Own, At, Size, Blow.Element, bLast ? 1.9f : 1.4f, EGloamCue::LodestarLand, bLast ? 0.9f : 1.2f);
			GloamKitLib::Buzz(Own, bLast ? 0.6f : 0.4f, 0.1f);
			if (AGloamWizard* Who = Self->Hero())
			{
				Who->Shake(bLast ? 0.35f : 0.2f);
			}
			for (AGloamCreature* Each : GloamKitLib::StrikeRound(Self->Caster, At, Size, Blow))
			{
				Own->NoteKill(Each);
				if (IsValid(Each) && Each->IsUp())
				{
					Self->Jolt(Each);
				}
			}
		});
}

void UGloamThrownPlanets::Clear()
{
	if (AGloamPathSky* Now = Sky.Get())
	{
		Now->Destroy();
	}
	Sky.Reset();
	Wanted = 0;
	bKept = false;
}
