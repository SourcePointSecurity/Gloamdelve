#include "World/GloamHireKeeper.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamDuty.h"
#include "Foes/GloamPowerRules.h"
#include "Rules/GloamHome.h"
#include "Rules/GloamStanding.h"
#include "Rules/GloamStories.h"
#include "Ui/GloamWords.h"
#include "World/GloamChoicesHand.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamHireKeeper"

namespace GloamHireKeeperLocal
{
	constexpr float Often = 0.2f;               // seconds between two looks
	constexpr float ComesAfter = 1.6f;          // the hero stands first, then his companion
	constexpr float Sees = 1500.f;
	constexpr float TooFar = 2100.f;
	constexpr float TooFarSeconds = 3.f;
	constexpr float StaysFor = 4.5f;            // after the goodbye
	constexpr float TurnEvery = 5.f;            // somebody whom he strikes may turn on him ...
	constexpr float TurnShare = 0.45f;
	constexpr float TurnSeconds = 4.f;          // ... for so long: he can fall, but he is no wall to stand behind
	constexpr float Glow = 0.18f;

	void Puff(const UObject* World, const FVector& At, const FLinearColor& Colour)
	{
		if (UGloamFx* Fx = UGloamFx::Get(World)) { Fx->Motes(EGloamMote::Steam, At, FVector::UpVector, 14, 220.f, 0.8f, 1.6f, Colour); }
	}
	void Say(const UObject* World, const FText& Who, const FText& Line) { if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->Caption(Who, Line); } }
}

UGloamHireKeeper* UGloamHireKeeper::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamHireKeeper>() : nullptr;
}

bool UGloamHireKeeper::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }
TStatId UGloamHireKeeper::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamHireKeeper, STATGROUP_Tickables); }

void UGloamHireKeeper::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Hearing = GloamDeeds::OnDeed().AddUObject(this, &UGloamHireKeeper::Heard);
	// From here on those who kneel may be offered work, and Dunn and Dunn have something to do.
	GloamStories::FHire& Hire = GloamStories::Hire();
	Hire.HasRoom = [](const FGloamHeroSave& Data) { return GloamHire::HasRoom(Data); };
	Hire.Take = [](const UObject* Asker, EGloamFoeKind Kind, const FVector& At) { UGloamHireKeeper* Me = UGloamHireKeeper::Get(Asker); return Me && Me->TakeOn(Kind, At); };
	GloamHome::Provide(TEXT("TwoHands"));
}

void UGloamHireKeeper::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Hearing);
	Super::Deinitialize();
}

UGloamHero* UGloamHireKeeper::Hero() const
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	return Game && !Game->IsLent() ? UGloamGameInstance::HeroOf(this) : nullptr;
}

void UGloamHireKeeper::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	switch (Deed.What)
	{
	case EGloamDeed::FloorEntered:
		Bodies.Reset();                                         // they went with the floor before
		GoIn = -1.f;
		ArriveIn = GloamHireKeeperLocal::ComesAfter;
		break;
	case EGloamDeed::HarbourEntered:                            // they wait at the top of the stairs
		Bodies.Reset();
		GoIn = ArriveIn = -1.f;
		bToldWaits = false;
		break;
	case EGloamDeed::BossFell:
		EndContract();
		break;
	default: break;
	}
}

// ---------------------------------------------------------------- Taking on

FString UGloamHireKeeper::PriceLine(const UObject* WorldContext)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const UGloamHero* Mine = UGloamGameInstance::HeroOf(WorldContext);
	if (!Mode || !Mine) { return FString(); }
	return FString::Printf(TEXT("%s%s"), *GloamWords::Filings(GloamHire::Fee(Mode->GetFloorInfo().Floor)), GloamHome::MoreHands(Mine->Data()) > 0 ? TEXT(", for two") : TEXT(""));
}

FString UGloamHireKeeper::WhyNot(const UObject* WorldContext)
{
	const AGloamGameMode* Mode = AGloamGameMode::Get(WorldContext);
	const UGloamHero* Mine = UGloamGameInstance::HeroOf(WorldContext);
	const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	if (Game && Game->IsLent()) { return TEXT("Nobody signs with a borrowed hero"); }
	if (!Mode || !Mine) { return TEXT("Not now"); }
	if (!GloamHire::MayWalk(Mine->Data())) { return TEXT("You swore to go alone"); }
	// This line stands where the price would: so it names it.
	const int32 Fee = GloamHire::Fee(Mode->GetFloorInfo().Floor);
	return Mine->Data().Filings >= Fee ? FString() : FString::Printf(TEXT("%s (you have %s)"), *GloamWords::Filings(Fee), *GloamStyle::Short(Mine->Data().Filings));
}

bool UGloamHireKeeper::TakeOn(EGloamFoeKind Kind, const FVector& At)
{
	using namespace GloamHireKeeperLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Mine = Hero();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Mine || !Wizard || !Mode->IsFloorReady() || Mode->IsAtMooring()) { return false; }
	const int32 Floor = Mode->GetFloorInfo().Floor;
	const int32 Seed = Mode->GetFloorInfo().Seed;
	const int32 Comes = 1 + GloamHome::MoreHands(Mine->Data());
	if (!Mine->Change([Kind, Floor, Seed, Comes](FGloamHeroSave& Data) { return GloamHire::Take(Data, Kind, Floor, Seed, Comes); })) { return false; }
	Leave();                                                    // those of the last contract, if they are still saying goodbye
	const TArray<FGloamHiredHand> Now = Mine->Data().Hire.Here;
	for (int32 Index = 0; Index < Now.Num(); ++Index)
	{
		// The first one gets up where he knelt, the other one was waiting round the corner.
		FVector Spot = At;
		if (Index > 0 && !PlaceBeside(*Mode, *Wizard, Index, Spot)) { Spot = At; }
		Raise(*Mode, Now[Index], Spot);
	}
	if (Now.Num() > 0) { Say(this, GloamHire::NameOf(Now[0]), GloamHire::Greeting(GloamHire::KindOf(Now[0].Kind))); }
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::ContractDone, At, 0.8f); }
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
	return true;
}

AGloamFoe* UGloamHireKeeper::Raise(AGloamGameMode& Mode, const FGloamHiredHand& Who, const FVector& At)
{
	const EGloamFoeKind Kind = GloamHire::KindOf(Who.Kind);
	if (Kind == EGloamFoeKind::Count) { return nullptr; }
	FGloamFoeSpawn Spawn;
	Spawn.Kind = Kind;
	Spawn.Floor = Mode.GetFloorInfo().Floor;
	Spawn.HealthScale = GloamHire::HealthShare(Kind, Spawn.Floor);
	Spawn.DamageScale = GloamHire::DamageShare(Kind, Spawn.Floor);
	Spawn.bNoRewards = true;
	Spawn.Location = FVector(At.X, At.Y, 0.0);
	AGloamFoe* Foe = Mode.SpawnFoe(Spawn);
	if (!Foe) { return nullptr; }
	Enlist(Mode, *Foe, Who, false);
	GloamHireKeeperLocal::Puff(this, Foe->GetActorLocation(), GloamStanding::Colour(GloamStanding::OfKind(Kind)));
	return Foe;
}

void UGloamHireKeeper::Enlist(AGloamGameMode& Mode, AGloamFoe& Foe, const FGloamHiredHand& Who, bool bRaised)
{
	// As UGloamHunters::Enlist: nobody's prize, nobody's target on our side, and not counted among the foes.
	Foe.OnFallen.RemoveAll(&Mode);
	Mode.Foes.Remove(&Foe);
	Foe.DropToken();
	Foe.Team = EGloamTeam::Hero;
	Foe.Duty = EGloamDuty::Helper;
	Foe.LureLeft = 0.f;
	Foe.Rouse(true);
	Foe.ShowGlow(GloamStanding::Colour(GloamStanding::OfKind(GloamHire::KindOf(Who.Kind))), GloamHireKeeperLocal::Glow);
	if (!bRaised) { FGloamChoicesHand::Name(Foe, GloamHire::NameOf(Who)); }
	Foe.OnFallen.AddUObject(this, &UGloamHireKeeper::HandleFallen);
	FBody& One = Bodies.AddDefaulted_GetRef();
	One.Who = &Foe;
	One.Contract = Who;
	One.bRaised = bRaised;
	One.Look = 0.05f * Bodies.Num();
}

bool UGloamHireKeeper::Adopt(const AGloamFoe& By, AGloamFoe& New)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const FBody* Singer = Bodies.FindByPredicate([&By](const FBody& Each) { return Each.Who.Get() == &By; });
	if (!Mode || !Singer) { return false; }
	const FGloamHiredHand Who = Singer->Contract;               // Enlist moves the list
	Enlist(*Mode, New, Who, true);
	return true;
}

// ---------------------------------------------------------------- On a floor

bool UGloamHireKeeper::PlaceBeside(const AGloamGameMode& Mode, const AGloamWizard& Wizard, int32 Which, FVector& Out) const
{
	const FVector Here(Wizard.GetActorLocation().X, Wizard.GetActorLocation().Y, 0.0);
	const FVector Back = -Wizard.GetActorForwardVector().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
	// Behind him, on the side where no companion walks.
	for (const double Turn : { 55.0, -55.0, 100.0, -100.0, 0.0 })
	{
		const FVector Wanted = Here + Back.RotateAngleAxis(Which == 0 ? Turn : -Turn, FVector::UpVector) * 240.0;
		if (Mode.Flow.FindFreeNear(Wanted, 45.f, Out) && FVector::DistSquared2D(Out, Here) < FMath::Square(700.0) && Mode.Flow.IsLineClear(Here, Out)) { return true; }
	}
	return Mode.Flow.FindFreeNear(Here, 45.f, Out);
}

void UGloamHireKeeper::Arrive()
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const UGloamHero* Mine = Hero();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Mode || !Mine || !Wizard || Mode->IsAtMooring()) { return; }
	const TArray<FGloamHiredHand> Now = Mine->Data().Hire.Here;
	if (Now.Num() > 0 && !GloamHire::MayWalk(Mine->Data()))
	{
		UGloamUi* Ui = bToldWaits ? nullptr : UGloamUi::Get(this);
		if (Ui) { Ui->Toast(FText::Format(LOCTEXT("Waits", "You swore to go alone: {0} waits at the harbor"), GloamHire::NameOf(Now[0])), FLinearColor(1.f, 0.74f, 0.34f)); }
		bToldWaits = true;
		return;
	}
	for (int32 Index = 0; Index < Now.Num(); ++Index)
	{
		FVector Spot;
		if (PlaceBeside(*Mode, *Wizard, Index, Spot)) { Raise(*Mode, Now[Index], Spot); }
	}
}

void UGloamHireKeeper::Leave()
{
	using namespace GloamHireKeeperLocal;
	GoIn = -1.f;
	for (const FBody& One : Bodies)
	{
		AGloamFoe* Foe = One.Who.Get();
		if (!Foe || !Foe->IsUp()) { continue; }
		Puff(this, Foe->GetActorLocation(), FLinearColor(0.8f, 0.86f, 0.9f));
		Foe->Destroy();                                         // destroyed is not fallen
	}
	Bodies.Reset();
}

void UGloamHireKeeper::Tick(float DeltaTime)
{
	using namespace GloamHireKeeperLocal;
	Super::Tick(DeltaTime);
	if (ArriveIn < 0.f && Bodies.Num() == 0) { return; }
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamUi* Ui = UGloamUi::Get(this);
	if (!Mode || !Wizard || !Mode->IsFloorReady() || (Ui && Ui->IsPlayBlocked())) { return; }
	if (ArriveIn >= 0.f)
	{
		ArriveIn -= DeltaTime;
		if (ArriveIn < 0.f) { Arrive(); }
	}
	if (GoIn >= 0.f)
	{
		GoIn -= DeltaTime;
		if (GoIn < 0.f) { Leave(); return; }
	}
	Beat += DeltaTime;
	if (Beat < Often) { return; }
	const float Seconds = Beat;
	Beat = 0.f;
	Bodies.RemoveAll([](const FBody& One) { return !One.Who.IsValid() || !One.Who->IsUp(); });
	for (FBody& One : Bodies)
	{
		One.Look -= Seconds;
		One.Turn -= Seconds;
		Aim(*Mode, *Wizard, One);
		KeepUp(*Mode, *Wizard, One, Seconds);
	}
}

void UGloamHireKeeper::Aim(AGloamGameMode& Mode, const AGloamWizard& Wizard, FBody& One)
{
	using namespace GloamHireKeeperLocal;
	AGloamFoe* Foe = One.Who.Get();
	AGloamFoe* Now = Foe->Opponent.Get();
	if (One.Look <= 0.f || !Now || !Now->IsUp())
	{
		One.Look = GloamPowerRules::AimEvery;
		const FVector Here = Wizard.GetActorLocation();
		TArray<GloamPowerRules::FSpot, TInlineAllocator<48>> Spots;
		TArray<AGloamFoe*, TInlineAllocator<48>> Whom;
		int32 Old = INDEX_NONE;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
		{
			AGloamFoe* Other = Entry.Get();
			// Whoever has not noticed the hero, or is at peace with him, is left alone.
			if (!Other || !Other->IsUp() || !Other->IsAwake() || Other->IsBuried() || Other->IsUnaware() || Other->IsEntering() || Other->KeepsToItself()) { continue; }
			const FVector At = Other->GetActorLocation();
			if (FVector::DistSquared2D(At, Here) > FMath::Square(Sees)) { continue; }
			int32 On = 0;
			for (const FBody& Friend : Bodies) { On += &Friend != &One && Friend.Who.IsValid() && Friend.Who->Opponent.Get() == Other ? 1 : 0; }
			if (Now == Other) { Old = Spots.Num(); }
			Spots.Add({ static_cast<float>(At.X), static_cast<float>(At.Y), true, On });
			Whom.Add(Other);
		}
		const FVector Me = Foe->GetActorLocation();
		const int32 Best = GloamPowerRules::PickAim(static_cast<float>(Me.X), static_cast<float>(Me.Y), Spots.GetData(), Spots.Num(), Old);
		Now = Best >= 0 ? Whom[Best] : nullptr;
		Foe->Opponent = Now;
	}
	if (One.Turn > 0.f || !Now) { return; }
	One.Turn = TurnEvery;
	if (!Now->IsBoss() && !Now->IsElite() && FVector::DistSquared2D(Now->GetActorLocation(), Foe->GetActorLocation()) < FMath::Square(320.0) && FMath::FRand() < TurnShare) { Now->Hunt(Foe, TurnSeconds); }
}

void UGloamHireKeeper::KeepUp(AGloamGameMode& Mode, const AGloamWizard& Wizard, FBody& One, float Seconds) const
{
	using namespace GloamHireKeeperLocal;
	AGloamFoe* Foe = One.Who.Get();
	const bool bFar = FVector::DistSquared2D(Foe->GetActorLocation(), Wizard.GetActorLocation()) > FMath::Square(TooFar);
	One.Lost = bFar && Wizard.IsUp() ? One.Lost + Seconds : 0.f;
	if (One.Lost < TooFarSeconds) { return; }
	One.Lost = 0.f;
	FVector Spot;
	if (!PlaceBeside(Mode, Wizard, 0, Spot)) { return; }
	Puff(this, Foe->GetActorLocation(), FLinearColor(0.8f, 0.86f, 0.9f));
	Foe->SetActorLocation(FVector(Spot.X, Spot.Y, Spot.Z + Foe->GetSimpleCollisionHalfHeight() + 2.0), false, nullptr, ETeleportType::TeleportPhysics);
	Foe->Opponent = nullptr;
	Puff(this, Foe->GetActorLocation(), GloamStanding::Colour(GloamStanding::OfKind(Foe->GetKind())));
}

// ---------------------------------------------------------------- The end of it

void UGloamHireKeeper::HandleFallen(AGloamCreature* Who, AActor* Causer)
{
	const int32 At = Bodies.IndexOfByPredicate([Who](const FBody& Each) { return Each.Who.Get() == Who; });
	UGloamHero* Mine = Hero();
	if (At == INDEX_NONE || !Mine) { return; }
	const FBody Lost = Bodies[At];
	Bodies.RemoveAt(At);
	if (Lost.bRaised) { return; }
	bool bGone = false;
	Mine->Change([&Lost, &bGone](FGloamHeroSave& Data)
	{
		const int32 Index = Data.Hire.Here.IndexOfByPredicate([&Lost](const FGloamHiredHand& Each) { return Each.Kind == Lost.Contract.Kind && Each.Called == Lost.Contract.Called; });
		bGone = GloamHire::Fell(Data, Index);
		return bGone;
	});
	if (!bGone) { return; }                                     // his contract was over already
	const EGloamFoeKind Kind = GloamHire::KindOf(Lost.Contract.Kind);
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(FText::Format(LOCTEXT("Fell", "{0} has fallen, for good"), GloamHire::NameOf(Lost.Contract)), FLinearColor(1.f, 0.25f, 0.20f)); }
	GloamHireKeeperLocal::Say(this, GloamStanding::Title(GloamStanding::OfKind(Kind)), GloamHire::LastWords(Kind));
	GloamStanding::Tell(this, GloamStanding::OfKind(Kind), -GloamHire::FallCosts);
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
}

void UGloamHireKeeper::EndContract()
{
	UGloamHero* Mine = Hero();
	if (!Mine || Mine->Data().Hire.Here.Num() == 0) { return; }
	const FGloamHiredHand First = Mine->Data().Hire.Here[0];
	Mine->Change([](FGloamHeroSave& Data) { return GloamHire::Part(Data) > 0; });
	if (Bodies.Num() == 0) { ArriveIn = -1.f; return; }         // nobody is here to say it
	GloamHireKeeperLocal::Say(this, GloamHire::NameOf(First), GloamHire::Farewell(GloamHire::KindOf(First.Kind)));
	GoIn = GloamHireKeeperLocal::StaysFor;
	ArriveIn = -1.f;
}

// ---------------------------------------------------------------- For the console

bool UGloamHireKeeper::FellOne()
{
	for (const FBody& One : Bodies)
	{
		if (AGloamFoe* Foe = One.Who.Get(); Foe && Foe->IsUp() && !One.bRaised)
		{
			HandleFallen(Foe, nullptr);
			Foe->Destroy();
			return true;
		}
	}
	return false;
}

FString UGloamHireKeeper::Report() const
{
	FString Out = TEXT("HIRE");
	if (const UGloamHero* Mine = UGloamGameInstance::HeroOf(this))
	{
		const FGloamHireSave& Hire = Mine->Data().Hire;
		Out += FString::Printf(TEXT(" %d here, %d ever, %d lost, %d filings;"), Hire.Here.Num(), Hire.Hired, Hire.Lost, Mine->Data().Filings);
		for (const FGloamHiredHand& Each : Hire.Here) { Out += FString::Printf(TEXT(" %s (%s, from floor %d)"), *GloamHire::NameOf(Each).ToString(), *Each.Kind.ToString(), Each.From); }
	}
	for (const FBody& One : Bodies)
	{
		if (const AGloamFoe* Foe = One.Who.Get()) { Out += FString::Printf(TEXT("\n  body %s%s, %.0f%% health, goes for %s"), *Foe->GetFoeName().ToString(), One.bRaised ? TEXT(" (raised)") : TEXT(""), Foe->HealthFraction() * 100.f, Foe->Opponent.IsValid() ? *Foe->Opponent->GetFoeName().ToString() : TEXT("nobody")); }
	}
	return Out;
}

#if !UE_BUILD_SHIPPING
namespace GloamHireConsole
{
	void TellLog(const TCHAR* What, bool bDone) { UE_LOG(LogGloam, Display, TEXT("HIRE %s: %s"), What, bDone ? TEXT("done") : TEXT("not possible now")); }

	void TakeCommand(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHireKeeper* Keeper = UGloamHireKeeper::Get(World);
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const AGloamWizard* Wizard = AGloamWizard::Find(World);
		const EGloamFoeKind Kind = GloamHire::KindOf(Args.Num() > 0 ? FName(*Args[0]) : FName(TEXT("ShieldBailiff")));
		if (!Keeper || !Hero || !Wizard || Kind == EGloamFoeKind::Count) { TellLog(TEXT("take"), false); return; }
		Hero->Change([](FGloamHeroSave& Data) { GloamHire::Part(Data); Data.Filings = FMath::Max(Data.Filings, GloamHire::Fee(100)); return true; });
		TellLog(TEXT("take"), Keeper->TakeOn(Kind, Wizard->GetActorLocation() + Wizard->GetActorForwardVector() * 220.0));
	}
	void PartCommand(const TArray<FString>& Args, UWorld* World) { if (UGloamHireKeeper* Keeper = UGloamHireKeeper::Get(World)) { Keeper->EndContract(); TellLog(TEXT("part"), true); } }
	void FellCommand(const TArray<FString>& Args, UWorld* World) { UGloamHireKeeper* Keeper = UGloamHireKeeper::Get(World); TellLog(TEXT("fell"), Keeper && Keeper->FellOne()); }
	void ReportCommand(const TArray<FString>& Args, UWorld* World) { if (const UGloamHireKeeper* Keeper = UGloamHireKeeper::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Keeper->Report()); } }

	using FRun = FConsoleCommandWithWorldAndArgsDelegate;
	FAutoConsoleCommandWithWorldAndArgs TakeConsole(TEXT("Gloam.Hire.Take"), TEXT("Gloam.Hire.Take [ShieldBailiff|BrassUsher|TideCantor|DrownedDiver|WickPriest|HookMan|LampThief]: works for the hero, who gets the fee for it"), FRun::CreateStatic(&TakeCommand));
	FAutoConsoleCommandWithWorldAndArgs PartConsole(TEXT("Gloam.Hire.Part"), TEXT("The contract ends, as after a boss"), FRun::CreateStatic(&PartCommand));
	FAutoConsoleCommandWithWorldAndArgs FellConsole(TEXT("Gloam.Hire.Fell"), TEXT("The first of them falls for good"), FRun::CreateStatic(&FellCommand));
	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Hire.Report"), TEXT("Who works for the hero, into the log"), FRun::CreateStatic(&ReportCommand));
}
#endif

#undef LOCTEXT_NAMESPACE
