#include "Hero/GloamPadGuard.h"
#include "Hero/GloamDeviceWatcher.h"
#include "Misc/CommandLine.h"

#include "Gloamdelve.h"
#include "GloamController.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamUi.h"
#include "GloamWizard.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

#define LOCTEXT_NAMESPACE "GloamPadGuard"

namespace GloamPadGuardLocal
{
	TAutoConsoleVariable<int32> GuardSwitch(TEXT("Gloam.Trial.PadGuard"), 1,
		TEXT("0: the game runs on when the pad drops out or another window comes to the front. Tours and measurements want that"));

	bool IsOn()
	{
#if !UE_BUILD_SHIPPING
		static const bool bGuardTour = FParse::Param(FCommandLine::Get(), TEXT("GloamTestPadGuard")) &&
			FCString::Strifind(FCommandLine::Get(), TEXT("-GloamTour=")) != nullptr;
		if (bGuardTour) { return true; }
#endif
		return GuardSwitch.GetValueOnGameThread() > 0 && !FApp::IsUnattended() && !GIsAutomationTesting;
	}

	// Seconds that do not count while the computer sleeps. The clock of FPlatformTime goes on.
	double AwakeSeconds()
	{
#if PLATFORM_WINDOWS
		unsigned long long Tenths = 0;
		if (::QueryUnbiasedInterruptTime(&Tenths)) { return static_cast<double>(Tenths) * 1.0e-7; }
#endif
		return FPlatformTime::Seconds();
	}

	void RunPretend(const TArray<FString>& Args, UWorld* World)
	{
		UGloamPadGuard* Guard = UGloamPadGuard::Get(World);
		if (!Guard) { return; }
		const FString What = Args.Num() > 0 ? Args[0].ToLower() : FString();
#if !UE_BUILD_SHIPPING
		if (What == TEXT("report"))
		{
			const bool bAttached = FGloamDeviceWatcher::HasConnectedPad();
			UE_LOG(LogGloam, Display, TEXT("GUARD enabled %d attached %d paused %d speed %.3f reason %s"),
				IsOn(), bAttached, World->IsPaused(), UGameplayStatics::GetGlobalTimeDilation(World),
				*UGloamPadGuard::Words(World).ToString());
			return;
		}
#endif
		Guard->Pretend(What == TEXT("window") ? GloamPadRules::EEvent::WindowLeft : What == TEXT("sleep") ? GloamPadRules::EEvent::Woke : GloamPadRules::EEvent::PadLost);
	}
	FAutoConsoleCommandWithWorldAndArgs PretendCommand(TEXT("Gloam.PadGuard.Pretend"), TEXT("pad, window or sleep: as if that had happened"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RunPretend));
}

UGloamPadGuard* UGloamPadGuard::Get(const UObject* WorldContext)
{
	UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	return Game ? Game->GetSubsystem<UGloamPadGuard>() : nullptr;
}

void UGloamPadGuard::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LastWall = FPlatformTime::Seconds();
	LastAwake = GloamPadGuardLocal::AwakeSeconds();
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UGloamPadGuard::Tick));
	PadHandle = IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().AddUObject(this, &UGloamPadGuard::PadChanged);
}

void UGloamPadGuard::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(PadHandle);
	Super::Deinitialize();
}

void UGloamPadGuard::PadChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId Device)
{
	// Told from the middle of reading the input. The screen is opened between two frames.
	if (State == EInputDeviceConnectionState::Disconnected) { bPadLost = true; }
}

bool UGloamPadGuard::Tell(GloamPadRules::EEvent What)
{
	UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	UWorld* World = Game ? Game->GetWorld() : nullptr;
	UGloamUi* Ui = World ? UGloamUi::Get(World) : nullptr;
	const AGloamGameMode* Mode = World ? AGloamGameMode::Get(World) : nullptr;
	const AGloamWizard* Wizard = World ? AGloamWizard::Find(World) : nullptr;
	const AGloamController* Pad = World ? AGloamController::Find(World) : nullptr;
	const bool bPlaying = Ui && !Ui->IsPlayBlocked() && Mode && Mode->IsFloorReady() && Wizard && Wizard->IsUp();
	if (!Guard.Told(What, bPlaying, Pad && Pad->IsUsingPad())) { return false; }
	First.Paused(LastDown);
	SetSpeed(World, 1.f);
	Ui->OpenScreen(EGloamScreen::Pause);
	Game->SaveHero(false);                       // whoever pulls the plug now loses nothing
	return true;
}

// Other parts may have slowed the world as well. Only our own share is taken out and put in.
void UGloamPadGuard::SetSpeed(UWorld* World, float Wanted)
{
	if (Slowed.Get() != World) { Given = 1.f; }
	Slowed = World;
	if (!World || FMath::IsNearlyEqual(Wanted, Given, 0.0005f)) { return; }
	UGameplayStatics::SetGlobalTimeDilation(World, UGameplayStatics::GetGlobalTimeDilation(World) / Given * Wanted);
	Given = Wanted;
}

bool UGloamPadGuard::Tick(float DeltaTime)
{
	using GloamPadRules::EEvent;
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const double Wall = FPlatformTime::Seconds();
	const double Awake = GloamPadGuardLocal::AwakeSeconds();
	const bool bSlept = GloamPadRules::IsSleep(Wall - LastWall, Awake - LastAwake);
	LastWall = Wall;
	LastAwake = Awake;
	const bool bGone = bPadLost;
	bPadLost = false;
	if (!World || !GloamPadGuardLocal::IsOn())
	{
		if (World) { SetSpeed(World, 1.f); }
		Guard.Forget();
		bPauseSeen = false;
		return true;
	}

	const UGloamUi* Ui = UGloamUi::Get(World);
	const EGloamScreen Screen = Ui ? Ui->GetScreen() : EGloamScreen::Title;
	const bool bActive = FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive();
	bWasActive |= bActive;                       // a game that never was in front runs on: somebody wants to look at it from outside

	if (Screen == EGloamScreen::Title || Screen == EGloamScreen::Death || (Ui && Ui->IsPlayBlocked() && Screen == EGloamScreen::None))
	{
		Guard.Forget();                          // another floor begins, or none: nothing to run up
		bPauseSeen = false;
	}
	else if (Screen == EGloamScreen::Pause)
	{
		if (!bPauseSeen && !Guard.Stands())
		{
			Guard.Stood();
			First.Paused(LastDown);
		}
		bPauseSeen = true;
	}
	else if (Screen == EGloamScreen::None && bPauseSeen)
	{
		bPauseSeen = false;
		Guard.WentOn();                          // satchel and bench are no pause: closing them costs no time at all
		First.WentOn(0);
	}

	if (bGone) { Tell(EEvent::PadLost); }
	if (bSlept) { Tell(EEvent::Woke); }
	// Asked every frame, so that a floor which gets ready while the window is behind another one stops as well.
	if (bWasActive && !bActive) { Tell(EEvent::WindowLeft); }

	if (!World->IsPaused())
	{
		Guard.Step(FMath::Min(DeltaTime, 0.1f));
		First.Step(FMath::Min(DeltaTime, 0.1f));
	}
	SetSpeed(World, Guard.Speed());
	return true;
}

void UGloamPadGuard::Filter(const UObject* WorldContext, FGloamIntent& Intent)
{
	UGloamPadGuard* Me = Get(WorldContext);
	if (!Me || !GloamPadGuardLocal::IsOn()) { return; }
	Me->LastDown = Intent.Held;
	for (int32 Bit = 0; Bit < 6; ++Bit)
	{
		const uint32 Button = 1u << Bit;
		if (((Intent.Held | Intent.Pressed) & Button) == 0) { Me->First.Released(Button); continue; }
		if (!Me->First.May(Button, Bit != FGloamIntent::BasicBit))
		{
			Intent.Held &= ~Button;
			Intent.Pressed &= ~Button;
		}
	}
}

FText UGloamPadGuard::Words(const UObject* WorldContext)
{
	const UGloamPadGuard* Me = Get(WorldContext);
	switch (Me ? Me->Guard.Why() : GloamPadRules::EWhy::None)
	{
	case GloamPadRules::EWhy::Pad:    return LOCTEXT("Pad", "The pad is gone. The game waits until you go on, with the pad or with the keyboard.");
	case GloamPadRules::EWhy::Window: return LOCTEXT("Window", "The game stopped when another window came to the front.");
	case GloamPadRules::EWhy::Sleep:  return LOCTEXT("Sleep", "The computer was asleep. Nothing has happened in the meantime.");
	default:                          return FText::GetEmpty();
	}
}

#undef LOCTEXT_NAMESPACE
