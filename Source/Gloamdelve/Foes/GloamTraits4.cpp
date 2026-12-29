#include "Foes/GloamTraits4.h"

#include "GloamAssets.h"
#include "GloamBrain.h"
#include "GloamFoe.h"
#include "GloamFoeTools.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamTraits.h"
#include "GloamWizard.h"
#include "Foes/GloamFoeHand.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace GloamTraits4Local
{
	using namespace GloamFair;
	using namespace GloamTraits4;
	static_assert(SnareWarning >= Needs(OutOfCircle(SnareRadius)), "Snaring: 120 to walk, 0.74 of 1.0 s");
	static_assert(SnareAside < SnareRadius * 2.f, "Snaring: the rings touch, so that sideways is the wrong way and forwards or back the right one");
	static_assert(SwapWarning >= Needs(OutOfCircle(SwapRadius)), "Changeling: 130 to walk, 0.76 of 1.0 s");
	static_assert(EchoLeast >= Needs(OutOfCircle(EchoRadius)), "Resounding: 150 to walk, 0.80 of 1.0 s");
	static_assert(StoneRing * StoneTurn * UE_PI / 180.f < WalkSpeed, "Ringed: whoever walks along with the stones is not caught up by them");

	void Drop(TObjectPtr<UStaticMeshComponent>& Part)
	{
		if (Part) { Part->DestroyComponent(); }
		Part = nullptr;
	}
}

// ---------------------------------------------------------------- Rules

float GloamTraits4::HomeShare(bool bInside) { return bInside ? HomeInside : HomeOutside; }

float GloamTraits4::BackShare(const FVector& Body, const FVector& Facing, const FVector& Blow)
{
	const FVector Gap(Blow.X - Body.X, Blow.Y - Body.Y, 0.0);
	return (Gap | FVector(Facing.X, Facing.Y, 0.0)) < 0.0 ? HollowBack : HollowFront;
}

float GloamTraits4::MoonShare(bool bLight) { return bLight ? MoonBright : MoonDull; }

float GloamTraits4::EchoSeconds(float Reach, bool bLine)
{
	const float Way = bLine ? GloamFair::OutOfLine(Reach) : GloamFair::OutOfCircle(Reach);
	return FMath::Max(EchoLeast, GloamFair::Needs(Way) + 0.05f);
}

float GloamTraits4::MournBlow(int32 Flames) { return 1.f + MournGain * FMath::Clamp(Flames, 0, MournMost); }

bool GloamTraits4::StoneTouches(const FVector& Body, float Ring, float Turn, const FVector& Hero, float HeroRadius)
{
	for (int32 i = 0; i < Stones; ++i)
	{
		const FVector At = FVector(Body.X, Body.Y, 0.0) + GloamFoeTools::Way(Turn + i * 360.f / Stones) * Ring;
		if (FVector::DistSquared2D(At, Hero) < FMath::Square(static_cast<double>(StoneHalf + HeroRadius))) { return true; }
	}
	return false;
}

bool GloamTraits4::MaySuitBoss(EGloamTrait Trait)
{
	switch (Trait)
	{
	case EGloamTrait::Twinned:
	case EGloamTrait::Shrouded:
	case EGloamTrait::Chained:
	case EGloamTrait::Volatile:
	case EGloamTrait::Homebound:
	case EGloamTrait::Hollowbacked:
	case EGloamTrait::Moonlit:
	case EGloamTrait::Resounding:
	case EGloamTrait::Mourning:
	case EGloamTrait::Changeling:
		return false;
	default:
		return true;
	}
}

// ---------------------------------------------------------------- In the world

float UGloamTraits::FilterFour(const FGloamHit& Hit, float Amount, const AActor* Causer)
{
	using namespace GloamTraits4;
	const AGloamFoe* Me = Foe.Get();
	if (!Me || Amount <= 0.f) { return Amount; }
	if (Has(EGloamTrait::Homebound) && bHomeLit) { Amount *= HomeShare(FVector::DistSquared2D(Me->GetActorLocation(), HomeAt) < FMath::Square(static_cast<double>(HomeRadius))); }
	if (Has(EGloamTrait::Moonlit)) { Amount *= MoonShare(bMoonUp); }
	if (Has(EGloamTrait::Hollowbacked) && Hit.bStatus)          // burning has no direction
	{
		const FVector From = Causer && FVector::DistSquared2D(Hit.Origin, Me->GetActorLocation()) < 1.0 ? Causer->GetActorLocation() : Hit.Origin;
		const float Share = BackShare(Me->GetActorLocation(), Me->GetActorForwardVector(), From);
		Amount *= Share;
		if (UGloamFx* Fx = UGloamFx::Get(Me))
		{
			if (Share > 1.f) { Fx->Motes(EGloamMote::Glint, Me->GetActorLocation() + FVector(0.0, 0.0, 20.0), -Me->GetActorForwardVector(), 8, 260.f, 0.6f, 1.2f, TraitColour(EGloamTrait::Hollowbacked)); }
			else { Fx->Cue(EGloamCue::GuardHit, Me->GetActorLocation(), 0.8f); }
		}
	}
	return Amount;
}

void UGloamTraits::TickFour(float DeltaTime)
{
	const AGloamFoe* Me = Foe.Get();
	if (!Me || !Me->IsUp() || !Me->IsAwake()) { return; }
	const bool bHeld = Me->IsUnaware() || Me->IsBuried();        // what is announced lands all the same
	if (Has(EGloamTrait::Homebound)) { TickHome(DeltaTime); }
	if (Has(EGloamTrait::Hollowbacked)) { TickHollow(); }
	if (Has(EGloamTrait::Moonlit)) { TickMoon(DeltaTime); }
	if (Has(EGloamTrait::Snaring)) { TickSnare(DeltaTime, bHeld); }
	if (Has(EGloamTrait::Resounding)) { TickEcho(DeltaTime); }
	if (Has(EGloamTrait::Mourning)) { TickFlames(DeltaTime); }
	if (Has(EGloamTrait::Changeling)) { TickSwap(DeltaTime, bHeld); }
	if (Has(EGloamTrait::Ringed)) { TickStones(DeltaTime, bHeld); }
}

void UGloamTraits::TickHome(float DeltaTime)
{
	using namespace GloamTraits4;
	AGloamFoe* Me = Foe.Get();
	UGloamFx* Fx = UGloamFx::Get(Me);
	const bool bInside = bHomeLit && FVector::DistSquared2D(Me->GetActorLocation(), HomeAt) < FMath::Square(static_cast<double>(HomeRadius));
	HomeAway = bInside ? 0.f : HomeAway + DeltaTime;
	if (bHomeLit && HomeAway < HomePatience) { return; }
	if (bHomeLit && Me->IsBuried()) { return; }
	// It takes the lamp up and puts it down where it stands now.
	if (HomePool != 0 && Fx) { Fx->EndPool(HomePool); }
	HomeAt = Me->Feet();
	HomeAway = 0.f;
	bHomeLit = true;
	if (!HomeLamp) { HomeLamp = GloamFolk4::Loose(*Me, TEXT("SM_WizLantern")); }
	if (HomeLamp)
	{
		HomeLamp->SetWorldLocation(HomeAt + FVector(0.0, 0.0, 62.0));        // it hangs in the air, pivot at its handle
		HomeLamp->SetVisibility(true);
	}
	if (Fx)
	{
		HomePool = Fx->Pool(HomeAt, HomeRadius, 3600.f, EGloamElement::Force);
		Fx->Ring(HomeAt, HomeRadius, 0.5f, EGloamElement::Force);
		Fx->Cue(EGloamCue::LampLit, HomeAt, 0.8f);
	}
}

void UGloamTraits::TickHollow()
{
	AGloamFoe* Me = Foe.Get();
	if (!BackLight)
	{
		BackLight = GloamFolk4::Loose(*Me, TEXT("SM_WarmMote"));
		if (!BackLight) { return; }
		const FVector Drawn = BackLight->GetRelativeScale3D();
		BackLight->SetUsingAbsoluteLocation(false);
		BackLight->SetUsingAbsoluteRotation(false);
		BackLight->SetRelativeLocation(FVector(-Me->GetSimpleCollisionRadius() - 6.0, 0.0, Me->GetSimpleCollisionHalfHeight() * 0.3));
		BackLight->SetWorldScale3D(Drawn * 1.6);
	}
	BackLight->SetVisibility(!Me->IsBuried() && !Me->bGlass);
}

void UGloamTraits::TickMoon(float DeltaTime)
{
	using namespace GloamTraits4;
	AGloamFoe* Me = Foe.Get();
	const float Before = MoonLeft;
	MoonLeft -= DeltaTime;
	const FLinearColor Colour = TraitColour(EGloamTrait::Moonlit);
	UGloamFx* Fx = UGloamFx::Get(Me);
	if (!bMoonUp && Before > 0.6f && MoonLeft <= 0.6f)
	{
		Me->ShowGlow(Colour, 1.2f);                     // it begins to dawn
		if (Fx) { Fx->Motes(EGloamMote::Star, Me->GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 8, 120.f, 0.8f, 1.1f, Colour); }
	}
	if (MoonLeft > 0.f) { return; }
	MoonLeft = MoonSeconds;
	bMoonUp = !bMoonUp;
	Me->ShowGlow(Colour, bMoonUp ? 3.6f : 0.12f);
	if (!Fx) { return; }
	Fx->Cue(bMoonUp ? EGloamCue::WispChime : EGloamCue::GutterOut, Me->GetActorLocation(), bMoonUp ? 1.4f : 1.2f);
	if (bMoonUp) { Fx->Ring(Me->Feet(), Me->GetSimpleCollisionRadius() + 80.f, 0.5f, EGloamElement::Force); }
}

void UGloamTraits::TickSnare(float DeltaTime, bool bHeld)
{
	using namespace GloamTraits4;
	AGloamFoe* Me = Foe.Get();
	AGloamWizard* Hero = Me->GetHeroUp();
	UGloamFx* Fx = UGloamFx::Get(Me);
	bool bAny = false;
	for (FGloamOwnMark& Each : Snares)
	{
		if (!Each.IsOn()) { continue; }
		bAny = true;
		if (!Each.Step(DeltaTime, this)) { continue; }
		if (Fx)
		{
			Fx->Motes(EGloamMote::Leaf, Each.At + FVector(0.0, 0.0, 6.0), FVector::UpVector, 12, 240.f, 0.6f, 1.2f, TraitColour(EGloamTrait::Snaring));
			Fx->Cue(EGloamCue::SnareSnap, Each.At, 1.f);
		}
		const float Taken = Me->StrikeCircle(Each.At, SnareRadius, Me->MakeHit(0.15f, EGloamElement::Force), false);
		if (Taken > 0.f && Hero) { GloamHeroBonds::Slow(*Hero, SnareSlow, SnareSeconds); }
	}
	if (bAny) { return; }
	SnareLeft -= DeltaTime;
	if (SnareLeft > 0.f || bHeld || !Hero) { return; }
	if (FVector::DistSquared2D(Hero->GetActorLocation(), Me->GetActorLocation()) > FMath::Square(static_cast<double>(SnareReach)) || !Me->SeesPoint(Hero->GetActorLocation())) { return; }
	SnareLeft = SnareEvery - SnareWarning;
	const FVector There = Me->FeetOf(Hero);
	const FVector Way = Me->FacingTo(There);
	const FVector Side(-Way.Y, Way.X, 0.0);
	const float Aside[] = { 0.f, SnareAside, -SnareAside };
	for (int32 i = 0; i < 3; ++i) { Snares[i].Circle(*Me, There + Side * Aside[i], SnareRadius, SnareWarning); }
	if (Fx) { Fx->Cue(EGloamCue::SnareSet, There, 0.9f); }
}

void UGloamTraits::Struck(const FVector& From, const FVector& To, float Reach, bool bLine, const FGloamHit& Hit)
{
	using namespace GloamTraits4;
	const AGloamFoe* Me = Foe.Get();
	bEchoOwed = false;                                  // this blow has a place of its own
	if (bEchoNow || !Me || !Me->IsUp() || !Me->IsAwake() || !Has(EGloamTrait::Resounding) || Echoes.Num() >= EchoMost) { return; }
	FEcho& Made = Echoes.AddDefaulted_GetRef();
	Made.From = From;
	Made.To = To;
	Made.Reach = Reach;
	Made.bLine = bLine;
	Made.Hit = Hit;
	Made.Hit.Amount *= EchoShare;
	if (bLine) { Made.Mark.Line(*Me, From, To, Reach * 2.f, EchoSeconds(Reach, true)); }
	else { Made.Mark.Circle(*Me, From, Reach, EchoSeconds(Reach, false)); }
}

void UGloamTraits::TickEcho(float DeltaTime)
{
	using namespace GloamTraits4;
	AGloamFoe* Me = Foe.Get();
	UGloamFx* Fx = UGloamFx::Get(Me);
	for (int32 i = Echoes.Num() - 1; i >= 0; --i)
	{
		if (!Echoes[i].Mark.Step(DeltaTime, this)) { continue; }
		const FEcho Now = Echoes[i];                    // a copy: the blow may end the foe, and with it the list
		Echoes.RemoveAt(i);
		const FVector Middle = (Now.From + Now.To) * 0.5;
		if (Fx)
		{
			if (Now.bLine) { Fx->Beam(Now.From + FVector(0.0, 0.0, 20.0), Now.To + FVector(0.0, 0.0, 20.0), Now.Reach, 0.25f, Now.Hit.Element); }
			else { Fx->Ring(Now.From, Now.Reach, 0.25f, Now.Hit.Element); }
			Fx->Cue(EGloamCue::Bell, Middle, 0.7f);
		}
		bEchoNow = true;
		if (Now.bLine) { Me->StrikeLine(Now.From, Now.To, Now.Reach, Now.Hit); }
		else { Me->StrikeCircle(Now.From, Now.Reach, Now.Hit); }
		bEchoNow = false;
		if (!Me->IsUp() || Echoes.Num() < i) { return; }
	}
	// A rush or a leap strikes with the body and has no mark that could sound again: the floor under its feet does.
	const AGloamBrain* Brain = Me->GetBrain();
	const bool bStrikes = Brain && Brain->GetMind() == EGloamMind::Strike;
	if (bStrikes && !bWasStriking) { bEchoOwed = true; }
	if (!bStrikes && bWasStriking && bEchoOwed && Brain && Brain->GetMind() == EGloamMind::Recover)
	{
		const FVector Here = Me->Feet();
		Struck(Here, Here, EchoRadius, false, Me->MakeHit(0.8f, EGloamElement::Force, 200.f));
	}
	bWasStriking = bStrikes;
}

// AGloamFoe::Fall calls this for everybody. Whoever mourns nearby takes a flame.
void UGloamTraits::Mourn(const AGloamFoe& Fallen)
{
	using namespace GloamTraits4;
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Fallen);
	if (!Mode || Fallen.GetSpawn().bNoRewards) { return; }      // what was only called up is not missed
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Me = Entry.Get();
		UGloamTraits* Mine = Me && Me != &Fallen && Me->IsUp() && Me->IsAwake() ? Me->TraitPart.Get() : nullptr;
		if (!Mine || !Mine->Has(EGloamTrait::Mourning) || Mine->Flames >= MournMost) { continue; }
		if (FVector::DistSquared2D(Me->GetActorLocation(), Fallen.GetActorLocation()) > FMath::Square(static_cast<double>(MournReach))) { continue; }
		Me->BaseHit *= MournBlow(Mine->Flames + 1) / MournBlow(Mine->Flames);
		++Mine->Flames;
		Me->Heal(Me->GetMaxHealth() * MournHeal);
		if (UStaticMeshComponent* Flame = GloamFolk4::Loose(*Me, TEXT("SM_WaxFlame"), TEXT("SM_WarmMote"))) { Mine->FlameParts.Add(Flame); }
		if (UGloamFx* Fx = UGloamFx::Get(Me))
		{
			Fx->Beam(Fallen.GetActorLocation(), Me->GetActorLocation(), 10.f, 0.5f, EGloamElement::Ember);
			Fx->Motes(EGloamMote::Ember, Me->GetActorLocation() + FVector(0.0, 0.0, 60.0), FVector::UpVector, 14, 160.f, 0.7f, 1.2f);
			Fx->Cue(EGloamCue::LampLit, Me->GetActorLocation(), 0.6f + 0.1f * Mine->Flames);
		}
	}
}

void UGloamTraits::TickFlames(float DeltaTime)
{
	const AGloamFoe* Me = Foe.Get();
	FlameTurn = FMath::Fmod(FlameTurn + 70.f * DeltaTime, 360.f);
	const FVector Over = Me->GetActorLocation() + FVector(0.0, 0.0, Me->GetSimpleCollisionHalfHeight() + 34.0);
	const bool bShown = !Me->IsBuried();
	for (int32 i = 0; i < FlameParts.Num(); ++i)
	{
		UStaticMeshComponent* Flame = FlameParts[i];
		if (!Flame) { continue; }
		Flame->SetVisibility(bShown);
		if (bShown) { Flame->SetWorldLocation(Over + GloamFoeTools::Way(FlameTurn + i * 360.f / FlameParts.Num()) * 34.0); }
	}
}

void UGloamTraits::TickSwap(float DeltaTime, bool bHeld)
{
	using namespace GloamTraits4;
	AGloamFoe* Me = Foe.Get();
	AGloamWizard* Hero = Me->GetHeroUp();
	UGloamFx* Fx = UGloamFx::Get(Me);
	if (SwapHis.IsOn())
	{
		SwapMine.Step(DeltaTime, this);
		if (!SwapHis.Step(DeltaTime, this)) { return; }
		SwapMine.Cancel(Me);
		if (Me->IsBuried() || !Me->CanAct()) { return; }
		const FVector Mine = Me->GetActorLocation();
		const FVector His = SwapHis.At;
		const bool bCaught = Hero && FVector::DistSquared2D(Hero->GetActorLocation(), His) < FMath::Square(static_cast<double>(SwapRadius - GloamFair::CircleEdge + GloamFair::HeroRadius));
		if (Fx)
		{
			Fx->Motes(EGloamMote::Smoke, Mine, FVector::UpVector, 16, 200.f, 1.f, 1.6f, TraitColour(EGloamTrait::Changeling));
			Fx->Motes(EGloamMote::Smoke, His + FVector(0.0, 0.0, 60.0), FVector::UpVector, 16, 200.f, 1.f, 1.6f, TraitColour(EGloamTrait::Changeling));
			Fx->Cue(EGloamCue::Flicker, His, 0.7f);
		}
		if (bCaught)
		{
			const FVector HeroWas = Hero->GetActorLocation();
			Hero->SetActorLocation(FVector(Mine.X, Mine.Y, HeroWas.Z), false, nullptr, ETeleportType::TeleportPhysics);
			Me->SetActorLocation(FVector(HeroWas.X, HeroWas.Y, Mine.Z), false, nullptr, ETeleportType::TeleportPhysics);
			Me->StrikeOne(Hero, Me->MakeHit(0.3f, EGloamElement::Volt));
			return;
		}
		// Nobody there to change with: it arrives alone and does not know where it is.
		Me->SetActorLocation(FVector(His.X, His.Y, Mine.Z), false, nullptr, ETeleportType::TeleportPhysics);
		Me->Stagger(SwapDizzy, true);
		return;
	}
	SwapLeft -= DeltaTime;
	if (SwapLeft > 0.f || bHeld || !Hero || !Me->CanAct() || FGloamFoeHand::IsBusy(*Me)) { return; }
	const AGloamGameMode* Mode = AGloamGameMode::Get(Me);
	const FVector There = Me->FeetOf(Hero);
	if (FVector::DistSquared2D(There, Me->GetActorLocation()) > FMath::Square(static_cast<double>(SwapReach)) || !Me->SeesPoint(Hero->GetActorLocation()) || (Mode && !Mode->IsWalkable(There))) { return; }
	SwapLeft = SwapEvery - SwapWarning;
	SwapMine.Circle(*Me, Me->Feet(), SwapRadius, SwapWarning);
	SwapHis.Circle(*Me, There, SwapRadius, SwapWarning);
	if (Fx) { Fx->Cue(EGloamCue::HazardWarn, There, 1.4f); }
}

void UGloamTraits::TickStones(float DeltaTime, bool bHeld)
{
	using namespace GloamTraits4;
	AGloamFoe* Me = Foe.Get();
	if (StoneParts.Num() == 0)
	{
		for (int32 i = 0; i < Stones; ++i) { StoneParts.Add(GloamFolk4::Loose(*Me, TEXT("SM_Digger_Stone"), TEXT("SM_FxLodestar"))); }
	}
	StoneRest = FMath::Max(StoneRest - DeltaTime, 0.f);
	const AGloamBrain* Brain = Me->GetBrain();
	const bool bLieStill = Brain && Brain->GetMind() == EGloamMind::Stagger;
	if (!bLieStill) { StoneAngle = FMath::Fmod(StoneAngle + StoneTurn * DeltaTime, 360.f); }
	const float Ring = FMath::Max(StoneRing, Me->GetSimpleCollisionRadius() + 130.f);
	const FVector Here = Me->Feet();
	StoneFall = FMath::FInterpTo(StoneFall, bLieStill ? 0.f : 1.f, DeltaTime, 9.f);
	for (int32 i = 0; i < StoneParts.Num(); ++i)
	{
		UStaticMeshComponent* Each = StoneParts[i];
		if (!Each) { continue; }
		Each->SetVisibility(!bHeld);
		if (bHeld) { continue; }
		const FVector At = Here + GloamFoeTools::Way(StoneAngle + i * 360.f / Stones) * Ring + FVector(0.0, 0.0, FMath::Lerp(22.f, 74.f, StoneFall));
		Each->SetWorldLocationAndRotation(At, FRotator(StoneAngle * 2.f, StoneAngle + i * 90.f, 0.f));
	}
	AGloamWizard* Hero = Me->GetHeroUp();
	if (bHeld || bLieStill || StoneRest > 0.f || !Hero || !StoneTouches(Here, Ring, StoneAngle, Me->FeetOf(Hero), Hero->GetSimpleCollisionRadius())) { return; }
	StoneRest = 0.8f;
	Me->StrikeOne(Hero, Me->MakeHit(StoneShare, EGloamElement::Force, 160.f));
	if (UGloamFx* Fx = UGloamFx::Get(Me)) { Fx->Cue(EGloamCue::GuardHit, Hero->GetActorLocation(), 0.7f); }
}

void UGloamTraits::EndFour(bool bForGood)
{
	const AGloamFoe* Me = Foe.Get();
	UGloamFx* Fx = UGloamFx::Get(this);
	for (FGloamOwnMark& Each : Snares) { Each.Cancel(this); }
	for (FEcho& Each : Echoes) { Each.Mark.Cancel(this); }
	Echoes.Reset();
	SwapMine.Cancel(this);
	SwapHis.Cancel(this);
	bEchoOwed = false;
	bWasStriking = false;
	if (HomePool != 0 && Fx) { Fx->EndPool(HomePool); }
	HomePool = 0;
	bHomeLit = false;                                   // awake again it puts its lamp down where it lies
	if (HomeLamp) { HomeLamp->SetVisibility(false); }
	for (const TObjectPtr<UStaticMeshComponent>& Each : StoneParts) { if (Each) { Each->SetVisibility(false); } }
	if (!bForGood) { return; }
	if (Me && !Me->IsActorBeingDestroyed())
	{
		GloamTraits4Local::Drop(HomeLamp);
		GloamTraits4Local::Drop(BackLight);
		for (TObjectPtr<UStaticMeshComponent>& Each : StoneParts) { GloamTraits4Local::Drop(Each); }
		for (TObjectPtr<UStaticMeshComponent>& Each : FlameParts) { GloamTraits4Local::Drop(Each); }
	}
	StoneParts.Reset();
	FlameParts.Reset();
}
