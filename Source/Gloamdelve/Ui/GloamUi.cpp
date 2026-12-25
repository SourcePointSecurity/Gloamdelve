#include "GloamUi.h"

#include "GloamAssets.h"
#include "GloamController.h"
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamWizard.h"
#include "TimerManager.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Console.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Hero/GloamVowHand.h"
#include "Ui/GloamHud.h"
#include "Ui/GloamWidgets.h"
#include "Widgets/SViewport.h"

namespace GloamUiLocal
{
	constexpr int32 HudLayer = 10;
	constexpr int32 MenuLayer = 50;
	constexpr int32 CoverLayer = 100;

	// Title, hero select, new hero and death leave the world running. Everything else stops it.
	bool Pauses(EGloamScreen Which)
	{
		return Which != EGloamScreen::None && Which != EGloamScreen::Title && Which != EGloamScreen::HeroSelect
			&& Which != EGloamScreen::NewHero && Which != EGloamScreen::Death && Which != EGloamScreen::Saves;
	}

	template <typename TWidget>
	void Drop(TObjectPtr<TWidget>& Widget)
	{
		if (Widget) { Widget->RemoveFromParent(); }
		Widget = nullptr;
	}
}

// ---------------------------------------------------------------- Life

UGloamUi* UGloamUi::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
	const ULocalPlayer* Player = Instance ? Instance->GetFirstGamePlayer() : nullptr;
	return Player ? Player->GetSubsystem<UGloamUi>() : nullptr;
}

void UGloamUi::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UGloamUi::Step), 0.f);
}

void UGloamUi::Deinitialize()
{
	FTSTicker::RemoveTicker(TickHandle);
	if (AGloamController* Old = BoundTo.Get()) { Old->OnDeviceChanged.Remove(DeviceHandle); }
	BoundTo.Reset();
	if (FSlateApplication::IsInitialized())
	{
		GloamUiLocal::Drop(Hud);
		GloamUiLocal::Drop(Host);
		GloamUiLocal::Drop(CoverLayer);
	}
	IconBrushes.Empty();
	Super::Deinitialize();
}

bool UGloamUi::EnsureWidgets()
{
	const ULocalPlayer* Player = GetLocalPlayer();
	APlayerController* Pc = Player ? Player->GetPlayerController(Player->GetWorld()) : nullptr;
	if (!Pc || !Player->ViewportClient || !FSlateApplication::IsInitialized()) { return false; }

	if (AGloamController* Mine = Cast<AGloamController>(Pc); Mine && BoundTo.Get() != Mine)
	{
		if (AGloamController* Old = BoundTo.Get()) { Old->OnDeviceChanged.Remove(DeviceHandle); }
		BoundTo = Mine;
		DeviceHandle = Mine->OnDeviceChanged.AddUObject(this, &UGloamUi::DeviceChanged);
	}

	const bool bGood = Hud && Host && CoverLayer && Host->GetOwningPlayer() == Pc && Hud->IsInViewport() && Host->IsInViewport() && CoverLayer->IsInViewport();
	if (bGood) { return true; }

	// First time, or a new level brought a new controller.
	GloamUiLocal::Drop(Hud);
	GloamUiLocal::Drop(Host);
	GloamUiLocal::Drop(CoverLayer);
	Hud = CreateWidget<UGloamHud>(Pc);
	Host = CreateWidget<UGloamHost>(Pc);
	CoverLayer = CreateWidget<UGloamCover>(Pc);
	if (!Hud || !Host || !CoverLayer)
	{
		UE_LOG(LogGloam, Error, TEXT("The interface could not be created"));
		GloamUiLocal::Drop(Hud);
		GloamUiLocal::Drop(Host);
		GloamUiLocal::Drop(CoverLayer);
		return false;
	}
	Hud->AddToViewport(GloamUiLocal::HudLayer);
	Host->AddToViewport(GloamUiLocal::MenuLayer);
	CoverLayer->AddToViewport(GloamUiLocal::CoverLayer);
	// They change every frame, so Slate must not keep an old picture of them.
	Hud->ForceVolatile(true);
	Host->ForceVolatile(true);
	CoverLayer->ForceVolatile(true);
	Hud->SetVisibility(ESlateVisibility::Collapsed);
	Host->SetVisibility(ESlateVisibility::Collapsed);
	CoverLayer->SetVisibility(ESlateVisibility::HitTestInvisible);
	Host->DeviceChanged(!BoundTo.IsValid() || BoundTo->IsUsingPad());
	if (bLoading) { CoverLayer->SetCover(true, FText()); }
	bPending = true;                            // the next step shows Current and sets the input mode
	return true;
}

// ---------------------------------------------------------------- Every frame

bool UGloamUi::Step(float DeltaTime)
{
	if (!EnsureWidgets()) { return true; }
	if (bPending)
	{
		bPending = false;
		Host->Show(Current, EGloamScreen::None);
		ApplyMode();
	}
	const float Real = FMath::Min(DeltaTime, 0.1f);        // a long hitch must not skip a message
	Host->Step(Real);
	if (!Hud || !Host || !CoverLayer) { return true; }     // a page may have ended the game

	const ULocalPlayer* Player = GetLocalPlayer();
	const UWorld* World = Player ? Player->GetWorld() : nullptr;
	Hud->Step(Real, !World || World->IsPaused());
	CoverLayer->Step(Real);
	const ESlateVisibility Wanted = bWantHud && Current == EGloamScreen::None && !bLoading ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	if (Hud->GetVisibility() != Wanted) { Hud->SetVisibility(Wanted); }
	KeepFocus();
	return true;
}

void UGloamUi::KeepFocus()
{
	const ULocalPlayer* Player = GetLocalPlayer();
	if (Current == EGloamScreen::None || !Player || !Player->ViewportClient || !Host || Host->HasAnyUserFocus()) { return; }
	const FSlateApplication& App = FSlateApplication::Get();
	const UConsole* Console = Player->ViewportClient->ViewportConsole;
	if (!App.IsActive() || (Console && Console->ConsoleActive())) { return; }
	// Take it back only from nobody or from the game view, never from an editor panel.
	const TSharedPtr<SWidget> Holder = App.GetUserFocusedWidget(0);
	const TSharedPtr<SWidget> View = Player->ViewportClient->GetGameViewportWidget();
	if (!Holder || Holder == View) { Host->SetUserFocus(Player->GetPlayerController(Player->GetWorld())); }
}

void UGloamUi::DeviceChanged(bool bPad)
{
	if (Host) { Host->DeviceChanged(bPad); }
}

// ---------------------------------------------------------------- Screens

void UGloamUi::OpenScreen(EGloamScreen Screen)
{
	const EGloamScreen Before = Current;
	if (Screen == EGloamScreen::None && Before == EGloamScreen::None && !bPending) { return; }
	Current = Screen;
	if (!EnsureWidgets()) { bPending = true; return; }
	bPending = false;
	Host->Show(Screen, Before);
	ApplyMode();
}

void UGloamUi::ToggleScreen(EGloamScreen Screen)
{
	if (bLoading || Screen == EGloamScreen::None) { return; }
	const bool bFixed = Current == EGloamScreen::Title || Current == EGloamScreen::HeroSelect || Current == EGloamScreen::NewHero || Current == EGloamScreen::Death || Current == EGloamScreen::Saves;
	if (bFixed || Current == EGloamScreen::LifeCards) { return; }                     // these leave only through their own buttons
	if (Current == Screen || (Current != EGloamScreen::None && Screen == EGloamScreen::Pause)) { CloseScreen(); return; }
	if (!UGloamGameInstance::HeroOf(GetLocalPlayer())) { return; }
	OpenScreen(Screen);
}

void UGloamUi::ApplyMode()
{
	const ULocalPlayer* Player = GetLocalPlayer();
	APlayerController* Pc = Player ? Player->GetPlayerController(Player->GetWorld()) : nullptr;
	if (!Pc || !Host || !CoverLayer) { return; }
	const bool bOpen = Current != EGloamScreen::None;

	Host->SetVisibility(bOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	CoverLayer->bMenuOpen = bOpen;
	CoverLayer->Screen = Current;
	if (bOpen && Hud) { Hud->Peek(false); }     // the button may be let go while the menu has the keys
	Pc->FlushPressedKeys();                     // nothing held on one side may stay held on the other

	// The same mode in play and in menus, so the cursor never jumps or hides while a button is down.
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	if (bOpen) { InputMode.SetWidgetToFocus(Host->TakeWidget()); }
	Pc->SetInputMode(InputMode);
	if (!bOpen) { FSlateApplication::Get().SetAllUserFocusToGameViewport(); }

	const bool bPause = GloamUiLocal::Pauses(Current);
	if (Pc->IsPaused() != bPause) { Pc->SetPause(bPause); }
	Pc->SetShowMouseCursor(BoundTo.IsValid() && !BoundTo->IsUsingPad());
}

void UGloamUi::ShowHud(bool bShow)
{
	bWantHud = bShow;
}

void UGloamUi::ToggleMap()
{
	if (!Hud || Current != EGloamScreen::None || bLoading) { return; }
	if (GloamVowWorld::Stops(Hud, EGloamVowAct::Map)) { return; }
	if (Hud->bMapOpen) { Hud->bMapOpen = false; }            // the page has laid it over the view: away with it first
	else { ToggleScreen(EGloamScreen::FloorMap); }
}

void UGloamUi::ShowMap(bool bShow)
{
	if (Hud) { Hud->Peek(bShow && Current == EGloamScreen::None && !bLoading && !GloamVowWorld::Stops(Hud, EGloamVowAct::Map)); }
}

void UGloamUi::SetLoading(bool bOn, const FText& Line)
{
	bLoading = bOn;
	if (!EnsureWidgets()) { return; }
	CoverLayer->SetCover(bOn, Line);
	if (bOn)
	{
		Hud->Forget();
		CoverLayer->SetCaption(FText(), FText());
	}
}

// ---------------------------------------------------------------- Messages

void UGloamUi::Toast(const FText& Line, const FLinearColor& Colour)
{
	if (EnsureWidgets()) { CoverLayer->AddToast(Line, Colour); }
}

void UGloamUi::ToastLater(const FText& Line, const FLinearColor& Colour)
{
	if (EnsureWidgets()) { CoverLayer->HoldToast(Line, Colour); }
}

void UGloamUi::Banner(const FText& Title, const FText& Under)
{
	if (EnsureWidgets()) { Hud->AddBanner(Title, Under); }
}

void UGloamUi::Caption(const FText& Speaker, const FText& Line, bool bNow)
{
	if (EnsureWidgets()) { CoverLayer->SetCaption(Speaker, Line, bNow); }
}

void UGloamUi::Number(const FVector& At, float Amount, bool bCrit, EGloamElement Element, bool bOnHero)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(GetLocalPlayer());
	if (Game && !Game->GetOptions().bDamageNumbers) { return; }
	if (EnsureWidgets()) { Hud->AddNumber(At, Amount, bCrit, Element, bOnHero); }
}

UGloamHud* UGloamUi::GetHud() const
{
	return Hud;
}

const FSlateBrush* UGloamUi::IconBrush(FName IconName)
{
	const FSlateBrush* Known = IconBrushes.Find(IconName);
	if (!Known)
	{
		UGloamAssets* Assets = UGloamAssets::Get(GetLocalPlayer());
		if (!Assets) { return nullptr; }
		FSlateBrush Fresh;
		Fresh.DrawAs = ESlateBrushDrawType::Image;
		if (UTexture2D* Picture = Assets->Icon(IconName))
		{
			Fresh.SetResourceObject(Picture);
			Fresh.SetImageSize(FVector2f(static_cast<float>(Picture->GetSizeX()), static_cast<float>(Picture->GetSizeY())));
		}
		Known = &IconBrushes.Add(IconName, Fresh);     // a missing picture is remembered too
	}
	return Known->GetResourceObject() ? Known : nullptr;
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamUiLocal
{
	void ScreenCommand(const TArray<FString>& Args, UWorld* World)
	{
		const UEnum* Names = StaticEnum<EGloamScreen>();
		const int64 Value = Args.Num() > 0 ? Names->GetValueByNameString(Args[0]) : INDEX_NONE;
		if (Value < 0 || Value >= GloamCount<EGloamScreen>())
		{
			FString All;
			for (int32 i = 0; i < GloamCount<EGloamScreen>(); ++i) { All += TEXT(" ") + Names->GetNameStringByValue(i); }
			UE_LOG(LogGloam, Display, TEXT("Gloam.Screen <name>. Names:%s"), *All);
			return;
		}
		if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->OpenScreen(static_cast<EGloamScreen>(Value)); }
		else { UE_LOG(LogGloam, Warning, TEXT("Gloam.Screen: there is no player yet")); }
	}

	FAutoConsoleCommandWithWorldAndArgs ScreenCommandEntry(TEXT("Gloam.Screen"), TEXT("Opens a screen by name, for example Gloam.Screen Satchel. None closes it."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ScreenCommand));

	void DemoHud(UWorld* World, const TCHAR* What)
	{
		const UGloamUi* Ui = UGloamUi::Get(World);
		if (UGloamHud* Hud = Ui ? Ui->GetHud() : nullptr) { Hud->Demo(What); }
		else { UE_LOG(LogGloam, Warning, TEXT("There is no play view yet")); }
	}

	// Single hits, crits, fast ticks and healing round the hero, for two seconds.
	void NumbersCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (!World) { return; }
		for (int32 i = 0; i < 40; ++i)
		{
			FTimerHandle Handle;
			World->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(World, [World, i]()
			{
				const AGloamWizard* Wizard = AGloamWizard::Find(World);
				UGloamUi* Ui = UGloamUi::Get(World);
				if (!Wizard || !Ui) { return; }
				const FVector At = Wizard->GetActorLocation() + FVector(0.0, 0.0, 90.0);
				Ui->Number(At + FVector(220.0, -60.0, 0.0), 13.f, false, EGloamElement::Ember, false);       // a burn: one figure that grows
				if (i % 5 == 0) { Ui->Number(At + FVector(FMath::FRandRange(-60.0, 60.0), 260.0, 0.0), FMath::FRandRange(80.f, 140.f), false, static_cast<EGloamElement>(i / 5 % GloamCount<EGloamElement>()), false); }
				if (i % 10 == 3) { Ui->Number(At + FVector(260.0, 260.0, 0.0), 1240.f, true, EGloamElement::Force, false); }
				if (i == 20) { Ui->Number(At, 25.f, false, EGloamElement::Force, true); }
				if (i == 30) { Ui->Number(At, -40.f, false, EGloamElement::Force, true); }
			}), 0.05f * (i + 1), false);
		}
	}

	FAutoConsoleCommandWithWorldAndArgs NumbersEntry(TEXT("Gloam.UiNumbers"), TEXT("Shows every kind of damage number near the hero."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&NumbersCommand));
	FAutoConsoleCommandWithWorld LevelEntry(TEXT("Gloam.UiLevel"), TEXT("Shows the level up display without gaining a level."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { DemoHud(World, TEXT("Level")); }));
	FAutoConsoleCommandWithWorld StreakEntry(TEXT("Gloam.UiStreak"), TEXT("Adds seven to the kill streak on screen."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { DemoHud(World, TEXT("Streak")); }));
	FAutoConsoleCommandWithWorld HurtEntry(TEXT("Gloam.UiHurt"), TEXT("Switches the low health edges on or off, without harm."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { DemoHud(World, TEXT("Hurt")); }));
	FAutoConsoleCommandWithWorld MapEntry(TEXT("Gloam.UiMap"), TEXT("Opens the large map and shows the whole floor on it. Again: back to normal."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { DemoHud(World, TEXT("Map")); }));
	FAutoConsoleCommandWithWorld OmensEntry(TEXT("Gloam.UiOmens"), TEXT("Shows the arrival band with two omens."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { DemoHud(World, TEXT("Omens")); }));
	FAutoConsoleCommandWithWorld ContractEntry(TEXT("Gloam.UiContract"), TEXT("Shows the message of a contract that moved on. Needs a contract with some progress."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { DemoHud(World, TEXT("Contract")); }));

	void CaptionCommand(const TArray<FString>& Args, UWorld* World)
	{
		const FString Words = Args.Num() > 0 ? FString::Join(Args, TEXT(" ")) : FString(TEXT("Mind the third step. It was there yesterday, and it may be there tomorrow, but I would not lean on it."));
		if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->Caption(FText::FromString(TEXT("Orla Quill")), FText::FromString(Words), true); }
	}
	FAutoConsoleCommandWithWorldAndArgs CaptionEntry(TEXT("Gloam.UiCaption"), TEXT("Shows a caption, as if somebody at the Mooring spoke. Words may follow."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&CaptionCommand));

	void PeekCommand(const TArray<FString>& Args, UWorld* World)
	{
		if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->ShowMap(Args.Num() == 0 || Args[0] != TEXT("0")); }
	}
	FAutoConsoleCommandWithWorldAndArgs PeekEntry(TEXT("Gloam.UiPeek"), TEXT("Holds the peek map open. With 0 it lets go."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PeekCommand));
}
#endif
