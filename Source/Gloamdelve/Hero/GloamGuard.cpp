#include "Hero/GloamGuard.h"

#include "Foes/GloamBrain.h"
#include "Foes/GloamFoeShot.h"
#include "GloamController.h"
#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamFeel.h"
#include "Hero/GloamLifeHand.h"
#include "Hero/GloamPathsWarden.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamErrands.h"
#include "Ui/GloamWidgets.h"

#include "Engine/Engine.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace GloamGuardLocal
{
	TAutoConsoleVariable<bool> GuardSwitch(TEXT("Gloam.Trial.Guard"), true,
		TEXT("Trial: 1: a dodge at the last moment slows foes and makes the next blow heavier; large foes have a stagger bar"));

	constexpr int32 MarksKept = 64;
	constexpr float SightHeight = 75.f;                 // the same as for the blows themselves
	constexpr float RushSpeed = 350.f;                  // cm/s; a foe that strikes at this speed strikes with its body
	constexpr float RushGap = 12.f;                     // the bodies of those who leap bite from this far

	UGloamGuard* Of(const UObject* WorldContext)
	{
		const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
		return World ? World->GetSubsystem<UGloamGuard>() : nullptr;
	}

	FVector OnFloor(const FVector& At) { return FVector(At.X, At.Y, 0.0); }

	bool SeesSpot(const UWorld* World, const FVector& From, const FVector& Spot)
	{
		const FVector A(From.X, From.Y, SightHeight);
		const FVector B(Spot.X, Spot.Y, SightHeight);
		if (!World || FVector::DistSquared2D(A, B) < 1.0) { return true; }
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(GloamGuardSight), false);
		FHitResult Block;
		return !World->LineTraceSingleByObjectType(Block, A, B, FCollisionObjectQueryParams(ECC_WorldStatic), Params) || Block.bStartPenetrating;
	}
}

// ---------------------------------------------------------------- Rules

bool GloamGuardRules::Covers(const FVector& Spot, const FVector& From, const FVector& To, float HalfWidth)
{
	const FVector A(From.X, From.Y, 0.0);
	const FVector B(To.X, To.Y, 0.0);
	const FVector P(Spot.X, Spot.Y, 0.0);
	return FMath::PointDistToSegment(P, A, B) <= HalfWidth + HeroBody;
}

float GloamGuardRules::WeightOf(float Multiple, bool bHeavy, bool bCrit)
{
	const float Size = FMath::Clamp(Multiple, 0.f, 5.f);
	if (!bHeavy && !bCrit && Size < 1.8f) { return 0.015f * FMath::Min(Size, 1.f); }       // light blows hardly count
	return 0.10f + 0.06f * Size;
}

float GloamGuardRules::Toughness(bool bElite, bool bBoss) { return bBoss ? 3.f : (bElite ? 1.4f : 1.f); }

bool FGloamLateDodge::Take()
{
	if (!IsOpen()) { return false; }
	bSpent = true;
	return true;
}

void FGloamAnswer::Ready()
{
	Left = GloamGuardRules::AnswerHolds;
	SwingLeft = 0.f;
	bUnderWay = false;
	With = EGloamSpell::None;
}

void FGloamAnswer::Began(EGloamSpell Spell)
{
	if (Left <= 0.f) { return; }
	bUnderWay = true;
	With = Spell;
}

float FGloamAnswer::Factor(EGloamSpell Spell, bool bLoud)
{
	if (!bLoud) { return 1.f; }
	const bool bMine = Spell == With || Spell == EGloamSpell::None;
	if (SwingLeft > 0.f && bMine) { return 1.f + GloamGuardRules::AnswerMore; }
	if (Left <= 0.f || !bUnderWay || !bMine) { return 1.f; }
	Left = 0.f;
	SwingLeft = GloamGuardRules::SwingSeconds;
	return 1.f + GloamGuardRules::AnswerMore;
}

void FGloamAnswer::Step(float DeltaTime)
{
	Left = FMath::Max(Left - DeltaTime, 0.f);
	SwingLeft = FMath::Max(SwingLeft - DeltaTime, 0.f);
}

bool FGloamStaggerBar::Add(float Weight, float Tough)
{
	if (Weight <= 0.f || OpenLeft > 0.f || RestLeft > 0.f) { return false; }
	const float Share = Weight / FMath::Max(Tough, 0.1f);
	if (Weight >= 0.05f) { Calm = 0.f; }                // light blows do not hold it up
	Fill = FMath::Min(Fill + Share, 1.f);
	if (Fill < 1.f) { return false; }
	OpenLeft = GloamGuardRules::OpenSeconds;
	RestLeft = GloamGuardRules::CloseSeconds;
	Fill = 0.f;
	Calm = 0.f;
	return true;
}

void FGloamStaggerBar::Step(float DeltaTime)
{
	if (OpenLeft > 0.f)
	{
		OpenLeft = FMath::Max(OpenLeft - DeltaTime, 0.f);
		return;
	}
	if (RestLeft > 0.f)
	{
		RestLeft = FMath::Max(RestLeft - DeltaTime, 0.f);
		return;
	}
	Calm += DeltaTime;
	if (Calm > GloamGuardRules::CalmSeconds) { Fill = FMath::Max(Fill - GloamGuardRules::DrainPerSecond * DeltaTime, 0.f); }
}

// ---------------------------------------------------------------- In the world

UGloamGuard* UGloamGuard::Get(const UObject* WorldContext)
{
	return GloamGuard::IsOn() ? GloamGuardLocal::Of(WorldContext) : nullptr;
}

TStatId UGloamGuard::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamGuard, STATGROUP_Tickables);
}

void UGloamGuard::Deinitialize()
{
	FreeAll();
	Super::Deinitialize();
}

void UGloamGuard::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!GloamGuard::IsOn())
	{
		// Switched off in the middle of it: give everything back.
		FreeAll();
		SlowLeft = 0.f;
		Answer = FGloamAnswer();
		Late = FGloamLateDodge();
		Bars.Reset();
		Marks.Reset();
		return;
	}
	AGloamWizard* Hero = AGloamWizard::Find(this);
	if (Hero && Hero->IsUp())
	{
		if (Dodges > 0) { DodgeLate(*Hero); }
		if (Late.IsOpen()) { WatchBodies(); }
	}
	Late.Step(DeltaTime);
	Answer.Step(DeltaTime);
	if (SlowLeft > 0.f)
	{
		SlowLeft -= DeltaTime;
		if (SlowLeft > 0.f) { SlowAll(); }              // also those who came since
		else { FreeAll(); }
	}
	StepBars(DeltaTime);

	if (Answer.Left > 0.f && Hero)
	{
		// The hand burns bright as long as the heavier blow waits.
		ShineLeft -= DeltaTime;
		if (ShineLeft <= 0.f)
		{
			ShineLeft = 0.12f;
			Hero->GlowHand(EGloamElement::Ember, 1.f);
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Glint, Hero->HandAt(), FVector::UpVector, 2, 110.f, 0.7f, 0.9f, FLinearColor(1.f, 0.72f, 0.3f)); }
		}
	}
}

// ---- The late dodge

void UGloamGuard::DodgeBegan(const FVector& From)
{
	Late.Begin(GloamGuardLocal::OnFloor(From));
	Late.Extra = GloamLifeWorld::LateWindow(this);
	Places.Reset();
}

void UGloamGuard::BlowLanded(const FVector& From, const FVector& To, float HalfWidth, bool bNeedSight)
{
	if (!Late.IsOpen() || !GloamGuardRules::Covers(Late.Spot, From, To, HalfWidth)) { return; }
	if (bNeedSight && !GloamGuardLocal::SeesSpot(GetWorld(), From, Late.Spot)) { return; }
	Credit();
}

void UGloamGuard::BlowPassed() { Credit(); }

// Leaps and shots strike only what they touch, so nobody reports the ones that found an empty place.
void UGloamGuard::WatchBodies()
{
	using namespace GloamGuardLocal;
	const UWorld* World = GetWorld();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!World || !Mode) { return; }
	bool bTouched = false;
	const float Seconds = FMath::Max(World->GetDeltaSeconds(), 0.001f);
	auto Passed = [this](AActor& Thing, float Reach, float LeastWay)
	{
		const FVector Now = OnFloor(Thing.GetActorLocation());
		const TWeakObjectPtr<AActor> Key(&Thing);
		const FVector* Known = Places.Find(Key);
		const FVector Before = Known ? *Known : Now;
		const bool bHere = Known && FVector::Dist2D(Before, Now) >= LeastWay && GloamGuardRules::Covers(Late.Spot, Before, Now, Reach);
		Places.Add(Key, Now);
		return bHere;
	};
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake()) { continue; }
		const AGloamBrain* Brain = Foe->GetBrain();
		if (!Brain || Brain->GetMind() != EGloamMind::Strike) { continue; }
		bTouched |= Passed(*Foe, Foe->GetSimpleCollisionRadius() + RushGap, RushSpeed * Seconds * Foe->CustomTimeDilation);
	}
	for (TActorIterator<AGloamFoeShot> It(World); It; ++It)
	{
		AGloamFoeShot* Shot = *It;
		if (Shot && Shot->ShotTeam == EGloamTeam::Foe && !Shot->bDone) { bTouched |= Passed(*Shot, Shot->Plan.Radius, 0.5f); }
	}
	if (bTouched) { Credit(); }
}

void UGloamGuard::Credit()
{
	if (!Late.Take()) { return; }
	Reward();
	GloamDeeds::Tell(this, EGloamDeed::LateDodge);
}

void UGloamGuard::Reward()
{
	SlowLeft = GloamGuardRules::SlowSeconds;
	Answer.Ready();
	ShineLeft = 0.f;
	SlowAll();
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	if (!Hero) { return; }
	UE_LOG(LogGloam, Log, TEXT("TRIAL guard: a late dodge, %d slowed, %.2f s after the press"), Slowed.Num(), Late.Since);
	const FVector At = GloamGuardLocal::OnFloor(Hero->GetActorLocation());
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(At, 330.f, 0.45f, EGloamElement::Force);
		Fx->Motes(EGloamMote::Star, At + FVector(0.0, 0.0, 90.0), FVector::UpVector, 16, 260.f, 0.9f, 1.f, FLinearColor(1.f, 0.8f, 0.45f));
		Fx->Cue(EGloamCue::GuardUp, At, 1.35f);
		Fx->Cue(EGloamCue::WispChime, At, 0.7f);
	}
	if (AGloamController* Pad = AGloamController::Find(this)) { Pad->Rumble(0.55f, 0.14f); }
	if (!bHintShown)
	{
		bHintShown = true;
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(NSLOCTEXT("GloamGuard", "Late", "At the last moment: foes slow down, and your next blow is heavier"), FLinearColor(1.f, 0.72f, 0.3f)); }
	}
}

// Foes, their minds and what they threw. Burning ground keeps its time, and so do the traps of the floor.
void UGloamGuard::SlowAll()
{
	const UWorld* World = GetWorld();
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!World || !Mode) { return; }
	auto Slow = [this](AActor* Thing)
	{
		if (!Thing || Thing->CustomTimeDilation != 1.f) { return; }
		Thing->CustomTimeDilation = GloamGuardRules::SlowPace;
		Slowed.Add(Thing);
	};
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!GloamSides::IsFoe(Foe)) { continue; }
		Slow(Foe);
		Slow(Foe->GetBrain());
	}
	for (TActorIterator<AGloamFoeShot> It(World); It; ++It)
	{
		if (It->ShotTeam == EGloamTeam::Foe) { Slow(*It); }
		else if (It->CustomTimeDilation != 1.f) { It->CustomTimeDilation = 1.f; }        // turned round by the hero
	}
}

void UGloamGuard::FreeAll()
{
	for (const TWeakObjectPtr<AActor>& Entry : Slowed)
	{
		if (AActor* Thing = Entry.Get()) { Thing->CustomTimeDilation = 1.f; }
	}
	Slowed.Reset();
}

void UGloamGuard::KeepMark(int32 Handle)
{
	if (Handle == 0) { return; }
	if (Marks.Num() >= GloamGuardLocal::MarksKept) { Marks.RemoveAt(0); }
	Marks.Add(Handle);
}

float UGloamGuard::MarkPace(int32 Handle) const
{
	return SlowLeft > 0.f && Marks.Contains(Handle) ? GloamGuardRules::SlowPace : 1.f;
}

// ---- The answer

void UGloamGuard::SkillWentOff(EGloamSpell Spell) { Answer.Began(Spell); }

float UGloamGuard::AnswerFor(EGloamSpell Spell, const FGloamHit& Hit, const AGloamCreature& Victim)
{
	const bool bWaiting = Answer.Left > 0.f;
	const float Factor = Answer.Factor(Spell, Hit.bStatus && Hit.Amount > 0.f);
	if (bWaiting && Answer.Left <= 0.f)
	{
		const FVector At = Victim.GetActorLocation();
		if (UGloamFx* Fx = UGloamFx::Get(this))
		{
			Fx->Burst(At, 120.f, Hit.Element, 0.8f);
			Fx->Motes(EGloamMote::Star, At, FVector::UpVector, 12, 320.f, 0.9f, 1.2f, FLinearColor(1.f, 0.72f, 0.3f));
			Fx->Cue(EGloamCue::CombatHeavy, At, 1.1f);
		}
		if (AGloamController* Pad = AGloamController::Find(this)) { Pad->Rumble(0.7f, 0.12f); }
		UE_LOG(LogGloam, Log, TEXT("TRIAL guard: the answer landed"));
	}
	return Factor;
}

// ---- The stagger bar

bool UGloamGuard::IsLarge(const AGloamFoe& Foe)
{
	return Foe.IsBoss() || Foe.IsElite() || GloamRules::Foe(Foe.GetKind()).Health >= GloamGuardRules::LargeHealth;
}

const FGloamStaggerBar* UGloamGuard::BarOf(const AGloamFoe& Foe) const
{
	return Bars.Find(TWeakObjectPtr<AGloamFoe>(const_cast<AGloamFoe*>(&Foe)));
}

float UGloamGuard::MultipleOf(const FGloamHit& Hit) const
{
	const AGloamWizard* Hero = AGloamWizard::Find(this);
	const UGloamSpellCaster* Caster = Hero ? Hero->GetCaster() : nullptr;
	const float Plain = Caster ? Caster->PowerDamage(1.f, Hit.Element) : 0.f;
	return Plain > 0.01f ? Hit.Amount / Plain : 0.f;
}

float UGloamGuard::Weigh(AGloamFoe& Foe, const FGloamHit& Hit, float Amount)
{
	if (!IsLarge(Foe) || Foe.IsEntering()) { return Amount; }
	const FGloamStaggerBar* Bar = BarOf(Foe);
	const float Factor = Bar ? Bar->Taken() : 1.f;
	if (Hit.bStatus && Hit.Amount > 0.f)                // burning and pools do not push anybody over
	{
		const bool bHeavy = Hit.bStagger || FMath::Abs(Hit.PushSpeed) >= GloamFeel::HeavyPush;
		Fill(Foe, GloamGuardRules::WeightOf(MultipleOf(Hit), bHeavy, Hit.bCrit) + FMath::Clamp(Hit.StaggerExtra, 0.f, 100.f));
	}
	return Amount * Factor;
}

void UGloamGuard::DoorStruck(AGloamFoe& Holder, const FGloamHit& Hit)
{
	if (!IsLarge(Holder) || !Hit.bStatus || Hit.Amount <= 0.f) { return; }
	const bool bHeavy = Hit.bStagger || FMath::Abs(Hit.PushSpeed) >= GloamFeel::HeavyPush;
	Fill(Holder, 0.5f * GloamGuardRules::WeightOf(MultipleOf(Hit), bHeavy, Hit.bCrit));
}

void UGloamGuard::Fill(AGloamFoe& Foe, float Weight)
{
	FGloamStaggerBar& Bar = Bars.FindOrAdd(TWeakObjectPtr<AGloamFoe>(&Foe));
	const UGloamHero* Life = Foe.IsBoss() ? UGloamGameInstance::HeroOf(this) : nullptr;
	const float Knowing = Life ? GloamErrands::BossStagger(Life->Data()) : 1.f;        // Tobit has told where they are weak
	if (!Bar.Add(Weight * Knowing, GloamGuardRules::Toughness(Foe.IsElite(), Foe.IsBoss()))) { return; }
	Foe.Stagger(GloamGuardRules::OpenSeconds, true);
	GloamLifeWorld::StoodOpen(Foe);
	StarsLeft = 0.f;
	UE_LOG(LogGloam, Log, TEXT("TRIAL guard: %s stands open"), *Foe.GetFoeName().ToString());
	const FVector At = Foe.GetActorLocation();
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(GloamGuardLocal::OnFloor(At), Foe.GetSimpleCollisionRadius() + 200.f, 0.4f, EGloamElement::Ember);
		Fx->Cue(EGloamCue::WardBreak, At, 0.75f);
		Fx->Cue(EGloamCue::CombatHeavy, At, 0.8f);
	}
	if (AGloamController* Pad = AGloamController::Find(this)) { Pad->Rumble(0.8f, 0.2f); }
}

void UGloamGuard::StepBars(float DeltaTime)
{
	StarsLeft -= DeltaTime;
	const bool bStars = StarsLeft <= 0.f;
	if (bStars) { StarsLeft = 0.25f; }
	UGloamFx* Fx = bStars ? UGloamFx::Get(this) : nullptr;
	for (auto It = Bars.CreateIterator(); It; ++It)
	{
		const AGloamFoe* Foe = It.Key().Get();
		if (!Foe || !Foe->IsUp())
		{
			It.RemoveCurrent();
			continue;
		}
		It.Value().Step(DeltaTime * Foe->CustomTimeDilation);       // in the time of the foe, as its stagger is
		if (Fx && It.Value().IsOpen())
		{
			Fx->Motes(EGloamMote::Star, Foe->GetActorLocation() + FVector(0.0, 0.0, Foe->GetSimpleCollisionHalfHeight() + 10.0), FVector::UpVector,
				3, 90.f, 1.f, 1.1f, FLinearColor(1.f, 0.8f, 0.4f));
		}
	}
}

void UGloamGuard::FillBars(float Share)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || !Foe->IsAwake() || !IsLarge(*Foe) || Foe->IsEntering()) { continue; }
		Fill(*Foe, Share * GloamGuardRules::Toughness(Foe->IsElite(), Foe->IsBoss()));
	}
}

// For the tours: a hand that always dodges in time, just before the blow of whoever is near.
void UGloamGuard::DodgeLate(AGloamWizard& Hero)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Mode) { return; }
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		const AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || FVector::Dist2D(Foe->GetActorLocation(), Hero.GetActorLocation()) > 330.0) { continue; }
		const AGloamBrain* Brain = Foe->GetBrain();
		if (!Brain || Brain->GetMind() != EGloamMind::Windup || Brain->StateSeconds - Brain->StateTime > 0.08f) { continue; }
		if (Hero.TryDodge()) { --Dodges; }
		return;
	}
}

// ---------------------------------------------------------------- What the rest of the game calls

bool GloamGuard::IsOn() { return GloamGuardLocal::GuardSwitch.GetValueOnGameThread(); }

void GloamGuard::DodgeBegan(const AGloamWizard& Hero, const FVector& From)
{
	if (UGloamGuard* Guard = UGloamGuard::Get(&Hero)) { Guard->DodgeBegan(From); }
}

void GloamGuard::BlowPassed(const AGloamWizard& Hero)
{
	if (UGloamGuard* Guard = UGloamGuard::Get(&Hero)) { Guard->BlowPassed(); }
}

void GloamGuard::BlowLanded(const UObject* WorldContext, const FVector& From, const FVector& To, float HalfWidth, bool bNeedSight)
{
	GloamWardenBells::Blow(WorldContext, From, To, HalfWidth);
	if (UGloamGuard* Guard = UGloamGuard::Get(WorldContext)) { Guard->BlowLanded(From, To, HalfWidth, bNeedSight); }
}

int32 GloamGuard::OwnMark(const AGloamFoe& Foe, int32 Handle)
{
	if (UGloamGuard* Guard = UGloamGuard::Get(&Foe)) { Guard->KeepMark(Handle); }
	return Handle;
}

float GloamGuard::DrawBar(FGloamGui& G, const FSlateRect& Health, const AGloamFoe& Foe)
{
	const UGloamGuard* Guard = UGloamGuard::Get(&Foe);
	if (!Guard || !UGloamGuard::IsLarge(Foe)) { return 0.f; }
	const FGloamStaggerBar* Bar = Guard->BarOf(Foe);
	const bool bOpen = Bar && Bar->IsOpen();
	const float Share = !Bar ? 0.f : (bOpen ? Bar->OpenLeft / GloamGuardRules::OpenSeconds : Bar->Fill);
	const float Tall = Foe.IsBoss() ? 6.f : 4.f;
	const float Gap = Foe.IsBoss() ? 10.f : 4.f;        // the boss's health bar has a frame around it
	const FSlateRect R(Health.Left, Health.Bottom + Gap, Health.Right, Health.Bottom + Gap + Tall);
	G.Rect(GloamStyle::Grow(R, 1.5f), FLinearColor(0.f, 0.f, 0.f, 0.75f));
	const FLinearColor Colour = bOpen ? GloamStyle::WithAlpha(GloamStyle::Amber, G.Pulse())
		: (Bar && Bar->RestLeft > 0.f ? GloamStyle::BrassDim : FLinearColor(0.80f, 0.78f, 0.62f));
	if (Share > 0.f) { G.Rect(FSlateRect(R.Left, R.Top, R.Left + (R.Right - R.Left) * FMath::Clamp(Share, 0.f, 1.f), R.Bottom), Colour); }
	return Gap + Tall + 1.f;
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamGuardLocal
{
	bool Wanted(UGloamGuard*& Out, const UWorld* World)
	{
		Out = UGloamGuard::Get(World);
		if (!Out) { UE_LOG(LogGloam, Display, TEXT("Switch it on first: Gloam.Trial.Guard 1")); }
		return Out != nullptr;
	}

	void DodgesCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamGuard* Guard = nullptr;
		if (Wanted(Guard, World)) { Guard->DodgeForMe(Args.IsEmpty() ? 1 : FMath::Clamp(FCString::Atoi(*Args[0]), 0, 50)); }
	}

	void AnswerCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamGuard* Guard = nullptr;
		if (Wanted(Guard, World)) { Guard->Reward(); }
	}

	void BarsCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamGuard* Guard = nullptr;
		if (Wanted(Guard, World)) { Guard->FillBars(Args.IsEmpty() ? 1.f : FMath::Clamp(FCString::Atof(*Args[0]), 0.f, 1.f)); }
	}

	FAutoConsoleCommandWithWorldAndArgs DodgesConsole(TEXT("Gloam.Trial.DodgeForMe"), TEXT("Trial: the hero dodges the next blows near him by himself, at the last moment: Gloam.Trial.DodgeForMe [count]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&DodgesCommand));
	FAutoConsoleCommandWithWorldAndArgs AnswerConsole(TEXT("Gloam.Trial.Answer"), TEXT("Trial: as if a dodge had come at the last moment"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&AnswerCommand));
	FAutoConsoleCommandWithWorldAndArgs BarsConsole(TEXT("Gloam.Trial.Bars"), TEXT("Trial: fills the stagger bars of large foes that are awake: Gloam.Trial.Bars [share]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BarsCommand));
}
#endif
