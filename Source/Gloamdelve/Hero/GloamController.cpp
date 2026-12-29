#include "GloamController.h"
#include "Hero/GloamFamiliar.h"
#include "Hero/GloamTradeHands.h"

#include "Hero/GloamDeviceWatcher.h"
#include "Hero/GloamFlow4.h"
#include "Hero/GloamPadGuard.h"
#include "Hero/GloamSpellCaster.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Gloamdelve.h"
#include "Ui/GloamPages4.h"
#include "World/GloamLevelLinks.h"

#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Misc/AutomationTest.h"

namespace GloamControllerLocal
{
	struct FBinding
	{
		FKey Pad;
		const TCHAR* PadLabel;
		FKey Desk;
		const TCHAR* DeskLabel;
	};

	// In the order of EGloamInput. Built on first use, because the engine's keys must exist first.
	const TArray<FBinding>& Bindings()
	{
		static const TArray<FBinding> Table =
		{
			{ EKeys::Gamepad_FaceButton_Bottom, TEXT("A"),       EKeys::E,                TEXT("E") },      // Interact
			{ EKeys::Gamepad_FaceButton_Right,  TEXT("B"),       EKeys::SpaceBar,         TEXT("Space") },  // Dodge
			{ EKeys::Gamepad_RightTrigger,      TEXT("RT"),      EKeys::LeftMouseButton,  TEXT("LMB") },    // Basic
			{ EKeys::Gamepad_FaceButton_Left,   TEXT("X"),       EKeys::RightMouseButton, TEXT("RMB") },    // Spell1
			{ EKeys::Gamepad_FaceButton_Top,    TEXT("Y"),       EKeys::One,              TEXT("1") },      // Spell2
			{ EKeys::Gamepad_RightShoulder,     TEXT("RB"),      EKeys::Two,              TEXT("2") },      // Spell3
			{ EKeys::Gamepad_LeftShoulder,      TEXT("LB"),      EKeys::Three,            TEXT("3") },      // Spell4
			{ EKeys::Gamepad_LeftTrigger,       TEXT("LT"),      EKeys::Four,             TEXT("4") },      // Spell5
			{ EKeys::Gamepad_DPad_Up,           TEXT("D-Up"),    EKeys::Q,                TEXT("Q") },      // Tonic
			{ EKeys::Gamepad_DPad_Down,         TEXT("D-Down"),  EKeys::Tab,              TEXT("Tab") },    // Map
			{ EKeys::Gamepad_Special_Left,      TEXT("Back"),    EKeys::I,                TEXT("I") },      // Satchel
			{ EKeys::Gamepad_DPad_Left,         TEXT("D-Left"),  EKeys::K,                TEXT("K") },      // Spells
			{ EKeys::Gamepad_DPad_Right,        TEXT("D-Right"), EKeys::C,                TEXT("C") },      // Attributes
			{ EKeys::Gamepad_Special_Right,     TEXT("Start"),   EKeys::Escape,           TEXT("Esc") },    // Pause
			{ EKeys::Gamepad_RightThumbstick,   TEXT("R3"),      EKeys::T,                TEXT("T") },      // LockOn
			{ EKeys::Gamepad_LeftThumbstick,    TEXT("L3"),      EKeys::X,                TEXT("X") },      // Peek
			{ EKeys::Invalid,                   TEXT("L3"),      EKeys::LeftAlt,          TEXT("Alt") },    // SecondHand; on the pad a short Peek
		};
		return Table;
	}
	static_assert(GloamCount<EGloamInput>() == 17, "Bindings must have one row per EGloamInput");
}

AGloamController::AGloamController()
{
	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	bShouldPerformFullTickWhenPaused = true;                   // PlayerTick also follows the device in use inside paused menus
}

AGloamController* AGloamController::Find(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? Cast<AGloamController>(World->GetFirstPlayerController()) : nullptr;
}

FKey AGloamController::PadButton(EGloamInput Input)
{
	const auto& Table = GloamControllerLocal::Bindings();
	const int32 Index = GloamIndex(Input);
	return Table.IsValidIndex(Index) ? Table[Index].Pad : EKeys::Invalid;
}

FText AGloamController::ButtonLabel(EGloamInput Input, bool bPad)
{
	const TArray<GloamControllerLocal::FBinding>& Table = GloamControllerLocal::Bindings();
	const int32 Index = GloamIndex(Input);
	if (!Table.IsValidIndex(Index))
	{
		return FText::GetEmpty();
	}
	return FText::FromString(bPad ? Table[Index].PadLabel : Table[Index].DeskLabel);
}

void AGloamController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController() && FSlateApplication::IsInitialized())
	{
		Watcher = MakeShared<FGloamDeviceWatcher>();
		TWeakObjectPtr<AGloamController> WeakThis(this);
		Watcher->IsMenuOpen = [WeakThis]()
		{
			const UGloamUi* Ui = WeakThis.IsValid() ? UGloamUi::Get(WeakThis.Get()) : nullptr;
			return Ui && Ui->GetScreen() != EGloamScreen::None;
		};
		FSlateApplication& App = FSlateApplication::Get();
		App.RegisterInputPreProcessor(Watcher, EInputPreProcessorType::Game);
		AppActiveHandle = App.OnApplicationActivationStateChanged().AddUObject(this, &AGloamController::AppActiveChanged);
	}
	ApplyDevice(bUsingPad, true);
}

void AGloamController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication& App = FSlateApplication::Get();
		if (Watcher.IsValid())
		{
			App.UnregisterInputPreProcessor(Watcher);
		}
		App.OnApplicationActivationStateChanged().Remove(AppActiveHandle);
	}
	if (Watcher.IsValid())
	{
		Watcher->IsMenuOpen = nullptr;
		Watcher.Reset();
	}
	Super::EndPlay(Reason);
}

void AGloamController::AppActiveChanged(const bool bActive)
{
	// Key releases are not seen while another program is in front.
	bFlushWanted = true;
	if (Watcher.IsValid())
	{
		Watcher->ForgetKeys();
	}
}

void AGloamController::SetupInputComponent()
{
	Super::SetupInputComponent();

	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Enhanced)
	{
		UE_LOG(LogGloam, Error, TEXT("The input component is %s, not an Enhanced Input one. Check Config/DefaultInput.ini."),
			*GetNameSafe(InputComponent ? InputComponent->GetClass() : nullptr));
		return;
	}

	if (!PlayContext)
	{
		auto MakeAction = [this](const TCHAR* ActionName, EInputActionValueType Type)
		{
			UInputAction* Action = NewObject<UInputAction>(this, FName(ActionName));
			Action->ValueType = Type;
			Action->bTriggerWhenPaused = false;
			return Action;
		};

		PlayContext = NewObject<UInputMappingContext>(this, TEXT("IMC_GloamPlay"));

		const TArray<GloamControllerLocal::FBinding>& Table = GloamControllerLocal::Bindings();
		for (int32 Index = 0; Index < Table.Num(); ++Index)
		{
			UInputAction* Action = MakeAction(*FString::Printf(TEXT("IA_Gloam%d"), Index), EInputActionValueType::Boolean);
			if (Table[Index].Pad.IsValid()) { PlayContext->MapKey(Action, Table[Index].Pad); }
			PlayContext->MapKey(Action, Table[Index].Desk);
			Actions.Add(Action);
		}

		// Raw sticks. The dead zone is applied in RoutePlay, so an option change works at once.
		MoveStickAction = MakeAction(TEXT("IA_GloamMoveStick"), EInputActionValueType::Axis2D);
		PlayContext->MapKey(MoveStickAction, EKeys::Gamepad_Left2D);
		AimStickAction = MakeAction(TEXT("IA_GloamAimStick"), EInputActionValueType::Axis2D);
		// The engine's game viewport turns the right stick upside down before we see it (SceneViewport.cpp), so turn it back.
		UInputModifierNegate* Upright = NewObject<UInputModifierNegate>(PlayContext);
		Upright->bX = false;
		Upright->bY = true;
		Upright->bZ = false;
		PlayContext->MapKey(AimStickAction, EKeys::Gamepad_Right2D).Modifiers.Add(Upright);

		// Opposite keys cancel instead of the last one winning.
		MoveKeysAction = MakeAction(TEXT("IA_GloamMoveKeys"), EInputActionValueType::Axis2D);
		MoveKeysAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
		auto MapMove = [this](const FKey& Key, bool bUpAxis, bool bNegative)
		{
			TArray<TObjectPtr<UInputModifier>> Modifiers;
			if (bUpAxis)
			{
				Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(PlayContext));
			}
			if (bNegative)
			{
				Modifiers.Add(NewObject<UInputModifierNegate>(PlayContext));
			}
			FEnhancedActionKeyMapping& Mapping = PlayContext->MapKey(MoveKeysAction, Key);
			Mapping.Modifiers = MoveTemp(Modifiers);
		};
		MapMove(EKeys::W, true, false);
		MapMove(EKeys::S, true, true);
		MapMove(EKeys::D, false, false);
		MapMove(EKeys::A, false, true);
	}

	for (int32 Index = 0; Index < Actions.Num(); ++Index)
	{
		const uint32 Bit = 1u << Index;
		Enhanced->BindActionValueLambda(Actions[Index], ETriggerEvent::Started,
			[this, Bit](const FInputActionValue&) { PressedBits |= Bit; HeldBits |= Bit; });
		Enhanced->BindActionValueLambda(Actions[Index], ETriggerEvent::Triggered,
			[this, Bit](const FInputActionValue&) { HeldBits |= Bit; });
	}
	Enhanced->BindActionValueLambda(MoveStickAction, ETriggerEvent::Triggered,
		[this](const FInputActionValue& Value) { MoveStick = Value.Get<FVector2D>(); });
	Enhanced->BindActionValueLambda(MoveKeysAction, ETriggerEvent::Triggered,
		[this](const FInputActionValue& Value) { MoveKeys = Value.Get<FVector2D>(); });
	Enhanced->BindActionValueLambda(AimStickAction, ETriggerEvent::Triggered,
		[this](const FInputActionValue& Value) { AimStick = Value.Get<FVector2D>(); });

	if (UEnhancedInputLocalPlayerSubsystem* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (!Input->HasMappingContext(PlayContext))
		{
			Input->AddMappingContext(PlayContext, 0);
		}
	}
	else
	{
		UE_LOG(LogGloam, Error, TEXT("No Enhanced Input subsystem for this player; there will be no input."));
	}
}

void AGloamController::OnPossess(APawn* NewPawn)
{
	Super::OnPossess(NewPawn);
	if (AGloamWizard* Wizard = Cast<AGloamWizard>(NewPawn))
	{
		SetAudioListenerOverride(Wizard->Ears, FVector::ZeroVector, FRotator::ZeroRotator);
	}
}

void AGloamController::OnUnPossess()
{
	ClearAudioListenerOverride();
	Super::OnUnPossess();
}

void AGloamController::PlayerTick(float DeltaTime)
{
	const UGloamUi* Ui = UGloamUi::Get(this);
	const bool bBlocked = Ui && Ui->IsPlayBlocked();

	// A key released inside a menu never reaches the game, so its old state is dropped when play starts again.
	// A pad button that is still down comes back by itself with its next repeat.
	if (bFlushWanted || (bWasBlocked && !bBlocked))
	{
		FlushPressedKeys();
		bFlushWanted = false;
	}
	bWasBlocked = bBlocked;

	PressedBits = 0;
	HeldBits = 0;
	MoveStick = FVector2D::ZeroVector;
	MoveKeys = FVector2D::ZeroVector;
	AimStick = FVector2D::ZeroVector;

	Super::PlayerTick(DeltaTime);                              // runs the action callbacks

	if (Watcher.IsValid())
	{
		ApplyDevice(Watcher->IsPad(), false);
	}
	RoutePlay();
}

void AGloamController::ApplyDevice(bool bPad, bool bForce)
{
	if (bPad == bUsingPad && !bForce)
	{
		return;
	}
	bUsingPad = bPad;
	SetShowMouseCursor(!bPad);
	OnDeviceChanged.Broadcast(bPad);
}

bool AGloamController::IsLeftOver(EGloamInput Input) const
{
	const TArray<GloamControllerLocal::FBinding>& Table = GloamControllerLocal::Bindings();
	const int32 Index = GloamIndex(Input);
	return Watcher.IsValid() && Table.IsValidIndex(Index)
		&& (Watcher->BeganInMenu(Table[Index].Pad) || Watcher->BeganInMenu(Table[Index].Desk));
}

bool AGloamController::RouteMenus()
{
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Ui)
	{
		return false;
	}
	struct FDoor
	{
		EGloamInput Input;
		EGloamScreen Screen;
	};
	static constexpr FDoor Doors[] =
	{
		{ EGloamInput::Pause, EGloamScreen::Pause },
		{ EGloamInput::Satchel, EGloamScreen::Satchel },
		{ EGloamInput::Spells, EGloamScreen::Spells },
		{ EGloamInput::Attributes, EGloamScreen::Attributes },
	};
	for (const FDoor& Door : Doors)
	{
		if (Pressed(Door.Input))
		{
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
			Ui->ToggleScreen(GloamPages4::DoorFor(Door.Screen, Hero ? &Hero->Data() : nullptr, Hero ? Hero->MasteryPoints() : 0));
			return true;
		}
	}
	if (Pressed(EGloamInput::Map))
	{
		Ui->ToggleMap();
		if (Ui->IsPlayBlocked())
		{
			return true;                                       // the page of the map is open
		}
	}

	// With a second calling a short press of Peek turns the hand and a long one shows the map. Alt turns it at once.
	const AGloamWizard* Hands = Cast<AGloamWizard>(GetPawn());
	UGloamSecondHand* Second = Hands && Hands->bInputOn ? UGloamSecondHand::Get(Hands) : nullptr;
	if (Second && Second->IsReady())
	{
		using EPeek = GloamSecondHandRules::EPeek;
		const bool bSkill = Pressed(EGloamInput::Spell1) || Pressed(EGloamInput::Spell2) || Pressed(EGloamInput::Spell3);
		EPeek Way = PeekClock.Step(Pressed(EGloamInput::Peek), Held(EGloamInput::Peek), GetWorld()->GetDeltaSeconds());
		if (bSkill && PeekClock.Hurry()) { Way = EPeek::Turn; }
		if (Way == EPeek::Turn || Pressed(EGloamInput::SecondHand))
		{
			Second->Turn();
		}
		else if (Way == EPeek::Open)
		{
			bPeeking = true;
			Ui->ShowMap(true);
		}
		else if (!Held(EGloamInput::Peek))
		{
			EndPeek();
		}
		return false;
	}

	// Peek: a point to spend comes first, but not in the middle of a fight, where a full screen would be the last thing wanted.
	if (Pressed(EGloamInput::Peek))
	{
		const AGloamWizard* Wizard = Cast<AGloamWizard>(GetPawn());
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
		const bool bBusy = Wizard && Wizard->GetCaster() && Wizard->GetCaster()->InFight();
		if (Hero && Hero->MasteryPoints() > 0 && !bBusy && !GloamPages4::IsPeekTaken(Hero->Data()))
		{
			Ui->ToggleScreen(EGloamScreen::Masteries);
			return true;
		}
		bPeeking = true;
		Ui->ShowMap(true);
	}
	else if (!Held(EGloamInput::Peek))
	{
		EndPeek();
	}
	return false;
}

void AGloamController::EndPeek()
{
	PeekClock.Forget();
	if (bPeeking)
	{
		bPeeking = false;
		if (AGloamLevelsKeeper* Levels = AGloamLevelsKeeper::Find(this)) { Levels->ShutMap(); }
		if (UGloamUi* Ui = UGloamUi::Get(this))
		{
			Ui->ShowMap(false);
		}
	}
}

void AGloamController::RoutePlay()
{
	AGloamWizard* Wizard = Cast<AGloamWizard>(GetPawn());
	if (!Wizard)
	{
		return;
	}

	FGloamIntent Intent;
	Intent.bPad = bUsingPad;

	const UGloamUi* Ui = UGloamUi::Get(this);
	if ((Ui && Ui->IsPlayBlocked()) || IsPaused() || !Wizard->IsUp())
	{
		EndPeek();
		KeptUse.Forget();
		KeptTonic.Forget();
		Wizard->TakeIntent(Intent);                            // lets go of everything
		return;
	}

	for (int32 Index = 0; Index < GloamCount<EGloamInput>(); ++Index)
	{
		if (((PressedBits | HeldBits) & (1u << Index)) != 0 && IsLeftOver(static_cast<EGloamInput>(Index)))
		{
			PressedBits &= ~(1u << Index);
			HeldBits &= ~(1u << Index);
		}
	}

	if (RouteMenus())
	{
		EndPeek();
		Wizard->TakeIntent(Intent);
		return;
	}

	// While the map is held open on a floor with levels, LB and RB turn its pages and cast nothing.
	if (AGloamLevelsKeeper* Levels = bPeeking ? AGloamLevelsKeeper::Find(this) : nullptr)
	{
		if (Pressed(EGloamInput::Spell4)) { Levels->TurnPage(-1); }
		if (Pressed(EGloamInput::Spell3)) { Levels->TurnPage(1); }
		const uint32 Shoulders = (1u << GloamIndex(EGloamInput::Spell3)) | (1u << GloamIndex(EGloamInput::Spell4));
		PressedBits &= ~Shoulders;
		HeldBits &= ~Shoulders;
	}

	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	const FGloamOptions Options = Game ? Game->GetOptions() : FGloamOptions();
	const bool bSmooth = GloamFlow4::IsOn();
	const float Passed = GetWorld()->GetDeltaSeconds();
	FVector2D Tilt = GloamStick::Shape(bSmooth ? CalmMove.Step(MoveStick, Passed) : MoveStick, Options.MoveDeadZone);
	if (bSmooth) { Tilt = GloamFlow4Rules::Ease(Tilt); }
	const FVector2D Turn = bSmooth ? CalmAim.Step(AimStick, Passed) : AimStick;
	FVector2D Walk = Tilt + MoveKeys;
	Intent.Move = GloamStick::ToFloor(Walk).GetClampedToMaxSize(1.0);
	Intent.Look = GloamStick::ToFloor(GloamStick::Shape(Turn, Options.AimDeadZone)).GetClampedToMaxSize(1.0);
	// During the entrance of a boss A, E and space only skip it. The boss reads those keys itself, so here they are dropped.
	const bool bShowing = Wizard->EnteringBoss() != nullptr;
	Intent.bDodge = Pressed(EGloamInput::Dodge) && !(bShowing && WasInputKeyJustPressed(EKeys::SpaceBar));
	Intent.bTonic = Pressed(EGloamInput::Tonic);
	if (Intent.bTonic) { GloamFlow4::Pressed(this, EGloamHand::Tonic); }
	// The next bottle, asked for while the last one is about to end, comes when it has ended.
	if (KeptTonic.Wants(bSmooth && Intent.bTonic && Wizard->TonicLeft <= GloamFlow4Rules::TonicSeconds, GloamFlow4Rules::TonicSeconds + 0.1f, Passed))
	{
		Intent.bTonic = Wizard->TonicLeft <= 0.f;
		if (Intent.bTonic) { KeptTonic.Forget(); }
	}
	Intent.bLockOn = Pressed(EGloamInput::LockOn);

	static constexpr EGloamInput CastInputs[] =
	{
		EGloamInput::Basic, EGloamInput::Spell1, EGloamInput::Spell2, EGloamInput::Spell3, EGloamInput::Spell4, EGloamInput::Spell5
	};
	for (int32 Bit = 0; Bit < UE_ARRAY_COUNT(CastInputs); ++Bit)
	{
		Intent.Held |= Held(CastInputs[Bit]) ? (1u << Bit) : 0u;
		Intent.Pressed |= Pressed(CastInputs[Bit]) ? (1u << Bit) : 0u;
	}
	UGloamPadGuard::Filter(this, Intent);                      // the first press after a pause casts nothing
	UGloamTradeHands::Steer(*Wizard, Intent, AimStick, Held(EGloamInput::Interact), Passed);      // hands that are busy: the stick is theirs
	Wizard->TakeIntent(Intent);

	// A hand put out a step too early takes hold as soon as something is in reach.
	const bool bReaches = KeptUse.Wants(Pressed(EGloamInput::Interact), bSmooth ? GloamFlow4Rules::UseSeconds : 0.f, Passed);
	bool bUsed = false;
	if (bShowing || !Wizard->bInputOn) { KeptUse.Forget(); }
	else if (bReaches)
	{
		if (Pressed(EGloamInput::Interact)) { GloamFlow4::Pressed(this, EGloamHand::Use); }
		if (AGloamGameMode* Mode = AGloamGameMode::Get(this))
		{
			if (Mode->Interact(Wizard))
			{
				bUsed = true;
				KeptUse.Forget();
				GloamFlow4::Acted(this, EGloamHand::Use);
				if (Wizard->IsUp() && !Wizard->GetCaster()->CastRecently()) { Wizard->Perform(EGloamAct::Use, 0.55f, 0.4f); }
			}
		}
	}
	// Talking, opening, fishing, lock work, and the early-press buffer all
	// take priority. Only a fresh uninterrupted hold can signal a pet.
	if (auto* Pet = Wizard->FindComponentByClass<UGloamFamiliar>())
	{
		Pet->Input(*Wizard,Pressed(EGloamInput::Interact),Held(EGloamInput::Interact),!bShowing && !bUsed && Wizard->bInputOn,Passed);
	}
}

void AGloamController::Rumble(float Strength, float Seconds)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(this);
	if (!bUsingPad || Strength <= 0.f || Seconds <= 0.f || !Game || !Game->GetOptions().bRumble)
	{
		return;
	}
	PlayDynamicForceFeedback(FMath::Min(Strength, 1.f), Seconds, true, true, true, true);
}

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamStickTest, "Gloamdelve.Input.Stick",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamStickTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Inside the dead zone is still"), GloamStick::Shape(FVector2D(0.1, 0.2), 0.24f).IsZero());
	TestTrue(TEXT("Just outside is slow"), GloamStick::Shape(FVector2D(0.25, 0.0), 0.24f).Size() < 0.05);
	TestTrue(TEXT("Full tilt is one"), FMath::IsNearlyEqual(GloamStick::Shape(FVector2D(1.0, 0.0), 0.24f).Size(), 1.0, 0.001));
	TestTrue(TEXT("Corners do not pass one"), GloamStick::Shape(FVector2D(1.0, 1.0), 0.24f).Size() < 1.001);

	// The camera looks along +X +Y, so up on the stick must run that way and right must be clockwise from it.
	const FVector Up = GloamStick::ToFloor(FVector2D(0.0, 1.0));
	const FVector Right = GloamStick::ToFloor(FVector2D(1.0, 0.0));
	TestTrue(TEXT("Up is away from the camera"), Up.Equals(FVector(UE_HALF_SQRT_2, UE_HALF_SQRT_2, 0.0), 0.001));
	TestTrue(TEXT("Right is right"), Right.Equals(FVector(-UE_HALF_SQRT_2, UE_HALF_SQRT_2, 0.0), 0.001));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamDeviceTest, "Gloamdelve.Input.DeviceSwap",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamDeviceTest::RunTest(const FString& Parameters)
{
	FGloamDeviceWatcher Watch;
	Watch.NoteMouse(1.0, 3.f);
	TestTrue(TEXT("A bump of the desk is ignored"), Watch.IsPad());
	for (int32 Step = 0; Step < 20; ++Step)
	{
		Watch.NoteMouse(2.0 + Step * 0.001, 1.f);              // slow hand on a fast mouse
	}
	TestFalse(TEXT("Real movement switches to the mouse"), Watch.IsPad());

	int32 Swaps = 0;
	bool bLast = Watch.IsPad();
	for (int32 Step = 0; Step < 120; ++Step)                   // stick held over while the mouse still moves
	{
		const double Now = 5.0 + Step / 60.0;
		Watch.NotePad(Now);
		Watch.NoteMouse(Now + 0.005, 30.f);
		Watch.NoteDesk(Now + 0.006);
		Swaps += Watch.IsPad() != bLast ? 1 : 0;
		bLast = Watch.IsPad();
	}
	TestEqual(TEXT("Both at once swaps only once"), Swaps, 1);
	Watch.NoteDesk(20.0);
	TestFalse(TEXT("A key press takes over when the pad rests"), Watch.IsPad());

	Watch.NoteDown(EKeys::Gamepad_FaceButton_Right, true);
	TestTrue(TEXT("A press in a menu is remembered"), Watch.BeganInMenu(EKeys::Gamepad_FaceButton_Right));
	Watch.NoteUp(EKeys::Gamepad_FaceButton_Right);
	TestFalse(TEXT("Its release forgets it"), Watch.BeganInMenu(EKeys::Gamepad_FaceButton_Right));
	Watch.NoteDown(EKeys::Gamepad_FaceButton_Right, false);
	TestFalse(TEXT("A press in play counts"), Watch.BeganInMenu(EKeys::Gamepad_FaceButton_Right));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamLabelTest, "Gloamdelve.Input.Labels",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FGloamLabelTest::RunTest(const FString& Parameters)
{
	const TArray<GloamControllerLocal::FBinding>& Table = GloamControllerLocal::Bindings();
	TestEqual(TEXT("One row per input"), Table.Num(), GloamCount<EGloamInput>());
	TSet<FKey> Used;
	for (int32 Index = 0; Index < Table.Num(); ++Index)
	{
		const EGloamInput Input = static_cast<EGloamInput>(Index);
		TestFalse(TEXT("Pad label"), AGloamController::ButtonLabel(Input, true).IsEmpty());
		TestFalse(TEXT("Desk label"), AGloamController::ButtonLabel(Input, false).IsEmpty());
		if (Input == EGloamInput::SecondHand)
		{
			TestFalse(TEXT("The second hand has no pad key of its own"), Table[Index].Pad.IsValid());
			TestFalse(TEXT("Its desk key is free"), Used.Contains(Table[Index].Desk));
			Used.Add(Table[Index].Desk);
			continue;
		}
		TestTrue(TEXT("Pad key is a pad key"), Table[Index].Pad.IsGamepadKey());
		TestFalse(TEXT("Key used twice"), Used.Contains(Table[Index].Pad) || Used.Contains(Table[Index].Desk));
		Used.Add(Table[Index].Pad);
		Used.Add(Table[Index].Desk);
	}
	return true;
}

#endif
