#include "GloamTraits.h"

#include "GloamBrain.h"
#include "GloamFoe.h"
#include "GloamFoeShot.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Foes/GloamTraits4.h"
#include "Hero/GloamGuard.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace GloamTraitsLocal
{
	constexpr float TideRadius = 350.f;
	constexpr float TideEvery = 5.f;
	constexpr float TideWarning = 1.15f;        // has its own clock: Overwound does not hurry it
	constexpr int32 PlateHitCount = 8;
	constexpr float PlateSeconds = 10.f;
	constexpr float WindSeconds = 8.f;
	constexpr float ShroudReach = 500.f;
	constexpr float PullEvery = 6.f;
	constexpr float PullSeconds = 1.f;
	constexpr float PullReach = 900.f;
	constexpr float PullSpeed = 170.f;          // the hero walks faster than this
	constexpr float BroodEvery = 8.f;
	constexpr int32 BroodMost = 6;

	constexpr float MirrorEvery = 6.f;
	constexpr float MirrorSeconds = 1.5f;
	constexpr float MirrorWarning = 0.5f;       // it brightens this long before it turns the first shot
	constexpr float ThrownSpeed = 640.f;        // from at least 300 away: half a second to step aside
	constexpr float BurstRadius = 260.f;
	constexpr float BurstSeconds = 1.2f;
	constexpr float ChainHalfWidth = 26.f;
	constexpr float ChainReach = 1000.f;        // drawn out further than this it tears
	constexpr float ChainWarmth = 1.f;
	constexpr float ChainEvery = 0.7f;

	static_assert(GloamCount<EGloamTrait>() == 21, "Give the new trait a color and its rule");
	// The ring starts at the foe, and nobody stands inside a foe: the two bodies are 60 of the way already.
	static_assert(TideWarning >= GloamFair::Needs(GloamFair::OutOfCircle(TideRadius) - 60.f), "Tidebound: 300 to walk, 1.10 of 1.15 s");
	static_assert(GloamFair::Leaves(GloamFair::OutOfCircle(BurstRadius), BurstSeconds), "Volatile: 270 of 500");
	static_assert(GloamFair::Leaves(16.f + GloamFair::HeroRadius, 300.f / ThrownSpeed), "Mirrored: 48 of 134");
}

UGloamTraits::UGloamTraits()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
}

FLinearColor UGloamTraits::TraitColour(EGloamTrait Trait)
{
	switch (Trait)
	{
	case EGloamTrait::Kindled:   return FLinearColor(1.00f, 0.42f, 0.10f);
	case EGloamTrait::Tidebound: return FLinearColor(0.10f, 0.50f, 0.90f);
	case EGloamTrait::Livewired: return FLinearColor(0.70f, 0.52f, 1.00f);
	case EGloamTrait::Plated:    return FLinearColor(0.62f, 0.70f, 0.78f);
	case EGloamTrait::Twinned:   return FLinearColor(0.25f, 0.85f, 0.45f);
	case EGloamTrait::Overwound: return FLinearColor(1.00f, 0.82f, 0.25f);
	case EGloamTrait::Siphoning: return FLinearColor(0.60f, 0.05f, 0.42f);
	case EGloamTrait::Shrouded:  return FLinearColor(0.45f, 0.60f, 0.72f);
	case EGloamTrait::Magnetic:  return FLinearColor(0.95f, 0.28f, 0.62f);
	case EGloamTrait::Brooding:  return FLinearColor(0.72f, 0.62f, 0.38f);
	case EGloamTrait::Mirrored:  return FLinearColor(0.72f, 0.90f, 1.00f);
	case EGloamTrait::Volatile:  return FLinearColor(1.00f, 0.14f, 0.04f);
	case EGloamTrait::Chained:   return FLinearColor(0.95f, 0.55f, 0.08f);
	case EGloamTrait::Homebound:    return FLinearColor(1.00f, 0.90f, 0.55f);
	case EGloamTrait::Hollowbacked: return FLinearColor(0.38f, 0.22f, 0.12f);
	case EGloamTrait::Moonlit:      return FLinearColor(0.86f, 0.88f, 1.00f);
	case EGloamTrait::Snaring:      return FLinearColor(0.35f, 0.62f, 0.12f);
	case EGloamTrait::Resounding:   return FLinearColor(0.20f, 0.78f, 0.82f);
	case EGloamTrait::Mourning:     return FLinearColor(0.30f, 0.18f, 0.55f);
	case EGloamTrait::Changeling:   return FLinearColor(0.62f, 1.00f, 0.30f);
	case EGloamTrait::Ringed:       return FLinearColor(0.88f, 0.70f, 0.62f);
	default:                     return FLinearColor::White;
	}
}

void UGloamTraits::Begin(AGloamFoe* InFoe, const TArray<EGloamTrait>& InTraits)
{
	Foe = InFoe;
	Traits = InTraits;
	if (!InFoe) { return; }
	LastEmber = InFoe->GetActorLocation();
	if (Has(EGloamTrait::Livewired)) { InFoe->OnHurt.AddUObject(this, &UGloamTraits::AfterHurt); }
	ShowPlates();
}

void UGloamTraits::ShowPlates()
{
	AGloamFoe* Me = Foe.Get();
	if (!Me || Traits.Num() == 0) { return; }
	const bool bPlated = Has(EGloamTrait::Plated);
	const bool bUp = bPlated && PlateRest <= 0.f;
	// The glow is the first trait's colour. Plates make it brighter, so it is plain when they are down.
	Me->ShowGlow(TraitColour(Traits[0]), bPlated ? (bUp ? 1.2f : 0.35f) : 0.8f);
}

float UGloamTraits::Pace() const { return Has(EGloamTrait::Overwound) ? 1.35f : 1.f; }

void UGloamTraits::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(DeltaTime, TickType, ThisTick);
	TickFour(DeltaTime);
	const AGloamFoe* Me = Foe.Get();
	if (!Me || !Me->IsUp() || !Me->IsAwake() || Me->IsBuried()) { return; }

	SparkRest = FMath::Max(SparkRest - DeltaTime, 0.f);
	if (PlateRest > 0.f)
	{
		PlateRest -= DeltaTime;
		if (PlateRest <= 0.f)
		{
			PlateHits = 0;
			ShowPlates();
		}
	}
	if (Has(EGloamTrait::Kindled)) { TickKindled(DeltaTime); }
	if (Has(EGloamTrait::Tidebound)) { TickTide(DeltaTime); }
	if (Has(EGloamTrait::Overwound)) { TickOverwound(DeltaTime); }
	if (Has(EGloamTrait::Shrouded)) { TickShroud(DeltaTime); }
	if (Has(EGloamTrait::Magnetic)) { TickMagnet(DeltaTime); }
	if (Has(EGloamTrait::Brooding)) { TickBrood(DeltaTime); }
	if (Has(EGloamTrait::Mirrored)) { TickMirror(DeltaTime); }
	if (Has(EGloamTrait::Chained)) { TickChain(DeltaTime); }
}

// Dull, then a short brightening, then a second and a half in which everything thrown comes back.
void UGloamTraits::TickMirror(float DeltaTime)
{
	using namespace GloamTraitsLocal;
	AGloamFoe* Me = Foe.Get();
	ThrowRest = FMath::Max(ThrowRest - DeltaTime, 0.f);
	const FLinearColor Bright = TraitColour(EGloamTrait::Mirrored);
	if (MirrorLeft > 0.f)
	{
		const float Before = MirrorLeft;
		MirrorLeft -= DeltaTime;
		if (FMath::FloorToInt32(Before * 6.f) != FMath::FloorToInt32(MirrorLeft * 6.f))
		{
			if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->Motes(EGloamMote::Glint, Me->GetActorLocation() + FVector(0.0, 0.0, 30.0), FVector::UpVector, 8, 200.f, 1.f, 1.3f, Bright); }
		}
		if (MirrorLeft <= 0.f)
		{
			MirrorLeft = 0.f;
			MirrorClock = MirrorEvery - MirrorSeconds;
			ShowPlates();
		}
		return;
	}
	const float Before = MirrorClock;
	MirrorClock -= DeltaTime;
	if (Before > MirrorWarning && MirrorClock <= MirrorWarning)
	{
		Me->ShowGlow(Bright, 1.4f);
		if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->Cue(EGloamCue::GuardUp, Me->GetActorLocation(), 1.3f); }
	}
	if (MirrorClock > 0.f) { return; }
	MirrorLeft = MirrorSeconds;
	Me->ShowGlow(Bright, 4.f);
	if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->Ring(Me->Feet(), Me->GetSimpleCollisionRadius() + 70.f, 0.4f, EGloamElement::Force); }
}

// The nearest fellow with the same trait, else any other elite.
AGloamFoe* UGloamTraits::FindMate() const
{
	AGloamFoe* Me = Foe.Get();
	const AGloamGameMode* Mode = AGloamGameMode::Get(Me);
	if (!Me || !Mode) { return nullptr; }
	AGloamFoe* Best = nullptr;
	double BestFar = FMath::Square(static_cast<double>(GloamTraitsLocal::ChainReach) * 0.9);
	bool bBestSame = false;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Other = Entry.Get();
		if (!Other || Other == Me || !Other->IsUp() || !Other->IsAwake() || !Other->IsElite() || Other->IsBuried()) { continue; }
		const UGloamTraits* Theirs = Other->TraitPart;
		const bool bSame = Theirs && Theirs->Has(EGloamTrait::Chained);
		if (bSame && Theirs->Mate.IsValid()) { continue; }          // taken
		const double Far = FVector::DistSquared2D(Me->GetActorLocation(), Other->GetActorLocation());
		if (Far > FMath::Square(static_cast<double>(GloamTraitsLocal::ChainReach) * 0.9) || (bBestSame && !bSame)) { continue; }
		if (Far < BestFar || (bSame && !bBestSame))
		{
			Best = Other;
			BestFar = Far;
			bBestSame = bSame;
		}
	}
	if (Best) { return Best; }
	// The plain one it once called is no elite, and still belongs to it when the chain has torn.
	AGloamFoe* Own = OwnMate.Get();
	const bool bNear = Own && FVector::DistSquared2D(Me->GetActorLocation(), Own->GetActorLocation()) < FMath::Square(GloamTraitsLocal::ChainReach * 0.9f);
	return bNear && Own->IsUp() && Own->IsAwake() ? Own : nullptr;
}

void UGloamTraits::TickChain(float DeltaTime)
{
	using namespace GloamTraitsLocal;
	AGloamFoe* Me = Foe.Get();
	if (Me->IsBoss()) { return; }
	UGloamFx* Fx = UGloamFx::Get(Me);
	AGloamFoe* Other = Mate.Get();
	if (Other && !Other->IsUp())
	{
		// The one left over drags a loose end and is out of step for a moment.
		LetGo();
		Me->Stagger(1.f);
		MateLook = 1.5f;
		return;
	}
	if (!Other)
	{
		if (bChainShown) { LetGo(); }
		MateLook -= DeltaTime;
		if (MateLook > 0.f) { return; }
		MateLook = 0.5f;
		Other = FindMate();
		if (!Other && MatesHad == 0)
		{
			// Alone from the start: it has somebody on the other end of the chain, just not here yet.
			const FVector Side = Me->GetActorRightVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::RightVector);
			Other = Me->Summon(Me->GetKind(), Me->Feet() + Side * (Me->GetSimpleCollisionRadius() * 2.f + 90.f), 1.6f);
			OwnMate = Other;
		}
		if (!Other)
		{
			++MatesHad;                         // none to be had; wait for another chained one
			return;
		}
		++MatesHad;
		Mate = Other;
		if (UGloamTraits* Theirs = Other->TraitPart)
		{
			if (Theirs->Has(EGloamTrait::Chained))
			{
				Theirs->Mate = Me;              // this end carries the line, the other only knows of it
				++Theirs->MatesHad;
				Theirs->ChainHandle = 0;
			}
		}
		ChainWarm = ChainWarmth;
		if (Fx)
		{
			ChainHandle = Fx->Chain(Me->GetRootComponent(), Other->GetRootComponent(), EGloamElement::Ember);
			bChainShown = true;
			Fx->Cue(EGloamCue::HazardWarn, Me->GetActorLocation(), 1.2f);
		}
		return;
	}
	// Both ends know each other; the one that shows the line does the burning.
	if (!bChainShown) { return; }
	if (!Other->IsAwake() || FVector::DistSquared2D(Me->GetActorLocation(), Other->GetActorLocation()) > FMath::Square(ChainReach))
	{
		// It lay down, or they ran too far apart: the bond ends while both live, and either may tie a new one.
		LetGo();
		MateLook = 0.5f;
		return;
	}
	ChainWarm = FMath::Max(ChainWarm - DeltaTime, 0.f);
	ChainRest = FMath::Max(ChainRest - DeltaTime, 0.f);
	if (ChainWarm > 0.f || ChainRest > 0.f || Other->IsBuried()) { return; }
	AGloamWizard* Hero = Me->GetHeroUp();
	if (!Hero) { return; }
	const FVector A = Me->Feet();
	const FVector B = Other->Feet();
	const FVector There = Me->FeetOf(Hero);
	const FVector Nearest = FMath::ClosestPointOnSegment(There, A, B);
	if (FVector::DistSquared2D(Nearest, There) > FMath::Square(ChainHalfWidth) || !Me->SeesPoint(B)) { return; }
	ChainRest = ChainEvery;
	FGloamHit Hit = Me->MakeHit(0.4f, EGloamElement::Ember);
	Hit.Origin = Nearest;
	Me->StrikeOne(Hero, Hit);
	if (Fx) { Fx->Motes(EGloamMote::Ember, Nearest + FVector(0.0, 0.0, 70.0), FVector::UpVector, 12, 260.f, 0.8f); }
}

bool UGloamTraits::MaySuitBoss(EGloamTrait Trait) { return GloamTraits4::MaySuitBoss(Trait); }

void UGloamTraits::LetGo()
{
	EndFour(false);
	if (bChainShown)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->EndPool(ChainHandle); }
		bChainShown = false;
	}
	if (AGloamFoe* Other = Mate.Get())
	{
		// The bond ends on both sides, whichever of them carried the line.
		UGloamTraits* Theirs = Other->TraitPart;
		if (Theirs && Theirs->Mate == Foe)
		{
			if (Theirs->bChainShown)
			{
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->EndPool(Theirs->ChainHandle); }
				Theirs->bChainShown = false;
			}
			Theirs->Mate.Reset();
			Theirs->MateLook = 1.5f;
		}
	}
	Mate.Reset();
}

void UGloamTraits::EndPlay(const EEndPlayReason::Type Reason)
{
	if (TideMark)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CancelWarning(TideMark); }
		TideMark = 0;
	}
	LetGo();
	EndFour(true);
	if (bBurstWarned)
	{
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CancelWarning(BurstWarning); }
		bBurstWarned = false;
	}
	Super::EndPlay(Reason);
}

void UGloamTraits::Burst()
{
	AGloamFoe* Me = Foe.Get();
	bBurstWarned = false;
	if (!Me) { return; }
	if (UGloamFx* Fx = UGloamFx::Get(Me))
	{
		Fx->Burst(BurstAt + FVector(0.0, 0.0, 40.0), GloamTraitsLocal::BurstRadius, EGloamElement::Ember, 1.3f);
		Fx->Motes(EGloamMote::Ember, BurstAt + FVector(0.0, 0.0, 30.0), FVector::UpVector, 40, 520.f, 0.9f, 1.4f);
		Fx->Scar(BurstAt, GloamTraitsLocal::BurstRadius * 0.7f, EGloamElement::Ember);
		Fx->Cue(EGloamCue::MouseBurst, BurstAt, 0.6f);
	}
	Me->StrikeCircle(BurstAt, GloamTraitsLocal::BurstRadius, Me->MakeHit(1.2f, EGloamElement::Ember, 460.f));
}

void UGloamTraits::TickShroud(float DeltaTime)
{
	AGloamFoe* Me = Foe.Get();
	const AGloamWizard* Hero = Me->GetHeroUp();
	const AGloamBrain* Brain = Me->GetBrain();
	const bool bNear = Hero && FVector::DistSquared2D(Hero->GetActorLocation(), Me->GetActorLocation()) < FMath::Square(GloamTraitsLocal::ShroudReach);
	if (bNear || (Brain && Brain->IsAttacking())) { ShownLeft = 1.2f; }
	ShownLeft -= DeltaTime;
	const bool bHide = ShownLeft <= 0.f;
	if (bHide == Me->bGlass) { return; }
	Me->ShowGlass(bHide);
	if (!bHide) { ShowPlates(); }
	if (UGloamFx* Fx = UGloamFx::Get(Me))
	{
		Fx->Motes(EGloamMote::Smoke, Me->GetActorLocation(), FVector::UpVector, 8, 60.f, 1.f, 1.2f, FLinearColor(0.4f, 0.5f, 0.6f));
	}
}

void UGloamTraits::TickMagnet(float DeltaTime)
{
	AGloamFoe* Me = Foe.Get();
	AGloamWizard* Hero = Me->GetHeroUp();
	if (!Hero) { return; }
	const FVector In = Me->Feet() - Me->FeetOf(Hero);
	const float Far = static_cast<float>(In.Size2D());
	if (PullLeft <= 0.f)
	{
		PullClock -= DeltaTime;
		if (PullClock > 0.f || Far > GloamTraitsLocal::PullReach || !Me->SeesPoint(Hero->GetActorLocation())) { return; }
		PullClock = GloamTraitsLocal::PullEvery - GloamTraitsLocal::PullSeconds;
		PullLeft = GloamTraitsLocal::PullSeconds;
		if (UGloamFx* Fx = UGloamFx::Get(Me))
		{
			Fx->Ring(Me->Feet(), 260.f, 0.6f, EGloamElement::Volt);
			Fx->Cue(EGloamCue::FoeWindup, Me->GetActorLocation(), 0.6f);
		}
	}
	const float Before = PullLeft;
	PullLeft -= DeltaTime;
	if (Far > 130.f)
	{
		const float Ease = FMath::Sin(FMath::Clamp(PullLeft / GloamTraitsLocal::PullSeconds, 0.f, 1.f) * UE_PI);
		Me->Glide(Hero, In.GetSafeNormal2D() * GloamTraitsLocal::PullSpeed * Ease * FMath::Min(DeltaTime, 0.05f), true);
	}
	if (FMath::FloorToInt32(Before * 8.f) != FMath::FloorToInt32(PullLeft * 8.f))
	{
		if (UGloamFx* Fx = UGloamFx::Get(Me))
		{
			Fx->Motes(EGloamMote::Glint, Me->FeetOf(Hero) + FVector(0.0, 0.0, 60.0), In.GetSafeNormal2D(), 5, 420.f, 0.25f, 1.f, TraitColour(EGloamTrait::Magnetic));
		}
	}
}

void UGloamTraits::TickBrood(float DeltaTime)
{
	BroodLeft -= DeltaTime;
	if (BroodLeft > 0.f) { return; }
	BroodLeft = GloamTraitsLocal::BroodEvery;
	AGloamFoe* Me = Foe.Get();
	Brood.RemoveAll([](const TWeakObjectPtr<AGloamFoe>& Entry) { return !Entry.IsValid() || !Entry->IsUp(); });
	const int32 Count = FMath::Min(2, GloamTraitsLocal::BroodMost - Brood.Num());
	if (Count <= 0) { return; }
	const FVector Back = -Me->GetActorForwardVector();
	UGloamFx* Fx = UGloamFx::Get(Me);
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector At = Me->Feet() + Back.RotateAngleAxis(i == 0 ? 35.f : -35.f, FVector::UpVector) * (Me->GetSimpleCollisionRadius() + 55.f);
		if (AGloamFoe* Hatched = Me->Summon(EGloamFoeKind::Siltling, At, 0.4f)) { Brood.Add(Hatched); }
		if (Fx) { Fx->Motes(EGloamMote::Splash, At + FVector(0.0, 0.0, 20.0), FVector::UpVector, 14, 220.f, 0.8f, 1.f, FLinearColor(0.45f, 0.4f, 0.28f)); }
	}
	Me->Say(EGloamVoice::Alert);
}

void UGloamTraits::TickKindled(float DeltaTime)
{
	EmberLeft -= DeltaTime;
	AGloamFoe* Me = Foe.Get();
	const FVector Here = Me->Feet();
	if (EmberLeft > 0.f || FVector::DistSquared2D(Here, LastEmber) < FMath::Square(70.f)) { return; }
	EmberLeft = 0.4f;
	const float Radius = FMath::Max(75.f, Me->GetSimpleCollisionRadius() + 25.f);
	AGloamFoePatch::Lay(Me, LastEmber, Radius, 3.f, Me->MakeHit(0.25f, EGloamElement::Ember));
	LastEmber = Here;
}

void UGloamTraits::TickTide(float DeltaTime)
{
	AGloamFoe* Me = Foe.Get();
	if (RingLeft > 0.f)
	{
		RingLeft -= DeltaTime;
		if (TideMark)
		{
			if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->SyncWarning(TideMark, RingLeft); }
			if (RingLeft <= 0.f) { TideMark = 0; }
		}
		if (RingLeft > 0.f) { return; }
		if (UGloamFx* Fx = UGloamFx::Get(Me))
		{
			Fx->Ring(RingAt, GloamTraitsLocal::TideRadius, 0.35f, EGloamElement::Brine);
			Fx->Cue(EGloamCue::FoeStrike, RingAt, 0.9f);
		}
		Me->StrikeCircle(RingAt, GloamTraitsLocal::TideRadius, Me->MakeHit(0.6f, EGloamElement::Brine));
		return;
	}
	TideLeft -= DeltaTime;
	if (TideLeft > 0.f) { return; }
	TideLeft = GloamTraitsLocal::TideEvery - GloamTraitsLocal::TideWarning;
	RingLeft = GloamTraitsLocal::TideWarning;
	RingAt = Me->Feet();
	// Not one of the foe's own warnings: a stagger ends an attack, but not this ring.
	if (UGloamFx* Fx = UGloamFx::Get(Me))
	{
		TideMark = GloamGuard::OwnMark(*Me, Fx->WarnCircle(RingAt, GloamTraitsLocal::TideRadius, GloamTraitsLocal::TideWarning));
		Fx->Cue(EGloamCue::FoeWindup, RingAt, 0.9f);
	}
}

void UGloamTraits::TickOverwound(float DeltaTime)
{
	WindLeft -= DeltaTime;
	if (WindLeft > 0.f) { return; }
	AGloamFoe* Me = Foe.Get();
	const AGloamBrain* Brain = Me->GetBrain();
	if (Brain && Brain->IsAttacking()) { return; }          // finish the blow, then run down
	WindLeft = GloamTraitsLocal::WindSeconds + 1.5f;
	Me->Stagger(1.5f, true);
}

float UGloamTraits::Filter(const FGloamHit& Hit, float Amount, const AActor* Causer)
{
	if (MirrorLeft <= 0.f) { Amount = FilterFour(Hit, Amount, Causer); }
	if (MirrorLeft > 0.f)
	{
		AGloamFoe* Mirror = Foe.Get();
		if (Mirror && Mirror->IsThrown(Hit, Causer))
		{
			if (ThrowRest <= 0.f)
			{
				ThrowRest = 0.3f;               // a volley comes back as one
				const FVector Back = (Causer->GetActorLocation() - Mirror->GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, Mirror->GetActorForwardVector());
				FGloamShotPlan Plan;
				Plan.Direction = Back;
				Plan.From = Mirror->Feet() + Back * (Mirror->GetSimpleCollisionRadius() + 10.f);
				Plan.Speed = GloamTraitsLocal::ThrownSpeed;
				Plan.Radius = 16.f;
				Plan.Seconds = 2.2f;
				Plan.Size = 1.3f;
				Plan.Hit = Mirror->MakeHit(0.6f, Hit.Element);
				AGloamFoeShot::Throw(Mirror, Plan);
				if (UGloamFx* Fx = UGloamFx::Get(Mirror))
				{
					Fx->Sparks(Mirror->GetActorLocation() + Back * 40.f, Back, 8, Hit.Element);
					Fx->Cue(EGloamCue::GuardHit, Mirror->GetActorLocation(), 1.5f);
				}
			}
			return -1.f;
		}
	}
	if (!Has(EGloamTrait::Plated) || PlateRest > 0.f || Amount <= 0.f) { return Amount; }
	AGloamFoe* Me = Foe.Get();
	if (Hit.bStatus && ++PlateHits >= GloamTraitsLocal::PlateHitCount)
	{
		PlateRest = GloamTraitsLocal::PlateSeconds;
		ShowPlates();
		if (Me)
		{
			if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->Sparks(Me->GetActorLocation(), FVector::UpVector, 14, EGloamElement::Force); }
			Me->Stagger(2.f);
		}
	}
	return Amount * 0.4f;
}

void UGloamTraits::AfterHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit)
{
	AGloamFoe* Me = Foe.Get();
	if (!Me || SparkRest > 0.f) { return; }
	SparkRest = 1.f;
	const float Turn = Me->Dice.FRandRange(0.f, 90.f);
	for (int32 i = 0; i < 4; ++i)
	{
		FGloamShotPlan Plan;
		Plan.Direction = FVector::ForwardVector.RotateAngleAxis(Turn + i * 90.f, FVector::UpVector);
		Plan.From = Me->Feet() + Plan.Direction * Me->GetSimpleCollisionRadius();
		Plan.Speed = 290.f;
		Plan.Radius = 14.f;
		Plan.Seconds = 2.6f;
		Plan.Size = 1.6f;
		Plan.MeshName = TEXT("SM_FxShard");
		Plan.Hit = Me->MakeHit(0.5f, EGloamElement::Volt);
		AGloamFoeShot::Throw(Me, Plan);
	}
}

void UGloamTraits::Dealt(float Amount)
{
	AGloamFoe* Me = Foe.Get();
	if (!Me || !Has(EGloamTrait::Siphoning) || !Me->IsUp()) { return; }
	Me->Heal(Amount * 3.f);
	if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->Sparks(Me->GetActorLocation(), FVector::UpVector, 5, EGloamElement::Force); }
}

void UGloamTraits::FoeFell()
{
	AGloamFoe* Me = Foe.Get();
	if (AGloamFoe* Other = Mate.Get()) { Other->Stagger(1.f); }     // the one left over drags a loose end
	LetGo();
	EndFour(true);
	MirrorLeft = 0.f;
	if (!Me || Me->IsBoss()) { return; }
	if (Has(EGloamTrait::Volatile))
	{
		BurstAt = Me->Feet();
		if (UGloamFx* Fx = UGloamFx::Get(Me))
		{
			BurstWarning = Fx->WarnCircle(BurstAt, GloamTraitsLocal::BurstRadius, GloamTraitsLocal::BurstSeconds);
			bBurstWarned = true;
			Fx->Cue(EGloamCue::HazardWarn, BurstAt, 0.8f);
		}
		FTimerHandle Fuse;
		Me->GetWorldTimerManager().SetTimer(Fuse, this, &UGloamTraits::Burst, GloamTraitsLocal::BurstSeconds, false);
	}
	if (!Has(EGloamTrait::Twinned)) { return; }
	// SpawnFoe multiplies the shares of tide, omens and event in again, so take them out here. Health and damage have their own.
	const AGloamGameMode* Mode = AGloamGameMode::Get(Me);
	CopyHealth = Me->GetMaxHealth() * 0.35f / FMath::Max(Me->EventHealthShare(), 0.01f);
	CopyDamage = Me->GetSpawn().DamageScale / FMath::Max(Mode ? Mode->FoeDamageShare() : 1.f, 0.01f);
	// A moment later: whoever dealt the blow may still be walking the list of foes.
	FTimerHandle Handle;
	Me->GetWorldTimerManager().SetTimer(Handle, this, &UGloamTraits::Split, 0.25f, false);
}

void UGloamTraits::Split()
{
	AGloamFoe* Me = Foe.Get();
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Me || !Mode) { return; }
	const float Plain = FMath::Max(Me->Row.Health * GloamRules::FoeHealthScale(Me->GetSpawn().Floor), 1.f);
	const FVector Here = Me->Feet();
	const FVector Side = Me->GetActorRightVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::RightVector);
	for (const float Way : { -1.f, 1.f })
	{
		FGloamFoeSpawn Copy;
		Copy.Kind = Me->GetKind();
		Copy.Floor = Me->GetSpawn().Floor;
		Copy.Location = Mode->ClampToFloor(Here, Here + Side * Way * 70.f);
		Copy.HealthScale = CopyHealth / Plain;
		Copy.DamageScale = CopyDamage;
		Copy.bAwake = true;
		Copy.bNoRewards = true;
		Mode->SpawnFoe(Copy);
	}
}
