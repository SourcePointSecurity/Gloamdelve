// When a floor is written. What is in it: GloamFloorHand.cpp.
#include "World/GloamFloorKeeper.h"
#include "World/GloamFloorExtras.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamFloorSave.h"
#include "World/GloamArrival.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"

namespace GloamFloorKeeperLocal
{
	constexpr double Spacing = 1.5;              // seconds between two writes that nobody asked for
	constexpr double AskSpacing = 0.25;          // and that somebody did
	constexpr double Regular = 20.0;             // outside a fight, when nothing else has happened
	constexpr float CalmFrame = 0.014f;          // a write waits for a frame that has room for it
	constexpr double Patience = 2.5;             // but not longer than this

	TAutoConsoleVariable<int32> FloorSwitch(TEXT("Gloam.Trial.FloorSave"), 1,
		TEXT("0: floors are not kept. 1: they are kept as they are. 2: they are kept, but the hero stands at the door of his room again and its foes are whole and asleep"));

	FAutoConsoleCommandWithWorld NowCommand(TEXT("Gloam.FloorSave.Now"), TEXT("Writes hero and floor at once and says what it cost"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(World)) { Keeper->SaveNow(); }
		}));

	FAutoConsoleCommandWithWorld ShowCommand(TEXT("Gloam.FloorSave.Show"), TEXT("What the last floor save held, how large it was and how long it took"),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
		{
			if (const UGloamFloorKeeper* Keeper = UGloamFloorKeeper::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Keeper->Report()); }
		}));
}

UGloamFloorKeeper* UGloamFloorKeeper::Get(const UObject* WorldContext)
{
	UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	return Game ? Game->GetSubsystem<UGloamFloorKeeper>() : nullptr;
}

void UGloamFloorKeeper::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// The core ticker runs after the whole frame of the world, and also while the game is paused: nothing is in the middle of anything.
	Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &UGloamFloorKeeper::Tick));
	// The last moment in which everything still stands. The game instance is only asked to shut down after all actors have ended.
	EndHandle = FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &UGloamFloorKeeper::WorldEnds);
}

void UGloamFloorKeeper::Deinitialize()
{
	FTSTicker::RemoveTicker(Ticker);
	FWorldDelegates::OnWorldBeginTearDown.Remove(EndHandle);
	Super::Deinitialize();
}

UGloamGameInstance* UGloamFloorKeeper::Owner() const { return Cast<UGloamGameInstance>(GetGameInstance()); }

AGloamGameMode* UGloamFloorKeeper::Mode() const
{
	const UGloamGameInstance* Game = Owner();
	return Game && Game->GetWorld() ? AGloamGameMode::Get(Game->GetWorld()) : nullptr;
}

bool UGloamFloorKeeper::IsOpen(const AGloamGameMode* Delve) const
{
	const UGloamGameInstance* Game = Owner();
	return Delve && Game && !Pending && !FGloamExtrasHand::IsInside(Delve) && GloamFloorKeeperLocal::FloorSwitch.GetValueOnGameThread() > 0 && Game->GetHero() && !Game->IsTemporary()
		&& Delve->IsFloorReady() && Delve->GetFloorInfo().Floor > 0 && !FGloamFloorHand::IsOver(*Delve) && AGloamWizard::Find(Delve);
}

// ---------------------------------------------------------------- Asked by the game instance

void UGloamFloorKeeper::HeroRead(UGloamGameInstance& Game, const FGuid& Id, const TArray<uint8>& File)
{
	UGloamFloorKeeper* Me = Game.GetSubsystem<UGloamFloorKeeper>();
	if (!Me) { return; }
	Me->Pending.Reset();
	Me->Owed.Reset();
	Me->bOwesWords = Me->bAsked = Me->bDue = false;
	Me->Held = GloamFloorSave::Take(File, Id);
}

void UGloamFloorKeeper::HeroLeft(UGloamGameInstance& Game)
{
	if (UGloamFloorKeeper* Me = Game.GetSubsystem<UGloamFloorKeeper>())
	{
		// A save that was put off to the end of this frame would find no hero any more.
		if (Me->bAsked && !Me->bEnded && Game.GetHero())
		{
			TGuardValue<bool> Busy(Me->bWriting, true);
			Game.SaveHero(false);
		}
		Me->Held.clear();
		Me->Pending.Reset();
		Me->Owed.Reset();
		Me->bOwesWords = Me->bAsked = Me->bDue = Me->bGuards = false;
	}
}

bool UGloamFloorKeeper::Postpones(UGloamGameInstance& Game, bool bBlocking)
{
	UGloamFloorKeeper* Me = Game.GetSubsystem<UGloamFloorKeeper>();
	if (!Me || Me->bWriting) { return false; }
	if (Me->bEnded)
	{
		// The last pair is on the disk and the actors are being torn down: a hero written now would not fit the floor beside him.
		if (!Game.GetWorld() || Game.GetWorld() == Me->Ended.Get()) { return true; }
		Me->bEnded = false;                          // another world: the game goes on
	}
	if (bBlocking || !Me->IsOpen(Me->Mode())) { return false; }
	Me->bAsked = true;
	return true;
}

void UGloamFloorKeeper::Append(UGloamGameInstance& Game, const FGuid& Id, TArray<uint8>& File)
{
	UGloamFloorKeeper* Me = Game.GetSubsystem<UGloamFloorKeeper>();
	if (!Me || File.Num() == 0) { return; }
	AGloamGameMode* Delve = Me->Mode();
	if (Me->IsOpen(Delve))
	{
		const double Began = FPlatformTime::Seconds();
		const GloamArrival::FStep Timed("save: the floor");
		std::vector<uint8> Now;
		// No floor at all is always right. An old one behind a newer hero would not be.
		if (FGloamFloorHand::Write(*Delve, *Me, Now)) { GloamFloorSave::Attach(File, Now); }
		else { UE_LOG(LogGloam, Warning, TEXT("The floor could not be kept. The hero is written without it.")); }
		Me->LastCost = (FPlatformTime::Seconds() - Began) * 1000.0;
		Me->WorstCost = FMath::Max(Me->WorstCost, Me->LastCost);
		Me->LastSize = Now.size();
		Me->LastWrite = FPlatformTime::Seconds();
		Me->bAsked = Me->bDue = false;
		return;
	}
	if (Delve && FGloamFloorHand::IsOver(*Delve)) { Me->Held.clear(); }
	GloamFloorCodec::FHead Head;
	if (!Me->Held.empty() && GloamFloorCodec::Peek(Me->Held.data(), Me->Held.size(), Head) == GloamFloorCodec::EFound::Good
		&& GloamFloorSave::IsOf(Head, Id)) { GloamFloorSave::Attach(File, Me->Held); }
}

void UGloamFloorKeeper::Leaving(AGloamGameMode& Delve)
{
	UGloamFloorKeeper* Me = Get(&Delve);
	if (!Me) { return; }
	// While a floor was still being opened again, what is held is what was read: that stays.
	if (!Me->IsOpen(&Delve))
	{
		Me->Pending.Reset();
		if (Delve.IsFloorReady() && FGloamFloorHand::IsOver(Delve)) { Me->Held.clear(); }        // from the harbour, or fallen: that floor is given up
		return;
	}
	if (!FGloamFloorHand::Write(Delve, *Me, Me->Held)) { Me->Held.clear(); }
}

void UGloamFloorKeeper::WorldEnds(UWorld* World)
{
	UGloamGameInstance* Game = Owner();
	if (!Game || !World || Game->GetWorld() != World) { return; }
	const AGloamGameMode* Delve = Mode();
	if (Delve && Delve->IsFloorReady() && FGloamFloorHand::IsOver(*Delve)) { Held.clear(); }
	if (!IsOpen(Delve)) { return; }
	{
		TGuardValue<bool> Busy(bWriting, true);
		Game->SaveHero(true);
	}
	bEnded = true;
	Ended = World;
}

// ---------------------------------------------------------------- Every frame

bool UGloamFloorKeeper::Tick(float DeltaTime)
{
	using namespace GloamFloorKeeperLocal;
	UGloamGameInstance* Game = Owner();
	AGloamGameMode* Delve = Mode();
	if (bEnded && Game && Game->GetWorld() && Game->GetWorld() != Ended.Get()) { bEnded = false; }       // another world: the game goes on
	if (!Game || bEnded) { return true; }
	const auto Write = [this, Game]()
	{
		TGuardValue<bool> Busy(bWriting, true);
		bAsked = false;
		Game->SaveHero(false);
	};
	if (!IsOpen(Delve))
	{
		if (bAsked) { Write(); }                     // the floor was left in the very frame in which somebody wanted to save
		return true;
	}

	AGloamWizard* Wizard = AGloamWizard::Find(Delve);
	if (bGuards) { bGuards = FGloamFloorHand::Guards(*Wizard); }
	const double Now = FPlatformTime::Seconds();
	if (const uint32 Marks = FGloamFloorHand::Marks(*Delve, *this); Marks != LastMarks)
	{
		LastMarks = Marks;
		if (!bDue) { DueSince = Now; }
		bDue = true;
	}
	const double Since = Now - LastWrite;
	const bool bCalm = DeltaTime < CalmFrame;
	const bool bFight = Wizard->GetCaster() && Wizard->GetCaster()->InFight();
	if ((bAsked && Since > AskSpacing) || (bDue && Since > Spacing && (bCalm || Now - DueSince > Patience))
		|| (!bFight && Since > Regular && (bCalm || Since > Regular + Patience))) { Write(); }
	return true;
}

// The floor cannot come back. What lay on it goes to the hero, and he is told.
void UGloamFloorKeeper::GiveUp(AGloamGameMode& Delve, UGloamHero& Hero, const TCHAR* Why)
{
	UE_LOG(LogGloam, Warning, TEXT("The floor that was left cannot be opened again: %s. A new one is made at the same depth."), Why);
	GloamFloorCodec::FReader Lost;
	if (!Held.empty() && Lost.Open(Held.data(), Held.size()) == GloamFloorCodec::EFound::Good) { FGloamFloorHand::HandOver(*this, Hero, Lost); }
	Held.clear();
	Pending.Reset();
	bOwesWords = true;
}

// ---------------------------------------------------------------- For the console

void UGloamFloorKeeper::SaveNow()
{
	UGloamGameInstance* Game = Owner();
	if (!Game || !IsOpen(Mode())) { UE_LOG(LogGloam, Display, TEXT("No floor of an own hero is open.")); return; }
	{
		TGuardValue<bool> Busy(bWriting, true);
		Game->SaveHero(false);
	}
	UE_LOG(LogGloam, Display, TEXT("%s"), *Report());
}

FString UGloamFloorKeeper::Report() const
{
	return FString::Printf(TEXT("Floor save: %.2f ms for the last one, %.2f ms for the slowest, %d bytes; %d bytes held, %.0f s ago%s"),
		LastCost, WorstCost, static_cast<int32>(LastSize), static_cast<int32>(Held.size()), FPlatformTime::Seconds() - LastWrite, bDue ? TEXT(", another is due") : TEXT(""));
}
