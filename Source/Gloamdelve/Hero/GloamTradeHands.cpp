#include "GloamTradeHands.h"

#include "Gloamdelve.h"
#include "GloamController.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "World/GloamUsable.h"
#include "GloamWizard.h"
#include "Hero/GloamBrews.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamKitchen.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamTradesHand.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"

#if __has_include("Rules/GloamLife.h")
#include "Rules/GloamLife.h"
#endif

#define LOCTEXT_NAMESPACE "GloamTradeHands"

namespace GloamTradeHandsLocal
{
	constexpr float HoldGrace = 0.12f;                  // seconds the button may be let go while something is held
	constexpr float LockGrace = 1.5f;                   // at a lock: the keyboard lets go of the key to set a catch
	constexpr float WalkOff = 0.18f;
	constexpr float FlaskHeal = 0.20f;                  // what every flask of ours heals beside what it does
	constexpr float FlaskSeconds = 1.5f;
	constexpr float HungerSlows = 0.05f;
	const FLinearColor Amber(1.f, 0.72f, 0.36f);

	// The stick as the hero's aim would hold it: up on the screen is up on the stick. The other way round than GloamStick::ToFloor.
	FVector2D StickOf(const FVector& Floor)
	{
		const double Yaw = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
		const FVector2D Up(FMath::Cos(Yaw), FMath::Sin(Yaw));
		const FVector2D Right(-FMath::Sin(Yaw), FMath::Cos(Yaw));
		return FVector2D(FVector2D(Floor) | Right, FVector2D(Floor) | Up).GetSafeNormal();
	}
}

UGloamTradeHands* UGloamTradeHands::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UGloamTradeHands>() : nullptr;
}

void UGloamTradeHands::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	DeedHandle = GloamDeeds::OnDeed().AddUObject(this, &UGloamTradeHands::OnDeed);
#if __has_include("Rules/GloamLife.h")
	// Origins and marks whose gifts waited for these parts may be dealt from now on.
	GloamLife::Arrived(EGloamLifeNeed::Trades);
	GloamLife::Arrived(EGloamLifeNeed::Camps);
	GloamLife::Arrived(EGloamLifeNeed::Dishes);
	// Not Beasts: that need is the young animal of 6-F3, and a rare beast on a trail is none.
#endif
}

void UGloamTradeHands::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(DeedHandle);
	Super::Deinitialize();
}

TStatId UGloamTradeHands::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamTradeHands, STATGROUP_Tickables); }

// ---------------------------------------------------------------- Work

bool UGloamTradeHands::Begin(AGloamWizard& Wizard, FWork&& What)
{
	if (bWorks) { return false; }
	if (!Wizard.MayCallHome())
	{
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("NotNow", "Not with somebody awake near by"), GloamTradeHandsLocal::Amber); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
		return false;
	}
	Work = MoveTemp(What);
	bWorks = true;
	bHeldBefore = true;
	Held = LetGoFor = WalkedFor = 0.f;
	HealthThen = Wizard.GetHealth();
	if (Work.bLock) { Pick.Begin(Work.Lock); }
	Wizard.FaceFor((Work.At - Wizard.GetActorLocation()).GetSafeNormal2D(), 1.f);
	Wizard.Perform(Work.bLock ? EGloamAct::Kneel : EGloamAct::Crank, Work.bLock ? 2.f : FMath::Max(0.8f, Work.Seconds), 0.5f);
	return true;
}

void UGloamTradeHands::Stop(bool bTell)
{
	if (!bWorks) { return; }
	bWorks = false;
	Pick.Stop();
	Work.Then = nullptr;
	if (!bTell) { return; }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Work.bLock ? LOCTEXT("Left", "Left as it was") : LOCTEXT("Hold", "Hold the button until it is done"), GloamTradeHandsLocal::Amber); }
}

void UGloamTradeHands::End(EEnd How)
{
	bWorks = false;
	Pick.Stop();
	// The place may begin the next work from in here.
	const TFunction<void(EEnd)> Then = MoveTemp(Work.Then);
	Work.Then = nullptr;
	if (Then) { Then(How); }
}

void UGloamTradeHands::Hum(const AGloamWizard& Wizard, float Strength) const
{
	AGloamController* Player = Cast<AGloamController>(Wizard.GetController());
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (!Player || !Player->IsUsingPad() || !Game || !Game->GetOptions().bRumble || Strength <= 0.02f) { return; }
	// Only the large motor on the left: it hums, the right one buzzes. A little longer than a frame, so that it never stutters.
	Player->PlayDynamicForceFeedback(FMath::Clamp(Strength, 0.f, 1.f) * 0.75f, 0.06f, true, false, false, false);
}

void UGloamTradeHands::Knock(const AGloamWizard& Wizard, bool bGood) const
{
	if (AGloamController* Player = Cast<AGloamController>(Wizard.GetController())) { Player->Rumble(bGood ? 0.55f : 0.9f, bGood ? 0.07f : 0.22f); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(bGood ? EGloamCue::LensSet : EGloamCue::Denied, Work.At, bGood ? 0.9f + 0.12f * Pick.Done() : 0.8f); }
}

void UGloamTradeHands::Steer(AGloamWizard& Wizard, FGloamIntent& Intent, const FVector2D& Stick, bool bHeld, float DeltaTime)
{
	UGloamTradeHands* Me = Get(&Wizard);
	if (!Me) { return; }
	Me->SteeredAt = Me->GetWorld()->GetTimeSeconds();
	if (Me->bWorks) { Me->StepWork(Wizard, Intent, Stick, bHeld, DeltaTime); }
}

#if !UE_BUILD_SHIPPING
namespace GloamTradeHandsLocal
{
	TAutoConsoleVariable<float> LockHand(TEXT("Gloam.Place.Hand"), 0.f,
		TEXT("Works locks by itself, for tours: so many degrees a second. Below zero it is just as fast and lets go at a wrong place each time"), ECVF_Cheat);

	// Turns to the place of the next catch, waits a moment, lets the stick spring back.
	FVector2D OwnHand(const GloamLockFeel::FPick& Pick, float Speed, float DeltaTime)
	{
		static float At = 0.f;
		static float There = 0.f;
		static float Rests = 0.f;
		const int32 Done = FMath::Min(Pick.Done(), Pick.Lock().Catches - 1);
		const float Goal = FRotator::ClampAxis(Pick.Lock().Places[Done] + (Speed < 0.f ? 60.f : 0.f));
		if (Rests > 0.f) { Rests -= DeltaTime; return FVector2D::ZeroVector; }
		const float Way = FMath::FindDeltaAngleDegrees(At, Goal);
		const float Most = FMath::Abs(Speed) * DeltaTime;
		At = FRotator::ClampAxis(At + FMath::Clamp(Way, -Most, Most));
		There = FMath::Abs(Way) < 1.f ? There + DeltaTime : 0.f;
		if (There > 0.25f) { There = 0.f; Rests = 0.3f; }
		const float Turn = FMath::DegreesToRadians(At);
		return FVector2D(FMath::Sin(Turn), FMath::Cos(Turn));
	}
}
#endif

void UGloamTradeHands::StepWork(AGloamWizard& Wizard, FGloamIntent& Intent, const FVector2D& InStick, bool bInHeld, float DeltaTime)
{
	using namespace GloamTradeHandsLocal;
	using namespace GloamLockFeel;
	FVector2D Stick = InStick;
	bool bHeld = bInHeld;
	bool bPad = Intent.bPad;
#if !UE_BUILD_SHIPPING
	if (const float Speed = LockHand.GetValueOnGameThread(); Speed != 0.f)
	{
		bHeld = bPad = true;
		if (Work.bLock) { Stick = OwnHand(Pick, Speed, DeltaTime); }
	}
#endif
	const bool bHurt = Wizard.GetHealth() < HealthThen - 0.5f;
	HealthThen = Wizard.GetHealth();
	WalkedFor = Intent.Move.SizeSquared2D() > 0.25 ? WalkedFor + DeltaTime : 0.f;
	LetGoFor = bHeld ? 0.f : LetGoFor + DeltaTime;
	if (bHurt || WalkedFor > WalkOff || Intent.bDodge || Intent.Pressed != 0 || LetGoFor > (Work.bLock ? LockGrace : HoldGrace) || !Wizard.IsUp())
	{
		Stop(!bHurt && Wizard.IsUp() && (Work.bLock || (Held < Work.Seconds * 0.5f && LetGoFor > 0.f)));
		return;
	}
	if (!Work.bLock)
	{
		Held += DeltaTime;
		Hum(Wizard, 0.12f + 0.3f * Share());
		if (Held >= Work.Seconds) { End(EEnd::Done); }
		return;
	}

	// While he works a lock the right stick belongs to it, and he stands.
	Intent.Look = FVector::ZeroVector;
	Intent.Move = FVector::ZeroVector;
	Wizard.FaceFor((Work.At - Wizard.GetActorLocation()).GetSafeNormal2D(), 0.3f);
	const ESaid Said = Pick.Step(bPad ? Stick : bHeld || bHeldBefore ? StickOf(FGloamTradesHand::Toward(Wizard)) : FVector2D::ZeroVector, bHeld, DeltaTime);
	bHeldBefore = bHeld;
	Hum(Wizard, Pick.Hum());
	switch (Said)
	{
	case ESaid::Set:  Knock(Wizard, true); break;
	case ESaid::Miss: Knock(Wizard, false); break;
	case ESaid::Open: Knock(Wizard, true); End(EEnd::Done); break;
	case ESaid::Lost:
		Knock(Wizard, false);
		if (Work.SecondTries > 0)
		{
			--Work.SecondTries;
			Pick.Begin(Work.Lock);
			if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("SecondTry", "You take a breath, and try once more"), Amber); }
			break;
		}
		End(EEnd::Lost);
		break;
	default: break;
	}
}

// ---------------------------------------------------------------- Every frame

void UGloamTradeHands::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	// A screen opened or he fell: nobody steers any more.
	if (bWorks && (!Wizard || GetWorld()->GetTimeSeconds() - SteeredAt > 0.3)) { Stop(false); }
	if (!Mode || !Wizard || !Mode->IsFloorReady())
	{
		if (bFloorKnown)
		{
			bFloorKnown = bQuietBell = bBooned = bHungry = bFirstFell = false;
			Answers.Reset(); Calmed.Reset(); Watched.Reset(); Peppered.Reset();
			Blows = 0;
			StoodFor = QuietFor = RinsedLeft = 0.f;
		}
		return;
	}
	if (!bFloorKnown) { bFloorKnown = true; FloorBegan(*Mode, *Wizard); }
	if (Mode->IsAtMooring() || !Wizard->IsUp()) { return; }
	RinsedLeft = FMath::Max(0.f, RinsedLeft - DeltaTime);
	if (Answers.Num() > 0)
	{
		const TArray<FAnswer> Now = MoveTemp(Answers);
		Answers.Reset();
		bAnswering = true;
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		const float Weapon = Hero ? Hero->Sheet().WeaponDamage : 0.f;
		for (const FAnswer& One : Now)
		{
			FGloamHit Hit;
			Hit.Amount = Weapon * One.Share;
			Hit.Element = One.Element;
			Hit.Origin = Wizard->GetActorLocation();
			if (One.Reach > 0.f)
			{
				Hit.Origin = One.At;
				AGloamCreature::HitCircle(GetWorld(), One.At, One.Reach, Hit, EGloamTeam::Foe, Wizard, false);
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Burst(One.At, One.Reach, One.Element, 0.7f); }
			}
			else if (AGloamCreature* Who = One.Who.Get(); Who && Who->IsUp()) { Who->TakeHit(Hit, Wizard); }
		}
		bAnswering = false;
	}
	TickCalm(DeltaTime);
	TickDish(DeltaTime, *Mode, *Wizard);
}

void UGloamTradeHands::Burst(const FVector& At, float Reach, float Part, EGloamElement Element)
{
	FAnswer& One = Answers.AddDefaulted_GetRef();
	One.At = At;
	One.Reach = Reach;
	One.Share = Part;
	One.Element = Element;
}

// ---------------------------------------------------------------- Beasts in peace

void UGloamTradeHands::Calm(AGloamFoe& Foe, float Seconds)
{
	Calmed.RemoveAll([&Foe](const FCalm& One) { return One.Foe.Get() == &Foe; });
	FCalm& One = Calmed.AddDefaulted_GetRef();
	One.Foe = &Foe;
	One.Left = Seconds;
	One.bForGood = Seconds <= 0.f;
	One.Health = Foe.GetHealth();
	Foe.Doze(false);
	Foe.ShowGlow(FLinearColor(0.45f, 1.f, 0.6f), 0.35f);
}

void UGloamTradeHands::Rouse(AGloamFoe& Foe)
{
	Calmed.RemoveAll([&Foe](const FCalm& One) { return One.Foe.Get() == &Foe; });
	Foe.Wake();
}

bool UGloamTradeHands::IsCalm(const AGloamFoe& Foe) const { return Calmed.ContainsByPredicate([&Foe](const FCalm& One) { return One.Foe.Get() == &Foe; }); }

void UGloamTradeHands::TickCalm(float DeltaTime)
{
	for (int32 Index = Calmed.Num() - 1; Index >= 0; --Index)
	{
		FCalm& One = Calmed[Index];
		AGloamFoe* Foe = One.Foe.Get();
		One.Left -= DeltaTime;
		const bool bHurt = Foe && Foe->GetHealth() < One.Health - 0.5f;
		if (!Foe || !Foe->IsUp() || bHurt || (!One.bForGood && One.Left <= 0.f))
		{
			if (Foe && Foe->IsUp()) { Foe->ShowGlow(FLinearColor::White, 0.f); if (bHurt) { Foe->Wake(); } }
			Calmed.RemoveAtSwap(Index);
			continue;
		}
		if (Foe->IsAwake()) { Foe->Doze(false); }       // it has seen him, and does not mind
	}
}

// ---------------------------------------------------------------- What he has eaten

bool UGloamTradeHands::Ate(FName Dish) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	return Hero && GloamKitchen::IsEaten(FGloamTradesHand::Of(*Hero), Dish);
}

void UGloamTradeHands::GiveBoons(UGloamHero& Hero)
{
	// The ship's cook on an empty stomach (6-A1). The first meal of this floor takes it back, before it gives its own.
	if (FGloamTradesHand::Gift(Hero, TEXT("FiveDishes")) && FGloamTradesHand::Of(Hero).Dish.IsNone() != bHungry)
	{
		bHungry = !bHungry;
		FGloamAffix Hunger;
		Hunger.Stat = EGloamStat::MoveSpeed;
		Hunger.Value = bHungry ? -GloamTradeHandsLocal::HungerSlows : GloamTradeHandsLocal::HungerSlows;
		Hero.AddBoon(Hunger);
	}
	if (bBooned) { return; }                            // three pots at one fire are one meal
	FGloamAffix Line;
	if (Ate(TEXT("Broth"))) { Line.Stat = EGloamStat::ManaRegen; Line.Value = 0.10f; }
	else if (Ate(TEXT("Toast"))) { Line.Stat = EGloamStat::MoveSpeed; Line.Value = 0.03f; }
	else if (Ate(TEXT("Porridge"))) { Line.Stat = EGloamStat::Health; Line.Value = FMath::Max(1.f, Hero.Sheet().MaxHealth * 0.04f); }
	else { return; }
	bBooned = true;
	Hero.AddBoon(Line);
}

void UGloamTradeHands::Eaten()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Hero || !Mode) { return; }
	GiveBoons(*Hero);
	Watched.Reset();
	Peppered.Reset();
	Blows = 0;
}

void UGloamTradeHands::FloorBegan(AGloamGameMode& Mode, AGloamWizard& Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return; }
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (Game && !Game->IsLent()) { FGloamTradesHand::Born(*Hero); }
	if (Mode.IsAtMooring())
	{
		if (!FGloamTradesHand::Of(*Hero).Dish.IsNone()) { Hero->Change([](FGloamHeroSave& Data) { GloamKitchen::Homecoming(Data.Trades); return true; }); }
		return;
	}
	GiveBoons(*Hero);
	if (Ate(TEXT("StarGruel")))
	{
		// The cells round each hatch: they stand on the map, the way there does not.
		TArray<FIntPoint> Cells;
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		auto Round = [&Cells](const FIntPoint& Middle) { for (int32 X = -1; X <= 1; ++X) { for (int32 Y = -1; Y <= 1; ++Y) { Cells.Add(Middle + FIntPoint(X, Y)); } } };
		Round(Info.Exit);
		for (TActorIterator<AGloamUsable> It(GetWorld()); It; ++It) { if (It->GetKind() == EGloamUsable::Hatch) { Round(Info.WorldToCell(It->GetActorLocation())); } }
		FGloamExtrasHand::ShowCells(Mode, Cells);
	}
}

void UGloamTradeHands::TickDish(float DeltaTime, AGloamGameMode& Mode, AGloamWizard& Wizard)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || FGloamTradesHand::Of(*Hero).Dish.IsNone()) { return; }
	LookClock -= DeltaTime;
	const bool bLook = LookClock <= 0.f;
	if (bLook)
	{
		LookClock = 0.25f;
		QuietFor = AGloamFoe::CountAwake(this) > 0 ? 0.f : QuietFor + 0.25f;
		if (QuietFor > 6.f) { bFirstFell = false; }
		if (Ate(TEXT("PepperCrab")) || Ate(TEXT("GlassNoodles")) || Ate(TEXT("CoalCakes")) || Ate(TEXT("LoudChowder"))) { Watch(Mode); }
		if (Ate(TEXT("MagpiePudding"))) { FGloamTradesHand::Bring(Mode, Wizard.GetActorLocation(), 900.f); }
	}
	if (Ate(TEXT("MossSoup")))
	{
		StoodFor = Wizard.GetVelocity().SizeSquared2D() < 100.0 && Wizard.MayCallHome() ? StoodFor + DeltaTime : 0.f;
		if (StoodFor > 2.f && Wizard.HealthFraction() < 0.6f)
		{
			Wizard.Heal(Wizard.GetMaxHealth() * 0.03f * DeltaTime);
			if (bLook) { if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Leaf, Wizard.GetActorLocation(), FVector::UpVector, 2, 90.f, 0.8f, 0.8f, FLinearColor(0.5f, 1.f, 0.55f)); } }
		}
	}
}

void UGloamTradeHands::Watch(AGloamGameMode& Mode)
{
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
	{
		AGloamFoe* Foe = Entry.Get();
		if (!Foe || !Foe->IsUp() || Watched.Contains(Foe)) { continue; }
		Watched.Add(Foe);
		// A second dish on the same floor asks for the same foes again: never twice.
		Foe->OnHurt.RemoveAll(this);
		Foe->OnFallen.RemoveAll(this);
		Foe->OnHurt.AddUObject(this, &UGloamTradeHands::OnFoeHurt);
		Foe->OnFallen.AddUObject(this, &UGloamTradeHands::OnFoeFell);
	}
}

void UGloamTradeHands::OnFoeHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit)
{
	if (bAnswering || !Who || !Hit.bStatus || Amount <= 0.f) { return; }        // ticks count for nothing
	if (Ate(TEXT("PepperCrab")) && !Peppered.Contains(Who))
	{
		Peppered.Add(Who);
		FAnswer& One = Answers.AddDefaulted_GetRef();
		One.Who = Who;
		One.Share = 0.25f;
		One.Element = EGloamElement::Ember;
	}
	else if (Ate(TEXT("GlassNoodles")) && ++Blows >= 10)
	{
		Blows = 0;
		Burst(Who->GetActorLocation(), 260.f, 0.6f, EGloamElement::Force);
	}
}

void UGloamTradeHands::OnFoeFell(AGloamCreature* Who, AActor* Causer)
{
	if (!Who) { return; }
	if (Ate(TEXT("CoalCakes")) && Who->IsScorched()) { Burst(Who->GetActorLocation(), 280.f, 0.5f, EGloamElement::Ember); }
	if (Ate(TEXT("LoudChowder")) && !bFirstFell)
	{
		bFirstFell = true;
		QuietFor = 0.f;
		if (AGloamGameMode* Mode = AGloamGameMode::Get(this))
		{
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
			{
				AGloamFoe* Foe = Entry.Get();
				if (Foe && Foe != Who && Foe->IsUp() && Foe->IsAwake() && FVector::DistSquared2D(Foe->GetActorLocation(), Who->GetActorLocation()) < FMath::Square(700.0)) { Foe->Root(1.f); }
			}
		}
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Who->GetActorLocation(), 700.f, 0.35f, EGloamElement::Force); Fx->Cue(EGloamCue::BellSlam, Who->GetActorLocation(), 1.4f); }
	}
}

void UGloamTradeHands::OnDeed(const UWorld* Where, const FGloamDeed& Deed)
{
	if (Where != GetWorld()) { return; }
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Hero || !Wizard || !Mode || FGloamTradesHand::Of(*Hero).Dish.IsNone()) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::LateDodge:
		if (Ate(TEXT("HopperStew"))) { FGloamTradesHand::DodgeBack(*Wizard); }
		if (Ate(TEXT("LanternJelly"))) { FGloamTradesHand::Gauge(*Wizard, 15.f); }
		break;
	case EGloamDeed::Dodge:
		if (Ate(TEXT("SmokedDumpling")))
		{
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
			{
				AGloamFoe* Foe = Entry.Get();
				if (Foe && Foe->IsUp() && FVector::DistSquared2D(Foe->GetActorLocation(), Wizard->GetActorLocation()) < FMath::Square(260.0)) { Foe->Weaken(0.25f, 2.f); }
			}
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Smoke, Wizard->GetActorLocation(), FVector::UpVector, 10, 160.f, 1.f, 1.6f); }
		}
		break;
	case EGloamDeed::ChestOpened:
	case EGloamDeed::SecretFound:
		if (Ate(TEXT("SugaredKelp"))) { Wizard->Heal(Wizard->GetMaxHealth() * 0.1f); }
		break;
	case EGloamDeed::TonicDrunk:
		if (Ate(TEXT("SmugglersPot")))
		{
			// DishSpent holds the floor it has worked on: loading again gives no second one.
			const int32 Floor = FMath::Max(1, Mode->GetFloorInfo().Seed & 0x7fffffff);
			if (FGloamTradesHand::Of(*Hero).DishSpent != Floor)
			{
				Hero->Change([Floor](FGloamHeroSave& Data) { Data.Trades.DishSpent = Floor; return true; });
				Wizard->AddTonic();
			}
		}
		if (Ate(TEXT("EggInFrost"))) { Burst(Wizard->GetActorLocation(), 340.f, 0.1f, EGloamElement::Brine); }
		break;
	default: break;
	}
}

float UGloamTradeHands::WakeShare(const UObject* WorldContext)
{
	const UGloamTradeHands* Me = Get(WorldContext);
	return !Me ? 1.f : (Me->bQuietBell ? 0.5f : 1.f) * (Me->Ate(TEXT("QuietPorridge")) ? 0.5f : 1.f);
}

void UGloamTradeHands::Suffer(AGloamWizard& Wizard, FGloamHit& Hit, AActor* Causer, float& Amount)
{
	UGloamTradeHands* Me = Get(&Wizard);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Wizard);
	if (!Me || !Hero) { return; }
	const FName Dish = FGloamTradesHand::Of(*Hero).Dish;
	if (Me->RinsedLeft > 0.f) { Hit.bStatus = false; }
	if (Dish.IsNone()) { return; }
	if ((Hit.Element == EGloamElement::Volt && Me->Ate(TEXT("EelBroth"))) || (Hit.Element == EGloamElement::Brine && Me->Ate(TEXT("SaltHerring")))
		|| (Hit.Element == EGloamElement::Ember && Me->Ate(TEXT("AshBread")))) { Hit.bStatus = false; }
	if (Wizard.HealthFraction() < 1.f / 3.f && Me->Ate(TEXT("MarrowToast"))) { Hit.PushSpeed = 0.f; }
	AGloamCreature* By = Cast<AGloamCreature>(Causer);
	if (Amount > 0.f && By && By->IsUp() && By->GetTeam() == EGloamTeam::Foe && Me->Ate(TEXT("NettlePie"))
		&& FVector::DistSquared2D(By->GetActorLocation(), Wizard.GetActorLocation()) < FMath::Square(300.0 + By->GetSimpleCollisionRadius()))
	{
		FAnswer& One = Me->Answers.AddDefaulted_GetRef();
		One.Who = By;
		One.Share = 0.4f;
	}
	if (Amount >= Wizard.GetHealth() && Me->Ate(TEXT("SailorsHash")))
	{
		Hero->Change([](FGloamHeroSave& Data) { return GloamKitchen::Spend(Data.Trades, TEXT("SailorsHash")); });
		Amount = FMath::Max(0.f, Wizard.GetHealth() - Wizard.GetMaxHealth() * 0.1f);
		Hit.PushSpeed = 0.f;
		Hit.bStatus = false;
		FGloamTradesHand::Safe(Wizard, 1.f);
		if (UGloamUi* Ui = UGloamUi::Get(&Wizard)) { Ui->Toast(LOCTEXT("Hash", "The old sailor's hash: not today"), GloamTradeHandsLocal::Amber); }
		if (UGloamFx* Fx = UGloamFx::Get(&Wizard)) { Fx->Ring(Wizard.GetActorLocation(), 260.f, 0.4f, EGloamElement::Ember); }
	}
}

// ---------------------------------------------------------------- Flasks

int32 UGloamTradeHands::Drink(AGloamWizard& Wizard)
{
	UGloamTradeHands* Me = Get(&Wizard);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Wizard);
	const AGloamGameMode* Mode = AGloamGameMode::Get(&Wizard);
	if (!Me || !Hero || !Mode || !Mode->IsFloorReady() || Mode->IsAtMooring()) { return 0; }
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
	const FName Next = GloamKitchen::NextFlask(Save, Wizard.GetTonics());
	if (Next.IsNone() || FGloamTradesHand::IsDrinking(Wizard)) { return 0; }

	const bool bHurt = Wizard.GetHealth() < Wizard.GetMaxHealth() - 0.5f;
	const bool bFight = !Wizard.MayCallHome();
	const bool bState = Wizard.IsScorched() || Wizard.IsChilled() || Wizard.IsJolted();
	const bool bWanted = bHurt || (Next == TEXT("Blue") && Wizard.GetMana() < Wizard.GetMaxMana() - 5.f) || (Next == TEXT("Salt") && !FGloamBrews::HasSalt(&Wizard))
		|| (Next == TEXT("Rinse") && bState) || (bFight && Next != TEXT("Red") && Next != TEXT("Blue"));
	if (!bWanted) { return Wizard.GetTonics() > Save.Flasks.Num() ? 0 : -1; }
	if (!FGloamTradesHand::TakeTonic(Wizard, 1)) { return 0; }
	Hero->Change([](FGloamHeroSave& Data) { return !GloamKitchen::DrinkFlask(Data.Trades).IsNone(); });
	Me->Pour(Wizard, Next);
	GloamDeeds::Tell(&Wizard, EGloamDeed::TonicDrunk);
	return 1;
}

void UGloamTradeHands::Pour(AGloamWizard& Wizard, FName Brew)
{
	using namespace GloamTradeHandsLocal;
	const GloamKitchen::FMeal* Row = GloamKitchen::FindMeal(Brew);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (!Row || !Row->bBrew || !Mode) { return; }
	// The four of the harbour's garden are poured where they were made.
	const FName Garden[] = { TEXT("Red"), TEXT("Blue"), TEXT("Still"), TEXT("Salt") };
	const EGloamBrew Poured[] = { EGloamBrew::Red, EGloamBrew::Blue, EGloamBrew::Still, EGloamBrew::Salt };
	for (int32 Index = 0; Index < 4; ++Index) { if (Garden[Index] == Brew) { FGloamBrews::Pour(Wizard, static_cast<uint8>(Poured[Index])); return; } }

	UGloamFx* Fx = UGloamFx::Get(this);
	const FVector At = Wizard.GetActorLocation();
	const GloamKitchen::FFood* Food = GloamKitchen::FindFood(Row->First);
	const FLinearColor Colour = Food ? Food->Colour : Amber;
	FGloamTradesHand::Mend(Wizard, FlaskHeal, FlaskSeconds);
	auto Near = [Mode, &At](double Reach, TFunctionRef<void(AGloamFoe&)> Do)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Entry : TArray<TWeakObjectPtr<AGloamFoe>>(Mode->GetFoes()))
		{
			AGloamFoe* Foe = Entry.Get();
			if (Foe && Foe->IsUp() && FVector::DistSquared2D(Foe->GetActorLocation(), At) < FMath::Square(Reach)) { Do(*Foe); }
		}
	};
	if (Brew == TEXT("Smoke"))
	{
		Near(480.0, [](AGloamFoe& Foe) { Foe.Root(1.2f); Foe.Weaken(0.3f, 4.f); });
		if (Fx) { Fx->Motes(EGloamMote::Smoke, At, FVector::UpVector, 60, 320.f, 1.f, 2.6f); Fx->Cue(EGloamCue::SmokePuff, At); }
	}
	else if (Brew == TEXT("Light"))
	{
		Near(620.0, [](AGloamFoe& Foe) { FGloamTradesHand::Interrupt(Foe, 0.7f); });
		TArray<FIntPoint> Cells;
		const FGloamFloorInfo& Info = Mode->GetFloorInfo();
		const FIntPoint Here = Info.WorldToCell(At);
		for (int32 X = -6; X <= 6; ++X) { for (int32 Y = -6; Y <= 6; ++Y) { if (X * X + Y * Y <= 36 && Info.IsOpen(Here + FIntPoint(X, Y))) { Cells.Add(Here + FIntPoint(X, Y)); } } }
		FGloamExtrasHand::ShowCells(*Mode, Cells);
		if (Fx) { Fx->Ring(At, 620.f, 0.3f, EGloamElement::Force); Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 50, 500.f, 1.f, 1.4f); Fx->Cue(EGloamCue::LampLit, At, 1.3f); }
	}
	else if (Brew == TEXT("Calm"))
	{
		int32 Count = 0;
		Near(850.0, [this, &Count](AGloamFoe& Foe) { if (FGloamTradesHand::IsAnimal(Foe.GetKind()) && !Foe.IsBoss()) { Calm(Foe, Foe.IsElite() ? 5.f : 10.f); ++Count; } });
		if (Fx) { Fx->Ring(At, 850.f, 0.6f, EGloamElement::Ember); Fx->Motes(EGloamMote::Glint, At, FVector::UpVector, 26, 200.f, 1.f, 1.2f, Colour); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(Count > 0 ? FText::Format(LOCTEXT("Lay", "{0} lay down"), Count) : LOCTEXT("NoBeast", "There was no beast near"), Colour); }
	}
	else if (Brew == TEXT("Rinse"))
	{
		FGloamTradesHand::Cleanse(Wizard, true, true, true);
		RinsedLeft = 5.f;
		if (Fx) { Fx->Motes(EGloamMote::Splash, At, FVector::UpVector, 40, 260.f, 0.8f, 1.2f, Colour); }
	}
	if (Fx) { Fx->Cue(EGloamCue::Tonic, At, 1.05f); Fx->Motes(EGloamMote::Bubble, At, FVector::UpVector, 16, 150.f, 0.7f, 1.f, Colour); }
	if (Wizard.GetCaster() && !Wizard.GetCaster()->CastRecently()) { Wizard.Perform(EGloamAct::Drink, 0.8f, 0.4f); }
	if (UGloamUi* Ui = UGloamUi::Get(this); Ui && Brew != TEXT("Calm")) { Ui->Toast(Row->Name, Colour); }
}

#undef LOCTEXT_NAMESPACE
