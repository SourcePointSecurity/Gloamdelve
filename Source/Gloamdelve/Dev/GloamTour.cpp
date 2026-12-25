#include "GloamTour.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Engine/Engine.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Rules/GloamFast.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "UnrealClient.h"

namespace GloamTourLocal
{
	constexpr uint64 ShotFrames = 6;          // the one that asks, the one that is taken, and those that measure it: the picture is packed on the way
	uint64 LastShot = 0;

	bool FileFromLine(FString& Out) { return FParse::Value(FCommandLine::Get(), TEXT("-GloamTour="), Out) && !Out.IsEmpty(); }
}

bool UGloamTour::JustShot()
{
	return GloamTourLocal::LastShot != 0 && GFrameCounter <= GloamTourLocal::LastShot + GloamTourLocal::ShotFrames;
}

bool UGloamTour::ShouldCreateSubsystem(UObject* Outer) const
{
#if UE_BUILD_SHIPPING
	return false;
#else
	FString File;
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->WorldType == EWorldType::Game && GloamTourLocal::FileFromLine(File) && Super::ShouldCreateSubsystem(Outer);
#endif
}

TStatId UGloamTour::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamTour, STATGROUP_Tickables); }

void UGloamTour::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	FString File;
	GloamTourLocal::FileFromLine(File);
	if (!FFileHelper::LoadFileToStringArray(Steps, *File))
	{
		UE_LOG(LogGloam, Error, TEXT("TOUR cannot read %s"), *File);
		Finish(3);
		return;
	}
	// The window is off screen and never active, so pad input would be thrown away.
	if (FSlateApplication::IsInitialized()) { FSlateApplication::Get().SetHandleDeviceInputWhenApplicationNotActive(true); }
	// Nor may the game stop because of that.
	if (IConsoleVariable* Guard = IConsoleManager::Get().FindConsoleVariable(TEXT("Gloam.Trial.PadGuard"))) { Guard->Set(0, ECVF_SetByCode); }
	bRunning = true;
	UE_LOG(LogGloam, Log, TEXT("TOUR begins: %s"), *File);
}

void UGloamTour::Finish(int32 Code)
{
	bRunning = false;
	UE_LOG(LogGloam, Log, TEXT("TOUR ends with %d"), Code);
	FPlatformMisc::RequestExitWithStatus(false, static_cast<uint8>(Code));
}

void UGloamTour::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!bRunning) { return; }
	const float Real = static_cast<float>(FApp::GetDeltaTime());
	++Frames;
	FrameSum += Real;
	FrameWorst = FMath::Max(FrameWorst, static_cast<double>(Real));
	GloamFast::AddClocks();

	if (!Mode.IsEmpty())
	{
		Left -= Real;
		const AGloamGameMode* Game = AGloamGameMode::Get(this);
		if (Mode == TEXT("ready"))
		{
			if (Game && Game->IsFloorReady()) { Mode.Empty(); }
			else if (Left <= 0.f) { UE_LOG(LogGloam, Error, TEXT("TOUR no floor became ready")); Finish(4); return; }
		}
		else if (Mode == TEXT("hunt")) { Hunt(Real); }
		else if (Mode == TEXT("exit"))
		{
			const AGloamWizard* Wizard = AGloamWizard::Find(this);
			if (Game && Game->IsFloorReady() && Wizard && Wizard->IsUp())
			{
				const FVector Goal = Game->GetFloorInfo().CellToWorld(Game->GetFloorInfo().Exit);
				if (FVector::Dist2D(Goal, Wizard->GetActorLocation()) < 120.0)
				{
					UE_LOG(LogGloam, Log, TEXT("TOUR reached the hatch"));
					Left = 0.f;
				}
				else { WalkTo(*Wizard, Goal); }
			}
		}
		if (!Mode.IsEmpty() && Left <= 0.f)
		{
			if (Mode == TEXT("tap")) { Button(Tapped, false); }
			if (Mode == TEXT("hunt") || Mode == TEXT("exit")) { Calm(); }
			Mode.Empty();
		}
	}
	SendAxes();
	if (!Mode.IsEmpty()) { return; }
	if (Next >= Steps.Num()) { Finish(0); return; }
	Begin(Steps[Next++].TrimStartAndEnd());
}

void UGloamTour::Begin(const FString& Line)
{
	if (Line.IsEmpty() || Line.StartsWith(TEXT("#"))) { return; }
	TArray<FString> Words;
	Line.ParseIntoArrayWS(Words);
	const FString Word = Words[0].ToLower();
	const FString One = Words.Num() > 1 ? Words[1] : FString();
	const float Number = Words.Num() > 1 ? FCString::Atof(*One) : 0.f;
	UE_LOG(LogGloam, Log, TEXT("TOUR > %s"), *Line);

	if (Word == TEXT("ready")) { Mode = Word; Left = Number > 0.f ? Number : 90.f; }
	else if (Word == TEXT("wait") || Word == TEXT("hunt") || Word == TEXT("exit")) { Mode = Word; Left = Number; SpellClock = 0.f; }
	else if (Word == TEXT("tap"))
	{
		Tapped = FName(*One);
		Button(Tapped, true);
		Mode = Word;
		Left = Words.Num() > 2 ? FCString::Atof(*Words[2]) : 0.08f;
	}
	else if (Word == TEXT("down")) { Button(FName(*One), true); }
	else if (Word == TEXT("up")) { Button(FName(*One), false); }
	else if (Word == TEXT("axis")) { Axes.Add(FName(*One), Words.Num() > 2 ? FCString::Atof(*Words[2]) : 0.f); }
	else if (Word == TEXT("calm")) { Calm(); }
	else if (Word == TEXT("report")) { Report(); }
	else if (Word == TEXT("shot"))
	{
		FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Tour") / (One + TEXT(".png"))), true, false);
		GloamTourLocal::LastShot = GFrameCounter;
		Mode = TEXT("wait");
		Left = 0.4f;
	}
	else if (GEngine) { GEngine->Exec(GetWorld(), *Line); }
}

void UGloamTour::Button(FName Key, bool bDown)
{
	if (!FSlateApplication::IsInitialized()) { return; }
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	FSlateApplication& Slate = FSlateApplication::Get();
	if (bDown)
	{
		Buttons.Add(Key);
		Slate.OnControllerButtonPressed(Key, Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
	}
	else if (Buttons.Remove(Key) > 0)
	{
		Slate.OnControllerButtonReleased(Key, Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
	}
}

void UGloamTour::SendAxes()
{
	if (!FSlateApplication::IsInitialized()) { return; }
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	for (auto It = Axes.CreateIterator(); It; ++It)
	{
		FSlateApplication::Get().OnControllerAnalog(It.Key(), Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), It.Value());
		if (It.Value() == 0.f) { It.RemoveCurrent(); }          // the zero has been sent once
	}
}

void UGloamTour::Calm()
{
	for (TPair<FName, float>& Axis : Axes) { Axis.Value = 0.f; }
	for (const FName& Key : Buttons.Array()) { Button(Key, false); }
}

void UGloamTour::Report()
{
	const AGloamGameMode* Game = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const UGloamUi* Ui = UGloamUi::Get(this);
	int32 Standing = 0;
	if (Game)
	{
		for (const TWeakObjectPtr<AGloamFoe>& Foe : Game->GetFoes()) { Standing += Foe.IsValid() && Foe->IsUp() ? 1 : 0; }
	}
	int32 Carried = 0;
	if (Hero)
	{
		for (const FGloamItem& Item : Hero->Data().Pack) { Carried += Item.IsValid() ? 1 : 0; }
	}
	UE_LOG(LogGloam, Log, TEXT("TOUR facts: floor %d, at %s, health %.0f/%.0f, mana %.0f, level %d, xp %.0f, kills %d, items %d, foes standing %d, screen %d, paused %d"),
		Game ? Game->GetFloorInfo().Floor : -1, Wizard ? *Wizard->GetActorLocation().ToCompactString() : TEXT("nowhere"),
		Wizard ? Wizard->GetHealth() : 0.f, Wizard ? Wizard->GetMaxHealth() : 0.f, Wizard ? Wizard->GetMana() : 0.f,
		Hero ? Hero->Data().Level : 0, Hero ? Hero->Data().Xp : 0.f, Hero ? Hero->Data().Kills : 0, Carried, Standing,
		Ui ? static_cast<int32>(Ui->GetScreen()) : -1, GetWorld()->IsPaused() ? 1 : 0);
	UE_LOG(LogGloam, Log, TEXT("TOUR aim %.2f %.2f; frames: %d, average %.1f ms, worst %.1f ms"), Wizard ? Wizard->GetAim().X : 0.0, Wizard ? Wizard->GetAim().Y : 0.0, Frames, Frames > 0 ? FrameSum / Frames * 1000.0 : 0.0, FrameWorst * 1000.0);
	UE_LOG(LogGloam, Log, TEXT("TOUR %s"), *GloamFast::ClockLine());
	UE_LOG(LogGloam, Log, TEXT("TOUR %s"), *GloamFast::CountLine());
	Frames = 0;
	FrameSum = FrameWorst = 0.0;
}

void UGloamTour::Stick(const TCHAR* Side, const FVector& Direction)
{
	const FRotationMatrix Camera(FRotator(0.f, GloamConst::CameraYaw, 0.f));
	Axes.Add(FName(*FString::Printf(TEXT("Gamepad_%sX"), Side)), static_cast<float>(Direction | Camera.GetUnitAxis(EAxis::Y)));
	Axes.Add(FName(*FString::Printf(TEXT("Gamepad_%sY"), Side)), static_cast<float>(Direction | Camera.GetUnitAxis(EAxis::X)));
}

void UGloamTour::WalkTo(const AGloamWizard& Wizard, const FVector& Goal)
{
	const FVector Here = Wizard.GetActorLocation();
	FVector Toward = Goal;
	const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(GetWorld(), Here, Goal);
	if (Path)
	{
		for (int32 Index = 1; Index < Path->PathPoints.Num(); ++Index)
		{
			Toward = Path->PathPoints[Index];
			if (FVector::Dist2D(Toward, Here) > 60.0) { break; }
		}
	}
	Stick(TEXT("Left"), (Toward - Here).GetSafeNormal2D());
}

void UGloamTour::Hunt(float DeltaTime)
{
	const AGloamGameMode* Game = AGloamGameMode::Get(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Game || !Wizard || !Wizard->IsUp()) { Calm(); return; }
	const FVector Here = Wizard->GetActorLocation();
	const AGloamFoe* Prey = nullptr;
	double Best = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<AGloamFoe>& Foe : Game->GetFoes())
	{
		if (!Foe.IsValid() || !Foe->IsUp()) { continue; }
		const double Far = FVector::Dist2D(Foe->GetActorLocation(), Here);
		if (Far < Best) { Best = Far; Prey = Foe.Get(); }
	}
	if (!Prey) { Calm(); return; }

	const FVector Way = (Prey->GetActorLocation() - Here).GetSafeNormal2D();
	const FName Trigger(TEXT("Gamepad_RightTriggerAxis"));
	const FName TriggerKey(TEXT("Gamepad_RightTrigger"));
	SpellClock -= DeltaTime;
	FHitResult Wall;
	const FVector Eye(Here.X, Here.Y, 90.0);
	const FVector Mark(Prey->GetActorLocation().X, Prey->GetActorLocation().Y, 90.0);
	const bool bBlocked = GetWorld()->LineTraceSingleByObjectType(Wall, Eye, Mark, FCollisionObjectQueryParams(ECC_WorldStatic));
	// Those who fight hand to hand have to be near enough to land a blow.
	const bool bClose = Wizard->HeroClass() == EGloamHeroClass::Bellwarden || Wizard->HeroClass() == EGloamHeroClass::Wickblade;
	if (Best > (bClose ? 170.0 : 850.0) || bBlocked)
	{
		WalkTo(*Wizard, Prey->GetActorLocation());
		Stick(TEXT("Right"), FVector::ZeroVector);
		Axes.Add(Trigger, 0.f);
		if (Buttons.Contains(TriggerKey)) { Button(TriggerKey, false); }
		return;
	}
	// Fight on the move: circle, and give ground when something is close.
	const FVector Side(-Way.Y, Way.X, 0.0);
	Stick(TEXT("Left"), (Best < (bClose ? 90.0 : 380.0) ? -Way : FVector::ZeroVector) * 0.8 + Side * 0.45);
	Stick(TEXT("Right"), Way);
	Axes.Add(Trigger, 1.f);
	if (!Buttons.Contains(TriggerKey)) { Button(TriggerKey, true); }
	const FName Lance(TEXT("Gamepad_FaceButton_Left"));
	if (SpellClock <= 0.f)
	{
		Button(Lance, !Buttons.Contains(Lance));
		SpellClock = 0.15f;
	}
}
