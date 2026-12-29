#include "Hero/GloamSecondHand.h"
#include "Rules/GloamReach.h"

#include "Gloamdelve.h"
#include "Hero/GloamHarrierKit.h"
#include "Hero/GloamHound.h"
#include "Hero/GloamKitActors.h"
#include "Hero/GloamPathSkills.h"
#include "Hero/GloamPathsHarrier.h"
#include "Hero/GloamPathsWizard.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamPowers4.h"
#include "Hero/GloamSpellCaster.h"
#include "Hero/GloamWardenKit.h"
#include "Hero/GloamWickKit.h"
#include "Hero/GloamWrightKit.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "Hero/GloamGrip.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamWizard.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

namespace GloamSecondHandLocal
{
	constexpr uint32 TurningBits = (1u << 1) | (1u << 2) | (1u << 3);       // X, Y and RB
	constexpr int32 KnownMost = 24;
	constexpr float WaitsFor = 8.f;             // a barb that is to be special waits this long for its shot
	constexpr float FletchPush = 380.f;         // Deck Hunter
	constexpr float BurnShare = 0.35f;          // Burning Anchor
	constexpr float CrossedGain = 1.6f / 0.7f;  // Barb and Wick: the crossed cut against a plain one
	constexpr float WindShare = 1.4f;           // Boiler Hand
	constexpr float WindSeconds = 3.f;
	constexpr float SendDarts = 2.f;            // Orrery Keeper
	constexpr float SendBites = 3.f;            // Trap Wright, Kennel Smith
	constexpr float CutRadius = 160.f;          // Clock Cutter
	constexpr float CutFlow = 12.f;
	constexpr float LastRadius = 150.f;         // Lantern Fitter
	constexpr float LastTension = 6.f;
	constexpr float PostWidth = 45.f;           // how thick a machine is for a blow that passes
	constexpr float ToolIn = 0.07f;
	constexpr float ToolOut = 0.14f;

	bool IsMachineSkill(EGloamSpell Spell)
	{
		switch (Spell)
		{
		case EGloamSpell::SpitterTurret:
		case EGloamSpell::ClockworkMice:
		case EGloamSpell::CoilPost:
		case EGloamSpell::WalkingEngine:
		case EGloamSpell::MagnetCrank:
		case EGloamSpell::GreatOrrery:
			return true;
		default:
			return false;
		}
	}

	// A burst that belongs to no skill, so that it counts for no other rule.
	void Flame(UGloamSpellCaster& Caster, const FVector& At, float Radius)
	{
		const FGloamCredit Credit(&Caster, EGloamSpell::None);
		FGloamHit Hit;
		Hit.Amount = Caster.PowerDamage(1.f, EGloamElement::Ember);
		Hit.Element = EGloamElement::Ember;
		Hit.Origin = At;
		Caster.Blast(At, Radius, 0.16f, Hit);
		if (UGloamFx* Fx = UGloamFx::Get(&Caster))
		{
			Fx->Burst(FVector(At.X, At.Y, 60.0), Radius * 0.7f, EGloamElement::Ember, 0.9f);
		}
	}
}

// ---------------------------------------------------------------- Rules

GloamSecondHandRules::EPeek GloamSecondHandRules::FPeekClock::Step(bool bPressed, bool bHeld, float DeltaTime)
{
	if (bPressed)
	{
		For = 0.f;
		bOpen = false;
		bWaits = bHeld;
		return bHeld ? EPeek::None : EPeek::Turn;              // down and up again within one picture
	}
	if (bWaits)
	{
		For += DeltaTime;
		if (!bHeld)
		{
			bWaits = false;
			return EPeek::Turn;                                // let go before the map came
		}
		if (For >= ShortPress)
		{
			bWaits = false;
			bOpen = true;
			return EPeek::Open;
		}
		return EPeek::None;
	}
	if (bOpen && !bHeld)
	{
		bOpen = false;
		return EPeek::Close;
	}
	return EPeek::None;
}

bool GloamSecondHandRules::FPeekClock::Hurry()
{
	const bool bNow = bWaits;
	bWaits = false;
	return bNow;
}

bool GloamSecondHandRules::Answers(FName PathId)
{
	// Breathing Orbit and Wound to Run take a second press at any time, so they never wait for it.
	static const FName Ids[] = { TEXT("StandingGlass"), TEXT("BrittleWard"), TEXT("HungStar"), TEXT("ThrownPlanets"), TEXT("DroppedAnchor"),
		TEXT("ShortSteps"), TEXT("TheWayBack"), TEXT("KnivesHome"), TEXT("SlowCandle") };
	for (const FName& Each : Ids)
	{
		if (Each == PathId)
		{
			return true;
		}
	}
	return false;
}

int32 GloamSecondHandRules::MachineLimit(bool bSecond, bool bBench)
{
	return (bSecond ? UGloamWrightKit::MostLent : UGloamWrightKit::MostMachines)
		+ (bBench ? UGloamWrightKit::MostWithBench - UGloamWrightKit::MostMachines : 0);
}

bool GloamSecondHandRules::IsFull(float Gauge, float Most, float Share)
{
	return Most > 0.f && Gauge >= Most * Share - 0.01f;
}

bool GloamSecondHandRules::Reaches(const FVector& From, const FVector& Way, float Reach, float Degrees, const FVector& Spot, float Size)
{
	const FVector To(Spot.X - From.X, Spot.Y - From.Y, 0.0);
	const double Gap = To.Size();
	if (Gap - Size > Reach)
	{
		return false;
	}
	if (Degrees >= 360.f || Gap <= Size)
	{
		return true;
	}
	const FVector Ahead = Way.GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	const double Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Ahead, To / Gap), -1.0, 1.0)));
	const double Wide = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(Size / Gap, 0.0, 1.0)));
	return Off <= Degrees * 0.5 + Wide;
}

const GloamSecondHandRules::FTool* GloamSecondHandRules::ToolOf(EGloamSpell Spell)
{
	// Hounds, gulls, mice and snares come from no tool, and a basic attack is never lent.
	static const FTool Tools[] =
	{
#include "Hero/GloamReachTools.inl"
		{ EGloamSpell::GlassLance,      TEXT("SM_HeldLampstaff"),    true,  FVector(0, 0, 8) },
		{ EGloamSpell::VoltTether,      TEXT("SM_HeldLampstaff"),    true,  FVector(0, 0, 8) },
		{ EGloamSpell::Lodestar,        TEXT("SM_HeldLampstaff"),    true,  FVector(0, 0, 8) },
		{ EGloamSpell::LittleOrrery,    TEXT("SM_HeldLampstaff"),    true,  FVector(0, 0, 8) },
		{ EGloamSpell::TidalRing,       TEXT("SM_HeldTideGlobe"),    false, FVector(2, 14, 2) },
		{ EGloamSpell::StillPool,       TEXT("SM_HeldTideGlobe"),    false, FVector(2, 14, 2) },
		{ EGloamSpell::LensWard,        TEXT("SM_HeldTideGlobe"),    false, FVector(2, 14, 2) },
		{ EGloamSpell::AnchorToss,      TEXT("SM_HeldAnchorHook"),   true,  FVector(0, 0, 26) },
		{ EGloamSpell::BellSlam,        TEXT("SM_HeldBellHammer"),   true,  FVector(0, 0, 25) },
		{ EGloamSpell::BreakerCharge,   TEXT("SM_HeldBellHammer"),   true,  FVector(0, 0, 25) },
		{ EGloamSpell::BrassGuard,      TEXT("SM_HeldBellHammer"),   true,  FVector(0, 0, 25) },
		{ EGloamSpell::Riptide,         TEXT("SM_HeldAnchorHook"),   true,  FVector(0, 0, 26) },
		{ EGloamSpell::DeepToll,        TEXT("SM_HeldBellHammer"),   true,  FVector(0, 0, 25) },
		{ EGloamSpell::FaultLine,       TEXT("SM_HeldClapperMaul"),  true,  FVector(0, 0, 28) },
		{ EGloamSpell::FanVolley,       TEXT("SM_HeldReelBow"),      false, FVector(-9, 0, 0) },
		{ EGloamSpell::BarbRain,        TEXT("SM_HeldReelBow"),      false, FVector(-9, 0, 0) },
		{ EGloamSpell::PinningHarpoon,  TEXT("SM_HeldHarpoonGun"),   true,  FVector(30, 0, 9) },
		{ EGloamSpell::SmokeLamp,       TEXT("SM_HeldSnuffLamp"),    true,  FVector(0, 0, -6) },
		{ EGloamSpell::LampToss,        TEXT("SM_HeldSnuffLamp"),    true,  FVector(0, 0, -6) },
		{ EGloamSpell::FlickerStep,     TEXT("SM_HeldWickKnives"),   true,  FVector(0, 0, 20) },
		{ EGloamSpell::HeelTurn,        TEXT("SM_HeldWickKnives"),   true,  FVector(0, 0, 20) },
		{ EGloamSpell::GutterOut,       TEXT("SM_HeldSnuffLamp"),    true,  FVector(0, 0, -6) },
		{ EGloamSpell::HookAndPull,     TEXT("SM_HeldHookKnives"),   true,  FVector(0, 0, 18) },
		{ EGloamSpell::ThousandWicks,   TEXT("SM_HeldWickKnives"),   true,  FVector(0, 0, 20) },
		{ EGloamSpell::LastLight,       TEXT("SM_HeldWickKnives"),   true,  FVector(0, 0, 20) },
		{ EGloamSpell::SpitterTurret,   TEXT("SM_HeldSpringHammer"), true,  FVector(0, 0, 21) },
		{ EGloamSpell::CoilPost,        TEXT("SM_HeldSpringHammer"), true,  FVector(0, 0, 21) },
		{ EGloamSpell::WalkingEngine,   TEXT("SM_HeldSpringHammer"), true,  FVector(0, 0, 21) },
		{ EGloamSpell::Overwind,        TEXT("SM_HeldWindingKey"),   true,  FVector(0, 0, 14) },
		{ EGloamSpell::MagnetCrank,     TEXT("SM_HeldWindingKey"),   true,  FVector(0, 0, 14) },
		{ EGloamSpell::GreatOrrery,     TEXT("SM_HeldWindingKey"),   true,  FVector(0, 0, 14) },
		{ EGloamSpell::BoreWave,        TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::SoundingBell,    TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::Undertow,        TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::FoamMantle,      TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::RimeLattice,     TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::Moonwell,        TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::DrowningSky,     TEXT("SM_HeldSaltCrook"),      true , FVector(0, 0, 8) },
		{ EGloamSpell::Crucible,        TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::CinderFan,       TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::AnvilDrop,       TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::IronApron,       TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::Quench,          TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::FurnaceMarch,    TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::WhiteHeat,       TEXT("SM_HeldAnvilHammer"),    true , FVector(0, 0, 25) },
		{ EGloamSpell::BramblePatch,    TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::SeedBurst,       TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::SporeFlight,     TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::Barkskin,        TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::RootKnot,        TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::WildOrchard,     TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::CanopyFall,      TEXT("SM_HeldBriarBow"),       false, FVector(-9, 0, 0) },
		{ EGloamSpell::ForkedSky,       TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::Cloudburst,      TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::FlashLine,       TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::StaticVeil,      TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::Thunderclap,     TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::BallLightning,   TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::SkyBreak,        TEXT("SM_HeldArcKnives"),      true , FVector(0, 0, 20) },
		{ EGloamSpell::WakeFlame,       TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
		{ EGloamSpell::BoneChime,       TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
		{ EGloamSpell::PaleRiders,      TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
		{ EGloamSpell::Shroud,          TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
		{ EGloamSpell::MourningPool,    TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
		{ EGloamSpell::LastRites,       TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
		{ EGloamSpell::FuneralPyre,     TEXT("SM_HeldMourningStaff"),  true , FVector(0, 0, 8) },
	};
	for (const FTool& Each : Tools)
	{
		if (Each.Spell == Spell)
		{
			return &Each;
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------- The caster's side

UGloamSecondHand* UGloamSpellCaster::Hand() const
{
	if (!HandNow.IsValid())
	{
		const AGloamWizard* Wizard = GetWizard();
		HandNow = Wizard ? Wizard->GetSecondHand() : nullptr;
	}
	return HandNow.Get();
}

void UGloamSpellCaster::SetSecondClass(EGloamHeroClass Which)
{
	if (Which == SecondClass)
	{
		return;
	}
	Interrupt();                                               // a skill that runs may belong to the kit that goes
	if (SecondKit)
	{
		SecondKit->Reset();
	}
	SecondClass = Which;
	SecondKit = Which != EGloamHeroClass::Count ? UGloamKit::Make(Which, this) : nullptr;
	if (SecondKit)
	{
		SecondKit->MarkSecond();
	}
	ForgetTuned();
}

bool UGloamSpellCaster::IsLent(EGloamSpell Spell) const
{
	return SecondClass != EGloamHeroClass::Count && Spell != EGloamSpell::None && GloamRules::Spell(Spell).HeroClass == SecondClass;
}

UGloamKit* UGloamSpellCaster::KitOf(EGloamSpell Spell) const
{
	return IsLent(Spell) ? SecondKit.Get() : Kit.Get();
}

float UGloamSpellCaster::GiftScale(EGloamSpell Spell) const
{
	return IsLent(Spell) ? GloamCalling::GiveShare : 1.f;
}

float UGloamSpellCaster::PriceScale(EGloamSpell Spell) const
{
	const UGloamHero* Life = IsLent(Spell) ? UGloamGameInstance::HeroOf(this) : nullptr;
	return Life ? GloamCalling::Of(Life->Data()).Gauge : 1.f;
}

// ---------------------------------------------------------------- The Clockwright's side

void UGloamWrightKit::Working(TArray<AActor*>& Out) const
{
	Out.Reset();
	for (const FSlot& Each : Machines)
	{
		if (IsWorking(Each.Thing.Get()))
		{
			Out.Add(Each.Thing.Get());
		}
	}
}

void UGloamWrightKit::MendThing(AActor* Thing, float Share)
{
	if (AGloamMachine* Stands = ::Cast<AGloamMachine>(Thing))
	{
		Stands->MendShare(Share);
	}
	else if (AGloamEngine* Walks = ::Cast<AGloamEngine>(Thing))
	{
		Walks->MendShare(Share);
	}
}

void UGloamWrightKit::SendAt(AGloamCreature* Foe, float Seconds, const AActor* Thing)
{
	const UWorld* World = GetWorld();
	if (!World || !IsValid(Foe) || !Foe->IsUp())
	{
		return;
	}
	const double Now = World->GetTimeSeconds();
	const bool bAll = Thing == nullptr;
	Orders.RemoveAll([Now, Thing, bAll](const FOrder& Each)
	{
		return Each.Until <= Now || !Each.Foe.IsValid() || bAll || (!Each.bAll && Each.Thing.Get() == Thing);
	});
	FOrder& Order = Orders.AddDefaulted_GetRef();
	Order.Thing = Thing;
	Order.Foe = Foe;
	Order.Until = Now + Seconds;
	Order.bAll = bAll;
}

AGloamCreature* UGloamWrightKit::SentAt(const AActor* Thing, const FVector& From, float Range) const
{
	const UWorld* World = Orders.Num() > 0 ? GetWorld() : nullptr;
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	for (int32 Index = World ? Orders.Num() - 1 : -1; Index >= 0; --Index)
	{
		const FOrder& Order = Orders[Index];
		AGloamCreature* Foe = Order.Foe.Get();
		if (Order.Until > Now && Foe && Foe->IsUp() && (Order.bAll || Order.Thing.Get() == Thing)
			&& FVector::Dist2D(Foe->GetActorLocation(), From) <= Range + GloamKitLib::RadiusOf(Foe)
			&& GloamKitLib::OpenBetween(this, From, Foe->GetActorLocation()))
		{
			return Foe;
		}
	}
	return nullptr;
}

void UGloamWrightKit::TidyTraps(bool bAll)
{
	UGloamFx* Fx = TrapArcs.Num() > 0 ? UGloamFx::Get(this) : nullptr;
	for (int32 Index = TrapArcs.Num() - 1; Index >= 0; --Index)
	{
		const AActor* End = TrapArcs[Index].To.Get();
		const AGloamSnare* Snare = ::Cast<AGloamSnare>(End);
		const bool bStands = End && !End->IsActorBeingDestroyed() && (!Snare || Snare->IsOpen());
		if (bAll || !bStands || !IsWorking(TrapArcs[Index].From.Get()))
		{
			if (Fx)
			{
				Fx->EndPool(TrapArcs[Index].Look);
			}
			TrapArcs.RemoveAtSwap(Index);
			WeaveLeft = 0.f;                                   // the post may stand alone now
		}
	}
}

void UGloamWrightKit::WeaveTraps(const TArray<AGloamCoil*, TInlineAllocator<12>>& Standing)
{
	if (Standing.Num() == 0 || !UGloamSecondHand::TrapsCount(Caster))
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	constexpr int32 MostArcs = 12;
	UGloamFx* Fx = UGloamFx::Get(this);
	const auto Join = [this, Fx, &Standing](AActor* Trap)
	{
		for (AGloamCoil* Post : Standing)
		{
			const bool bKnown = TrapArcs.ContainsByPredicate([Post, Trap](const FStray& Each) { return Each.From.Get() == Post && Each.To.Get() == Trap; });
			if (bKnown || TrapArcs.Num() >= MostArcs || FVector::Dist2D(Post->GetActorLocation(), Trap->GetActorLocation()) > Post->GetPlan().Range
				|| !GloamKitLib::OpenBetween(this, Post->GetActorLocation(), Trap->GetActorLocation()))
			{
				continue;
			}
			FStray& Arc = TrapArcs.AddDefaulted_GetRef();
			Arc.From = Post;
			Arc.To = Trap;
			Arc.Look = Fx ? Fx->Chain(Post->Tip(), Trap->GetRootComponent(), Post->GetPlan().Hit.Element) : 0;
			WebBeat = FMath::Min(WebBeat, 0.15f);
		}
	};
	for (TActorIterator<AGloamSnare> It(World); It; ++It)
	{
		if (It->IsOpen())
		{
			Join(*It);
		}
	}
	for (TActorIterator<AGloamThrownNet> It(World); It; ++It)
	{
		if (It->IsSpread())
		{
			Join(*It);
		}
	}
}

void UGloamWrightKit::BeatTraps(TArray<AGloamCreature*>& Victims, float HalfWidth, EGloamElement Element)
{
	UGloamFx* Fx = TrapArcs.Num() > 0 ? UGloamFx::Get(this) : nullptr;
	for (const FStray& Each : TrapArcs)
	{
		const AGloamCoil* Post = Each.From.Get();
		const AActor* Trap = Each.To.Get();
		if (!Post || !Trap)
		{
			continue;
		}
		for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, Post->GetActorLocation(), Trap->GetActorLocation(), HalfWidth))
		{
			Victims.AddUnique(Foe);
		}
		if (Fx && Post->Tip())
		{
			Fx->Beam(Post->Tip()->GetComponentLocation(), Trap->GetActorLocation() + FVector(0.0, 0.0, 12.0), 11.f, 0.16f, Element);
		}
	}
}

// ---------------------------------------------------------------- The hand

UGloamSecondHand::UGloamSecondHand()
{
	PrimaryComponentTick.bCanEverTick = true;                  // for the tool of light; all else is driven by the caster
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

UGloamSecondHand* UGloamSecondHand::Get(const AGloamWizard* Who)
{
	return Who ? Who->GetSecondHand() : nullptr;
}

UGloamSecondHand* UGloamSecondHand::Of(const UGloamSpellCaster* Caster)
{
	UGloamSecondHand* Found = Caster ? Caster->Hand() : nullptr;
	return Found && Found->IsReady() ? Found : nullptr;
}

AGloamWizard* UGloamSecondHand::Me() const
{
	return Cast<AGloamWizard>(GetOwner());
}

UGloamSpellCaster* UGloamSecondHand::Mine() const
{
	const AGloamWizard* Who = Me();
	return Who ? Who->GetCaster() : nullptr;
}

UGloamWrightKit* UGloamSecondHand::Wright() const
{
	const UGloamSpellCaster* Caster = Mine();
	return Caster ? Caster->FindKit<UGloamWrightKit>() : nullptr;
}

bool UGloamSecondHand::IsBorrowed(EGloamSpell Spell) const
{
	return IsReady() && Spell != EGloamSpell::None && GloamRules::Spell(Spell).HeroClass == Second;
}

EGloamSpell UGloamSecondHand::Shown(int32 Button) const
{
	const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
	if (!Life || Button < 0 || Button >= GloamConst::SpellButtons)
	{
		return EGloamSpell::None;
	}
	const EGloamSpell Lent = OnBit(Button + 1);
	return Lent != EGloamSpell::None ? Lent : Life->SpellOn(Button);
}

EGloamSpell UGloamSecondHand::Hidden(int32 Place) const
{
	const UGloamHero* Life = IsReady() ? UGloamGameInstance::HeroOf(this) : nullptr;
	if (!Life || Place < 0 || Place >= GloamCalling::Places)
	{
		return EGloamSpell::None;
	}
	return bUp ? Life->SpellOn(Place) : Life->SecondOn(Place);
}

EGloamSpell UGloamSecondHand::OnBit(int32 Bit) const
{
	const UGloamHero* Life = bUp && Bit >= 1 && Bit <= GloamCalling::Places ? UGloamGameInstance::HeroOf(this) : nullptr;
	return Life ? Life->SecondOn(Bit - 1) : EGloamSpell::None;
}

bool UGloamSecondHand::HasPath(EGloamSpell Spell) const
{
	const UGloamSpellCaster* Caster = Mine();
	return Caster && Caster->Paths && Caster->Paths->Takes(Spell);
}

bool UGloamSecondHand::WaitsForAgain(int32 Place) const
{
	const EGloamSpell Spell = Hidden(Place);
	const UGloamSpellCaster* Caster = Spell != EGloamSpell::None ? Mine() : nullptr;
	const UGloamHero* Life = Caster && Caster->Paths ? UGloamGameInstance::HeroOf(this) : nullptr;
	return Life && Caster->Paths->IsBusy(Spell) && GloamSecondHandRules::Answers(GloamPaths::Row(Spell, Life->PathOf(Spell)).Id);
}

bool UGloamSecondHand::PressAgain(int32 Bit)
{
	if (Bit < 1 || Bit > GloamCalling::Places || !WaitsForAgain(Bit - 1))
	{
		return false;
	}
	if (!Mine()->Paths->Press(Hidden(Bit - 1)))
	{
		return false;
	}
	Swallowed |= 1u << Bit;                                    // the button stays down a moment longer and must not cast the skill that is up
	return true;
}

uint32 UGloamSecondHand::Sift(uint32 Held)
{
	Swallowed &= Held;                                         // let go once, it is an ordinary button again
	return Held & ~Swallowed;
}

bool UGloamSecondHand::Waits() const
{
	const UGloamSpellCaster* Caster = Mine();
	if (!Caster)
	{
		return false;
	}
	const EGloamSpell Now = Caster->CastingNow();
	return Caster->HeldSkill() != EGloamSpell::None
		|| (Now != EGloamSpell::None && Caster->IsWindingUp() && (Now == EGloamSpell::Riptide || (Caster->Paths && Caster->Paths->IsHeld(Now))));
}

void UGloamSecondHand::Turn()
{
	const AGloamWizard* Who = Me();
	if (!IsReady() || !Who || !Who->IsUp())
	{
		return;
	}
	if (Waits())
	{
		bWish = !bWish;                                        // a second press takes the wish back
		return;
	}
	TurnNow(false);
}

void UGloamSecondHand::TurnNow(bool bByItself)
{
	bUp = !bUp;
	bWish = false;
	bBack = false;
	if (const UGloamSpellCaster* Caster = Mine())
	{
		Swallowed |= Caster->HeldNow & GloamSecondHandLocal::TurningBits;
	}
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->CueUi(EGloamCue::UiMove);
	}
	if (!bByItself)
	{
		GloamKitLib::Buzz(this, 0.22f, 0.05f);
	}
	OnTurned.Broadcast();
}

void UGloamSecondHand::HeroChanged()
{
	UGloamSpellCaster* Caster = Mine();
	const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
	if (!Caster || !Life)
	{
		return;
	}
	const FGloamHeroSave& Data = Life->Data();
	const EGloamHeroClass Now = GloamCalling::MayChoose(Data) && Data.Calling != Data.HeroClass ? Data.Calling : EGloamHeroClass::Count;
	const bool bOther = Now != Second || Data.HeroClass != First;
	bool bThree = false;
	for (int32 Place = 0; Place < GloamCalling::Places; ++Place)
	{
		const EGloamSpell Lent = Now != EGloamHeroClass::Count ? Life->SecondOn(Place) : EGloamSpell::None;
		bThree |= Lent != Three[Place];
		Three[Place] = Lent;
	}
	First = Data.HeroClass;
	Second = Now;
	if (bOther)
	{
		Caster->SetSecondClass(Second);
	}
	else if (bThree && Caster->GetSecondKit())
	{
		Caster->Interrupt();
		Caster->GetSecondKit()->Reset();                       // what a skill made that has left goes with it
	}
	if (bOther || bThree)
	{
		Reset();
		if (bUp && !IsReady())
		{
			bUp = false;
		}
		OnTurned.Broadcast();                                  // the plates show something else now
	}
}

void UGloamSecondHand::Reset()
{
	HideTool();
	bWish = false;
	bBack = false;
	Swallowed = 0;
	Known.Reset();
	bFilled = false;
	QuickLeft = 0.f;
	PaidFor = EGloamSpell::None;
	PaidCost = 0.f;
	Owed = 0.f;
	bGoingOff = false;
	bHalfDue = false;
	bLoud = false;
	for (int32 Place = 0; Place < GloamCalling::Places; ++Place)
	{
		Crowd[Place].Reset();
		bCrowdPaid[Place] = false;
	}
	bDodgePaid = false;
	NextElement = EGloamElement::Count;
	NextLeft = 0.f;
	SureLeft = 0.f;
	CutRest = 0.f;
}

void UGloamSecondHand::Step(float DeltaTime)
{
	if (!IsReady())
	{
		return;
	}
	Clock += DeltaTime;
	SignRest -= DeltaTime;
	CutRest -= DeltaTime;
	QuickLeft = FMath::Max(QuickLeft - DeltaTime, 0.f);
	SureLeft = FMath::Max(SureLeft - DeltaTime, 0.f);
	NextLeft = FMath::Max(NextLeft - DeltaTime, 0.f);
	UGloamSpellCaster* Caster = Mine();
	if (!Caster)
	{
		return;
	}
	if (Owed > 0.f)
	{
		Caster->GainMana(Owed);
		Owed = 0.f;
	}
	for (int32 Index = Known.Num() - 1; Index >= 0; --Index)
	{
		FKnown& Each = Known[Index];
		const AGloamCreature* Who = Each.Who.Get();
		if (!Who || !Who->IsUp() || (Each.LentUntil < Clock && Each.PulledUntil < Clock))
		{
			Known.RemoveAtSwap(Index, EAllowShrinking::No);
		}
		else if (!Who->IsRootedNow())
		{
			Each.bPaid = false;                                // the next hold counts anew
		}
	}
	if (bWish && !Waits())
	{
		TurnNow(false);
	}
	else if (bBack && !Waits() && Caster->CastingNow() == EGloamSpell::None)
	{
		bBack = false;
		if (bUp)
		{
			TurnNow(true);
		}
	}
}

// ---------------------------------------------------------------- Who is known

UGloamSecondHand::FKnown& UGloamSecondHand::Know(AGloamCreature& Who)
{
	for (FKnown& Each : Known)
	{
		if (Each.Who.Get() == &Who)
		{
			return Each;
		}
	}
	if (Known.Num() >= GloamSecondHandLocal::KnownMost)
	{
		Known.RemoveAt(0, EAllowShrinking::No);
	}
	FKnown& New = Known.AddDefaulted_GetRef();
	New.Who = &Who;
	return New;
}

const UGloamSecondHand::FKnown* UGloamSecondHand::Knows(const AGloamCreature& Who) const
{
	return Known.FindByPredicate([&Who](const FKnown& Each) { return Each.Who.Get() == &Who; });
}

bool UGloamSecondHand::IsHeldByLent(const AGloamCreature& Who) const
{
	const FKnown* Row = Who.IsRootedNow() ? Knows(Who) : nullptr;
	return Row && Row->LentUntil >= Clock;
}

void UGloamSecondHand::Sign(const FVector& At, EGloamElement Element, float Size)
{
	++Worked;
	if (SignRest > 0.f)
	{
		return;
	}
	SignRest = 0.12f;
	if (UGloamFx* Fx = UGloamFx::Get(this))
	{
		Fx->Ring(FVector(At.X, At.Y, 0.0), Size, 0.24f, Element);
		Fx->Motes(EGloamMote::Glint, UGloamSpellCaster::Raised(At), FVector::UpVector, 7, 170.f, 0.9f, 0.9f, GloamRules::Class(Second).GaugeColour);
	}
}

// ---------------------------------------------------------------- Around a cast

float UGloamSecondHand::RateOf(EGloamSpell Spell) const
{
	// Quiet Lantern
	return QuickLeft > 0.f && !IsBorrowed(Spell) && Has(EGloamHeroClass::Wizard, EGloamHeroClass::Wickblade) ? GloamSecondHandRules::QuickRate : 1.f;
}

float UGloamSecondHand::LoadOf(EGloamSpell Spell) const
{
	// Lamplit Bell. With a path the seals or moths come in its place.
	return bFilled && Spell == EGloamSpell::LampDart && !HasPath(Spell) && Has(EGloamHeroClass::Wizard, EGloamHeroClass::Bellwarden)
		? GloamSecondHandRules::FillShare : 1.f;
}

void UGloamSecondHand::Began(EGloamSpell Spell)
{
	AGloamWizard* Who = Me();
	const UGloamSpellCaster* Caster = Mine();
	if (!IsReady() || !Who || !Caster)
	{
		return;
	}
	if (!IsBorrowed(Spell))
	{
		HideTool();                                            // the own weapon is needed again
		if (QuickLeft > 0.f && RateOf(Spell) > 1.f && Spell != EGloamSpell::LampDart)
		{
			QuickLeft = 0.f;                                   // darts share in it, the first real spell uses it up
			Sign(Who->GetActorLocation(), EGloamElement::Ember);
		}
		return;
	}
	const float Whole = FMath::Max(Caster->Casting.End, 0.25f);
	if (UGloamBody* Body = Who->GetBody(); Body && Body->Acting() == EGloamAct::None)
	{
		// This body has no clip for the borrowed act. Its own cast does as well.
		const GloamSecondHandRules::FTool* Row = GloamSecondHandRules::ToolOf(Spell);
		Who->Perform(Row && !Row->bRight ? EGloamAct::CastBoth : EGloamAct::CastOne, Whole, FMath::Clamp(Caster->Casting.Lead / Whole, 0.f, 1.f));
	}
	ShowTool(Spell, FMath::Max(Whole, 0.45f));
}

void UGloamSecondHand::Opens(EGloamSpell Spell)
{
	const AGloamWizard* Who = Me();
	UGloamSpellCaster* Caster = Mine();
	if (!IsReady() || !Who || !Caster)
	{
		return;
	}
	if (!IsBorrowed(Spell))
	{
		if (!Caster->IsBasic(Spell))
		{
			PaidFor = Spell;
			PaidCost = 0.f;
			bGoingOff = true;
			bHalfDue = false;
		}
		return;
	}
	bDodgePaid = false;
	bLoud = Has(EGloamHeroClass::Wickblade, EGloamHeroClass::Bellwarden)
		&& GloamSecondHandRules::IsFull(Who->GetMana(), Who->GetMaxMana(), GloamSecondHandRules::FlowShare);
	for (int32 Place = 0; Place < GloamCalling::Places; ++Place)
	{
		if (Three[Place] == Spell)
		{
			Crowd[Place].Reset();
			bCrowdPaid[Place] = false;
		}
	}
	if (Spell == EGloamSpell::HoundCall)
	{
		if (UGloamHarrierKit* Kennel = Cast<UGloamHarrierKit>(Caster->GetSecondKit()))
		{
			Kennel->LendHound(Caster->Numbers(Spell).Seconds); // it has to be there before it can be sent
		}
	}
	if (UGloamWickKit* Wick = Cast<UGloamWickKit>(Caster->GetKit()))
	{
		Wick->LentOpens(Spell);
	}
}

void UGloamSecondHand::Closes(EGloamSpell Spell, bool bDone, float Paid)
{
	UGloamSpellCaster* Caster = Mine();
	AGloamWizard* Who = Me();
	if (!IsReady() || !Caster || !Who)
	{
		return;
	}
	if (!IsBorrowed(Spell))
	{
		if (Spell == EGloamSpell::LampDart && bDone && !HasPath(Spell))
		{
			bFilled = false;
		}
		if (bGoingOff && PaidFor == Spell)
		{
			PaidCost = bDone ? FMath::Max(Paid, 0.f) : 0.f;
			if (bHalfDue)
			{
				Owed += PaidCost * 0.5f;
				PaidCost = 0.f;
			}
			bGoingOff = false;
			bHalfDue = false;
		}
		return;
	}
	if (UGloamWickKit* Wick = Cast<UGloamWickKit>(Caster->GetKit()))
	{
		Wick->LentCloses(Spell, bDone);
	}
	if (!bDone || !Who->IsUp())
	{
		return;
	}
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	bBack = Game && Game->GetOptions().bHandTurnsBack;

	using EClass = EGloamHeroClass;
	if (First >= EClass::Tidecaller || Second >= EClass::Tidecaller)
	{
		// Borrowed skills pay on return from this call. Owed is handed out after that,
		// so the user can still recover gauge when casting from full.
		const FGloamCredit Credit(Caster, EGloamSpell::None);
		const FVector Here = GloamKitLib::FeetOf(Who);
		if (First == EClass::Wizard || First == EClass::Wickblade) { Who->Heal(0.02f * Who->GetMaxHealth()); }
		else { Owed += 4.f; }
		if (GloamReach::Is(Second))
		{
			const int32 District = GloamReach::Index(Second) / 5;
			FGloamHit Burst;
			Burst.Origin = Here;
			Burst.Element = GloamReach::Crew(Second).Primary;
			Burst.Amount = Caster->PowerDamage(.34f, Burst.Element);
			Burst.PushSpeed = District == 1 ? 560.f : District == 2 ? -530.f : 0.f;
			Caster->Blast(Here, 350.f, .29f, Burst);
			if (District == 0) { Caster->TimedWard(.07f, 3.f); }
			if (District == 3) { Who->Heal(Who->GetMaxHealth() * .04f); }
			if (District==5) { Owed+=9.f; }
			if (District==8)
			{
				TWeakObjectPtr<UGloamSpellCaster> ActiveCaster=Caster;
				Caster->Later(.42f,[ActiveCaster,Here,Burst]()
				{
					if (ActiveCaster.IsValid()) { ActiveCaster->Blast(Here,415.f,.25f,Burst); }
				});
			}
			if (District==4 || District==6 || District==7 || District==9)
			{
				TArray<AGloamCreature*> Group;
				Caster->Gather(Here,350.f,Group);
				for (auto* Foe:Group)
				{
					if (!IsValid(Foe) || !Foe->IsUp() || !Caster->CanSee(Here,Foe)) { continue; }
					if (District==4) { Foe->ChillFor(2.3f); }
					if (District==6) { Foe->Weaken(.19f,3.f); }
					if (District==7) { Foe->Root(1.f); }
					if (District==9) { Foe->ExposeFor(3.f); }
				}
			}
		}
		if (Second == EClass::Wizard) { Caster->TimedWard(0.06f, 3.f); }
		if (Second == EClass::Clockwright) { Owed += 6.f; }
		if (Second == EClass::Thornkeeper) { Who->Heal(0.03f * Who->GetMaxHealth()); }
		if (Second == EClass::Gravebinder && Who->HealthFraction() < 0.5f) { Who->Heal(0.05f * Who->GetMaxHealth()); }
		if (Second == EClass::Tidecaller || Second == EClass::Ashsmith)
		{
			FGloamHit Burst;
			Burst.Origin = Here;
			Burst.Element = Second == EClass::Tidecaller ? EGloamElement::Brine : EGloamElement::Ember;
			Burst.Amount = Caster->PowerDamage(0.38f, Burst.Element);
			Caster->Blast(Here, 320.f, 0.3f, Burst);
		}
		if (Second == EClass::Bellwarden || Second == EClass::Wickblade)
		{
			TArray<AGloamCreature*> Victims;
			Caster->Gather(Here, 300.f, Victims);
			for (AGloamCreature* Victim : Victims)
			{
				if (!IsValid(Victim) || !Victim->IsUp() || !Caster->CanSee(Here, Victim)) { continue; }
				if (Second == EClass::Wickblade) { Victim->Weaken(0.15f, 3.f); }
				else
				{
					FGloamHit Push;
					Push.Origin = Here;
					Push.PushSpeed = 650.f;
					Push.bStatus = false;
					Victim->TakeHit(Push, Who);
				}
			}
		}
		if (Second == EClass::Harrier || Second == EClass::Stormrunner)
		{
			const float Range = Second == EClass::Harrier ? 700.f : 800.f;
			TArray<AGloamCreature*> Victims;
			Caster->Gather(Here, Range, Victims);
			AGloamCreature* Closest = nullptr;
			double Gap = TNumericLimits<double>::Max();
			for (AGloamCreature* Victim : Victims)
			{
				const double Distance = FVector::DistSquared2D(Victim->GetActorLocation(), Here);
				if (Distance < Gap && Caster->CanSee(Here, Victim)) { Closest = Victim; Gap = Distance; }
			}
			if (Closest)
			{
				if (Second == EClass::Harrier) { Closest->Root(1.f); }
				else { Caster->Jolt(Closest); }
			}
		}
		return;
	}
	if (Has(EClass::Wizard, EClass::Wickblade))
	{
		QuickLeft = GloamSecondHandRules::QuickFor;
	}
	else if (Has(EClass::Harrier, EClass::Wizard))
	{
		const EGloamElement Element = Caster->ElementOf(Spell);
		if (Element != EGloamElement::Force)                   // plain light has nothing to give to a barb
		{
			NextElement = Element;
			NextLeft = GloamSecondHandLocal::WaitsFor;
		}
	}
	else if (Has(EClass::Harrier, EClass::Wickblade))
	{
		SureLeft = GloamSecondHandLocal::WaitsFor;
	}
	else if (Has(EClass::Clockwright, EClass::Wizard))
	{
		CopyBySky(Spell);
	}
	else if (Has(EClass::Clockwright, EClass::Bellwarden))
	{
		MendAll();
	}
}

// ---------------------------------------------------------------- Around a blow

bool UGloamSecondHand::Sharpen(AGloamCreature& Victim, FGloamHit& Hit, EGloamSpell Which)
{
	UGloamSpellCaster* Caster = Mine();
	const AGloamWizard* Who = Me();
	if (!IsReady() || !Caster || !Who || Which == EGloamSpell::None)
	{
		return false;
	}
	using EClass = EGloamHeroClass;
	using ESpell = EGloamSpell;
	const bool bLent = IsBorrowed(Which);
	if (Second == EClass::Wickblade)
	{
		// Gutter Out and Heel Turn sharpen the next blow whatever deals it, but not that of a machine.
		UGloamWickKit* Wick = Cast<UGloamWickKit>(Caster->GetSecondKit());
		return Wick && !GloamSecondHandLocal::IsMachineSkill(Which) && Wick->Sharpen(&Victim, Hit);
	}
	const AGloamFoe* Foe = Cast<AGloamFoe>(&Victim);
	if (Which == ESpell::MaulSwing && Has(EClass::Bellwarden, EClass::Harrier))
	{
		// Pier Warden. The third blow is told by its push, which some weapons change.
		const float Third = FMath::Max(UGloamPowers4::Push(Caster, 360.f), 1.f);
		if (Hit.PushSpeed >= Third && IsHeldByLent(Victim))
		{
			Hit.bStagger = true;
			Hit.StaggerExtra += GloamSecondHandRules::StaggerMore;
			Sign(Victim.GetActorLocation(), EGloamElement::Force, 130.f);
		}
	}
	else if ((Which == ESpell::BarbShot || Which == ESpell::FanVolley) && Has(EClass::Harrier, EClass::Bellwarden))
	{
		// Deck Hunter
		if (Hit.bStatus && FVector::Dist2D(Victim.GetActorLocation(), Who->GetActorLocation()) <= GloamSecondHandRules::NearShot + GloamKitLib::RadiusOf(&Victim))
		{
			Hit.PushSpeed = FMath::Max(Hit.PushSpeed, GloamSecondHandLocal::FletchPush);
			Hit.Origin = Who->FloorPoint();
			Sign(Victim.GetActorLocation(), EGloamElement::Force);
		}
	}
	else if (bLent && bLoud && Has(EClass::Wickblade, EClass::Bellwarden))
	{
		// Loud Shadow
		if (Hit.bStatus && !Hit.bStagger && Foe && !UGloamGuard::IsLarge(*Foe))
		{
			Hit.bStagger = true;
			Sign(Victim.GetActorLocation(), EGloamElement::Force);
		}
	}
	else if (Which == ESpell::WickCut && Has(EClass::Wickblade, EClass::Harrier))
	{
		// Barb and Wick
		const UGloamWickKit* Wick = Cast<UGloamWickKit>(Caster->GetKit());
		const float Crossed = FMath::Max(UGloamPowers4::Push(Caster, 260.f), 100.f);
		if (Hit.bStatus && Hit.PushSpeed < Crossed * 0.6f && (Victim.IsRootedNow() || (Wick && Wick->IsBleeding(&Victim))))
		{
			Hit.Amount *= GloamSecondHandLocal::CrossedGain;
			Hit.PushSpeed = Crossed;
			if (Caster->RankOf(Which) >= 5 && Hit.Element == EGloamElement::Force)
			{
				Hit.Element = EGloamElement::Ember;
			}
			Sign(Victim.GetActorLocation(), EGloamElement::Ember);
		}
	}
	return false;
}

void UGloamSecondHand::Struck(AGloamCreature& Victim, const FGloamHit& Hit, EGloamSpell Which)
{
	AGloamWizard* Who = Me();
	UGloamSpellCaster* Caster = Mine();
	if (!IsReady() || !Who || !Caster || Which == EGloamSpell::None)
	{
		return;
	}
	using EClass = EGloamHeroClass;
	using ESpell = EGloamSpell;
	const bool bLent = IsBorrowed(Which);
	if (bLent)
	{
		Know(Victim).LentUntil = Clock + GloamSecondHandRules::RememberFor;
	}

	if (Has(EClass::Wizard, EClass::Bellwarden))
	{
		if (bLent && !bFilled)
		{
			bFilled = true;                                    // Lamplit Bell
			Who->GlowHand(EGloamElement::Ember, 0.8f);
			Sign(Who->GetActorLocation(), EGloamElement::Ember);
		}
	}
	else if (Has(EClass::Wizard, EClass::Harrier))
	{
		// Snare and Star
		if (!bLent && Which == PaidFor && IsHeldByLent(Victim) && (bGoingOff ? !bHalfDue : PaidCost > 0.f))
		{
			FKnown& Row = Know(Victim);
			if (!Row.bPaid)
			{
				Row.bPaid = true;
				bHalfDue = bGoingOff;
				if (!bGoingOff)
				{
					Owed += PaidCost * 0.5f;
					PaidCost = 0.f;
				}
				Sign(Victim.GetActorLocation(), EGloamElement::Volt, 120.f);
			}
		}
	}
	else if (Has(EClass::Wizard, EClass::Clockwright))
	{
		// Orrery Keeper
		UGloamWrightKit* Works = Which == ESpell::LampDart ? Wright() : nullptr;
		if (Works && Works->CountMachines() > 0)
		{
			TArray<AActor*> All;
			Works->Working(All);
			const AActor* Best = nullptr;
			double Closest = TNumericLimits<double>::Max();
			for (const AActor* Each : All)
			{
				const AGloamMachine* Stands = Cast<AGloamMachine>(Each);
				const double Gap = FVector::Dist2D(Each->GetActorLocation(), Victim.GetActorLocation());
				if (Gap < Closest && (!Stands || Stands->GetKind() == EGloamMachine::Turret))      // posts and magnets do not aim
				{
					Closest = Gap;
					Best = Each;
				}
			}
			if (Best)
			{
				Works->SendAt(&Victim, GloamSecondHandLocal::SendDarts, Best);
				Sign(Best->GetActorLocation(), EGloamElement::Volt, 60.f);
			}
		}
	}
	else if (Has(EClass::Bellwarden, EClass::Wizard))
	{
		// Tide Bell
		for (int32 Place = 0; bLent && Place < GloamCalling::Places; ++Place)
		{
			if (Three[Place] != Which || bCrowdPaid[Place])
			{
				continue;
			}
			Crowd[Place].AddUnique(TWeakObjectPtr<AGloamCreature>(&Victim));
			if (Crowd[Place].Num() >= GloamSecondHandRules::CrowdOf)
			{
				bCrowdPaid[Place] = true;
				Caster->GainMana(GloamSecondHandRules::CrowdGift);
				Sign(Who->GetActorLocation(), EGloamElement::Brine, 140.f);
			}
		}
	}
	else if (Has(EClass::Bellwarden, EClass::Wickblade))
	{
		// Burning Anchor
		const UGloamHero* Life = Which == ESpell::FlickerStep && HasPath(Which) ? UGloamGameInstance::HeroOf(this) : nullptr;
		const bool bSwapped = Life && GloamPaths::Row(Which, Life->PathOf(Which)).Id == FName(TEXT("ChangedPlaces"));
		if (Hit.PushSpeed < 0.f || Which == ESpell::HookAndPull || bSwapped)
		{
			Know(Victim).PulledUntil = Clock + GloamSecondHandRules::PulledFor;
		}
		else if (const FKnown* Row = Which == ESpell::MaulSwing ? Knows(Victim) : nullptr; Row && Row->PulledUntil >= Clock)
		{
			Know(Victim).PulledUntil = -1.f;
			Sign(Victim.GetActorLocation(), EGloamElement::Ember, 120.f);
			const TWeakObjectPtr<UGloamSpellCaster> Weak(Caster);
			const TWeakObjectPtr<AGloamCreature> Burns(&Victim);
			const FGloamCredit Credit(Caster, ESpell::None);   // Later keeps it: the fire belongs to no skill
			Caster->Later(0.06f, [Weak, Burns]()
			{
				if (Weak.IsValid() && Burns.IsValid() && Burns->IsUp())
				{
					FGloamHit Fire;
					Fire.Amount = Weak->PowerDamage(GloamSecondHandLocal::BurnShare, EGloamElement::Ember);
					Fire.Element = EGloamElement::Ember;
					Fire.Origin = Burns->GetActorLocation();
					Weak->Strike(Burns.Get(), Fire);
				}
			});
		}
	}
	else if (Has(EClass::Harrier, EClass::Bellwarden))
	{
		// Deck Hunter
		if (bLent && Hit.bStagger && !bDodgePaid && (Who->DodgesReady < 1 || Who->DodgeLeft > 0.f))
		{
			bDodgePaid = true;
			Who->DodgesReady = 2;                              // the wizard cuts it to what the hero may have
			Who->DodgeLeft = 0.f;
			Sign(Who->GetActorLocation(), EGloamElement::Brine);
		}
	}
}

// ---------------------------------------------------------------- What the kits ask

bool UGloamSecondHand::Fletch(UGloamSpellCaster* Caster, const FGloamBarbPlan& Plan, FGloamBarbPlan& OutChanged)
{
	UGloamSecondHand* Knot = Of(Caster);
	if (!Knot || Plan.bFromFoe || Knot->First != EGloamHeroClass::Harrier)
	{
		return false;
	}
	const EGloamSpell By = Caster->ByNow().Spell;
	if (By != EGloamSpell::None && GloamRules::Spell(By).HeroClass != EGloamHeroClass::Harrier)
	{
		return false;                                          // a borrowed skill that throws something the same way
	}
	if (Knot->NextLeft > 0.f && Knot->NextElement != EGloamElement::Count)
	{
		OutChanged = Plan;                                     // Storm Fletcher
		OutChanged.Hit.Element = Knot->NextElement;
		OutChanged.Hit.bStatus = true;
		Knot->NextElement = EGloamElement::Count;              // cleared before the barb is asked for a second time
		Knot->NextLeft = 0.f;
		Knot->Sign(Plan.From, OutChanged.Hit.Element, 70.f);
		return true;
	}
	if (Knot->SureLeft > 0.f)
	{
		OutChanged = Plan;                                     // Night Poacher
		OutChanged.bSureCrit = true;
		Knot->SureLeft = 0.f;
		Knot->Sign(Plan.From, EGloamElement::Volt, 70.f);
		return true;
	}
	return false;
}

int32 UGloamSecondHand::TakeFill(const UGloamSpellCaster* Caster, int32 Usual)
{
	UGloamSecondHand* Knot = Of(Caster);
	if (!Knot || !Knot->bFilled || !Knot->Has(EGloamHeroClass::Wizard, EGloamHeroClass::Bellwarden))
	{
		return Usual;
	}
	Knot->bFilled = false;
	++Knot->Worked;
	return FMath::Max(Usual, GloamSecondHandRules::FillCount);
}

void UGloamSecondHand::MaulMet(const UGloamSpellCaster* Caster, const FVector& From, const FVector& Way, float Reach, float Degrees)
{
	UGloamSecondHand* Knot = Of(Caster);
	UGloamWrightKit* Kit = Knot && Knot->Has(EGloamHeroClass::Bellwarden, EGloamHeroClass::Clockwright) ? Knot->Wright() : nullptr;
	if (!Kit)
	{
		return;
	}
	TArray<AActor*> All;
	Kit->Working(All);
	for (AActor* Each : All)
	{
		if (GloamSecondHandRules::Reaches(From, Way, Reach, Degrees, Each->GetActorLocation(), GloamSecondHandLocal::PostWidth))
		{
			Kit->Works.Wind(Each, GloamSecondHandLocal::WindShare, GloamSecondHandLocal::WindSeconds);
			Knot->Sign(Each->GetActorLocation(), EGloamElement::Volt, 80.f);
			GloamKitLib::Say(Caster, EGloamCue::GuardHit, Each->GetActorLocation(), 1.35f);
		}
	}
}

void UGloamSecondHand::CutAir(const UGloamSpellCaster* Caster, const FVector& From, const FVector& Way, float Reach, float Degrees, EGloamSpell Which)
{
	UGloamSecondHand* Knot = Of(Caster);
	UGloamWrightKit* Kit = Knot && Knot->CutRest <= 0.f && Knot->Has(EGloamHeroClass::Wickblade, EGloamHeroClass::Clockwright) ? Knot->Wright() : nullptr;
	if (!Kit || Knot->IsBorrowed(Which))
	{
		return;
	}
	TArray<AActor*> All;
	Kit->Working(All);
	for (const AActor* Each : All)
	{
		if (!GloamSecondHandRules::Reaches(From, Way, Reach, Degrees, Each->GetActorLocation(), GloamSecondHandLocal::PostWidth))
		{
			continue;
		}
		Knot->CutRest = 1.f;
		++Knot->Worked;
		UGloamSpellCaster* Own = Knot->Mine();
		GloamSecondHandLocal::Flame(*Own, GloamKitLib::FeetOf(Each), GloamSecondHandLocal::CutRadius);
		Own->GainMana(GloamSecondHandLocal::CutFlow);
		return;
	}
}

void UGloamSecondHand::Bitten(const UGloamSpellCaster* Caster, AGloamCreature* Victim)
{
	UGloamSecondHand* Knot = Of(Caster);
	if (!Knot || !IsValid(Victim) || !(Knot->Has(EGloamHeroClass::Harrier, EGloamHeroClass::Clockwright) || Knot->Has(EGloamHeroClass::Clockwright, EGloamHeroClass::Harrier)))
	{
		return;
	}
	UGloamWrightKit* Kit = Knot->Wright();
	TArray<AActor*> All;
	if (Kit)
	{
		Kit->Working(All);
	}
	if (All.Num() > 0)
	{
		Kit->SendAt(Victim, GloamSecondHandLocal::SendBites);
		Knot->Sign(Victim->GetActorLocation(), EGloamElement::Volt);
	}
}

void UGloamSecondHand::MachineEnded(const UGloamSpellCaster* Caster, const FVector& At)
{
	UGloamSecondHand* Knot = Of(Caster);
	const AGloamWizard* Who = Knot ? Knot->Me() : nullptr;
	if (!Who || !Who->IsUp() || !Knot->Has(EGloamHeroClass::Clockwright, EGloamHeroClass::Wickblade))
	{
		return;
	}
	UGloamSpellCaster* Own = Knot->Mine();
	++Knot->Worked;
	GloamSecondHandLocal::Flame(*Own, GloamKitLib::Flat(At), GloamSecondHandLocal::LastRadius);
	Own->GainMana(GloamSecondHandLocal::LastTension);
}

float UGloamSecondHand::AfterWard(const UGloamSpellCaster* Caster, const AActor& Machine, FGloamHit& Hit, float Amount)
{
	UGloamSecondHand* Knot = Of(Caster);
	AGloamWizard* Who = Knot ? Knot->Me() : nullptr;
	if (!Who || Amount <= 0.f || Who->Ward <= 0.f || !Knot->Has(EGloamHeroClass::Wizard, EGloamHeroClass::Clockwright)
		|| FVector::Dist2D(Who->GetActorLocation(), Machine.GetActorLocation()) > GloamSecondHandRules::WardReach)
	{
		return Amount;
	}
	const float Taken = FMath::Min(Who->Ward, Amount);
	Who->Ward -= Taken;
	Knot->Sign(Machine.GetActorLocation(), EGloamElement::Force, 100.f);
	if (Who->Ward <= 0.01f)
	{
		Knot->Mine()->WardSpent();
	}
	if (Amount - Taken > 0.01f)
	{
		return Amount - Taken;
	}
	Hit.bStatus = false;                                       // a held blow carries nothing through
	Hit.PushSpeed = 0.f;
	return 0.f;
}

int32 UGloamSecondHand::HoundsThatCount(const UGloamSpellCaster* Caster)
{
	const UGloamSecondHand* Knot = Of(Caster);
	const UGloamHarrierKit* Kennel = Knot && Knot->Has(EGloamHeroClass::Clockwright, EGloamHeroClass::Harrier) ? Caster->FindKit<UGloamHarrierKit>() : nullptr;
	int32 Count = 0;
	if (Kennel)
	{
		for (const TWeakObjectPtr<AGloamHound>& Each : Kennel->GetHounds())
		{
			Count += Each.IsValid() && Each->IsUp() ? 1 : 0;
		}
	}
	return Count;
}

bool UGloamSecondHand::TrapsCount(const UGloamSpellCaster* Caster)
{
	const UGloamSecondHand* Knot = Of(Caster);
	return Knot && Knot->Has(EGloamHeroClass::Harrier, EGloamHeroClass::Clockwright);
}

float UGloamSecondHand::WalkShare(const UGloamSpellCaster* Caster)
{
	const UGloamSecondHand* Knot = Of(Caster);
	if (!Knot)
	{
		return 1.f;
	}
	if (const UGloamKit* Lent = Caster->GetSecondKit())
	{
		return FMath::Clamp(Lent->MoveFactor(), 0.f, 2.f);
	}
	return Knot->Second == EGloamHeroClass::Wizard ? UGloamWizardPath::WalkShare(Caster) : 1.f;
}

// ---------------------------------------------------------------- Sky Mender and Ironmonger

void UGloamSecondHand::MendAll()
{
	const AGloamWizard* Who = Me();
	const UGloamWrightKit* Kit = Wright();
	if (!Who || !Kit)
	{
		return;
	}
	TArray<AActor*> All;
	Kit->Working(All);
	for (AActor* Each : All)
	{
		if (FVector::Dist2D(Each->GetActorLocation(), Who->GetActorLocation()) <= GloamSecondHandRules::MendReach)
		{
			UGloamWrightKit::MendThing(Each, GloamSecondHandRules::MendShare);
			Sign(Each->GetActorLocation(), EGloamElement::Brine, 70.f);
		}
	}
}

void UGloamSecondHand::CopyBySky(EGloamSpell Spell)
{
	const AGloamWizard* Who = Me();
	UGloamSpellCaster* Caster = Mine();
	const UGloamWrightKit* Kit = Wright();
	if (!Who || !Caster || !Kit)
	{
		return;
	}
	const FGloamSpellNumbers Row = Caster->Numbers(Spell);
	const FVector Feet = Who->FloorPoint();
	const FVector Way = Who->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	FVector Middle = Feet;
	float Reach = FMath::Max(Row.Radius, 150.f);
	if (Spell == EGloamSpell::StillPool || Spell == EGloamSpell::Lodestar)
	{
		Middle = Caster->PickGround(Row.Range);
		Reach = Row.Radius + 120.f;                            // the machine stands at its edge
	}
	else if (Spell == EGloamSpell::VoltTether)
	{
		Reach = Row.Range;
	}
	else if (Spell == EGloamSpell::LensWard)
	{
		Reach = GloamSecondHandRules::WardReach;
	}

	// The nearest machine that the spell passes.
	TArray<AActor*> All;
	Kit->Working(All);
	AActor* Best = nullptr;
	double Closest = TNumericLimits<double>::Max();
	for (AActor* Each : All)
	{
		const FVector Off = GloamKitLib::FeetOf(Each) - Middle;
		double Gap = Off.Size2D();
		bool bPassed = Gap <= Reach;
		if (Spell == EGloamSpell::GlassLance)
		{
			Gap = FVector::DotProduct(Off, Way);
			bPassed = Gap >= 0.0 && Gap <= Row.Range && FMath::Abs(FVector::CrossProduct(Way, Off).Z) <= Row.Radius + GloamSecondHandLocal::PostWidth;
		}
		if (bPassed && Gap < Closest)
		{
			Closest = Gap;
			Best = Each;
		}
	}
	if (!Best)
	{
		return;
	}
	const FVector At = GloamKitLib::FeetOf(Best);
	Sign(At, Caster->ElementOf(Spell), 90.f);
	if (Spell == EGloamSpell::LensWard)
	{
		UGloamWrightKit::MendThing(Best, GloamSecondHandRules::CopyShare);      // a ward has nothing to strike with
		return;
	}
	const FGloamCredit Credit(Caster, EGloamSpell::None);      // the copy counts for no other rule
	FGloamHit Hit = Caster->HitOf(Spell, GloamSecondHandRules::CopyShare);
	Hit.Origin = At;
	UGloamFx* Fx = UGloamFx::Get(this);
	if (Spell == EGloamSpell::GlassLance)
	{
		const FVector End = At + Way * Row.Range * 0.7;
		if (Fx)
		{
			Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(End), 16.f, 0.2f, Hit.Element);
		}
		for (AGloamCreature* Foe : GloamKitLib::FoesOnLine(Caster, At, End, Row.Radius))
		{
			Caster->Strike(Foe, Hit);
		}
		return;
	}
	if (Spell == EGloamSpell::VoltTether)
	{
		TArray<AGloamCreature*> Near;
		Caster->Gather(At, 500.f, Near);
		int32 Jumps = 3;
		for (AGloamCreature* Foe : Near)
		{
			if (Jumps > 0 && IsValid(Foe) && Foe->IsUp() && Caster->CanSee(At, Foe))
			{
				--Jumps;
				if (Fx)
				{
					Fx->Beam(UGloamSpellCaster::Raised(At), UGloamSpellCaster::Raised(Foe->GetActorLocation()), 12.f, 0.18f, Hit.Element);
				}
				Caster->Strike(Foe, Hit);
			}
		}
		return;
	}
	// The rest are rings. Those that last beat a few times.
	const float Size = FMath::Clamp(Row.Radius, 120.f, 320.f);
	const int32 Beats = Spell == EGloamSpell::StillPool || Spell == EGloamSpell::LittleOrrery ? 6 : 1;
	const TWeakObjectPtr<UGloamSpellCaster> Weak(Caster);
	for (int32 Beat = 0; Beat < Beats; ++Beat)
	{
		Caster->Later(0.05f + Beat * 0.5f, [Weak, At, Size, Hit]()
		{
			if (Weak.IsValid())
			{
				Weak->Blast(At, Size, 0.2f, Hit);
			}
		});
	}
}

// ---------------------------------------------------------------- The tool of light

void UGloamSecondHand::ShowTool(EGloamSpell Spell, float Seconds)
{
	const GloamSecondHandRules::FTool* Row = GloamSecondHandRules::ToolOf(Spell);
	AGloamWizard* Who = Me();
	UGloamBody* Body = Who ? Who->GetBody() : nullptr;
	UGloamAssets* Assets = UGloamAssets::Get(this);
	HideTool();
	USceneComponent* Fist = Row && Body ? Body->Palm[Row->bRight ? 1 : 0].Get() : nullptr;
	const FName MeshName = Row ? FName(Row->Mesh) : FName();
	if (!Fist || !Assets || !Assets->Find(MeshName).Mesh)
	{
		return;                                                // the skill works without it
	}
	if (!ToolJoint)
	{
		ToolJoint = NewObject<USceneComponent>(Who);
		ToolJoint->SetupAttachment(Fist);
		ToolJoint->RegisterComponent();
		Tool = NewObject<UStaticMeshComponent>(Who);
		Tool->SetupAttachment(ToolJoint);
		Tool->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Tool->SetGenerateOverlapEvents(false);
		Tool->SetCanEverAffectNavigation(false);
		Tool->SetCastShadow(false);                            // light throws none
		Tool->RegisterComponent();
	}
	ToolJoint->AttachToComponent(Fist, FAttachmentTransformRules::KeepRelativeTransform);
	ToolJoint->SetRelativeTransform(GloamGrip::OnPalm(MeshName, Row->Shift));
	ToolJoint->SetRelativeScale3D(FVector(0.05));
	if (ToolMesh != MeshName)
	{
		ToolMesh = MeshName;
		Assets->Dress(Tool, MeshName);
		UGloamSpellCaster::Tint(Tool, GloamRules::Class(Second).GaugeColour, 5.f);
	}
	Tool->SetVisibility(true);
	ToolAge = 0.f;
	ToolSeconds = Seconds;
	bToolRight = Row->bRight;

	// The own weapon steps aside. What hangs on the back or the arm stays where it is.
	bOwnHidden = true;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Body->Thing[Side] && !Body->bWorn[Side] && (Side == 1 || !bToolRight))
		{
			Body->Thing[Side]->SetVisibility(false);
		}
	}
	if (Body->Twin)
	{
		Body->Twin->SetVisibility(false);
	}
	SetComponentTickEnabled(true);
}

void UGloamSecondHand::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTick)
{
	Super::TickComponent(DeltaTime, TickType, ThisTick);
	const UGloamSpellCaster* Caster = Mine();
	const EGloamSpell Runs = Caster ? Caster->HeldSkill() : EGloamSpell::None;
	ToolAge += DeltaTime;
	if (Runs != EGloamSpell::None && IsBorrowed(Runs))
	{
		ToolSeconds = FMath::Max(ToolSeconds, ToolAge + GloamSecondHandLocal::ToolOut);        // a held skill keeps it
	}
	const AGloamWizard* Who = Me();
	if (!ToolJoint || ToolAge >= ToolSeconds || !Who || !Who->IsUp())
	{
		HideTool();
		return;
	}
	const float In = FMath::Clamp(ToolAge / GloamSecondHandLocal::ToolIn, 0.05f, 1.f);
	const float Out = FMath::Clamp((ToolSeconds - ToolAge) / GloamSecondHandLocal::ToolOut, 0.05f, 1.f);
	ToolJoint->SetRelativeScale3D(FVector(FMath::Min(In, Out)));
}

void UGloamSecondHand::HideTool()
{
	SetComponentTickEnabled(false);
	if (Tool)
	{
		Tool->SetVisibility(false);
	}
	if (!bOwnHidden)
	{
		return;
	}
	bOwnHidden = false;
	const AGloamWizard* Who = Me();
	UGloamBody* Body = Who ? Who->GetBody() : nullptr;
	if (!Body || Body->GoneAge >= 0.f)
	{
		return;                                                // a body that has faded out shows its things again by itself
	}
	for (int32 Side = 0; Side < 2; ++Side)
	{
		if (Body->Thing[Side])
		{
			Body->Thing[Side]->SetVisibility(!Body->Held[Side].IsNone());
		}
	}
	if (Body->Twin)
	{
		Body->Twin->SetVisibility(Body->bTwin);
	}
}

FString UGloamSecondHand::Describe() const
{
	const UEnum* Classes = StaticEnum<EGloamHeroClass>();
	const UEnum* Spells = StaticEnum<EGloamSpell>();
	if (!IsReady())
	{
		return TEXT("no second calling");
	}
	const UGloamHero* Life = UGloamGameInstance::HeroOf(this);
	const UGloamSpellCaster* Caster = Mine();
	const AGloamWizard* Who = Me();
	FString Text = FString::Printf(TEXT("%s with %s (%s), %s hand up, the knot has worked %d times"),
		*Classes->GetNameStringByValue(GloamIndex(First)), *Classes->GetNameStringByValue(GloamIndex(Second)),
		Life ? *GloamCalling::Of(Life->Data()).Name.ToString() : TEXT("?"), bUp ? TEXT("second") : TEXT("own"), Worked);
	for (int32 Place = 0; Place < GloamCalling::Places; ++Place)
	{
		const EGloamSpell Spell = Three[Place];
		Text += FString::Printf(TEXT("\n  %d: %s rank %d"), Place + 1, *Spells->GetNameStringByValue(GloamIndex(Spell)), Caster ? Caster->RankOf(Spell) : 0);
		if (Caster && Spell != EGloamSpell::None)
		{
			const FGloamSpellNumbers Row = Caster->Numbers(Spell);
			Text += FString::Printf(TEXT(", costs %.1f, %.2f s left of %.1f, damage %.0f%s%s"), Row.Mana, Caster->CooldownLeft(Spell), Row.Cooldown,
				Caster->SpellDamage(Spell), HasPath(Spell) ? TEXT(", with its path") : TEXT(""), WaitsForAgain(Place) ? TEXT(", the button waits for 'again'") : TEXT(""));
		}
	}
	if (Who)
	{
		Text += FString::Printf(TEXT("\n  gauge %.0f of %.0f, filled %d, quick %.1f, sure %.1f, next element %d, known foes %d, dodges %d"),
			Who->GetMana(), Who->GetMaxMana(), bFilled ? 1 : 0, QuickLeft, SureLeft, NextLeft > 0.f ? GloamIndex(NextElement) : -1, Known.Num(), Who->DodgesReady);
	}
	return Text;
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamSecondHandConsole
{
	template <typename TEnum>
	bool Named(const FString& Word, TEnum& Out)
	{
		const UEnum* Names = StaticEnum<TEnum>();
		for (int32 Index = 0; Names && Index < GloamCount<TEnum>(); ++Index)
		{
			if (Word.Equals(Names->GetNameStringByValue(Index), ESearchCase::IgnoreCase))
			{
				Out = static_cast<TEnum>(Index);
				return true;
			}
		}
		return false;
	}

	UGloamSecondHand* HandIn(UWorld* World)
	{
		UGloamSecondHand* Found = UGloamSecondHand::Get(AGloamWizard::Find(World));
		if (!Found || !Found->IsReady())
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.SecondHand: no second calling. Try Gloam.PlayAs Wizard 60 and then Gloam.SecondHand.Take Bellwarden"));
			return nullptr;
		}
		return Found;
	}

	void Turn(const TArray<FString>& Args, UWorld* World)
	{
		if (UGloamSecondHand* Found = HandIn(World))
		{
			Found->Turn();
			UE_LOG(LogGloam, Display, TEXT("Gloam.SecondHand: the %s hand is up"), Found->IsUp() ? TEXT("second") : TEXT("own"));
		}
	}

	void State(const TArray<FString>& Args, UWorld* World)
	{
		if (const UGloamSecondHand* Found = HandIn(World))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.SecondHand: %s"), *Found->Describe());
		}
	}

	void Knot(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Life = UGloamGameInstance::HeroOf(World);
		if (HandIn(World) && Life)
		{
			const GloamCalling::FPair& Row = GloamCalling::Of(Life->Data());
			UE_LOG(LogGloam, Display, TEXT("Gloam.SecondHand: %s: %s (cost x%.2f, damage x%.2f)"), *Row.Name.ToString(), *Row.Knot.ToString(), Row.Gauge, Row.Damage);
		}
	}

	void CastOne(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Life = UGloamGameInstance::HeroOf(World);
		const AGloamWizard* Who = AGloamWizard::Find(World);
		const int32 Place = Args.Num() > 0 ? FCString::Atoi(*Args[0]) - 1 : 0;
		if (!HandIn(World) || !Life || !Who || Place < 0 || Place >= GloamCalling::Places)
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.SecondHand.Cast <1|2|3>"));
			return;
		}
		Who->GetCaster()->ForceCast(Life->SecondOn(Place));
	}

	// Changes the hero, so it is meant for the one that Gloam.PlayAs makes. The filings are given as well.
	void Take(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Life = UGloamGameInstance::HeroOf(World);
		EGloamHeroClass Which = EGloamHeroClass::Count;
		if (!Life || Args.Num() == 0 || !Named(Args[0], Which))
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.SecondHand.Take <Wizard|Bellwarden|Harrier|Wickblade|Clockwright> [three skills] [rank]"));
			return;
		}
		TArray<EGloamSpell> Chosen;
		int32 Rank = 10;
		for (int32 Index = 1; Index < Args.Num(); ++Index)
		{
			EGloamSpell Spell = EGloamSpell::None;
			if (Named(Args[Index], Spell))
			{
				Chosen.Add(Spell);
			}
			else if (Args[Index].IsNumeric())
			{
				Rank = FMath::Clamp(FCString::Atoi(*Args[Index]), 1, GloamCalling::TopBorrowed);
			}
		}
		const TConstArrayView<EGloamSpell> Lent = GloamCalling::Lends(Which);
		for (int32 Index = 0; Index < Lent.Num() && Chosen.Num() < GloamCalling::Places; ++Index)
		{
			Chosen.AddUnique(Lent[Index]);
		}
		FText Why;
		Life->Change([Which, Rank, &Chosen, &Why](FGloamHeroSave& Data)
		{
			const bool bSame = Data.Calling == Which && Data.SecondButtons == Chosen;
			if (!bSame)
			{
				const int32 Before = Data.Filings;
				Data.Filings += GloamCalling::PriceOf(Data, Which, Chosen);
				Why = GloamCalling::WhyNot(Data, Which, Chosen);
				if (!GloamCalling::Choose(Data, Which, Chosen))
				{
					Data.Filings = Before;
					return false;
				}
			}
			for (const EGloamSpell Each : Chosen)
			{
				Data.SpellRanks.FindOrAdd(Each, 1) = Rank;
			}
			return true;
		});
		if (!Why.IsEmpty())
		{
			UE_LOG(LogGloam, Warning, TEXT("Gloam.SecondHand.Take: %s"), *Why.ToString());
			return;
		}
		State(Args, World);
		Knot(Args, World);
	}

	FAutoConsoleCommandWithWorldAndArgs TurnConsole(TEXT("Gloam.SecondHand.Turn"), TEXT("Gloam.SecondHand.Turn: the other hand comes up, as with a short press of L3."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Turn));
	FAutoConsoleCommandWithWorldAndArgs StateConsole(TEXT("Gloam.SecondHand.State"), TEXT("Gloam.SecondHand.State: which hand is up, the borrowed skills and what the knot has done."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&State));
	FAutoConsoleCommandWithWorldAndArgs KnotConsole(TEXT("Gloam.SecondHand.Knot"), TEXT("Gloam.SecondHand.Knot: name, rule and numbers of this pair."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Knot));
	FAutoConsoleCommandWithWorldAndArgs CastConsole(TEXT("Gloam.SecondHand.Cast"), TEXT("Gloam.SecondHand.Cast <1|2|3>: that borrowed skill at once, whichever hand is up."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&CastOne));
	FAutoConsoleCommandWithWorldAndArgs TakeConsole(TEXT("Gloam.SecondHand.Take"),
		TEXT("Gloam.SecondHand.Take <class> [three skills] [rank]: a second calling for a hero from level 30 on. CHANGES THE HERO: use it after Gloam.PlayAs."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Take));
}
#endif
