// Console commands for the three powers. None of them is in the finished game.
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"
#include "Foes/GloamHunters.h"
#include "Rules/GloamStanding.h"
#include "World/GloamCommissions.h"
#include "World/GloamPowers.h"
#include "HAL/IConsoleManager.h"

namespace GloamPowerCommandsLocal
{
	using GloamPowerRules::EPower;

	// "office", "low", "FreeHands": the beginning of any of its names.
	EPower Read(const FString& Text)
	{
		for (int32 i = 0; i < GloamPowerRules::NumPowers; ++i)
		{
			const EPower Power = static_cast<EPower>(i);
			const FString Whole = GloamStanding::Id(Power).ToString();
			if (!Text.IsEmpty() && (Whole.StartsWith(Text, ESearchCase::IgnoreCase) || Whole.EndsWith(Text, ESearchCase::IgnoreCase))) { return Power; }
		}
		return EPower::Count;
	}
	EPower Read(const TArray<FString>& Args, int32 Index) { return Args.IsValidIndex(Index) ? Read(Args[Index]) : EPower::Count; }

	void Report(const TArray<FString>& Args, UWorld* World)
	{
		const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		if (!Hero) { return; }
		for (int32 i = 0; i < GloamPowerRules::NumPowers; ++i)
		{
			const EPower Power = static_cast<EPower>(i);
			UE_LOG(LogGloam, Display, TEXT("%s: %d (%s)"), *GloamStanding::Id(Power).ToString(), GloamStanding::Get(Hero->Data(), Power), *GloamStanding::MoodName(GloamStanding::Mood(Hero->Data(), Power)).ToString());
		}
		const GloamPowerRules::FStart Start = GloamStanding::Start(Hero->Data());
		UE_LOG(LogGloam, Display, TEXT("this world: %s ahead of %s"), *GloamStanding::Id(Start.A).ToString(), *GloamStanding::Id(Start.B).ToString());
		if (const UGloamPowers* Powers = UGloamPowers::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Powers->Report()); }
		if (const UGloamHunters* Hunters = UGloamHunters::Get(World)) { UE_LOG(LogGloam, Display, TEXT("%s"), *Hunters->Report()); }
	}

	void Standing(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
		const EPower Power = Read(Args, 0);
		if (!Hero || Power >= EPower::Count || Args.Num() < 2)
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Standing brass|low|free <-100..100>"));
			return;
		}
		const int32 To = FMath::Clamp(FCString::Atoi(*Args[1]), -GloamPowerRules::MostStanding, GloamPowerRules::MostStanding);
		Hero->Change([Power, To](FGloamHeroSave& Data) { Data.Powers.Standing.Add(GloamStanding::Id(Power), To); return true; });
	}

	void War(const TArray<FString>& Args, UWorld* World)
	{
		UGloamPowers* Powers = UGloamPowers::Get(World);
		if (!Powers) { return; }
		if (Args.Num() == 1 && Args[0].Equals(TEXT("next"), ESearchCase::IgnoreCase))
		{
			Powers->ForceOnNextFloor();
			return;
		}
		const EPower A = Args.Num() > 0 ? Read(Args, 0) : EPower::Office;
		const EPower B = Args.Num() > 1 ? Read(Args, 1) : EPower::Choir;
		if (!Powers->ForceWar(A, B)) { UE_LOG(LogGloam, Display, TEXT("Gloam.War [brass|low|free] [brass|low|free], on a floor, two different ones; or Gloam.War next")); }
	}

	void Hunt(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHunters* Hunters = UGloamHunters::Get(World);
		if (!Hunters || !Hunters->ForceHunt(Args.Num() > 0 ? Read(Args, 0) : EPower::Office)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Hunt [brass|low|free], on a floor with a room he cannot see from here, away from the arrival")); }
	}

	void Help(const TArray<FString>& Args, UWorld* World)
	{
		UGloamHunters* Hunters = UGloamHunters::Get(World);
		if (!Hunters || !Hunters->ForceHelp(Args.Num() > 0 ? Read(Args, 0) : EPower::Office)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Help [brass|low|free], on a floor, while nobody else helps")); }
	}

	void Commission(const TArray<FString>& Args, UWorld* World)
	{
		UGloamCommissions* Commissions = UGloamCommissions::Get(World);
		if (!Commissions) { return; }
		if (Args.Num() > 0 && Args[0].Equals(TEXT("done"), ESearchCase::IgnoreCase)) { Commissions->FinishNow(); }
		else if (Args.Num() > 0 && Args[0].Equals(TEXT("walk"), ESearchCase::IgnoreCase)) { Commissions->WalkToLetter(); }
		else if (Args.Num() > 0 && Read(Args, 0) < EPower::Count) { Commissions->OfferNow(Read(Args, 0)); }
		UE_LOG(LogGloam, Display, TEXT("%s"), *Commissions->Report());
	}

	FAutoConsoleCommandWithWorldAndArgs ReportConsole(TEXT("Gloam.Powers"), TEXT("How the three powers think of the hero, and what they are doing on this floor"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Report));
	FAutoConsoleCommandWithWorldAndArgs StandingConsole(TEXT("Gloam.Standing"), TEXT("Sets the standing with one power: Gloam.Standing low 60"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Standing));
	FAutoConsoleCommandWithWorldAndArgs WarConsole(TEXT("Gloam.War"), TEXT("Two powers fight beside the hero: Gloam.War brass low. Gloam.War next: on the next floor that may have one"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&War));
	FAutoConsoleCommandWithWorldAndArgs HuntConsole(TEXT("Gloam.Hunt"), TEXT("A hunter of one power comes at once"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Hunt));
	FAutoConsoleCommandWithWorldAndArgs HelpConsole(TEXT("Gloam.Help"), TEXT("A patrol of one power helps the hero"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Help));
	FAutoConsoleCommandWithWorldAndArgs CommissionConsole(TEXT("Gloam.Commission"), TEXT("What is asked of the hero. brass|low|free: three letters at the arrival; walk: to the first of them; done: finishes the task he has"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Commission));
}
#endif
