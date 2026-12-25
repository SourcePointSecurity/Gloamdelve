#include "Hero/GloamWrightKit.h"

#include "Hero/GloamCrossHand.h"

#include "Hero/GloamSecondHand.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamCalling.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"

namespace GloamWrightLocal
{
	constexpr float TensionPerKill = 4.f;
	constexpr float SecondShiftChance = 0.3f;
	constexpr float LikedSeconds = 6.f;

	constexpr float RivetSpeed = 2000.f;
	constexpr float StuckBurst = 1.f / 0.95f;   // three rivets, against one shot
	constexpr float WoundSeconds = 3.f;
	constexpr float WebEvery = 0.8f;
	constexpr float WeaveEvery = 0.4f;
	constexpr float LoneShare = 0.5f;           // the arc of a post without another post
	constexpr float OverCast = 1.25f;
	constexpr float FallShare = 2.5f / 0.9f;    // a falling planet, against one pass
	constexpr float FallSize = 200.f;

	const FLinearColor Brass(0.72f, 0.48f, 0.18f);
	const FLinearColor SteamTint(0.80f, 0.80f, 0.78f);

	struct FTiming
	{
		float Lead;                             // from the press to the moment it happens
		float Whole;                            // until the same skill may begin again
		float Act;                              // length of the move; it may ring out
		EGloamAct Move;
	};

	FTiming Timing(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::RivetShot:     return { 0.06f, 0.26f, 0.36f, EGloamAct::CastOne };
		case EGloamSpell::SpitterTurret: return { 0.14f, 0.38f, 0.62f, EGloamAct::Build };
		case EGloamSpell::ClockworkMice: return { 0.10f, 0.32f, 0.50f, EGloamAct::Throw };
		case EGloamSpell::CoilPost:      return { 0.13f, 0.36f, 0.58f, EGloamAct::Build };
		case EGloamSpell::Overwind:      return { 0.16f, 0.42f, 0.80f, EGloamAct::Crank };
		case EGloamSpell::WalkingEngine: return { 0.22f, 0.50f, 0.80f, EGloamAct::Build };
		case EGloamSpell::MagnetCrank:   return { 0.18f, 0.44f, 0.76f, EGloamAct::Crank };
		case EGloamSpell::GreatOrrery:   return { 0.24f, 0.52f, 0.86f, EGloamAct::CastUp };
		default:                         return { 0.12f, 0.35f, 0.45f, EGloamAct::CastOne };
		}
	}
}

// ---------------------------------------------------------------- Counting

void UGloamWrightKit::Setup(UGloamSpellCaster* InCaster)
{
	Super::Setup(InCaster);
	Reset();
}

void UGloamWrightKit::Soon(float Seconds, TFunction<void()> Do)
{
	if (Caster)
	{
		TWeakObjectPtr<UGloamWrightKit> Weak(this);
		Caster->Later(Seconds, [Weak, Todo = MoveTemp(Do)]()
		{
			if (Weak.IsValid())
			{
				Todo();
			}
		});
	}
}

bool UGloamWrightKit::IsWorking(const AActor* Thing)
{
	if (const AGloamMachine* Stands = ::Cast<AGloamMachine>(Thing))
	{
		return Stands->IsWorking();
	}
	const AGloamEngine* Walks = ::Cast<AGloamEngine>(Thing);
	return Walks && Walks->IsWorking();
}

void UGloamWrightKit::FoldThing(AActor* Thing)
{
	if (AGloamMachine* Stands = ::Cast<AGloamMachine>(Thing))
	{
		Stands->Fold();
	}
	else if (AGloamEngine* Walks = ::Cast<AGloamEngine>(Thing))
	{
		Walks->Fold();
	}
}

void UGloamWrightKit::WindThing(AActor* Thing, float Seconds)
{
	if (AGloamMachine* Stands = ::Cast<AGloamMachine>(Thing))
	{
		Stands->Wind(Seconds);
	}
	else if (AGloamEngine* Walks = ::Cast<AGloamEngine>(Thing))
	{
		Walks->Wind(Seconds);
	}
}

int32 UGloamWrightKit::CountMachines() const
{
	int32 Count = 0;
	for (const FSlot& Each : Machines)
	{
		Count += IsWorking(Each.Thing.Get()) ? 1 : 0;
	}
	return Count + UGloamSecondHand::HoundsThatCount(Caster);
}

int32 UGloamWrightKit::MachineLimit() const
{
	return GloamSecondHandRules::MachineLimit(IsSecond(), Caster && Caster->HasSet(EGloamSetPower::MastersBench)) + Works.Guests;
}

void UGloamWrightKit::Add(AActor* Thing, EGloamMachine Kind)
{
	if (!Thing)
	{
		return;
	}
	Machines.RemoveAll([](const FSlot& Each) { return !IsWorking(Each.Thing.Get()); });
	FSlot& Slot = Machines.AddDefaulted_GetRef();
	Slot.Thing = Thing;
	Slot.Kind = Kind;
	UGloamCrossHand::Built(Caster, ::Cast<AGloamMachine>(Thing));
	while (Machines.Num() > MachineLimit())
	{
		AActor* Old = Machines[0].Thing.Get();
		Machines.RemoveAt(0);
		FoldThing(Old);
	}
	WeaveLeft = 0.f;
}

float UGloamWrightKit::BuildFactor() const
{
	return GloamKitLib::HasStone(this, EGloamKeystone::CommonCentre) ? CommonCentreFactor(CountMachines()) : 1.f;
}

bool UGloamWrightKit::StaysAgain() const
{
	return GloamKitLib::HasStone(this, EGloamKeystone::SecondShift) && FMath::FRand() < GloamWrightLocal::SecondShiftChance;
}

bool UGloamWrightKit::SpendTight()
{
	const AGloamWizard* Me = Hero();
	if (!Me || Caster->IsEcho() || !GloamKitLib::HasStone(this, EGloamKeystone::TightSpring) || Me->GetMana() < Me->GetMaxMana() - 0.5f)
	{
		return false;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Me->GetActorLocation()), FVector::UpVector, 16, 230.f, 1.f, 1.1f, GloamWrightLocal::Brass);
	}
	return true;
}

void UGloamWrightKit::FoldAll()
{
	const TArray<FSlot> Before = Machines;
	Machines.Reset();
	ClearWeb();
	for (const FSlot& Each : Before)
	{
		FoldThing(Each.Thing.Get());
	}
	if (AGloamPlanets* Old = Sky.Get())
	{
		Old->End();
	}
	OverLeft = 0.f;
}

FString UGloamWrightKit::Describe() const
{
	const AGloamWizard* Me = Hero();
	FString Text = FString::Printf(TEXT("tension %.0f, %d of %d machines, %d arcs, %d weak ones, overwound %.1f s:"), Me ? Me->GetMana() : 0.f,
		CountMachines(), MachineLimit(), Web.Num(), Strays.Num(), FMath::Max(OverLeft, 0.f));
	static const TCHAR* Names[] = { TEXT("turret"), TEXT("post"), TEXT("magnet"), TEXT("engine") };
	for (const FSlot& Each : Machines)
	{
		if (IsWorking(Each.Thing.Get()))
		{
			Text += FString::Printf(TEXT(" %s"), Names[static_cast<int32>(Each.Kind)]);
		}
	}
	return Text;
}

// ---------------------------------------------------------------- What machines ask for

AGloamCreature* UGloamWrightKit::Favourite(const FVector& From, float Range) const
{
	if (AGloamCreature* Marked = Works.MarkedFrom(Caster, From, Range))
	{
		return Marked;                                          // a path of Rivet Shot or Magnet Crank
	}
	AGloamCreature* Each = Liked.Get();
	const bool bGood = Each && LikedLeft > 0.f && Each->IsUp()
		&& FVector::Dist2D(Each->GetActorLocation(), From) < Range + GloamKitLib::RadiusOf(Each) && Caster && Caster->CanSee(From, Each);
	return bGood ? Each : nullptr;
}

AGloamCreature* UGloamWrightKit::PreyFor(const FVector& From, float Range) const
{
	if (AGloamCreature* Known = Favourite(From, Range))
	{
		return Known;
	}
	AGloamCreature* Best = nullptr;
	double Closest = TNumericLimits<double>::Max();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode || !Caster)
	{
		return nullptr;
	}
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || Foe->IsUnaware())
		{
			continue;                                           // it does not start fights that the hero may want to avoid
		}
		const double Gap = FVector::Dist2D(Foe->GetActorLocation(), From);
		if (Gap < Range + GloamKitLib::RadiusOf(Foe) && Gap < Closest && Caster->CanSee(From, Foe))
		{
			Closest = Gap;
			Best = Foe;
		}
	}
	return Best;
}

void UGloamWrightKit::NoteKill(const AGloamCreature* Victim)
{
	if (Caster && (!IsValid(Victim) || !Victim->IsUp()))
	{
		Caster->GainMana(GloamWrightLocal::TensionPerKill * (IsSecond() ? GloamCalling::GiveShare : 1.f));
	}
}

void UGloamWrightKit::Hurt(AGloamCreature* Victim, const FGloamHit& Hit)
{
	if (IsValid(Victim) && Victim->IsUp())
	{
		GloamKitLib::Strike(Caster, Victim, Hit);
		NoteKill(Victim);
	}
}

void UGloamWrightKit::HurtRound(const FVector& At, float Radius, const FGloamHit& Hit)
{
	for (const AGloamCreature* Each : GloamKitLib::StrikeRound(Caster, At, Radius, Hit))
	{
		NoteKill(Each);
	}
}

FGloamHit UGloamWrightKit::MachineHit(EGloamSpell Spell, float Share) const
{
	FGloamHit Hit = Caster->HitOf(Spell, Share);
	Hit.Amount *= GloamKitLib::SheetOf(this).CompanionScale;
	return Hit;
}

FVector UGloamWrightKit::PlaceFor(int32 Index, int32 Count, float Apart) const
{
	const AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Way = Me ? Me->GetAim() : FVector::ForwardVector;
	const FVector Side(-Way.Y, Way.X, 0.0);
	// Out in front first and then to the side, so that a wall on one side does not put two on one spot.
	const FVector Front = GloamKitLib::Footing(this, Feet, Feet + Way * 130.f);
	return GloamKitLib::Footing(this, Front, Front + Side * ((Index - (Count - 1) * 0.5f) * Apart));
}

template <typename T>
void UGloamWrightKit::Stand(FGloamMachinePlan Plan, int32 Count, float Apart)
{
	const AGloamWizard* Me = Hero();
	Plan.Facing = Me->GetAim();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Plan.At = PlaceFor(Index, Count, Apart);
		if (T* Thing = GloamKitLib::Spawn<T>(Caster->GetWorld(), Plan.At))
		{
			Thing->Set(Caster, Plan);
			Add(Thing, Plan.Kind);
		}
	}
}

// ---------------------------------------------------------------- From press to effect

float UGloamWrightKit::WalkWhileCasting(EGloamSpell Spell) const
{
	switch (Spell)
	{
	case EGloamSpell::RivetShot: return 0.85f;
	case EGloamSpell::Overwind:  return 1.f;
	default:                     return Super::WalkWhileCasting(Spell);
	}
}

void UGloamWrightKit::Begin(EGloamSpell Spell, float& OutLead, float& OutWhole)
{
	using namespace GloamWrightLocal;
	AGloamWizard* Me = Hero();
	if (!Me)
	{
		return;
	}
	FTiming Times = Timing(Spell);
	UGloamPowers4::Pace(Caster, Spell, Times.Lead, Times.Whole, Times.Act);
	const float Quick =(OverLeft > 0.f ? OverCast : 1.f) * Works.MakerCast;
	OutLead = Times.Lead / Quick;
	OutWhole = Times.Whole / Quick;
	const float Pace = Quick * FMath::Max(GloamKitLib::SheetOf(this).CastRate, 0.1f);
	Me->Perform(Times.Move, Times.Act / Pace, Times.Lead / Times.Act);
	if (Spell == EGloamSpell::RivetShot)
	{
		return;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		if (Spell == EGloamSpell::GreatOrrery)
		{
			Me->GlowHand(Caster->ElementOf(Spell), 1.f);
			Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(Me->GetActorLocation()), FVector::UpVector, 18, 260.f, 0.5f, 1.1f, Brass);
		}
		else
		{
			Fx->Motes(EGloamMote::Spark, Me->HandAt(true), FVector::UpVector, 6, 170.f, 1.f, 0.7f, Brass);
		}
	}
}

bool UGloamWrightKit::Cast(EGloamSpell Spell, const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	if (!Me || !Caster)
	{
		return false;
	}
	switch (Spell)
	{
	case EGloamSpell::RivetShot:     Rivet(Numbers, Rank); return true;
	case EGloamSpell::SpitterTurret: Turrets(Numbers, Rank); return true;
	case EGloamSpell::ClockworkMice: Mice(Numbers, Rank); return true;
	case EGloamSpell::CoilPost:      Posts(Numbers, Rank); return true;
	case EGloamSpell::Overwind:      Overwind(Numbers, Rank); return true;
	case EGloamSpell::WalkingEngine: Engines(Numbers, Rank); return true;
	case EGloamSpell::MagnetCrank:   Magnet(Numbers, Rank); return true;
	case EGloamSpell::GreatOrrery:   Orrery(Numbers, Rank); return true;
	default:                         return false;
	}
}

// ---------------------------------------------------------------- Rivet Shot

void UGloamWrightKit::Rivet(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWrightLocal;
	AGloamWizard* Me = Hero();
	const FVector Way = Works.Bend(Caster, GloamKitLib::ShotAim(Caster, RivetSpeed), Numbers.Range);
	const int32 Count = FMath::Max(Numbers.Count, 1);
	FGloamBarbPlan Shot;
	Shot.From = GloamKitLib::Muzzle(Caster, Way);
	Shot.Speed = RivetSpeed;
	Shot.Range = Numbers.Range > 0.f ? Numbers.Range : 1300.f;
	Shot.Size = 0.85f;
	Shot.MeshScale = FVector(1.7, 1.0, 1.0);
	Shot.Colour = GloamElementColour(EGloamElement::Ember);     // hot from the key
	Shot.Glow = 5.f;
	Shot.bTrail = true;
	Shot.FocusPerHit = FMath::Max(-Numbers.Mana, 0.f);
	Shot.Hit = Caster->HitOf(EGloamSpell::RivetShot);
	Shot.Hit.PushSpeed = 60.f;
	UGloamPowers4::DressBolt(Caster, Shot);
	const TWeakObjectPtr<UGloamWrightKit> Weak(this);
	Shot.OnHit = [Weak, Rank](AGloamCreature* Victim, const FVector& At)
	{
		if (UGloamWrightKit* Self = Weak.Get())
		{
			Self->RivetHit(Victim, At, Rank);
		}
	};
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Shot.Direction = FRotator(0.f, (Index - (Count - 1) * 0.5f) * UGloamPowers4::Spread(Caster, 7.f), 0.f).RotateVector(Way);
		AGloamBarb::Shoot(Caster, Shot);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector Hand = Me->HandAt(true);
		Fx->Motes(EGloamMote::Spark, Hand, Way, 6, 460.f, 0.3f, 0.7f, GloamElementColour(EGloamElement::Ember));
		Fx->Motes(EGloamMote::Steam, Hand, FVector::UpVector, 2, 80.f, 0.8f, 0.6f, SteamTint);
	}
	GloamKitLib::Say(this, EGloamCue::RivetShot, GloamKitLib::FeetOf(Me), FMath::FRandRange(0.94f, 1.07f));
	GloamKitLib::Buzz(this, 0.14f, 0.04f);
}

void UGloamWrightKit::RivetHit(AGloamCreature* Victim, const FVector& At, int32 Rank)
{
	using namespace GloamWrightLocal;
	++RivetHits;
	if (Rank >= 10 && RivetHits % 4 == 0)
	{
		// In turn, so that all of them get something.
		TArray<AActor*> Running;
		for (const FSlot& Each : Machines)
		{
			if (IsWorking(Each.Thing.Get()))
			{
				Running.Add(Each.Thing.Get());
			}
		}
		if (Running.Num() > 0)
		{
			AActor* Lucky = Running[NextWound++ % Running.Num()];
			WindThing(Lucky, WoundSeconds);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(GloamKitLib::FeetOf(Lucky), 80.f, 0.25f, EGloamElement::Ember);
			}
		}
	}
	if (!IsValid(Victim) || !Victim->IsUp())
	{
		Stuck.Remove(TWeakObjectPtr<AGloamCreature>(Victim));
		return;
	}
	Liked = Victim;
	LikedLeft = LikedSeconds;
	if (Rank < 5)
	{
		return;
	}
	int32& Rivets = Stuck.FindOrAdd(TWeakObjectPtr<AGloamCreature>(Victim));
	if (++Rivets < 3)
	{
		return;
	}
	Rivets = 0;
	const FVector Spot = UGloamSpellCaster::Raised(Victim->GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Burst(Spot, 80.f, EGloamElement::Ember, 0.9f);
		Fx->Motes(EGloamMote::Splinter, Spot, FVector::UpVector, 12, 420.f, 1.f, 0.9f, Brass);
	}
	GloamKitLib::Say(this, EGloamCue::MouseBurst, Spot, 1.5f);
	FGloamHit Pop = Caster->HitOf(EGloamSpell::RivetShot, StuckBurst);
	Pop.PushSpeed = 120.f;
	GloamKitLib::Strike(Caster, Victim, Pop);                   // last: it may end the fight
}

// ---------------------------------------------------------------- Things that are built

void UGloamWrightKit::Turrets(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	FGloamMachinePlan Plan;
	Plan.Kind = EGloamMachine::Turret;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 20.f;
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 900.f;
	Plan.Radius = Numbers.Radius;
	Plan.Rank = Rank;
	Plan.Hit = MachineHit(EGloamSpell::SpitterTurret);
	const int32 Count = FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1);
	Stand<AGloamTurret>(Plan, Count, 120.f);
	GloamKitLib::Buzz(this, 0.3f, 0.09f);
}

void UGloamWrightKit::Mice(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	const FVector Way = Me->GetAim();
	const int32 Count = FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1);
	FGloamMousePlan Plan;
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 1200.f;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 160.f;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 8.f;
	Plan.EmberSeconds = Rank >= 10 ? 3.f * GloamKitLib::LensOf(Caster, EGloamSpell::ClockworkMice).LengthScale : 0.f;
	Plan.Hit = MachineHit(EGloamSpell::ClockworkMice);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Off = (Index - (Count - 1) * 0.5f) * FMath::Min(34.f, 200.f / Count);
		Plan.Number = Index;
		Plan.Way = FRotator(0.f, Off, 0.f).RotateVector(Way);
		Plan.At = GloamKitLib::Footing(this, Feet, Feet + Plan.Way * 55.f);
		AGloamMouse::Let(Caster, Plan);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Spark, Feet + Way * 50.f + FVector(0.0, 0.0, 20.0), Way, 10, 260.f, 0.7f, 0.7f, GloamWrightLocal::Brass);
	}
	GloamKitLib::Say(this, EGloamCue::MachineBuild, Feet, 1.5f);
	GloamKitLib::Buzz(this, 0.2f, 0.07f);
}

void UGloamWrightKit::DropMouse(const FVector& At)
{
	const FGloamSpellNumbers Numbers = GloamKitLib::NumbersOf(this, EGloamSpell::ClockworkMice);
	FGloamMousePlan Plan;
	Plan.At = At;
	Plan.Way = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 1200.f;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 160.f;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 8.f;
	const FGloamCredit Credit(Caster, EGloamSpell::ClockworkMice);
	Plan.Hit = MachineHit(EGloamSpell::ClockworkMice);
	Plan.Hit.Amount *= Caster->PowerShare(EGloamPower::SpareParts);
	AGloamMouse::Let(Caster, Plan);
}

void UGloamWrightKit::Posts(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	FGloamMachinePlan Plan;
	Plan.Kind = EGloamMachine::Post;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 15.f;
	Plan.Range = Numbers.Range > 0.f ? Numbers.Range : 800.f;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 60.f;
	Plan.Rank = Rank;
	Plan.Hit = MachineHit(EGloamSpell::CoilPost);
	const int32 Count = FMath::Max(Numbers.Count, 1) * (SpendTight() ? 2 : 1);
	Stand<AGloamCoil>(Plan, Count, 300.f);                      // wide apart, so that the arc between them is worth something
	GloamKitLib::Say(this, EGloamCue::CoilHum, GloamKitLib::FeetOf(Hero()), 1.f);
	GloamKitLib::Buzz(this, 0.3f, 0.09f);
}

void UGloamWrightKit::Engines(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	int32 Count = FMath::Max(Numbers.Count, 1);
	Count += Caster->HasPower(EGloamPower::IronNursery) ? 1 : 0;
	Count *= SpendTight() ? 2 : 1;
	Count = FMath::Min(Count, MachineLimit());
	// New ones take the place of the old.
	const TArray<FSlot> Before = Machines;
	for (const FSlot& Each : Before)
	{
		if (Each.Kind == EGloamMachine::Engine)
		{
			FoldThing(Each.Thing.Get());
		}
	}
	FGloamEnginePlan Plan;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 25.f;
	Plan.StompRadius = Rank >= 5 ? (Numbers.Radius > 0.f ? Numbers.Radius : 220.f) : 0.f;
	Plan.bEndless = Rank >= 10;
	Plan.Hit = MachineHit(EGloamSpell::WalkingEngine);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Plan.Number = Index;
		Plan.Hit.Amount *= Index > 0 && Index == Count - 1 ? Caster->PowerShare(EGloamPower::IronNursery) : 1.f;      // the one it adds
		Add(AGloamEngine::Start(Caster, Plan), EGloamMachine::Engine);
	}
	if (AGloamWizard* Me = Hero())
	{
		Me->Shake(0.12f);
	}
	GloamKitLib::Buzz(this, 0.4f, 0.14f);
}

void UGloamWrightKit::Magnet(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	const AGloamWizard* Me = Hero();
	FGloamMachinePlan Plan;
	Plan.Kind = EGloamMachine::Magnet;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 2.5f;
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 450.f;
	Plan.Rank = Rank;
	Plan.Facing = Me->GetAim();
	Plan.Hit = MachineHit(EGloamSpell::MagnetCrank);
	const FVector Feet = GloamKitLib::FeetOf(Me);
	Plan.At = GloamKitLib::Footing(this, Feet, Caster->PickGround(Numbers.Range > 0.f ? Numbers.Range : 900.f, 0.2f));
	if (AGloamMagnet* Thing = GloamKitLib::Spawn<AGloamMagnet>(Caster->GetWorld(), Plan.At))
	{
		Thing->Set(Caster, Plan);
		Add(Thing, EGloamMachine::Magnet);
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Beam(Me->HandAt(true), Plan.At + FVector(0.0, 0.0, 70.0), 6.f, 0.15f, Plan.Hit.Element);
	}
	GloamKitLib::Buzz(this, 0.4f, 0.15f);
}

void UGloamWrightKit::Orrery(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	using namespace GloamWrightLocal;
	if (AGloamPlanets* Old = Sky.Get())
	{
		Old->End();
	}
	const FGloamLensEffect& Lens = GloamKitLib::LensOf(Caster, EGloamSpell::GreatOrrery);
	FGloamPlanetPlan Plan;
	Plan.Count = Numbers.Count > 0 ? Numbers.Count : (Rank >= 5 ? 5 : 3);
	Plan.Radius = Numbers.Radius > 0.f ? Numbers.Radius : 520.f;
	Plan.Seconds = Numbers.Seconds > 0.f ? Numbers.Seconds : 8.f;
	Plan.Hit = MachineHit(EGloamSpell::GreatOrrery);
	Plan.FallAmount = Rank >= 10 ? MachineHit(EGloamSpell::GreatOrrery, FallShare).Amount : 0.f;
	Plan.Falls = 4;                                             // a Split lens is in Count: one planet more
	Plan.FallRadius = FallSize * Lens.AreaScale;
	Plan.bScorches = Caster->HasPower(EGloamPower::PocketSun);
	Plan.Hit.Amount *= Caster->PowerSkill(EGloamPower::PocketSun);
	Sky = AGloamPlanets::Raise(Caster, Plan);
	AGloamWizard* Me = Hero();
	GloamKitLib::Say(this, EGloamCue::OrreryCast, GloamKitLib::FeetOf(Me), 0.85f);
	Me->Shake(0.15f);
	GloamKitLib::Buzz(this, 0.45f, 0.2f);
}

// ---------------------------------------------------------------- Overwind

void UGloamWrightKit::Overwind(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Me = Hero();
	const FVector Feet = GloamKitLib::FeetOf(Me);
	OverLeft = Numbers.Seconds > 0.f ? Numbers.Seconds : 6.f;
	OverBeat = 0.f;
	OverRadius = Rank >= 10 ? (Numbers.Radius > 0.f ? Numbers.Radius : 200.f) : 0.f;
	OverHit = MachineHit(EGloamSpell::Overwind);
	if (Rank >= 5)
	{
		// What has no health has only its time to mend.
		for (const FSlot& Each : Machines)
		{
			if (AGloamEngine* Walks = ::Cast<AGloamEngine>(Each.Thing.Get()))
			{
				Walks->Mend();
			}
			else if (AGloamMachine* Stands = ::Cast<AGloamMachine>(Each.Thing.Get()))
			{
				Stands->Mend();
			}
		}
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(Feet, 180.f, 0.3f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Steam, UGloamSpellCaster::Raised(Feet), FVector::UpVector, 9, 300.f, 0.9f, 0.9f, GloamWrightLocal::SteamTint);
		for (const FSlot& Each : Machines)
		{
			if (IsWorking(Each.Thing.Get()))
			{
				Fx->Ring(GloamKitLib::FeetOf(Each.Thing.Get()), 110.f, 0.4f, EGloamElement::Force);
			}
		}
	}
	GloamKitLib::Say(this, EGloamCue::Overwind, Feet, FMath::FRandRange(0.97f, 1.03f));
	GloamKitLib::Buzz(this, 0.45f, 0.25f);
}

void UGloamWrightKit::EndOverwind()
{
	OverLeft = 0.f;
	if (OverRadius <= 0.f || OverHit.Amount <= 0.f)
	{
		return;
	}
	const FGloamCredit Credit(Caster, EGloamSpell::Overwind);
	const float Size = OverRadius;
	const FGloamHit Hit = OverHit;
	const TArray<FSlot> Now = Machines;                         // a burst may end the fight and empty the list
	for (const FSlot& Each : Now)
	{
		const AActor* Thing = Each.Thing.Get();
		if (!IsValid(Thing) || !IsWorking(Thing))
		{
			continue;
		}
		const FVector At = GloamKitLib::FeetOf(Thing);
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Burst(UGloamSpellCaster::Raised(At), Size, EGloamElement::Force, 1.1f);
			Fx->Ring(At, Size, 0.2f, EGloamElement::Force);
			Fx->Motes(EGloamMote::Steam, At + FVector(0.0, 0.0, 50.0), FVector::UpVector, 9, 420.f, 1.f, 1.0f, GloamWrightLocal::SteamTint);
		}
		GloamKitLib::Say(this, EGloamCue::MouseBurst, At, 0.9f);
		HurtRound(At, Size, Hit);
	}
}

// ---------------------------------------------------------------- The arcs of Coil Post

void UGloamWrightKit::ClearWeb()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		for (const FLink& Each : Web)
		{
			Fx->EndPool(Each.Look);
		}
		for (const FStray& Each : Strays)
		{
			Fx->EndPool(Each.Look);
		}
	}
	TidyTraps(true);
	Web.Reset();
	Strays.Reset();
}

void UGloamWrightKit::TidyWeb()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	const AActor* Me = Hero();
	for (int32 Index = Web.Num() - 1; Index >= 0; --Index)
	{
		if (!IsWorking(Web[Index].From.Get()) || !IsWorking(Web[Index].To.Get()))
		{
			if (Fx)
			{
				Fx->EndPool(Web[Index].Look);
			}
			Web.RemoveAtSwap(Index);
			WeaveLeft = 0.f;                                    // the post that is left may stand alone now
		}
	}
	for (int32 Index = Strays.Num() - 1; Index >= 0; --Index)
	{
		const AActor* End = Strays[Index].To.Get();
		if (!IsWorking(Strays[Index].From.Get()) || !End || (End != Me && !IsWorking(End)))
		{
			if (Fx)
			{
				Fx->EndPool(Strays[Index].Look);
			}
			Strays.RemoveAtSwap(Index);
			WeaveLeft = 0.f;
		}
	}
	TidyTraps(false);
}

void UGloamWrightKit::WeaveWeb()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	TArray<AGloamCoil*, TInlineAllocator<12>> Standing;
	for (const FSlot& Each : Machines)
	{
		AGloamCoil* Post = Each.Kind == EGloamMachine::Post ? ::Cast<AGloamCoil>(Each.Thing.Get()) : nullptr;
		if (Post && Post->IsWorking())
		{
			Standing.Add(Post);
		}
	}
	for (int32 First = 0; First < Standing.Num(); ++First)
	{
		for (int32 Second = First + 1; Second < Standing.Num(); ++Second)
		{
			AGloamCoil* A = Standing[First];
			AGloamCoil* B = Standing[Second];
			const bool bKnown = Web.ContainsByPredicate([A, B](const FLink& Each) { return Each.From.Get() == A && Each.To.Get() == B; });
			const float Reach = FMath::Max(A->GetPlan().Range, B->GetPlan().Range);
			if (bKnown || FVector::Dist2D(A->GetActorLocation(), B->GetActorLocation()) > Reach
				|| !GloamKitLib::OpenBetween(this, A->GetActorLocation(), B->GetActorLocation()))
			{
				continue;                                       // posts do not move, so a link that is there stays
			}
			FLink& Link = Web.AddDefaulted_GetRef();
			Link.From = A;
			Link.To = B;
			Link.Look = Fx ? Fx->Chain(A->Tip(), B->Tip(), B->GetPlan().Hit.Element) : 0;
			WebBeat = FMath::Min(WebBeat, 0.15f);
		}
	}
	WeaveTraps(Standing);
	WeaveStrays(Standing);
}

// A post that stands alone still does something: a weak arc to the nearest other machine, or else to the hero.
void UGloamWrightKit::WeaveStrays(const TArray<AGloamCoil*, TInlineAllocator<12>>& Standing)
{
	UGloamFx* Fx = UGloamFx::Get(this);
	for (AGloamCoil* Post : Standing)
	{
		const FVector Here = GloamKitLib::FeetOf(Post);
		const float Reach = Post->GetPlan().Range;
		AActor* Goal = nullptr;
		if (!HasTrapArc(Post) && !Web.ContainsByPredicate([Post](const FLink& Each) { return Each.From.Get() == Post || Each.To.Get() == Post; }))
		{
			double Closest = Reach;
			for (const FSlot& Each : Machines)
			{
				AActor* Thing = Each.Thing.Get();
				if (Each.Kind == EGloamMachine::Post || !IsWorking(Thing))
				{
					continue;                                   // a post that is not joined is too far away, or behind a wall
				}
				const double Gap = FVector::Dist2D(Thing->GetActorLocation(), Here);
				if (Gap <= Closest && GloamKitLib::OpenBetween(this, Here, Thing->GetActorLocation()))
				{
					Closest = Gap;
					Goal = Thing;
				}
			}
			AGloamWizard* Me = Hero();
			if (!Goal && Me && FVector::Dist2D(Me->GetActorLocation(), Here) <= Reach && GloamKitLib::OpenBetween(this, Here, Me->GetActorLocation()))
			{
				Goal = Me;
			}
		}
		const int32 Known = Strays.IndexOfByPredicate([Post](const FStray& Each) { return Each.From.Get() == Post; });
		if (Known != INDEX_NONE)
		{
			if (Strays[Known].To.Get() == Goal)
			{
				continue;
			}
			if (Fx)
			{
				Fx->EndPool(Strays[Known].Look);
			}
			Strays.RemoveAtSwap(Known);
		}
		if (Goal)
		{
			const AGloamMachine* Stands = ::Cast<AGloamMachine>(Goal);
			FStray& Arc = Strays.AddDefaulted_GetRef();
			Arc.From = Post;
			Arc.To = Goal;
			Arc.Look = Fx ? Fx->Chain(Post->Tip(), Stands ? Stands->Crown() : Goal->GetRootComponent(), Post->GetPlan().Hit.Element) : 0;
		}
	}
}

void UGloamWrightKit::StepWeb(float DeltaTime)
{
	TidyWeb();
	WeaveLeft -= DeltaTime;
	if (WeaveLeft <= 0.f)
	{
		WeaveLeft = GloamWrightLocal::WeaveEvery;
		WeaveWeb();
	}
	const AGloamCoil* Newest = nullptr;
	for (int32 Index = Machines.Num() - 1; Index >= 0 && !Newest; --Index)
	{
		const AGloamCoil* Post = ::Cast<AGloamCoil>(Machines[Index].Thing.Get());
		Newest = Post && Post->IsWorking() ? Post : nullptr;
	}
	if (!Newest)
	{
		WebBeat = 0.f;
		return;
	}
	WebBeat -= DeltaTime * Newest->RateNow();
	if (WebBeat <= 0.f)
	{
		WebBeat += GloamWrightLocal::WebEvery;
		BeatWeb();
	}
}

void UGloamWrightKit::BeatWeb()
{
	// The whole web beats at once and strikes everybody once, however many arcs cross there.
	UGloamFx* Fx = UGloamFx::Get(this);
	TArray<AGloamCreature*> Victims;
	const FGloamMachinePlan* Plan = nullptr;
	TArray<AGloamCoil*, TInlineAllocator<12>> Standing;
	for (const FSlot& Each : Machines)
	{
		AGloamCoil* Post = ::Cast<AGloamCoil>(Each.Thing.Get());
		if (Post && Post->IsWorking())
		{
			Standing.Add(Post);
			Post->Flare();
			Plan = &Post->GetPlan();                            // of the newest one
			// A post by itself strikes only who leans on it.
			TArray<AGloamCreature*> Near;
			Caster->Gather(Post->GetActorLocation(), 45.f, Near);
			for (AGloamCreature* Foe : Near)
			{
				Victims.AddUnique(Foe);
			}
		}
	}
	if (!Plan)
	{
		return;
	}
	const FGloamMachinePlan Now = *Plan;
	const auto Linked = [this](const AGloamCoil* A, const AGloamCoil* B)
	{
		return Web.ContainsByPredicate([A, B](const FLink& Each)
		{
			return (Each.From.Get() == A && Each.To.Get() == B) || (Each.From.Get() == B && Each.To.Get() == A);
		});
	};
	for (const FLink& Each : Web)
	{
		const AGloamCoil* A = Each.From.Get();
		const AGloamCoil* B = Each.To.Get();
		if (!A || !B)
		{
			continue;
		}
		for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, A->GetActorLocation(), B->GetActorLocation(), Now.Radius))
		{
			Victims.AddUnique(Foe);
		}
		if (Fx && A->Tip() && B->Tip())
		{
			Fx->Beam(A->Tip()->GetComponentLocation(), B->Tip()->GetComponentLocation(), 11.f, 0.16f, Now.Hit.Element);
		}
	}
	if (Now.Rank >= 10)
	{
		for (int32 I = 0; I < Standing.Num(); ++I)
		{
			for (int32 J = I + 1; J < Standing.Num(); ++J)
			{
				for (int32 K = J + 1; K < Standing.Num(); ++K)
				{
					if (!Linked(Standing[I], Standing[J]) || !Linked(Standing[J], Standing[K]) || !Linked(Standing[I], Standing[K]))
					{
						continue;
					}
					const FVector A = GloamKitLib::FeetOf(Standing[I]);
					const FVector B = GloamKitLib::FeetOf(Standing[J]);
					const FVector C = GloamKitLib::FeetOf(Standing[K]);
					const FVector Heart = (A + B + C) / 3.0;
					const float Reach = static_cast<float>(FMath::Max3(FVector::Dist2D(A, Heart), FVector::Dist2D(B, Heart), FVector::Dist2D(C, Heart)));
					TArray<AGloamCreature*> Near;
					Caster->Gather(Heart, Reach, Near);
					for (AGloamCreature* Foe : Near)
					{
						if (GloamKitLib::InTriangle(Foe->GetActorLocation(), A, B, C) && Caster->CanSee(Heart, Foe))
						{
							Victims.AddUnique(Foe);
						}
					}
					if (Fx)
					{
						Fx->Motes(EGloamMote::Spark, Heart, FVector::UpVector, 10, 260.f, 1.f, 0.8f, GloamElementColour(Now.Hit.Element));
					}
				}
			}
		}
	}
	BeatTraps(Victims, Now.Radius, Now.Hit.Element);
	const int32 InFull = Victims.Num();                         // everybody after these is only grazed by a weak arc
	for (const FStray& Each : Strays)
	{
		const AGloamCoil* Post = Each.From.Get();
		const AActor* End = Each.To.Get();
		if (!Post || !End)
		{
			continue;
		}
		for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, Post->GetActorLocation(), End->GetActorLocation(), Now.Radius))
		{
			Victims.AddUnique(Foe);
		}
		const AGloamMachine* Stands = ::Cast<AGloamMachine>(End);
		const USceneComponent* Far = Stands ? Stands->Crown() : End->GetRootComponent();
		if (Fx && Post->Tip() && Far)
		{
			Fx->Beam(Post->Tip()->GetComponentLocation(), Far->GetComponentLocation(), 6.f, 0.13f, Now.Hit.Element);
		}
	}
	if (Victims.Num() == 0)
	{
		return;
	}
	const FGloamCredit Credit(Caster, EGloamSpell::CoilPost);
	AGloamWizard* Me = Hero();
	const bool bLensed = GloamKitLib::LensOf(Caster, EGloamSpell::CoilPost).Element != EGloamElement::Count;
	const float Wire = Caster->HasPower(EGloamPower::LiveWire) ? Caster->PowerShare(EGloamPower::LiveWire) : 0.f;
	GloamKitLib::Say(this, EGloamCue::CoilHum, Victims[0]->GetActorLocation(), FMath::FRandRange(1.1f, 1.3f));
	for (int32 Index = 0; Index < Victims.Num(); ++Index)
	{
		AGloamCreature* Foe = Victims[Index];
		if (!IsValid(Foe) || !Foe->IsUp())
		{
			continue;
		}
		const FVector Chest = UGloamSpellCaster::Raised(Foe->GetActorLocation());
		if (Fx)
		{
			Fx->Sparks(Chest, FVector::UpVector, 5, Now.Hit.Element);
		}
		FGloamHit Hit = Now.Hit;
		Hit.Amount *= (Index < InFull ? 1.f : GloamWrightLocal::LoneShare) * (Wire > 1.f ? Caster->PowerSkill(EGloamPower::LiveWire) : 1.f);
		Hit.Origin = Foe->GetActorLocation();
		Hit.bStatus = bLensed || (Wire > 0.f && FMath::FRand() <= Wire);                        // the arcs themselves do not jolt; Live Wire does that
		Hurt(Foe, Hit);
		if (Now.Rank >= 5 && IsValid(Foe) && Foe->IsUp())
		{
			FGloamHit Slow;                                     // no harm, only the slowness of a chill
			Slow.Element = EGloamElement::Brine;
			Slow.Origin = Foe->GetActorLocation();
			Foe->TakeHit(Slow, Me);
		}
	}
}

// ---------------------------------------------------------------- Each frame

void UGloamWrightKit::Step(float DeltaTime, uint32 Held)
{
	AGloamWizard* Me = Hero();
	if (!Me || !Caster || !Me->IsUp())
	{
		return;
	}
	LikedLeft -= DeltaTime;
	TidyLeft -= DeltaTime;
	if (TidyLeft <= 0.f)
	{
		TidyLeft = 1.f;
		Machines.RemoveAll([](const FSlot& Each) { return !IsWorking(Each.Thing.Get()); });
		for (auto It = Stuck.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid() || !It.Key()->IsUp())
			{
				It.RemoveCurrent();
			}
		}
	}
	if (OverLeft > 0.f)
	{
		OverLeft -= DeltaTime;
		OverBeat -= DeltaTime;
		if (OverBeat <= 0.f)
		{
			OverBeat = 0.3f;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Steam, Me->HandAt(true), FVector::UpVector, 3, 110.f, 0.7f, 0.8f, GloamWrightLocal::SteamTint);
			}
		}
		if (OverLeft <= 0.f)
		{
			EndOverwind();
			if (!Me->IsUp())
			{
				return;
			}
		}
	}
	StepWeb(DeltaTime);
}

void UGloamWrightKit::Reset()
{
	ClearWeb();
	Orders.Reset();
	Machines.Reset();                                           // the caster destroys what it was told to remember
	Sky.Reset();
	Liked.Reset();
	LikedLeft = 0.f;
	Stuck.Reset();
	RivetHits = 0;
	OverLeft = 0.f;
	OverRadius = 0.f;
	WebBeat = 0.f;
	WeaveLeft = 0.f;
}

void UGloamWrightKit::SheetChanged()
{
	for (const FSlot& Each : Machines)
	{
		if (AGloamEngine* Walks = ::Cast<AGloamEngine>(Each.Thing.Get()))
		{
			Walks->Grow(false);
		}
	}
}
