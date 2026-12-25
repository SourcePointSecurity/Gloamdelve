// Behind Hero/GloamPathsWizard.h. The name differs from Rules/GloamPathsWizard.cpp, or both would be built into one object file.
#include "Hero/GloamPathsWizard.h"

#include "GloamCreature.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeShot.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamSecondHand.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamGround.h"
#include "World/GloamSky.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace GloamWizardPathsLocal
{
	constexpr float Fade = 0.18f;             // a push of speed v carries a foe v x this, see GloamCreature.cpp
	constexpr float PressGap = 0.18f;         // a second press this soon after the first is the same thumb
	constexpr float Split = 0.45f;            // Split Wick: each of two darts
	const FLinearColor MoonBrass(0.55f, 0.38f, 0.14f);
	const FLinearColor MoonGold(1.f, 0.74f, 0.34f);

	FVector Around(float Degrees)
	{
		return FRotator(0.f, Degrees, 0.f).Vector();
	}

	// For spells: a pane of the hero does not count, walls do.
	bool WayIsOpen(const UGloamSpellCaster* Caster, const FVector& From, const FVector& To)
	{
		return FVector::DistSquared2D(GloamKitLib::StopAtWall(Caster, From, To), To) < 1.0;
	}

	template <typename T>
	void DestroyAll(TArray<TWeakObjectPtr<T>>& Those)
	{
		for (const TWeakObjectPtr<T>& Each : Those)
		{
			if (T* Thing = Each.Get())
			{
				Thing->Destroy();
			}
		}
		Those.Reset();
	}

	template <typename T>
	void DestroyOne(TWeakObjectPtr<T>& That)
	{
		if (T* Thing = That.Get())
		{
			Thing->Destroy();
		}
		That.Reset();
	}
}

UClass* GloamWizardPaths::ClassFor(FName Id)
{
	if (Id == FName(TEXT("WaxSeals")))       { return UGloamWaxSeals::StaticClass(); }
	if (Id == FName(TEXT("MothKeeping")))    { return UGloamMothKeeping::StaticClass(); }
	if (Id == FName(TEXT("StandingWave")))   { return UGloamStandingWave::StaticClass(); }
	if (Id == FName(TEXT("Breaker")))        { return UGloamBreaker::StaticClass(); }
	if (Id == FName(TEXT("TiedLine")))       { return UGloamTiedLine::StaticClass(); }
	if (Id == FName(TEXT("Homeward")))       { return UGloamHomeward::StaticClass(); }
	if (Id == FName(TEXT("DeepWater")))      { return UGloamDeepWater::StaticClass(); }
	if (Id == FName(TEXT("Shallows")))       { return UGloamShallows::StaticClass(); }
	if (Id == FName(TEXT("StandingPane")))   { return UGloamStandingPane::StaticClass(); }
	if (Id == FName(TEXT("BrittleWard")))    { return UGloamBrittleWard::StaticClass(); }
	if (Id == FName(TEXT("HungStar")))       { return UGloamHungStarPath::StaticClass(); }
	if (Id == FName(TEXT("StarRain")))       { return UGloamStarRain::StaticClass(); }
	if (Id == FName(TEXT("BreathingOrbit"))) { return UGloamBreathingOrbit::StaticClass(); }
	if (Id == FName(TEXT("AppointedMoons"))) { return UGloamAppointedMoons::StaticClass(); }
	return nullptr;
}

// ---------------------------------------------------------------- What all of them share

TArray<TWeakObjectPtr<UGloamWizardPath>>& UGloamWizardPath::Everyone()
{
	static TArray<TWeakObjectPtr<UGloamWizardPath>> Those;
	return Those;
}

// A copy, because a blow can close a path in the middle of the round.
TArray<UGloamWizardPath*, TInlineAllocator<8>> UGloamWizardPath::OpenFor(const UGloamSpellCaster* Who)
{
	TArray<UGloamWizardPath*, TInlineAllocator<8>> Out;
	TArray<TWeakObjectPtr<UGloamWizardPath>>& All = Everyone();
	for (int32 Index = All.Num() - 1; Index >= 0; --Index)
	{
		UGloamWizardPath* Each = All[Index].Get();
		if (!Each)
		{
			All.RemoveAtSwap(Index);
		}
		else if (Each->Caster.Get() == Who)
		{
			Out.Add(Each);
		}
	}
	return Out;
}

void UGloamWizardPath::Step(float DeltaTime)
{
	Everyone().AddUnique(TWeakObjectPtr<UGloamWizardPath>(this));
	Go(DeltaTime);
}

void UGloamWizardPath::Clear()
{
	Everyone().Remove(TWeakObjectPtr<UGloamWizardPath>(this));
	Drop();
}

float UGloamWizardPath::DamageShare(const UGloamSpellCaster* Who, EGloamSpell Spell)
{
	float Out = 1.f;
	for (const UGloamWizardPath* Each : OpenFor(Who))
	{
		Out *= Each->OwnDamage(Spell);
	}
	return Out;
}

float UGloamWizardPath::StrikeShare(const UGloamSpellCaster* Who, const AGloamCreature& Victim, EGloamSpell Spell)
{
	float Out = 1.f;
	for (const UGloamWizardPath* Each : OpenFor(Who))
	{
		Out *= Each->OwnStrike(Victim, Spell);
	}
	return Out;
}

void UGloamWizardPath::Struck(UGloamSpellCaster* Who, AGloamCreature* Victim, EGloamSpell Spell)
{
	if (IsValid(Victim) && Spell != EGloamSpell::None)
	{
		for (UGloamWizardPath* Each : OpenFor(Who))
		{
			Each->OnStruck(Victim, Spell);
		}
	}
}

void UGloamWizardPath::SpellOff(UGloamSpellCaster* Who, EGloamSpell Spell)
{
	for (UGloamWizardPath* Each : OpenFor(Who))
	{
		Each->OnSpellOff(Spell);
	}
}

float UGloamWizardPath::WalkShare(const UGloamSpellCaster* Who)
{
	float Out = 1.f;
	for (const UGloamWizardPath* Each : OpenFor(Who))
	{
		Out *= Each->OwnWalk();
	}
	return FMath::Clamp(Out, 0.2f, 1.6f);
}

bool UGloamWizardPath::IsLooseShot(const AGloamFoeShot* Shot)
{
	return IsValid(Shot) && !Shot->bDone && Shot->ShotTeam == EGloamTeam::Foe;
}

FVector UGloamWizardPath::FlightOf(const AGloamFoeShot* Shot)
{
	return Shot->Flight;
}

float UGloamWizardPath::HarmOf(const AGloamFoeShot* Shot)
{
	return Shot->Plan.Hit.Amount;
}

void UGloamWizardPath::Soften(AGloamFoeShot* Shot, float Share)
{
	Shot->Plan.Hit.Amount *= Share;
}

void UGloamWizardPath::SendHome(AGloamFoeShot* Shot, AGloamCreature* Turner)
{
	Shot->SendBack(Turner);
}

FGloamWizardWay UGloamWizardPath::Way() const
{
	return GloamWizardWays::Of(Row.Id, RankNow());
}

const FGloamLensEffect& UGloamWizardPath::Lens() const
{
	return Caster->LensOn(Row.Spell);
}

float UGloamWizardPath::GatherPush() const
{
	return Lens().Gather / GloamWizardPathsLocal::Fade;
}

void UGloamWizardPath::LongJolt(AGloamCreature* Victim) const
{
	const TWeakObjectPtr<const UGloamWizardPath> Me(this);
	const TWeakObjectPtr<AGloamCreature> Weak(Victim);
	Caster->Later(2.95f, [Me, Weak]()
	{
		if (const UGloamWizardPath* Path = Me.Get())
		{
			Path->Jolt(Weak.Get());
		}
	});
}

const FGloamIntent& UGloamWizardPath::Stick() const
{
	static const FGloamIntent Nothing;
	const AGloamWizard* Who = Hero();
	return Who ? Who->Intent : Nothing;
}

FVector UGloamWizardPath::Cursor() const
{
	const AGloamWizard* Who = Hero();
	return Who ? Who->CursorPoint : FVector::ZeroVector;
}

bool UGloamWizardPath::IsDodging() const
{
	const AGloamWizard* Who = Hero();
	return Who && Who->bDodging;
}

void UGloamWizardPath::OldDart() const
{
	Caster->CastDart();
}

AGloamCreature* UGloamWizardPath::FirstTie(float Range) const
{
	return Caster->TetherTarget(Range);
}

void UGloamWizardPath::Crackle(const FVector& From, const FVector& To, float Width, EGloamElement Element) const
{
	Caster->Bolt(From, To, Width, Element);
}

void UGloamWizardPath::WardOn(float Amount, float Seconds, int32 AsRank) const
{
	if (AGloamWizard* Who = Hero())
	{
		Caster->WardRank = AsRank;
		Caster->WardLeft = Seconds;
		Who->Shield(Amount);
	}
}

bool UGloamWizardPath::HasWard() const
{
	return Caster->WardLeft > 0.f;
}

void UGloamWizardPath::WardOff() const
{
	Caster->EndWard(false);
}

// ================================================================ Lamp Dart: Wax Seals

void AGloamWaxMark::Stick(UGloamSpellCaster* InCaster, AGloamCreature* On, EGloamElement InLook)
{
	Caster = InCaster;
	Foe = On;
	Look = InLook;
}

void AGloamWaxMark::Show(int32 Count)
{
	const float Girth = Foe.IsValid() ? GloamKitLib::RadiusOf(Foe.Get()) : 30.f;
	while (Lumps.Num() < FMath::Min(Count, 8))
	{
		const int32 Index = Lumps.Num();
		USceneComponent* Joint = nullptr;
		AddBody(TEXT("SM_FxShell"), GloamElementColour(Look), 5.f, 0.11f, Joint);
		// Spread by the golden angle, at three heights, so that any number of them looks strewn.
		Joint->SetRelativeLocation(GloamWizardPathsLocal::Around(137.5f * Index) * (Girth * 0.9f) + FVector(0.0, 0.0, 18.0 * (Index % 3) - 8.0));
		Lumps.Add(Joint);
		if (Index == 0)
		{
			AddGlow(Joint, GloamElementColour(Look), 5.f, 260.f);
		}
	}
	for (int32 Index = 0; Index < Lumps.Num(); ++Index)
	{
		if (Lumps[Index])
		{
			Lumps[Index]->SetVisibility(Index < Count, true);
		}
	}
}

void AGloamWaxMark::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	const AGloamCreature* On = Foe.Get();
	if (!On || !On->IsUp() || !GetCaster())
	{
		Destroy();
		return;
	}
	Age += DeltaTime;
	SetActorLocationAndRotation(On->GetActorLocation(), FRotator(0.f, On->GetActorRotation().Yaw, 0.f));
	const float Breath = 0.11f * (1.f + 0.12f * FMath::Sin(Age * 7.f));
	for (USceneComponent* Lump : Lumps)
	{
		if (Lump)
		{
			Lump->SetRelativeScale3D(FVector(Breath));
		}
	}
}

bool UGloamWaxSeals::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	OldDart();                                                 // its numbers are already those of the path
	return true;
}

void UGloamWaxSeals::OnStruck(AGloamCreature* Victim, EGloamSpell Spell)
{
	if (bBreaking)
	{
		return;
	}
	const auto IsHis = [Victim](const FSealed& Each) { return Each.Foe.Get() == Victim; };
	if (Spell != Row.Spell)
	{
		if (Sealed.ContainsByPredicate(IsHis))
		{
			// Not inside the blow that did it. A second blow of the same moment finds nothing left.
			const TWeakObjectPtr<UGloamWaxSeals> Me(this);
			const TWeakObjectPtr<AGloamCreature> Weak(Victim);
			Caster->Later(0.04f, [Me, Weak]()
			{
				if (UGloamWaxSeals* Path = Me.Get())
				{
					Path->Break(Weak);
				}
			});
		}
		return;
	}
	if (!Victim->IsUp())
	{
		return;
	}
	FSealed* Found = Sealed.FindByPredicate(IsHis);
	if (!Found)
	{
		Found = &Sealed.AddDefaulted_GetRef();
		Found->Foe = Victim;
	}
	if (!Found->Mark.IsValid())
	{
		Found->Mark = GloamKitLib::Spawn<AGloamWaxMark>(Victim->GetWorld(), Victim->GetActorLocation());
		if (AGloamWaxMark* Mark = Found->Mark.Get())
		{
			Mark->Stick(Caster, Victim, Caster->ElementOf(Row.Spell));
			Caster->Remember(Mark);
		}
	}
	const FGloamWizardWay W = Way();
	++Hits;
	for (int32 Index = UGloamSecondHand::TakeFill(Caster, W.Most > 0 && Hits % W.Most == 0 ? 2 : 1); Index > 0; --Index)
	{
		if (Found->Left.Num() >= W.Count)
		{
			Found->Left.RemoveAt(0);                           // the oldest makes room
		}
		Found->Left.Add(W.Seconds);
	}
	if (AGloamWaxMark* Mark = Found->Mark.Get())
	{
		Mark->Show(Found->Left.Num());
	}
}

void UGloamWaxSeals::Break(const TWeakObjectPtr<AGloamCreature>& Foe)
{
	const int32 Index = Sealed.IndexOfByPredicate([&Foe](const FSealed& Each) { return Each.Foe == Foe; });
	if (Index == INDEX_NONE)
	{
		return;
	}
	const int32 Count = Sealed[Index].Left.Num();
	GloamWizardPathsLocal::DestroyOne(Sealed[Index].Mark);
	Sealed.RemoveAt(Index);
	AGloamCreature* Victim = Foe.Get();
	if (Count == 0 || !IsValid(Victim) || !Victim->IsUp())
	{
		return;
	}

	const FGloamWizardWay W = Way();
	const FGloamCredit Credit(Caster, Row.Spell);
	TGuardValue<bool> Breaking(bBreaking, true);               // or the burst would leave a seal of its own
	const float Wick = Caster->HasPower(EGloamPower::SplitWick) ? 0.5f + 0.05f * Caster->PowerShare(EGloamPower::SplitWick) : 1.f;      // twice as many darts, each half as strong
	FGloamHit Hit = Caster->HitOf(Row.Spell, W.Side / FMath::Max(Row.Numbers.Damage, 0.01f) * Count * Wick);
	const FVector At = Victim->GetActorLocation();
	Hit.Origin = At;
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(At, 70.f + 12.f * Count, Hit.Element, 0.6f + 0.12f * Count);
		Fx->Motes(UGloamSpellCaster::MoteOf(Hit.Element), At, FVector::UpVector, 6 + 5 * Count, 420.f, 1.f, 1.f, GloamElementColour(Hit.Element));
		Fx->Cue(EGloamCue::MarkBurst, At, 0.85f + 0.07f * Count);
	}
	Buzz(0.12f + 0.06f * Count, 0.08f);
	const float Area = Lens().AreaScale;
	Caster->Strike(Victim, Hit);
	if (Area > 1.01f)
	{
		Hit.Amount *= W.Third;
		Caster->StrikeCircle(At, W.Radius * Area, Hit, Victim);
	}
}

void UGloamWaxSeals::Go(float DeltaTime)
{
	for (int32 Index = Sealed.Num() - 1; Index >= 0; --Index)
	{
		FSealed& Each = Sealed[Index];
		const int32 Before = Each.Left.Num();
		for (float& Seconds : Each.Left)
		{
			Seconds -= DeltaTime;
		}
		Each.Left.RemoveAll([](float Seconds) { return Seconds <= 0.f; });
		if (Each.Left.Num() == 0 || !Each.Foe.IsValid() || !Each.Foe->IsUp())
		{
			GloamWizardPathsLocal::DestroyOne(Each.Mark);
			Sealed.RemoveAt(Index);
		}
		else if (Each.Left.Num() != Before && Each.Mark.IsValid())
		{
			Each.Mark->Show(Each.Left.Num());
		}
	}
}

void UGloamWaxSeals::Drop()
{
	for (FSealed& Each : Sealed)
	{
		GloamWizardPathsLocal::DestroyOne(Each.Mark);
	}
	Sealed.Reset();
}

// ================================================================ Lamp Dart: Moth Keeping

void AGloamKeptMoth::Hatch(UGloamSpellCaster* InCaster, EGloamElement InLook, float InPhase, float Size)
{
	Caster = InCaster;
	Look = InLook;
	Phase = InPhase;
	const FLinearColor Colour = GloamElementColour(Look);
	USceneComponent* Made = nullptr;
	AddBody(TEXT("SM_CritterMoth"), Colour, 6.f, 1.25f * Size, Made);
	Joint = Made;
	AddGlow(Joint, Colour, 4.f, 260.f);
	AddTrail(UGloamSpellCaster::MoteOf(Look), Joint, 14.f, 0.5f, Colour);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Glint, GetActorLocation(), FVector::UpVector, 5, 90.f, 1.f, 0.7f, Colour);
	}
}

void AGloamKeptMoth::LetGo(const FGloamMothPlan& InPlan, AGloamCreature* At, const FVector& InWay)
{
	Plan = InPlan;
	Prey = At;
	Heading = InWay.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	bFree = true;
	SetActorLocation(UGloamSpellCaster::Raised(GetActorLocation()));
}

void AGloamKeptMoth::Vanish()
{
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Motes(EGloamMote::Ash, GetActorLocation(), FVector::UpVector, 8, 120.f, 1.f, 0.8f);
	}
	Destroy();
}

AGloamCreature* AGloamKeptMoth::Seek() const
{
	const UGloamSpellCaster* Source = GetCaster();
	TArray<AGloamCreature*> Found;
	Source->Gather(GetActorLocation(), 700.f, Found);
	AGloamCreature* Best = nullptr;
	double Least = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		const double Gap = FVector::Dist2D(Each->GetActorLocation(), GetActorLocation());
		if (Gap < Least && !Bitten.Contains(TWeakObjectPtr<AGloamCreature>(Each)) && Source->CanSee(GetActorLocation(), Each))
		{
			Least = Gap;
			Best = Each;
		}
	}
	return Best;
}

void AGloamKeptMoth::Bite(AGloamCreature* Victim)
{
	UGloamSpellCaster* Source = GetCaster();
	Bitten.Add(Victim);
	FGloamHit Hit = Plan.Hit;
	Hit.Amount *= Harm;
	Hit.Origin = GetActorLocation() - Heading * 60.0;
	const FVector At = GetActorLocation();
	const float BurstRadius = Plan.BurstRadius;
	Plan.BurstRadius = 0.f;                                    // only at the first foe
	Source->Strike(Victim, Hit);
	Source->GainMana(Plan.ManaPerFoe);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Sparks(At, -Heading, 5, Hit.Element);
	}
	if (BurstRadius > 0.f && !IsActorBeingDestroyed())
	{
		FGloamHit Around = Plan.Hit;
		Around.Amount = Plan.BurstDamage;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Burst(At, BurstRadius, Hit.Element, 0.7f);
		}
		Source->StrikeCircle(At, BurstRadius, Around, IsValid(Victim) ? Victim : nullptr);
	}
	if (IsActorBeingDestroyed())
	{
		return;
	}
	Harm *= Plan.Second;
	AGloamCreature* Next = Bitten.Num() < 2 && Harm > 0.f ? Seek() : nullptr;
	if (!Next)
	{
		Destroy();
		return;
	}
	Prey = Next;
}

void AGloamKeptMoth::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	const AGloamWizard* Hero = Source ? Source->GetWizard() : nullptr;
	if (!Hero)
	{
		Destroy();
		return;
	}
	Age += DeltaTime;
	const float Wings = 42.f * FMath::Sin(Age * 34.f + Phase);
	if (!bFree)
	{
		const float Angle = Phase + Age * 130.f;
		const FVector At = GloamKitLib::FeetOf(Hero) + GloamWizardPathsLocal::Around(Angle) * (72.0 + 10.0 * FMath::Sin(Age * 3.f + Phase))
			+ FVector(0.0, 0.0, 100.0 + 16.0 * FMath::Sin(Age * 4.3f + Phase * 2.f));
		SetActorLocationAndRotation(FMath::VInterpTo(GetActorLocation(), At, DeltaTime, 12.f), FRotator(0.f, Angle + 90.f, Wings));
		return;
	}

	const FGloamCredit Credit(Source, this);
	const FVector Here = GetActorLocation();
	AGloamCreature* Goal = Prey.Get();
	if (!Goal || !Goal->IsUp())
	{
		Goal = Seek();
		Prey = Goal;
	}
	FVector Wanted = Heading;
	float Rate = Plan.Turn;
	if (Goal)
	{
		const FVector Gap = Goal->GetActorLocation() - Here;
		Wanted = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, Heading);
		Rate *= Gap.Size2D() < 260.0 ? 3.f : 1.f;              // or it would circle a foe that it cannot turn in to
		if (!Source->CanSee(Here, Goal))
		{
			Wanted = GloamKitLib::Steer(this, Here, Wanted, 120.f);
		}
	}
	const float Off = FMath::FindDeltaAngleDegrees(static_cast<float>(Heading.Rotation().Yaw), static_cast<float>(Wanted.Rotation().Yaw));
	Heading = GloamWizardPathsLocal::Around(static_cast<float>(Heading.Rotation().Yaw) + FMath::Clamp(Off, -Rate * DeltaTime, Rate * DeltaTime));

	const float Stride = Plan.Speed * FMath::Min(DeltaTime, 0.05f);
	Flown += Stride;
	FVector There = Here + Heading * Stride;
	if (!GloamWizardPathsLocal::WayIsOpen(Source, Here, There + Heading * 18.0))
	{
		Heading = GloamKitLib::Steer(this, Here, Heading, 60.f);      // along the wall
		There = Here;
	}
	SetActorLocationAndRotation(There, FRotator(0.f, static_cast<float>(Heading.Rotation().Yaw), Wings));
	for (AGloamCreature* Each : GloamKitLib::FoesOnLine(Source, Here, There, 24.f))
	{
		if (IsValid(Each) && !Bitten.Contains(TWeakObjectPtr<AGloamCreature>(Each)))
		{
			Bite(Each);
			return;
		}
	}
	if (Flown >= Plan.Range)
	{
		Vanish();
	}
}

int32 UGloamMothKeeping::Room() const
{
	return FMath::Clamp(Way().Count + Lens().Extra, 1, 8) * (Caster->HasPower(EGloamPower::SplitWick) ? 2 : 1);
}

bool UGloamMothKeeping::IsBusy() const
{
	int32 Alive = 0;
	for (const TWeakObjectPtr<AGloamKeptMoth>& Each : Kept)
	{
		Alive += Each.IsValid() ? 1 : 0;
	}
	return Alive >= Room();
}

void UGloamMothKeeping::Hatch()
{
	const bool bWick = Caster->HasPower(EGloamPower::SplitWick);
	const AGloamWizard* Who = Hero();
	AGloamKeptMoth* Moth = GloamKitLib::Spawn<AGloamKeptMoth>(Who->GetWorld(), Who->HandAt());
	if (Moth)
	{
		Moth->Hatch(Caster, Caster->ElementOf(Row.Spell), Kept.Num() * (bWick ? 36.f : 72.f), bWick ? 0.7f : 1.f);
		Caster->Remember(Moth);
		Kept.Add(Moth);
	}
}

// One beat of the held button. The caster repeats it as it repeats the old dart.
bool UGloamMothKeeping::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who || (IsBusy() && !Caster->IsEcho()) || Kept.Num() >= 20)
	{
		return false;
	}
	for (int32 Index = UGloamSecondHand::TakeFill(Caster, Caster->HasPower(EGloamPower::SplitWick) ? 2 : 1); Index > 0; --Index)
	{
		Hatch();
	}
	Who->GlowHand(Caster->ElementOf(Row.Spell), 0.35f);
	GloamKitLib::Say(Caster, EGloamCue::DartCast, Feet(), 1.35f + 0.06f * Kept.Num());
	Buzz(0.05f, 0.04f);
	return true;
}

void UGloamMothKeeping::LetGo()
{
	AGloamWizard* Who = Hero();
	const FGloamWizardWay W = Way();
	const FGloamSpellNumbers Info = NumbersNow();
	const bool bWick = Caster->HasPower(EGloamPower::SplitWick);
	const FVector From = Feet();
	FGloamMothPlan Plan;
	Plan.Hit = Caster->HitOf(Row.Spell, W.Main * (bWick ? GloamWizardPathsLocal::Split * Caster->PowerSkill(EGloamPower::SplitWick) : 1.f));
	Plan.Second = W.Side;
	Plan.BurstRadius = W.Third > 0.f && Kept.Num() >= Room() ? W.Radius * Lens().AreaScale : 0.f;
	Plan.BurstDamage = Caster->HitOf(Row.Spell, W.Third * (bWick ? GloamWizardPathsLocal::Split * Caster->PowerSkill(EGloamPower::SplitWick) : 1.f)).Amount;
	Plan.ManaPerFoe = bWick ? 2.f * Caster->PowerShare(EGloamPower::SplitWick) : FMath::Max(-Info.Mana, 0.f);
	Plan.Speed = W.Speed;
	Plan.Turn = W.Turn;
	Plan.Range = Info.Range;

	// First whom the hero means, then those he sees, then those round a corner close by. Everyone gets one before anybody gets two.
	struct FChoice { AGloamCreature* Foe; double Score; };
	TArray<AGloamCreature*> Found;
	Caster->Gather(From, Info.Range * 0.9f, Found);
	TArray<FChoice> Choices;
	for (AGloamCreature* Each : Found)
	{
		const FVector Gap = Each->GetActorLocation() - From;
		const bool bSeen = Caster->CanSee(From, Each);
		if (bSeen || Gap.Size2D() < 650.0)
		{
			const double Facing = Gap.GetSafeNormal2D() | Who->GetAim();
			Choices.Add({ Each, Gap.Size2D() + (1.0 - Facing) * 350.0 + (bSeen ? 0.0 : 5000.0) - (Each == Who->GetAimTarget() ? 20000.0 : 0.0) });
		}
	}
	Choices.Sort([](const FChoice& A, const FChoice& B) { return A.Score < B.Score; });

	const int32 Count = Kept.Num();
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (AGloamKeptMoth* Moth = Kept[Index].Get())
		{
			const float Fan = (Index - (Count - 1) * 0.5f) * 16.f;
			Moth->LetGo(Plan, Choices.Num() > 0 ? Choices[Index % Choices.Num()].Foe : nullptr,
				FRotator(0.f, Fan, 0.f).RotateVector(Who->GetAim()));
		}
	}
	Kept.Reset();
	FullFor = 0.f;
	Who->GlowHand(Plan.Hit.Element, 0.8f);
	GloamKitLib::Say(Caster, EGloamCue::DartCast, From, 0.8f);
	Buzz(0.1f + 0.03f * Count, 0.09f);
}

void UGloamMothKeeping::Go(float DeltaTime)
{
	Kept.RemoveAll([](const TWeakObjectPtr<AGloamKeptMoth>& Each) { return !Each.IsValid(); });
	if (Kept.Num() == 0)
	{
		FullFor = 0.f;
		return;
	}
	if (IsDodging())
	{
		for (const TWeakObjectPtr<AGloamKeptMoth>& Each : Kept)
		{
			Each->Vanish();                                    // they cost nothing
		}
		Kept.Reset();
		return;
	}
	FullFor = Kept.Num() >= Room() ? FullFor + DeltaTime : 0.f;
	if (!Caster->IsHeldDown(Row.Spell) || FullFor > Way().Rest)
	{
		LetGo();
	}
}

void UGloamMothKeeping::Drop()
{
	GloamWizardPathsLocal::DestroyAll(Kept);
	FullFor = 0.f;
}

// He gathers at full speed. The caster has already taken its share for the wind-up off.
float UGloamMothKeeping::OwnWalk() const
{
	return Caster->IsWindingUp() && Caster->CastingNow() == Row.Spell ? 1.f / GloamFeel::ShotWalk : 1.f;
}

// ================================================================ Tidal Ring: Standing Wave

void AGloamTideWall::Rise(UGloamSpellCaster* InCaster, const FGloamTideWallPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	const FLinearColor Colour = GloamElementColour(Plan.Hit.Element);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		USceneComponent* Joint = nullptr;
		AddBody(TEXT("SM_FxRing"), Colour, 2.4f - 0.6f * Index, 1.f, Joint);
		Rings.Add(Joint);
	}
	AddGlow(nullptr, Colour, 12.f, Plan.Radius * 1.8f);
	Shape(40.f, 0.2f);
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GetActorLocation(), Plan.Radius, 0.3f, Plan.Hit.Element);
	}
}

void AGloamTideWall::Shape(float Reach, float Height)
{
	for (int32 Index = 0; Index < Rings.Num(); ++Index)
	{
		if (USceneComponent* Ring = Rings[Index])
		{
			const float Lean = Reach + 10.f * Index + 6.f * FMath::Sin(Age * 5.f + Index * 2.f);
			Ring->SetRelativeScale3D(FVector(Lean / 50.f, Lean / 50.f, 3.5f * Height + 0.2f));      // the mesh is 100 wide
			Ring->SetRelativeLocation(FVector(0.0, 0.0, (16.0 + 42.0 * Index) * Height));
			Ring->SetRelativeRotation(FRotator(0.f, Age * (40.f - 25.f * Index), 0.f));
		}
	}
}

void AGloamTideWall::HoldFoes(float DeltaTime, float Reach)
{
	UGloamSpellCaster* Source = GetCaster();
	const FVector Middle = GloamKitLib::Flat(GetActorLocation());
	const bool bRising = Age < 0.3f;
	TArray<AGloamCreature*> Found;
	Source->Gather(Middle, Reach + (Plan.Gather > 0.f ? 420.f : 60.f), Found);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		const FVector Gap = GloamKitLib::Flat(Each->GetActorLocation()) - Middle;
		const float Far = static_cast<float>(Gap.Size());
		const float Girth = GloamKitLib::RadiusOf(Each);
		const FVector Out = Gap.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		const bool bMoves = GloamKitLib::CanBeMoved(Each);
		if (Far > Reach + Girth + 30.f)
		{
			if (Plan.Gather > 0.f && bMoves && Far > Reach + Girth + 55.f && Source->CanSee(Middle, Each))
			{
				GloamKitLib::Carry(Each, -Out * (Plan.Gather * DeltaTime));
			}
			continue;
		}
		if (!Source->CanSee(Middle, Each) || (!bRising && Far < Reach - Girth - 30.f))
		{
			continue;                                          // somebody who came in with the hero stays in
		}

		int32 Index = Touched.IndexOfByPredicate([Each](const FTouched& One) { return One.Foe.Get() == Each; });
		if (Index == INDEX_NONE)
		{
			Index = Touched.AddDefaulted();
			Touched[Index].Foe = Each;
		}
		if (Touched[Index].Times < Plan.Touches && Age - Touched[Index].Last >= Plan.Every)
		{
			Touched[Index].Last = Age;
			Touched[Index].Times++;
			FGloamHit Hit = Plan.Hit;
			Hit.Origin = Middle;
			// Far enough to stand outside, and never less than the plain push.
			Hit.PushSpeed += FMath::Clamp((Plan.Radius + Girth + 60.f - Far) / GloamWizardPathsLocal::Fade, Plan.Push, 2600.f);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Splash, Each->GetActorLocation(), Out + FVector(0.0, 0.0, 0.7), 9, 380.f, 0.5f, 1.f, GloamElementColour(Hit.Element));
			}
			Source->Strike(Each, Hit);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
		else if (bMoves)
		{
			GloamKitLib::Carry(Each, Out * FMath::Min(Plan.Push * DeltaTime, Reach + Girth + 32.f - Far));
		}
	}
}

void AGloamTideWall::HoldShots(float Reach)
{
	Seen.RemoveAll([](const TWeakObjectPtr<AGloamFoeShot>& Each) { return !Each.IsValid(); });
	for (TActorIterator<AGloamFoeShot> It(GetWorld()); It; ++It)
	{
		AGloamFoeShot* Shot = *It;
		if (!UGloamWizardPath::IsLooseShot(Shot) || FVector::Dist2D(Shot->GetActorLocation(), GetActorLocation()) > Reach
			|| Seen.Contains(TWeakObjectPtr<AGloamFoeShot>(Shot)))
		{
			continue;
		}
		Seen.Add(Shot);
		// One that was thrown inside has crossed nothing.
		const FVector Before = Shot->GetActorLocation() - UGloamWizardPath::FlightOf(Shot) * 0.06;
		if (FVector::Dist2D(Before, GetActorLocation()) > Reach)
		{
			UGloamWizardPath::Soften(Shot, 0.5f);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Motes(EGloamMote::Splash, Shot->GetActorLocation(), FVector::UpVector, 8, 260.f, 0.7f, 0.9f, GloamElementColour(Plan.Hit.Element));
				Fx->Cue(EGloamCue::PoolCast, Shot->GetActorLocation(), 1.7f);
			}
		}
	}
}

void AGloamTideWall::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);
	Age += DeltaTime;
	const float Up = FMath::Clamp(Age / 0.25f, 0.f, 1.f);
	const float Down = FMath::Clamp((Plan.Seconds - Age) / 0.3f, 0.f, 1.f);
	const float Reach = Plan.Radius * FMath::Sqrt(Up);
	Shape(Reach, FMath::Min(Up, Down));

	SprayLeft -= DeltaTime;
	if (SprayLeft <= 0.f)
	{
		SprayLeft = 0.06f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FVector Way = GloamWizardPathsLocal::Around(FMath::FRandRange(0.f, 360.f));
				Fx->Motes(FMath::RandBool() ? EGloamMote::Splash : EGloamMote::Bubble, GetActorLocation() + Way * Reach, FVector::UpVector + Way * 0.2, 3,
					300.f * Down, 0.25f, 1.1f, GloamElementColour(Plan.Hit.Element));
			}
		}
	}
	HoldShots(Reach);
	HoldFoes(DeltaTime, Reach);
	if (IsActorBeingDestroyed() || Age < Plan.Seconds)
	{
		return;
	}
	if (Plan.bRunsOut)
	{
		Source->Blast(GetActorLocation(), Plan.Radius + Plan.EndReach, 0.25f, Plan.EndHit);
		GloamKitLib::Say(this, EGloamCue::RingCast, GetActorLocation(), 0.9f);
	}
	if (bAgain)
	{
		bAgain = false;
		Age = 0.f;
		Touched.Reset();
		GloamKitLib::Say(this, EGloamCue::RingCast, GetActorLocation(), 1.15f);
		return;
	}
	Destroy();
}

bool UGloamStandingWave::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return false;
	}
	if (Caster->IsEcho() && Wall.IsValid())
	{
		Wall->Again();
		return true;
	}
	GloamWizardPathsLocal::DestroyOne(Wall);
	const FGloamWizardWay W = Way();
	const FGloamLensEffect& Effect = Lens();
	const bool bKnot = Caster->HasPower(EGloamPower::UndertowKnot);
	FGloamTideWallPlan Plan;
	Plan.Radius = W.Radius * Effect.AreaScale * SurgeNow();
	Plan.Seconds = W.Seconds * Effect.LengthScale;
	Plan.Every = W.Every;
	Plan.Push = W.Push;
	Plan.Touches = W.Most;
	Plan.Gather = Effect.Gather * 1.2f + (bKnot ? 220.f * Caster->PowerShare(EGloamPower::UndertowKnot) : 0.f);
	Plan.bRunsOut = W.Third > 0.f;
	Plan.EndReach = W.Reach;
	Plan.Hit = Caster->HitOf(Row.Spell, W.Main * (bKnot ? 1.f + 0.2f * Caster->PowerShare(EGloamPower::UndertowKnot) : 1.f));
	Plan.Hit.PushSpeed = GatherPush();                         // a Gather lens draws foes to the wall, not to its middle
	Plan.Hit.bStagger = true;
	Plan.EndHit = Caster->HitOf(Row.Spell, W.Third);
	Plan.EndHit.PushSpeed = 700.f + GatherPush();
	Plan.EndHit.bStagger = true;
	if (AGloamTideWall* Made = GloamKitLib::Spawn<AGloamTideWall>(Who->GetWorld(), Feet()))
	{
		Caster->Remember(Made);
		Made->Rise(Caster, Plan);
		Wall = Made;
	}
	Who->GlowHand(Plan.Hit.Element, 1.f);
	Who->Shake(0.16f);
	Buzz(0.35f, 0.14f);
	GloamKitLib::Say(Caster, EGloamCue::RingCast, Feet(), 0.85f);
	return true;
}

void UGloamStandingWave::Drop()
{
	GloamWizardPathsLocal::DestroyOne(Wall);
}

// ================================================================ Tidal Ring: Breaker

void AGloamTideFront::Run(UGloamSpellCaster* InCaster, const FGloamTideFrontPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	Start = GloamKitLib::Flat(GetActorLocation());
	SetActorRotation(Plan.Direction.Rotation());
	const FLinearColor Colour = GloamElementColour(Plan.Hit.Element);
	constexpr int32 Parts = 7;
	for (int32 Index = 0; Index < Parts; ++Index)
	{
		const float Side = (Index - (Parts - 1) * 0.5f) / (Parts - 1);          // from -0.5 to 0.5
		USceneComponent* Joint = nullptr;
		AddBody(TEXT("SM_FxShell"), Colour, 2.2f, 1.f, Joint);
		Joint->SetRelativeScale3D(FVector(0.32, Plan.Width / Parts / 78.f, (1.25f - 1.1f * FMath::Abs(Side)) * Plan.Height));
		Joint->SetRelativeLocation(FVector(-90.0 * Side * Side * 4.0, Side * Plan.Width, 30.0));
		Crest.Add(Joint);
	}
	AddGlow(nullptr, Colour, 12.f, Plan.Width);
}

void AGloamTideFront::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);
	const float Stride = FMath::Min(Plan.Speed * FMath::Min(DeltaTime, 0.05f), Plan.Length - Gone);
	const FVector Old = Start + Plan.Direction * Gone;
	Gone += Stride;
	const FVector Head = Start + Plan.Direction * Gone;
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Plan.Direction);
	const float Share = Gone / FMath::Max(Plan.Length, 1.f);
	SetActorLocation(Head);
	for (int32 Index = 0; Index < Crest.Num(); ++Index)
	{
		if (Crest[Index])
		{
			Crest[Index]->SetRelativeRotation(FRotator(12.f * FMath::Sin(Gone * 0.02f + Index), 0.f, 0.f));
		}
	}
	SprayLeft -= DeltaTime;
	if (SprayLeft <= 0.f)
	{
		SprayLeft = 0.04f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			for (int32 Index = 0; Index < 4; ++Index)
			{
				const FVector At = Head + Side * (Plan.Width * FMath::FRandRange(-0.5f, 0.5f));
				Fx->Motes(EGloamMote::Splash, At, Plan.Direction + FVector(0.0, 0.0, 0.8), 4, 420.f * Plan.Height, 0.3f, 1.2f, GloamElementColour(Plan.Hit.Element));
			}
		}
	}
	GloamKitLib::SmashAlong(Source, Old, Head, Plan.Width * 0.45f);

	// Those it holds already go along. Carry stops at a wall, and that is the blow the wave is for.
	TArray<TWeakObjectPtr<AGloamCreature>> Walled;
	for (int32 Index = Carried.Num() - 1; Index >= 0; --Index)
	{
		AGloamCreature* Each = Carried[Index].Get();
		if (!Each || !Each->IsUp())
		{
			Carried.RemoveAtSwap(Index);
			continue;
		}
		if (Stride < 0.1f)
		{
			continue;
		}
		const float Off = static_cast<float>((GloamKitLib::Flat(Each->GetActorLocation()) - Start) | Side);
		const float Inward = Plan.Gather > 0.f ? FMath::Clamp(-Off, -Plan.Gather * Stride / Plan.Length, Plan.Gather * Stride / Plan.Length) : 0.f;
		if (!GloamKitLib::Carry(Each, Plan.Direction * Stride + Side * Inward))
		{
			Walled.Add(Each);
			Carried.RemoveAtSwap(Index);
		}
	}
	for (const TWeakObjectPtr<AGloamCreature>& Weak : Walled)
	{
		AGloamCreature* Each = Weak.Get();
		if (Each && Each->IsUp())
		{
			FGloamHit Hit = Plan.WallHit;
			Hit.Origin = Each->GetActorLocation() - Plan.Direction * 80.0;
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Burst(Each->GetActorLocation(), 90.f, Hit.Element, 0.9f);
				Fx->Cue(EGloamCue::CombatHeavy, Each->GetActorLocation());
			}
			GloamKitLib::Buzz(this, 0.45f, 0.1f);
			Source->Strike(Each, Hit);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}

	TArray<AGloamCreature*> Found;
	Source->Gather(Head, Plan.Width * 0.5f + 60.f, Found);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp() || Met.Contains(TWeakObjectPtr<AGloamCreature>(Each)))
		{
			continue;
		}
		const FVector Gap = GloamKitLib::Flat(Each->GetActorLocation()) - Start;
		const float Girth = GloamKitLib::RadiusOf(Each);
		const float Along = static_cast<float>(Gap | Plan.Direction);
		if (Along < Gone - Stride - 55.f - Girth || Along > Gone + 25.f + Girth
			|| FMath::Abs(static_cast<float>(Gap | Side)) > Plan.Width * 0.5f + Girth
			|| !Source->CanSee(Head, Each))
		{
			continue;
		}
		Met.Add(Each);
		if (GloamKitLib::CanBeMoved(Each))
		{
			Carried.Add(Each);
		}
		FGloamHit Hit = Plan.Hit;
		Hit.Origin = Each->GetActorLocation() - Plan.Direction * 80.0;
		Source->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}

	if (Share < 1.f)
	{
		return;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Scar(Head, Plan.Width * 0.4f, Plan.Hit.Element);
		Fx->Motes(EGloamMote::Splash, Head, FVector::UpVector + Plan.Direction * 0.5, 26, 520.f, 0.7f, 1.3f, GloamElementColour(Plan.Hit.Element));
	}
	if (Plan.bEndsAtHero)
	{
		for (const TWeakObjectPtr<AGloamCreature>& Weak : TArray<TWeakObjectPtr<AGloamCreature>>(Carried))
		{
			if (AGloamCreature* Each = Weak.Get())
			{
				FGloamHit Hit = Plan.WallHit;
				Hit.Origin = Each->GetActorLocation() - Plan.Direction * 80.0;
				Source->Strike(Each, Hit);
			}
		}
	}
	Destroy();
}

void UGloamBreaker::Send(const FVector& Direction, float Share, float Scale)
{
	const AGloamWizard* Who = Hero();
	if (!Who)
	{
		return;
	}
	const FGloamWizardWay W = Way();
	const FGloamLensEffect& Effect = Lens();
	FGloamTideFrontPlan Plan;
	Plan.Direction = Direction;
	Plan.Width = W.Wide * Effect.AreaScale * Surge * Scale;
	Plan.Speed = W.Speed;
	Plan.Height = Scale;
	Plan.Gather = Effect.Gather * 1.5f;
	const FVector From = Feet();
	const FVector End = GloamKitLib::StopAtWall(Caster, From, From + Direction * (W.Reach * Effect.LengthScale));
	Plan.Length = FMath::Max(static_cast<float>(FVector::Dist2D(From, End)), 60.f);
	Plan.Hit = Caster->HitOf(Row.Spell, W.Main * Share);
	Plan.Hit.PushSpeed = GatherPush();                         // the wave itself draws them to its middle
	Plan.Hit.bStagger = true;
	Plan.WallHit = Caster->HitOf(Row.Spell, W.Side * Share);
	Plan.WallHit.PushSpeed = GatherPush();
	Plan.WallHit.bStagger = true;
	FVector Start = From;
	if (Caster->HasPower(EGloamPower::UndertowKnot))
	{
		Start = End;
		Plan.Direction = -Direction;
		Plan.bEndsAtHero = true;
		Plan.WallHit.Amount *= Caster->PowerShare(EGloamPower::UndertowKnot);
	}
	if (AGloamTideFront* Front = GloamKitLib::Spawn<AGloamTideFront>(Who->GetWorld(), Start))
	{
		Caster->Remember(Front);
		Front->Run(Caster, Plan);
		Fronts.RemoveAll([](const TWeakObjectPtr<AGloamTideFront>& Each) { return !Each.IsValid(); });
		Fronts.Add(Front);
	}
	GloamKitLib::Say(Caster, EGloamCue::RingCast, From, Scale < 1.f ? 1.2f : 0.8f);
	Buzz(0.35f * Scale, 0.16f);
}

bool UGloamBreaker::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return false;
	}
	const FGloamWizardWay W = Way();
	const FVector Direction = Who->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const bool bEcho = Caster->IsEcho();
	Surge = bEcho ? 1.f : SurgeNow();
	Send(Direction, 1.f, 1.f);
	Who->GlowHand(Caster->ElementOf(Row.Spell), 1.f);
	Who->Shake(0.2f);
	if (W.Third > 0.f && !bEcho)
	{
		const TWeakObjectPtr<UGloamBreaker> Me(this);
		const float Share = W.Third;
		Caster->Later(W.Rest, [Me, Direction, Share]()
		{
			if (UGloamBreaker* Path = Me.Get())
			{
				Path->Send(Direction, Share, 0.8f);
			}
		});
	}
	return true;
}

void UGloamBreaker::Drop()
{
	GloamWizardPathsLocal::DestroyAll(Fronts);
}

// ================================================================ Volt Tether: Tied Line

void UGloamTiedLine::Untie(FTie& Tie) const
{
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		for (const int32 Link : Tie.Links)
		{
			Fx->EndPool(Link);
		}
	}
	Tie.Links.Reset();
}

void UGloamTiedLine::Draw(FTie& Tie) const
{
	Untie(Tie);
	UGloamFx* Fx = UGloamFx::Get(Caster);
	const AGloamWizard* Who = Hero();
	if (!Fx || !Who)
	{
		return;
	}
	USceneComponent* From = Who->GetRootComponent();
	for (const TWeakObjectPtr<AGloamCreature>& Each : Tie.Foes)
	{
		if (Each.IsValid())
		{
			Tie.Links.Add(Fx->Chain(From, Each->GetRootComponent(), Caster->ElementOf(Row.Spell)));
			From = Each->GetRootComponent();
		}
	}
}

bool UGloamTiedLine::Holds(FTie& Tie) const
{
	const int32 Before = Tie.Foes.Num();
	Tie.Foes.RemoveAll([](const TWeakObjectPtr<AGloamCreature>& Each) { return !Each.IsValid() || !Each->IsUp(); });
	const float Most = Way().Reach * Lens().LengthScale;
	FVector From = Feet();
	for (int32 Index = 0; Index < Tie.Foes.Num(); ++Index)
	{
		const AGloamCreature* Each = Tie.Foes[Index].Get();
		if (FVector::Dist2D(From, Each->GetActorLocation()) > Most || !Caster->CanSee(From, Each))
		{
			Tie.Foes.SetNum(Index);                            // it breaks here, and what hung on it falls
			break;
		}
		From = GloamKitLib::FeetOf(Each);
	}
	if (Tie.Foes.Num() != Before && Tie.Foes.Num() > 0)
	{
		Draw(Tie);
	}
	return Tie.Foes.Num() > 0;
}

bool UGloamTiedLine::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return false;
	}
	const FVector From = Feet();
	const bool bSecond = Caster->IsEcho() && Ties.Num() > 0;
	const auto IsTied = [this](const AGloamCreature* Foe)
	{
		return Ties.ContainsByPredicate([Foe](const FTie& Tie) { return Tie.Foes.ContainsByPredicate([Foe](const TWeakObjectPtr<AGloamCreature>& Each) { return Each.Get() == Foe; }); });
	};
	AGloamCreature* First = nullptr;
	if (bSecond)
	{
		TArray<AGloamCreature*> Found;
		Caster->Gather(From, Numbers.Range, Found);
		double Least = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Found)
		{
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), From);
			if (Gap < Least && !IsTied(Each) && Caster->CanSee(From, Each))
			{
				Least = Gap;
				First = Each;
			}
		}
	}
	else
	{
		First = FirstTie(Numbers.Range);
	}
	if (!First)
	{
		return false;
	}
	if (!bSecond)
	{
		Drop();                                                // a new line takes the place of the old one
	}

	const FGloamWizardWay W = Way();
	const FGloamLensEffect& Effect = Lens();
	const bool bCircuit = Caster->HasPower(EGloamPower::LongCircuit);
	FTie Tie;
	Tie.Foes.Add(First);
	const int32 Count = W.Count + Effect.Extra + (bCircuit ? 2 : 0);
	while (Tie.Foes.Num() < Count)
	{
		const FVector At = GloamKitLib::FeetOf(Tie.Foes.Last().Get());
		TArray<AGloamCreature*> Found;
		Caster->Gather(At, 500.f * Effect.LengthScale, Found);
		AGloamCreature* Next = nullptr;
		double Least = TNumericLimits<double>::Max();
		for (AGloamCreature* Each : Found)
		{
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), At);
			if (Gap < Least && !IsTied(Each) && !Tie.Foes.Contains(TWeakObjectPtr<AGloamCreature>(Each)) && Caster->CanSee(At, Each))
			{
				Least = Gap;
				Next = Each;
			}
		}
		if (!Next)
		{
			break;
		}
		Tie.Foes.Add(Next);
	}
	if (bCircuit)
	{
		Caster->GainMana(3.f * Caster->GiftScale(Row.Spell) * Caster->PowerShare(EGloamPower::LongCircuit) * (Tie.Foes.Num() - 1));
	}
	Tie.Left = W.Seconds * Effect.LengthScale;
	Draw(Tie);
	Ties.Add(MoveTemp(Tie));

	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	Crackle(Who->HandAt(), UGloamSpellCaster::Raised(First->GetActorLocation()), 13.f, Element);
	Who->GlowHand(Element, 1.f);
	Who->Shake(0.1f);
	GloamKitLib::Say(Caster, EGloamCue::TetherCast, From, 0.9f);
	Buzz(0.25f, 0.1f);
	return true;
}

void UGloamTiedLine::Go(float DeltaTime)
{
	if (Ties.Num() == 0)
	{
		return;
	}
	const FGloamCredit Credit(Caster, Row.Spell);
	const FGloamWizardWay W = Way();
	for (int32 Index = Ties.Num() - 1; Index >= 0; --Index)
	{
		if (!Ties.IsValidIndex(Index))
		{
			return;                                            // everything was cleared inside a blow
		}
		FTie& Tie = Ties[Index];
		Tie.Left -= DeltaTime;
		Tie.Beat -= DeltaTime;
		const bool bHolds = Holds(Tie);
		if (!bHolds || Tie.Left <= 0.f)
		{
			if (bHolds && IsTen())
			{
				for (const TWeakObjectPtr<AGloamCreature>& Each : Tie.Foes)
				{
					LongJolt(Each.Get());
				}
			}
			Untie(Tie);
			Ties.RemoveAt(Index);
			GloamKitLib::Say(Caster, EGloamCue::CoilHum, Feet(), 1.5f);
			continue;
		}
		if (Tie.Beat > 0.f)
		{
			continue;
		}
		Tie.Beat += W.Every;
		const bool bJolts = Tie.Beats % 8 == 0;                // a jolt lasts longer than eight beats
		Tie.Beats++;

		TArray<FVector> Line;
		Line.Add(Feet());
		for (const TWeakObjectPtr<AGloamCreature>& Each : Tie.Foes)
		{
			Line.Add(GloamKitLib::FeetOf(Each.Get()));
		}
		// It runs for a set time, so a shorter cooldown would give it nothing. It burns hotter instead.
		const float Haste = FMath::Clamp(GloamRules::SpellNumbers(Row.Spell, RankNow()).Cooldown / FMath::Max(OldCooldown(), 0.1f), 1.f, 2.f);
		FGloamHit Hit = Caster->HitOf(Row.Spell, W.Main * Haste);
		Hit.bStatus = bJolts;
		for (int32 Knot = 1; Knot < Line.Num(); ++Knot)
		{
			Crackle(UGloamSpellCaster::Raised(Line[Knot - 1]), UGloamSpellCaster::Raised(Line[Knot]), 6.f, Hit.Element);
		}
		Buzz(0.06f, 0.05f);
		Smash(Line[0], Line[1], W.Wide);
		StrikeAlong(Line, W.Wide * Lens().AreaScale, Hit, false);
	}
}

void UGloamTiedLine::Drop()
{
	for (FTie& Tie : Ties)
	{
		Untie(Tie);
	}
	Ties.Reset();
}

// ================================================================ Volt Tether: Homeward

void UGloamHomeward::Zap(AGloamCreature* Victim, const FGloamHit& Hit, bool bLongJolt)
{
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Sparks(UGloamSpellCaster::Raised(Victim->GetActorLocation()), FVector::UpVector, 5, Hit.Element);
		Fx->Scar(Victim->GetActorLocation(), 45.f, Hit.Element);
	}
	if (bLongJolt)
	{
		LongJolt(Victim);
	}
	Caster->Strike(Victim, Hit);
}

bool UGloamHomeward::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	AGloamCreature* First = Who ? FirstTie(Numbers.Range) : nullptr;
	if (!First)
	{
		return false;
	}
	const FGloamWizardWay W = Way();
	FHop Hop;
	Hop.At = First->GetActorLocation();
	Hop.Trail.Add(First);
	Hop.JumpsLeft = W.Count + Lens().Extra;
	Hop.Reach = 500.f * Lens().LengthScale;
	Hop.Wait = 0.07f;
	Hop.Hit = Caster->HitOf(Row.Spell, W.Main);
	Hop.bMayReturn = Caster->HasPower(EGloamPower::LongCircuit);
	Hop.bLongJolt = IsTen();
	Hop.bCharges = !Caster->IsEcho();
	const FGloamHit Hit = Hop.Hit;
	const bool bLongJolt = Hop.bLongJolt;
	Hops.Add(MoveTemp(Hop));
	Crackle(Who->HandAt(), UGloamSpellCaster::Raised(First->GetActorLocation()), 13.f, Hit.Element);
	Who->GlowHand(Hit.Element, 1.f);
	Who->Shake(0.1f);
	GloamKitLib::Say(Caster, EGloamCue::TetherCast, Feet());
	Buzz(0.25f, 0.1f);
	Zap(First, Hit, bLongJolt);
	return true;
}

void UGloamHomeward::ComeHome(const FVector& From, int32 Foes, bool bCharges, EGloamElement Element)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return;
	}
	Crackle(UGloamSpellCaster::Raised(From), Who->HandAt(), 11.f, Element);
	Who->GlowHand(Element, 1.f);
	if (!bCharges)
	{
		return;
	}
	const FGloamWizardWay W = Way();
	Charge = W.Bonus * FMath::Min(Foes, W.Most);
	ChargeLeft = W.Seconds;
	Buzz(0.1f + 0.04f * Foes, 0.12f);
	GloamKitLib::Say(Caster, EGloamCue::CoilHum, Feet(), 0.9f + 0.05f * Foes);
}

void UGloamHomeward::Go(float DeltaTime)
{
	ChargeLeft -= DeltaTime;
	if (ChargeLeft <= 0.f)
	{
		Charge = 0.f;
	}
	Glimmer -= DeltaTime;
	if (Charge > 0.f && Glimmer <= 0.f)
	{
		// The hand crackles for as long as the charge waits, more for a stronger one.
		Glimmer = 0.16f;
		if (AGloamWizard* Who = Hero())
		{
			const EGloamElement Element = Caster->ElementOf(Row.Spell);
			Who->GlowHand(Element, 0.4f + Charge);
			if (UGloamFx* Fx = UGloamFx::Get(Caster))
			{
				Fx->Motes(EGloamMote::Spark, Who->HandAt(), FVector::UpVector, 2 + FMath::RoundToInt32(Charge * 8.f), 140.f, 1.f, 0.7f, GloamElementColour(Element));
			}
		}
	}

	const FGloamCredit Credit(Caster, Row.Spell);
	for (int32 Index = Hops.Num() - 1; Index >= 0; --Index)
	{
		if (!Hops.IsValidIndex(Index))
		{
			return;                                            // everything was cleared inside a blow
		}
		FHop& Hop = Hops[Index];
		Hop.Wait -= DeltaTime;
		if (Hop.Wait > 0.f)
		{
			continue;
		}
		if (const AGloamCreature* Last = Hop.Trail.Last().Get())
		{
			Hop.At = Last->GetActorLocation();
		}
		AGloamCreature* Next = nullptr;
		double Least = TNumericLimits<double>::Max();
		TArray<AGloamCreature*> Found;
		if (Hop.JumpsLeft > 0)
		{
			Caster->Gather(Hop.At, Hop.Reach, Found);
		}
		for (AGloamCreature* Each : Found)
		{
			const int32 Before = Hop.Trail.FindLast(TWeakObjectPtr<AGloamCreature>(Each));
			if (Before != INDEX_NONE && (!Hop.bMayReturn || Hop.Trail.Num() - Before < 2))
			{
				continue;
			}
			const double Score = FVector::Dist2D(Each->GetActorLocation(), Hop.At) + (Before != INDEX_NONE ? 10000.0 : 0.0);
			if (Score < Least && Caster->CanSee(Hop.At, Each))
			{
				Least = Score;
				Next = Each;
			}
		}
		if (!Next)
		{
			TArray<TWeakObjectPtr<AGloamCreature>> Different;
			for (const TWeakObjectPtr<AGloamCreature>& Each : Hop.Trail)
			{
				Different.AddUnique(Each);
			}
			const FVector From = Hop.At;
			const bool bCharges = Hop.bCharges;
			const EGloamElement Element = Hop.Hit.Element;
			Hops.RemoveAt(Index);
			ComeHome(From, Different.Num(), bCharges, Element);
			continue;
		}
		const FVector From = Hop.At;
		Hop.At = Next->GetActorLocation();
		Hop.Trail.Add(Next);
		Hop.JumpsLeft--;
		Hop.Wait = 0.07f;
		Hop.Hit.Amount *= 0.92f;
		Hop.Hit.Origin = From;
		const FGloamHit Hit = Hop.Hit;                         // the chain may move in memory once a blow runs other code
		const bool bLongJolt = Hop.bLongJolt;
		if (Hop.bMayReturn)
		{
			Caster->GainMana(3.f * Caster->GiftScale(Row.Spell) * Caster->PowerShare(EGloamPower::LongCircuit));
		}
		Crackle(UGloamSpellCaster::Raised(From), UGloamSpellCaster::Raised(Next->GetActorLocation()), 10.f, Hit.Element);
		Zap(Next, Hit, bLongJolt);
	}
}

// The charge goes to the next skill that harms, and stays with it until it goes off again: a pool or a star lands later.
void UGloamHomeward::OnSpellOff(EGloamSpell Spell)
{
	if (Caster->IsEcho() || Spell == Row.Spell || Spell == EGloamSpell::LampDart)
	{
		return;
	}
	if (Spell == Charged)
	{
		Charged = EGloamSpell::None;
		ChargedShare = 0.f;
	}
	if (Charge > 0.f && Spell != EGloamSpell::LensWard)
	{
		Charged = Spell;
		ChargedShare = Charge;
		Charge = 0.f;
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			Fx->Ring(Feet(), 130.f, 0.25f, Caster->ElementOf(Row.Spell));
		}
	}
}

float UGloamHomeward::OwnDamage(EGloamSpell Spell) const
{
	return Spell != EGloamSpell::None && Spell == Charged ? 1.f + ChargedShare : 1.f;
}

void UGloamHomeward::Drop()
{
	Hops.Reset();
	Charge = 0.f;
	Charged = EGloamSpell::None;
	ChargedShare = 0.f;
}

// ================================================================ Still Pool: Deep Water and Shallows

void AGloamPathPool::Lay(UGloamSpellCaster* InCaster, const FGloamPathPoolPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	TimeLeft = GloamSky::Stay(Plan.Hit.Element, Plan.Seconds);
	Mark();
	UGloamWetGround::PuddleLaid(this, Plan.Radius, Plan.Hit.Element, true);
	if (UGloamFx* Fx = Plan.bFollow ? nullptr : UGloamFx::Get(this))
	{
		Fx->Scar(GetActorLocation(), Plan.Radius * 0.9f, Plan.Hit.Element);
	}
}

void AGloamPathPool::Mark()
{
	UGloamFx* Fx = UGloamFx::Get(this);
	if (!Fx)
	{
		return;
	}
	if (bMarked)
	{
		Fx->EndPool(MarkHandle);
	}
	MarkHandle = Fx->Pool(GetActorLocation(), Plan.Radius, TimeLeft, Plan.Hit.Element);
	bMarked = true;
}

bool AGloamPathPool::Covers(const FVector& At) const
{
	return TimeLeft > 0.f && FVector::Dist2D(At, GetActorLocation()) <= Plan.Radius;
}

// Foes that were inside at the last beat and have fallen since, whatever felled them.
void AGloamPathPool::NoteFalls()
{
	bool bLonger = false;
	for (int32 Index = Inside.Num() - 1; Index >= 0; --Index)
	{
		const AGloamCreature* Each = Inside[Index].Get();
		if (Each && Each->IsUp())
		{
			continue;
		}
		Inside.RemoveAtSwap(Index);
		if (Extra < Plan.MaxExtra)
		{
			Extra += 1.f;
			TimeLeft += 1.f;
			bLonger = true;
		}
		if (Plan.Splash > 0.f && Each)
		{
			const FVector At = GloamKitLib::FeetOf(Each);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				Fx->Ring(At, Plan.Splash, 0.25f, Plan.Hit.Element);
				Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 22, 460.f, 0.7f, 1.2f, GloamElementColour(Plan.Hit.Element));
			}
			TArray<AGloamCreature*> Found;
			GetCaster()->Gather(At, Plan.Splash, Found);
			UGloamWetGround* Ground = UGloamWetGround::Get(this);
			for (AGloamCreature* Wetted : Found)
			{
				AGloamFoe* Foe = ::Cast<AGloamFoe>(Wetted);
				if (Ground && Foe && GetCaster()->CanSee(At, Foe))
				{
					Ground->MakeWet(*Foe, 4.f, true);
				}
			}
		}
	}
	if (bLonger)
	{
		Mark();
	}
}

void AGloamPathPool::Beat()
{
	UGloamSpellCaster* Source = GetCaster();
	const FVector Centre = GetActorLocation();
	GloamKitLib::SmashAround(Source, Centre, Plan.Radius);
	TArray<AGloamCreature*> Found;
	Source->Gather(Centre, Plan.Radius, Found);
	Inside.Reset();
	for (AGloamCreature* Each : Found)
	{
		if (IsValid(Each) && Source->CanSee(Centre, Each))
		{
			Inside.Add(Each);
		}
	}
	for (const TWeakObjectPtr<AGloamCreature>& Weak : TArray<TWeakObjectPtr<AGloamCreature>>(Inside))
	{
		AGloamCreature* Each = Weak.Get();
		if (!Each || !Each->IsUp())
		{
			continue;
		}
		FGloamHit Hit = Plan.Hit;
		Hit.Origin = Centre;
		if (Plan.Middle > 0.f && FVector::Dist2D(Each->GetActorLocation(), Centre) <= Plan.Middle + GloamKitLib::RadiusOf(Each))
		{
			Hit.Amount *= Plan.MiddleShare;
		}
		Source->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

void AGloamPathPool::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source)
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Plan.bFollow)
	{
		SetActorLocation(GloamKitLib::FeetOf(Source->GetOwner()));
		if (Fx)
		{
			Fx->MovePool(MarkHandle, GetActorLocation());
		}
	}
	else if (GloamSky::Drift(*this, Plan.Hit.Element, DeltaTime) && Fx && bMarked) { Fx->MovePool(MarkHandle, GetActorLocation()); }

	// Deep water draws everything to its middle, thin water only glitters.
	NextMote -= DeltaTime;
	if (NextMote <= 0.f && Fx)
	{
		const bool bDeep = Plan.Middle > 0.f;
		NextMote = bDeep ? 0.07f : 0.05f;
		const FVector Out = GloamWizardPathsLocal::Around(FMath::FRandRange(0.f, 360.f));
		const FVector At = GetActorLocation() + Out * (Plan.Radius * (bDeep ? FMath::FRandRange(0.6f, 1.f) : FMath::Sqrt(FMath::FRand())));
		Fx->Motes(bDeep || FMath::FRand() < 0.4f ? EGloamMote::Bubble : EGloamMote::Glint, At, bDeep ? -Out + FVector(0.0, 0.0, 0.15) : FVector::UpVector,
			3, bDeep ? 150.f : 60.f, bDeep ? 0.1f : 0.5f, 0.8f, GloamElementColour(Plan.Hit.Element));
	}

	NextLook -= DeltaTime;
	if (Plan.RootSeconds > 0.f && NextLook <= 0.f)
	{
		NextLook = 0.1f;
		TArray<AGloamCreature*> Found;
		Source->Gather(GetActorLocation(), Plan.Radius * 0.85f, Found);        // a step inside, not at the very rim
		for (AGloamCreature* Each : Found)
		{
			if (IsValid(Each) && !Held.Contains(TWeakObjectPtr<AGloamCreature>(Each)) && Source->CanSee(GetActorLocation(), Each))
			{
				Held.Add(Each);
				Each->Root(Plan.RootSeconds);
			}
		}
	}

	NoteFalls();
	NextBeat -= DeltaTime;
	if (NextBeat <= 0.f)
	{
		NextBeat += Plan.Every;
		Beat();
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
	TimeLeft -= DeltaTime;
	if (TimeLeft <= 0.f)
	{
		Destroy();
	}
}

void AGloamPathPool::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = bMarked ? UGloamFx::Get(this) : nullptr)
	{
		Fx->EndPool(MarkHandle);
	}
	bMarked = false;
	Super::EndPlay(Reason);
}

bool UGloamDeepWater::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return false;
	}
	const FGloamWizardWay W = Way();
	const bool bDeep = W.Hold > 0.f;
	FGloamPathPoolPlan Plan;
	Plan.Radius = Numbers.Radius;                              // the row made it that of the path
	Plan.Seconds = W.Seconds * Lens().LengthScale;
	Plan.Every = W.Every;
	Plan.Middle = bDeep ? W.Wide * Numbers.Radius / FMath::Max(W.Radius, 1.f) : 0.f;
	Plan.MiddleShare = bDeep ? W.Side / FMath::Max(W.Main, 0.01f) : 1.f;
	Plan.RootSeconds = W.Hold;
	Plan.MaxExtra = static_cast<float>(W.Most);
	Plan.Splash = bDeep ? 0.f : W.Wide;
	Plan.bFollow = Caster->HasPower(EGloamPower::WalkingPool);
	Plan.Hit = Caster->HitOf(Row.Spell, W.Main * Caster->PowerSkill(EGloamPower::WalkingPool));

	FVector At = Plan.bFollow ? Feet() : Caster->PickGround(Numbers.Range);
	if (Caster->IsEcho() && !Plan.bFollow)
	{
		// The second one lies beside a deep pool, and ahead of a wide one.
		const FVector Ahead = Who->GetAim();
		const FVector Beside = FVector::CrossProduct(FVector::UpVector, Ahead) * (FMath::RandBool() ? 1.0 : -1.0);
		At = GloamKitLib::Footing(Caster, At, At + (bDeep ? Beside * (Plan.Radius * 1.8) : Ahead * (Plan.Radius * 1.2)));
	}
	if (AGloamPathPool* Pool = GloamKitLib::Spawn<AGloamPathPool>(Who->GetWorld(), At))
	{
		Caster->Remember(Pool);
		Pool->Lay(Caster, Plan);
		Pools.RemoveAll([](const TWeakObjectPtr<AGloamPathPool>& Each) { return !Each.IsValid(); });
		Pools.Add(Pool);
	}
	GloamKitLib::Say(Caster, EGloamCue::PoolCast, At, bDeep ? 0.75f : 1.25f);
	Who->GlowHand(Plan.Hit.Element, 0.8f);
	Buzz(0.2f, 0.14f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(At, Plan.Radius, 0.4f, Plan.Hit.Element);
		Fx->Motes(UGloamSpellCaster::MoteOf(Plan.Hit.Element), At, FVector::UpVector, 26, 420.f, 0.6f, 1.2f, GloamElementColour(Plan.Hit.Element));
	}
	return true;
}

float UGloamDeepWater::OwnWalk() const
{
	const float Fast = Way().Walk;
	if (Fast <= 1.f || Pools.Num() == 0)
	{
		return 1.f;
	}
	const FVector At = Feet();
	return Pools.ContainsByPredicate([&At](const TWeakObjectPtr<AGloamPathPool>& Each) { return Each.IsValid() && Each->Covers(At); }) ? Fast : 1.f;
}

void UGloamDeepWater::Drop()
{
	GloamWizardPathsLocal::DestroyAll(Pools);
}

// ================================================================ Lens Ward: Standing Pane

AGloamStandingGlassPane::AGloamStandingGlassPane()
{
	// Foes and their shots stop at it, and foes do not see through it. Spells look along another channel, so they pass.
	Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetRelativeLocation(FVector(0.0, 0.0, 90.0));
	Body->SetBoxExtent(FVector(7.0, 170.0, 90.0));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCollisionObjectType(ECC_WorldStatic);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCanEverAffectNavigation(false);
}

void AGloamStandingGlassPane::Stand(UGloamSpellCaster* InCaster, const FGloamPanePlan& InPlan, const FVector& InFacing)
{
	Caster = InCaster;
	Plan = InPlan;
	Facing = InFacing.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	Health = FMath::Max(Plan.Health, 1.f);
	Plan.Health = Health;
	TimeLeft = Plan.Seconds;
	SetActorRotation(Facing.Rotation());

	// The hero walks through. This has to be known before it becomes solid.
	if (AGloamWizard* Hero = InCaster->GetWizard())
	{
		Hero->MoveIgnoreActorAdd(this);
	}
	Body->SetBoxExtent(FVector(7.0, Plan.Width * 0.5, 90.0));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

	const FLinearColor Colour = GloamElementColour(EGloamElement::Force);
	constexpr int32 Count = 6;
	const float Wide = Plan.Width / Count;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		// Narrow plates with gaps between them, so that one still sees what stands behind. The mesh is 20 x 12 x 3 and lies flat.
		USceneComponent* Joint = nullptr;
		AddBody(TEXT("SM_BitGlass"), Colour, 0.8f, 1.f, Joint);
		const bool bTall = Index % 2 == 0;
		Joint->SetRelativeScale3D(FVector(bTall ? 8.5 : 7.3, Wide * 0.72f / 12.f, 1.1));
		Joint->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		Joint->SetRelativeLocation(FVector(0.0, (Index - (Count - 1) * 0.5f) * Wide, bTall ? 88.0 : 76.0));
		Joints.Add(Joint);
	}
	Lamp = AddGlow(nullptr, Colour, 8.f, 420.f);
	Lamp->SetRelativeLocation(FVector(-40.0, 0.0, 110.0));

	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		USceneComponent* Corners[4] = {};
		for (int32 Index = 0; Index < 4; ++Index)
		{
			USceneComponent* Corner = NewObject<USceneComponent>(this);
			Corner->SetupAttachment(GetRootComponent());
			Corner->SetRelativeLocation(FVector(0.0, Plan.Width * (Index % 2 == 0 ? -0.5 : 0.5), Index < 2 ? 8.0 : 172.0));
			Corner->RegisterComponent();
			AddInstanceComponent(Corner);
			Corners[Index] = Corner;
		}
		Edges.Add(Fx->Chain(Corners[0], Corners[1], EGloamElement::Force));
		Edges.Add(Fx->Chain(Corners[2], Corners[3], EGloamElement::Force));
		Fx->Motes(EGloamMote::Glint, GetActorLocation() + FVector(0.0, 0.0, 90.0), FVector::UpVector, 20, 240.f, 1.f, 1.f, Colour);
	}
}

bool AGloamStandingGlassPane::Crosses(const FVector& From, const FVector& To) const
{
	const FVector Middle = GetActorLocation();
	const double Before = (From - Middle) | Facing;
	const double After = (To - Middle) | Facing;
	if (Before * After >= 0.0)
	{
		return false;                                          // both on one side
	}
	const FVector At = FMath::Lerp(From, To, Before / (Before - After));
	const FVector Side = FVector::CrossProduct(FVector::UpVector, Facing);
	return FMath::Abs((At - Middle) | Side) <= Plan.Width * 0.5;
}

void AGloamStandingGlassPane::Wear(float Harm)
{
	if (IsActorBeingDestroyed() || Harm <= 0.f)
	{
		return;
	}
	Health -= Harm;
	Pulse = 1.f;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Health > 0.f)
	{
		return;
	}
	if (Fx)
	{
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Facing);
		for (int32 Index = -2; Index <= 2; ++Index)
		{
			Fx->Motes(EGloamMote::Splinter, GetActorLocation() + Side * (Plan.Width * 0.2 * Index) + FVector(0.0, 0.0, 90.0), FVector::UpVector, 12,
				420.f, 1.f, 1.1f, GloamElementColour(EGloamElement::Force));
		}
		Fx->Cue(EGloamCue::WardBreak, GetActorLocation());
	}
	Destroy();
}

void AGloamStandingGlassPane::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	AGloamWizard* Hero = Source ? Source->GetWizard() : nullptr;
	if (!Hero)
	{
		Destroy();
		return;
	}
	Age += DeltaTime;
	TimeLeft -= DeltaTime;
	Pulse = FMath::Max(Pulse - DeltaTime * 4.f, 0.f);
	if (Lamp)
	{
		Lamp->SetIntensity((5.f + 30.f * Pulse) * FMath::Clamp(TimeLeft / 0.6f, 0.2f, 1.f));
	}
	const float Up = FMath::Clamp(Age / 0.18f, 0.05f, 1.f);
	SetActorScale3D(FVector(1.0, 1.0, Up * FMath::Clamp(TimeLeft / 0.25f, 0.05f, 1.f)));

	// Shots are thrown back a step before they would break on it.
	for (TActorIterator<AGloamFoeShot> It(GetWorld()); It; ++It)
	{
		AGloamFoeShot* Shot = *It;
		if (!UGloamWizardPath::IsLooseShot(Shot))
		{
			continue;
		}
		const FVector At = Shot->GetActorLocation();
		const FVector Flight = UGloamWizardPath::FlightOf(Shot);
		if (Crosses(At, At + Flight * FMath::Max(2.5f * DeltaTime, 0.05f) + Flight.GetSafeNormal2D() * 12.0))
		{
			const float Harm = UGloamWizardPath::HarmOf(Shot);
			UGloamWizardPath::SendHome(Shot, Hero);
			GloamKitLib::Say(this, EGloamCue::GuardHit, At, 1.4f);
			Wear(Harm);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}

	// Foes that press against it wear it down, bosses four times as fast.
	PressBeat -= DeltaTime;
	if (PressBeat <= 0.f)
	{
		PressBeat = 0.5f;
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Facing) * (Plan.Width * 0.5);
		const FVector Middle = GloamKitLib::Flat(GetActorLocation());
		TArray<AGloamCreature*> Found;
		Source->Gather(Middle, Plan.Width, Found);
		float Pressing = 0.f;
		for (const AGloamCreature* Each : Found)
		{
			const FVector Spot = GloamKitLib::Flat(Each->GetActorLocation());
			const AGloamFoe* Foe = ::Cast<AGloamFoe>(Each);
			if (Foe && Foe->IsAwake() && FVector::Dist(Spot, FMath::ClosestPointOnSegment(Spot, Middle - Side, Middle + Side)) < GloamKitLib::RadiusOf(Each) + 45.f)
			{
				Pressing += GloamKitLib::IsBoss(Each) ? 4.f : 1.f;
			}
		}
		if (Pressing > 0.f)
		{
			Wear(Plan.Health * 0.025f * Pressing);
			if (IsActorBeingDestroyed())
			{
				return;
			}
		}
	}
	if (TimeLeft <= 0.f)
	{
		Destroy();
	}
}

void AGloamStandingGlassPane::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UGloamFx* Fx = Edges.Num() > 0 ? UGloamFx::Get(this) : nullptr)
	{
		for (const int32 Edge : Edges)
		{
			Fx->EndPool(Edge);
		}
	}
	Edges.Reset();
	const UGloamSpellCaster* Source = GetCaster();
	if (AGloamWizard* Hero = Source ? Source->GetWizard() : nullptr)
	{
		Hero->MoveIgnoreActorRemove(this);
	}
	Super::EndPlay(Reason);
}

bool UGloamStandingPane::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who || Caster->IsEcho())
	{
		return false;
	}
	GloamWizardPathsLocal::DestroyOne(Pane);
	const FGloamWizardWay W = Way();
	const float Old = Caster->HitOf(Row.Spell).Amount * SurgeNow();        // for this skill the rules return what the ward takes
	const FVector Facing = Who->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	FGloamPanePlan Plan;
	Plan.Width = W.Wide;
	Plan.Seconds = W.Seconds * Lens().LengthScale;
	Plan.Health = Old * W.Main;
	Plan.Bonus = W.Bonus;
	const FVector At = GloamKitLib::Footing(Caster, Feet(), Feet() + Facing * W.Reach);
	if (AGloamStandingGlassPane* Made = GloamKitLib::Spawn<AGloamStandingGlassPane>(Who->GetWorld(), At))
	{
		Caster->Remember(Made);
		Made->Stand(Caster, Plan, Facing);
		Pane = Made;
	}
	WardOn(Old * W.Side, Plan.Seconds, 4);                     // as at rank 4: a plain ward, without what the old skill learns later
	GloamKitLib::Say(Caster, EGloamCue::WardCast, Feet(), 0.8f);
	Buzz(0.22f, 0.12f);
	Who->GlowHand(EGloamElement::Force, 0.9f);
	return true;
}

float UGloamStandingPane::OwnStrike(const AGloamCreature& Victim, EGloamSpell Spell) const
{
	AGloamStandingGlassPane* Glass = Pane.Get();
	if (!Glass || Spell == EGloamSpell::None || !Glass->Crosses(Feet(), Victim.GetActorLocation()))
	{
		return 1.f;
	}
	Glass->Shine();
	return 1.f + Glass->Bonus();
}

void UGloamStandingPane::Drop()
{
	GloamWizardPathsLocal::DestroyOne(Pane);
}

// ================================================================ Lens Ward: Brittle Ward

bool UGloamBrittleWard::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who || Caster->IsEcho())
	{
		return false;
	}
	const FGloamWizardWay W = Way();
	Surge = SurgeNow();
	Full = FMath::Max(Caster->HitOf(Row.Spell).Amount * W.Side * Surge, 1.f);
	Left = W.Seconds * Lens().LengthScale;
	Age = 0.f;
	Glint = 0.f;
	bUp = true;
	// The caster's own clock runs a little longer, so that this one ends it. Rank 9: shots fly back, but no stronger spells.
	WardOn(Full, Left + 0.5f, FMath::Min(Rank, 9));
	GloamKitLib::Say(Caster, EGloamCue::WardCast, Feet(), 1.25f);
	Buzz(0.22f, 0.12f);
	Who->GlowHand(EGloamElement::Force, 0.9f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Feet(), 130.f, 0.25f, EGloamElement::Force);
	}
	return true;
}

bool UGloamBrittleWard::Press()
{
	if (!bUp)
	{
		return false;
	}
	if (Age >= GloamWizardPathsLocal::PressGap)
	{
		const AGloamWizard* Who = Hero();
		const float Used = HasWard() && Who ? 1.f - Who->GetWard() / Full : 1.f;
		bUp = false;
		if (HasWard())
		{
			WardOff();
		}
		Burst(Used, 1.f);
	}
	return true;
}

void UGloamBrittleWard::Go(float DeltaTime)
{
	const AGloamWizard* Who = Hero();
	if (!bUp || !Who)
	{
		return;
	}
	Age += DeltaTime;
	Left -= DeltaTime;
	if (!HasWard())
	{
		bUp = false;                                           // broken by a blow: all of it was used
		Burst(1.f, 1.f);
		return;
	}
	const float Used = FMath::Clamp(1.f - Who->GetWard() / Full, 0.f, 1.f);
	if (Left <= 0.f)
	{
		bUp = false;
		WardOff();
		Burst(Used, Way().Third);
		return;
	}
	Glint -= DeltaTime;
	if (Glint <= 0.f)
	{
		// It splinters more and more, the more it has taken.
		Glint = FMath::Lerp(0.35f, 0.07f, Used);
		if (UGloamFx* Fx = UGloamFx::Get(Caster))
		{
			const FVector Out = GloamWizardPathsLocal::Around(FMath::FRandRange(0.f, 360.f));
			Fx->Motes(Used > 0.5f ? EGloamMote::Splinter : EGloamMote::Glint, Who->GetActorLocation() + Out * 70.0, Out, 2, 90.f, 0.6f, 0.8f + 0.5f * Used,
				GloamElementColour(EGloamElement::Force));
		}
	}
}

void UGloamBrittleWard::Burst(float Used, float Share)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return;
	}
	const FGloamWizardWay W = Way();
	const FGloamCredit Credit(Caster, Row.Spell);
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	const float Radius = W.Radius * Surge;
	const FVector At = Feet();
	FGloamHit Hit;
	Hit.Amount = Caster->PowerDamage(GloamWizardWays::BurstShare(W, Used) * Share * Lens().DamageScale, Element);
	Hit.Element = Element;
	Hit.Origin = At;
	Hit.PushSpeed = 450.f;
	Hit.bStagger = IsTen();
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Burst(UGloamSpellCaster::Raised(At), Radius, Element, 0.6f + 0.9f * Used * Share);
		Fx->Ring(At, Radius, 0.22f, Element);
		Fx->Motes(EGloamMote::Splinter, UGloamSpellCaster::Raised(At), FVector::UpVector, 16 + FMath::RoundToInt32(34.f * Used), 640.f, 1.f, 1.2f, GloamElementColour(Element));
		Fx->Cue(EGloamCue::WardBreak, At, 1.25f - 0.4f * Used);
	}
	Who->Shake(0.15f + 0.3f * Used * Share);
	Buzz(0.3f + 0.4f * Used * Share, 0.16f);
	Caster->StrikeCircle(At, Radius, Hit);
}

void UGloamBrittleWard::Drop()
{
	bUp = false;
}

// ================================================================ Lodestar: Hung Star

void AGloamHungStar::Hang(UGloamSpellCaster* InCaster, const FGloamHungStarPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	const FLinearColor Colour = GloamElementColour(Plan.Hit.Element);
	USceneComponent* Made = nullptr;
	AddBody(TEXT("SM_FxLodestar"), GloamWizardPathsLocal::MoonBrass, 1.6f, 0.6f, Made);
	Joint = Made;
	Joint->SetRelativeLocation(FVector(0.0, 0.0, Height()));
	AddGlow(Joint, Colour, 40.f, 1300.f);
	AddTrail(UGloamSpellCaster::MoteOf(Plan.Hit.Element), Joint, 46.f, 1.1f, Colour);
	AddTrail(EGloamMote::Smoke, Joint, 8.f, 1.6f, FLinearColor(0.16f, 0.13f, 0.12f));
}

float AGloamHungStar::Height() const
{
	constexpr float Up = 560.f;
	const float Part = FallTime < 0.f ? 0.f : FMath::Clamp(FallTime / FMath::Max(Plan.Way.Every, 0.05f), 0.f, 1.f);
	return FMath::Lerp(Up + 14.f * FMath::Sin(Age * 2.6f), 60.f, Part * Part);
}

void AGloamHungStar::Fall()
{
	if (FallTime < 0.f)
	{
		FallTime = 0.f;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			const float Reach = (Plan.Fixed > 0.f ? Plan.Way.Radius : GloamWizardWays::StarReach(Plan.Way, Age)) * Plan.Scale;
			Fx->Ring(GetActorLocation(), Reach, Plan.Way.Every, Plan.Hit.Element);
			Fx->Cue(EGloamCue::LodestarCall, GetActorLocation(), 1.4f);
		}
		GloamKitLib::Buzz(this, 0.25f, Plan.Way.Every);
	}
}

void AGloamHungStar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GetCaster())
	{
		Destroy();
		return;
	}
	if (FallTime >= 0.f)
	{
		FallTime += DeltaTime;
	}
	else
	{
		Age += DeltaTime;
		const float Grown = Plan.Fixed > 0.f ? 0.f : FMath::Clamp(Age / FMath::Max(Plan.Way.Rest, 0.1f), 0.f, 1.f);
		RingLeft -= DeltaTime;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			if (RingLeft <= 0.f)
			{
				RingLeft = 0.5f;
				Fx->Ring(GetActorLocation(), GloamWizardWays::StarReach(Plan.Way, Plan.Fixed > 0.f ? 0.f : Age) * Plan.Scale, 0.45f, Plan.Hit.Element);
			}
			if (Grown >= 1.f && !bFullShown)
			{
				bFullShown = true;                             // now it is worth dropping
				Fx->Burst(GetActorLocation() + FVector(0.0, 0.0, Height()), 120.f, Plan.Hit.Element, 0.8f);
				Fx->Cue(EGloamCue::MarkSet, GetActorLocation(), 0.8f);
				GloamKitLib::Buzz(this, 0.3f, 0.08f);
			}
		}
		if (Joint)
		{
			Joint->SetRelativeScale3D(FVector(0.6f + 0.95f * Grown));
		}
		if (Age >= Plan.Stays)
		{
			Fall();
		}
	}
	if (Joint)
	{
		Joint->SetRelativeLocation(FVector(0.0, 0.0, Height()));
		Joint->AddLocalRotation(FRotator(0.f, (FallTime >= 0.f ? 300.f : 70.f) * DeltaTime, 25.f * DeltaTime));
	}
	if (FallTime >= Plan.Way.Every)
	{
		Land();
	}
}

// The blow itself, with its burning ground, is the star of the old skill with no way left to fall.
void AGloamHungStar::Land()
{
	UGloamSpellCaster* Source = GetCaster();
	const FGloamCredit Credit(Source, this);
	const float Share = Plan.Fixed > 0.f ? Plan.Fixed : GloamWizardWays::StarShare(Plan.Way, Age);
	const float Reach = GloamWizardWays::StarReach(Plan.Way, Plan.Fixed > 0.f ? 0.f : Age) * Plan.Scale;
	const FVector Middle = GloamKitLib::Flat(GetActorLocation());
	const auto Strike = [this, Source, Share, Reach](const FVector& At, float Part, float Delay)
	{
		FGloamStarPlan One;
		One.Delay = Delay;
		One.Radius = Reach * Part;
		One.Scale = FMath::Clamp(Share, 0.5f, 1.2f) * Part;
		One.CritInside = Plan.Way.Hold * Reach / FMath::Max(Plan.Way.Wide, 1.f) * Part;
		One.BurnDamage = Plan.BurnDamage * Part;
		One.Hit = Plan.Hit;
		One.Hit.Amount *= Share * Part;
		One.Hit.bStagger = true;
		if (AGloamStar* Star = GloamKitLib::Spawn<AGloamStar>(GetWorld(), At))
		{
			Source->Remember(Star);
			Star->Call(Source, One);
		}
	};
	Strike(Middle, 1.f, 0.02f);
	const float Start = FMath::FRandRange(0.f, 360.f);
	if (Plan.bVigil)
	{
		// The second star of the set looks for a foe that the first one misses.
		FVector Second = GloamKitLib::Footing(this, Middle, Middle + GloamWizardPathsLocal::Around(Start) * (Reach * 0.8));
		TArray<AGloamCreature*> Near;
		Source->Gather(Middle, 700.f, Near);
		double Least = TNumericLimits<double>::Max();
		for (const AGloamCreature* Each : Near)
		{
			const double Gap = FVector::Dist2D(Each->GetActorLocation(), Middle);
			if (Gap > Reach && Gap < Least && Source->CanSee(Middle, Each))
			{
				Least = Gap;
				Second = GloamKitLib::FeetOf(Each);
			}
		}
		Strike(Second, 1.f, 0.35f);
	}
	if (Plan.bSecondSky)
	{
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const FVector Beside = Middle + GloamWizardPathsLocal::Around(Start + 90.f + 180.f * Index) * 230.0;
			Strike(GloamKitLib::Footing(this, Middle, Beside), Plan.SecondSky, 0.2f + 0.18f * Index);
		}
	}
	Destroy();
}

bool UGloamHungStarPath::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return false;
	}
	const bool bEcho = Caster->IsEcho();
	FGloamHungStarPlan Plan;
	Plan.Way = Way();
	Plan.Scale = Lens().AreaScale * SurgeNow();
	Plan.Stays = Plan.Way.Seconds * Lens().LengthScale;
	Plan.Hit = Caster->HitOf(Row.Spell);
	Plan.BurnDamage = Caster->PowerDamage(Plan.Way.Burn, Plan.Hit.Element);
	FVector At = Caster->PickGround(Numbers.Range, 0.5f);
	if (bEcho)
	{
		const AGloamHungStar* First = Star.Get();
		Plan.Fixed = Plan.Way.Side;
		Plan.Stays = First && First->IsHanging() ? FMath::Max(Plan.Stays - First->GetAge(), 0.2f) : 0.3f;
		At = First ? GloamKitLib::Flat(First->GetActorLocation()) : At;
		At = GloamKitLib::Footing(Caster, At, At + GloamWizardPathsLocal::Around(FMath::FRandRange(0.f, 360.f)) * (Plan.Way.Radius * Plan.Scale));
	}
	else
	{
		Plan.bSecondSky = Caster->HasPower(EGloamPower::SecondSky);
		Plan.SecondSky = 0.5f * Caster->PowerShare(EGloamPower::SecondSky);
		Plan.bVigil = Caster->HasSet(EGloamSetPower::AstronomersVigil);
	}
	if (AGloamHungStar* Made = GloamKitLib::Spawn<AGloamHungStar>(Who->GetWorld(), At))
	{
		Caster->Remember(Made);
		Made->Hang(Caster, Plan);
		(bEcho ? Second : Star) = Made;
	}
	GloamKitLib::Say(Caster, EGloamCue::LodestarCall, At, 0.85f);
	Who->GlowHand(Plan.Hit.Element, 1.f);
	Buzz(0.18f, 0.3f);
	return true;
}

bool UGloamHungStarPath::Press()
{
	AGloamHungStar* Hanging = Star.Get();
	if (!Hanging || !Hanging->IsHanging())
	{
		return false;
	}
	if (Hanging->GetAge() >= GloamWizardPathsLocal::PressGap)
	{
		Hanging->Fall();
		if (AGloamHungStar* Other = Second.Get())
		{
			Other->Fall();
		}
	}
	return true;
}

bool UGloamHungStarPath::IsBusy() const
{
	return Star.IsValid();
}

void UGloamHungStarPath::Drop()
{
	GloamWizardPathsLocal::DestroyOne(Star);
	GloamWizardPathsLocal::DestroyOne(Second);
}

// ================================================================ Lodestar: Star Rain

bool UGloamStarRain::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who)
	{
		return false;
	}
	if (Caster->IsEcho())
	{
		if (StarsLeft <= 0)
		{
			Place = Caster->PickGround(Numbers.Range, 0.4f);
			Wait = 0.f;
		}
		StarsLeft += 2;
		return true;
	}
	StarsLeft = Way().Count + Lens().Extra + (Caster->HasPower(EGloamPower::SecondSky) ? 2 : 0) + (Caster->HasSet(EGloamSetPower::AstronomersVigil) ? 2 : 0);
	Wait = 0.f;
	Range = Numbers.Range;
	Scale = Lens().AreaScale * SurgeNow();
	Hit = Caster->HitOf(Row.Spell, Caster->PowerSkill(EGloamPower::SecondSky));
	Place = Caster->PickGround(Range, 0.4f);
	RingLeft = 0.f;
	GloamKitLib::Say(Caster, EGloamCue::LodestarCall, Place, 1.2f);
	Who->GlowHand(Hit.Element, 1.f);
	Buzz(0.15f, 0.4f);
	return true;
}

// The right stick moves the place itself. With the stick at rest it goes after whom the hero means, with a mouse after the cursor.
void UGloamStarRain::Lead(float DeltaTime)
{
	const AGloamWizard* Who = Hero();
	const FGloamIntent& Now = Stick();
	const float Stride = Way().Speed * DeltaTime;
	FVector Wanted = Place;
	if (!Now.bPad)
	{
		Wanted = Place + (GloamKitLib::Flat(Cursor()) - Place).GetClampedToMaxSize2D(Stride);
	}
	else if (!Now.Look.IsNearlyZero(0.05))
	{
		Wanted = Place + Now.Look.GetClampedToMaxSize2D(1.0) * Stride;
	}
	else if (const AActor* Target = Who->GetAimTarget())
	{
		Wanted = Place + (GloamKitLib::FeetOf(Target) - Place).GetClampedToMaxSize2D(Stride);
	}
	const FVector From = Feet();
	Wanted = From + (Wanted - From).GetClampedToMaxSize2D(Range * 1.15f);
	Place = GloamKitLib::Footing(Caster, From, Wanted);
}

void UGloamStarRain::Go(float DeltaTime)
{
	if (StarsLeft <= 0 || !Hero())
	{
		return;
	}
	Lead(DeltaTime);
	const FGloamWizardWay W = Way();
	RingLeft -= DeltaTime;
	if (UGloamFx* Fx = RingLeft <= 0.f ? UGloamFx::Get(Caster) : nullptr)
	{
		RingLeft = 0.2f;
		Fx->Ring(Place, W.Radius * Scale, 0.2f, Hit.Element);
	}
	Wait -= DeltaTime;
	if (Wait > 0.f)
	{
		return;
	}
	Wait += W.Every;
	const bool bLast = StarsLeft == 1 && W.Third > 0.f;
	--StarsLeft;

	const FGloamCredit Credit(Caster, Row.Spell);
	const EGloamElement Element = Hit.Element;
	FGloamStarPlan One;
	One.Delay = 0.35f;
	One.Radius = (bLast ? W.Wide : W.Radius) * Scale;
	One.Scale = bLast ? 0.75f : 0.4f;
	One.BurnDamage = Caster->PowerDamage(W.Burn, Element);
	One.BurnSeconds = W.Seconds;
	One.Hit = Hit;
	One.Hit.Amount *= bLast ? W.Third : W.Main;
	One.Hit.bStagger = bLast;
	One.Hit.PushSpeed += GatherPush() * 0.6f;                  // seven pulls, so each has only two fifths of the lens
	const FVector At = GloamKitLib::Footing(Caster, Place, Place + GloamWizardPathsLocal::Around(FMath::FRandRange(0.f, 360.f)) * (bLast ? 0.0 : FMath::FRandRange(0.0, 55.0)));
	if (AGloamStar* Star = GloamKitLib::Spawn<AGloamStar>(Caster->GetWorld(), At))
	{
		Caster->Remember(Star);
		Star->Call(Caster, One);
	}
}

// ================================================================ Little Orrery: what both have in common

void AGloamPathMoons::Assemble(UGloamSpellCaster* InCaster, const FGloamPathMoonPlan& InPlan)
{
	Caster = InCaster;
	Plan = InPlan;
	Plan.Moons = FMath::Clamp(Plan.Moons, 1, 8);
	const FVector Feet = GloamKitLib::FeetOf(InCaster->GetOwner());
	for (int32 Index = 0; Index < Plan.Moons; ++Index)
	{
		USceneComponent* Joint = nullptr;
		AddBody(TEXT("SM_FxOrreryBall"), GloamWizardPathsLocal::MoonBrass, 0.8f, 1.f, Joint);
		Joint->SetWorldLocation(UGloamSpellCaster::Raised(Feet));
		Joints.Add(Joint);
		Spots.Add(Feet);
		AddTrail(EGloamMote::Glint, Joint, 24.f, 0.6f, GloamWizardPathsLocal::MoonGold);
		if (Index % 2 == 0)
		{
			AddGlow(Joint, GloamWizardPathsLocal::MoonGold, 8.f, 380.f);
		}
	}
}

void AGloamPathMoons::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamSpellCaster* Source = GetCaster();
	if (!Source || !Source->GetOwner())
	{
		Destroy();
		return;
	}
	const FGloamCredit Credit(Source, this);
	Time += DeltaTime;
	SetActorLocation(GloamKitLib::FeetOf(Source->GetOwner()));
	Turn(Source, DeltaTime);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	for (int32 Index = 0; Index < Joints.Num(); ++Index)
	{
		if (Joints[Index])
		{
			Joints[Index]->SetWorldLocation(UGloamSpellCaster::Raised(Spots[Index]));
			Joints[Index]->AddLocalRotation(FRotator(0.f, 160.f * DeltaTime, 0.f));
		}
	}
	Gun(Source, DeltaTime);
	if (Time >= Plan.Seconds)
	{
		Finish(Source);
		Destroy();
	}
}

// Borrowed Moon: the moons take turns, so that each fires once every 1.5 s.
void AGloamPathMoons::Gun(UGloamSpellCaster* Source, float DeltaTime)
{
	if (Plan.DartDamage <= 0.f)
	{
		return;
	}
	const float Pause = 1.5f / Plan.Moons;
	DartClock += DeltaTime;
	if (DartClock < Pause)
	{
		return;
	}
	DartClock = FMath::Min(DartClock - Pause, Pause);
	NextGun = (NextGun + 1) % Plan.Moons;
	const FVector At = Spots[NextGun];
	TArray<AGloamCreature*> Near;
	Source->Gather(At, 900.f, Near);
	const AGloamCreature* Best = nullptr;
	double Least = TNumericLimits<double>::Max();
	for (const AGloamCreature* Each : Near)
	{
		const double Gap = FVector::Dist2D(Each->GetActorLocation(), At);
		if (Gap < Least && Source->CanSee(At, Each) && Source->CanSee(GetActorLocation(), Each))
		{
			Least = Gap;
			Best = Each;
		}
	}
	if (Best)
	{
		FGloamDartPlan Dart;
		Dart.From = At;
		Dart.Direction = (Best->GetActorLocation() - At).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		Dart.Range = 1000.f;
		Dart.MeshScale = 0.8f;
		Dart.Hit.Amount = Plan.DartDamage;
		Dart.Hit.Element = Plan.Hit.Element;
		Source->LaunchDart(Dart);
	}
}

void UGloamBreathingOrbit::Fill(FGloamPathMoonPlan& Plan) const
{
	const FGloamWizardWay W = Way();
	const FGloamLensEffect& Effect = Lens();
	const bool bMoon = Caster->HasPower(EGloamPower::BorrowedMoon);
	Plan.Way = W;
	Plan.Moons = W.Count + Effect.Extra + (bMoon ? 2 : 0);
	Plan.Seconds = W.Seconds * Effect.LengthScale;
	Plan.Area = Effect.AreaScale * SurgeNow();
	Plan.Length = Effect.LengthScale;
	Plan.Hit = Caster->HitOf(Row.Spell);
	Plan.DartDamage = bMoon ? Caster->PowerDamage(0.5f * Caster->PowerShare(EGloamPower::BorrowedMoon), Plan.Hit.Element) : 0.f;
}

void UGloamBreathingOrbit::Greet(AGloamPathMoons* Made, float Reach) const
{
	AGloamWizard* Who = Hero();
	if (!Made || !Who)
	{
		return;
	}
	const EGloamElement Element = Caster->ElementOf(Row.Spell);
	GloamKitLib::Say(Caster, EGloamCue::OrreryCast, Feet());
	Buzz(0.3f, 0.18f);
	Who->GlowHand(Element, 1.f);
	if (UGloamFx* Fx = UGloamFx::Get(Caster))
	{
		Fx->Ring(Feet(), Reach, 0.35f, Element);
		Fx->Motes(EGloamMote::Glint, Who->GetActorLocation(), FVector::UpVector, 22, 300.f, 1.f, 1.f, GloamWizardPathsLocal::MoonGold);
	}
}

void UGloamBreathingOrbit::Drop()
{
	GloamWizardPathsLocal::DestroyOne(Moons);
}

// ---------------------------------------------------------------- Breathing Orbit

void AGloamMoonsAround::Assemble(UGloamSpellCaster* InCaster, const FGloamPathMoonPlan& InPlan)
{
	Super::Assemble(InCaster, InPlan);
	Angle = FMath::FRandRange(0.f, 360.f);
}

void AGloamMoonsAround::Breathe()
{
	if (SinceBreath < Plan.Way.Rest || Time < GloamWizardPathsLocal::PressGap)
	{
		return;
	}
	SinceBreath = 0.f;
	bWide = !bWide;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GetActorLocation(), (bWide ? Plan.Way.Wide : Plan.Way.Radius) * Plan.Area, 0.25f, Plan.Hit.Element);
		Fx->Cue(EGloamCue::OrreryPass, GetActorLocation(), bWide ? 0.8f : 1.25f);
	}
	GloamKitLib::Buzz(this, 0.18f, 0.08f);
}

void AGloamMoonsAround::Turn(UGloamSpellCaster* Source, float DeltaTime)
{
	SinceBreath += DeltaTime;
	const float Near = Plan.Way.Radius * Plan.Area;
	const float Far = Plan.Way.Wide * Plan.Area;
	Orbit = FMath::FInterpConstantTo(Orbit, bWide ? Far : Near, DeltaTime, 1300.f);
	// The nearer, the faster, as with any weight on a string.
	Angle = FMath::Fmod(Angle + FMath::GetMappedRangeValueClamped(FVector2f(Near, Far), FVector2f(420.f, 160.f), Orbit) * DeltaTime, 360.f);
	const FVector Feet = GetActorLocation();
	for (int32 Index = 0; Index < Spots.Num(); ++Index)
	{
		Spots[Index] = Feet + GloamWizardPathsLocal::Around(Angle + 360.f * Index / Spots.Num()) * Orbit;
	}

	constexpr float BodyRadius = 26.f;
	SmashLeft -= DeltaTime;
	if (SmashLeft <= 0.f)
	{
		SmashLeft = 0.12f;
		for (const FVector& Spot : TArray<FVector>(Spots))
		{
			GloamKitLib::SmashAround(Source, Spot, BodyRadius + 6.f);
		}
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}

	const float Rest = bWide ? Plan.Way.Every : Plan.Way.Hold;
	TArray<AGloamCreature*> Found;
	Source->Gather(Feet, Orbit + BodyRadius, Found);
	for (AGloamCreature* Each : Found)
	{
		if (!IsValid(Each) || !Each->IsUp())
		{
			continue;
		}
		const float* Last = LastTouch.Find(Each);
		if (Last && Time - *Last < Rest)
		{
			continue;
		}
		// Close by they are a saw that takes everything inside, far out each moon must meet its foe.
		if (bWide)
		{
			const float Girth = GloamKitLib::RadiusOf(Each);
			if (!Spots.ContainsByPredicate([Each, Girth](const FVector& Spot) { return FVector::Dist2D(Spot, Each->GetActorLocation()) <= BodyRadius + Girth; }))
			{
				continue;
			}
		}
		if (!Source->CanSee(Feet, Each))
		{
			continue;
		}
		LastTouch.Add(Each, Time);
		FGloamHit Hit = Plan.Hit;
		Hit.Amount *= bWide ? Plan.Way.Main : Plan.Way.Side;
		Hit.Origin = Feet;
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(UGloamSpellCaster::Raised(Each->GetActorLocation()), FVector::UpVector, 4, Hit.Element);
		}
		Source->Strike(Each, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

void AGloamMoonsAround::Finish(UGloamSpellCaster* Source)
{
	if (Plan.FlyOut <= 0.f)
	{
		return;
	}
	for (const FVector& Spot : Spots)
	{
		FGloamDartPlan Dart;
		Dart.From = Spot;
		Dart.Direction = (Spot - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		Dart.Speed = 1100.f;
		Dart.Range = 800.f;
		Dart.Width = 26.f;
		Dart.Pierce = 1000;
		Dart.Mesh = TEXT("SM_FxOrreryBall");
		Dart.Hit.Amount = Plan.FlyOut;
		Dart.Hit.Element = Plan.Hit.Element;
		Source->LaunchDart(Dart);
	}
}

bool UGloamBreathingOrbit::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who || Caster->IsEcho())
	{
		return false;                                          // an echo has nothing to work on
	}
	Drop();
	FGloamPathMoonPlan Plan;
	Fill(Plan);
	Plan.FlyOut = Plan.Way.Third > 0.f ? Caster->PowerDamage(2.f, Plan.Hit.Element) : 0.f;      // as at the end of the old skill
	if (AGloamMoonsAround* Made = GloamKitLib::Spawn<AGloamMoonsAround>(Who->GetWorld(), Feet()))
	{
		Caster->Remember(Made);
		Made->Assemble(Caster, Plan);
		Moons = Made;
		Greet(Made, Plan.Way.Wide * Plan.Area);
	}
	return true;
}

bool UGloamBreathingOrbit::Press()
{
	AGloamMoonsAround* Set = ::Cast<AGloamMoonsAround>(Moons.Get());
	if (!Set)
	{
		return false;
	}
	Set->Breathe();
	return true;
}

// ---------------------------------------------------------------- Appointed Moons

AGloamCreature* AGloamMoonsOnFoes::Appoint(UGloamSpellCaster* Source, int32 Index) const
{
	TArray<AGloamCreature*> Found;
	Source->Gather(GetActorLocation(), Plan.Way.Reach * Plan.Length, Found);
	AGloamCreature* Best = nullptr;
	double Least = TNumericLimits<double>::Max();
	for (AGloamCreature* Each : Found)
	{
		int32 Others = 0;
		for (int32 Other = 0; Other < Posts.Num(); ++Other)
		{
			Others += Other != Index && Posts[Other].Foe.Get() == Each ? 1 : 0;
		}
		const AGloamFoe* Foe = ::Cast<AGloamFoe>(Each);
		if (Others >= 2 || (Foe && !Foe->IsAwake()) || !Source->CanSee(GetActorLocation(), Each))
		{
			continue;
		}
		// A foe without a moon first, strong ones before small ones, near ones before far ones.
		const double Score = FVector::Dist2D(Each->GetActorLocation(), GetActorLocation()) + 5000.0 * Others - (GloamKitLib::IsCommon(Each) ? 0.0 : 600.0);
		if (Score < Least)
		{
			Least = Score;
			Best = Each;
		}
	}
	return Best;
}

void AGloamMoonsOnFoes::Turn(UGloamSpellCaster* Source, float DeltaTime)
{
	Posts.SetNum(Spots.Num());
	Angle = FMath::Fmod(Angle + 260.f * DeltaTime, 360.f);
	const FVector Home = GetActorLocation();
	for (int32 Index = 0; Index < Posts.Num(); ++Index)
	{
		FPost& Post = Posts[Index];
		Post.Beat -= DeltaTime;
		AGloamCreature* Foe = Post.Foe.Get();
		if (Foe && !Foe->IsUp())
		{
			Foe = nullptr;
		}
		if (Foe && FVector::Dist2D(Foe->GetActorLocation(), Home) > Plan.Way.Reach * Plan.Length * 1.3f)
		{
			Foe = nullptr;                                     // left behind, not fallen
			Post.Foe.Reset();
			Post.bHad = false;
		}
		if (!Foe && Post.bHad)
		{
			Post.bHad = false;
			Post.Foe.Reset();
			if (Plan.Way.Third > 0.f)
			{
				const FVector At = Post.LastAt;
				const float Reach = Plan.Way.Radius * Plan.Area;
				FGloamHit Hit = Plan.Hit;
				Hit.Amount *= Plan.Way.Third;
				if (UGloamFx* Fx = UGloamFx::Get(this))
				{
					Fx->Burst(UGloamSpellCaster::Raised(At), Reach, Hit.Element, 0.9f);
					Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(At), FVector::UpVector, 18, 420.f, 1.f, 1.f, GloamWizardPathsLocal::MoonGold);
					Fx->Cue(EGloamCue::MarkBurst, At, 1.1f);
				}
				Source->StrikeCircle(At, Reach, Hit);
				if (IsActorBeingDestroyed() || !Posts.IsValidIndex(Index))
				{
					return;
				}
			}
		}
		if (!Foe && Post.Beat <= 0.f)
		{
			Foe = Appoint(Source, Index);
			Post.Beat = Foe ? 0.f : 0.2f;                      // looks again in a moment
			Post.Foe = Foe;
			Post.bHad = Foe != nullptr;
		}

		const float Own = Angle + 360.f * Index / Posts.Num();
		const FVector Goal = Foe ? GloamKitLib::FeetOf(Foe) + GloamWizardPathsLocal::Around(Own) * (GloamKitLib::RadiusOf(Foe) + 42.0)
			: Home + GloamWizardPathsLocal::Around(Own) * 125.0;
		Spots[Index] = FMath::VInterpConstantTo(Spots[Index], Goal, DeltaTime, Plan.Way.Speed);
		if (!Foe)
		{
			continue;
		}
		Post.LastAt = GloamKitLib::FeetOf(Foe);
		if (Post.Beat > 0.f || FVector::Dist2D(Spots[Index], Post.LastAt) > GloamKitLib::RadiusOf(Foe) + 110.f)
		{
			continue;
		}
		Post.Beat = Plan.Way.Every;
		bool bSecond = false;
		for (int32 Other = 0; Other < Index; ++Other)
		{
			bSecond |= Posts[Other].Foe.Get() == Foe;
		}
		Foe->Weaken(Plan.Way.Bonus, Plan.Way.Every + 0.3f);
		FGloamHit Hit = Plan.Hit;
		Hit.Amount *= Plan.Way.Main * (bSecond ? Plan.Way.Side : 1.f);
		Hit.Origin = Spots[Index];
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Sparks(UGloamSpellCaster::Raised(Spots[Index]), FVector::UpVector, 3, Hit.Element);
		}
		Source->Strike(Foe, Hit);
		if (IsActorBeingDestroyed())
		{
			return;
		}
	}
}

bool UGloamAppointedMoons::GoOff(const FGloamSpellNumbers& Numbers, int32 Rank)
{
	AGloamWizard* Who = Hero();
	if (!Who || Caster->IsEcho())
	{
		return false;
	}
	Drop();
	FGloamPathMoonPlan Plan;
	Fill(Plan);
	if (AGloamMoonsOnFoes* Made = GloamKitLib::Spawn<AGloamMoonsOnFoes>(Who->GetWorld(), Feet()))
	{
		Caster->Remember(Made);
		Made->Assemble(Caster, Plan);
		Moons = Made;
		Greet(Made, 200.f);
	}
	return true;
}
