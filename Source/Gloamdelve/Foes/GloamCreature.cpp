#include "GloamCreature.h"
#include "Hero/GloamCrossHand.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameMode.h"
#include "GloamPuppet.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamWild.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamLifeHand.h"
#include "Hero/GloamLens.h"
#include "Hero/GloamMachine.h"
#include "Hero/GloamWickPaths.h"
#include "Rules/GloamFindSounds.h"
#include "Rules/GloamDiscoveries.h"
#include "World/GloamDailyDive.h"
#include "World/GloamTell.h"
#include "World/GloamCityStreets.h"
#include "World/GloamDebris.h"
#include "World/GloamFloorState.h"
#include "World/GloamGround.h"
#include "World/GloamSunkRules.h"
#include "World/GloamPlants.h"
#include "World/GloamRegions.h"
#include "World/GloamWaters.h"
#include "World/GloamSky.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Templates/UnrealTemplate.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "GloamRules.h"
#include "Misc/AutomationTest.h"
#endif

namespace GloamCreatureLocal
{
	constexpr float ScorchSeconds = 3.f;
	constexpr float ScorchShare = 0.4f;
	constexpr float ScorchEvery = 0.5f;
	constexpr float ChillSeconds = 2.5f;
	constexpr float JoltSeconds = 3.f;
	constexpr float JoltScale = 1.12f;
	constexpr float PushFade = 0.18f;       // seconds; a push travels about speed x this
	constexpr float SightHeight = 75.f;     // over the 60 cm rim of the well; every other wall blocks at full height
	constexpr float ColumnHeight = 300.f;   // queries reach this far above and below the floor
	constexpr float SideEvery = 0.35f;      // seconds between looks for the hero's companions
	constexpr float BossRootShare = 0.34f;

	// Above 2^24 HP a float cannot always express Health - 1. Remember the
	// intended result separately from the damage used for feedback and credit.
	float ProtectedDamage(float Health, float Amount, bool& bLeaveOne)
	{
		if (Amount <= 0.f || Health - Amount >= 1.f) { return Amount; }
		bLeaveOne = true;
		return FMath::Max(Health - 1.f, 0.f);
	}

	float RemainingHealth(float Health, float Damage, bool bLeaveOne)
	{
		return bLeaveOne ? FMath::Min(1.f, Health) : FMath::Max(Health - Damage, 0.f);
	}

	// A wide blow can land on forty foes in one frame. A few hit sounds say as much as forty.
	bool MayCue(const UWorld* World)
	{
		static TWeakObjectPtr<const UWorld> LastWorld;
		static double LastTime = 0.0;
		const double Now = World->GetRealTimeSeconds();
		if (LastWorld.Get() == World && Now - LastTime < 0.03) { return false; }
		LastWorld = World;
		LastTime = Now;
		return true;
	}
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLeaveOneHealthTest, "Gloamdelve.Combat.LeaveOneHealth",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamLeaveOneHealthTest::RunTest(const FString&)
{
	using namespace GloamCreatureLocal;
	bool bLeaveOne = false;
	const auto Protected = [&bLeaveOne](float Health, float Amount)
	{
		const TGuardValue<bool> Scope(bLeaveOne, false);
		const float Damage = ProtectedDamage(Health, Amount, bLeaveOne);
		return RemainingHealth(Health, Damage, bLeaveOne);
	};
	TestEqual(TEXT("Ordinary hit still chips health"), Protected(20.f, 3.f), 17.f);
	TestEqual(TEXT("Protecting a sliver does not heal it"), Protected(.75f, 10.f), .75f);
	TestEqual(TEXT("A hit crossing the last point stops there"), Protected(20.f, 19.5f), 1.f);
	TestEqual(TEXT("Rounding the damage down cannot leave two"), Protected(16777218.f, 16777218.f), 1.f);
	TestEqual(TEXT("A genuine two-point remainder survives"), Protected(16777218.f, 16777216.f), 2.f);
	{
		const TGuardValue<bool> Outer(bLeaveOne, true);
		TestEqual(TEXT("Nested hit starts unprotected"), Protected(20.f, 2.f), 18.f);
		TestTrue(TEXT("Outer protection remains active"), bLeaveOne);
	}
	for (const int32 Floor : { 320, 360 })
	{
		FGloamHeroSave Hero;
		Hero.CurrentFloor = Hero.Level = Floor;
		const float Health = GloamRules::BuildSheet(Hero, {}).MaxHealth;
		TestTrue(TEXT("This depth exceeds single-point precision"), Health > 33554432.f);
		TestEqual(TEXT("Protected lethal hit"), Protected(Health, Health), 1.f);
		TestEqual(TEXT("Protected overkill"), Protected(Health, 2.f * Health), 1.f);
		TestEqual(TEXT("Protection does not leak to a later hit"), RemainingHealth(Health, Health, bLeaveOne), 0.f);
	}
	return true;
}
#endif

AGloamCreature::AGloamCreature(const FObjectInitializer& Init)
	: Super(Init)
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->CanCharacterStepUpOn = ECB_No;
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// Bodies are made of separate meshes on the puppet, so the engine's skeletal mesh stays empty.
	if (USkeletalMeshComponent* Unused = GetMesh())
	{
		Unused->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Unused->PrimaryComponentTick.bStartWithTickEnabled = false;
	}

	Puppet = CreateDefaultSubobject<UGloamPuppet>(TEXT("Puppet"));
	Puppet->SetupAttachment(Capsule);
	Puppet->SetRelativeLocation(FVector(0.f, 0.f, -Capsule->GetUnscaledCapsuleHalfHeight()));
}

void AGloamCreature::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (bFallen) { return; }
	TickPush(DeltaTime);
	TickStatus(DeltaTime);
}

float AGloamCreature::SpeedFactor() const
{
	if (RootLeft > 0.f) { return 0.f; }
	return (ChillLeft > 0.f ? 1.f - ChillShare : 1.f) * GloamRegions::Pace(*this) * GloamState::Pace(*this) * GloamCityFoes::Pace(*this) * GloamWaters::Pace(*this);       // the Sleeper's breath, a clock tower's stroke
}

void AGloamCreature::Root(float Seconds)
{
	if (bFallen || Seconds <= 0.f) { return; }
	const AGloamFoe* Foe = Cast<AGloamFoe>(this);
	RootLeft = FMath::Max(RootLeft, Foe && Foe->IsBoss() ? Seconds * GloamCreatureLocal::BossRootShare : Seconds);
	// Only its own legs are held: an anchor or a wave can still carry it.
	if (UCharacterMovementComponent* Walk = GetCharacterMovement()) { Walk->StopMovementImmediately(); }
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		const FVector At = GetActorLocation();
		Fx->Motes(EGloamMote::Leaf, FVector(At.X, At.Y, 12.0), FVector::UpVector, 8, 130.f, 0.9f, 1.f, FLinearColor(0.12f, 0.45f, 0.32f));
	}
}

void AGloamCreature::Weaken(float Share, float Seconds)
{
	if (bFallen || Share <= 0.f || Seconds <= 0.f) { return; }
	// The stronger weakness counts while both would last; a weaker one never shortens it.
	WeakShare = WeakLeft > 0.f ? FMath::Max(WeakShare, FMath::Min(Share, 0.9f)) : FMath::Min(Share, 0.9f);
	WeakLeft = FMath::Max(WeakLeft, Seconds);
}

float AGloamCreature::LeaveOneHealth(float Amount)
{
	return GloamCreatureLocal::ProtectedDamage(Health, Amount, bLeaveOneHealth);
}

float AGloamCreature::TakeHit(FGloamHit Hit, AActor* Causer)
{
	UWorld* World = GetWorld();
	if (bFallen || !World || IsActorBeingDestroyed()) { return 0.f; }

	// A hit of zero is allowed: it carries only its status and push.
	const float Raw = FMath::IsFinite(Hit.Amount) ? FMath::Max(Hit.Amount, 0.f) : 0.f;
	// Only an accepted, direct strike from a friendly creature can spend the
	// primer. A poison tick, environmental hazard or immune hit cannot steal it.
	const auto* Attacker = ::Cast<AGloamCreature>(Causer);
	const bool FriendlyHit = Hit.bStatus && Raw>0.f && Team==EGloamTeam::Foe && Attacker && Attacker->GetTeam()==EGloamTeam::Hero;
	const GloamElements::FCombo* Pair = FriendlyHit?Primer.Preview(Hit.Element):nullptr;
	// Bad Chemistry doubles the reaction bonus, never the base hit.
	const float Bonus = (ExposedLeft>0.f?1.12f:1.f)*(Pair?1.f+GloamDiscoveries::Extra(*Pair,UGloamDailyDive::ReactionScale(this)):1.f);
	if (FriendlyHit)
	{
		if (Hit.Element==EGloamElement::Earth) { Hit.StaggerExtra+=4.f; }
		if (Hit.Element==EGloamElement::Wind && FMath::IsNearlyZero(Hit.PushSpeed)) { Hit.PushSpeed=87.f; }
		if (Pair)
		{
			using K=GloamElements::EEffect;
			if (Pair->Effect==K::Scatter) { Hit.PushSpeed=FMath::Max(Hit.PushSpeed,345.f); }
			if (Pair->Effect==K::Draw) { Hit.PushSpeed=FMath::Min(Hit.PushSpeed,-380.f); Hit.Origin=Attacker->GetActorLocation(); }
			if (Pair->Effect==K::Stun) { Hit.bStagger=true; Hit.StaggerExtra+=9.f; }
		}
	}
	Hit.Amount = (JoltLeft>0.f ? Raw*GloamCreatureLocal::JoltScale : Raw)*Bonus*GloamState::Hurt(*this,Hit.Element)*GloamRegions::Softened(*this)*GloamSides::Softened(*this,Causer);
	// Reflections and reactions can nest another hit on this same actor.
	const TGuardValue<bool> Protection(bLeaveOneHealth, false);
	const float Final = FilterHit(Hit, Causer);
	if (bFallen || Final < 0.f || (Raw > 0.f && Final <= 0.f)) { return 0.f; }

	const float Before = Health;
	Health = GloamCreatureLocal::RemainingHealth(Health, Final, bLeaveOneHealth);
	GloamSides::Harmed(*this, HarmTaken, Before - Health, Causer);
	if (Hit.bStatus)
	{
		ApplyStatus(Hit,Raw,Causer);
		if (Hit.bAlsoScorch && Hit.Element != EGloamElement::Ember)
		{
			// An extra status on a landed hit, never a second primer, hit or reward.
			FGloamHit Heat;
			Heat.Element = EGloamElement::Ember;
			ApplyStatus(Heat,Raw,Causer);
		}
		if (FriendlyHit && Final>0.f)
		{
			Primer.Commit(Hit.Element,Pair!=nullptr);
#if !UE_BUILD_SHIPPING
			static const bool bShowHit=FParse::Param(FCommandLine::Get(),TEXT("GloamTraceElements"));
			if (bShowHit)
			{
				UE_LOG(LogGloam,Display,TEXT("ELEMENT landed %s addedHeat %d scorching %d"),
					*StaticEnum<EGloamElement>()->GetNameStringByValue(GloamIndex(Hit.Element)),Hit.bAlsoScorch,IsScorched());
			}
#endif
			if (Pair) { ApplyReaction(*Pair,Hit,Raw,Causer); }
		}
	}
	else { Pair=nullptr; }
	ApplyPush(Hit, Causer);

	if (Final > 0.f)
	{
		const FVector At = GetActorLocation();
		const float Top = GetSimpleCollisionHalfHeight();
		GloamImpact::Weigh(*this, Hit, Final);
		if (UGloamUi* Ui = UGloamUi::Get(this))
		{
			Ui->Number(At + FVector(0.f, 0.f, Top + 20.f), Final, Hit.bCrit, Hit.Element, Team==EGloamTeam::Hero, Pair?Pair->Name:nullptr);
		}
		// Ticks (bStatus false) stay quiet, or a burning crowd would flicker and rattle.
		if (Hit.bStatus)
		{
			HurtShown(Hit, Final);
			if (UGloamFx* Fx = UGloamFx::Get(this))
			{
				if (IsA<AGloamWizard>())
				{
					// The harder the deeper, and what takes a sixth of him has a sound of its own.
					const float Share = Final / FMath::Max(MaxHealth, 1.f);
					Fx->Cue(Share >= 0.16f ? EGloamCue::HeroHurtHard : EGloamCue::HeroHurt, At, FMath::Clamp(1.10f - Share, 0.85f, 1.10f));
				}
				else if (GloamCreatureLocal::MayCue(World))
				{
					// By what the body is made of; a friend who is struck must not sound like the hero.
					const AGloamFoe* Foe = ::Cast<AGloamFoe>(this);
					const EGloamCue Blow = Foe ? GloamFindSounds::BlowCue(Foe->GetKind()) : IsA<AGloamEngine>() ? EGloamCue::Hit : EGloamCue::HitFlesh;
					Fx->Cue(Blow, At, FMath::FRandRange(0.92f, 1.08f) * (Hit.bCrit ? 0.86f : 1.f));
					if (Hit.bCrit) { Fx->Cue(EGloamCue::Crit, At, FMath::FRandRange(0.94f, 1.06f)); }
				}
			}
		}
		OnHurt.Broadcast(this, Final, Hit);
	}
	UGloamWetGround::CreatureStruck(*this, Hit, Raw, Causer);      // trial: elements that react. A shock only begins here, it lands later
	GloamState::BlowLanded(this, GetActorLocation(), GetActorLocation(), 40.f, Hit);      // a spark that hits somebody who stands in oil

	if (!bFallen && Health <= 0.f) { Fall(Causer); }
	return Final;
}

void AGloamCreature::HurtShown(const FGloamHit& Hit, float Amount)
{
	if (!Puppet) { return; }
	Puppet->Flash();
	Puppet->Flinch(GetActorLocation() - Hit.Origin, FMath::Clamp(Amount / FMath::Max(MaxHealth, 1.f) * 4.f, 0.25f, 1.f));
}

const TArray<TWeakObjectPtr<AGloamCreature>>& AGloamCreature::HeroSide(UWorld* World)
{
	static TArray<TWeakObjectPtr<AGloamCreature>> Friends;
	static TWeakObjectPtr<UWorld> KnownWorld;
	static double KnownTime = 0.0;
	if (!World)
	{
		Friends.Reset();
		return Friends;
	}
	const double Now = World->GetTimeSeconds();
	if (KnownWorld.Get() == World && Now >= KnownTime && Now - KnownTime < GloamCreatureLocal::SideEvery) { return Friends; }
	KnownWorld = World;
	KnownTime = Now;
	Friends.Reset();
	for (TActorIterator<AGloamCreature> It(World); It; ++It)
	{
		if (It->GetTeam() == EGloamTeam::Hero && It->CanBeDamaged()) { Friends.Add(*It); }      // a companion that only stands about is nobody's prey
	}
	return Friends;
}

void AGloamCreature::ApplyStatus(const FGloamHit& Hit, float RawAmount, AActor* Causer)
{
	switch (Hit.Element)
	{
	case EGloamElement::Ember:
	{
		if (GloamSunk::Smothers(*this)) { break; }          // under water it takes two blows
		// Built on the amount before armour, because each tick passes through FilterHit again.
		const float Rate = RawAmount * GloamCreatureLocal::ScorchShare / GloamCreatureLocal::ScorchSeconds;
		if (Rate > 0.f && (ScorchLeft <= 0.f || Rate >= ScorchPerSecond))
		{
			if (ScorchLeft <= 0.f) { ScorchBeat = GloamCreatureLocal::ScorchEvery; }
			ScorchPerSecond = Rate;
			ScorchLeft = GloamCreatureLocal::ScorchSeconds;
			ScorchCauser = Causer;
		}
		break;
	}
	case EGloamElement::Brine:
		ChillLeft = FMath::Max(ChillLeft, GloamCreatureLocal::ChillSeconds);
		break;
	case EGloamElement::Volt:
		JoltLeft = FMath::Max(JoltLeft, GloamCreatureLocal::JoltSeconds);
		break;
	case EGloamElement::Frost:
		ChillFor(3.f);
		break;
	case EGloamElement::Venom:
		if (Poison.Add(Team==EGloamTeam::Hero ? RawAmount*.58f : RawAmount)) { PoisonCauser=Causer; }
		break;
	case EGloamElement::Shade:
		Weaken(.14f,2.f);
		break;
	case EGloamElement::Radiance:
		ExposeFor(2.5f);
		break;
	default:
		break;
	}
}

void AGloamCreature::ClearReactions()
{
	Primer={};
	Poison={};
	PoisonCauser.Reset();
	ExposedLeft=0.f;
}

void AGloamCreature::ApplyReaction(const GloamElements::FCombo& Pair,const FGloamHit& Hit,float Raw,AActor* Causer)
{
	if (Pair.A==EGloamElement::Ember && Pair.B==EGloamElement::Brine)
	{
		if (AGloamWizard* Dealer=Cast<AGloamWizard>(Causer)) { UGloamCrossHand::Steam(*Dealer,*this); }
	}
	using K=GloamElements::EEffect;
	switch (Pair.Effect)
	{
	case K::Stun: case K::Bind: Root(Pair.Duration); break;
	case K::Weaken: Weaken(.26f,Pair.Duration); break;
	case K::Expose: ExposeFor(Pair.Duration); break;
	case K::Slow: ChillFor(Pair.Duration); break;
	case K::Poison:
		if (Poison.Add(Raw)) { PoisonCauser=Causer; }
		break;
	case K::Burn:
		if (!GloamSunk::Smothers(*this))
		{
			if (ScorchLeft<=0.f) { ScorchBeat=GloamCreatureLocal::ScorchEvery; }
			ScorchLeft=FMath::Max(ScorchLeft,Pair.Duration);
			ScorchPerSecond=FMath::Max(ScorchPerSecond,Raw*.117f);
			ScorchCauser=Causer;
		}
		break;
	case K::WetShock: case K::Surge: JoltLeft=FMath::Max(JoltLeft,Pair.Duration); break;
	default: break;   // Push, stagger and direct damage were resolved with the original hit.
	}
	if (UGloamFx* Fx=UGloamFx::Get(this))
	{
		const FVector At=GetActorLocation();
		const auto Prior=Hit.Element==Pair.A?Pair.B:Pair.A;
		Fx->Motes(GloamElements::Secondary(Prior),At,FVector::UpVector,7,227.f,.82f,1.12f,GloamElementColour(Prior));
		if (Pair.A==EGloamElement::Ember && Pair.B==EGloamElement::Brine)
		{ Fx->Motes(EGloamMote::Steam,At,FVector::UpVector,6,146.f,.65f,1.24f); }
	}
	const AGloamFoe* Subject = Cast<AGloamFoe>(this);
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const bool bCounts = Subject && Mode && Mode->IsFloorReady() &&
		GloamDiscoveries::Eligible(Mode->GetFloorInfo(),Subject->GetSpawn().bNoRewards);
	if (bCounts) { GloamTell::Reaction(this,GloamDiscoveries::Event(Pair),GetActorLocation(),1); }
#if !UE_BUILD_SHIPPING
	static const bool bTrace=FParse::Param(FCommandLine::Get(),TEXT("GloamTraceElements"));
	if (bTrace) { UE_LOG(LogGloam,Display,TEXT("REACTION %s, +%.0f percent credit %d"),Pair.Name,GloamDiscoveries::Extra(Pair,UGloamDailyDive::ReactionScale(this))*100.f,bCounts); }
#endif
}

void AGloamCreature::ApplyPush(const FGloamHit& Hit, AActor* Causer)
{
	if (FMath::IsNearlyZero(Hit.PushSpeed)) { return; }

	const FVector Here = GetActorLocation();
	FVector Away = Here - Hit.Origin;
	Away.Z = 0.f;
	float Speed = Hit.PushSpeed;
	if (Speed < 0.f)
	{
		// A pull must not throw the victim past the point it is pulled to.
		const float Room = FMath::Max(static_cast<float>(Away.Size2D()) - 60.f, 0.f);
		Speed = -FMath::Min(-Speed, Room / GloamCreatureLocal::PushFade);
	}
	FVector Direction = Away.GetSafeNormal2D();
	if (Direction.IsZero() && Causer) { Direction = (Here - Causer->GetActorLocation()).GetSafeNormal2D(); }
	PushVelocity = Direction * (Speed > 0.f ? Speed * GloamSunk::PushShare(Here) : Speed);
}

void AGloamCreature::TickPush(float DeltaTime)
{
	if (PushVelocity.IsNearlyZero(20.f))
	{
		PushVelocity = FVector::ZeroVector;
		return;
	}
	UCharacterMovementComponent* Walk = GetCharacterMovement();
	if (!Walk || !Walk->UpdatedComponent) { return; }

	const FVector Delta = PushVelocity * FMath::Min(DeltaTime, 0.1f);
	FHitResult Block;
	Walk->SafeMoveUpdatedComponent(Delta, Walk->UpdatedComponent->GetComponentQuat(), true, Block);
	if (Block.IsValidBlockingHit())
	{
		if (GloamSky::PushedOver(*this, Block, PushVelocity)) { return; }
		static_cast<UMovementComponent*>(Walk)->SlideAlongSurface(Delta, 1.f - Block.Time, Block.Normal, Block, false);
	}
	PushVelocity *= FMath::Exp(-DeltaTime / GloamCreatureLocal::PushFade);
}

void AGloamCreature::TickStatus(float DeltaTime)
{
	ChillLeft = FMath::Max(ChillLeft - DeltaTime, 0.f);
	JoltLeft = FMath::Max(JoltLeft - DeltaTime, 0.f);
	RootLeft = FMath::Max(RootLeft - DeltaTime, 0.f);
	WeakLeft = FMath::Max(WeakLeft - DeltaTime, 0.f);
	ExposedLeft=FMath::Max(0.f,ExposedLeft-DeltaTime);
	Primer.Step(DeltaTime);
	if (const float TickDamage=Poison.Step(DeltaTime); TickDamage>0.f)
	{
		FGloamHit PoisonHit;
		PoisonHit.Amount=TickDamage;
		PoisonHit.Element=EGloamElement::Venom;
		PoisonHit.bStatus=false;
		PoisonHit.Origin=GetActorLocation();
		if (UGloamFx* Fx=UGloamFx::Get(this))
		{ Fx->Motes(EGloamMote::Spore,PoisonHit.Origin,FVector::UpVector,3,91.f,.61f,1.f,GloamElementColour(PoisonHit.Element)); }
		TakeHit(PoisonHit,PoisonCauser.Get());
		if (bFallen || IsActorBeingDestroyed()) { return; }
	}
	if (ScorchLeft <= 0.f) { return; }

	ScorchLeft -= DeltaTime;
	ScorchBeat -= DeltaTime;
	if (ScorchBeat <= 0.f || ScorchLeft <= 0.f)
	{
		FGloamHit Burn;
		Burn.Amount = ScorchPerSecond * GloamCreatureLocal::ScorchEvery;
		Burn.Element = EGloamElement::Ember;
		Burn.bStatus = false;
		Burn.Origin = GetActorLocation();
		ScorchBeat = GloamCreatureLocal::ScorchEvery;
		if (ScorchLeft <= 0.02f)
		{
			ScorchLeft = 0.f;
			ScorchPerSecond = 0.f;
		}
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Motes(EGloamMote::Ember, Burn.Origin, FVector::UpVector, 5, 120.f, 0.7f);
		}
		TakeHit(Burn, ScorchCauser.Get());      // last: it may end this creature
	}
}

void AGloamCreature::Heal(float Amount)
{
	if (bFallen || Amount <= 0.f) { return; }
	Health = FMath::Min(Health + Amount * GloamLifeWorld::HealShare(*this), MaxHealth);
}

void AGloamCreature::SetMaxHealth(float NewMax, bool bRefill)
{
	const float Fraction = HealthFraction();
	MaxHealth = FMath::Max(NewMax, 1.f);
	Health = bRefill ? MaxHealth : MaxHealth * Fraction;
}

void AGloamCreature::Fall(AActor* Causer)
{
	if (bFallen) { return; }
	bFallen = true;
	Health = 0.f;
	ClearReactions();
	ChillLeft = 0.f;
	ScorchLeft = 0.f;
	ScorchPerSecond = 0.f;
	JoltLeft = 0.f;
	RootLeft = 0.f;
	WeakLeft = 0.f;
	PushVelocity = FVector::ZeroVector;

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (UCharacterMovementComponent* Walk = GetCharacterMovement())
	{
		Walk->StopMovementImmediately();
		Walk->DisableMovement();                // or it would drop through the floor
	}
	if (Puppet) { Puppet->Play(EGloamPose::Fall, 0.6f); }
	OnFallen.Broadcast(this, Causer);
}

bool AGloamCreature::SightClear(const UWorld* World, const FVector& From, const FVector& To)
{
	if (!World) { return false; }
	const FVector A(From.X, From.Y, GloamCreatureLocal::SightHeight);
	const FVector B(To.X, To.Y, GloamCreatureLocal::SightHeight);
	if (FVector::DistSquared2D(A, B) < 1.f) { return true; }

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamSight), false);
	FHitResult Block;
	if (!World->LineTraceSingleByObjectType(Block, A, B, FCollisionObjectQueryParams(ECC_WorldStatic), Params)) { return true; }
	return Block.bStartPenetrating;             // began inside a prop: do not punish the caster for it
}

TArray<AGloamCreature*> AGloamCreature::HitCircle(UWorld* World, const FVector& Centre, float Radius, const FGloamHit& Hit,
	EGloamTeam VictimTeam, AActor* Causer, bool bNeedSight)
{
	TArray<AGloamCreature*> Struck;
	if (!World || Radius <= 0.f) { return Struck; }

	// An upright capsule covers every body height with the same reach on the floor.
	TArray<FOverlapResult> Found;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamCircle), false);
	World->OverlapMultiByObjectType(Found, FVector(Centre.X, Centre.Y, 0.f), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeCapsule(Radius, Radius + GloamCreatureLocal::ColumnHeight), Params);

	// Collect first. A hit can spawn or end creatures.
	for (const FOverlapResult& Result : Found)
	{
		AGloamCreature* Creature = Cast<AGloamCreature>(Result.GetActor());
		if (!Creature || !Creature->IsUp() || !GloamSides::IsStruck(*Creature, VictimTeam, Causer) || Struck.Contains(Creature)) { continue; }
		if (bNeedSight && !SightClear(World, Centre, Creature->GetActorLocation())) { continue; }
		Struck.Add(Creature);
	}
	for (int32 i = Struck.Num() - 1; i >= 0; --i)
	{
		if (Struck[i]->IsUp()) { Struck[i]->TakeHit(Hit, Causer); }
		else { Struck.RemoveAt(i); }
	}
	GloamDebris::BlowLanded(World, Centre, Centre, Radius, Hit);
	AGloamPlants::BlowLanded(World, Centre, Centre, Radius, Hit, GloamSides::IsHeroSide(Causer));
	GloamState::BlowLanded(World, Centre, Centre, Radius, Hit);
	// Blows of the hero's side break crates and urns as well.
	if (VictimTeam == EGloamTeam::Foe)
	{
		if (AGloamGameMode* Mode = AGloamGameMode::Get(World)) { Mode->SmashCircle(Centre, Radius, Causer); }
	}
	else if (Hit.bStatus && !UGloamWild::IsLivingActor(Causer)) { GloamGuard::BlowLanded(World, Centre, Centre, Radius, bNeedSight); GloamWickWorld::FoeStruck(Centre, Centre, Radius, Hit, Causer); }
	return Struck;
}

TArray<AGloamCreature*> AGloamCreature::HitLine(UWorld* World, const FVector& From, const FVector& To, float HalfWidth,
	const FGloamHit& Hit, EGloamTeam VictimTeam, AActor* Causer)
{
	TArray<AGloamCreature*> Struck;
	const FVector Along(To.X - From.X, To.Y - From.Y, 0.f);
	const float Length = Along.Size();
	if (!World || Length < 1.f || HalfWidth <= 0.f) { return Struck; }

	TArray<FOverlapResult> Found;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamLine), false);
	const FVector Middle(From.X + Along.X * 0.5f, From.Y + Along.Y * 0.5f, 0.f);
	World->OverlapMultiByObjectType(Found, Middle, Along.ToOrientationQuat(), FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(FVector(Length * 0.5f, HalfWidth, GloamCreatureLocal::ColumnHeight)), Params);

	const FVector Unit = Along / Length;
	for (const FOverlapResult& Result : Found)
	{
		AGloamCreature* Creature = Cast<AGloamCreature>(Result.GetActor());
		if (!Creature || !Creature->IsUp() || !GloamSides::IsStruck(*Creature, VictimTeam, Causer) || Struck.Contains(Creature)) { continue; }
		// Follow the line itself to the point beside the victim, so a wall across the line shelters it.
		const float Reach = FMath::Clamp(static_cast<float>((Creature->GetActorLocation() - From) | Unit), 0.f, Length);
		if (!SightClear(World, From, From + Unit * Reach)) { continue; }
		Struck.Add(Creature);
	}
	for (int32 i = Struck.Num() - 1; i >= 0; --i)
	{
		if (Struck[i]->IsUp()) { Struck[i]->TakeHit(Hit, Causer); }
		else { Struck.RemoveAt(i); }
	}
	GloamDebris::BlowLanded(World, From, To, HalfWidth, Hit);
	AGloamPlants::BlowLanded(World, From, To, HalfWidth, Hit, GloamSides::IsHeroSide(Causer));
	GloamState::BlowLanded(World, From, To, HalfWidth, Hit);
	if (VictimTeam == EGloamTeam::Foe)
	{
		if (AGloamGameMode* Mode = AGloamGameMode::Get(World)) { Mode->SmashLine(From, To, HalfWidth, Causer); }
	}
	else if (Hit.bStatus && !UGloamWild::IsLivingActor(Causer)) { GloamGuard::BlowLanded(World, From, To, HalfWidth, true); GloamWickWorld::FoeStruck(From, To, HalfWidth, Hit, Causer); }
	return Struck;
}
